#include "sdcard.h"

#include <Arduino.h>
#include <SD.h>
#include <SPI.h>
#include <stdlib.h>
#include <string.h>

#include "board_pins.h"
#include "file_names.h"

namespace {
bool g_sdOk = false;
}

bool sdReady() {
    return g_sdOk;
}

bool sdInit() {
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

void sdEnsureDir(const char* path) {
    if(g_sdOk && !SD.exists(path)) SD.mkdir(path);
}

bool fileListScan(FileList& list, const char* dirPath, NameFilter accept) {
    fileListFree(list);
    list.names = (char(*)[kBmpNameLen])calloc(kMaxBmpFiles, kBmpNameLen);
    if(!list.names) return false;

    File dir = SD.open(dirPath);
    if(!dir || !dir.isDirectory()) return true; /* dossier absent : liste vide */
    File e = dir.openNextFile();
    while(e && list.count < kMaxBmpFiles) {
        if(!e.isDirectory()) {
            const char* full = e.name();
            const char* slash = strrchr(full, '/');
            const char* base = slash ? slash + 1 : full;
            if(base[0] != '.' && accept(base) && strlen(base) < kBmpNameLen) {
                strncpy(list.names[list.count], base, kBmpNameLen - 1);
                list.count++;
            }
        }
        e.close();
        e = dir.openNextFile();
    }
    dir.close();
    sortFileNames(&list.names[0][0], kBmpNameLen, list.count);
    return true;
}

void fileListFree(FileList& list) {
    free(list.names);
    list.names = nullptr;
    list.count = 0;
}
