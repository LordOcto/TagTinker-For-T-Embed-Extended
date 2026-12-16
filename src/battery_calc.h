/* Battery computations without hardware access (testable on PC). */
#pragma once

#include <stdint.h>

/* Rough 1S Li-ion level estimate from its voltage (mV), 0..100. */
uint8_t batteryPercentFromMv(uint16_t millivolts);

/* Plausible voltage for a 1S Li-ion cell (filters wrong I2C bus readings). */
bool batteryVoltagePlausible(uint16_t millivolts);

struct ChargerStatus {
    bool powerGood;  /* a valid external power supply is present */
    bool charging;   /* pre-charge or fast charge */
    bool done;       /* charge done */
};

/* Decodes the BQ25896 REG0B register (system status). */
ChargerStatus batteryDecodeCharger(uint8_t reg0b);
