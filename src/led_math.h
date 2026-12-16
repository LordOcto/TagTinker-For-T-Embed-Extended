/* LED effect computations without hardware dependency (testable on PC). */
#pragma once

#include <stdint.h>

namespace ledmath {

struct Scan {
    int head;  /* position of the bright dot */
    int dir;   /* direction of the trail relative to the head: -1 or +1 */
};

/*
 * Back-and-forth sweep over n LEDs: 0,1,..,n-1,n-2,..,1, then starts again.
 * step = step counter (time / interval). The end points are not doubled.
 */
inline Scan scanner(int n, uint32_t step) {
    const int cycle = (n > 1) ? 2 * (n - 1) : 1;
    const int p = (int)(step % (uint32_t)cycle);
    const bool forward = p < n;
    Scan s;
    s.head = forward ? p : cycle - p;
    s.dir = forward ? -1 : 1; /* the trail is on the side it comes from */
    return s;
}

/* Number of lit LEDs (0..n) for a current/total progress. */
inline int barLit(uint64_t current, uint64_t total, int n) {
    if(total == 0) return 0;
    const uint64_t v = current * (uint64_t)n / total;
    return v > (uint64_t)n ? n : (int)v;
}

/* Wait blink: off during the first half period, then on, etc. */
inline bool blinkOn(uint32_t elapsedMs, uint32_t halfPeriodMs) {
    return ((elapsedMs / halfPeriodMs) % 2U) == 1U;
}

/* End pulses: on during the first half period, then off, etc. */
inline bool pulseOn(uint32_t elapsedMs, uint32_t halfPeriodMs) {
    return ((elapsedMs / halfPeriodMs) % 2U) == 0U;
}

/* Duration of one effect step in ms for a speed 1..10 (237 ms .. 30 ms). */
inline uint16_t stepIntervalMs(uint8_t speed) {
    return (uint16_t)(260U - (speed * 23U));
}

}  // namespace ledmath
