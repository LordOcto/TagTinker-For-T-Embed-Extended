# Third-party components

TagTinker for T-Embed is distributed under **GPL-3.0** (see `LICENSE`). It includes or uses:

| Component | Role | License | Where |
|---|---|---|---|
| **TagTinker** (i12bp8) and furrtek's research | original protocol and application | GPL-3.0 | `src/tagtinker_proto.*`, overall structure |
| **Spleen** 2.3.0 (Frederic Cambus) | 6x12 and 8x16 pixel fonts | BSD 2-Clause | `third_party/spleen/` (BDF + license), `src/font_data.cpp` (generated) |
| **PNGdec** 1.1.7 (Larry Bank, BitBank Software) | PNG mockup decoding | Apache 2.0 | `lib/PNGdec/` (modified copy: see `lib/PNGdec/VENDORED.md`) |
| **qrcodegen** (Project Nayuki) | QR code generation | MIT | `lib/qrcodegen/` (unmodified copy: see `lib/qrcodegen/VENDORED.md`) |
| TFT_eSPI 2.5.43 (Bodmer) | display driver | FreeBSD / MIT | PlatformIO dependency |
| FastLED 3.10.10 | RGB LEDs | MIT | PlatformIO dependency |
| RotaryEncoder 1.6.0 (Matthias Hertel) | rotary wheel | BSD 3-Clause | PlatformIO dependency |

## Spleen — copyright notice (BSD 2-Clause)

> Copyright (c) 2018-2026, Frederic Cambus — https://github.com/fcambus/spleen
>
> Redistribution and use in source and binary forms, with or without modification, are permitted
> provided that the following conditions are met: redistributions of source code must retain the
> above copyright notice, this list of conditions and the following disclaimer; redistributions in
> binary form must reproduce the above copyright notice, this list of conditions and the following
> disclaimer in the documentation and/or other materials provided with the distribution.

Full text: `third_party/spleen/LICENSE`. This page serves as the reproduction of the notice for the
distributed binaries.

## PNGdec — Apache 2.0

Copyright 2020 BitBank Software, Inc. Full text: `lib/PNGdec/LICENSE`. The changes made to the
embedded copy are listed in `lib/PNGdec/VENDORED.md`.

## qrcodegen — MIT

Copyright (c) Project Nayuki, https://www.nayuki.io/page/qr-code-generator-library. The MIT notice
is reproduced in `lib/qrcodegen/LICENSE`. The files are copied without any change.
