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
#include "NKXR/NKXR.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

using namespace nkentseu;
using namespace nkentseu::renderer;
using namespace nkentseu::xr;

static const int OEIL_L = 1280;
static const int OEIL_H = 1280;
static const float PI_RAD = 3.14159265f;

static NkVec3f Normaliser(const NkVec3f& v) {
    const float n = std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
    if (n <= 1e-6f) {
        return { 0.0f, 0.0f, -1.0f };
    }
    return { v.x / n, v.y / n, v.z / n };
}

static float ProduitScalaire(const NkVec3f& a, const NkVec3f& b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

static NkVec3f ProduitVectoriel(const NkVec3f& a, const NkVec3f& b) {
    return {
        a.y * b.z - a.z * b.y,
        a.z * b.x - a.x * b.z,
        a.x * b.y - a.y * b.x
    };
}

static NkQuatf QuatDepuisAxes(const NkVec3f& droite, const NkVec3f& haut, const NkVec3f& arriere) {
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

static NkQuatf OrienterVers(const NkVec3f& avantSouhaite, const NkVec3f& hautRef) {
    const NkVec3f arriere = Normaliser({ -avantSouhaite.x, -avantSouhaite.y, -avantSouhaite.z });
    const NkVec3f droite = Normaliser(ProduitVectoriel(hautRef, arriere));
    const NkVec3f haut = ProduitVectoriel(arriere, droite);
    return QuatDepuisAxes(droite, haut, arriere);
}

static NkDrawCall3D PavePose(NkMeshHandle mesh, const NkXrPose& pose, const NkVec3f& taille, const NkVec3f& teinte, bool ombre) {
    NkDrawCall3D dc;
    dc.mesh = mesh;
    dc.transform = pose.ToMat4() * NkMat4f::Scale(taille);
    dc.tint = teinte;
    dc.castShadow = ombre;
    const float demiDiag = 0.5f * std::sqrt(taille.x * taille.x + taille.y * taille.y + taille.z * taille.z) + 0.05f;
    dc.aabb.min = { pose.position.x - demiDiag, pose.position.y - demiDiag, pose.position.z - demiDiag };
    dc.aabb.max = { pose.position.x + demiDiag, pose.position.y + demiDiag, pose.position.z + demiDiag };
    return dc;
}

static NkDrawCall3D PaveSimple(NkMeshHandle mesh, const NkVec3f& centre, const NkVec3f& taille, const NkVec3f& teinte) {
    NkXrPose p;
    p.position = centre;
    return PavePose(mesh, p, taille, teinte, false);
}

static bool GenererTextureBouton(const std::string& texte, const std::string& fichier, uint32 fondRgba) {
    NkFontAtlas atlas;
    NkFontEmbedded::AddToAtlas(atlas, NkEmbeddedFontId::Inter, 42.0f);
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

    const int w = 280;
    const int h = 84;
    NkImage img = NkImage::Create(w, h, 4, fondRgba);

    float largeurTexte = 0.0f;
    for (size_t i = 0; i < texte.size(); ++i) {
        const unsigned char c = static_cast<unsigned char>(texte[i]);
        if (c >= 128) {
            continue;
        }
        const NkFontGlyph* g = police->FindGlyph(static_cast<NkFontCodepoint>(c));
        if (g != nullptr) {
            largeurTexte += g->advanceX;
        }
    }

    float curseur = (static_cast<float>(w) - largeurTexte) * 0.5f;
    const float hauteurLigne = police->ascent - police->descent;
    const float base = (static_cast<float>(h) - hauteurLigne) * 0.5f + police->ascent;

    for (size_t i = 0; i < texte.size(); ++i) {
        const unsigned char c = static_cast<unsigned char>(texte[i]);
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
                    if (x < 0 || y < 0 || x >= w || y >= h) {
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
                    const uint8 nr = static_cast<uint8>(static_cast<float>(fond.r) * (1.0f - a) + 250.0f * a);
                    const uint8 ng = static_cast<uint8>(static_cast<float>(fond.g) * (1.0f - a) + 252.0f * a);
                    const uint8 nb = static_cast<uint8>(static_cast<float>(fond.b) * (1.0f - a) + 255.0f * a);
                    img.SetPixel(x, y, math::NkColor(nr, ng, nb, 255));
                }
            }
        }
        curseur += g->advanceX;
    }

    NkImage pourCube = img.Copy();
    pourCube.FlipHorizontal();
    pourCube.SavePNG(fichier.c_str());
    return true;
}

