# Changelog

## V1.7.1 — Saved QR codes, choose the Tag when sending

**Fixed**
- **QR code colours**: on the Tag the code came out white on a black background (it still scanned).
  The plane polarity was wrong: on a real Tag bit 1 is paper. `qrDraw()` now fills the whole plane
  with paper, margins included, and draws the modules in ink. Found on a real Tag by the maintainer.

**New**
- **Choose the Tag when sending**, for a BMP image and for a QR code: a list of the saved Tags (name
  and display size) with the current one highlighted. The choice becomes the current Tag. With a
  single Tag the step is skipped. No need to select the Tag in *Tag management* beforehand.
- **Saved QR codes**: *Create content → QR code* opens a list: new code, demo, and up to 8 saved
  codes (NVS, text only). Click on the preview opens the actions: send, save, edit the text, delete.
  Saving an edited saved code replaces it; the same text is never stored twice.
- **Demo QR code**: a built-in entry that points to the project page on GitHub.
- A QR code is encoded for the Tag chosen at send time: a code too long for a small Tag is refused
  for that Tag only. The preview uses the current Tag (128 px if there is none).

**Technical**
- `sendPickTag()` is shared by both send flows. `qr_list.*` (pure logic, PC-tested) and `qr_store.*`
  (NVS access) are new.
- `.vscode/extensions.json` is committed as the PlatformIO extension writes it, which ends the
  pending change it left in Git after every session.
- `tools/qr_check.py` tries two detectors and two borders: OpenCV's classic detector alone missed a
  clean code (the demo at 400x300). All 20 codes decode.
- PC tests: 76,800+ checks.

**To validate on the device**: the colours of a QR code on the Tag (black on white), the Tag list at
send time, saving, editing and deleting codes, the demo code scanned with a phone, and a QR code that
is too long for a small Tag.

**Limits**: saved QR codes live in NVS only and are not in `tagtinkerconfig.conf` (a later version
can add them). A QR code sent to a colour Tag uses the primary plane only; the second plane stays
transparent.

## V1.7.0 — QR codes (Create content)

**New**
- **Create content → QR code**: type a text or a link (up to 100 characters), check the preview on
  the screen, then pick the page and send it like any image (confirmation, LED animation, cancel
  button). The code is drawn centered, at the largest whole-pixel scale that fits the Tag (at least
  2 pixels per module), with the standard 4-module quiet zone. Medium or Low error correction,
  whichever gives the larger scale. A text too long for the Tag is refused with a message.
- **Case key** on the keyboard (bottom right, shows `ABC` / `abc`): lower case is needed for links.
  The editor shows a counter for long texts and scrolls to keep the end visible. The profile name
  editor uses the same code and is otherwise unchanged. The `$` key was replaced by the case key.
- README introduction and credits rewritten, every paragraph in English then French.

**Technical**
- **Images from memory**: `txPrepareBuffer()` encodes a generated image like a BMP, so that other
  features (the Tarot) can send images that are not on the SD card. The BMP path and the new one
  share the same encoding function (`encodePlanes`).
- The send steps (check the Tag, page, confirmation, transmission with LED animation, result) are
  functions shared by *Send a BMP image* and *Create content*.
- **qrcodegen** (Project Nayuki, MIT) vendored unmodified in `lib/qrcodegen`
  (`lib/qrcodegen/VENDORED.md`). `qr_code.*` is pure logic tested on PC.
- PC tests: 75,000+ checks, including the QR structure (finder patterns, margins, centering, no
  overflow for 7 Tag sizes × 100 text lengths), the case key and the text window.
- `tools/qr_check.py` (not in CI, needs OpenCV): decodes the generated codes with an independent
  reader for 4 Tag sizes and 5 texts, including a 100-character text. All decode.
- Stack: encoding a QR code takes about 3 KB of stack at its peak, including the code object (the loop task has 8 KB).

**To validate on the device**: the keyboard case key, the preview, sending a QR to a real Tag and,
above all, **reading it with a phone camera**. The minimum of 2 pixels per module is an estimate.

## V1.6.1 — "Tag" wording, Dev Mode, English comments

**Wording**: the term "Tag" replaces label / étiquette / etiqueta / etichetta / Etikett in all six
languages (menus, messages, warning, About). A PC test now rejects those words in the interface.
Default name of a new profile: `TAG n` (instead of `LABEL n`). `screens_labels.cpp` becomes
`screens_tags.cpp`.

