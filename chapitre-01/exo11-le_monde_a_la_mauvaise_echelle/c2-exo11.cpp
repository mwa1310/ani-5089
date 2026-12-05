#include <cstdio>

struct Element {
    const char* nom;
    float largeur, profondeur, hauteur; 
};

constexpr Element ELEMENTS[] = {
    { "Salle", 4.00f, 3.00f, 2.50f },
    { "Porte", 0.90f, 0.05f, 2.00f },
    { "Fenetre de face", 1.20f, 0.10f, 1.10f },
    { "Fenetre de droite", 1.00f, 0.10f, 1.10f },
    { "Table", 1.20f, 0.60f, 0.80f },
    { "Lampe", 0.18f, 0.18f, 0.40f },
    { "Livre", 0.21f, 0.15f, 0.03f },
    { "Tasse", 0.08f, 0.08f, 0.10f },
};

int main() {
    float facteur = 0.0f;
    if (std::scanf("%f", &facteur) != 1 || facteur <= 0.0f) {
        std::fprintf(stderr, "Entree invalide : attendu un facteur strictement positif\n");
        return 1;
    }

    std::printf("Facteur : %.2f\n", facteur);
    for (const Element& e : ELEMENTS) {
        std::printf("%s : %.2f x %.2f x %.2f m\n", e.nom,
                    e.largeur * facteur, e.profondeur * facteur, e.hauteur * facteur);
    }
    return 0;
}
