/* Application screens. Each function is a loop that returns when the user leaves. */
#pragma once

#include <stdint.h>

#include "i18n.h"

void screenWarning();
void screenAbout();
void screenCreateContent();
void screenTagManagement();
void screenSend();
void screenSettings();

/*
 * Steps of the send flow shared with Create content (screens_send.cpp).
 * Typical order: sendPickTag, sendPickPage, sendConfirm, sendImage.
 */
struct PreparedImage;
constexpr uint8_t kPageCancelled = 0xFF;
bool sendCheckTag();                              /* current Tag valid and supported, else a message */
bool sendPickTag();                               /* choose the Tag to send to (skipped if only one), then check it */
uint8_t sendPickPage();                           /* page 0-7, or kPageCancelled */
bool sendConfirm(const char* what, uint8_t page); /* confirmation screen; what = text shown to the user */
void sendImage(PreparedImage* image, uint8_t page); /* transmits, frees the image, shows the result */
void sendShowResult(StrId err);                   /* result message for an error or success */

/* Developer tools (Settings > Advanced, visible in Dev Mode only) */
void screenPngPreview();
void screenFontTest();

/* Main menu: one iteration (called repeatedly by loop()). */
void runMainMenu();
