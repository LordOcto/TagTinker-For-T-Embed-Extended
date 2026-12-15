#include "battery_calc.h"

namespace {
struct Point { uint16_t mv; uint8_t pct; };
/* Courbe de decharge typique d'un Li-ion 1S, au repos. */
const Point kCurve[] = {{3300, 0},  {3500, 5},  {3600, 15}, {3700, 35}, {3800, 55},
                        {3900, 70}, {4000, 82}, {4100, 92}, {4200, 100}};
constexpr int kCurveLen = sizeof(kCurve) / sizeof(kCurve[0]);
}  // namespace

uint8_t batteryPercentFromMv(uint16_t mv) {
    if(mv <= kCurve[0].mv) return 0;
    if(mv >= kCurve[kCurveLen - 1].mv) return 100;
    for(int i = 1; i < kCurveLen; ++i) {
        if(mv <= kCurve[i].mv) {
            const uint32_t span = kCurve[i].mv - kCurve[i - 1].mv;
            const uint32_t gain = (uint32_t)(kCurve[i].pct - kCurve[i - 1].pct) * (mv - kCurve[i - 1].mv);
            return (uint8_t)(kCurve[i - 1].pct + (gain + span / 2U) / span);
        }
    }
    return 100;
}

bool batteryVoltagePlausible(uint16_t mv) {
    return mv >= 2500U && mv <= 4600U;
}

ChargerStatus batteryDecodeCharger(uint8_t reg0b) {
    const uint8_t chrgStat = (reg0b >> 3) & 0x03U; /* 0 arret, 1 pre-charge, 2 rapide, 3 terminee */
    ChargerStatus s;
    s.powerGood = ((reg0b >> 2) & 1U) != 0U;
    s.charging = (chrgStat == 1U || chrgStat == 2U);
    s.done = (chrgStat == 3U);
    return s;
}
