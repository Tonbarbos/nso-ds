#pragma once
#include <stdint.h>
/* O Save 0 (tools/mkadieu.py). Tempos em ms do jogo (ate o dia 22 o jogo roda a 6x). */
enum { AD_FIM, AD_DIA, AD_ESCALA, AD_DLY, AD_JINE, AD_PAINEL, AD_CAM, AD_CAMVOLTA, AD_VAZIO, AD_SE, AD_SEPARA, AD_POST, AD_RESP, AD_LIVE, AD_LIVEFIM, AD_TEMPO, AD_ESCURO, AD_OD, AD_STATUS, AD_ADIEU };
typedef struct { uint8_t op; int32_t arg; const char *txt; int32_t st[4]; } ad_passo_t;
#define N_AD_PASSO 513
extern const ad_passo_t ad_passo[N_AD_PASSO];
/* System_secret_Contents: a carta (Secret.Txt B). \n = quebra. */
#define AD_SEGREDO "Notes on the current P-chan: \n \n \n Profile: My favorite person in the world and also my producer. Tells me what to do so we can turn KAngel into the strongest internet angel. Also supports me emotionally and mentally. I wuv my P-chan! \n \n \n Thoughts: The current P-chan isn't bad, but I kind of can't deal with people only being nice to me, so. I made things work by myself somehow but it's still not ideal. I'll just make a better P-chan next time. One that's so dreamy that I'll never wake. I think I'll start off with the goal of making marriage material next. \n \n \n I can't wait to live a new life happily married~!"
