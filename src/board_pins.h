/*
 * LilyGo T-Embed CC1101 - pinout.
 * Source: official Xinyuan-LilyGO/T-Embed-CC1101 repository ("Pins" section).
 */
#pragma once

#define BOARD_PWR_EN 15 /* shared power rail: CC1101, WS2812 and audio amplifier */
#define BOARD_RGB_LED 14 /* data line of the 8 WS2812 LEDs (GRB order) */
#define BOARD_RGB_LED_COUNT 8

/* Infrared */
#define BOARD_IR_TX 2 /* "BOARD_IR_EN" in LilyGo's code: output to the IR LED */
#define BOARD_IR_RX 1

/* Side "Back" key (BOARD_USER_KEY in LilyGo's code) */
#define BOARD_USER_KEY 6

/* Rotary encoder */
#define ENCODER_INA 4
#define ENCODER_INB 5
#define ENCODER_KEY 0

/* Shared SPI bus: screen, SD card, CC1101 */
#define BOARD_SPI_SCK  11
#define BOARD_SPI_MOSI 9
#define BOARD_SPI_MISO 10

#define BOARD_SD_CS   13
#define BOARD_LORA_CS 12 /* CC1101: must stay disabled (HIGH) */
#define DISPLAY_CS    41
#define DISPLAY_BL    21

/* I2C bus: BQ27220 battery gauge, BQ25896 charger (and optional PN532) */
#define BOARD_I2C_SDA 8
#define BOARD_I2C_SCL 18
#define BOARD_I2C_ADDR_BQ27220 0x55 /* gauge: voltage, %, current */
#define BOARD_I2C_ADDR_BQ25896 0x6B /* charger: charge state */
