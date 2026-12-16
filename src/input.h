/* Inputs: rotary wheel (encoder), centre button and side "Back" key. */
#pragma once

#include <stdint.h>

enum Ev : uint8_t { EV_NONE, EV_CW, EV_CCW, EV_CLICK, EV_LONG };

/* Configures the pins and reads the idle state of the Back key (do not hold it at boot). */
void inputInit();

/* Function called at every poll (LED animations, battery...). */
void inputSetIdleHook(void (*hook)());

Ev pollEvent();
Ev waitEvent();

bool encoderButtonDown();
/* Side key GPIO6 held. Works whether the button pulls the pin high or low. */
bool backKeyHeld();
void waitButtonRelease();
