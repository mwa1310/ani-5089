#include <iostream>

int main() {
    std::ios::sync_with_stdio(false);
    long long vitesse = 0;
    long long defaut = 0;
    int n = 0;
    if (!(std::cin >> vitesse >> defaut)) {
        return 0;
    }
    if (!(std::cin >> n)) {
        n = 0;
    }

    const long long BORNE = 250000;
    int bornes = 0;
    long long total = 0;

    for (int i = 0; i < n; ++i) {
        long long pas = 0;
        if (!(std::cin >> pas)) {
            break;
        }

        bool refuse = (pas < 0 || pas > BORNE);
        if (refuse) {
            pas = defaut;
            ++bornes;
        }

        long long distance = vitesse * pas / 1000000;
        total += distance;
        std::cout << pas << " " << distance << " " << (refuse ? "BORNE" : "OK") << "\n";
    }

    std::cout << "BORNES " << bornes << "\n";
    std::cout << "TOTAL " << total << "\n";
    return 0;
}
