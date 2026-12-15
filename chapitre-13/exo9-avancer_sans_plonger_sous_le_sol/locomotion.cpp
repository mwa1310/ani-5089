#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

struct V3 {
    float x, y, z;
};

static V3 operator+(V3 a, V3 b) {
    return {a.x + b.x, a.y + b.y, a.z + b.z};
}

static V3 operator*(V3 a, float s) {
    return {a.x * s, a.y * s, a.z * s};
}

// Regard en degres : tangage positif vers le haut, roulis tete inclinee, lacet nul.
struct Regard {
    float tangage;
    float roulis;
};

static const float PI = 3.14159265f;
static const float VITESSE = 2.5f;
static const float PAS_REMPLACEMENT = 1.0f / 72.0f;

static float rad(float deg) {
    return deg * PI / 180.0f;
}

// Les deux directions que donnerait l'orientation, utilisees telles quelles.
static V3 avantBrut(Regard g) {
    return {0.0f, std::sin(rad(g.tangage)), -std::cos(rad(g.tangage))};
}

static V3 droiteBrute(Regard g) {
    float r = rad(g.roulis);
    float p = rad(g.tangage);
    return {std::cos(r), std::sin(r) * std::cos(p), std::sin(r) * std::sin(p)};
}

static float bornerPas(float dt) {
    if (dt < 0.0f || dt > 0.25f) {
        return PAS_REMPLACEMENT;
    }
    return dt;
}

// Decalage de monde pour une image. manche.x : droite, manche.y : avant.
static V3 deplacement(bool juste, Regard g, V3 manche, float dt) {
    dt = bornerPas(dt);
    V3 avant = avantBrut(g);
    V3 droite = droiteBrute(g);

    if (juste) {
        avant.y = 0.0f;
        float longueur = std::sqrt(avant.x * avant.x + avant.z * avant.z);
        if (longueur <= 1e-4f) {
            return {0.0f, 0.0f, 0.0f};
        }
        avant = avant * (1.0f / longueur);
        droite = {-avant.z, 0.0f, avant.x};
    }
    return (avant * manche.y + droite * manche.x) * (VITESSE * dt);
}

// Une pose lue n'est jamais modifiee : on en fabrique une copie decalee.
struct Pose {
    V3 position;
};

static Pose decaler(const Pose& lue, V3 decalage) {
    return {lue.position + decalage};
}

struct Trace {
    std::vector<V3> tete, mainG, mainD;
    V3 decalageFinal;
};

static Trace simuler(bool juste, Regard g, V3 manche, int images) {
    const Pose teteLue = {{0.0f, 1.7f, 0.0f}};
    const Pose mainGLue = {{-0.25f, 1.1f, -0.35f}};
    const Pose mainDLue = {{0.25f, 1.25f, -0.45f}};

    Trace t;
    V3 decalage = {0.0f, 0.0f, 0.0f};
    for (int i = 0; i < images; ++i) {
        decalage = decalage + deplacement(juste, g, manche, PAS_REMPLACEMENT);
        t.tete.push_back(decaler(teteLue, decalage).position);
        t.mainG.push_back(decaler(mainGLue, decalage).position);
        t.mainD.push_back(decaler(mainDLue, decalage).position);
    }
    t.decalageFinal = decalage;
    return t;
}

// Ecriture d'un PNG sans compression (blocs stockes)

static uint32_t crc32(const uint8_t* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    for (size_t i = 0; i < n; ++i) {
        crc ^= d[i];
        for (int k = 0; k < 8; ++k) {
            crc = (crc >> 1) ^ (0xEDB88320u & (0u - (crc & 1u)));
        }
    }
    return crc;
}

static void ecrire32(std::vector<uint8_t>& v, uint32_t x) {
    v.push_back(uint8_t(x >> 24));
    v.push_back(uint8_t(x >> 16));
    v.push_back(uint8_t(x >> 8));
    v.push_back(uint8_t(x));
}

static void bloc(FILE* f, const char* type, const std::vector<uint8_t>& data) {
    std::vector<uint8_t> tete;
    ecrire32(tete, uint32_t(data.size()));
    std::fwrite(tete.data(), 1, 4, f);

    std::vector<uint8_t> corps(type, type + 4);
    corps.insert(corps.end(), data.begin(), data.end());
    std::fwrite(corps.data(), 1, corps.size(), f);

    std::vector<uint8_t> fin;
    ecrire32(fin, ~crc32(corps.data(), corps.size()));
    std::fwrite(fin.data(), 1, 4, f);
}

static bool ecrirePng(const char* nom, int w, int h, const std::vector<uint8_t>& rgb) {
    std::vector<uint8_t> brut;
    for (int y = 0; y < h; ++y) {
        brut.push_back(0);
        brut.insert(brut.end(), rgb.begin() + size_t(y) * w * 3, rgb.begin() + size_t(y + 1) * w * 3);
    }

    std::vector<uint8_t> z = {0x78, 0x01};
    size_t pos = 0;
    while (pos < brut.size()) {
        size_t n = brut.size() - pos;
        if (n > 65535) {
            n = 65535;
        }
        bool dernier = (pos + n == brut.size());
        z.push_back(dernier ? 1 : 0);
        z.push_back(uint8_t(n & 0xFF));
        z.push_back(uint8_t(n >> 8));
        z.push_back(uint8_t(~n & 0xFF));
        z.push_back(uint8_t((~n >> 8) & 0xFF));
        z.insert(z.end(), brut.begin() + pos, brut.begin() + pos + n);
        pos += n;
    }
    uint32_t a = 1, b = 0;
    for (uint8_t c : brut) {
        a = (a + c) % 65521;
        b = (b + a) % 65521;
    }
    ecrire32(z, (b << 16) | a);

    FILE* f = std::fopen(nom, "wb");
    if (!f) {
        return false;
    }
    const uint8_t signature[8] = {0x89, 'P', 'N', 'G', 0x0D, 0x0A, 0x1A, 0x0A};
    std::fwrite(signature, 1, 8, f);
    std::vector<uint8_t> ihdr;
    ecrire32(ihdr, uint32_t(w));
    ecrire32(ihdr, uint32_t(h));
    ihdr.insert(ihdr.end(), {8, 2, 0, 0, 0});
    bloc(f, "IHDR", ihdr);
    bloc(f, "IDAT", z);
    bloc(f, "IEND", {});
    std::fclose(f);
    return true;
}

