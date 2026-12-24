#pragma once
#include <stdint.h>
/* O que o blobs.c oferece: os bitmaps grandes que moram no cartao e nao na RAM.
 *
 * Estas declaracoes viviam no fim do anim.h, que e GERADO pelo tools/mkanim.py.
 * Na primeira vez que o gerador rodou de novo levou todas embora e derrubou a
 * compilacao em arquivos que ninguem tinha tocado. Header escrito a mao, para
 * nenhum gerador passar por cima.
 */

/* A foto do post em tamanho maior (nitrofs/twimg_g.dat, tools/mkfotos_g.py),
   para quando o texto e curto e sobra espaco. Mesma paleta da pequena
   (tw_img_pal). Devolve NULL se o arquivo faltar. */
#define TWG_W 200
#define TWG_H 112
const uint8_t *tw_img_g(int i);

/* A motosserra do Nerdy Girl Overload, de nitrofs/chainsaw.dat. Dezessete
   quadros com UMA paleta: 0..4 o idle, 5..16 o fever. O ponteiro vale ate a
   proxima chamada. */
#define CHAINSAW_W   56
#define CHAINSAW_H  384
#define CHAINSAW_N   17
#define CHAINSAW_FEVER 5          /* dali em diante e a animacao do OnFever */
int chainsaw_pal(uint16_t *pal);
const uint8_t *chainsaw_img(int i);
void chainsaw_adianta(void);      /* le mais um quadro para a RAM */
void chainsaw_solta(void);        /* devolve a RAM deles */

/* A figura do Welcome To My Religion, de nitrofs/kyouso.img: 256x192 ja
   deitada sobre o branco, com a paleta dela. Devolve 0 se o arquivo faltar. */
int kyouso_img(uint8_t *dst, uint16_t *pal);

/* O retrato funerario da transmissao final do INTERNET OVERDOSE, de
   nitrofs/iei.img: 256x192 com a paleta dele. Devolve 0 se o arquivo faltar. */
int iei_img(uint8_t *dst, uint16_t *pal);

/* Os sprites da transmissao do dia 25, de nitrofs/cho25.dat: onze quadros de
   256x132 com paleta propria cada, lidos um por vez. Devolve 0 se faltar. */
#define CHO_W 256
#define CHO_H 132
int cho25_img(int i, uint8_t *dst, uint16_t *pal);

/* O corpo e a mao da Cho-chan, de nitrofs/meta.dat. O corpo vem no tamanho que
   cabe no buffer da tela de cima; a mao e uma tela inteira. */
#define META_BW 160
#define META_BH 251
int meta_body(uint8_t *dst, uint16_t *pal);
int meta_hand(uint8_t *dst, uint16_t *pal);

/* Os videos em PSYV (psyche.dat, mv.dat): abertos do cartao e lidos quadro a
   quadro, sem nunca caber inteiros na RAM. */
int psy_vid_abre(int clip, uint16_t *pal);
int psy_vid_abre_arq(const char *arq, int clip, int seq, uint16_t *pal);
const uint8_t *psy_vid_quadro(void);
int psy_vid_pal_novo(void);
int psy_vid_fim(void);
int psy_vid_fps(void);
int psy_vid_w(void);
int psy_vid_h(void);
const char *psy_vid_arq(void);
void psy_vid_prefere(const char *arq);   /* troca de arquivo na proxima emenda */
void psy_vid_fecha(void);
