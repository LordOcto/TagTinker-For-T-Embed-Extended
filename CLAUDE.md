# TagTinker for T-Embed - instructions for Claude Code

Firmware for the LilyGo T-Embed CC1101 (ESP32-S3, Arduino-ESP32 2.0.x, PlatformIO). Port of
i12bp8/TagTinker (GPL-3.0) that sends BMP images to electronic shelf tags over infrared.
Architecture: see `docs/ARCHITECTURE.md`. History and decisions: `CHANGELOG.md`, `ROADMAP.md`.

## Rules of the project
- **Code comments are written in English.** UI texts live only in `src/strings.def` (6 languages).
- **Say "Tag"** for the electronic labels, in every language (a PC test rejects label / etiqueta /
  etichetta / Etikett / étiquette in the UI).
- **Version**: single source = `custom_version` in `platformio.ini`. Releases are numbered V1.x.0;
  a targeted fix is V1.x.y. Update `CHANGELOG.md` and tag `vX.Y.Z`.
- **Commits**: Conventional Commits in English (`feat:`, `fix:`, `refactor:`, `docs:`, `chore:`,
  `test:`, `build:`), one logical change per commit.
- Keep pure logic (no Arduino dependency) separate from hardware code so it stays testable on PC.
- Never write a hidden barcode in clear in the repository. Add it with
  `python3 tools/secret_code_hash.py <CODE> <ActionName>` (stored as a hash in `src/secret_codes.cpp`).
- `src/font_data.cpp` is generated: edit `tools/gen_font.py` or the BDF fonts, then run it.
  `lib/PNGdec` is vendored: see `lib/PNGdec/VENDORED.md` before changing it.
- Settings stored in NVS and the language indices must stay backward compatible.

## Checks to run before every commit
- `bash tools/host_tests/run.sh` - host tests (gcc + sanitizers), no hardware needed
- `bash tools/stubs/check_syntax.sh` - compile-only check against Arduino stubs
- `python3 tools/gen_font.py --check`
- Real build: PlatformIO `pio run` (the stub check does not replace it). Hardware behaviour
  (display, LEDs, IR, battery) can only be validated on the device: say so instead of claiming it works.
