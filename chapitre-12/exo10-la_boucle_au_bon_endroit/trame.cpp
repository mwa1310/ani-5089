#include "NKWindow/Core/NkEntry.h"
#include "NKWindow/EntryPoints/NkWindowsDesktop.h"
#include "NKWindow/Core/NkWindow.h"
#include "NKRHI/Core/NkDeviceFactory.h"
#include "NKRHI/Core/NkDeviceInitInfo.h"
#include "NKRenderer/NkRenderer.h"
#include "NKRenderer/Tools/Render3D/NkRender3D.h"
#include "NKImage/Core/NkImage.h"
#include "NKRenderer/Materials/NkMaterial.h"
#include "NKFont/NkFont.h"
#include "NKFont/Embedded/NkFontEmbedded.h"
#include "NKFileSystem/NkPath.h"
#include "NKTime/NkChrono.h"
#include <cstdarg>
#include <utility>
#include "NKEvent/NkEventSystem.h"
#include "NKEvent/NkWindowEvent.h"
#include "NKEvent/NkMouseEvent.h"
#include "NKEvent/NkKeyboardEvent.h"
#include "NKRenderer/Core/NkRenderGraph.h"
#include "NKRenderer/Core/NkTextureLibrary.h"
#include "NKRenderer/Materials/NkMaterialCollection.h"
#include "NKRenderer/Tools/Offscreen/NkOffscreenTarget.h"
#include "NKRenderer/Tools/Render2D/NkRender2D.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

using namespace nkentseu;
using namespace nkentseu::renderer;

static const long REC_L = 2080;
static const long REC_H = 2096;
static const long PAS_US = 13888;     
static const long VITESSE_MILLI = 1000;

static long long gPositionMicro = 0;   
static int gMisesAJour = 0;          

static std::string Fmt(const char* f, ...) {
    char tampon[4096];
    va_list a;
    va_start(a, f);
    std::vsnprintf(tampon, sizeof(tampon), f, a);
    va_end(a);
    return tampon;
}

static std::string Depot(const char* dossier, const char* nom) {
    const std::string p = std::string("../chapitre-12/") + dossier + "/" + nom;
    if (FILE* f = std::fopen(p.c_str(), "ab")) {
        std::fclose(f);
        return p;
    }
    return nom;
}

static void AjouterTexte(const std::string& chemin, const std::string& texte) {
    if (FILE* f = std::fopen(chemin.c_str(), "ab")) {
        std::fputs(texte.c_str(), f);
        std::fclose(f);
    }
}

static void Journal(const char* f, ...) {
    char tampon[2048];
    va_list a;
    va_start(a, f);
    std::vsnprintf(tampon, sizeof(tampon), f, a);
    va_end(a);
    std::fputs(tampon, stderr);
    if (FILE* fic = std::fopen("sonde12.txt", "ab")) {
        std::fputs(tampon, fic);
        std::fclose(fic);
    }
}

static long long Maintenant() {
    return std::chrono::duration_cast<std::chrono::microseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count();
}

static long Entier(const char* nom, long defaut) {
    const char* v = std::getenv(nom);
    return v ? std::atol(v) : defaut;
}

static float Reel(const char* nom, float defaut) {
    const char* v = std::getenv(nom);
    return v ? (float)std::atof(v) : defaut;
}

static bool Interrupteur(const char* nom) {
    const char* v = std::getenv(nom);
    return !(v && std::strcmp(v, "0") == 0);
}

static long Mediane(std::vector<long> v) {
    if (v.empty()) {
        return 0;
    }
    std::sort(v.begin(), v.end());
    return v[v.size() / 2];
}

static void MettreAJourLaScene(long pasUs) {
    gPositionMicro += (long long)VITESSE_MILLI * pasUs / 1000;
    ++gMisesAJour;
}

static NkDrawCall3D Pave(NkMeshHandle mesh, NkVec3f c, NkVec3f t, NkVec3f teinte) {
    NkDrawCall3D dc;
    dc.mesh = mesh;
    dc.transform = NkMat4f::Translate(c) * NkMat4f::Scale(t);
    dc.tint = teinte;
    dc.castShadow = true;
    dc.aabb.min = { c.x - t.x * 0.5f, c.y - t.y * 0.5f, c.z - t.z * 0.5f };
    dc.aabb.max = { c.x + t.x * 0.5f, c.y + t.y * 0.5f, c.z + t.z * 0.5f };
    return dc;
}

