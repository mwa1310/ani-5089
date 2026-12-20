#include <iostream>
#include <string>

int main() {
    int nombre = 0;
    if (!(std::cin >> nombre)) {
        return 0;
    }

    int confortables = 0;
    int tropPres = 0;

    for (int i = 0; i < nombre; ++i) {
        std::string nom;
        long long distance = 0;
        long long caracteres = 0;
        std::cin >> nom >> distance >> caracteres;

        std::string verdict;
        if (distance < 750LL) {
            verdict = "TROP PRES";
            tropPres += 1;
        }
        else if (distance > 3000LL) {
            verdict = "TROP LOIN";
        }
        else if (caracteres > 100LL) {
            verdict = "TROP DENSE";
        }
        else {
            verdict = "OK";
            confortables += 1;
        }

        std::cout << nom << ' ' << verdict << '\n';
    }

    std::cout << "CONFORTABLES " << confortables << '\n';
    std::cout << "TROP PRES " << tropPres << '\n';
    return 0;
}
