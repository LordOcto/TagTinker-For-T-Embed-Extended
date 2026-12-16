#include "display.h"

#include <Arduino.h>
#include <stdio.h>
#include <string.h>

#include "app_config.h"
#include "battery.h"
#include "board_pins.h"
#include "settings.h"
#include "text.h"

TFT_eSPI tft;

namespace {
bool g_badgeVisible = true;
constexpr uint8_t kBlPwmChannel = 7;
constexpr uint32_t kBlPwmFrequency = 5000;
constexpr uint8_t kBlPwmResolution = 8;
}  // namespace

void displayInit() {
    tft.init();
    displayApplyRotation();
    tft.fillScreen(COL_BG);

    /* Attach the PWM after tft.init(), which also configures TFT_BL. */
    ledcSetup(kBlPwmChannel, kBlPwmFrequency, kBlPwmResolution);
    ledcAttachPin(DISPLAY_BL, kBlPwmChannel);
    displayApplyBrightness();
}

void displayApplyRotation() {
    tft.setRotation(settings().rotation);
}

void displayApplyBrightness() {
    /*
     * Displayed value: 0..100 %.
     * Physical value: 10..100 % to keep the backlight visible.
     * The integer computation gives a stable 8-bit PWM duty.
     */
    const uint16_t realPercent = 10U + ((uint16_t)settings().brightness * 90U + 50U) / 100U;
    const uint16_t duty = (realPercent * 255U + 50U) / 100U;
    ledcWrite(kBlPwmChannel, duty);
}

void displayShowBadge(bool on) {
    g_badgeVisible = on;
}

void drawBatteryBadge() {
    if(!g_badgeVisible) return;
    const BatteryInfo& b = batteryInfo();
    const int x0 = SCR_W - BADGE_W;
    tft.fillRect(x0, 0, BADGE_W, HEADER_H, COL_HEAD);
    if(!b.hasLevel) return;

    /* 20x12 battery (vertically centred in the header), tip on the right, then the percentage. */
    const int ix = x0 + 4, iy = 5;
    const int innerW = 16;
    const uint16_t fillCol = b.percent <= 15 ? COL_ERR : (b.percent <= 30 ? COL_WARN : COL_OK);
    tft.drawRect(ix, iy, 20, 12, COL_FG);
    tft.fillRect(ix + 20, iy + 4, 2, 4, COL_FG);
    const int w = (innerW * b.percent + 50) / 100;
    if(w > 0) tft.fillRect(ix + 2, iy + 2, w, 8, fillCol);

    if(b.charging) {
        /* Yellow bolt centred on the battery, outlined in black to stay readable on the green bar. */
        const int cx = ix + 10, cy = iy + 6;
        for(int dx = -1; dx <= 1; dx += 2) {
            tft.fillTriangle(cx + 1 + dx, cy - 4, cx - 3 + dx, cy, cx + 1 + dx, cy, COL_BG);
            tft.fillTriangle(cx - 1 + dx, cy, cx + 3 + dx, cy, cx - 1 + dx, cy + 4, COL_BG);
        }
        tft.fillTriangle(cx + 1, cy - 4, cx - 3, cy, cx + 1, cy, COL_WARN);
        tft.fillTriangle(cx - 1, cy, cx + 3, cy, cx - 1, cy + 4, COL_WARN);
    }

    char txt[8];
    snprintf(txt, sizeof(txt), "%u%%", (unsigned)b.percent);
    drawText(kFont6x12, txt, ix + 26, 5, COL_FG, COL_HEAD);
}

void drawHeader(const char* title) {
    tft.fillRect(0, 0, SCR_W, HEADER_H, COL_HEAD);
    /* The main title uses the small font (6x12) to fit next to the version number. */
    const int maxW = SCR_W - BADGE_W - 10; /* never overlap the battery badge */
    if(strcmp(title, TAGTINKER_MAIN_TITLE) == 0) drawText(kFont6x12, title, 6, 5, COL_FG, COL_HEAD, 1, Align::Left, maxW);
    else drawText(kFont8x16, title, 6, 3, COL_FG, COL_HEAD, 1, Align::Left, maxW);
    drawBatteryBadge();
}

void drawFooter(const char* text) {
    tft.fillRect(0, SCR_H - 16, SCR_W, 16, COL_BG);
    drawText(kFont6x12, text, 4, SCR_H - 14, COL_DIM, COL_BG, 1, Align::Left, SCR_W - 8); /* 52 columns */
}

void clearScreen(const char* title) {
    tft.fillScreen(COL_BG);
    drawHeader(title);
}
