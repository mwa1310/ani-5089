#include <cmath>
#include <cstdio>

struct Vec3 { float x, y, z; };
struct Mat4 { float m[16]; }; 

Mat4 identite() {
    Mat4 r = {};
    r.m[0] = r.m[5] = r.m[10] = r.m[15] = 1.0f;
    return r;
}

Mat4 translation(const Vec3& t) {
    Mat4 r = identite();
    r.m[3] = t.x; r.m[7] = t.y; r.m[11] = t.z;
    return r;
}

Mat4 rotationY(float degres) {
    float a = degres * 3.14159265358979f / 180.0f;
    float c = std::cos(a), s = std::sin(a);
    Mat4 r = identite();
    r.m[0] = c;  r.m[2] = s;
    r.m[8] = -s; r.m[10] = c;
    return r;
}

Mat4 produit(const Mat4& a, const Mat4& b) {
    Mat4 r = {};
    for (int l = 0; l < 4; ++l)
        for (int c = 0; c < 4; ++c)
            for (int k = 0; k < 4; ++k)
                r.m[4*l + c] += a.m[4*l + k] * b.m[4*k + c];
    return r;
}

Vec3 appliquer(const Mat4& a, const Vec3& p) {
    return {
        a.m[0]*p.x + a.m[1]*p.y + a.m[2]*p.z  + a.m[3],
        a.m[4]*p.x + a.m[5]*p.y + a.m[6]*p.z  + a.m[7],
        a.m[8]*p.x + a.m[9]*p.y + a.m[10]*p.z + a.m[11]
    };
}

float propre(float v) { return (std::fabs(v) < 0.00005f) ? 0.0f : v; }

int main() {
    Vec3 p = { 0.10f, 0.0f, 0.0f };         
    Vec3 avance = { 0.0f, 0.0f, -0.20f };   

    Mat4 R = rotationY(90.0f);              
    Mat4 T = translation(avance);

    Mat4 tr = produit(T, R);                
    Mat4 rt = produit(R, T);               

    Vec3 a = appliquer(tr, p);
    Vec3 b = appliquer(rt, p);

    Vec3 apresR = appliquer(R, p);
    Vec3 aVerif = appliquer(T, apresR);
    Vec3 apresT = appliquer(T, p);
    Vec3 bVerif = appliquer(R, apresT);

    std::printf("Point de depart : %.4f %.4f %.4f\n\n", p.x, p.y, p.z);
    std::printf("Je tourne, puis j'avance : %.4f %.4f %.4f   (matrice T * R)\n", propre(a.x), propre(a.y), propre(a.z));
    std::printf("  controle, R puis T pas a pas : %.4f %.4f %.4f\n", propre(aVerif.x), propre(aVerif.y), propre(aVerif.z));
    std::printf("J'avance, puis je tourne : %.4f %.4f %.4f   (matrice R * T)\n", propre(b.x), propre(b.y), propre(b.z));
    std::printf("  controle, T puis R pas a pas : %.4f %.4f %.4f\n\n", propre(bVerif.x), propre(bVerif.y), propre(bVerif.z));

    float dx = a.x - b.x, dz = a.z - b.z;
    std::printf("Distance entre les deux positions finales : %.4f m\n", std::sqrt(dx*dx + dz*dz));
    return 0;
}
