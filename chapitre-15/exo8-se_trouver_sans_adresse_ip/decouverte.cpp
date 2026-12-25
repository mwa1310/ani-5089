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
static const uint16_t PORT_JEU = 7777;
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

struct PaquetBalise {
    char magie[4];
    uint16_t portJeu;
    uint16_t reserve;
    char nomHote[32];
};

struct EntreeHote {
    std::string adresse;
    std::string nom;
    uint16_t portJeu = 0;
    int64_t dernierVuMs = 0;
};

static int64_t TempsMs() {
    const auto now = std::chrono::steady_clock::now().time_since_epoch();
    return std::chrono::duration_cast<std::chrono::milliseconds>(now).count();
}

static SocketId CreerSocketUdp(const char* ipLocale, uint16_t port, bool autoriserBroadcast) {
    SocketId s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (s == SOCKET_INVALIDE) {
        return SOCKET_INVALIDE;
    }
    int oui = 1;
    setsockopt(s, SOL_SOCKET, SO_REUSEADDR, reinterpret_cast<const char*>(&oui), sizeof(oui));
    if (autoriserBroadcast) {
        setsockopt(s, SOL_SOCKET, SO_BROADCAST, reinterpret_cast<const char*>(&oui), sizeof(oui));
    }
    if (!RendreNonBloquant(s)) {
        FermerSocket(s);
        return SOCKET_INVALIDE;
    }
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    if (ipLocale == nullptr || ipLocale[0] == '\0') {
        addr.sin_addr.s_addr = htonl(INADDR_ANY);
    }
    else {
        inet_pton(AF_INET, ipLocale, &addr.sin_addr);
    }
    if (bind(s, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) != 0) {
        FermerSocket(s);
        return SOCKET_INVALIDE;
    }
    return s;
}

static bool EnvoyerBalise(SocketId s, const char* ipCible, uint16_t portCible, const char* nomHote, uint16_t portJeu) {
    PaquetBalise pkt{};
    std::memcpy(pkt.magie, "VRBK", 4);
    pkt.portJeu = htons(portJeu);
    pkt.reserve = 0;
    std::snprintf(pkt.nomHote, sizeof(pkt.nomHote), "%s", nomHote);

    sockaddr_in dst{};
    dst.sin_family = AF_INET;
    dst.sin_port = htons(portCible);
    if (inet_pton(AF_INET, ipCible, &dst.sin_addr) != 1) {
        return false;
    }
    const int envoye = sendto(s, reinterpret_cast<const char*>(&pkt), static_cast<int>(sizeof(pkt)), 0,
        reinterpret_cast<sockaddr*>(&dst), sizeof(dst));
    return envoye == static_cast<int>(sizeof(pkt));
}

