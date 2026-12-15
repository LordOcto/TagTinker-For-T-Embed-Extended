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

/* Animation d'envoi */
enum class Phase : uint8_t { Blink, Bar, Pulses };
constexpr uint32_t kBlinkHalfMs = 150; /* clignotement : 150 ms eteint / 150 ms allume */
constexpr uint32_t kPulseHalfMs = 150; /* 3 pulsations = 3 x (150 ms allume + 150 ms eteint) */
constexpr uint32_t kPulsesTotalMs = 6 * kPulseHalfMs;
bool g_active = false;
Phase g_phase = Phase::Blink;
uint32_t g_phaseStart = 0;
bool g_shownOn = false;
int g_litCount = -1;
bool g_previewLoading = false;

CRGB colorOf(uint8_t index, uint8_t r, uint8_t g, uint8_t b) {
    if(index == kLedColorCustom) return CRGB(r, g, b);
    return kPresets[index < kLedColorPresets ? index : 0];
}

CRGB selectedColor() {
    const Settings& s = settings();
    return colorOf(s.ledColor, s.ledR, s.ledG, s.ledB);
}

CRGB loadingColor() {
    const Settings& s = settings();
    return colorOf(s.ledLoadColor, s.ledLoadR, s.ledLoadG, s.ledLoadB);
}

bool loadingAvailable() {
    const Settings& s = settings();
    return g_ready && s.ledLoadEnabled && s.ledBrightness > 0;
}

void applyBrightness() {
    FastLED.setBrightness((uint8_t)(((uint16_t)settings().ledBrightness * 255U + 50U) / 100U));
}

/*
 * FastLED 3.10 (pilote RMT4) lance l'affichage en arriere-plan : show() rend la main avant la
 * fin du transfert. L'emetteur IR ecrit dans des blocs memoire RMT qui chevauchent ceux de
 * FastLED : une rafale IR lancee pendant un transfert LED corrompt les pixels (quelques LED,
 * couleurs aleatoires). Pendant l'animation d'envoi on attend donc la fin du transfert, en
 * borne (20 ms) pour ne jamais bloquer l'envoi.
 */
void showAndWait() {
    FastLED.show();
    FastLED.wait(20);
}

void showSolid(const CRGB& c) {
    fill_solid(g_leds, N, c);
    showAndWait();
}

/* Pulsations de fin : retourne true tant qu'elles durent. */
bool pulsesStep() {
    const uint32_t t = millis() - g_phaseStart;
    if(t >= kPulsesTotalMs) {
        g_active = false;
        return false;
    }
    const bool on = ledmath::pulseOn(t, kPulseHalfMs);
    if(on != g_shownOn || g_litCount != -2) {
        g_shownOn = on;
        g_litCount = -2; /* marqueur : etat pulsation deja affiche */
        applyBrightness();
        showSolid(on ? loadingColor() : CRGB(CRGB::Black));
    }
    return true;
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

    if(g_active) {
        /* Pendant l'envoi seul l'animation dessine ; les pulsations de fin vivent ici. */
        if(g_phase != Phase::Pulses || pulsesStep()) return;
        force = true; /* les pulsations viennent de se terminer : on redessine l'effet normal */
    }
    if(g_previewLoading) {
        if(!force) return; /* l'image reste affichee : on ne redessine que sur changement */
        if(settings().ledBrightness == 0) {
            if(g_lit || force) { FastLED.clear(); FastLED.show(); g_lit = false; }
            return;
        }
        applyBrightness();
        showSolid(loadingColor());
        g_lit = true;
        return;
    }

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

    applyBrightness();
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

/* ---- Apercu ---- */

void ledsPreviewLoading(bool on) {
    g_previewLoading = on;
    ledsUpdate(true);
}

/* ---- Animation d'envoi ---- */

void ledsActivityStart() {
    if(!loadingAvailable()) return;
    g_active = true;
    g_phase = Phase::Blink;
    g_phaseStart = millis();
    g_shownOn = false;
    g_litCount = -1;
    applyBrightness();
    FastLED.clear(); /* toutes les LED eteintes */
    showAndWait();
}

void ledsActivityTick() {
    if(!g_active || g_phase != Phase::Blink) return;
    /* Eteint d'abord, puis allume : on ne redessine que sur changement d'etat. */
    const bool on = ledmath::blinkOn(millis() - g_phaseStart, kBlinkHalfMs);
    if(on == g_shownOn) return;
    g_shownOn = on;
    showSolid(on ? loadingColor() : CRGB(CRGB::Black));
}

void ledsActivityBlink() {
    if(!g_active) return;
    if(g_phase != Phase::Blink) {
        g_phase = Phase::Blink;
        g_phaseStart = millis();
        g_shownOn = false;
    }
    ledsActivityTick();
}

void ledsActivityBar(size_t current, size_t total) {
    if(!g_active || g_phase == Phase::Pulses) return;
    g_phase = Phase::Bar;
    const int clamped = ledmath::barLit(current, total, N);
    if(clamped == g_litCount) return; /* rien n'a change : pas de redessin */
    g_litCount = clamped;
    const CRGB c = loadingColor();
    for(uint8_t i = 0; i < N; i++) g_leds[i] = (i < clamped) ? c : CRGB(CRGB::Black);
    showAndWait();
}

void ledsActivityFinish() {
    if(!g_active) return;
    g_phase = Phase::Pulses;
    g_phaseStart = millis();
    g_shownOn = false;
    g_litCount = -1;
    pulsesStep(); /* premier affichage immediat ; la suite est animee par ledsUpdate() */
}

void ledsActivityStop() {
    if(!g_active) return;
    g_active = false;
    ledsUpdate(true);
}

bool ledsActivityBusy() {
    return g_active;
}
