#include <iostream>
#include <string>

struct Regle {
    const char* nom;
    const char* niveau;
    long long poids;
};

static const Regle REGLES[] = {
    {"TOURNER_LA_TETE", "NUL", 0},
    {"MARCHER", "NUL", 0},
    {"VITESSE_CONSTANTE", "FAIBLE", 1},
    {"ACCELERER", "FORT", 3},
    {"MONTER_DESCENDRE", "FORT", 3},
    {"TOURNER_A_LA_MANETTE", "TRES_FORT", 8},
    {"DEPLACE_SANS_LE_VOULOIR", "TRES_FORT", 8},
};

int main() {
    std::ios::sync_with_stdio(false);
    int n = 0;
    if (!(std::cin >> n)) {
        n = 0;
    }

    long long total = 0;
    int tresForts = 0;

    for (int i = 0; i < n; ++i) {
        std::string mouvement;
        long long secondes = 0;
        if (!(std::cin >> mouvement >> secondes)) {
            break;
        }

        const char* niveau = "INCONNU";
        long long poids = 0;
        bool tresFort = false;
        for (const Regle& r : REGLES) {
            if (mouvement == r.nom) {
                niveau = r.niveau;
                poids = r.poids;
                tresFort = (poids == 8);
                break;
            }
        }

        long long score = secondes * poids;
        total += score;
        if (tresFort) {
            ++tresForts;
        }
        std::cout << mouvement << " " << niveau << " " << score << "\n";
    }

    std::cout << "TOTAL " << total << "\n";
    std::cout << "TRES FORTS " << tresForts << "\n";
    return 0;
}
