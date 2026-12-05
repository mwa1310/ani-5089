Les trois fonctions fixent la convention du module une seule fois : `Avant()` rend (0, 0, -1), `Haut()` rend (0, 1, 0) et `Droite()` rend (1, 0, 0). La convention est celle d'OpenXR : main droite, l'avant regarde les z négatifs, +y vers le haut, +x vers la droite. Le programme lit un point (x, y, z) et affiche, dans cet ordre, son produit scalaire avec Avant, Haut et Droite, une valeur par ligne, quatre décimales.

Point (1, 2, 3) :
```
-3.0000
2.0000
1.0000
```
Le point est derrière (z positif) : sa composante vers l'avant est négative, -3. Il est à 2 m au-dessus de l'origine et à 1 m à droite.

Point (0, 0, -5), droit devant :
```
5.0000
0.0000
0.0000
```
Il est à 5 m devant, ni en haut ni sur le côté.

Point (2.5, -1.25, 0.75) :
```
-0.7500
-1.2500
2.5000
```
Il est un peu derrière (0,75 m), plus bas (1,25 m) et à droite (2,5 m).

Ce que cela montre : comme les trois directions sont unitaires et perpendiculaires, chaque produit scalaire est exactement la distance du point le long de cette direction. Le signe de la composante avant est l'inverse de celui de z, ce qui est le piège de la convention : le jour où l'on tape `position.z -= vitesse` en se demandant si le signe est bon, il faut passer par `Avant()`, qui répond une fois pour tout le programme.
