/*
 * Host (PC) tests of the modules without hardware dependency.
 * Run: tools/host_tests/run.sh
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "battery_calc.h"
#include "bmp_format.h"
#include "config_file.h"
#include "file_names.h"
#include "font.h"
#include "png_header.h"
#include "i18n.h"
#include "keyboard_layout.h"
#include "led_math.h"
#include "pixel_planes.h"
#include "profile_list.h"
#include "qr_code.h"
#include "qr_list.h"
#include "secret_codes.h"
#include "settings.h"
#include "tagtinker_proto.h"

static int g_checks = 0, g_failed = 0;
#define CHECK(cond)                                                              \
    do {                                                                         \
        ++g_checks;                                                              \
        if(!(cond)) {                                                            \
            ++g_failed;                                                          \
            printf("  ECHEC %s:%d  %s\n", __FILE__, __LINE__, #cond);             \
        }                                                                        \
    } while(0)

/* ---------------- protocol ---------------- */

static void test_barcode() {
    CHECK(tagtinker_is_barcode_valid("A0000000000000000"));
    CHECK(tagtinker_is_barcode_valid("Z1234567890123456"));
    CHECK(!tagtinker_is_barcode_valid("ZZZZZZZZZZZZZZZZZ"));
    CHECK(!tagtinker_is_barcode_valid("12345678901234567"));
    CHECK(!tagtinker_is_barcode_valid("a0000000000000000"));
    CHECK(!tagtinker_is_barcode_valid("A000000000000000"));
    CHECK(!tagtinker_is_barcode_valid("A00000000000000000"));
    CHECK(!tagtinker_is_barcode_valid("A0000000 0000000 "));
    CHECK(!tagtinker_is_barcode_valid(NULL));
}

/* The old path (1 byte per pixel) and the new one (1 bit per pixel) must give the same payload. */
static void test_bitplanes_equivalent() {
    srand(1234);
    const TagTinkerCompressionMode modes[3] = {TagTinkerCompressionAuto, TagTinkerCompressionRaw,
                                               TagTinkerCompressionRle};
    const size_t sizes[] = {1, 7, 8, 9, 160, 1000, 296 * 128};
    for(size_t si = 0; si < sizeof(sizes) / sizeof(sizes[0]); si++) {
        const size_t count = sizes[si];
        for(int pattern = 0; pattern < 3; pattern++) {
            for(int twoPlanes = 0; twoPlanes < 2; twoPlanes++) {
                for(int hasP2 = 0; hasP2 <= twoPlanes; hasP2++) {
                    uint8_t* b1 = (uint8_t*)malloc(count);
                    uint8_t* b2 = (uint8_t*)malloc(count);
                    uint8_t* bits1 = (uint8_t*)calloc(planes::byteCount(count), 1);
                    uint8_t* bits2 = (uint8_t*)calloc(planes::byteCount(count), 1);
                    for(size_t i = 0; i < count; i++) {
                        uint8_t v1 = pattern == 0 ? (uint8_t)(rand() & 1) : pattern == 1 ? (uint8_t)((i / 37) & 1) : 0;
                        uint8_t v2 = (uint8_t)((i / 11 + pattern) & 1);
                        b1[i] = v1;
                        b2[i] = hasP2 ? v2 : 1; /* old code: "transparent" second plane filled with 1 */
                        planes::set(bits1, i, v1);
                        if(hasP2) planes::set(bits2, i, v2);
                    }
                    for(int m = 0; m < 3; m++) {
                        TagTinkerImagePayload a = {}, b = {};
                        bool okA = tagtinker_encode_planes_payload(b1, twoPlanes ? b2 : NULL, count, modes[m], &a);
                        planes::Image img;
                        img.primary = bits1;
                        img.secondary = hasP2 ? bits2 : NULL;
                        img.secondaryFill = 1;
                        img.count = count;
                        img.twoPlanes = twoPlanes != 0;
                        bool okB = tagtinker_encode_fn_payload(planes::pixelAt, &img, img.total(), modes[m], &b);
                        CHECK(okA && okB);
                        CHECK(a.byte_count == b.byte_count && a.comp_type == b.comp_type);
                        CHECK(a.byte_count == b.byte_count && memcmp(a.data, b.data, a.byte_count) == 0);
                        tagtinker_free_image_payload(&a);
                        tagtinker_free_image_payload(&b);
                    }
                    free(b1); free(b2); free(bits1); free(bits2);
                }
            }
        }
    }
    /* 296x128: 37,888 bytes -> 4,736 bytes per plane. */
    CHECK(planes::byteCount(296 * 128) == 4736);
}

/* ---------------- i18n ---------------- */

static int count_specs(const char* s, char* sig) {
    int n = 0;
    for(; *s; s++) {
        if(*s != '%') continue;
        s++;
        if(*s == '%') continue;
        while(*s && strchr("0123456789.-+ #", *s)) s++;
        sig[n++] = *s;
    }
    sig[n] = 0;
    return n;
}

/* Display length of a text: UTF-8 characters, %u counts 3, %s counts 21 (longest color name). */
static size_t displayLength(const char* s) {
    size_t n = 0;
    while(*s) {
        if(s[0] == '%' && s[1] == 'u') { n += 3; s += 2; continue; }
        if(s[0] == '%' && s[1] == 's') { n += 21; s += 2; continue; }
        if(s[0] == '%' && s[1] == '%') { n += 1; s += 2; continue; }
        if(s[0] == '%' && s[1] == 'u') { n += 3; s += 2; continue; }
        uint32_t cp = utf8Next(&s);
        (void)cp;
        n++;
    }
    return n;
}

/* Texts displayed as titles (8x16 font, without the battery badge: 31 characters). */
static const StrId kTitleIds[] = {
    STR_MENU_LABELS, STR_MENU_SETTINGS, STR_MENU_ABOUT, STR_MENU_CREATE, STR_WARN_TITLE, STR_LM_SELECT, STR_LM_ADD,
    STR_LM_RENAME, STR_LM_DELETE, STR_TITLE_RENAME, STR_TITLE_DELETE, STR_DELETE_CONFIRM_TITLE, STR_NAME_TITLE,
    STR_BARCODE_TITLE, STR_BARCODE, STR_LABEL_UNKNOWN, STR_LABEL_DETECTED, STR_SEND_TITLE, STR_SD_TITLE,
    STR_NOBMP_TITLE, STR_PICK_BMP, STR_PAGE_TITLE, STR_CONFIRM_SEND, STR_TX_TITLE, STR_TX_DONE_TITLE, STR_TX_RUNNING,
    STR_SET_LANGUAGE, STR_SET_SCREEN, STR_SET_LED, STR_SET_TX, STR_SET_ADVANCED, STR_IRT_TITLE, STR_LED_COLOR_TITLE,
    STR_LED_EFFECT_OPTS, STR_LED_PROFILE_TITLE, STR_LED_CUSTOM_TITLE, STR_LED_BRIGHTNESS, STR_LED_SPEED,
    STR_LED_RED, STR_LED_GREEN, STR_LED_BLUE, STR_LED_LOADING, STR_ADV_FONTS, STR_PNG_TITLE, STR_PNG_NONE_1, STR_DEV_MODE, STR_CREATE_QR, STR_CREATE_QR_TEXT, STR_SEND_PICK_TAG,
};

