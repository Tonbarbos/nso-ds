#pragma once
#include <stdint.h>
#define N_TWEET   348
#define N_TWPAIR  224
/* Ending_Healthy: os tres posts de despedida */
#define TWP_KENJO1 170
#define TWP_KENJO2 171
#define TWP_KENJO3 172
/* Ending_Bad: a dupla de despedida */
#define TWP_NTR_K 173
#define TWP_AV_K 174
/* Utopian Parody: quatro da conta aberta e tres da privada. */
#define TWP_NORM_K1 175
#define TWP_NORM_K2 176
#define TWP_NORM_K3 177
#define TWP_NORM_K4 178
#define TWP_NORM_A1 179
#define TWP_NORM_A2 180
#define TWP_NORM_A3 181
/* Painful Future: os seis da conta aberta, antes da live. */
#define TWP_YAMI0 182
#define N_TWP_YAMI 6   /* sao seguidos a partir do TWP_YAMI0 */
/* ChipGet_Imbouron_6: o post da iluminacao */
#define TWP_GEDATSU 126
/* Ending_Yarisute: os dezenove posts da linha do tempo, em ordem.
   Os doze primeiros sao da conta privada; do YARI_PUB em diante, da
   aberta. O indice e de POST, nao de dupla. */
#define N_YARI_POST 19
#define YARI_PUB 12
extern const uint16_t yari_post[N_YARI_POST];
/* INTERNET OVERDOSE, dia 28: os cinco posts do fim da conversa, todos
   da conta aberta. */
#define TWP_KOWAI0 146
#define N_KOWAI_POST 5
extern const uint16_t kowai_post[N_KOWAI_POST];
/* Event_PV_toukou: o post do videoclipe. A foto dele dispara o clipe. */
/* INTERNET OVERDOSE, dias 25 e 26: os posts do dia (indices de POST) e
   as respostas de hater, pares (post, comentario em tw_coms) na ordem da
   tela - a primeira do par no topo. */
#define N_K25_POST 6
#define N_K26_POST 3
#define N_TLREP 12
extern const uint16_t k25_post[N_K25_POST];
extern const uint16_t k26_post[N_K26_POST];
extern const uint16_t tl_rep[N_TLREP][2];
#define TWP_MV 160
#define TWP_ZIKKA 161
#define TWP_NDVIVO 162
#define TWP_HAPPY 163
#define TWP_LIVE 164
/* Ending_Jine: um post por recado ignorado */
#define TWP_MIDOKU 101
/* Ending_Stressful: os tres posts de despedida */
#define TWP_BOMBER 98
#define TWP_ODEKAKE  3
#define TWP_ODEKAKE_N 5
#define TWP_SEX      8
#define TWP_SEX_N    6
#define TWP_GAME     14
#define TWP_GAME_N   9
#define TWP_MED      23
#define TWP_MED_N    6
#define TWP_OD1      29
#define TWP_OD1_N    6
#define TWP_OD2      35
#define TWP_OD2_N    5
#define TWP_HAPPA    40
#define TWP_HAPPA_N  6
#define TWP_PSY      46
#define TWP_PSY_N    6
#define TWP_NET0     52
#define TWP_NET0_N   19
#define TWP_NET1     71
#define TWP_NET1_N   4
#define TWP_NET2     75
#define TWP_NET2_N   5
#define TWP_NET3     80
#define TWP_NET3_N   6
#define TWP_NET4     86
#define TWP_NET4_N   6
#define TWP_KIME     92
#define TWP_KIME_N   6
#define TWP_BAD_K 168
#define TWP_BAD_A 169
#define N_TWIMG   38
#define N_TWCOM   17
#define TW_COM_AV 16
#define TW_IMG_W  184
#define TW_IMG_H  100
#define TW_AV     12
#define TW_IC     10
#define TW_LOAD   18
#define TW_STRIP  268
#define TW_STRIPH 18
#define TW_PIC0   80   /* onde comeca o bloco de cores da foto */
#define TW_PICN   147
/* deslocamentos dentro da tira tweet_sp */
#define TWO_AV(i)    (0 + (i) * TW_AV)
#define TWO_IC(i)    (24 + (i) * TW_IC)
#define TWO_LOAD(i)  (44 + (i) * TW_LOAD)
#define TWO_COM(i)   (188 + (i) * TW_COM_AV)
typedef struct {
    uint8_t  who;    /* 0 = KAngel (conta aberta), 1 = Ame (privada) */
    int8_t   img;    /* indice em tweet_img, -1 quando nao tem foto */
    int8_t   com;    /* indice em tw_coms, -1 quando ninguem respondeu */
    uint16_t rt;
    uint16_t fav;
    const char *body;
} tweet_t;
#define TW_SO_URA 65535   /* dupla sem post na conta aberta */
typedef struct { uint16_t k, a; } twpair_t;  /* KAngel em cima, Ame embaixo */
typedef struct { uint8_t icon; const char *body; } twcom_t;
extern const uint8_t tweet_bg[256 * 192];
extern const uint8_t tweet_sp[TW_STRIP * TW_STRIPH];
extern const uint16_t tweet_pal[256];
/* As fotos moram em nitrofs/twimg.dat; o blobs.c guarda as duas
   que estao na tela. O ponteiro vale ate a proxima chamada. */
const uint8_t *tw_img(int i);
const uint16_t *tw_img_pal(int i);
extern const tweet_t tweets[N_TWEET];
extern const twpair_t tw_pairs[N_TWPAIR];
extern const twcom_t tw_coms[N_TWCOM];
