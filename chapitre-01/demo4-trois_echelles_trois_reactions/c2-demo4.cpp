#include <cstdio>

struct Boite {
    const char* nom;
    float x, z;                      
    float largeur, profondeur, hauteur;
    float y; 
};

constexpr Boite BOITES[] = {
    { "Salle", 0.00f,  0.00f, 8.00f, 6.00f, 3.00f, 0.00f },
    { "Porte", -4.00f,  2.00f, 0.05f, 0.90f, 2.10f, 0.00f },
    { "Fenetre gauche", 4.00f, -1.50f, 0.05f, 1.50f, 1.20f, 0.90f },
    { "Fenetre droite", 4.00f,  1.50f, 0.05f, 1.50f, 1.20f, 0.90f },
    { "Tableau", 0.00f, -3.00f, 3.00f, 0.05f, 1.20f, 0.90f },
    { "Bureau du professeur", 0.00f, -2.20f, 1.40f, 0.70f, 0.75f, 0.00f },
    { "Table d'eleve 1", -2.00f,  0.00f, 1.20f, 0.50f, 0.75f, 0.00f },
    { "Table d'eleve 2", 0.00f,  0.00f, 1.20f, 0.50f, 0.75f, 0.00f },
    { "Table d'eleve 3", 2.00f,  0.00f, 1.20f, 0.50f, 0.75f, 0.00f },
    { "Chaise d'eleve", 0.00f,  0.60f, 0.40f, 0.40f, 0.45f, 0.00f },
};

int main() {
    float facteur = 0.0f;
    if (std::scanf("%f", &facteur) != 1 || facteur <= 0.0f) {
        std::fprintf(stderr, "Entree invalide : attendu un facteur strictement positif\n");
        return 1;
    }

    std::printf("Facteur : %.2f\n", facteur);
    std::printf("nom : centre (x, z), dimensions l x p x h, bas a y, en metres\n");
    for (const Boite& b : BOITES) {
        std::printf("%s : centre (%.2f, %.2f), %.2f x %.2f x %.2f, bas a %.2f\n", b.nom,
                    b.x * facteur, b.z * facteur,
                    b.largeur * facteur, b.profondeur * facteur, b.hauteur * facteur,
                    b.y * facteur);
    }
    return 0;
}