**Dev Mode (hidden access)**
- Entering a special barcode in the "Add" editor (Tag management) does not add a profile: it
  triggers an action. The first code toggles Dev Mode; a "Dev Mode" message is shown.
- Codes are stored as hashes (`src/secret_codes.cpp`), not in clear, and the table is extensible:
  `python3 tools/secret_code_hash.py <CODE> <Action>` prints the row to add. A future hidden menu
  only needs a `SecretAction` value, a row in the table and a `case`.
- With Dev Mode on (remembered in NVS, independent of the config file), **PNG mockup preview** and
  **Font test** appear in Settings → Advanced, together with an entry to turn the mode off.
  Otherwise they are hidden.

**Code and documentation**
- All comments in the code, the scripts, the workflow and `platformio.ini` are in English.
- README available in the six languages of the interface (`README.md` and `docs/README.*.md`).
- Changelog and `docs/` in English; the road map is in English (`ROADMAP.md`).
- `CLAUDE.md`: project rules for Claude Code in VS Code.

## V1.6.0 — Languages and pixel font

**Languages**: Spanish, Italian, Portuguese and German join English and French; French gets its
accents back. Single table `src/strings.def` (176 texts × 6 languages), exported to
`docs/translations.csv` for proofreading. Indices of the languages already stored are unchanged
(EN = 0, FR = 1). Config file codes: `en fr es it pt de`.

**Spleen pixel font** (BSD-2) replaces the built-in TFT_eSPI fonts (ASCII only):
- 8x16 (body, 40 columns) and 6x12 (footers, 52 columns), full Latin-1.
- Dedicated engine: `font.*` (pure, tested), `text.*` (drawing, integer scale, alignment,
  truncation), tables generated by `tools/gen_font.py` (5.3 KB of flash). Prepares the pixel art
  interface.
- All screens migrated; barcode digits in 16×32, page number in 32×64 (integer scale of the same
  font).
- The "n/N" counter of lists is only shown when it does not overlap the title.

**Tools (Settings → Advanced)**
- **PNG mockup preview**: shows 320×170 PNG files from `/tagtinker/mockups/` full screen to test
  mockups at real size. Wheel = next / previous image, click = reload, long press = quit. Precise
  error messages (interlaced, 16-bit, too large, invalid, memory). PNGdec decoder embedded
  (`lib/PNGdec`, Apache-2.0, S3 SIMD path disabled).
- **Font test**: every glyph of both fonts + sample texts in the current language.
- File lists (BMP and PNG) sorted alphabetically.

**Technical**
- PC tests (66,700 checks): every character of every text exists in the font; screen widths
  (footers 52, titles 31, other texts 38 characters); same `%u`/`%s` in all languages; UTF-8
  (including invalid sequences and 3,000 random strings); empty glyph detection (real case: Spleen
  5x8 has accented codes without drawings); PNG header; file sorting; the glyph table must match the
  source BDFs (`gen_font.py --check`).
- `docs/THIRD_PARTY.md`: licenses of the third-party components.

## V1.5.2

Test feedback from 1.5.1 integrated.

**Fixes**
- **LED animation during sending**: the blink lit only a few LEDs in random colors and the bar left
  one LED white. Cause: FastLED 3.10 starts the display in the background, and the IR transmitter
  (RMT channel 1, 4 memory blocks) writes into blocks that overlap those of FastLED (channel 0,
  2 blocks): an IR burst started during the LED transfer corrupted the pixels. The animation now
  waits for the end of the transfer (bounded to 20 ms) before handing control back to the
  transmission. The IR transmitter is not modified.
- **Charging bolt**: centered on the battery again (enlarged 20×12 battery, yellow bolt outlined in
  black inside), percentage aligned.

**Configuration file** (redesigned, no more manual import)
- The *Config file (SD)* menu is removed.
- File at the **root** of the SD card: `/tagtinkerconfig.conf`.
- Created at first start, **read again at every start** (a change is detected by CRC-32: edited
  values are applied), and rewritten at every change made in the menus.
- A new version that adds settings: the file is rewritten with the new keys, the user's values
  kept. A file from a newer version is never overwritten.
- Without an SD card or with an unrecognized file: no effect, no file touched.

**Technical**
- The syntax check (`tools/stubs/check_syntax.sh`) now pre-includes the system headers
  (`unistd.h`, `pthread.h`...) that the real SD library loads: it detects name collisions with the
  system (a function named `sync()` made the real build fail).
- The sync decision was extracted into a pure function (`configPlanSync`) and tested on PC for
  7 scenarios (unchanged, edited, first start, new version, old file edited, newer file, unknown
  file); CRC-32 checked on the reference vector.

