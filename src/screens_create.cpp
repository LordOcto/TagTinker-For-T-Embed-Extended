/*
 * Create content: builds an image on the device (QR code) and sends it to a Tag.
 * QR codes can be saved (up to kMaxSavedQr) and a demo code points to the project page.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "display.h"
#include "i18n.h"
#include "input.h"
#include "keyboard.h"
#include "pixel_planes.h"
#include "qr_code.h"
#include "qr_list.h"
#include "qr_store.h"
#include "screens.h"
#include "text.h"
#include "tx_engine.h"
#include "ui.h"

namespace {

enum { CR_QR, CR_BACK, CR_COUNT };

void createLabel(int idx, char* out, size_t n) {
    snprintf(out, n, "%s", tr(idx == CR_QR ? STR_CREATE_QR : STR_BACK));
}

/* Rows of the QR list: "new", the demo, then the saved codes, then "back". */
enum { QL_NEW = 0, QL_DEMO = 1, QL_FIRST_SAVED = 2 };

/* Text being shown or edited. The saved list only changes when the user chooses "Save". */
char g_qrText[kQrTextMax + 1] = "";

const TextEditSpec kEditSpec = {STR_CREATE_QR_TEXT, STR_QR_PROMPT, STR_QR_EMPTY, kQrTextMax, true};

void qrListLabel(int idx, char* out, size_t n) {
    const QrList& saved = savedQrCodes();
    if(idx == QL_NEW) snprintf(out, n, "+ %s", tr(STR_QR_NEW));
    else if(idx == QL_DEMO) snprintf(out, n, "%s", tr(STR_QR_DEMO));
    else if(idx < QL_FIRST_SAVED + saved.count) snprintf(out, n, "%s", saved.items[idx - QL_FIRST_SAVED]);
    else snprintf(out, n, "%s", tr(STR_BACK));
}

/*
 * Side of the area the preview is encoded for: the current Tag if there is one. The Tag is only
 * chosen when sending, and the code is encoded again for it then.
 */
uint16_t previewPx() {
    uint16_t w = 0, h = 0;
    if(txTagSize(&w, &h)) {
        const uint16_t side = w < h ? w : h;
        if(side > 0) return side;
    }
    return 128;
}

enum class Preview : uint8_t { Actions, Leave, TooLong };

/* Shows the code as the Tag will show it. Click: actions menu. Hold: leave. */
Preview showPreview(const char* text) {
    QrCode qr;
    if(qrEncode(text, previewPx(), &qr) != QrStatus::Ok) return Preview::TooLong;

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
    const size_t len = strlen(text);
    for(int line = 0; line < 4 && room > 0; line++) {
        const size_t from = (size_t)line * (size_t)room;
        if(from >= len) break;
        char chunk[48];
        snprintf(chunk, sizeof(chunk), "%.*s", room < 40 ? room : 40, text + from);
        drawText(kFont8x16, chunk, tx, HEADER_H + 32 + line * 18, COL_DIM, COL_BG, 1, Align::Left, SCR_W - tx - 4);
    }
    drawFooter(tr(STR_FOOT_QR));

    for(;;) {
        const Ev e = waitEvent();
        if(e == EV_CLICK) return Preview::Actions;
        if(e == EV_LONG) return Preview::Leave;
    }
}

/* Draws the code into a plane the size of the Tag, encodes it and transmits it. */
void sendQr(const QrCode& qr, uint8_t page) {
    uint16_t w = 0, h = 0;
    if(!txTagSize(&w, &h)) return;
    uint8_t* plane = (uint8_t*)malloc(planes::byteCount((size_t)w * h));
    if(!plane) {
        sendShowResult(STR_ERR_MEMORY);
        return;
    }
    qrDraw(qr, w, h, plane); /* fills the whole plane: paper, then ink */
    PreparedImage image;
    const StrId err = txPrepareBuffer(plane, &image);
    free(plane); /* the payload holds its own copy */
    if(err != STR_NONE) sendShowResult(err);
    else sendImage(&image, page);
}

/* Choose the Tag, encode the text for it, choose the page, confirm, send. */
void sendQrText(const char* text) {
    if(!sendPickTag()) return;
    uint16_t w = 0, h = 0;
    if(!txTagSize(&w, &h)) return;
    QrCode qr;
    if(qrEncode(text, w < h ? w : h, &qr) != QrStatus::Ok) {
        showMessage(tr(STR_CREATE_QR), COL_ERR, tr(STR_QR_TOO_LONG), tr(STR_QR_TOO_LONG_HINT));
        return;
    }
    const uint8_t page = sendPickPage();
    if(page == kPageCancelled || !sendConfirm(text, page)) return;
    sendQr(qr, page);
}

