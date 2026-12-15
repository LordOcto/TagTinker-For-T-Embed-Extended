#include "nvs_store.h"

Preferences& nvs() {
    static Preferences prefs;
    static bool opened = false;
    if(!opened) {
        prefs.begin("tagtinker", false);
        opened = true;
    }
    return prefs;
}
