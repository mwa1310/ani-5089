#include <iostream>
#include <string>

int main() {
    long long minimale = 0;
    int nombre = 0;
    if (!(std::cin >> minimale >> nombre)) {
        return 0;
    }

    int planchers = 0;
    int dangereux = 0;

    for (int i = 0; i < nombre; ++i) {
        std::string nom;
        long long distance = 0;
        std::cin >> nom >> distance;

        long long retenue = minimale;
        if (distance > retenue) {
            retenue = distance;
        }

        long long gainPlancher = 0;
        if (retenue != 0) {
            gainPlancher = (minimale * 1000LL) / retenue;
        }

        std::string verdict;
        if (distance < minimale) {
            verdict = "PLANCHER";
            planchers += 1;
        }
        else {
            verdict = "OK";
        }

        if (distance == 0) {
            dangereux += 1;
            std::cout << nom << ' ' << gainPlancher << " INFINI " << verdict << '\n';
        }
        else {
            const long long gainSans = (minimale * 1000LL) / distance;
            if (gainSans >= 10000LL) {
                dangereux += 1;
            }
            std::cout << nom << ' ' << gainPlancher << ' ' << gainSans << ' ' << verdict << '\n';
        }
    }

    std::cout << "PLANCHERS " << planchers << '\n';
    std::cout << "DANGEREUX " << dangereux << '\n';
    return 0;
}
