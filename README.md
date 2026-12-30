# Salle de sport : le circuit en réalité virtuelle

But : rebâtir au mètre une salle de sport de quartier en VR.
Une personne qui débute y enchaîne un circuit de six postes, guidée par des panneaux.
Étude : comparaison de deux modes de déplacement sur ce circuit.

Kit : R3D 1.1.0.
Construire : jenga avec projet.jenga (C++17, clang-mingw).
Lancer : dans le simulateur, sous Windows.
Vidéo : lien ajouté en semaine 6.

## Commandes
- Déplacement (glissement continu) : Z, Q, S, D (ou flèches haut/bas), rotation par crans de 30 degrés : flèches gauche/droite (ou A/E sur AZERTY), inclinaison du regard : R/F.
- Téléportation : basculer de mode avec Tab ou M, puis valider le point vert au sol avec Espace ou T.
- Saisie et réaménagement : G pour saisir ou poser un haltère (sur le sol ou sur son support), P pour activer ou désactiver le mode réaménagement (permet aussi de déplacer les appareils fixes).
- Sauvegarde de la pièce : K ou F5 pour enregistrer l'arrangement dans src/piece/arrangement.txt, L ou F9 pour le recharger (rechargé automatiquement au lancement hors passation).
- Circuit et écart interpupillaire : Entrée pour valider un poste en mode libre, O pour décaler le poste actif dans l'ordre du circuit, - et = pour régler l'écart interpupillaire, Échap pour quitter.
- Mode passation chronométrée : définir les variables d'environnement PASSATION=P1, ORDRE=1 et MODE=teleport (ou glissement) avant de lancer l'exécutable. Les temps et contacts sont ajoutés à results/chrono_brut.csv.
