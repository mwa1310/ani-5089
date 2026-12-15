#include <cmath>
#include <iostream>
#include <string>

static long long racineEntiere(long long n) {
    long long r = static_cast<long long>(std::sqrt(static_cast<double>(n)));
    while (r * r > n) {
        --r;
    }
    while ((r + 1) * (r + 1) <= n) {
        ++r;
    }
    return r;
}

int main() {
    std::ios::sync_with_stdio(false);
    int n = 0;
    if (!(std::cin >> n)) {
        n = 0;
    }

    int verticaux = 0;
    int utilisables = 0;

    for (int i = 0; i < n; ++i) {
        std::string nom;
        long long x = 0, y = 0, z = 0;
        if (!(std::cin >> nom >> x >> y >> z)) {
            break;
        }

        long long longueur = racineEntiere(x * x + z * z);
        if (longueur <= 100) {
            ++verticaux;
            std::cout << nom << " REGARD VERTICAL\n";
            continue;
        }

        long long ax = x * 1000 / longueur;
        long long az = z * 1000 / longueur;
        long long dx = -az;
        long long dz = ax;
        ++utilisables;
        std::cout << nom << " " << ax << " " << az << " " << dx << " " << dz << "\n";
    }

    std::cout << "VERTICAUX " << verticaux << "\n";
    std::cout << "UTILISABLES " << utilisables << "\n";
    return 0;
}
