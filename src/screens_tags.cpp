/* Tag profile management: select, add, rename, delete. Also hosts the hidden barcode actions. */
#include <stdio.h>
#include <string.h>

#include "dev_mode.h"
#include "display.h"
#include "i18n.h"
#include "input.h"
#include "keyboard.h"
#include "profiles.h"
#include "screens.h"
#include "secret_codes.h"
#include "text.h"
#include "ui.h"

namespace {

enum { LM_SELECT, LM_ADD, LM_RENAME, LM_DELETE, LM_BACK, LM_COUNT };

/* Runs the action bound to a hidden barcode (see secret_codes.h). */
void runSecretAction(SecretAction action) {
    switch(action) {
    case SecretAction::DevMode: {
        const bool enable = !devModeEnabled();
        devModeSet(enable);
        if(enable) showMessage(tr(STR_DEV_MODE), COL_OK, tr(STR_DEV_MODE_ON), tr(STR_DEV_MODE_HINT));
        else showMessage(tr(STR_DEV_MODE), COL_WARN, tr(STR_DEV_MODE_OFF));
        break;
    }
    case SecretAction::None: break;
    }
}

void showCurrentLabelInfo() {
    labelRefresh();
    const CurrentLabel& label = currentLabel();
    if(!label.valid) {
        showMessage(tr(STR_BARCODE), COL_ERR, tr(STR_BARCODE_INVALID));
        return;
    }
    const TagTinkerTagProfile& p = label.profile;
    if(!p.known) {
        char l2[40];
        snprintf(l2, sizeof(l2), tr(STR_LABEL_TAG_TYPE), (unsigned)p.type_code);
        showMessage(tr(STR_LABEL_UNKNOWN), COL_WARN, tr(STR_LABEL_NO_PROFILE), l2, tr(STR_LABEL_CHECK));
        return;
    }
    char l1[48], l2[48], l3[48];
    snprintf(l1, sizeof(l1), "%s", p.model_name ? p.model_name : "?");
    if(p.width && p.height) snprintf(l2, sizeof(l2), tr(STR_LABEL_DISPLAY), (unsigned)p.width, (unsigned)p.height);
    else snprintf(l2, sizeof(l2), "%s", tr(STR_LABEL_SEGMENT));
    snprintf(l3, sizeof(l3), tr(STR_LABEL_COLORS), tr(labelColorText(p.color)));

    StrId why = STR_NONE;
    if(!labelSendable(p, &why)) showMessage(tr(STR_LABEL_DETECTED), COL_WARN, l1, l2, l3, tr(why));
    else showMessage(tr(STR_LABEL_DETECTED), COL_OK, l1, l2, l3, tr(STR_LABEL_READY));
}

/* Profile list plus a trailing "Back" row. */
void profileListLabel(int idx, char* out, size_t n) {
    const ProfileList& list = profiles();
    if(idx < list.count) snprintf(out, n, "%c %s", idx == list.active ? '*' : ' ', list.items[idx].name);
    else snprintf(out, n, "%s", tr(STR_BACK));
}

/* Picks a profile; returns -1 when cancelled or "Back" is chosen. */
int pickProfile(StrId title, StrId footer) {
    const ProfileList& list = profiles();
    const int sel = runList(tr(title), profileListLabel, list.count + 1, list.active, tr(footer));
    return (sel < 0 || sel >= list.count) ? -1 : sel;
}

void selectProfile() {
    ProfileList& list = profiles();
    if(!list.count) {
        showMessage(tr(STR_MENU_LABELS), COL_WARN, tr(STR_PROFILES_NONE));
        return;
    }
    const int sel = pickProfile(STR_LM_SELECT, STR_FOOT_ACTIVATE);
    if(sel < 0) return;
    list.select((uint8_t)sel);
    profilesSave();
    showCurrentLabelInfo();
}

void addProfile() {
    ProfileList& list = profiles();
    if(list.count >= kMaxProfiles) {
        char l2[32];
        snprintf(l2, sizeof(l2), tr(STR_PROFILES_MAX), (unsigned)kMaxProfiles);
        showMessage(tr(STR_LM_ADD), COL_WARN, tr(STR_PROFILES_FULL), l2);
        return;
    }
    LabelProfile item = {};
    strcpy(item.barcode, kDefaultBarcode);
    if(!editBarcode(item.barcode)) return;
    const SecretAction secret = secretCodeLookup(item.barcode);
    if(secret != SecretAction::None) {
        runSecretAction(secret);
        return; /* a hidden code never creates a profile */
    }
    if(!tagtinker_is_barcode_valid(item.barcode)) {
        showMessage(tr(STR_BARCODE), COL_ERR, tr(STR_BARCODE_INVALID));
        return;
    }
    snprintf(item.name, sizeof(item.name), "TAG %u", (unsigned)(list.count + 1));
    if(!editProfileName(item.name)) return;
    list.add(item);
    profilesSave();
    showCurrentLabelInfo();
}

void renameProfile() {
    ProfileList& list = profiles();
    if(!list.count) {
        showMessage(tr(STR_TITLE_RENAME), COL_WARN, tr(STR_PROFILES_NONE));
        return;
    }
    const int sel = pickProfile(STR_LM_RENAME, STR_FOOT_EDIT);
    if(sel < 0) return;
    if(editProfileName(list.items[sel].name)) profilesSave();
}

void deleteProfile() {
    ProfileList& list = profiles();
    if(!list.count) {
        showMessage(tr(STR_TITLE_DELETE), COL_WARN, tr(STR_PROFILES_NONE));
        return;
    }
    const int sel = pickProfile(STR_LM_DELETE, STR_FOOT_DELETE);
    if(sel < 0) return;

    clearScreen(tr(STR_DELETE_CONFIRM_TITLE));
    drawText(kFont8x16, list.items[sel].name, 160, 54, COL_WARN, COL_BG, 1, Align::Center, SCR_W - 16);
    drawText(kFont8x16, tr(STR_CLICK_DELETE), 160, 84, COL_FG, COL_BG, 1, Align::Center, SCR_W - 16);
    drawFooter(tr(STR_FOOT_CANCEL));
    for(;;) {
        const Ev e = waitEvent();
        if(e == EV_LONG) return;
        if(e == EV_CLICK) break;
    }

    list.remove((uint8_t)sel);
    labelRefresh();
    profilesSave();
}

void labelManagementLabel(int idx, char* out, size_t n) {
    static const StrId ids[LM_COUNT] = {STR_LM_SELECT, STR_LM_ADD, STR_LM_RENAME, STR_LM_DELETE, STR_BACK};
    snprintf(out, n, "%s", tr(ids[idx]));
}

}  // namespace

void screenTagManagement() {
    int sel = 0;
    for(;;) {
        sel = runList(tr(STR_MENU_LABELS), labelManagementLabel, LM_COUNT, sel);
        if(sel < 0 || sel == LM_BACK) return;
        switch(sel) {
        case LM_SELECT: selectProfile(); break;
        case LM_ADD: addProfile(); break;
        case LM_RENAME: renameProfile(); break;
        case LM_DELETE: deleteProfile(); break;
        }
    }
}
