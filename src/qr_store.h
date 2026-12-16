/* Saved QR codes in non-volatile memory (namespace "tagtinker", keys "qr0".."qr7"). */
#pragma once

#include "qr_list.h"

/* The list, loaded from memory on first use. */
QrList& savedQrCodes();

/* Writes the list back (entries beyond the count are erased). */
void savedQrCodesSave();
