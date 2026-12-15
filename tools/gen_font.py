#!/usr/bin/env python3
"""Genere src/font_data.cpp (tables de glyphes 1 bit) a partir des polices BDF Spleen.

Usage :
    python3 tools/gen_font.py           # (re)genere src/font_data.cpp
    python3 tools/gen_font.py --check   # echoue si src/font_data.cpp n'est pas a jour (CI)

Pour changer de police ou de taille : modifier FONTS ci-dessous, relancer, committer le resultat.
Le jeu de caracteres est le Latin-1 imprimable (ISO 8859-1) : 32-126 et 160-255 ; pour en ajouter
(polonais, cyrillique...), etendre RANGES ici ET dans src/font.cpp (glyphIndex) ; les tests PC
verifient que tout texte de l'interface existe dans la police.
"""
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / "src" / "font_data.cpp"

# (nom du symbole, fichier BDF, largeur, hauteur)
FONTS = [
    ("kFont6x12", ROOT / "third_party/spleen/spleen-6x12.bdf", 6, 12),
    ("kFont8x16", ROOT / "third_party/spleen/spleen-8x16.bdf", 8, 16),
]
RANGES = [(32, 126), (160, 255)]  # Latin-1 imprimable


def codepoints():
    for lo, hi in RANGES:
        yield from range(lo, hi + 1)


def parse_bdf(path, width, height):
    text = path.read_text(encoding="latin-1")
    bbox = re.search(r"FONTBOUNDINGBOX\s+(-?\d+)\s+(-?\d+)\s+(-?\d+)\s+(-?\d+)", text)
    if tuple(map(int, bbox.groups()[:2])) != (width, height):
        raise SystemExit(f"{path.name}: boite {bbox.groups()[:2]} != {width}x{height}")
    glyphs = {}
    for block in text.split("STARTCHAR")[1:]:
        cp = int(re.search(r"ENCODING\s+(-?\d+)", block).group(1))
        bw, bh, bx, by = map(int, re.search(r"BBX\s+(-?\d+)\s+(-?\d+)\s+(-?\d+)\s+(-?\d+)", block).groups())
        if (bw, bh, bx) != (width, height, 0):
            raise SystemExit(f"{path.name}: glyphe U+{cp:04X} n'occupe pas toute la cellule ({bw}x{bh}+{bx})")
        rows = block.split("BITMAP")[1].split("ENDCHAR")[0].split()
        if len(rows) != height:
            raise SystemExit(f"{path.name}: glyphe U+{cp:04X} a {len(rows)} lignes (attendu {height})")
        values = []
        for r in rows:
            v = int(r, 16)
            if len(r) > 2:
                raise SystemExit(f"{path.name}: glyphe U+{cp:04X} plus large que 8 pixels")
            if v & ((1 << (8 - width)) - 1):
                raise SystemExit(f"{path.name}: glyphe U+{cp:04X} deborde de la cellule")
            values.append(v)
        glyphs[cp] = values
    return glyphs


def render():
    out = []
    out.append("// GENERE par tools/gen_font.py -- NE PAS MODIFIER A LA MAIN.")
    out.append("// Source : polices Spleen (third_party/spleen/*.bdf).")
    out.append("// Spleen, Copyright (c) 2018-2026 Frederic Cambus, licence BSD 2-Clause (third_party/spleen/LICENSE).")
    out.append("#include \"font.h\"\n")
    count = sum(hi - lo + 1 for lo, hi in RANGES)
    for sym, path, w, h in FONTS:
        glyphs = parse_bdf(path, w, h)
        out.append(f"static const uint8_t kGlyphs{w}x{h}[{count} * {h}] = {{")
        for cp in codepoints():
            if cp not in glyphs:
                raise SystemExit(f"{path.name}: glyphe U+{cp:04X} absent")
            label = chr(cp) if cp > 32 and cp != 127 and not (127 <= cp < 160) and cp != 173 else ""
            out.append(f"    /* U+{cp:04X} {label} */ " + ", ".join(f"0x{v:02X}" for v in glyphs[cp]) + ",")
        out.append("};")
        out.append(f"const PixelFont {sym} = {{{w}, {h}, kGlyphs{w}x{h}}};\n")
    return "\n".join(out)


def main():
    content = render()
    if "--check" in sys.argv:
        if not OUT.exists() or OUT.read_text(encoding="utf-8") != content:
            print("src/font_data.cpp n'est pas a jour : lancer python3 tools/gen_font.py")
            return 1
        print("src/font_data.cpp a jour")
        return 0
    OUT.write_text(content, encoding="utf-8")
    print(f"ecrit {OUT.relative_to(ROOT)} ({len(content)} octets)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
