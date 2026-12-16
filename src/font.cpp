#include "font.h"

namespace {

/* Index of the glyph in the table, or -1. */
int glyphIndex(uint32_t cp) {
    if(cp >= 32 && cp <= 126) return (int)(cp - 32);
    if(cp >= 160 && cp <= 255) return (int)(95 + (cp - 160));
    return -1;
}

}  // namespace

bool fontHasGlyph(uint32_t cp) {
    return glyphIndex(cp) >= 0;
}

const uint8_t* fontGlyph(const PixelFont& font, uint32_t cp) {
    int idx = glyphIndex(cp);
    if(idx < 0) idx = glyphIndex('?');
    return font.glyphs + (size_t)idx * font.height;
}

uint32_t utf8Next(const char** s) {
    const uint8_t* p = (const uint8_t*)*s;
    const uint8_t c = *p;
    if(c == 0) return 0;
    if(c < 0x80) { *s += 1; return c; }

    int extra = 0;
    uint32_t cp = 0, minimum = 0;
    if((c & 0xE0) == 0xC0) { extra = 1; cp = c & 0x1F; minimum = 0x80; }
    else if((c & 0xF0) == 0xE0) { extra = 2; cp = c & 0x0F; minimum = 0x800; }
    else if((c & 0xF8) == 0xF0) { extra = 3; cp = c & 0x07; minimum = 0x10000; }
    else { *s += 1; return 0xFFFD; } /* stray or invalid continuation byte */

    int used = 1;
    for(int i = 0; i < extra; i++) {
        if((p[1 + i] & 0xC0) != 0x80) { *s += used; return 0xFFFD; } /* truncated sequence */
        cp = (cp << 6) | (p[1 + i] & 0x3F);
        used++;
    }
    *s += used;
    if(cp < minimum || cp > 0x10FFFF || (cp >= 0xD800 && cp <= 0xDFFF)) return 0xFFFD; /* overlong (non-minimal) encoding */
    return cp;
}

size_t utf8Length(const char* s) {
    size_t n = 0;
    while(utf8Next(&s) != 0) n++;
    return n;
}

int fontTextWidth(const PixelFont& font, const char* utf8, int scale) {
    return (int)utf8Length(utf8) * font.width * scale;
}

size_t utf8BytesForChars(const char* s, size_t maxChars) {
    const char* p = s;
    for(size_t i = 0; i < maxChars; i++) {
        const char* before = p;
        if(utf8Next(&p) == 0) { p = before; break; }
    }
    return (size_t)(p - s);
}

size_t utf8Encode(uint32_t cp, char out[5]) {
    size_t n = 0;
    if(cp < 0x80) {
        out[n++] = (char)cp;
    } else if(cp < 0x800) {
        out[n++] = (char)(0xC0 | (cp >> 6));
        out[n++] = (char)(0x80 | (cp & 0x3F));
    } else if(cp < 0x10000) {
        out[n++] = (char)(0xE0 | (cp >> 12));
        out[n++] = (char)(0x80 | ((cp >> 6) & 0x3F));
        out[n++] = (char)(0x80 | (cp & 0x3F));
    } else {
        out[n++] = (char)(0xF0 | (cp >> 18));
        out[n++] = (char)(0x80 | ((cp >> 12) & 0x3F));
        out[n++] = (char)(0x80 | ((cp >> 6) & 0x3F));
        out[n++] = (char)(0x80 | (cp & 0x3F));
    }
    out[n] = '\0';
    return n;
}
