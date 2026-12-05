Premier jet, de mémoire, avant toute recherche (conservé tel quel) :

| Étape | Mon estimation |
|-------|----------------|
| Les capteurs mesurent le mouvement | 5 ms |
| Le système transmet la mesure | 3 ms |
| Votre application décide et dessine | 8 ms |
| Le compositeur assemble | 2 ms |
| L'écran affiche la ligne | 10 ms |

Le total de ce premier jet est de 28 ms, donc déjà au-dessus des 20 ms du budget. Je pensais que les capteurs et l'écran étaient les étapes les plus lentes, ce qui s'est révélé faux pour les capteurs.

Valeurs corrigées après recherche :

| Étape | Valeur retenue | Source |
|-------|----------------|--------|
| Capteurs et transmission, ensemble | 2 ms | https://www.meta.com/blog/building-a-sensor-for-low-latency-vr/ |
| Application | le reste du budget | calculé plus bas |
| Compositeur | 3 ms (recalage lancé environ 3 ms avant la synchronisation verticale) | https://developers.meta.com/vr/blog/optimizing-vr-graphics-with-late-latching/ |
| Écran | 3,5 ms, milieu de la fourchette du livre (2 à 5 ms), non confirmée par une source mesurée | chapitre |

La barre, à l'échelle (un caractère vaut 0,5 ms, 40 caractères pour 20 ms) :

```
|SSSS|AAAAAAAAAAAAAAAAAAAAAAA|CCCCCC|EEEEEEE|
 2ms         11,5 ms           3ms   3,5ms
```

S : capteurs et transmission. A : application. C : compositeur. E : écran.

Combien reste-t-il pour mon code ? 20 - (2 + 3 + 3,5) = 11,5 ms, soit une dizaine de millisecondes, comme annoncé dans le chapitre. Avec les valeurs extrêmes du livre pour les autres étapes (5 à 12 ms au total), cela varie de 8 à 15 ms.

Ce nombre est un plafond, pas une moyenne. Si mon code tient le budget 19 images sur 20, il en rate une sur vingt, soit environ 4 à 5 images par seconde à 90 Hz : le conflit entre l'oreille interne et l'œil se reproduit plusieurs fois par seconde, et c'est ce qui rend malade, pas la moyenne. Pour ma boucle, cela veut dire que je mesure la durée de chaque image et que je contrôle la plus longue plutôt que la moyenne, et que je garde une marge au lieu de viser pile le budget.
