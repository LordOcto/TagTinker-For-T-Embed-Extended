/*
 * TagTinker pour LilyGo T-Embed CC1101 (ESP32-S3)
 *
 * Portage de TagTinker (i12bp8, GPL-3.0) : https://github.com/i12bp8/TagTinker
 * Base : recherches de furrtek sur les etiquettes ESL infrarouges.
 *
 * USAGE : etiquettes que vous possedez legalement. Ne pas modifier des
 * etiquettes de magasin ni interferer avec l'infrastructure d'un tiers.
 *
 * Fonctions portees : gestion de profils d'etiquettes, detection du modele,
 * envoi d'une image BMP (mono ou couleur accent rouge/jaune) depuis la carte SD.
 * Non portes : tags a segments, SmartTag Color 2.6, broadcast, NFC, Wi-Fi.
 *
 * SPDX-License-Identifier: GPL-3.0-only
 */

#include <Arduino.h>
#include <SPI.h>
#include <SD.h>
#include <Preferences.h>
#include <TFT_eSPI.h>
#include <RotaryEncoder.h>
#include <FastLED.h>
#include <stdlib.h>
#include <string.h>

#include "board_pins.h"
#include "ir_tx.h"
#include "tagtinker_proto.h"
#include "ui_text.h"

/* ------------------------------------------------------------------------ */
/* Etat global                                                              */
/* ------------------------------------------------------------------------ */

static TFT_eSPI tft;
static RotaryEncoder encoder(ENCODER_INA, ENCODER_INB, RotaryEncoder::LatchMode::TWO03);
static Preferences prefs;

struct Settings {
    uint8_t dataRepeats; /* repetitions des trames de donnees : 1..10 */
    uint8_t compression; /* 0 auto, 1 brut, 2 RLE */
    uint8_t encInvert;   /* 0 normal, 1 inverse */
    uint8_t rotation;    /* 1 ou 3 */
    uint8_t brightness;  /* niveau utilisateur : 0..100 % */
    uint8_t ledEnabled;  /* 0 eteint, 1 actif */
    uint8_t ledColor;    /* 0..8 couleurs predefinies, 9 = Personnalisee */
    uint8_t ledBrightness; /* 0..100 % */
    uint8_t ledEffect;   /* 0 fixe, 1 rainbow anime, 2 pulse, 3 comet, 4 chase, 5 breathing */
    uint8_t ledSpeed;    /* 1..10 */
    uint8_t ledR, ledG, ledB; /* couleur personnalisee */
    uint8_t keyboardLayout; /* 0 AZERTY, 1 QWERTY */
};
static Settings g_set = {2, 0, 0, 3, 100, 1, 0, 35, 0, 5, 255, 80, 0, 0};

static CRGB g_leds[BOARD_RGB_LED_COUNT];
static bool g_ledsReady = false;
static uint32_t g_ledLastUpdate = 0;
static uint8_t g_ledLastPulse = 255;

static constexpr uint8_t BL_PWM_CHANNEL = 7;
static constexpr uint32_t BL_PWM_FREQUENCY = 5000;
static constexpr uint8_t BL_PWM_RESOLUTION = 8;

static void applyScreenBrightness() {
    /*
     * Valeur affichee : 0..100 %.
     * Valeur physique : 10..100 % pour conserver un retroeclairage visible.
     * Le calcul entier produit une consigne PWM stable sur 8 bits.
     */
    const uint16_t realPercent = 10U + ((uint16_t)g_set.brightness * 90U + 50U) / 100U;
    const uint16_t duty = (realPercent * 255U + 50U) / 100U;
    ledcWrite(BL_PWM_CHANNEL, duty);
}

static char g_barcode[18] = "A0000000000000000";
static constexpr uint8_t MAX_LABEL_PROFILES = 5;
static constexpr uint8_t PROFILE_NAME_LEN = 10;
struct SavedLabelProfile { char name[PROFILE_NAME_LEN + 1]; char barcode[18]; };
static SavedLabelProfile g_profiles[MAX_LABEL_PROFILES];
static uint8_t g_profileCount = 0;
static uint8_t g_activeProfile = 0;
static bool g_hasTag = false;
static TagTinkerTagProfile g_profile;
static uint8_t g_plid[4];

static bool g_sdOk = false;
static volatile bool g_cancel = false;

#define COL_BG     TFT_BLACK
#define COL_FG     TFT_WHITE
#define COL_DIM    0x7BEF
#define COL_HEAD   0x2B0F
#define COL_SEL    0x03EF
#define COL_OK     TFT_GREEN
#define COL_ERR    TFT_RED
#define COL_WARN   TFT_YELLOW

#define SCR_W 320
#define SCR_H 170

/* ------------------------------------------------------------------------ */
/* Entrees : encodeur + bouton                                              */
/* ------------------------------------------------------------------------ */

enum Ev { EV_NONE, EV_CW, EV_CCW, EV_CLICK, EV_LONG };

static void ledsUpdate(bool force = false);

static Ev pollEvent() {
    ledsUpdate();
    static long lastPos = 0;
    static bool down = false;
    static bool longSent = false;
    static uint32_t t0 = 0;

    encoder.tick();
    long p = encoder.getPosition();
    if(p != lastPos) {
        bool cw = p > lastPos;
        lastPos += cw ? 1 : -1;
        if(g_set.encInvert) cw = !cw;
        return cw ? EV_CW : EV_CCW;
    }

    bool pressed = (digitalRead(ENCODER_KEY) == LOW);
    if(pressed && !down) {
        down = true;
        longSent = false;
        t0 = millis();
    } else if(pressed && down) {
        if(!longSent && (millis() - t0) > 600) {
            longSent = true;
            return EV_LONG;
        }
    } else if(!pressed && down) {
        down = false;
        if(!longSent && (millis() - t0) > 30) return EV_CLICK;
    }
    return EV_NONE;
}

static Ev waitEvent() {
    for(;;) {
        Ev e = pollEvent();
        if(e != EV_NONE) return e;
        delay(1);
    }
}

/* Touche utilisateur laterale (GPIO6) = "Back". Etat repos lu au demarrage : fonctionne
 * que le bouton tire la broche vers le bas ou vers le haut. */
static int g_backIdle = HIGH;
static inline bool backKeyHeld() { return digitalRead(BOARD_USER_KEY) != g_backIdle; }

static void waitButtonRelease() {
    while(digitalRead(ENCODER_KEY) == LOW) delay(10);
    delay(30);
}

/* ------------------------------------------------------------------------ */
/* Dessin                                                                   */
/* ------------------------------------------------------------------------ */

#define TAGTINKER_VERSION "1.4.2"
#define TAGTINKER_MAIN_TITLE "TagTinker - T-Embed CC1101 V 1.4.2"

static void drawHeader(const char* title) {
    tft.fillRect(0, 0, SCR_W, 22, COL_HEAD);
    tft.setTextColor(COL_FG, COL_HEAD);
    tft.setTextDatum(TL_DATUM);
    /* Le titre principal est volontairement en petite police pour tenir sur 320 px. */
    const bool mainTitle = (strcmp(title, TAGTINKER_MAIN_TITLE) == 0);
    tft.drawString(uiText(title), 6, mainTitle ? 6 : 3, mainTitle ? 1 : 2);
}

static void drawFooter(const char* text) {
    tft.fillRect(0, SCR_H - 16, SCR_W, 16, COL_BG);
    tft.setTextColor(COL_DIM, COL_BG);
    tft.setTextDatum(TL_DATUM);
    tft.drawString(uiText(text), 6, SCR_H - 16, 1);
}

static void clearScreen(const char* title) {
    tft.fillScreen(COL_BG);
    drawHeader(title);
}

typedef void (*LabelFn)(int idx, char* out, size_t n);

/* Liste a defilement. Retourne l'index choisi, ou -1 sur appui long. */
static int runList(const char* title, LabelFn label, int count, int start, const char* footer) {
    const int ROW_H = 20;
    const int TOP = 26;
    const int VISIBLE = 6;
    int sel = start;
    if(sel < 0 || sel >= count) sel = 0;
    int first = 0;

    for(;;) {
        if(sel < first) first = sel;
        if(sel >= first + VISIBLE) first = sel - VISIBLE + 1;

        clearScreen(title);
        for(int i = 0; i < VISIBLE && (first + i) < count; i++) {
            int idx = first + i;
            int y = TOP + i * ROW_H;
            char buf[64];
            label(idx, buf, sizeof(buf));
            if(idx == sel) {
                tft.fillRect(0, y, SCR_W, ROW_H, COL_SEL);
                tft.setTextColor(COL_FG, COL_SEL);
            } else {
                tft.setTextColor(COL_FG, COL_BG);
            }
            tft.setTextDatum(TL_DATUM);
            tft.drawString(uiText(buf), 8, y + 2, 2);
        }
        if(count > VISIBLE) {
            tft.setTextColor(COL_DIM, COL_BG);
            char pos[16];
            snprintf(pos, sizeof(pos), "%d/%d", sel + 1, count);
            tft.setTextDatum(TR_DATUM);
            tft.drawString(pos, SCR_W - 4, 4, 1);
        }
        drawFooter(footer ? footer : "Tourner: choisir  Clic: valider  Appui long: retour");

        Ev e = waitEvent();
        if(e == EV_CW) sel = (sel + 1) % count;
        else if(e == EV_CCW) sel = (sel + count - 1) % count;
        else if(e == EV_CLICK) return sel;
        else if(e == EV_LONG) return -1;
    }
}

