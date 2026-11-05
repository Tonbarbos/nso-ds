/* gerado por tools/mkolhos.py */
#pragma once
#include <stdint.h>
#define N_OLHO 16          /* 0..11 o olho, 12..15 os respingos */
extern const uint8_t olho_spr[N_OLHO][512];   /* 32x32, 4 bits, tiles */
extern const uint32_t olho_bits[N_OLHO][32];  /* linha y, bit x */
