#include <iostream>
#include <string>

namespace {

int quota(const std::string& zone) {
    if (zone == "FABRIQUE") {
        return 1;
    }
    if (zone == "INIT") {
        return 3;
    }
    return 0;
}

} 

int main() {
    int n = 0;
    if (!(std::cin >> n)) {
        n = 0;
    }

    int fuites = 0;
    long long branches = 0;

    for (int i = 0; i < n; ++i) {
        std::string fichier;
        std::string zone;
        long long nb = 0;
        if (!(std::cin >> fichier >> zone >> nb)) {
            break;
        }

        branches += nb;

        const char* verdict = "OK";
        if (nb > quota(zone)) {
            if (zone == "FABRIQUE" || zone == "INIT") {
                verdict = "TROP";
            } else {
                verdict = "A FUI";
                ++fuites;
            }
        }
        std::cout << fichier << " " << verdict << "\n";
    }

    std::cout << "FUITES " << fuites << "\n";
    std::cout << "BRANCHES " << branches << "\n";
    return 0;
}
