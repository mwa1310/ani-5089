Pièce vue de côté, utilisateur debout au centre de la zone de jeu. La droite du dessin est l'avant (z négatif), la verticale est y. Échelle : une ligne vaut 0,2 m.

```
 y (m)
 2,50 |=====================================  plafond
      |        L,V ===========      plateau si on écrit y = 0,80 dans LOCAL ou VIEW
      |
 1,70 |    o                          yeux : origine de VIEW (suit la tête)
      |   /|\                         et de LOCAL (position de la tête au démarrage)
      |    |
 0,80 |   / \        S===========S    plateau si on écrit y = 0,80 dans STAGE
      |               |         |
      |               |         |
 0,00 +-----O---------+---------+-----  sol
            STAGE : origine au sol, sous l'utilisateur, au centre de la zone de jeu
```

Origines des trois espaces :
- VIEW : entre les deux yeux, à 1,70 m du sol ici. Elle suit la tête à chaque instant.
- LOCAL : à l'endroit et à la hauteur de la tête au démarrage (1,70 m si l'utilisateur démarre debout), axes alignés sur la gravité. Elle ne bouge plus ensuite.
- STAGE : au sol (y = 0), au centre de la zone de jeu.

Une table à 0,80 m, deux lectures dans chaque espace :

| Espace | Si on écrit y = 0,80 | Pour que le plateau soit vraiment à 0,80 m du sol |
|--------|----------------------|----------------------------------------------------|
| STAGE | Le plateau est à 0,80 m du sol : c'est juste. | y = 0,80 |
| LOCAL | Le plateau est à 0,80 m au-dessus des yeux de départ, donc à 2,50 m du sol si l'utilisateur démarrait debout (yeux à 1,70 m), ou à 2,00 m s'il démarrait assis (yeux à 1,20 m). | y = 0,80 - 1,70 = -0,90 debout, ou y = 0,80 - 1,20 = -0,40 assis. La valeur dépend de la posture au démarrage. |
| VIEW | Le plateau est 0,80 m au-dessus des yeux et reste collé à la tête : à 2,50 m du sol debout, et il monte et descend avec la tête. | Aucune valeur fixe : il faudrait 0,80 - (hauteur des yeux), qui change à chaque instant. |

Autre erreur fréquente en LOCAL : écrire y = -0,80, en pensant « 80 cm sous les yeux ». Le plateau est alors à 0,90 m du sol pour quelqu'un qui démarre debout (10 cm trop haut) et à 0,40 m s'il démarre assis.

Conclusion : STAGE est le seul espace où y = 0 veut dire le plancher, donc le seul où l'on peut écrire la hauteur d'un décor en mètres réels. Les deux autres dépendent de la tête de l'utilisateur, de sa taille et de sa posture au moment du démarrage.
