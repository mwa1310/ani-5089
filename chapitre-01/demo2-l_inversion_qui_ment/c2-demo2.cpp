#include <cmath>
#include <cstdio>

struct Mat4 { float m[16]; };  

Mat4 identite() {
    Mat4 r = {};
    r.m[0] = r.m[5] = r.m[10] = r.m[15] = 1.0f;
    return r;
}

Mat4 inversionGenerale(const Mat4& a, float* plusPetitPivot) {
    float t[4][8];
    for (int l = 0; l < 4; ++l)
        for (int c = 0; c < 4; ++c) {
            t[l][c] = a.m[4 * l + c];
            t[l][4 + c] = (l == c) ? 1.0f : 0.0f;
        }

    *plusPetitPivot = 1e30f;
    for (int c = 0; c < 4; ++c) {
        int p = c;
        for (int l = c + 1; l < 4; ++l)
            if (std::fabs(t[l][c]) > std::fabs(t[p][c])) p = l;
        float pivotAbs = std::fabs(t[p][c]);
        if (pivotAbs < *plusPetitPivot) *plusPetitPivot = pivotAbs;
        if (pivotAbs < 1e-8f) return identite();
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

void afficher(const char* titre, const Mat4& a) {
    std::printf("%s\n", titre);
    for (int l = 0; l < 4; ++l)
        std::printf("%8.4f %8.4f %8.4f %8.4f\n", a.m[4*l], a.m[4*l+1], a.m[4*l+2], a.m[4*l+3]);
}

int main() {
    Mat4 degeneree = {};
    degeneree.m[3] = 1.0f; degeneree.m[7] = 2.0f; degeneree.m[11] = 3.0f; degeneree.m[15] = 1.0f;

    afficher("Matrice passee a l'inversion :", degeneree);
    std::printf("Determinant : %.8f\n", determinant(degeneree));

    float pivot = 0.0f;
    Mat4 rendue = inversionGenerale(degeneree, &pivot);
    afficher("Matrice rendue :", rendue);

    bool estIdentite = true;
    Mat4 id = identite();
    for (int i = 0; i < 16; ++i) if (rendue.m[i] != id.m[i]) estIdentite = false;
    std::printf("Plus petit pivot rencontre : %.8f\n", pivot);
    std::printf("La matrice rendue est l'identite : %s\n", estIdentite ? "oui" : "non");

    Mat4 presque = degeneree;
    presque.m[0] = presque.m[5] = presque.m[10] = 1e-3f;
    float p2 = 0.0f;
    Mat4 r2 = inversionGenerale(presque, &p2);
    std::printf("\nMatrice presque degeneree (rotation = 0.001 fois l'identite) :\n");
    std::printf("Determinant : %.12f\n", determinant(presque));
    std::printf("Coefficient 0 de l'inverse : %.1f (identite aurait donne 1.0)\n", r2.m[0]);
    return 0;
}
