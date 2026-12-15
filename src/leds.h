/* LED RGB WS2812 integrees (GPIO14, 8 pixels) : effets, animation d'envoi, apercu. */
#pragma once

#include <stdbool.h>
#include <stddef.h>

void ledsInit();

/* Anime les LED. force = true : redessine immediatement (apres un changement de reglage). */
void ledsUpdate(bool force = false);

/* ---- Apercu dans les menus ---- */

/* Allume toutes les LED avec la couleur de l'animation d'envoi (tant que on == true). */
void ledsPreviewLoading(bool on);

/* ---- Animation pendant l'envoi ----
 * Deroulement : LED eteintes -> clignotement (reveil) -> barre qui se remplit pendant l'envoi
 * -> 3 pulsations a la fin. Sans effet si l'animation est desactivee ou la luminosite a 0 %. */
void ledsActivityStart();                           /* eteint les LED, demarre le clignotement */
void ledsActivityBlink();                           /* phase reveil / parametres */
void ledsActivityBar(size_t current, size_t total); /* phase donnees : n LED allumees sur 8 */
void ledsActivityTick();                            /* a appeler souvent : fait vivre le clignotement */
void ledsActivityFinish();                          /* envoi reussi : 3 pulsations puis effet normal */
void ledsActivityStop();                            /* annule / echec : retour immediat a l'effet normal */
bool ledsActivityBusy();                            /* animation (dont les pulsations) en cours */
