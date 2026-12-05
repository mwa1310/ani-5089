Une pose est une position et un quaternion unitaire. `apply_pose` tourne le point par le quaternion, puis ajoute la position : R p + t. Le programme lit `qx qy qz qw px py pz x y z` et affiche le point transformé, quatre décimales.

Cas 1, pose identité, point (1, 2, 3) :
```
1.0000 2.0000 3.0000
```
Rien ne bouge.

Cas 2, translation (5, 0, 0) seule, point (1, 0, 0) :
```
6.0000 0.0000 0.0000
```

Cas 3, rotation de 90° autour de +y, sans translation, point (0, 0, -1) (devant) :
```
-1.0000 0.0000 0.0000
```
Une rotation de 90° autour de +y envoie (x, z) sur (z, -x) : le point de devant se retrouve à gauche.

Cas 4, rotation de 90° autour de +y et translation (1, 2, 3), point (0, 0, -1) :
```
0.0000 2.0000 3.0000
```
On tourne d'abord, ce qui donne (-1, 0, 0), puis on déplace de (1, 2, 3).

Cas 5, même pose, point (0.5, -1, 2) :
```
3.0000 1.0000 2.5000
```
Rotation : (0,5 ; -1 ; 2) devient (2 ; -1 ; -0,5), puis translation : (3 ; 1 ; 2,5).

Les valeurs nulles sont affichées `0.0000` et non `-0.0000` : le quaternion de 90° est donné par 0,70710678, et l'arrondi en `float` laisse des résidus de l'ordre de 10^-8, de signe quelconque, que le programme ramène à zéro avant l'affichage.
