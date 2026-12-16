/* Sending a BMP image to the current Tag, and the send steps shared with Create content. */
#include <stdio.h>

#include "display.h"
#include "i18n.h"
#include "input.h"
#include "leds.h"
#include "profiles.h"
#include "screens.h"
#include "bmp_format.h"
#include "sdcard.h"
#include "text.h"
#include "tx_engine.h"
#include "ui.h"

namespace {

void drawProgress(StrId stage, size_t cur, size_t total) {
    tft.fillRect(0, 30, SCR_W, 90, COL_BG);
    drawText(kFont8x16, tr(stage), 8, 34, COL_FG, COL_BG, 1, Align::Left, SCR_W - 16);

    constexpr int bx = 8, by = 70, bw = SCR_W - 16, bh = 18;
    tft.drawRect(bx, by, bw, bh, COL_DIM);
    if(total > 0) {
        const int fill = (int)(((uint64_t)cur * (uint64_t)(bw - 4)) / total);
        tft.fillRect(bx + 2, by + 2, fill, bh - 4, COL_OK);
    }
    char buf[32];
    snprintf(buf, sizeof(buf), tr(STR_TX_FRAMES), (unsigned)cur, (unsigned)total);
    drawText(kFont8x16, buf, 8, 96, COL_DIM, COL_BG, 1, Align::Left, SCR_W - 16);
}

/* Context of the list callback (the LabelFn type has no user parameter). */
const FileList* g_listForLabels = nullptr;

void fileLabel(int idx, char* out, size_t n) {
    snprintf(out, n, "%s", g_listForLabels->names[idx]);
}

/* Row of the "Send to which Tag?" list: name, then the size of the display. */
void tagPickLabel(int idx, char* out, size_t n) {
    const ProfileList& list = profiles();
    TagTinkerTagProfile p = {};
    tagtinker_barcode_to_profile(list.items[idx].barcode, &p);
    char size[16] = "";
    if(p.known && p.width && p.height) snprintf(size, sizeof(size), "%ux%u", (unsigned)p.width, (unsigned)p.height);
    snprintf(out, n, "%c %s  %s", idx == list.active ? '*' : ' ', list.items[idx].name, size);
}

/* Progress on screen + LED animation (blink -> bar -> pulses). */
void onProgress(StrId stage, size_t cur, size_t total) {
    drawProgress(stage, cur, total);
    if(stage == STR_TX_WAKE || stage == STR_TX_PARAMS) ledsActivityBlink();
    else ledsActivityBar(cur, total);
}

/* Transmits a prepared image with the progress screen and the LED animation, then frees it. */
StrId transmitImage(PreparedImage* image, uint8_t page) {
    clearScreen(tr(STR_TX_RUNNING));
    drawFooter(tr(STR_FOOT_PRESS_CANCEL));
    waitButtonRelease();

    txSetTickHook(ledsActivityTick);
    ledsActivityStart();
    const StrId err = txTransmit(*image, page, onProgress);
    txSetTickHook(nullptr);
    if(err == STR_NONE) ledsActivityFinish(); /* 3 pulses, animated during the final message */
    else ledsActivityStop();

    txRelease(image);
    waitButtonRelease();
    return err;
}

/* Prepares then transmits. Returns STR_NONE or the error message. */
StrId sendFile(const char* fileName, uint8_t page) {
    PreparedImage image;
    const StrId err = txPrepare(fileName, &image);
    if(err != STR_NONE) return err;
    return transmitImage(&image, page);
}

}  // namespace

/* ---- Shared by Create content (screens_create.cpp) ---- */

uint8_t sendPickPage() {
    uint8_t page = 0;
    for(;;) {
        clearScreen(tr(STR_PAGE_TITLE));
        char s[4];
        snprintf(s, sizeof(s), "%u", page);
        drawText(kFont8x16, s, 160, 48, COL_FG, COL_BG, 4, Align::Center); /* digit 32x64 */
        drawFooter(tr(STR_FOOT_PAGE));
        const Ev e = waitEvent();
        if(e == EV_CW) page = (page + 1) & 7;
        else if(e == EV_CCW) page = (page + 7) & 7;
        else if(e == EV_CLICK) return page;
        else if(e == EV_LONG) return kPageCancelled;
    }
}

