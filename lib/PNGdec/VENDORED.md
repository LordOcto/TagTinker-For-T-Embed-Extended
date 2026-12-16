# PNGdec — vendored copy

- **Origin**: https://github.com/bitbank2/PNGdec, version **1.1.7** (tag `1.1.7`), Larry Bank / BitBank Software.
- **License**: Apache License 2.0 (see `LICENSE`), compatible with the project's GPL-3.0.
- **Use**: decoding of PNG mockups (`src/png_view.cpp`, Settings > Advanced > PNG mockup preview, visible in Dev Mode).

## Changes made (Apache-2.0 §4: modifications must be stated)

1. `src/s3_simd_rgb565.S` **removed**: assembly code optimised for the ESP32-S3 that depends on the
   ESP-DSP header of the framework (not guaranteed with Arduino-ESP32 2.0.14) and brings nothing here
   (lines of at most 320 pixels).
2. `src/png.inl`: the two `#ifdef ARDUINO_ESP32S3_DEV` (declaration and call of `s3_rgb565`) become
   `#if defined(ARDUINO_ESP32S3_DEV) && defined(PNGDEC_USE_S3_SIMD)`: the SIMD path is only active if
   `PNGDEC_USE_S3_SIMD` is defined AND the `.S` file is put back. The generic C code, which gives the
   same result, is used instead.

No other changes. To update: copy `src/` from the new version, delete the `.S` file, redo change 2,
run `tools/stubs/check_syntax.sh` again.