static void test_i18n() {
    static_assert(STR_LED_COLOR_CUSTOM == STR_LED_COLOR_RED + 9, "couleurs contigues");
    static_assert(STR_LED_FX_BREATHING == STR_LED_FX_STATIC + 5, "effets contigus");
    static_assert((int)Lang::COUNT == 6, "6 langues attendues");

    /* Indices stored in NVS: never change them. */
    CHECK((int)Lang::EN == 0 && (int)Lang::FR == 1 && (int)Lang::ES == 2 && (int)Lang::IT == 3 &&
          (int)Lang::PT == 4 && (int)Lang::DE == 5);

    bool isTitle[STR_COUNT] = {false};
    for(StrId id : kTitleIds) isTitle[id] = true;

    for(int l = 0; l < (int)Lang::COUNT; l++) {
        for(int id = 0; id < STR_COUNT; id++) {
            i18nSetLanguage(Lang::EN);
            const char* en = tr((StrId)id);
            i18nSetLanguage((Lang)l);
            const char* s = tr((StrId)id);
            CHECK(s != NULL);
            if(id != STR_NONE) CHECK(strlen(s) > 0);

            /* same printf specifiers in every language */
            char sigEn[16], sigL[16];
            count_specs(en, sigEn);
            count_specs(s, sigL);
            if(strcmp(sigEn, sigL) != 0) printf("  specificateurs differents lang=%d id=%d '%s' / '%s'\n", l, id, en, s);
            CHECK(strcmp(sigEn, sigL) == 0);

            /* every character exists in the font (otherwise '?' on screen) */
            const char* p = s;
            for(uint32_t cp; (cp = utf8Next(&p)) != 0;) {
                if(cp == '%') continue;
                if(!fontHasGlyph(cp)) printf("  glyphe absent U+%04X lang=%d id=%d '%s'\n", cp, l, id, s);
                CHECK(fontHasGlyph(cp));
            }

            /* one word for tags in every language: no label / etiqueta / etichetta / Etikett */
            {
                char low[96];
                size_t k = 0;
                for(; s[k] && k + 1 < sizeof(low); k++) low[k] = (char)((s[k] >= 'A' && s[k] <= 'Z') ? s[k] + 32 : s[k]);
                low[k] = '\0';
                const char* banned[] = {"label", "tiquet", "etichett", "etikett"};
                for(const char* b : banned) {
                    if(strstr(low, b)) printf("  term to replace by 'tag' lang=%d id=%d '%s'\n", l, id, s);
                    CHECK(strstr(low, b) == NULL);
                }
            }

            /* width on screen */
            const size_t len = displayLength(s);
            size_t limit = 38; /* 8x16 font: 304 px */
            if(id >= STR_FOOT_LIST && id <= STR_FOOT_FONT) limit = 52; /* 6x12 font: 312 px */
            else if(isTitle[id]) limit = 31;                           /* title without the battery badge */
            if(len > limit) printf("  trop long (%zu > %zu) lang=%d id=%d '%s'\n", len, limit, l, id, s);
            CHECK(len <= limit);
        }
    }
    i18nSetLanguage(Lang::EN);
    CHECK(strcmp(tr(STR_BACK), "Back") == 0);
    i18nSetLanguage(Lang::FR);
    CHECK(strcmp(tr(STR_BACK), "Retour") == 0);
    i18nSetLanguage(Lang::DE);
    CHECK(strcmp(tr(STR_BACK), "Zurück") == 0);
    CHECK(strcmp(tr((StrId)(STR_COUNT + 5)), "") == 0); /* invalid identifier: never NULL */
    i18nSetLanguage((Lang)9);
    CHECK(i18nLanguage() == Lang::EN);
    CHECK(strcmp(i18nLanguageName(Lang::EN), "English") == 0);
    CHECK(strcmp(i18nLanguageName(Lang::PT), "Português") == 0);

    /* language codes of the config file */
    Lang l = Lang::EN;
    CHECK(i18nLanguageFromCode("fr", &l) && l == Lang::FR);
    CHECK(i18nLanguageFromCode("EN", &l) && l == Lang::EN);
    CHECK(i18nLanguageFromCode("De", &l) && l == Lang::DE);
    CHECK(!i18nLanguageFromCode("xx", &l) && !i18nLanguageFromCode("", &l) && !i18nLanguageFromCode(NULL, &l));
    CHECK(!i18nLanguageFromCode("frr", &l) && !i18nLanguageFromCode("f", &l));
    for(int i = 0; i < (int)Lang::COUNT; i++) {
        Lang back = Lang::EN;
        CHECK(i18nLanguageFromCode(i18nLanguageCode((Lang)i), &back) && (int)back == i);
    }
    /* every language has a name, displayable in the font */
    for(int i = 0; i < (int)Lang::COUNT; i++) {
        const char* name = i18nLanguageName((Lang)i);
        CHECK(strlen(name) > 0);
        const char* p = name;
        for(uint32_t cp; (cp = utf8Next(&p)) != 0;) CHECK(fontHasGlyph(cp));
    }
}

/* ---------------- pixel font ---------------- */

static void test_font() {
    /* coverage: printable Latin-1 only */
    for(uint32_t cp = 32; cp <= 126; cp++) CHECK(fontHasGlyph(cp));
    for(uint32_t cp = 160; cp <= 255; cp++) CHECK(fontHasGlyph(cp));
    for(uint32_t cp = 127; cp <= 159; cp++) CHECK(!fontHasGlyph(cp));
    CHECK(!fontHasGlyph(0) && !fontHasGlyph(31) && !fontHasGlyph(0x153) && !fontHasGlyph(0x2019) &&
          !fontHasGlyph(0x20AC) && !fontHasGlyph(0x401) && !fontHasGlyph(0x141));

    const PixelFont* fonts[2] = {&kFont6x12, &kFont8x16};
    CHECK(kFont6x12.width == 6 && kFont6x12.height == 12 && kFont8x16.width == 8 && kFont8x16.height == 16);
    for(const PixelFont* f : fonts) {
        const uint8_t lowMask = (uint8_t)((1 << (8 - f->width)) - 1);
        for(uint32_t cp = 32; cp <= 255; cp++) {
            if(!fontHasGlyph(cp)) continue;
            const uint8_t* g = fontGlyph(*f, cp);
            bool any = false;
            for(int r = 0; r < f->height; r++) {
                if(g[r]) any = true;
                CHECK((g[r] & lowMask) == 0); /* no pixel beyond the cell */
            }
            /* guard against empty (placeholder) glyphs: only the space and the non-breaking space are blank */
            if(cp != 32 && cp != 160) {
                if(!any) printf("  glyphe vide U+%04X (%dx%d)\n", cp, f->width, f->height);
                CHECK(any);
            } else {
                CHECK(!any);
            }
        }
        /* replacement glyph for a missing character = '?' */
        CHECK(fontGlyph(*f, 0x153) == fontGlyph(*f, '?'));
        CHECK(fontGlyph(*f, 'A') != fontGlyph(*f, 'B'));
        CHECK(fontGlyph(*f, 0xE9) != fontGlyph(*f, 'e')); /* e accent != e */
    }

    /* UTF-8: round trip of all Latin-1 + a few characters out of range */
    const uint32_t extras[] = {0x153, 0x2019, 0x20AC, 0x4E2D, 0x1F600};
    for(uint32_t cp = 1; cp <= 255; cp++) {
        if(cp >= 0x80 && cp < 0xA0) continue;
        char buf[5]; size_t n = utf8Encode(cp, buf);
        const char* p = buf;
        CHECK(utf8Next(&p) == cp && (size_t)(p - buf) == n);
    }
    for(uint32_t cp : extras) {
        char buf[5]; size_t n = utf8Encode(cp, buf);
        const char* p = buf;
        CHECK(utf8Next(&p) == cp && (size_t)(p - buf) == n);
    }
    /* invalid sequences: U+FFFD, and we always advance (no infinite loop) */
    const char* bad[] = {"\xC3", "\xFF", "\x80", "\xC0\x80", "\xED\xA0\x80", "\xE2\x82", "\xF8\x88\x80\x80\x80", "\xC3("};
    for(const char* b : bad) {
        const char* p = b;
        CHECK(utf8Next(&p) == 0xFFFD && p > b);
    }
    srand(99);
    for(int iter = 0; iter < 3000; iter++) {
        char junk[24];
        size_t len = (size_t)(rand() % 20) + 1;
        for(size_t i = 0; i < len; i++) junk[i] = (char)(1 + rand() % 255);
        junk[len] = 0;
        const char* p = junk;
        int guard = 0;
        while(utf8Next(&p) != 0) { CHECK(++guard <= 64); }
        CHECK(p <= junk + len + 1);
    }
    CHECK(utf8Length("") == 0 && utf8Length("Réglages") == 8 && utf8Length("Größe") == 5 && utf8Length("日本") == 2);
    CHECK(fontTextWidth(kFont8x16, "Réglages") == 64 && fontTextWidth(kFont6x12, "abc", 2) == 36);
    CHECK(utf8BytesForChars("éàabc", 2) == 4 && utf8BytesForChars("abc", 10) == 3 && utf8BytesForChars("abc", 0) == 0);
    CHECK(utf8BytesForChars("é€abc", 2) == 5);
}

