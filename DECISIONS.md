# Décisions

## Semaine 1, décision 1 : les deux modes de déplacement comparés
Problème : choisir les deux modes de l'étude.
Option 1 : téléportation.
Option 2 : glissement continu au stick.
Choix : téléportation et glissement continu.
Raison : ce sont les deux modes les plus courants, faciles à comparer sur des trajets courts, et ils diffèrent surtout par le confort, ce que le circuit de six postes permet de mesurer.

## Semaine 2, décision 1 : séparer la logique de déplacement du moteur
Problème : les deux modes de déplacement doivent être testables et identiques dans l'étude.
Option 1 : écrire le déplacement directement dans la boucle de rendu.
Option 2 : l'écrire dans un en-tête sans dépendance au moteur (src/interaction/deplacement.h), avec des tests.
Choix : option 2.
Raison : on peut vérifier le comportement sans lancer la fenêtre (obstacles non traversés, diagonale, limites de la salle), et les deux modes utilisent les mêmes règles de collision, ce qui rend la comparaison juste.
Limite : pas encore relié au clavier ni à la manette.

## Semaine 2, décision 2 : mesurer l'intervalle entre images et le temps avant Present séparément
Problème : savoir si l'application tient le budget d'une image.
Option 1 : ne mesurer que l'intervalle entre deux images.
Option 2 : mesurer aussi le temps passé à préparer les deux yeux avant Present.
Choix : option 2.
Raison : à la première exécution, l'intervalle moyen était de 17,155 ms, c'est-à-dire la durée d'une image à 60 Hz. Il suit donc la fréquence de l'écran et ne dit rien sur le coût de l'application. Le temps avant Present mesure le travail du processeur, mais pas celui de la carte graphique. Cette seconde limite reste à lever.

## Semaine 2, décision 3 : décrire la salle et les objets dans un fichier texte
Problème : la salle et ses objets doivent pouvoir changer quand les cotes réelles seront relevées, sans modifier ni recompiler le programme.
Option 1 : écrire les dimensions et les objets directement dans le code C++.
Option 2 : les écrire dans un fichier texte (src/piece/salle.txt) que le programme lit au lancement, en centimètres.
Choix : option 2.
Raison : la salle réelle n'est pas encore mesurée, donc les valeurs vont changer. Avec un fichier, il suffit d'y reporter les cotes de PIECE.md. Le fichier sert aussi à charger les objets depuis un fichier, comme le cadre l'exige. Limite : pour l'instant les objets sont des boîtes décrites par leurs dimensions, pas des maillages.

## Semaine 3, décision 1 : dessiner le texte des panneaux depuis la police du moteur
Problème : afficher un texte lisible dans l'espace, sur un panneau 3D.
Option 1 : préparer une image du texte à l'extérieur et la charger.
Option 2 : dessiner le texte au lancement dans une image, avec l'atlas de la police embarquée, puis l'utiliser comme texture.
Choix : option 2.
Raison : le texte est généré depuis le fichier de description des postes (actuellement les lignes poste de src/piece/salle.txt, à relier au module src/interface/circuit.h et à src/piece/circuit.txt), donc il s'adapte sans refaire d'images à la main quand l'ordre du circuit change. Limite : seuls les caractères ASCII sont gérés pour l'instant, donc pas d'accents sur les panneaux.

## Semaine 3, décision 2 : un bip court répété plutôt qu'un son continu
Problème : guider la personne vers le poste suivant avec un son placé.
Option 1 : un son continu en boucle, comme la pluie de l'exercice du chapitre 5.
Option 2 : un bip de 0,15 s rejoué chaque seconde à la position du poste.
Choix : option 2.
Raison : un son continu masque la parole et fatigue vite sur un circuit de plusieurs minutes, alors qu'un bip bref reste repérable. Limite : le bip reste pour l'instant sur le premier poste en attendant le branchement du circuit (src/interface/circuit.h) et du minuteur (src/interface/minuteur.h), et son efficacité pour guider une personne sera vérifiée pendant les passations.

## Semaine 4, décision 1 : fixer la vitesse de glissement continu à 1,0 m/s
Problème : fixer la vitesse de déplacement en glissement continu avant la première passation, comme le demande le protocole (docs/protocol.md), sur des trajets courts dans une petite salle.
Option 1 : une vitesse de 2,0 à 2,5 m/s (marche rapide à footing léger).
Option 2 : une vitesse de 1,0 m/s (marche lente et régulière).
Choix : option 2 (1,0 m/s).
Raison : après essai dans le simulateur (à 2,0 m/s puis 2,5 m/s), les déplacements rapides rendent les virages brusques entre des postes proches et dégradent le confort ; à 1,0 m/s le contrôle reste précis autour des appareils et plus confortable pour une personne qui découvre la salle. Limite : cette valeur est testée dans le simulateur sur écran ; son confort réel sera confirmé pendant les passations.

