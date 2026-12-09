#include <iostream>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <vector>

int main() {
    std::string ligne;

    if (!std::getline(std::cin, ligne)) return 0;
    int n = 0;
    try { n = std::stoi(ligne); } catch (...) { return 0; }

    std::map<std::string, std::set<std::string>> besoins;
    for (int i = 0; i < n; ++i) {
        if (!std::getline(std::cin, ligne)) break;
        std::istringstream flux(ligne);
        std::string nom;
        if (!(flux >> nom)) continue;
        besoins[nom];
        std::string dep;
        while (flux >> dep) besoins[nom].insert(dep);
    }

    int m = 0;
    if (!(std::cin >> m)) m = 0;

    // 1. La liste complete, comme a l'exercice precedent.
    std::set<std::string> liste;
    std::vector<std::string> aVisiter;
    for (int i = 0; i < m; ++i) {
        std::string mot;
        if (!(std::cin >> mot)) break;
        if (liste.insert(mot).second) aVisiter.push_back(mot);
    }
    while (!aVisiter.empty()) {
        std::string courant = aVisiter.back();
        aVisiter.pop_back();
        auto it = besoins.find(courant);
        if (it == besoins.end()) continue;
        for (const std::string& dep : it->second) {
            if (liste.insert(dep).second) aVisiter.push_back(dep);
        }
    }

    // 2. Pour chaque module, combien de modules de la liste ont besoin de lui.
    std::map<std::string, int> reclame;
    for (const std::string& nom : liste) reclame[nom] = 0;
    for (const std::string& nom : liste) {
        auto it = besoins.find(nom);
        if (it == besoins.end()) continue;
        for (const std::string& dep : it->second) ++reclame[dep];
    }

    // 3. Les modules dont personne n'a besoin sortent d'abord, le premier par ordre alphabetique.
    std::set<std::string> libres;
    for (const auto& p : reclame) {
        if (p.second == 0) libres.insert(p.first);
    }

    // 4. Chaque module sorti est retire des besoins des autres.
    std::vector<std::string> ordre;
    while (!libres.empty()) {
        std::string courant = *libres.begin();
        libres.erase(libres.begin());
        ordre.push_back(courant);

        auto it = besoins.find(courant);
        if (it == besoins.end()) continue;
        for (const std::string& dep : it->second) {
            if (--reclame[dep] == 0) libres.insert(dep);
        }
    }

    // 5. S'il reste des modules sans candidat a zero, il y a un cycle.
    if (ordre.size() != liste.size()) {
        std::cout << "CYCLE\n";
        return 0;
    }

    for (const std::string& nom : ordre) std::cout << nom << "\n";
    return 0;
}
