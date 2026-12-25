#include <iostream>
#include <string>
#include <unordered_set>

int main() {
    std::string monId;
    int nombre = 0;
    if (!(std::cin >> monId >> nombre)) {
        return 0;
    }

    std::unordered_set<std::string> vus;
    int participants = 0;
    int mesPaquets = 0;

    for (int i = 0; i < nombre; ++i) {
        std::string expediteur;
        std::cin >> expediteur;

        if (expediteur == monId) {
            mesPaquets += 1;
            std::cout << expediteur << " MOI\n";
        }
        else if (vus.find(expediteur) != vus.end()) {
            std::cout << expediteur << " DEJA VU\n";
        }
        else {
            vus.insert(expediteur);
            participants += 1;
            std::cout << expediteur << " DESSINE\n";
        }
    }

    std::cout << "PARTICIPANTS " << participants << '\n';
    std::cout << "CUBES " << (participants * 3) << '\n';
    std::cout << "MES PAQUETS " << mesPaquets << '\n';
    return 0;
}
