#pragma once
#include <stdint.h>
#define N_EMOJI 14
#define EMOJI_W 12
#define EMOJI_H 10
#define EMOJI_B (EMOJI_W * EMOJI_H)
#define EMOJI_NCOL 8
#define EMOJI_1 127            /* primeiro codigo de emoji */
#define EMOJI_N 141            /* o codigo de continuacao, em branco */
/* os indices no bitmap sao 1..EMOJI_NCOL; 0 e transparente */
extern const uint8_t emoji_pix[N_EMOJI][EMOJI_B];
extern const uint16_t emoji_rgb[EMOJI_NCOL];
extern const uint8_t emoji_gr12[3][12 * 12];   /* maos, paz e brilho, em 12x12 */
