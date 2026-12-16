/* Create content: builds an image on the device (QR code) and sends it to the current Tag. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "display.h"
#include "i18n.h"
#include "input.h"
#include "keyboard.h"
#include "pixel_planes.h"
#include "qr_code.h"
#include "screens.h"
#include "text.h"
#include "tx_engine.h"
#include "ui.h"

namespace {

enum { CR_QR, CR_BACK, CR_COUNT };

void createLabel(int idx, char* out, size_t n) {
    snprintf(out, n, "%s", tr(idx == CR_QR ? STR_CREATE_QR : STR_BACK));
}

/* Last text typed, kept until the next restart so that a small fix does not mean retyping it. */
char g_qrText[kQrTextMax + 1] = "";

/* Shows the code as the Tag will show it, with its size. Returns true to send, false to edit. */
bool previewQr(const QrCode& qr) {
    clearScreen(tr(STR_CREATE_QR));

    /* white square: the quiet zone is part of the code, so it is drawn too */
    const int areaH = SCR_H - HEADER_H - 20;
    int ps = areaH / (qr.modules + 2 * kQrQuietModules);
    if(ps < 1) ps = 1;
    const int side = (qr.modules + 2 * kQrQuietModules) * ps;
    const int x0 = 8, y0 = HEADER_H + 4 + (areaH - side) / 2;
    tft.fillRect(x0, y0, side, side, TFT_WHITE);
    for(int y = 0; y < qr.modules; y++)
        for(int x = 0; x < qr.modules; x++)
            if(qrModule(qr, x, y))
                tft.fillRect(x0 + (x + kQrQuietModules) * ps, y0 + (y + kQrQuietModules) * ps, ps, ps, TFT_BLACK);

    /* right column: size on the Tag, then the beginning of the text */
    const int tx = x0 + side + 10;
    const int room = (SCR_W - tx - 4) / 8; /* characters of the 8x16 font */
    char info[40];
    snprintf(info, sizeof(info), tr(STR_QR_INFO), (unsigned)qr.version, (unsigned)qr.modules, (unsigned)qr.modules,
             (unsigned)qr.scale);
    drawText(kFont8x16, info, tx, HEADER_H + 8, COL_FG, COL_BG, 1, Align::Left, SCR_W - tx - 4);
    const size_t len = strlen(g_qrText);
    for(int line = 0; line < 4 && room > 0; line++) {
        const size_t from = (size_t)line * (size_t)room;
        if(from >= len) break;
        char chunk[48];
        snprintf(chunk, sizeof(chunk), "%.*s", room < 40 ? room : 40, g_qrText + from);
        drawText(kFont8x16, chunk, tx, HEADER_H + 32 + line * 18, COL_DIM, COL_BG, 1, Align::Left, SCR_W - tx - 4);
    }
    drawFooter(tr(STR_FOOT_QR));

    for(;;) {
        const Ev e = waitEvent();
        if(e == EV_CLICK) return true;
        if(e == EV_LONG) return false;
    }
}

/* Draws the code into a plane the size of the Tag, encodes it and transmits it. */
void sendQr(const QrCode& qr, uint8_t page) {
    uint16_t w = 0, h = 0;
    if(!txTagSize(&w, &h)) return;
    uint8_t* plane = (uint8_t*)calloc(planes::byteCount((size_t)w * h), 1);
    if(!plane) {
        sendShowResult(STR_ERR_MEMORY);
        return;
    }
    qrDraw(qr, w, h, plane);
    PreparedImage image;
    const StrId err = txPrepareBuffer(plane, &image);
    free(plane); /* the payload holds its own copy */
    if(err != STR_NONE) sendShowResult(err);
    else sendImage(&image, page);
}

void screenQrCode() {
    if(!sendCheckTag()) return;
    uint16_t w = 0, h = 0;
    if(!txTagSize(&w, &h)) return;
    const uint16_t maxPx = w < h ? w : h;
    const TextEditSpec spec = {STR_CREATE_QR_TEXT, STR_QR_PROMPT, STR_QR_EMPTY, kQrTextMax, true};

    for(;;) {
        if(!editText(spec, g_qrText)) return;
        QrCode qr;
        if(qrEncode(g_qrText, maxPx, &qr) != QrStatus::Ok) {
            showMessage(tr(STR_CREATE_QR), COL_ERR, tr(STR_QR_TOO_LONG), tr(STR_QR_TOO_LONG_HINT));
            continue;
        }
        while(previewQr(qr)) {
            const uint8_t page = sendPickPage();
            if(page == kPageCancelled || !sendConfirm(g_qrText, page)) continue;
            sendQr(qr, page);
            return;
        }
    }
}

}  // namespace

void screenCreateContent() {
    int sel = 0;
    for(;;) {
        sel = runList(tr(STR_MENU_CREATE), createLabel, CR_COUNT, sel);
        if(sel < 0 || sel == CR_BACK) return;
        if(sel == CR_QR) screenQrCode();
    }
}
