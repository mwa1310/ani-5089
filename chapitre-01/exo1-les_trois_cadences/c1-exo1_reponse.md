Durée d'une image à chaque cadence, puis ce qu'il reste au code une fois retirées les 8 ms des capteurs, de la transmission, de la composition et de l'affichage.

| Cadence | Durée d'une image | Reste pour le code |
|---------|-------------------|--------------------|
| 72 Hz   | 13,9 ms           | 5,9 ms             |
| 90 Hz   | 11,1 ms           | 3,1 ms             |
| 120 Hz  | 8,3 ms            | 0,3 ms             |

Calcul : 1000 / 72 = 13,89 ; 1000 / 90 = 11,11 ; 1000 / 120 = 8,33. On retire ensuite 8 ms à chacune. Les valeurs sont arrondies au dixième de milliseconde en fin de calcul.

Les trois nombres à garder pour le chapitre 10 : 5,9 ms, 3,1 ms et 0,3 ms.

Ce que ces nombres disent : plus la cadence monte, plus l'image est fluide, mais le temps laissé au programme fond très vite. De 72 à 120 Hz, on passe de près de 6 ms à 0,3 ms. À 120 Hz, le moindre coût de plus dans le pipeline fait rater l'échéance.
