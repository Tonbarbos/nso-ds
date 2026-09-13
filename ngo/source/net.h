#pragma once
#include <stdint.h>
#define N_DIN 6
#define DIN_W 136
#define DIN_H 110
#define N_ST_RANK 12
#define ST_POSTS 10
#define N_ST_CARISMA 21  /* a thread do Painful Future */
#define N_EGOSA 14
typedef struct { uint16_t num; const char *body; } st_post_t;
extern const uint8_t *const din_pic[N_DIN + 1];   /* o ultimo e o match */
extern const uint16_t din_pal[256];
extern const st_post_t st_post[N_ST_RANK][ST_POSTS];
extern const st_post_t st_charisma[N_ST_CARISMA];
extern const char *const st_tit_carisma;
extern const int st_rank_min[N_ST_RANK];   /* seguidores que abrem a faixa */
extern const char *const st_jien;          /* a resposta dela, de anonima */
extern const char *const egosa[N_EGOSA];
