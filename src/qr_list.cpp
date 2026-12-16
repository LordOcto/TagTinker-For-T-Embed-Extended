#include "qr_list.h"

#include <string.h>

const char kQrDemoText[] = "https://github.com/LordOcto/TagTinker-For-T-Embed-Extended";

static_assert(sizeof(kQrDemoText) - 1 <= kQrTextMax, "the demo text must fit the editor limit");

namespace {

void copyText(char* dst, const char* src) {
    strncpy(dst, src, kQrTextMax);
    dst[kQrTextMax] = '\0';
}

}  // namespace

int QrList::find(const char* text) const {
    if(!text) return -1;
    for(uint8_t i = 0; i < count; ++i)
        if(strncmp(items[i], text, kQrTextMax) == 0) return i;
    return -1;
}

QrAdd QrList::add(const char* text, int* index) {
    if(!text || text[0] == '\0') return QrAdd::Empty;
    const int existing = find(text);
    if(existing >= 0) {
        if(index) *index = existing;
        return QrAdd::Duplicate;
    }
    if(count >= kMaxSavedQr) return QrAdd::Full;
    copyText(items[count], text);
    if(index) *index = count;
    ++count;
    return QrAdd::Saved;
}

QrAdd QrList::replace(uint8_t idx, const char* text) {
    if(!text || text[0] == '\0') return QrAdd::Empty;
    if(idx >= count) return QrAdd::Full; /* nothing to replace: treated like a refusal */
    const int existing = find(text);
    if(existing >= 0 && existing != idx) return QrAdd::Duplicate;
    copyText(items[idx], text);
    return QrAdd::Saved;
}

void QrList::remove(uint8_t idx) {
    if(idx >= count) return;
    for(uint8_t i = idx; (uint8_t)(i + 1) < count; ++i) memcpy(items[i], items[i + 1], sizeof(items[i]));
    --count;
    memset(items[count], 0, sizeof(items[count]));
}
