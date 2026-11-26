#pragma once
#include <stdint.h>
#define N_JINE_MSG 138
#define N_STAMP    8
#define MAX_REPLY  7
#define N_RENDA    3
#define N_HANG     5
typedef struct {
    const char *label;          /* o que aparece na figurinha */
    uint8_t n;                  /* quantas reacoes ela tem */
    const char *reply[MAX_REPLY];
} stamp_t;
extern const char *const jine_msg[N_JINE_MSG];
extern const stamp_t jine_stamps[N_STAMP];
extern const char *const jine_renda[N_RENDA];
extern const char *const jine_hang[N_HANG];
#define JN_BAR_H   12
#define JN_TRAY_Y  114
#define STAMP_SZ   38
#define AV_SZ      25
#define N_AME_SP   8   /* figurinhas de resposta da Ame */
#define SP_AVATAR  (N_STAMP + N_AME_SP)
#define STRIP_W    633   /* figurinhas + o avatar, lado a lado */
#define STRIP_H    38
extern const uint8_t jine_bg[256 * 192];
extern const uint8_t stamp_pix[STRIP_W * STRIP_H];
extern const uint16_t jine_pal[256];
