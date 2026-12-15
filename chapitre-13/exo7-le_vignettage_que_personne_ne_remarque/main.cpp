#include <iostream>

int main() {
    std::ios::sync_with_stdio(false);
    long long maxi = 0;
    long long duree = 0;
    long long pas = 0;
    int n = 0;
    if (!(std::cin >> maxi >> duree >> pas)) {
        return 0;
    }
    if (!(std::cin >> n)) {
        n = 0;
    }

    long long increment = (duree > 0) ? maxi * pas / duree : maxi;
    if (maxi != 0 && increment < 1) {
        increment = 1;
    }

    long long intensite = 0;
    int plein = 0;
    int pleines = 0;

    for (int i = 1; i <= n; ++i) {
        int bouge = 0;
        if (!(std::cin >> bouge)) {
            break;
        }

        if (bouge != 0) {
            intensite += increment;
            if (intensite > maxi) {
                intensite = maxi;
            }
        } else {
            intensite -= increment;
            if (intensite < 0) {
                intensite = 0;
            }
        }

        if (intensite == maxi) {
            ++pleines;
            if (plein == 0) {
                plein = i;
            }
        }
        std::cout << i << " " << intensite << "\n";
    }

    std::cout << "PLEIN " << plein << "\n";
    std::cout << "PLEINES " << pleines << "\n";
    return 0;
}
