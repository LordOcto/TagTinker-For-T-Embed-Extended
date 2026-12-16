#!/usr/bin/env bash
# Compile et execute les tests hote (g++/gcc + sanitizers). Aucun materiel requis.
set -euo pipefail
cd "$(dirname "$0")/../.."

# La table de glyphes doit correspondre aux polices BDF sources.
python3 tools/gen_font.py --check
OUT="${TMPDIR:-/tmp}/tagtinker_host_tests"
mkdir -p "$OUT"
FLAGS="-fsanitize=address,undefined -fno-sanitize-recover=undefined -g -O1"
gcc -std=gnu11 -Wall -Wextra $FLAGS -Isrc -c src/tagtinker_proto.c -o "$OUT/proto.o"
g++ -std=gnu++17 -Wall -Wextra $FLAGS -Isrc \
    tools/host_tests/test_main.cpp "$OUT/proto.o" \
    src/i18n.cpp src/settings_model.cpp src/profile_list.cpp src/bmp_format.cpp \
    src/keyboard_layout.cpp src/battery_calc.cpp src/config_file.cpp \
    src/font.cpp src/font_data.cpp src/png_header.cpp src/file_names.cpp src/secret_codes.cpp \
    -o "$OUT/host_tests"
"$OUT/host_tests"
