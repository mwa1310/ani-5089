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
#include "NKRenderer/Tools/Offscreen/NkOffscreenTarget.h"
#include "NKRenderer/Tools/Render2D/NkRender2D.h"
#include "NKRenderer/Core/NkTextureLibrary.h"
#include "NKImage/Core/NkImage.h"
#include "NKFont/NkFont.h"
#include "NKFont/Embedded/NkFontEmbedded.h"
#include "NKEvent/NkEventSystem.h"
#include "NKEvent/NkWindowEvent.h"
#include "NKEvent/NkKeyboardEvent.h"
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <thread>
#include <vector>

using namespace nkentseu;
using namespace nkentseu::renderer;

static const uint16_t PORT_BALISE = 7776;
static const uint16_t PORT_JEU_DEFAUT = 7777;
static const int64_t PERIODE_BALISE_MS = 1000;
static const int64_t PEREMPTION_HOTE_MS = 3000;
static const int ECRAN_L = 1024;
static const int ECRAN_H = 640;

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
struct PaquetBalise {
    char magie[4];
    uint16_t portJeu;
    uint16_t reserve;
    char nomHote[32];
};
#pragma pack(pop)

struct EntreeHote {
    std::string cle;
    std::string adresse;
    std::string nom;
    uint16_t portJeu = 0;
    int64_t dernierVuMs = 0;
};

static int64_t TempsMs() {
    const auto now = std::chrono::steady_clock::now().time_since_epoch();
    return std::chrono::duration_cast<std::chrono::milliseconds>(now).count();
}

