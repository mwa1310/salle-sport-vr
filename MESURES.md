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

## Temps d'image de l'application, semaine 2
Machine : Intel Core i7-6820HQ ; NVIDIA Quadro M3000M et Intel HD Graphics 530 (je n'ai pas vérifié laquelle affiche).
Méthode : src/interaction/vue_salle.cpp, deux yeux de 640x720, 600 images après 30 images d'échauffement, mesuré avec std::chrono, compilé en Release avec Jenga. Résultats bruts : docs/captures/mesures_image_s2.txt.
Scène : scène de test aux dimensions provisoires, la salle réelle n'est pas encore mesurée. (nombre d'objets de ta relance) boîtes.
Date : 13 décembre 2026
Intervalle entre deux images : moyenne 17.182 ms, médiane 16.654 ms, plus longue 278.529 ms. Il suit la fréquence de l'écran (environ 60 Hz), donc il ne mesure pas le coût de l'application.
Temps avant Present (côté processeur) : moyenne 0.909 ms, plus longue 3.348 ms. Il ne contient pas le travail de la carte graphique.
Limite : la mesure de la carte graphique manque. La plus longue image de l'intervalle (253 ms) n'est pas expliquée.