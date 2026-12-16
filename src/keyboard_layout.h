/*
 * Layout of the name entry keyboard (data + movement, no Arduino dependency).
 *
 * 6 rows: digits / 3 rows of letters (strict AZERTY or QWERTY) / 2 rows of
 * special characters. Each key spans 1 or more columns out of 10.
 * The last special row ends with a case key (KB_CASE): letters are typed in capitals
 * until it is pressed, then in lower case (links are case sensitive).
 */
#pragma once

#include <stddef.h>
#include <stdint.h>

enum KbKind : uint8_t { KB_CHAR, KB_SPACE, KB_DEL, KB_OK, KB_CASE };

struct KbKey {
    const char* label;
    uint8_t span; /* number of columns occupied */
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
constexpr int kKbFirstLetterRow = 1; /* initial cursor */

/* layout: 0 = AZERTY, 1 = QWERTY. Returns an array of kKbRows rows. */
const KbRow* kbLayout(int layout);

/* Starting column of key idx in the row. */
int kbStartCol(const KbRow& row, int idx);

/* Key of the row covering the given column (the last one if the row is shorter). */
int kbKeyAtCol(const KbRow& row, int col);

/* Wheel alone: next key (dir=+1) or previous (-1), moving to the neighbouring row at the end of a row. */
KbPos kbStepLinear(const KbRow* rows, KbPos pos, int dir);

/* Back + wheel: next/previous row, keeping the column. */
KbPos kbStepRow(const KbRow* rows, KbPos pos, int dir);

/* Character typed by a KB_CHAR key. Letters follow the case flag, everything else is unchanged. */
char kbKeyChar(const KbKey& key, bool lower);

/* Last `window` characters of text (the whole text if it is shorter): what the editor shows. */
const char* kbTail(const char* text, size_t window);
