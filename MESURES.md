# Mesures

Chaque chiffre porte sa machine, sa méthode et sa date.

## Temps d'image, semaine 1
Machine : Intel Core i7-6820HQ à 2,70 GHz ; cartes graphiques Intel HD Graphics 530 et NVIDIA Quadro M3000M (la mesure ne sollicite que le processeur).
Nom de la machine : MWA-AYMAR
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
Nom de la machine : MWA-AYMAR
Méthode : src/interaction/vue_salle.cpp, deux yeux de 640x720, 600 images après 30 images d'échauffement, mesuré avec std::chrono, compilé en Release avec Jenga. Résultats bruts : docs/captures/mesures_image_s2.txt.
Scène : scène de test aux dimensions provisoires, la salle réelle n'est pas encore mesurée. 5 objets.
Date : 13 décembre 2026
Intervalle entre deux images : moyenne 17,182 ms, médiane 16,654 ms, plus longue 278,529 ms, au-dessus de 11,1 ms : 588. Il suit la fréquence de l'écran (environ 60 Hz), donc il ne mesure pas le coût de l'application.
Temps avant Present (côté processeur) : moyenne 0,909 ms, médiane 0,740 ms, plus longue 3,348 ms, au-dessus de 11,1 ms : 0. Il ne contient pas le travail de la carte graphique.
Limite : la mesure de la carte graphique manque. La plus longue image de l'intervalle (278,529 ms) n'est pas expliquée.

