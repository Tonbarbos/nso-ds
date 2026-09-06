#pragma once
#include <stdint.h>
#define N_CHIP 6   /* 0..4 = nivel 1..5, 5 = ainda nao descoberta */
#define CHIP_UNK 5
#define CHIP_W 126
#define CHIP_H 27
#define CHIP_DIM 100   /* soma isso no indice para a versao apagada */
extern const uint8_t *const chip_pic[N_CHIP];
extern const uint16_t chip_pal[256];
