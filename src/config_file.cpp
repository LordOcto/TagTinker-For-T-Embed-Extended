#include "config_file.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "tagtinker_proto.h"

namespace {

/* ---- Tables partagees par l'ecriture et la lecture : une seule source de verite ---- */

struct NumKey {
    const char* key;
    uint8_t Settings::*field;
    uint8_t min, max;
};

const NumKey kNumKeys[] = {
    {"screen_brightness", &Settings::brightness, 0, 100},
    {"screen_rotation", &Settings::rotation, 1, 3},
    {"encoder_inverted", &Settings::encInvert, 0, 1},
    {"data_repeats", &Settings::dataRepeats, kRepeatsMin, kRepeatsMax},
    {"led_brightness", &Settings::ledBrightness, 0, 100},
    {"led_speed", &Settings::ledSpeed, kLedSpeedMin, kLedSpeedMax},
    {"led_custom_r", &Settings::ledR, 0, 255},
    {"led_custom_g", &Settings::ledG, 0, 255},
    {"led_custom_b", &Settings::ledB, 0, 255},
    {"led_load_enabled", &Settings::ledLoadEnabled, 0, 1},
    {"led_load_custom_r", &Settings::ledLoadR, 0, 255},
    {"led_load_custom_g", &Settings::ledLoadG, 0, 255},
    {"led_load_custom_b", &Settings::ledLoadB, 0, 255},
};

const char* const kColorNames[kLedColorCount] = {"red",  "green",  "blue",   "cyan",   "magenta",
                                                 "yellow", "white", "orange", "purple", "custom"};
const char* const kEffectNames[LED_FX_COUNT] = {"static", "rainbow", "pulse", "comet", "scanner", "breathing"};
const char* const kCompressionNames[CMP_COUNT] = {"auto", "raw", "rle"};
const char* const kKeyboardNames[2] = {"azerty", "qwerty"};

struct NameKey {
    const char* key;
    uint8_t Settings::*field;
    const char* const* names;
    uint8_t count;
};

const NameKey kNameKeys[] = {
    {"keyboard", &Settings::keyboardLayout, kKeyboardNames, 2},
    {"compression", &Settings::compression, kCompressionNames, CMP_COUNT},
    {"led_color", &Settings::ledColor, kColorNames, kLedColorCount},
    {"led_effect", &Settings::ledEffect, kEffectNames, LED_FX_COUNT},
    {"led_load_color", &Settings::ledLoadColor, kColorNames, kLedColorCount},
};

constexpr size_t kLineMax = 96;

/* ---- Utilitaires de texte ---- */

bool equalsIgnoreCase(const char* a, const char* b) {
    for(;; a++, b++) {
        char x = *a, y = *b;
        if(x >= 'A' && x <= 'Z') x = (char)(x - 'A' + 'a');
        if(y >= 'A' && y <= 'Z') y = (char)(y - 'A' + 'a');
        if(x != y) return false;
        if(x == '\0') return true;
    }
}

void trimInPlace(char* s) {
    size_t n = strlen(s);
    while(n > 0 && (s[n - 1] == ' ' || s[n - 1] == '\t' || s[n - 1] == '\r')) s[--n] = '\0';
    size_t first = 0;
    while(s[first] == ' ' || s[first] == '\t') ++first;
    if(first) memmove(s, s + first, strlen(s + first) + 1);
}

/* Entier decimal strict (chiffres seulement). */
bool parseUint(const char* s, long* out) {
    if(*s == '\0') return false;
    long v = 0;
    for(; *s; s++) {
        if(*s < '0' || *s > '9') return false;
        v = v * 10 + (*s - '0');
        if(v > 100000) return false;
    }
    *out = v;
    return true;
}

bool findName(const char* const* names, uint8_t count, const char* value, uint8_t* out) {
    for(uint8_t i = 0; i < count; i++) {
        if(equalsIgnoreCase(names[i], value)) {
            *out = i;
            return true;
        }
    }
    return false;
}

/* "profile.<n>.name" / "profile.<n>.barcode" : retourne 1..kMaxProfiles ou 0. */
int profileKey(const char* key, bool* isName) {
    if(strncmp(key, "profile.", 8) != 0) return 0;
    const char* p = key + 8;
    if(*p < '1' || *p > '0' + kMaxProfiles || p[1] != '.') return 0;
    const int n = *p - '0';
    if(strcmp(p + 2, "name") == 0) { *isName = true; return n; }
    if(strcmp(p + 2, "barcode") == 0) { *isName = false; return n; }
    return 0;
}

/* Ecriture bornee : memorise le debordement au lieu de tronquer silencieusement. */
struct Out {
    char* buf;
    size_t cap;
    size_t len;
    bool overflow;

