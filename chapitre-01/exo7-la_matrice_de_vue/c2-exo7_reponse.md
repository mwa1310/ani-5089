Deux versions de la matrice de vue : `inversionGenerale` (élimination de Gauss-Jordan sur la matrice de la pose, qui rend l'identité devant une matrice qu'elle ne sait pas inverser) et `vueDirecte` (conjugué du quaternion, translation opposée tournée par ce conjugué). Les matrices sont affichées ligne par ligne.

Pose 1, rotation 90° autour de +y, translation (1, 2, 3). Les deux versions donnent :
```
 0.000000  0.000000 -1.000000  3.000000
 0.000000  1.000000  0.000000 -2.000000
 1.000000  0.000000  0.000000 -1.000000
 0.000000  0.000000  0.000000  1.000000
```
Écart maximal sur les 16 coefficients : 0,00000048. Aucun coefficient ne diffère de plus de 10^-6.

Pose 2, rotation 70° autour de (1, 2, 3), translation (-0,3 ; 1,6 ; 2,2). Les deux versions donnent :
```
 0.389019  0.847427 -0.361291 -0.444338
-0.659433  0.530014  0.533135 -2.218750
 0.643283  0.030848  0.765007 -1.539388
 0.000000  0.000000  0.000000  1.000000
```
Écart maximal : 0,00000018. Aucun coefficient ne diffère de plus de 10^-6.

Les deux méthodes donnent donc les mêmes seize coefficients aux arrondis près.

Pose dégénérée : quaternion (0, 0, 0, 0), translation (1, 2, 3), c'est-à-dire ce qu'on obtient d'un suivi non initialisé. Sa matrice :
```
 0.000000  0.000000  0.000000  1.000000
 0.000000  0.000000  0.000000  2.000000
 0.000000  0.000000  0.000000  3.000000
 0.000000  0.000000  0.000000  1.000000
```
Son déterminant est 0,00000000. Ce que rend l'inversion générale :
```
 1.000000  0.000000  0.000000  0.000000
 0.000000  1.000000  0.000000  0.000000
 0.000000  0.000000  1.000000  0.000000
 0.000000  0.000000  0.000000  1.000000
```
C'est exactement l'identité, sans aucun message ni code d'erreur. Le programme continue, et la caméra est à l'origine du monde, orientée par défaut.

Pour comparaison, la construction directe appliquée à la même pose donne une matrice dont la partie rotation est nulle et dont la translation est (-1, -2, -3). Elle n'est pas non plus valide, mais elle n'a pas l'apparence d'une matrice correcte : tous les points sont écrasés au même endroit, ce qui se voit tout de suite. Ce comportement vient du quaternion nul lui-même, que ni l'une ni l'autre version ne corrige. Le gain de la version directe est donc de ne pas masquer le problème sous une identité d'apparence valide, et en plus de ne pas coûter une inversion de matrice 4x4.
