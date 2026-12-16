/*
 * TagTinker for LilyGo T-Embed CC1101 (ESP32-S3)
 *
 * Port of TagTinker (i12bp8, GPL-3.0): https://github.com/i12bp8/TagTinker
 * Basis: furrtek's research on infrared ESL tags.
 *
 * USAGE: tags that you legally own. Do not modify store tags and do not
 * interfere with a third party's infrastructure.
 *
 * Ported features: tag profile management, model detection,
 * sending a BMP image (mono or red/yellow accent color) from the SD card.
 * Not ported: segment tags, SmartTag Color 2.6, broadcast, NFC, Wi-Fi.
 *
 * Code organisation: see docs/ARCHITECTURE.md.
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
    configSyncAtBoot(); /* /tagtinkerconfig.conf file: creation, edits, update */

    inputSetIdleHook(servicesTick);
    batteryUpdate(); /* first measurement before the first draw */

    screenWarning();
}

void loop() {
    runMainMenu();
}
