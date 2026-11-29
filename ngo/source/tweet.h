#pragma once
#include <stdint.h>
#define N_TWEET   583
#define N_TWPAIR  375
/* Ending_Healthy: os tres posts de despedida */
#define TWP_KENJO1 180
#define TWP_KENJO2 181
#define TWP_KENJO3 182
/* Ending_Bad: a dupla de despedida */
#define TWP_NTR_K 183
#define TWP_AV_K 184
/* Utopian Parody: quatro da conta aberta e tres da privada. */
#define TWP_NORM_K1 185
#define TWP_NORM_K2 186
#define TWP_NORM_K3 187
#define TWP_NORM_K4 188
#define TWP_NORM_A1 189
#define TWP_NORM_A2 190
#define TWP_NORM_A3 191
/* Painful Future: os seis da conta aberta, antes da live. */
#define TWP_YAMI0 192
#define N_TWP_YAMI 6   /* sao seguidos a partir do TWP_YAMI0 */
/* ChipGet_Imbouron_6: o post da iluminacao */
#define TWP_GEDATSU 136
/* Ending_Yarisute: os dezenove posts da linha do tempo, em ordem.
   Os doze primeiros sao da conta privada; do YARI_PUB em diante, da
   aberta. O indice e de POST, nao de dupla. */
#define N_YARI_POST 19
#define YARI_PUB 12
extern const uint16_t yari_post[N_YARI_POST];
/* INTERNET OVERDOSE, dia 28: os cinco posts do fim da conversa, todos
   da conta aberta. */
#define TWP_KOWAI0 156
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
#define TWP_MV 170
#define TWP_ZIKKA 171
#define TWP_NDVIVO 172
#define TWP_HAPPY 173
#define TWP_DARK1 174   /* AfterTweet_Darkness1 */
#define TWP_DARK2 175   /* AfterTweet_Darkness2 */
#define TWP_ANGEL6 176   /* AfterTweet_Angel6 */
#define TWP_LIVE 177
#define TWP_JINSEI 237   /* Event_jinsei0..4, seguidos */
#define TWP_EV2 242   /* os posts do ev2 (TW 1..), seguidos */
#define TWP_TRAUMA 244   /* Scenario_trauma_bimyou: dois, seguidos */
#define TWP_SEA 246   /* Event_Sea_Tweet001 */
#define TWP_NAIL 247   /* Event_Manicure: skyblue, purple, rainbow, black */
#define TWP_DAY0 251   /* Day0_Poketter_001 */
#define TWP_DIALOG 252   /* Event_Dialog_Tweet_Good, _Normal, _Bad */
#define TWP_HUKKATU 370   /* Event_hukkatu_001: de volta da pausa */
/* o segundo post do fim de live (Zatudan2, Hnahaisin1, Otakutalk3): a dupla + 1, 0 = nenhum */
#define TW_LIVE2_N 60
extern const uint16_t tw_live2[TW_LIVE2_N];
/* Go Out: o grupo de cada lugar, na ordem do places[] */
#define TWP_LUGAR_INI { 255, 257, 259, 261, 264, 268, 271, 272, 277, 282, 284, 285, 290, 293, 296, 297, 299 }
#define TWP_LUGAR_N { 2, 2, 2, 3, 4, 3, 1, 5, 5, 2, 1, 5, 3, 3, 1, 2, 0 }
#define TWP_TW_EIGYOU    299
#define TWP_TW_EIGYOU_N  12
#define TWP_TW_EGOSA     311
#define TWP_TW_EGOSA_N   5
#define TWP_TW_HERARU    316
#define TWP_TW_HERARU_N  7
#define TWP_TW_POEM      323
#define TWP_TW_POEM_N    11
#define TWP_TW_URAHERARU 334
#define TWP_TW_URAHERARU_N 0
#define TWP_TW_URATATAKU 334
#define TWP_TW_URATATAKU_N 4
#define TWP_KT_JIEN      338
#define TWP_KT_JIEN_N    6
#define TWP_KT_TATAKU    344
#define TWP_KT_TATAKU_N  6
#define TWP_AME_TALK     350
#define TWP_AME_TALK_N   10
#define TWP_AME_ICHA     360
#define TWP_AME_ICHA_N   5
#define TWP_AME_KIZU     365
#define TWP_AME_KIZU_N   5
/* Ending_Jine: um post por recado ignorado */
#define TWP_MIDOKU 111
/* Ending_Stressful: os tres posts de despedida */
#define TWP_BOMBER 108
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
#define TWP_WRIST    98
#define TWP_WRIST_N  5
#define TWP_CRAZY    103
#define TWP_CRAZY_N  5
#define TWP_BAD_K 178
#define TWP_BAD_A 179
#define N_TWIMG   102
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
#define TW_LIVRE_MAX 200
extern char tw_livre[TW_LIVRE_MAX + 1];   /* o post que o jogador digitou */
#define TWP_LIVRE 374   /* Event_Instead */
extern const twpair_t tw_pairs[N_TWPAIR];
extern const uint8_t tw_hora[N_TWPAIR];   /* bit 0: so de dia; bit 1: so de noite */
extern const twcom_t tw_coms[N_TWCOM];
