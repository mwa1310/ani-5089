Casque choisi : Valve Index, œil gauche.

| Direction | Tangente | Angle |
|-----------|----------|-------|
| Gauche (côté extérieur) | 1,543 | 57,05° |
| Droite (côté du nez) | 1,054 | 46,51° |
| Haut | 1,411 | 54,67° |
| Bas | 1,413 | 54,71° |

Les angles sont calculés par arctangente des quatre tangentes que renvoie la fonction `GetProjectionRaw` d'OpenVR (la documentation précise que ces valeurs sont des tangentes de demi-angles). Les tangentes viennent d'un tableau compilé par la communauté, qui les a relevées sur un Index : https://docs.google.com/spreadsheets/d/1q7Va5Q6iU40CGgewoEqRAeypUa1c0zZ86mqR8uIyDeE/edit. Ce n'est pas une source du constructeur : le tableau signale lui-même une hypothèse de projection parallèle. La page de Valve sur le champ de vision (https://www.valvesoftware.com/en/index/deep-dive/fov) explique l'origine du décalage, des tubes optiques inclinés qui donnent quelques degrés de plus vers l'extérieur au détriment du côté du nez.

On retrouve les ordres de grandeur du tableau : environ 103,6° en horizontal et 109,4° en vertical pour un œil. Le champ n'est pas symétrique : 57,05° d'un côté contre 46,51° de l'autre.

Avec un champ symétrique de même largeur (environ 51,8° de chaque côté), on rendrait environ 5° de trop du côté du nez, que la lentille ne montre pas, et il en manquerait autant du côté extérieur, donc l'image serait légèrement fausse sur les bords et mal alignée entre les deux yeux.
