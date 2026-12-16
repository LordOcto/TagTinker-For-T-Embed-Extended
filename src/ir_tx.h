/*
 * IR transmitter for ESL tags (PP4, ~1.25 MHz carrier).
 * ESP32-S3 port (RMT peripheral) of the TagTinker IR engine.
 */
#pragma once

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

typedef bool (*ir_stop_cb_t)(void);

/* Configures the RMT and the carrier on the IR pin. */
bool ir_init(void);
void ir_deinit(void);

/*
 * Sends an already built frame (with CRC).
 * repeats: number of repetitions in addition to the initial send (as on Flipper).
 * gap_units: pause between repetitions, in units of 500 us.
 * should_stop: called between two repetitions, may be NULL.
 * Returns false if cancelled or on error.
 */
bool ir_transmit(
    const uint8_t* data, size_t len, uint16_t repeats, uint8_t gap_units, ir_stop_cb_t should_stop);