static SocketId CreerSocketUdp(uint16_t port, bool autoriserBroadcast, bool partagerPort) {
    SocketId s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (s == SOCKET_INVALIDE) {
        return SOCKET_INVALIDE;
    }
    int oui = 1;
    if (partagerPort) {
        setsockopt(s, SOL_SOCKET, SO_REUSEADDR,
            reinterpret_cast<const char*>(&oui), sizeof(oui));
    }
    if (autoriserBroadcast) {
        setsockopt(s, SOL_SOCKET, SO_BROADCAST,
            reinterpret_cast<const char*>(&oui), sizeof(oui));
    }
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

static bool DiffuserBalise(SocketId s, const std::string& nomHote, uint16_t portJeu) {
    PaquetBalise pkt{};
    std::memcpy(pkt.magie, "VRBK", 4);
    pkt.portJeu = htons(portJeu);
    pkt.reserve = 0;
    std::snprintf(pkt.nomHote, sizeof(pkt.nomHote), "%s", nomHote.c_str());

    sockaddr_in dst{};
    dst.sin_family = AF_INET;
    dst.sin_port = htons(PORT_BALISE);
    dst.sin_addr.s_addr = htonl(INADDR_BROADCAST);
    const int envoye = sendto(s, reinterpret_cast<const char*>(&pkt),
        static_cast<int>(sizeof(pkt)), 0,
        reinterpret_cast<sockaddr*>(&dst), sizeof(dst));
    return envoye == static_cast<int>(sizeof(pkt));
}

static void LireBalises(SocketId s, std::vector<EntreeHote>& hotes, int64_t maintenantMs) {
    for (;;) {
        PaquetBalise pkt{};
        sockaddr_in src{};
        socklen_t srcLen = sizeof(src);
        const int recu = recvfrom(s, reinterpret_cast<char*>(&pkt),
            static_cast<int>(sizeof(pkt)), 0,
            reinterpret_cast<sockaddr*>(&src), &srcLen);
        if (recu != static_cast<int>(sizeof(pkt))) {
            break;
        }
        if (std::memcmp(pkt.magie, "VRBK", 4) != 0) {
            continue;
        }
        char ipTxt[INET_ADDRSTRLEN]{};
        inet_ntop(AF_INET, &src.sin_addr, ipTxt, sizeof(ipTxt));
        pkt.nomHote[sizeof(pkt.nomHote) - 1] = '\0';

        const std::string addrStr(ipTxt);
        const std::string nomStr(pkt.nomHote);
        const uint16_t portJeu = ntohs(pkt.portJeu);
        const std::string cle = addrStr + ":" + std::to_string(portJeu);

        bool trouve = false;
        for (size_t i = 0; i < hotes.size(); ++i) {
            if (hotes[i].cle == cle) {
                hotes[i].nom = nomStr;
                hotes[i].portJeu = portJeu;
                hotes[i].dernierVuMs = maintenantMs;
                trouve = true;
                break;
            }
        }
        if (!trouve) {
            EntreeHote e;
            e.cle = cle;
            e.adresse = addrStr;
            e.nom = nomStr;
            e.portJeu = portJeu;
            e.dernierVuMs = maintenantMs;
            hotes.push_back(e);
        }
    }
}

static size_t PurgerHotesExpires(std::vector<EntreeHote>& hotes, int64_t maintenantMs) {
    size_t retires = 0;
    std::vector<EntreeHote> actifs;
    for (size_t i = 0; i < hotes.size(); ++i) {
        const int64_t age = maintenantMs - hotes[i].dernierVuMs;
        if (age <= PEREMPTION_HOTE_MS) {
            actifs.push_back(hotes[i]);
        }
        else {
            retires += 1;
        }
    }
    hotes = actifs;
    return retires;
}

static void RepondrePingJeu(SocketId sockJeu, const std::string& monNom) {
    for (;;) {
        char buf[64]{};
        sockaddr_in src{};
        socklen_t slen = sizeof(src);
        const int n = recvfrom(sockJeu, buf, static_cast<int>(sizeof(buf) - 1), 0,
            reinterpret_cast<sockaddr*>(&src), &slen);
        if (n <= 0) {
            break;
        }
        if (std::strncmp(buf, "VRPING1", 7) == 0) {
            char rep[64]{};
            const int len = std::snprintf(rep, sizeof(rep), "VRPONG1 %s", monNom.c_str());
            sendto(sockJeu, rep, len, 0, reinterpret_cast<sockaddr*>(&src), slen);
        }
    }
}

static bool ParserAdressePort(const std::string& saisie, std::string& outIp, uint16_t& outPort) {
    const size_t sep = saisie.find(':');
    if (sep == std::string::npos) {
        outIp = saisie;
        outPort = PORT_JEU_DEFAUT;
    }
    else {
        outIp = saisie.substr(0, sep);
        const std::string pStr = saisie.substr(sep + 1);
        if (pStr.empty()) {
            return false;
        }
        const int pVal = std::atoi(pStr.c_str());
        if (pVal <= 0 || pVal > 65535) {
            return false;
        }
        outPort = static_cast<uint16_t>(pVal);
    }
    in_addr testAddr{};
    return inet_pton(AF_INET, outIp.c_str(), &testAddr) == 1;
}

static bool EnvoyerPingManuel(SocketId sockClient, const std::string& saisie, std::string& statut) {
    std::string ip;
    uint16_t port = PORT_JEU_DEFAUT;
    if (!ParserAdressePort(saisie, ip, port)) {
        statut = "Adresse invalide";
        return false;
    }
    sockaddr_in dst{};
    dst.sin_family = AF_INET;
    dst.sin_port = htons(port);
    inet_pton(AF_INET, ip.c_str(), &dst.sin_addr);

    const char ping[8] = "VRPING1";
    const int sent = sendto(sockClient, ping, 7, 0,
        reinterpret_cast<sockaddr*>(&dst), sizeof(dst));
    if (sent != 7) {
        statut = "Echec envoi vers " + ip + ":" + std::to_string(port);
        return false;
    }
    statut = "Attente reponse de " + ip + ":" + std::to_string(port);
    return true;
}

static bool LireReponsePing(SocketId sockClient, std::string& statut) {
    char rep[64]{};
    sockaddr_in src{};
    socklen_t slen = sizeof(src);
    const int n = recvfrom(sockClient, rep, static_cast<int>(sizeof(rep) - 1), 0,
        reinterpret_cast<sockaddr*>(&src), &slen);
    if (n > 0 && std::strncmp(rep, "VRPONG1", 7) == 0) {
        char ipTxt[INET_ADDRSTRLEN]{};
        inet_ntop(AF_INET, &src.sin_addr, ipTxt, sizeof(ipTxt));
        const uint16_t p = ntohs(src.sin_port);
        statut = std::string("Connecte a ") + ipTxt + ":" + std::to_string(p) +
            " (" + std::string(rep) + ")";
        return true;
    }
    return false;
}

static void RemplirRect(NkImage& img, int x0, int y0, int w, int h, math::NkColor c) {
    for (int y = y0; y < y0 + h; ++y) {
        for (int x = x0; x < x0 + w; ++x) {
            if (x >= 0 && y >= 0 && x < static_cast<int>(img.Width()) &&
                y < static_cast<int>(img.Height())) {
                img.SetPixel(x, y, c);
            }
        }
    }
}

static void CadreRect(NkImage& img, int x0, int y0, int w, int h, int ep, math::NkColor c) {
    RemplirRect(img, x0, y0, w, ep, c);
    RemplirRect(img, x0, y0 + h - ep, w, ep, c);
    RemplirRect(img, x0, y0, ep, h, c);
    RemplirRect(img, x0 + w - ep, y0, ep, h, c);
}

static void DessinerTexte(NkImage& img, NkFont* police, const nkft_uint8* px, int aw, int ah,
                          int xDebut, int yLigne, const std::string& texte, math::NkColor c) {
    const float base = static_cast<float>(yLigne) + police->ascent;
    float curseur = static_cast<float>(xDebut);
    for (size_t i = 0; i < texte.size(); ++i) {
        const unsigned char ch = static_cast<unsigned char>(texte[i]);
        if (ch >= 128) {
            continue;
        }
        const NkFontGlyph* g = police->FindGlyph(static_cast<NkFontCodepoint>(ch));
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
                    if (x < 0 || y < 0 || x >= static_cast<int>(img.Width()) ||
                        y >= static_cast<int>(img.Height())) {
                        continue;
                    }
                    const float fx = (static_cast<float>(x) + 0.5f - (curseur + g->x0)) /
                        (g->x1 - g->x0);
                    const float fy = (static_cast<float>(y) + 0.5f - (base + g->y0)) /
                        (g->y1 - g->y0);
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
                    const uint8 nr = static_cast<uint8>(
                        static_cast<float>(fond.r) * (1.0f - a) + static_cast<float>(c.r) * a);
                    const uint8 ng = static_cast<uint8>(
                        static_cast<float>(fond.g) * (1.0f - a) + static_cast<float>(c.g) * a);
                    const uint8 nb = static_cast<uint8>(
                        static_cast<float>(fond.b) * (1.0f - a) + static_cast<float>(c.b) * a);
                    img.SetPixel(x, y, math::NkColor(nr, ng, nb, 255));
                }
            }
        }
        curseur += g->advanceX;
    }
}

