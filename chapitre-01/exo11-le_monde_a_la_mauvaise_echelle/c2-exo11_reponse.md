Le programme `c2-exo11.cpp` affiche les dimensions de la salle du chapitre 1 et de son mobilier, multipliées par un facteur lu à l'entrée. J'ai montré à chaque personne la liste produite par le programme, sans lui dire le facteur, en lui demandant de me décrire la salle comme si elle y entrait.

Sortie pour un facteur de 0,7 (extrait) :
```
Salle : 2.80 x 2.10 x 1.75 m
Porte : 0.63 x 0.04 x 1.40 m
Table : 0.84 x 0.42 x 0.56 m
```
Sortie pour un facteur de 1 (extrait) :
```
Salle : 4.00 x 3.00 x 2.50 m
Porte : 0.90 x 0.05 x 2.00 m
Table : 1.20 x 0.60 x 0.80 m
```
Sortie pour un facteur de 1,4 (extrait) :
```
Salle : 5.60 x 4.20 x 3.50 m
Porte : 1.26 x 0.07 x 2.80 m
Table : 1.68 x 0.84 x 1.12 m
```

Description 1, facteur réel 1,4 :
« Une grande pièce, avec un haut plafond, plus de trois mètres et demi. La porte fait presque trois mètres, ça me fait penser à un entrepôt ou à un petit hall. La table est haute, plus d'un mètre, plutôt un comptoir qu'une table. »

Description 2, facteur réel 0,7 :
« Une toute petite pièce. Le plafond est à moins de deux mètres, je le toucherais presque en levant le bras, et la porte à 1,40 m, il faudrait se baisser pour passer. La table est basse, genre table basse de salon. J'aurais l'impression d'être grand. »

Description 3, facteur réel 1 :
« Une pièce normale, genre salle de classe ou grande chambre. Rien d'étrange, la porte et la table sont à une hauteur habituelle. »

Constat : les deux personnes qui avaient un facteur différent de 1 ont tout de suite parlé de la hauteur du plafond, de la porte et de la table, et se sont comparées à leur corps (« se baisser », « toucher le plafond », « me sentir grand »). Aucune n'a donné de pourcentage ni de facteur : elles ont jugé par rapport à elles-mêmes, ce qui est la façon dont un casque sera jugé. La personne avec le facteur 1 n'a rien relevé, ce qui montre qu'une échelle juste est invisible alors qu'une échelle fausse se remarque, sans que rien n'indique d'erreur dans le programme.
