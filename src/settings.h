/*
 * Reglages utilisateur persistants (modele + validation, sans dependance Arduino).
 * L'acces NVS est dans settings_store.cpp.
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

constexpr uint8_t kLedColorPresets = 9;                /* couleurs predefinies : indices 0..8 */
constexpr uint8_t kLedColorCustom = kLedColorPresets;  /* 9 = couleur personnalisee */
constexpr uint8_t kLedColorCount = kLedColorPresets + 1;

constexpr uint8_t kRepeatsMin = 1, kRepeatsMax = 10;
constexpr uint8_t kLedSpeedMin = 1, kLedSpeedMax = 10;

struct Settings {
    uint8_t dataRepeats = 2;           /* repetitions des trames de donnees : 1..10 */
    uint8_t compression = CMP_AUTO;    /* CompressionSetting */
    uint8_t encInvert = 0;             /* 0 normal, 1 inverse */
    uint8_t rotation = 3;              /* 1 ou 3 */
    uint8_t brightness = 100;          /* niveau utilisateur ecran : 0..100 % */
    uint8_t ledColor = 0;              /* 0..8 predefinies, 9 = personnalisee */
    uint8_t ledBrightness = 35;        /* 0..100 % (0 = LED eteintes) */
    uint8_t ledEffect = LED_FX_STATIC; /* LedEffect */
    uint8_t ledSpeed = 5;              /* 1..10 */
    uint8_t ledR = 255, ledG = 80, ledB = 0; /* couleur personnalisee */
    uint8_t keyboardLayout = 0;        /* 0 AZERTY, 1 QWERTY */
    /* Animation LED pendant l'envoi : clignote (reveil), barre de progression, 3 pulsations */
    uint8_t ledLoadEnabled = 1;        /* 0/1 */
    uint8_t ledLoadColor = 1;          /* meme numerotation que ledColor ; 1 = vert */
    uint8_t ledLoadR = 0, ledLoadG = 255, ledLoadB = 0; /* couleur personnalisee de l'animation */
};

/* Ramene chaque champ dans sa plage valide (valeurs corrompues en NVS, etc.). */
void settingsSanitize(Settings& s);

/*
 * Migration de l'index de couleur LED de la V1.4.1 vers la numerotation actuelle :
 * l'ancien 9 ("Rainbow fixe", supprime) devient 0 (rouge), l'ancien 10 (perso) devient 9.
 */
uint8_t settingsMigrateLedColor(uint8_t legacyIndex);

/* Instance unique, chargee par settingsLoad(). */
Settings& settings();
void settingsLoad();
void settingsSave();
