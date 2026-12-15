/* LED RGB WS2812 integrees (GPIO14, 8 pixels) : moteur d'effets. Les menus sont dans screens_settings.cpp. */
#pragma once

#include <stdbool.h>

void ledsInit();

/* Anime les LED. force = true : redessine immediatement (apres un changement de reglage). */
void ledsUpdate(bool force = false);
