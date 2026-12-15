/*
 * Clavier de saisie du nom de profil :
 *   - molette seule : touche suivante / precedente (passe a la ligne voisine en bout de ligne)
 *   - touche Back (GPIO6) maintenue + molette : changement de ligne, colonne conservee
 *   - clic : valide la touche ; appui long : annule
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

void drawKeyboard(const KbRow* rows, KbPos sel, const char* buf) {
    constexpr int keyW = 30, keyH = 17, gapX = 2, gapY = 1, left = 1, top = 45;

    clearScreen(tr(STR_NAME_TITLE));
    char preview[48];
    snprintf(preview, sizeof(preview), "%s: %s_", tr(STR_NAME_LABEL), buf);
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
            /* texte toujours blanc ; lettres en 8x16, commandes (SPC, DEL, OK) en 6x12 */
            const PixelFont& kf = (k.kind == KB_CHAR) ? kFont8x16 : kFont6x12;
            drawText(kf, k.label, x + w / 2, y + (keyH - kf.height) / 2, COL_FG, bg, 1, Align::Center);
            if(!active) tft.drawRoundRect(x, y, w, keyH, 2, COL_DIM); /* liseré dessiné après le texte : jamais mordu par la cellule du glyphe */
            col += k.span;
        }
    }
    drawFooter(tr(STR_FOOT_KEYBOARD));
}

/* Retire les espaces de tete et de queue. */
void trim(char* buf) {
    size_t len = strlen(buf);
    while(len > 0 && buf[len - 1] == ' ') buf[--len] = '\0';
    size_t first = 0;
    while(buf[first] == ' ') ++first;
    if(first > 0) memmove(buf, buf + first, strlen(buf + first) + 1);
}

}  // namespace

bool editProfileName(char* target) {
    const KbRow* rows = kbLayout(settings().keyboardLayout);
    char buf[kProfileNameLen + 1] = {0};
    profileCopyName(buf, target);
    int length = (int)strlen(buf);
    KbPos sel = {kKbFirstLetterRow, 0};

    for(;;) {
        drawKeyboard(rows, sel, buf);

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
                if(length < kProfileNameLen) {
                    buf[length++] = k.label[0];
                    buf[length] = '\0';
                }
                break;
            case KB_SPACE:
                if(length < kProfileNameLen) {
                    buf[length++] = ' ';
                    buf[length] = '\0';
                }
                break;
            case KB_DEL:
                if(length > 0) buf[--length] = '\0';
                break;
            default: /* KB_OK */
                trim(buf);
                length = (int)strlen(buf);
                if(length == 0) {
                    showMessage(tr(STR_NAME_TITLE), COL_WARN, tr(STR_NAME_EMPTY));
                } else {
                    profileCopyName(target, buf);
                    return true;
                }
                break;
            }
        }
    }
}

bool editBarcode(char* target) {
    char buf[kBarcodeLen + 1];
    strncpy(buf, target, kBarcodeLen);
    buf[kBarcodeLen] = '\0';
    /* Garantit un format valide pour l'edition. */
    if(buf[0] < 'A' || buf[0] > 'Z') buf[0] = 'A';
    for(int i = 1; i < kBarcodeLen; i++)
        if(buf[i] < '0' || buf[i] > '9') buf[i] = '0';

    int cur = 0; /* 0..16 = caracteres, 17 = bouton OK */
    for(;;) {
        clearScreen(tr(STR_BARCODE_TITLE));
        for(int i = 0; i < kBarcodeLen; i++) {
            const int x = 8 + i * 18;
            const char s[2] = {buf[i], 0};
            const uint16_t bg = (i == cur) ? COL_SEL : COL_BG;
            if(i == cur) tft.fillRect(x - 1, 44, 18, 36, COL_SEL);
            drawText(kFont8x16, s, x, 46, COL_FG, bg, 2); /* chiffres 16x32 */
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
