#pragma once
#include <stdint.h>
/* Happy End World (tools/mknetshut.py). Tempos em quadros de 60 Hz. */
#define N_NS_ITEM 58
#define N_NS_EF 24
#define NS_FW 184
#define NS_FH 110
#define NS_N_FOTO 1
#define NS_FIM 7200   /* a timeline acaba: o osimai */
/* icones: 0 icon_cho, 1..5 kusoripu, 6 kusoripu preto, 7 icon_game */
typedef struct { uint16_t ini, fim; int8_t foto; uint8_t icone; const char *nome, *txt; } ns_item_t;
enum { NS_L2, NS_L2B, NS_L2C, NS_LV1, NS_LV4, NS_HUWA, NS_CRT, NS_CRT2, NS_RUIDO, NS_BOYAKE, NS_MAX };
typedef struct { uint16_t ini, fim; uint8_t tipo; } ns_ef_t;
extern const ns_item_t ns_item[N_NS_ITEM];
extern const ns_ef_t ns_ef[N_NS_EF];
