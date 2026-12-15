/* Menu principal, avertissement, a propos. */
#include <stdio.h>

#include "app_config.h"
#include "display.h"
#include "i18n.h"
#include "screens.h"
#include "ui.h"

namespace {

enum { MAIN_LABELS, MAIN_SEND, MAIN_CREATE, MAIN_SETTINGS, MAIN_ABOUT, MAIN_COUNT };

void mainLabel(int idx, char* out, size_t n) {
    static const StrId ids[MAIN_COUNT] = {STR_MENU_LABELS, STR_MENU_SEND, STR_MENU_CREATE, STR_MENU_SETTINGS, STR_MENU_ABOUT};
    snprintf(out, n, "%s", tr(ids[idx]));
}

}  // namespace

void screenWarning() {
    showMessage(tr(STR_WARN_TITLE), COL_WARN, tr(STR_WARN_1), tr(STR_WARN_2), tr(STR_WARN_3), tr(STR_WARN_4));
}

void screenAbout() {
    showMessage(tr(STR_MENU_ABOUT), COL_FG, tr(STR_ABOUT_1), tr(STR_ABOUT_2), tr(STR_ABOUT_3), tr(STR_ABOUT_4));
}

void screenCreateContent() {
    showMessage(tr(STR_MENU_CREATE), COL_WARN, tr(STR_FEATURE_SOON));
}

void runMainMenu() {
    static int sel = 0;
    sel = runList(TAGTINKER_MAIN_TITLE, mainLabel, MAIN_COUNT, sel);
    switch(sel) {
    case MAIN_LABELS: screenLabelManagement(); break;
    case MAIN_SEND: screenSend(); break;
    case MAIN_CREATE: screenCreateContent(); break;
    case MAIN_SETTINGS: screenSettings(); break;
    case MAIN_ABOUT: screenAbout(); break;
    default: break; /* appui long au menu principal : rien */
    }
    if(sel < 0) sel = 0;
}
