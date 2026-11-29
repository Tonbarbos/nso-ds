#pragma once
#include <stdint.h>
#define N_ANIM 47
#define ANIM_BASE 255   /* chave sem patch: so o quadro base */

typedef struct { uint8_t x, y, w, h; const uint8_t *pix; } patch_t;
typedef struct { uint16_t frame; uint8_t patch; } akey_t;
typedef struct {
    const char *name;
    const uint16_t *pal;    /* 203..234: o quarto.c poe as pecas do quarto */
    const patch_t *patches; uint8_t n_patches;
    const akey_t *keys;     uint16_t n_keys;
    uint16_t len;           /* duracao do laco em quadros de 60 Hz */
    int8_t rara;            /* -1 na RAM; senao, o indice em animrara.dat */
} anim_t;
extern const anim_t ame_anims[N_ANIM];
/* O quadro base do humor atual, lido de nitrofs/animbase.dat. */
const uint8_t *anim_base(int i);
/* Os pixels do recorte p do humor i: da RAM, ou do humor raro que o blobs.c
   leu do cartao (nitrofs/animrara.dat) - sempre por aqui, nunca q->pix. */
const uint8_t *anim_pix(int i, int p);
