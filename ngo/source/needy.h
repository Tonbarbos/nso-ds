#pragma once
#include <stdint.h>
#define NEEDY_W 256
#define NEEDY_H 192
#define NEEDY_NCOR 240
extern const uint8_t needy_cima[NEEDY_W * NEEDY_H];
extern const uint8_t needy_baixo[NEEDY_W * NEEDY_H];
extern const uint16_t needy_pal[NEEDY_NCOR];
