/* Reglages : langue, ecran, LED, transmission, avance. */
#include <Arduino.h>
#include <stdio.h>
#include <string.h>

#include "config_store.h"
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

/* ---- Options LED ---- */

StrId colorNameId(uint8_t idx) { return (StrId)(STR_LED_COLOR_RED + idx); }
StrId effectNameId(uint8_t idx) { return (StrId)(STR_LED_FX_STATIC + idx); }

static_assert(STR_LED_COLOR_CUSTOM == STR_LED_COLOR_RED + kLedColorCustom, "couleurs LED non contigues");
static_assert(STR_LED_FX_BREATHING == STR_LED_FX_STATIC + LED_FX_COUNT - 1, "effets LED non contigus");

/* Reglage d'un canal R/V/B par pas de 5, apercu en direct via apply(). */
void adjustChannel(StrId label, uint8_t* value, uint16_t barColor, void (*apply)()) {
    AdjustSpec spec = {};
    spec.title = tr(label);
    spec.label = tr(label);
    spec.footer = tr(STR_FOOT_VALUE_STEP5);
    spec.value = value;
    spec.min = 0;
    spec.max = 255;
    spec.step = 5;
    spec.barColor = barColor;
    spec.onChange = apply;
    runAdjust(spec);
}

/* Cible d'un selecteur de couleur : la couleur principale ou celle de l'animation d'envoi. */
struct ColorTarget {
    uint8_t* index;
    uint8_t* r;
    uint8_t* g;
    uint8_t* b;
    void (*apply)(); /* montre la couleur sur les LED */
};

const ColorTarget* g_colorTarget = nullptr; /* contexte des rappels de liste (pas de parametre utilisateur) */
uint8_t g_committed = 0;                    /* valeur enregistree : repere "> " de la liste */

void customLabel(int idx, char* out, size_t n) {
    const ColorTarget& t = *g_colorTarget;
    switch(idx) {
    case 0: snprintf(out, n, "%s: %u", tr(STR_LED_RED), *t.r); break;
    case 1: snprintf(out, n, "%s: %u", tr(STR_LED_GREEN), *t.g); break;
    default: snprintf(out, n, "%s: %u", tr(STR_LED_BLUE), *t.b); break;
    }
}

/* Sous-menu "Personnalisee" : R, V, B par pas de 5. */
void screenCustomColor(const ColorTarget& t) {
    const ColorTarget* saved = g_colorTarget;
    g_colorTarget = &t;
    int sel = 0;
    for(;;) {
        sel = runList(tr(STR_LED_CUSTOM_TITLE), customLabel, 3, sel, tr(STR_FOOT_ADJUST));
        if(sel < 0) break;
        if(sel == 0) adjustChannel(STR_LED_RED, t.r, TFT_RED, t.apply);
        else if(sel == 1) adjustChannel(STR_LED_GREEN, t.g, TFT_GREEN, t.apply);
        else adjustChannel(STR_LED_BLUE, t.b, TFT_BLUE, t.apply);
    }
    g_colorTarget = saved;
}

void colorPickLabel(int idx, char* out, size_t n) {
    snprintf(out, n, "%s%s", idx == (int)g_committed ? "> " : "  ", tr(colorNameId((uint8_t)idx)));
}

void colorPickPreview(int idx) {
    *g_colorTarget->index = (uint8_t)idx;
    g_colorTarget->apply();
}

/* Liste de couleurs avec apercu en direct sur les LED. Appui long : annule et restaure. */
void pickColor(const ColorTarget& t) {
    const uint8_t original = *t.index;
    g_colorTarget = &t;
    g_committed = original;
    const int choice = runList(tr(STR_LED_COLOR_TITLE), colorPickLabel, kLedColorCount, original, nullptr,
                               colorPickPreview);
    if(choice < 0) {
        *t.index = original;
        t.apply();
        g_colorTarget = nullptr;
        return;
    }
    *t.index = (uint8_t)choice;
    t.apply();
    settingsSave();
    if(choice == kLedColorCustom) screenCustomColor(t);
    g_colorTarget = nullptr;
}

void applyMainColor() { ledsUpdate(true); }
void applyLoadingColor() { ledsPreviewLoading(true); }

void pickMainColor() {
    Settings& s = settings();
    const ColorTarget t = {&s.ledColor, &s.ledR, &s.ledG, &s.ledB, applyMainColor};
    pickColor(t);
}

/* ---- Options effet : Profil (apercu en direct) + Vitesse ---- */

void effectPickLabel(int idx, char* out, size_t n) {
    snprintf(out, n, "%s%s", idx == (int)g_committed ? "> " : "  ", tr(effectNameId((uint8_t)idx)));
}

void effectPickPreview(int idx) {
    settings().ledEffect = (uint8_t)idx;
    ledsUpdate(true);
}

