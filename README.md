# TagTinker for LilyGo T-Embed CC1101

**English** | [Français](docs/README.fr.md) | [Español](docs/README.es.md) | [Italiano](docs/README.it.md) | [Português](docs/README.pt.md) | [Deutsch](docs/README.de.md)

Port of [TagTinker](https://github.com/i12bp8/TagTinker) (Flipper Zero, GPL-3.0) to the
**LilyGo T-Embed CC1101** (ESP32-S3). It sends BMP images to infrared electronic shelf tags (ESL)
**that you own**. Protocol: research by [furrtek](https://www.furrtek.org/?a=esl).

> **Use**: only on your own tags. Do not modify store tags and do not interfere with a third
> party's infrastructure. On many tags, removing the battery erases the programming: the tag
> becomes unusable.

The CC1101 (sub-GHz radio) is **not** used: TagTinker works in infrared, through the board's IR LED
(GPIO 2).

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
   - **Send a BMP image** → choose the file → page (0-7) → click to send.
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

**Not verified on real hardware**: a full PlatformIO build, display, encoder, SD, and above all
real IR emission.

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

## License and credits

GPL-3.0 (see `LICENSE`). Protocol code (`src/tagtinker_proto.*`) taken from TagTinker (i12bp8).
Protocol research: furrtek. Pinout: official LilyGo T-Embed-CC1101 repository. Fonts: Spleen
(BSD-2-Clause), PNG decoder: PNGdec (Apache-2.0). Details in `docs/THIRD_PARTY.md`.
