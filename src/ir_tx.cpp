/*
 * IR transmitter - port of the TagTinker engine (Flipper Zero) to the ESP32-S3.
 *
 * On Flipper: TIM1 generates a 64 MHz / 51 = ~1.255 MHz carrier and the
 * symbol timing is done by counting CPU cycles.
 * Here: the RMT peripheral generates the carrier (1.25 MHz) and clocks the
 * symbols in hardware, without a critical section.
 *
 * PP4 encoding: 2 bits per symbol. Each symbol = a carrier burst
 * (~40.3 us) followed by a silence whose duration encodes the symbol value.
 * Original durations (cycles at 64 MHz): burst 2581, silences 3871 / 15483 /
 * 7741 / 11612 for symbols 0 / 1 / 2 / 3.
 * The RMT runs at 10 MHz (tick = 0.1 us):
 *   burst   = 2581  / 64 MHz = 40.33 us  -> 403 ticks
 *   silence = 3871  / 64 MHz = 60.48 us  -> 605 ticks
 *             15483 / 64 MHz = 241.9 us  -> 2419 ticks
 *             7741  / 64 MHz = 120.95 us -> 1210 ticks
 *             11612 / 64 MHz = 181.44 us -> 1814 ticks
 */

#include "ir_tx.h"
#include "tagtinker_proto.h"
#include "board_pins.h"

#include <Arduino.h>
#include <string.h>
#include "driver/rmt.h"

#define IR_RMT_CHANNEL RMT_CHANNEL_1 /* RMT_CHANNEL_0 is reserved for FastLED's WS2812 output */
#define IR_RMT_CLK_DIV 8 /* 80 MHz / 8 = 10 MHz */
#define IR_CARRIER_HZ  1250000
#define IR_MAX_FRAME   TAGTINKER_MAX_FRAME_SIZE /* real frames are <= 34 bytes; limit shared with the protocol */

static const uint16_t BURST_TICKS = 403;
static const uint16_t GAP_TICKS[4] = {605, 2419, 1210, 1814};
static const uint16_t TAIL_TICKS = 20;

static bool s_ready = false;
/* 4 symbols per byte + 1 final burst */
static rmt_item32_t s_items[IR_MAX_FRAME * 4 + 1];

bool ir_init(void) {
    if(s_ready) return true;

    rmt_config_t cfg;
    memset(&cfg, 0, sizeof(cfg));
    cfg.rmt_mode = RMT_MODE_TX;
    cfg.channel = IR_RMT_CHANNEL;
    cfg.gpio_num = (gpio_num_t)BOARD_IR_TX;
    cfg.clk_div = IR_RMT_CLK_DIV;
    cfg.mem_block_num = 4;
    cfg.tx_config.carrier_en = true;
    cfg.tx_config.carrier_freq_hz = IR_CARRIER_HZ;
    cfg.tx_config.carrier_duty_percent = 50;
    cfg.tx_config.carrier_level = RMT_CARRIER_LEVEL_HIGH;
    cfg.tx_config.idle_output_en = true;
    cfg.tx_config.idle_level = RMT_IDLE_LEVEL_LOW;
    cfg.tx_config.loop_en = false;

    if(rmt_config(&cfg) != ESP_OK) return false;
    if(rmt_driver_install(cfg.channel, 0, 0) != ESP_OK) return false;

    s_ready = true;
    return true;
}

void ir_deinit(void) {
    if(!s_ready) return;
    rmt_driver_uninstall(IR_RMT_CHANNEL);
    s_ready = false;
    gpio_reset_pin((gpio_num_t)BOARD_IR_TX); /* detaches the pin from the RMT */
    pinMode(BOARD_IR_TX, OUTPUT);
    digitalWrite(BOARD_IR_TX, LOW);
}

static size_t build_items(const uint8_t* data, size_t len) {
    size_t n = 0;
    for(size_t i = 0; i < len; i++) {
        uint8_t b = data[i];
        for(int sym = 0; sym < 4; sym++) {
            uint8_t s = b & 0x03;
            b >>= 2;
            s_items[n].level0 = 1;
            s_items[n].duration0 = BURST_TICKS;
            s_items[n].level1 = 0;
            s_items[n].duration1 = GAP_TICKS[s];
            n++;
        }
    }
    /* closing burst, then back to idle */
    s_items[n].level0 = 1;
    s_items[n].duration0 = BURST_TICKS;
    s_items[n].level1 = 0;
    s_items[n].duration1 = TAIL_TICKS;
    n++;
    return n;
}

bool ir_transmit(
    const uint8_t* data, size_t len, uint16_t repeats, uint8_t gap_units, ir_stop_cb_t should_stop) {
    if(!s_ready) return false;
    if(!data || len == 0 || len > IR_MAX_FRAME) return false;

    size_t n = build_items(data, len);

    for(uint32_t rep = 0; rep <= repeats; rep++) {
        if(should_stop && should_stop()) return false;

        if(rmt_write_items(IR_RMT_CHANNEL, s_items, (int)n, true) != ESP_OK) return false;

        if(rep < repeats) {
            if(gap_units > 0) delayMicroseconds((uint32_t)gap_units * 500U);
            /* yields to the system from time to time (watchdog) */
            if((rep % 5U) == 4U) delay(1);
        }
    }
    return true;
}
