/*
 * List of saved QR code texts (pure logic, testable on PC).
 * Persistence in non-volatile memory is in qr_store.cpp.
 */
#pragma once

#include <stdint.h>

#include "qr_code.h"

constexpr uint8_t kMaxSavedQr = 8;

/* Text of the built-in demo code (not stored in the list): the project page. */
extern const char kQrDemoText[];

enum class QrAdd : uint8_t {
    Saved,      /* done */
    Duplicate,  /* the same text is already in the list */
    Full,       /* kMaxSavedQr entries already */
    Empty,      /* nothing to save */
};

struct QrList {
    char items[kMaxSavedQr][kQrTextMax + 1] = {};
    uint8_t count = 0;

    /* Index of the entry holding exactly this text, or -1. */
    int find(const char* text) const;

    /* Appends text. On Saved or Duplicate, *index (if not NULL) is the entry holding the text. */
    QrAdd add(const char* text, int* index);

    /* Replaces entry idx. Duplicate if another entry already holds the text. */
    QrAdd replace(uint8_t idx, const char* text);

    /* Removes entry idx; the following entries move up. Ignored if idx is out of range. */
    void remove(uint8_t idx);
};
