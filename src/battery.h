/*
 * Battery: BQ27220 gauge (voltage, %) and BQ25896 charger (charge state) read over I2C.
 * Read-only: nothing is ever written to the chip registers.
 * If the chips do not answer, hasLevel stays false and nothing is displayed.
 */
#pragma once

#include <stdint.h>

struct BatteryInfo {
    bool hasLevel = false;  /* a reliable level is available */
    uint8_t percent = 0;    /* 0..100 */
    uint16_t millivolts = 0;
    bool charging = false;
    bool powerGood = false; /* external power (USB) present */
};

/* Detects the chips on the I2C bus. Call once at startup. */
void batteryInit();

/*
 * Refreshes the measurements at most every 5 s. Returns true if what is displayed
 * (percentage, charging, availability) changed since the last call.
 */
bool batteryUpdate();

const BatteryInfo& batteryInfo();
