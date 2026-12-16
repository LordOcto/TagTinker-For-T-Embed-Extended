/* Built-in WS2812 RGB LEDs (GPIO14, 8 pixels): effects, send animation, preview. */
#pragma once

#include <stdbool.h>
#include <stddef.h>

void ledsInit();

/* Animates the LEDs. force = true: redraw immediately (after a setting change). */
void ledsUpdate(bool force = false);

/* ---- Preview in the menus ---- */

/* Lights all LEDs with the send animation color (while on == true). */
void ledsPreviewLoading(bool on);

/* ---- Animation during a send ----
 * Sequence: LEDs off -> blink (wake-up) -> bar that fills during the send
 * -> 3 pulses at the end. No effect if the animation is disabled or the brightness is 0 %. */
void ledsActivityStart();                           /* turns the LEDs off, starts the blink */
void ledsActivityBlink();                           /* wake-up / parameters phase */
void ledsActivityBar(size_t current, size_t total); /* data phase: n LEDs lit out of 8 */
void ledsActivityTick();                            /* call often: keeps the blink running */
void ledsActivityFinish();                          /* send succeeded: 3 pulses then the normal effect */
void ledsActivityStop();                            /* cancelled / failed: immediate return to the normal effect */
bool ledsActivityBusy();                            /* animation (including the pulses) in progress */