enum class Action : uint8_t { Send, Save, Edit, Delete, Back };

Action g_actions[5];
uint8_t g_actionCount = 0;

void actionLabel(int idx, char* out, size_t n) {
    static const StrId ids[] = {STR_QR_SEND, STR_QR_SAVE, STR_QR_EDIT, STR_QR_DELETE, STR_BACK};
    snprintf(out, n, "%s", tr(ids[(int)g_actions[idx]]));
}

Action pickAction(bool canSave, bool canDelete) {
    g_actionCount = 0;
    g_actions[g_actionCount++] = Action::Send;
    if(canSave) g_actions[g_actionCount++] = Action::Save;
    g_actions[g_actionCount++] = Action::Edit;
    if(canDelete) g_actions[g_actionCount++] = Action::Delete;
    g_actions[g_actionCount++] = Action::Back;
    const int sel = runList(tr(STR_CREATE_QR), actionLabel, g_actionCount, 0);
    return sel < 0 ? Action::Back : g_actions[sel];
}

/* Saves the text: a new entry, or replaces the saved entry it came from. */
void saveText(int* savedIdx) {
    QrList& list = savedQrCodes();
    int idx = *savedIdx;
    const QrAdd result = idx >= 0 ? list.replace((uint8_t)idx, g_qrText) : list.add(g_qrText, &idx);
    switch(result) {
    case QrAdd::Saved:
        savedQrCodesSave();
        *savedIdx = idx;
        showMessage(tr(STR_CREATE_QR), COL_OK, tr(STR_QR_SAVED));
        break;
    case QrAdd::Duplicate: showMessage(tr(STR_CREATE_QR), COL_WARN, tr(STR_QR_ALREADY)); break;
    case QrAdd::Full: showMessage(tr(STR_CREATE_QR), COL_WARN, tr(STR_QR_LIST_FULL), tr(STR_QR_LIST_FULL_HINT)); break;
    case QrAdd::Empty: break;
    }
}

/* Asks for confirmation, then deletes the saved entry. Returns true if it was deleted. */
bool deleteSaved(int savedIdx) {
    clearScreen(tr(STR_DELETE_CONFIRM_TITLE));
    drawText(kFont8x16, g_qrText, 160, 54, COL_WARN, COL_BG, 1, Align::Center, SCR_W - 16);
    drawText(kFont8x16, tr(STR_CLICK_DELETE), 160, 84, COL_FG, COL_BG, 1, Align::Center, SCR_W - 16);
    drawFooter(tr(STR_FOOT_CANCEL));
    for(;;) {
        const Ev e = waitEvent();
        if(e == EV_LONG) return false;
        if(e == EV_CLICK) break;
    }
    savedQrCodes().remove((uint8_t)savedIdx);
    savedQrCodesSave();
    return true;
}

/*
 * One code: preview, then the actions menu. g_qrText holds the text; savedIdx is the saved entry
 * it came from (-1 for a new code or the demo). Returns when the user leaves.
 */
void qrFlow(int savedIdx) {
    for(;;) {
        const Preview shown = showPreview(g_qrText);
        if(shown == Preview::Leave) return;
        if(shown == Preview::TooLong) {
            showMessage(tr(STR_CREATE_QR), COL_ERR, tr(STR_QR_TOO_LONG), tr(STR_QR_TOO_LONG_HINT));
            if(!editText(kEditSpec, g_qrText)) return;
            continue;
        }
        const bool alreadySaved = savedQrCodes().find(g_qrText) >= 0;
        switch(pickAction(!alreadySaved, savedIdx >= 0)) {
        case Action::Send:
            sendQrText(g_qrText);
            return;
        case Action::Save: saveText(&savedIdx); break;
        case Action::Edit: editText(kEditSpec, g_qrText); break;
        case Action::Delete:
            if(deleteSaved(savedIdx)) return;
            break;
        case Action::Back: break;
        }
    }
}

void screenQrCode() {
    int sel = 0;
    for(;;) {
        const int rows = QL_FIRST_SAVED + savedQrCodes().count + 1; /* + "back" */
        sel = runList(tr(STR_CREATE_QR), qrListLabel, rows, sel);
        if(sel < 0 || sel == rows - 1) return;

        int savedIdx = -1;
        if(sel == QL_NEW) {
            g_qrText[0] = '\0';
            if(!editText(kEditSpec, g_qrText)) continue;
        } else if(sel == QL_DEMO) {
            snprintf(g_qrText, sizeof(g_qrText), "%s", kQrDemoText);
        } else {
            savedIdx = sel - QL_FIRST_SAVED;
            snprintf(g_qrText, sizeof(g_qrText), "%s", savedQrCodes().items[savedIdx]);
        }
        qrFlow(savedIdx);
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
