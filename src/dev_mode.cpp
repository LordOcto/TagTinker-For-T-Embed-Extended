#include "dev_mode.h"

#include "nvs_store.h"

namespace {
const char kNvsKey[] = "dev";
bool g_loaded = false;
bool g_enabled = false;
}  // namespace

bool devModeEnabled() {
    if(!g_loaded) {
        g_enabled = nvs().getUChar(kNvsKey, 0) == 1;
        g_loaded = true;
    }
    return g_enabled;
}

void devModeSet(bool enabled) {
    g_enabled = enabled;
    g_loaded = true;
    nvs().putUChar(kNvsKey, enabled ? 1 : 0);
}
