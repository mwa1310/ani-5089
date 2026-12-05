Programme mesuré : `programme2.cpp`. Il met à jour 2000 entités (la logique), puis dessine une image de 1920 x 1080 avec une fonction trigonométrique par pixel (le rendu). Les deux temps sont mesurés séparément, sur 1000 images, avec un budget de 11,1 ms (90 Hz).

Mesure du rendu seul, un œil :

| Compilation | Rendu moyen | Rendu le plus long | Images au-dessus de 11,1 ms |
|-------------|-------------|--------------------|-----------------------------|
| `-O0` (sans optimisation) | 24,923 ms | 48,175 ms | 1000 sur 1000 |
| `-O2` | 8,316 ms | 13,823 ms | 18 sur 1000 |

La logique, elle, reste négligeable : au plus 0,188 ms en `-O0` et 0,025 ms en `-O2`. Elle n'est pas doublée.

Estimation du rendu fait deux fois (un par œil), en `-O2` :
- rendu moyen : 16,631 ms, il reste 11,1 - 16,631 = -5,531 ms en moyenne ;
- rendu le plus long : 27,647 ms, il reste 11,1 - 27,647 = -16,547 ms dans le pire cas.

Conclusion : même optimisé, ce rendu tient dans le budget pour un seul œil en moyenne (8,3 ms), mais pas pour la pire image (13,8 ms), et doublé il dépasse partout. Il ne reste donc rien pour la logique ni pour le reste du pipeline.

Ce qu'il faudrait réduire : le coût du rendu par pixel, puisque la logique ne pèse presque rien. Il faudrait ramener le rendu d'un œil sous environ 5 ms, par exemple en remplaçant le calcul trigonométrique par pixel par une table ou une texture, en rendant à une résolution plus basse ou en ne redessinant que ce qui change. Ces pistes sont des hypothèses que je n'ai pas mesurées.
