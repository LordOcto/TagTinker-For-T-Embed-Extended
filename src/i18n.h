/*
 * Internationalisation : textes identifies par un enum, une table par langue.
 * Les textes sont declares une seule fois dans strings.def.
 */
#pragma once

#include <stdint.h>

enum StrId : uint16_t {
#define X(id, en, fr, es, it, pt, de) STR_##id,
#include "strings.def"
#undef X
    STR_COUNT
};

/* L'ordre correspond a l'ordre des colonnes de strings.def. */
/* Les valeurs sont enregistrées en mémoire NVS : ne jamais réordonner, ajouter à la fin. */
enum class Lang : uint8_t { EN = 0, FR = 1, ES = 2, IT = 3, PT = 4, DE = 5, COUNT };

void i18nSetLanguage(Lang lang);
Lang i18nLanguage();

/* Texte dans la langue courante. Ne retourne jamais NULL. */
const char* tr(StrId id);

/* Nom de la langue dans sa propre langue (non traduit). */
const char* i18nLanguageName(Lang lang);

/* Code court stable ("en", "fr"...) utilise dans le fichier de configuration. */
const char* i18nLanguageCode(Lang lang);
bool i18nLanguageFromCode(const char* code, Lang* out); /* insensible a la casse */
