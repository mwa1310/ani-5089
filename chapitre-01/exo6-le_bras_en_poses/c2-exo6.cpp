#include <cmath>
#include <cstdio>

struct Vec3 {
    float x, y, z;
};

struct Quat {
    float x, y, z, w;
};

struct Pose {
    Vec3 position;
    Quat orientation;
};

Vec3 add(const Vec3& a, const Vec3& b) { return { a.x + b.x, a.y + b.y, a.z + b.z }; }
Vec3 sub(const Vec3& a, const Vec3& b) { return { a.x - b.x, a.y - b.y, a.z - b.z }; }
Vec3 scale(const Vec3& a, float s) { return { a.x * s,   a.y * s,   a.z * s }; }
float norme(const Vec3& a) { return std::sqrt(a.x * a.x + a.y * a.y + a.z * a.z); }
Vec3 cross(const Vec3& a, const Vec3& b) {
    return {
        a.y * b.z - a.z * b.y,
        a.z * b.x - a.x * b.z,
        a.x * b.y - a.y * b.x
    };
}

Vec3 rotate(const Quat& q, const Vec3& v) {
    Vec3 u = { q.x, q.y, q.z };
    Vec3 uxv = cross(u, v);
    Vec3 uxuxv = cross(u, uxv);
    return add(v, add(scale(uxv, 2.0f * q.w), scale(uxuxv, 2.0f)));
}

Quat multiply(const Quat& a, const Quat& b) {
    return {
        a.w*b.x + a.x*b.w + a.y*b.z - a.z*b.y,
        a.w*b.y - a.x*b.z + a.y*b.w + a.z*b.x,
        a.w*b.z + a.x*b.y - a.y*b.x + a.z*b.w,
        a.w*b.w - a.x*b.x - a.y*b.y - a.z*b.z
    };
}

Pose compose(const Pose& parent, const Pose& enfant) {
    Pose r;
    r.orientation = multiply(parent.orientation, enfant.orientation);
    r.position = add(rotate(parent.orientation, enfant.position), parent.position);
    return r;
}

Quat depuisAxeAngle(const Vec3& axe, float degres) {
    float moitie = degres * 3.14159265358979f / 360.0f;
    float s = std::sin(moitie);
    return { axe.x * s, axe.y * s, axe.z * s, std::cos(moitie) };
}

constexpr float LONGUEUR_BRAS = 0.30f;
constexpr float LONGUEUR_AVANT_BRAS = 0.25f;

struct Bras {
    Pose epaule;
    Pose coude;
    Pose main;    
};

struct Positions {
    Vec3 coude;
    Vec3 main;
};

Positions dansLeMonde(const Bras& b) {
    Pose coudeMonde = compose(b.epaule, b.coude);
    Pose mainMonde = compose(coudeMonde, b.main);
    return { coudeMonde.position, mainMonde.position };
}

void essai(const char* titre, const Vec3& axe, float degres, const Positions& repos) {
    Bras b;
    b.epaule = { {0.0f, 0.0f, 0.0f}, depuisAxeAngle(axe, degres) };
    b.coude = { {LONGUEUR_BRAS, 0.0f, 0.0f}, depuisAxeAngle({0.0f, 1.0f, 0.0f}, 90.0f) };
    b.main = { {LONGUEUR_AVANT_BRAS, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f, 1.0f} };

    Positions p = dansLeMonde(b);

    Vec3 attendu = rotate(b.epaule.orientation, repos.main);
    float ecart = norme(sub(p.main, attendu));

    std::printf("%s\n", titre);
    std::printf("Coude : %.4f %.4f %.4f\n", p.coude.x, p.coude.y, p.coude.z);
    std::printf("Main : %.4f %.4f %.4f\n", p.main.x, p.main.y, p.main.z);
    std::printf("Longueur epaule-coude : %.4f\n", norme(p.coude));
    std::printf("Longueur coude-main : %.4f\n", norme(sub(p.main, p.coude)));
    std::printf("Ecart main / main de repos tournee : %.8f\n\n", ecart);
}

int main() {
    Bras repos;
    repos.epaule = { {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f, 1.0f} };
    repos.coude = { {LONGUEUR_BRAS, 0.0f, 0.0f}, depuisAxeAngle({0.0f, 1.0f, 0.0f}, 90.0f) };
    repos.main = { {LONGUEUR_AVANT_BRAS, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f, 1.0f} };
    Positions p0 = dansLeMonde(repos);

    essai("Epaule immobile", {0.0f, 1.0f, 0.0f}, 0.0f, p0);
    essai("Epaule tournee de 90 degres autour de +y", {0.0f, 1.0f, 0.0f}, 90.0f, p0);
    essai("Epaule tournee de 90 degres autour de +x", {1.0f, 0.0f, 0.0f}, 90.0f, p0);
    essai("Epaule tournee de 35 degres autour de +z", {0.0f, 0.0f, 1.0f}, 35.0f, p0);

    return 0;
}
