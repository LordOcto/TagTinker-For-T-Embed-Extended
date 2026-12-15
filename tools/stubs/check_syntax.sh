#!/usr/bin/env bash
# Compile en C++11, comme la chaine Arduino-ESP32 2.0.x de PlatformIO.
# Verifie que tous les fichiers du firmware compilent (syntaxe + avertissements) avec des
# maquettes des bibliotheques Arduino. Ne produit aucun binaire et ne remplace pas
# `pio run` : il attrape les erreurs courantes sans avoir besoin de la chaine ESP32.
set -euo pipefail
cd "$(dirname "$0")/../.."
fail=0
for f in src/*.cpp; do
  g++ -std=gnu++11 -fsyntax-only -Wall -Wextra -Wno-unused-parameter \
      -Itools/stubs -Isrc -DTAGTINKER_VERSION='"check"' "$f" || fail=1
done
gcc -std=gnu11 -fsyntax-only -Wall -Wextra -Isrc src/tagtinker_proto.c || fail=1
[ "$fail" -eq 0 ] && echo "Syntaxe OK ($(ls src/*.cpp | wc -l) fichiers C++ + protocole C)"
exit $fail
