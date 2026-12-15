#include <iostream>

int main() {
    std::ios::sync_with_stdio(false);
    long long zone = 0;
    long long maximum = 0;
    int n = 0;
    if (!(std::cin >> zone >> maximum)) {
        return 0;
    }
    if (!(std::cin >> n)) {
        n = 0;
    }

    int morts = 0;
    long long ecart = 0;

    for (int i = 0; i < n; ++i) {
        long long manche = 0;
        if (!(std::cin >> manche)) {
            break;
        }
        long long absolue = manche < 0 ? -manche : manche;
        long long seuillee = 0;
        long long retiree = 0;

        if (absolue < zone) {
            ++morts;
        } else {
            seuillee = maximum * absolue / 1000;
            if (zone >= 1000) {
                retiree = maximum;
            } else {
                retiree = maximum * (absolue - zone) / (1000 - zone);
            }
        }

        long long diff = seuillee - retiree;
        ecart += diff < 0 ? -diff : diff;

        if (manche < 0) {
            seuillee = -seuillee;
            retiree = -retiree;
        }
        std::cout << seuillee << " " << retiree << "\n";
    }

    std::cout << "MORTS " << morts << "\n";
    std::cout << "ECART " << ecart << "\n";
    return 0;
}
