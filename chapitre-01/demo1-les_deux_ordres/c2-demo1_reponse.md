Protocole : un livre posé sur la table, un coin sur une marque de départ O (un petit bout de ruban adhésif). Le point suivi est le centre du livre, à 10 cm de la marque. L'avant de la table est le côté opposé à moi. Le quart de tour se fait vers la gauche, vu de dessus, en pivotant autour de la marque comme avec un compas dont la pointe est plantée en O. « Avancer de vingt centimètres » veut dire glisser le livre de 20 cm vers le fond de la table, sans le tourner.

Ordre 1 : je tourne d'un quart de tour, puis j'avance de 20 cm. Le centre du livre finit à 30 cm de la marque, droit vers le fond de la table.
Ordre 2 : j'avance de 20 cm, puis je tourne d'un quart de tour autour de la marque. Le livre a glissé, puis tourne autour de O comme sur un compas : le centre finit à 20 cm à gauche de l'axe et à 10 cm vers l'avant.

Les deux positions finales ne sont pas les mêmes, à 28 cm l'une de l'autre. Croquis, vu de dessus (une colonne vaut 5 cm, une ligne vaut 5 cm, l'avant est en haut) :

```
 A : ordre 1, centre du livre
 B : ordre 2, centre du livre
 S : départ, centre du livre
 O : marque

 z = -0,30   |     A   |
 z = -0,25   |         |
 z = -0,20   |         |
 z = -0,15   |         |
 z = -0,10   | B       |
 z = -0,05   |         |
 z =  0,00   |     O S |
              -0,25 ... +0,15  (x en mètres)
```

Même calcul en code (`c2-demo1.cpp`). Point de départ (0,10 ; 0 ; 0), translation (0 ; 0 ; -0,20), rotation de 90° autour de +y :
```
Je tourne, puis j'avance : 0.0000 0.0000 -0.3000   (matrice T * R)
  controle, R puis T pas a pas : 0.0000 0.0000 -0.3000
J'avance, puis je tourne : -0.2000 0.0000 -0.1000   (matrice R * T)
  controle, T puis R pas a pas : -0.2000 0.0000 -0.1000
Distance entre les deux positions finales : 0.2828 m
```
Le code donne les mêmes positions que la table : (0 ; -0,30) pour l'ordre 1 et (-0,20 ; -0,10) pour l'ordre 2.

Quelle opération écrit T * R et laquelle écrit R * T ? Avec des vecteurs colonnes, la matrice la plus à droite agit en premier sur le point. « Je tourne, puis j'avance » s'écrit donc T * R (R est appliquée d'abord, T ensuite), et « j'avance, puis je tourne » s'écrit R * T. Je l'ai vérifié dans le code : le produit T * R appliqué au point donne la même chose que R puis T pas à pas, et pareil pour R * T.

Ce qui trompe : on lit les phrases de gauche à droite et on écrit les matrices dans le même ordre, donc on écrit spontanément R * T pour « je tourne puis j'avance ». C'est l'inverse. L'ordre d'écriture est l'inverse de l'ordre dans le temps. C'est la raison pour laquelle le chapitre fixe l'ordre une fois pour toutes : on tourne d'abord, on déplace ensuite, ce qui s'écrit R * p + t.
