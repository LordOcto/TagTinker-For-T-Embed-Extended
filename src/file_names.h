/* File names: extension and sorting (pure logic, testable on PC). */
#pragma once

#include <stddef.h>

/* true if name ends with ".<ext>" (case-insensitive; ext without the dot, e.g. "png"). */
bool fileHasExtension(const char* name, const char* ext);

/* Case-insensitive alphabetical sort of an array of names, rangeLen bytes each. */
void sortFileNames(char* names, size_t nameLen, int count);
