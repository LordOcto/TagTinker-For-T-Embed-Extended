#!/usr/bin/env bash
# Compiles in C++11, like PlatformIO's Arduino-ESP32 2.0.x toolchain.
# Checks that every firmware file compiles (syntax + warnings) against stubs of the
# Arduino libraries. Produces no binary and does not replace `pio run`: it catches common
# errors without needing the ESP32 toolchain.
set -euo pipefail
cd "$(dirname "$0")/../.."
fail=0
# In reality SD.h / FS.h / Wire.h pull <unistd.h>, <pthread.h>, <sys/stat.h>... into EVERY file.
# We pre-include them to catch name collisions (e.g. a function named sync(), read(),
# write(), link()...) that a plain library stub would not see.
SYSTEM_INCLUDES="-include unistd.h -include pthread.h -include sys/stat.h -include time.h -include math.h"
for f in src/*.cpp; do
  g++ -std=gnu++11 -fsyntax-only -Wall -Wextra -Wno-unused-parameter $SYSTEM_INCLUDES \
      -Itools/stubs -Ilib/PNGdec/src -Ilib/qrcodegen/src -Isrc -DTAGTINKER_VERSION='"check"' "$f" || fail=1
done
gcc -std=gnu11 -fsyntax-only -Wall -Wextra -Isrc src/tagtinker_proto.c || fail=1
# Embedded PNGdec (lib/PNGdec): its C and C++ files must pass the check as well.
for f in lib/PNGdec/src/*.c; do
  gcc -std=gnu11 -fsyntax-only -w $SYSTEM_INCLUDES -Ilib/PNGdec/src "$f" || fail=1
done
g++ -std=gnu++11 -fsyntax-only -w $SYSTEM_INCLUDES -Itools/stubs -Ilib/PNGdec/src lib/PNGdec/src/PNGdec.cpp || fail=1
# Embedded qrcodegen (lib/qrcodegen), unmodified upstream C file.
gcc -std=gnu11 -fsyntax-only -Wall -Wextra $SYSTEM_INCLUDES -Ilib/qrcodegen/src lib/qrcodegen/src/qrcodegen.c || fail=1
[ "$fail" -eq 0 ] && echo "Syntaxe OK ($(ls src/*.cpp | wc -l) fichiers C++ + protocole C)"
exit $fail
