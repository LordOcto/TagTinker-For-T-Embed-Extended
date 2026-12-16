/*
 * Screen: initialisation, backlight, header / footer, battery badge.
 * ST7789 170x320 screen, used in landscape (320x170).
 */
#pragma once

#include <TFT_eSPI.h>
#include <stdint.h>

constexpr uint16_t COL_BG = TFT_BLACK;
constexpr uint16_t COL_FG = TFT_WHITE;
constexpr uint16_t COL_DIM = 0x7BEF;
constexpr uint16_t COL_HEAD = 0x2B0F;
constexpr uint16_t COL_SEL = 0x03EF;
constexpr uint16_t COL_OK = TFT_GREEN;
constexpr uint16_t COL_ERR = TFT_RED;
constexpr uint16_t COL_WARN = TFT_YELLOW;

constexpr int SCR_W = 320;
constexpr int SCR_H = 170;
constexpr int HEADER_H = 22;
constexpr int BADGE_W = 60; /* width reserved on the right of the header for the battery */

extern TFT_eSPI tft;

/* Call after settingsLoad(). */
void displayInit();

/* Applies the user brightness 0..100 % (10 % real minimum: the screen never turns fully off). */
void displayApplyBrightness();
void displayApplyRotation();

void drawHeader(const char* title);
void drawFooter(const char* text);
void clearScreen(const char* title);

/* Redraws only the battery badge of the header. */
void drawBatteryBadge();

/* Hides / shows the battery badge again (full screen: PNG preview, font test). */
void displayShowBadge(bool on);