static void RendreImageUi(const std::string& fichierPng, const std::string& monNom,
                          uint16_t monPortJeu, const std::vector<EntreeHote>& hotes,
                          int64_t nowMs, size_t totalPurges, const std::string& saisie,
                          const std::string& statut, bool connecte) {
    NkFontAtlas atlas;
    NkFontEmbedded::AddToAtlas(atlas, NkEmbeddedFontId::Inter, 26.0f);
    NkFont* police = atlas.fonts[0];
    nkft_uint8* px = nullptr;
    nkft_int32 aw = 0;
    nkft_int32 ah = 0;
    if (police == nullptr || !atlas.Build()) {
        return;
    }
    atlas.GetTexDataAsAlpha8(&px, &aw, &ah);
    if (px == nullptr || aw <= 0 || ah <= 0) {
        return;
    }

    NkImage img = NkImage::Create(ECRAN_L, ECRAN_H, 4, 0x101722FFu);
    const math::NkColor blanc(242, 246, 252, 255);
    const math::NkColor gris(175, 190, 210, 255);
    const math::NkColor cyan(88, 215, 245, 255);
    const math::NkColor vert(72, 218, 128, 255);
    const math::NkColor ambre(245, 196, 72, 255);
    const math::NkColor fondCarte(26, 36, 52, 255);
    const math::NkColor bordCarte(62, 86, 118, 255);
    const math::NkColor fondChamp(14, 21, 32, 255);

    char titre[128]{};
    std::snprintf(titre, sizeof(titre), "DECOUVERTE UDP (%s - port jeu %u)",
        monNom.c_str(), static_cast<unsigned>(monPortJeu));
    DessinerTexte(img, police, px, aw, ah, 40, 28, titre, blanc);
    DessinerTexte(img, police, px, aw, ah, 40, 64,
        "Diffusion 255.255.255.255:7776 (1 Hz) | Peremption : 3000 ms", gris);

    RemplirRect(img, 40, 110, 944, 230, fondCarte);
    CadreRect(img, 40, 110, 944, 230, 2, bordCarte);
    char enteteListe[128]{};
    std::snprintf(enteteListe, sizeof(enteteListe),
        "Hotes visibles par balise (%zu actifs, %zu retires) :", hotes.size(), totalPurges);
    DessinerTexte(img, police, px, aw, ah, 60, 126, enteteListe, cyan);

    for (size_t i = 0; i < hotes.size() && i < 4; ++i) {
        char ligne[160]{};
        const int64_t age = nowMs - hotes[i].dernierVuMs;
        std::snprintf(ligne, sizeof(ligne), "hote : %s, port : %u, age : %lld ms (%s)",
            hotes[i].nom.c_str(), static_cast<unsigned>(hotes[i].portJeu),
            static_cast<long long>(age), hotes[i].adresse.c_str());
        DessinerTexte(img, police, px, aw, ah, 72, 170 + static_cast<int>(i) * 38, ligne, blanc);
    }

    RemplirRect(img, 40, 370, 944, 220, fondCarte);
    CadreRect(img, 40, 370, 944, 220, 2, cyan);
    DessinerTexte(img, police, px, aw, ah, 60, 388,
        "Saisie manuelle de secours (IP:port puis Entree) :", blanc);
    RemplirRect(img, 60, 434, 620, 52, fondChamp);
    CadreRect(img, 60, 434, 620, 52, 2, cyan);
    DessinerTexte(img, police, px, aw, ah, 76, 446, saisie + "_", blanc);
    RemplirRect(img, 704, 434, 250, 52, math::NkColor(28, 128, 80, 255));
    DessinerTexte(img, police, px, aw, ah, 756, 446, "CONNECTER", blanc);
    DessinerTexte(img, police, px, aw, ah, 60, 514, "Statut : " + statut,
        connecte ? vert : ambre);

    img.SavePNG(fichierPng.c_str());
}

