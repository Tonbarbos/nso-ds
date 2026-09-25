#pragma once
#include <stdint.h>
/* O Do You Love Me? (tools/mkgrand.py). Tempos em quadros de 60 Hz. */
#define N_GR_POST 9
#define N_GR_REP 104
#define N_GR_LV 9
#define N_GR_RUIDO 4
#define N_GR_FOTO 5
#define GR_FW 184
#define GR_FH 100
typedef struct { uint16_t ini, fim; int8_t foto; const char *txt; } gr_post_t;
typedef struct { uint8_t post; uint16_t ini, fim; uint8_t icone; const char *txt; } gr_rep_t;
extern const gr_post_t gr_post[N_GR_POST];
extern const gr_rep_t gr_rep[N_GR_REP];
extern const uint16_t gr_lv[N_GR_LV];
extern const uint16_t gr_ruido[N_GR_RUIDO][2];
