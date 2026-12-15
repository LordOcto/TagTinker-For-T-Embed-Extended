#include "i18n.h"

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
