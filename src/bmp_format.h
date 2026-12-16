/*
 * BMP format accepted by TagTinker (pure logic, no file access).
 *
 * Same reading logic as TagTinker: 1 bit per pixel, or "2 bits" =
 * two stacked 1-bit planes (written by the web image preparer).
 */
#pragma once

#include <stddef.h>
#include <stdint.h>

constexpr uint32_t kBmpMaxRowBytes = 128; /* maximum width: 1024 px */
constexpr size_t kBmpHeaderBytes = 54;    /* file header + BITMAPINFOHEADER */

struct BmpInfo {
    uint32_t dataOffset = 0;
    uint32_t rowStride = 0;
    uint16_t width = 0;
    uint16_t height = 0;     /* height of ONE plane */
    uint16_t bpp = 0;        /* 1, or 2 = two stacked planes */
    bool topDown = false;
};

enum class BmpStatus : uint8_t {
    Ok,
    Invalid,      /* not a BMP, header too short, inconsistent dimensions or offset */
    Unsupported,  /* depth other than 1 or 2 bits, old OS/2 header */
    Compressed,   /* RLE: the data cannot be read row by row */
    TooWide,      /* row larger than the read buffer */
    Truncated,    /* the file is shorter than the data it announces */
};

/*
 * Parses the first 54 bytes. fileSize = real file size, or 0 if unknown
 * (the truncation check is then skipped).
 */
BmpStatus bmpParseHeader(const uint8_t* header, size_t headerLen, uint32_t fileSize, BmpInfo* info);

/* Pixel (0 or 1) at column x of a row that was read. A set bit = pixel 0, as in TagTinker. */
uint8_t bmpPixel(const uint8_t* row, uint16_t x);

/* Nearest neighbour: source coordinate for the output coordinate. */
uint16_t bmpMapCoord(uint16_t out, uint16_t outSize, uint16_t srcSize);

/* File name ending in .bmp (case-insensitive). */
bool bmpHasExtension(const char* name);
