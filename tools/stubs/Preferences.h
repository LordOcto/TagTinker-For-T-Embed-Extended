#pragma once
#include <stddef.h>
#include <stdint.h>
struct Preferences {
    bool begin(const char*, bool) { return true; }
    uint8_t getUChar(const char*, uint8_t d) { return d; }
    size_t putUChar(const char*, uint8_t) { return 1; }
    size_t getString(const char*, char*, size_t) { return 0; }
    size_t putString(const char*, const char*) { return 1; }
    bool remove(const char*) { return true; }
    bool isKey(const char*) { return false; }
};
