/* Reads a BMP from the SD card into compact pixel planes (1 bit per pixel). */
#pragma once

#include <SD.h>
#include <stdint.h>

#include "bmp_format.h"

/* Reads and validates the header. f must be open for reading. */
BmpStatus bmpOpen(File& f, BmpInfo* info);

/*
 * Reads one complete plane, resizes it with nearest neighbour to w x h, and writes
 * w*h bits into bits (size planes::byteCount(w*h), already zeroed).
 * planeOffRows: offset in rows (0 = first plane, info.height = second plane).
 */
bool bmpLoadPlane(File& f, const BmpInfo& info, uint16_t w, uint16_t h, uint16_t planeOffRows,
                  uint8_t* bits);
