#include "settings.h"

#include "i18n.h"
#include "config_store.h"
#include "nvs_store.h"

Settings& settings() {
    static Settings instance;
    return instance;
}

void settingsLoad() {
    Preferences& p = nvs();
    Settings& s = settings();

    s.dataRepeats = p.getUChar("rep", s.dataRepeats);
    s.compression = p.getUChar("cmp", s.compression);
    s.encInvert = p.getUChar("inv", s.encInvert);
    s.rotation = p.getUChar("rot", s.rotation);
    s.brightness = p.getUChar("bri", s.brightness);
    if(p.isKey("ledcol2")) {
        s.ledColor = p.getUChar("ledcol2", s.ledColor);
    } else {
        s.ledColor = settingsMigrateLedColor(p.getUChar("ledcol", 0)); /* V1.4.1 -> V1.4.2 */
    }
    s.ledBrightness = p.getUChar("ledbri", s.ledBrightness);
    s.ledEffect = p.getUChar("ledeff", s.ledEffect);
    s.ledSpeed = p.getUChar("ledspd", s.ledSpeed);
    s.ledR = p.getUChar("ledr", s.ledR);
    s.ledG = p.getUChar("ledg", s.ledG);
    s.ledB = p.getUChar("ledb", s.ledB);
    s.keyboardLayout = p.getUChar("kbd", s.keyboardLayout);
    s.ledLoadEnabled = p.getUChar("ldon", s.ledLoadEnabled);
    s.ledLoadColor = p.getUChar("ldcol", s.ledLoadColor);
    s.ledLoadR = p.getUChar("ldr", s.ledLoadR);
    s.ledLoadG = p.getUChar("ldg", s.ledLoadG);
    s.ledLoadB = p.getUChar("ldb", s.ledLoadB);
    settingsSanitize(s);

    const uint8_t lang = p.getUChar("lang", (uint8_t)Lang::EN);
    i18nSetLanguage(lang < (uint8_t)Lang::COUNT ? (Lang)lang : Lang::EN); /* unknown value -> English */
}

void settingsSave() {
    Preferences& p = nvs();
    const Settings& s = settings();
    p.putUChar("rep", s.dataRepeats);
    p.putUChar("cmp", s.compression);
    p.putUChar("inv", s.encInvert);
    p.putUChar("rot", s.rotation);
    p.putUChar("bri", s.brightness);
    p.putUChar("ledcol2", s.ledColor);
    p.putUChar("ledbri", s.ledBrightness);
    p.putUChar("ledeff", s.ledEffect);
    p.putUChar("ledspd", s.ledSpeed);
    p.putUChar("ledr", s.ledR);
    p.putUChar("ledg", s.ledG);
    p.putUChar("ledb", s.ledB);
    p.putUChar("kbd", s.keyboardLayout);
    p.putUChar("ldon", s.ledLoadEnabled);
    p.putUChar("ldcol", s.ledLoadColor);
    p.putUChar("ldr", s.ledLoadR);
    p.putUChar("ldg", s.ledLoadG);
    p.putUChar("ldb", s.ledLoadB);
    p.putUChar("lang", (uint8_t)i18nLanguage());
    configMirror(); /* the config file on the SD card always reflects the real state */
}
