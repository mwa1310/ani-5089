#include <iostream>
#include <string>

int main() {
    int nombre = 0;
    if (!(std::cin >> nombre)) {
        return 0;
    }

    int partiels = 0;
    int sauts = 0;

    for (int i = 0; i < nombre; ++i) {
        std::string nom;
        int centre = 0;
        int haut = 0;
        int cote = 0;
        long long volume = 0;
        std::cin >> nom >> centre >> haut >> cote >> volume;

        long long bloques = 0;
        if (centre != 0) {
            bloques += 1;
        }
        if (haut != 0) {
            bloques += 1;
        }
        if (cote != 0) {
            bloques += 1;
        }

        const long long occ3 = (bloques * 1000LL) / 3LL;
        const long long volResultat = (volume * (1000LL - occ3)) / 1000LL;
        long long occ1 = 0;
        if (centre != 0) {
            occ1 = 1000LL;
        }

        std::string verdict;
        if (bloques == 0) {
            verdict = "LIBRE";
        }
        else if (bloques == 3) {
            verdict = "OCCLUS";
        }
        else {
            verdict = "PARTIEL";
            partiels += 1;
        }

        long long ecart = occ3 - occ1;
        if (ecart < 0) {
            ecart = -ecart;
        }
        if (ecart > 333LL) {
            sauts += 1;
        }

        std::cout << nom << ' ' << occ3 << ' ' << volResultat << ' ' << occ1 << ' ' << verdict << '\n';
    }

    std::cout << "PARTIELS " << partiels << '\n';
    std::cout << "SAUTS " << sauts << '\n';
    return 0;
}