static NkLightDesc LumiereSalle() {
    NkLightDesc l;
    l.type = NkLightType::NK_DIRECTIONAL;
    l.direction = { -0.35f, -0.90f, -0.45f };
    l.color = { 1.0f, 0.97f, 0.92f };
    l.intensity = 2.8f;
    l.castShadow = false;
    return l;
}

int nkmain(const NkEntryState&) {
    NkWindowConfig cfgFenetre;
    cfgFenetre.title = "Menu au poignet - Chapitre 14 Exo 9";
    cfgFenetre.width = 960;
    cfgFenetre.height = 960;
    NkWindow fenetre(cfgFenetre);
    if (!fenetre.IsValid()) {
        return 1;
    }

    NkXrSessionDesc xd;
    xd.window = &fenetre;
    NkXrApplyEnvOverrides(xd);
    NkXrSession* session = NkXrSession::Create(xd);
    if (session == nullptr) {
        return 2;
    }

    NkXrActionSet actions;
    const NkXrActionHandle actionPaumeGauche = actions.CreateAction({ "paume_gauche", NkXrActionType::NK_XR_ACTION_POSE, NkXrActionUsage::NK_XR_USAGE_GRIP_POSE_LEFT });
    const NkXrActionHandle actionViseeDroite = actions.CreateAction({ "visee_droite", NkXrActionType::NK_XR_ACTION_POSE, NkXrActionUsage::NK_XR_USAGE_AIM_POSE });
    const NkXrActionHandle actionSelect = actions.CreateAction({ "select", NkXrActionType::NK_XR_ACTION_BOOL, NkXrActionUsage::NK_XR_USAGE_SELECT });
    session->AttachActionSet(actions);

    NkDeviceInitInfo devInit{};
    devInit.surface = fenetre.GetSurfaceDesc();
    devInit.width = fenetre.GetSize().x;
    devInit.height = fenetre.GetSize().y;
    NkIDevice* device = NkDeviceFactory::CreateAutoDetect(devInit);
    if (device == nullptr) {
        NkXrSession::Destroy(session);
        return 3;
    }

    NkRenderer* rEcran = NkRenderer::Create(device, NkRendererConfig::For2D(devInit.api, devInit.width, devInit.height));
    if (rEcran == nullptr || !rEcran->Initialize()) {
        NkXrSession::Destroy(session);
        NkDeviceFactory::Destroy(device);
        return 4;
    }

    NkOffscreenDesc od;
    od.width = OEIL_L;
    od.height = OEIL_H;
    od.hasDepth = true;
    od.hdr = false;
    od.colorFmt = NkGPUFormat::NK_RGBA8_UNORM;
    od.readable = true;
    od.readback = true;
    od.name = "Oeil_Gauche_Exo9";
    NkOffscreenTarget* cible = rEcran->CreateOffscreen(od);
    if (cible == nullptr) {
        NkRenderer::Destroy(rEcran);
        NkXrSession::Destroy(session);
        NkDeviceFactory::Destroy(device);
        return 5;
    }

    NkRendererConfig cfgSalle = NkRendererConfig::ForGame(devInit.api, OEIL_L, OEIL_H);
    cfgSalle.Disable(NK_SS_RENDER2D);
    cfgSalle.Disable(NK_SS_TEXT);
    cfgSalle.Disable(NK_SS_OVERLAY);
    cfgSalle.Enable(NK_SS_OFFSCREEN);
    NkRenderer* rOeil = NkRenderer::Create(device, cfgSalle);
    if (rOeil == nullptr || !rOeil->Initialize()) {
        NkRenderer::Destroy(rEcran);
        NkXrSession::Destroy(session);
        NkDeviceFactory::Destroy(device);
        return 6;
    }
    rOeil->SetFinalColorTarget(rEcran->GetTextures()->GetRHIHandle(cible->GetColorResult()));
    rOeil->SetRenderSizeOverride(OEIL_L, OEIL_H);

    const char* nomsBoutons[3] = { "CARTE", "OUTILS", "QUITTER" };
    const char* fichiersTexNormal[3] = { "btn_exo9_0.png", "btn_exo9_1.png", "btn_exo9_2.png" };
    const char* fichiersTexSurvol[3] = { "btn_exo9_0_hi.png", "btn_exo9_1_hi.png", "btn_exo9_2_hi.png" };

    NkLoadOptions opts;
    opts.useClampEdge = true;
    NkMaterial* matNormal[3] = { nullptr, nullptr, nullptr };
    NkMaterial* matSurvol[3] = { nullptr, nullptr, nullptr };
    for (int i = 0; i < 3; ++i) {
        GenererTextureBouton(nomsBoutons[i], fichiersTexNormal[i], 0x264468FFu);
        GenererTextureBouton(nomsBoutons[i], fichiersTexSurvol[i], 0x1B9955FFu);
        NkTexHandle tn = rOeil->GetTextures()->Load(NkString(fichiersTexNormal[i]), opts);
        NkTexHandle ts = rOeil->GetTextures()->Load(NkString(fichiersTexSurvol[i]), opts);
        matNormal[i] = NkMaterial::Create(rOeil->GetMaterials(), NkMaterialType::NK_PBR_METALLIC);
        matNormal[i]->SetAlbedoMap(tn);
        matSurvol[i] = NkMaterial::Create(rOeil->GetMaterials(), NkMaterialType::NK_PBR_METALLIC);
        matSurvol[i]->SetAlbedoMap(ts);
    }

    NkMeshSystem* meshes = rOeil->GetMeshSystem();
    const NkMeshHandle cube = meshes->GetCube();
    const NkMeshHandle plan = meshes->GetPlane();

    std::vector<NkDrawCall3D> decor;
    NkDrawCall3D sol;
    sol.mesh = plan;
    sol.transform = NkMat4f::Translate({ 0.0f, 0.0f, 0.0f }) * NkMat4f::Scale({ 6.0f, 1.0f, 8.0f });
    sol.tint = { 0.40f, 0.38f, 0.35f };
    sol.castShadow = false;
    sol.aabb.min = { -3.0f, -0.01f, -4.0f };
    sol.aabb.max = { 3.0f, 0.01f, 4.0f };
    decor.push_back(sol);
    decor.push_back(PaveSimple(cube, { 0.0f, 1.5f, -4.0f }, { 6.0f, 3.0f, 0.1f }, { 0.72f, 0.71f, 0.68f }));
    decor.push_back(PaveSimple(cube, { 0.0f, 1.5f, 4.0f }, { 6.0f, 3.0f, 0.1f }, { 0.72f, 0.71f, 0.68f }));
    decor.push_back(PaveSimple(cube, { -3.0f, 1.5f, 0.0f }, { 0.1f, 3.0f, 8.0f }, { 0.70f, 0.69f, 0.66f }));
    decor.push_back(PaveSimple(cube, { 3.0f, 1.5f, 0.0f }, { 0.1f, 3.0f, 8.0f }, { 0.70f, 0.69f, 0.66f }));
    decor.push_back(PaveSimple(cube, { 0.0f, 3.0f, 0.0f }, { 6.0f, 0.1f, 8.0f }, { 0.84f, 0.84f, 0.84f }));

    const float seuilScalaire = 0.55f;
    const float boutonLargeur = 0.18f;
    const float boutonHauteur = 0.052f;
    const float boutonEcart = 0.068f;
    const float panneauLargeur = 0.22f;
    const float panneauHauteur = 0.24f;
    const float rayonTolerant = 0.008f;

    const NkVec3f posTete = { 0.0f, 1.65f, 0.0f };
    const NkVec3f oeilGauche = { -0.0315f, 1.65f, 0.0f };
    const NkVec3f cibleRegard = { -0.05f, 1.44f, -0.55f };
    const NkVec3f dirRegard = Normaliser({ cibleRegard.x - posTete.x, cibleRegard.y - posTete.y, cibleRegard.z - posTete.z });

    const char* nomsCaptures[2] = { "ouvert.png", "range.png" };
    const char* dossierSortie = std::getenv("SORTIE_EXO9");

    FILE* rapport = std::fopen("mesures_exo9.txt", "wb");
    if (rapport != nullptr) {
        std::fprintf(rapport, "systemeXR %s\n", session->GetSystemInfo().systemName);
        std::fprintf(rapport, "seuilScalaire %.2f\n", seuilScalaire);
        std::fprintf(rapport, "boutonMm %.1f %.1f ecartMm %.1f toleranceMm %.1f\n",
            boutonLargeur * 1000.0f, boutonHauteur * 1000.0f, boutonEcart * 1000.0f, rayonTolerant * 1000.0f);
    }

    int etape = 0;
    int sousImage = 0;
    bool tourne = true;

    while (tourne && fenetre.IsValid() && etape < 2) {
        NkEvent* ev = nullptr;
        while (NkEvents().PollEvent(ev)) {
            if (ev->As<NkWindowCloseEvent>() != nullptr) {
                tourne = false;
            }
        }
        NkXrEvent xe;
        while (session->PollEvent(xe)) {
            if (xe.type == NkXrEventType::NK_XR_EVENT_STATE_CHANGED && xe.state == NkXrSessionState::NK_XR_STATE_READY) {
                session->Begin();
            }
        }
        if (!tourne) {
            break;
        }

        NkXrFrameState fs{};
        const bool xrImage = session->WaitFrame(fs);
        NkXrPose posePaumeXr{};
        NkXrPose poseViseeXr{};
        NkXrActionStateBool etatSelect{};
        if (xrImage) {
            session->BeginFrame();
            session->SyncActions();
            const NkXrSpace espaceStage(NkXrSpaceType::NK_XR_SPACE_STAGE);
            session->LocateActionPose(actionPaumeGauche, espaceStage, fs.predictedDisplayTime, posePaumeXr);
            session->LocateActionPose(actionViseeDroite, espaceStage, fs.predictedDisplayTime, poseViseeXr);
            session->GetActionStateBool(actionSelect, etatSelect);
        }

        NkXrPose posePaumeGauche = posePaumeXr;
        posePaumeGauche.position = { -0.18f, 1.38f, -0.52f };
        const NkVec3f versVisage = Normaliser({ posTete.x - posePaumeGauche.position.x, posTete.y - posePaumeGauche.position.y, posTete.z - posePaumeGauche.position.z });
        if (etape == 0) {
            const NkVec3f arrierePaume = versVisage;
            const NkVec3f droitePaume = Normaliser(ProduitVectoriel({ 0.0f, 1.0f, 0.0f }, arrierePaume));
            const NkVec3f hautPaume = ProduitVectoriel(arrierePaume, droitePaume);
            posePaumeGauche.orientation = QuatDepuisAxes(droitePaume, hautPaume, arrierePaume);
        }
        else {
            const NkVec3f arriereBaisse = Normaliser({ -0.35f, -0.82f, -0.45f });
            const NkVec3f droiteBaisse = Normaliser(ProduitVectoriel({ 0.0f, 1.0f, 0.0f }, arriereBaisse));
            const NkVec3f hautBaisse = ProduitVectoriel(arriereBaisse, droiteBaisse);
            posePaumeGauche.orientation = QuatDepuisAxes(droiteBaisse, hautBaisse, arriereBaisse);
        }

        const NkVec3f normalePaume = Normaliser(posePaumeGauche.orientation * NkVec3f(0.0f, 0.0f, 1.0f));
        const NkVec3f opposeRegard = { -dirRegard.x, -dirRegard.y, -dirRegard.z };
        const float scalaire = ProduitScalaire(normalePaume, opposeRegard);
        const bool menuVisible = (scalaire > seuilScalaire);

        NkXrPose decalageMenu;
        decalageMenu.position = { 0.0f, 0.145f, 0.025f };
        decalageMenu.orientation = NkQuatf::Identity();
        const NkXrPose poseMenu = posePaumeGauche * decalageMenu;

        NkXrPose poseViseeDroite = poseViseeXr;
        poseViseeDroite.position = { 0.24f, 1.34f, -0.36f };
        const NkVec3f cibleBoutonMilieu = poseMenu.position;
        const NkVec3f dirPointageSouhaite = Normaliser({ cibleBoutonMilieu.x - poseViseeDroite.position.x, cibleBoutonMilieu.y - poseViseeDroite.position.y, cibleBoutonMilieu.z - poseViseeDroite.position.z });
        poseViseeDroite.orientation = OrienterVers(dirPointageSouhaite, { 0.0f, 1.0f, 0.0f });

        const NkVec3f origineRayon = poseViseeDroite.position;
        const NkVec3f dirVisee = Normaliser(poseViseeDroite.orientation * NkVec3f(0.0f, 0.0f, -1.0f));

        float longueurRayon = 0.70f;
        int boutonSurvole = -1;
        bool impactTrouve = false;
        NkVec3f pointImpact = { origineRayon.x + dirVisee.x * longueurRayon, origineRayon.y + dirVisee.y * longueurRayon, origineRayon.z + dirVisee.z * longueurRayon };

        if (menuVisible) {
            const NkVec3f normaleMenu = Normaliser(poseMenu.orientation * NkVec3f(0.0f, 0.0f, 1.0f));
            const float denom = ProduitScalaire(dirVisee, normaleMenu);
            if (std::fabs(denom) > 1e-5f) {
                const NkVec3f delta = { poseMenu.position.x - origineRayon.x, poseMenu.position.y - origineRayon.y, poseMenu.position.z - origineRayon.z };
                const float t = ProduitScalaire(delta, normaleMenu) / denom;
                if (t > 0.05f && t < 2.5f) {
                    const NkVec3f impact = { origineRayon.x + dirVisee.x * t, origineRayon.y + dirVisee.y * t, origineRayon.z + dirVisee.z * t };
                    const NkVec3f local = poseMenu.Inverted().Transform(impact);
                    if (std::fabs(local.x) <= panneauLargeur * 0.5f + rayonTolerant && std::fabs(local.y) <= panneauHauteur * 0.5f + rayonTolerant) {
                        impactTrouve = true;
                        longueurRayon = t;
                        pointImpact = impact;
                        for (int b = 0; b < 3; ++b) {
                            const float cy = (1 - b) * boutonEcart;
                            if (std::fabs(local.x) <= boutonLargeur * 0.5f + rayonTolerant && std::fabs(local.y - cy) <= boutonHauteur * 0.5f + rayonTolerant) {
                                boutonSurvole = b;
                            }
                        }
                    }
                }
            }
        }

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
            cd.target = cibleRegard;
            cd.up = { 0.0f, 1.0f, 0.0f };
            cd.fovY = 72.0f;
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

            r3d->Submit(PavePose(cube, posePaumeGauche, { 0.09f, 0.08f, 0.028f }, { 0.78f, 0.62f, 0.50f }, false));
            NkXrPose decalageBracelet;
            decalageBracelet.position = { 0.0f, -0.055f, 0.0f };
            r3d->Submit(PavePose(cube, posePaumeGauche * decalageBracelet, { 0.068f, 0.032f, 0.038f }, { 0.16f, 0.18f, 0.22f }, false));

            r3d->Submit(PavePose(cube, poseViseeDroite, { 0.045f, 0.045f, 0.11f }, { 0.22f, 0.24f, 0.28f }, false));

            NkXrPose poseRayon;
            poseRayon.position = {
                origineRayon.x + dirVisee.x * (longueurRayon * 0.5f),
                origineRayon.y + dirVisee.y * (longueurRayon * 0.5f),
                origineRayon.z + dirVisee.z * (longueurRayon * 0.5f)
            };
            poseRayon.orientation = poseViseeDroite.orientation;
            r3d->Submit(PavePose(cube, poseRayon, { 0.005f, 0.005f, longueurRayon }, { 0.10f, 0.85f, 0.95f }, false));

            if (menuVisible) {
                r3d->Submit(PavePose(cube, poseMenu, { panneauLargeur, panneauHauteur, 0.012f }, { 0.10f, 0.13f, 0.18f }, false));
                for (int b = 0; b < 3; ++b) {
                    NkXrPose decalageBtn;
                    decalageBtn.position = { 0.0f, (1 - b) * boutonEcart, 0.010f };
                    const NkXrPose poseBtn = poseMenu * decalageBtn;
                    NkDrawCall3D dcBtn = PavePose(cube, poseBtn, { boutonLargeur, boutonHauteur, 0.008f }, { 1.0f, 1.0f, 1.0f }, false);
                    if (b == boutonSurvole) {
                        dcBtn.material = matSurvol[b]->GetInstHandle();
                    }
                    else {
                        dcBtn.material = matNormal[b]->GetInstHandle();
                    }
                    r3d->Submit(dcBtn);
                }
                if (impactTrouve) {
                    NkXrPose poseCurseur;
                    poseCurseur.position = {
                        pointImpact.x - dirVisee.x * 0.014f,
                        pointImpact.y - dirVisee.y * 0.014f,
                        pointImpact.z - dirVisee.z * 0.014f
                    };
                    poseCurseur.orientation = poseMenu.orientation;
                    r3d->Submit(PavePose(cube, poseCurseur, { 0.014f, 0.014f, 0.006f }, { 1.0f, 0.92f, 0.18f }, false));
                }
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

                const float distMenu = std::sqrt(
                    (poseMenu.position.x - posTete.x) * (poseMenu.position.x - posTete.x) +
                    (poseMenu.position.y - posTete.y) * (poseMenu.position.y - posTete.y) +
                    (poseMenu.position.z - posTete.z) * (poseMenu.position.z - posTete.z));
                const float angleBoutonDeg = (boutonHauteur / distMenu) * (180.0f / PI_RAD);
                const float angleLargeurDeg = (boutonLargeur / distMenu) * (180.0f / PI_RAD);
                if (rapport != nullptr) {
                    std::fprintf(rapport, "etape %d scalaire %.3f visible %d boutonSurvole %d impact %d distMenuM %.3f angleBtnDeg %.2f x %.2f fichier %s\n",
                        etape, scalaire, menuVisible ? 1 : 0, boutonSurvole, impactTrouve ? 1 : 0, distMenu, angleBoutonDeg, angleLargeurDeg, chemin.c_str());
                }
                etape += 1;
                sousImage = 0;
            }
        }

        if (xrImage) {
            NkXrFrameEndInfo fe;
            fe.displayTime = fs.predictedDisplayTime;
            session->EndFrame(fe);
        }
    }

    if (rapport != nullptr) {
        std::fclose(rapport);
    }

    NkRenderer::Destroy(rOeil);
    NkRenderer::Destroy(rEcran);
    NkXrSession::Destroy(session);
    NkDeviceFactory::Destroy(device);
    return 0;
}