## Temps d'image de l'application, semaine 3
Machine : Intel Core i7-6820HQ ; NVIDIA Quadro M3000M et Intel HD Graphics 530 (je n'ai pas vérifié laquelle affiche).
Nom de la machine : MWA-AYMAR
Méthode : src/interaction/vue_salle.cpp, deux yeux de 640x720, 600 images après 30 images d'échauffement, mesuré avec std::chrono, compilé en Release avec Jenga. Résultats bruts : docs/captures/mesures_image_s3.txt.
Scène : scène de test aux dimensions provisoires (la salle réelle n'est pas encore mesurée), 5 objets, 4 panneaux de postes, son placé actif (bip de 0,15 s à 880 Hz chaque seconde).
Date : 20 décembre 2026
Intervalle entre deux images : moyenne 17,182 ms, médiane 16,636 ms, plus longue 280,231 ms, au-dessus de 11,1 ms : 590. Il suit la fréquence de l'écran (environ 60 Hz), donc il ne mesure pas le coût de l'application.
Temps avant Present (côté processeur) : moyenne 1,052 ms, médiane 1,076 ms, plus longue 3,670 ms, au-dessus de 11,1 ms : 0. Il passe de 0,909 ms en semaine 2 à 1,052 ms avec les quatre panneaux et le son.
Limite : la mesure du temps de la carte graphique manque toujours, et la plus longue image de l'intervalle (280,231 ms) n'est pas expliquée.

## Taille de lettre et distance de lecture des panneaux (complément jalon 3)
Machine : Intel Core i7-6820HQ, Windows x86_64.
Nom de la machine : MWA-AYMAR
Méthode : mesure directe des pixels de la texture générée panneau_poste1.png ("Poste 1 : tapis (60 s)", police embarquée Inter 32 px, marge 4 px) et calcul géométrique à partir des paramètres de src/interaction/vue_salle.cpp (HAUTEUR_PANNEAU = 0,25 m, œil 640x720, fovY = 70 degrés).
Date : 21 décembre 2026
Texture mesurée : 256 x 40 pixels.
Hauteur de glyphe mesurée dans la texture : majuscule ('P', '1') = 19 px (lignes 11 à 29) ; minuscule sans hampe ('o', 's', 'e') = 14 px (lignes 16 à 29).
Taille physique d'une lettre sur le panneau 3D (hauteur 25,0 cm) :
- majuscule : 25,0 x (19 / 40) = 11,88 cm (environ 11,9 cm) ;
- minuscule (hauteur x) : 25,0 x (14 / 40) = 8,75 cm.
Calcul de la distance de lecture :
- À une distance d (en m) face au panneau, la hauteur visible dans l'œil vaut 2 x d x tan(35 deg) = 1,4004 x d. Une lettre de hauteur h occupe p(d) = 720 x h / (1,4004 x d) pixels à l'écran.
- Critère résolution du simulateur (au moins 10 px par minuscule, soit 13,6 px par majuscule, pour une lecture nette) : d_max = 720 x 0,0875 / (10 x 1,4004) = 4,50 m.
- Seuil bas encore déchiffrable (7 px par minuscule, soit 9,5 px par majuscule) : d_limite = 720 x 0,0875 / (7 x 1,4004) = 6,43 m.
- Critère angle visuel humain (seuil ergonomique VR courant de 0,50 deg = 30 minutes d'arc sur la minuscule) : d_angle = 0,0875 / (2 x tan(0,25 deg)) = 10,03 m. À 4,50 m, une minuscule sous-tend 1,11 deg et une majuscule 1,51 deg.
Conclusion : dans la salle provisoire (6 m x 8 m, trajets de 2 à 4 m entre postes), c'est la résolution de l'œil du simulateur (640x720) qui fixe la limite, avec une lecture confortable jusqu'à 4,5 m et encore lisible jusqu'à 6,4 m.
Limite : ce calcul suppose le panneau vu de face ; vu de biais, sa largeur apparente diminue comme le cosinus de l'angle d'incidence.

## Preuve directionnelle du bip placé 3D (complément jalon 3)
Machine : Intel Core i7-6820HQ, Windows x86_64.
Nom de la machine : MWA-AYMAR
Méthode : mode VERIFIER_SON=1 de src/interaction/vue_salle.cpp (compilé en Release avec Jenga, kit R3D 1.1.0), utilisant NKAudio en backend NULL_OUTPUT et AudioEngine::RenderToBuffer (48000 Hz, stéréo, 4800 frames = 0,10 s) sur le bip exact de l'application (880 Hz, 0,15 s, volume 0,25, minDistance 0,5 m, maxDistance 15,0 m, limiteur master désactivé pour la mesure). Résultats bruts : docs/captures/verification_son_s4.txt.
Date : 21 décembre 2026
Résultats (9 cas sur 9 validés, 0 échec) :
- Source à gauche (-2, 1,7, 0), tête face -z : RMS_G = 0,03357, RMS_D = 0,00000 (gauche seul).
- Source devant (0, 1,7, -2), tête face -z : RMS_G = 0,02374, RMS_D = 0,02374 (+0,00 dB, équilibré).
- Source à droite (+2, 1,7, 0), tête face -z : RMS_G = 0,00000, RMS_D = 0,03357 (droit seul).
- Source en (0, 1,7, -2), tête tournée +90 deg à gauche (regard -x) : RMS_G = 0,00000, RMS_D = 0,03357 (droit seul, la source passe bien à l'oreille droite).
- Source en (0, 1,7, -2), tête tournée -90 deg à droite (regard +x) : RMS_G = 0,03357, RMS_D = 0,00000 (gauche seul, la source passe bien à l'oreille gauche).
- Atténuation en distance : 1 m devant -> RMS = 0,04745 ; 4 m devant -> RMS = 0,01187 (rapport 4,00, soit -12,0 dB conforme à la loi inverse).
- Scène de la salle (tête au départ (0, 1,7, 3,2) regardant -z) : poste 1 tapis (devant-gauche) -> RMS_G = 0,00860, RMS_D = 0,00634 (-2,65 dB, côté gauche dominant) ; poste 2 velo (devant-droite) -> RMS_G = 0,00645, RMS_D = 0,00875 (+2,65 dB, côté droit dominant).
Limite : sans HRTF activé, la spatialisation repose sur le panoramique stéréo et l'atténuation en distance ; elle distingue nettement gauche, centre, droite et éloignement, mais pas devant et derrière tant que la tête ne tourne pas.

## Coût de la stéréo et optimisation avant/après, semaine 4
Machine : Intel Core i7-6820HQ ; NVIDIA Quadro M3000M et Intel HD Graphics 530 ; backend graphique actif relevé par NkGraphicsApiName : Vulkan.
Nom de la machine : MWA-AYMAR
Méthode : src/interaction/vue_salle.cpp compilé en Release avec Jenga (kit R3D 1.1.0), 600 images mesurées après 30 images d'échauffement, std::chrono, scène identique sur les 4 séries (salle provisoire 6 m x 8 m, 8 objets, 6 panneaux générés depuis src/piece/circuit.txt, son placé actif, œil de 640x720, IPD 63,0 mm). Quatre configurations mesurées à la suite via YEUX=1|2 et OPTIM=0|1 (avec SANS_VSYNC=1 demandé).
Résultats bruts :
- mono avant optimisation : docs/captures/mesures_mono_avant_s4.txt
- stéréo avant optimisation : docs/captures/mesures_stereo_avant_s4.txt
- mono après optimisation : docs/captures/mesures_mono_apres_s4.txt
- stéréo après optimisation : docs/captures/mesures_stereo_apres_s4.txt
Captures vérifiées par SHA-256 :
- docs/captures/capture_oeil_gauche_s4_avant.png (605E225CC8A9AEC195DFC2411B7F38CE41CF2C1DDCEE9706AEA2FB355466E4F6)
- docs/captures/capture_oeil_gauche_s4.png (2E11290FFCB884AD298076C2F55316B066ABE186EDED43D5E305356C7824CF75)
- docs/captures/capture_oeil_droit_s4.png (636FBE4C58D1A4057741483798B344E4978DC85A9A931EC0E15811399AB6CA80)
Date : 22 décembre 2026

Temps de construction et d'exécution avant Present (côté processeur, budget 11,1 ms) :
- Mono (1 œil), avant optimisation (OPTIM=0) : moyenne 0,692 ms, médiane 0,596 ms, max 3,421 ms, 0 > 11,1 ms.
- Stéréo (2 yeux), avant optimisation (OPTIM=0) : moyenne 1,406 ms, médiane 1,402 ms, max 6,010 ms, 0 > 11,1 ms.
- Mono (1 œil), après optimisation (OPTIM=1) : moyenne 0,341 ms, médiane 0,285 ms, max 2,044 ms, 0 > 11,1 ms.
- Stéréo (2 yeux), après optimisation (OPTIM=1) : moyenne 0,407 ms, médiane 0,383 ms, max 3,880 ms, 0 > 11,1 ms.

Intervalle entre deux images (inclut Present et attente affichage) :
- Mono avant : moyenne 16,904 ms, médiane 16,646 ms, max 153,392 ms.
- Stéréo avant : moyenne 17,155 ms, médiane 16,605 ms, max 233,995 ms.
- Mono après : moyenne 16,685 ms, médiane 16,656 ms, max 91,311 ms.
- Stéréo après : moyenne 16,766 ms, médiane 16,670 ms, max 131,206 ms.

Analyse :
- Coût de la stéréo avant optimisation : +0,714 ms en moyenne (facteur 2,03, soit +103 %) et +0,806 ms en médiane (facteur 2,35). Le rendu des deux yeux double le coût côté processeur.
- Gain de l'optimisation (désactivation de NK_SS_SHADOW, NK_SS_POST_PROCESS, NK_SS_VFX, NK_SS_ANIMATION, hdr = false, et suppression des appels redondants FlushGraphRebuilds() et MaterialCollection::Upload() à chaque image) : en stéréo, la moyenne passe de 1,406 ms à 0,407 ms (-71,1 %, facteur 3,45) et la médiane de 1,402 ms à 0,383 ms (-72,7 %) ; en mono, la moyenne passe de 0,692 ms à 0,341 ms (-50,7 %).
- Coût de la stéréo après optimisation : +0,066 ms en moyenne (+19,4 %) et +0,098 ms en médiane (+34,4 %), car la part fixe commune (boucle 2D, audio, événements) domine le coût résiduel par œil.

Limites : malgré SetVSync(false), l'intervalle entre images reste calé autour de 16,67 ms (60 Hz) sur le swapchain Vulkan, et NkRendererStats::gpuTimeValid reste faux sur ce backend ; le gain mesuré porte donc sur le temps côté processeur avant Present et non directement sur des horodatages GPU. Les pics isolés de l'intervalle (91 à 234 ms) ne sont pas encore expliqués.

## Coût de la stéréo et optimisation, semaine 4, machine de Bella
Machine : [PROCESSEUR ET CARTES GRAPHIQUES]
Programme : src/interaction/vue_salle.cpp en Release, backend Vulkan, kit R3D [VERSION DU KIT], résolution 640x720 par œil, SANS_VSYNC=1, écart interpupillaire 63 mm. Code de mesure et optimisation écrits par mon binôme ; mesures lancées et relevées par moi.
Méthode : 30 images d'échauffement, puis 600 images mesurées par cas, une exécution par cas. Grandeur relevée : temps de construction et d'exécution avant Present, côté processeur. Le temps GPU n'est pas rapporté par ce backend.
Date : 27 décembre 2026

| Cas | Moyenne | Médiane | Plus longue |
|---|---|---|---|
| 1 œil, avant optimisation | 0,478 ms | 0,477 ms | 0,911 ms |
| 2 yeux, avant optimisation | 0,900 ms | 0,829 ms | 4,266 ms |
| 1 œil, après optimisation | 0,191 ms | 0,191 ms | 0,556 ms |
| 2 yeux, après optimisation | 0,436 ms | 0,407 ms | 1,534 ms |

Coût de la stéréo : +88,3 % avant optimisation, +128,3 % après (moyennes).
Effet de l'optimisation : −60,0 % en mono, −51,6 % en stéréo (moyennes).
Intervalle entre images : environ 8,4 ms dans trois cas ; 10,5 ms en moyenne dans le cas stéréo avant optimisation, avec 59 images au-dessus de 11,1 ms.
Limites : une seule exécution par cas ; temps CPU uniquement, pas le temps GPU ; les valeurs diffèrent de celles de mon binôme car la machine est différente.
Fichiers bruts : docs/captures/mesures_{mono,stereo}_{avant,apres}_bella_s4.txt
