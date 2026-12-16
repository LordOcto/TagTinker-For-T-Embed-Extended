/* Entry editors: text (AZERTY/QWERTY keyboard) and barcode (1 letter + 16 digits). */
#pragma once

#include <stddef.h>

#include "i18n.h"
#include "profile_list.h"

constexpr size_t kTextEditMax = 100; /* largest maxLen accepted by editText() */

struct TextEditSpec {
    StrId title;     /* screen title */
    StrId prompt;    /* word shown before the text, e.g. "Name" */
    StrId emptyMsg;  /* message when OK is pressed on an empty text */
    size_t maxLen;   /* 1..kTextEditMax characters */
    bool showCount;  /* show "n/max" after the prompt (useful for long texts) */
};

/*
 * Generic text editor on the wheel keyboard. text holds maxLen characters plus the terminator:
 * it is the starting value and, on success, the result (spaces trimmed). Returns false if
 * cancelled (long press), leaving text untouched.
 */
bool editText(const TextEditSpec& spec, char* text);

/* Edits target (kProfileNameLen characters + terminator). Returns false if cancelled (long press). */
bool editProfileName(char* target);

/* Edits a barcode of kBarcodeLen characters. Returns false if cancelled. */
bool editBarcode(char* target);
