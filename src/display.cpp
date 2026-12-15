#include "display.h"

#include <Arduino.h>
#include <stdio.h>
#include <string.h>

#include "app_config.h"
#include "battery.h"
#include "board_pins.h"
#include "settings.h"

TFT_eSPI tft;

namespace {
constexpr uint8_t kBlPwmChannel = 7;
constexpr uint32_t kBlPwmFrequency = 5000;
constexpr uint8_t kBlPwmResolution = 8;
}  // namespace

void displayInit() {
    tft.init();
    displayApplyRotation();
    tft.fillScreen(COL_BG);

    /* Attacher le PWM apres tft.init(), qui configure aussi TFT_BL. */
    ledcSetup(kBlPwmChannel, kBlPwmFrequency, kBlPwmResolution);
    ledcAttachPin(DISPLAY_BL, kBlPwmChannel);
    displayApplyBrightness();
}

void displayApplyRotation() {
    tft.setRotation(settings().rotation);
}

void displayApplyBrightness() {
    /*
     * Valeur affichee : 0..100 %.
     * Valeur physique : 10..100 % pour conserver un retroeclairage visible.
     * Le calcul entier produit une consigne PWM stable sur 8 bits.
     */
    const uint16_t realPercent = 10U + ((uint16_t)settings().brightness * 90U + 50U) / 100U;
    const uint16_t duty = (realPercent * 255U + 50U) / 100U;
    ledcWrite(kBlPwmChannel, duty);
}

void drawBatteryBadge() {
    const BatteryInfo& b = batteryInfo();
    const int x0 = SCR_W - BADGE_W;
    tft.fillRect(x0, 0, BADGE_W, HEADER_H, COL_HEAD);
    if(!b.hasLevel) return;

    /* Icone 16x8 + pointe, puis pourcentage. */
    const int ix = x0 + 2, iy = 7;
    const uint16_t fillCol = b.charging ? COL_OK : (b.percent <= 15 ? COL_ERR : (b.percent <= 30 ? COL_WARN : COL_FG));
    tft.drawRect(ix, iy, 16, 9, COL_FG);
    tft.fillRect(ix + 16, iy + 3, 2, 3, COL_FG);
    const int w = (12 * b.percent + 50) / 100;
    if(w > 0) tft.fillRect(ix + 2, iy + 2, w, 5, fillCol);
    if(b.charging) { /* petit eclair sur l'icone */
        tft.fillTriangle(ix + 9, iy + 1, ix + 5, iy + 5, ix + 9, iy + 5, COL_BG);
        tft.fillTriangle(ix + 7, iy + 4, ix + 11, iy + 4, ix + 7, iy + 8, COL_BG);
    }
    char txt[8];
    snprintf(txt, sizeof(txt), "%u%%", (unsigned)b.percent);
    tft.setTextDatum(TL_DATUM);
    tft.setTextColor(COL_FG, COL_HEAD);
    tft.drawString(txt, ix + 22, 7, 1);
}

void drawHeader(const char* title) {
    tft.fillRect(0, 0, SCR_W, HEADER_H, COL_HEAD);
    tft.setTextColor(COL_FG, COL_HEAD);
    tft.setTextDatum(TL_DATUM);
    /* Le titre principal est volontairement en petite police pour tenir sur 320 px. */
    const bool mainTitle = (strcmp(title, TAGTINKER_MAIN_TITLE) == 0);
    tft.drawString(title, 6, mainTitle ? 6 : 3, mainTitle ? 1 : 2);
    drawBatteryBadge();
}

void drawFooter(const char* text) {
    tft.fillRect(0, SCR_H - 16, SCR_W, 16, COL_BG);
    tft.setTextColor(COL_DIM, COL_BG);
    tft.setTextDatum(TL_DATUM);
    tft.drawString(text, 6, SCR_H - 16, 1);
}

void clearScreen(const char* title) {
    tft.fillScreen(COL_BG);
    drawHeader(title);
}