    void put(const char* fmt, ...) __attribute__((format(printf, 2, 3)));
};

void Out::put(const char* fmt, ...) {
    if(overflow) return;
    va_list ap;
    va_start(ap, fmt);
    const int n = vsnprintf(buf + len, cap - len, fmt, ap);
    va_end(ap);
    if(n < 0 || (size_t)n >= cap - len) overflow = true;
    else len += (size_t)n;
}

}  // namespace

size_t configSerialize(const Settings& s, Lang language, const ProfileList& profiles,
                       const char* firmwareVersion, char* out, size_t cap) {
    if(!out || cap == 0) return 0;
    Out o = {out, cap, 0, false};
    out[0] = '\0';

    o.put("# TagTinker configuration: one key=value per line, '#' = comment.\n");
    o.put("# Edit it on a PC: changes are applied at the next start. Unknown keys are ignored.\n");
    o.put("# New firmware versions add any missing keys automatically (your values are kept).\n");
    o.put("config_version=%d\n", kConfigFormatVersion);
    o.put("firmware_version=%s\n", firmwareVersion ? firmwareVersion : "?");
    o.put("\nlanguage=%s\n", i18nLanguageCode(language));

    for(const NameKey& k : kNameKeys) {
        const uint8_t v = s.*(k.field);
        o.put("%s=%s\n", k.key, v < k.count ? k.names[v] : k.names[0]);
    }
    for(const NumKey& k : kNumKeys) o.put("%s=%u\n", k.key, (unsigned)(s.*(k.field)));

    if(profiles.count > 0) {
        o.put("\nprofile.active=%u\n", (unsigned)(profiles.active + 1));
        for(uint8_t i = 0; i < profiles.count; i++) {
            o.put("profile.%u.name=%s\n", (unsigned)(i + 1), profiles.items[i].name);
            o.put("profile.%u.barcode=%s\n", (unsigned)(i + 1), profiles.items[i].barcode);
        }
    }
    return o.overflow ? 0 : o.len;
}

