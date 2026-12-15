/*
 * Dessin de texte en police pixel (voir font.h) sur l'ecran.
 * Opaque : chaque glyphe est dessine avec sa couleur de fond (pas de transparence).
 */
#pragma once

#include <stdint.h>

#include "font.h"

enum class Align : uint8_t { Left, Center, Right };

/*
 * Dessine texte (UTF-8) avec y = bord haut du texte.
 *   x        : bord gauche, centre ou bord droit selon align
 *   scale    : agrandissement entier (1, 2, 3...)
 *   maxWidth : si > 0, tronque le texte pour qu'il ne depasse pas cette largeur (pixels)
 * Retourne la largeur dessinee en pixels.
 */
int drawText(const PixelFont& font, const char* text, int x, int y, uint16_t fg, uint16_t bg,
             int scale = 1, Align align = Align::Left, int maxWidth = 0);
