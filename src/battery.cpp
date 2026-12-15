#include "battery.h"

#include <Arduino.h>
#include <Wire.h>

#include "battery_calc.h"
#include "board_pins.h"

namespace {

constexpr uint32_t kPollIntervalMs = 5000;

/* Registres de commande standard du BQ27220 (16 bits, little-endian). */
constexpr uint8_t kGaugeVoltage = 0x08; /* mV */
constexpr uint8_t kGaugeCurrent = 0x0C; /* mA signe, negatif = decharge */
constexpr uint8_t kGaugeSoc = 0x2C;     /* etat de charge, % */
/* Registre d'etat du systeme du BQ25896. */
constexpr uint8_t kChargerStatus = 0x0B;

bool g_gauge = false;
bool g_charger = false;
bool g_polledOnce = false;
uint32_t g_lastPoll = 0;
BatteryInfo g_info;

bool present(uint8_t addr) {
    Wire.beginTransmission(addr);
    return Wire.endTransmission() == 0;
}

bool readReg(uint8_t addr, uint8_t reg, uint8_t* out, uint8_t len) {
    Wire.beginTransmission(addr);
    Wire.write(reg);
    if(Wire.endTransmission(false) != 0) return false;
    if(Wire.requestFrom(addr, len, (uint8_t)1) != len) return false;
    for(uint8_t i = 0; i < len; i++) out[i] = (uint8_t)Wire.read();
    return true;
}

bool readU16(uint8_t addr, uint8_t reg, uint16_t* out) {
    uint8_t b[2];
    if(!readReg(addr, reg, b, 2)) return false;
    *out = (uint16_t)(b[0] | (b[1] << 8));
    return true;
}

bool sameDisplay(const BatteryInfo& a, const BatteryInfo& b) {
    return a.hasLevel == b.hasLevel && a.percent == b.percent && a.charging == b.charging;
}

}  // namespace

void batteryInit() {
    Wire.begin(BOARD_I2C_SDA, BOARD_I2C_SCL);
    Wire.setClock(400000);
    Wire.setTimeOut(20);
    g_gauge = present(BOARD_I2C_ADDR_BQ27220);
    g_charger = present(BOARD_I2C_ADDR_BQ25896);
}

bool batteryUpdate() {
    const uint32_t now = millis();
    if(g_polledOnce && (now - g_lastPoll) < kPollIntervalMs) return false;
    g_polledOnce = true;
    g_lastPoll = now;
    if(!g_gauge && !g_charger) return false;

    BatteryInfo next;

    if(g_gauge) {
        uint16_t mv = 0, soc = 0, curRaw = 0;
        const bool okV = readU16(BOARD_I2C_ADDR_BQ27220, kGaugeVoltage, &mv);
        const bool okS = readU16(BOARD_I2C_ADDR_BQ27220, kGaugeSoc, &soc);
        if(okV && batteryVoltagePlausible(mv)) {
            next.millivolts = mv;
            next.hasLevel = true;
            /* % de la jauge s'il est coherent, sinon estimation par la tension. */
            next.percent = (okS && soc <= 100U) ? (uint8_t)soc : batteryPercentFromMv(mv);
        }
        if(!g_charger && readU16(BOARD_I2C_ADDR_BQ27220, kGaugeCurrent, &curRaw)) {
            next.charging = ((int16_t)curRaw) > 30; /* sans chargeur lisible : courant entrant */
        }
    }

    if(g_charger) {
        uint8_t reg = 0;
        if(readReg(BOARD_I2C_ADDR_BQ25896, kChargerStatus, &reg, 1)) {
            const ChargerStatus st = batteryDecodeCharger(reg);
            next.powerGood = st.powerGood;
            next.charging = st.charging;
        }
    }

    const bool changed = !sameDisplay(g_info, next);
    g_info = next;
    return changed;
}

const BatteryInfo& batteryInfo() {
    return g_info;
}
