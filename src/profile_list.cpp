#include "profile_list.h"

#include <string.h>

const char kDefaultBarcode[kBarcodeLen + 1] = "A0000000000000000";

void profileCopyName(char* dst, const char* src) {
    strncpy(dst, src, kProfileNameLen);
    dst[kProfileNameLen] = '\0';
}

const char* ProfileList::activeBarcode() const {
    return (count > 0 && active < count) ? items[active].barcode : kDefaultBarcode;
}

bool ProfileList::add(const LabelProfile& item) {
    if(count >= kMaxProfiles) return false;
    items[count] = item;
    active = count;
    ++count;
    return true;
}

void ProfileList::select(uint8_t idx) {
    if(idx < count) active = idx;
}

void ProfileList::remove(uint8_t idx) {
    if(idx >= count) return;
    const bool deletedActive = (idx == active);
    for(uint8_t i = idx; (uint8_t)(i + 1) < count; ++i) items[i] = items[i + 1];
    --count;
    memset(&items[count], 0, sizeof(items[count]));

    if(count == 0) {
        active = 0;
    } else if(idx < active) {
        --active;                       /* the active profile moved down by one slot */
    } else if(deletedActive && active >= count) {
        active = count - 1;             /* the next one takes its place, otherwise the last one */
    }
}
