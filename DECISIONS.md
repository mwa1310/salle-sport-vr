# Décisions

## Semaine 1, décision 1 : les deux modes de déplacement comparés
Problème : choisir les deux modes de l'étude.
Option 1 : téléportation.
Option 2 : glissement continu au stick.
Choix : téléportation et glissement continu.
Raison : ce sont les deux modes les plus courants, faciles à comparer sur des trajets courts, et ils diffèrent surtout par le confort, ce que le circuit de six postes permet de mesurer.

## Semaine 2, décision 1 : décrire la salle et les objets dans un fichier texte
Problème : la salle et ses objets doivent pouvoir changer quand les cotes réelles seront relevées, sans modifier ni recompiler le programme.
Option 1 : écrire les dimensions et les objets directement dans le code C++.
Option 2 : les écrire dans un fichier texte (src/piece/salle.txt) que le programme lit au lancement, en centimètres.
Choix : option 2.
Raison : la salle réelle n'est pas encore mesurée, donc les valeurs vont changer. Avec un fichier, il suffit d'y reporter les cotes de PIECE.md. Le fichier sert aussi à charger les objets depuis un fichier, comme le cadre l'exige. Limite : pour l'instant les objets sont des boîtes décrites par leurs dimensions, pas des maillages.

## Semaine 2, décision 2 : mesurer l'intervalle entre images et le temps avant Present séparément
Problème : savoir si l'application tient le budget d'une image.
Option 1 : ne mesurer que l'intervalle entre deux images.
Option 2 : mesurer aussi le temps passé à préparer les deux yeux avant Present.
Choix : option 2.
Raison : à la première exécution, l'intervalle moyen était de 17,155 ms, c'est-à-dire la durée d'une image à 60 Hz. Il suit donc la fréquence de l'écran et ne dit rien sur le coût de l'application. Le temps avant Present mesure le travail du processeur, mais pas celui de la carte graphique. Cette seconde limite reste à lever.

## Semaine 2, décision 1 : séparer la logique de déplacement du moteur
Problème : les deux modes de déplacement doivent être testables et identiques dans l'étude.
Option 1 : écrire le déplacement directement dans la boucle de rendu.
Option 2 : l'écrire dans un en-tête sans dépendance au moteur (src/interaction/deplacement.h), avec des tests.
Choix : option 2.
Raison : on peut vérifier le comportement sans lancer la fenêtre (obstacles non traversés, diagonale, limites de la salle), et les deux modes utilisent les mêmes règles de collision, ce qui rend la comparaison juste.
Limite : pas encore relié au clavier ni à la manette.