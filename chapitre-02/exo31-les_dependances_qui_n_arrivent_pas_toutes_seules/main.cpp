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

    std::map<std::string, std::vector<std::string>> besoins;
    for (int i = 0; i < n; ++i) {
        if (!std::getline(std::cin, ligne)) break;
        std::istringstream flux(ligne);
        std::string nom;
        if (!(flux >> nom)) continue;
        std::string dep;
        while (flux >> dep) besoins[nom].push_back(dep);
    }

    int m = 0;
    if (!(std::cin >> m)) m = 0;

    std::set<std::string> resultat;
    std::vector<std::string> aVisiter;
    for (int i = 0; i < m; ++i) {
        std::string mot;
        if (!(std::cin >> mot)) break;
        if (resultat.insert(mot).second) aVisiter.push_back(mot);
    }

    while (!aVisiter.empty()) {
        std::string courant = aVisiter.back();
        aVisiter.pop_back();

        auto it = besoins.find(courant);
        if (it == besoins.end()) continue;  

        for (const std::string& dep : it->second) {
            if (resultat.insert(dep).second) aVisiter.push_back(dep);
        }
    }

    for (const std::string& nom : resultat) std::cout << nom << "\n";
    return 0;
}
