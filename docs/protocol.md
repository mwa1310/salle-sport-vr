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