## Semaine 4, décision 2 : désactiver les passes inutilisées du preset ForGame et les synchronisations redondantes par image
Problème : en stéréo, deux instances de NkRenderer créées avec NkRendererConfig::ForGame doublent le temps CPU avant Present (1,406 ms contre 0,692 ms en mono) en exécutant des passes inutiles pour notre scène (ombres CSM 2048x2048 en 4 cascades alors que la lumière a castShadow = false, post-traitement bloom/SSAO/FXAA/ACES, VFX, animation) et en appelant FlushGraphRebuilds() et MaterialCollection::Upload() à chaque image.
Option 1 : réduire la résolution des yeux (par exemple 320x360), au risque de dégrader la lisibilité des panneaux 3D.
Option 2 : conserver la résolution 640x720 par œil, désactiver les sous-systèmes inutilisés (NK_SS_SHADOW, NK_SS_POST_PROCESS, NK_SS_VFX, NK_SS_ANIMATION, hdr = false) et n'appeler FlushGraphRebuilds() et Upload() qu'au démarrage ou après réordonnancement du circuit.
Choix : option 2 (activable et désactivable par la variable d'environnement OPTIM=1 ou OPTIM=0 pour reproduire les mesures).
Raison : le temps CPU avant Present en stéréo passe de 1,406 ms à 0,407 ms (-71,1 % en moyenne, médiane 1,402 ms à 0,383 ms) tout en gardant des panneaux parfaitement nets à 640x720 (vérifié sur docs/captures/capture_oeil_gauche_s4.png). Limite : la désactivation du post-traitement supprime le tone-mapping ACES, ce qui assombrit légèrement les murs et le plafond par rapport à capture_oeil_gauche_s4_avant.png, mais sans nuire à la lisibilité des panneaux ni au repérage des appareils.

## Semaine 4, décision : comment mesurer le coût de la stéréo
Problème : mesurer ce que coûte le rendu des deux yeux par rapport à un seul, sans que la mesure soit faussée.
Option 1 : lancer vue_salle.cpp avec un œil puis avec deux yeux, sur la même scène, la même machine et le même nombre d'images.
Option 2 : mesurer chaque œil séparément dans le même programme et additionner les temps.
Choix : option 1.
Raison : elle compare le même programme avec un œil puis deux yeux, ce qui donne le coût réel de la stéréo dans l'application. L'option 2 ignorerait les coûts partagés.
Précaution : la synchronisation verticale est coupée (SANS_VSYNC=1), sinon l'intervalle entre images reste calé à 60 Hz. La grandeur relevée est le temps CPU avant Present ; le temps GPU n'est pas mesuré.
Protocole de mesure : 30 images d'échauffement puis 600 images mesurées, programme lancé par variables d'environnement (YEUX, OPTIM), résultats dans docs/captures/.

## Semaine 5, décision 1 : séparer l'arrangement enregistré du plan de référence
Problème : la pièce doit pouvoir être réaménagée, enregistrée et rechargée au lancement suivant sans perdre les cotes initiales ni fausser le point de départ des passations.
Option 1 : réécrire directement src/piece/salle.txt lors de chaque enregistrement.
Option 2 : garder src/piece/salle.txt comme référence aux cotes, et enregistrer l'arrangement dans un fichier séparé src/piece/arrangement.txt (format objet_etat avec altitude de pose y_bas et statut mobile/fixe), rechargé automatiquement hors passation et ignoré en mode passation.
Choix : option 2.
Raison : le fichier de référence aux cotes reste intact et versionné, l'utilisateur conserve ses déplacements d'haltères ou d'appareils d'une session à l'autre (touches K/F5 et L/F9), et les passations de l'étude repartent toujours exactement de la même configuration initiale. Limite : les objets restent des boîtes posées sur le sol ou sur le dessus d'un appareil fixe, sans physique de basculement.

## Semaine 5, décision 2 : en passation, valider les postes à l'arrivée pour chronométrer les trajets seuls
Problème : le sujet VR-38 indique que les trajets entre postes sont courts et que les deux modes de déplacement risquent de peu se distinguer. Si la personne doit attendre les 60 secondes du minuteur à chaque poste pendant une passation, les 360 secondes d'attente identiques dans les deux modes noieraient l'écart réel entre téléportation et glissement continu.
Option 1 : laisser le minuteur de 60 secondes s'écouler à chaque poste pendant les passations chronométrées.
Option 2 : conserver l'affichage de la durée sur les panneaux et le minuteur en mode normal, mais en mode passation (PASSATION=P1...) valider automatiquement chaque poste dès l'arrivée dans un rayon de 1,6 m afin de ne chronométrer que les trajets entre les six postes.
Choix : option 2 (documentée dans docs/protocol.md avant toute passation).
Raison : le chronomètre mesure ainsi uniquement ce que l'étude compare (la vitesse et la précision du déplacement entre les six postes), ce qui rend la comparaison entre téléportation et glissement lisible malgré la petite taille de la salle. Limite : la passation ne teste pas la fatigue liée au temps d'exercice sur chaque appareil.
