#include "png_view.h"

#include <PNGdec.h>
#include <SD.h>
#include <new>

#include "display.h"
#include "png_header.h"

namespace {

File g_file;
PNG* g_png = nullptr;
int g_xoff = 0, g_yoff = 0;
/* Largeur max + 8 : le code SIMD de l'ESP32-S3 convertit les pixels par groupes de 8. */
uint16_t g_line[kPngMaxWidth + 8];

void* cbOpen(const char* name, int32_t* size) {
    g_file = SD.open(name, FILE_READ);
    if(!g_file) return nullptr;
    *size = (int32_t)g_file.size();
    return &g_file;
}

void cbClose(void*) {
    if(g_file) g_file.close();
}

int32_t cbRead(PNGFILE*, uint8_t* buf, int32_t len) {
    if(!g_file) return 0;
    return (int32_t)g_file.read(buf, (size_t)len);
}

int32_t cbSeek(PNGFILE*, int32_t pos) {
    if(!g_file) return 0;
    g_file.seek((uint32_t)pos);
    return pos;
}

/* Une ligne decodee -> ecran. BIG_ENDIAN : ordre des octets attendu par pushImage() de TFT_eSPI. */
int cbDraw(PNGDRAW* d) {
    g_png->getLineAsRGB565(d, g_line, PNG_RGB565_BIG_ENDIAN, 0x00000000);
    tft.pushImage(g_xoff, g_yoff + d->y, d->iWidth, 1, g_line);
    return 1; /* continuer */
}

StrId headerError(PngStatus st) {
    switch(st) {
    case PngStatus::Interlaced: return STR_ERR_PNG_INTERLACED;
    case PngStatus::Depth16: return STR_ERR_PNG_DEPTH;
    case PngStatus::TooBig: return STR_ERR_PNG_TOO_BIG;
    default: return STR_ERR_PNG_INVALID;
    }
}

}  // namespace

StrId pngShowFile(const char* path) {
    /* 1. Verification de l'en-tete : messages precis avant de decoder. */
    File f = SD.open(path, FILE_READ);
    if(!f) return STR_ERR_OPEN;
    uint8_t head[kPngHeaderBytes];
    const size_t got = f.read(head, sizeof(head));
    f.close();
    PngInfo info;
    const PngStatus st = pngParseHeader(head, got, &info);
    if(st != PngStatus::Ok) return headerError(st);

    /* 2. Le decodeur pese environ 50 Ko : alloue seulement le temps de l'affichage. */
    g_png = new(std::nothrow) PNG;
    if(!g_png) return STR_ERR_MEMORY;

    StrId result = STR_ERR_PNG_DECODE;
    if(g_png->open(path, cbOpen, cbClose, cbRead, cbSeek, cbDraw) == PNG_SUCCESS) {
        pngPlacement(g_png->getWidth(), g_png->getHeight(), &g_xoff, &g_yoff);
        if(g_png->decode(nullptr, 0) == PNG_SUCCESS) result = STR_NONE;
        g_png->close();
    }
    delete g_png;
    g_png = nullptr;
    return result;
}
