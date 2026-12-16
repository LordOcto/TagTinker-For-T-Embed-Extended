/*
 * Persistent user settings (model + validation, no Arduino dependency).
 * NVS access is in settings_store.cpp.
 */
#pragma once

#include <stdint.h>

enum LedEffect : uint8_t {
    LED_FX_STATIC = 0,
    LED_FX_RAINBOW,
    LED_FX_PULSE,
    LED_FX_COMET,
    LED_FX_SCANNER,
    LED_FX_BREATHING,
    LED_FX_COUNT
};

enum CompressionSetting : uint8_t { CMP_AUTO = 0, CMP_RAW, CMP_RLE, CMP_COUNT };

constexpr uint8_t kLedColorPresets = 9;                /* preset colors: indices 0..8 */
constexpr uint8_t kLedColorCustom = kLedColorPresets;  /* 9 = custom color */
constexpr uint8_t kLedColorCount = kLedColorPresets + 1;

constexpr uint8_t kRepeatsMin = 1, kRepeatsMax = 10;
constexpr uint8_t kLedSpeedMin = 1, kLedSpeedMax = 10;

struct Settings {
    uint8_t dataRepeats = 2;           /* repetitions of the data frames: 1..10 */
    uint8_t compression = CMP_AUTO;    /* CompressionSetting */
    uint8_t encInvert = 0;             /* 0 normal, 1 inverted */
    uint8_t rotation = 3;              /* 1 or 3 */
    uint8_t brightness = 100;          /* user screen level: 0..100 % */
    uint8_t ledColor = 0;              /* 0..8 presets, 9 = custom */
    uint8_t ledBrightness = 35;        /* 0..100 % (0 = LEDs off) */
    uint8_t ledEffect = LED_FX_STATIC; /* LedEffect */
    uint8_t ledSpeed = 5;              /* 1..10 */
    uint8_t ledR = 255, ledG = 80, ledB = 0; /* custom color */
    uint8_t keyboardLayout = 0;        /* 0 AZERTY, 1 QWERTY */
    /* LED animation during a send: blink (wake-up), progress bar, 3 pulses */
    uint8_t ledLoadEnabled = 1;        /* 0/1 */
    uint8_t ledLoadColor = 1;          /* same numbering as ledColor; 1 = green */
    uint8_t ledLoadR = 0, ledLoadG = 255, ledLoadB = 0; /* custom color of the animation */
};

/* Brings every field back into its valid range (corrupted NVS values, etc.). */
void settingsSanitize(Settings& s);

/*
 * Migration of the LED color index from V1.4.1 to the current numbering:
 * the old 9 ("fixed Rainbow", removed) becomes 0 (red), the old 10 (custom) becomes 9.
 */
uint8_t settingsMigrateLedColor(uint8_t legacyIndex);

/* Single instance, loaded by settingsLoad(). */
Settings& settings();
void settingsLoad();
void settingsSave();
