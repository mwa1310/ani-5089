#include <algorithm>
#include <cmath>
#include <cstdio>

struct Vec3 { double x, y, z; };
struct Quat { double x, y, z, w; };
struct Pose { Vec3 position; Quat orientation; };

constexpr double PI = 3.14159265358979323846;
constexpr double RAD = PI / 180.0;

Quat multiply(const Quat& a, const Quat& b) {
    return {
        a.w*b.x + a.x*b.w + a.y*b.z - a.z*b.y,
        a.w*b.y - a.x*b.z + a.y*b.w + a.z*b.x,
        a.w*b.z + a.x*b.y - a.y*b.x + a.z*b.w,
        a.w*b.w - a.x*b.x - a.y*b.y - a.z*b.z
    };
}

Quat normaliser(const Quat& q) {
    double n = std::sqrt(q.x*q.x + q.y*q.y + q.z*q.z + q.w*q.w);
    return { q.x / n, q.y / n, q.z / n, q.w / n };
}

Quat petiteRotation(const Vec3& w, double dt) {
    double v = std::sqrt(w.x*w.x + w.y*w.y + w.z*w.z);
    if (v < 1e-12) return { 0.0, 0.0, 0.0, 1.0 };
    double moitie = 0.5 * v * dt;
    double s = std::sin(moitie) / v;
    return { w.x * s, w.y * s, w.z * s, std::cos(moitie) };
}

Pose extrapoler(const Pose& p, const Vec3& vLin, const Vec3& vAng, double dt) {
    Pose r = p;
    r.position = { p.position.x + vLin.x * dt, p.position.y + vLin.y * dt, p.position.z + vLin.z * dt };
    r.orientation = normaliser(multiply(petiteRotation(vAng, dt), p.orientation));
    return r;
}

constexpr double VITESSE_MESUREE_DEG = 180.0;
constexpr double PIC_ANGULAIRE_DEG = 250.0;  
constexpr double PIC_LINEAIRE = 0.40;    
constexpr double FREQUENCE = 1.0; 

double phase() { return std::asin(VITESSE_MESUREE_DEG / PIC_ANGULAIRE_DEG); }
double facteurTemps(double t) { return std::sin(2.0 * PI * FREQUENCE * t + phase()); }
Vec3 vitesseAngulaireReelle(double t) { return { 0.0, PIC_ANGULAIRE_DEG * RAD * facteurTemps(t), 0.0 }; }
Vec3 vitesseLineaireReelle(double t) { return { PIC_LINEAIRE * facteurTemps(t), 0.0, 0.0 }; }

Pose simuler(const Pose& depart, double duree) {
    const double pas = 0.0001;
    int n = static_cast<int>(std::lround(duree / pas));
    Pose p = depart;
    for (int i = 0; i < n; ++i) {
        double tMilieu = (i + 0.5) * pas;
        Vec3 v = vitesseLineaireReelle(tMilieu);
        p.position = { p.position.x + v.x * pas, p.position.y + v.y * pas, p.position.z + v.z * pas };
        p.orientation = normaliser(multiply(petiteRotation(vitesseAngulaireReelle(tMilieu), pas), p.orientation));
    }
    return p;
}

double angleEntre(const Quat& a, const Quat& b) {
    double d = std::fabs(a.x*b.x + a.y*b.y + a.z*b.z + a.w*b.w);
    return 2.0 * std::acos(std::min(1.0, d)) / RAD;
}

int main() {
    Pose depart = { {0.0, 1.70, 0.0}, {0.0, 0.0, 0.0, 1.0} };
    Vec3 vLin0 = vitesseLineaireReelle(0.0);
    Vec3 vAng0 = vitesseAngulaireReelle(0.0);

    std::printf("Vitesse angulaire mesuree a t = 0 : %.2f deg/s\n", vAng0.y / RAD);
    std::printf("Vitesse lineaire mesuree a t = 0 : %.3f m/s\n", vLin0.x);
    std::printf("duree_ms rotation_reelle_deg erreur_angle_deg erreur_relative_pct erreur_position_mm\n");

    const int durees[] = { 10, 20, 30, 50, 75, 100, 150, 200, 300, 500, 700, 1000 };
    for (int ms : durees) {
        double dt = ms / 1000.0;
        Pose vraie = simuler(depart, dt);
        Pose extra = extrapoler(depart, vLin0, vAng0, dt);

        double rotationReelle = angleEntre(depart.orientation, vraie.orientation);
        double erreurAngle = angleEntre(vraie.orientation, extra.orientation);
        double dx = vraie.position.x - extra.position.x;
        double dy = vraie.position.y - extra.position.y;
        double dz = vraie.position.z - extra.position.z;
        double erreurMm = 1000.0 * std::sqrt(dx*dx + dy*dy + dz*dz);
        double relative = rotationReelle > 1e-9 ? 100.0 * erreurAngle / rotationReelle : 0.0;

        std::printf("%d %.3f %.3f %.1f %.2f\n", ms, rotationReelle, erreurAngle, relative, erreurMm);
    }

    std::printf("\nCourbe de l'erreur angulaire (un # vaut 0,5 degre, plafonne a 60 #) :\n");
    for (int ms : durees) {
        double dt = ms / 1000.0;
        Pose vraie = simuler(depart, dt);
        Pose extra = extrapoler(depart, vLin0, vAng0, dt);
        double e = angleEntre(vraie.orientation, extra.orientation);
        int n = std::min(60, static_cast<int>(std::lround(e / 0.5)));
        std::printf("%5d ms | ", ms);
        for (int i = 0; i < n; ++i) std::putchar('#');
        std::printf(" %.2f deg\n", e);
    }
    return 0;
}
