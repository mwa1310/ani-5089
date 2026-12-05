Programme : `c2-exo12.cpp`. La tête tourne autour de +y avec une vitesse angulaire qui varie comme 250°/s x sin(2 pi t + phase), la phase étant choisie pour que la vitesse mesurée à l'instant de départ soit exactement 180°/s. Elle se déplace aussi en x avec 0,40 m/s x le même sinus, soit 0,288 m/s au départ. L'accélération angulaire au départ est d'environ 1090°/s². La vraie pose est obtenue en simulant le mouvement pas à pas (pas de 0,1 ms), et l'extrapolation est celle de l'exercice 8, à vitesses constantes mesurées à t = 0.

Mesures :

| Durée (ms) | Rotation réelle (°) | Erreur d'angle (°) | Erreur relative (%) | Erreur de position (mm) |
|-----------|---------------------|--------------------|---------------------|-------------------------|
| 10 | 1,853 | 0,053 | 2,9 | 0,09 |
| 20 | 3,808 | 0,208 | 5,5 | 0,33 |
| 30 | 5,857 | 0,457 | 7,8 | 0,73 |
| 50 | 10,204 | 1,204 | 11,8 | 1,93 |
| 75 | 16,015 | 2,515 | 15,7 | 4,02 |
| 100 | 22,112 | 4,112 | 18,6 | 6,58 |
| 150 | 34,559 | 7,559 | 21,9 | 12,09 |
| 200 | 46,325 | 10,325 | 22,3 | 16,52 |
| 300 | 63,391 | 9,391 | 14,8 | 15,03 |
| 500 | 55,225 | 34,775 | 63,0 | 55,64 |
| 700 | 8,899 | 117,101 | 1315,8 | 187,36 |
| 1000 | 0,000 | 180,000 | non défini | 288,00 |

Courbe de l'erreur angulaire (un # vaut 0,5°, plafonné à 60 #) :
```
   10 ms |  0.05 deg
   20 ms |  0.21 deg
   30 ms | # 0.46 deg
   50 ms | ## 1.20 deg
   75 ms | ##### 2.52 deg
  100 ms | ######## 4.11 deg
  150 ms | ############### 7.56 deg
  200 ms | ##################### 10.33 deg
  300 ms | ################### 9.39 deg
  500 ms | ############################################################ 34.78 deg
  700 ms | ############################################################ 117.10 deg
 1000 ms | ############################################################ 180.00 deg
```

Ce que montrent les chiffres :
- Jusqu'à 200 ms, l'erreur croît à peu près comme le carré de la durée : de 10 à 20 ms elle est multipliée par 3,9, et de 50 à 100 ms par 3,4. C'est la signature d'une accélération ignorée.
- Mon résultat est cohérent avec un ordre de grandeur publié par Meta : pour une accélération de 1000°/s² non prise en compte, l'erreur d'orientation est de 0,2° à 20 ms, de 0,8° à 40 ms et de 3,2° à 80 ms (https://developers.meta.com/vr/blog/the-latent-power-of-prediction/). J'obtiens 0,21° à 20 ms, avec une accélération un peu plus forte (1090°/s²).
- Passé 200 ms, l'erreur cesse de suivre cette loi : elle baisse à 300 ms (9,4°), parce que la tête réelle ralentit et s'inverse, puis explose. À 500 ms l'erreur (34,8°) représente 63 % de la rotation réelle. À 700 ms elle vaut 117°, alors que la tête n'a en fait tourné que de 8,9° : prédire est alors pire que ne rien prédire. À 1 s, la tête est revenue à son point de départ et l'extrapolation annonce un demi-tour (180°).

Où la borne de 100 ms se justifie : à 100 ms l'erreur est de 4,1° et de 6,6 mm, alors que figer la pose (ne rien prédire) donnerait une erreur de 22,1°, soit plus de cinq fois plus. Jusque-là, l'extrapolation à vitesses constantes améliore nettement la pose, et c'est aussi la zone où l'erreur croît encore de façon prévisible. Entre 200 et 500 ms l'erreur cesse d'être régulière, et au-delà de 500 ms le modèle aggrave le résultat. La borne de 100 ms est prudente : elle reste bien en dessous du point où le modèle commence à mentir. Ces valeurs dépendent du mouvement de tête que j'ai simulé (amplitude, fréquence, accélération), et ne sont pas des mesures sur un utilisateur réel.
