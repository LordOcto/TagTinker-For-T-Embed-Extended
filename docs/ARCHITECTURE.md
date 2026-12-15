# Architecture du firmware

Principe : **la logique pure est séparée du matériel**. Tout ce qui ne touche ni l'écran, ni les
broches, ni la carte SD vit dans des fichiers sans `#include <Arduino.h>` et est testé sur PC
(`tools/host_tests`). Le reste est une fine couche matérielle.

## Couches (de bas en haut)

| Couche | Fichiers | Rôle | Testé sur PC |
|---|---|---|---|
| Protocole | `tagtinker_proto.*` | trames ESL, encodage RLE/brut, CRC (code d'origine) | oui |
| Logique pure | `settings_model`, `profile_list`, `config_file`, `bmp_format`, `pixel_planes.h`, `keyboard_layout`, `led_math.h`, `battery_calc`, `i18n` | règles, validation, calculs | oui |
| Matériel | `board`, `display`, `input`, `leds`, `battery`, `sdcard`, `nvs_store`, `ir_tx`, `bmp_loader` | broches, écran, I2C, SD, RMT | compilation à blanc |
| Services | `settings_store`, `profiles`, `config_store`, `tx_engine`, `services` | persistance NVS, moteur d'envoi, tâches de fond | compilation à blanc |
| Interface | `ui`, `keyboard`, `screens_*` | widgets réutilisables et écrans | compilation à blanc |
| Entrée | `main.cpp` | `setup()` / `loop()` uniquement | — |

Une couche n'appelle que celles du dessous. `input` ne connaît pas `leds` ni `battery` : `main`
lui donne un rappel (`inputSetIdleHook(servicesTick)`).

## Règles pour ajouter…

**Un texte** : une ligne `X(ID, "English", "Francais")` dans `src/strings.def`, puis
`tr(STR_ID)`. Les tests vérifient qu'aucune langue n'est vide, que les `%u`/`%s` sont identiques
dans toutes les langues et que les pieds de page (`STR_FOOT_*`) tiennent sur 53 caractères.
Pas d'accents pour l'instant (polices ASCII, voir road map V1.6).

**Une langue** : une colonne dans `strings.def` (à chaque ligne), une valeur dans l'enum `Lang`
(`i18n.h`) et dans les tableaux de `i18n.cpp`. Le compilateur refuse une table incomplète.

**Un réglage** : un champ dans `Settings` (valeur par défaut), la plage dans `settingsSanitize`,
une clé NVS dans `settings_store.cpp` (≤ 15 caractères), un test dans `test_settings`.
Si un ancien réglage change de sens, ajouter une **nouvelle clé** et une fonction de migration
(exemple : `ledcol` → `ledcol2`).

**Un écran** : une fonction dans le bon `screens_*.cpp`, déclarée dans `screens.h` si elle est
appelée depuis un autre fichier. Utiliser `runList`, `showMessage`, `runAdjust` plutôt que de
redessiner à la main. Les libellés de liste sont fournis par un `LabelFn`. Les index de menu sont
des `enum` locaux (jamais de nombres magiques).

**Un effet LED** : valeur dans `LedEffect`, texte dans `strings.def` (groupe contigu — ne pas
insérer au milieu), calcul dans `led_math.h` s'il est testable, rendu dans `leds.cpp`.

**Une clé de configuration** (fichier `/tagtinkerconfig.conf`) : ajouter une ligne dans `kNumKeys`
ou `kNameKeys` de `config_file.cpp` — la même table sert à l'écriture et à la lecture. Utiliser un
**nom stable** (jamais un numéro d'index). Si le champ n'existe pas encore dans `Settings`,
l'ajouter d'abord (valeur par défaut + `settingsSanitize` + clé NVS). C'est tout : au premier
démarrage de la nouvelle version, le fichier existant est détecté comme incomplet
(`ConfigResult::missing`) et réécrit avec la nouvelle clé, valeurs de l'utilisateur conservées.
Ne bumper `kConfigFormatVersion` que pour un changement **incompatible** du format.

**Synchronisation de la configuration** : `configSyncAtBoot()` (au démarrage) et `configMirror()`
(après chaque `settingsSave()` / `profilesSave()`). Le CRC du dernier contenu connu est gardé en
NVS (`cfgcrc`) : un CRC différent au démarrage = fichier modifié à la main. La décision
(`configPlanSync`) est pure et testée ; ne pas y mettre d'accès SD.

**Animation LED d'envoi** : `leds.cpp` (états `Blink` / `Bar` / `Pulses`), calculs dans
`led_math.h`. `tx_engine` expose `txSetTickHook()`, appelé avant chaque rafale IR : c'est le seul
endroit où les LED peuvent être redessinées pendant une émission (jamais pendant une rafale).
Ne dessiner qu'en cas de changement d'état. Les pulsations de fin sont animées par `ledsUpdate()`
(non bloquant) : le message de fin s'affiche pendant qu'elles jouent.

## Mémoire

- Textes : tableaux `const` (flash). Aucun `String` Arduino.
- Image à envoyer : plans à 1 bit par pixel (`pixel_planes.h`), allocation à la demande, libérée
  dès que la charge utile est encodée.
- Liste de fichiers : allouée seulement pendant l'écran d'envoi (`fileListScan` / `fileListFree`).
- Tampon IR : dimensionné sur `TAGTINKER_MAX_FRAME_SIZE`.

## Points matériels à connaître

- Bus SPI partagé écran / SD / CC1101 : ne jamais accéder à la SD pendant une émission IR.
- IR : RMT canal 1, 4 blocs mémoire (`ir_tx.cpp`) ; FastLED 3.10 : RMT canal 0, 2 blocs, affichage
  **asynchrone** (`show()` rend la main avant la fin). Les blocs mémoire des deux se chevauchent :
  ne jamais lancer une rafale IR pendant un transfert LED → après `FastLED.show()` hors du
  fonctionnement normal des effets, appeler `FastLED.wait()` (voir `showAndWait()` dans `leds.cpp`).
  Le drapeau `-DFASTLED_RMT_MAX_CHANNELS` n'est plus lu depuis FastLED 3.10. Ne pas modifier
  `ir_tx.cpp` sans test sur l'appareil.
- Touche Back = GPIO 6 (`BOARD_USER_KEY`), état de repos lu au démarrage.
- Batterie : BQ27220 (0x55) et BQ25896 (0x6B) sur I2C GPIO 8/18, lecture seule.
