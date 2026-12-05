#include <iostream>
#include <string>

int main() {
    long long seuil = 0, cadenceMin = 0;
    int n = 0;
    std::cin >> seuil >> cadenceMin >> n;

    int attentes = 0;
    int saines = 0;

    for (int i = 0; i < n; ++i) {
        std::string nom;
        long long gpu = 0, cpu = 0, cadence = 0;
        std::cin >> nom >> gpu >> cpu >> cadence;

        bool gpuGrand = gpu >= seuil;
        bool cpuGrand = cpu >= seuil;
        std::string verdict;

        if (gpuGrand && cpuGrand) {
            verdict = gpu >= cpu ? "LES DEUX GPU" : "LES DEUX CPU";
        } else if (gpuGrand) {
            verdict = "CARTE";
        } else if (cpuGrand) {
            verdict = "PROCESSEUR";
        } else if (cadence < cadenceMin) {
            verdict = "ATTENTE";
            ++attentes;
        } else {
            verdict = "RIEN A FAIRE";
            ++saines;
        }
        std::cout << nom << " " << verdict << "\n";
    }

    std::cout << "ATTENTES " << attentes << "\n";
    std::cout << "SAINES " << saines << "\n";
    return 0;
}
