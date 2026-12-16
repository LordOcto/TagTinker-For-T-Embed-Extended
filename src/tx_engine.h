/*
 * Send engine: prepares the image (BMP -> planes -> payload) then transmits it over IR.
 * Nothing is displayed here: progress is reported through a callback.
 */
#pragma once

#include <stddef.h>
#include <stdint.h>

#include "i18n.h"
#include "tagtinker_proto.h"

struct PreparedImage {
    TagTinkerImagePayload payload = {};
    uint16_t width = 0;
    uint16_t height = 0;
};

/* Step label + progress (frames sent / total). */
typedef void (*TxProgressFn)(StrId stage, size_t current, size_t total);

/*
 * Reads the BMP from the drop folder and encodes it for the current Tag.
 * Returns STR_NONE on success, otherwise the identifier of the error message.
 */
StrId txPrepare(const char* fileName, PreparedImage* out);
void txRelease(PreparedImage* image);

/* Width and height of the image the current Tag expects. False if there is no valid Tag. */
bool txTagSize(uint16_t* w, uint16_t* h);

/*
 * Encodes an image that is already in memory (generated, not read from the SD card): one plane of
 * width x height bits for the current Tag (see txTagSize), 1 bit per pixel, bit 1 = paper (white) and 0 = ink (black), MSB
 * first (pixel_planes.h). On a colour Tag the second plane stays transparent. The plane is only
 * read: the caller keeps ownership. Returns STR_NONE on success, otherwise the error message.
 */
StrId txPrepareBuffer(const uint8_t* plane, PreparedImage* out);

/* Transmits the image (wake-up, parameters, data, refresh). Returns STR_NONE or an error message. */
StrId txTransmit(const PreparedImage& image, uint8_t page, TxProgressFn progress);

/* Stop callback for ir_transmit: true while the centre button is pressed. */
bool txStopRequested();

/*
 * Callback called before each IR burst (between bursts, never during one). Used by the LED
 * animation. Must be very fast. NULL removes it.
 */
void txSetTickHook(void (*hook)());

/* Resets the cancel flag (before a transmission outside txTransmit, e.g. the IR LED test). */
void txResetCancel();