/* ---------------- PNG and file names ---------------- */

static void mkpng(uint8_t* d, uint32_t w, uint32_t h, uint8_t depth, uint8_t ctype, uint8_t interlace) {
    static const uint8_t sig[8] = {0x89, 'P', 'N', 'G', 0x0D, 0x0A, 0x1A, 0x0A};
    memcpy(d, sig, 8);
    d[8] = 0; d[9] = 0; d[10] = 0; d[11] = 13;
    memcpy(d + 12, "IHDR", 4);
    for(int i = 0; i < 4; i++) { d[16 + i] = (uint8_t)(w >> (24 - 8 * i)); d[20 + i] = (uint8_t)(h >> (24 - 8 * i)); }
    d[24] = depth; d[25] = ctype; d[26] = 0; d[27] = 0; d[28] = interlace;
}

static void test_png_and_files() {
    uint8_t d[kPngHeaderBytes];
    PngInfo info;
    mkpng(d, 320, 170, 8, 6, 0);
    CHECK(pngParseHeader(d, sizeof(d), &info) == PngStatus::Ok && info.width == 320 && info.height == 170 && info.bitDepth == 8);
    mkpng(d, 100, 50, 1, 0, 0);
    CHECK(pngParseHeader(d, sizeof(d), &info) == PngStatus::Ok);
    mkpng(d, 321, 170, 8, 2, 0);
    CHECK(pngParseHeader(d, sizeof(d), &info) == PngStatus::TooBig);
    mkpng(d, 320, 171, 8, 2, 0);
    CHECK(pngParseHeader(d, sizeof(d), &info) == PngStatus::TooBig);
    mkpng(d, 320, 170, 8, 2, 1);
    CHECK(pngParseHeader(d, sizeof(d), &info) == PngStatus::Interlaced);
    mkpng(d, 320, 170, 16, 2, 0);
    CHECK(pngParseHeader(d, sizeof(d), &info) == PngStatus::Depth16);
    mkpng(d, 0, 170, 8, 2, 0);
    CHECK(pngParseHeader(d, sizeof(d), &info) == PngStatus::Invalid);
    mkpng(d, 320, 170, 8, 2, 0); d[1] = 'X';
    CHECK(pngParseHeader(d, sizeof(d), &info) == PngStatus::Invalid);           /* signature */
    mkpng(d, 320, 170, 8, 2, 0); d[15] = 'X';
    CHECK(pngParseHeader(d, sizeof(d), &info) == PngStatus::Invalid);           /* IHDR missing */
    mkpng(d, 320, 170, 8, 2, 0); d[26] = 3;
    CHECK(pngParseHeader(d, sizeof(d), &info) == PngStatus::Invalid);           /* unknown method */
    mkpng(d, 320, 170, 8, 2, 0); d[28] = 7;
    CHECK(pngParseHeader(d, sizeof(d), &info) == PngStatus::Invalid);           /* unknown interlace */
    mkpng(d, 320, 170, 8, 2, 0);
    CHECK(pngParseHeader(d, kPngHeaderBytes - 1, &info) == PngStatus::Invalid); /* truncated */
    CHECK(pngParseHeader(NULL, 100, &info) == PngStatus::Invalid);
    uint8_t zeros[64] = {0};
    CHECK(pngParseHeader(zeros, sizeof(zeros), &info) == PngStatus::Invalid);

    int x, y;
    pngPlacement(320, 170, &x, &y); CHECK(x == 0 && y == 0);
    pngPlacement(100, 50, &x, &y);  CHECK(x == 110 && y == 60);
    pngPlacement(400, 300, &x, &y); CHECK(x == 0 && y == 0);

    CHECK(fileHasExtension("a.png", "png") && fileHasExtension("A.PNG", "png") && fileHasExtension("x.PnG", "png"));
    CHECK(!fileHasExtension("png", "png") && !fileHasExtension(".png", "png") && !fileHasExtension("a.png.txt", "png"));
    CHECK(!fileHasExtension("a.bmp", "png") && fileHasExtension("mockup 1.bmp", "bmp"));

    char names[5][16] = {"b.png", "A.png", "c.png", "a2.png", "B2.PNG"};
    sortFileNames(&names[0][0], 16, 5);
    CHECK(strcmp(names[0], "A.png") == 0 && strcmp(names[1], "a2.png") == 0 && strcmp(names[2], "b.png") == 0 &&
          strcmp(names[3], "B2.PNG") == 0 && strcmp(names[4], "c.png") == 0);
    char one[1][16] = {"z.png"};
    sortFileNames(&one[0][0], 16, 1);
    CHECK(strcmp(one[0], "z.png") == 0);
    sortFileNames(&one[0][0], 16, 0); /* empty list: no effect */
}

/* ---------------- settings ---------------- */

static void test_settings() {
    Settings s;
    s.dataRepeats = 99; s.compression = 7; s.encInvert = 5; s.rotation = 2; s.brightness = 200;
    s.ledColor = 42; s.ledBrightness = 250; s.ledEffect = 99; s.ledSpeed = 0; s.keyboardLayout = 9;
    settingsSanitize(s);
    CHECK(s.dataRepeats == 2 && s.compression == CMP_AUTO && s.encInvert == 0 && s.rotation == 3);
    CHECK(s.brightness == 100 && s.ledColor == 0 && s.ledBrightness == 35);
    CHECK(s.ledEffect == LED_FX_STATIC && s.ledSpeed == 5 && s.keyboardLayout == 0);

    Settings ok;
    ok.ledColor = kLedColorCustom; ok.ledEffect = LED_FX_SCANNER; ok.ledBrightness = 0;
    settingsSanitize(ok);
    CHECK(ok.ledColor == kLedColorCustom && ok.ledEffect == LED_FX_SCANNER && ok.ledBrightness == 0);

    /* LED loading animation: green by default, corrupted values recovered */
    Settings d;
    CHECK(d.ledLoadEnabled == 1 && d.ledLoadColor == 1 && d.ledLoadR == 0 && d.ledLoadG == 255 && d.ledLoadB == 0);
    Settings bad;
    bad.ledLoadEnabled = 7; bad.ledLoadColor = 200;
    settingsSanitize(bad);
    CHECK(bad.ledLoadEnabled == 1 && bad.ledLoadColor == 1);

    CHECK(settingsMigrateLedColor(10) == kLedColorCustom); /* custom */
    CHECK(settingsMigrateLedColor(9) == 0);                /* fixed rainbow removed */
    for(uint8_t i = 0; i < 9; i++) CHECK(settingsMigrateLedColor(i) == i);
}

/* ---------------- profiles ---------------- */

static LabelProfile mk(const char* name, const char* bc) {
    LabelProfile p = {};
    profileCopyName(p.name, name);
    strcpy(p.barcode, bc);
    return p;
}

