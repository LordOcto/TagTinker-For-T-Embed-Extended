#include "profiles.h"

#include <stdio.h>
#include <string.h>

#include "config_store.h"
#include "nvs_store.h"

namespace {

ProfileList g_list;
CurrentLabel g_label;

void keyNames(uint8_t i, char* bcKey, char* nameKey, size_t n) {
    snprintf(bcKey, n, "p%ubc", (unsigned)i);
    snprintf(nameKey, n, "p%unm", (unsigned)i);
}

}  // namespace

ProfileList& profiles() {
    return g_list;
}

void profilesLoad() {
    Preferences& p = nvs();
    g_list = ProfileList();

    for(uint8_t i = 0; i < kMaxProfiles; ++i) {
        char bcKey[8], nameKey[8];
        keyNames(i, bcKey, nameKey, sizeof(bcKey));

        char barcode[kBarcodeLen + 1] = {0};
        p.getString(bcKey, barcode, sizeof(barcode));
        if(!tagtinker_is_barcode_valid(barcode)) break; /* profil absent ou corrompu : fin de liste */

        LabelProfile item = {};
        memcpy(item.barcode, barcode, sizeof(item.barcode));
        char name[kProfileNameLen + 1] = {0};
        p.getString(nameKey, name, sizeof(name));
        if(name[0] == '\0') snprintf(name, sizeof(name), "LABEL %u", (unsigned)(i + 1));
        profileCopyName(item.name, name);

        g_list.items[g_list.count++] = item;
    }

    if(g_list.count == 0) {
        /* Migration de l'ancienne cle unique "bc". */
        char legacy[kBarcodeLen + 1] = {0};
        p.getString("bc", legacy, sizeof(legacy));
        if(tagtinker_is_barcode_valid(legacy)) {
            LabelProfile item = {};
            memcpy(item.barcode, legacy, sizeof(item.barcode));
            profileCopyName(item.name, "LABEL 1");
            g_list.items[0] = item;
            g_list.count = 1;
            profilesSave();
        }
    }

    const uint8_t active = p.getUChar("pact", 0);
    g_list.active = (g_list.count > 0 && active < g_list.count) ? active : 0;
    labelRefresh();
}

void profilesSave() {
    Preferences& p = nvs();
    p.putUChar("pcount", g_list.count);
    p.putUChar("pact", g_list.active);
    for(uint8_t i = 0; i < kMaxProfiles; ++i) {
        char bcKey[8], nameKey[8];
        keyNames(i, bcKey, nameKey, sizeof(bcKey));
        if(i < g_list.count) {
            p.putString(bcKey, g_list.items[i].barcode);
            p.putString(nameKey, g_list.items[i].name);
        } else {
            p.remove(bcKey);
            p.remove(nameKey);
        }
    }
    /* Cle historique conservee pour la compatibilite avec les anciennes versions. */
    if(g_list.count) p.putString("bc", g_list.activeBarcode());
    else p.remove("bc");
    configMirror();
}

const CurrentLabel& currentLabel() {
    return g_label;
}

void labelRefresh() {
    g_label = CurrentLabel();
    if(g_list.count == 0) return; /* aucun profil enregistre : aucune etiquette active */
    const char* barcode = g_list.activeBarcode();
    if(!tagtinker_is_barcode_valid(barcode)) return;
    if(!tagtinker_barcode_to_plid(barcode, g_label.plid)) return;
    tagtinker_barcode_to_profile(barcode, &g_label.profile);
    g_label.valid = true;
}

bool labelSendable(const TagTinkerTagProfile& p, StrId* why) {
    if(!p.known) {
        *why = STR_SEND_UNKNOWN;
        return false;
    }
    if(p.type_code == TAGTINKER_TYPE_SMARTAG_COLOR_26) {
        *why = STR_SEND_SMARTAG;
        return false;
    }
    if(p.kind != TagTinkerTagKindDotMatrix || p.width == 0 || p.height == 0) {
        *why = STR_SEND_SEGMENT;
        return false;
    }
    return true;
}

StrId labelColorText(TagTinkerTagColor c) {
    switch(c) {
    case TagTinkerTagColorRed: return STR_COLOR_RED;
    case TagTinkerTagColorYellow: return STR_COLOR_YELLOW;
    default: return STR_COLOR_MONO;
    }
}
