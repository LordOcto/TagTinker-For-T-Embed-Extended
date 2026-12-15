#include "ui.h"

#include <stdio.h>

#include "display.h"
#include "i18n.h"
#include "input.h"
#include "settings.h"
#include "text.h"

int runList(const char* title, LabelFn label, int count, int start, const char* footer,
            SelectFn onSelect) {
    constexpr int ROW_H = 20;
    constexpr int TOP = 26;
    constexpr int VISIBLE = 6;
    int sel = start;
    if(sel < 0 || sel >= count) sel = 0;
    int first = 0;
    int notified = -1;

    for(;;) {
        if(onSelect && sel != notified) {
            notified = sel;
            onSelect(sel);
        }
        if(sel < first) first = sel;
        if(sel >= first + VISIBLE) first = sel - VISIBLE + 1;

        clearScreen(title);
        for(int i = 0; i < VISIBLE && (first + i) < count; i++) {
            const int idx = first + i;
            const int y = TOP + i * ROW_H;
            char buf[64];
            label(idx, buf, sizeof(buf));
            const uint16_t bg = (idx == sel) ? COL_SEL : COL_BG;
            if(idx == sel) tft.fillRect(0, y, SCR_W, ROW_H, COL_SEL);
            drawText(kFont8x16, buf, 8, y + 2, COL_FG, bg, 1, Align::Left, SCR_W - 16);
        }
        if(count > VISIBLE) {
            /* Compteur dans l'en-tete, a gauche de la pastille batterie, s'il reste de la place. */
            char pos[16];
            snprintf(pos, sizeof(pos), "%d/%d", sel + 1, count);
            const int counterW = fontTextWidth(kFont6x12, pos);
            const int counterRight = SCR_W - BADGE_W - 2;
            const int maxTitle = SCR_W - BADGE_W - 10;
            int titleW = fontTextWidth(kFont8x16, title);
            if(titleW > maxTitle) titleW = maxTitle;
            if(6 + titleW + 6 + counterW <= counterRight)
                drawText(kFont6x12, pos, counterRight, 5, COL_FG, COL_HEAD, 1, Align::Right);
        }
        drawFooter(footer ? footer : tr(STR_FOOT_LIST));

        const Ev e = waitEvent();
        if(e == EV_CW) sel = (sel + 1) % count;
        else if(e == EV_CCW) sel = (sel + count - 1) % count;
        else if(e == EV_CLICK) return sel;
        else if(e == EV_LONG) return -1;
    }
}

void showMessage(const char* title, uint16_t color, const char* l1, const char* l2, const char* l3,
                 const char* l4) {
    clearScreen(title);
    const char* lines[4] = {l1, l2, l3, l4};
    for(int i = 0; i < 4; i++) {
        if(!lines[i]) continue;
        drawText(kFont8x16, lines[i], 8, 34 + i * 22, i == 0 ? color : COL_FG, COL_BG, 1, Align::Left, SCR_W - 16);
    }
    drawFooter(tr(STR_FOOT_CONTINUE));
    for(;;) {
        const Ev e = waitEvent();
        if(e == EV_CLICK || e == EV_LONG) break;
    }
}

void runAdjust(const AdjustSpec& s) {
    for(;;) {
        char text[40];
        snprintf(text, sizeof(text), "%s: %u%s", s.label, (unsigned)*s.value, s.suffix ? s.suffix : "");
        clearScreen(s.title);
        drawText(kFont8x16, text, 8, 42, COL_FG, COL_BG, 1, Align::Left, SCR_W - 16);
        tft.drawRect(8, 78, 304, 18, COL_DIM);
        const uint16_t fillWidth = (uint16_t)(300U * (uint32_t)(*s.value - s.min) / (uint32_t)(s.max - s.min));
        if(fillWidth > 0U) tft.fillRect(10, 80, fillWidth, 14, s.barColor);
        drawFooter(s.footer);

        const Ev e = waitEvent();
        if(e == EV_LONG) {
            settingsSave();
            if(s.onChange) s.onChange();
            return;
        }
        if(e == EV_CW) {
            *s.value = ((uint16_t)*s.value + s.step > s.max) ? s.max : (uint8_t)(*s.value + s.step);
            if(s.onChange) s.onChange();
        } else if(e == EV_CCW) {
            *s.value = (*s.value < (uint16_t)s.min + s.step) ? s.min : (uint8_t)(*s.value - s.step);
            if(s.onChange) s.onChange();
        }
    }
}
