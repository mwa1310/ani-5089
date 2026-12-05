Bras à trois segments, dimensions en mètres : épaule à l'origine, coude à un bras de distance (0,30 m) dans le repère de l'épaule, main à un avant-bras du coude (0,25 m) dans le repère du coude. Le coude est plié de 90° autour de +y : sa pose locale tourne donc l'avant-bras par rapport au bras. La pose de chaque articulation dans le monde est obtenue en composant celle de son parent (parent d'abord) avec la sienne.

Sorties du programme :

Épaule immobile :
```
Coude : 0.3000 0.0000 0.0000
Main : 0.3000 0.0000 -0.2500
```

Épaule tournée de 90° autour de +y :
```
Coude : 0.0000 0.0000 -0.3000
Main : -0.2500 0.0000 -0.3000
Ecart main / main de repos tournee : 0.00000000
```

Épaule tournée de 90° autour de +x :
```
Coude : 0.3000 0.0000 0.0000
Main : 0.3000 0.2500 0.0000
Ecart main / main de repos tournee : 0.00000003
```

Épaule tournée de 35° autour de +z :
```
Coude : 0.2457 0.1721 0.0000
Main : 0.2457 0.1721 -0.2500
Ecart main / main de repos tournee : 0.00000001
```

Vérification que la main suit : pour chaque rotation de l'épaule, j'ai comparé la position de la main obtenue par la composition avec la main au repos tournée directement par l'épaule (l'épaule étant à l'origine, c'est ce que doit donner la composition). L'écart est de 0 à 3 x 10^-8, c'est-à-dire au niveau de l'arrondi. Les longueurs sont aussi conservées dans les quatre cas : épaule-coude 0,3000 et coude-main 0,2500. Le bras tourne donc comme un bloc rigide, sans qu'on ait rien dit à la main.

Exemple lu à la main, rotation de 90° autour de +y : la main au repos est en (0,30 ; 0 ; -0,25). Tourner de 90° autour de +y envoie (x, z) sur (z, -x), soit (-0,25 ; 0 ; -0,30), ce que le programme affiche.
