/* Maquette minimale de l'API Arduino : sert uniquement a verifier la syntaxe sur PC. */
#pragma once
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <algorithm>
#define HIGH 1
#define LOW 0
#define INPUT_PULLUP 2
#define OUTPUT 1
#define FILE_READ "r"
#define FILE_WRITE "w"
#define PROGMEM
#define memcpy_P memcpy
#define strlen_P strlen
#define pgm_read_byte(a) (*(const uint8_t*)(a))
#define pgm_read_word(a) (*(const uint16_t*)(a))
#define pgm_read_dword(a) (*(const uint32_t*)(a))
using std::min; using std::max;
void pinMode(int, int); void digitalWrite(int, int); int digitalRead(int);
uint32_t millis(); void delay(uint32_t); void delayMicroseconds(uint32_t);
void ledcSetup(int, int, int); void ledcAttachPin(int, int); void ledcWrite(int, int);
