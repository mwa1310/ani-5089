#include <cstdio>

constexpr double COUTS_FIXES_MS = 8.0;  

int main() {
    const int cadences[] = { 72, 90, 120 };
    for (int hz : cadences) {
        double image = 1000.0 / hz;
        std::printf("%d Hz : image %.1f ms, reste pour le code %.1f ms\n",
                    hz, image, image - COUTS_FIXES_MS);
    }
    return 0;
}
