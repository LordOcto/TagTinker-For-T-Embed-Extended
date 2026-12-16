/*
 * Tag profiles: in-memory list + NVS persistence + decoded current tag.
 */
#pragma once

#include "i18n.h"
#include "profile_list.h"
#include "tagtinker_proto.h"

/* Single list of profiles (loaded by profilesLoad()). */
ProfileList& profiles();

/* Loads from NVS (with migration of the old single barcode "bc"). */
void profilesLoad();

/* Writes the list, the active profile and the historical "bc" key to NVS. */
void profilesSave();

/* Tag decoded from the active profile. */
struct CurrentLabel {
    bool valid = false;               /* a profile exists and its barcode can be decoded */
    TagTinkerTagProfile profile = {}; /* model, size, colors */
    uint8_t plid[4] = {0, 0, 0, 0};
};

const CurrentLabel& currentLabel();

/* Call again after any change of the active profile. */
void labelRefresh();

/* true if an image can be sent to this model; otherwise why = explanation text. */
bool labelSendable(const TagTinkerTagProfile& profile, StrId* why);

/* "black/white/..." text matching the tag color. */
StrId labelColorText(TagTinkerTagColor color);
