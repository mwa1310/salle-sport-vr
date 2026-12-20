# Mesures

Chaque chiffre porte sa machine, sa méthode et sa date.

## Temps d'image, semaine 1
Machine : Intel Core i7-6820HQ à 2,70 GHz ; cartes graphiques Intel HD Graphics 530 et NVIDIA Quadro M3000M (la mesure ne sollicite que le processeur).
Méthode : 1000 images, effacement d'un tampon 1920x1080 en 4 canaux, mesuré avec std::chrono, compilé avec clang++ -std=c++17 -O2. Effacement seul, sans scène ni rendu.
Date : 6 décembre 2026
Image moyenne : 0,257 ms
Médiane : 0,238 ms
Image la plus longue : 0,581 ms (image numéro 1)
Images au-dessus de 11,1 ms : 0
Limite : cette mesure ne contient ni la scène de la salle, ni le rendu des deux yeux. Elle donne seulement le coût de base d'une image vide. La pire image est la première, ce qui correspond sans doute à la mise en mémoire du tampon au premier passage (hypothèse, non vérifiée).

## Temps d'image, semaine 2, machine de Bella
Machine : Processeur = Intel(R) Xeon(R) E-2176M  CPU @ 2.70GHz, Carte graphique = Intel(R) UHD Graphics P630
NVIDIA Quadro P1000


Méthode : 1000 images, effacement d'un tampon 1920x1080 en 4 canaux, mesuré avec std::chrono, compilé avec clang++ -std=c++17 -O2 (src/interaction/mesure_image.cpp). Effacement seul, sans scène ni rendu.

Date : 13-12-2026
Image moyenne : 0.164 ms
Médiane : 0.162 ms
Image la plus longue : 0.290 ms (image numéro 22)
Images au-dessus de 11,1 ms : 0

Limite : cette mesure ne contient ni la scène de la salle, ni le rendu des deux yeux.

## Temps d'image de l'application, semaine 2
Machine : Intel Core i7-6820HQ ; NVIDIA Quadro M3000M et Intel HD Graphics 530 (je n'ai pas vérifié laquelle affiche).
Méthode : src/interaction/vue_salle.cpp, deux yeux de 640x720, 600 images après 30 images d'échauffement, mesuré avec std::chrono, compilé en Release avec Jenga. Résultats bruts : docs/captures/mesures_image_s2.txt.
Scène : scène de test aux dimensions provisoires, la salle réelle n'est pas encore mesurée. 5 objets.
Date : 13 décembre 2026
Intervalle entre deux images : moyenne 17,182 ms, médiane 16,654 ms, plus longue 278,529 ms, au-dessus de 11,1 ms : 588. Il suit la fréquence de l'écran (environ 60 Hz), donc il ne mesure pas le coût de l'application.
Temps avant Present (côté processeur) : moyenne 0,909 ms, médiane 0,740 ms, plus longue 3,348 ms, au-dessus de 11,1 ms : 0. Il ne contient pas le travail de la carte graphique.
Limite : la mesure de la carte graphique manque. La plus longue image de l'intervalle (278,529 ms) n'est pas expliquée.

## Temps d'image de l'application, semaine 3
Machine : Intel Core i7-6820HQ ; NVIDIA Quadro M3000M et Intel HD Graphics 530 (je n'ai pas vérifié laquelle affiche).
Méthode : src/interaction/vue_salle.cpp, deux yeux de 640x720, 600 images après 30 images d'échauffement, mesuré avec std::chrono, compilé en Release avec Jenga. Résultats bruts : docs/captures/mesures_image_s3.txt.
Scène : scène de test aux dimensions provisoires (la salle réelle n'est pas encore mesurée), 5 objets, 4 panneaux de postes, son placé actif (bip de 0,15 s à 880 Hz chaque seconde).
Date : 20 décembre 2026
Intervalle entre deux images : moyenne 17,182 ms, médiane 16,636 ms, plus longue 280,231 ms, au-dessus de 11,1 ms : 590. Il suit la fréquence de l'écran (environ 60 Hz), donc il ne mesure pas le coût de l'application.
Temps avant Present (côté processeur) : moyenne 1,052 ms, médiane 1,076 ms, plus longue 3,670 ms, au-dessus de 11,1 ms : 0. Il passe de 0,909 ms en semaine 2 à 1,052 ms avec les quatre panneaux et le son.
Limite : la mesure du temps de la carte graphique manque toujours, et la plus longue image de l'intervalle (280,231 ms) n'est pas expliquée.
