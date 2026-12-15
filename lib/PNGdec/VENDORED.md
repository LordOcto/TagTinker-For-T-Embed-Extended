# PNGdec — copie embarquée

- **Origine** : https://github.com/bitbank2/PNGdec, version **1.1.7** (tag `1.1.7`), Larry Bank / BitBank Software.
- **Licence** : Apache License 2.0 (voir `LICENSE`), compatible avec la GPL-3.0 du projet.
- **Usage** : décodage des maquettes PNG (`src/png_view.cpp`, menu Réglages > Avancé > Aperçu PNG).

## Modifications apportées (Apache-2.0 §4 : modifications signalées)

1. `src/s3_simd_rgb565.S` **supprimé** : code assembleur optimisé pour l'ESP32-S3 qui dépend de
   l'en-tête ESP-DSP du framework (non garanti avec Arduino-ESP32 2.0.14) et n'apporte rien ici
   (lignes de 320 pixels au plus).
2. `src/png.inl` : les deux `#ifdef ARDUINO_ESP32S3_DEV` (déclaration et appel de `s3_rgb565`)
   deviennent `#if defined(ARDUINO_ESP32S3_DEV) && defined(PNGDEC_USE_S3_SIMD)` : le chemin SIMD
   n'est actif que si on définit `PNGDEC_USE_S3_SIMD` ET qu'on remet le fichier `.S`. Le code C
   générique, identique, est utilisé à la place.

Aucune autre modification. Pour mettre à jour : recopier `src/` de la nouvelle version, supprimer le
`.S`, refaire la modification 2, relancer `tools/stubs/check_syntax.sh`.
