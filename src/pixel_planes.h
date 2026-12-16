/*
 * Compact pixel planes: 1 bit per pixel instead of 1 byte.
 * A 296x128 tag goes from 37.9 KB to 4.7 KB per plane.
 *
 * Bits are numbered MSB first in each byte (pixel 0 = bit 7 of byte 0).
 */
#pragma once

#include <stddef.h>
#include <stdint.h>

namespace planes {

inline size_t byteCount(size_t pixels) {
    return (pixels + 7U) / 8U;
}

inline void set(uint8_t* bits, size_t idx, uint8_t value) {
    const uint8_t mask = (uint8_t)(0x80U >> (idx & 7U));
    if(value) bits[idx >> 3] |= mask;
    else bits[idx >> 3] &= (uint8_t)~mask;
}

inline uint8_t get(const uint8_t* bits, size_t idx) {
    return (bits[idx >> 3] >> (7U - (idx & 7U))) & 1U;
}

/*
 * Image with one or two planes. If secondary == NULL, the second plane is constant
 * (secondaryFill, 1 = "transparent" for color tags showing a mono BMP)
 * and takes no memory. If the tag is monochrome, do not use total().
 */
struct Image {
    const uint8_t* primary = nullptr;
    const uint8_t* secondary = nullptr;
    uint8_t secondaryFill = 1;
    size_t count = 0;       /* pixels per plane */
    bool twoPlanes = false; /* the tag expects primary + secondary */

    size_t total() const { return twoPlanes ? count * 2U : count; }
};

/* Callback compatible with tagtinker_encode_fn_payload(). ctx = const Image*. */
inline uint8_t pixelAt(size_t idx, void* ctx) {
    const Image* img = static_cast<const Image*>(ctx);
    if(idx < img->count) return get(img->primary, idx);
    const size_t j = idx - img->count;
    return img->secondary ? get(img->secondary, j) : img->secondaryFill;
}

}  // namespace planes
