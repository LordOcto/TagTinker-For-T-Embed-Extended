/* Carte SD : initialisation et liste des fichiers BMP du dossier de depot. */
#pragma once

#include <stddef.h>

#define DROP_DIR "/tagtinker/dropped"

constexpr int kMaxBmpFiles = 64;
constexpr size_t kBmpNameLen = 48;

bool sdInit();

/* true si la carte a deja ete initialisee avec succes (ne tente jamais de l'initialiser). */
bool sdReady();

/* Liste de noms allouee a la demande (3 Ko) : liberee avec fileListFree(), pas de tampon permanent. */
struct FileList {
    char (*names)[kBmpNameLen] = nullptr;
    int count = 0;
};

/* Remplit la liste avec les .bmp de DROP_DIR. Retourne false si la memoire manque. */
bool fileListScan(FileList& list);
void fileListFree(FileList& list);
