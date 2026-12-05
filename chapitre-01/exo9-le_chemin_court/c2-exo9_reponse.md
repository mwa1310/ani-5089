Fonction `vitesseAngulaire(q0, q1, dt, cheminCourt)` : on forme dq = q1 x conjugué(q0), qui est la rotation qui mène de q0 à q1. Avec le forçage, si dq.w est négatif on change le signe des quatre composantes de dq (deux quaternions opposés décrivent la même rotation) : l'angle 2 x atan2(|v|, w) est alors au plus de 180°. On divise ensuite par dt.

Entrée : `qx0 qy0 qz0 qw0 qx1 qy1 qz1 qw1 dt`.

Deux quaternions pour lesquels le résultat devient absurde sans le forçage : une rotation autour de +y de 359°, puis de 1°, séparées de dt = 0,011 s (90 Hz). Le vrai mouvement est de 2° dans le bon sens, soit environ 182°/s, une vitesse de tête réaliste. Les deux quaternions sont :
```
q0 = (0, 0.0087265, 0, -0.99996192)   (359°)
q1 = (0, 0.0087265, 0,  0.99996192)   (1°)
```
Résultats :
```
Avec le chemin court : 0.0000 3.1733 0.0000 rad/s (181.8 deg/s sur y)
Sans le chemin court : 0.0000 -568.0253 0.0000 rad/s (-32545.5 deg/s sur y)
```
Avec le forçage : 3,1733 rad/s, soit 181,8°/s, ce qui est bien 2° en 11 ms.
Sans le forçage : -568,0253 rad/s, soit -32 545,5°/s, dans le mauvais sens et près de 180 fois trop vite. Le produit dq a un w de -0,99985 : l'angle calculé est 2 x atan2(0,01745 ; -0,99985), donc près de 358° au lieu de 2°, puis divisé par 0,011 s.

Contrôle : quand les deux quaternions sont déjà du bon côté, les deux versions donnent la même valeur. Avec 10° puis 30° autour de +y, les deux versions donnent 31,7333 rad/s (1818,2°/s), et c'est le résultat attendu pour 20° en 11 ms. Le forçage ne change rien quand il n'a pas lieu d'être.
