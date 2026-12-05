Programme : `programme3.cpp`. Un disque rouge suit la souris avec un retard qui change toutes les 6 secondes. Les paliers sont 0, 20, 40, ..., 200 ms, plus quatre paliers à 0 ms, le tout mélangé au hasard. La personne appuie sur espace dès qu'elle sent que quelque chose ne va pas, et le programme enregistre le palier dans `results.txt`. Je ne lui dis jamais où on en est.

Seuils mesurés :
- Personne 1 : 60 ms. « C'est bizarre, on dirait que ça traîne un peu. »
- Personne 2 : 100 ms. « Là on voit clairement que ça ne suit pas, c'est en retard. »
- Personne 3 : 80 ms. « C'était bizarre mais je ne savais pas pourquoi. »

Comparaison avec le budget d'une image de ce chapitre : le budget d'une image à 90 Hz est de 11,1 ms. Les trois seuils (60, 80 et 100 ms) sont au-dessus, de 5,4 à 9 fois ce budget, et de 3 à 5 fois le budget de 20 ms. Même la personne la plus sensible n'a rien signalé avant 60 ms.

Ce que cela implique pour un casque : le budget de 20 ms n'a pas été fixé d'après ce qu'un œil détecte consciemment. Sur un écran, en dessous du seuil mesuré ici, personne ne dit « ça retarde ». Dans un casque, en dessous de ce même seuil, quelque chose se signale quand même, mais sous la forme d'un malaise plutôt que d'une observation : l'oreille interne et l'œil se contredisent à des valeurs que la conscience, seule, ne détecte pas.

Sur le protocole : les paliers mélangés et les paliers à zéro servaient à mesurer un seuil et non une attente. Si je montais toujours dans le même sens, la personne saurait que ça va empirer et chercherait le moment.
