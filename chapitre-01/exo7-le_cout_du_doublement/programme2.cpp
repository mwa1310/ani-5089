#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <vector>

constexpr int WIDTH = 1920;
constexpr int HEIGHT = 1080;
constexpr int CHANNELS = 4;
constexpr int FRAME_COUNT = 1000;
constexpr int ENTITY_COUNT = 2000;
constexpr double BUDGET_MS = 11.1;  

struct Entity {
    float x, y, z;
    float vx, vy, vz;
};

void update_logic(std::vector<Entity>& entities, float dt) {
    for (auto& e : entities) {
        e.x += e.vx * dt;
        e.y += e.vy * dt;
        e.z += e.vz * dt;
        e.vx = std::cos(e.x * 0.001f);
        e.vy = std::sin(e.y * 0.001f);
    }
}

void draw(std::vector<uint8_t>& framebuffer, float t) {
    for (int y = 0; y < HEIGHT; ++y) {
        for (int x = 0; x < WIDTH; ++x) {
            int idx = (y * WIDTH + x) * CHANNELS;
            uint8_t v = static_cast<uint8_t>(
                128.0f + 127.0f * std::sin((x + t) * 0.01f) * std::cos((y + t) * 0.01f));
            framebuffer[idx + 0] = v;
            framebuffer[idx + 1] = v;
            framebuffer[idx + 2] = v;
            framebuffer[idx + 3] = 255;
        }
    }
}

int main() {
    std::vector<uint8_t> framebuffer(static_cast<size_t>(WIDTH) * HEIGHT * CHANNELS);
    std::vector<Entity> entities(ENTITY_COUNT);
    for (auto& e : entities) { e.x = e.y = e.z = 0; e.vx = e.vy = e.vz = 0.01f; }

    std::vector<double> rendu_ms, logique_ms;
    rendu_ms.reserve(FRAME_COUNT);
    logique_ms.reserve(FRAME_COUNT);

    for (int i = 0; i < FRAME_COUNT; ++i) {
        auto a = std::chrono::steady_clock::now();
        update_logic(entities, 0.016f);
        auto b = std::chrono::steady_clock::now();
        draw(framebuffer, static_cast<float>(i));
        auto c = std::chrono::steady_clock::now();

        logique_ms.push_back(std::chrono::duration<double, std::milli>(b - a).count());
        rendu_ms.push_back(std::chrono::duration<double, std::milli>(c - b).count());
    }

    double pire = 0.0, total = 0.0, pireLogique = 0.0;
    int depassent = 0;
    for (double d : rendu_ms) {
        if (d > pire) pire = d;
        if (d > BUDGET_MS) ++depassent;
        total += d;
    }
    for (double d : logique_ms) if (d > pireLogique) pireLogique = d;
    double moyenne = total / FRAME_COUNT;

    std::printf("Sur %d images, rendu seul (logique exclue) :\n", FRAME_COUNT);
    std::printf("Rendu moyen, un oeil : %.3f ms\n", moyenne);
    std::printf("Rendu le plus long, un oeil : %.3f ms\n", pire);
    std::printf("Images de rendu au-dessus de %.1f ms, un oeil : %d\n", BUDGET_MS, depassent);
    std::printf("Logique la plus longue (non doublee) : %.3f ms\n", pireLogique);
    std::printf("\nEstimation du rendu fait deux fois :\n");
    std::printf("Rendu moyen, deux yeux : %.3f ms\n", 2.0 * moyenne);
    std::printf("Rendu le plus long, deux yeux : %.3f ms\n", 2.0 * pire);
    std::printf("Reste sur %.1f ms, cas moyen : %.3f ms\n", BUDGET_MS, BUDGET_MS - 2.0 * moyenne);
    std::printf("Reste sur %.1f ms, pire cas : %.3f ms\n", BUDGET_MS, BUDGET_MS - 2.0 * pire);
    return 0;
}
