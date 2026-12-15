/*
 * Disposition du clavier de saisie des noms (donnees + deplacements, sans dependance Arduino).
 *
 * 6 lignes : chiffres / 3 lignes de lettres (AZERTY ou QWERTY strict) / 2 lignes de
 * caracteres speciaux. Chaque touche occupe 1 ou plusieurs colonnes sur 10.
 */
#pragma once

#include <stdint.h>

enum KbKind : uint8_t { KB_CHAR, KB_SPACE, KB_DEL, KB_OK };

struct KbKey {
    const char* label;
    uint8_t span; /* nombre de colonnes occupees */
    uint8_t kind; /* KbKind */
};

struct KbRow {
    const KbKey* keys;
    uint8_t count;
};

struct KbPos {
    int row;
    int idx;
};

constexpr int kKbRows = 6;
constexpr int kKbCols = 10;
constexpr int kKbFirstLetterRow = 1; /* curseur initial */

/* layout : 0 = AZERTY, 1 = QWERTY. Retourne un tableau de kKbRows lignes. */
const KbRow* kbLayout(int layout);

/* Colonne de depart de la touche idx dans la ligne. */
int kbStartCol(const KbRow& row, int idx);

/* Touche de la ligne couvrant la colonne donnee (la derniere si la ligne est plus courte). */
int kbKeyAtCol(const KbRow& row, int col);

/* Molette seule : touche suivante (dir=+1) ou precedente (-1), avec passage a la ligne voisine. */
KbPos kbStepLinear(const KbRow* rows, KbPos pos, int dir);

/* Back + molette : ligne suivante/precedente en gardant la colonne. */
KbPos kbStepRow(const KbRow* rows, KbPos pos, int dir);
