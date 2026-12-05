Fonction `extrapoler(pose, vLin, vAng, dt)` : la position avance de vLin x dt, et l'orientation est multipliée à gauche par la petite rotation d'angle |vAng| x dt autour de l'axe de vAng (vitesses exprimées dans le repère du monde). Si la vitesse angulaire est nulle, l'axe n'est pas défini : on ne tourne pas, et aucune division par zéro n'est faite.

Entrée : `qx qy qz qw px py pz vx vy vz wx wy wz dt`. Sortie : `qx qy qz qw px py pz`, quatre décimales.

Cas 1, aucune vitesse, dt = 0,1 s :
```
entrée : 0 0 0 1  0 1.7 0  0 0 0  0 0 0  0.1
sortie : 0.0000 0.0000 0.0000 1.0000 0.0000 1.7000 0.0000
```
La pose n'a pas bougé, et la vitesse angulaire nulle est traitée sans erreur.

Cas 2, vitesse linéaire de 1 m/s sur x, dt = 0,1 s :
```
entrée : 0 0 0 1  0 1.7 0  1 0 0  0 0 0  0.1
sortie : 0.0000 0.0000 0.0000 1.0000 0.1000 1.7000 0.0000
```
La position avance de 10 cm.

Cas 3, tête qui tourne de 180°/s (3,14159265 rad/s) autour de +y, dt = 0,05 s, soit 9° :
```
entrée : 0 0 0 1  0 1.7 0  0 0 0  0 3.14159265 0  0.05
sortie : 0.0000 0.0785 0.0000 0.9969 0.0000 1.7000 0.0000
```
Vérification : un quaternion de 9° a pour y sin(4,5°) = 0,0785 et pour w cos(4,5°) = 0,9969.

Cas 4, les deux vitesses ensemble, dt = 0,1 s (18°) :
```
entrée : 0 0 0 1  0 1.7 0  0.3 0 -0.2  0 3.14159265 0  0.1
sortie : 0.0000 0.1564 0.0000 0.9877 0.0300 1.7000 -0.0200
```
Vérification : sin(9°) = 0,1564 et cos(9°) = 0,9877, la position avance de (0,03 ; 0 ; -0,02).

Cas 5, pose déjà tournée de 45° autour de +y, vitesse linéaire (0, 0, -0,5), dt = 0,5 s :
```
entrée : 0 0.38268343 0 0.92387953  -1 1.6 2  0 0 -0.5  0 0 0  0.5
sortie : 0.0000 0.3827 0.0000 0.9239 -1.0000 1.6000 1.7500
```
L'orientation est inchangée et la position avance de 0,25 m en z.

Cas 6, rotation autour d'un axe différent de celui de la pose (90° autour de +y, vitesse angulaire de 1 rad/s autour de +x, dt = 0,1 s) :
```
entrée : 0 0.70710678 0 0.70710678  1 2 3  0.1 0.2 0.3  1 0 0  0.1
sortie : 0.0353 0.7062 0.0353 0.7062 1.0100 2.0200 3.0300
```
Le quaternion de sortie reste de norme 1 (0,0353² + 0,7062² + 0,0353² + 0,7062² = 1,0000), car la sortie est renormalisée.
