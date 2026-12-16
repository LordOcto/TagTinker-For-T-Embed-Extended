#include "keyboard_layout.h"

#include <string.h>

namespace {

#define KC(c) {c, 1, KB_CHAR}

const KbKey kNum[] = {KC("1"), KC("2"), KC("3"), KC("4"), KC("5"), KC("6"), KC("7"), KC("8"), KC("9"), KC("0")};
/* AZERTY: azertyuiop / qsdfghjklm / wxcvbn */
const KbKey kAz1[] = {KC("A"), KC("Z"), KC("E"), KC("R"), KC("T"), KC("Y"), KC("U"), KC("I"), KC("O"), KC("P")};
const KbKey kAz2[] = {KC("Q"), KC("S"), KC("D"), KC("F"), KC("G"), KC("H"), KC("J"), KC("K"), KC("L"), KC("M")};
const KbKey kAz3[] = {KC("W"), KC("X"), KC("C"), KC("V"), KC("B"), KC("N"),
                      {"SPC", 2, KB_SPACE}, {"DEL", 1, KB_DEL}, {"OK", 1, KB_OK}};
/* QWERTY: qwertyuiop / asdfghjkl / zxcvbnm */
const KbKey kQw1[] = {KC("Q"), KC("W"), KC("E"), KC("R"), KC("T"), KC("Y"), KC("U"), KC("I"), KC("O"), KC("P")};
const KbKey kQw2[] = {KC("A"), KC("S"), KC("D"), KC("F"), KC("G"), KC("H"), KC("J"), KC("K"), KC("L")};
const KbKey kQw3[] = {KC("Z"), KC("X"), KC("C"), KC("V"), KC("B"), KC("N"), KC("M"),
                      {"SPC", 1, KB_SPACE}, {"DEL", 1, KB_DEL}, {"OK", 1, KB_OK}};
/* Common special characters */
const KbKey kSp1[] = {KC("-"), KC("_"), KC("."), KC(","), KC(":"), KC(";"), KC("!"), KC("?"), KC("@"), KC("#")};
const KbKey kSp2[] = {KC("&"), KC("+"), KC("/"), KC("("), KC(")"), KC("'"), KC("*"), KC("="), KC("%"), {"aA", 1, KB_CASE}};

#define ROW(a) {a, (uint8_t)(sizeof(a) / sizeof(a[0]))}
const KbRow kAzerty[kKbRows] = {ROW(kNum), ROW(kAz1), ROW(kAz2), ROW(kAz3), ROW(kSp1), ROW(kSp2)};
const KbRow kQwerty[kKbRows] = {ROW(kNum), ROW(kQw1), ROW(kQw2), ROW(kQw3), ROW(kSp1), ROW(kSp2)};

}  // namespace

const KbRow* kbLayout(int layout) {
    return layout ? kQwerty : kAzerty;
}

int kbStartCol(const KbRow& row, int idx) {
    int col = 0;
    for(int i = 0; i < idx; ++i) col += row.keys[i].span;
    return col;
}

int kbKeyAtCol(const KbRow& row, int col) {
    int c = 0;
    for(int i = 0; i < row.count; ++i) {
        if(col < c + row.keys[i].span) return i;
        c += row.keys[i].span;
    }
    return row.count - 1;
}

KbPos kbStepLinear(const KbRow* rows, KbPos pos, int dir) {
    pos.idx += dir;
    if(pos.idx >= rows[pos.row].count) {
        pos.row = (pos.row + 1) % kKbRows;
        pos.idx = 0;
    } else if(pos.idx < 0) {
        pos.row = (pos.row + kKbRows - 1) % kKbRows;
        pos.idx = rows[pos.row].count - 1;
    }
    return pos;
}

KbPos kbStepRow(const KbRow* rows, KbPos pos, int dir) {
    const int col = kbStartCol(rows[pos.row], pos.idx);
    pos.row = (pos.row + dir + kKbRows) % kKbRows;
    pos.idx = kbKeyAtCol(rows[pos.row], col);
    return pos;
}

char kbKeyChar(const KbKey& key, bool lower) {
    const char c = key.label[0];
    if(lower && c >= 'A' && c <= 'Z') return (char)(c + ('a' - 'A'));
    return c;
}

const char* kbTail(const char* text, size_t window) {
    const size_t len = strlen(text);
    return len > window ? text + (len - window) : text;
}