static void test_profiles() {
    ProfileList l;
    CHECK(strcmp(l.activeBarcode(), kDefaultBarcode) == 0);
    for(int i = 0; i < kMaxProfiles; i++) {
        char bc[18];
        snprintf(bc, sizeof(bc), "A%016d", i);
        CHECK(l.add(mk("P", bc)));
        CHECK(l.active == i);
    }
    CHECK(!l.add(mk("X", "A0000000000000009"))); /* full */
    CHECK(l.count == kMaxProfiles);

    l.select(1);
    CHECK(l.active == 1);
    l.select(99);
    CHECK(l.active == 1);

    /* delete before the active one: the active profile follows its entry */
    char before[18]; strcpy(before, l.activeBarcode());
    l.remove(0);
    CHECK(l.count == 4 && l.active == 0 && strcmp(l.activeBarcode(), before) == 0);

    /* delete after the active one: nothing moves */
    l.remove(3);
    CHECK(l.count == 3 && l.active == 0 && strcmp(l.activeBarcode(), before) == 0);

    /* delete the active one in last position: the previous one becomes active */
    l.select(2);
    l.remove(2);
    CHECK(l.count == 2 && l.active == 1);

    /* delete the active one in the middle: the next one takes its place */
    l.select(0);
    char next[18]; strcpy(next, l.items[1].barcode);
    l.remove(0);
    CHECK(l.count == 1 && l.active == 0 && strcmp(l.activeBarcode(), next) == 0);

    l.remove(0);
    CHECK(l.count == 0 && l.active == 0 && strcmp(l.activeBarcode(), kDefaultBarcode) == 0);
    l.remove(0); /* no effect */
    CHECK(l.count == 0);

    char name[16];
    profileCopyName(name, "ABCDEFGHIJKLMNOP");
    CHECK(strlen(name) == kProfileNameLen);
}

/* ---------------- BMP ---------------- */

static void put32(uint8_t* h, int off, uint32_t v) {
    h[off] = v & 255; h[off + 1] = (v >> 8) & 255; h[off + 2] = (v >> 16) & 255; h[off + 3] = (v >> 24) & 255;
}

static void mkbmp(uint8_t* h, uint32_t w, int32_t hgt, uint16_t bpp, uint32_t comp, uint32_t off) {
    memset(h, 0, 54);
    h[0] = 'B'; h[1] = 'M';
    put32(h, 10, off);
    put32(h, 14, 40);
    put32(h, 18, w);
    put32(h, 22, (uint32_t)hgt);
    h[26] = 1;
    h[28] = (uint8_t)bpp;
    put32(h, 30, comp);
}

static void test_bmp() {
    uint8_t h[54];
    BmpInfo info;

    mkbmp(h, 296, 128, 1, 0, 62);
    CHECK(bmpParseHeader(h, 54, 0, &info) == BmpStatus::Ok);
    CHECK(info.width == 296 && info.height == 128 && !info.topDown && info.rowStride == 40 && info.bpp == 1);
    const uint32_t full = 62 + 128 * 40;
    CHECK(bmpParseHeader(h, 54, full, &info) == BmpStatus::Ok);
    CHECK(bmpParseHeader(h, 54, full - 1, &info) == BmpStatus::Ok); /* final padding omitted: tolerated */
    CHECK(bmpParseHeader(h, 54, full - 20, &info) == BmpStatus::Truncated);

    mkbmp(h, 296, -128, 1, 0, 62); /* negative height = top to bottom */
    CHECK(bmpParseHeader(h, 54, 0, &info) == BmpStatus::Ok && info.topDown && info.height == 128);

    mkbmp(h, 152, 152, 2, 0, 62); /* two stacked planes: 2 x the height in the file */
    CHECK(bmpParseHeader(h, 54, 62 + 304 * 20, &info) == BmpStatus::Ok && info.bpp == 2);
    CHECK(bmpParseHeader(h, 54, 62 + 152 * 20, &info) == BmpStatus::Truncated);

    mkbmp(h, 100, 100, 8, 0, 62);
    CHECK(bmpParseHeader(h, 54, 0, &info) == BmpStatus::Unsupported);
    mkbmp(h, 100, 100, 1, 1, 62);
    CHECK(bmpParseHeader(h, 54, 0, &info) == BmpStatus::Compressed);
    mkbmp(h, 1025, 10, 1, 0, 62);
    CHECK(bmpParseHeader(h, 54, 0, &info) == BmpStatus::TooWide);
    mkbmp(h, 1024, 10, 1, 0, 62);
    CHECK(bmpParseHeader(h, 54, 0, &info) == BmpStatus::Ok);
    mkbmp(h, 0, 10, 1, 0, 62);
    CHECK(bmpParseHeader(h, 54, 0, &info) == BmpStatus::Invalid);
    mkbmp(h, 10, 10, 1, 0, 20); /* data before the end of the header */
    CHECK(bmpParseHeader(h, 54, 0, &info) == BmpStatus::Invalid);
    mkbmp(h, 10, 10, 1, 0, 62);
    put32(h, 14, 12); /* old OS/2 header */
    CHECK(bmpParseHeader(h, 54, 0, &info) == BmpStatus::Unsupported);
    mkbmp(h, 10, 10, 1, 0, 62);
    h[0] = 'X';
    CHECK(bmpParseHeader(h, 54, 0, &info) == BmpStatus::Invalid);
    CHECK(bmpParseHeader(h, 20, 0, &info) == BmpStatus::Invalid);
    CHECK(bmpParseHeader(NULL, 54, 0, &info) == BmpStatus::Invalid);

    const uint8_t row[2] = {0x80, 0x01}; /* pixel 0 = set bit, pixel 15 = set bit */
    CHECK(bmpPixel(row, 0) == 0 && bmpPixel(row, 1) == 1 && bmpPixel(row, 15) == 0 && bmpPixel(row, 14) == 1);
    CHECK(bmpMapCoord(0, 100, 50) == 0 && bmpMapCoord(99, 100, 50) == 49 && bmpMapCoord(5, 0, 50) == 0);
    CHECK(bmpMapCoord(10, 10, 10) == 9);

    CHECK(bmpHasExtension("a.bmp") && bmpHasExtension("A.BMP") && bmpHasExtension("x.y.Bmp"));
    CHECK(!bmpHasExtension("a.png") && !bmpHasExtension(".bmp") && !bmpHasExtension("bmp"));
}

/* ---------------- keyboard ---------------- */

