#pragma once
#include <stdint.h>
#define N_ANON 5
#define ANON_SZ 12
#define ANON_NCOL 6
/* os indices no bitmap sao 1..ANON_NCOL; 0 e transparente */
extern const uint8_t anon_pix[N_ANON][ANON_SZ * ANON_SZ];
extern const uint16_t anon_rgb[ANON_NCOL];
