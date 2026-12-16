# TagTinker pour LilyGo T-Embed CC1101

[English](../README.md) | **Français** | [Español](README.es.md) | [Italiano](README.it.md) | [Português](README.pt.md) | [Deutsch](README.de.md)

Portage de [TagTinker](https://github.com/i12bp8/TagTinker) (Flipper Zero, GPL-3.0) vers le
**LilyGo T-Embed CC1101** (ESP32-S3). Il envoie des images BMP à des tags électroniques de rayon
(ESL) infrarouges **que vous possédez**. Protocole : recherches de
[furrtek](https://www.furrtek.org/?a=esl).

> **Usage** : uniquement sur vos propres tags. Ne modifiez pas ceux d'un magasin, ne perturbez pas
> l'infrastructure d'un tiers. Sur beaucoup de tags, retirer la pile efface la programmation : le
> tag devient inutilisable.

Le CC1101 (radio sous-GHz) n'est **pas** utilisé : TagTinker fonctionne en infrarouge, via la LED IR
de la carte (GPIO 2).

## Obtenir le .bin (sans rien installer)

1. Créez un dépôt GitHub (gratuit) et déposez-y **tout le contenu** de ce dossier, y compris le
   dossier caché `.github`.
2. Onglet **Actions** → workflow *Build firmware* → attendez la fin (3 à 6 min la 1re fois).
3. Ouvrez l'exécution → **Artifacts** → `tagtinker-tembed` → deux fichiers :
   - `TagTinker-T-Embed-V<version>.bin` : **celui à copier sur la carte SD** pour votre Launcher.
   - `TagTinker-T-Embed-V<version>-Full.bin` : image complète à flasher à l'adresse `0x0`
     (esptool / outil web), seulement si vous voulez remplacer le firmware.

Alternative locale : installez PlatformIO puis `pio run -e t-embed-cc1101` ; le binaire est
`.pio/build/t-embed-cc1101/TagTinker-T-Embed-V<version>.bin`. Voir « Développement » plus bas.

## Utilisation

1. Préparez une image avec l'outil web de TagTinker : <https://i12bp8.github.io/TagTinker/>
   (choisissez le profil de votre tag, téléchargez le BMP).
2. Copiez le BMP dans `/tagtinker/dropped/` sur la carte SD (FAT32, SanDisk ≤ 32 Go conseillé par
   LilyGo ; le dossier est créé au premier accès).
3. Sur le T-Embed :
   - **Gestion des tags** : enregistrer jusqu'à 5 profils, choisir le profil actif, ajouter un
     code-barres (1 lettre + 16 chiffres), renommer ou supprimer un profil. Les profils sont
     conservés en mémoire NVS.
   - **Envoyer une image BMP** → choisissez le fichier → choisissez le Tag (étape ignorée si vous n'en avez qu'un) → page (0-7) → clic pour envoyer.
   - **Créer un contenu → QR code** : une liste avec *Nouveau QR code*, un code de démo (il mène
     à ce projet) et jusqu'à 8 codes enregistrés. Saisissez un texte ou un lien au clavier (100
     caractères au maximum ; la touche de casse en bas à droite alterne majuscules et minuscules),
     vérifiez l'aperçu, puis cliquez pour les actions : envoyer, enregistrer, modifier le texte,
     supprimer. À l'envoi, vous choisissez le Tag et la page ; le code est dessiné en noir sur
     blanc, aussi grand que ce tag le permet, avec au moins 2 pixels par module. Un texte trop
     long pour le tag est refusé.
   - **Réglages → Options LED** :
     - *Couleur* : 9 couleurs + « Personnalisée » (Rouge/Vert/Bleu par pas de 5). **Aperçu en
       direct** : les LED changent pendant que vous parcourez la liste ; appui long = annuler et
       restaurer.
     - *Luminosité* : 0–100 % (0 % = LED éteintes, y compris pendant l'envoi).
     - *Options effet* : profil (fixe, arc-en-ciel animé, pulsation, comète, scanner, respiration,
       avec aperçu en direct) et vitesse 1–10.
     - *Chargement LED* : animation pendant l'envoi d'une image : LED éteintes, **clignotement** au
       réveil du tag, **barre** qui s'allume LED après LED pendant les données, puis
       **3 pulsations** à la fin. Couleur réglable (verte par défaut), animation désactivable, et
       *Aperçu animation* pour la voir sans rien envoyer.
     Les réglages sont conservés en mémoire NVS. GPIO15 reste actif car il alimente aussi le CC1101
     et l'amplificateur audio.
   - Placez la LED IR **tout près** de la fenêtre IR du tag. Le bouton annule l'envoi.

Commandes : **tourner** = choisir / changer une valeur, **clic** = valider, **appui long** = retour.

## Ce qui est porté / pas porté

| Porté | Non porté |
|---|---|
| 5 profils nommés, détection des tags (table d'origine) | Tags à segments (pas d'image) |
| Envoi BMP mono et couleur d'accent rouge/jaune (BMP 1 bit ou 2 plans) | SmartTag Color 2.6 (type 1626) |
| Compression auto / brute / RLE, répétition des trames | Broadcast (agit sur tous les tags à portée) |
| Redimensionnement automatique de l'image vers la taille du tag | Rendu de texte, scan NFC, plugins Wi-Fi |

## Vérifications faites (sur PC) et limites

Fait : les trames produites (ping, paramètres, données, rafraîchissement, CRC) ont été comparées
octet par octet au code d'origine du Flipper sur 6 048 combinaisons (images mono / 2 plans,
plusieurs tailles, orientations de BMP, 3 modes de compression, 6 modèles, 2 pages), avec
décodage d'impulsions RMT simulées. Le code C++ compile sans avertissement contre des maquettes
des API Arduino/RMT/SD/TFT.

**Non vérifié sur le vrai matériel** : compilation PlatformIO complète, affichage, encodeur, SD, et
surtout l'émission IR réelle.

## Si ça ne marche pas

- **Écran décalé / couleurs inversées** : dans `platformio.ini`, retirez `-DTFT_INVERSION_ON=1`
  ou `-DCGRAM_OFFSET=1`. L'orientation se règle dans *Réglages*.
- **Encodeur à l'envers** : *Réglages → Avancé → Sens encodeur*. S'il saute plusieurs crans,
  changez `LatchMode::TWO03` en `FOUR3` dans `input.cpp`.
- **Le tag ne réagit pas** :
  1. *Réglages → Réglages transmission → Test LED IR (caméra téléphone)* : filmez la LED avec un téléphone, elle doit apparaître
     allumée. (Ce test prouve que la LED s'allume, pas que la modulation est fidèle.)
  2. Certains T-Embed CC1101 Plus ont une émission IR défaillante (voir l'issue #64 du dépôt
     LilyGo). Testez l'exemple `infrared_send_test` de LilyGo.
  3. **Point faible connu** : les tags ESL attendent une porteuse d'environ **1,25 MHz**. La LED du
     T-Embed est prévue pour des télécommandes à 38 kHz ; son étage de commande peut être trop lent
     ou trop faible à cette fréquence, et sa portée est courte. Collez la LED au tag, ou envisagez
     une LED IR externe rapide (GPIO libre à modifier dans `board_pins.h`).
- **Erreur « Image trop lourde »** : en mode brut, une image 2 plans 800x480 dépasse les 65 535
  octets du champ « taille » du protocole. Utilisez la compression auto ou RLE. (Le code d'origine
  tronque silencieusement cette valeur ; ce portage refuse plutôt que d'envoyer une trame
  corrompue.)

## Langues et police

Six langues : **anglais** (par défaut), **français, espagnol, italien, portugais, allemand**
(Réglages → Langue). L'interface utilise les polices pixel **Spleen** (8x16 pour le corps, 6x12
pour les pieds de page) : accents du Latin-1 complets (é è ê ë à â ç î ï ô ù û ü ñ ã õ ä ö ß ¿ ¡…).
Les caractères hors Latin-1 (`œ`, `’`, `€`, `…`) ne sont pas affichables : les textes les évitent,
et un test refuse tout caractère absent de la police. Le mot **« Tag »** désigne les étiquettes
électroniques dans toutes les langues.

Relire ou corriger les traductions : ouvrir `docs/translations.csv` dans un tableur (une ligne par
texte, une colonne par langue, avec la limite de largeur), puis reporter les corrections dans
`src/strings.def` (voir `docs/ARCHITECTURE.md`). `tools/export_translations.py` régénère le CSV.

## Aperçu de maquettes PNG (Mode Dev)

> **Mode Dev** : cet outil et le test des polices n'apparaissent dans **Réglages → Avancé** qu'une
> fois le Mode Dev activé. L'accès est caché (un code spécial saisi dans l'éditeur de code-barres au
> lieu de créer un profil) et se désactive depuis le même menu Avancé.

