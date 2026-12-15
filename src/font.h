/*
 * Police pixel (bitmap) : tables de glyphes + decodage UTF-8 + mesure. Logique pure, testable
 * sur PC. Le dessin sur l'ecran est dans text.h.
 *
 * Polices : Spleen (BSD-2), generees par tools/gen_font.py. Police a chasse fixe : la largeur d'un
 * texte est exactement nombre_de_caracteres x largeur_de_cellule (pas de crenage).
 * Jeu de caracteres : Latin-1 imprimable (U+0020-U+007E et U+00A0-U+00FF).
 */
#pragma once

#include <stddef.h>
#include <stdint.h>

constexpr int kFontGlyphCount = 95 + 96; /* 32-126 puis 160-255 */

struct PixelFont {
    uint8_t width;
    uint8_t height;
    const uint8_t* glyphs; /* kFontGlyphCount glyphes de 'height' octets ; bit de poids fort = pixel de gauche */
};

extern const PixelFont kFont6x12; /* pieds de page, petits textes : 53 colonnes */
extern const PixelFont kFont8x16; /* corps de l'interface : 40 colonnes */

/* true si le point de code existe dans la police. */
bool fontHasGlyph(uint32_t codepoint);

/* Glyphe du point de code ; le glyphe '?' si absent. Jamais NULL. */
const uint8_t* fontGlyph(const PixelFont& font, uint32_t codepoint);

/* Decode un caractere UTF-8 et avance *s. Sequence invalide -> U+FFFD. Fin de chaine -> 0. */
uint32_t utf8Next(const char** s);

/* Nombre de caracteres (points de code) d'une chaine UTF-8. */
size_t utf8Length(const char* s);

/* Largeur en pixels du texte (scale = agrandissement entier). */
int fontTextWidth(const PixelFont& font, const char* utf8, int scale = 1);

/* Ecrit le point de code en UTF-8 dans out (5 octets minimum, termine par NUL). Retourne la longueur. */
size_t utf8Encode(uint32_t codepoint, char out[5]);

/* Octets d'une chaine UTF-8 couvrant au plus maxChars caracteres. */
size_t utf8BytesForChars(const char* s, size_t maxChars);
