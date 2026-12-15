/*
 * Plans de pixels compacts : 1 bit par pixel au lieu d'1 octet.
 * Une etiquette 296x128 passe de 37,9 Ko a 4,7 Ko par plan.
 *
 * Le bit est numerote en MSB d'abord dans chaque octet (pixel 0 = bit 7 de l'octet 0).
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
 * Image a un ou deux plans. Si secondary == NULL, le second plan est constant
 * (secondaryFill, 1 = "transparent" pour les etiquettes couleur sur un BMP mono)
 * et n'occupe aucune memoire. Si le tag est monochrome, ne pas utiliser total().
 */
struct Image {
    const uint8_t* primary = nullptr;
    const uint8_t* secondary = nullptr;
    uint8_t secondaryFill = 1;
    size_t count = 0;       /* pixels par plan */
    bool twoPlanes = false; /* l'etiquette attend primary + secondary */

    size_t total() const { return twoPlanes ? count * 2U : count; }
};

/* Rappel compatible avec tagtinker_encode_fn_payload(). ctx = const Image*. */
inline uint8_t pixelAt(size_t idx, void* ctx) {
    const Image* img = static_cast<const Image*>(ctx);
    if(idx < img->count) return get(img->primary, idx);
    const size_t j = idx - img->count;
    return img->secondary ? get(img->secondary, j) : img->secondaryFill;
}

}  // namespace planes
