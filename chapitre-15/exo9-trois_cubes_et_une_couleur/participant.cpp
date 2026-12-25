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
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>

using namespace nkentseu;
using namespace nkentseu::renderer;
using namespace nkentseu::xr;

static const int CAPTURE_L = 1280;
static const int CAPTURE_H = 720;
static const uint16_t PORT_POSES = 7780;
static const int64_t PERIODE_ENVOI_MS = 50;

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
struct PoseReseau {
    float px;
    float py;
    float pz;
    float qx;
    float qy;
    float qz;
    float qw;
};

struct PaquetParticipant {
    uint32_t idParticipant;
    uint32_t numeroTrame;
    PoseReseau tete;
    PoseReseau mainGauche;
    PoseReseau mainDroite;
};
#pragma pack(pop)

static_assert(sizeof(PoseReseau) == 28, "PoseReseau doit faire 28 octets");
static_assert(sizeof(PaquetParticipant) == 92, "PaquetParticipant doit faire 92 octets");

struct EtatDistant {
    uint32_t id = 0;
    uint32_t dernierNumero = 0;
    NkXrPose tete{};
    NkXrPose mainGauche{};
    NkXrPose mainDroite{};
    NkVec3f couleur{ 0.8f, 0.8f, 0.8f };
};

static int64_t HorlogeSystemeMs() {
    const auto now = std::chrono::system_clock::now().time_since_epoch();
    return std::chrono::duration_cast<std::chrono::milliseconds>(now).count();
}

static NkVec3f Normaliser(const NkVec3f& v) {
    const float n = std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
    if (n <= 1e-6f) {
        return { 0.0f, 0.0f, -1.0f };
    }
    return { v.x / n, v.y / n, v.z / n };
}

static NkVec3f ProduitVectoriel(const NkVec3f& a, const NkVec3f& b) {
    return {
        a.y * b.z - a.z * b.y,
        a.z * b.x - a.x * b.z,
        a.x * b.y - a.y * b.x
    };
}

static NkQuatf OrienterVers(const NkVec3f& avantSouhaite, const NkVec3f& hautRef) {
    const NkVec3f arriere = Normaliser({ -avantSouhaite.x, -avantSouhaite.y, -avantSouhaite.z });
    const NkVec3f droite = Normaliser(ProduitVectoriel(hautRef, arriere));
    const NkVec3f haut = ProduitVectoriel(arriere, droite);

    const float m00 = droite.x;
    const float m11 = haut.y;
    const float m22 = arriere.z;
    const float trace = m00 + m11 + m22;
    NkQuatf q{};
    if (trace > 0.0f) {
        const float s = std::sqrt(trace + 1.0f) * 2.0f;
        q.w = 0.25f * s;
        q.x = (haut.z - arriere.y) / s;
        q.y = (arriere.x - droite.z) / s;
        q.z = (droite.y - haut.x) / s;
    }
    else if (m00 > m11 && m00 > m22) {
        const float s = std::sqrt(1.0f + m00 - m11 - m22) * 2.0f;
        q.w = (haut.z - arriere.y) / s;
        q.x = 0.25f * s;
        q.y = (droite.y + haut.x) / s;
        q.z = (arriere.x + droite.z) / s;
    }
    else if (m11 > m22) {
        const float s = std::sqrt(1.0f + m11 - m00 - m22) * 2.0f;
        q.w = (arriere.x - droite.z) / s;
        q.x = (droite.y + haut.x) / s;
        q.y = 0.25f * s;
        q.z = (haut.z + arriere.y) / s;
    }
    else {
        const float s = std::sqrt(1.0f + m22 - m00 - m11) * 2.0f;
        q.w = (droite.y - haut.x) / s;
        q.x = (arriere.x + droite.z) / s;
        q.y = (haut.z + arriere.y) / s;
        q.z = 0.25f * s;
    }
    return q.Normalized();
}

static PoseReseau VersReseau(const NkXrPose& p) {
    PoseReseau r{};
    r.px = p.position.x;
    r.py = p.position.y;
    r.pz = p.position.z;
    r.qx = p.orientation.x;
    r.qy = p.orientation.y;
    r.qz = p.orientation.z;
    r.qw = p.orientation.w;
    return r;
}

static NkXrPose DepuisReseau(const PoseReseau& r) {
    NkXrPose p{};
    p.position = { r.px, r.py, r.pz };
    p.orientation = NkQuatf(r.qx, r.qy, r.qz, r.qw).Normalized();
    return p;
}

