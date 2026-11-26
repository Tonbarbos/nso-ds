#pragma once
#include <stdint.h>
#define N_LIVE 76
#define LIVE_NTR 61   /* Ending_Ntr_Haishin: a live do final Cucked */
#define LIVE_SUI 62   /* Ending_Sucide_haishin: a live de despedida */
#define LIVE_KYOUSO 63   /* Ending_kyouso_haishin: a pregacao */
#define LIVE_HAPPY 64   /* Haishin_Happyend: o (Un)Happy End World */
#define LIVE_GRAND 65   /* Ending_Grand_haishin: o Do You Love Me? */
#define LIVE_GINGA 66   /* Ending_Ginga_haishin: o Galactic Express */
#define LIVE_DARK1 69   /* Netatip_Darkness_Level1: a noite do corte */
#define LIVE_ANGEL6 67   /* Netatip_Angel_Level6: a ficha do surto */
#define LIVE_DARKANGEL 68   /* Ending_DarkAngel_haishin */
#define LIVE_DARK2 70   /* Netatip_Darkness_Level2: a noite do surto */
#define LIVE_H25 71   /* haishin_horror_day1: o dia 25 do Internet OD */
#define LIVE_H26 72   /* haishin_horror_day2: o dia 26 do Internet OD */
#define LIVE_H27 73   /* haishin_horror_day3: o dia 27 do Internet OD */
#define LIVE_H28 74   /* haishin_horror_day4: o dia 28 do Internet OD */
#define LIVE_IDEON 75   /* Ending_Ideon_haishin: o Be Invoked */
/* Os passos (a partir do inicio da live) em que o jogo dispara o espaco. */
#define IDEON_PASSO_IDE2 47     /* ChanceEffect Ide2: as estrelas */
#define IDEON_PASSO_INVOKE 113   /* ide_invoke e o SE_ideonSound */
extern const uint8_t live_oiwai[N_LIVE];  /* _Live.isOiwai: chove superchat */
/* A musica que a live poe ao comecar (StartScenario); 0 = fica a do dia. */
extern const char *const live_bgm[N_LIVE];
extern const uint8_t live_uncontrol[N_LIVE];  /* _Live.isUncontrollable */
#define N_READLINE 9
#define N_TOPIC 12
#define N_LEVEL 5
/* A live 0 e a do Day 0; da 1 em diante e assunto x nivel, nessa ordem. */
#define LIVE_OF(t, lv) (1 + (t) * N_LEVEL + (lv) - 1)
#define SC_TALK    0   /* fala da KAngel */
#define SC_COMMENT 1   /* comentario do chat */
#define SC_READ    2   /* comeca a ler os escolhidos */
#define SC_RAINBOW 3   /* barra de superchat vazia; a cor em bad */
#define SC_ANTI    4   /* Live.setAnti: o post do hater no balao de cima */
#define SC_MOB     5   /* Live.AddMob: o publico generico; bad = a hora (0 comeco, 1 meio, 2 fim) */
#define SC_SOM     6   /* Playing(SoundType): bad = 0 Tetehen, 1 gagaga, 2 chime_horror, 3 dosa */
#define N_MOB 240
#define MOB_ROW 3339     /* a primeira linha do publico no live_script */
#define N_LIVE_EXTRA 21
typedef struct { uint16_t linha, clip; const char *text; } live_extra_t;
extern const live_extra_t live_extra[N_LIVE_EXTRA];   /* o resto das respostas em partes */
extern const uint8_t mob_rank[N_MOB], mob_hora[N_MOB], live_yomi[N_LIVE];
#define CLIP_NONE  0xFFFF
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
    uint8_t kind;
    uint16_t clip;
    uint8_t bad;
    uint16_t reply_clip;
    uint8_t loop;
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
extern const uint16_t live_read_clip[N_LIVE];
/* as nove falas desse aviso (Live.ReadingSerihu) */
extern const char *const read_line[N_READLINE];
