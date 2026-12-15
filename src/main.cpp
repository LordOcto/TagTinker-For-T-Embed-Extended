/*
 * TagTinker pour LilyGo T-Embed CC1101 (ESP32-S3)
 *
 * Portage de TagTinker (i12bp8, GPL-3.0) : https://github.com/i12bp8/TagTinker
 * Base : recherches de furrtek sur les etiquettes ESL infrarouges.
 *
 * USAGE : etiquettes que vous possedez legalement. Ne pas modifier des
 * etiquettes de magasin ni interferer avec l'infrastructure d'un tiers.
 *
 * Fonctions portees : gestion de profils d'etiquettes, detection du modele,
 * envoi d'une image BMP (mono ou couleur accent rouge/jaune) depuis la carte SD.
 * Non portes : tags a segments, SmartTag Color 2.6, broadcast, NFC, Wi-Fi.
 *
 * Organisation du code : voir docs/ARCHITECTURE.md.
 *
 * SPDX-License-Identifier: GPL-3.0-only
 */

#include <Arduino.h>

#include "battery.h"
#include "board.h"
#include "config_store.h"
#include "display.h"
#include "input.h"
#include "leds.h"
#include "profiles.h"
#include "screens.h"
#include "services.h"
#include "settings.h"

void setup() {
    boardInit();
    inputInit();

    settingsLoad();
    profilesLoad();
    batteryInit();
    ledsInit();
    displayInit();
    configSyncAtBoot(); /* fichier /tagtinkerconfig.conf : creation, modifications, mise a jour */

    inputSetIdleHook(servicesTick);
    batteryUpdate(); /* premiere mesure avant le premier dessin */

    screenWarning();
}

void loop() {
    runMainMenu();
}
