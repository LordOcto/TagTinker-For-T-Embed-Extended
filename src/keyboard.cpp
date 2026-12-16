/*
 * Text entry keyboard (profile name, QR code text):
 *   - wheel alone: next / previous key (moves to the neighbouring row at the end of a row)
 *   - Back key (GPIO6) held + wheel: row change, column kept
 *   - click: confirms the key; long press: cancels
 */
#include "keyboard.h"

#include <stdio.h>
#include <string.h>

#include "display.h"
#include "i18n.h"
#include "input.h"
#include "keyboard_layout.h"
#include "settings.h"
#include "text.h"
#include "ui.h"

namespace {

constexpr int kScreenChars = (SCR_W - 12) / 8; /* characters of the 8x16 font on the entry line */

void drawKeyboard(const KbRow* rows, KbPos sel, const char* buf, const TextEditSpec& spec, bool lower) {
    constexpr int keyW = 30, keyH = 17, gapX = 2, gapY = 1, left = 1, top = 45;

    clearScreen(tr(spec.title));
    char prefix[32];
    if(spec.showCount) snprintf(prefix, sizeof(prefix), "%s %u/%u: ", tr(spec.prompt), (unsigned)strlen(buf), (unsigned)spec.maxLen);
    else snprintf(prefix, sizeof(prefix), "%s: ", tr(spec.prompt));
    /* a long text scrolls: only its end is shown, the cursor stays visible */
    const int room = kScreenChars - (int)strlen(prefix) - 1;
    char preview[kScreenChars + 8];
    snprintf(preview, sizeof(preview), "%s%s_", prefix, kbTail(buf, room > 1 ? (size_t)room : 1U));
    drawText(kFont8x16, preview, 6, 27, COL_FG, COL_BG, 1, Align::Left, SCR_W - 12);

    for(int r = 0; r < kKbRows; ++r) {
        int col = 0;
        for(int i = 0; i < rows[r].count; ++i) {
            const KbKey& k = rows[r].keys[i];
            const int x = left + col * (keyW + gapX);
            const int y = top + r * (keyH + gapY);
            const int w = k.span * keyW + (k.span - 1) * gapX;
            const bool active = (r == sel.row && i == sel.idx);
            const uint16_t bg = active ? COL_SEL : COL_BG;
            tft.fillRoundRect(x, y, w, keyH, 2, bg);
            /* text always white; letters in 8x16, commands (SPC, DEL, OK, case) in 6x12 */
            const PixelFont& kf = (k.kind == KB_CHAR) ? kFont8x16 : kFont6x12;
            char label[4] = {0, 0, 0, 0};
            if(k.kind == KB_CHAR) label[0] = kbKeyChar(k, lower);
            else if(k.kind == KB_CASE) strcpy(label, lower ? "abc" : "ABC");
            else strncpy(label, k.label, sizeof(label) - 1);
            drawText(kf, label, x + w / 2, y + (keyH - kf.height) / 2, COL_FG, bg, 1, Align::Center);
            if(!active) tft.drawRoundRect(x, y, w, keyH, 2, COL_DIM); /* border drawn after the text: never clipped by the glyph cell */
            col += k.span;
        }
    }
    drawFooter(tr(STR_FOOT_KEYBOARD));
}

/* Strips leading and trailing spaces. */
void trim(char* buf) {
    size_t len = strlen(buf);
    while(len > 0 && buf[len - 1] == ' ') buf[--len] = '\0';
    size_t first = 0;
    while(buf[first] == ' ') ++first;
    if(first > 0) memmove(buf, buf + first, strlen(buf + first) + 1);
}

}  // namespace

