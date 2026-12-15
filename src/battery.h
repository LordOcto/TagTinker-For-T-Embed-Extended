/*
 * Batterie : jauge BQ27220 (tension, %) et chargeur BQ25896 (etat de charge) lus en I2C.
 * Lecture seule : aucune ecriture dans les registres des circuits.
 * Si les circuits ne repondent pas, hasLevel reste a false et rien n'est affiche.
 */
#pragma once

#include <stdint.h>

struct BatteryInfo {
    bool hasLevel = false;  /* un niveau fiable est disponible */
    uint8_t percent = 0;    /* 0..100 */
    uint16_t millivolts = 0;
    bool charging = false;
    bool powerGood = false; /* alimentation externe (USB) presente */
};

/* Detecte les circuits sur le bus I2C. A appeler une fois au demarrage. */
void batteryInit();

/*
 * Met a jour les mesures au plus toutes les 5 s. Retourne true si ce qui est affiche
 * (pourcentage, charge, disponibilite) a change depuis le dernier appel.
 */
bool batteryUpdate();

const BatteryInfo& batteryInfo();
