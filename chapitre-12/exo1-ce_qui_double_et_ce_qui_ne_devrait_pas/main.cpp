#include <iostream>
#include <string>

int main() {
    int n = 0;
    std::cin >> n;

    long long mono = 0;
    long long stereo = 0;

    for (int i = 0; i < n; ++i) {
        std::string nom;
        long long cout = 0;
        int depend = 0;
        std::cin >> nom >> cout >> depend;

        long long bienEcrit = depend == 1 ? cout * 2 : cout;
        mono += cout;
        stereo += bienEcrit;
        std::cout << nom << " " << bienEcrit << "\n";
    }

    long long fautif = mono * 2;
    std::cout << "MONO " << mono << "\n";
    std::cout << "STEREO " << stereo << "\n";
    std::cout << "FAUTIF " << fautif << "\n";
    std::cout << "GASPILLE " << fautif - stereo << "\n";
    return 0;
}
