# Composants tiers

TagTinker for T-Embed est distribué sous **GPL-3.0** (voir `LICENSE`). Il inclut ou utilise :

| Composant | Rôle | Licence | Où |
|---|---|---|---|
| **TagTinker** (i12bp8) et les recherches de furrtek | protocole et application d'origine | GPL-3.0 | `src/tagtinker_proto.*`, structure générale |
| **Spleen** 2.3.0 (Frederic Cambus) | polices pixel 6x12 et 8x16 | BSD 2-Clause | `third_party/spleen/` (BDF + licence), `src/font_data.cpp` (généré) |
| **PNGdec** 1.1.7 (Larry Bank, BitBank Software) | décodage des maquettes PNG | Apache 2.0 | `lib/PNGdec/` (copie modifiée : voir `lib/PNGdec/VENDORED.md`) |
| TFT_eSPI 2.5.43 (Bodmer) | pilote d'écran | FreeBSD / MIT | dépendance PlatformIO |
| FastLED 3.10.10 | LED RGB | MIT | dépendance PlatformIO |
| RotaryEncoder 1.6.0 (Matthias Hertel) | molette | BSD 3-Clause | dépendance PlatformIO |

## Spleen — notice de copyright (BSD 2-Clause)

> Copyright (c) 2018-2026, Frederic Cambus — https://github.com/fcambus/spleen
>
> Redistribution and use in source and binary forms, with or without modification, are permitted
> provided that the following conditions are met: redistributions of source code must retain the
> above copyright notice, this list of conditions and the following disclaimer; redistributions in
> binary form must reproduce the above copyright notice, this list of conditions and the following
> disclaimer in the documentation and/or other materials provided with the distribution.

Texte complet : `third_party/spleen/LICENSE`. Cette page tient lieu de reproduction de la notice pour
les binaires distribués.

## PNGdec — Apache 2.0

Copyright 2020 BitBank Software, Inc. Texte complet : `lib/PNGdec/LICENSE`. Les modifications
apportées à la copie embarquée sont listées dans `lib/PNGdec/VENDORED.md`.
