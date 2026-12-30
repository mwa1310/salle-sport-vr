# Protocole de l'étude : deux modes de déplacement sur le circuit de la salle de sport

Ce protocole est écrit et commité avant la première passation. La date du commit en fait foi.

## Question

Sur le circuit de six postes de la salle de sport, quel mode de déplacement est le plus rapide, et lequel est ressenti comme le plus confortable : la téléportation ou le glissement continu au stick ?

## Les deux modes comparés

1. Téléportation : la personne désigne un point au sol et s'y trouve placée d'un coup.
2. Glissement continu : la personne avance au stick à vitesse constante (vitesse fixée dans DECISIONS.md avant la première passation, la même pour toutes les personnes).

## Tâche chronométrée

Enchaîner les six postes dans l'ordre lu dans le fichier du circuit. Le chrono démarre au premier mouvement et s'arrête quand la personne valide le sixième poste. Le fichier du circuit est le même pour toutes les personnes et pour les deux modes.

## Personnes testées

Au moins cinq personnes, qui n'ont jamais utilisé l'application. Elles ne sont pas membres de l'équipe. Chaque personne est notée par un code (P1, P2, ...) et non par son nom.

## Déroulement d'une passation

1. Explication de la tâche, lue à voix haute avec les mêmes mots pour tout le monde (texte dans docs/CONSIGNE.md).
2. Premier mode : une minute d'essai libre, puis le circuit chronométré.
3. Questions de confort (voir plus bas), puis cinq minutes de pause.
4. Second mode : une minute d'essai libre, puis le circuit chronométré.
5. Questions de confort, puis question libre : lequel des deux avez-vous préféré, et pourquoi.

L'ordre des modes alterne d'une personne à l'autre pour éviter qu'un mode profite toujours de l'apprentissage : P1, P3 et P5 commencent par la téléportation, P2 et P4 par le glissement. Pour une sixième personne, on reprend l'alternance.

## Ce qui est mesuré

- Temps total du circuit, en secondes (relevé par l'application, pas au chronomètre à la main).
- Temps de chaque poste, en secondes.
- Nombre de contacts avec les appareils et les murs.
- Confort après chaque mode, de 1 (très inconfortable) à 5 (très confortable).
- Gêne éventuelle après chaque mode (aucune, légère, nette), avec la remarque de la personne.

Les passations se font dans le simulateur, sur écran, sans casque.

## Règles

- La personne peut arrêter quand elle veut. Une passation arrêtée est gardée dans les données, avec la mention « arrêtée » et la raison.
- Aucune passation n'est supprimée parce que le résultat gêne. Une passation écartée (erreur de l'équipe, panne) est signalée avec sa raison dans le fichier.
- Les résultats bruts sont dans results/passations.csv, une ligne par personne et par mode, ajoutée juste après la passation.

## Analyse prévue

Avec cinq personnes, aucun test statistique n'est présenté : il ne démontrerait rien. On donne, pour chaque mode, la moyenne, la médiane, le plus petit et le plus grand temps. On donne aussi, pour chaque personne, l'écart entre ses deux modes, ce qui annule les différences de dextérité entre personnes. On indique combien de personnes ont été plus rapides avec chaque mode, et combien ont jugé chaque mode plus confortable. L'étude indique ses limites : très petit échantillon, personnes proches de l'équipe, simulateur sur écran, un seul circuit.

## Ce que l'étude ne dira pas

Elle ne dira pas lequel des deux modes est meilleur pour tout le monde, ni ce qui se passerait avec un casque.

## Révision du 30 décembre 2026, avant toute passation

Précisions opératoires ajoutées dans l'application (src/interaction/vue_salle.cpp) avant la première passation pour garantir des mesures identiques d'une personne à l'autre :

- Lancement : la passation est lancée avec les variables d'environnement `PASSATION=<code_personne>` (`P1`, `P2`, ...), `ORDRE=<1|2>` et `MODE=<teleport|glissement>`. Dans ce mode, le programme recharge toujours `src/piece/salle.txt` (en ignorant `arrangement.txt`), fixe la position de départ et le lacet à 0, et verrouille le mode de déplacement ainsi que les touches d'édition (`M`, `Tab`, `G`, `P`, `K`, `L`, `O`).
- Validation à l'arrivée : chaque poste actif est validé automatiquement dès que la distance horizontale au centre de l'appareil atteint 1,6 m ou moins, sans attendre l'écoulement du minuteur d'exercice (les panneaux continuent d'afficher la durée prévue). On chronomètre ainsi uniquement les trajets entre les six postes, conformément au point difficile du sujet.
- Démarrage et arrêt du chronomètre : le chronomètre démarre au premier mouvement effectif (premier déplacement non nul, première rotation ou première téléportation réussie) et s'arrête à la validation du sixième poste. Le temps de chaque poste (1 à 6) et le temps total sont relevés en secondes.
- Contacts et téléportations refusées : en glissement continu, une image est considérée bloquée lorsque la distance réellement parcourue est inférieure à 50 % de la distance demandée (`vitesse * dt`) ; chaque passage d'un état non bloqué à bloqué compte pour un contact. En téléportation, les tentatives refusées (hors salle, trop loin ou dans un obstacle) sont comptées séparément.
- Fichier brut : à la fin du sixième poste, l'application ajoute une ligne dans `results/chrono_brut.csv` (`personne,ordre,mode,temps_total_s,t_poste1,...,t_poste6,contacts,teleports_refuses,date_heure,machine`). Les résultats sont ensuite reportés dans `results/passations.csv` avec les réponses de confort, de gêne et les remarques de la personne.