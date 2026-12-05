#include <iostream>
#include <string>

int main() {
    long long fixe = 0, pente = 0, budget = 0;
    int n = 0;
    std::cin >> fixe >> pente >> budget >> n;

    int tiennent = 0;

    for (int i = 0; i < n; ++i) {
        std::string nom;
        long long largeur = 0, hauteur = 0, echelle = 0;
        std::cin >> nom >> largeur >> hauteur >> echelle;

        long long pixels = (largeur * echelle / 1000) * (hauteur * echelle / 1000);
        long long temps = fixe + pente * pixels / 1000000;
        bool tient = temps <= budget;
        if (tient) {
            ++tiennent;
        }

        long long meilleure = 0;
        for (long long e = 2000; e >= 200; e -= 5) {
            long long p = (largeur * e / 1000) * (hauteur * e / 1000);
            if (fixe + pente * p / 1000000 <= budget) {
                meilleure = e;
                break;
            }
        }

        std::cout << nom << " " << pixels << " " << temps << " "
                  << (tient ? "TIENT" : "DEPASSE") << " ";
        if (meilleure == 0) {
            std::cout << "AUCUNE";
        } else {
            std::cout << meilleure;
        }
        std::cout << "\n";
    }

    std::cout << "TIENNENT " << tiennent << "\n";
    return 0;
}