static NkDrawCall3D Sol(NkMeshSystem* meshes) {
    NkDrawCall3D dc;
    dc.tint = { 0.45f, 0.40f, 0.35f };
    dc.castShadow = false;
    dc.mesh = meshes->GetPlane();
    dc.transform = NkMat4f::Translate({ 0.f, 0.f, 0.f }) * NkMat4f::Scale({ 4.f, 1.f, 4.f });
    dc.aabb.min = { -2.f, -0.01f, -2.f };
    dc.aabb.max = { 2.f, 0.01f, 2.f };
    return dc;
}

static NkDrawCall3D Mobile(NkMeshHandle cube) {
    const long long milli = gPositionMicro / 1000;
    const float x = -1.5f + (float)(milli % 3000) / 1000.f;
    return Pave(cube, { x, 1.5f, -0.6f }, { 0.3f, 0.3f, 0.3f }, { 0.85f, 0.80f, 0.30f });
}

static std::vector<NkDrawCall3D> ConstruireSalle(NkMeshSystem* meshes) {
    const NkMeshHandle cube = meshes->GetCube();
    const float H = 2.5f, E = 0.1f, C = 2.05f;
    const NkVec3f mur = { 0.72f, 0.70f, 0.66f };
    const NkVec3f clair = { 0.85f, 0.85f, 0.85f };
    const NkVec3f bois = { 0.55f, 0.38f, 0.20f };
    std::vector<NkDrawCall3D> objets;
    objets.push_back(Sol(meshes));
    objets.push_back(Pave(cube, { 0.f, H * 0.5f, -C }, { 4.2f, H, E }, mur));
    objets.push_back(Pave(cube, { 0.f, H * 0.5f, C }, { 4.2f, H, E }, mur));
    objets.push_back(Pave(cube, { -C, H * 0.5f, 0.f }, { E, H, 4.0f }, mur));
    objets.push_back(Pave(cube, { C, H * 0.5f, 0.f }, { E, H, 4.0f }, mur));
    objets.push_back(Pave(cube, { 0.f, H + E * 0.5f, 0.f }, { 4.2f, E, 4.2f }, clair));
    objets.push_back(Pave(cube, { 0.60f, 0.725f, 0.70f }, { 1.20f, 0.05f, 0.80f }, bois));
    for (int sx = -1; sx <= 1; sx += 2) {
        for (int sz = -1; sz <= 1; sz += 2) {
            objets.push_back(Pave(cube, { 0.60f + sx * 0.57f, 0.35f, 0.70f + sz * 0.37f }, { 0.06f, 0.70f, 0.06f }, bois));
        }
    }
    objets.push_back(Mobile(cube)); 
    return objets;
}

static NkLightDesc Soleil(bool ombres) {
    NkLightDesc soleil;
    soleil.type = NkLightType::NK_DIRECTIONAL;
    soleil.direction = { -0.5f, -1.f, -0.35f };
    soleil.color = { 1.f, 0.96f, 0.88f };
    soleil.intensity = 3.f;
    soleil.castShadow = ombres;
    return soleil;
}

static long LireGpuUs(NkRenderer* ecran, NkRenderer* g, NkRenderer* d, const char** source) {
    const NkRendererStats& sg = g->GetStats();
    const NkRendererStats& sd = d->GetStats();
    if (sg.gpuTimeValid && sd.gpuTimeValid) {
        *source = "yeux";
        return (long)((sg.gpuTimeMs + sd.gpuTimeMs) * 1000.f + 0.5f);
    }
    const NkRendererStats& se = ecran->GetStats();
    if (se.gpuTimeValid) {
        *source = "ecran";
        return (long)(se.gpuTimeMs * 1000.f + 0.5f);
    }
    *source = "aucune";
    return -1;
}

