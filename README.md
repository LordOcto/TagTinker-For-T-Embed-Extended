# TagTinker for LilyGo T-Embed CC1101

**English** | [Français](docs/README.fr.md) | [Español](docs/README.es.md) | [Italiano](docs/README.it.md) | [Português](docs/README.pt.md) | [Deutsch](docs/README.de.md)

**TagTinker for T-Embed** is a firmware for the **LilyGo T-Embed CC1101** (ESP32-S3) that sends BMP
images to infrared electronic shelf tags (ESL) **that you own**. It is an extended fork of the
T-Embed port of [TagTinker](https://github.com/i12bp8/TagTinker) (Flipper Zero, GPL-3.0), developed
with its own interface, six languages and a modular code base tested on a PC.

**TagTinker for T-Embed** est un firmware pour le **LilyGo T-Embed CC1101** (ESP32-S3) qui envoie des
images BMP à des tags électroniques de rayonnage (ESL) infrarouges **dont vous êtes propriétaire**.
C'est un fork étendu du portage sur T-Embed de [TagTinker](https://github.com/i12bp8/TagTinker)
(Flipper Zero, GPL-3.0), développé avec sa propre interface, six langues et un code modulaire testé
sur PC.

**What it does today / Ce qu'il fait aujourd'hui**

- Up to 5 Tag profiles with barcode entry (AZERTY or QWERTY keyboard), mono and red/yellow BMP
  sending, send cancellation.
  Jusqu'à 5 profils de tags avec saisie du code-barres (clavier AZERTY ou QWERTY), envoi de BMP
  mono et rouge/jaune, annulation de l'envoi.
- QR codes generated on the device from a text or a link, sent to the Tag.
  Codes QR générés sur l'appareil à partir d'un texte ou d'un lien, envoyés au tag.
- RGB LED effects with live preview, and an LED animation while an image is sent.
  Effets LED RVB avec aperçu en direct, et une animation LED pendant l'envoi d'une image.
- Battery and charging badge in the header.
  Pastille de batterie et de charge dans l'en-tête.
- Interface in six languages (English, French, Spanish, Italian, Portuguese, German) with a pixel
  font.
  Interface en six langues (anglais, français, espagnol, italien, portugais, allemand) avec une
  police pixel.
- Settings file `/tagtinkerconfig.conf` on the SD card, created and kept up to date automatically.
  Fichier de réglages `/tagtinkerconfig.conf` sur la carte SD, créé et tenu à jour automatiquement.
- A hidden Dev Mode with developer tools (PNG mockup preview, font test).
  Un Mode Dev caché avec des outils de développement (aperçu de maquettes PNG, test des polices).

> **Use / Usage**: only on your own tags. Do not modify store tags and do not interfere with a third
> party's infrastructure. On many tags, removing the battery erases the programming: the tag
> becomes unusable.
>
> Uniquement sur vos propres tags. Ne modifiez pas les tags d'un magasin et n'interférez pas avec
> l'infrastructure d'un tiers. Sur beaucoup de tags, retirer la pile efface la programmation : le
> tag devient inutilisable.

The CC1101 (sub-GHz radio) is **not** used: TagTinker works in infrared, through the board's IR LED
(GPIO 2).

Le CC1101 (radio sub-GHz) n'est **pas** utilisé : TagTinker fonctionne en infrarouge, avec la LED IR
de la carte (GPIO 2).

## Get the .bin (nothing to install)

1. Create a GitHub repository (free) and push **the whole content** of this folder, including the
   hidden `.github` folder.
2. **Actions** tab → *Build firmware* workflow → wait for it to finish (3 to 6 min the first time).
3. Open the run → **Artifacts** → `tagtinker-tembed` → two files:
   - `TagTinker-T-Embed-V<version>.bin`: **the one to copy to the SD card** for your Launcher.
   - `TagTinker-T-Embed-V<version>-Full.bin`: complete image to flash at address `0x0`
     (esptool / web tool), only if you want to replace the firmware.

Local alternative: install PlatformIO then `pio run -e t-embed-cc1101`; the binary is
`.pio/build/t-embed-cc1101/TagTinker-T-Embed-V<version>.bin`. See "Development" below.

## Usage

1. Prepare an image with TagTinker's web tool: <https://i12bp8.github.io/TagTinker/>
   (choose your tag's profile, download the BMP).
2. Copy the BMP to `/tagtinker/dropped/` on the SD card (FAT32, SanDisk ≤ 32 GB recommended by
   LilyGo; the folder is created on first access).
3. On the T-Embed:
   - **Tag management**: store up to 5 profiles, choose the active profile, add a barcode
     (1 letter + 16 digits), rename or delete a profile. Profiles are kept in NVS memory.
   - **Send a BMP image** → choose the file → choose the Tag (skipped if you have only one) → page (0-7) → click to send.
   - **Create content → QR code**: a list with *New QR code*, a demo code (it leads to this
     project) and up to 8 saved codes. Type a text or a link on the keyboard (up to 100
     characters; the case key at the bottom right switches between capitals and lower case),
     check the preview, then click for the actions: send, save, edit the text, delete. When you
     send, you choose the Tag and the page; the code is drawn black on white, as large as that
     Tag allows, with at least 2 pixels per module. A text too long for the Tag is refused.
   - **Settings → LED options**:
     - *Color*: 9 colors + "Custom" (Red/Green/Blue in steps of 5). **Live preview**: the LEDs
       change while you scroll the list; long press = cancel and restore.
     - *Brightness*: 0-100 % (0 % = LEDs off, also during a send).
     - *Effect options*: profile (static, animated rainbow, pulse, comet, scanner, breathing, with
       live preview) and speed 1-10.
     - *LED loading*: animation while an image is sent: LEDs off, **blink** while the tag wakes
       up, **bar** that fills LED by LED during the data, then **3 pulses** at the end. Color
       adjustable (green by default), can be turned off, with an *Animation preview* to see it
       without sending anything.
     Settings are kept in NVS memory. GPIO15 stays on because it also powers the CC1101 and the
     audio amplifier.
   - Place the IR LED **very close** to the tag's IR window. The button cancels the send.

Controls: **turn** = choose / change a value, **click** = confirm, **long press** = back.

## What is ported / not ported

| Ported | Not ported |
|---|---|
| 5 named profiles, tag detection (original table) | Segment tags (no image) |
| Mono and red/yellow accent color BMP upload (1-bit BMP or 2 planes) | SmartTag Color 2.6 (type 1626) |
| Auto / raw / RLE compression, frame repetition | Broadcast (acts on every tag in range) |
| Automatic image resize to the tag size | Text rendering, NFC scan, Wi-Fi plugins |

## Checks done (on PC) and limits

Done: the frames produced (ping, parameters, data, refresh, CRC) were compared byte by byte with
the original Flipper code over 6,048 combinations (mono / 2-plane images, several sizes, BMP
orientations, 3 compression modes, 6 models, 2 pages), with decoding of simulated RMT pulses. The
C++ code compiles without warnings against stubs of the Arduino/RMT/SD/TFT APIs.

**Tested on a real T-Embed by the maintainer**: PlatformIO build, display, wheel, SD card, LEDs,
battery badge and sending an image to a Tag. **Only one Tag model has been tested so far**: other
models follow the original TagTinker tables but are not verified.

**Testé sur un vrai T-Embed par le mainteneur** : build PlatformIO, écran, molette, carte SD, LED,
pastille de batterie et envoi d'une image à un tag. **Un seul modèle de tag a été testé à ce jour** :
les autres modèles suivent les tables de TagTinker d'origine mais ne sont pas vérifiés.

## If it does not work

- **Shifted screen / inverted colors**: in `platformio.ini`, remove `-DTFT_INVERSION_ON=1`
  or `-DCGRAM_OFFSET=1`. Orientation is set in *Settings*.
- **Encoder reversed**: *Settings → Advanced → Encoder direction*. If it skips several steps,
  change `LatchMode::TWO03` to `FOUR3` in `input.cpp`.
- **The tag does not react**:
  1. *Settings → Transmission settings → IR LED test (phone camera)*: film the LED with a phone, it must appear lit.
     (This test proves that the LED lights up, not that the modulation is faithful.)
  2. Some T-Embed CC1101 Plus boards have a faulty IR emission (see issue #64 of the LilyGo
     repository). Try LilyGo's `infrared_send_test` example.
  3. **Known weak point**: ESL tags expect a carrier of about **1.25 MHz**. The T-Embed's LED is
     designed for 38 kHz remote controls; its driver stage may be too slow or too weak at that
     frequency, and its range is short. Put the LED against the tag, or consider a fast external
     IR LED (free GPIO to change in `board_pins.h`).
- **"Image too large" error**: in raw mode, an 800x480 2-plane image exceeds the 65,535 bytes of
  the protocol's "size" field. Use auto or RLE compression. (The original code silently
  truncates this value; this port refuses instead of sending a corrupted frame.)

## Languages and font

Six languages: **English** (default), **French, Spanish, Italian, Portuguese, German**
(Settings → Language). The interface uses the **Spleen** pixel fonts (8x16 for the body, 6x12 for
footers): full Latin-1 accents (é è ê ë à â ç î ï ô ù û ü ñ ã õ ä ö ß ¿ ¡…). Characters outside
Latin-1 (`œ`, `’`, `€`, `…`) cannot be displayed: the texts avoid them, and a test rejects any
character missing from the font. The word **"Tag"** is used for the electronic labels in every
language.

To review or fix translations: open `docs/translations.csv` in a spreadsheet (one row per text,
one column per language, with the width limit), then report the fixes in `src/strings.def` (see
`docs/ARCHITECTURE.md`). `tools/export_translations.py` regenerates the CSV.

## PNG mockup preview (Dev Mode)

> **Dev Mode**: this tool and the font test only appear in **Settings → Advanced** once Dev Mode
> is on. Access is hidden (a special code typed in the barcode editor instead of creating a
> profile) and it can be turned off from the same Advanced menu.

To test interface mockups at the real size of the screen:

1. Create **320 × 170 pixel** PNGs (8 bits per channel or less, not interlaced; transparency is
   composited on a black background; colors are displayed in 65,536 colors).
2. Copy them to **`/tagtinker/mockups/`** on the SD card (folder created automatically).
3. **Settings → Advanced → PNG mockup preview**, choose an image.

In the viewer: **wheel** = next / previous image (alphabetical order), **click** = reload the file
(useful if you just replaced it), **long press** = quit. Nothing is added over the image: no text,
battery badge hidden. A smaller image is centred.

`docs/mockups/` contains a **template** (interface zones, 10 px grid) and two **examples** rendered
with the real fonts and colors. `python3 tools/make_mockup_samples.py` regenerates them.

**Settings → Advanced → Font test** shows every character of both fonts and sample texts in the
current language, to check the rendering on the device.

## Configuration file

`/tagtinkerconfig.conf`, **at the root of the SD card**, is managed automatically:

- **Created** at the first boot with the SD card (settings, language, profiles).
- **Read at every boot**: if you edited it (on a PC for example), your values are applied. Nothing
  to do in the menus.
- **Always up to date**: every change made in the menus is written back to the file.
- **Updated by new versions**: if a version adds settings, the file is rewritten with the new
  keys, **keeping your values**. A file written by a newer version is never overwritten by an
  older one (useful with the Launcher).
- Without an SD card nothing changes: settings stay in internal memory (NVS).

Readable text, one `key=value` line, `#` for a comment. Keys are **names** (`led_color=green`),
not numbers: the file stays valid from one version to the next. An unknown key or an invalid value
is ignored. The profile list is replaced only if the file holds at least one valid profile.
Complete example: [docs/tagtinkerconfig.example.conf](docs/tagtinkerconfig.example.conf).

Values: numbers 0-255 / 0-100 / 1-10 depending on the key; colors `red green blue cyan magenta
yellow white orange purple custom`; effects `static rainbow pulse comet scanner breathing`;
`keyboard=azerty|qwerty`; `compression=auto|raw|rle`; `language=en|fr|es|it|pt|de`.

## Hardware notes

The 8 built-in WS2812 LEDs are driven on GPIO14. Their shared power rail GPIO15 stays enabled to
protect the CC1101 and the audio amplifier; a brightness of 0 % turns the pixels off without
cutting this rail. FastLED uses RMT channel 0; the IR transmitter uses RMT channel 1. The IR
protocol timings and data are not modified.

The battery badge in the header reads the BQ27220 gauge and the BQ25896 charger over I2C
(read-only). If the chips do not answer, nothing is displayed.

## Versioning

The firmware follows a progressive versioning: `V1.0`, `V1.1`, `V1.2`, etc. A targeted fix or
change without a new feature increments the patch number, for example `V1.2.1`.

**The version is changed in a single place**: `custom_version` in `platformio.ini`. It is picked
up automatically by the code (main menu), the binary name and the GitHub workflow. History: see
[CHANGELOG.md](CHANGELOG.md).

## Development (VS Code + PlatformIO)

1. Install [VS Code](https://code.visualstudio.com/) then the **PlatformIO IDE** extension
   (suggested automatically when the folder is opened). Open this folder.
2. Build: the ✔ button of the PlatformIO bar, or `pio run -e t-embed-cc1101`.
   Upload: `pio run -e t-embed-cc1101 -t upload`.
3. **Before every commit**, run the PC checks (no hardware, a few seconds):

   ```
   tools/host_tests/run.sh        # tests: protocol, translations, profiles, BMP, keyboard, LEDs, battery
   tools/stubs/check_syntax.sh    # compile-only check of every firmware file
   ```

   They also run in the GitHub workflow, before the firmware build.
4. Code organisation and rules for adding a screen, a language or a setting: see
   [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md). Commits follow Conventional Commits.

## License and credits / Licence et crédits

GPL-3.0 (see `LICENSE` / voir `LICENSE`).

This project stands on the work of others / Ce projet repose sur le travail d'autres personnes :

- **[i12bp8](https://github.com/i12bp8/TagTinker)**: TagTinker for Flipper Zero, the original
  application, the protocol code (`src/tagtinker_proto.*`) and the web image preparer.
  TagTinker pour Flipper Zero : l'application d'origine, le code du protocole et le préparateur
  d'images web.
- **[furrtek](https://www.furrtek.org/?a=esl)**: research on the ESL infrared protocol.
  Recherches sur le protocole infrarouge des ESL.
- **[flyzen111-rgb](https://github.com/flyzen111-rgb/TAGTIKER-FOR-T-EMBED)**: the first port to the
  T-Embed CC1101, the repository this fork starts from.
  Le premier portage sur T-Embed CC1101, le dépôt dont ce fork est issu.
- **LilyGo**: pinout from the official T-Embed-CC1101 repository.
  Brochage tiré du dépôt officiel T-Embed-CC1101.
- **Spleen** (Frederic Cambus, BSD-2-Clause): pixel fonts. Polices pixel.
- **PNGdec** (Larry Bank, Apache-2.0): PNG decoder. Décodeur PNG.
- TFT_eSPI, FastLED, RotaryEncoder.

Details and license texts / Détails et textes de licence : `docs/THIRD_PARTY.md`.
