/*
 * QR code for a Tag (pure logic, no Arduino dependency): picks the smallest version that holds
 * the text, the integer scale that fills the Tag, and draws the result into a 1-bit plane.
 * The encoder itself is the vendored qrcodegen library (lib/qrcodegen).
 */
#pragma once

#include <stddef.h>
#include <stdint.h>

#include "qrcodegen.h"

constexpr size_t kQrTextMax = 100;     /* characters accepted by the editor */
constexpr int kQrQuietModules = 4;     /* quiet zone around the code, as required by the standard */
constexpr int kQrMinScale = 2;         /* pixels per module under which a phone cannot read a Tag */
constexpr int kQrMaxVersion = 14;      /* 73x73 modules; bounds the buffers (about 0.7 KB each) */

enum class QrStatus : uint8_t { Ok, Empty, TooLong };

struct QrCode {
    uint8_t cells[qrcodegen_BUFFER_LEN_FOR_VERSION(kQrMaxVersion)];
    uint8_t modules;      /* side of the code in modules (21..73) */
    uint8_t version;      /* 1..kQrMaxVersion */
    uint8_t scale;        /* pixels per module on the Tag */
    uint8_t ecc;          /* qrcodegen_Ecc: LOW or MEDIUM */
};

/*
 * Encodes text for a square area of maxPx pixels (min(width, height) of the Tag).
 * Tries Medium then Low error correction and keeps the one that gives the larger scale
 * (Medium on a tie). Empty: no text. TooLong: does not fit with a scale >= kQrMinScale.
 */
QrStatus qrEncode(const char* text, uint16_t maxPx, QrCode* out);

/* True if the module (x, y) is dark. Coordinates outside the code are light. */
bool qrModule(const QrCode& qr, int x, int y);

/* Side in pixels of the code with its quiet zone: (modules + 2 * kQrQuietModules) * scale. */
uint16_t qrSidePx(const QrCode& qr);

/*
 * Plane bits as the Tag shows them: 1 = paper (white), 0 = ink (black). Measured on a real Tag
 * in V1.7.0, where the opposite choice printed a white code on a black background.
 */
constexpr uint8_t kQrPaperBit = 1;
constexpr uint8_t kQrInkBit = 0;

/*
 * Draws the code, centered, into a width x height plane of 1 bit per pixel: the whole plane is
 * first filled with paper (quiet zone and margins included), then the dark modules are drawn in
 * ink. plane needs no initialisation but must hold planes::byteCount(width * height) bytes.
 */
void qrDraw(const QrCode& qr, uint16_t width, uint16_t height, uint8_t* plane);
