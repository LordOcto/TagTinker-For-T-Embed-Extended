/* Writes the plane of a QR code for a Tag as a plain PBM image (1 = ink) (used by tools/qr_check.py). */
#include <stdio.h>
#include <stdlib.h>

#include "pixel_planes.h"
#include "qr_code.h"

int main(int argc, char** argv) {
    if(argc != 4) {
        fprintf(stderr, "usage: qr_dump <text> <width> <height>\n");
        return 2;
    }
    const uint16_t w = (uint16_t)atoi(argv[2]);
    const uint16_t h = (uint16_t)atoi(argv[3]);
    QrCode qr;
    const QrStatus status = qrEncode(argv[1], w < h ? w : h, &qr);
    if(status != QrStatus::Ok) return status == QrStatus::Empty ? 3 : 4;
    uint8_t* plane = (uint8_t*)malloc(planes::byteCount((size_t)w * h));
    qrDraw(qr, w, h, plane);
    printf("P1\n%u %u\n", (unsigned)w, (unsigned)h);
    for(unsigned y = 0; y < h; y++) {
        for(unsigned x = 0; x < w; x++) putchar(planes::get(plane, (size_t)y * w + x) == kQrInkBit ? '1' : '0');
        putchar('\n');
    }
    fprintf(stderr, "version %u, %u modules, scale %u, ecc %u\n", qr.version, qr.modules, qr.scale, qr.ecc);
    free(plane);
    return 0;
}
