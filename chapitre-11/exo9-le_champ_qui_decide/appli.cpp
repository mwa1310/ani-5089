#include "backend.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <vector>

namespace {

constexpr int kLargeur = 480;
constexpr int kHauteur = 270;

struct Couleur {
    std::uint8_t r;
    std::uint8_t g;
    std::uint8_t b;
};

void Rect(std::vector<Couleur>& img, int x0, int y0, int x1, int y1, Couleur c) {
    for (int y = std::max(0, y0); y < std::min(kHauteur, y1); ++y) {
        for (int x = std::max(0, x0); x < std::min(kLargeur, x1); ++x) {
            img[static_cast<std::size_t>(y * kLargeur + x)] = c;
        }
    }
}

// Cube dessiné
void Cube(std::vector<Couleur>& img, double mx, double my, double z, const PoseTete& p, Couleur c) {
    const double f = 220.0 / z;
    const double dx = (mx - p.x) - p.lacet * z;
    const double dy = my - p.y;
    const int cx = kLargeur / 2 + static_cast<int>(dx * f);
    const int cy = kHauteur / 2 - static_cast<int>(dy * f);
    const int demi = static_cast<int>(0.25 * f);
    Rect(img, cx - demi, cy - demi, cx + demi, cy + demi, c);
}

}  

int main() {
    DescSession desc;
    desc.backend = TypeBackend::Simulateur;

    bool replie = false;
    IBackend* backend = CreerBackend(desc, replie);

    std::vector<Couleur> image(static_cast<std::size_t>(kLargeur * kHauteur), Couleur{30, 30, 36});
    Rect(image, 0, kHauteur * 2 / 3, kLargeur, kHauteur, Couleur{115, 102, 90});

    PoseTete derniere{0.0, 0.0, 0.0};
    for (int trame = 1; trame <= 30; ++trame) {
        derniere = backend->Pose(trame);
    }

    Cube(image, -0.9, 1.4, 3.0, derniere, Couleur{200, 50, 50});
    Cube(image, 0.0, 1.5, 4.0, derniere, Couleur{220, 200, 60});
    Cube(image, 0.9, 1.4, 3.0, derniere, Couleur{60, 90, 210});

    std::printf("backend actif : %s, repli : %s\n", backend->Nom(), replie ? "oui" : "non");
    std::printf("pose a la trame 30 : x %.4f y %.4f lacet %.4f\n", derniere.x, derniere.y, derniere.lacet);

    if (FILE* f = std::fopen("capture.ppm", "wb")) {
        std::fprintf(f, "P6\n%d %d\n255\n", kLargeur, kHauteur);
        std::fwrite(image.data(), sizeof(Couleur), image.size(), f);
        std::fclose(f);
    }
    delete backend;
    return 0;
}
