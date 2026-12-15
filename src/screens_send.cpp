/* Envoi d'une image BMP vers l'etiquette courante. */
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

constexpr uint8_t kPageCancelled = 0xFF;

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

uint8_t pickPage() {
    uint8_t page = 0;
    for(;;) {
        clearScreen(tr(STR_PAGE_TITLE));
        char s[4];
        snprintf(s, sizeof(s), "%u", page);
        drawText(kFont8x16, s, 160, 48, COL_FG, COL_BG, 4, Align::Center); /* chiffre 32x64 */
        drawFooter(tr(STR_FOOT_PAGE));
        const Ev e = waitEvent();
        if(e == EV_CW) page = (page + 1) & 7;
        else if(e == EV_CCW) page = (page + 7) & 7;
        else if(e == EV_CLICK) return page;
        else if(e == EV_LONG) return kPageCancelled;
    }
}

/* Contexte du rappel de liste (le type LabelFn n'a pas de parametre utilisateur). */
const FileList* g_listForLabels = nullptr;

void fileLabel(int idx, char* out, size_t n) {
    snprintf(out, n, "%s", g_listForLabels->names[idx]);
}

/* Confirmation avant envoi. Retourne true si l'utilisateur confirme. */
bool confirmSend(const char* fileName, uint8_t page) {
    const TagTinkerTagProfile& p = currentLabel().profile;
    char l2[56];
    snprintf(l2, sizeof(l2), tr(STR_CONFIRM_TO), p.model_name ? p.model_name : "?", page);
    clearScreen(tr(STR_CONFIRM_SEND));
    drawText(kFont8x16, fileName, 8, 40, COL_FG, COL_BG, 1, Align::Left, SCR_W - 16);
    drawText(kFont8x16, l2, 8, 64, COL_FG, COL_BG, 1, Align::Left, SCR_W - 16);
    drawText(kFont8x16, tr(STR_CLICK_SEND), 8, 96, COL_WARN, COL_BG, 1, Align::Left, SCR_W - 16);
    drawText(kFont8x16, tr(STR_HOLD_CANCEL), 8, 120, COL_DIM, COL_BG, 1, Align::Left, SCR_W - 16);
    for(;;) {
        const Ev e = waitEvent();
        if(e == EV_LONG) return false;
        if(e == EV_CLICK) return true;
    }
}

/* Progression a l'ecran + animation LED (clignotement -> barre -> pulsations). */
void onProgress(StrId stage, size_t cur, size_t total) {
    drawProgress(stage, cur, total);
    if(stage == STR_TX_WAKE || stage == STR_TX_PARAMS) ledsActivityBlink();
    else ledsActivityBar(cur, total);
}

/* Prepare puis emet. Retourne STR_NONE ou le message d'erreur. */
StrId sendFile(const char* fileName, uint8_t page) {
    PreparedImage image;
    StrId err = txPrepare(fileName, &image);
    if(err != STR_NONE) return err;

    clearScreen(tr(STR_TX_RUNNING));
    drawFooter(tr(STR_FOOT_PRESS_CANCEL));
    waitButtonRelease();

    txSetTickHook(ledsActivityTick);
    ledsActivityStart();
    err = txTransmit(image, page, onProgress);
    txSetTickHook(nullptr);
    if(err == STR_NONE) ledsActivityFinish(); /* 3 pulsations, animees pendant le message final */
    else ledsActivityStop();

    txRelease(&image);
    waitButtonRelease();
    return err;
}

}  // namespace

void screenSend() {
    const CurrentLabel& label = currentLabel();
    if(!label.valid) {
        showMessage(tr(STR_SEND_TITLE), COL_WARN, tr(STR_SEND_NEED_1), tr(STR_SEND_NEED_2));
        return;
    }
    StrId why = STR_NONE;
    if(!labelSendable(label.profile, &why)) {
        showMessage(tr(STR_SEND_TITLE), COL_ERR, tr(STR_SEND_UNSUPPORTED), tr(why));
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
        const uint8_t page = pickPage();
        char name[kBmpNameLen];
        snprintf(name, sizeof(name), "%s", files.names[pick]);
        fileListFree(files); /* libere la liste avant l'allocation des plans d'image */
        if(page != kPageCancelled && confirmSend(name, page)) {
            const StrId err = sendFile(name, page);
            if(err != STR_NONE) showMessage(tr(STR_TX_TITLE), COL_ERR, tr(err));
            else showMessage(tr(STR_TX_DONE_TITLE), COL_OK, tr(STR_TX_DONE_1), tr(STR_TX_DONE_2), tr(STR_TX_DONE_3));
        }
        return;
    }
    fileListFree(files);
}
