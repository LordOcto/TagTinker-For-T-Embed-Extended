/* Editeurs de saisie : nom de profil (clavier AZERTY/QWERTY) et code-barres (1 lettre + 16 chiffres). */
#pragma once

#include "profile_list.h"

/* Edite target (kProfileNameLen caracteres + terminateur). Retourne false si annule (appui long). */
bool editProfileName(char* target);

/* Edite un code-barres de kBarcodeLen caracteres. Retourne false si annule. */
bool editBarcode(char* target);
