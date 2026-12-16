/* Full-screen display of a PNG from the SD card (320x170 interface mockups). */
#pragma once

#include "i18n.h"

/*
 * Decodes and displays the PNG, centred on the screen, with nothing drawn on top. The screen must
 * have been cleared by the caller. Returns STR_NONE or the error message (invalid PNG, interlaced,
 * 16-bit, larger than the screen, memory...).
 * Transparency: composited on a black background. Colors: converted to RGB565 (65,536 colors).
 */
StrId pngShowFile(const char* path);
