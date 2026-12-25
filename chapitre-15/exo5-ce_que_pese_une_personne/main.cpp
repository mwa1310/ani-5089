#include <iostream>
#include <string>

int main() {
    long long octetsPose = 0;
    long long posesParPersonne = 0;
    long long entete = 0;
    int nombre = 0;
    if (!(std::cin >> octetsPose >> posesParPersonne >> entete >> nombre)) {
        return 0;
    }

    const long long poids = octetsPose * posesParPersonne + entete;
    long long maximum = 0;
    long long minimum = 0;

    for (int i = 0; i < nombre; ++i) {
        std::string nom;
        long long personnes = 0;
        long long cadence = 0;
        std::cin >> nom >> personnes >> cadence;

        const long long debit = poids * personnes * cadence;
        const long long koCent = (debit * 100LL) / 1024LL;

        if (i == 0 || debit > maximum) {
            maximum = debit;
        }
        if (i == 0 || debit < minimum) {
            minimum = debit;
        }

        std::cout << nom << ' ' << poids << ' ' << debit << ' ' << koCent << '\n';
    }

    long long rapport = 0;
    if (nombre > 0 && minimum > 0) {
        rapport = (maximum * 100LL) / minimum;
    }

    std::cout << "MAXIMUM " << maximum << '\n';
    std::cout << "RAPPORT " << rapport << '\n';
    return 0;
}
