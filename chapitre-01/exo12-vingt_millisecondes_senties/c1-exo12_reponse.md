Programme : `suivie_souris.cpp`. Un disque rouge suit la souris avec un retard réglable de 0 à 200 ms (flèches haut et bas pour 5 ms, flèches gauche et droite pour 20 ms). Le point blanc montre la vraie position. Pour chaque personne, j'ai fait monter et descendre le retard sans dire où j'en étais, en glissant des essais à 0 ms, et j'ai noté la valeur à partir de laquelle elle disait sentir quelque chose.

Seuils :
- Personne 1 : environ 42 ms
- Personne 2 : environ 95 ms
- Personne 3 : environ 60 ms
- Personne 4 : environ 110 ms
- Personne 5 : environ 70 ms

Seuil moyen : (42 + 95 + 60 + 110 + 70) / 5 = 377 / 5 = 75,4 ms.

Comparaison avec le budget de 20 ms : les 20 ms sont en dessous des cinq seuils. Le plus bas, 42 ms, vaut un peu plus du double du budget, et le plus haut, 110 ms, plus de cinq fois. Personne ne signale quoi que ce soit à 20 ms sur un écran ordinaire.

Pourquoi le seuil est bien plus bas dans un casque : sur un écran, on compare deux informations visuelles, la main qui bouge et le curseur qui suit, et la perception consciente d'un retard est assez grossière. Dans un casque, l'oreille interne mesure le mouvement de la tête par un canal indépendant de l'écran, avec une précision temporelle bien meilleure que celle de la vue. Si l'image tarde, le cerveau reçoit deux informations contradictoires venant de deux systèmes qui ne se désaccordent jamais dans la vie normale. La réaction n'est pas une remarque sur un retard mais une gêne physique, et elle apparaît vers 20 ms, bien avant ce que la conscience détecte sur un curseur.