static void Sonde(unsigned image, NkRenderer* ecran, NkRenderer* g, NkRenderer* d) {
    NkRenderer* liste[3] = { ecran, g, d };
    const char* noms[3] = { "ecran", "oeil gauche", "oeil droit" };
    for (int i = 0; i < 3; ++i) {
        const NkRendererStats& s = liste[i]->GetStats();
        Journal("[sonde image %u] %s : gpuValide %d gpuMs %.3f cpuMs %.3f drawCalls %u culled %u ombresMs %.3f postMs %.3f\n",
                     image, noms[i], s.gpuTimeValid ? 1 : 0, s.gpuTimeMs, s.cpuTimeMs,
                     s.drawCalls, s.culled, s.shadowTimeMs, s.postTimeMs);
    }
}

int nkmain(const NkEntryState&) {
    const long echelle = Entier("ECHELLE", 1000);
    const uint32 W = (uint32)(REC_L * echelle / 1000);
    const uint32 H = (uint32)(REC_H * echelle / 1000);
    const bool garder = std::getenv("GARDER") != nullptr;

    NkWindowConfig cfgFenetre;
    cfgFenetre.title = "Deux yeux";
    cfgFenetre.width = 1280;
    cfgFenetre.height = 720;
    NkWindow fenetre(cfgFenetre);
    if (!fenetre.IsValid()) {
        return 1;
    }

    NkDeviceInitInfo devInit{};
    devInit.surface = fenetre.GetSurfaceDesc();
    devInit.width = fenetre.GetSize().x;
    devInit.height = fenetre.GetSize().y;
    NkIDevice* device = NkDeviceFactory::CreateAutoDetect(devInit);
    if (!device) {
        return 1;
    }

    NkRenderer* rEcran = NkRenderer::Create(device, NkRendererConfig::For2D(devInit.api, devInit.width, devInit.height));
    if (!rEcran || !rEcran->Initialize()) {
        return 1;
    }

    NkOffscreenTarget* cibles[2] = { nullptr, nullptr };
    NkRenderer* rendus[2] = { nullptr, nullptr };
    NkMeshHandle cubes[2];
    std::vector<NkDrawCall3D> salles[2];
    for (int i = 0; i < 2; ++i) {
        NkOffscreenDesc od;
        od.width = W;
        od.height = H;
        od.hasDepth = true;
        od.hdr = false;
        od.colorFmt = NkGPUFormat::NK_RGBA8_UNORM;
        od.readable = true;
        od.readback = true;
        od.name = i == 0 ? "Oeil_Gauche" : "Oeil_Droit";
        cibles[i] = rEcran->CreateOffscreen(od);
        if (!cibles[i]) {
            return 1;
        }

        NkRendererConfig cfgSalle = NkRendererConfig::ForGame(devInit.api, W, H);
        cfgSalle.Disable(NK_SS_RENDER2D);
        cfgSalle.Disable(NK_SS_TEXT);
        cfgSalle.Disable(NK_SS_OVERLAY);
        cfgSalle.Enable(NK_SS_OFFSCREEN);
        rendus[i] = NkRenderer::Create(device, cfgSalle);
        if (!rendus[i] || !rendus[i]->Initialize()) {
            return 1;
        }
        rendus[i]->SetFinalColorTarget(rEcran->GetTextures()->GetRHIHandle(cibles[i]->GetColorResult()));
        rendus[i]->SetRenderSizeOverride(W, H);
        cubes[i] = rendus[i]->GetMeshSystem()->GetCube();
        salles[i] = ConstruireSalle(rendus[i]->GetMeshSystem());
    }
    const bool ombres = true;

    const NkVec3f tete = { 0.30f, 1.70f, 1.20f };
    const float demiEcart = 0.063f * 0.5f;
    const NkVec3f yeux[2] = { { tete.x - demiEcart, tete.y, tete.z }, { tete.x + demiEcart, tete.y, tete.z } };

    auto rendreOeil = [&](int i, unsigned image, NkICommandBuffer* cmd) {
        NkRender3D* r3d = rendus[i]->GetRender3D();
        rendus[i]->FlushGraphRebuilds();
        r3d->ResetFrame();
        if (auto* mc = rendus[i]->GetMaterialCollection()) {
            mc->Upload();
        }

        NkCamera3DData cd;
        cd.position = yeux[i];
        cd.target = { yeux[i].x, yeux[i].y, yeux[i].z - 1.f };
        cd.up = { 0.f, 1.f, 0.f };
        cd.fovY = 70.f;
        cd.aspect = (float)W / (float)H;
        cd.nearPlane = 0.05f;
        cd.farPlane = 100.f;
        NkSceneContext sctx;
        sctx.camera = NkCamera3D(cd);
        sctx.time = (float)image / 72.f;
        r3d->SetIBLStrength(0.35f);
        sctx.lights.PushBack(Soleil(ombres));
        r3d->BeginScene(sctx);
        salles[i].back() = Mobile(cubes[i]);
        for (const NkDrawCall3D& o : salles[i]) {
            r3d->Submit(o);
        }
        if (auto* graph = rendus[i]->GetRenderGraph()) {
            graph->Execute(cmd);
        }
    };

    auto afficher = [&]() {
        if (auto* r2d = rEcran->GetRender2D()) {
            r2d->DrawImage(cibles[0]->GetColorResult(), { 0.f, 0.f, 640.f, 720.f });
            r2d->DrawImage(cibles[1]->GetColorResult(), { 640.f, 0.f, 640.f, 720.f });
        }
    };

    const char* nomSortie = std::getenv("SORTIE") ? std::getenv("SORTIE") : "apres.txt";
    const char* nomCapture = std::getenv("NOM_CAPTURE") ? std::getenv("NOM_CAPTURE") : "trame.png";
    const unsigned CHAUFFE = 30;
    const unsigned RELEVES = 20;
    const std::string chemin = Depot("exo10-la_boucle_au_bon_endroit", nomSortie);
    if (FILE* f = std::fopen(chemin.c_str(), "wb")) {
        std::fclose(f); 
    }

    const char* source = "aucune";
    long long precedent = Maintenant();
    unsigned image = 0;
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

        const long long debut = Maintenant();
        const int avantMaj = gMisesAJour;
        long cpu = 0;
        if (rEcran->BeginFrame()) {
            NkICommandBuffer* cmd = rEcran->GetCmd();

            // VERSION JUSTE 
            MettreAJourLaScene(PAS_US);
            for (int e = 0; e < 2; ++e) {
                rendreOeil(e, image, cmd);
            }

            // VERSION FAUTIVE 
            // for (int e = 0; e < 2; ++e) {
            //     MettreAJourLaScene(PAS_US);
            //     rendreOeil(e, image, cmd);
            // }

            afficher();
            cpu = (long)(Maintenant() - debut);
            rEcran->Present();
            rEcran->EndFrame();
        }
        const long long fin = Maintenant();
        ++image;

        if (image > CHAUFFE && image <= CHAUFFE + RELEVES) {
            long gpu = LireGpuUs(rEcran, rendus[0], rendus[1], &source);
            if (gpu < 0) {
                const float gApp = device->GetLastFrameStats().gpuTimeMs;
                if (gApp > 0.f) {
                    gpu = (long)(gApp * 1000.f + 0.5f);
                    source = "appareil";
                }
            }
            if (gpu < 0) {
                gpu = (long)(fin - precedent) - cpu;
                source = "image moins cpu";
            }
            AjouterTexte(chemin, Fmt("trame : %u, gpu : %ld, cpu : %ld, scene : %d, position : %lld\n",
                                     image, gpu, cpu, gMisesAJour - avantMaj, gPositionMicro / 1000));
        }
        precedent = fin;
        if (image == CHAUFFE + RELEVES) {
            cibles[0]->Capture(Depot("exo10-la_boucle_au_bon_endroit", nomCapture).c_str());
            Sonde(image, rEcran, rendus[0], rendus[1]);
            Journal("[detail] source gpu : %s\n", source);
            if (!garder) {
                tourne = false;
            }
        }
    }

    NkRenderer::Destroy(rendus[0]);
    NkRenderer::Destroy(rendus[1]);
    NkRenderer::Destroy(rEcran);
    NkDeviceFactory::Destroy(device);
    return 0;
}
