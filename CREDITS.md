# Crédits

Tout ce que l'équipe n'a pas fait elle-même est déclaré ici.

- Moteur et kits Nkentseu (NKRHI, NKRenderer, NKWindow, NKEvent, NKAudio) : Rihen Universe.
- Programme de mesure du temps d'image : écrit pendant le chapitre 1 du cours.
- Assistance d'un outil d'IA (Claude, Anthropic) : aide à la planification du projet et à la rédaction des modèles de fichiers. Les mesures sont celles de l'équipe.

## Semaine 2
- src/interaction/vue_salle.cpp : repris et adapté de mes exercices du chapitre 6 (tete.cpp, exo 4, et deux-yeux.cpp, exo 9). Les fonctions de dessin des boîtes, la création des cibles hors écran et la boucle des deux yeux viennent de ces exercices.
- Assistance d'un outil d'IA (Claude, Anthropic) : fusion de ces deux programmes en un seul, ajout de la lecture du fichier de salle, de l'écart interpupillaire réglable et de la mesure du temps d'image, rédaction des fichiers exemples docs/PROTOCOLE.md et de docs/CONSIGNE.md que j'ai adapté. J'ai compilé le programme, corrigé deux erreurs de compilation, lancé les mesures et relevé les résultats moi-même.
- Moteur et kits Nkentseu : Rihen Universe.
- src/interaction/deplacement.h, tests/test_deplacement.cpp et src/interaction/mesure_image.cpp : écrits avec l'aide d'un outil d'IA (Claude), qui a proposé la structure et les tests. Compilés et lancés par moi.

## Semaine 3
- src/interface/circuit.h, src/interface/minuteur.h, tests/test_circuit.cpp et src/piece/circuit.txt : écrits avec l'aide d'un outil d'IA (Claude, Anthropic), qui a proposé la structure du code, les cas de test et le format du fichier de circuit. Compilés et lancés par moi.
- Photos de la salle (photos/, jointes à la release) : prises par TABOUTSA Fredy, un camarade qui s'entraîne dans la salle, à Melen face GP. Elles n'ont pas été prises par l'équipe. Aucune cote n'en est tirée : les cotes seront relevées par l'équipe au mètre ruban.
- src/interaction/vue_salle.cpp : la création du texte des panneaux est reprise de mon exercice du chapitre 5 (panneau.cpp), et le bip placé de mon exercice du chapitre 5 (son-place.cpp).
- Assistance d'un outil d'IA (Claude, Anthropic) : intégration de ces deux exercices dans le programme. Je compile, je lance et je relève les résultats moi-même.
- Moteur et kits Nkentseu : Rihen Universe.

## Semaine 4

- src/interface/minuteur.h : correction du redémarrage (remise à faux de termine_), signalée par mon binôme et écrite avec l'aide de Claude.