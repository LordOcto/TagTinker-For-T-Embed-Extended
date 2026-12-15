/* Entrees : molette (encodeur), bouton central et touche laterale "Back". */
#pragma once

#include <stdint.h>

enum Ev : uint8_t { EV_NONE, EV_CW, EV_CCW, EV_CLICK, EV_LONG };

/* Configure les broches et lit l'etat de repos de la touche Back (ne pas la tenir au demarrage). */
void inputInit();

/* Fonction appelee a chaque interrogation (animations LED, batterie...). */
void inputSetIdleHook(void (*hook)());

Ev pollEvent();
Ev waitEvent();

bool encoderButtonDown();
/* Touche laterale GPIO6 maintenue. Fonctionne que le bouton tire la broche vers le haut ou le bas. */
bool backKeyHeld();
void waitButtonRelease();
