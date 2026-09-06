#pragma once
#include <stdint.h>
#define N_NETA_TOPIC 12
#define N_NETA_LV 5
#define N_NETA_FALA 217
/* a conversa do assunto t, nivel lv (1..5), esta em
   neta_talk[neta_first[t * N_NETA_LV + lv - 1]] e seguintes */
extern const char *const neta_talk[N_NETA_FALA];
extern const uint16_t neta_first[N_NETA_TOPIC * N_NETA_LV];
extern const uint8_t neta_len[N_NETA_TOPIC * N_NETA_LV];
