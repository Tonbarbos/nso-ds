#pragma once
#include <stdint.h>
#define EPI_ICO 24
#define EPI_NCOL 6
/* os indices no bitmap sao 1..EPI_NCOL; 0 e transparente */
extern const uint8_t epi_ico[EPI_ICO * EPI_ICO];
extern const uint16_t epi_rgb[EPI_NCOL];
