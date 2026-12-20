#include "NKWindow/Core/NkEntry.h"
#include "NKWindow/EntryPoints/NkWindowsDesktop.h"
#include "NKWindow/Core/NkWindow.h"
#include "NKRHI/Core/NkDeviceFactory.h"
#include "NKRHI/Core/NkDeviceInitInfo.h"
#include "NKRenderer/NkRenderer.h"
#include "NKRenderer/Tools/Render3D/NkRender3D.h"
#include "NKRenderer/Core/NkRenderGraph.h"
#include "NKRenderer/Core/NkTextureLibrary.h"
#include "NKRenderer/Materials/NkMaterial.h"
#include "NKRenderer/Materials/NkMaterialCollection.h"
#include "NKRenderer/Tools/Offscreen/NkOffscreenTarget.h"
#include "NKRenderer/Tools/Render2D/NkRender2D.h"
#include "NKImage/Core/NkImage.h"
#include "NKFont/NkFont.h"
#include "NKFont/Embedded/NkFontEmbedded.h"
#include "NKEvent/NkEventSystem.h"
#include "NKEvent/NkWindowEvent.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

using namespace nkentseu;
using namespace nkentseu::renderer;

static const int OEIL_L = 1920;
static const int OEIL_H = 1920;
static const float FOV_Y_DEG = 90.0f;
static const float PI_RAD = 3.14159265f;

static NkDrawCall3D Pave(NkMeshHandle mesh, NkVec3f centre, NkVec3f taille, NkVec3f teinte, bool ombre) {
    NkDrawCall3D dc;
    dc.mesh = mesh;
    dc.transform = NkMat4f::Translate(centre) * NkMat4f::Scale(taille);
    dc.tint = teinte;
    dc.castShadow = ombre;
    dc.aabb.min = { centre.x - taille.x * 0.5f, centre.y - taille.y * 0.5f, centre.z - taille.z * 0.5f };
    dc.aabb.max = { centre.x + taille.x * 0.5f, centre.y + taille.y * 0.5f, centre.z + taille.z * 0.5f };
    return dc;
}

static bool GenererTexturePanneau(const std::vector<std::string>& lignes, const std::string& fichier, int& outW, int& outH, float& outHauteurLettrePx) {
    NkFontAtlas atlas;
    NkFontEmbedded::AddToAtlas(atlas, NkEmbeddedFontId::Inter, 48.0f);
    NkFont* police = atlas.fonts[0];
    nkft_uint8* px = nullptr;
    nkft_int32 aw = 0;
    nkft_int32 ah = 0;
    if (police == nullptr || !atlas.Build()) {
        return false;
    }
    atlas.GetTexDataAsAlpha8(&px, &aw, &ah);
    if (px == nullptr || aw <= 0 || ah <= 0) {
        return false;
    }

    const int margeX = 24;
    const int margeY = 20;
    const float hauteurLigne = police->ascent - police->descent;
    const float interligne = hauteurLigne * 1.25f;
    float largeurMax = 0.0f;

    for (size_t li = 0; li < lignes.size(); ++li) {
        float w = 0.0f;
        for (size_t ci = 0; ci < lignes[li].size(); ++ci) {
            const unsigned char c = static_cast<unsigned char>(lignes[li][ci]);
            if (c >= 128) {
                continue;
            }
            const NkFontGlyph* g = police->FindGlyph(static_cast<NkFontCodepoint>(c));
            if (g != nullptr) {
                w += g->advanceX;
            }
        }
        if (w > largeurMax) {
            largeurMax = w;
        }
    }

    outW = static_cast<int>(std::ceil(largeurMax)) + 2 * margeX;
    outH = static_cast<int>(std::ceil(interligne * static_cast<float>(lignes.size()))) + 2 * margeY;
    outHauteurLettrePx = police->ascent * 0.72f;
    if (outW <= 2 * margeX || outH <= 2 * margeY || outHauteurLettrePx <= 0.0f) {
        return false;
    }

    NkImage img = NkImage::Create(outW, outH, 4, 0x162438FFu);

    for (size_t li = 0; li < lignes.size(); ++li) {
        const float base = static_cast<float>(margeY) + police->ascent + static_cast<float>(li) * interligne;
        float curseur = static_cast<float>(margeX);
        for (size_t ci = 0; ci < lignes[li].size(); ++ci) {
            const unsigned char c = static_cast<unsigned char>(lignes[li][ci]);
            if (c >= 128) {
                continue;
            }
            const NkFontGlyph* g = police->FindGlyph(static_cast<NkFontCodepoint>(c));
            if (g == nullptr) {
                continue;
            }
            if (g->visible && g->x1 > g->x0 && g->y1 > g->y0) {
                const int xa = static_cast<int>(std::floor(curseur + g->x0));
                const int xb = static_cast<int>(std::ceil(curseur + g->x1));
                const int ya = static_cast<int>(std::floor(base + g->y0));
                const int yb = static_cast<int>(std::ceil(base + g->y1));
                for (int y = ya; y < yb; ++y) {
                    for (int x = xa; x < xb; ++x) {
                        if (x < 0 || y < 0 || x >= outW || y >= outH) {
                            continue;
                        }
                        const float fx = (static_cast<float>(x) + 0.5f - (curseur + g->x0)) / (g->x1 - g->x0);
                        const float fy = (static_cast<float>(y) + 0.5f - (base + g->y0)) / (g->y1 - g->y0);
                        if (fx < 0.0f || fx > 1.0f || fy < 0.0f || fy > 1.0f) {
                            continue;
                        }
                        const float u = g->u0 + fx * (g->u1 - g->u0);
                        const float v = g->v0 + fy * (g->v1 - g->v0);
                        int sx = static_cast<int>(u * static_cast<float>(aw));
                        int sy = static_cast<int>(v * static_cast<float>(ah));
                        if (sx < 0) {
                            sx = 0;
                        }
                        if (sy < 0) {
                            sy = 0;
                        }
                        if (sx >= aw) {
                            sx = aw - 1;
                        }
                        if (sy >= ah) {
                            sy = ah - 1;
                        }
                        const float a = static_cast<float>(px[sy * aw + sx]) / 255.0f;
                        const math::NkColor fond = img.GetPixel(x, y);
                        const uint8 nr = static_cast<uint8>(static_cast<float>(fond.r) * (1.0f - a) + 245.0f * a);
                        const uint8 ng = static_cast<uint8>(static_cast<float>(fond.g) * (1.0f - a) + 248.0f * a);
                        const uint8 nb = static_cast<uint8>(static_cast<float>(fond.b) * (1.0f - a) + 255.0f * a);
                        img.SetPixel(x, y, math::NkColor(nr, ng, nb, 255));
                    }
                }
            }
            curseur += g->advanceX;
        }
    }

    NkImage pourCube = img.Copy();
    pourCube.FlipHorizontal();
    pourCube.SavePNG(fichier.c_str());
    return true;
}

