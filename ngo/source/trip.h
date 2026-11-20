#pragma once
#include <stdint.h>
#define N_PLACE   17
#define MAP_Y     0
#define MAP_H     192
#define TRIP_STRIP 1095
#define TRIP_STRIPH 87
#define SP_PIN_X 0
#define SP_PIN_W 6
#define SP_PIN_H 9
#define SP_TRAIN0_X 6
#define SP_TRAIN0_W 165
#define SP_TRAIN0_H 34
#define SP_TRAIN1_X 171
#define SP_TRAIN1_W 165
#define SP_TRAIN1_H 34
#define SP_GROUND_X 336
#define SP_GROUND_W 135
#define SP_GROUND_H 16
#define SP_TOWN_X 471
#define SP_TOWN_W 98
#define SP_TOWN_H 24
#define SP_MOUNT_X 569
#define SP_MOUNT_W 41
#define SP_MOUNT_H 13
#define SP_POLE_X 610
#define SP_POLE_W 15
#define SP_POLE_H 87
#define SP_FENCE_X 625
#define SP_FENCE_W 97
#define SP_FENCE_H 20
#define SP_ICO0_X 722
#define SP_ICO0_W 24
#define SP_ICO0_H 20
#define SP_ICO1_X 746
#define SP_ICO1_W 24
#define SP_ICO1_H 20
#define SP_ICO2_X 770
#define SP_ICO2_W 24
#define SP_ICO2_H 20
#define SP_ICO3_X 794
#define SP_ICO3_W 24
#define SP_ICO3_H 20
#define SP_WATCH0_X 818
#define SP_WATCH0_W 14
#define SP_WATCH0_H 14
#define SP_WATCH1_X 832
#define SP_WATCH1_W 14
#define SP_WATCH1_H 14
#define SP_WATCH2_X 846
#define SP_WATCH2_W 14
#define SP_WATCH2_H 14
#define SP_STATION_X 860
#define SP_STATION_W 18
#define SP_STATION_H 13
#define SP_WATCH 14
#define SP_ICO_W 24
#define SP_ICO_H 20
#define SP_TRAIN_STEP 165
#define SP_TRAIN_PAD  0
#define SP_GROUND_FILL 187
#define N_MARCO 15
typedef struct { uint16_t x; uint8_t w, h; } marco_t;
extern const marco_t marcos[N_MARCO];
typedef struct {
    uint8_t x, y;          /* onde fica o alfinete no mapa */
    int8_t  stress, favor, yami;
    uint8_t tempo;         /* quantos periodos do dia passam */
    int8_t  marco;         /* predinho em marcos[], -1 se nao tem */
    const char *nome;
    const char *desc;
} place_t;
extern const uint8_t trip_sp[TRIP_STRIP * TRIP_STRIPH];
extern const uint16_t trip_pal[256];
extern const uint16_t trip_pal_dusk[256];    /* Train_twilight */
extern const uint16_t trip_pal_night[256];   /* Train_night */
extern const place_t places[N_PLACE];
/* Galactic Rail: fora de places[], so aparece com a condicao do Odekake. */
extern const place_t pl_ginga;
#define GX_EST_X 221   /* o centro da estacao no mapa */
#define GX_EST_Y 51
/* nitrofs/ginga.dat: cabecalho de 20 bytes, o ceu, 4 locomotivas, 5 brilhos */
#define GX_CEU_W 256
#define GX_CEU_H 348
#define GX_TREM_W 168
#define GX_TREM_H 73
#define GX_BRILHO 32
#include "cenas.h"   /* imagens no cartao (tools/mkcenas.py) */
