#include <cmath>
#include <cstdio>

struct Vec3 {
    float x, y, z;
};

float dot(const Vec3& a, const Vec3& b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

Vec3 Avant()  { return { 0.0f, 0.0f, -1.0f }; }
Vec3 Haut()   { return { 0.0f, 1.0f,  0.0f }; }
Vec3 Droite() { return { 1.0f, 0.0f,  0.0f }; }

float propre(float v) {
    return (std::fabs(v) < 0.00005f) ? 0.0f : v;
}

int main() {
    Vec3 p;
    if (std::scanf("%f %f %f", &p.x, &p.y, &p.z) != 3) {
        std::fprintf(stderr, "Entree invalide : attendu trois reels (x y z).\n");
        return 1;
    }

    std::printf("%.4f\n", propre(dot(p, Avant())));
    std::printf("%.4f\n", propre(dot(p, Haut())));
    std::printf("%.4f\n", propre(dot(p, Droite())));

    return 0;
}
