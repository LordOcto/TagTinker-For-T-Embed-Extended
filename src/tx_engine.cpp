#include "tx_engine.h"

#include <Arduino.h>
#include <SD.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "bmp_loader.h"
#include "input.h"
#include "ir_tx.h"
#include "pixel_planes.h"
#include "profiles.h"
#include "sdcard.h"
#include "settings.h"

namespace {

volatile bool g_cancel = false;
void (*g_tickHook)() = nullptr;

StrId bmpStatusToError(BmpStatus st) {
    switch(st) {
    case BmpStatus::Compressed: return STR_ERR_BMP_COMPRESSED;
    case BmpStatus::TooWide: return STR_ERR_BMP_TOO_WIDE;
    case BmpStatus::Truncated: return STR_ERR_BMP_TRUNCATED;
    default: return STR_ERR_BMP_INVALID;
    }
}

TagTinkerCompressionMode compressionMode() {
    switch(settings().compression) {
    case CMP_RAW: return TagTinkerCompressionRaw;
    case CMP_RLE: return TagTinkerCompressionRle;
    default: return TagTinkerCompressionAuto;
    }
}

void report(TxProgressFn fn, StrId stage, size_t cur, size_t total) {
    if(fn) fn(stage, cur, total);
}

/* Same sequence as TagTinker: ping -> parameters -> data -> refresh. */
bool sequence(const PreparedImage& img, uint8_t page, const uint8_t plid[4], TxProgressFn progress) {
    uint8_t frame[TAGTINKER_MAX_FRAME_SIZE];
    const size_t frames = img.payload.byte_count / TAGTINKER_IMAGE_DATA_BYTES_PER_FRAME;
    const uint8_t repeats = settings().dataRepeats;

    report(progress, STR_TX_WAKE, 0, frames);
    size_t len = tagtinker_make_ping_frame(frame, plid);
    if(!ir_transmit(frame, len, 80, 1, txStopRequested)) return false;
    delay(50);

    report(progress, STR_TX_PARAMS, 0, frames);
    len = tagtinker_make_image_param_frame(frame, plid, (uint16_t)img.payload.byte_count,
                                           img.payload.comp_type, page, img.width, img.height, 0, 0);
    if(!ir_transmit(frame, len, 15, 1, txStopRequested)) return false;
    delay(50);

    report(progress, STR_TX_IMAGE, 0, frames);
    for(size_t i = 0; i < frames; i++) {
        len = tagtinker_make_image_data_frame(
            frame, plid, (uint16_t)i, &img.payload.data[i * TAGTINKER_IMAGE_DATA_BYTES_PER_FRAME]);
        if(!ir_transmit(frame, len, repeats, 1, txStopRequested)) return false;
        if(((i + 1U) % 32U) == 0U && (i + 1U) < frames) delay(1);
        if((i % 8U) == 0U) report(progress, STR_TX_IMAGE, i, frames);
    }
    report(progress, STR_TX_IMAGE, frames, frames);
    delay(50);

    report(progress, STR_TX_REFRESH, frames, frames);
    len = tagtinker_make_refresh_frame(frame, plid);
    return ir_transmit(frame, len, 20, 1, txStopRequested);
}

/*
 * Encodes the planes of an image for the current Tag. p2 may be NULL: the second plane of a colour
 * Tag is then "transparent" (constant 1) and takes no memory. Does not free the planes.
 */
StrId encodePlanes(const uint8_t* p1, const uint8_t* p2, uint16_t w, uint16_t h, bool accent, PreparedImage* out) {
    planes::Image image;
    image.primary = p1;
    image.secondary = p2;      /* NULL: "transparent" second plane (filled with 1) */
    image.secondaryFill = 1;
    image.count = (size_t)w * h;
    image.twoPlanes = accent;

    TagTinkerImagePayload payload;
    memset(&payload, 0, sizeof(payload));
    if(!tagtinker_encode_fn_payload(planes::pixelAt, &image, image.total(), compressionMode(), &payload))
        return STR_ERR_ENCODE;

    /* The "byte count" field of the parameter frame is 16 bits wide. */
    if(payload.byte_count == 0 || payload.byte_count > 65535U) {
        tagtinker_free_image_payload(&payload);
        return STR_ERR_TOO_BIG;
    }

    out->payload = payload;
    out->width = w;
    out->height = h;
    return STR_NONE;
}

}  // namespace

void txSetTickHook(void (*hook)()) {
    g_tickHook = hook;
}

bool txStopRequested() {
    if(g_tickHook) g_tickHook();
    if(encoderButtonDown()) g_cancel = true;
    return g_cancel;
}

void txResetCancel() {
    g_cancel = false;
}

StrId txPrepare(const char* fileName, PreparedImage* out) {
    const CurrentLabel& label = currentLabel();
    if(!label.valid) return STR_ERR_READ;

    char path[96];
    snprintf(path, sizeof(path), "%s/%s", DROP_DIR, fileName);
    File f = SD.open(path, FILE_READ);
    if(!f) return STR_ERR_OPEN;

    BmpInfo info;
    const BmpStatus status = bmpOpen(f, &info);
    if(status != BmpStatus::Ok) {
        f.close();
        return bmpStatusToError(status);
    }

    const uint16_t w = label.profile.width;
    const uint16_t h = label.profile.height;
    const size_t count = (size_t)w * h;
    const bool accent = label.profile.color == TagTinkerTagColorRed ||
                        label.profile.color == TagTinkerTagColorYellow;

    /* 1-bit-per-pixel planes. The second plane is allocated only if the BMP holds one. */
    const size_t planeBytes = planes::byteCount(count);
    uint8_t* p1 = (uint8_t*)calloc(planeBytes, 1);
    const bool needP2 = accent && info.bpp == 2;
    uint8_t* p2 = needP2 ? (uint8_t*)calloc(planeBytes, 1) : nullptr;
    if(!p1 || (needP2 && !p2)) {
        free(p1);
        free(p2);
        f.close();
        return STR_ERR_MEMORY;
    }

    bool ok = bmpLoadPlane(f, info, w, h, 0, p1);
    if(ok && needP2) ok = bmpLoadPlane(f, info, w, h, info.height, p2);
    f.close();
    if(!ok) {
        free(p1);
        free(p2);
        return STR_ERR_READ;
    }

    const StrId result = encodePlanes(p1, p2, w, h, accent, out);
    free(p1);
    free(p2);
    return result;
}

bool txTagSize(uint16_t* w, uint16_t* h) {
    const CurrentLabel& label = currentLabel();
    if(!label.valid) return false;
    *w = label.profile.width;
    *h = label.profile.height;
    return true;
}

StrId txPrepareBuffer(const uint8_t* plane, PreparedImage* out) {
    const CurrentLabel& label = currentLabel();
    if(!label.valid) return STR_ERR_READ;
    const bool accent = label.profile.color == TagTinkerTagColorRed ||
                        label.profile.color == TagTinkerTagColorYellow;
    return encodePlanes(plane, nullptr, label.profile.width, label.profile.height, accent, out);
}

void txRelease(PreparedImage* image) {
    tagtinker_free_image_payload(&image->payload);
    image->width = image->height = 0;
}

StrId txTransmit(const PreparedImage& image, uint8_t page, TxProgressFn progress) {
    g_cancel = false;
    if(!ir_init()) return STR_ERR_IR_INIT;
    const bool sent = sequence(image, page, currentLabel().plid, progress);
    ir_deinit();
    if(sent) return STR_NONE;
    return g_cancel ? STR_ERR_CANCELLED : STR_ERR_IR_FAILED;
}
