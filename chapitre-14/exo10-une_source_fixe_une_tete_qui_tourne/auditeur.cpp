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
#include "NKAudio/NkAudio.h"
#include "NKEvent/NkEventSystem.h"
#include "NKEvent/NkWindowEvent.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

using namespace nkentseu;
using namespace nkentseu::renderer;
using namespace nkentseu::audio;

static const int CAPTURE_L = 1280;
static const int CAPTURE_H = 720;
static const float PI_RAD = 3.14159265f;

struct BoiteMur {
    NkVec3f min;
    NkVec3f max;
};

struct NiveauxAudio {
    double gauche = 0.0;
    double droite = 0.0;
};

static bool SegmentToucheBoite(const NkVec3f& a, const NkVec3f& b, const BoiteMur& m) {
    float tMin = 0.0f;
    float tMax = 1.0f;
    const float orig[3] = { a.x, a.y, a.z };
    const float dir[3] = { b.x - a.x, b.y - a.y, b.z - a.z };
    const float bMin[3] = { m.min.x, m.min.y, m.min.z };
    const float bMax[3] = { m.max.x, m.max.y, m.max.z };

    for (int i = 0; i < 3; ++i) {
        if (std::fabs(dir[i]) < 1e-6f) {
            if (orig[i] < bMin[i] || orig[i] > bMax[i]) {
                return false;
            }
        }
        else {
            float t1 = (bMin[i] - orig[i]) / dir[i];
            float t2 = (bMax[i] - orig[i]) / dir[i];
            if (t1 > t2) {
                const float tmp = t1;
                t1 = t2;
                t2 = tmp;
            }
            if (t1 > tMin) {
                tMin = t1;
            }
            if (t2 < tMax) {
                tMax = t2;
            }
            if (tMin > tMax) {
                return false;
            }
        }
    }
    return tMax >= 0.0f && tMin <= 1.0f;
}

