Matrice dégénérée construite : la matrice de caméra d'une pose dont le quaternion est nul (0, 0, 0, 0), ce qui arrive quand un suivi n'est pas initialisé, avec la translation (1, 2, 3). Sa partie rotation est entièrement nulle :
```
  0.0000   0.0000   0.0000   1.0000
  0.0000   0.0000   0.0000   2.0000
  0.0000   0.0000   0.0000   3.0000
  0.0000   0.0000   0.0000   1.0000
```

Ce que l'inversion générale a répondu :
```
  1.0000   0.0000   0.0000   0.0000
  0.0000   1.0000   0.0000   0.0000
  0.0000   0.0000   1.0000   0.0000
  0.0000   0.0000   0.0000   1.0000
```
C'est l'identité. La fonction n'a affiché aucun message, n'a renvoyé aucun code d'erreur et n'a pas arrêté le programme : la sortie du programme ne contient que les matrices.

Qu'est-ce qui rend cette matrice non inversible ? Son déterminant, que le programme calcule : 0,00000000. Le déterminant mesure par quel facteur la matrice multiplie les volumes. Quand il vaut 0, la matrice écrase l'espace (ici, tout sur un seul point plus la translation), et on ne peut pas retrouver le point de départ, donc pas d'inverse. Lors de l'élimination, le plus petit pivot rencontré est lui aussi 0,00000000, et c'est ce pivot trop petit qui déclenche le retour silencieux de l'identité. Une matrice presque dégénérée (rotation égale à 0,001 fois l'identité, déterminant 10^-9) passe, elle, sans être remplacée, et rend un inverse énorme (1000,0 pour le premier coefficient) : l'erreur silencieuse n'est donc pas seulement pour le cas exactement singulier.

Dans un casque, sur la matrice de la caméra : la matrice de vue devient l'identité. La caméra est alors à l'origine du monde, au sol au centre de la zone, regardant vers -z, et elle ne suit plus la tête. L'utilisateur voit une salle figée, vue du sol. Chaque mouvement de sa tête ne produit aucun changement dans l'image, et le conflit avec l'oreille interne est maximal. Cela dure aussi longtemps que la pose reste dégénérée : une seule image (11 ms à 90 Hz) passe presque inaperçue, un suivi qui se perd pendant quelques secondes déclenche un malaise réel, et un bug qui revient régulièrement donne un malaise sans cause apparente.

Pourquoi ce bug est plus grave qu'un plantage : un programme qui s'arrête dit où chercher, avec une pile d'appels et une ligne. Celui-là ne plante pas, ne dit rien et sort une image valide en apparence. Personne ne sait où chercher, et les testeurs rapportent seulement une gêne.

Ce que je ferais pour qu'il parle :
- vérifier la norme du quaternion à l'entrée du calcul de la matrice de vue, et le déterminant ou le pivot minimal de l'inversion, avec un seuil connu ;
- en mode de développement, arrêter le programme avec un message sur ce cas (assertion) ;
- en mode final, journaliser une fois l'événement et réutiliser la dernière pose valide, au lieu de l'identité ;
- renvoyer un résultat qui porte un état de réussite (par exemple un booléen, ou un type optionnel), pour que l'appelant ne puisse pas ignorer l'échec ;
- écrire la matrice de vue à la main, comme le fait le module, ce qui évite le piège de l'inversion générale.
