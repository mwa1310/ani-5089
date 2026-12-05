Situation : la tête n'a tourné que de 0,2° autour de +y entre deux échantillons séparés de 11 ms (une vitesse de l'ordre de 18°/s, très lente). Mais le second quaternion est donné avec le signe opposé, ce qui décrit la même rotation : q0 = (0, 0, 0, 1) et q1 = (0, -0,001745, 0, -0,999998). Le delta se lit alors comme un tour presque complet.

Sans le forçage, la sortie de `c2-demo3.cpp` :
```
Rotation reelle entre les deux orientations : 0.2 deg en 11 ms
Sans le forcage : 0.0000 -570.8813 0.0000 rad/s (-32709.1 deg/s sur y)
```
La vitesse calculée est de -32 709°/s, dans le mauvais sens, alors que la tête bouge à peine.

Les trois lignes ajoutées, juste après le calcul de `dq` :
```cpp
if (dq.w < 0.0f) {
    dq = { -dq.x, -dq.y, -dq.z, -dq.w };
}
```

Après ajout :
```
Avec le forcage : 0.0000 0.3173 0.0000 rad/s (18.2 deg/s sur y)
```
La vitesse est de 18,2°/s, ce qui est bien 0,2° en 11 ms. Le résultat passe de -32 709°/s à +18,2°/s avec trois lignes.
