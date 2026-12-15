# Journal des modifications

## V1.5.0 — Fondations

Version de restructuration : le comportement existant est conservé, le code est réorganisé pour
accueillir les prochaines fonctions (voir `road_map.md`).

**Nouveautés**
- Pastille de batterie dans l'en-tête (niveau et indicateur de charge), lecture seule I2C
  (jauge BQ27220, chargeur BQ25896). Rien n'est affiché si les circuits ne répondent pas.
- Lecture BMP renforcée : refus clair des BMP compressés (RLE), des fichiers tronqués et des
  en-têtes anciens ; message dédié pour les images trop larges (1024 px max).

**Architecture**
- `main.cpp` (1 550 lignes) découpé en modules : `settings`, `profiles`, `display`, `input`, `ui`,
  `keyboard`, `leds`, `battery`, `sdcard`, `bmp_*`, `tx_engine`, `screens_*`, `i18n`, `services`.
- Traductions par identifiants (`strings.def`, une ligne = tous les textes d'une chaîne) à la
  place de la correspondance sur le texte français. Ajouter une langue = une colonne.
- Version unique : `custom_version` dans `platformio.ini`.

**Mémoire**
- Plans de pixels à 1 bit par pixel au lieu d'1 octet (÷ 8) : 296×128 passe de 2 × 37,9 Ko à
  2 × 4,7 Ko pendant la préparation d'une image. Le second plan « transparent » d'une étiquette
  couleur n'est plus alloué du tout.
- Liste des fichiers BMP (3 Ko) allouée uniquement pendant l'écran d'envoi, et libérée avant la
  préparation de l'image.
- Tampon d'émission IR réduit de 4 084 à 1 540 octets.
- Plus d'objets `String` (tas) dans le chargement des profils.

**Qualité**
- Tests sur PC (7 600+ vérifications) : le nouvel encodage compact est comparé octet à octet à
  l'ancien ; traductions (complétude, formats, largeur des pieds de page), profils, BMP,
  clavier, effets LED, batterie.
- Compilation à blanc de tous les fichiers avec maquettes Arduino (`tools/stubs`).
- Workflow : tests avant compilation, version de PlatformIO figée (6.1.19), nom des binaires
  tiré de `custom_version`.
- Compteur « n/N » des listes redessiné sur le fond de l'en-tête (il avait un fond noir).

**Corrections**
- Un test d'émission IR lancé après une annulation précédente ne s'arrête plus immédiatement.

## V1.4.2
- Clavier de saisie des noms : lignes strictes AZERTY ou QWERTY, chiffres au-dessus, deux lignes
  de caractères spéciaux, touches en blanc. Molette seule = touche suivante ; touche latérale
  **Back (GPIO6) maintenue + molette = changement de ligne** (comme sous Bruce).
- Menu LED réorganisé : Couleur (9 couleurs + Personnalisée) / Luminosité / Options effet
  (Profil, Vitesse) / Retour. Réglage Rouge/Vert/Bleu par pas de 5, uniquement dans la couleur
  « Personnalisée ».
- Suppression de « Rainbow fixe ». « Chase » remplacé par « Scanner » (aller-retour avec
  traînée). « Comète » inchangé.
- Réglages LED migrés automatiquement (clé NVS `ledcol2`).
- Validation stricte du code-barres (1 lettre majuscule + 16 chiffres).
- Traductions anglaises manquantes ajoutées.

## V1.4.1
- Couleur RGB personnalisée, effets animés (rainbow, pulse, comet, chase, breathing), vitesse
  d'effet 1-10, pas de luminosité écran de 5 %, sélecteur de clavier AZERTY/QWERTY
  (Réglages > Avancé).