static void test_keyboard() {
    for(int layout = 0; layout < 2; layout++) {
        const KbRow* rows = kbLayout(layout);
        for(int r = 0; r < kKbRows; r++) {
            int cols = 0;
            for(int i = 0; i < rows[r].count; i++) cols += rows[r].keys[i].span;
            CHECK(cols <= kKbCols);
            const int widthPx = 1 + cols * 30 + (cols - 1) * 2;
            CHECK(widthPx <= 320);
        }
        /* From every key, a vertical move lands on a valid key, in both directions. */
        for(int r = 0; r < kKbRows; r++)
            for(int i = 0; i < rows[r].count; i++)
                for(int d = -1; d <= 1; d += 2) {
                    KbPos p = kbStepRow(rows, KbPos{r, i}, d);
                    CHECK(p.row >= 0 && p.row < kKbRows && p.idx >= 0 && p.idx < rows[p.row].count);
                }
        /* Linear walk: kKbRows complete rows bring us back to the starting point. */
        int total = 0;
        for(int r = 0; r < kKbRows; r++) total += rows[r].count;
        KbPos p = {1, 0};
        for(int k = 0; k < total; k++) p = kbStepLinear(rows, p, 1);
        CHECK(p.row == 1 && p.idx == 0);
        for(int k = 0; k < total; k++) p = kbStepLinear(rows, p, -1);
        CHECK(p.row == 1 && p.idx == 0);
    }

    /* Strict rows of letters */
    auto rowStr = [](const KbRow& row, char* out) {
        int n = 0;
        for(int i = 0; i < row.count; i++)
            if(row.keys[i].kind == KB_CHAR) out[n++] = row.keys[i].label[0];
        out[n] = 0;
    };
    char s[16];
    const KbRow* az = kbLayout(0);
    rowStr(az[1], s); CHECK(strcmp(s, "AZERTYUIOP") == 0);
    rowStr(az[2], s); CHECK(strcmp(s, "QSDFGHJKLM") == 0);
    rowStr(az[3], s); CHECK(strcmp(s, "WXCVBN") == 0);
    const KbRow* qw = kbLayout(1);
    rowStr(qw[1], s); CHECK(strcmp(s, "QWERTYUIOP") == 0);
    rowStr(qw[2], s); CHECK(strcmp(s, "ASDFGHJKL") == 0);
    rowStr(qw[3], s); CHECK(strcmp(s, "ZXCVBNM") == 0);
    rowStr(az[0], s); CHECK(strcmp(s, "1234567890") == 0);

    /* Case key: exactly one per layout, on the last row; letters follow the case flag, the rest never changes */
    for(int layout = 0; layout < 2; layout++) {
        const KbRow* rows = kbLayout(layout);
        int caseKeys = 0;
        for(int r = 0; r < kKbRows; r++)
            for(int i = 0; i < rows[r].count; i++) {
                const KbKey& k = rows[r].keys[i];
                if(k.kind == KB_CASE) { caseKeys++; CHECK(r == kKbRows - 1); }
                if(k.kind != KB_CHAR) continue;
                const char up = kbKeyChar(k, false), low = kbKeyChar(k, true);
                CHECK(up == k.label[0]);
                if(up >= 'A' && up <= 'Z') CHECK(low == up + 32);
                else CHECK(low == up);
            }
        CHECK(caseKeys == 1);
    }
    /* characters needed by common links are on the keyboard (letters and digits aside) */
    {
        const char* needed = "-_.:/?#@!&+=%()',;";
        const KbRow* rows = kbLayout(0);
        for(const char* c = needed; *c; c++) {
            bool found = false;
            for(int r = 0; r < kKbRows; r++)
                for(int i = 0; i < rows[r].count; i++)
                    if(rows[r].keys[i].kind == KB_CHAR && rows[r].keys[i].label[0] == *c) found = true;
            CHECK(found);
        }
    }
    /* what the editor shows of a long text */
    CHECK(strcmp(kbTail("abcdef", 3), "def") == 0 && strcmp(kbTail("abc", 3), "abc") == 0);
    CHECK(strcmp(kbTail("ab", 10), "ab") == 0 && strcmp(kbTail("", 5), "") == 0 && strcmp(kbTail("abc", 0), "") == 0);

    /* The three commands exist on the bottom row of letters. */
    int cmds = 0;
    for(int i = 0; i < az[3].count; i++) if(az[3].keys[i].kind != KB_CHAR) cmds++;
    CHECK(cmds == 3);

    /* Back+wheel keeps the column: "S" (col 1, row 2) -> moves down to "X" (col 1, row 3). */
    KbPos pos = kbStepRow(az, KbPos{2, 1}, 1);
    CHECK(pos.row == 3 && az[3].keys[pos.idx].label[0] == 'X');
    /* Column 9 of AZERTY row 3 = OK. */
    pos = kbStepRow(az, KbPos{2, 9}, 1);
    CHECK(az[pos.row].keys[pos.idx].kind == KB_OK);
}

/* ---------------- LED ---------------- */

static void test_led() {
    const int expectHead[] = {0, 1, 2, 3, 4, 5, 6, 7, 6, 5, 4, 3, 2, 1, 0, 1};
    for(int step = 0; step < 16; step++) {
        ledmath::Scan sc = ledmath::scanner(8, (uint32_t)step);
        CHECK(sc.head == expectHead[step]);
        CHECK(sc.head >= 0 && sc.head < 8);
        CHECK(sc.dir == (step % 14 < 8 ? -1 : 1));
    }
    /* No jump when a 32-bit counter wraps around. */
    ledmath::Scan a = ledmath::scanner(8, 0xFFFFFFFFu);
    CHECK(a.head >= 0 && a.head < 8);
    CHECK(ledmath::scanner(1, 5).head == 0);

    /* loading bar: 0 LEDs at the start, 8 at the end, increasing, bounded */
    CHECK(ledmath::barLit(0, 100, 8) == 0 && ledmath::barLit(100, 100, 8) == 8 && ledmath::barLit(50, 100, 8) == 4);
    CHECK(ledmath::barLit(500, 100, 8) == 8 && ledmath::barLit(5, 0, 8) == 0);
    int prevLit = 0;
    for(uint64_t c = 0; c <= 137; c++) {
        int v = ledmath::barLit(c, 137, 8);
        CHECK(v >= prevLit && v <= 8);
        prevLit = v;
    }
    /* blink: off first; pulses: on first; 3 pulses in 900 ms */
    CHECK(!ledmath::blinkOn(0, 150) && !ledmath::blinkOn(149, 150) && ledmath::blinkOn(150, 150) && !ledmath::blinkOn(300, 150));
    int rising = 0; bool prevOn = false;
    for(uint32_t ms = 0; ms < 900; ms++) {
        bool on = ledmath::pulseOn(ms, 150);
        if(on && !prevOn) rising++;
        prevOn = on;
    }
    CHECK(rising == 3);
    CHECK(ledmath::stepIntervalMs(1) == 237 && ledmath::stepIntervalMs(10) == 30);
}

/* ---------------- battery ---------------- */

static void test_battery() {
    CHECK(batteryPercentFromMv(3000) == 0 && batteryPercentFromMv(3300) == 0);
    CHECK(batteryPercentFromMv(4200) == 100 && batteryPercentFromMv(4500) == 100);
    CHECK(batteryPercentFromMv(3700) == 35);
    uint8_t prev = 0;
    for(uint16_t mv = 3200; mv <= 4300; mv += 10) {
        uint8_t p = batteryPercentFromMv(mv);
        CHECK(p >= prev && p <= 100);
        prev = p;
    }
    CHECK(batteryVoltagePlausible(3700) && !batteryVoltagePlausible(0) && !batteryVoltagePlausible(65535));

    /* REG0B: bits 7:5 VBUS_STAT, 4:3 CHRG_STAT, 2 PG_STAT */
    ChargerStatus st = batteryDecodeCharger(0x00);
    CHECK(!st.powerGood && !st.charging && !st.done);
    st = batteryDecodeCharger((2 << 5) | (2 << 3) | (1 << 2)); /* adapter, fast charge, power good */
    CHECK(st.powerGood && st.charging && !st.done);
    st = batteryDecodeCharger((1 << 3) | (1 << 2));            /* pre-charge */
    CHECK(st.charging);
    st = batteryDecodeCharger((3 << 3) | (1 << 2));            /* charge done */
    CHECK(st.done && !st.charging && st.powerGood);
}

/* ---------------- configuration file ---------------- */

