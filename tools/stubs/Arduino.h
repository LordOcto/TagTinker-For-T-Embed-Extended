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
using std::min; using std::max;
void pinMode(int, int); void digitalWrite(int, int); int digitalRead(int);
uint32_t millis(); void delay(uint32_t); void delayMicroseconds(uint32_t);
void ledcSetup(int, int, int); void ledcAttachPin(int, int); void ledcWrite(int, int);
