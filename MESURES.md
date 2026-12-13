# Mesures

Chaque chiffre porte sa machine, sa méthode et sa date.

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