static void test_config() {
    char buf[kConfigSerializeBuffer];

    /* Full round trip: everything written is read back identically. */
    Settings s;
    s.brightness = 60; s.rotation = 1; s.encInvert = 1; s.dataRepeats = 7; s.compression = CMP_RLE;
    s.keyboardLayout = 1; s.ledColor = kLedColorCustom; s.ledBrightness = 0; s.ledEffect = LED_FX_SCANNER;
    s.ledSpeed = 9; s.ledR = 10; s.ledG = 20; s.ledB = 30;
    s.ledLoadEnabled = 0; s.ledLoadColor = 5; s.ledLoadR = 1; s.ledLoadG = 2; s.ledLoadB = 3;
    ProfileList pl;
    pl.add(mk("SHOP=A #1", "A0000000000000001"));  /* '=' and '#' in the name: allowed by the keyboard */
    pl.add(mk("Z;:.", "B1234567890123456"));
    pl.select(0);
    size_t n = configSerialize(s, Lang::FR, pl, "9.9.9", buf, sizeof(buf));
    CHECK(n > 0 && n == strlen(buf) && n < sizeof(buf));
    CHECK(strstr(buf, "config_version=1") && strstr(buf, "language=fr") && strstr(buf, "led_color=custom"));
    CHECK(strstr(buf, "led_effect=scanner") && strstr(buf, "keyboard=qwerty") && strstr(buf, "compression=rle"));

    Settings s2; Lang lang2 = Lang::EN; ProfileList pl2;
    ConfigResult r = configParse(buf, n, &s2, &lang2, &pl2);
    CHECK(r.recognized && r.ignored == 0 && r.profiles == 2 && r.profilesReplaced);
    CHECK(r.formatVersion == kConfigFormatVersion && r.missing == 0); /* complete file */
    CHECK(lang2 == Lang::FR);
    CHECK(memcmp(&s, &s2, sizeof(Settings)) == 0);
    CHECK(pl2.count == 2 && pl2.active == 0);
    CHECK(strcmp(pl2.items[0].name, "SHOP=A #1") == 0 && strcmp(pl2.items[1].barcode, "B1234567890123456") == 0);

    /* The new languages go through their code */
    {
        Settings sx; Lang lx = Lang::EN; ProfileList px;
        const char* langs[] = {"language=es\n", "language=IT\n", "language=pt\n", "language=de\n"};
        const Lang expect[] = {Lang::ES, Lang::IT, Lang::PT, Lang::DE};
        for(int i = 0; i < 4; i++) {
            ConfigResult rr = configParse(langs[i], strlen(langs[i]), &sx, &lx, &px);
            CHECK(rr.recognized && rr.applied == 1 && lx == expect[i]);
        }
        char out2[kConfigSerializeBuffer];
        size_t n2 = configSerialize(sx, Lang::DE, px, "x", out2, sizeof(out2));
        CHECK(n2 > 0 && strstr(out2, "language=de") != NULL);
    }

    /* Missing key: the current setting is kept. */
    const char* partial = "# commentaire\nled_speed=3\n";
    Settings keep; keep.ledColor = 4; keep.brightness = 33; Lang lk = Lang::FR; ProfileList plk;
    plk.add(mk("KEEP", "A0000000000000000"));
    r = configParse(partial, strlen(partial), &keep, &lk, &plk);
    CHECK(r.recognized && r.applied == 1 && r.ignored == 0 && keep.ledSpeed == 3);
    CHECK(r.missing == 18 && r.formatVersion == 0); /* 19 known setting keys, 1 present */
    CHECK(keep.ledColor == 4 && keep.brightness == 33 && lk == Lang::FR);
    CHECK(!r.profilesReplaced && plk.count == 1 && strcmp(plk.items[0].name, "KEEP") == 0);

    /* Invalid values, unknown keys, malformed lines: ignored and counted. */
    const char* messy =
        "config_version=1\r\n"
        "led_speed=99\r\n"           /* out of range */
        "led_effect=disco\r\n"       /* unknown name */
        "led_color=GREEN\r\n"        /* case-insensitive */
        "data_repeats=abc\r\n"       /* not a number */
        "language=xx\r\n"            /* unknown language */
        "future_option=1\r\n"        /* key from a newer version */
        "no equals sign\r\n"
        "  brightness_x =  5\r\n"    /* unknown key with spaces */
        "screen_brightness =  80  \r\n";
    Settings m; Lang lm = Lang::EN; ProfileList plm;
    r = configParse(messy, strlen(messy), &m, &lm, &plm);
    CHECK(r.recognized && r.applied == 2 && r.ignored == 7 && r.formatVersion == 1 && r.missing == 13);
    CHECK(m.ledColor == 1 && m.brightness == 80 && m.ledSpeed == 5 && m.dataRepeats == 2 && lm == Lang::EN);

    /* Profiles: invalid barcode ignored, gaps compacted, the active profile follows its entry. */
    const char* profs =
        "profile.active=3\n"
        "profile.1.name=ONE\nprofile.1.barcode=A0000000000000001\n"
        "profile.2.name=BAD\nprofile.2.barcode=NOTABARCODE\n"
        "profile.3.barcode=C0000000000000003\n"           /* name missing: TAG 3 */
        "profile.9.name=OUT\n";                           /* number out of range */
    Settings sp; Lang lp = Lang::EN; ProfileList plp;
    r = configParse(profs, strlen(profs), &sp, &lp, &plp);
    CHECK(r.recognized && r.profiles == 2 && r.profilesReplaced && r.ignored == 2);
    CHECK(plp.count == 2 && strcmp(plp.items[1].name, "TAG 3") == 0 && plp.active == 1);

    /* File without any known key: not recognised. */
    const char* other = "hello world\nfoo=bar\n";
    Settings so; Lang lo = Lang::EN; ProfileList plo;
    r = configParse(other, strlen(other), &so, &lo, &plo);
    CHECK(!r.recognized);
    r = configParse("", 0, &so, &lo, &plo);
    CHECK(!r.recognized && r.applied == 0);

    /* Very long lines, end without a newline, arbitrary bytes: never a crash. */
    char longLine[400]; memset(longLine, 'x', sizeof(longLine) - 1); longLine[sizeof(longLine) - 1] = 0;
    char big[900]; snprintf(big, sizeof(big), "led_speed=4\n%s\n# %s\nled_brightness=10", longLine, longLine);
    Settings sl; Lang ll = Lang::EN; ProfileList pll;
    r = configParse(big, strlen(big), &sl, &ll, &pll);
    CHECK(r.applied == 2 && sl.ledSpeed == 4 && sl.ledBrightness == 10 && r.ignored == 1);
    srand(77);
    for(int iter = 0; iter < 2000; iter++) {
        char junk[200];
        size_t len = (size_t)(rand() % sizeof(junk));
        for(size_t i = 0; i < len; i++) junk[i] = (char)(rand() % 256);
        Settings sj; Lang lj = Lang::EN; ProfileList plj;
        configParse(junk, len, &sj, &lj, &plj);
        CHECK(sj.ledSpeed >= 1 && sj.ledSpeed <= 10 && sj.rotation != 2 && plj.count <= kMaxProfiles);
    }

    /* Buffer too small: clean failure (0), no overflow. */
    char tiny[64];
    CHECK(configSerialize(s, Lang::EN, pl, "1", tiny, sizeof(tiny)) == 0);
    CHECK(configSerialize(s, Lang::EN, pl, "1", NULL, 10) == 0);

    /* Without profiles: no profile section; 5 profiles fit in the buffer. */
    ProfileList none;
    n = configSerialize(Settings(), Lang::EN, none, "1", buf, sizeof(buf));
    CHECK(n > 0 && strstr(buf, "profile.") == NULL);
    ProfileList full;
    for(int i = 0; i < kMaxProfiles; i++) full.add(mk("NAMENAMENA", "Z9999999999999999"));
    n = configSerialize(Settings(), Lang::FR, full, "1.5.1-beta", buf, sizeof(buf));
    CHECK(n > 0 && n < sizeof(buf) / 2);
}

