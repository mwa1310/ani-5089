#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <arpa/inet.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
#endif

#include "NKWindow/Core/NkEntry.h"
#include "NKWindow/EntryPoints/NkWindowsDesktop.h"
#include "NKWindow/Core/NkWindow.h"
#include "NKRHI/Core/NkDeviceFactory.h"
#include "NKRHI/Core/NkDeviceInitInfo.h"
#include "NKRenderer/NkRenderer.h"
#include "NKRenderer/Tools/Render3D/NkRender3D.h"
#include "NKRenderer/Core/NkRenderGraph.h"
#include "NKRenderer/Core/NkTextureLibrary.h"
#include "NKRenderer/Materials/NkMaterialCollection.h"
#include "NKRenderer/Tools/Offscreen/NkOffscreenTarget.h"
#include "NKRenderer/Tools/Render2D/NkRender2D.h"
#include "NKXR/NKXR.h"
#include "NKEvent/NkEventSystem.h"
#include "NKEvent/NkWindowEvent.h"
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

using namespace nkentseu;
using namespace nkentseu::renderer;
using namespace nkentseu::xr;

static const int CAPTURE_L = 1280;
static const int CAPTURE_H = 720;
static const float BORNE_EXTRAPOLATION_S = 0.100f;
static const uint16_t PORT_BANC = 7791;

#ifdef _WIN32
using SocketId = SOCKET;
static const SocketId SOCKET_INVALIDE = INVALID_SOCKET;
static void FermerSocket(SocketId s) {
    if (s != INVALID_SOCKET) {
        closesocket(s);
    }
}
static bool RendreNonBloquant(SocketId s) {
    u_long mode = 1;
    return ioctlsocket(s, FIONBIO, &mode) == 0;
}
#else
using SocketId = int;
static const SocketId SOCKET_INVALIDE = -1;
static void FermerSocket(SocketId s) {
    if (s >= 0) {
        close(s);
    }
}
static bool RendreNonBloquant(SocketId s) {
    const int flags = fcntl(s, F_GETFL, 0);
    if (flags < 0) {
        return false;
    }
    return fcntl(s, F_SETFL, flags | O_NONBLOCK) == 0;
}
#endif

#pragma pack(push, 1)
struct PosePaquet {
    float px;
    float py;
    float pz;
    float qx;
    float qy;
    float qz;
    float qw;
};

struct PaquetPoseComplet {
    uint32_t idParticipant;
    uint32_t numeroTrame;
    PosePaquet tete;
    PosePaquet mainGauche;
    PosePaquet mainDroite;
};
#pragma pack(pop)

static_assert(sizeof(PosePaquet) == 28, "Une pose doit faire 28 octets");
static_assert(sizeof(PaquetPoseComplet) == 92, "Un paquet doit faire 92 octets");

static NkVec3f InterpolerPosition(const NkVec3f& a, const NkVec3f& b, float t) {
    float f = t;
    if (f < 0.0f) {
        f = 0.0f;
    }
    if (f > 1.0f) {
        f = 1.0f;
    }
    return {
        a.x + (b.x - a.x) * f,
        a.y + (b.y - a.y) * f,
        a.z + (b.z - a.z) * f
    };
}

static NkVec3f ExtrapolerBorne(const NkVec3f& position, const NkVec3f& vitesse, float dtSecondes) {
    float dt = dtSecondes;
    if (dt < 0.0f) {
        dt = 0.0f;
    }
    if (dt > BORNE_EXTRAPOLATION_S) {
        dt = BORNE_EXTRAPOLATION_S;
    }
    return {
        position.x + vitesse.x * dt,
        position.y + vitesse.y * dt,
        position.z + vitesse.z * dt
    };
}

