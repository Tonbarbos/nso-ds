#pragma once
#include <stdint.h>
#define N_PLACE   17
#define MAP_Y     0
#define MAP_H     192
#define TRIP_STRIP 1070
#define TRIP_STRIPH 87
#define SP_PIN_X 0
#define SP_PIN_W 9
#define SP_PIN_H 13
#define SP_TRAIN0_X 9
#define SP_TRAIN0_W 165
#define SP_TRAIN0_H 34
#define SP_TRAIN1_X 174
#define SP_TRAIN1_W 165
#define SP_TRAIN1_H 34
#define SP_GROUND_X 339
#define SP_GROUND_W 135
#define SP_GROUND_H 16
#define SP_TOWN_X 474
#define SP_TOWN_W 98
#define SP_TOWN_H 24
#define SP_MOUNT_X 572
#define SP_MOUNT_W 41
#define SP_MOUNT_H 13
#define SP_POLE_X 613
#define SP_POLE_W 15
#define SP_POLE_H 87
#define SP_FENCE_X 628
#define SP_FENCE_W 97
#define SP_FENCE_H 20
#define SP_ICO0_X 725
#define SP_ICO0_W 24
#define SP_ICO0_H 20
#define SP_ICO1_X 749
#define SP_ICO1_W 24
#define SP_ICO1_H 20
#define SP_ICO2_X 773
#define SP_ICO2_W 24
#define SP_ICO2_H 20
#define SP_ICO3_X 797
#define SP_ICO3_W 24
#define SP_ICO3_H 20
#define SP_WATCH0_X 821
#define SP_WATCH0_W 14
#define SP_WATCH0_H 14
#define SP_WATCH1_X 835
#define SP_WATCH1_W 14
#define SP_WATCH1_H 14
#define SP_WATCH2_X 849
#define SP_WATCH2_W 14
#define SP_WATCH2_H 14
#define SP_WATCH 14
#define SP_ICO_W 24
#define SP_ICO_H 20
#define SP_TRAIN_STEP 165
#define SP_TRAIN_PAD  0
#define SP_GROUND_FILL 224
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
extern const uint8_t trip_map[256 * 192];
extern const uint8_t trip_sky[256 * 192];
extern const uint8_t trip_panel[256 * 192];  /* mapa apagado, do painel */
extern const uint8_t trip_sp[TRIP_STRIP * TRIP_STRIPH];
extern const uint16_t trip_pal[256];
extern const uint16_t trip_pal_dusk[256];    /* Train_twilight */
extern const uint16_t trip_pal_night[256];   /* Train_night */
extern const place_t places[N_PLACE];
