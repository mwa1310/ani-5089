#include <iostream>
#include <string>

int main() {
    long long densite = 0;
    int nombre = 0;
    if (!(std::cin >> densite >> nombre)) {
        return 0;
    }

    int lisibles = 0;
    int illisibles = 0;

    for (int i = 0; i < nombre; ++i) {
        std::string nom;
        long long hauteur = 0;
        long long distance = 0;
        std::cin >> nom >> hauteur >> distance;

        long long angle = 0;
        long long pixels = 0;
        long long hauteurMin = 0;
        std::string verdict = "ILLISIBLE";

        if (distance != 0) {
            angle = (hauteur * 5700LL) / distance;
            pixels = (densite * angle) / 100LL;
            hauteurMin = distance / 57LL;
            if (pixels >= 20LL) {
                verdict = "LISIBLE";
                lisibles += 1;
            }
            else if (pixels >= 10LL) {
                verdict = "PENIBLE";
            }
            else {
                verdict = "ILLISIBLE";
                illisibles += 1;
            }
        }
        else {
            illisibles += 1;
        }

        std::cout << nom << ' ' << angle << ' ' << pixels << ' ' << hauteurMin << ' ' << verdict << '\n';
    }

    std::cout << "LISIBLES " << lisibles << '\n';
    std::cout << "ILLISIBLES " << illisibles << '\n';
    return 0;
}
