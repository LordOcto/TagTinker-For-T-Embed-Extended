/*
 * En-tete PNG (IHDR) : verification avant decodage et placement a l'ecran. Logique pure.
 * Le decodage lui-meme (bibliotheque PNGdec) est dans png_view.cpp.
 */
#pragma once

#include <stddef.h>
#include <stdint.h>

constexpr int kPngMaxWidth = 320;  /* resolution de l'ecran du T-Embed (paysage) */
constexpr int kPngMaxHeight = 170;
constexpr size_t kPngHeaderBytes = 29; /* signature + chunk IHDR jusqu'au champ "entrelacement" */

struct PngInfo {
    uint32_t width = 0;
    uint32_t height = 0;
    uint8_t bitDepth = 0;
    uint8_t colorType = 0;
    bool interlaced = false;
};

enum class PngStatus : uint8_t {
    Ok,
    Invalid,     /* pas un PNG (signature) ou en-tete tronque / incoherent */
    Interlaced,  /* Adam7 : non gere par le decodeur */
    Depth16,     /* 16 bits par canal : non gere par le decodeur */
    TooBig,      /* plus grand que l'ecran */
};

PngStatus pngParseHeader(const uint8_t* data, size_t len, PngInfo* info);

/* Position (haut gauche) d'une image w x h centree sur l'ecran 320x170. */
void pngPlacement(int w, int h, int* x, int* y);
