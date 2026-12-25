#include <iostream>
#include <string>
#include <unordered_map>
#include <vector>

int main() {
    long long peremption = 0;
    int nombreHotes = 0;
    if (!(std::cin >> peremption >> nombreHotes)) {
        return 0;
    }

    std::vector<std::string> hotes(static_cast<size_t>(nombreHotes));
    std::unordered_map<std::string, size_t> indexHote;
    for (int i = 0; i < nombreHotes; ++i) {
        std::cin >> hotes[static_cast<size_t>(i)];
        indexHote[hotes[static_cast<size_t>(i)]] = static_cast<size_t>(i);
    }

    std::vector<bool> vu(static_cast<size_t>(nombreHotes), false);
    std::vector<long long> dernier(static_cast<size_t>(nombreHotes), 0);

    int nombreBalises = 0;
    std::cin >> nombreBalises;
    for (int i = 0; i < nombreBalises; ++i) {
        long long instant = 0;
        std::string nom;
        std::cin >> instant >> nom;
        auto it = indexHote.find(nom);
        if (it != indexHote.end()) {
            vu[it->second] = true;
            dernier[it->second] = instant;
        }
    }

    long long maintenant = 0;
    std::cin >> maintenant;

    int visibles = 0;
    int perdus = 0;

    for (size_t i = 0; i < hotes.size(); ++i) {
        if (!vu[i]) {
            std::cout << hotes[i] << " JAMAIS VU\n";
        }
        else {
            const long long age = maintenant - dernier[i];
            if (age <= peremption) {
                visibles += 1;
                std::cout << hotes[i] << ' ' << dernier[i] << ' ' << age << " VISIBLE\n";
            }
            else {
                perdus += 1;
                std::cout << hotes[i] << ' ' << dernier[i] << ' ' << age << " PERDU\n";
            }
        }
    }

    std::cout << "VISIBLES " << visibles << '\n';
    std::cout << "PERDUS " << perdus << '\n';
    return 0;
}
