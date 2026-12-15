#include "png_header.h"

#include <string.h>

namespace {
uint32_t be32(const uint8_t* p) {
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | (uint32_t)p[3];
}
}  // namespace

PngStatus pngParseHeader(const uint8_t* d, size_t len, PngInfo* info) {
    static const uint8_t kSignature[8] = {0x89, 'P', 'N', 'G', 0x0D, 0x0A, 0x1A, 0x0A};
    if(!d || !info || len < kPngHeaderBytes) return PngStatus::Invalid;
    if(memcmp(d, kSignature, 8) != 0) return PngStatus::Invalid;
    if(be32(d + 8) != 13 || memcmp(d + 12, "IHDR", 4) != 0) return PngStatus::Invalid; /* IHDR = 1er chunk */

    info->width = be32(d + 16);
    info->height = be32(d + 20);
    info->bitDepth = d[24];
    info->colorType = d[25];
    info->interlaced = d[28] != 0;

    if(info->width == 0 || info->height == 0) return PngStatus::Invalid;
    if(d[26] != 0 || d[27] != 0 || d[28] > 1) return PngStatus::Invalid; /* methodes de compression/filtre/entrelacement connues */
    if(info->interlaced) return PngStatus::Interlaced;
    if(info->bitDepth > 8) return PngStatus::Depth16;
    if(info->width > (uint32_t)kPngMaxWidth || info->height > (uint32_t)kPngMaxHeight) return PngStatus::TooBig;
    return PngStatus::Ok;
}

void pngPlacement(int w, int h, int* x, int* y) {
    *x = (kPngMaxWidth - w) / 2;
    *y = (kPngMaxHeight - h) / 2;
    if(*x < 0) *x = 0;
    if(*y < 0) *y = 0;
}
