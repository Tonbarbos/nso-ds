#pragma once
#include <stdint.h>
/* A mancha: 256x384 (as duas telas), bit 1 = rosa. */
extern const uint8_t mancha_bits[256 * 384 / 8];
#define MANCHA_COR ARGB16(1, 31, 4, 29)