Pour tester des maquettes d'interface à la taille réelle de l'écran :

1. Créez des PNG de **320 × 170 pixels** (8 bits par canal ou moins, non entrelacés ; la
   transparence est composée sur fond noir ; les couleurs sont affichées en 65 536 couleurs).
2. Copiez-les dans **`/tagtinker/mockups/`** sur la carte SD (dossier créé automatiquement).
3. **Réglages → Avancé → Aperçu de maquette PNG**, choisissez une image.

Dans la visionneuse : **molette** = image suivante / précédente (ordre alphabétique), **clic** =
recharger le fichier (utile si vous venez de le remplacer), **appui long** = quitter. Rien n'est
ajouté sur l'image : pas de texte, pastille batterie masquée. Une image plus petite est centrée.

`docs/mockups/` contient un **gabarit** (zones de l'interface, grille de 10 px) et deux **exemples**
rendus avec les vraies polices et couleurs. `python3 tools/make_mockup_samples.py` les régénère.

**Réglages → Avancé → Test des polices** affiche tous les caractères des deux polices et des textes
d'exemple dans la langue courante, pour vérifier le rendu sur l'appareil.

## Fichier de configuration

`/tagtinkerconfig.conf`, **à la racine de la carte SD**, est géré automatiquement :

- **Créé** au premier démarrage avec la carte SD (réglages, langue, profils).
- **Relu à chaque démarrage** : si vous l'avez modifié (sur un PC par exemple), vos valeurs sont
  appliquées. Aucune action dans les menus.
- **Toujours à jour** : chaque changement fait dans les menus est réécrit dans le fichier.
- **Mis à jour par les nouvelles versions** : si une version ajoute des paramètres, le fichier est
  réécrit avec les nouvelles clés, **en conservant vos valeurs**. Un fichier écrit par une version
  plus récente n'est jamais écrasé par une version plus ancienne (utile avec le Launcher).
- Sans carte SD, rien ne change : les réglages restent en mémoire interne (NVS).

Texte lisible, une ligne `cle=valeur`, `#` pour un commentaire. Les clés sont des **noms**
(`led_color=green`), pas des numéros : le fichier reste valable d'une version à l'autre. Une clé
inconnue ou une valeur invalide est ignorée. La liste de profils n'est remplacée que si le fichier
contient au moins un profil valide. Exemple complet :
[tagtinkerconfig.example.conf](tagtinkerconfig.example.conf).

Valeurs : nombres 0-255 / 0-100 / 1-10 selon la clé ; couleurs `red green blue cyan magenta yellow
white orange purple custom` ; effets `static rainbow pulse comet scanner breathing` ;
`keyboard=azerty|qwerty` ; `compression=auto|raw|rle` ; `language=en|fr|es|it|pt|de`.

## Notes matérielles

Les 8 LED WS2812 intégrées sont pilotées sur GPIO14. Leur alimentation partagée GPIO15 reste
activée pour préserver le CC1101 et l'amplificateur audio ; une luminosité de 0 % éteint les pixels
sans couper cette alimentation. FastLED utilise le canal RMT0 ; l'émetteur IR utilise le canal
RMT1. Les timings et les données du protocole IR ne sont pas modifiés.

La pastille de batterie de l'en-tête lit la jauge BQ27220 et le chargeur BQ25896 en I2C (lecture
seule). Si les circuits ne répondent pas, rien n'est affiché.

