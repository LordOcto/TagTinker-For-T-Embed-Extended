#include "services.h"

#include "battery.h"
#include "display.h"
#include "leds.h"

void servicesTick() {
    ledsUpdate();
    if(batteryUpdate()) drawBatteryBadge(); /* ne redessine que si l'affichage change */
}
