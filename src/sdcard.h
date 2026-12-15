/* Carte SD : initialisation et liste des fichiers BMP du dossier de depot. */
#pragma once

#include <stddef.h>

#define DROP_DIR "/tagtinker/dropped"      /* images BMP a envoyer */
#define MOCKUP_DIR "/tagtinker/mockups"    /* maquettes PNG 320x170 a previsualiser */

constexpr int kMaxBmpFiles = 64;
constexpr size_t kBmpNameLen = 48;

bool sdInit();

/* true si la carte a deja ete initialisee avec succes (ne tente jamais de l'initialiser). */
bool sdReady();

/* Liste de noms allouee a la demande (3 Ko) : liberee avec fileListFree(), pas de tampon permanent. */
typedef bool (*NameFilter)(const char* name);
struct FileList {
    char (*names)[kBmpNameLen] = nullptr;
    int count = 0;
};

/* Cree le dossier s'il n'existe pas (carte prete). */
void sdEnsureDir(const char* path);

/* Remplit la liste avec les fichiers de dir acceptes par accept, tries par ordre alphabetique.
 * Retourne false si la memoire manque. */
bool fileListScan(FileList& list, const char* dir, NameFilter accept);
void fileListFree(FileList& list);
