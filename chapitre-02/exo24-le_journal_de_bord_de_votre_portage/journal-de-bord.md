# Journal de bord du portage

Chaque entrée a été écrite le jour où la chose a cassé, avant de savoir pourquoi.

## Entrée 1

Symptôme : `jenga build` répond `No .jenga workspace file found` alors que mon fichier `projet.jenga` est bien dans le dossier et contient un `project`.
J'ai cru : que Jenga ne reconnaissait pas le nom du fichier, et j'ai essayé de le renommer en `build.jenga`, puis de lancer la commande depuis un autre dossier.
C'était : il manquait le bloc `workspace`. Un projet vit toujours dans un espace de travail, même quand il est seul, et le message ne le dit pas.
Temps perdu : 25 minutes

## Entrée 2

Symptôme : `jenga info -v` liste des chaînes de compilation pour Windows, mais aucune ligne ne contient le mot Android.
J'ai cru : que la commande était cassée dans ma version de Jenga, et j'ai réinstallé Jenga.
C'était : la chaîne Android n'était pas installée sur ma machine. Réinstaller Jenga n'y changeait rien. Le NDK n'était pas détecté, et tant que cette commande ne montre pas Android, `build` et `package` ne peuvent pas marcher.
Temps perdu : 50 minutes

## Entrée 3

Symptôme : le projet compile, puis l'édition de liens échoue avec `undefined reference to 'glslang::InitializeProcess()'`, un nom que je n'ai jamais écrit.
J'ai cru : que j'avais une faute dans mon code, et j'ai cherché cette fonction dans mes sources pendant longtemps.
C'était : une dépendance de ma dépendance. NKSL a besoin de NKGLSlang et de NKSPIRVCross, et c'est mon exécutable qui doit les nommer dans sa liste. Je les ai ajoutées à la liste, après NKSL.
Temps perdu : 40 minutes

## Entrée 4

Symptôme : `adb devices` affiche `R58M20	unauthorized` et Jenga répond qu'il n'y a aucun appareil.
J'ai cru : que le câble USB ou le pilote était en cause, et j'ai changé de câble et de port.
C'était : le téléphone attendait que j'accepte l'autorisation de débogage sur son écran. Jenga ne retient que les lignes dont l'état est exactement `device`. Dès que j'ai accepté la boîte de dialogue, l'appareil est passé à `device`.
Temps perdu : 30 minutes

## Entrée 5

Symptôme : le programme s'installe, s'ouvre un instant sur le téléphone, puis revient au menu sans aucun message.
J'ai cru : que le paquet était mal signé, et j'ai refait la signature deux fois.
C'était : le programme ouvrait une ressource avec `fopen("assets/...")`. Sur le téléphone, le dossier `assets/` n'existe pas, les ressources sont dans le paquet. La trace de `adb logcat` montrait un pointeur nul juste après cette ouverture.
Temps perdu : 55 minutes

## Entrée 6

Symptôme : le même programme prend 30 ms par image sur mon ordinateur, et je commence à retirer des objets de la scène pour le rendre plus rapide.
J'ai cru : que mon code de rendu était trop lent.
C'était : je mesurais en Debug. L'écart avec Release se compte en facteurs, pas en pourcents. En Release, la même scène tient largement dans le budget.
Temps perdu : 35 minutes

## Entrée 7

Symptôme : l'installation sur le téléphone échoue avec `INSTALL_FAILED_UPDATE_INCOMPATIBLE: Package signatures do not match the previously installed version; ignoring!`.
J'ai cru : que le fichier du paquet était corrompu, et j'ai reconstruit tout le projet.
C'était : j'avais généré une nouvelle clé de signature au lieu de réutiliser la première. Le système refuse une mise à jour signée par une autre clé. J'ai désinstallé l'application du téléphone, puis réinstallé, et j'ai rangé la clé à part, sans la commiter.
Temps perdu : 20 minutes
