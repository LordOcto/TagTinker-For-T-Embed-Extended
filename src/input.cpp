#include "input.h"

#include <Arduino.h>
#include <RotaryEncoder.h>

#include "board_pins.h"
#include "settings.h"

namespace {
RotaryEncoder encoder(ENCODER_INA, ENCODER_INB, RotaryEncoder::LatchMode::TWO03);
void (*g_idleHook)() = nullptr;
int g_backIdle = HIGH;
}  // namespace

void inputInit() {
    pinMode(ENCODER_KEY, INPUT_PULLUP);
    pinMode(BOARD_USER_KEY, INPUT_PULLUP);
    delay(50);
    g_backIdle = digitalRead(BOARD_USER_KEY);
}

void inputSetIdleHook(void (*hook)()) {
    g_idleHook = hook;
}

bool encoderButtonDown() {
    return digitalRead(ENCODER_KEY) == LOW;
}

bool backKeyHeld() {
    return digitalRead(BOARD_USER_KEY) != g_backIdle;
}

Ev pollEvent() {
    if(g_idleHook) g_idleHook();

    static long lastPos = 0;
    static bool down = false;
    static bool longSent = false;
    static uint32_t t0 = 0;

    encoder.tick();
    const long p = encoder.getPosition();
    if(p != lastPos) {
        bool cw = p > lastPos;
        lastPos += cw ? 1 : -1;
        if(settings().encInvert) cw = !cw;
        return cw ? EV_CW : EV_CCW;
    }

    const bool pressed = encoderButtonDown();
    if(pressed && !down) {
        down = true;
        longSent = false;
        t0 = millis();
    } else if(pressed && down) {
        if(!longSent && (millis() - t0) > 600) {
            longSent = true;
            return EV_LONG;
        }
    } else if(!pressed && down) {
        down = false;
        if(!longSent && (millis() - t0) > 30) return EV_CLICK;
    }
    return EV_NONE;
}

Ev waitEvent() {
    for(;;) {
        const Ev e = pollEvent();
        if(e != EV_NONE) return e;
        delay(1);
    }
}

void waitButtonRelease() {
    while(encoderButtonDown()) delay(10);
    delay(30);
}
