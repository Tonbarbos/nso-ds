#pragma once
#include <stdint.h>
#define N_LIVE 64
#define LIVE_NTR 61   /* Ending_Ntr_Haishin: a live do final Cucked */
#define LIVE_SUI 62   /* Ending_Sucide_haishin: a live de despedida */
#define LIVE_KYOUSO 63   /* Ending_kyouso_haishin: a pregacao */
extern const uint8_t live_oiwai[N_LIVE];  /* _Live.isOiwai: chove superchat */
extern const uint8_t live_uncontrol[N_LIVE];  /* _Live.isUncontrollable */
#define N_READLINE 9
#define N_TOPIC 12
#define N_LEVEL 5
/* A live 0 e a do Day 0; da 1 em diante e assunto x nivel, nessa ordem. */
#define LIVE_OF(t, lv) (1 + (t) * N_LEVEL + (lv) - 1)
#define SC_TALK    0   /* fala da KAngel */
#define SC_COMMENT 1   /* comentario do chat */
#define SC_READ    2   /* comeca a ler os escolhidos */
#define CLIP_NONE  255
/* live_jouken: que acao destrava a ficha do nivel seguinte */
#define JK_NONE      0
#define JK_GAME      1
#define JK_ICHATUKU  2
#define JK_MAKELOVE  3
#define JK_SLEEP_DAY 4
#define JK_SLEEP_TOM 5
#define JK_OD_PILL   6   /* Depaz ou Dylsem */
#define JK_OD_HIPU   7   /* Embian */
#define JK_HAPPA     8
#define JK_PSYCHE    9
#define JK_YOUTUBE   10
#define JK_POKETTER  11
#define JK_EGOSA     12
#define JK_2CH       13
#define JK_DEAI      14
#define JK_ODEKAKE   15  /* o bairro esta em live_spot */
#define JK_FOLLOWER  16  /* Internet Angel: so seguidores */
typedef struct {
    uint8_t kind, clip, bad, reply_clip, loop;
    const char *text;
    const char *reply;
} script_t;
extern const script_t live_script[];
extern const uint16_t live_first[N_LIVE], live_len[N_LIVE];
extern const char *const live_name[N_LIVE];   /* nome do CmdMaster */
extern const char *const live_desc[N_LIVE];
extern const char *const live_title[N_LIVE];  /* a chamada da ficha */
extern const char *const live_spot[N_LIVE];   /* bairro do JK_ODEKAKE */
extern const int16_t live_fol[N_LIVE];
extern const int8_t live_stress[N_LIVE], live_yami[N_LIVE], live_favor[N_LIVE];
extern const uint8_t live_ok[N_LIVE], live_haru[N_LIVE];
extern const uint8_t live_topic[N_LIVE], live_level[N_LIVE];
extern const uint8_t live_jouken[N_LIVE];
/* a reacao dela ao avisar que vai ler os escolhidos */
extern const uint8_t live_read_clip[N_LIVE];
/* as nove falas desse aviso (Live.ReadingSerihu) */
extern const char *const read_line[N_READLINE];