static SocketId CreerSocketLocal(uint16_t port) {
    SocketId s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (s == SOCKET_INVALIDE) {
        return SOCKET_INVALIDE;
    }
    int oui = 1;
    setsockopt(s, SOL_SOCKET, SO_REUSEADDR, reinterpret_cast<const char*>(&oui), sizeof(oui));
    if (!RendreNonBloquant(s)) {
        FermerSocket(s);
        return SOCKET_INVALIDE;
    }
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    inet_pton(AF_INET, "127.0.0.1", &addr.sin_addr);
    if (bind(s, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) != 0) {
        FermerSocket(s);
        return SOCKET_INVALIDE;
    }
    return s;
}

static int MesurerOctetsReelsEnvoyes(SocketId sockEnvoi, SocketId sockRecoit, uint16_t portCible) {
    PaquetPoseComplet pkt{};
    pkt.idParticipant = 2;
    pkt.numeroTrame = 1;
    pkt.tete.qw = 1.0f;
    pkt.mainGauche.qw = 1.0f;
    pkt.mainDroite.qw = 1.0f;

    sockaddr_in dst{};
    dst.sin_family = AF_INET;
    dst.sin_port = htons(portCible);
    inet_pton(AF_INET, "127.0.0.1", &dst.sin_addr);

    const int envoyes = sendto(sockEnvoi, reinterpret_cast<const char*>(&pkt), static_cast<int>(sizeof(pkt)), 0,
        reinterpret_cast<sockaddr*>(&dst), sizeof(dst));

    PaquetPoseComplet recu{};
    sockaddr_in src{};
    socklen_t slen = sizeof(src);
    const int lus = recvfrom(sockRecoit, reinterpret_cast<char*>(&recu), static_cast<int>(sizeof(recu)), 0,
        reinterpret_cast<sockaddr*>(&src), &slen);
    if (lus > 0) {
        return lus;
    }
    return envoyes;
}

static NkDrawCall3D Pave(NkMeshHandle mesh, const NkVec3f& centre, const NkVec3f& taille, const NkVec3f& teinte) {
    NkDrawCall3D dc;
    dc.mesh = mesh;
    dc.transform = NkMat4f::Translate(centre) * NkMat4f::Scale(taille);
    dc.tint = teinte;
    dc.castShadow = false;
    dc.aabb.min = { centre.x - taille.x * 0.5f, centre.y - taille.y * 0.5f, centre.z - taille.z * 0.5f };
    dc.aabb.max = { centre.x + taille.x * 0.5f, centre.y + taille.y * 0.5f, centre.z + taille.z * 0.5f };
    return dc;
}

static NkLightDesc LumiereSalle() {
    NkLightDesc l;
    l.type = NkLightType::NK_DIRECTIONAL;
    l.direction = { -0.35f, -0.92f, -0.40f };
    l.color = { 1.0f, 0.97f, 0.93f };
    l.intensity = 2.8f;
    l.castShadow = false;
    return l;
}

int nkmain(const NkEntryState&) {
#ifdef _WIN32
    WSADATA wsa{};
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        return 1;
    }
