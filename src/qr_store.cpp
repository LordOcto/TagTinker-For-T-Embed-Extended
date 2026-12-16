#include "qr_store.h"

#include <stdio.h>
#include <string.h>

#include "nvs_store.h"

namespace {

QrList g_list;
bool g_loaded = false;

void keyName(uint8_t i, char* out, size_t n) {
    snprintf(out, n, "qr%u", (unsigned)i);
}

void load() {
    Preferences& p = nvs();
    g_list = QrList();
    for(uint8_t i = 0; i < kMaxSavedQr; ++i) {
        char key[8];
        keyName(i, key, sizeof(key));
        char text[kQrTextMax + 1] = {0};
        p.getString(key, text, sizeof(text));
        if(text[0] == '\0') break; /* missing entry: end of the list */
        g_list.add(text, nullptr);
    }
    g_loaded = true;
}

}  // namespace

QrList& savedQrCodes() {
    if(!g_loaded) load();
    return g_list;
}

void savedQrCodesSave() {
    Preferences& p = nvs();
    for(uint8_t i = 0; i < kMaxSavedQr; ++i) {
        char key[8];
        keyName(i, key, sizeof(key));
        if(i < g_list.count) p.putString(key, g_list.items[i]);
        else p.remove(key);
    }
}
