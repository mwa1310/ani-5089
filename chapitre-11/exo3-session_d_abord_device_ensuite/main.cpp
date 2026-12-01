#include <iostream>
#include <string>

int main() {
    int n = 0;
    if (!(std::cin >> n)) {
        n = 0;
    }

    bool session = false;
    bool exigences = false;
    bool device = false;
    bool complet = false;
    int fautes = 0;
    int repli = 0;

    for (int i = 1; i <= n; ++i) {
        std::string geste;
        if (!(std::cin >> geste)) {
            break;
        }

        const char* faute = nullptr;

        if (geste == "SESSION") {
            if (session) {
                faute = "DEJA CREEE";
            } else {
                session = true;
            }
        } else if (geste == "EXIGENCES") {
            if (!session) {
                faute = "PAS DE SESSION";
            } else {
                exigences = true;
            }
        } else if (geste == "DEVICE") {
            if (device) {
                faute = "DEJA CREE";
            } else if (!session) {
                faute = "SANS SESSION";
            } else if (!exigences) {
                device = true;
                complet = false;
                faute = "EXIGENCES IGNOREES";
            } else {
                device = true;
                complet = true;
            }
        } else if (geste == "LIER") {
            if (!device) {
                faute = "PAS DE DEVICE";
            } else if (!complet) {
                faute = "LIAISON ECHOUE";
                repli = 1;
            }
        }

        if (faute != nullptr) {
            ++fautes;
        }
        std::cout << i << " " << geste << " " << (faute != nullptr ? faute : "OK") << "\n";
    }

    std::cout << "FAUTES " << fautes << "\n";
    std::cout << "REPLI " << repli << "\n";
    return 0;
}
