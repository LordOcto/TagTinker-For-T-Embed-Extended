#!/usr/bin/env python3
"""Exporte src/strings.def vers docs/translations.csv pour relecture dans un tableur.

Colonnes : id, en, fr, es, it, pt, de, longueur max (hors format), limite d'affichage.
Usage : python3 tools/export_translations.py
"""
import csv
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
src = (ROOT / "src" / "strings.def").read_text(encoding="utf-8")
row = re.compile(r'^X\((\w+),\s*(.*)\)\s*$')
fields = re.compile(r'"((?:[^"\\]|\\.)*)"')

with open(ROOT / "docs" / "translations.csv", "w", encoding="utf-8-sig", newline="") as f:
    w = csv.writer(f, delimiter=";")
    w.writerow(["id", "English", "Français", "Español", "Italiano", "Português", "Deutsch", "limite (caractères)"])
    for line in src.splitlines():
        m = row.match(line)
        if not m:
            continue
        values = [v.replace('\\"', '"').replace("\\\\", "\\") for v in fields.findall(m.group(2))]
        ident = m.group(1)
        limit = 52 if ident.startswith("FOOT_") else 38
        w.writerow([ident] + values + [limit])
print("docs/translations.csv écrit")