void pickEffect() {
    Settings& s = settings();
    const uint8_t original = s.ledEffect;
    g_committed = original;
    const int choice = runList(tr(STR_LED_PROFILE_TITLE), effectPickLabel, LED_FX_COUNT, original, nullptr,
                               effectPickPreview);
    s.ledEffect = (choice < 0) ? original : (uint8_t)choice;
    ledsUpdate(true);
    if(choice >= 0) settingsSave();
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
        if(sel == 0) {
            pickEffect();
        } else {
            AdjustSpec spec = {};
            spec.title = tr(STR_LED_SPEED);
            spec.label = tr(STR_LED_SPEED);
            spec.footer = tr(STR_FOOT_SPEED);
            spec.value = &settings().ledSpeed;
            spec.min = kLedSpeedMin;
            spec.max = kLedSpeedMax;
            spec.step = 1;
            spec.barColor = COL_SEL;
            spec.onChange = onLedChange;
            runAdjust(spec);
        }
    }
}

/* ---- Chargement LED : animation pendant l'envoi ---- */

enum { LOAD_ANIM, LOAD_COLOR, LOAD_TEST, LOAD_BACK, LOAD_COUNT };

void loadingLabel(int idx, char* out, size_t n) {
    const Settings& s = settings();
    switch(idx) {
    case LOAD_ANIM: snprintf(out, n, "%s: %s", tr(STR_LOAD_ANIM), tr(s.ledLoadEnabled ? STR_ON : STR_OFF)); break;
    case LOAD_COLOR: snprintf(out, n, "%s: %s", tr(STR_LED_COLOR), tr(colorNameId(s.ledLoadColor))); break;
    case LOAD_TEST: snprintf(out, n, "%s", tr(STR_LOAD_TEST)); break;
    default: snprintf(out, n, "%s", tr(STR_BACK)); break;
    }
}

/* Deroule l'animation complete (reveil, barre, pulsations) sans rien envoyer. */
void previewLoadingAnimation() {
    ledsActivityStart();
    if(!ledsActivityBusy()) return; /* animation desactivee ou luminosite a 0 % */
    const uint32_t t0 = millis();
    while(millis() - t0 < 1200U) { /* reveil : clignotement */
        ledsActivityBlink();
        delay(10);
    }
    for(int i = 0; i <= 8; i++) { /* envoi : la barre se remplit */
        ledsActivityBar((size_t)i, 8);
        delay(250);
    }
    ledsActivityFinish(); /* fin : 3 pulsations */
    while(ledsActivityBusy()) {
        ledsUpdate();
        delay(10);
    }
}

void screenLedLoading() {
    int sel = 0;
    for(;;) {
        sel = runList(tr(STR_LED_LOADING), loadingLabel, LOAD_COUNT, sel, tr(STR_FOOT_CHANGE_RUN));
        if(sel < 0 || sel == LOAD_BACK) return;
        Settings& s = settings();
        if(sel == LOAD_ANIM) {
            s.ledLoadEnabled = s.ledLoadEnabled ? 0 : 1;
            settingsSave();
        } else if(sel == LOAD_COLOR) {
            const ColorTarget t = {&s.ledLoadColor, &s.ledLoadR, &s.ledLoadG, &s.ledLoadB, applyLoadingColor};
            pickColor(t);
            ledsPreviewLoading(false); /* fin de l'apercu : retour a l'effet normal */
        } else if(sel == LOAD_TEST) {
            previewLoadingAnimation();
        }
    }
}

/* ---- Menu Options LED ---- */

enum { LED_MENU_COLOR, LED_MENU_BRIGHTNESS, LED_MENU_EFFECT, LED_MENU_LOADING, LED_MENU_BACK, LED_MENU_COUNT };

void ledOptionLabel(int idx, char* out, size_t n) {
    const Settings& s = settings();
    switch(idx) {
    case LED_MENU_COLOR: snprintf(out, n, "%s: %s", tr(STR_LED_COLOR), tr(colorNameId(s.ledColor))); break;
    case LED_MENU_BRIGHTNESS: snprintf(out, n, "%s: %u%%", tr(STR_LED_BRIGHTNESS), s.ledBrightness); break;
    case LED_MENU_EFFECT: snprintf(out, n, "%s", tr(STR_LED_EFFECT_OPTS)); break;
    case LED_MENU_LOADING: snprintf(out, n, "%s", tr(STR_LED_LOADING)); break;
    default: snprintf(out, n, "%s", tr(STR_BACK)); break;
    }
}

