# Journal des modifications

## V1.6.0 — Langues et police pixel

**Langues** : espagnol, italien, portugais et allemand s'ajoutent à l'anglais et au français ; le
français retrouve ses accents. Table unique `src/strings.def` (176 textes × 6 langues), export
`docs/translations.csv` pour relecture. Indices des langues déjà enregistrées inchangés (EN = 0,
FR = 1). Codes du fichier de config : `en fr es it pt de`.

**Police pixel Spleen** (BSD-2) à la place des polices intégrées de TFT_eSPI (ASCII seulement) :
- 8x16 (corps, 40 colonnes) et 6x12 (pieds de page, 52 colonnes), Latin-1 complet.
- Moteur dédié : `font.*` (pur, testé), `text.*` (dessin, échelle entière, alignement, troncature),
  tables générées par `tools/gen_font.py` (5,3 Ko de flash). Prépare l'interface pixel art.
- Tous les écrans migrés ; chiffres du code-barres en 16×32, numéro de page en 32×64 (échelle
  entière de la même police).
- Le compteur « n/N » des listes n'est affiché que s'il ne chevauche pas le titre.

**Outils (Réglages → Avancé)**
- **Aperçu PNG** : affiche en plein écran des PNG 320×170 de `/tagtinker/mockups/` pour tester des
  maquettes à la taille réelle. Molette = image suivante / précédente, clic = recharger, appui long
  = quitter. Messages d'erreur précis (entrelacé, 16 bits, trop grand, invalide, mémoire). Décodeur
  PNGdec embarqué (`lib/PNGdec`, Apache-2.0, chemin SIMD S3 désactivé).
- **Test des polices** : tous les glyphes des deux polices + textes d'exemple de la langue courante.
- Listes de fichiers (BMP et PNG) triées par ordre alphabétique.

**Technique**
- Tests PC (66 700 vérifications) : chaque caractère de chaque texte existe dans la police ;
  largeurs d'écran (pieds de page 52, titres 31, autres textes 38 caractères) ; mêmes `%u`/`%s` dans
  toutes les langues ; UTF-8 (dont séquences invalides et 3 000 chaînes aléatoires) ; détection des
  glyphes vides (cas réel : le Spleen 5x8 a des codes accentués sans dessin) ; en-tête PNG ; tri de
  fichiers ; la table de glyphes doit correspondre aux BDF sources (`gen_font.py --check`).
- `docs/THIRD_PARTY.md` : licences des composants tiers.

## V1.5.2

Retours de test de la 1.5.1 intégrés.

**Corrections**
- **Animation LED pendant l'envoi** : le clignotement n'allumait que quelques LED de couleurs
  aléatoires et la barre laissait une LED blanche. Cause : FastLED 3.10 lance l'affichage en
  arrière-plan, et l'émetteur IR (RMT canal 1, 4 blocs mémoire) écrit dans des blocs qui
  chevauchent ceux de FastLED (canal 0, 2 blocs) : une rafale IR lancée pendant le transfert LED
  corrompait les pixels. L'animation attend maintenant la fin du transfert (borné à 20 ms) avant
  de rendre la main à l'émission. L'émetteur IR n'est pas modifié.
- **Éclair de charge** : de nouveau centré sur la pile (pile agrandie 20×12, éclair jaune cerné de
  noir à l'intérieur), pourcentage aligné.

**Fichier de configuration** (refonte, plus d'import manuel)
- Le menu *Fichier de config (SD)* est supprimé.
- Fichier à la **racine** de la SD : `/tagtinkerconfig.conf`.
- Créé au premier démarrage, **relu à chaque démarrage** (modification détectée par CRC-32 : les
  valeurs modifiées sont appliquées), et réécrit à chaque changement fait dans les menus.
- Nouvelle version qui ajoute des paramètres : le fichier est réécrit avec les nouvelles clés,
  valeurs de l'utilisateur conservées. Fichier d'une version plus récente : jamais écrasé.
- Sans carte SD ou avec un fichier non reconnu : aucun effet, aucun fichier touché.

**Technique**
- Le contrôle de syntaxe (`tools/stubs/check_syntax.sh`) pré-inclut désormais les en-têtes système
  (`unistd.h`, `pthread.h`...) que la vraie bibliothèque SD charge : il détecte les collisions de
  noms avec le système (une fonction nommée `sync()` faisait échouer la compilation réelle).
- Décision de synchronisation extraite en fonction pure (`configPlanSync`) et testée sur PC pour
  7 scénarios (inchangé, modifié, premier démarrage, nouvelle version, ancien fichier modifié,
  fichier plus récent, fichier inconnu) ; CRC-32 vérifié sur le vecteur de référence.

## V1.5.1

Retours de test de la 1.5.0 intégrés.

**Nouveautés**
- **Aperçu en direct** des LED : la couleur et l'effet changent pendant que l'on parcourt la liste
  (menus Couleur, Profil d'effet, Couleur de l'animation). Appui long : annule et restaure.
- **Animation LED pendant l'envoi** (Options LED > *Chargement LED*) : LED éteintes → clignotement
  au réveil de l'étiquette → barre qui s'allume LED après LED pendant les données → 3 pulsations
  à la fin. Couleur réglable (verte par défaut, avec option « Personnalisée »), animation
  désactivable, *Aperçu animation* pour la tester sans envoyer. Respecte la luminosité LED
  (0 % = aucune LED allumée). Les rafraîchissements LED n'ont lieu qu'entre deux rafales IR
  (jamais pendant) et uniquement quand l'affichage change.
- **Fichier de configuration** (remplacé en 1.5.2 : voir ci-dessus) : export / import des réglages,
  de la langue et des profils (Réglages > *Fichier de config (SD)*). Format texte à clés nommées,
  tolérant (clés inconnues et valeurs invalides ignorées et comptées), import avec confirmation,
  rien n'est modifié si le fichier n'est pas reconnu.
- Éclair de charge **jaune**, placé à gauche de l'icône de batterie (la barre de niveau reste verte,
  jaune puis rouge selon le niveau).

**Technique**
- Bibliothèques **figées** aux versions validées sur l'appareil : TFT_eSPI 2.5.43, RotaryEncoder
  1.6.0, FastLED 3.10.10.
- Avertissement `TOUCH_CS` de TFT_eSPI masqué (`DISABLE_ALL_LIBRARY_WARNINGS`).
- `runList` accepte un rappel de sélection (aperçu en direct).
- Tests PC : 10 600+ vérifications, dont le fichier de config (aller-retour complet, valeurs
  invalides, profils, 2 000 fichiers aléatoires sous ASan/UBSan), la barre, le clignotement et les
  3 pulsations.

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
