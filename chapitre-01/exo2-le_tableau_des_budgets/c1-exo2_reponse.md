Tableau des cinq étapes du chapitre, avec ce que j'ai réellement trouvé. Quand une source donne un chiffre pour plusieurs étapes à la fois, je l'écris en face des étapes concernées, et quand je n'ai rien trouvé de mesuré, je le dis.

| Étape | Ordre de grandeur du livre | Valeur trouvée | Source | Statut |
|-------|---------------------------|----------------|--------|--------|
| Les capteurs mesurent le mouvement | 1 à 2 ms | Échantillonnage jusqu'à 1000 Hz, soit un échantillon par milliseconde | https://www.meta.com/blog/building-a-sensor-for-low-latency-vr/ | Constructeur (capteur Oculus). |
| Le système transmet la mesure | 1 à 3 ms | Environ 2 ms entre le mouvement de la tête et la réception de la donnée par le moteur de jeu, capteur et transmission ensemble | même page | Constructeur. Je n'ai pas trouvé de valeur séparée pour la transmission seule. |
| Votre application décide et dessine | 5 à 11 ms | Dans le schéma d'un écran à 100 Hz, l'application échantillonne la pose et dessine de 0 à 7 ms, et la latence pose-affichage est d'une image (10 ms) | https://developers.meta.com/vr/blog/optimizing-vr-graphics-with-late-latching/ | Schéma idéalisé d'un constructeur, pas une mesure sur un appareil. |
| Le compositeur assemble | 1 à 2 ms | Le recalage tardif de l'orientation est lancé environ 3 ms avant la synchronisation verticale, ce qui donne une latence d'orientation d'environ 3 ms | même page | Marge de sécurité donnée en exemple, pas la durée mesurée du compositeur seul. |
| L'écran affiche la ligne | 2 à 5 ms | Introuvable en valeur mesurée pour un casque précis. Seule certitude : l'affichage ligne par ligne dure au plus une image (11,1 ms à 90 Hz) | https://discovery.ucl.ac.uk/10096621/1/Friston%20Final.pdf (thèse sur le balayage d'affichage, qualitatif) | Valeur du livre non confirmée. |

Total mesuré, pour comparaison : une étude publiée dans Behavior Research Methods a mesuré, sur plusieurs casques du commerce, des latences moyennes de 21 à 42 ms pour le début d'un mouvement brusque (https://link.springer.com/10.3758/s13428-022-01983-5). Cela situe le budget de 20 ms comme une cible que les casques d'époque atteignent difficilement, d'où le recours à la prédiction.

Ce que je ne sais pas : la répartition fine entre capteur et transmission, la durée propre du compositeur, et la durée d'affichage d'un casque donné. Je n'ai pas reporté d'autres chiffres que ceux que les sources donnent.
