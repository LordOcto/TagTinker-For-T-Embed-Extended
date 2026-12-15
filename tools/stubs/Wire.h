#pragma once
#include <stdint.h>
#include <stddef.h>
struct TwoWire {
    bool begin(int, int) { return true; } void setClock(uint32_t) {} void setTimeOut(uint16_t) {}
    void beginTransmission(uint8_t) {} uint8_t endTransmission(bool = true) { return 0; }
    size_t write(uint8_t) { return 1; }
    uint8_t requestFrom(uint8_t, uint8_t, uint8_t) { return 0; }
    int read() { return 0; }
};
extern TwoWire Wire;
