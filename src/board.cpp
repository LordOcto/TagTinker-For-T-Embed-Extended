#include "board.h"

#include <Arduino.h>

#include "board_pins.h"

void boardInit() {
    /* Peripheral power + shared SPI bus: chip selects idle. */
    pinMode(BOARD_PWR_EN, OUTPUT);
    digitalWrite(BOARD_PWR_EN, HIGH);
    pinMode(BOARD_SD_CS, OUTPUT);
    digitalWrite(BOARD_SD_CS, HIGH);
    pinMode(BOARD_LORA_CS, OUTPUT);
    digitalWrite(BOARD_LORA_CS, HIGH);
    pinMode(DISPLAY_CS, OUTPUT);
    digitalWrite(DISPLAY_CS, HIGH);
    pinMode(DISPLAY_BL, OUTPUT);
    digitalWrite(DISPLAY_BL, HIGH);

    /* The IR pin stays idle as long as nothing is transmitted. */
    pinMode(BOARD_IR_TX, OUTPUT);
    digitalWrite(BOARD_IR_TX, LOW);
}
