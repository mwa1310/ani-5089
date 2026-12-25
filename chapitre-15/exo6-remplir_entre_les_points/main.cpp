#include <iostream>
#include <vector>

int main() {
    long long images = 0;
    int nombre = 0;
    if (!(std::cin >> images >> nombre)) {
        return 0;
    }

    std::vector<long long> positions(static_cast<size_t>(nombre), 0);
    for (int i = 0; i < nombre; ++i) {
        std::cin >> positions[static_cast<size_t>(i)];
    }

    long long saut = 0;
    for (int k = 0; k + 1 < nombre; ++k) {
        long long ecart = positions[static_cast<size_t>(k + 1)] - positions[static_cast<size_t>(k)];
        if (ecart < 0) {
            ecart = -ecart;
        }
        if (ecart > saut) {
            saut = ecart;
        }
    }

    long long numero = 0;
    if (nombre >= 1) {
        for (int k = 0; k + 1 < nombre; ++k) {
            const long long depart = positions[static_cast<size_t>(k)];
            const long long arrivee = positions[static_cast<size_t>(k + 1)];
            for (long long i = 0; i < images; ++i) {
                const long long fraction = (i * 1000LL) / images;
                const long long pos = depart + ((arrivee - depart) * i) / images;
                std::cout << numero << ' ' << fraction << ' ' << pos << '\n';
                numero += 1;
            }
        }
        std::cout << numero << " 1000 " << positions[static_cast<size_t>(nombre - 1)] << '\n';
        numero += 1;
    }

    std::cout << "IMAGES " << numero << '\n';
    std::cout << "SAUT " << saut << '\n';
    return 0;
}
