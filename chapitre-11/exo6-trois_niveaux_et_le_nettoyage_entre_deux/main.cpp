#include <iostream>
#include <string>

int main() {
    int n = 0;
    if (!(std::cin >> n)) {
        n = 0;
    }

    const char* niveaux[3] = {"CASQUE", "CARTE", "LOGICIEL"};
    int casques = 0;
    int hybrides = 0;

    for (int i = 0; i < n; ++i) {
        std::string nom;
        int abouti[3] = {0, 0, 0};
        int nettoie = 0;
        if (!(std::cin >> nom >> abouti[0] >> abouti[1] >> abouti[2] >> nettoie)) {
            break;
        }

        int descentes = 0;
        while (descentes < 3 && abouti[descentes] == 0) {
            ++descentes;
        }

        const bool hybride = descentes >= 1 && nettoie == 0;
        if (descentes == 0) {
            ++casques;
        }
        if (hybride) {
            ++hybrides;
        }

        std::cout << nom << " " << (descentes < 3 ? niveaux[descentes] : "AUCUN") << " "
                  << descentes << (hybride ? " HYBRIDE" : " PROPRE") << "\n";
    }

    std::cout << "CASQUES " << casques << "\n";
    std::cout << "HYBRIDES " << hybrides << "\n";
    return 0;
}
