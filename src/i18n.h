/*
 * Internationalisation: texts identified by an enum, one table per language.
 * The texts are declared once in strings.def.
 */
#pragma once

#include <stdint.h>

enum StrId : uint16_t {
#define X(id, en, fr, es, it, pt, de) STR_##id,
#include "strings.def"
#undef X
    STR_COUNT
};

/* The order matches the column order of strings.def. */
/* The values are stored in NVS memory: never reorder, append at the end. */
enum class Lang : uint8_t { EN = 0, FR = 1, ES = 2, IT = 3, PT = 4, DE = 5, COUNT };

void i18nSetLanguage(Lang lang);
Lang i18nLanguage();

/* Text in the current language. Never returns NULL. */
const char* tr(StrId id);

/* Name of the language in its own language (not translated). */
const char* i18nLanguageName(Lang lang);

/* Stable short code ("en", "fr"...) used in the configuration file. */
const char* i18nLanguageCode(Lang lang);
bool i18nLanguageFromCode(const char* code, Lang* out); /* case-insensitive */
