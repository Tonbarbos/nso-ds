#pragma once
#include <stdint.h>
#define CAT_SZ 26
#define CAT_NCOL 5
/* os indices no bitmap sao 1..CAT_NCOL; 0 e transparente */
extern const uint8_t cat_pix[CAT_SZ * CAT_SZ];
extern const uint16_t cat_rgb[CAT_NCOL];