/* Message avec jusqu'a 4 lignes. Attend un clic. */
static void showMessage(const char* title, uint16_t color, const char* l1, const char* l2 = NULL,
                        const char* l3 = NULL, const char* l4 = NULL) {
    clearScreen(title);
    const char* lines[4] = {l1, l2, l3, l4};
    tft.setTextDatum(TL_DATUM);
    for(int i = 0; i < 4; i++) {
        if(!lines[i]) continue;
        tft.setTextColor(i == 0 ? color : COL_FG, COL_BG);
        tft.drawString(uiText(lines[i]), 8, 34 + i * 22, 2);
    }
    drawFooter("Clic: continuer");
    for(;;) {
        Ev e = waitEvent();
        if(e == EV_CLICK || e == EV_LONG) break;
    }
}

/* ------------------------------------------------------------------------ */
/* Reglages persistants                                                     */
/* ------------------------------------------------------------------------ */

static void settingsLoad() {
    prefs.begin("tagtinker", false);
    g_set.dataRepeats = prefs.getUChar("rep", 2);
    g_set.compression = prefs.getUChar("cmp", 0);
    g_set.encInvert = prefs.getUChar("inv", 0);
    g_set.rotation = prefs.getUChar("rot", 3);
    g_set.brightness = prefs.getUChar("bri", 100);
    g_set.ledEnabled = 1; /* le menu n'a plus d'interrupteur : luminosite 0 % = LED eteintes */
    if(prefs.isKey("ledcol2")) {
        g_set.ledColor = prefs.getUChar("ledcol2", 0);
    } else {
        /* Migration V1.4.1 -> V1.4.2 : 9 (rainbow fixe, supprime) -> Rouge, 10 (perso) -> 9. */
        uint8_t oldColor = prefs.getUChar("ledcol", 0);
        g_set.ledColor = (oldColor == 10) ? 9 : (oldColor == 9 ? 0 : oldColor);
    }
    g_set.ledBrightness = prefs.getUChar("ledbri", 35);
    g_set.ledEffect = prefs.getUChar("ledeff", 0);
    g_set.ledSpeed = prefs.getUChar("ledspd", 5);
    g_set.ledR = prefs.getUChar("ledr", 255); g_set.ledG = prefs.getUChar("ledg", 80); g_set.ledB = prefs.getUChar("ledb", 0);
    g_set.keyboardLayout = prefs.getUChar("kbd", 0);
    g_language = prefs.getUChar("lang", UI_EN) == UI_FR ? UI_FR : UI_EN;
    if(g_set.dataRepeats < 1 || g_set.dataRepeats > 10) g_set.dataRepeats = 2;
    if(g_set.compression > 2) g_set.compression = 0;
    if(g_set.encInvert > 1) g_set.encInvert = 0;
    if(g_set.rotation != 1 && g_set.rotation != 3) g_set.rotation = 3;
    if(g_set.brightness > 100) g_set.brightness = 100;
    if(g_set.ledEnabled > 1) g_set.ledEnabled = 1;
    if(g_set.ledColor > 9) g_set.ledColor = 0;
    if(g_set.ledBrightness > 100) g_set.ledBrightness = 35;
    if(g_set.ledEffect > 5) g_set.ledEffect = 0;
    if(g_set.ledSpeed < 1 || g_set.ledSpeed > 10) g_set.ledSpeed = 5;
    if(g_set.keyboardLayout > 1) g_set.keyboardLayout = 0;
    /* Charge les profils nommes. Migration automatique de l'ancien code-barres unique. */
    g_profileCount = 0;
    for(uint8_t i = 0; i < MAX_LABEL_PROFILES; ++i) {
        char bcKey[8], nameKey[8];
        snprintf(bcKey, sizeof(bcKey), "p%ubc", (unsigned)i);
        snprintf(nameKey, sizeof(nameKey), "p%unm", (unsigned)i);
        String bc = prefs.getString(bcKey, "");
        if(!tagtinker_is_barcode_valid(bc.c_str())) break;
        String nm = prefs.getString(nameKey, "");
        strncpy(g_profiles[i].barcode, bc.c_str(), 17);
        g_profiles[i].barcode[17] = '\0';
        if(nm.length() == 0) nm = String("LABEL ") + String(i + 1);
        strncpy(g_profiles[i].name, nm.c_str(), PROFILE_NAME_LEN);
        g_profiles[i].name[PROFILE_NAME_LEN] = '\0';
        ++g_profileCount;
    }
    if(g_profileCount == 0) {
        String legacy = prefs.getString("bc", "");
        if(tagtinker_is_barcode_valid(legacy.c_str())) {
            strncpy(g_profiles[0].barcode, legacy.c_str(), 17);
            g_profiles[0].barcode[17] = '\0';
            strcpy(g_profiles[0].name, "LABEL 1");
            g_profileCount = 1;
            prefs.putString("p0bc", g_profiles[0].barcode);
            prefs.putString("p0nm", g_profiles[0].name);
            prefs.putUChar("pcount", 1);
        }
    }
    g_activeProfile = prefs.getUChar("pact", 0);
    if(g_profileCount == 0 || g_activeProfile >= g_profileCount) g_activeProfile = 0;
    if(g_profileCount) strncpy(g_barcode, g_profiles[g_activeProfile].barcode, sizeof(g_barcode));
    g_barcode[17] = '\0';
}

static void settingsSave() {
    prefs.putUChar("rep", g_set.dataRepeats);
    prefs.putUChar("cmp", g_set.compression);
    prefs.putUChar("inv", g_set.encInvert);
    prefs.putUChar("rot", g_set.rotation);
    prefs.putUChar("bri", g_set.brightness);
    prefs.putUChar("ledon", g_set.ledEnabled);
    prefs.putUChar("ledcol2", g_set.ledColor);
    prefs.putUChar("ledbri", g_set.ledBrightness);
    prefs.putUChar("ledeff", g_set.ledEffect);
    prefs.putUChar("ledspd", g_set.ledSpeed);
    prefs.putUChar("ledr", g_set.ledR); prefs.putUChar("ledg", g_set.ledG); prefs.putUChar("ledb", g_set.ledB);
    prefs.putUChar("kbd", g_set.keyboardLayout);
    prefs.putUChar("lang", (uint8_t)g_language);
}

static void profilesSave() {
    prefs.putUChar("pcount", g_profileCount);
    prefs.putUChar("pact", g_activeProfile);
    for(uint8_t i = 0; i < MAX_LABEL_PROFILES; ++i) {
        char bcKey[8], nameKey[8];
        snprintf(bcKey, sizeof(bcKey), "p%ubc", (unsigned)i);
        snprintf(nameKey, sizeof(nameKey), "p%unm", (unsigned)i);
        if(i < g_profileCount) {
            prefs.putString(bcKey, g_profiles[i].barcode);
            prefs.putString(nameKey, g_profiles[i].name);
        } else {
            prefs.remove(bcKey);
            prefs.remove(nameKey);
        }
    }
    /* Maintient la cle historique pour compatibilite avec les anciennes versions. */
    if(g_profileCount) prefs.putString("bc", g_profiles[g_activeProfile].barcode);
    else prefs.remove("bc");
}

/* ------------------------------------------------------------------------ */
/* Carte SD                                                                 */
/* ------------------------------------------------------------------------ */

#define DROP_DIR "/tagtinker/dropped"

static bool sdInit() {
    if(g_sdOk) return true;
    digitalWrite(BOARD_LORA_CS, HIGH);
    digitalWrite(DISPLAY_CS, HIGH);
    SPI.begin(BOARD_SPI_SCK, BOARD_SPI_MISO, BOARD_SPI_MOSI);
    g_sdOk = SD.begin(BOARD_SD_CS, SPI, 4000000);
    if(g_sdOk) {
        SD.mkdir("/tagtinker");
        SD.mkdir(DROP_DIR);
    }
    return g_sdOk;
}

#define MAX_FILES 64
#define NAME_LEN  48
static char g_files[MAX_FILES][NAME_LEN];
static int g_fileCount = 0;

static bool endsWithBmp(const char* s) {
    size_t n = strlen(s);
    if(n < 5) return false;
    const char* e = s + n - 4;
    return e[0] == '.' && (e[1] == 'b' || e[1] == 'B') && (e[2] == 'm' || e[2] == 'M') &&
           (e[3] == 'p' || e[3] == 'P');
}

static void scanFiles() {
    g_fileCount = 0;
    File dir = SD.open(DROP_DIR);
    if(!dir || !dir.isDirectory()) return;
    File e = dir.openNextFile();
    while(e && g_fileCount < MAX_FILES) {
        if(!e.isDirectory()) {
            const char* full = e.name();
            const char* slash = strrchr(full, '/');
            const char* base = slash ? slash + 1 : full;
            if(base[0] != '.' && endsWithBmp(base) && strlen(base) < NAME_LEN) {
                strncpy(g_files[g_fileCount], base, NAME_LEN - 1);
                g_files[g_fileCount][NAME_LEN - 1] = '\0';
                g_fileCount++;
            }
        }
        e.close();
        e = dir.openNextFile();
    }
    dir.close();
}

