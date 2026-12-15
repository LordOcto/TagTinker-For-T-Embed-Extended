/* Outils de developpement (menu Avance) : apercu de maquettes PNG, page de test des polices. */
#include <stdio.h>
#include <string.h>

#include "bmp_format.h"
#include "display.h"
#include "file_names.h"
#include "font.h"
#include "i18n.h"
#include "input.h"
#include "png_view.h"
#include "screens.h"
#include "sdcard.h"
#include "text.h"
#include "ui.h"

namespace {

/* ---- Apercu PNG ---- */

const FileList* g_pngList = nullptr;

bool isPng(const char* name) { return fileHasExtension(name, "png"); }

void pngLabel(int idx, char* out, size_t n) {
    snprintf(out, n, "%s", g_pngList->names[idx]);
}

/* Efface l'ecran et affiche une maquette ; retourne STR_NONE ou l'erreur. */
StrId showMockup(const char* name) {
    char path[96];
    snprintf(path, sizeof(path), "%s/%s", MOCKUP_DIR, name);
    tft.fillScreen(COL_BG);
    return pngShowFile(path);
}

/* ---- Test des polices ---- */

constexpr int kFontPages = 2;

/* Dessine tous les glyphes de la police, cols par ligne, a partir de y. Retourne le y suivant. */
int drawCharset(const PixelFont& font, int y, int cols) {
    char line[64 * 4 + 1];
    size_t len = 0;
    int inLine = 0;
    auto flush = [&]() {
        if(len == 0) return;
        line[len] = '\0';
        drawText(font, line, 0, y, COL_FG, COL_BG);
        y += font.height;
        len = 0;
        inLine = 0;
    };
    for(uint32_t cp = 32; cp <= 255; cp++) {
        if(!fontHasGlyph(cp)) continue;
        len += utf8Encode(cp, line + len);
        if(++inLine == cols) flush();
    }
    flush();
    return y;
}

void drawFontPage(int page) {
    clearScreen(tr(STR_ADV_FONTS));
    char tag[16];
    snprintf(tag, sizeof(tag), "%s %d/%d", page == 0 ? "8x16" : "6x12", page + 1, kFontPages);
    drawText(kFont6x12, tag, SCR_W - BADGE_W - 2, 5, COL_FG, COL_HEAD, 1, Align::Right);

    if(page == 0) {
        int y = drawCharset(kFont8x16, 26, SCR_W / kFont8x16.width);
        drawText(kFont8x16, "Größe ¿Qué? Ação", 0, y + 4, COL_WARN, COL_BG, 2);
    } else {
        int y = drawCharset(kFont6x12, 26, SCR_W / kFont6x12.width);
        drawText(kFont6x12, tr(STR_FOOT_LIST), 4, y + 6, COL_DIM, COL_BG, 1, Align::Left, SCR_W - 8);
        drawText(kFont6x12, tr(STR_FOOT_KEYBOARD), 4, y + 20, COL_DIM, COL_BG, 1, Align::Left, SCR_W - 8);
        drawText(kFont8x16, tr(STR_LABEL_READY), 4, y + 38, COL_FG, COL_BG, 1, Align::Left, SCR_W - 8);
        drawText(kFont8x16, tr(STR_SEND_SEGMENT), 4, y + 58, COL_OK, COL_BG, 1, Align::Left, SCR_W - 8);
    }
    drawFooter(tr(STR_FOOT_FONT));
}

}  // namespace

void screenPngPreview() {
    if(!sdInit()) {
        showMessage(tr(STR_SD_TITLE), COL_ERR, tr(STR_SD_NOT_FOUND), tr(STR_SD_USE_FAT32));
        return;
    }
    sdEnsureDir("/tagtinker");
    sdEnsureDir(MOCKUP_DIR);

    FileList files;
    if(!fileListScan(files, MOCKUP_DIR, isPng)) {
        showMessage(tr(STR_PNG_TITLE), COL_ERR, tr(STR_ERR_MEMORY));
        return;
    }
    if(files.count == 0) {
        fileListFree(files);
        showMessage(tr(STR_PNG_NONE_1), COL_WARN, tr(STR_PNG_NONE_2), MOCKUP_DIR, tr(STR_NOBMP_RETRY));
        return;
    }

    g_pngList = &files;
    int idx = runList(tr(STR_PNG_TITLE), pngLabel, files.count, 0);
    g_pngList = nullptr;
    if(idx < 0) {
        fileListFree(files);
        return;
    }

    /* Visionneuse : molette = image suivante / precedente, clic = recharger, appui long = quitter.
     * Aucun texte n'est ajoute sur l'image, la pastille batterie est masquee : c'est la maquette brute. */
    displayShowBadge(false);
    bool done = false;
    while(!done) {
        const StrId err = showMockup(files.names[idx]);
        if(err != STR_NONE) {
            displayShowBadge(true);
            showMessage(tr(STR_PNG_TITLE), COL_ERR, tr(err), files.names[idx]);
            displayShowBadge(false);
        }
        for(;;) {
            const Ev e = waitEvent();
            if(e == EV_LONG) { done = true; break; }
            if(e == EV_CW) { idx = (idx + 1) % files.count; break; }
            if(e == EV_CCW) { idx = (idx + files.count - 1) % files.count; break; }
            if(e == EV_CLICK) break; /* recharge le fichier (utile si on vient de le remplacer sur la SD) */
        }
    }
    displayShowBadge(true);
    fileListFree(files);
}

void screenFontTest() {
    int page = 0;
    for(;;) {
        drawFontPage(page);
        const Ev e = waitEvent();
        if(e == EV_LONG) return;
        if(e == EV_CLICK || e == EV_CW) page = (page + 1) % kFontPages;
        else if(e == EV_CCW) page = (page + kFontPages - 1) % kFontPages;
    }
}
