# Roadmap — TagTinker for T-Embed

Base: port by [flyzen111](https://github.com/flyzen111-rgb/TAGTIKER-FOR-T-EMBED) of
[i12bp8/TagTinker](https://github.com/i12bp8/TagTinker) (Flipper Zero, **GPL-3.0**).
Hardware target: LilyGo T-Embed CC1101 (ESP32-S3, 16 MB flash, PSRAM). Current version: **1.6.1**.

Legend: ✅ done · 🔲 to do · ⚠️ risk or point to check · Size: **S** (a few hours), **M** (a few evenings), **L** (several weeks)

> Usage notice, also stated in the README: only on Tags that **you own**. This also applies to the
> Tarot and to sending QR codes.

---

## 1. Already implemented

- ✅ French / English translation (English by default)
- ✅ Tag profiles: add, rename, delete
- ✅ AZERTY / QWERTY keyboard with strict rows, special characters, vertical move with Back + wheel (GPIO6 key)
- ✅ Screen brightness setting with a safety floor (10 % real = 0 % user)
- ✅ LED menu: Color (9 + custom RGB in steps of 5), Brightness, Effect options (profile + speed), effects Comet / Scanner / Pulse / Breathing / Rainbow
- ✅ Menu reorganization
- ✅ Firmware version shown in the main menu
- ✅ "Create content" section pre-added (not functional)
- ✅ Strict barcode validation (1 letter + 16 digits), automatic migration of the LED settings
- ✅ V1.5: code restructured into modules, PC tests, battery badge, single version
- ✅ V1.5.1: live LED preview, LED animation while sending (adjustable color), yellow charging bolt, pinned libraries
- ✅ V1.5.2: LED animation fixed (RMT memory conflict with IR), centered bolt, automatic `/tagtinkerconfig.conf` file (created, read at startup, updated)

---

## 2. Overview and dependencies

| Feature | Size | Depends on | Risk |
|---|---|---|---|
| Technical cleanup (single version, i18n by identifiers, CI) | M | — | ✅ done (V1.5) |
| Battery display | S | — | ✅ done (V1.5), to validate |
| New languages | M to L | i18n by identifiers, **font choice** | medium (accents, Cyrillic) |
| QR code generator | M | in-memory pixel source | medium |
| USB mode (SD card) | M | — | medium |
| Protected webuser + BMP converter | L | Wi-Fi, file storage | medium to high |
| Secret Tarot | S to M | in-memory pixel source, prepared images | low |
| Android app / BLE | L | stable "send a barcode" command | high |
| Graphical interface | L, ongoing | font choice | low, but long |

Proposed order: 1.5 → 1.6 → 1.7 → 1.8 → 1.9 → 2.0. It can change, see the open questions at the end.

---

## 3. Versions

### V1.5 — Foundations ✅ (released, to validate on the device)
Goal: do not pile new features on fragile points.

- ✅ **Single version**: `custom_version` in `platformio.ini`, used by the code, the binary name and the workflow
- ✅ **Translation by identifiers** (`strings.def`, one line = all languages): prerequisite for the 6 languages
- ✅ **Robust BMP reading**: clear refusal of compressed, truncated, old-header and too-wide BMPs
  - 🔲 remaining: inverted palette (1 bit). Deliberately not done: the bit order depends on the web preparer, risk of breaking images that work
- 🔲 **Check the IR RMT channel** (possible overlap with FastLED): **not modified**, needs the device. Procedure: send an image with LEDs on, then off; if the result differs, try channel 2 with 2 blocks
- ✅ **CI**: PlatformIO pinned (6.1.19), PC tests + syntax check before the build
- ✅ **Local development**: VS Code + PlatformIO, `CHANGELOG.md`, `docs/ARCHITECTURE.md`, `.editorconfig`
- ✅ **`main.cpp` split** into 26 modules, reduced memory (1-bit-per-pixel planes, lists allocated on demand)
- ✅ **Battery / charging badge** in the header. ⚠️ To validate on the device: BQ27220 / BQ25896 register reads

### V1.5.1 / V1.5.2 — Test feedback ✅ (validated on the device)
- ✅ Yellow charging bolt centered on the battery; live LED preview (color, effect); LED send animation (blink, bar, 3 pulses)
- ✅ `/tagtinkerconfig.conf` at the SD root: created at first start, read at every start (edits are applied), updated by new versions
- ✅ No difference in startup time with or without an SD card
- 🔲 Final interface of the battery badge (V2.0): the bolt is temporary
- 🔲 Idea: briefly show "Config applied" at startup when the file was edited

### V1.6 — Languages and pixel font ✅ (released)
- ✅ Spleen 8x16 / 6x12 font (BSD-2), pixel font engine (`font` / `text`), all screens migrated
- ✅ Accented French + Spanish, Italian, Portuguese, German (176 texts × 6 languages, `docs/translations.csv`)
- ✅ 320×170 PNG preview + "Font test" page; template and examples in `docs/mockups/`
- ✅ Validated on the device: fonts, languages, no truncated text
- 🔲 **User feedback wanted**: proofreading of the Spanish, Italian, Portuguese and German translations (`docs/translations.csv`)
- ⚠️ Build: PNGdec is now **vendored** in `lib/PNGdec` (S3 SIMD disabled) to avoid any build risk
- 🔲 Postponed: Polish and Russian (the range-based engine allows adding them later with a font that contains them, e.g. Terminus)

### V1.6.1 — "Tag" wording, Dev Mode, English comments ✅ (released)
- ✅ "Tag" everywhere, in the 6 languages (PC test that rejects label / étiquette / etiqueta / etichetta / Etikett)
- ✅ Hidden Dev Mode: a special barcode entered in "Add" (Tag management) triggers an action instead of creating a profile; extensible table, codes stored as hashes (`secret_codes.*`, `tools/secret_code_hash.py`)
- ✅ PNG preview and Font test only visible in Dev Mode; "Turn Dev Mode off" entry in Advanced
- ✅ Comments in the code, the scripts and the workflow in English
- ✅ README in the 6 languages, changelog / `docs/` / roadmap in English
- ✅ Validated on the device: "Tag" wording, Dev Mode, comments

### V1.7 — Create content: QR code
- 🔲 **In-memory pixel source**: today sending reads a BMP from the SD card; it must be possible to send a generated buffer (prerequisite of QR and Tarot) — M
- 🔲 **QR generator** (lightweight library such as `QRCode`, MIT license): text or link, scaled to the resolution of the Tag of the chosen profile — M
- 🔲 Text entry: with the wheel keyboard for short texts. ⚠️ A long link is tedious to type; comfortable entry will come with the webuser (V1.8) or the phone (V2.0)
- 🔲 Check capacity: Tag size and QR version (a 152×152 px Tag limits the length of the link)

### V1.8 — USB mode and webuser
**USB mode (SD card)** — M
- 🔲 "USB mode" screen: the PC sees the SD card (mass storage through the native USB of the ESP32-S3)
- ⚠️ The SD card shares the SPI bus with the screen, and the firmware must not write to it while the PC has it mounted: unmount on the firmware side before enabling the mode, remount on exit. Check the USB options of `platformio.ini` (CDC, flashing over USB)

**Protected webuser** — L
- 🔲 The T-Embed creates a Wi-Fi access point (WPA2) **for the duration of a session**: password shown on the screen, automatic stop after inactivity
- 🔲 Web page embedded in flash, based on i12bp8's image preparer (it runs entirely in the browser): upload, dither, conversion, sending the BMP to the SD card
- ✅ License: the original project is GPL-3.0, reuse is possible while keeping the license and credits in the repository and in the page
- 🔲 Limit upload size, accept only BMPs in the right format, random password at every session
- ⚠️ Stop the Wi-Fi server during IR transmission so as not to disturb the timings
- ⚠️ A password over plain HTTP protects against a neighbor, not against someone listening on the local network. Acceptable here because the network is ephemeral and local; to document

### V1.9 — Secret Tarot
- 🔲 "Konami" sequence with the wheel in the main menu (e.g. 6 clicks left, 6 right, 6 left), with a state machine and reset on timeout or another action — S
- 🔲 Hidden "Tarot" menu: random draw (hardware generator `esp_random()`), **no immediate repeat** (draw from a deck that is exhausted then reshuffled) — S
- 🔲 Images pre-stored in flash (dedicated partition), prepared by a Python script from an image folder, one version per Tag type — M
- 🔲 Decision to make: 22 major arcana deck or free deck?
- 🔲 The hidden-barcode mechanism of V1.6.1 can unlock it

### V2.0 — Phone and interface
**App / BLE** — L
- 🔲 BLE service on the T-Embed (NimBLE library): receive a 17-character barcode, validate it with the same function as the firmware, select the profile
- 🔲 On the phone side, two ways to compare:
  - **A. Web page (PWA) hosted over HTTPS** (GitHub Pages) with Web Bluetooth and barcode reading through the camera: no APK to maintain, works in Chrome on Android. ⚠️ The camera requires HTTPS, so it is impossible from the page served by the T-Embed over Wi-Fi (HTTP)
  - **B. Native Android app**: more comfortable (scan, history), but a higher maintenance cost (signing, Android updates)
- ⚠️ Pairing / security: only accept commands from a paired phone

**Graphical interface** — ongoing
- 🔲 Pixel art interface inspired by the Flipper Zero, designed in Aseprite: nine-slice frames, animated sprites, integer scale
- 🔲 Display buffer (TFT_eSPI sprites, the board has PSRAM) to remove flicker from full redraws
- 🔲 Icons in the main menu, color theme, header with battery, list scroll bar
- 🔲 Avoid a large library (LVGL): memory cost and complexity out of proportion for this project

---

## 4. Known technical debt (to handle along the way)
- Add a non-regression test on the RLE compression to the protocol host tests
- Document the pin assignment used (GPIO6 = Back key) in `board_pins.h`
- Decide the font for the pixel art interface (Flipper-like style, Latin-1 accents)

## 5. Open questions
1. **Order**: should the pixel art interface come **before** the QR code, USB mode and Tarot? (Recommended: yes, everything else is displayed in it.)
2. **Tarot**: which image format (PNG/JPG, which size)? A deck of 22?
3. **Webuser**: entering the QR URL and sending images, or also a profile management tool?
4. **Phone**: start with the PWA (way A) to validate quickly, or go straight to the native app?
5. **LED switch** removed in V1.4.2 (0 % = off): do you want it back? (the send animation now has its own switch)
6. **Hidden barcodes**: what does the next one unlock?
