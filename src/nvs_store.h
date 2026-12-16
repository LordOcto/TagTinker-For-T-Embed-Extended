/* Shared access to non-volatile memory (namespace "tagtinker"). */
#pragma once

#include <Preferences.h>

/* Opens the namespace on the first call. */
Preferences& nvs();