static void test_sync_plan() {
    /* CRC-32: reference vector + sensitivity to a modification */
    CHECK(configCrc32((const uint8_t*)"123456789", 9) == 0xCBF43926u);
    CHECK(configCrc32((const uint8_t*)"", 0) == 0u);
    CHECK(configCrc32((const uint8_t*)"123456788", 9) != 0xCBF43926u);

    ConfigResult ok; ok.recognized = true; ok.formatVersion = kConfigFormatVersion; ok.missing = 0;

    /* 1. Nothing changed: touch nothing */
    SyncPlan p = configPlanSync(ok, 111, 111);
    CHECK(!p.unreadable && !p.lockFile && !p.apply && !p.rewrite && !p.rememberCrc);

    /* 2. Modified from a PC: apply and remember */
    p = configPlanSync(ok, 222, 111);
    CHECK(p.apply && !p.rewrite && p.rememberCrc && !p.lockFile);

    /* 3. First boot with a pre-existing file (no CRC stored): apply */
    p = configPlanSync(ok, 222, 0);
    CHECK(p.apply && p.rememberCrc);

    /* 4. New version with new keys, file unchanged: rewrite without applying */
    ConfigResult old = ok; old.missing = 3;
    p = configPlanSync(old, 111, 111);
    CHECK(!p.apply && p.rewrite && !p.rememberCrc);

    /* 5. Old file modified by the user AND incomplete: apply then rewrite */
    p = configPlanSync(old, 222, 111);
    CHECK(p.apply && p.rewrite && !p.rememberCrc);

    /* 6. File from a newer version: locked, never rewritten, even if keys are missing */
    ConfigResult newer = ok; newer.formatVersion = kConfigFormatVersion + 1; newer.missing = 5;
    p = configPlanSync(newer, 222, 111);
    CHECK(p.lockFile && p.apply && !p.rewrite && p.rememberCrc);
    p = configPlanSync(newer, 111, 111);
    CHECK(p.lockFile && !p.apply && !p.rewrite);

    /* 7. Unrecognised file: do not touch it at all */
    ConfigResult junk;
    p = configPlanSync(junk, 222, 111);
    CHECK(p.unreadable && !p.apply && !p.rewrite && !p.rememberCrc && !p.lockFile);

    /* End to end: a file written by "the old version" (without the LED animation keys)
     * is completed while keeping the user's values. */
    const char* oldFile = "config_version=1\nlanguage=fr\nled_color=purple\nled_speed=8\n";
    Settings s; Lang l = Lang::EN; ProfileList pl;
    ConfigResult r = configParse(oldFile, strlen(oldFile), &s, &l, &pl);
    p = configPlanSync(r, 5, 5);
    CHECK(p.rewrite && !p.apply);
    CHECK(s.ledColor == 6 + 2 && s.ledSpeed == 8 && l == Lang::FR); /* "purple" = index 8 */
    char out[kConfigSerializeBuffer];
    size_t n = configSerialize(s, l, pl, "x", out, sizeof(out));
    Settings s2; Lang l2 = Lang::EN; ProfileList pl2;
    ConfigResult r2 = configParse(out, n, &s2, &l2, &pl2);
    CHECK(r2.missing == 0 && s2.ledColor == s.ledColor && s2.ledSpeed == 8 && l2 == Lang::FR);
    CHECK(!configPlanSync(r2, configCrc32((const uint8_t*)out, n), configCrc32((const uint8_t*)out, n)).rewrite);
}

/* ---------------- QR code ---------------- */

/* Pixels drawn in ink (bit kQrInkBit); the padding bits after the last pixel are not counted. */
static size_t countDark(const uint8_t* plane, size_t pixels) {
    size_t n = 0;
    for(size_t i = 0; i < pixels; i++) n += (planes::get(plane, i) == kQrInkBit) ? 1U : 0U;
    return n;
}

static void test_qr_code() {
    QrCode qr;
    CHECK(qrEncode("", 128, &qr) == QrStatus::Empty);
    CHECK(qrEncode(NULL, 128, &qr) == QrStatus::Empty);

    /* a short text on a 128 px high Tag: version 1, scale 4 (29 modules with the quiet zone) */
    CHECK(qrEncode("HELLO", 128, &qr) == QrStatus::Ok);
    CHECK(qr.version == 1 && qr.modules == 21 && qr.scale == 4 && qr.ecc == qrcodegen_Ecc_MEDIUM);
    CHECK(qrSidePx(qr) == 116);
    /* finder patterns: 7x7 ring in the three corners, light separator inside, never in the 4th */
    CHECK(qrModule(qr, 0, 0) && qrModule(qr, 6, 0) && qrModule(qr, 0, 6) && qrModule(qr, 6, 6));
    CHECK(!qrModule(qr, 1, 1) && qrModule(qr, 3, 3) && !qrModule(qr, 7, 7));
    CHECK(qrModule(qr, 14, 0) && qrModule(qr, 20, 0) && qrModule(qr, 0, 14) && qrModule(qr, 0, 20));
    CHECK(!qrModule(qr, -1, 0) && !qrModule(qr, 0, -1) && !qrModule(qr, 21, 0) && !qrModule(qr, 0, 21));

    /* drawing: the dark pixel count is the dark module count times scale^2, margins stay light */
    {
        const uint16_t w = 296, h = 128;
        /* the plane starts as garbage: qrDraw must fill it completely (paper first, then ink) */
        uint8_t* plane = (uint8_t*)malloc(planes::byteCount((size_t)w * h));
        memset(plane, 0x5A, planes::byteCount((size_t)w * h));
        qrDraw(qr, w, h, plane);
        size_t darkModules = 0;
        for(int y = 0; y < qr.modules; y++)
            for(int x = 0; x < qr.modules; x++) darkModules += qrModule(qr, x, y) ? 1U : 0U;
        CHECK(countDark(plane, (size_t)w * h) == darkModules * qr.scale * qr.scale);
        /* centered: the quiet zone is empty and the first dark pixel sits at the origin of the code */
        const int side = qrSidePx(qr);
        const int ox = (w - side) / 2 + kQrQuietModules * qr.scale;
        const int oy = (h - side) / 2 + kQrQuietModules * qr.scale;
        CHECK(planes::get(plane, (size_t)oy * w + ox) == kQrInkBit);
        CHECK(planes::get(plane, (size_t)(oy - 1) * w + ox) == kQrPaperBit &&
              planes::get(plane, (size_t)oy * w + ox - 1) == kQrPaperBit);
        bool marginsLight = true;
        for(int x = 0; x < w; x++) marginsLight = marginsLight && planes::get(plane, (size_t)(oy - 1) * w + x) == kQrPaperBit;
        for(int y = 0; y < h; y++) marginsLight = marginsLight && planes::get(plane, (size_t)y * w + (ox - 1)) == kQrPaperBit;
        CHECK(marginsLight);
        /* corners of the Tag are paper too: a black frame around the code was the V1.7.0 defect */
        CHECK(planes::get(plane, 0) == kQrPaperBit && planes::get(plane, (size_t)w * h - 1) == kQrPaperBit);
        CHECK(kQrPaperBit == 1 && kQrInkBit == 0); /* polarity measured on a real Tag */
        free(plane);
    }

    /* the code never overflows the Tag, whatever the text length (1..kQrTextMax) and the Tag size */
    const uint16_t sizes[] = {80, 96, 128, 152, 168, 200, 300};
    for(uint16_t px : sizes) {
        for(size_t len = 1; len <= kQrTextMax; len++) {
            char text[kQrTextMax + 1];
            for(size_t i = 0; i < len; i++) text[i] = (char)('a' + (i * 7U + len) % 26U);
            text[len] = '\0';
            const QrStatus st = qrEncode(text, px, &qr);
            if(st != QrStatus::Ok) { CHECK(st == QrStatus::TooLong); continue; }
            CHECK(qr.scale >= kQrMinScale);
            CHECK(qrSidePx(qr) <= px);
            CHECK(qr.modules == 4 * qr.version + 17 && qr.version >= 1 && qr.version <= kQrMaxVersion);
            CHECK(qr.ecc == qrcodegen_Ecc_LOW || qr.ecc == qrcodegen_Ecc_MEDIUM);
        }
    }

    /* limits: a Tag too small for any code, and a text too long for the Tag */
    CHECK(qrEncode("A", 40, &qr) == QrStatus::TooLong);
    {
        char longText[kQrTextMax + 1];
        memset(longText, 'x', kQrTextMax);
        longText[kQrTextMax] = '\0';
        CHECK(qrEncode(longText, 152, &qr) == QrStatus::Ok);   /* 152 px Tag: up to version 12 */
        CHECK(qrEncode(longText, 64, &qr) == QrStatus::TooLong);
        char tooLong[600];
        memset(tooLong, 'x', sizeof(tooLong) - 1);
        tooLong[sizeof(tooLong) - 1] = '\0';
        CHECK(qrEncode(tooLong, 300, &qr) == QrStatus::TooLong); /* beyond version kQrMaxVersion */
    }

    /* deterministic, and URLs with reserved characters are accepted */
    QrCode a, b;
    const char* url = "https://example.org/a_b-c.d?x=1&y=%20#top";
    CHECK(qrEncode(url, 128, &a) == QrStatus::Ok && qrEncode(url, 128, &b) == QrStatus::Ok);
    CHECK(memcmp(a.cells, b.cells, sizeof(a.cells)) == 0 && a.scale == b.scale);

    /* a square area comes from min(width, height): the code is centered on a wide Tag */
    {
        const uint16_t w = 296, h = 128;
        uint8_t* plane = (uint8_t*)calloc(planes::byteCount((size_t)w * h), 1);
        CHECK(qrEncode(url, h, &qr) == QrStatus::Ok);
        qrDraw(qr, w, h, plane);
        int minX = w, maxX = -1;
        for(int y = 0; y < h; y++)
            for(int x = 0; x < w; x++)
                if(planes::get(plane, (size_t)y * w + x) == kQrInkBit) { if(x < minX) minX = x; if(x > maxX) maxX = x; }
        CHECK(maxX >= minX);
        CHECK(abs(minX - (w - 1 - maxX)) <= qr.scale * 2); /* same margin left and right (within rounding) */
        free(plane);
    }
}

