#pragma once
#include "Arduino.h"
struct CHSV { uint8_t h, s, v; CHSV(uint8_t H, uint8_t S, uint8_t V) : h(H), s(S), v(V) {} };
struct CRGB {
    uint8_t r = 0, g = 0, b = 0;
    CRGB() {} CRGB(uint8_t R, uint8_t G, uint8_t B) : r(R), g(G), b(B) {}
    CRGB(uint32_t c) : r(c >> 16), g(c >> 8), b(c) {} CRGB(const CHSV&) {}
    CRGB& operator=(const CHSV&) { return *this; }
    CRGB& nscale8(uint8_t) { return *this; } CRGB& nscale8_video(uint8_t) { return *this; }
    enum { Red = 0xFF0000, Green = 0x00FF00, Blue = 0x0000FF, Cyan = 0x00FFFF, Magenta = 0xFF00FF,
           Yellow = 0xFFFF00, White = 0xFFFFFF, Orange = 0xFF8000, Purple = 0x800080, Black = 0 };
};
struct WS2812B {}; enum { GRB = 1 };
struct FastLEDClass {
    void clear() {} void show() {} bool wait(uint32_t) { return true; } void setBrightness(uint8_t) {} void setDither(int) {}
    template <typename T, int P, int O> void addLeds(CRGB*, int) {}
};
extern FastLEDClass FastLED;
inline void fill_solid(CRGB* p, int n, CRGB c) { for(int i = 0; i < n; i++) p[i] = c; }
inline uint8_t beatsin8(uint8_t, uint8_t, uint8_t) { return 0; }
