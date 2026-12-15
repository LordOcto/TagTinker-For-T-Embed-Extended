/* Calculs batterie sans acces materiel (testables sur PC). */
#pragma once

#include <stdint.h>

/* Estimation grossiere du niveau d'un accu Li-ion 1S a partir de sa tension (mV), 0..100. */
uint8_t batteryPercentFromMv(uint16_t millivolts);

/* Tension plausible pour un accu Li-ion 1S (filtre les lectures erronees du bus I2C). */
bool batteryVoltagePlausible(uint16_t millivolts);

struct ChargerStatus {
    bool powerGood;  /* une alimentation externe valide est presente */
    bool charging;   /* pre-charge ou charge rapide */
    bool done;       /* charge terminee */
};

/* Decode le registre REG0B du BQ25896 (etat du systeme). */
ChargerStatus batteryDecodeCharger(uint8_t reg0b);