static NkVec3f CouleurParticipant(uint32_t id) {
    if (id == 1) {
        return { 0.16f, 0.50f, 0.92f };
    }
    if (id == 2) {
        return { 0.94f, 0.44f, 0.15f };
    }
    return { 0.22f, 0.78f, 0.45f };
}

static SocketId CreerSocketReseau(uint16_t port, bool partagerPort) {
    SocketId s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (s == SOCKET_INVALIDE) {
        return SOCKET_INVALIDE;
    }
    int oui = 1;
    if (partagerPort) {
        setsockopt(s, SOL_SOCKET, SO_REUSEADDR,
            reinterpret_cast<const char*>(&oui), sizeof(oui));
    }
    setsockopt(s, SOL_SOCKET, SO_BROADCAST,
        reinterpret_cast<const char*>(&oui), sizeof(oui));
    if (!RendreNonBloquant(s)) {
        FermerSocket(s);
        return SOCKET_INVALIDE;
    }
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    if (bind(s, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) != 0) {
        FermerSocket(s);
        return SOCKET_INVALIDE;
    }
    return s;
}

static void DiffuserPose(SocketId s, const PaquetParticipant& pkt) {
    sockaddr_in dst{};
    dst.sin_family = AF_INET;
    dst.sin_port = htons(PORT_POSES);
    dst.sin_addr.s_addr = htonl(INADDR_BROADCAST);
    sendto(s, reinterpret_cast<const char*>(&pkt), static_cast<int>(sizeof(pkt)), 0,
        reinterpret_cast<sockaddr*>(&dst), sizeof(dst));
}

static void RecevoirPoses(SocketId s, uint32_t monId,
                          std::unordered_map<uint32_t, EtatDistant>& distants,
                          int& ignoresSoi, int& appliques) {
    for (;;) {
        PaquetParticipant pkt{};
        sockaddr_in src{};
        socklen_t slen = sizeof(src);
        const int recu = recvfrom(s, reinterpret_cast<char*>(&pkt),
            static_cast<int>(sizeof(pkt)), 0,
            reinterpret_cast<sockaddr*>(&src), &slen);
        if (recu != static_cast<int>(sizeof(pkt))) {
            break;
        }
        if (pkt.idParticipant == monId) {
            ignoresSoi += 1;
            continue;
        }
        EtatDistant& etat = distants[pkt.idParticipant];
        if (pkt.numeroTrame > etat.dernierNumero) {
            etat.id = pkt.idParticipant;
            etat.dernierNumero = pkt.numeroTrame;
            etat.tete = DepuisReseau(pkt.tete);
            etat.mainGauche = DepuisReseau(pkt.mainGauche);
            etat.mainDroite = DepuisReseau(pkt.mainDroite);
            etat.couleur = CouleurParticipant(pkt.idParticipant);
            appliques += 1;
        }
    }
}

static NkDrawCall3D PavePose(NkMeshHandle mesh, const NkXrPose& pose,
                             const NkVec3f& taille, const NkVec3f& teinte) {
    NkDrawCall3D dc;
    dc.mesh = mesh;
    dc.transform = pose.ToMat4() * NkMat4f::Scale(taille);
    dc.tint = teinte;
    dc.castShadow = false;
    const float r = 0.5f * std::sqrt(
        taille.x * taille.x + taille.y * taille.y + taille.z * taille.z) + 0.05f;
    dc.aabb.min = { pose.position.x - r, pose.position.y - r, pose.position.z - r };
    dc.aabb.max = { pose.position.x + r, pose.position.y + r, pose.position.z + r };
    return dc;
}

static NkDrawCall3D PaveSimple(NkMeshHandle mesh, const NkVec3f& centre,
                               const NkVec3f& taille, const NkVec3f& teinte) {
    NkXrPose p{};
    p.position = centre;
    return PavePose(mesh, p, taille, teinte);
}

