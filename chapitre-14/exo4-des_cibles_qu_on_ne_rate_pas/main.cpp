#include <iostream>
#include <string>

int main() {
    long long facteur = 0;
    long long reference = 0;
    int nombre = 0;
    if (!(std::cin >> facteur >> reference >> nombre)) {
        return 0;
    }

    const long long angleMinimal = facteur * reference;
    int tropPetites = 0;

    for (int i = 0; i < nombre; ++i) {
        std::string nom;
        long long largeur = 0;
        long long distance = 0;
        std::cin >> nom >> largeur >> distance;

        long long angle = 0;
        if (distance != 0) {
            angle = (largeur * 5700LL) / distance;
        }

        const long long largeurMin = (angleMinimal * distance) / 5700LL;
        std::string verdict;
        if (angle >= angleMinimal) {
            verdict = "ASSEZ GRANDE";
        }
        else {
            verdict = "TROP PETITE";
            tropPetites += 1;
        }

        std::cout << nom << ' ' << angle << ' ' << largeurMin << ' ' << verdict << '\n';
    }

    std::cout << "TROP PETITES " << tropPetites << '\n';
    std::cout << "MINIMUM ANGLE " << angleMinimal << '\n';
    return 0;
}
