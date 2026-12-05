Deux fonctions : `apply_pose` (rotation puis translation, R p + t) et `apply_pose_translate_then_rotate` (translation puis rotation, R (p + t)). Le programme lit `qx qy qz qw px py pz x y z` et affiche deux lignes : le résultat de la première, puis celui de la seconde, pour le même point.

Cas général : rotation de 90° autour de +y, translation (1, 2, 3), point (0, 0, -1).
```
0.0000 2.0000 3.0000
2.0000 2.0000 -1.0000
```
Les deux résultats sont différents.

Pose et point pour lesquels les deux coïncident : rotation de 90° autour de +y, translation (0, 5, 0), point (1, 2, 3).
```
3.0000 7.0000 -1.0000
3.0000 7.0000 -1.0000
```
Même pose, un point très différent, (-7, 100, 0.5) :
```
0.5000 105.0000 7.0000
0.5000 105.0000 7.0000
```
Les deux coïncident encore : le point n'intervient pas dans la condition.

Pourquoi ils coïncident dans le second cas : les deux ordres s'écrivent R p + t et R (p + t) = R p + R t. Ils sont égaux exactement quand R t = t, c'est-à-dire quand la translation est invariante par la rotation. Le point p disparaît de cette condition, donc l'égalité ne dépend que de la pose. Un vecteur est invariant par une rotation s'il est aligné sur son axe : ici la translation (0, 5, 0) est selon +y, l'axe de rotation, donc la tourner ne change rien.

Les cas triviaux sont aussi des coïncidences : une rotation nulle (identité) avec une translation quelconque, et une translation nulle avec une rotation quelconque. Le programme le confirme :
```
pose identité, translation (1, 2, 3), point (4, 5, 6) :
5.0000 7.0000 9.0000
5.0000 7.0000 9.0000

rotation de 90° autour de +y, translation nulle, point (1, 2, 3) :
3.0000 2.0000 -1.0000
3.0000 2.0000 -1.0000
```

Ce que cela dit sur l'ordre en général : il n'est presque jamais indifférent. Faire tourner un point après l'avoir déplacé fait aussi tourner le déplacement, sauf quand ce déplacement est sur l'axe de la rotation. Dans le cas général ci-dessus, l'ordre inverse fait partir le point en orbite autour de l'origine du monde au lieu de le faire tourner sur lui-même. C'est pourquoi la convention d'une pose est fixée une fois : on tourne d'abord, on déplace ensuite.
