#pragma once
struct RotaryEncoder {
    enum class LatchMode { TWO03, FOUR3 };
    RotaryEncoder(int, int, LatchMode) {}
    void tick() {} long getPosition() { return 0; }
};
