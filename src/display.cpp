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

void displayShowBadge(bool on) {
    g_badgeVisible = on;
}

void drawBatteryBadge() {
    if(!g_badgeVisible) return;
    const BatteryInfo& b = batteryInfo();
    const int x0 = SCR_W - BADGE_W;
    tft.fillRect(x0, 0, BADGE_W, HEADER_H, COL_HEAD);
    if(!b.hasLevel) return;

    /* Pile 20x12 (centree verticalement dans l'en-tete), pointe a droite, puis le pourcentage. */
    const int ix = x0 + 4, iy = 5;
    const int innerW = 16;
    const uint16_t fillCol = b.percent <= 15 ? COL_ERR : (b.percent <= 30 ? COL_WARN : COL_OK);
    tft.drawRect(ix, iy, 20, 12, COL_FG);
    tft.fillRect(ix + 20, iy + 4, 2, 4, COL_FG);
    const int w = (innerW * b.percent + 50) / 100;
    if(w > 0) tft.fillRect(ix + 2, iy + 2, w, 8, fillCol);

    if(b.charging) {
        /* Eclair jaune centre sur la pile, cerne de noir pour rester lisible sur la barre verte. */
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
    /* Le titre principal est en petite police (6x12) pour tenir avec le numero de version. */
    const int maxW = SCR_W - BADGE_W - 10; /* ne jamais empieter sur la pastille batterie */
    if(strcmp(title, TAGTINKER_MAIN_TITLE) == 0) drawText(kFont6x12, title, 6, 5, COL_FG, COL_HEAD, 1, Align::Left, maxW);
    else drawText(kFont8x16, title, 6, 3, COL_FG, COL_HEAD, 1, Align::Left, maxW);
    drawBatteryBadge();
}

void drawFooter(const char* text) {
    tft.fillRect(0, SCR_H - 16, SCR_W, 16, COL_BG);
    drawText(kFont6x12, text, 4, SCR_H - 14, COL_DIM, COL_BG, 1, Align::Left, SCR_W - 8); /* 52 colonnes */
}

void clearScreen(const char* title) {
    tft.fillScreen(COL_BG);
    drawHeader(title);
}