bool editText(const TextEditSpec& spec, char* text) {
    const KbRow* rows = kbLayout(settings().keyboardLayout);
    const size_t maxLen = spec.maxLen < kTextEditMax ? spec.maxLen : kTextEditMax;
    char buf[kTextEditMax + 1] = {0};
    strncpy(buf, text, maxLen);
    size_t length = strlen(buf);
    bool lower = false;
    KbPos sel = {kKbFirstLetterRow, 0};

    for(;;) {
        drawKeyboard(rows, sel, buf, spec, lower);

        const Ev e = waitEvent();
        if(e == EV_CW || e == EV_CCW) {
            const int dir = (e == EV_CW) ? 1 : -1;
            sel = backKeyHeld() ? kbStepRow(rows, sel, dir) : kbStepLinear(rows, sel, dir);
        } else if(e == EV_LONG) {
            return false;
        } else if(e == EV_CLICK) {
            const KbKey& k = rows[sel.row].keys[sel.idx];
            switch(k.kind) {
            case KB_CHAR:
                if(length < maxLen) {
                    buf[length++] = kbKeyChar(k, lower);
                    buf[length] = '\0';
                }
                break;
            case KB_SPACE:
                if(length < maxLen) {
                    buf[length++] = ' ';
                    buf[length] = '\0';
                }
                break;
            case KB_DEL:
                if(length > 0) buf[--length] = '\0';
                break;
            case KB_CASE:
                lower = !lower;
                break;
            default: /* KB_OK */
                trim(buf);
                length = strlen(buf);
                if(length == 0) {
                    showMessage(tr(spec.title), COL_WARN, tr(spec.emptyMsg));
                } else {
                    strncpy(text, buf, maxLen);
                    text[maxLen] = '\0';
                    return true;
                }
                break;
            }
        }
    }
}

bool editProfileName(char* target) {
    const TextEditSpec spec = {STR_NAME_TITLE, STR_NAME_LABEL, STR_NAME_EMPTY, kProfileNameLen, false};
    char buf[kProfileNameLen + 1] = {0};
    profileCopyName(buf, target);
    if(!editText(spec, buf)) return false;
    profileCopyName(target, buf);
    return true;
}

bool editBarcode(char* target) {
    char buf[kBarcodeLen + 1];
    strncpy(buf, target, kBarcodeLen);
    buf[kBarcodeLen] = '\0';
    /* Guarantees a valid format for editing. */
    if(buf[0] < 'A' || buf[0] > 'Z') buf[0] = 'A';
    for(int i = 1; i < kBarcodeLen; i++)
        if(buf[i] < '0' || buf[i] > '9') buf[i] = '0';

    int cur = 0; /* 0..16 = characters, 17 = OK button */
    for(;;) {
        clearScreen(tr(STR_BARCODE_TITLE));
        for(int i = 0; i < kBarcodeLen; i++) {
            const int x = 8 + i * 18;
            const char s[2] = {buf[i], 0};
            const uint16_t bg = (i == cur) ? COL_SEL : COL_BG;
            if(i == cur) tft.fillRect(x - 1, 44, 18, 36, COL_SEL);
            drawText(kFont8x16, s, x, 46, COL_FG, bg, 2); /* digits 16x32 */
        }
        const bool okSel = (cur == kBarcodeLen);
        if(okSel) tft.fillRect(100, 100, 120, 26, COL_OK);
        else tft.drawRect(100, 100, 120, 26, COL_DIM);
        drawText(kFont8x16, tr(STR_BARCODE_CONFIRM), 160, 105, okSel ? COL_BG : COL_FG, okSel ? COL_OK : COL_BG, 1,
                 Align::Center);
        drawFooter(tr(STR_FOOT_BARCODE));

        const Ev e = waitEvent();
        if(e == EV_CW || e == EV_CCW) {
            const int d = (e == EV_CW) ? 1 : -1;
            if(cur == 0) buf[0] = (char)('A' + ((buf[0] - 'A' + d + 26) % 26));
            else if(cur < kBarcodeLen) buf[cur] = (char)('0' + ((buf[cur] - '0' + d + 10) % 10));
        } else if(e == EV_CLICK) {
            if(cur < kBarcodeLen) {
                cur++;
            } else {
                strncpy(target, buf, kBarcodeLen);
                target[kBarcodeLen] = '\0';
                return true;
            }
        } else if(e == EV_LONG) {
            if(cur == 0) return false;
            cur--;
        }
    }
}
