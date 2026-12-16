/*
 * PNG header (IHDR): check before decoding and placement on the screen. Pure logic.
 * The decoding itself (PNGdec library) is in png_view.cpp.
 */
#pragma once

#include <stddef.h>
#include <stdint.h>

constexpr int kPngMaxWidth = 320;  /* T-Embed screen resolution (landscape) */
constexpr int kPngMaxHeight = 170;
constexpr size_t kPngHeaderBytes = 29; /* signature + IHDR chunk up to the "interlace" field */

struct PngInfo {
    uint32_t width = 0;
    uint32_t height = 0;
    uint8_t bitDepth = 0;
    uint8_t colorType = 0;
    bool interlaced = false;
};

enum class PngStatus : uint8_t {
    Ok,
    Invalid,     /* not a PNG (signature) or truncated / inconsistent header */
    Interlaced,  /* Adam7: not supported by the decoder */
    Depth16,     /* 16 bits per channel: not supported by the decoder */
    TooBig,      /* larger than the screen */
};

PngStatus pngParseHeader(const uint8_t* data, size_t len, PngInfo* info);

/* Position (top left) of a w x h image centred on the 320x170 screen. */
void pngPlacement(int w, int h, int* x, int* y);
