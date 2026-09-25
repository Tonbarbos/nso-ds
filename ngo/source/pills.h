#pragma once
#include <stdint.h>
#define PILL_N 5
#define PILL_MAX 6                /* camadas por remedio */
#define PILL_BW 84
#define PILL_BH 116
/* uma dose desenhada por cima do fundo, na posicao em que o jogo poe */
typedef struct { const uint8_t *px; uint8_t w, h; uint8_t x, y; } pill_layer_t;
typedef struct { int8_t time, stress, yami; } pill_fx_t;
extern const pill_layer_t pill_layer[PILL_N][PILL_MAX];  /* w = 0: nao tem */
extern const uint16_t pill_pal[256];
extern const char *const pill_name[PILL_N];
extern const char *const pill_dose_txt[PILL_N];
extern const char *const pill_eff[PILL_N];
extern const char *const pill_side[PILL_N];
extern const char *const pill_memo[PILL_N];
extern const uint8_t pill_slots[PILL_N];   /* doses na embalagem */
extern const uint8_t pill_rec[PILL_N];     /* dose recomendada */
extern const uint8_t pill_yami[PILL_N];    /* Yami que destrava */
extern const pill_fx_t pill_mod[PILL_N];   /* time = -1: so existe overdose */
extern const pill_fx_t pill_od[PILL_N][5]; /* por faixa de Yami */
#include "cenas.h"   /* imagens no cartao (tools/mkcenas.py) */
