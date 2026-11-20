#pragma once
#include <stdint.h>
/* tools/mkemoji_olho.py: 18x18, cada pixel e a vaga de cor na paleta (0 = nada). */
#define N_EMOJI_OLHO 4
#define EMOJI_OLHO_L 18
extern const uint8_t emoji_olho_id[N_EMOJI_OLHO];
extern const uint8_t emoji_olho[N_EMOJI_OLHO][324];
