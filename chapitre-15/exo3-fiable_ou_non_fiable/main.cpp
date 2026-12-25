#include <iostream>
#include <string>

int main() {
    int nombre = 0;
    if (!(std::cin >> nombre)) {
        return 0;
    }

    int fautes = 0;
    int correctes = 0;

    for (int i = 0; i < nombre; ++i) {
        std::string donnee;
        std::string canal;
        std::cin >> donnee >> canal;

        std::string nature = "INCONNUE";
        if (donnee == "POSE_TETE" || donnee == "POSE_MAINS") {
            nature = "ETAT";
        }
        else if (donnee == "OBJET_PRIS" || donnee == "MUR_POSE" || donnee == "ARRIVEE") {
            nature = "EVENEMENT";
        }

        std::string verdict = "INCONNU";
        if (nature == "ETAT") {
            if (canal == "FIABLE") {
                verdict = "TROP CHER";
                fautes += 1;
            }
            else {
                verdict = "OK";
                correctes += 1;
            }
        }
        else if (nature == "EVENEMENT") {
            if (canal == "NON_FIABLE") {
                verdict = "PERDU UN JOUR";
                fautes += 1;
            }
            else {
                verdict = "OK";
                correctes += 1;
            }
        }

        std::cout << donnee << ' ' << nature << ' ' << verdict << '\n';
    }

    std::cout << "FAUTES " << fautes << '\n';
    std::cout << "CORRECTES " << correctes << '\n';
    return 0;
}
