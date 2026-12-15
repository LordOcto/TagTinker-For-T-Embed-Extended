#!/usr/bin/env python3
"""Genere docs/mockups/*.png : gabarit et exemple a 320x170 (resolution de l'ecran du T-Embed).

Les rendus utilisent les memes polices (Spleen 8x16 / 6x12) et les memes couleurs que le firmware.
Copier les PNG dans /tagtinker/mockups/ sur la carte SD, puis : Reglages > Avance > Apercu PNG.
Prerequis : pip install pillow
"""
import re
from pathlib import Path
from PIL import Image, ImageDraw

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / "docs" / "mockups"
OUT.mkdir(parents=True, exist_ok=True)


def rgb565(c):
    return ((c >> 11) * 255 // 31, ((c >> 5) & 63) * 255 // 63, (c & 31) * 255 // 31)


BG, FG, DIM = (0, 0, 0), (255, 255, 255), rgb565(0x7BEF)
HEAD, SEL = rgb565(0x2B0F), rgb565(0x03EF)
OK, WARN, ERR = (0, 255, 0), (255, 255, 0), (255, 0, 0)


def load_bdf(path):
    text = path.read_text(encoding="latin-1")
    asc = int(re.search(r"FONT_ASCENT\s+(\d+)", text).group(1))
    glyphs = {}
    for blk in text.split("STARTCHAR")[1:]:
        cp = int(re.search(r"ENCODING\s+(\d+)", blk).group(1))
        adv = int(re.search(r"DWIDTH\s+(\d+)", blk).group(1))
        bw, bh, bx, by = map(int, re.search(r"BBX\s+(-?\d+)\s+(-?\d+)\s+(-?\d+)\s+(-?\d+)", blk).groups())
        rows = blk.split("BITMAP")[1].split("ENDCHAR")[0].split()
        glyphs[cp] = (adv, bw, bh, bx, by, rows)
    return glyphs, asc


F8 = load_bdf(ROOT / "third_party/spleen/spleen-8x16.bdf")
F6 = load_bdf(ROOT / "third_party/spleen/spleen-6x12.bdf")


def text(img, font, s, x, y, fg, scale=1):
    glyphs, asc = font
    px = img.load()
    for ch in s:
        adv, bw, bh, bx, by, rows = glyphs.get(ord(ch), glyphs[63])
        top = asc - (by + bh)
        for r, hx in enumerate(rows):
            v, total = int(hx, 16), len(hx) * 4
            for c in range(bw):
                if (v >> (total - 1 - c)) & 1:
                    for dy in range(scale):
                        for dx in range(scale):
                            X, Y = x + (bx + c) * scale + dx, y + (top + r) * scale + dy
                            if 0 <= X < img.width and 0 <= Y < img.height:
                                px[X, Y] = fg
        x += adv * scale
    return x


def width(font, s, scale=1):
    return len(s) * font[0][65][0] * scale


def battery(d, img, percent, charging):
    x0 = 320 - 60
    ix, iy = x0 + 4, 5
    d.rectangle([ix, iy, ix + 19, iy + 11], outline=FG)
    d.rectangle([ix + 20, iy + 4, ix + 21, iy + 7], fill=FG)
    w = (16 * percent + 50) // 100
    if w:
        d.rectangle([ix + 2, iy + 2, ix + 1 + w, iy + 9], fill=OK)
    if charging:
        cx, cy = ix + 10, iy + 6
        for dx in (-1, 1):
            d.polygon([(cx + 1 + dx, cy - 4), (cx - 3 + dx, cy), (cx + 1 + dx, cy)], fill=BG)
            d.polygon([(cx - 1 + dx, cy), (cx + 3 + dx, cy), (cx - 1 + dx, cy + 4)], fill=BG)
        d.polygon([(cx + 1, cy - 4), (cx - 3, cy), (cx + 1, cy)], fill=WARN)
        d.polygon([(cx - 1, cy), (cx + 3, cy), (cx - 1, cy + 4)], fill=WARN)
    text(img, F6, f"{percent}%", ix + 26, 5, FG)


def screen(title, rows, selected, footer, small_title=False, percent=87, charging=False):
    img = Image.new("RGB", (320, 170), BG)
    d = ImageDraw.Draw(img)
    d.rectangle([0, 0, 319, 21], fill=HEAD)
    if small_title:
        text(img, F6, title, 6, 5, FG)
    else:
        text(img, F8, title, 6, 3, FG)
    battery(d, img, percent, charging)
    for i, label in enumerate(rows[:6]):
        y = 26 + i * 20
        if i == selected:
            d.rectangle([0, y, 319, y + 19], fill=SEL)
        text(img, F8, label, 8, y + 2, FG)
    d.rectangle([0, 154, 319, 169], fill=BG)
    text(img, F6, footer, 4, 156, DIM)
    return img


def template():
    img = Image.new("RGB", (320, 170), (24, 24, 24))
    d = ImageDraw.Draw(img)
    for x in range(0, 320, 10):
        d.line([(x, 0), (x, 169)], fill=(44, 44, 44) if x % 50 else (70, 70, 70))
    for y in range(0, 170, 10):
        d.line([(0, y), (319, y)], fill=(44, 44, 44) if y % 50 else (70, 70, 70))
    d.rectangle([0, 0, 319, 21], outline=HEAD); d.rectangle([260, 0, 319, 21], outline=OK)
    d.rectangle([0, 26, 319, 145], outline=SEL)
    for i in range(1, 6):
        d.line([(0, 26 + i * 20), (319, 26 + i * 20)], fill=SEL)
    d.rectangle([0, 154, 319, 169], outline=DIM)
    text(img, F6, "ENTETE 22 px (titre 8x16)", 6, 5, FG)
    text(img, F6, "BATTERIE", 268, 5, OK)
    text(img, F8, "LISTE : 6 lignes de 20 px", 8, 30, FG)
    text(img, F8, "texte 8x16 : 38 colonnes", 8, 50, FG)
    text(img, F6, "PIED DE PAGE 6x12 : 52 colonnes (y 154-169)", 4, 156, DIM)
    text(img, F6, "320 x 170 px - grille 10 px", 40, 120, WARN)
    return img


if __name__ == "__main__":
    template().save(OUT / "template_320x170.png")
    screen("TagTinker - T-Embed CC1101 V 1.6.0",
           ["Gestion des étiquettes", "Envoyer une image BMP", "Créer un contenu", "Réglages", "À propos"],
           1, "Tourner: choisir  Clic: valider  Appui long: retour", small_title=True).save(OUT / "exemple_menu_principal.png")
    screen("Réglages", ["Langue: Français", "Luminosité écran: 100%", "Options LED", "Réglages transmission",
                        "Avancé", "Retour"], 2, "Clic: ouvrir / changer   Appui long: retour",
           charging=True, percent=64).save(OUT / "exemple_reglages_charge.png")
    print("PNG écrits dans", OUT.relative_to(ROOT))