static NkLightDesc LumiereSalle() {
    NkLightDesc l;
    l.type = NkLightType::NK_DIRECTIONAL;
    l.direction = { -0.35f, -0.95f, -0.45f };
    l.color = { 1.0f, 0.98f, 0.94f };
    l.intensity = 2.8f;
    l.castShadow = false;
    return l;
}

int nkmain(const NkEntryState&) {
    const float distanceRefMm = 750.0f;
    const float hauteurLettreMm = distanceRefMm / 57.0f;
    const float hauteurLettreM = hauteurLettreMm / 1000.0f;

    const std::vector<std::string> lignes = {
        "SALLE B - ATELIER VR",
        "Distance confort : 0,75 m a 3 m",
        "Appuyez sur A pour continuer"
    };
    size_t totalCaracteres = 0;
    for (size_t i = 0; i < lignes.size(); ++i) {
        totalCaracteres += lignes[i].size();
    }

    int texW = 0;
    int texH = 0;
    float lettrePx = 0.0f;
    const std::string fichierTex = "panneau_exo8_tex.png";
    if (!GenererTexturePanneau(lignes, fichierTex, texW, texH, lettrePx)) {
        return 1;
    }

    const float hauteurPanneauM = hauteurLettreM * (static_cast<float>(texH) / lettrePx);
    const float largeurPanneauM = hauteurPanneauM * (static_cast<float>(texW) / static_cast<float>(texH));

    NkWindowConfig cfgFenetre;
    cfgFenetre.title = "Panneau VR - Chapitre 14 Exo 8";
    cfgFenetre.width = 960;
    cfgFenetre.height = 960;
    NkWindow fenetre(cfgFenetre);
    if (!fenetre.IsValid()) {
        return 1;
    }

    NkDeviceInitInfo devInit{};
    devInit.surface = fenetre.GetSurfaceDesc();
    devInit.width = fenetre.GetSize().x;
    devInit.height = fenetre.GetSize().y;
    NkIDevice* device = NkDeviceFactory::CreateAutoDetect(devInit);
    if (device == nullptr) {
        return 1;
    }

    NkRenderer* rEcran = NkRenderer::Create(device, NkRendererConfig::For2D(devInit.api, devInit.width, devInit.height));
    if (rEcran == nullptr || !rEcran->Initialize()) {
        NkDeviceFactory::Destroy(device);
        return 1;
    }

    NkOffscreenDesc od;
    od.width = OEIL_L;
    od.height = OEIL_H;
    od.hasDepth = true;
    od.hdr = false;
    od.colorFmt = NkGPUFormat::NK_RGBA8_UNORM;
    od.readable = true;
    od.readback = true;
    od.name = "Oeil_Gauche_Exo8";
    NkOffscreenTarget* cible = rEcran->CreateOffscreen(od);
    if (cible == nullptr) {
        NkRenderer::Destroy(rEcran);
        NkDeviceFactory::Destroy(device);
        return 1;
    }

    NkRendererConfig cfgSalle = NkRendererConfig::ForGame(devInit.api, OEIL_L, OEIL_H);
    cfgSalle.Disable(NK_SS_RENDER2D);
    cfgSalle.Disable(NK_SS_TEXT);
    cfgSalle.Disable(NK_SS_OVERLAY);
    cfgSalle.Enable(NK_SS_OFFSCREEN);
    NkRenderer* rOeil = NkRenderer::Create(device, cfgSalle);
    if (rOeil == nullptr || !rOeil->Initialize()) {
        NkRenderer::Destroy(rEcran);
        NkDeviceFactory::Destroy(device);
        return 1;
    }
    rOeil->SetFinalColorTarget(rEcran->GetTextures()->GetRHIHandle(cible->GetColorResult()));
    rOeil->SetRenderSizeOverride(OEIL_L, OEIL_H);

    NkMeshSystem* meshes = rOeil->GetMeshSystem();
    const NkMeshHandle cube = meshes->GetCube();
    const NkMeshHandle plan = meshes->GetPlane();

    NkLoadOptions opts;
    opts.useClampEdge = true;
    NkTexHandle texPanneau = rOeil->GetTextures()->Load(NkString(fichierTex.c_str()), opts);
    NkMaterial* matPanneau = NkMaterial::Create(rOeil->GetMaterials(), NkMaterialType::NK_PBR_METALLIC);
    matPanneau->SetAlbedoMap(texPanneau);

    const float salleL = 6.0f;
    const float salleP = 8.0f;
    const float salleH = 3.0f;
    const float ep = 0.1f;
    const NkVec3f couleurMur = { 0.72f, 0.71f, 0.68f };
    const NkVec3f couleurPlafond = { 0.84f, 0.84f, 0.84f };

    std::vector<NkDrawCall3D> decor;
    NkDrawCall3D sol;
    sol.mesh = plan;
    sol.transform = NkMat4f::Translate({ 0.0f, 0.0f, 0.0f }) * NkMat4f::Scale({ salleL, 1.0f, salleP });
    sol.tint = { 0.42f, 0.39f, 0.35f };
    sol.castShadow = false;
    sol.aabb.min = { -salleL * 0.5f, -0.01f, -salleP * 0.5f };
    sol.aabb.max = { salleL * 0.5f, 0.01f, salleP * 0.5f };
    decor.push_back(sol);
    decor.push_back(Pave(cube, { 0.0f, salleH * 0.5f, -salleP * 0.5f }, { salleL, salleH, ep }, couleurMur, false));
    decor.push_back(Pave(cube, { 0.0f, salleH * 0.5f, salleP * 0.5f }, { salleL, salleH, ep }, couleurMur, false));
    decor.push_back(Pave(cube, { -salleL * 0.5f, salleH * 0.5f, 0.0f }, { ep, salleH, salleP }, couleurMur, false));
    decor.push_back(Pave(cube, { salleL * 0.5f, salleH * 0.5f, 0.0f }, { ep, salleH, salleP }, couleurMur, false));
    decor.push_back(Pave(cube, { 0.0f, salleH, 0.0f }, { salleL, ep, salleP }, couleurPlafond, false));

    const NkVec3f posPanneau = { 0.0f, 1.60f, -2.00f };
    NkDrawCall3D planche = Pave(cube, posPanneau, { largeurPanneauM, hauteurPanneauM, 0.02f }, { 1.0f, 1.0f, 1.0f }, false);
    planche.material = matPanneau->GetInstHandle();
    decor.push_back(planche);

    const float basPanneau = posPanneau.y - hauteurPanneauM * 0.5f;
    decor.push_back(Pave(cube, { posPanneau.x, basPanneau * 0.5f, posPanneau.z - 0.03f }, { 0.035f, basPanneau, 0.035f }, { 0.28f, 0.28f, 0.32f }, false));

    const float distances[3] = { 0.75f, 1.50f, 3.00f };
    const char* nomsCaptures[3] = { "a-75cm.png", "a-150cm.png", "a-300cm.png" };
    const char* dossierSortie = std::getenv("SORTIE_EXO8");
    const float demiIpd = 0.0315f;

    FILE* rapport = std::fopen("mesures_exo8.txt", "wb");
    if (rapport != nullptr) {
        std::fprintf(rapport, "distanceRefMm %.2f\n", distanceRefMm);
        std::fprintf(rapport, "hauteurLettreMm %.3f\n", hauteurLettreMm);
        std::fprintf(rapport, "caracteres %zu\n", totalCaracteres);
        std::fprintf(rapport, "texturePx %d %d lettrePx %.2f\n", texW, texH, lettrePx);
        std::fprintf(rapport, "panneauMm %.1f %.1f\n", largeurPanneauM * 1000.0f, hauteurPanneauM * 1000.0f);
        std::fprintf(rapport, "oeilPx %d %d fovY %.1f\n", OEIL_L, OEIL_H, FOV_Y_DEG);
    }

    const float tanDemiFov = std::tan((FOV_Y_DEG * 0.5f) * PI_RAD / 180.0f);
    int etape = 0;
    int sousImage = 0;
    bool tourne = true;

    while (tourne && fenetre.IsValid() && etape < 3) {
        NkEvent* ev = nullptr;
        while (NkEvents().PollEvent(ev)) {
            if (ev->As<NkWindowCloseEvent>() != nullptr) {
                tourne = false;
            }
        }
        if (!tourne) {
            break;
        }

        const float dist = distances[etape];
        const NkVec3f oeilGauche = { posPanneau.x - demiIpd, posPanneau.y, posPanneau.z + dist };

        if (rEcran->BeginFrame()) {
            NkICommandBuffer* cmd = rEcran->GetCmd();
            NkRender3D* r3d = rOeil->GetRender3D();
            rOeil->FlushGraphRebuilds();
            r3d->ResetFrame();
            if (auto* mc = rOeil->GetMaterialCollection()) {
                mc->Upload();
            }

            NkCamera3DData cd;
            cd.position = oeilGauche;
            cd.target = { oeilGauche.x, oeilGauche.y, posPanneau.z };
            cd.up = { 0.0f, 1.0f, 0.0f };
            cd.fovY = FOV_Y_DEG;
            cd.aspect = static_cast<float>(OEIL_L) / static_cast<float>(OEIL_H);
            cd.nearPlane = 0.05f;
            cd.farPlane = 50.0f;

            NkSceneContext sctx;
            sctx.camera = NkCamera3D(cd);
            sctx.time = static_cast<float>(etape * 10 + sousImage) / 60.0f;
            r3d->SetIBLStrength(0.35f);
            sctx.lights.PushBack(LumiereSalle());

            r3d->BeginScene(sctx);
            for (size_t i = 0; i < decor.size(); ++i) {
                r3d->Submit(decor[i]);
            }
            if (auto* graph = rOeil->GetRenderGraph()) {
                graph->Execute(cmd);
            }

            if (auto* r2d = rEcran->GetRender2D()) {
                r2d->DrawImage(cible->GetColorResult(), { 0.0f, 0.0f, static_cast<float>(devInit.width), static_cast<float>(devInit.height) });
            }

            rEcran->Present();
            rEcran->EndFrame();

            sousImage += 1;
            if (sousImage >= 8) {
                std::string chemin = nomsCaptures[etape];
                if (dossierSortie != nullptr && dossierSortie[0] != '\0') {
                    chemin = std::string(dossierSortie) + "/" + nomsCaptures[etape];
                }
                cible->Capture(chemin.c_str());

                const float hauteurVueM = 2.0f * dist * tanDemiFov;
                const float lettreProjPx = static_cast<float>(OEIL_H) * (hauteurLettreM / hauteurVueM);
                const float panneauProjPx = static_cast<float>(OEIL_H) * (hauteurPanneauM / hauteurVueM);
                const float angleDeg = (hauteurLettreM / dist) * (180.0f / PI_RAD);
                if (rapport != nullptr) {
                    std::fprintf(rapport, "etape %d distCm %.0f angleDeg %.3f lettreProjPx %.2f panneauProjPx %.1f fichier %s\n",
                        etape, dist * 100.0f, angleDeg, lettreProjPx, panneauProjPx, chemin.c_str());
                }
                etape += 1;
                sousImage = 0;
            }
        }
    }

    if (rapport != nullptr) {
        std::fclose(rapport);
    }

    NkRenderer::Destroy(rOeil);
    NkRenderer::Destroy(rEcran);
    NkDeviceFactory::Destroy(device);
    return 0;
}
