#include "leds.h"

#include <Arduino.h>
#include <FastLED.h>

#include "board_pins.h"
#include "led_math.h"
#include "settings.h"

namespace {

constexpr uint8_t N = BOARD_RGB_LED_COUNT;

const CRGB kPresets[kLedColorPresets] = {CRGB::Red,    CRGB::Green,  CRGB::Blue,
                                         CRGB::Cyan,   CRGB::Magenta, CRGB::Yellow,
                                         CRGB::White,  CRGB::Orange, CRGB::Purple};

CRGB g_leds[N];
bool g_ready = false;
bool g_lit = true; /* vrai = au moins une LED a ete allumee depuis le dernier effacement */
uint32_t g_lastUpdate = 0;

CRGB selectedColor() {
    const Settings& s = settings();
    if(s.ledColor == kLedColorCustom) return CRGB(s.ledR, s.ledG, s.ledB);
    return kPresets[s.ledColor < kLedColorPresets ? s.ledColor : 0];
}

void scaleAll(uint8_t v) {
    for(uint8_t i = 0; i < N; i++) g_leds[i].nscale8_video(v);
}

}  // namespace

void ledsInit() {
    FastLED.addLeds<WS2812B, BOARD_RGB_LED, GRB>(g_leds, N);
    FastLED.setDither(false);
    g_ready = true;
    ledsUpdate(true);
}

void ledsUpdate(bool force) {
    if(!g_ready) return;
    const Settings& s = settings();
    const uint32_t now = millis();
    const uint16_t interval = ledmath::stepIntervalMs(s.ledSpeed);
    const uint32_t minGap = (interval / 8U) < 12U ? 12U : (interval / 8U);
    if(!force && (now - g_lastUpdate) < minGap) return;
    g_lastUpdate = now;

    if(s.ledBrightness == 0) { /* 0 % = LED eteintes */
        if(force || g_lit) {
            FastLED.clear();
            FastLED.show();
            g_lit = false;
        }
        return;
    }

    FastLED.setBrightness((uint8_t)(((uint16_t)s.ledBrightness * 255U + 50U) / 100U));
    const uint8_t phase = (uint8_t)(now / interval);
    const CRGB color = selectedColor();

    switch(s.ledEffect) {
    case LED_FX_RAINBOW:
        for(uint8_t i = 0; i < N; i++) g_leds[i] = CHSV((uint8_t)(phase * 3U + i * 32U), 255, 255);
        break;
    case LED_FX_PULSE:
        fill_solid(g_leds, N, color);
        scaleAll(beatsin8((uint8_t)(4U + s.ledSpeed * 3U), 35, 255));
        break;
    case LED_FX_COMET: {
        fill_solid(g_leds, N, CRGB::Black);
        const uint8_t head = phase % N;
        g_leds[head] = color;
        g_leds[(head + N - 1) % N] = color;
        g_leds[(head + N - 2) % N] = color;
        g_leds[(head + N - 1) % N].nscale8(90);
        g_leds[(head + N - 2) % N].nscale8(25);
        break;
    }
    case LED_FX_SCANNER: {
        /* Un point fait l'aller-retour sur la barre, avec une traine derriere lui. */
        fill_solid(g_leds, N, CRGB::Black);
        const ledmath::Scan sc = ledmath::scanner(N, now / interval);
        g_leds[sc.head] = color;
        for(int t = 1; t <= 2; t++) {
            const int idx = sc.head + sc.dir * t;
            if(idx >= 0 && idx < N) {
                CRGB c = color;
                c.nscale8(t == 1 ? 90 : 25);
                g_leds[idx] = c;
            }
        }
        break;
    }
    case LED_FX_BREATHING:
        fill_solid(g_leds, N, color);
        scaleAll(beatsin8((uint8_t)(3U + s.ledSpeed * 2U), 10, 255));
        break;
    default: /* LED_FX_STATIC */
        fill_solid(g_leds, N, color);
        break;
    }
    FastLED.show();
    g_lit = true;
}