static void LireBalises(SocketId s, std::vector<EntreeHote>& hotes, int64_t maintenantMs) {
    for (;;) {
        PaquetBalise pkt{};
        sockaddr_in src{};
        socklen_t srcLen = sizeof(src);
        const int recu = recvfrom(s, reinterpret_cast<char*>(&pkt), static_cast<int>(sizeof(pkt)), 0,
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

        bool trouve = false;
        for (size_t i = 0; i < hotes.size(); ++i) {
            if (hotes[i].adresse == addrStr) {
                hotes[i].nom = nomStr;
                hotes[i].portJeu = portJeu;
                hotes[i].dernierVuMs = maintenantMs;
                trouve = true;
                break;
            }
        }
        if (!trouve) {
            EntreeHote e;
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

static bool ParserAdressePort(const std::string& saisie, std::string& outIp, uint16_t& outPort) {
    const size_t sep = saisie.find(':');
    if (sep == std::string::npos) {
        outIp = saisie;
        outPort = PORT_JEU;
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

static bool TesterConnexionManuelle(SocketId sockClientJeu, SocketId sockServeurJeu, const std::string& saisie, std::string& statut) {
    std::string ip;
    uint16_t port = PORT_JEU;
    if (!ParserAdressePort(saisie, ip, port)) {
        statut = "Adresse invalide : " + saisie;
        return false;
    }
    sockaddr_in dst{};
    dst.sin_family = AF_INET;
    dst.sin_port = htons(port);
    inet_pton(AF_INET, ip.c_str(), &dst.sin_addr);

    const char ping[8] = "VRPING1";
    const int sent = sendto(sockClientJeu, ping, 7, 0, reinterpret_cast<sockaddr*>(&dst), sizeof(dst));
    if (sent != 7) {
        statut = "Echec envoi vers " + ip + ":" + std::to_string(port);
        return false;
    }

    for (int essai = 0; essai < 25; ++essai) {
        char buf[32]{};
        sockaddr_in src{};
        socklen_t slen = sizeof(src);
        const int recuSrv = recvfrom(sockServeurJeu, buf, static_cast<int>(sizeof(buf) - 1), 0,
            reinterpret_cast<sockaddr*>(&src), &slen);
        if (recuSrv > 0 && std::strncmp(buf, "VRPING1", 7) == 0) {
            const char pong[8] = "VRPONG1";
            sendto(sockServeurJeu, pong, 7, 0, reinterpret_cast<sockaddr*>(&src), slen);
        }

        char rep[32]{};
        sockaddr_in repSrc{};
        socklen_t rlen = sizeof(repSrc);
        const int recuCli = recvfrom(sockClientJeu, rep, static_cast<int>(sizeof(rep) - 1), 0,
            reinterpret_cast<sockaddr*>(&repSrc), &rlen);
        if (recuCli > 0 && std::strncmp(rep, "VRPONG1", 7) == 0) {
            statut = "Connecte directement a " + ip + ":" + std::to_string(port) + " (reponse VRPONG1)";
            return true;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }

    statut = "Aucune reponse de " + ip + ":" + std::to_string(port);
    return false;
}

static void RemplirRect(NkImage& img, int x0, int y0, int w, int h, math::NkColor c) {
    for (int y = y0; y < y0 + h; ++y) {
        for (int x = x0; x < x0 + w; ++x) {
            if (x >= 0 && y >= 0 && x < static_cast<int>(img.Width()) && y < static_cast<int>(img.Height())) {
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
                          int xDebut, int yLigne, const std::string& texte, math::NkColor couleur) {
    const float base = static_cast<float>(yLigne) + police->ascent;
    float curseur = static_cast<float>(xDebut);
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
                    if (x < 0 || y < 0 || x >= static_cast<int>(img.Width()) || y >= static_cast<int>(img.Height())) {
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
                    const uint8 nr = static_cast<uint8>(static_cast<float>(fond.r) * (1.0f - a) + static_cast<float>(couleur.r) * a);
                    const uint8 ng = static_cast<uint8>(static_cast<float>(fond.g) * (1.0f - a) + static_cast<float>(couleur.g) * a);
                    const uint8 nb = static_cast<uint8>(static_cast<float>(fond.b) * (1.0f - a) + static_cast<float>(couleur.b) * a);
                    img.SetPixel(x, y, math::NkColor(nr, ng, nb, 255));
                }
            }
        }
        curseur += g->advanceX;
    }
}

static void ConstruireEcranSecours(const std::string& fichierPng,
                                   const std::vector<EntreeHote>& hotesAvantPurge,
                                   int64_t instantListeMs,
                                   const std::vector<EntreeHote>& hotesApresPurge,
                                   const std::string& saisieManuelle,
                                   const std::string& statutConnexion) {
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
    const math::NkColor fondCarte(26, 36, 52, 255);
    const math::NkColor bordCarte(62, 86, 118, 255);
    const math::NkColor fondChamp(14, 21, 32, 255);

    DessinerTexte(img, police, px, aw, ah, 40, 28, "DECOUVERTE RESEAU LOCAL ET SAISIE MANUELLE DE SECOURS", blanc);
    DessinerTexte(img, police, px, aw, ah, 40, 64, "Port balises UDP : 7776   |   Port jeu UDP : 7777   |   Peremption : 3000 ms", gris);

    RemplirRect(img, 40, 110, 944, 170, fondCarte);
    CadreRect(img, 40, 110, 944, 170, 2, bordCarte);
    DessinerTexte(img, police, px, aw, ah, 60, 124, "Hotes decouverts par balise (avant extinction de machine-b) :", cyan);
    for (size_t i = 0; i < hotesAvantPurge.size(); ++i) {
        char ligne[160]{};
        const int64_t age = instantListeMs - hotesAvantPurge[i].dernierVuMs;
        std::snprintf(ligne, sizeof(ligne), "hote : %s, port : %u, age : %lld ms   (%s)",
            hotesAvantPurge[i].nom.c_str(), static_cast<unsigned>(hotesAvantPurge[i].portJeu),
            static_cast<long long>(age), hotesAvantPurge[i].adresse.c_str());
        DessinerTexte(img, police, px, aw, ah, 72, 166 + static_cast<int>(i) * 38, ligne, blanc);
    }

    RemplirRect(img, 40, 300, 944, 100, fondCarte);
    CadreRect(img, 40, 300, 944, 100, 2, bordCarte);
    char resumePurge[160]{};
    std::snprintf(resumePurge, sizeof(resumePurge), "Apres silence > 3000 ms de machine-b : %zu hote(s) restant(s) dans la liste",
        hotesApresPurge.size());
    DessinerTexte(img, police, px, aw, ah, 60, 314, resumePurge, cyan);
    if (!hotesApresPurge.empty()) {
        std::string restant = "Hote encore actif : " + hotesApresPurge[0].nom + " (" + hotesApresPurge[0].adresse + ")";
        DessinerTexte(img, police, px, aw, ah, 72, 354, restant, blanc);
    }

    RemplirRect(img, 40, 420, 944, 185, fondCarte);
    CadreRect(img, 40, 420, 944, 185, 2, cyan);
    DessinerTexte(img, police, px, aw, ah, 60, 434, "Connexion directe de secours (saisie manuelle IP:port) :", blanc);
    RemplirRect(img, 60, 476, 620, 48, fondChamp);
    CadreRect(img, 60, 476, 620, 48, 2, cyan);
    DessinerTexte(img, police, px, aw, ah, 76, 486, saisieManuelle + "_", blanc);
    RemplirRect(img, 704, 476, 250, 48, math::NkColor(28, 128, 80, 255));
    DessinerTexte(img, police, px, aw, ah, 756, 486, "CONNECTER", blanc);
    DessinerTexte(img, police, px, aw, ah, 60, 546, "Statut : " + statutConnexion, vert);

    img.SavePNG(fichierPng.c_str());
}

int nkmain(const NkEntryState&) {
#ifdef _WIN32
    WSADATA wsa{};
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        return 1;
    }
#endif

    const char* dossierSortie = std::getenv("SORTIE_EXO8");
    auto CheminSortie = [&](const char* nom) -> std::string {
        if (dossierSortie != nullptr && dossierSortie[0] != '\0') {
            return std::string(dossierSortie) + "/" + nom;
        }
        return nom;
    };

    SocketId sockEcoute = CreerSocketUdp("127.0.0.1", PORT_BALISE, true);
    SocketId sockEmetteurA = CreerSocketUdp("127.0.0.1", 0, true);
    SocketId sockEmetteurB = CreerSocketUdp("127.0.0.2", 0, true);
    SocketId sockJeuServeur = CreerSocketUdp("127.0.0.1", PORT_JEU, false);
    SocketId sockJeuClient = CreerSocketUdp("127.0.0.2", 0, false);

    if (sockEcoute == SOCKET_INVALIDE || sockEmetteurA == SOCKET_INVALIDE ||
        sockEmetteurB == SOCKET_INVALIDE || sockJeuServeur == SOCKET_INVALIDE ||
        sockJeuClient == SOCKET_INVALIDE) {
        FermerSocket(sockEcoute);
        FermerSocket(sockEmetteurA);
        FermerSocket(sockEmetteurB);
        FermerSocket(sockJeuServeur);
        FermerSocket(sockJeuClient);
#ifdef _WIN32
        WSACleanup();
#endif
        return 2;
    }

    std::vector<EntreeHote> hotes;
    const int64_t debutMs = TempsMs();
    int64_t dernierEnvoiA = debutMs - PERIODE_BALISE_MS;
    int64_t dernierEnvoiB = debutMs - PERIODE_BALISE_MS + 250;

    std::vector<EntreeHote> hotesSnapshot;
    int64_t instantSnapshotMs = 0;
    bool snapshotFait = false;
    size_t totalRetires = 0;
    int envoisA = 0;
    int envoisB = 0;

    while (TempsMs() - debutMs < 5200) {
        const int64_t now = TempsMs();
        if (now - dernierEnvoiA >= PERIODE_BALISE_MS) {
            EnvoyerBalise(sockEmetteurA, "127.0.0.1", PORT_BALISE, "machine-a", PORT_JEU);
            dernierEnvoiA = now;
            envoisA += 1;
        }
        if (now - debutMs < 1600 && now - dernierEnvoiB >= PERIODE_BALISE_MS) {
            EnvoyerBalise(sockEmetteurB, "127.0.0.1", PORT_BALISE, "machine-b", PORT_JEU);
            dernierEnvoiB = now;
            envoisB += 1;
        }

        LireBalises(sockEcoute, hotes, now);
        totalRetires += PurgerHotesExpires(hotes, now);

        if (!snapshotFait && now - debutMs >= 1800 && hotes.size() >= 2) {
            hotesSnapshot = hotes;
            instantSnapshotMs = now;
            snapshotFait = true;
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }

    const int64_t finMs = TempsMs();
    LireBalises(sockEcoute, hotes, finMs);
    totalRetires += PurgerHotesExpires(hotes, finMs);

    FILE* fListe = std::fopen(CheminSortie("liste.txt").c_str(), "wb");
    if (fListe != nullptr) {
        for (size_t i = 0; i < hotesSnapshot.size(); ++i) {
            const int64_t age = instantSnapshotMs - hotesSnapshot[i].dernierVuMs;
            std::fprintf(fListe, "hote : %s, port : %u, age : %lld\n",
                hotesSnapshot[i].nom.c_str(), static_cast<unsigned>(hotesSnapshot[i].portJeu),
                static_cast<long long>(age));
        }
        std::fclose(fListe);
    }

    std::string saisieManuelle = "127.0.0.1:7777";
    const char* envSaisie = std::getenv("ADRESSE_SECOURS");
    if (envSaisie != nullptr && envSaisie[0] != '\0') {
        saisieManuelle = envSaisie;
    }
    std::string statutConnexion;
    const bool connexionOk = TesterConnexionManuelle(sockJeuClient, sockJeuServeur, saisieManuelle, statutConnexion);

    const std::string fichierSecours = CheminSortie("secours.png");
    ConstruireEcranSecours(fichierSecours, hotesSnapshot, instantSnapshotMs, hotes, saisieManuelle, statutConnexion);

    FILE* fDiag = std::fopen("mesures_ch15_exo8.txt", "wb");
    if (fDiag != nullptr) {
        std::fprintf(fDiag, "portBalise %u portJeu %u peremptionMs %lld\n",
            static_cast<unsigned>(PORT_BALISE), static_cast<unsigned>(PORT_JEU),
            static_cast<long long>(PEREMPTION_HOTE_MS));
        std::fprintf(fDiag, "envoisA %d envoisB %d\n", envoisA, envoisB);
        std::fprintf(fDiag, "hotesAvantPurge %zu\n", hotesSnapshot.size());
        for (size_t i = 0; i < hotesSnapshot.size(); ++i) {
            std::fprintf(fDiag, "avant %s %s port %u age %lld\n",
                hotesSnapshot[i].nom.c_str(), hotesSnapshot[i].adresse.c_str(),
                static_cast<unsigned>(hotesSnapshot[i].portJeu),
                static_cast<long long>(instantSnapshotMs - hotesSnapshot[i].dernierVuMs));
        }
        std::fprintf(fDiag, "retires %zu hotesApresPurge %zu\n", totalRetires, hotes.size());
        for (size_t i = 0; i < hotes.size(); ++i) {
            std::fprintf(fDiag, "apres %s %s age %lld\n",
                hotes[i].nom.c_str(), hotes[i].adresse.c_str(),
                static_cast<long long>(finMs - hotes[i].dernierVuMs));
        }
        std::fprintf(fDiag, "saisieManuelle %s ok %d statut %s\n",
            saisieManuelle.c_str(), connexionOk ? 1 : 0, statutConnexion.c_str());
        std::fclose(fDiag);
    }

    const bool interactif = (std::getenv("INTERACTIF") != nullptr);
    if (interactif) {
        NkWindowConfig cfgFenetre;
        cfgFenetre.title = "Decouverte reseau - Chapitre 15 Exo 8";
        cfgFenetre.width = ECRAN_L;
        cfgFenetre.height = ECRAN_H;
        NkWindow fenetre(cfgFenetre);
        if (fenetre.IsValid()) {
            NkDeviceInitInfo devInit{};
            devInit.surface = fenetre.GetSurfaceDesc();
            devInit.width = fenetre.GetSize().x;
            devInit.height = fenetre.GetSize().y;
            NkIDevice* device = NkDeviceFactory::CreateAutoDetect(devInit);
            NkRenderer* rEcran = nullptr;
            if (device != nullptr) {
                rEcran = NkRenderer::Create(device, NkRendererConfig::For2D(devInit.api, devInit.width, devInit.height));
            }
            if (rEcran != nullptr && rEcran->Initialize()) {
                NkLoadOptions opts;
                opts.useClampEdge = true;
                NkTexHandle texUi = rEcran->GetTextures()->Load(NkString(fichierSecours.c_str()), opts);
                bool tourne = true;
                while (tourne && fenetre.IsValid()) {
                    bool modifie = false;
                    NkEvent* ev = nullptr;
                    while (NkEvents().PollEvent(ev)) {
                        if (ev->As<NkWindowCloseEvent>() != nullptr) {
                            tourne = false;
                        }
                        if (auto* txt = ev->As<NkTextInputEvent>()) {
                            if (txt->IsAscii() && txt->IsPrintable() && saisieManuelle.size() < 32) {
                                saisieManuelle += txt->GetUtf8();
                                modifie = true;
                            }
                        }
                        if (auto* kp = ev->As<NkKeyPressEvent>()) {
                            if (kp->GetKey() == NkKey::NK_ESCAPE) {
                                tourne = false;
                            }
                            else if (kp->GetKey() == NkKey::NK_BACK && !saisieManuelle.empty()) {
                                saisieManuelle.pop_back();
                                modifie = true;
                            }
                            else if (kp->GetKey() == NkKey::NK_ENTER) {
                                TesterConnexionManuelle(sockJeuClient, sockJeuServeur, saisieManuelle, statutConnexion);
                                modifie = true;
                            }
                        }
                    }
                    if (modifie) {
                        ConstruireEcranSecours(fichierSecours, hotesSnapshot, instantSnapshotMs, hotes, saisieManuelle, statutConnexion);
                        texUi = rEcran->GetTextures()->Load(NkString(fichierSecours.c_str()), opts);
                    }
                    if (rEcran->BeginFrame()) {
                        if (auto* r2d = rEcran->GetRender2D()) {
                            r2d->DrawImage(texUi, { 0.0f, 0.0f, static_cast<float>(devInit.width), static_cast<float>(devInit.height) });
                        }
                        rEcran->Present();
                        rEcran->EndFrame();
                    }
                }
                NkRenderer::Destroy(rEcran);
            }
            if (device != nullptr) {
                NkDeviceFactory::Destroy(device);
            }
        }
    }

    FermerSocket(sockEcoute);
    FermerSocket(sockEmetteurA);
    FermerSocket(sockEmetteurB);
    FermerSocket(sockJeuServeur);
    FermerSocket(sockJeuClient);
#ifdef _WIN32
    WSACleanup();
#endif
    return 0;
}
