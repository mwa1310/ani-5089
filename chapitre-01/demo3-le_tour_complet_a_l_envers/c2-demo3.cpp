#include <cmath>
#include <cstdio>

struct Vec3 { float x, y, z; };
struct Quat { float x, y, z, w; };

Quat multiply(const Quat& a, const Quat& b) {
    return {
        a.w*b.x + a.x*b.w + a.y*b.z - a.z*b.y,
        a.w*b.y - a.x*b.z + a.y*b.w + a.z*b.x,
        a.w*b.z + a.x*b.y - a.y*b.x + a.z*b.w,
        a.w*b.w - a.x*b.x - a.y*b.y - a.z*b.z
    };
}

Quat conjugue(const Quat& q) { return { -q.x, -q.y, -q.z, q.w }; }

Vec3 vitesseAngulaireSans(const Quat& q0, const Quat& q1, float dt) {
    Quat dq = multiply(q1, conjugue(q0));
    float s = std::sqrt(dq.x*dq.x + dq.y*dq.y + dq.z*dq.z);
    if (s < 1e-9f) return { 0.0f, 0.0f, 0.0f };
    float angle = 2.0f * std::atan2(s, dq.w);
    float k = angle / (s * dt);
    return { dq.x * k, dq.y * k, dq.z * k };
}

Vec3 vitesseAngulaireAvec(const Quat& q0, const Quat& q1, float dt) {
    Quat dq = multiply(q1, conjugue(q0));
    if (dq.w < 0.0f) {
        dq = { -dq.x, -dq.y, -dq.z, -dq.w };
    }
    float s = std::sqrt(dq.x*dq.x + dq.y*dq.y + dq.z*dq.z);
    if (s < 1e-9f) return { 0.0f, 0.0f, 0.0f };
    float angle = 2.0f * std::atan2(s, dq.w);
    float k = angle / (s * dt);
    return { dq.x * k, dq.y * k, dq.z * k };
}

float propre(float v) { return (std::fabs(v) < 0.00005f) ? 0.0f : v; }

int main() {
    const float DEG = 180.0f / 3.14159265358979f;
    const float dt = 0.011f;

    float h = 0.1f * 3.14159265358979f / 180.0f;
    Quat q0 = { 0.0f, 0.0f, 0.0f, 1.0f };
    Quat q1 = { 0.0f, -std::sin(h), 0.0f, -std::cos(h) };

    std::printf("Rotation reelle entre les deux orientations : 0.2 deg en %.0f ms\n", dt * 1000.0f);
    Vec3 a = vitesseAngulaireSans(q0, q1, dt);
    std::printf("Sans le forcage : %.4f %.4f %.4f rad/s (%.1f deg/s sur y)\n", propre(a.x), propre(a.y), propre(a.z), a.y * DEG);
    Vec3 b = vitesseAngulaireAvec(q0, q1, dt);
    std::printf("Avec le forcage : %.4f %.4f %.4f rad/s (%.1f deg/s sur y)\n", propre(b.x), propre(b.y), propre(b.z), b.y * DEG);
    return 0;
}