ConfigResult configParse(const char* text, size_t len, Settings* settings, Lang* language,
                         ProfileList* profiles) {
    ConfigResult r;
    if(!text || !settings || !language || !profiles) return r;

    LabelProfile found[kMaxProfiles] = {};
    bool hasName[kMaxProfiles] = {false};
    bool hasBarcode[kMaxProfiles] = {false};
    long activeProfile = 0; /* 1..kMaxProfiles, 0 = non precise */
    bool seenNum[sizeof(kNumKeys) / sizeof(kNumKeys[0])] = {false};
    bool seenName[sizeof(kNameKeys) / sizeof(kNameKeys[0])] = {false};
    bool seenLanguage = false;

    size_t pos = 0;
    while(pos < len) {
        /* Extrait la ligne [pos, end) */
        size_t end = pos;
        while(end < len && text[end] != '\n') end++;
        const size_t lineLen = end - pos;
        char line[kLineMax];
        const bool tooLong = lineLen >= kLineMax;
        if(!tooLong) {
            memcpy(line, text + pos, lineLen);
            line[lineLen] = '\0';
        }
        pos = end + 1;

        if(tooLong) {
            if(text[end - lineLen] != '#') r.ignored++; /* ligne trop longue (hors commentaire) */
            continue;
        }

        trimInPlace(line);
        if(line[0] == '\0' || line[0] == '#') continue;

        char* eq = strchr(line, '=');
        if(!eq) { r.ignored++; continue; }
        *eq = '\0';
        char* key = line;
        char* value = eq + 1;
        trimInPlace(key);
        trimInPlace(value);

        /* ---- cles d'information ---- */
        if(strcmp(key, "config_version") == 0) {
            long v;
            if(parseUint(value, &v)) r.formatVersion = (int)v;
            r.recognized = true;
            continue;
        }
        if(strcmp(key, "firmware_version") == 0) {
            r.recognized = true;
            continue;
        }

        /* ---- langue ---- */
        if(strcmp(key, "language") == 0) {
            seenLanguage = true;
            Lang l;
            if(i18nLanguageFromCode(value, &l)) { *language = l; r.applied++; r.recognized = true; }
            else r.ignored++;
            continue;
        }

        /* ---- profils ---- */
        if(strcmp(key, "profile.active") == 0) {
            long v;
            if(parseUint(value, &v) && v >= 1 && v <= kMaxProfiles) { activeProfile = v; r.recognized = true; }
            else r.ignored++;
            continue;
        }
        bool isName = false;
        const int pn = profileKey(key, &isName);
        if(pn) {
            r.recognized = true;
            LabelProfile& p = found[pn - 1];
            if(isName) {
                profileCopyName(p.name, value);
                trimInPlace(p.name);
                hasName[pn - 1] = p.name[0] != '\0';
            } else if(tagtinker_is_barcode_valid(value)) {
                memcpy(p.barcode, value, sizeof(p.barcode));
                hasBarcode[pn - 1] = true;
            } else {
                r.ignored++;
            }
            continue;
        }

        /* ---- reglages numeriques ---- */
        bool done = false;
        for(size_t ki = 0; ki < sizeof(kNumKeys) / sizeof(kNumKeys[0]); ki++) {
            const NumKey& k = kNumKeys[ki];
            if(strcmp(key, k.key) != 0) continue;
            seenNum[ki] = true;
            long v;
            if(parseUint(value, &v) && v >= k.min && v <= k.max) {
                settings->*(k.field) = (uint8_t)v;
                r.applied++;
            } else {
                r.ignored++;
            }
            r.recognized = true;
            done = true;
            break;
        }
        if(done) continue;

        /* ---- reglages nommes ---- */
        for(size_t ki = 0; ki < sizeof(kNameKeys) / sizeof(kNameKeys[0]); ki++) {
            const NameKey& k = kNameKeys[ki];
            if(strcmp(key, k.key) != 0) continue;
            seenName[ki] = true;
            uint8_t idx;
            if(findName(k.names, k.count, value, &idx)) {
                settings->*(k.field) = idx;
                r.applied++;
            } else {
                r.ignored++;
            }
            r.recognized = true;
            done = true;
            break;
        }
        if(!done) r.ignored++; /* cle inconnue : probablement d'une version plus recente */
    }

    settingsSanitize(*settings);

    /* Cles de reglage connues mais absentes : le fichier vient d'une version plus ancienne. */
    for(size_t ki = 0; ki < sizeof(seenNum) / sizeof(seenNum[0]); ki++) if(!seenNum[ki]) r.missing++;
    for(size_t ki = 0; ki < sizeof(seenName) / sizeof(seenName[0]); ki++) if(!seenName[ki]) r.missing++;
    if(!seenLanguage) r.missing++;

    /* Profils : on ne remplace la liste que si au moins un profil est complet et valide. */
    ProfileList list;
    for(int i = 0; i < kMaxProfiles; i++) {
        if(!hasBarcode[i]) continue;
        if(!hasName[i]) snprintf(found[i].name, sizeof(found[i].name), "LABEL %c", (char)('1' + i));
        if(activeProfile == i + 1) list.active = list.count;
        list.items[list.count++] = found[i];
    }
    r.profiles = list.count;
    if(list.count > 0) {
        *profiles = list;
        r.profilesReplaced = true;
    }
    return r;
}

uint32_t configCrc32(const uint8_t* data, size_t len) {
    uint32_t crc = 0xFFFFFFFFu;
    for(size_t i = 0; i < len; i++) {
        crc ^= data[i];
        for(int b = 0; b < 8; b++) crc = (crc >> 1) ^ (0xEDB88320u & (uint32_t)(-(int32_t)(crc & 1u)));
    }
    return ~crc;
}

SyncPlan configPlanSync(const ConfigResult& r, uint32_t fileCrc, uint32_t storedCrc) {
    SyncPlan p;
    if(!r.recognized) {
        p.unreadable = true;
        return p;
    }
    p.lockFile = r.formatVersion > kConfigFormatVersion;
    p.apply = (fileCrc != storedCrc);
    p.rewrite = !p.lockFile && r.missing > 0;
    p.rememberCrc = p.apply && !p.rewrite; /* une reecriture memorise deja le nouveau CRC */
    return p;
}
