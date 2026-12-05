#include <iostream>
#include <string>

int main() {
    long long refL = 0, refH = 0, refY = 0, refHz = 0;
    int n = 0;
    std::cin >> refL >> refH >> refY >> refHz >> n;

    long long reference = refL * refH * refY * refHz;
    int lourds = 0;

    for (int i = 0; i < n; ++i) {
        std::string nom;
        long long largeur = 0, hauteur = 0, yeux = 0, hertz = 0;
        std::cin >> nom >> largeur >> hauteur >> yeux >> hertz;

        long long debit = largeur * hauteur * yeux * hertz;
        long long rapport = reference == 0 ? 0 : debit * 100 / reference;
        if (rapport >= 200) {
            ++lourds;
        }
        std::cout << nom << " " << debit << " " << rapport << "\n";
    }

    std::cout << "REFERENCE " << reference << "\n";
    std::cout << "PLUS LOURDS " << lourds << "\n";
    return 0;
}
