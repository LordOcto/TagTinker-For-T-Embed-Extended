/*
 * Format BMP accepte par TagTinker (logique pure, sans acces fichier).
 *
 * Meme logique de lecture que TagTinker : 1 bit par pixel, ou "2 bits" =
 * deux plans de 1 bit empiles (ecrits par le preparateur d'images web).
 */
#pragma once

#include <stddef.h>
#include <stdint.h>

constexpr uint32_t kBmpMaxRowBytes = 128; /* largeur maximale : 1024 px */
constexpr size_t kBmpHeaderBytes = 54;    /* en-tete de fichier + BITMAPINFOHEADER */

struct BmpInfo {
    uint32_t dataOffset = 0;
    uint32_t rowStride = 0;
    uint16_t width = 0;
    uint16_t height = 0;     /* hauteur d'UN plan */
    uint16_t bpp = 0;        /* 1, ou 2 = deux plans empiles */
    bool topDown = false;
};

enum class BmpStatus : uint8_t {
    Ok,
    Invalid,      /* pas un BMP, en-tete trop court, dimensions ou offset incoherents */
    Unsupported,  /* profondeur autre que 1 ou 2 bits, ancien en-tete OS/2 */
    Compressed,   /* RLE : les donnees ne sont pas lisibles ligne par ligne */
    TooWide,      /* ligne plus grande que le tampon de lecture */
    Truncated,    /* le fichier est plus court que ses donnees annoncees */
};

/*
 * Analyse les 54 premiers octets. fileSize = taille reelle du fichier, ou 0 si inconnue
 * (la verification de troncature est alors ignoree).
 */
BmpStatus bmpParseHeader(const uint8_t* header, size_t headerLen, uint32_t fileSize, BmpInfo* info);

/* Pixel (0 ou 1) a la colonne x d'une ligne lue. Bit a 1 = pixel 0, comme TagTinker. */
uint8_t bmpPixel(const uint8_t* row, uint16_t x);

/* Plus proche voisin : coordonnee source pour la coordonnee de sortie. */
uint16_t bmpMapCoord(uint16_t out, uint16_t outSize, uint16_t srcSize);

/* Nom de fichier se terminant par .bmp (insensible a la casse). */
bool bmpHasExtension(const char* name);
