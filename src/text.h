/*
 * Pixel font text drawing (see font.h) on the screen.
 * Opaque: each glyph is drawn with its background color (no transparency).
 */
#pragma once

#include <stdint.h>

#include "font.h"

enum class Align : uint8_t { Left, Center, Right };

/*
 * Draws text (UTF-8) with y = top edge of the text.
 *   x        : left edge, centre or right edge depending on align
 *   scale    : integer magnification (1, 2, 3...)
 *   maxWidth : if > 0, truncates the text so it does not exceed this width (pixels)
 * Returns the drawn width in pixels.
 */
int drawText(const PixelFont& font, const char* text, int x, int y, uint16_t fg, uint16_t bg,
             int scale = 1, Align align = Align::Left, int maxWidth = 0);
