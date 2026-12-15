#include "text.h"

#include <string.h>

#include "display.h"

namespace {

/* Tampon d'un glyphe agrandi : 8x16 a l'echelle 2 = 16x32 = 512 pixels (1 Ko, une seule copie). */
constexpr int kBufPixels = 512;
uint16_t g_glyphBuf[kBufPixels];

inline uint16_t swapBytes(uint16_t c) {
    return (uint16_t)((c << 8) | (c >> 8));
}

/*
 * Glyphe via un tampon + pushImage : un seul transfert par glyphe (rapide).
 * TFT_eSPI envoie les mots 16 bits octet de poids fort d'abord : on pre-permute les couleurs.
 */
void drawGlyphBuffered(const PixelFont& f, const uint8_t* glyph, int x, int y, uint16_t fg, uint16_t bg,
                       int scale) {
    const uint16_t fgs = swapBytes(fg), bgs = swapBytes(bg);
    const int w = f.width * scale, h = f.height * scale;
    uint16_t* out = g_glyphBuf;
    for(int row = 0; row < f.height; row++) {
        const uint8_t bits = glyph[row];
        uint16_t* first = out;
        for(int col = 0; col < f.width; col++) {
            const uint16_t c = ((bits >> (7 - col)) & 1) ? fgs : bgs;
            for(int sx = 0; sx < scale; sx++) *out++ = c;
        }
        for(int sy = 1; sy < scale; sy++) { /* recopie la ligne agrandie */
            memcpy(out, first, (size_t)w * sizeof(uint16_t));
            out += w;
        }
    }
    tft.pushImage(x, y, w, h, g_glyphBuf);
}

/* Grands agrandissements : fond puis rectangles pleins (plus lent, reserve aux gros chiffres). */
void drawGlyphRects(const PixelFont& f, const uint8_t* glyph, int x, int y, uint16_t fg, uint16_t bg,
                    int scale) {
    tft.fillRect(x, y, f.width * scale, f.height * scale, bg);
    for(int row = 0; row < f.height; row++) {
        const uint8_t bits = glyph[row];
        int col = 0;
        while(col < f.width) {
            if(!((bits >> (7 - col)) & 1)) { col++; continue; }
            int run = 1;
            while(col + run < f.width && ((bits >> (7 - (col + run))) & 1)) run++;
            tft.fillRect(x + col * scale, y + row * scale, run * scale, scale, fg);
            col += run;
        }
    }
}

}  // namespace

int drawText(const PixelFont& font, const char* text, int x, int y, uint16_t fg, uint16_t bg, int scale,
             Align align, int maxWidth) {
    if(scale < 1) scale = 1;
    const int cell = font.width * scale;

    size_t chars = utf8Length(text);
    if(maxWidth > 0 && chars > (size_t)(maxWidth / cell)) chars = (size_t)(maxWidth / cell);
    const int total = (int)chars * cell;

    int px = x;
    if(align == Align::Center) px = x - total / 2;
    else if(align == Align::Right) px = x - total;

    const bool buffered = (font.width * scale) * (font.height * scale) <= kBufPixels;
    const char* p = text;
    for(size_t i = 0; i < chars; i++) {
        const uint32_t cp = utf8Next(&p);
        const uint8_t* glyph = fontGlyph(font, cp);
        if(buffered) drawGlyphBuffered(font, glyph, px, y, fg, bg, scale);
        else drawGlyphRects(font, glyph, px, y, fg, bg, scale);
        px += cell;
    }
    return total;
}
