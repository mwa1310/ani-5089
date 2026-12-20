#include <iostream>
#include <string>

int main() {
    long long tailleSalle = 0;
    int nombre = 0;
    if (!(std::cin >> tailleSalle >> nombre)) {
        return 0;
    }

    const long long porteeMax = tailleSalle * 5LL;
    int fautes = 0;
    int correctes = 0;

    for (int i = 0; i < nombre; ++i) {
        std::string son;
        int spatialise = 0;
        long long portee = 0;
        std::cin >> son >> spatialise >> portee;

        int attendu = -1;
        if (son == "PORTE_QUI_GRINCE" || son == "PAS_DANS_LE_COULOIR" || son == "PLUIE") {
            attendu = 1;
        }
        else if (son == "MUSIQUE_AMBIANCE" || son == "CLIC_INTERFACE" || son == "VOIX_NARRATION") {
            attendu = 0;
        }

        std::string verdict;
        if (attendu == -1) {
            verdict = "INCONNU";
        }
        else if (attendu == 1 && spatialise == 0) {
            verdict = "A SPATIALISER";
            fautes += 1;
        }
        else if (attendu == 0 && spatialise != 0) {
            verdict = "SPATIALISE A TORT";
            fautes += 1;
        }
        else if (attendu == 1 && portee > porteeMax) {
            verdict = "PORTEE TROP GRANDE";
            fautes += 1;
        }
        else {
            verdict = "OK";
            correctes += 1;
        }

        std::cout << son << ' ' << verdict << '\n';
    }

    std::cout << "FAUTES " << fautes << '\n';
    std::cout << "CORRECTES " << correctes << '\n';
    return 0;
}
