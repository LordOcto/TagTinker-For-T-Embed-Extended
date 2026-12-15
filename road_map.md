# Road map — TagTinker for T-Embed

Base : portage de [flyzen111](https://github.com/flyzen111-rgb/TAGTIKER-FOR-T-EMBED) du projet
[i12bp8/TagTinker](https://github.com/i12bp8/TagTinker) (Flipper Zero, **GPL-3.0**).
Cible matérielle : LilyGo T-Embed CC1101 (ESP32-S3, 16 Mo flash, PSRAM). Version actuelle : **1.6.0**.

Légende : ✅ fait · 🔲 à faire · ⚠️ risque ou point à vérifier · Taille : **S** (quelques heures), **M** (quelques soirées), **L** (plusieurs semaines)

> Cadre d'usage à rappeler dans le README : uniquement sur des étiquettes **que l'on possède**.
> Cela vaut aussi pour le Tarot et pour l'envoi de QR codes.

---

## 1. Déjà implémenté

- ✅ Traduction français / anglais (anglais par défaut)
- ✅ Profils d'étiquettes : ajout, renommage, suppression
- ✅ Clavier AZERTY / QWERTY à lignes strictes, caractères spéciaux, déplacement vertical Back + molette (touche GPIO6)
- ✅ Réglage de la luminosité de l'écran avec sécurité (10 % réel = 0 % utilisateur)
- ✅ Menu LED : Couleur (9 + Personnalisée RVB par pas de 5), Luminosité, Options effet (profil + vitesse), effets Comète / Scanner / Pulsation / Respiration / Rainbow
- ✅ Réorganisation des menus
- ✅ Version du firmware affichée dans le menu principal
- ✅ Section « Créer un contenu » pré-ajoutée (non fonctionnelle)
- ✅ Validation stricte du code-barres (1 lettre + 16 chiffres), migration automatique des réglages LED
- ✅ V1.5 : code restructuré en modules, tests sur PC, pastille de batterie, version unique
- ✅ V1.5.1 : aperçu LED en direct, animation LED pendant l'envoi (couleur réglable), éclair de charge jaune, bibliothèques figées
- ✅ V1.5.2 : animation LED corrigée (conflit mémoire RMT avec l'IR), éclair centré, fichier `/tagtinkerconfig.conf` automatique (créé, relu au démarrage, mis à jour)

---

## 2. Vue d'ensemble et dépendances

| Fonction | Taille | Dépend de | Risque |
|---|---|---|---|
| Ménage technique (version unique, i18n par identifiants, CI) | M | — | ✅ fait (V1.5) |
| Affichage batterie | S | — | ✅ fait (V1.5), à valider |
| Nouvelles langues | M à L | i18n par identifiants, **choix des polices** | moyen (accents, cyrillique) |
| Générateur de QR code | M | source de pixels en mémoire | moyen |
| Mode USB (carte SD) | M | — | moyen |
| Webuser protégé + convertisseur BMP | L | Wi-Fi, stockage des fichiers | moyen à élevé |
| Tarot secret | S à M | source de pixels en mémoire, images préparées | faible |
| Application Android / BLE | L | commande « envoyer un code-barres » stable | élevé |
| Interface graphique | L, en continu | choix des polices | faible, mais long |

Ordre proposé : 1.5 → 1.6 → 1.7 → 1.8 → 1.9 → 2.0. Il peut bouger, voir les questions ouvertes en fin de document.

---

## 3. Versions

### V1.5 — Fondations ✅ (livrée, à valider sur l'appareil)
Objectif : ne pas empiler de nouvelles fonctions sur des points fragiles.

- ✅ **Version unique** : `custom_version` dans `platformio.ini`, reprise par le code, le nom du binaire et le workflow
- ✅ **Traduction par identifiants** (`strings.def`, une ligne = toutes les langues) : prérequis des 6 nouvelles langues
- ✅ **Lecture BMP robuste** : refus clair des BMP compressés, tronqués, anciens en-têtes, trop larges
  - 🔲 reste : palette inversée (1 bit). Non fait volontairement : le sens des bits dépend du préparateur web, risque de casser des images qui fonctionnent
- 🔲 **Vérifier le canal RMT** de l'IR (chevauchement possible avec FastLED) : **non modifié**, exige l'appareil. Procédure : envoyer une image en LED allumées, puis éteintes ; si résultat différent, tester le canal 2 avec 2 blocs
- ✅ **CI** : PlatformIO figé (6.1.19), tests PC + vérification de syntaxe avant la compilation
- ✅ **Développement local** : VS Code + PlatformIO, `CHANGELOG.md`, `docs/ARCHITECTURE.md`, `.editorconfig`
- ✅ **Découpage de `main.cpp`** en 26 modules, mémoire réduite (plans à 1 bit par pixel, listes allouées à la demande)
- ✅ **Pastille batterie / charge** dans l'en-tête. ⚠️ À valider sur l'appareil : lecture des registres BQ27220 / BQ25896

### V1.5.1 / V1.5.2 — Retours de test ✅ (validées sur l'appareil)
- ✅ Éclair de charge jaune centré sur la pile ; aperçu LED en direct (couleur, effet) ; animation LED d'envoi (clignotement, barre, 3 pulsations)
- ✅ Fichier `/tagtinkerconfig.conf` à la racine de la SD : créé au premier démarrage, relu à chaque démarrage (modifications prises en compte), mis à jour par les nouvelles versions
- ✅ Pas de différence de temps de démarrage avec ou sans carte SD
- 🔲 Interface définitive de la pastille batterie (V2.0) : l'éclair est provisoire
- 🔲 Idée : afficher brièvement « Config appliquée » au démarrage quand le fichier a été modifié

### V1.6 — Langues et police pixel ✅ (livrée, à valider sur l'appareil)
- ✅ Police Spleen 8x16 / 6x12 (BSD-2), moteur de police pixel (`font` / `text`), tous les écrans migrés
- ✅ Français accentué + espagnol, italien, portugais, allemand (176 textes × 6 langues, `docs/translations.csv`)
- ✅ Aperçu PNG 320×170 (Réglages → Avancé) + page « Test des polices » ; gabarit et exemples dans `docs/mockups/`
- 🔲 **À valider sur l'appareil** : rendu des polices (page de test), aucun texte tronqué ou chevauchant dans chaque langue, visionneuse PNG (couleurs, centrage, erreurs)
- 🔲 **À valider par toi** : relecture des traductions (`docs/translations.csv`)
- ⚠️ Compilation : PNGdec est maintenant **embarqué** dans `lib/PNGdec` (SIMD S3 désactivé) pour éviter tout risque de build
- 🔲 Reporté : polonais et russe (le moteur par plages permet de les ajouter plus tard avec une police qui les contient, ex. Terminus)

### V1.7 — Créer un contenu : QR code
- 🔲 **Source de pixels en mémoire** : aujourd'hui l'envoi lit un BMP sur la SD ; il faut pouvoir envoyer un buffer généré (prérequis du QR et du Tarot) — M
- 🔲 **Générateur de QR** (bibliothèque légère type `QRCode`, licence MIT) : texte ou lien, mise à l'échelle selon la résolution de l'étiquette du profil choisi — M
- 🔲 Saisie du texte : par le clavier à molette pour les textes courts. ⚠️ Un lien long est pénible à saisir ; la saisie confortable viendra avec le webuser (V1.8) ou le téléphone (V2.0)
- 🔲 Vérifier la capacité : taille de l'étiquette et version de QR (une étiquette de 152×152 px limite la longueur du lien)

### V1.8 — Mode USB et webuser
**Mode USB (carte SD)** — M
- 🔲 Écran « Mode USB » : le PC voit la SD (stockage de masse via l'USB natif de l'ESP32-S3)
- ⚠️ La SD partage le bus SPI avec l'écran, et le firmware ne doit pas écrire dessus pendant que le PC la monte : démonter côté firmware avant d'activer le mode, remonter à la sortie. Vérifier les options USB du `platformio.ini` (CDC, flash par USB)

**Webuser protégé** — L
- 🔲 Le T-Embed crée un point d'accès Wi-Fi (WPA2) **le temps d'une session** : mot de passe affiché sur l'écran, arrêt automatique après inactivité
- 🔲 Page web embarquée en flash, reprenant le préparateur d'images de i12bp8 (il s'exécute entièrement dans le navigateur) : dépôt, dither, conversion, envoi du BMP vers la SD
- ✅ Licence : le projet d'origine est en GPL-3.0, la réutilisation est possible en conservant la licence et les crédits dans le dépôt et dans la page
- 🔲 Limiter la taille des envois, n'accepter que des BMP au bon format, mot de passe aléatoire à chaque session
- ⚠️ Arrêter le serveur Wi-Fi pendant l'émission IR pour ne pas perturber les temporisations
- ⚠️ Le mot de passe en HTTP simple protège contre un voisin, pas contre quelqu'un qui écoute le réseau local. Acceptable ici car le réseau est éphémère et local ; à documenter

### V1.9 — Tarot secret
- 🔲 Séquence « Konami » à la molette dans le menu principal (ex. 6 crans gauche, 6 droite, 6 gauche), avec machine à états et remise à zéro sur délai ou autre action — S
- 🔲 Menu caché « Tarot » : tirage aléatoire (générateur matériel `esp_random()`), **sans répétition immédiate** (tirage dans un paquet épuisé puis remélangé) — S
- 🔲 Images préstockées en flash (partition dédiée), préparées par un script Python depuis ton dossier d'images, une version par type d'étiquette — M
- 🔲 Décision à prendre : paquet de 22 arcanes majeurs ou paquet libre ?

### V2.0 — Téléphone et interface
**Application / BLE** — L
- 🔲 Service BLE sur le T-Embed (bibliothèque NimBLE) : réception d'un code-barres de 17 caractères, validation avec la même fonction que le firmware, sélection du profil
- 🔲 Côté téléphone, deux voies à comparer :
  - **A. Page web (PWA) hébergée en HTTPS** (GitHub Pages) avec Web Bluetooth et lecture de code-barres par la caméra : aucun APK à maintenir, fonctionne sous Chrome Android. ⚠️ La caméra exige HTTPS, donc impossible depuis la page servie par le T-Embed en Wi-Fi (HTTP)
  - **B. Application Android native** : plus confortable (scan, historique), mais coût de maintenance plus élevé (signature, mises à jour Android)
- ⚠️ Appairage / sécurité : n'accepter que les commandes d'un téléphone appairé

**Interface graphique** — en continu
- 🔲 Tampon d'affichage (sprites TFT_eSPI, la carte dispose de PSRAM) pour supprimer le scintillement des redessins complets
- 🔲 Icônes dans le menu principal, thème de couleurs, en-tête avec batterie, barre de défilement des listes
- 🔲 Éviter une grosse bibliothèque (LVGL) : coût mémoire et complexité disproportionnés pour ce projet

---

## 4. Dette technique connue (à traiter au fil de l'eau)
- Reporter dans `CHANGELOG.md` l'historique actuellement dans le README
- Tests hôte du protocole : ajouter un test de non-régression sur la compression RLE
- Documenter le brochage utilisé (GPIO6 = touche Back) dans `board_pins.h`

## 5. Questions ouvertes
**À trancher avant de démarrer la V1.6 :**
1. **Police** : Spleen 8x16 (corps) + 6x12 (pieds de page) te convient comme point de départ ? (la police « style Flipper » définitive se choisira avec l'interface pixel art)
2. **Relecture** des traductions : as-tu des personnes pour relire certaines langues, ou je les rédige et on corrige au fil des retours ?

**Plus tard :**
1. **Tarot** : tu fournis les images à quel format (PNG/JPG, quelle taille) ? Un paquet de 22 ?
2. **Webuser** : saisie de l'URL du QR et envoi d'images, ou plutôt un outil de gestion des profils aussi ?
3. **Téléphone** : on part sur la PWA (voie A) pour valider vite, ou directement sur l'application native ?
4. **Interrupteur LED** retiré en V1.4.2 (0 % = éteint) : tu le veux de retour ? (l'animation d'envoi a maintenant son propre interrupteur)
