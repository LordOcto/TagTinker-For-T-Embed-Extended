#pragma once
#include "SPI.h"
#include "Arduino.h"
#include <stddef.h>
#include <stdint.h>
struct File {
    operator bool() const { return true; }
    bool isDirectory() { return false; }
    File openNextFile() { return File(); }
    const char* name() { return ""; }
    void close() {}
    bool seek(uint32_t) { return true; }
    size_t read(uint8_t*, size_t n) { return n; }
    size_t size() { return 0; }
    size_t write(const uint8_t*, size_t n) { return n; }
};
struct SDClass {
    bool begin(int, SPIClass&, int) { return true; }
    bool mkdir(const char*) { return true; }
    bool exists(const char*) { return true; }
    File open(const char*, const char* = "r") { return File(); }
};
extern SDClass SD;
