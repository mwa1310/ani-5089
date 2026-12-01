#include <iostream>
#include <string>

int main() {
    int n = 0;
    if (!(std::cin >> n)) {
        n = 0;
    }

    const char* noms[4] = {"ENV", "LOADER", "DIRECT", "SIM"};
    int casques = 0;
    int replis = 0;
    int refus = 0;

    for (int i = 0; i < n; ++i) {
        std::string nom;
        int abouti[4] = {0, 0, 0, 0};
        if (!(std::cin >> nom >> abouti[0] >> abouti[1] >> abouti[2] >> abouti[3])) {
            break;
        }

        int retenu = -1;
        for (int k = 0; k < 4 && retenu < 0; ++k) {
            if (abouti[k] != 0) {
                retenu = k;
            }
        }

        if (retenu < 0) {
            ++refus;
            std::cout << nom << " AUCUN\n";
            continue;
        }

        if (retenu == 3) {
            ++replis;
        } else {
            ++casques;
        }
        std::cout << nom << " " << noms[retenu] << "\n";
    }

    std::cout << "CASQUES " << casques << "\n";
    std::cout << "REPLIS " << replis << "\n";
    std::cout << "REFUS " << refus << "\n";
    return 0;
}