## Versionnement

Le firmware suit un versionnement progressif : `V1.0`, `V1.1`, `V1.2`, etc. Une correction ou
modification ciblée sans nouvelle fonctionnalité incrémente le correctif, par exemple `V1.2.1`.

**La version se change à un seul endroit** : `custom_version` dans `platformio.ini`. Elle est
reprise automatiquement par le code (menu principal), le nom du binaire et le workflow GitHub.
Historique : voir [CHANGELOG.md](../CHANGELOG.md) (en anglais).

## Développement (VS Code + PlatformIO)

1. Installez [VS Code](https://code.visualstudio.com/) puis l'extension **PlatformIO IDE**
   (proposée automatiquement à l'ouverture du dossier). Ouvrez ce dossier.
2. Compiler : bouton ✔ de la barre PlatformIO, ou `pio run -e t-embed-cc1101`.
   Téléverser : `pio run -e t-embed-cc1101 -t upload`.
3. **Avant chaque commit**, lancez les contrôles sur PC (aucun matériel, quelques secondes) :

   ```
   tools/host_tests/run.sh        # tests : protocole, traductions, profils, BMP, clavier, LED, batterie
   tools/stubs/check_syntax.sh    # compilation à blanc de tous les fichiers du firmware
   ```

   Ils tournent aussi dans le workflow GitHub, avant la compilation du firmware.
4. Organisation du code et règles d'ajout (écran, langue, réglage) : voir
   [ARCHITECTURE.md](ARCHITECTURE.md) (en anglais). Les commits suivent Conventional Commits.

## Licence et crédits

GPL-3.0 (voir `LICENSE`). Code protocole (`src/tagtinker_proto.*`) repris de TagTinker (i12bp8).
Recherche sur le protocole : furrtek. Brochage : dépôt officiel LilyGo T-Embed-CC1101. Polices :
Spleen (BSD-2-Clause), décodeur PNG : PNGdec (Apache-2.0). Détails dans `THIRD_PARTY.md`.
