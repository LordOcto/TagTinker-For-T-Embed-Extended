#include "file_names.h"

#include <string.h>

namespace {

char lower(char c) {
    return (c >= 'A' && c <= 'Z') ? (char)(c - 'A' + 'a') : c;
}

int compareNoCase(const char* a, const char* b) {
    for(;; a++, b++) {
        const char x = lower(*a), y = lower(*b);
        if(x != y) return (unsigned char)x < (unsigned char)y ? -1 : 1;
        if(x == '\0') return 0;
    }
}

}  // namespace

bool fileHasExtension(const char* name, const char* ext) {
    const size_t n = strlen(name), e = strlen(ext);
    if(n <= e + 1) return false; /* il faut au moins un caractere avant le point */
    if(name[n - e - 1] != '.') return false;
    for(size_t i = 0; i < e; i++)
        if(lower(name[n - e + i]) != lower(ext[i])) return false;
    return true;
}

void sortFileNames(char* names, size_t nameLen, int count) {
    /* Tri par insertion : au plus 64 noms, stable, sans allocation. */
    char tmp[96];
    if(nameLen > sizeof(tmp)) return;
    for(int i = 1; i < count; i++) {
        memcpy(tmp, names + (size_t)i * nameLen, nameLen);
        int j = i - 1;
        while(j >= 0 && compareNoCase(names + (size_t)j * nameLen, tmp) > 0) {
            memcpy(names + (size_t)(j + 1) * nameLen, names + (size_t)j * nameLen, nameLen);
            j--;
        }
        memcpy(names + (size_t)(j + 1) * nameLen, tmp, nameLen);
    }
}
