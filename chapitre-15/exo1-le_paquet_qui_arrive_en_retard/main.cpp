#include <iostream>
#include <string>
#include <unordered_map>

int main() {
    int nombre = 0;
    if (!(std::cin >> nombre)) {
        return 0;
    }

    std::unordered_map<std::string, long long> dernierParExpediteur;
    int appliques = 0;
    int jetes = 0;

    for (int i = 1; i <= nombre; ++i) {
        std::string expediteur;
        long long numero = 0;
        std::cin >> expediteur >> numero;

        long long& dernier = dernierParExpediteur[expediteur];
        if (numero > dernier) {
            dernier = numero;
            appliques += 1;
            std::cout << i << ' ' << expediteur << ' ' << numero << " APPLIQUE\n";
        }
        else {
            jetes += 1;
            std::cout << i << ' ' << expediteur << ' ' << numero << " JETE\n";
        }
    }

    std::cout << "APPLIQUES " << appliques << '\n';
    std::cout << "JETES " << jetes << '\n';
    return 0;
}
