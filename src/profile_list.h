/*
 * Liste des profils d'etiquettes (logique pure, testable sur PC).
 * La persistance NVS est dans profiles_store.cpp.
 */
#pragma once

#include <stdint.h>

constexpr uint8_t kMaxProfiles = 5;
constexpr uint8_t kProfileNameLen = 10;
constexpr uint8_t kBarcodeLen = 17;

struct LabelProfile {
    char name[kProfileNameLen + 1];
    char barcode[kBarcodeLen + 1];
};

/* Code-barres utilise tant qu'aucun profil n'existe. */
extern const char kDefaultBarcode[kBarcodeLen + 1];

struct ProfileList {
    LabelProfile items[kMaxProfiles] = {};
    uint8_t count = 0;
    uint8_t active = 0;

    /* Code-barres du profil actif, ou celui par defaut si la liste est vide. */
    const char* activeBarcode() const;

    /* Ajoute et active le profil. Retourne false si la liste est pleine. */
    bool add(const LabelProfile& item);

    /* Active le profil idx (ignore si hors limites). */
    void select(uint8_t idx);

    /* Supprime le profil idx. Le profil actif reste coherent apres suppression. */
    void remove(uint8_t idx);
};

/* Copie bornee avec terminateur garanti. */
void profileCopyName(char* dst, const char* src);
