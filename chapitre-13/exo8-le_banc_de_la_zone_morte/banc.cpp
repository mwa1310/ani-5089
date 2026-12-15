#include <cmath>
#include <cstdio>

#include "manche.h"

static bool proche(double a, double b) {
    return std::fabs(a - b) < 1e-9;
}

int main() {
    const double zone = 0.15;
    const double vitesseMax = 2.5;
    const double valeurs[] = {0.0, 0.08, 0.15, 0.30, 0.60, 1.00};

    std::printf("manche vitesse_seuillee vitesse_retiree\n");
    for (double m : valeurs) {
        std::printf("%.2f %.3f %.3f\n", m, vitesseSeuillee(m, zone, vitesseMax),
                    vitesseRetiree(m, zone, vitesseMax));
    }

    // Controles sur la sortie d'erreur : le banc doit pouvoir echouer.
    bool ok = true;
    if (!proche(vitesseRetiree(0.15, zone, vitesseMax), 0.0)) {
        std::fprintf(stderr, "echec : la vitesse retiree ne repart pas de zero au seuil\n");
        ok = false;
    }
    if (!proche(vitesseSeuillee(0.15, zone, vitesseMax), 0.375)) {
        std::fprintf(stderr, "echec : la vitesse seuillee devrait sauter a 0,375 au seuil\n");
        ok = false;
    }
    if (!proche(vitesseRetiree(1.0, zone, vitesseMax), vitesseMax)) {
        std::fprintf(stderr, "echec : la vitesse retiree n'atteint pas le maximum\n");
        ok = false;
    }
    if (!proche(vitesseRetiree(-0.30, zone, vitesseMax), -vitesseRetiree(0.30, zone, vitesseMax))) {
        std::fprintf(stderr, "echec : le manche tire en arriere n'est pas symetrique\n");
        ok = false;
    }
    if (!proche(vitesseSeuillee(-0.08, zone, vitesseMax), 0.0)) {
        std::fprintf(stderr, "echec : la zone morte ne couvre pas l'arriere\n");
        ok = false;
    }
    std::fprintf(stderr, ok ? "controles : tous passes\n" : "controles : echec\n");
    return ok ? 0 : 1;
}
