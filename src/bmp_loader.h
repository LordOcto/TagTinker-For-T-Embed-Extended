/* Lecture d'un BMP sur la carte SD vers des plans de pixels compacts (1 bit par pixel). */
#pragma once

#include <SD.h>
#include <stdint.h>

#include "bmp_format.h"

/* Lit et valide l'en-tete. f doit etre ouvert en lecture. */
BmpStatus bmpOpen(File& f, BmpInfo* info);

/*
 * Lit un plan complet, redimensionne au plus proche voisin vers w x h, et ecrit
 * w*h bits dans bits (taille planes::byteCount(w*h), deja mis a zero).
 * planeOffRows : decalage en lignes (0 = premier plan, info.height = second plan).
 */
bool bmpLoadPlane(File& f, const BmpInfo& info, uint16_t w, uint16_t h, uint16_t planeOffRows,
                  uint8_t* bits);
