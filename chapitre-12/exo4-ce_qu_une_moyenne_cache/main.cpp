#include <algorithm>
#include <iostream>
#include <vector>

int main() {
    long long budget = 0;
    int n = 0;
    std::cin >> budget >> n;

    std::vector<long long> durees;
    for (int i = 0; i < n; ++i) {
        long long d = 0;
        if (!(std::cin >> d)) {
            break;
        }
        durees.push_back(d);
    }

    long long moyenne = 0, mediane = 0, maximum = 0;
    long long depassements = 0, pireSuite = 0;

    if (!durees.empty()) {
        long long somme = 0;
        long long suite = 0;
        for (long long d : durees) {
            somme += d;
            maximum = std::max(maximum, d);
            if (d > budget) {
                ++depassements;
                ++suite;
                pireSuite = std::max(pireSuite, suite);
            } else {
                suite = 0;
            }
        }
        long long taille = static_cast<long long>(durees.size());
        moyenne = somme / taille;

        std::vector<long long> triees = durees;
        std::sort(triees.begin(), triees.end());
        std::size_t m = triees.size() / 2;
        if (triees.size() % 2 == 1) {
            mediane = triees[m];
        } else {
            mediane = (triees[m - 1] + triees[m]) / 2;
        }
    }

    std::cout << "MOYENNE " << moyenne << "\n";
    std::cout << "MEDIANE " << mediane << "\n";
    std::cout << "MAXIMUM " << maximum << "\n";
    std::cout << "DEPASSEMENTS " << depassements << "\n";
    std::cout << "PIRE SUITE " << pireSuite << "\n";
    return 0;
}
