#include <iostream>
#include <string>

enum class Deplacement { Teleportation, Continu };
enum class Rotation { Crans, Continue };

struct Reglages {
    Deplacement deplacement = Deplacement::Teleportation;
    Rotation rotation = Rotation::Crans;
    int angleCran = 30;
    bool vignettage = true;
};

static std::string lireLigne(const std::string& question) {
    std::cout << question << " ";
    std::string ligne;
    std::getline(std::cin, ligne);
    return ligne;
}

static Reglages proposer() {
    Reglages r;
    std::cout << "Reglages (entree pour garder le choix prudent). Vous pourrez les changer a tout moment.\n";

    std::string rep = lireLigne("Deplacement : 1 teleportation (defaut), 2 continu ?");
    if (rep == "2") {
        r.deplacement = Deplacement::Continu;
    }

    rep = lireLigne("Rotation : 1 par crans (defaut), 2 continue ?");
    if (rep == "2") {
        r.rotation = Rotation::Continue;
    }

    if (r.rotation == Rotation::Crans) {
        rep = lireLigne("Angle des crans en degres : 15, 30 (defaut), 45 ?");
        if (rep == "15" || rep == "45") {
            r.angleCran = std::stoi(rep);
        }
    }

    rep = lireLigne("Vignettage au mouvement : 1 actif (defaut), 2 coupe ?");
    if (rep == "2") {
        r.vignettage = false;
    }
    return r;
}

int main() {
    Reglages r = proposer();

    std::cout << "Deplacement : " << (r.deplacement == Deplacement::Teleportation ? "teleportation" : "continu") << "\n";
    std::cout << "Rotation : " << (r.rotation == Rotation::Crans ? "crans" : "continue") << "\n";
    if (r.rotation == Rotation::Crans) {
        std::cout << "Angle des crans : " << r.angleCran << "\n";
    }
    std::cout << "Vignettage : " << (r.vignettage ? "actif" : "coupe") << "\n";
    std::cout << "Premiere experience (simulee)\n";
    return 0;
}