static void SoumettreParticipant(NkRender3D* r3d, NkMeshHandle cube, const EtatDistant& p) {
    r3d->Submit(PavePose(cube, p.tete, { 0.22f, 0.26f, 0.16f }, p.couleur));

    NkXrPose decalageVisiere{};
    decalageVisiere.position = { 0.0f, 0.02f, -0.088f };
    r3d->Submit(PavePose(cube, p.tete * decalageVisiere,
        { 0.16f, 0.055f, 0.024f }, { 0.96f, 0.98f, 1.0f }));

    NkXrPose decalageNez{};
    decalageNez.position = { 0.0f, 0.02f, -0.115f };
    r3d->Submit(PavePose(cube, p.tete * decalageNez,
        { 0.032f, 0.032f, 0.055f }, { 0.12f, 0.14f, 0.18f }));

    const NkVec3f teinteMain = {
        p.couleur.x * 0.85f + 0.15f,
        p.couleur.y * 0.85f + 0.15f,
        p.couleur.z * 0.85f + 0.15f
    };
    r3d->Submit(PavePose(cube, p.mainGauche, { 0.075f, 0.060f, 0.175f }, teinteMain));
    r3d->Submit(PavePose(cube, p.mainDroite, { 0.075f, 0.060f, 0.175f }, teinteMain));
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

    uint32_t monId = 1;
    const char* envId = std::getenv("ID_PARTICIPANT");
    if (envId != nullptr && envId[0] != '\0') {
        monId = static_cast<uint32_t>(std::atoi(envId));
    }
    const char* envCapture = std::getenv("FICHIER_CAPTURE");
    const char* envDiag = std::getenv("FICHIER_DIAG");
    int64_t instantCaptureMs = 0;
    const char* envInstant = std::getenv("CAPTURE_EPOCH_MS");
    if (envInstant != nullptr && envInstant[0] != '\0') {
        instantCaptureMs = std::atoll(envInstant);
    }
    int dureeMs = 0;
    const char* envDuree = std::getenv("DUREE_MS");
    if (envDuree != nullptr && envDuree[0] != '\0') {
        dureeMs = std::atoi(envDuree);
    }

    SocketId sockEcoute = CreerSocketReseau(PORT_POSES, true);
    SocketId sockEnvoi = CreerSocketReseau(0, false);
    if (sockEcoute == SOCKET_INVALIDE || sockEnvoi == SOCKET_INVALIDE) {
        FermerSocket(sockEcoute);
        FermerSocket(sockEnvoi);
#ifdef _WIN32
        WSACleanup();
#endif
        return 2;
    }

    const std::string titreFenetre = "Participant " + std::to_string(monId);
    NkWindowConfig cfgFenetre;
    cfgFenetre.title = titreFenetre.c_str();
    cfgFenetre.width = CAPTURE_L;
    cfgFenetre.height = CAPTURE_H;
    NkWindow fenetre(cfgFenetre);
    if (!fenetre.IsValid()) {
        FermerSocket(sockEcoute);
        FermerSocket(sockEnvoi);
#ifdef _WIN32
        WSACleanup();
#endif
        return 3;
    }

    NkDeviceInitInfo devInit{};
    devInit.surface = fenetre.GetSurfaceDesc();
    devInit.width = fenetre.GetSize().x;
    devInit.height = fenetre.GetSize().y;
    NkIDevice* device = NkDeviceFactory::CreateAutoDetect(devInit);
    if (device == nullptr) {
        FermerSocket(sockEcoute);
        FermerSocket(sockEnvoi);
#ifdef _WIN32
        WSACleanup();
#endif
        return 4;
    }

    NkRenderer* rEcran = NkRenderer::Create(device,
        NkRendererConfig::For2D(devInit.api, devInit.width, devInit.height));
    if (rEcran == nullptr || !rEcran->Initialize()) {
        NkDeviceFactory::Destroy(device);
        FermerSocket(sockEcoute);
        FermerSocket(sockEnvoi);
#ifdef _WIN32
        WSACleanup();
#endif
        return 5;
    }

    NkOffscreenDesc od;
    od.width = CAPTURE_L;
    od.height = CAPTURE_H;
    od.hasDepth = true;
    od.hdr = false;
    od.colorFmt = NkGPUFormat::NK_RGBA8_UNORM;
    od.readable = true;
    od.readback = true;
    od.name = "Vue_Participant_Exo9";
    NkOffscreenTarget* cible = rEcran->CreateOffscreen(od);
    if (cible == nullptr) {
        NkRenderer::Destroy(rEcran);
        NkDeviceFactory::Destroy(device);
        FermerSocket(sockEcoute);
        FermerSocket(sockEnvoi);
#ifdef _WIN32
        WSACleanup();
#endif
        return 6;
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
        FermerSocket(sockEcoute);
        FermerSocket(sockEnvoi);
#ifdef _WIN32
        WSACleanup();
#endif
        return 7;
    }
    rSalle->SetFinalColorTarget(rEcran->GetTextures()->GetRHIHandle(cible->GetColorResult()));
    rSalle->SetRenderSizeOverride(CAPTURE_L, CAPTURE_H);

    NkMeshSystem* meshes = rSalle->GetMeshSystem();
    const NkMeshHandle cube = meshes->GetCube();
    const NkMeshHandle plan = meshes->GetPlane();

    std::vector<NkDrawCall3D> decor;
    NkDrawCall3D sol;
    sol.mesh = plan;
    sol.transform = NkMat4f::Translate({ 0.0f, 0.0f, 0.0f }) *
        NkMat4f::Scale({ 7.0f, 1.0f, 7.0f });
    sol.tint = { 0.42f, 0.40f, 0.36f };
    sol.castShadow = false;
    sol.aabb.min = { -3.5f, -0.01f, -3.5f };
    sol.aabb.max = { 3.5f, 0.01f, 3.5f };
    decor.push_back(sol);

    decor.push_back(PaveSimple(cube, { 0.0f, 1.6f, -3.5f },
        { 7.0f, 3.2f, 0.1f }, { 0.72f, 0.71f, 0.68f }));
    decor.push_back(PaveSimple(cube, { 0.0f, 1.6f, 3.5f },
        { 7.0f, 3.2f, 0.1f }, { 0.68f, 0.70f, 0.74f }));
    decor.push_back(PaveSimple(cube, { -3.5f, 1.6f, 0.0f },
        { 0.1f, 3.2f, 7.0f }, { 0.74f, 0.70f, 0.66f }));
    decor.push_back(PaveSimple(cube, { 3.5f, 1.6f, 0.0f },
        { 0.1f, 3.2f, 7.0f }, { 0.66f, 0.72f, 0.70f }));
    decor.push_back(PaveSimple(cube, { 0.0f, 3.2f, 0.0f },
        { 7.0f, 0.1f, 7.0f }, { 0.85f, 0.85f, 0.85f }));

    decor.push_back(PaveSimple(cube, { 0.0f, 0.45f, 0.0f },
        { 0.70f, 0.90f, 0.70f }, { 0.50f, 0.36f, 0.24f }));
    decor.push_back(PaveSimple(cube, { 0.0f, 1.02f, 0.0f },
        { 0.22f, 0.22f, 0.22f }, { 0.18f, 0.78f, 0.34f }));
    decor.push_back(PaveSimple(cube, { -3.40f, 1.85f, -1.20f },
        { 0.06f, 0.65f, 1.10f }, { 0.20f, 0.42f, 0.72f }));
    decor.push_back(PaveSimple(cube, { 3.40f, 1.85f, 1.20f },
        { 0.06f, 0.65f, 1.10f }, { 0.78f, 0.32f, 0.22f }));

    std::unordered_map<uint32_t, EtatDistant> distants;
    int ignoresSoi = 0;
    int appliques = 0;
    uint32_t numeroTrame = 0;
    const int64_t debutMs = HorlogeSystemeMs();
    int64_t dernierEnvoiMs = debutMs - PERIODE_ENVOI_MS;
    bool captureFaite = false;
    int64_t instantCaptureReel = 0;
    uint32_t trameDistanteCapture = 0;

    bool tourne = true;
    while (tourne && fenetre.IsValid()) {
        NkEvent* ev = nullptr;
        while (NkEvents().PollEvent(ev)) {
            if (ev->As<NkWindowCloseEvent>() != nullptr) {
                tourne = false;
            }
        }
        if (!tourne) {
            break;
        }

        const int64_t nowMs = HorlogeSystemeMs();
        const float phase = static_cast<float>(nowMs % 4000) * 0.0015708f;
        const float balancement = 0.08f * std::sin(phase);

        NkXrPose maTete{};
        NkXrPose maMainG{};
        NkXrPose maMainD{};
        if (monId == 1) {
            maTete.position = { -1.10f, 1.62f, 0.15f };
            maTete.orientation = OrienterVers({ 1.0f, -0.08f, -0.15f }, { 0.0f, 1.0f, 0.0f });
            maMainG.position = { -0.78f, 1.82f + balancement, -0.22f };
            maMainG.orientation = OrienterVers({ 0.75f, 0.55f, -0.25f }, { 0.0f, 1.0f, 0.0f });
            maMainD.position = { -0.62f, 1.24f, 0.42f };
            maMainD.orientation = OrienterVers({ 0.85f, -0.30f, -0.40f }, { 0.0f, 1.0f, 0.0f });
        }
        else {
            maTete.position = { 1.10f, 1.62f, -0.15f };
            maTete.orientation = OrienterVers({ -1.0f, -0.08f, 0.15f }, { 0.0f, 1.0f, 0.0f });
            maMainG.position = { 0.64f, 1.24f, 0.18f };
            maMainG.orientation = OrienterVers({ -0.85f, -0.35f, -0.20f }, { 0.0f, 1.0f, 0.0f });
            maMainD.position = { 0.80f, 1.84f + balancement, -0.48f };
            maMainD.orientation = OrienterVers({ -0.70f, 0.60f, 0.25f }, { 0.0f, 1.0f, 0.0f });
        }

        if (nowMs - dernierEnvoiMs >= PERIODE_ENVOI_MS) {
            numeroTrame += 1;
            PaquetParticipant pkt{};
            pkt.idParticipant = monId;
            pkt.numeroTrame = numeroTrame;
            pkt.tete = VersReseau(maTete);
            pkt.mainGauche = VersReseau(maMainG);
            pkt.mainDroite = VersReseau(maMainD);
            DiffuserPose(sockEnvoi, pkt);
            dernierEnvoiMs = nowMs;
        }

        RecevoirPoses(sockEcoute, monId, distants, ignoresSoi, appliques);

        const NkVec3f avantCam = maTete.orientation * NkVec3f(0.0f, 0.0f, -1.0f);
        if (rEcran->BeginFrame()) {
            NkICommandBuffer* cmd = rEcran->GetCmd();
            NkRender3D* r3d = rSalle->GetRender3D();
            rSalle->FlushGraphRebuilds();
            r3d->ResetFrame();
            if (auto* mc = rSalle->GetMaterialCollection()) {
                mc->Upload();
            }

            NkCamera3DData cd;
            cd.position = maTete.position;
            cd.target = {
                maTete.position.x + avantCam.x,
                maTete.position.y + avantCam.y,
                maTete.position.z + avantCam.z
            };
            cd.up = { 0.0f, 1.0f, 0.0f };
            cd.fovY = 72.0f;
            cd.aspect = static_cast<float>(CAPTURE_L) / static_cast<float>(CAPTURE_H);
            cd.nearPlane = 0.05f;
            cd.farPlane = 50.0f;

            NkSceneContext sctx;
            sctx.camera = NkCamera3D(cd);
            sctx.time = static_cast<float>(numeroTrame) / 20.0f;
            r3d->SetIBLStrength(0.35f);
            sctx.lights.PushBack(LumiereSalle());

            r3d->BeginScene(sctx);
            for (size_t i = 0; i < decor.size(); ++i) {
                r3d->Submit(decor[i]);
            }
            for (const auto& kv : distants) {
                SoumettreParticipant(r3d, cube, kv.second);
            }
            if (auto* graph = rSalle->GetRenderGraph()) {
                graph->Execute(cmd);
            }
            if (auto* r2d = rEcran->GetRender2D()) {
                r2d->DrawImage(cible->GetColorResult(), { 0.0f, 0.0f,
                    static_cast<float>(devInit.width), static_cast<float>(devInit.height) });
            }

            rEcran->Present();
            rEcran->EndFrame();

            if (!captureFaite && envCapture != nullptr && envCapture[0] != '\0' &&
                !distants.empty() &&
                (instantCaptureMs == 0 || nowMs >= instantCaptureMs)) {
                cible->Capture(envCapture);
                captureFaite = true;
                instantCaptureReel = nowMs;
                trameDistanteCapture = distants.begin()->second.dernierNumero;
            }
        }

        if (dureeMs > 0 && nowMs - debutMs >= dureeMs) {
            tourne = false;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }

    if (envDiag != nullptr && envDiag[0] != '\0') {
        FILE* fDiag = std::fopen(envDiag, "wb");
        if (fDiag != nullptr) {
            std::fprintf(fDiag, "id %u taillePaquet %zu tramesEnvoyees %u\n",
                monId, sizeof(PaquetParticipant), numeroTrame);
            std::fprintf(fDiag, "ignoresSoi %d appliques %d distants %zu\n",
                ignoresSoi, appliques, distants.size());
            std::fprintf(fDiag, "captureFaite %d epochMs %lld trameDistante %u\n",
                captureFaite ? 1 : 0, static_cast<long long>(instantCaptureReel),
                trameDistanteCapture);
            std::fclose(fDiag);
        }
    }

    NkRenderer::Destroy(rSalle);
    NkRenderer::Destroy(rEcran);
    NkDeviceFactory::Destroy(device);
    FermerSocket(sockEcoute);
    FermerSocket(sockEnvoi);
#ifdef _WIN32
    WSACleanup();
#endif
    return 0;
}
