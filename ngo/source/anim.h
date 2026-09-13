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
/* A motosserra do Nerdy Girl Overload, de nitrofs/chainsaw.dat. Dezessete
   quadros de 53x324 com UMA paleta: 0..4 o idle, 5..16 o fever. O ponteiro vale
   ate a proxima chamada. */
#define CHAINSAW_W   56
#define CHAINSAW_H  384
#define CHAINSAW_N   17
#define CHAINSAW_FEVER 5          /* dali em diante e a animacao do OnFever */
int chainsaw_pal(uint16_t *pal);
const uint8_t *chainsaw_img(int i);
/* A figura do Welcome To My Religion, de nitrofs/kyouso.img: 256x192 ja
   deitada sobre o branco, com a paleta dela. Devolve 0 se o arquivo faltar. */
int kyouso_img(uint8_t *dst, uint16_t *pal);
