Programme mesuré : `programme.cpp`, qui efface un tampon de 1920 x 1080 pixels (4 canaux) à chaque image, 1000 fois de suite. Compilé avec `g++ -std=c++17 -O2`.

- Image la plus longue : 0,628 ms (image numéro 726)
- Images au-dessus de 11 ms : 0 sur 1000

Pour information : image moyenne 0,359 ms, médiane 0,336 ms. La pire image est environ 1,7 fois la moyenne, ce qui rappelle qu'il faut juger sur la pire image et non sur la moyenne.

Est-ce que ce programme tiendrait dans un casque ? Pour son travail seul, oui : 0,628 ms pour la pire image contre 11,1 ms à 90 Hz, soit moins de 6 % du budget. Mais il ne fait qu'effacer l'écran, ce qui est le travail le plus léger possible. Il ne dit rien du reste du pipeline (pose, composition, affichage), qui doit lui aussi tenir dans les 20 ms. Les mesures sont celles de la machine où j'ai fait tourner le programme, elles sont à refaire sur l'appareil cible.
