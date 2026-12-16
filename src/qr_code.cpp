#include "qr_code.h"

#include <string.h>

#include "pixel_planes.h"

namespace {

/* Largest version whose code (with its quiet zone) still fits at kQrMinScale. */
int maxVersionFor(uint16_t maxPx) {
    int v = 0;
    while(v < kQrMaxVersion && ((v + 1) * 4 + 17 + 2 * kQrQuietModules) * kQrMinScale <= (int)maxPx) v++;
    return v;
}

/* Tries one error correction level. Fills out and returns true on success. */
bool tryEncode(const char* text, uint16_t maxPx, int maxVersion, qrcodegen_Ecc ecc, QrCode* out) {
    uint8_t temp[qrcodegen_BUFFER_LEN_FOR_VERSION(kQrMaxVersion)];
    /* boostEcl = false: the level is part of the choice below, not silently raised. */
    if(!qrcodegen_encodeText(text, temp, out->cells, ecc, qrcodegen_VERSION_MIN, maxVersion, qrcodegen_Mask_AUTO,
                             false))
        return false;
    const int modules = qrcodegen_getSize(out->cells);
    out->modules = (uint8_t)modules;
    out->version = (uint8_t)((modules - 17) / 4);
    out->scale = (uint8_t)((int)maxPx / (modules + 2 * kQrQuietModules));
    out->ecc = (uint8_t)ecc;
    return out->scale >= kQrMinScale;
}

}  // namespace

QrStatus qrEncode(const char* text, uint16_t maxPx, QrCode* out) {
    if(!text || text[0] == '\0') return QrStatus::Empty;
    memset(out, 0, sizeof(*out));
    const int maxVersion = maxVersionFor(maxPx);
    if(maxVersion < 1) return QrStatus::TooLong;

    /* Medium goes straight into out. Low can only give a larger scale if Medium needed a bigger
       version than 1, so it is only tried then (saves a second 0.7 KB buffer on the stack). */
    const bool okM = tryEncode(text, maxPx, maxVersion, qrcodegen_Ecc_MEDIUM, out);
    if(okM && out->version == qrcodegen_VERSION_MIN) return QrStatus::Ok;
    QrCode low;
    const bool okL = tryEncode(text, maxPx, maxVersion, qrcodegen_Ecc_LOW, &low);
    if(!okM && !okL) return QrStatus::TooLong;
    if(!okM || (okL && low.scale > out->scale)) *out = low;
    return QrStatus::Ok;
}

bool qrModule(const QrCode& qr, int x, int y) {
    if(x < 0 || y < 0 || x >= qr.modules || y >= qr.modules) return false;
    return qrcodegen_getModule(qr.cells, x, y);
}

uint16_t qrSidePx(const QrCode& qr) {
    return (uint16_t)((qr.modules + 2 * kQrQuietModules) * qr.scale);
}

void qrDraw(const QrCode& qr, uint16_t width, uint16_t height, uint8_t* plane) {
    memset(plane, kQrPaperBit ? 0xFF : 0x00, planes::byteCount((size_t)width * height));
    const int side = qrSidePx(qr);
    const int originX = ((int)width - side) / 2 + kQrQuietModules * qr.scale;
    const int originY = ((int)height - side) / 2 + kQrQuietModules * qr.scale;
    for(int my = 0; my < qr.modules; my++) {
        for(int mx = 0; mx < qr.modules; mx++) {
            if(!qrModule(qr, mx, my)) continue;
            for(int dy = 0; dy < qr.scale; dy++) {
                const int py = originY + my * qr.scale + dy;
                if(py < 0 || py >= (int)height) continue;
                for(int dx = 0; dx < qr.scale; dx++) {
                    const int px = originX + mx * qr.scale + dx;
                    if(px < 0 || px >= (int)width) continue;
                    planes::set(plane, (size_t)py * width + (size_t)px, kQrInkBit);
                }
            }
        }
    }
}
