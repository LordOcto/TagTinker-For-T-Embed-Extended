# TagTinker pour LilyGo T-Embed CC1101

Portage de [TagTinker](https://github.com/i12bp8/TagTinker) (Flipper Zero, GPL-3.0) vers le
**LilyGo T-Embed CC1101** (ESP32-S3). Il envoie des images BMP à des étiquettes électroniques
de rayon (ESL) infrarouges **que vous possédez**. Protocole : recherches de
[furrtek](https://www.furrtek.org/?a=esl).

> **Usage** : uniquement sur vos propres étiquettes. Ne modifiez pas celles d'un magasin, ne
> perturbez pas l'infrastructure d'un tiers. Sur beaucoup d'étiquettes, retirer la pile efface
> la programmation : le tag devient inutilisable.

Le CC1101 (sous-GHz) n'est **pas** utilisé : TagTinker fonctionne en infrarouge, via la LED IR
de la carte (GPIO 2).

## Obtenir le .bin (sans rien installer)

1. Créez un dépôt GitHub (gratuit) et déposez-y **tout le contenu** de ce dossier, y compris
   le dossier caché `.github`.
2. Onglet **Actions** → workflow *Build firmware* → attendez la fin (3 à 6 min la 1re fois).
3. Ouvrez l'exécution → **Artifacts** → `tagtinker-tembed` → deux fichiers :
   - `tagtinker-tembed-launcher.bin` : **celui à copier sur la carte SD** pour votre Launcher.
   - `tagtinker-tembed-full.bin` : image complète à flasher à l'adresse `0x0`
     (esptool / outil web), seulement si vous voulez remplacer le firmware.

Alternative locale : installez PlatformIO puis `pio run -e t-embed-cc1101` ; le binaire est
`.pio/build/t-embed-cc1101/TagTinker-T-Embed-V1.4.1.bin`. Le workflow GitHub publie aussi
`TagTinker-T-Embed-V1.4.1.bin` (application) et `TagTinker-T-Embed-V1.4.1-Full.bin` (image complète).

## Utilisation

1. Préparez une image avec l'outil web de TagTinker : <https://i12bp8.github.io/TagTinker/>
   (choisissez le profil de votre étiquette, téléchargez le BMP).
2. Copiez le BMP dans `/tagtinker/dropped/` sur la carte SD (FAT32, SanDisk ≤ 32 Go conseillé
   par LilyGo ; le dossier est créé au premier accès).
3. Sur le T-Embed :
   - **Gestion des étiquettes** : enregistrer jusqu'à 5 profils, choisir le profil actif,
     ajouter un code-barres (1 lettre + 16 chiffres), renommer ou supprimer un profil.
     Le profil actif et les autres profils sont conservés en mémoire NVS.
   - **Envoyer une image BMP** → choisissez le fichier → page (0-7) → clic pour envoyer.
   - **Réglages → Options LED** : activer/désactiver les 8 LED RGB, choisir une couleur, régler la luminosité (0–100 %) et sélectionner un effet (fixe, arc-en-ciel ou pulsation). Les réglages sont conservés en mémoire NVS. « Éteindre » coupe les pixels par logiciel ; GPIO15 reste actif car il alimente aussi le CC1101 et l’amplificateur audio.
   - Placez la LED IR **tout près** de la fenêtre IR de l'étiquette. Le bouton annule l'envoi.

Commandes : **tourner** = choisir / changer une valeur, **clic** = valider, **appui long** = retour.

## Ce qui est porté / pas porté

| Porté | Non porté |
|---|---|
| Gestion de 5 profils nommés, détection des étiquettes (table d'origine) | Étiquettes à segments (pas d'image) |
| Envoi BMP mono et couleur d'accent rouge/jaune (BMP 1 bit ou 2 plans) | SmartTag Color 2.6 (type 1626) |
| Compression auto / brute / RLE, répétition des trames | Broadcast (agit sur toutes les étiquettes à portée) |
| Redimensionnement automatique de l'image vers la taille du tag | Rendu de texte, scan NFC, plugins Wi-Fi |

## Vérifications faites (sur PC) et limites

Fait : les trames produites (ping, paramètres, données, rafraîchissement, CRC) ont été comparées
octet par octet au code d'origine du Flipper sur 6 048 combinaisons (images mono/2 plans,
plusieurs tailles, orientations de BMP, 3 modes de compression, 6 modèles, 2 pages), avec
décodage des impulsions RMT simulées. Le code C++ compile sans avertissement contre des
maquettes des API Arduino/RMT/SD/TFT.

**Non vérifié sur le vrai matériel** : compilation PlatformIO complète, affichage, encodeur, SD,
et surtout l'émission IR réelle.

## Si ça ne marche pas

- **Écran décalé / couleurs inversées** : dans `platformio.ini`, retirez `-DTFT_INVERSION_ON=1`
  ou `-DCGRAM_OFFSET=1`. L'orientation se règle dans *Réglages*.
- **Encodeur à l'envers** : *Réglages → Sens encodeur*. S'il saute plusieurs crans, changez
  `LatchMode::TWO03` en `FOUR3` dans `main.cpp`.
- **L'étiquette ne réagit pas** :
  1. *Réglages → Test LED IR* : filmez la LED avec un téléphone, elle doit apparaître allumée.
     (Ce test prouve que la LED s'allume, pas que la modulation est fidèle.)
  2. Certains T-Embed CC1101 Plus ont une émission IR défaillante (voir l'issue #64 du dépôt
     LilyGo). Testez l'exemple `infrared_send_test` de LilyGo.
  3. **Point faible connu** : les étiquettes ESL attendent une porteuse d'environ **1,25 MHz**.
     La LED du T-Embed est prévue pour des télécommandes à 38 kHz ; son étage de commande peut
     être trop lent ou trop faible à cette fréquence, et sa portée est courte. Collez la LED à
     l'étiquette, ou envisagez une LED IR externe rapide (GPIO libre à modifier dans
     `board_pins.h`).
- **Erreur « Image trop lourde »** : en mode brut, une image 2 plans 800x480 dépasse les 65 535
  octets du champ « taille » du protocole. Utilisez la compression auto ou RLE. (Le code d'origine
  tronque silencieusement cette valeur ; ce portage refuse plutôt que d'envoyer une trame
  corrompue.)

## Licence et crédits

GPL-3.0 (voir `LICENSE`). Code protocole (`src/tagtinker_proto.*`) repris de TagTinker
(i12bp8). Recherche sur le protocole : furrtek. Brochage : dépôt officiel LilyGo T-Embed-CC1101.

## Interface languages

The interface starts in English on first boot. English/French can be selected in
Settings and the choice is stored in ESP32 Preferences (NVS). Existing
transmission parameters remain available under Settings > Transmission Settings;
encoder direction and display rotation are under Settings > Advanced.


## Versionnement

Le firmware suit un versionnement progressif : `V1.0`, `V1.1`, `V1.2`, etc.
Une correction ou modification ciblée sans nouvelle fonctionnalité incrémente le
correctif, par exemple `V1.2.1`. La version affichée dans le menu principal et
le nom du binaire doivent toujours correspondre à la version publiée.

Les 8 LED WS2812 intégrées sont pilotées sur GPIO14. Leur alimentation partagée GPIO15 reste activée pour préserver le CC1101 et l’amplificateur audio ; l’option « Off » éteint les pixels sans couper cette alimentation. FastLED utilise le canal RMT0 ; l’émetteur IR est affecté au canal RMT1. Les timings et les données du protocole IR ne sont pas modifiés.

Version actuelle : **V1.4.1**. Le binaire PlatformIO est nommé
`TagTinker-T-Embed-V1.4.1.bin`.


## V1.4.1 development notes

- RGB custom color (R/G/B 0-255), fixed rainbow palette, animated rainbow, pulse, comet, color chase and breathing effects.
- LED effect speed: 1-10, persisted in NVS.
- Screen brightness encoder step: 5%, preserving the 0%=10% physical backlight floor.
- Rename keyboard layout selector: AZERTY/QWERTY (Settings > Advanced).
- Firmware application binary is renamed to `TagTinker-T-Embed-V1.4.1.bin`.

Localization note: this source still contains the original English/French translation table. Spanish, Italian, Portuguese and Russian have not yet been fully translated and are not exposed as selectable languages in this build.
