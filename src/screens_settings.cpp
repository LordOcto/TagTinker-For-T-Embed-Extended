/* Reglages : langue, ecran, LED, transmission, avance. */
#include <Arduino.h>
#include <stdio.h>
#include <string.h>

#include "display.h"
#include "i18n.h"
#include "input.h"
#include "ir_tx.h"
#include "leds.h"
#include "screens.h"
#include "settings.h"
#include "tx_engine.h"
#include "ui.h"

namespace {

/* ---- Utilitaires ---- */

void onScreenBrightnessChange() { displayApplyBrightness(); }
void onLedChange() { ledsUpdate(true); }

constexpr const char* kPercent = "%";

/* ---- Options LED : Couleur / Luminosite / Options effet / Retour ---- */

StrId colorNameId(uint8_t idx) { return (StrId)(STR_LED_COLOR_RED + idx); }
StrId effectNameId(uint8_t idx) { return (StrId)(STR_LED_FX_STATIC + idx); }

static_assert(STR_LED_COLOR_CUSTOM == STR_LED_COLOR_RED + kLedColorCustom, "couleurs LED non contigues");
static_assert(STR_LED_FX_BREATHING == STR_LED_FX_STATIC + LED_FX_COUNT - 1, "effets LED non contigus");

void ledColorLabel(int idx, char* out, size_t n) {
    snprintf(out, n, "%s%s", idx == (int)settings().ledColor ? "> " : "  ", tr(colorNameId((uint8_t)idx)));
}

void ledEffectLabel(int idx, char* out, size_t n) {
    snprintf(out, n, "%s%s", idx == (int)settings().ledEffect ? "> " : "  ", tr(effectNameId((uint8_t)idx)));
}

/* Sous-menu de la couleur personnalisee : R, V, B par pas de 5. */
void ledCustomLabel(int idx, char* out, size_t n) {
    const Settings& s = settings();
    switch(idx) {
    case 0: snprintf(out, n, "%s: %u", tr(STR_LED_RED), s.ledR); break;
    case 1: snprintf(out, n, "%s: %u", tr(STR_LED_GREEN), s.ledG); break;
    default: snprintf(out, n, "%s: %u", tr(STR_LED_BLUE), s.ledB); break;
    }
}

void adjustChannel(StrId label, uint8_t* value, uint16_t barColor) {
    AdjustSpec spec = {};
    spec.title = tr(label);
    spec.label = tr(label);
    spec.footer = tr(STR_FOOT_VALUE_STEP5);
    spec.value = value;
    spec.min = 0;
    spec.max = 255;
    spec.step = 5;
    spec.barColor = barColor;
    spec.onChange = onLedChange;
    runAdjust(spec);
}

void screenLedCustom() {
    int sel = 0;
    for(;;) {
        sel = runList(tr(STR_LED_CUSTOM_TITLE), ledCustomLabel, 3, sel, tr(STR_FOOT_ADJUST));
        if(sel < 0) return;
        Settings& s = settings();
        if(sel == 0) adjustChannel(STR_LED_RED, &s.ledR, TFT_RED);
        else if(sel == 1) adjustChannel(STR_LED_GREEN, &s.ledG, TFT_GREEN);
        else adjustChannel(STR_LED_BLUE, &s.ledB, TFT_BLUE);
    }
}

void ledEffectMenuLabel(int idx, char* out, size_t n) {
    const Settings& s = settings();
    if(idx == 0) snprintf(out, n, "%s: %s", tr(STR_LED_PROFILE), tr(effectNameId(s.ledEffect)));
    else snprintf(out, n, "%s: %u/10", tr(STR_LED_SPEED), s.ledSpeed);
}

void screenLedEffectOptions() {
    int sel = 0;
    for(;;) {
        sel = runList(tr(STR_LED_EFFECT_OPTS), ledEffectMenuLabel, 2, sel, tr(STR_FOOT_OPEN));
        if(sel < 0) return;
        Settings& s = settings();
        if(sel == 0) {
            const int choice = runList(tr(STR_LED_PROFILE_TITLE), ledEffectLabel, LED_FX_COUNT, s.ledEffect);
            if(choice >= 0) {
                s.ledEffect = (uint8_t)choice;
                ledsUpdate(true);
                settingsSave();
            }
        } else {
            AdjustSpec spec = {};
            spec.title = tr(STR_LED_SPEED);
            spec.label = tr(STR_LED_SPEED);
            spec.footer = tr(STR_FOOT_SPEED);
            spec.value = &s.ledSpeed;
            spec.min = kLedSpeedMin;
            spec.max = kLedSpeedMax;
            spec.step = 1;
            spec.barColor = COL_SEL;
            spec.onChange = onLedChange;
            runAdjust(spec);
        }
    }
}

enum { LED_MENU_COLOR, LED_MENU_BRIGHTNESS, LED_MENU_EFFECT, LED_MENU_BACK, LED_MENU_COUNT };

void ledOptionLabel(int idx, char* out, size_t n) {
    const Settings& s = settings();
    switch(idx) {
    case LED_MENU_COLOR: snprintf(out, n, "%s: %s", tr(STR_LED_COLOR), tr(colorNameId(s.ledColor))); break;
    case LED_MENU_BRIGHTNESS: snprintf(out, n, "%s: %u%%", tr(STR_LED_BRIGHTNESS), s.ledBrightness); break;
    case LED_MENU_EFFECT: snprintf(out, n, "%s", tr(STR_LED_EFFECT_OPTS)); break;
    default: snprintf(out, n, "%s", tr(STR_BACK)); break;
    }
}

void screenLedOptions() {
    int sel = 0;
    for(;;) {
        sel = runList(tr(STR_SET_LED), ledOptionLabel, LED_MENU_COUNT, sel, tr(STR_FOOT_OPEN_CHANGE));
        if(sel < 0 || sel == LED_MENU_BACK) return;
        Settings& s = settings();
        if(sel == LED_MENU_COLOR) {
            const int choice = runList(tr(STR_LED_COLOR_TITLE), ledColorLabel, kLedColorCount, s.ledColor);
            if(choice >= 0) {
                s.ledColor = (uint8_t)choice;
                ledsUpdate(true);
                settingsSave();
                if(choice == kLedColorCustom) screenLedCustom();
            }
        } else if(sel == LED_MENU_BRIGHTNESS) {
            AdjustSpec spec = {};
            spec.title = tr(STR_LED_BRIGHTNESS);
            spec.label = tr(STR_LED_BRIGHTNESS);
            spec.footer = tr(STR_FOOT_BRIGHTNESS);
            spec.value = &s.ledBrightness;
            spec.min = 0;
            spec.max = 100;
            spec.step = 5;
            spec.suffix = kPercent;
            spec.barColor = COL_SEL;
            spec.onChange = onLedChange;
            runAdjust(spec);
        } else if(sel == LED_MENU_EFFECT) {
            screenLedEffectOptions();
        }
    }
}

/* ---- Langue, luminosite ecran ---- */

void languageLabel(int idx, char* out, size_t n) {
    snprintf(out, n, "%s%s", idx == (int)i18nLanguage() ? "> " : "  ", i18nLanguageName((Lang)idx));
}

void screenLanguage() {
    const int choice = runList(tr(STR_SET_LANGUAGE), languageLabel, (int)Lang::COUNT, (int)i18nLanguage());
    if(choice >= 0) {
        i18nSetLanguage((Lang)choice);
        settingsSave();
    }
}

void screenBrightness() {
    AdjustSpec spec = {};
    spec.title = tr(STR_SET_SCREEN);
    spec.label = tr(STR_SET_SCREEN);
    spec.footer = tr(STR_FOOT_BRIGHTNESS);
    spec.value = &settings().brightness;
    spec.min = 0;
    spec.max = 100;
    spec.step = 5;
    spec.suffix = kPercent;
    spec.barColor = COL_SEL;
    spec.onChange = onScreenBrightnessChange;
    runAdjust(spec);
}

/* ---- Transmission ---- */

void irLedTest() {
    clearScreen(tr(STR_IRT_TITLE));
    tft.setTextDatum(TL_DATUM);
    tft.setTextColor(COL_FG, COL_BG);
    tft.drawString(tr(STR_IRT_1), 8, 36, 2);
    tft.drawString(tr(STR_IRT_2), 8, 58, 2);
    tft.drawString(tr(STR_IRT_3), 8, 80, 2);
    drawFooter(tr(STR_FOOT_PRESS_STOP));
    waitButtonRelease();
    txResetCancel();

    if(!ir_init()) {
        showMessage(tr(STR_IRT_TITLE), COL_ERR, tr(STR_ERR_IR_INIT));
        return;
    }
    uint8_t pattern[24];
    memset(pattern, 0x1B, sizeof(pattern)); /* 0x1B = symboles 3,2,1,0 */
    const uint32_t t0 = millis();
    while(!encoderButtonDown() && (millis() - t0) < 6000U) {
        if(!ir_transmit(pattern, sizeof(pattern), 20, 1, txStopRequested)) break;
    }
    ir_deinit();
    waitButtonRelease();
    showMessage(tr(STR_IRT_TITLE), COL_OK, tr(STR_IRT_DONE), tr(STR_IRT_DONE_2), tr(STR_IRT_DONE_3));
}

enum { TXS_REPEATS, TXS_COMPRESSION, TXS_IR_TEST, TXS_BACK, TXS_COUNT };

void txSettingLabel(int idx, char* out, size_t n) {
    const Settings& s = settings();
    switch(idx) {
    case TXS_REPEATS: snprintf(out, n, "%s: x%u", tr(STR_TXS_REPEATS), s.dataRepeats); break;
    case TXS_COMPRESSION: {
        static const StrId names[CMP_COUNT] = {STR_TXS_CMP_AUTO, STR_TXS_CMP_RAW, STR_TXS_CMP_RLE};
        snprintf(out, n, "%s: %s", tr(STR_TXS_COMPRESSION), tr(names[s.compression]));
        break;
    }
    case TXS_IR_TEST: snprintf(out, n, "%s", tr(STR_TXS_IR_TEST)); break;
    default: snprintf(out, n, "%s", tr(STR_BACK)); break;
    }
}

void screenTransmissionSettings() {
    int sel = 0;
    for(;;) {
        sel = runList(tr(STR_SET_TX), txSettingLabel, TXS_COUNT, sel, tr(STR_FOOT_CHANGE_RUN));
        if(sel < 0 || sel == TXS_BACK) return;
        Settings& s = settings();
        switch(sel) {
        case TXS_REPEATS: s.dataRepeats = (s.dataRepeats >= kRepeatsMax) ? kRepeatsMin : s.dataRepeats + 1; break;
        case TXS_COMPRESSION: s.compression = (s.compression + 1) % CMP_COUNT; break;
        case TXS_IR_TEST: irLedTest(); break;
        }
        settingsSave();
    }
}

/* ---- Avance ---- */

enum { ADV_ENCODER, ADV_ROTATION, ADV_KEYBOARD, ADV_BACK, ADV_COUNT };

void advancedLabel(int idx, char* out, size_t n) {
    const Settings& s = settings();
    switch(idx) {
    case ADV_ENCODER:
        snprintf(out, n, "%s: %s", tr(STR_ADV_ENCODER), tr(s.encInvert ? STR_ADV_REVERSED : STR_ADV_NORMAL));
        break;
    case ADV_ROTATION: snprintf(out, n, "%s: %u", tr(STR_ADV_ROTATION), s.rotation); break;
    case ADV_KEYBOARD: snprintf(out, n, "%s: %s", tr(STR_ADV_KEYBOARD), s.keyboardLayout ? "QWERTY" : "AZERTY"); break;
    default: snprintf(out, n, "%s", tr(STR_BACK)); break;
    }
}

void screenAdvanced() {
    int sel = 0;
    for(;;) {
        sel = runList(tr(STR_SET_ADVANCED), advancedLabel, ADV_COUNT, sel, tr(STR_FOOT_CHANGE));
        if(sel < 0 || sel == ADV_BACK) return;
        Settings& s = settings();
        if(sel == ADV_ENCODER) {
            s.encInvert = s.encInvert ? 0 : 1;
        } else if(sel == ADV_ROTATION) {
            s.rotation = (s.rotation == 3) ? 1 : 3;
            displayApplyRotation();
        } else if(sel == ADV_KEYBOARD) {
            s.keyboardLayout = s.keyboardLayout ? 0 : 1;
        }
        settingsSave();
    }
}

/* ---- Menu Reglages ---- */

enum { SET_LANGUAGE, SET_SCREEN, SET_LED, SET_TX, SET_ADVANCED, SET_BACK, SET_COUNT };

void settingsLabel(int idx, char* out, size_t n) {
    const Settings& s = settings();
    switch(idx) {
    case SET_LANGUAGE: snprintf(out, n, "%s: %s", tr(STR_SET_LANGUAGE), i18nLanguageName(i18nLanguage())); break;
    case SET_SCREEN: snprintf(out, n, "%s: %u%%", tr(STR_SET_SCREEN), s.brightness); break;
    case SET_LED: snprintf(out, n, "%s", tr(STR_SET_LED)); break;
    case SET_TX: snprintf(out, n, "%s", tr(STR_SET_TX)); break;
    case SET_ADVANCED: snprintf(out, n, "%s", tr(STR_SET_ADVANCED)); break;
    default: snprintf(out, n, "%s", tr(STR_BACK)); break;
    }
}

}  // namespace

void screenSettings() {
    int sel = 0;
    for(;;) {
        sel = runList(tr(STR_MENU_SETTINGS), settingsLabel, SET_COUNT, sel, tr(STR_FOOT_OPEN_CHANGE));
        if(sel < 0 || sel == SET_BACK) return;
        switch(sel) {
        case SET_LANGUAGE: screenLanguage(); break;
        case SET_SCREEN: screenBrightness(); break;
        case SET_LED: screenLedOptions(); break;
        case SET_TX: screenTransmissionSettings(); break;
        case SET_ADVANCED: screenAdvanced(); break;
        }
    }
}