bool sendConfirm(const char* what, uint8_t page) {
    const TagTinkerTagProfile& p = currentLabel().profile;
    char l2[56];
    snprintf(l2, sizeof(l2), tr(STR_CONFIRM_TO), p.model_name ? p.model_name : "?", page);
    clearScreen(tr(STR_CONFIRM_SEND));
    drawText(kFont8x16, what, 8, 40, COL_FG, COL_BG, 1, Align::Left, SCR_W - 16);
    drawText(kFont8x16, l2, 8, 64, COL_FG, COL_BG, 1, Align::Left, SCR_W - 16);
    drawText(kFont8x16, tr(STR_CLICK_SEND), 8, 96, COL_WARN, COL_BG, 1, Align::Left, SCR_W - 16);
    drawText(kFont8x16, tr(STR_HOLD_CANCEL), 8, 120, COL_DIM, COL_BG, 1, Align::Left, SCR_W - 16);
    for(;;) {
        const Ev e = waitEvent();
        if(e == EV_LONG) return false;
        if(e == EV_CLICK) return true;
    }
}

bool sendCheckTag() {
    const CurrentLabel& label = currentLabel();
    if(!label.valid) {
        showMessage(tr(STR_SEND_TITLE), COL_WARN, tr(STR_SEND_NEED_1), tr(STR_SEND_NEED_2));
        return false;
    }
    StrId why = STR_NONE;
    if(!labelSendable(label.profile, &why)) {
        showMessage(tr(STR_SEND_TITLE), COL_ERR, tr(STR_SEND_UNSUPPORTED), tr(why));
        return false;
    }
    return true;
}

bool sendPickTag() {
    ProfileList& list = profiles();
    if(list.count > 1) {
        const int sel = runList(tr(STR_SEND_PICK_TAG), tagPickLabel, list.count, list.active);
        if(sel < 0) return false;
        if(sel != list.active) {
            /* The chosen Tag becomes the current one: it is also the one proposed next time. */
            list.select((uint8_t)sel);
            profilesSave();
            labelRefresh();
        }
    }
    return sendCheckTag(); /* also explains the problem when there is no Tag at all */
}

void sendImage(PreparedImage* image, uint8_t page) {
    sendShowResult(transmitImage(image, page));
}

void sendShowResult(StrId err) {
    if(err != STR_NONE) showMessage(tr(STR_TX_TITLE), COL_ERR, tr(err));
    else showMessage(tr(STR_TX_DONE_TITLE), COL_OK, tr(STR_TX_DONE_1), tr(STR_TX_DONE_2), tr(STR_TX_DONE_3));
}

void screenSend() {
    if(profiles().count == 0) {
        sendCheckTag(); /* no Tag yet: explains what to do */
        return;
    }
    if(!sdInit()) {
        showMessage(tr(STR_SD_TITLE), COL_ERR, tr(STR_SD_NOT_FOUND), tr(STR_SD_USE_FAT32), tr(STR_SD_HINT));
        return;
    }

    FileList files;
    if(!fileListScan(files, DROP_DIR, bmpHasExtension)) {
        showMessage(tr(STR_SEND_TITLE), COL_ERR, tr(STR_ERR_MEMORY));
        return;
    }
    if(files.count == 0) {
        fileListFree(files);
        showMessage(tr(STR_NOBMP_TITLE), COL_WARN, tr(STR_NOBMP_COPY), DROP_DIR, tr(STR_NOBMP_RETRY));
        return;
    }

    g_listForLabels = &files;
    const int pick = runList(tr(STR_PICK_BMP), fileLabel, files.count, 0);
    g_listForLabels = nullptr;

    if(pick >= 0) {
        /* The Tag is chosen here, once the image is known (the file list is still in memory). */
        const uint8_t page = sendPickTag() ? sendPickPage() : kPageCancelled;
        char name[kBmpNameLen];
        snprintf(name, sizeof(name), "%s", files.names[pick]);
        fileListFree(files); /* frees the list before the image planes are allocated */
        if(page != kPageCancelled && sendConfirm(name, page)) {
            sendShowResult(sendFile(name, page));
        }
        return;
    }
    fileListFree(files);
}
