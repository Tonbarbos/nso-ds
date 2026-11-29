#pragma once
#include <stdint.h>

// Animacao de transformacao (ngov3 AppType.Bank / BankAnimation_Eng).
// 185 quadros a 12 fps = 15,35 s, lidos do NitroFS comprimidos em RLE.

#define BANK_TICKS 5            /* vblanks por quadro: 5/60 s, igual ao clipe */

int  bank_open(void);           /* 1 se abriu; 0 se o NitroFS falhou */
int  bank_count(void);
void bank_variante(int b);      /* 1: BankAnimation_Eng_B (bankb.dat) */
void bank_prepare(int frame);        /* le e descomprime para a RAM */
const uint8_t *frame_ram(void);      /* buffer pronto para o vblank */
const uint16_t *bank_pal(int frame);
void bank_close(void);


/* live.dat: os clipes da KAngel na live */
int  live_open(void);
int  live_clip_nkeys(int clip);
int  live_clip_len(int clip);
void live_clip_key(int clip, int i, int *tick, int *frame);
void live_prepare(int frame);
const uint16_t *live_frame_pal(int frame);
/* O quarto mudou: a paleta guardada do quadro tem de ser lida de novo. */
void live_pal_esquece(void);
