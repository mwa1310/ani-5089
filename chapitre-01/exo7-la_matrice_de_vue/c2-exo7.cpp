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

struct Mat4 {
    float m[16];
};

Vec3 add(const Vec3& a, const Vec3& b) { return { a.x + b.x, a.y + b.y, a.z + b.z }; }
Vec3 scale(const Vec3& a, float s) { return { a.x * s,   a.y * s,   a.z * s }; }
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

Quat depuisAxeAngle(const Vec3& axe, float degres) {
    float n = std::sqrt(axe.x * axe.x + axe.y * axe.y + axe.z * axe.z);
    float moitie = degres * 3.14159265358979f / 360.0f;
    float s = std::sin(moitie) / n;
    return { axe.x * s, axe.y * s, axe.z * s, std::cos(moitie) };
}

Mat4 identite() {
    Mat4 r = {};
    r.m[0] = r.m[5] = r.m[10] = r.m[15] = 1.0f;
    return r;
}

Mat4 matriceDePose(const Pose& p) {
    float x = p.orientation.x, y = p.orientation.y, z = p.orientation.z, w = p.orientation.w;
    Mat4 r = {};
    r.m[0]  = w*w + x*x - y*y - z*z;  r.m[1]  = 2.0f * (x*y - w*z);     r.m[2]  = 2.0f * (x*z + w*y);     r.m[3]  = p.position.x;
    r.m[4]  = 2.0f * (x*y + w*z);     r.m[5]  = w*w - x*x + y*y - z*z;  r.m[6]  = 2.0f * (y*z - w*x);     r.m[7]  = p.position.y;
    r.m[8]  = 2.0f * (x*z - w*y);     r.m[9]  = 2.0f * (y*z + w*x);     r.m[10] = w*w - x*x - y*y + z*z;  r.m[11] = p.position.z;
    r.m[12] = 0.0f;                   r.m[13] = 0.0f;                   r.m[14] = 0.0f;                   r.m[15] = 1.0f;
    return r;
}

float determinant(const Mat4& a) {
    float t[4][4];
    for (int i = 0; i < 16; ++i) t[i / 4][i % 4] = a.m[i];
    float det = 1.0f;
    for (int c = 0; c < 4; ++c) {
        int p = c;
        for (int l = c + 1; l < 4; ++l)
            if (std::fabs(t[l][c]) > std::fabs(t[p][c])) p = l;
        if (t[p][c] == 0.0f) return 0.0f;
        if (p != c) {
            for (int k = 0; k < 4; ++k) { float tmp = t[p][k]; t[p][k] = t[c][k]; t[c][k] = tmp; }
            det = -det;
        }
        det *= t[c][c];
        for (int l = c + 1; l < 4; ++l) {
            float f = t[l][c] / t[c][c];
            for (int k = c; k < 4; ++k) t[l][k] -= f * t[c][k];
        }
    }
    return det;
}

Mat4 inversionGenerale(const Mat4& a) {
    float t[4][8];
    for (int l = 0; l < 4; ++l)
        for (int c = 0; c < 4; ++c) {
            t[l][c] = a.m[4 * l + c];
            t[l][4 + c] = (l == c) ? 1.0f : 0.0f;
        }

    for (int c = 0; c < 4; ++c) {
        int p = c;
        for (int l = c + 1; l < 4; ++l)
            if (std::fabs(t[l][c]) > std::fabs(t[p][c])) p = l;
        if (std::fabs(t[p][c]) < 1e-8f) return identite();
        if (p != c)
            for (int k = 0; k < 8; ++k) { float tmp = t[p][k]; t[p][k] = t[c][k]; t[c][k] = tmp; }

        float pivot = t[c][c];
        for (int k = 0; k < 8; ++k) t[c][k] /= pivot;
        for (int l = 0; l < 4; ++l) {
            if (l == c) continue;
            float f = t[l][c];
            for (int k = 0; k < 8; ++k) t[l][k] -= f * t[c][k];
        }
    }

    Mat4 r;
    for (int l = 0; l < 4; ++l)
        for (int c = 0; c < 4; ++c) r.m[4 * l + c] = t[l][4 + c];
    return r;
}

// Version directe 
Mat4 vueDirecte(const Pose& p) {
    Pose inv;
    inv.orientation = { -p.orientation.x, -p.orientation.y, -p.orientation.z, p.orientation.w };
    Vec3 t = rotate(inv.orientation, p.position);
    inv.position = { -t.x, -t.y, -t.z };
    return matriceDePose(inv);
}

void afficher(const char* titre, const Mat4& a) {
    std::printf("%s\n", titre);
    for (int l = 0; l < 4; ++l)
        std::printf("%9.6f %9.6f %9.6f %9.6f\n", a.m[4*l], a.m[4*l+1], a.m[4*l+2], a.m[4*l+3]);
}

void comparer(const char* titre, const Pose& p) {
    Mat4 g = inversionGenerale(matriceDePose(p));
    Mat4 d = vueDirecte(p);

    float pire = 0.0f;
    int nbAuDessus = 0;
    for (int i = 0; i < 16; ++i) {
        float e = std::fabs(g.m[i] - d.m[i]);
        if (e > pire) pire = e;
        if (e > 1e-6f) ++nbAuDessus;
    }

    std::printf("%s\n", titre);
    afficher("Inversion generale :", g);
    afficher("Construction directe :", d);
    std::printf("Ecart maximal sur les 16 coefficients : %.8f\n", pire);
    std::printf("Coefficients qui different de plus de 1e-6 : %d\n\n", nbAuDessus);
}

int main() {
    Pose a = { {1.0f, 2.0f, 3.0f}, depuisAxeAngle({0.0f, 1.0f, 0.0f}, 90.0f) };
    Pose b = { {-0.3f, 1.6f, 2.2f}, depuisAxeAngle({1.0f, 2.0f, 3.0f}, 70.0f) };

    comparer("Pose 1 : rotation 90 degres autour de +y, translation (1, 2, 3)", a);
    comparer("Pose 2 : rotation 70 degres autour de (1, 2, 3), translation (-0.3, 1.6, 2.2)", b);

    // Pose dégénérée
    Pose degeneree = { {1.0f, 2.0f, 3.0f}, {0.0f, 0.0f, 0.0f, 0.0f} };
    Mat4 m = matriceDePose(degeneree);
    afficher("Pose degeneree (quaternion 0 0 0 0, translation (1, 2, 3)), sa matrice :", m);
    std::printf("Determinant : %.8f\n", determinant(m));
    Mat4 rendue = inversionGenerale(m);
    afficher("Ce que rend l'inversion generale :", rendue);
    bool identiteRendue = true;
    Mat4 id = identite();
    for (int i = 0; i < 16; ++i) if (rendue.m[i] != id.m[i]) identiteRendue = false;
    std::printf("La matrice rendue est l'identite : %s\n", identiteRendue ? "oui" : "non");
    afficher("Pour comparaison, la construction directe sur la meme pose :", vueDirecte(degeneree));

    return 0;
}
