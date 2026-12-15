#pragma once
#include <cmath>

inline double vitesseSeuillee(double manche, double zone, double vitesseMax) {
    double absolu = std::fabs(manche);
    if (absolu < zone) {
        return 0.0;
    }
    double v = vitesseMax * absolu;
    return manche < 0.0 ? -v : v;
}

// Retire la zone morte, puis remet ce qui reste sur l'echelle complete.
inline double vitesseRetiree(double manche, double zone, double vitesseMax) {
    double absolu = std::fabs(manche);
    if (absolu < zone) {
        return 0.0;
    }
    double v = vitesseMax;
    if (zone < 1.0) {
        v = vitesseMax * (absolu - zone) / (1.0 - zone);
    }
    return manche < 0.0 ? -v : v;
}
