Fonction écrite à la main : `Inverser(pose)` rend l'orientation conjuguée (x, y, z changés de signe, w inchangé) et la position opposée, tournée par ce conjugué. Le programme applique la pose à un point, puis l'inverse au résultat, et affiche l'écart au point de départ.

Entrée : `qx qy qz qw px py pz x y z`.

Cas 1, pose identité, point (1, 2, 3) :
```
Apres la pose : 1.0000 2.0000 3.0000
Apres l'inverse : 1.0000 2.0000 3.0000
Ecart (norme) : 0.00000000
```

Cas 2, rotation de 90° autour de +y, translation (1, 2, 3), point (0.5, -1, 2) :
```
Apres la pose : 3.0000 1.0000 2.5000
Apres l'inverse : 0.5000 -1.0000 2.0000
Ecart (norme) : 0.00000053
```

Cas 3, rotation de 70° autour de (1, 2, 3), translation (-0.3, 1.6, 2.2), point (4, -5, 6) :
```
Apres la pose : 8.4129 2.5247 2.6792
Apres l'inverse : 4.0000 -5.0000 6.0000
Ecart (norme) : 0.00000048
```

Cas 4, rotation de -135° autour de +z, translation (10, 0, -3), point (0.001, 0.002, 0.003) :
```
Apres la pose : 10.0007 -0.0021 -2.9970
Apres l'inverse : 0.0010 0.0020 0.0030
Ecart (norme) : 0.00000117
```

Interprétation : l'écart est nul dans le cas identité, et de l'ordre de 10^-7 dans les trois autres. C'est le bruit d'arrondi attendu d'un calcul en `float`, dont la précision relative est d'environ 6 x 10^-8 par opération, sur des coordonnées de l'ordre de 1 à 10. Le plus grand écart (1,17 x 10^-6) est celui du cas 4, qui a la plus grande translation (10 m). L'inverse est donc exacte aux arrondis près.

Pourquoi cela marche : appliquer la pose donne R p + t. Pour revenir, on veut R^-1 (p' - t) = R^-1 p' - R^-1 t. Le conjugué d'un quaternion unitaire est son inverse, donc la rotation inverse est celle du conjugué, et la nouvelle translation est bien - (R^-1 t), tournée par le conjugué.
