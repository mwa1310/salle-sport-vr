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
