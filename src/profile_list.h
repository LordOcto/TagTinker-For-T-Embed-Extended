/*
 * Tag profile list (pure logic, testable on PC).
 * NVS persistence is in profiles.cpp.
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

/* Barcode used while no profile exists. */
extern const char kDefaultBarcode[kBarcodeLen + 1];

struct ProfileList {
    LabelProfile items[kMaxProfiles] = {};
    uint8_t count = 0;
    uint8_t active = 0;

    /* Barcode of the active profile, or the default one if the list is empty. */
    const char* activeBarcode() const;

    /* Adds and activates the profile. Returns false if the list is full. */
    bool add(const LabelProfile& item);

    /* Activates profile idx (ignored if out of range). */
    void select(uint8_t idx);

    /* Removes profile idx. The active profile stays consistent after the removal. */
    void remove(uint8_t idx);
};

/* Bounded copy with a guaranteed terminator. */
void profileCopyName(char* dst, const char* src);