#endif

    const char* dossierSortie = std::getenv("SORTIE_EXO10");
    auto CheminSortie = [&](const char* nom) -> std::string {
        if (dossierSortie != nullptr && dossierSortie[0] != '\0') {
            return std::string(dossierSortie) + "/" + nom;
        }
        return nom;
    };

    SocketId sockRecoit = CreerSocketLocal(PORT_BANC);
    SocketId sockEnvoi = CreerSocketLocal(0);
    int octetsPaquet = static_cast<int>(sizeof(PaquetPoseComplet));
    if (sockRecoit != SOCKET_INVALIDE && sockEnvoi != SOCKET_INVALIDE) {
        const int mesure = MesurerOctetsReelsEnvoyes(sockEnvoi, sockRecoit, PORT_BANC);
        if (mesure > 0) {
            octetsPaquet = mesure;
        }
    }

    struct ConfigDebit {
        int personnes;
        int cadence;
    };
    const ConfigDebit configs[5] = {
        { 2, 20 },
        { 8, 20 },
        { 16, 20 },
        { 8, 72 },
        { 16, 72 }
    };

    FILE* fDebit = std::fopen(CheminSortie("debit.txt").c_str(), "wb");
    FILE* fDiag = std::fopen("mesures_ch15_exo10.txt", "wb");
    if (fDiag != nullptr) {
        std::fprintf(fDiag, "octetsReels %d sizeof %zu\n", octetsPaquet, sizeof(PaquetPoseComplet));
    }

    for (int i = 0; i < 5; ++i) {
        const long long debit = static_cast<long long>(configs[i].personnes) *
            static_cast<long long>(configs[i].cadence) *
            static_cast<long long>(octetsPaquet);
        if (fDebit != nullptr) {
            std::fprintf(fDebit, "personnes : %d, cadence : %d, octets : %d, debit : %lld\n",
                configs[i].personnes, configs[i].cadence, octetsPaquet, debit);
        }
        if (fDiag != nullptr) {
            std::fprintf(fDiag, "debit p=%d hz=%d octets=%d bps=%lld ko=%.2f\n",
                configs[i].personnes, configs[i].cadence, octetsPaquet, debit,
                static_cast<double>(debit) / 1024.0);
        }
    }
    if (fDebit != nullptr) {
        std::fclose(fDebit);
    }

    const int positionsRecuesMm[4] = { 0, 1000, 2000, 3000 };
    const int imagesParSegment = 4;
    int numeroImage = 0;

    FILE* fInterp = std::fopen(CheminSortie("interpolation.txt").c_str(), "wb");
    for (int seg = 0; seg < 3; ++seg) {
        const NkVec3f dep = { static_cast<float>(positionsRecuesMm[seg]) / 1000.0f, 1.35f, -1.60f };
        const NkVec3f arr = { static_cast<float>(positionsRecuesMm[seg + 1]) / 1000.0f, 1.35f, -1.60f };
        for (int i = 0; i < imagesParSegment; ++i) {
            const float t = static_cast<float>(i) / static_cast<float>(imagesParSegment);
            const NkVec3f p = InterpolerPosition(dep, arr, t);
            const int fracMill = (i * 1000) / imagesParSegment;
            const int posMill = static_cast<int>(std::lround(p.x * 1000.0f));
            if (fInterp != nullptr) {
                std::fprintf(fInterp, "image : %d, fraction : %d, position : %d\n",
                    numeroImage, fracMill, posMill);
            }
            numeroImage += 1;
        }
    }
    if (fInterp != nullptr) {
        std::fprintf(fInterp, "image : %d, fraction : 1000, position : %d\n",
            numeroImage, positionsRecuesMm[3]);
        std::fclose(fInterp);
    }

    const NkVec3f dernierePos = { 3.0f, 1.35f, -1.60f };
    const NkVec3f derniereVit = { 2.0f, 0.0f, 0.0f };
    const float silencesMs[5] = { 25.0f, 50.0f, 100.0f, 200.0f, 500.0f };
    if (fDiag != nullptr) {
        for (int i = 0; i < 5; ++i) {
            const NkVec3f extrap = ExtrapolerBorne(dernierePos, derniereVit, silencesMs[i] / 1000.0f);
            std::fprintf(fDiag, "extrap silenceMs %.0f posX_mm %d\n",
                silencesMs[i], static_cast<int>(std::lround(extrap.x * 1000.0f)));
        }
        std::fclose(fDiag);
    }

    NkWindowConfig cfgFenetre;
    cfgFenetre.title = "Saccade sans interpolation - Chapitre 15 Exo 10";
    cfgFenetre.width = CAPTURE_L;
    cfgFenetre.height = CAPTURE_H;
    NkWindow fenetre(cfgFenetre);
    if (!fenetre.IsValid()) {
        FermerSocket(sockRecoit);
        FermerSocket(sockEnvoi);
#ifdef _WIN32
        WSACleanup();
#endif
        return 2;
    }

    NkDeviceInitInfo devInit{};
    devInit.surface = fenetre.GetSurfaceDesc();
    devInit.width = fenetre.GetSize().x;
    devInit.height = fenetre.GetSize().y;
    NkIDevice* device = NkDeviceFactory::CreateAutoDetect(devInit);
    if (device == nullptr) {
        FermerSocket(sockRecoit);
        FermerSocket(sockEnvoi);
#ifdef _WIN32
        WSACleanup();
#endif
        return 3;
    }

    NkRenderer* rEcran = NkRenderer::Create(device, NkRendererConfig::For2D(devInit.api, devInit.width, devInit.height));
    if (rEcran == nullptr || !rEcran->Initialize()) {
        NkDeviceFactory::Destroy(device);
        FermerSocket(sockRecoit);
        FermerSocket(sockEnvoi);
#ifdef _WIN32
        WSACleanup();
#endif
        return 4;
    }

    NkOffscreenDesc od;
    od.width = CAPTURE_L;
    od.height = CAPTURE_H;
    od.hasDepth = true;
    od.hdr = false;
    od.colorFmt = NkGPUFormat::NK_RGBA8_UNORM;
    od.readable = true;
    od.readback = true;
    od.name = "Saccade_Exo10";
    NkOffscreenTarget* cible = rEcran->CreateOffscreen(od);
    if (cible == nullptr) {
        NkRenderer::Destroy(rEcran);
        NkDeviceFactory::Destroy(device);
        FermerSocket(sockRecoit);
        FermerSocket(sockEnvoi);
#ifdef _WIN32
        WSACleanup();
#endif
        return 5;
    }

    NkRendererConfig cfgSalle = NkRendererConfig::ForGame(devInit.api, CAPTURE_L, CAPTURE_H);
    cfgSalle.Disable(NK_SS_RENDER2D);
    cfgSalle.Disable(NK_SS_TEXT);
    cfgSalle.Disable(NK_SS_OVERLAY);
    cfgSalle.Enable(NK_SS_OFFSCREEN);
    NkRenderer* rSalle = NkRenderer::Create(device, cfgSalle);
    if (rSalle == nullptr || !rSalle->Initialize()) {
        NkRenderer::Destroy(rEcran);
        NkDeviceFactory::Destroy(device);
        FermerSocket(sockRecoit);
        FermerSocket(sockEnvoi);
#ifdef _WIN32
        WSACleanup();
#endif
        return 6;
    }
    rSalle->SetFinalColorTarget(rEcran->GetTextures()->GetRHIHandle(cible->GetColorResult()));
    rSalle->SetRenderSizeOverride(CAPTURE_L, CAPTURE_H);

    NkMeshSystem* meshes = rSalle->GetMeshSystem();
    const NkMeshHandle cube = meshes->GetCube();
    const NkMeshHandle plan = meshes->GetPlane();

    std::vector<NkDrawCall3D> scene;
    NkDrawCall3D sol;
    sol.mesh = plan;
    sol.transform = NkMat4f::Translate({ 0.0f, 0.0f, -1.6f }) * NkMat4f::Scale({ 6.0f, 1.0f, 6.0f });
    sol.tint = { 0.42f, 0.40f, 0.36f };
    sol.castShadow = false;
    sol.aabb.min = { -3.0f, -0.01f, -4.6f };
    sol.aabb.max = { 3.0f, 0.01f, 1.4f };
    scene.push_back(sol);
    scene.push_back(Pave(cube, { 0.0f, 1.6f, -3.5f }, { 6.0f, 3.2f, 0.1f }, { 0.72f, 0.71f, 0.68f }));

    scene.push_back(Pave(cube, { 0.0f, 1.72f, -1.85f }, { 0.22f, 0.26f, 0.16f }, { 0.94f, 0.44f, 0.15f }));
    scene.push_back(Pave(cube, { 0.0f, 1.74f, -1.76f }, { 0.16f, 0.055f, 0.025f }, { 0.96f, 0.98f, 1.0f }));
    scene.push_back(Pave(cube, { -0.45f, 1.28f, -1.65f }, { 0.08f, 0.065f, 0.17f }, { 0.95f, 0.56f, 0.28f }));

    const float posSansInterp[4] = { -0.75f, -0.25f, 0.25f, 0.75f };
    for (int p = 0; p < 4; ++p) {
        NkVec3f teinte = { 0.62f, 0.34f, 0.22f };
        if (p == 3) {
            teinte = { 0.98f, 0.50f, 0.12f };
        }
        scene.push_back(Pave(cube, { posSansInterp[p], 1.38f, -1.45f }, { 0.09f, 0.07f, 0.18f }, teinte));
        if (p < 3) {
            const float milieu = (posSansInterp[p] + posSansInterp[p + 1]) * 0.5f;
            scene.push_back(Pave(cube, { milieu, 1.38f, -1.45f }, { 0.38f, 0.016f, 0.016f }, { 0.92f, 0.16f, 0.16f }));
        }
    }

    for (int s = 0; s <= 12; ++s) {
        const float x = -0.75f + (1.50f * static_cast<float>(s)) / 12.0f;
        scene.push_back(Pave(cube, { x, 1.12f, -1.45f }, { 0.045f, 0.045f, 0.045f }, { 0.16f, 0.82f, 0.36f }));
    }
    scene.push_back(Pave(cube, { 0.0f, 1.12f, -1.45f }, { 1.50f, 0.012f, 0.012f }, { 0.14f, 0.70f, 0.30f }));

    int frame = 0;
    bool tourne = true;
    while (tourne && fenetre.IsValid() && frame < 10) {
        NkEvent* ev = nullptr;
        while (NkEvents().PollEvent(ev)) {
            if (ev->As<NkWindowCloseEvent>() != nullptr) {
                tourne = false;
            }
        }
        if (!tourne) {
            break;
        }

        if (rEcran->BeginFrame()) {
            NkICommandBuffer* cmd = rEcran->GetCmd();
            NkRender3D* r3d = rSalle->GetRender3D();
            rSalle->FlushGraphRebuilds();
            r3d->ResetFrame();
            if (auto* mc = rSalle->GetMaterialCollection()) {
                mc->Upload();
            }

            NkCamera3DData cd;
            cd.position = { 0.0f, 1.58f, 0.35f };
            cd.target = { 0.0f, 1.38f, -1.55f };
            cd.up = { 0.0f, 1.0f, 0.0f };
            cd.fovY = 62.0f;
            cd.aspect = static_cast<float>(CAPTURE_L) / static_cast<float>(CAPTURE_H);
            cd.nearPlane = 0.05f;
            cd.farPlane = 50.0f;

            NkSceneContext sctx;
            sctx.camera = NkCamera3D(cd);
            sctx.time = static_cast<float>(frame) / 60.0f;
            r3d->SetIBLStrength(0.35f);
            sctx.lights.PushBack(LumiereSalle());

            r3d->BeginScene(sctx);
            for (size_t i = 0; i < scene.size(); ++i) {
                r3d->Submit(scene[i]);
            }
            if (auto* graph = rSalle->GetRenderGraph()) {
                graph->Execute(cmd);
            }
            if (auto* r2d = rEcran->GetRender2D()) {
                r2d->DrawImage(cible->GetColorResult(), { 0.0f, 0.0f, static_cast<float>(devInit.width), static_cast<float>(devInit.height) });
            }

            rEcran->Present();
            rEcran->EndFrame();

            frame += 1;
            if (frame == 8) {
                cible->Capture(CheminSortie("saccade.png").c_str());
            }
        }
    }

    NkRenderer::Destroy(rSalle);
    NkRenderer::Destroy(rEcran);
    NkDeviceFactory::Destroy(device);
    FermerSocket(sockRecoit);
    FermerSocket(sockEnvoi);
#ifdef _WIN32
    WSACleanup();
#endif
    return 0;
}
