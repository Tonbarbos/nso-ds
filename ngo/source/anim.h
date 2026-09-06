#pragma once
#include <stdint.h>
#define N_ANIM 9
#define ANIM_BASE 255   /* chave sem patch: so o quadro base */

typedef struct { uint8_t x, y, w, h; const uint8_t *pix; } patch_t;
typedef struct { uint16_t frame; uint8_t patch; } akey_t;
typedef struct {
    const char *name;
    const uint16_t *pal;
    const patch_t *patches; uint8_t n_patches;
    const akey_t *keys;     uint16_t n_keys;
    uint16_t len;           /* duracao do laco em quadros de 60 Hz */
} anim_t;
extern const anim_t ame_anims[N_ANIM];
/* O quadro base do humor atual, lido de nitrofs/animbase.dat. */
const uint8_t *anim_base(int i);
