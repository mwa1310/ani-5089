#include <iostream>
#include <string>
#include <unordered_set>
#include <vector>

int main() {
    int e = 0;
    if (!(std::cin >> e)) {
        e = 0;
    }

    std::unordered_set<std::string> offertes;
    for (int i = 0; i < e; ++i) {
        std::string extension;
        if (!(std::cin >> extension)) {
            break;
        }
        offertes.insert(extension);
    }

    int f = 0;
    if (!(std::cin >> f)) {
        f = 0;
    }

    int renoncees = 0;
    for (int i = 0; i < f; ++i) {
        std::string fonction;
        std::string exigee;
        if (!(std::cin >> fonction >> exigee)) {
            break;
        }

        const bool disponible = offertes.count(exigee) > 0;
        if (!disponible) {
            ++renoncees;
        }
        std::cout << fonction << (disponible ? " DISPONIBLE" : " RENONCEE") << "\n";
    }

    std::cout << "OFFERTES " << e << "\n";
    std::cout << "RENONCEES " << renoncees << "\n";
    return 0;
}