/* ---------------- saved QR codes ---------------- */

static void test_qr_list() {
    QrList list;
    int idx = -1;
    CHECK(list.count == 0 && list.find("a") == -1 && list.find(NULL) == -1);
    CHECK(list.add("", &idx) == QrAdd::Empty && list.add(NULL, &idx) == QrAdd::Empty && list.count == 0);

    CHECK(list.add("https://a.example", &idx) == QrAdd::Saved && idx == 0 && list.count == 1);
    CHECK(list.add("second", &idx) == QrAdd::Saved && idx == 1);
    /* the same text is never stored twice, and the index of the existing entry is reported */
    CHECK(list.add("https://a.example", &idx) == QrAdd::Duplicate && idx == 0 && list.count == 2);
    CHECK(list.add("https://a.example", NULL) == QrAdd::Duplicate);
    CHECK(list.find("second") == 1 && list.find("seco") == -1 && list.find("second ") == -1);

    /* replace: same text on the same entry is fine, another entry's text is refused */
    CHECK(list.replace(1, "second edited") == QrAdd::Saved && strcmp(list.items[1], "second edited") == 0);
    CHECK(list.replace(1, "second edited") == QrAdd::Saved);
    CHECK(list.replace(1, "https://a.example") == QrAdd::Duplicate && strcmp(list.items[1], "second edited") == 0);
    CHECK(list.replace(1, "") == QrAdd::Empty && list.replace(5, "x") == QrAdd::Full);

    /* the list is bounded */
    for(int i = list.count; i < kMaxSavedQr; i++) {
        char t[16];
        snprintf(t, sizeof(t), "entry %d", i);
        CHECK(list.add(t, NULL) == QrAdd::Saved);
    }
    CHECK(list.count == kMaxSavedQr && list.add("one too many", &idx) == QrAdd::Full);
    CHECK(list.add("https://a.example", &idx) == QrAdd::Duplicate); /* a duplicate is reported even when full */

    /* remove shifts the following entries up and clears the freed slot */
    char third[kQrTextMax + 1];
    strcpy(third, list.items[2]);
    list.remove(1);
    CHECK(list.count == kMaxSavedQr - 1 && strcmp(list.items[1], third) == 0);
    CHECK(list.items[kMaxSavedQr - 1][0] == '\0');
    list.remove(200); /* out of range: ignored */
    CHECK(list.count == kMaxSavedQr - 1);
    while(list.count) list.remove(0);
    CHECK(list.count == 0 && list.find("https://a.example") == -1);

    /* texts longer than the editor limit are cut, never overflow */
    char longText[kQrTextMax + 40];
    memset(longText, 'x', sizeof(longText));
    longText[sizeof(longText) - 1] = '\0';
    CHECK(list.add(longText, &idx) == QrAdd::Saved && strlen(list.items[idx]) == kQrTextMax);

    /* the built-in demo code points to the project page and always fits a Tag of 296x128 */
    CHECK(strncmp(kQrDemoText, "https://github.com/", 19) == 0 && strlen(kQrDemoText) <= kQrTextMax);
    QrCode qr;
    CHECK(qrEncode(kQrDemoText, 128, &qr) == QrStatus::Ok);
}

/* ---------------- hidden barcodes ---------------- */

static void test_secret_codes() {
    /* A private table built here: no real hidden code is written anywhere in the repository. */
    const char* fake = "Z1234567890123456";
    const SecretEntry table[] = {{secretCodeHash(fake), SecretAction::DevMode}};
    CHECK(secretCodeLookupIn(table, 1, fake) == SecretAction::DevMode);
    /* anything else is an ordinary barcode, including one-character variations */
    CHECK(secretCodeLookupIn(table, 1, "Z1234567890123457") == SecretAction::None);
    CHECK(secretCodeLookupIn(table, 1, "Y1234567890123456") == SecretAction::None);
    CHECK(secretCodeLookupIn(table, 1, "z1234567890123456") == SecretAction::None);
    CHECK(secretCodeLookupIn(table, 1, "Z123456789012345") == SecretAction::None);
    CHECK(secretCodeLookupIn(table, 1, "Z12345678901234567") == SecretAction::None);
    CHECK(secretCodeLookupIn(table, 1, "") == SecretAction::None);
    CHECK(secretCodeLookupIn(table, 1, NULL) == SecretAction::None);
    CHECK(secretCodeLookupIn(table, 0, fake) == SecretAction::None);
    CHECK(secretCodeLookupIn(NULL, 1, fake) == SecretAction::None);
    /* FNV-1a 64 reference vector with the salt: tools/secret_code_hash.py must give the same value */
    CHECK(secretCodeHash("Z1234567890123456") == 0xDBB8FC0496FF9E6BULL);

    /* the real table: not empty, no duplicate hash, no unbound action */
    CHECK(secretCodeCount() >= 1);
    for(unsigned i = 0; i < secretCodeCount(); i++) {
        CHECK(secretCodeEntry(i).hash != 0);
        CHECK(secretCodeEntry(i).action != SecretAction::None);
        for(unsigned j = i + 1; j < secretCodeCount(); j++) CHECK(secretCodeEntry(i).hash != secretCodeEntry(j).hash);
    }
    /* ordinary barcodes never trigger an action */
    CHECK(secretCodeLookup("A0000000000000000") == SecretAction::None);
    CHECK(secretCodeLookup("C1234567890123456") == SecretAction::None);
    CHECK(secretCodeLookup(NULL) == SecretAction::None);
}

int main() {
    struct { const char* name; void (*fn)(); } tests[] = {
        {"code-barres", test_barcode},      {"plans de pixels (equivalence)", test_bitplanes_equivalent},
        {"traductions", test_i18n},         {"reglages", test_settings},
        {"profils", test_profiles},         {"BMP", test_bmp},
        {"clavier", test_keyboard},         {"LED", test_led},
        {"batterie", test_battery},         {"fichier de config", test_config},
        {"police pixel (Latin-1, UTF-8)", test_font}, {"PNG et noms de fichiers", test_png_and_files},
        {"synchro au demarrage", test_sync_plan},
        {"hidden barcodes", test_secret_codes},
        {"QR code", test_qr_code},
        {"saved QR codes", test_qr_list},
    };
    for(auto& t : tests) {
        const int before = g_failed;
        t.fn();
        printf("%-34s %s\n", t.name, g_failed == before ? "OK" : "ECHEC");
    }
    printf("\n%d verifications, %d echec(s)\n", g_checks, g_failed);
    return g_failed ? 1 : 0;
}
