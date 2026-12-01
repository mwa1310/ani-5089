#include <iostream>
#include <string>

int main() {
    long long tolerance = 0;
    int n = 0;
    if (!(std::cin >> tolerance)) {
        return 0;
    }
    if (!(std::cin >> n)) {
        n = 0;
    }

    int divergents = 0;
    int mesures = 0;

    for (int i = 0; i < n; ++i) {
        std::string nom;
        long long sim = 0;
        long long casque = 0;
        if (!(std::cin >> nom >> sim >> casque)) {
            break;
        }

        ++mesures;
        long long ecart = sim - casque;
        if (ecart < 0) {
            ecart = -ecart;
        }

        const char* verdict = "IDENTIQUE";
        if (ecart > tolerance) {
            verdict = "DIVERGE";
            ++divergents;
        } else if (ecart != 0) {
            verdict = "TOLERE";
        }
        std::cout << nom << " " << ecart << " " << verdict << "\n";
    }

    std::cout << "DIVERGENTS " << divergents << "\n";
    std::cout << "PROUVE " << ((mesures > 0 && divergents == 0) ? 1 : 0) << "\n";
    return 0;
}
