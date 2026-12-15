/*
 * Ecran : initialisation, retroeclairage, en-tete / pied de page, pastille batterie.
 * Ecran ST7789 170x320, utilise en paysage (320x170).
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
constexpr int BADGE_W = 60; /* largeur reservee a droite de l'en-tete pour la batterie */

extern TFT_eSPI tft;

/* A appeler apres settingsLoad(). */
void displayInit();

/* Applique la luminosite utilisateur 0..100 % (10 % reels minimum : l'ecran ne s'eteint jamais). */
void displayApplyBrightness();
void displayApplyRotation();

void drawHeader(const char* title);
void drawFooter(const char* text);
void clearScreen(const char* title);

/* Redessine seulement la pastille batterie de l'en-tete. */
void drawBatteryBadge();

/* Masque / reaffiche la pastille batterie (plein ecran : apercu PNG, test de polices). */
void displayShowBadge(bool on);