int nkmain(const NkEntryState&) {
#ifdef _WIN32
    WSADATA wsa{};
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        return 1;
    }
#endif

    std::string monNom = "machine-a";
    const char* envNom = std::getenv("NOM_HOTE");
    if (envNom != nullptr && envNom[0] != '\0') {
        monNom = envNom;
    }
    uint16_t monPortJeu = PORT_JEU_DEFAUT;
    const char* envPort = std::getenv("PORT_JEU");
    if (envPort != nullptr && envPort[0] != '\0') {
        monPortJeu = static_cast<uint16_t>(std::atoi(envPort));
    }
    int dureeMs = 0;
    const char* envDuree = std::getenv("DUREE_MS");
    if (envDuree != nullptr && envDuree[0] != '\0') {
        dureeMs = std::atoi(envDuree);
    }
    const char* envListe = std::getenv("FICHIER_LISTE");
    const char* envCapture = std::getenv("FICHIER_CAPTURE");
    const char* envDiag = std::getenv("FICHIER_DIAG");
    const char* envSaisie = std::getenv("SAISIE_MANUELLE");

    SocketId sockEcoute = CreerSocketUdp(PORT_BALISE, true, true);
    SocketId sockDiffusion = CreerSocketUdp(0, true, false);
    SocketId sockJeu = CreerSocketUdp(monPortJeu, false, false);
    SocketId sockClient = CreerSocketUdp(0, false, false);

    if (sockEcoute == SOCKET_INVALIDE || sockDiffusion == SOCKET_INVALIDE ||
        sockJeu == SOCKET_INVALIDE || sockClient == SOCKET_INVALIDE) {
        FermerSocket(sockEcoute);
        FermerSocket(sockDiffusion);
        FermerSocket(sockJeu);
        FermerSocket(sockClient);
#ifdef _WIN32
        WSACleanup();
#endif
        return 2;
    }

    const std::string titreFenetre = "Decouverte reseau - " + monNom;
    NkWindowConfig cfgFenetre;
    cfgFenetre.title = titreFenetre.c_str();
    cfgFenetre.width = ECRAN_L;
    cfgFenetre.height = ECRAN_H;
    NkWindow fenetre(cfgFenetre);
    if (!fenetre.IsValid()) {
        FermerSocket(sockEcoute);
        FermerSocket(sockDiffusion);
        FermerSocket(sockJeu);
        FermerSocket(sockClient);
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
        FermerSocket(sockDiffusion);
        FermerSocket(sockJeu);
        FermerSocket(sockClient);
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
        FermerSocket(sockDiffusion);
        FermerSocket(sockJeu);
        FermerSocket(sockClient);
#ifdef _WIN32
        WSACleanup();
#endif
        return 5;
    }

    NkOffscreenDesc od;
    od.width = ECRAN_L;
    od.height = ECRAN_H;
    od.hasDepth = false;
    od.hdr = false;
    od.colorFmt = NkGPUFormat::NK_RGBA8_UNORM;
    od.readable = true;
    od.readback = true;
    od.name = "Ui_Secours_Exo8";
    NkOffscreenTarget* cible = rEcran->CreateOffscreen(od);

    std::vector<EntreeHote> hotes;
    std::string saisieManuelle;
    std::string statut = "Saisir IP:port et presser Entree";
    bool connecte = false;
    bool listeEcrite = false;
    bool pingAutoEnvoye = false;
    bool captureFaite = false;
    size_t totalPurges = 0;
    size_t picHotes = 0;

    const int64_t debutMs = TempsMs();
    int64_t dernierEnvoiMs = debutMs - PERIODE_BALISE_MS;
    int64_t dernierRenduUiMs = 0;
    const std::string fichierUiTemp = "ui_exo8_" + monNom + ".png";
    NkLoadOptions opts;
    opts.useClampEdge = true;
    NkTexHandle texUi{};

    bool tourne = true;
    while (tourne && fenetre.IsValid()) {
        const int64_t now = TempsMs();
        bool uiSale = false;

        NkEvent* ev = nullptr;
        while (NkEvents().PollEvent(ev)) {
            if (ev->As<NkWindowCloseEvent>() != nullptr) {
                tourne = false;
            }
            if (auto* txt = ev->As<NkTextInputEvent>()) {
                if (txt->IsAscii() && txt->IsPrintable() && saisieManuelle.size() < 32) {
                    saisieManuelle += txt->GetUtf8();
                    uiSale = true;
                }
            }
            if (auto* kp = ev->As<NkKeyPressEvent>()) {
                if (kp->GetKey() == NkKey::NK_ESCAPE) {
                    tourne = false;
                }
                else if (kp->GetKey() == NkKey::NK_BACK && !saisieManuelle.empty()) {
                    saisieManuelle.pop_back();
                    uiSale = true;
                }
                else if (kp->GetKey() == NkKey::NK_ENTER && !saisieManuelle.empty()) {
                    EnvoyerPingManuel(sockClient, saisieManuelle, statut);
                    uiSale = true;
                }
            }
        }
        if (!tourne) {
            break;
        }

        if (now - dernierEnvoiMs >= PERIODE_BALISE_MS) {
            DiffuserBalise(sockDiffusion, monNom, monPortJeu);
            dernierEnvoiMs = now;
        }

        LireBalises(sockEcoute, hotes, now);
        const size_t purges = PurgerHotesExpires(hotes, now);
        if (purges > 0) {
            totalPurges += purges;
            uiSale = true;
        }
        if (hotes.size() > picHotes) {
            picHotes = hotes.size();
        }

        RepondrePingJeu(sockJeu, monNom);

        if (!pingAutoEnvoye && envSaisie != nullptr && envSaisie[0] != '\0' &&
            now - debutMs >= 1600) {
            saisieManuelle = envSaisie;
            EnvoyerPingManuel(sockClient, saisieManuelle, statut);
            pingAutoEnvoye = true;
            uiSale = true;
        }

        if (LireReponsePing(sockClient, statut)) {
            connecte = true;
            uiSale = true;
        }

        if (!listeEcrite && envListe != nullptr && envListe[0] != '\0' &&
            hotes.size() >= 2 && now - debutMs >= 1800) {
            FILE* fListe = std::fopen(envListe, "wb");
            if (fListe != nullptr) {
                for (size_t i = 0; i < hotes.size(); ++i) {
                    const int64_t age = now - hotes[i].dernierVuMs;
                    std::fprintf(fListe, "hote : %s, port : %u, age : %lld\n",
                        hotes[i].nom.c_str(), static_cast<unsigned>(hotes[i].portJeu),
                        static_cast<long long>(age));
                }
                std::fclose(fListe);
            }
            listeEcrite = true;
        }

        if (uiSale || now - dernierRenduUiMs >= 250) {
            RendreImageUi(fichierUiTemp, monNom, monPortJeu, hotes, now,
                totalPurges, saisieManuelle, statut, connecte);
            texUi = rEcran->GetTextures()->Load(NkString(fichierUiTemp.c_str()), opts);
            dernierRenduUiMs = now;
        }

        if (rEcran->BeginFrame()) {
            if (auto* r2d = rEcran->GetRender2D()) {
                r2d->DrawImage(texUi, { 0.0f, 0.0f,
                    static_cast<float>(devInit.width), static_cast<float>(devInit.height) });
            }
            rEcran->Present();
            rEcran->EndFrame();
        }

        if (!captureFaite && envCapture != nullptr && envCapture[0] != '\0' &&
            connecte && now - debutMs >= 2200) {
            RendreImageUi(envCapture, monNom, monPortJeu, hotes, now,
                totalPurges, saisieManuelle, statut, connecte);
            captureFaite = true;
        }

        if (dureeMs > 0 && now - debutMs >= dureeMs) {
            tourne = false;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }

    if (envDiag != nullptr && envDiag[0] != '\0') {
        const int64_t finMs = TempsMs();
        FILE* fDiag = std::fopen(envDiag, "wb");
        if (fDiag != nullptr) {
            std::fprintf(fDiag, "hote %s portBalise %u portJeu %u\n",
                monNom.c_str(), static_cast<unsigned>(PORT_BALISE),
                static_cast<unsigned>(monPortJeu));
            std::fprintf(fDiag, "picHotes %zu purges %zu restants %zu\n",
                picHotes, totalPurges, hotes.size());
            for (size_t i = 0; i < hotes.size(); ++i) {
                std::fprintf(fDiag, "restant %s %s port %u age %lld\n",
                    hotes[i].nom.c_str(), hotes[i].adresse.c_str(),
                    static_cast<unsigned>(hotes[i].portJeu),
                    static_cast<long long>(finMs - hotes[i].dernierVuMs));
            }
            std::fprintf(fDiag, "connecte %d statut %s\n", connecte ? 1 : 0, statut.c_str());
            std::fclose(fDiag);
        }
    }

    if (cible != nullptr) {
        cible->Shutdown();
    }
    NkRenderer::Destroy(rEcran);
    NkDeviceFactory::Destroy(device);
    FermerSocket(sockEcoute);
    FermerSocket(sockDiffusion);
    FermerSocket(sockJeu);
    FermerSocket(sockClient);
#ifdef _WIN32
    WSACleanup();
#endif
    return 0;
}