/* ------------------------------------------------------------------------ */
/* Lecture BMP (meme logique que TagTinker)                                 */
/* ------------------------------------------------------------------------ */

#define BMP_ROW_BUF 128U

struct BmpInfo {
    uint32_t dataOffset;
    uint32_t rowStride;
    uint16_t width;
    uint16_t height;
    uint16_t bpp;
    bool topDown;
};

static uint32_t le32(const uint8_t* p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static bool bmpOpen(File& f, BmpInfo& info) {
    uint8_t h[54];
    if(f.read(h, sizeof(h)) != sizeof(h)) return false;
    if(h[0] != 'B' || h[1] != 'M') return false;

    uint16_t bpp = h[28] | (h[29] << 8);
    /* "2bpp" = deux plans de 1 bit empiles, ecrits par le preparateur d'images web. */
    if(!(bpp == 1 || bpp == 2)) return false;
    info.bpp = bpp;

    uint32_t rawW = le32(&h[18]);
    uint32_t rawH = le32(&h[22]);
    info.topDown = (rawH & 0x80000000U) != 0U;
    uint32_t absH = info.topDown ? (~rawH + 1U) : rawH;
    if(rawW == 0U || rawW > UINT16_MAX || absH == 0U || absH > UINT16_MAX) return false;

    info.width = (uint16_t)rawW;
    info.height = (uint16_t)absH;
    info.dataOffset = le32(&h[10]);
    info.rowStride = ((info.width + 31U) / 32U) * 4U;
    if(info.rowStride > BMP_ROW_BUF) return false;
    return true;
}

static inline uint8_t bmpPixel(const uint8_t* row, uint16_t x) {
    uint8_t bit = (row[x / 8U] >> (7U - (x % 8U))) & 1U;
    return bit ? 0U : 1U;
}

static inline uint16_t mapCoord(uint16_t out, uint16_t outSize, uint16_t srcSize) {
    if(outSize == 0U || srcSize == 0U) return 0U;
    uint32_t v = (uint32_t)out * (uint32_t)srcSize / (uint32_t)outSize;
    if(v >= srcSize) v = srcSize - 1U;
    return (uint16_t)v;
}

static bool bmpReadRow(File& f, const BmpInfo& info, uint16_t srcY, uint16_t planeOffRows, uint8_t* row) {
    uint16_t actual = info.topDown ? srcY : (uint16_t)(info.height - 1U - srcY);
    uint32_t off = info.dataOffset + ((uint32_t)actual + (uint32_t)planeOffRows) * info.rowStride;
    if(!f.seek(off)) return false;
    return f.read(row, info.rowStride) == info.rowStride;
}

/* Lit un plan complet, redimensionne au plus proche voisin vers la taille de l'etiquette. */
static bool bmpLoadPlane(File& f, const BmpInfo& info, uint16_t w, uint16_t h, uint16_t planeOffRows,
                         uint8_t* out) {
    uint8_t row[BMP_ROW_BUF];
    uint16_t cached = UINT16_MAX;
    for(uint16_t y = 0; y < h; y++) {
        uint16_t sy = mapCoord(y, h, info.height);
        if(sy != cached) {
            if(!bmpReadRow(f, info, sy, planeOffRows, row)) return false;
            cached = sy;
        }
        uint8_t* dst = out + (size_t)y * w;
        for(uint16_t x = 0; x < w; x++) {
            dst[x] = bmpPixel(row, mapCoord(x, w, info.width));
        }
    }
    return true;
}

/* ------------------------------------------------------------------------ */
/* Envoi                                                                    */
/* ------------------------------------------------------------------------ */

static bool stopCb() {
    if(digitalRead(ENCODER_KEY) == LOW) g_cancel = true;
    return g_cancel;
}

static void drawTx(const char* stage, size_t cur, size_t total) {
    tft.fillRect(0, 30, SCR_W, 90, COL_BG);
    tft.setTextDatum(TL_DATUM);
    tft.setTextColor(COL_FG, COL_BG);
    tft.drawString(uiText(stage), 8, 34, 2);

    const int bx = 8, by = 70, bw = SCR_W - 16, bh = 18;
    tft.drawRect(bx, by, bw, bh, COL_DIM);
    if(total > 0) {
        int fill = (int)(((uint64_t)cur * (uint64_t)(bw - 4)) / total);
        tft.fillRect(bx + 2, by + 2, fill, bh - 4, COL_OK);
    }
    char buf[32];
    if(g_language == UI_EN) snprintf(buf, sizeof(buf), "%u / %u frames", (unsigned)cur, (unsigned)total);
    else snprintf(buf, sizeof(buf), "%u / %u trames", (unsigned)cur, (unsigned)total);
    tft.setTextColor(COL_DIM, COL_BG);
    tft.drawString(buf, 8, 96, 2);
}

/* Sequence identique a TagTinker : ping -> parametres -> donnees -> rafraichissement. */
static bool txSequence(const TagTinkerImagePayload& pl, uint8_t page, uint16_t w, uint16_t h) {
    uint8_t frame[TAGTINKER_MAX_FRAME_SIZE];
    size_t frames = pl.byte_count / TAGTINKER_IMAGE_DATA_BYTES_PER_FRAME;

    drawTx("Reveil de l'etiquette...", 0, frames);
    size_t len = tagtinker_make_ping_frame(frame, g_plid);
    if(!ir_transmit(frame, len, 80, 1, stopCb)) return false;
    delay(50);

    drawTx("Envoi des parametres...", 0, frames);
    len = tagtinker_make_image_param_frame(
        frame, g_plid, (uint16_t)pl.byte_count, pl.comp_type, page, w, h, 0, 0);
    if(!ir_transmit(frame, len, 15, 1, stopCb)) return false;
    delay(50);

    drawTx("Envoi de l'image...", 0, frames);
    for(size_t i = 0; i < frames; i++) {
        len = tagtinker_make_image_data_frame(
            frame, g_plid, (uint16_t)i, &pl.data[i * TAGTINKER_IMAGE_DATA_BYTES_PER_FRAME]);
        if(!ir_transmit(frame, len, g_set.dataRepeats, 1, stopCb)) return false;
        if(((i + 1U) % 32U) == 0U && (i + 1U) < frames) delay(1);
        if((i % 8U) == 0U) drawTx("Envoi de l'image...", i, frames);
    }
    drawTx("Envoi de l'image...", frames, frames);
    delay(50);

    drawTx("Rafraichissement...", frames, frames);
    len = tagtinker_make_refresh_frame(frame, g_plid);
    if(!ir_transmit(frame, len, 20, 1, stopCb)) return false;
    return true;
}

static bool profileSendable(const TagTinkerTagProfile& p, const char** why) {
    if(!p.known) {
        *why = "Type d'etiquette inconnu";
        return false;
    }
    if(p.type_code == TAGTINKER_TYPE_SMARTAG_COLOR_26) {
        *why = "SmartTag Color 2.6 non porte";
        return false;
    }
    if(p.kind != TagTinkerTagKindDotMatrix || p.width == 0 || p.height == 0) {
        *why = "Tag a segments: pas d'image";
        return false;
    }
    return true;
}

/* Prepare l'image puis l'envoie. Retourne un message d'erreur, ou NULL si tout s'est bien passe. */
static const char* sendBmp(const char* fileName, uint8_t page) {
    char path[96];
    snprintf(path, sizeof(path), "%s/%s", DROP_DIR, fileName);

    File f = SD.open(path, FILE_READ);
    if(!f) return "Ouverture du fichier impossible";

    BmpInfo info;
    memset(&info, 0, sizeof(info));
    if(!bmpOpen(f, info)) {
        f.close();
        return "BMP invalide (1 ou 2 bits requis)";
    }

    const uint16_t w = g_profile.width;
    const uint16_t h = g_profile.height;
    const size_t count = (size_t)w * h;
    const bool accent =
        g_profile.color == TagTinkerTagColorRed || g_profile.color == TagTinkerTagColorYellow;

    uint8_t* p1 = (uint8_t*)malloc(count);
    uint8_t* p2 = accent ? (uint8_t*)malloc(count) : NULL;
    if(!p1 || (accent && !p2)) {
        free(p1);
        free(p2);
        f.close();
        return "Memoire insuffisante";
    }

    bool ok = bmpLoadPlane(f, info, w, h, 0, p1);
    if(ok && accent) {
        if(info.bpp == 2) ok = bmpLoadPlane(f, info, w, h, info.height, p2);
        else memset(p2, 1, count);
    }
    f.close();
    if(!ok) {
        free(p1);
        free(p2);
        return "Lecture du BMP echouee";
    }

    TagTinkerCompressionMode mode = TagTinkerCompressionAuto;
    if(g_set.compression == 1) mode = TagTinkerCompressionRaw;
    else if(g_set.compression == 2) mode = TagTinkerCompressionRle;

    TagTinkerImagePayload pl;
    memset(&pl, 0, sizeof(pl));
    ok = tagtinker_encode_planes_payload(p1, p2, count, mode, &pl);
    free(p1);
    free(p2);
    if(!ok) return "Encodage impossible (memoire)";

    /* Le champ "nombre d'octets" de la trame de parametres fait 16 bits. */
    if(pl.byte_count == 0 || pl.byte_count > 65535U) {
        tagtinker_free_image_payload(&pl);
        return "Image trop lourde pour ce protocole";
    }

    clearScreen("Envoi en cours");
    drawFooter("Appuyez sur le bouton pour annuler");
    waitButtonRelease();
    g_cancel = false;

    if(!ir_init()) {
        tagtinker_free_image_payload(&pl);
        return "Init IR (RMT) echouee";
    }
    bool sent = txSequence(pl, page, w, h);
    ir_deinit();
    tagtinker_free_image_payload(&pl);
    waitButtonRelease();

    if(!sent) return g_cancel ? "Envoi annule" : "Echec de l'envoi IR";
    return NULL;
}

/* ------------------------------------------------------------------------ */
/* Ecrans                                                                   */
/* ------------------------------------------------------------------------ */

static void updateTagFromBarcode() {
    g_hasTag = false;
    memset(&g_profile, 0, sizeof(g_profile));
    if(!tagtinker_is_barcode_valid(g_barcode)) return;
    if(!tagtinker_barcode_to_plid(g_barcode, g_plid)) return;
    tagtinker_barcode_to_profile(g_barcode, &g_profile);
    g_hasTag = true;
}

static const char* colorName(TagTinkerTagColor c) {
    switch(c) {
    case TagTinkerTagColorRed: return "noir/blanc/rouge";
    case TagTinkerTagColorYellow: return "noir/blanc/jaune";
    default: return "noir/blanc";
    }
}

/* Editeur de code-barres : 1 lettre + 16 chiffres. */
static bool editBarcode(char* target) {
    char buf[18];
    strncpy(buf, target, 17);
    buf[17] = '\0';
    /* garantit un format valide pour l'edition */
    if(buf[0] < 'A' || buf[0] > 'Z') buf[0] = 'A';
    for(int i = 1; i < 17; i++)
        if(buf[i] < '0' || buf[i] > '9') buf[i] = '0';

    int cur = 0; /* 0..16 = caracteres, 17 = bouton OK */
    for(;;) {
        clearScreen("Code-barres de l'etiquette");
        tft.setTextDatum(TL_DATUM);
        for(int i = 0; i < 17; i++) {
            int x = 8 + i * 18;
            char s[2] = {buf[i], 0};
            if(i == cur) {
                tft.fillRect(x - 2, 46, 18, 30, COL_SEL);
                tft.setTextColor(COL_FG, COL_SEL);
            } else {
                tft.setTextColor(COL_FG, COL_BG);
            }
            tft.drawString(s, x, 48, 4);
        }
        if(cur == 17) tft.fillRect(100, 100, 120, 26, COL_OK);
        else tft.drawRect(100, 100, 120, 26, COL_DIM);
        tft.setTextColor(cur == 17 ? COL_BG : COL_FG, cur == 17 ? COL_OK : COL_BG);
        tft.setTextDatum(MC_DATUM);
        tft.drawString(uiText("VALIDER"), 160, 113, 2);
        drawFooter("Tourner: valeur  Clic: suivant  Long: precedent");

        Ev e = waitEvent();
        if(e == EV_CW || e == EV_CCW) {
            int d = (e == EV_CW) ? 1 : -1;
            if(cur == 0) {
                buf[0] = (char)('A' + ((buf[0] - 'A' + d + 26) % 26));
            } else if(cur < 17) {
                buf[cur] = (char)('0' + ((buf[cur] - '0' + d + 10) % 10));
            }
        } else if(e == EV_CLICK) {
            if(cur < 17) {
                cur++;
            } else {
                strncpy(target, buf, 17);
                target[17] = '\0';
                return true;
            }
        } else if(e == EV_LONG) {
            if(cur == 0) return false;
            cur--;
        }
    }
}

static void showCurrentLabelInfo() {
    updateTagFromBarcode();
    if(!g_hasTag) {
        showMessage("Code-barres", COL_ERR, "Code-barres invalide.");
        return;
    }
    if(!g_profile.known) {
        char l2[40];
        if(g_language == UI_EN) snprintf(l2, sizeof(l2), "Tag type: %u", (unsigned)g_profile.type_code);
        else snprintf(l2, sizeof(l2), "Type de tag: %u", (unsigned)g_profile.type_code);
        showMessage("Etiquette non reconnue", COL_WARN, "Aucun profil pour ce type.", l2,
                    "Verifiez le code-barres.");
        return;
    }
    char l1[48], l2[48], l3[48];
    snprintf(l1, sizeof(l1), "%s", g_profile.model_name ? g_profile.model_name : "?");
    if(g_profile.width && g_profile.height) {
        if(g_language == UI_EN) snprintf(l2, sizeof(l2), "Display: %ux%u px", (unsigned)g_profile.width, (unsigned)g_profile.height);
        else snprintf(l2, sizeof(l2), "Ecran: %ux%u px", (unsigned)g_profile.width, (unsigned)g_profile.height);
    } else snprintf(l2, sizeof(l2), "Ecran a segments");
    snprintf(l3, sizeof(l3), "%s: %s", g_language == UI_EN ? "Colors" : "Couleurs", uiText(colorName(g_profile.color)));
    const char* why = NULL;
    if(!profileSendable(g_profile, &why)) showMessage("Etiquette detectee", COL_WARN, l1, l2, l3, why);
    else showMessage("Etiquette detectee", COL_OK, l1, l2, l3, "Pret pour l'envoi d'image.");
}

/* ------------------------------------------------------------------------ */
/* Clavier de saisie du nom de profil                                       */
/*   Lignes strictes AZERTY / QWERTY, chiffres au-dessus, 2 lignes de       */
/*   caracteres speciaux. Molette = touche suivante/precedente.             */
/*   Touche Back (GPIO6) maintenue + molette = changement de ligne.         */
/* ------------------------------------------------------------------------ */

enum KbKind : uint8_t { KB_CHAR, KB_SPACE, KB_DEL, KB_OK };
struct KbKey { const char* label; uint8_t span; uint8_t kind; };
struct KbRow { const KbKey* keys; uint8_t count; };

#define KC(c) {c, 1, KB_CHAR}
#define KB_COLS 10

static const KbKey KB_NUM[]  = {KC("1"),KC("2"),KC("3"),KC("4"),KC("5"),KC("6"),KC("7"),KC("8"),KC("9"),KC("0")};
/* AZERTY : azertyuiop / qsdfghjklm / wxcvbn */
static const KbKey KB_AZ1[]  = {KC("A"),KC("Z"),KC("E"),KC("R"),KC("T"),KC("Y"),KC("U"),KC("I"),KC("O"),KC("P")};
static const KbKey KB_AZ2[]  = {KC("Q"),KC("S"),KC("D"),KC("F"),KC("G"),KC("H"),KC("J"),KC("K"),KC("L"),KC("M")};
static const KbKey KB_AZ3[]  = {KC("W"),KC("X"),KC("C"),KC("V"),KC("B"),KC("N"),
                                {"SPC", 2, KB_SPACE}, {"DEL", 1, KB_DEL}, {"OK", 1, KB_OK}};
/* QWERTY : qwertyuiop / asdfghjkl / zxcvbnm */
static const KbKey KB_QW1[]  = {KC("Q"),KC("W"),KC("E"),KC("R"),KC("T"),KC("Y"),KC("U"),KC("I"),KC("O"),KC("P")};
static const KbKey KB_QW2[]  = {KC("A"),KC("S"),KC("D"),KC("F"),KC("G"),KC("H"),KC("J"),KC("K"),KC("L")};
static const KbKey KB_QW3[]  = {KC("Z"),KC("X"),KC("C"),KC("V"),KC("B"),KC("N"),KC("M"),
                                {"SPC", 1, KB_SPACE}, {"DEL", 1, KB_DEL}, {"OK", 1, KB_OK}};
/* Caracteres speciaux courants */
static const KbKey KB_SP1[]  = {KC("-"),KC("_"),KC("."),KC(","),KC(":"),KC(";"),KC("!"),KC("?"),KC("@"),KC("#")};
static const KbKey KB_SP2[]  = {KC("&"),KC("+"),KC("/"),KC("("),KC(")"),KC("'"),KC("*"),KC("="),KC("%"),KC("$")};

#define KB_ROW(a) {a, (uint8_t)(sizeof(a) / sizeof(a[0]))}
#define KB_ROWS 6
static const KbRow KB_AZERTY[KB_ROWS] = {KB_ROW(KB_NUM), KB_ROW(KB_AZ1), KB_ROW(KB_AZ2), KB_ROW(KB_AZ3), KB_ROW(KB_SP1), KB_ROW(KB_SP2)};
static const KbRow KB_QWERTY[KB_ROWS] = {KB_ROW(KB_NUM), KB_ROW(KB_QW1), KB_ROW(KB_QW2), KB_ROW(KB_QW3), KB_ROW(KB_SP1), KB_ROW(KB_SP2)};

/* Colonne de depart de la touche idx dans la ligne. */
static int kbStartCol(const KbRow& row, int idx) {
    int col = 0;
    for(int i = 0; i < idx; ++i) col += row.keys[i].span;
    return col;
}

/* Touche de la ligne qui couvre la colonne donnee (ou la derniere si la ligne est plus courte). */
static int kbKeyAtCol(const KbRow& row, int col) {
    int c = 0;
    for(int i = 0; i < row.count; ++i) {
        if(col < c + row.keys[i].span) return i;
        c += row.keys[i].span;
    }
    return row.count - 1;
}

static bool editProfileName(char* target) {
    const KbRow* rows = g_set.keyboardLayout ? KB_QWERTY : KB_AZERTY;
    char buf[PROFILE_NAME_LEN + 1] = {0};
    strncpy(buf, target, PROFILE_NAME_LEN);
    buf[PROFILE_NAME_LEN] = '\0';
    int length = (int)strlen(buf);
    int selRow = 1; /* demarre sur la premiere ligne de lettres */
    int selIdx = 0;

    const int keyW = 30;
    const int keyH = 17;
    const int gapX = 2;
    const int gapY = 1;
    const int left = 1;
    const int top = 45;

    for(;;) {
        clearScreen("Nom du profil");
        tft.setTextDatum(TL_DATUM);
        tft.setTextColor(COL_FG, COL_BG);
        char preview[24];
        snprintf(preview, sizeof(preview), "%s: %s_", uiText("Nom"), buf);
        tft.drawString(preview, 6, 27, 2);

        for(int r = 0; r < KB_ROWS; ++r) {
            int col = 0;
            for(int i = 0; i < rows[r].count; ++i) {
                const KbKey& k = rows[r].keys[i];
                const int x = left + col * (keyW + gapX);
                const int y = top + r * (keyH + gapY);
                const int w = k.span * keyW + (k.span - 1) * gapX;
                const bool active = (r == selRow && i == selIdx);
                const uint16_t bg = active ? COL_SEL : COL_BG;
                tft.fillRoundRect(x, y, w, keyH, 2, bg);
                if(!active) tft.drawRoundRect(x, y, w, keyH, 2, COL_DIM);
                tft.setTextDatum(MC_DATUM);
                tft.setTextColor(COL_FG, bg); /* texte toujours blanc */
                tft.drawString(k.label, x + w / 2, y + keyH / 2, k.kind == KB_CHAR ? 2 : 1);
                col += k.span;
            }
        }
        drawFooter("Molette: touche  Back+molette: ligne  Long: retour");

        Ev e = waitEvent();
        if(e == EV_CW || e == EV_CCW) {
            const int d = (e == EV_CW) ? 1 : -1;
            if(backKeyHeld()) {
                /* Back + molette : change de ligne en gardant la colonne. */
                const int col = kbStartCol(rows[selRow], selIdx);
                selRow = (selRow + d + KB_ROWS) % KB_ROWS;
                selIdx = kbKeyAtCol(rows[selRow], col);
            } else {
                /* Molette seule : touche suivante, passe a la ligne suivante en fin de ligne. */
                selIdx += d;
                if(selIdx >= rows[selRow].count) {
                    selRow = (selRow + 1) % KB_ROWS;
                    selIdx = 0;
                } else if(selIdx < 0) {
                    selRow = (selRow + KB_ROWS - 1) % KB_ROWS;
                    selIdx = rows[selRow].count - 1;
                }
            }
        } else if(e == EV_LONG) {
            return false;
        } else if(e == EV_CLICK) {
            const KbKey& k = rows[selRow].keys[selIdx];
            if(k.kind == KB_CHAR) {
                if(length < PROFILE_NAME_LEN) {
                    buf[length++] = k.label[0];
                    buf[length] = '\0';
                }
            } else if(k.kind == KB_SPACE) {
                if(length < PROFILE_NAME_LEN) buf[length++] = ' ';
                buf[length] = '\0';
            } else if(k.kind == KB_DEL) {
                if(length > 0) buf[--length] = '\0';
            } else { /* KB_OK */
                while(length > 0 && buf[length - 1] == ' ') buf[--length] = '\0';
                int first = 0;
                while(buf[first] == ' ') ++first;
                if(first > 0) {
                    memmove(buf, buf + first, strlen(buf + first) + 1);
                    length = (int)strlen(buf);
                }
                if(length == 0) {
                    showMessage("Nom du profil", COL_WARN, "Le nom ne peut pas etre vide.");
                } else {
                    strncpy(target, buf, PROFILE_NAME_LEN);
                    target[PROFILE_NAME_LEN] = '\0';
                    return true;
                }
            }
        }
    }
}

static void profileListLabel(int idx, char* out, size_t n) {
    if(idx < g_profileCount) {
        snprintf(out, n, "%c %s", idx == g_activeProfile ? '*' : ' ', g_profiles[idx].name);
    } else snprintf(out, n, "%s", uiText("Retour"));
}

static void selectLabelProfile() {
    if(!g_profileCount) {
        showMessage("Gestion des etiquettes", COL_WARN, "Aucun profil enregistre.");
        return;
    }
    int sel = runList("Choisir un profil", profileListLabel, g_profileCount + 1, g_activeProfile,
                      "Tourner: choisir  Clic: activer  Appui long: retour");
    if(sel < 0 || sel >= g_profileCount) return;
    g_activeProfile = (uint8_t)sel;
    strncpy(g_barcode, g_profiles[sel].barcode, sizeof(g_barcode));
    g_barcode[17] = '\0';
    profilesSave();
    showCurrentLabelInfo();
}

static void addLabelProfile() {
    if(g_profileCount >= MAX_LABEL_PROFILES) {
        showMessage("Ajouter un profil", COL_WARN, "Nombre maximum atteint.", "5 profils maximum.");
        return;
    }
    SavedLabelProfile item = {};
    strcpy(item.barcode, "A0000000000000000");
    if(!editBarcode(item.barcode)) return;
    if(!tagtinker_is_barcode_valid(item.barcode)) {
        showMessage("Code-barres", COL_ERR, "Code-barres invalide.");
        return;
    }
    snprintf(item.name, sizeof(item.name), "LABEL %u", (unsigned)(g_profileCount + 1));
    if(!editProfileName(item.name)) return;
    g_profiles[g_profileCount] = item;
    g_activeProfile = g_profileCount;
    ++g_profileCount;
    strncpy(g_barcode, item.barcode, sizeof(g_barcode));
    g_barcode[17] = '\0';
    profilesSave();
    showCurrentLabelInfo();
}

static void renameLabelProfile() {
    if(!g_profileCount) {
        showMessage("Renommer profil", COL_WARN, "Aucun profil enregistre.");
        return;
    }
    int sel = runList("Renommer le profil", profileListLabel, g_profileCount + 1,
                      g_activeProfile, "Tourner: choisir  Clic: modifier  Appui long: retour");
    if(sel < 0 || sel >= g_profileCount) return;
    if(editProfileName(g_profiles[sel].name)) profilesSave();
}

static void deleteLabelProfile() {
    if(!g_profileCount) {
        showMessage("Supprimer profil", COL_WARN, "Aucun profil enregistre.");
        return;
    }
    int sel = runList("Supprimer le profil", profileListLabel, g_profileCount + 1,
                      g_activeProfile, "Tourner: choisir  Clic: supprimer  Appui long: retour");
    if(sel < 0 || sel >= g_profileCount) return;

    clearScreen("Confirmer suppression");
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(COL_WARN, COL_BG);
    tft.drawString(g_profiles[sel].name, 160, 62, 2);
    tft.setTextColor(COL_FG, COL_BG);
    tft.drawString(uiText("Clic: supprimer"), 160, 92, 2);
    drawFooter("Appui long: annuler");
    for(;;) {
        Ev e = waitEvent();
        if(e == EV_LONG) return;
        if(e == EV_CLICK) break;
    }

    const bool deletedActive = (sel == g_activeProfile);
    for(uint8_t i = (uint8_t)sel; i + 1 < g_profileCount; ++i)
        g_profiles[i] = g_profiles[i + 1];
    --g_profileCount;

    if(g_profileCount == 0) {
        g_activeProfile = 0;
        strcpy(g_barcode, "A0000000000000000");
        g_hasTag = false;
        memset(&g_profile, 0, sizeof(g_profile));
    } else {
        if(sel < g_activeProfile) --g_activeProfile;
        else if(deletedActive && g_activeProfile >= g_profileCount)
            g_activeProfile = g_profileCount - 1;
        if(deletedActive || sel < g_activeProfile) {
            strncpy(g_barcode, g_profiles[g_activeProfile].barcode, sizeof(g_barcode));
            g_barcode[17] = '\0';
            updateTagFromBarcode();
        }
    }
    profilesSave();
}

#define LABEL_MGMT_COUNT 5
static void labelManagementLabel(int idx, char* out, size_t n) {
    switch(idx) {
    case 0: snprintf(out, n, "%s", uiText("Choisir un profil")); break;
    case 1: snprintf(out, n, "%s", uiText("Ajouter un profil")); break;
    case 2: snprintf(out, n, "%s", uiText("Renommer le profil")); break;
    case 3: snprintf(out, n, "%s", uiText("Supprimer le profil")); break;
    default: snprintf(out, n, "%s", uiText("Retour")); break;
    }
}

static void screenLabelManagement() {
    int sel = 0;
    for(;;) {
        sel = runList("Gestion des etiquettes", labelManagementLabel, LABEL_MGMT_COUNT, sel,
                      "Tourner: choisir  Clic: valider  Appui long: retour");
        if(sel < 0 || sel == LABEL_MGMT_COUNT - 1) return;
        switch(sel) {
        case 0: selectLabelProfile(); break;
        case 1: addLabelProfile(); break;
        case 2: renameLabelProfile(); break;
        case 3: deleteLabelProfile(); break;
        }
    }
}

static uint8_t pickPage() {
    uint8_t page = 0;
    for(;;) {
        clearScreen("Page de l'etiquette");
        tft.setTextDatum(MC_DATUM);
        tft.setTextColor(COL_FG, COL_BG);
        char s[4];
        snprintf(s, sizeof(s), "%u", page);
        tft.drawString(s, 160, 80, 7);
        drawFooter("Tourner: page 0-7  Clic: valider  Appui long: annuler");
        Ev e = waitEvent();
        if(e == EV_CW) page = (page + 1) & 7;
        else if(e == EV_CCW) page = (page + 7) & 7;
        else if(e == EV_CLICK) return page;
        else if(e == EV_LONG) return 0xFF;
    }
}

static void fileLabel(int idx, char* out, size_t n) {
    snprintf(out, n, "%s", g_files[idx]);
}

static void screenSend() {
    if(!g_hasTag) {
        showMessage("Envoyer une image", COL_WARN, "Saisissez d'abord un", "code-barres d'etiquette.");
        return;
    }
    const char* why = NULL;
    if(!profileSendable(g_profile, &why)) {
        showMessage("Envoyer une image", COL_ERR, "Etiquette non prise en charge:", why);
        return;
    }
    if(!sdInit()) {
        showMessage("Carte SD", COL_ERR, "Carte SD introuvable.", "Utilisez une SD FAT32",
                    "(SanDisk 32 Go max conseille).");
        return;
    }
    scanFiles();
    if(g_fileCount == 0) {
        showMessage("Aucun BMP", COL_WARN, "Copiez vos images BMP dans:", DROP_DIR, "puis reessayez.");
        return;
    }

    int pick = runList("Choisir une image BMP", fileLabel, g_fileCount, 0, NULL);
    if(pick < 0) return;

    uint8_t page = pickPage();
    if(page == 0xFF) return;

    char l1[56], l2[56];
    snprintf(l1, sizeof(l1), "%s", g_files[pick]);
    if(g_language == UI_EN) snprintf(l2, sizeof(l2), "To: %s (page %u)", g_profile.model_name ? g_profile.model_name : "?", page);
    else snprintf(l2, sizeof(l2), "Vers: %s (page %u)", g_profile.model_name ? g_profile.model_name : "?", page);
    clearScreen("Confirmer l'envoi");
    tft.setTextDatum(TL_DATUM);
    tft.setTextColor(COL_FG, COL_BG);
    tft.drawString(l1, 8, 40, 2);
    tft.drawString(l2, 8, 64, 2);
    tft.setTextColor(COL_WARN, COL_BG);
    tft.drawString(uiText("Clic = ENVOYER"), 8, 96, 2);
    tft.setTextColor(COL_DIM, COL_BG);
    tft.drawString(uiText("Appui long = annuler"), 8, 120, 2);
    for(;;) {
        Ev e = waitEvent();
        if(e == EV_LONG) return;
        if(e == EV_CLICK) break;
    }

    const char* err = sendBmp(g_files[pick], page);
    if(err) showMessage("Envoi", COL_ERR, err);
    else showMessage("Envoi termine", COL_OK, "Image envoyee.", "L'ecran e-ink se rafraichit",
                     "dans quelques secondes.");
}

/* --- RGB LEDs WS2812 integrees (GPIO14, 8 pixels) --- */

#define LED_COLOR_COUNT  10 /* 9 couleurs predefinies + Personnalisee */
#define LED_COLOR_CUSTOM 9
#define LED_EFFECT_COUNT 6

static const CRGB LED_COLORS[LED_COLOR_CUSTOM] = {
    CRGB::Red, CRGB::Green, CRGB::Blue, CRGB::Cyan, CRGB::Magenta,
    CRGB::Yellow, CRGB::White, CRGB::Orange, CRGB::Purple
};
static const char* const LED_COLOR_FR[LED_COLOR_COUNT] = {"Rouge", "Vert", "Bleu", "Cyan", "Magenta", "Jaune", "Blanc", "Orange", "Violet", "Personnalisee"};
static const char* const LED_COLOR_EN[LED_COLOR_COUNT] = {"Red", "Green", "Blue", "Cyan", "Magenta", "Yellow", "White", "Orange", "Purple", "Custom"};
static const char* const LED_EFFECT_FR[LED_EFFECT_COUNT] = {"Fixe", "Rainbow anime", "Pulsation", "Comete", "Scanner", "Respiration"};
static const char* const LED_EFFECT_EN[LED_EFFECT_COUNT] = {"Static", "Animated rainbow", "Pulse", "Comet", "Scanner", "Breathing"};

static CRGB selectedLedColor() {
    if(g_set.ledColor == LED_COLOR_CUSTOM) return CRGB(g_set.ledR, g_set.ledG, g_set.ledB);
    return LED_COLORS[g_set.ledColor < LED_COLOR_CUSTOM ? g_set.ledColor : 0];
}
static void ledsUpdate(bool force) {
    if(!g_ledsReady) return;
    const uint32_t now = millis();
    const uint16_t interval = (uint16_t)(260U - (g_set.ledSpeed * 23U));
    const uint32_t minGap = (interval / 8U) < 12U ? 12U : (interval / 8U);
    if(!force && (now - g_ledLastUpdate) < minGap) return;
    g_ledLastUpdate = now;
    if(!g_set.ledEnabled || g_set.ledBrightness == 0) {
        if(force || g_ledLastPulse != 0) { FastLED.clear(); FastLED.show(); g_ledLastPulse = 0; }
        return;
    }
    FastLED.setBrightness((uint8_t)(((uint16_t)g_set.ledBrightness * 255U + 50U) / 100U));
    const uint8_t phase = (uint8_t)(now / interval);
    const CRGB color = selectedLedColor();
    switch(g_set.ledEffect) {
    case 1: /* arc-en-ciel anime */
        for(uint8_t i=0;i<BOARD_RGB_LED_COUNT;i++) g_leds[i]=CHSV((uint8_t)(phase*3U+i*32U),255,255);
        break;
    case 2: { uint8_t v=beatsin8((uint8_t)(4U+g_set.ledSpeed*3U),35,255); fill_solid(g_leds,BOARD_RGB_LED_COUNT,color); for(uint8_t i=0;i<BOARD_RGB_LED_COUNT;i++) g_leds[i].nscale8_video(v); break; }
    case 3: { /* comete */
        fill_solid(g_leds,BOARD_RGB_LED_COUNT,CRGB::Black); uint8_t head=phase%BOARD_RGB_LED_COUNT;
        g_leds[head]=color; g_leds[(head+BOARD_RGB_LED_COUNT-1)%BOARD_RGB_LED_COUNT]=color; g_leds[(head+BOARD_RGB_LED_COUNT-2)%BOARD_RGB_LED_COUNT]=color; g_leds[(head+BOARD_RGB_LED_COUNT-1)%BOARD_RGB_LED_COUNT].nscale8(90); g_leds[(head+BOARD_RGB_LED_COUNT-2)%BOARD_RGB_LED_COUNT].nscale8(25); break; }
    case 4: { /* scanner : un point fait l'aller-retour sur la barre, avec une traine derriere lui */
        fill_solid(g_leds,BOARD_RGB_LED_COUNT,CRGB::Black);
        const int cycle = 2 * (BOARD_RGB_LED_COUNT - 1);
        const int p = (int)((now / interval) % (uint32_t)cycle);
        const bool forward = p < BOARD_RGB_LED_COUNT;
        const int head = forward ? p : cycle - p;
        const int dir = forward ? -1 : 1; /* la traine est du cote d'ou il vient */
        g_leds[head] = color;
        for(int t = 1; t <= 2; t++) {
            const int idx = head + dir * t;
            if(idx >= 0 && idx < BOARD_RGB_LED_COUNT) {
                CRGB c = color;
                c.nscale8(t == 1 ? 90 : 25);
                g_leds[idx] = c;
            }
        }
        break; }
    case 5: { uint8_t v=beatsin8((uint8_t)(3U+g_set.ledSpeed*2U),10,255); fill_solid(g_leds,BOARD_RGB_LED_COUNT,color); for(uint8_t i=0;i<BOARD_RGB_LED_COUNT;i++) g_leds[i].nscale8_video(v); break; }
    default:
        fill_solid(g_leds,BOARD_RGB_LED_COUNT,color);
        break;
    }
    FastLED.show(); g_ledLastPulse=255;
}

static void ledsInit() {
    FastLED.addLeds<WS2812B, BOARD_RGB_LED, GRB>(g_leds, BOARD_RGB_LED_COUNT);
    FastLED.setDither(false);
    g_ledsReady = true;
    ledsUpdate(true);
}

static void ledColorLabel(int idx, char* out, size_t n) {
    const char* name = g_language == UI_EN ? LED_COLOR_EN[idx] : LED_COLOR_FR[idx];
    snprintf(out, n, "%s%s", idx == (int)g_set.ledColor ? "> " : "  ", name);
}

static void ledEffectLabel(int idx, char* out, size_t n) {
    const char* name = g_language == UI_EN ? LED_EFFECT_EN[idx] : LED_EFFECT_FR[idx];
    snprintf(out, n, "%s%s", idx == (int)g_set.ledEffect ? "> " : "  ", name);
}

static void screenLedBrightness() {
    for(;;) {
        char value[28];
        snprintf(value, sizeof(value), "%s: %u%%", uiText("Luminosite LED"), g_set.ledBrightness);
        clearScreen("Luminosite LED");
        tft.setTextDatum(TL_DATUM);
        tft.setTextColor(COL_FG, COL_BG);
        tft.drawString(value, 8, 42, 2);
        tft.drawRect(8, 78, 304, 18, COL_DIM);
        const uint16_t fillWidth = (uint16_t)(300U * g_set.ledBrightness / 100U);
        if(fillWidth > 0U) tft.fillRect(10, 80, fillWidth, 14, COL_SEL);
        drawFooter("Tourner: luminosite  Appui long: retour");
        Ev e = waitEvent();
        if(e == EV_LONG) { settingsSave(); ledsUpdate(true); return; }
        if(e == EV_CW && g_set.ledBrightness < 100U) {
            g_set.ledBrightness = (uint8_t)min(100, (int)g_set.ledBrightness + 5);
            ledsUpdate(true);
        } else if(e == EV_CCW && g_set.ledBrightness > 0U) {
            g_set.ledBrightness = (g_set.ledBrightness < 5U) ? 0U : (uint8_t)(g_set.ledBrightness - 5U);
            ledsUpdate(true);
        }
    }
}

/* Reglage generique d'une valeur 8 bits avec barre, pas configurable, apercu LED en direct. */
static void screenAdjust(const char* title, const char* label, uint8_t* value, uint8_t vmin,
                         uint8_t vmax, uint8_t step, const char* footer, uint16_t barColor) {
    for(;;) {
        char text[40];
        snprintf(text, sizeof(text), "%s: %u", uiText(label), (unsigned)*value);
        clearScreen(title);
        tft.setTextDatum(TL_DATUM);
        tft.setTextColor(COL_FG, COL_BG);
        tft.drawString(text, 8, 42, 2);
        tft.drawRect(8, 78, 304, 18, COL_DIM);
        const uint16_t fillWidth = (uint16_t)(300U * (uint32_t)(*value - vmin) / (uint32_t)(vmax - vmin));
        if(fillWidth > 0U) tft.fillRect(10, 80, fillWidth, 14, barColor);
        drawFooter(footer);
        Ev e = waitEvent();
        if(e == EV_LONG) { settingsSave(); ledsUpdate(true); return; }
        if(e == EV_CW) {
            *value = ((uint16_t)*value + step > vmax) ? vmax : (uint8_t)(*value + step);
            ledsUpdate(true);
        } else if(e == EV_CCW) {
            *value = (*value < (uint16_t)vmin + step) ? vmin : (uint8_t)(*value - step);
            ledsUpdate(true);
        }
    }
}

/* Sous-menu de la couleur Personnalisee : R, V, B par pas de 5. */
static void ledCustomLabel(int idx, char* out, size_t n) {
    switch(idx) {
    case 0: snprintf(out, n, "%s: %u", uiText("Reglage du Rouge"), g_set.ledR); break;
    case 1: snprintf(out, n, "%s: %u", uiText("Reglage du Vert"), g_set.ledG); break;
    default: snprintf(out, n, "%s: %u", uiText("Reglage du Bleu"), g_set.ledB); break;
    }
}

static void screenLedCustom() {
    int sel = 0;
    for(;;) {
        sel = runList("Couleur personnalisee", ledCustomLabel, 3, sel, "Clic: regler   Appui long: retour");
        if(sel < 0) return;
        const char* foot = "Tourner: valeur (pas de 5)  Appui long: retour";
        if(sel == 0) screenAdjust("Reglage du Rouge", "Reglage du Rouge", &g_set.ledR, 0, 255, 5, foot, TFT_RED);
        else if(sel == 1) screenAdjust("Reglage du Vert", "Reglage du Vert", &g_set.ledG, 0, 255, 5, foot, TFT_GREEN);
        else screenAdjust("Reglage du Bleu", "Reglage du Bleu", &g_set.ledB, 0, 255, 5, foot, TFT_BLUE);
    }
}

/* Options Effet : Profil + Vitesse. */
static void ledEffectMenuLabel(int idx, char* out, size_t n) {
    if(idx == 0)
        snprintf(out, n, "%s: %s", uiText("Profil"), g_language == UI_EN ? LED_EFFECT_EN[g_set.ledEffect] : LED_EFFECT_FR[g_set.ledEffect]);
    else
        snprintf(out, n, "%s: %u/10", uiText("Vitesse"), g_set.ledSpeed);
}

static void screenLedEffectOptions() {
    int sel = 0;
    for(;;) {
        sel = runList("Options effet", ledEffectMenuLabel, 2, sel, "Clic: ouvrir   Appui long: retour");
        if(sel < 0) return;
        if(sel == 0) {
            int choice = runList("Profil d'effet", ledEffectLabel, LED_EFFECT_COUNT, g_set.ledEffect,
                                 "Tourner: choisir  Clic: valider  Appui long: retour");
            if(choice >= 0) { g_set.ledEffect = (uint8_t)choice; ledsUpdate(true); settingsSave(); }
        } else {
            screenAdjust("Vitesse", "Vitesse", &g_set.ledSpeed, 1, 10, 1,
                         "Tourner: vitesse  Appui long: retour", COL_SEL);
        }
    }
}

/* Menu principal : Couleur / Luminosite / Options Effet / Retour. */
#define LED_MENU_COUNT 4
static void ledOptionLabel(int idx, char* out, size_t n) {
    switch(idx) {
    case 0: snprintf(out, n, "%s: %s", uiText("Couleur"), g_language == UI_EN ? LED_COLOR_EN[g_set.ledColor] : LED_COLOR_FR[g_set.ledColor]); break;
    case 1: snprintf(out, n, "%s: %u%%", uiText("Luminosite LED"), g_set.ledBrightness); break;
    case 2: snprintf(out, n, "%s", uiText("Options effet")); break;
    default: snprintf(out, n, "%s", uiText("Retour")); break;
    }
}

static void screenLedOptions() {
    int sel = 0;
    for(;;) {
        sel = runList("Options LED", ledOptionLabel, LED_MENU_COUNT, sel,
                      "Clic: ouvrir / changer   Appui long: retour");
        if(sel < 0 || sel == LED_MENU_COUNT - 1) return;
        if(sel == 0) {
            int choice = runList("Couleur LED", ledColorLabel, LED_COLOR_COUNT, g_set.ledColor,
                                 "Tourner: choisir  Clic: valider  Appui long: retour");
            if(choice >= 0) {
                g_set.ledColor = (uint8_t)choice;
                ledsUpdate(true);
                settingsSave();
                if(choice == LED_COLOR_CUSTOM) screenLedCustom();
            }
        } else if(sel == 1) {
            screenLedBrightness();
        } else if(sel == 2) {
            screenLedEffectOptions();
        }
    }
}

/* --- Settings and submenus --- */

static void screenBrightness() {
    /* La molette ajuste le niveau par pas de 5 %. */
    for(;;) {
        char value[24];
        snprintf(value, sizeof(value), "%s: %u%%", uiText("Luminosite ecran"), g_set.brightness);

        clearScreen("Luminosite ecran");
        tft.setTextDatum(TL_DATUM);
        tft.setTextColor(COL_FG, COL_BG);
        tft.drawString(value, 8, 42, 2);

        tft.drawRect(8, 78, 304, 18, COL_DIM);
        const uint16_t fillWidth = (uint16_t)(300U * g_set.brightness / 100U);
        if(fillWidth > 0U) tft.fillRect(10, 80, fillWidth, 14, COL_SEL);

        drawFooter("Tourner: luminosite  Appui long: retour");

        Ev e = waitEvent();
        if(e == EV_LONG) {
            settingsSave();
            return;
        }
        if(e == EV_CW && g_set.brightness < 100U) {
            g_set.brightness = (uint8_t)min(100, (int)g_set.brightness + 5);
            applyScreenBrightness();
        } else if(e == EV_CCW && g_set.brightness > 0U) {
            g_set.brightness = (g_set.brightness < 5U) ? 0U : (uint8_t)(g_set.brightness - 5U);
            applyScreenBrightness();
        }
    }
}

static void languageLabel(int idx, char* out, size_t n) {
    snprintf(out, n, "%s%s", idx == (int)g_language ? "> " : "  ", idx == 0 ? "English" : "Francais");
}

static void screenLanguage() {
    int choice = runList("Langue", languageLabel, 2, (int)g_language,
                         "Tourner: choisir  Clic: valider  Appui long: retour");
    if(choice >= 0) {
        g_language = (UiLanguage)choice;
        settingsSave();
    }
}

static void irLedTest() {
    clearScreen("Test LED IR");
    tft.setTextDatum(TL_DATUM);
    tft.setTextColor(COL_FG, COL_BG);
    tft.drawString(uiText("Filmez la LED IR avec un"), 8, 36, 2);
    tft.drawString(uiText("telephone: elle doit apparaitre"), 8, 58, 2);
    tft.drawString(uiText("allumee (lueur blanche/violette)."), 8, 80, 2);
    drawFooter("Appuyez sur le bouton pour arreter");
    waitButtonRelease();
    g_cancel = false;

    if(!ir_init()) {
        showMessage("Test LED IR", COL_ERR, "Init IR (RMT) echouee.");
        return;
    }
    uint8_t pattern[24];
    memset(pattern, 0x1B, sizeof(pattern)); /* 0x1B = symboles 3,2,1,0 */
    uint32_t t0 = millis();
    while(!g_cancel && (millis() - t0) < 6000U) {
        if(!ir_transmit(pattern, sizeof(pattern), 20, 1, stopCb)) break;
    }
    ir_deinit();
    waitButtonRelease();
    showMessage("Test LED IR", COL_OK, "Test termine.", "Si la LED reste eteinte sur",
                "la camera, voir le README.");
}

#define TX_SET_COUNT 4
static void txSettingLabel(int idx, char* out, size_t n) {
    static const char* cmpEn[] = {"auto", "raw", "RLE"};
    static const char* cmpFr[] = {"auto", "brut", "RLE"};
    switch(idx) {
    case 0: snprintf(out, n, "%s: x%u", uiText("Repetition donnees"), g_set.dataRepeats); break;
    case 1: snprintf(out, n, "%s: %s", uiText("Compression"), g_language == UI_EN ? cmpEn[g_set.compression] : cmpFr[g_set.compression]); break;
    case 2: snprintf(out, n, "%s", uiText("Test LED IR (camera telephone)")); break;
    default: snprintf(out, n, "%s", uiText("Retour")); break;
    }
}

static void screenTransmissionSettings() {
    int sel = 0;
    for(;;) {
        sel = runList("Reglages transmission", txSettingLabel, TX_SET_COUNT, sel,
                      "Clic: changer / lancer   Appui long: retour");
        if(sel < 0 || sel == TX_SET_COUNT - 1) return;
        switch(sel) {
        case 0: g_set.dataRepeats = (g_set.dataRepeats >= 10) ? 1 : g_set.dataRepeats + 1; break;
        case 1: g_set.compression = (g_set.compression + 1) % 3; break;
        case 2: irLedTest(); break;
        }
        settingsSave();
    }
}

#define ADV_COUNT 4
static void advancedLabel(int idx, char* out, size_t n) {
    switch(idx) {
    case 0: snprintf(out, n, "%s: %s", uiText("Sens encodeur"), uiText(g_set.encInvert ? "inverse" : "normal")); break;
    case 1: snprintf(out, n, "%s: %u", uiText("Orientation ecran"), g_set.rotation); break;
    case 2: snprintf(out,n,"Keyboard: %s",g_set.keyboardLayout ? "QWERTY" : "AZERTY"); break;
    default: snprintf(out, n, "%s", uiText("Retour")); break;
    }
}

static void screenAdvanced() {
    int sel = 0;
    for(;;) {
        sel = runList("Avance", advancedLabel, ADV_COUNT, sel,
                      "Clic: changer   Appui long: retour");
        if(sel < 0 || sel == ADV_COUNT - 1) return;
        if(sel == 0) g_set.encInvert = g_set.encInvert ? 0 : 1;
        else if(sel == 1) {
            g_set.rotation = (g_set.rotation == 3) ? 1 : 3;
            tft.setRotation(g_set.rotation);
        } else if(sel == 2) { g_set.keyboardLayout = g_set.keyboardLayout ? 0 : 1; }
        settingsSave();
    }
}

#define SETTINGS_COUNT 6
static void settingsLabel(int idx, char* out, size_t n) {
    switch(idx) {
    case 0: snprintf(out, n, "%s: %s", uiText("Langue"), g_language == UI_EN ? "English" : "Francais"); break;
    case 1: snprintf(out, n, "%s: %u%%", uiText("Luminosite ecran"), g_set.brightness); break;
    case 2: snprintf(out, n, "%s", uiText("Options LED")); break;
    case 3: snprintf(out, n, "%s", uiText("Reglages transmission")); break;
    case 4: snprintf(out, n, "%s", uiText("Avance")); break;
    default: snprintf(out, n, "%s", uiText("Retour")); break;
    }
}

static void screenSettings() {
    int sel = 0;
    for(;;) {
        sel = runList("Reglages", settingsLabel, SETTINGS_COUNT, sel,
                      "Clic: ouvrir / changer   Appui long: retour");
        if(sel < 0 || sel == SETTINGS_COUNT - 1) return;
        if(sel == 0) screenLanguage();
        else if(sel == 1) screenBrightness();
        else if(sel == 2) screenLedOptions();
        else if(sel == 3) screenTransmissionSettings();
        else if(sel == 4) screenAdvanced();
    }
}

static void screenAbout() {
    showMessage("A propos", COL_FG, "TagTinker T-Embed (GPL-3.0)",
                "Base: i12bp8/TagTinker",
                "Protocole: recherches de furrtek",
                "Usage: vos propres etiquettes");
}

static void screenWarning() {
    showMessage("Avertissement", COL_WARN, "Recherche / etiquettes que vous",
                "possedez uniquement. Ne modifiez", "pas les etiquettes d'un magasin.",
                "Piles retirees = tag inutilisable.");
}

/* --- Menu principal --- */

#define MAIN_COUNT 5

static void mainLabel(int idx, char* out, size_t n) {
    switch(idx) {
    case 0: snprintf(out, n, "%s", uiText("Gestion des etiquettes")); break;
    case 1: snprintf(out, n, "%s", uiText("Envoyer une image BMP")); break;
    case 2: snprintf(out, n, "%s", uiText("Creer un contenu")); break;
    case 3: snprintf(out, n, "%s", uiText("Reglages")); break;
    default: snprintf(out, n, "%s", uiText("A propos")); break;
    }
}

/* ------------------------------------------------------------------------ */
/* setup / loop                                                             */
/* ------------------------------------------------------------------------ */

void setup() {
    /* Alimentation des peripheriques + bus SPI partage: CS au repos */
    pinMode(BOARD_PWR_EN, OUTPUT);
    digitalWrite(BOARD_PWR_EN, HIGH);
    pinMode(BOARD_SD_CS, OUTPUT);
    digitalWrite(BOARD_SD_CS, HIGH);
    pinMode(BOARD_LORA_CS, OUTPUT);
    digitalWrite(BOARD_LORA_CS, HIGH);
    pinMode(DISPLAY_CS, OUTPUT);
    digitalWrite(DISPLAY_CS, HIGH);
    pinMode(DISPLAY_BL, OUTPUT);
    digitalWrite(DISPLAY_BL, HIGH);

    /* La broche IR reste au repos tant qu'on n'emet pas */
    pinMode(BOARD_IR_TX, OUTPUT);
    digitalWrite(BOARD_IR_TX, LOW);

    pinMode(ENCODER_KEY, INPUT_PULLUP);
    pinMode(BOARD_USER_KEY, INPUT_PULLUP);
    delay(50);
    g_backIdle = digitalRead(BOARD_USER_KEY);

    settingsLoad();
    ledsInit();

    tft.init();
    tft.setRotation(g_set.rotation);
    tft.fillScreen(COL_BG);

    /* Attacher le PWM apres tft.init(), qui configure aussi TFT_BL. */
    ledcSetup(BL_PWM_CHANNEL, BL_PWM_FREQUENCY, BL_PWM_RESOLUTION);
    ledcAttachPin(DISPLAY_BL, BL_PWM_CHANNEL);
    applyScreenBrightness();

    updateTagFromBarcode();
    /* Aucun profil enregistre : aucune etiquette active. */
    if(g_profileCount == 0) g_hasTag = false;

    screenWarning();
}

void loop() {
    static int sel = 0;
    sel = runList(TAGTINKER_MAIN_TITLE, mainLabel, MAIN_COUNT, sel,
                  "Tourner: choisir  Clic: valider  Appui long: retour");
    switch(sel) {
    case 0: screenLabelManagement(); break;
    case 1: screenSend(); break;
    case 2: showMessage("Creer un contenu", COL_WARN, "Fonction pas encore disponible."); break;
    case 3: screenSettings(); break;
    case 4: screenAbout(); break;
    default: break; /* appui long au menu principal: rien */
    }
    if(sel < 0) sel = 0;
}
