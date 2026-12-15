/* Noms de fichiers : extension et tri (logique pure, testable sur PC). */
#pragma once

#include <stddef.h>

/* true si name se termine par ".<ext>" (insensible a la casse ; ext sans point, ex. "png"). */
bool fileHasExtension(const char* name, const char* ext);

/* Tri alphabetique insensible a la casse d'un tableau de noms de rangeLen octets chacun. */
void sortFileNames(char* names, size_t nameLen, int count);
