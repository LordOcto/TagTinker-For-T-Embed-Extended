#include "i18n.h"

#include <string.h>

namespace {

/* Une table par langue : les textes restent en flash (const), aucun usage du tas. */
const char* const kTextEn[] = {
#define X(id, en, fr) en,
#include "strings.def"
#undef X
};

const char* const kTextFr[] = {
#define X(id, en, fr) fr,
#include "strings.def"
#undef X
};

const char* const* const kTables[(int)Lang::COUNT] = {kTextEn, kTextFr};
const char* const kLanguageNames[(int)Lang::COUNT] = {"English", "Francais"};
const char* const kLanguageCodes[(int)Lang::COUNT] = {"en", "fr"};

static_assert(sizeof(kTextEn) / sizeof(kTextEn[0]) == STR_COUNT, "table EN incomplete");
static_assert(sizeof(kTextFr) / sizeof(kTextFr[0]) == STR_COUNT, "table FR incomplete");

/* Anglais par defaut au premier demarrage. */
Lang g_lang = Lang::EN;

}  // namespace

void i18nSetLanguage(Lang lang) {
    g_lang = ((int)lang < (int)Lang::COUNT) ? lang : Lang::EN;
}

Lang i18nLanguage() {
    return g_lang;
}

const char* tr(StrId id) {
    if((unsigned)id >= (unsigned)STR_COUNT) return "";
    return kTables[(int)g_lang][id];
}

const char* i18nLanguageName(Lang lang) {
    return ((int)lang < (int)Lang::COUNT) ? kLanguageNames[(int)lang] : "";
}

const char* i18nLanguageCode(Lang lang) {
    return ((int)lang < (int)Lang::COUNT) ? kLanguageCodes[(int)lang] : "en";
}

bool i18nLanguageFromCode(const char* code, Lang* out) {
    if(!code) return false;
    for(int i = 0; i < (int)Lang::COUNT; i++) {
        const char* c = kLanguageCodes[i];
        size_t n = strlen(c);
        if(strlen(code) != n) continue;
        bool same = true;
        for(size_t k = 0; k < n; k++) {
            char a = code[k], b = c[k];
            if(a >= 'A' && a <= 'Z') a = (char)(a - 'A' + 'a');
            if(a != b) { same = false; break; }
        }
        if(same) { *out = (Lang)i; return true; }
    }
    return false;
}
