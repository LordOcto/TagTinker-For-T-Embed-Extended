/* Calculs d'effets LED sans dependance materielle (testables sur PC). */
#pragma once

#include <stdint.h>

namespace ledmath {

struct Scan {
    int head;  /* position du point lumineux */
    int dir;   /* direction de la traine par rapport a la tete : -1 ou +1 */
};

/*
 * Balayage aller-retour sur n LED : 0,1,..,n-1,n-2,..,1, puis recommence.
 * step = compteur de pas (temps / intervalle). Les extremites ne sont pas doublees.
 */
inline Scan scanner(int n, uint32_t step) {
    const int cycle = (n > 1) ? 2 * (n - 1) : 1;
    const int p = (int)(step % (uint32_t)cycle);
    const bool forward = p < n;
    Scan s;
    s.head = forward ? p : cycle - p;
    s.dir = forward ? -1 : 1; /* la traine est du cote d'ou il vient */
    return s;
}

/* Nombre de LED allumees (0..n) pour une progression current/total. */
inline int barLit(uint64_t current, uint64_t total, int n) {
    if(total == 0) return 0;
    const uint64_t v = current * (uint64_t)n / total;
    return v > (uint64_t)n ? n : (int)v;
}

/* Clignotement d'attente : eteint pendant la premiere demi-periode, puis allume, etc. */
inline bool blinkOn(uint32_t elapsedMs, uint32_t halfPeriodMs) {
    return ((elapsedMs / halfPeriodMs) % 2U) == 1U;
}

/* Pulsations de fin : allume pendant la premiere demi-periode, puis eteint, etc. */
inline bool pulseOn(uint32_t elapsedMs, uint32_t halfPeriodMs) {
    return ((elapsedMs / halfPeriodMs) % 2U) == 0U;
}

/* Intervalle d'un pas d'effet en ms pour une vitesse 1..10 (237 ms .. 30 ms). */
inline uint16_t stepIntervalMs(uint8_t speed) {
    return (uint16_t)(260U - (speed * 23U));
}

}  // namespace ledmath
