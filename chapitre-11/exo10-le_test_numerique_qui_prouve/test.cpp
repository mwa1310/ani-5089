#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

namespace {

constexpr int kTrames = 10;
constexpr int kHz = 72;
constexpr int kImages = 3;
constexpr double kPi = 3.14159265358979323846;
constexpr double kEcartPupilles = 0.064;

struct Trame {
    int numero;
    std::int64_t instantUs;
    int image;
};

struct PosteOeil {
    double x;
    double y;
    double z;
};

// Pose de tete scriptée
struct ScriptTete {
    double x(double t) const {
        return 0.04 * std::sin(2.0 * kPi * 0.5 * t);
    }
    double y(double t) const {
        return 1.70 + 0.02 * std::sin(2.0 * kPi * 0.7 * t);
    }
    double lacet(double t) const {
        return 0.35 * std::sin(2.0 * kPi * 0.8 * t);
    }
};

class SessionSansTete {
public:
    explicit SessionSansTete(bool rendreSurProcesseur)
        : logiciel_(rendreSurProcesseur) {
        if (logiciel_) {
            for (auto& image : images_) {
                image.assign(kLargeur * kHauteur, 0);
            }
        }
    }

    // Avance d'une trame 
    Trame Avancer() {
        ++numero_;
        Trame t;
        t.numero = numero_;
        t.instantUs = static_cast<std::int64_t>(numero_) * 1000000 / kHz;
        t.image = numero_ % kImages;
        return t;
    }

    PosteOeil OeilGauche(const Trame& t) const {
        const double s = static_cast<double>(t.instantUs) / 1.0e6;
        const double lacet = script_.lacet(s);
        PosteOeil p;
        p.x = script_.x(s) - 0.5 * kEcartPupilles * std::cos(lacet);
        p.y = script_.y(s);
        p.z = 0.5 * kEcartPupilles * std::sin(lacet);
        return p;
    }

    // Configuration "logiciel"
    void Rendre(const Trame& t, const PosteOeil& p) {
        if (!logiciel_) {
            return;
        }
        std::vector<std::uint8_t>& image = images_[static_cast<std::size_t>(t.image)];
        const int cx = static_cast<int>((p.x + 0.5) * kLargeur) % kLargeur;
        const int cy = static_cast<int>((p.y - 1.65) * kHauteur / 0.1);
        for (int dy = -1; dy <= 1; ++dy) {
            for (int dx = -1; dx <= 1; ++dx) {
                const int px = cx + dx;
                const int py = cy + dy;
                if (px >= 0 && px < kLargeur && py >= 0 && py < kHauteur) {
                    image[static_cast<std::size_t>(py * kLargeur + px)] = 255;
                }
            }
        }
    }

    int PixelsAllumes() const {
        int total = 0;
        for (const auto& image : images_) {
            for (std::uint8_t v : image) {
                total += (v != 0) ? 1 : 0;
            }
        }
        return total;
    }

private:
    static constexpr int kLargeur = 64;
    static constexpr int kHauteur = 36;
    bool logiciel_;
    int numero_ = 0;
    ScriptTete script_;
    std::array<std::vector<std::uint8_t>, kImages> images_;
};

long long EnMillieme(double metres) {
    return std::llround(metres * 1000.0);
}

int Relever(bool logiciel) {
    SessionSansTete session(logiciel);
    for (int i = 0; i < kTrames; ++i) {
        const Trame t = session.Avancer();
        const PosteOeil p = session.OeilGauche(t);
        session.Rendre(t, p);
        std::printf("trame : %d, instant : %lld, image : %d, x : %lld, y : %lld\n",
                    t.numero, static_cast<long long>(t.instantUs), t.image,
                    EnMillieme(p.x), EnMillieme(p.y));
    }
    if (logiciel) {
        std::fprintf(stderr, "pixels allumes dans l'anneau : %d\n", session.PixelsAllumes());
    }
    return 0;
}

struct Ligne {
    int trame;
    long long instant;
    long long image;
    long long x;
    long long y;
};

bool Lire(const char* chemin, std::vector<Ligne>& lignes) {
    FILE* f = std::fopen(chemin, "r");
    if (f == nullptr) {
        return false;
    }
    char texte[256];
    while (std::fgets(texte, sizeof(texte), f) != nullptr) {
        Ligne l;
        if (std::sscanf(texte, "trame : %d, instant : %lld, image : %lld, x : %lld, y : %lld",
                        &l.trame, &l.instant, &l.image, &l.x, &l.y) == 5) {
            lignes.push_back(l);
        }
    }
    std::fclose(f);
    return true;
}

long long Ecart(long long a, long long b) {
    return a > b ? a - b : b - a;
}

int Comparer(const char* a, const char* b) {
    std::vector<Ligne> la;
    std::vector<Ligne> lb;
    if (!Lire(a, la) || !Lire(b, lb)) {
        std::fprintf(stderr, "lecture impossible\n");
        return 1;
    }
    if (la.size() != lb.size()) {
        std::fprintf(stderr, "nombre de trames different : %zu contre %zu\n", la.size(), lb.size());
        return 1;
    }
    for (std::size_t i = 0; i < la.size(); ++i) {
        std::printf("trame : %d, ecart instant : %lld, ecart image : %lld, ecart x : %lld, ecart y : %lld\n",
                    la[i].trame, Ecart(la[i].instant, lb[i].instant), Ecart(la[i].image, lb[i].image),
                    Ecart(la[i].x, lb[i].x), Ecart(la[i].y, lb[i].y));
    }
    return 0;
}

}  

int main(int argc, char** argv) {
    if (argc == 2 && std::strcmp(argv[1], "sim") == 0) {
        return Relever(false);
    }
    if (argc == 2 && std::strcmp(argv[1], "logiciel") == 0) {
        return Relever(true);
    }
    if (argc == 4 && std::strcmp(argv[1], "comparer") == 0) {
        return Comparer(argv[2], argv[3]);
    }
    std::fprintf(stderr, "usage : programme sim | logiciel | comparer A.txt B.txt\n");
    return 2;
}
