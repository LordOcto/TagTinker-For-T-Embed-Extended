/* Entry editors: profile name (AZERTY/QWERTY keyboard) and barcode (1 letter + 16 digits). */
#pragma once

#include "profile_list.h"

/* Edits target (kProfileNameLen characters + terminator). Returns false if cancelled (long press). */
bool editProfileName(char* target);

/* Edits a barcode of kBarcodeLen characters. Returns false if cancelled. */
bool editBarcode(char* target);
