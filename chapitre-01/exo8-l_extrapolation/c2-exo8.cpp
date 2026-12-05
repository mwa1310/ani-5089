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

Quat multiply(const Quat& a, const Quat& b) {
    return {
        a.w*b.x + a.x*b.w + a.y*b.z - a.z*b.y,
        a.w*b.y - a.x*b.z + a.y*b.w + a.z*b.x,
        a.w*b.z + a.x*b.y - a.y*b.x + a.z*b.w,
        a.w*b.w - a.x*b.x - a.y*b.y - a.z*b.z
    };
}

Quat normaliser(const Quat& q) {
    float n = std::sqrt(q.x*q.x + q.y*q.y + q.z*q.z + q.w*q.w);
    if (n < 1e-12f) return { 0.0f, 0.0f, 0.0f, 1.0f };
    return { q.x / n, q.y / n, q.z / n, q.w / n };
}

Pose extrapoler(const Pose& pose, const Vec3& vLin, const Vec3& vAng, float dt) {
    Pose r = pose;
    r.position = { pose.position.x + vLin.x * dt,
                   pose.position.y + vLin.y * dt,
                   pose.position.z + vLin.z * dt };

    float vitesse = std::sqrt(vAng.x*vAng.x + vAng.y*vAng.y + vAng.z*vAng.z);
    if (vitesse > 1e-9f) {
        float moitie = 0.5f * vitesse * dt;
        float s = std::sin(moitie) / vitesse;
        Quat dq = { vAng.x * s, vAng.y * s, vAng.z * s, std::cos(moitie) };
        r.orientation = normaliser(multiply(dq, pose.orientation));
    }
    return r;
}

float propre(float v) {
    return (std::fabs(v) < 0.00005f) ? 0.0f : v;
}

int main() {
    Pose pose;
    Vec3 vLin, vAng;
    float dt;

    int n = std::scanf("%f %f %f %f %f %f %f %f %f %f %f %f %f %f",
                        &pose.orientation.x, &pose.orientation.y, &pose.orientation.z, &pose.orientation.w,
                        &pose.position.x, &pose.position.y, &pose.position.z,
                        &vLin.x, &vLin.y, &vLin.z,
                        &vAng.x, &vAng.y, &vAng.z,
                        &dt);
    if (n != 14) {
        std::fprintf(stderr, "Entree invalide : attendu qx qy qz qw px py pz vx vy vz wx wy wz dt\n");
        return 1;
    }

    Pose r = extrapoler(pose, vLin, vAng, dt);
    std::printf("%.4f %.4f %.4f %.4f %.4f %.4f %.4f\n",
                propre(r.orientation.x), propre(r.orientation.y), propre(r.orientation.z), propre(r.orientation.w),
                propre(r.position.x), propre(r.position.y), propre(r.position.z));

    return 0;
}
