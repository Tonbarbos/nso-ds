#pragma once
#include <stdint.h>
#define N_APPS 6
#define N_STATS 4
#define ICO_SZ 18
#define COL_W 66
#define BAR_X 178
#define BAR_W 70
#define BAR_H 9
#define TM_X 68
#define SAY_X 68
#define SAY_Y 128
#define SAY_W 186
#define TASKBAR_Y 174
typedef struct { uint8_t x, y, w, h; const char *label; } app_slot_t;
typedef struct { uint8_t y; const char *label; } stat_row_t;
extern const uint8_t bottom_pix[256*192];
extern const uint8_t bottom_clean[256*192];   /* so o papel de parede */
#define FACE_SZ 14
extern const uint8_t ame_face[FACE_SZ * FACE_SZ];
extern const uint8_t txt_cor[6];   /* os codigos do icone de texto, na paleta da mesa */
#define GO_ICO_SZ 14
extern const uint8_t go_ico[3 * GO_ICO_SZ * GO_ICO_SZ];
#define WATCH_SZ 10
extern const uint8_t watch_ico[3 * WATCH_SZ * WATCH_SZ];
#define HANG_SZ 32
#define HEART_SZ 10
extern const uint8_t hang_ico[4 * HANG_SZ * HANG_SZ];  /* game, cuddle, ***, asobu */
extern const uint8_t sleep_ico[3 * HANG_SZ * HANG_SZ];  /* dusk, night, tomorrow */
extern const uint8_t net_ico[5 * HANG_SZ * HANG_SZ];    /* video, tweeter, egosa, 2ch, dinder */
extern const uint8_t heart_ico[HEART_SZ * HEART_SZ];
extern const uint16_t bottom_pal[256];
extern const app_slot_t app_slots[N_APPS];
extern const stat_row_t stat_rows[N_STATS];
