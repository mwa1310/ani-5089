#include <algorithm>
#include <iostream>
#include <string>

int main() {
    int n = 0;
    std::cin >> n;

    long long economises = 0;
    int suspectes = 0;

    for (int i = 0; i < n; ++i) {
        std::string nom;
        long long objets = 0, groupes = 0, elimines = 0;
        std::cin >> nom >> objets >> groupes >> elimines;

        long long restants = std::max(0LL, objets - elimines);
        long long sans = restants * 2;
        long long avec = std::min(groupes, restants) * 2;
        bool absentes = elimines == 0;

        economises += sans - avec;
        if (absentes) {
            ++suspectes;
        }

        std::cout << nom << " " << restants << " " << sans << " " << avec
                  << " " << (absentes ? "AABB ABSENTES" : "OK") << "\n";
    }

    std::cout << "ECONOMISES " << economises << "\n";
    std::cout << "SUSPECTES " << suspectes << "\n";
    return 0;
}
