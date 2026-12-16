#include "services.h"

#include "battery.h"
#include "display.h"
#include "leds.h"

void servicesTick() {
    ledsUpdate();
    if(batteryUpdate()) drawBatteryBadge(); /* redraws only if the display changes */
}
