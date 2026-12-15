#include "bmp_format.h"

#include <string.h>

static uint32_t le32(const uint8_t* p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

BmpStatus bmpParseHeader(const uint8_t* h, size_t headerLen, uint32_t fileSize, BmpInfo* info) {
    if(!h || !info || headerLen < kBmpHeaderBytes) return BmpStatus::Invalid;
    if(h[0] != 'B' || h[1] != 'M') return BmpStatus::Invalid;

    /* Taille de l'en-tete d'information : 40 (INFOHEADER) ou plus (V4/V5). 12 = ancien format OS/2. */
    if(le32(&h[14]) < 40U) return BmpStatus::Unsupported;

    const uint16_t bpp = (uint16_t)(h[28] | (h[29] << 8));
    if(!(bpp == 1 || bpp == 2)) return BmpStatus::Unsupported;

    /* 1 = BI_RLE8, 2 = BI_RLE4 : donnees compressees, illisibles ligne par ligne. */
    const uint32_t compression = le32(&h[30]);
    if(compression == 1U || compression == 2U) return BmpStatus::Compressed;

    const uint32_t rawW = le32(&h[18]);
    const uint32_t rawH = le32(&h[22]);
    const bool topDown = (rawH & 0x80000000U) != 0U;
    const uint32_t absH = topDown ? (~rawH + 1U) : rawH;
    if(rawW == 0U || rawW > UINT16_MAX || absH == 0U || absH > UINT16_MAX) return BmpStatus::Invalid;

    const uint32_t dataOffset = le32(&h[10]);
    if(dataOffset < kBmpHeaderBytes) return BmpStatus::Invalid;

    const uint32_t stride = ((rawW + 31U) / 32U) * 4U;
    if(stride > kBmpMaxRowBytes) return BmpStatus::TooWide;

    if(fileSize != 0U) {
        /* Derniere ligne : le remplissage final est parfois omis, on n'exige que les pixels utiles. */
        const uint64_t rows = (uint64_t)absH * (bpp == 2 ? 2U : 1U);
        const uint64_t needed = (uint64_t)dataOffset + (rows - 1U) * stride + ((rawW + 7U) / 8U);
        if(needed > fileSize) return BmpStatus::Truncated;
    }

    info->bpp = bpp;
    info->topDown = topDown;
    info->width = (uint16_t)rawW;
    info->height = (uint16_t)absH;
    info->dataOffset = dataOffset;
    info->rowStride = stride;
    return BmpStatus::Ok;
}

uint8_t bmpPixel(const uint8_t* row, uint16_t x) {
    const uint8_t bit = (row[x / 8U] >> (7U - (x % 8U))) & 1U;
    return bit ? 0U : 1U;
}

uint16_t bmpMapCoord(uint16_t out, uint16_t outSize, uint16_t srcSize) {
    if(outSize == 0U || srcSize == 0U) return 0U;
    uint32_t v = (uint32_t)out * (uint32_t)srcSize / (uint32_t)outSize;
    if(v >= srcSize) v = srcSize - 1U;
    return (uint16_t)v;
}

bool bmpHasExtension(const char* s) {
    const size_t n = strlen(s);
    if(n < 5) return false;
    const char* e = s + n - 4;
    return e[0] == '.' && (e[1] == 'b' || e[1] == 'B') && (e[2] == 'm' || e[2] == 'M') &&
           (e[3] == 'p' || e[3] == 'P');
}
