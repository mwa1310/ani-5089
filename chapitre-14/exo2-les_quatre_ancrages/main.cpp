#include <iostream>
#include <string>

int main() {
    int nombre = 0;
    if (!(std::cin >> nombre)) {
        return 0;
    }

    int seDerobent = 0;
    int bienPlacees = 0;

    for (int i = 0; i < nombre; ++i) {
        std::string info;
        std::string nature;
        std::string ancrage;
        std::cin >> info >> nature >> ancrage;

        std::string recommande = "INCONNU";
        if (nature == "LIEU") {
            recommande = "MONDE";
        }
        else if (nature == "EMPORTE") {
            recommande = "CORPS";
        }
        else if (nature == "CONSULTE") {
            recommande = "MAIN";
        }
        else if (nature == "ALERTE_BREVE") {
            recommande = "TETE";
        }

        std::string verdict = "INCONNU";
        if (recommande != "INCONNU") {
            if (ancrage == recommande) {
                verdict = "OK";
                bienPlacees += 1;
            }
            else if (ancrage == "TETE") {
                verdict = "SE DEROBE";
                seDerobent += 1;
            }
            else {
                verdict = "MAUVAIS ANCRAGE";
            }
        }

        std::cout << info << ' ' << recommande << ' ' << verdict << '\n';
    }

    std::cout << "SE DEROBENT " << seDerobent << '\n';
    std::cout << "BIEN PLACEES " << bienPlacees << '\n';
    return 0;
}
