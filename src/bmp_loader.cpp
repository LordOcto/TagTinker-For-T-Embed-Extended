#include "bmp_loader.h"

#include "pixel_planes.h"

BmpStatus bmpOpen(File& f, BmpInfo* info) {
    uint8_t header[kBmpHeaderBytes];
    if(f.read(header, sizeof(header)) != sizeof(header)) return BmpStatus::Invalid;
    return bmpParseHeader(header, sizeof(header), (uint32_t)f.size(), info);
}

static bool readRow(File& f, const BmpInfo& info, uint16_t srcY, uint16_t planeOffRows, uint8_t* row) {
    const uint16_t actual = info.topDown ? srcY : (uint16_t)(info.height - 1U - srcY);
    const uint32_t off = info.dataOffset + ((uint32_t)actual + (uint32_t)planeOffRows) * info.rowStride;
    if(!f.seek(off)) return false;
    return f.read(row, info.rowStride) == info.rowStride;
}

bool bmpLoadPlane(File& f, const BmpInfo& info, uint16_t w, uint16_t h, uint16_t planeOffRows,
                  uint8_t* bits) {
    uint8_t row[kBmpMaxRowBytes];
    uint16_t cached = UINT16_MAX;
    for(uint16_t y = 0; y < h; y++) {
        const uint16_t sy = bmpMapCoord(y, h, info.height);
        if(sy != cached) {
            if(!readRow(f, info, sy, planeOffRows, row)) return false;
            cached = sy;
        }
        const size_t base = (size_t)y * w;
        for(uint16_t x = 0; x < w; x++) {
            if(bmpPixel(row, bmpMapCoord(x, w, info.width))) planes::set(bits, base + x, 1);
        }
    }
    return true;
}
