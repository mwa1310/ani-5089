#include <cmath>
#include <cstdio>

struct Vec3 {
    float x, y, z;
};

struct Quat {
    float x, y, z, w;
};

Quat multiply(const Quat& a, const Quat& b) {
    return {
        a.w*b.x + a.x*b.w + a.y*b.z - a.z*b.y,
        a.w*b.y - a.x*b.z + a.y*b.w + a.z*b.x,
        a.w*b.z + a.x*b.y - a.y*b.x + a.z*b.w,
        a.w*b.w - a.x*b.x - a.y*b.y - a.z*b.z
    };
}

Quat conjugue(const Quat& q) {
    return { -q.x, -q.y, -q.z, q.w };
}

Vec3 vitesseAngulaire(const Quat& q0, const Quat& q1, float dt, bool cheminCourt) {
    Quat dq = multiply(q1, conjugue(q0));

    if (cheminCourt && dq.w < 0.0f) {
        dq = { -dq.x, -dq.y, -dq.z, -dq.w };
    }

    float s = std::sqrt(dq.x*dq.x + dq.y*dq.y + dq.z*dq.z);
    if (s < 1e-9f) return { 0.0f, 0.0f, 0.0f };

    float angle = 2.0f * std::atan2(s, dq.w);
    float k = angle / (s * dt);
    return { dq.x * k, dq.y * k, dq.z * k };
}

float propre(float v) {
    return (std::fabs(v) < 0.00005f) ? 0.0f : v;
}

int main() {
    Quat q0, q1;
    float dt;

    int n = std::scanf("%f %f %f %f %f %f %f %f %f",
                        &q0.x, &q0.y, &q0.z, &q0.w,
                        &q1.x, &q1.y, &q1.z, &q1.w,
                        &dt);
    if (n != 9) {
        std::fprintf(stderr, "Entree invalide : attendu qx0 qy0 qz0 qw0 qx1 qy1 qz1 qw1 dt\n");
        return 1;
    }

    const float DEG = 180.0f / 3.14159265358979f;
    Vec3 avec = vitesseAngulaire(q0, q1, dt, true);
    Vec3 sans = vitesseAngulaire(q0, q1, dt, false);

    std::printf("Avec le chemin court : %.4f %.4f %.4f rad/s (%.1f deg/s sur y)\n",
                propre(avec.x), propre(avec.y), propre(avec.z), avec.y * DEG);
    std::printf("Sans le chemin court : %.4f %.4f %.4f rad/s (%.1f deg/s sur y)\n",
                propre(sans.x), propre(sans.y), propre(sans.z), sans.y * DEG);

    return 0;
}