## V1.5.1

Test feedback from 1.5.0 integrated.

**New**
- **Live LED preview**: color and effect change while browsing the list (Color, Effect profile and
  Animation color menus). Long press: cancels and restores.
- **LED animation while sending** (LED options > *LED loading*): LEDs off → blink at Tag wake-up →
  bar that lights up LED after LED during the data → 3 pulses at the end. Adjustable color (green
  by default, with a "Custom" option), can be disabled, *Preview animation* to try it without
  sending. Respects the LED brightness (0 % = no LED lit). LED refreshes only happen between two IR
  bursts (never during one) and only when the display changes.
- **Configuration file** (replaced in 1.5.2: see above): export / import of the settings, the
  language and the profiles (Settings > *Config file (SD)*). Text format with named keys, tolerant
  (unknown keys and invalid values ignored and counted), import with confirmation, nothing is
  changed if the file is not recognized.
- **Yellow** charging bolt, placed to the left of the battery icon (the level bar stays green, then
  yellow and red depending on the level).

**Technical**
- Libraries **pinned** to the versions validated on the device: TFT_eSPI 2.5.43, RotaryEncoder
  1.6.0, FastLED 3.10.10.
- TFT_eSPI `TOUCH_CS` warning hidden (`DISABLE_ALL_LIBRARY_WARNINGS`).
- `runList` accepts a selection callback (live preview).
- PC tests: 10,600+ checks, including the config file (full round trip, invalid values, profiles,
  2,000 random files under ASan/UBSan), the bar, the blink and the 3 pulses.

## V1.5.0 — Foundations

Restructuring release: existing behavior is kept, the code is reorganized to host the next features
(see `ROADMAP.md`).

**New**
- Battery badge in the header (level and charging indicator), read-only I2C (BQ27220 gauge,
  BQ25896 charger). Nothing is shown if the chips do not answer.
- Stricter BMP reading: clear refusal of compressed (RLE) BMPs, truncated files and old headers;
  dedicated message for images that are too wide (1024 px max).

**Architecture**
- `main.cpp` (1,550 lines) split into modules: `settings`, `profiles`, `display`, `input`, `ui`,
  `keyboard`, `leds`, `battery`, `sdcard`, `bmp_*`, `tx_engine`, `screens_*`, `i18n`, `services`.
- Translations by identifiers (`strings.def`, one line = all the texts of a string) instead of
  matching on the French text. Adding a language = adding a column.
- Single version: `custom_version` in `platformio.ini`.

**Memory**
- 1-bit-per-pixel planes instead of 1 byte (÷ 8): 296×128 goes from 2 × 37.9 KB to 2 × 4.7 KB while
  preparing an image. The second "transparent" plane of a color Tag is no longer allocated at all.
- BMP file list (3 KB) allocated only during the send screen, and freed before the image is prepared.
- IR transmit buffer reduced from 4,084 to 1,540 bytes.
- No more `String` objects (heap) when loading profiles.

**Quality**
- PC tests (7,600+ checks): the new compact encoding is compared byte for byte with the old one;
  translations (completeness, formats, footer width), profiles, BMP, keyboard, LED effects, battery.
- Dry compile of every file with Arduino mocks (`tools/stubs`).
- Workflow: tests before the build, PlatformIO version pinned (6.1.19), binary names derived from
  `custom_version`.
- "n/N" list counter redrawn on the header background (it had a black background).

**Fixes**
- An IR test started after a previous cancellation no longer stops immediately.

## V1.4.2
- Name entry keyboard: strict AZERTY or QWERTY rows, digits above, two rows of special characters,
  white keys. Wheel alone = next key; side **Back key (GPIO6) held + wheel = change row** (as in
  Bruce).
- LED menu reorganized: Color (9 colors + Custom) / Brightness / Effect options (Profile, Speed) /
  Back. Red/Green/Blue adjustment in steps of 5, only inside the "Custom" color.
- "Fixed rainbow" removed. "Chase" replaced by "Scanner" (back and forth with a trail). "Comet"
  unchanged.
- LED settings migrated automatically (NVS key `ledcol2`).
- Strict barcode validation (1 capital letter + 16 digits).
- Missing English translations added.

## V1.4.1
- Custom RGB color, animated effects (rainbow, pulse, comet, chase, breathing), effect speed 1-10,
  screen brightness step of 5 %, AZERTY/QWERTY keyboard selector (Settings > Advanced).