static NiveauxAudio MesurerRms(AudioEngine& moteur) {
    const int totalTrames = 24000;
    const int bloc = 256;
    std::vector<float32> tampon(static_cast<size_t>(bloc * 2), 0.0f);
    for (int i = 0; i < 6; ++i) {
        moteur.RenderToBuffer(tampon.data(), bloc, 2);
    }
    double sommeG = 0.0;
    double sommeD = 0.0;
    int rendus = 0;
    while (rendus < totalTrames) {
        int n = bloc;
        if (totalTrames - rendus < n) {
            n = totalTrames - rendus;
        }
        moteur.RenderToBuffer(tampon.data(), n, 2);
        for (int i = 0; i < n; ++i) {
            const double g = static_cast<double>(tampon[2 * i]);
            const double d = static_cast<double>(tampon[2 * i + 1]);
            sommeG += g * g;
            sommeD += d * d;
        }
        rendus += n;
    }
    NiveauxAudio res;
    res.gauche = std::sqrt(sommeG / static_cast<double>(totalTrames));
    res.droite = std::sqrt(sommeD / static_cast<double>(totalTrames));
    return res;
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

static NkMat4f MatriceSegment(const NkVec3f& a, const NkVec3f& b, float epaisseur) {
    const NkVec3f diff = { b.x - a.x, b.y - a.y, b.z - a.z };
    const float longueur = std::sqrt(diff.x * diff.x + diff.y * diff.y + diff.z * diff.z);
    const NkVec3f milieu = { (a.x + b.x) * 0.5f, (a.y + b.y) * 0.5f, (a.z + b.z) * 0.5f };
    if (longueur <= 1e-5f) {
        return NkMat4f::Translate(milieu) * NkMat4f::Scale({ epaisseur, epaisseur, epaisseur });
    }
    const NkVec3f zAxe = Normaliser(diff);
    NkVec3f refHaut = { 0.0f, 1.0f, 0.0f };
    if (std::fabs(zAxe.y) > 0.95f) {
        refHaut = { 1.0f, 0.0f, 0.0f };
    }
    const NkVec3f xAxe = Normaliser(ProduitVectoriel(refHaut, zAxe));
    const NkVec3f yAxe = ProduitVectoriel(zAxe, xAxe);
    NkMat4f rot = NkMat4f::Identity();
    rot.data[0] = xAxe.x;
    rot.data[1] = xAxe.y;
    rot.data[2] = xAxe.z;
    rot.data[4] = yAxe.x;
    rot.data[5] = yAxe.y;
    rot.data[6] = yAxe.z;
    rot.data[8] = zAxe.x;
    rot.data[9] = zAxe.y;
    rot.data[10] = zAxe.z;
    return NkMat4f::Translate(milieu) * rot * NkMat4f::Scale({ epaisseur, epaisseur, longueur });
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

static NkDrawCall3D Rayon3D(NkMeshHandle mesh, const NkVec3f& a, const NkVec3f& b, float epaisseur, const NkVec3f& teinte) {
    NkDrawCall3D dc;
    dc.mesh = mesh;
    dc.transform = MatriceSegment(a, b, epaisseur);
    dc.tint = teinte;
    dc.castShadow = false;
    dc.aabb.min = { std::min(a.x, b.x) - 0.1f, std::min(a.y, b.y) - 0.1f, std::min(a.z, b.z) - 0.1f };
    dc.aabb.max = { std::max(a.x, b.x) + 0.1f, std::max(a.y, b.y) + 0.1f, std::max(a.z, b.z) + 0.1f };
    return dc;
}

static NkLightDesc LumiereSalle() {
    NkLightDesc l;
    l.type = NkLightType::NK_DIRECTIONAL;
    l.direction = { -0.40f, -0.90f, -0.35f };
    l.color = { 1.0f, 0.97f, 0.92f };
    l.intensity = 2.8f;
    l.castShadow = false;
    return l;
}

int nkmain(const NkEntryState&) {
    const char* dossierSortie = std::getenv("SORTIE_EXO10");
    auto CheminSortie = [&](const char* nom) -> std::string {
        if (dossierSortie != nullptr && dossierSortie[0] != '\0') {
            return std::string(dossierSortie) + "/" + nom;
        }
        return nom;
    };

    const NkVec3f decalageMonde = { 2.0f, 0.0f, -1.0f };
    const NkVec3f teteLocale = { 0.0f, 1.70f, 0.0f };
    const NkVec3f posAuditeur = {
        teteLocale.x + decalageMonde.x,
        teteLocale.y + decalageMonde.y,
        teteLocale.z + decalageMonde.z
    };
    const NkVec3f posSource = { posAuditeur.x + 1.50f, posAuditeur.y, posAuditeur.z };

    AudioEngineConfig cfgAudio;
    cfgAudio.backend = AudioBackendType::NULL_OUTPUT;
    cfgAudio.sampleRate = 48000;
    if (!AudioEngine::Instance().Initialize(cfgAudio)) {
        return 1;
    }
    AudioEngine& son = AudioEngine::Instance();

    AudioSample tonBase = AudioGenerator::GenerateTone(440.0f, 2.0f);
    AudioSample tonGrave = AudioGenerator::GenerateTone(220.0f, 2.0f);
    AudioSample tonAigu = AudioGenerator::GenerateTone(3200.0f, 2.0f);

    FILE* fPano = std::fopen(CheminSortie("panoramique.txt").c_str(), "wb");
    FILE* fDiag = std::fopen("mesures_exo10.txt", "wb");
    if (fDiag != nullptr) {
        std::fprintf(fDiag, "decalageMonde %.2f %.2f %.2f\n", decalageMonde.x, decalageMonde.y, decalageMonde.z);
        std::fprintf(fDiag, "auditeur %.2f %.2f %.2f\n", posAuditeur.x, posAuditeur.y, posAuditeur.z);
        std::fprintf(fDiag, "source %.2f %.2f %.2f\n", posSource.x, posSource.y, posSource.z);
    }

    for (int lacetDeg = 0; lacetDeg < 360; lacetDeg += 45) {
        const float rad = static_cast<float>(lacetDeg) * PI_RAD / 180.0f;
        const float fwdX = std::sin(rad);
        const float fwdY = 0.0f;
        const float fwdZ = -std::cos(rad);
        const float upX = 0.0f;
        const float upY = 1.0f;
        const float upZ = 0.0f;

        son.SetListenerPosition(posAuditeur.x, posAuditeur.y, posAuditeur.z);
        son.SetListenerOrientation(fwdX, fwdY, fwdZ, upX, upY, upZ);

        VoiceParams vp;
        vp.volume = 1.0f;
        vp.looping = true;
        vp.source3d.positional = true;
        vp.source3d.position[0] = posSource.x;
        vp.source3d.position[1] = posSource.y;
        vp.source3d.position[2] = posSource.z;
        vp.source3d.minDistance = 1.0f;
        vp.source3d.maxDistance = 15.0f;
        vp.source3d.attenuationModel = AttenuationModel::INVERSE;
        vp.source3d.occlusion = 0.0f;

        const AudioHandle h = son.Play(tonBase, vp);
        const NiveauxAudio n = MesurerRms(son);
        son.Stop(h);

        const int gMill = static_cast<int>(std::lround(n.gauche * 1000.0));
        const int dMill = static_cast<int>(std::lround(n.droite * 1000.0));
        if (fPano != nullptr) {
            std::fprintf(fPano, "lacet : %d, gauche : %d, droite : %d\n", lacetDeg, gMill, dMill);
        }
        if (fDiag != nullptr) {
            std::fprintf(fDiag, "pano_avec_orient lacet %d g %d d %d\n", lacetDeg, gMill, dMill);
        }
    }

    son.SetListenerPosition(posAuditeur.x, posAuditeur.y, posAuditeur.z);
    son.SetListenerOrientation(0.0f, 0.0f, -1.0f, 0.0f, 1.0f, 0.0f);
    for (int lacetDeg = 0; lacetDeg < 360; lacetDeg += 90) {
        VoiceParams vp;
        vp.volume = 1.0f;
        vp.looping = true;
        vp.source3d.positional = true;
        vp.source3d.position[0] = posSource.x;
        vp.source3d.position[1] = posSource.y;
        vp.source3d.position[2] = posSource.z;
        vp.source3d.minDistance = 1.0f;
        vp.source3d.maxDistance = 15.0f;
        vp.source3d.attenuationModel = AttenuationModel::INVERSE;
        const AudioHandle h = son.Play(tonBase, vp);
        const NiveauxAudio n = MesurerRms(son);
        son.Stop(h);
        if (fDiag != nullptr) {
            std::fprintf(fDiag, "pano_sans_orient lacet %d g %d d %d\n", lacetDeg,
                static_cast<int>(std::lround(n.gauche * 1000.0)),
                static_cast<int>(std::lround(n.droite * 1000.0)));
        }
    }

    if (fPano != nullptr) {
        std::fclose(fPano);
    }

    const BoiteMur mur = {
        { posAuditeur.x + 0.68f, 0.0f, posAuditeur.z - 0.60f },
        { posAuditeur.x + 0.82f, 2.00f, posAuditeur.z + 0.60f }
    };

    const float decalagesZ[6] = { -1.20f, -0.75f, -0.35f, 0.00f, 0.55f, 1.05f };
    const float decalagesY[6] = { 0.00f, 0.00f, 0.00f, -0.25f, 0.20f, 0.00f };

    FILE* fOcc = std::fopen(CheminSortie("occlusion.txt").c_str(), "wb");
    for (int p = 0; p < 6; ++p) {
        const NkVec3f oAud = { posAuditeur.x, posAuditeur.y + decalagesY[p], posAuditeur.z + decalagesZ[p] };
        const NkVec3f oSrc = { posSource.x, posSource.y + decalagesY[p], posSource.z + decalagesZ[p] };

        const NkVec3f rCentreA = oAud;
        const NkVec3f rCentreB = oSrc;
        const NkVec3f rHautA = { oAud.x, oAud.y + 0.40f, oAud.z };
        const NkVec3f rHautB = { oSrc.x, oSrc.y + 0.40f, oSrc.z };
        const NkVec3f rCoteA = { oAud.x, oAud.y, oAud.z + 0.45f };
        const NkVec3f rCoteB = { oSrc.x, oSrc.y, oSrc.z + 0.45f };

        int bloques = 0;
        if (SegmentToucheBoite(rCentreA, rCentreB, mur)) {
            bloques += 1;
        }
        if (SegmentToucheBoite(rHautA, rHautB, mur)) {
            bloques += 1;
        }
        if (SegmentToucheBoite(rCoteA, rCoteB, mur)) {
            bloques += 1;
        }

        const int occlusionMill = (bloques * 1000) / 3;
        const int volumeMill = 1000 - occlusionMill;

        son.SetListenerPosition(oAud.x, oAud.y, oAud.z);
        son.SetListenerOrientation(1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f);

        VoiceParams vp;
        vp.volume = 1.0f;
        vp.looping = true;
        vp.source3d.positional = true;
        vp.source3d.position[0] = oSrc.x;
        vp.source3d.position[1] = oSrc.y;
        vp.source3d.position[2] = oSrc.z;
        vp.source3d.minDistance = 1.0f;
        vp.source3d.maxDistance = 15.0f;
        vp.source3d.occlusion = static_cast<float>(occlusionMill) / 1000.0f;

        const AudioHandle hGrave = son.Play(tonGrave, vp);
        const NiveauxAudio ng = MesurerRms(son);
        son.Stop(hGrave);

        const AudioHandle hAigu = son.Play(tonAigu, vp);
        const NiveauxAudio na = MesurerRms(son);
        son.Stop(hAigu);

        if (fOcc != nullptr) {
            std::fprintf(fOcc, "position : %d, bloques : %d, occlusion : %d, volume : %d\n",
                p + 1, bloques, occlusionMill, volumeMill);
        }
        if (fDiag != nullptr) {
            std::fprintf(fDiag, "occ pos %d bloques %d occ %d vol %d rms220 %.4f rms3200 %.4f\n",
                p + 1, bloques, occlusionMill, volumeMill, ng.droite, na.droite);
        }
    }

    if (fOcc != nullptr) {
        std::fclose(fOcc);
    }
    if (fDiag != nullptr) {
        std::fclose(fDiag);
    }

    son.Shutdown();
    AudioLoader::Free(tonBase);
    AudioLoader::Free(tonGrave);
    AudioLoader::Free(tonAigu);

    NkWindowConfig cfgFenetre;
    cfgFenetre.title = "Auditeur et occlusion - Chapitre 14 Exo 10";
    cfgFenetre.width = CAPTURE_L;
    cfgFenetre.height = CAPTURE_H;
    NkWindow fenetre(cfgFenetre);
    if (!fenetre.IsValid()) {
        return 2;
    }

    NkDeviceInitInfo devInit{};
    devInit.surface = fenetre.GetSurfaceDesc();
    devInit.width = fenetre.GetSize().x;
    devInit.height = fenetre.GetSize().y;
    NkIDevice* device = NkDeviceFactory::CreateAutoDetect(devInit);
    if (device == nullptr) {
        return 3;
    }

    NkRenderer* rEcran = NkRenderer::Create(device, NkRendererConfig::For2D(devInit.api, devInit.width, devInit.height));
    if (rEcran == nullptr || !rEcran->Initialize()) {
        NkDeviceFactory::Destroy(device);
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
    od.name = "Capture_Exo10";
    NkOffscreenTarget* cible = rEcran->CreateOffscreen(od);
    if (cible == nullptr) {
        NkRenderer::Destroy(rEcran);
        NkDeviceFactory::Destroy(device);
        return 5;
    }

    NkRendererConfig cfgSalle = NkRendererConfig::ForGame(devInit.api, CAPTURE_L, CAPTURE_H);
    cfgSalle.Disable(NK_SS_RENDER2D);
    cfgSalle.Disable(NK_SS_TEXT);
    cfgSalle.Disable(NK_SS_OVERLAY);
    cfgSalle.Enable(NK_SS_OFFSCREEN);
    NkRenderer* rScene = NkRenderer::Create(device, cfgSalle);
    if (rScene == nullptr || !rScene->Initialize()) {
        NkRenderer::Destroy(rEcran);
        NkDeviceFactory::Destroy(device);
        return 6;
    }
    rScene->SetFinalColorTarget(rEcran->GetTextures()->GetRHIHandle(cible->GetColorResult()));
    rScene->SetRenderSizeOverride(CAPTURE_L, CAPTURE_H);

    NkMeshSystem* meshes = rScene->GetMeshSystem();
    const NkMeshHandle cube = meshes->GetCube();
    const NkMeshHandle plan = meshes->GetPlane();

    const NkVec3f centreScene = { (posAuditeur.x + posSource.x) * 0.5f, 1.25f, posAuditeur.z };

    std::vector<NkDrawCall3D> objets;
    NkDrawCall3D sol;
    sol.mesh = plan;
    sol.transform = NkMat4f::Translate({ centreScene.x, 0.0f, centreScene.z }) * NkMat4f::Scale({ 8.0f, 1.0f, 8.0f });
    sol.tint = { 0.42f, 0.40f, 0.36f };
    sol.castShadow = false;
    sol.aabb.min = { centreScene.x - 4.0f, -0.01f, centreScene.z - 4.0f };
    sol.aabb.max = { centreScene.x + 4.0f, 0.01f, centreScene.z + 4.0f };
    objets.push_back(sol);

    objets.push_back(Pave(cube, { centreScene.x, 1.8f, centreScene.z - 3.5f }, { 8.0f, 3.6f, 0.1f }, { 0.74f, 0.73f, 0.70f }));

    const NkVec3f centreMur = {
        (mur.min.x + mur.max.x) * 0.5f,
        (mur.min.y + mur.max.y) * 0.5f,
        (mur.min.z + mur.max.z) * 0.5f
    };
    const NkVec3f tailleMur = {
        mur.max.x - mur.min.x,
        mur.max.y - mur.min.y,
        mur.max.z - mur.min.z
    };
    objets.push_back(Pave(cube, centreMur, tailleMur, { 0.56f, 0.38f, 0.28f }));

    const NkVec3f audVisu = { posAuditeur.x, posAuditeur.y, posAuditeur.z + decalagesZ[2] };
    const NkVec3f srcVisu = { posSource.x, posSource.y, posSource.z + decalagesZ[2] };

    objets.push_back(Pave(cube, { audVisu.x, audVisu.y * 0.5f, audVisu.z }, { 0.14f, audVisu.y, 0.14f }, { 0.18f, 0.42f, 0.85f }));
    objets.push_back(Pave(cube, audVisu, { 0.24f, 0.24f, 0.24f }, { 0.20f, 0.55f, 0.96f }));
    objets.push_back(Pave(cube, { srcVisu.x, srcVisu.y * 0.5f, srcVisu.z }, { 0.08f, srcVisu.y, 0.08f }, { 0.45f, 0.45f, 0.48f }));
    objets.push_back(Pave(cube, srcVisu, { 0.24f, 0.24f, 0.24f }, { 0.96f, 0.62f, 0.14f }));

    const NkVec3f departRay[3] = {
        audVisu,
        { audVisu.x, audVisu.y + 0.40f, audVisu.z },
        { audVisu.x, audVisu.y, audVisu.z + 0.45f }
    };
    const NkVec3f finRay[3] = {
        srcVisu,
        { srcVisu.x, srcVisu.y + 0.40f, srcVisu.z },
        { srcVisu.x, srcVisu.y, srcVisu.z + 0.45f }
    };
    for (int r = 0; r < 3; ++r) {
        const bool coupe = SegmentToucheBoite(departRay[r], finRay[r], mur);
        NkVec3f teinte = { 0.15f, 0.85f, 0.30f };
        if (coupe) {
            teinte = { 0.92f, 0.20f, 0.18f };
        }
        objets.push_back(Rayon3D(cube, departRay[r], finRay[r], 0.022f, teinte));
    }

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
            NkRender3D* r3d = rScene->GetRender3D();
            rScene->FlushGraphRebuilds();
            r3d->ResetFrame();
            if (auto* mc = rScene->GetMaterialCollection()) {
                mc->Upload();
            }

            NkCamera3DData cd;
            cd.position = { centreScene.x - 0.35f, 2.55f, centreScene.z + 2.65f };
            cd.target = { centreScene.x, 1.45f, centreScene.z - 0.10f };
            cd.up = { 0.0f, 1.0f, 0.0f };
            cd.fovY = 58.0f;
            cd.aspect = static_cast<float>(CAPTURE_L) / static_cast<float>(CAPTURE_H);
            cd.nearPlane = 0.05f;
            cd.farPlane = 50.0f;

            NkSceneContext sctx;
            sctx.camera = NkCamera3D(cd);
            sctx.time = static_cast<float>(frame) / 60.0f;
            r3d->SetIBLStrength(0.35f);
            sctx.lights.PushBack(LumiereSalle());

            r3d->BeginScene(sctx);
            for (size_t i = 0; i < objets.size(); ++i) {
                r3d->Submit(objets[i]);
            }
            if (auto* graph = rScene->GetRenderGraph()) {
                graph->Execute(cmd);
            }
            if (auto* r2d = rEcran->GetRender2D()) {
                r2d->DrawImage(cible->GetColorResult(), { 0.0f, 0.0f, static_cast<float>(devInit.width), static_cast<float>(devInit.height) });
            }

            rEcran->Present();
            rEcran->EndFrame();

            frame += 1;
            if (frame == 8) {
                cible->Capture(CheminSortie("avant.png").c_str());
            }
        }
    }

    NkRenderer::Destroy(rScene);
    NkRenderer::Destroy(rEcran);
    NkDeviceFactory::Destroy(device);
    return 0;
}