void screenLedOptions() {
    int sel = 0;
    for(;;) {
        sel = runList(tr(STR_SET_LED), ledOptionLabel, LED_MENU_COUNT, sel, tr(STR_FOOT_OPEN_CHANGE));
        if(sel < 0 || sel == LED_MENU_BACK) return;
        if(sel == LED_MENU_COLOR) {
            pickMainColor();
        } else if(sel == LED_MENU_BRIGHTNESS) {
            AdjustSpec spec = {};
            spec.title = tr(STR_LED_BRIGHTNESS);
            spec.label = tr(STR_LED_BRIGHTNESS);
            spec.footer = tr(STR_FOOT_BRIGHTNESS);
            spec.value = &settings().ledBrightness;
            spec.min = 0;
            spec.max = 100;
            spec.step = 5;
            spec.suffix = kPercent;
            spec.barColor = COL_SEL;
            spec.onChange = onLedChange;
            runAdjust(spec);
        } else if(sel == LED_MENU_EFFECT) {
            screenLedEffectOptions();
        } else if(sel == LED_MENU_LOADING) {
            screenLedLoading();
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

/* ---- Fichier de configuration (carte SD) ---- */

enum { CFG_EXPORT, CFG_IMPORT, CFG_BACK, CFG_COUNT };

void configLabel(int idx, char* out, size_t n) {
    static const StrId ids[CFG_COUNT] = {STR_CFG_EXPORT, STR_CFG_IMPORT, STR_BACK};
    snprintf(out, n, "%s", tr(ids[idx]));
}

/* Message d'erreur commun a l'export et a l'import. */
void showConfigError(ConfigIo status) {
    switch(status) {
    case ConfigIo::NoSd:
        showMessage(tr(STR_SD_TITLE), COL_ERR, tr(STR_SD_NOT_FOUND), tr(STR_SD_USE_FAT32));
        break;
    case ConfigIo::NotFound:
        showMessage(tr(STR_CFG_MENU), COL_WARN, tr(STR_CFG_NOT_FOUND), CONFIG_PATH);
        break;
    case ConfigIo::TooBig: showMessage(tr(STR_CFG_MENU), COL_ERR, tr(STR_CFG_TOO_BIG)); break;
    case ConfigIo::NotConfig: showMessage(tr(STR_CFG_MENU), COL_ERR, tr(STR_CFG_NOT_CONFIG)); break;
    case ConfigIo::NoMemory: showMessage(tr(STR_CFG_MENU), COL_ERR, tr(STR_ERR_MEMORY)); break;
    default: showMessage(tr(STR_CFG_MENU), COL_ERR, tr(STR_CFG_WRITE_FAIL)); break;
    }
}

void doExport() {
    const ConfigIo st = configExport();
    if(st == ConfigIo::Ok) showMessage(tr(STR_CFG_EXPORT), COL_OK, tr(STR_CFG_EXPORT_OK), CONFIG_PATH);
    else showConfigError(st);
}

void doImport() {
    /* L'import remplace les reglages et profils : confirmation obligatoire. */
    clearScreen(tr(STR_CFG_IMPORT));
    tft.setTextDatum(TL_DATUM);
    tft.setTextColor(COL_WARN, COL_BG);
    tft.drawString(tr(STR_CFG_IMPORT_ASK1), 8, 36, 2);
    tft.setTextColor(COL_FG, COL_BG);
    tft.drawString(tr(STR_CFG_IMPORT_ASK2), 8, 60, 2);
    tft.drawString(tr(STR_CFG_IMPORT_ASK3), 8, 82, 2);
    drawFooter(tr(STR_FOOT_IMPORT));
    for(;;) {
        const Ev e = waitEvent();
        if(e == EV_LONG) return;
        if(e == EV_CLICK) break;
    }

    ConfigResult r;
    const ConfigIo st = configImport(&r);
    if(st != ConfigIo::Ok) {
        showConfigError(st);
        return;
    }
    char counts[40], ignored[40];
    snprintf(counts, sizeof(counts), tr(STR_CFG_IMPORT_COUNTS), (unsigned)r.applied, (unsigned)r.profiles);
    snprintf(ignored, sizeof(ignored), tr(STR_CFG_IGNORED), (unsigned)r.ignored);
    showMessage(tr(STR_CFG_IMPORT), COL_OK, tr(STR_CFG_IMPORT_OK), counts, r.ignored ? ignored : nullptr);
}

void screenConfigFile() {
    int sel = 0;
    for(;;) {
        sel = runList(tr(STR_CFG_MENU), configLabel, CFG_COUNT, sel, tr(STR_FOOT_OPEN));
        if(sel < 0 || sel == CFG_BACK) return;
        if(sel == CFG_EXPORT) doExport();
        else doImport();
    }
}

/* ---- Menu Reglages ---- */

enum { SET_LANGUAGE, SET_SCREEN, SET_LED, SET_TX, SET_ADVANCED, SET_CONFIG, SET_BACK, SET_COUNT };

void settingsLabel(int idx, char* out, size_t n) {
    const Settings& s = settings();
    switch(idx) {
    case SET_LANGUAGE: snprintf(out, n, "%s: %s", tr(STR_SET_LANGUAGE), i18nLanguageName(i18nLanguage())); break;
    case SET_SCREEN: snprintf(out, n, "%s: %u%%", tr(STR_SET_SCREEN), s.brightness); break;
    case SET_LED: snprintf(out, n, "%s", tr(STR_SET_LED)); break;
    case SET_TX: snprintf(out, n, "%s", tr(STR_SET_TX)); break;
    case SET_ADVANCED: snprintf(out, n, "%s", tr(STR_SET_ADVANCED)); break;
    case SET_CONFIG: snprintf(out, n, "%s", tr(STR_CFG_MENU)); break;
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
        case SET_CONFIG: screenConfigFile(); break;
        }
    }
}
