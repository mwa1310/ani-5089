#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <vector>

constexpr int WIDTH = 1920;
constexpr int HEIGHT = 1080;
constexpr int CHANNELS = 4;
constexpr int FRAME_COUNT = 1000;
constexpr double BUDGET_MS = 11.1; 

void draw(std::vector<uint8_t>& framebuffer, uint8_t value) {
    std::fill(framebuffer.begin(), framebuffer.end(), value);
}

int main() {
    std::vector<uint8_t> framebuffer(static_cast<size_t>(WIDTH) * HEIGHT * CHANNELS);
    std::vector<double> durees;
    durees.reserve(FRAME_COUNT);

    for (int i = 0; i < FRAME_COUNT; ++i) {
        auto debut = std::chrono::steady_clock::now();
        draw(framebuffer, static_cast<uint8_t>(i % 256));
        auto fin = std::chrono::steady_clock::now();
        durees.push_back(std::chrono::duration<double, std::milli>(fin - debut).count());
    }

    double pire = 0.0, total = 0.0;
    int indicePire = 0, depassent = 0;
    for (int i = 0; i < FRAME_COUNT; ++i) {
        if (durees[i] > pire) { pire = durees[i]; indicePire = i; }
        if (durees[i] > BUDGET_MS) ++depassent;
        total += durees[i];
    }

    std::vector<double> tri = durees;
    std::sort(tri.begin(), tri.end());

    std::printf("Sur %d images (effacement seul, 1920 x 1080) :\n", FRAME_COUNT);
    std::printf("Image moyenne : %.3f ms\n", total / FRAME_COUNT);
    std::printf("Mediane : %.3f ms\n", tri[FRAME_COUNT / 2]);
    std::printf("Image la plus longue : %.3f ms (image numero %d)\n", pire, indicePire);
    std::printf("Images au-dessus de %.1f ms : %d\n", BUDGET_MS, depassent);
    return 0;
}
