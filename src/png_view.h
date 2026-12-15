/* Affichage plein ecran d'un PNG de la carte SD (maquettes d'interface 320x170). */
#pragma once

#include "i18n.h"

/*
 * Decode et affiche le PNG, centre sur l'ecran, sans rien ajouter par-dessus. L'ecran doit avoir
 * ete efface par l'appelant. Retourne STR_NONE ou le message d'erreur (PNG invalide, entrelace,
 * 16 bits, plus grand que l'ecran, memoire...).
 * Transparence : composee sur fond noir. Couleurs : converties en RVB565 (65 536 couleurs).
 */
StrId pngShowFile(const char* path);
