#pragma once
#include <stdint.h>
#define TFT_BLACK 0x0000
#define TFT_WHITE 0xFFFF
#define TFT_RED 0xF800
#define TFT_GREEN 0x07E0
#define TFT_BLUE 0x001F
#define TFT_YELLOW 0xFFE0
#define TL_DATUM 0
#define TR_DATUM 2
#define MC_DATUM 4
struct TFT_eSPI {
    void init() {} void setRotation(int) {} void fillScreen(uint16_t) {}
    void fillRect(int, int, int, int, uint16_t) {} void drawRect(int, int, int, int, uint16_t) {}
    void fillRoundRect(int, int, int, int, int, uint16_t) {} void drawRoundRect(int, int, int, int, int, uint16_t) {}
    void fillTriangle(int, int, int, int, int, int, uint16_t) {}
    void pushImage(int32_t, int32_t, int32_t, int32_t, uint16_t*) {}
    void setTextColor(uint16_t, uint16_t) {} void setTextDatum(int) {}
    int drawString(const char*, int, int, int) { return 0; }
};