// Dessin 

static const int W = 640;
static const int H = 480;

struct Image {
    std::vector<uint8_t> px = std::vector<uint8_t>(size_t(W) * H * 3);

    void point(int x, int y, uint8_t r, uint8_t g, uint8_t b) {
        if (x < 0 || y < 0 || x >= W || y >= H) {
            return;
        }
        size_t i = (size_t(y) * W + x) * 3;
        px[i] = r;
        px[i + 1] = g;
        px[i + 2] = b;
    }

    void rect(int x0, int y0, int x1, int y1, uint8_t r, uint8_t g, uint8_t b) {
        for (int y = y0; y < y1; ++y) {
            for (int x = x0; x < x1; ++x) {
                point(x, y, r, g, b);
            }
        }
    }

    void disque(int cx, int cy, int rayon, uint8_t r, uint8_t g, uint8_t b) {
        for (int y = -rayon; y <= rayon; ++y) {
            for (int x = -rayon; x <= rayon; ++x) {
                if (x * x + y * y <= rayon * rayon) {
                    point(cx + x, cy + y, r, g, b);
                }
            }
        }
    }
};

static int pxX(float z) {
    return 40 + int((-z + 0.5f) * 80.0f);
}

static int pxY(float y) {
    return 40 + int((2.2f - y) * 80.0f);
}

static void dessiner(const char* nom, const Trace& t) {
    Image im;
    im.rect(0, 0, W, H, 200, 220, 240);
    im.rect(0, pxY(0.0f), W, H, 120, 85, 55);
    im.rect(0, pxY(0.0f), W, pxY(0.0f) + 2, 40, 30, 20);

    // Table ancree dans le monde, a trois metres devant le depart.
    const int tg = pxX(-2.6f);
    const int td = pxX(-3.4f);
    im.rect(tg, pxY(0.8f), td, pxY(0.8f) + 6, 90, 90, 90);
    im.rect(tg, pxY(0.8f), tg + 5, pxY(0.0f), 90, 90, 90);
    im.rect(td - 5, pxY(0.8f), td, pxY(0.0f), 90, 90, 90);

    for (size_t i = 0; i < t.tete.size(); i += 3) {
        im.disque(pxX(t.tete[i].z), pxY(t.tete[i].y), 4, 30, 80, 200);
        im.disque(pxX(t.mainG[i].z), pxY(t.mainG[i].y), 3, 40, 160, 60);
        im.disque(pxX(t.mainD[i].z), pxY(t.mainD[i].y), 3, 230, 130, 20);
    }
    if (!ecrirePng(nom, W, H, im.px)) {
        std::fprintf(stderr, "ecriture de %s impossible\n", nom);
    }
}

int main() {
    const char* fautif = std::getenv("FAUTIF");
    bool juste = !(fautif && fautif[0] == '1');
    const char* nomEnv = std::getenv("NOM_CAPTURE");
    std::string nom = nomEnv ? nomEnv : (juste ? "corrige.png" : "regard-bas.png");

    // Geste de la capture
    const int images = 144;
    Trace t = simuler(juste, {-60.0f, 0.0f}, {0.0f, 1.0f, 0.0f}, images);
    dessiner(nom.c_str(), t);

    std::printf("version %s, capture %s\n", juste ? "juste" : "fautive", nom.c_str());
    std::printf("images %d\n", images);
    std::printf("tete y : debut %.3f, fin %.3f\n", t.tete.front().y, t.tete.back().y);
    std::printf("decalage final : %.3f %.3f %.3f\n", t.decalageFinal.x, t.decalageFinal.y,
                t.decalageFinal.z);
    float debutG = t.tete.front().y - t.mainG.front().y;
    float finG = t.tete.back().y - t.mainG.back().y;
    std::printf("hauteur tete moins main gauche : debut %.3f, fin %.3f\n", debutG, finG);

    // Les quatre cas, une seconde de manche a fond (72 images).
    struct Cas {
        const char* nom;
        Regard g;
        V3 manche;
    };
    const Cas cas[] = {
        {"regard_bas_60", {-60.0f, 0.0f}, {0.0f, 1.0f, 0.0f}},
        {"regard_haut_60", {60.0f, 0.0f}, {0.0f, 1.0f, 0.0f}},
        {"tete_inclinee_30_droite", {0.0f, 30.0f}, {1.0f, 0.0f, 0.0f}},
        {"regard_vertical_90", {-90.0f, 0.0f}, {0.0f, 1.0f, 0.0f}},
    };
    std::printf("cas version dx dy dz au_sol\n");
    for (const Cas& c : cas) {
        for (int v = 0; v < 2; ++v) {
            Trace u = simuler(v == 1, c.g, c.manche, 72);
            V3 d = u.decalageFinal;
            std::printf("%s %s %.3f %.3f %.3f %.3f\n", c.nom, v == 1 ? "juste" : "naturelle", d.x,
                        d.y, d.z, std::sqrt(d.x * d.x + d.z * d.z));
        }
    }
    return 0;
}
