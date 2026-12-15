#include "settings.h"

void settingsSanitize(Settings& s) {
    if(s.dataRepeats < kRepeatsMin || s.dataRepeats > kRepeatsMax) s.dataRepeats = 2;
    if(s.compression >= CMP_COUNT) s.compression = CMP_AUTO;
    if(s.encInvert > 1) s.encInvert = 0;
    if(s.rotation != 1 && s.rotation != 3) s.rotation = 3;
    if(s.brightness > 100) s.brightness = 100;
    if(s.ledColor >= kLedColorCount) s.ledColor = 0;
    if(s.ledBrightness > 100) s.ledBrightness = 35;
    if(s.ledEffect >= LED_FX_COUNT) s.ledEffect = LED_FX_STATIC;
    if(s.ledSpeed < kLedSpeedMin || s.ledSpeed > kLedSpeedMax) s.ledSpeed = 5;
    if(s.keyboardLayout > 1) s.keyboardLayout = 0;
    if(s.ledLoadEnabled > 1) s.ledLoadEnabled = 1;
    if(s.ledLoadColor >= kLedColorCount) s.ledLoadColor = 1;
}

uint8_t settingsMigrateLedColor(uint8_t legacyIndex) {
    if(legacyIndex == 10) return kLedColorCustom;
    if(legacyIndex == 9) return 0;
    return legacyIndex;
}
