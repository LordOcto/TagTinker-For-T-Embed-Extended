#!/usr/bin/env bash
# Compile en C++11, comme la chaine Arduino-ESP32 2.0.x de PlatformIO.
# Verifie que tous les fichiers du firmware compilent (syntaxe + avertissements) avec des
# maquettes des bibliotheques Arduino. Ne produit aucun binaire et ne remplace pas
# `pio run` : il attrape les erreurs courantes sans avoir besoin de la chaine ESP32.
set -euo pipefail
cd "$(dirname "$0")/../.."
fail=0
# En vrai, SD.h / FS.h / Wire.h tirent <unistd.h>, <pthread.h>, <sys/stat.h>... dans CHAQUE fichier.
# On les pre-inclut pour detecter les collisions de noms (ex. une fonction nommee sync(), read(),
# write(), link()...) qu'une simple maquette de bibliotheque ne verrait pas.
SYSTEM_INCLUDES="-include unistd.h -include pthread.h -include sys/stat.h -include time.h -include math.h"
for f in src/*.cpp; do
  g++ -std=gnu++11 -fsyntax-only -Wall -Wextra -Wno-unused-parameter $SYSTEM_INCLUDES \
      -Itools/stubs -Ilib/PNGdec/src -Isrc -DTAGTINKER_VERSION='"check"' "$f" || fail=1
done
gcc -std=gnu11 -fsyntax-only -Wall -Wextra -Isrc src/tagtinker_proto.c || fail=1
# PNGdec embarque (lib/PNGdec) : ses fichiers C et C++ doivent aussi passer la verification.
for f in lib/PNGdec/src/*.c; do
  gcc -std=gnu11 -fsyntax-only -w $SYSTEM_INCLUDES -Ilib/PNGdec/src "$f" || fail=1
done
g++ -std=gnu++11 -fsyntax-only -w $SYSTEM_INCLUDES -Itools/stubs -Ilib/PNGdec/src lib/PNGdec/src/PNGdec.cpp || fail=1
[ "$fail" -eq 0 ] && echo "Syntaxe OK ($(ls src/*.cpp | wc -l) fichiers C++ + protocole C)"
exit $fail
