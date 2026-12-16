/* SD card: initialisation and list of the BMP files of the drop folder. */
#pragma once

#include <stddef.h>

#define DROP_DIR "/tagtinker/dropped"      /* BMP images to send */
#define MOCKUP_DIR "/tagtinker/mockups"    /* 320x170 PNG mockups to preview */

constexpr int kMaxBmpFiles = 64;
constexpr size_t kBmpNameLen = 48;

bool sdInit();

/* true if the card was already initialised successfully (never tries to initialise it). */
bool sdReady();

/* Name list allocated on demand (3 KB): freed with fileListFree(), no permanent buffer. */
typedef bool (*NameFilter)(const char* name);
struct FileList {
    char (*names)[kBmpNameLen] = nullptr;
    int count = 0;
};

/* Creates the folder if it does not exist (card ready). */
void sdEnsureDir(const char* path);

/* Fills the list with the files of dir accepted by accept, sorted alphabetically.
 * Returns false if memory runs out. */
bool fileListScan(FileList& list, const char* dir, NameFilter accept);
void fileListFree(FileList& list);
