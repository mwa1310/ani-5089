#include <iostream>
#include <string>
#include <unordered_map>

int main() {
    std::string hote;
    int nombre = 0;
    if (!(std::cin >> hote >> nombre)) {
        return 0;
    }

    std::unordered_map<std::string, std::string> proprietaire;
    int refus = 0;

    for (int i = 1; i <= nombre; ++i) {
        std::string acteur;
        std::string action;
        std::string objet;
        std::cin >> acteur >> action >> objet;

        if (proprietaire.find(objet) == proprietaire.end()) {
            proprietaire[objet] = hote;
        }

        std::string& prop = proprietaire[objet];
        if (action == "SAISIR") {
            if (prop == hote) {
                prop = acteur;
                std::cout << i << ' ' << acteur << ' ' << action << ' ' << objet << " ACCORDE\n";
            }
            else if (prop == acteur) {
                refus += 1;
                std::cout << i << ' ' << acteur << ' ' << action << ' ' << objet << " DEJA A VOUS\n";
            }
            else {
                refus += 1;
                std::cout << i << ' ' << acteur << ' ' << action << ' ' << objet << " TENU PAR " << prop << '\n';
            }
        }
        else {
            if (prop == acteur) {
                prop = hote;
                std::cout << i << ' ' << acteur << ' ' << action << ' ' << objet << " RENDU\n";
            }
            else {
                refus += 1;
                std::cout << i << ' ' << acteur << ' ' << action << ' ' << objet << " PAS A VOUS\n";
            }
        }
    }

    int libres = 0;
    for (const auto& entree : proprietaire) {
        if (entree.second == hote) {
            libres += 1;
        }
    }

    std::cout << "REFUS " << refus << '\n';
    std::cout << "LIBRES " << libres << '\n';
    return 0;
}
