#pragma once
#include <stdint.h>
/* A grade da tela de GAME OVER: um quadradinho por final. */
#define N_FIM 24
#define N_CREDITO 11
#define N_BAD 11   /* falas do Catastrophe */
#define N_MIDOKU 4  /* Event_4timesJINE: o aviso do Flatline */
#define N_INRAN 2   /* Ending_Lust: as duas falas dela */
#define N_SUI 10     /* There Are No Angels: 6 de manha, 4 a noite */
#define N_GEDATSU 10  /* ChipGet_Imbouron_6: a conversa da iluminacao */
#define N_MVJINE 3  /* Event_MV_koukai: o lancamento do clipe */
#define N_META 13    /* Rainbow Girl: as falas, em ordem */
#define META_OP1   3 /* depois desta fala vem o primeiro botao */
#define META_OP2   7 /* e o segundo */
#define META_OP3   9 /* e os DOIS ultimos, que dao no mesmo */
#define META_MAO  11 /* daqui em diante quem esta na tela e a MAO */
#define N_JIKKA 2   /* So Close Yet So Far: so isto */
#define N_JISATU 11  /* Blazing Hell: 2 de despedida + 9 da volta */
#define JISATU_VOLTA 2 /* dali em diante e o Event_Rentan_Comeback */
#define N_YARI 10    /* Nerdy Girl Overload: 3 antes da noite, 7 depois */
#define YARI_NOITE 3 /* dali em diante e a despedida */
#define YARI_OP1   7 /* a fala que pede a primeira resposta */
#define YARI_OP2   8 /* e a segunda */
#define N_NORM 11    /* Utopian Parody: 3 de manha, 8 a noite */
#define NORM_NOITE 3 /* dali em diante e a cena da noite */
#define NORM_PERG  6 /* a fala que faz a pergunta do trauma */
#define N_NORM_OP 5  /* as cinco respostas */
#define N_CARTA 40   /* os paragrafos das cinco cartas de trauma */
#define SUI_NOITE 6  /* dali em diante e o pedido da ultima live */
#define N_NEEDY 19  /* todas as falas da cena */
#define NEEDY_SPAM 12   /* "you dont do you", repetida 19 vezes */
#define N_WORK 6     /* Ending_Work: 4 falas antes dos anos, 2 depois */
#define N_WORK_OP 12  /* 3 respostas para a JINE004 e 9 para a JINE005 */
#define FIM_GRAND           0
#define FIM_HAPPY           1
#define FIM_META            2
#define FIM_NORMAL          3
#define FIM_BAD             4
#define FIM_WORK            5
#define FIM_NEEDY           6
#define FIM_YAMI            7
#define FIM_AV              8
#define FIM_HEALTHY         9
#define FIM_LUST           10
#define FIM_NTR            11
#define FIM_SUKISUKI       12
#define FIM_STRESSFUL      13
#define FIM_SUCIDE         14
#define FIM_JINE           15
#define FIM_KOWAIINTERNET  16
#define FIM_YARISUTE       17
#define FIM_KYOUSO         18
#define FIM_JISATU         19
#define FIM_JIKKA          20
#define FIM_GINGA          21
#define FIM_DARKANGEL      22
#define FIM_IDEON          23
extern const char *const fim_work[N_WORK];
extern const char *const fim_work_op[N_WORK_OP];
extern const char *const fim_needy[N_NEEDY];
extern const char *const fim_vezes[5];
extern const char *const fim_trauma[5];
extern const char *const fim_bad[N_BAD];
extern const char *const fim_bad_sep;
extern const char *const fim_midoku[N_MIDOKU];
extern const char *const fim_inran[N_INRAN];
extern const char *const fim_sui[N_SUI];
#define N_HAPPY 7   /* (Un)Happy End World: 6 antes da noite e 1 depois */
#define HAPPY_NOITE 6
extern const char *const fim_happy[N_HAPPY];
#define N_GRAND 4   /* Do You Love Me?: as falas antes da noite */
#define N_GINGA_JINE 5   /* Event_OpenGinga: a historia do trem */
#define N_SURTO_JINE 3   /* ChipGet_Darkness_2 */
#define N_DA_JINE 9   /* ChipGet_Angel_6 */
extern const char *const da_jine[N_DA_JINE];
extern const char *const surto_jine[N_SURTO_JINE];
extern const char *const ginga_jine[N_GINGA_JINE];
extern const char *const fim_grand[N_GRAND];
extern const char *const hp_ura_seg[3];
extern const char *const hp_ura_tw[5];
extern const char *const hp_ura_novo;
extern const char *const hp_ura_seguir;
extern const char *const hp_ura_pedido;
extern const char *const hp_ura_bloq;
extern const char *const fim_gedatsu[N_GEDATSU];
extern const char *const mv_jine[N_MVJINE];
extern const char *const fim_meta[N_META];
extern const char *const fim_meta_op[4];
extern const char *const fim_meta_tit;
extern const char *const fim_jikka[N_JIKKA];
extern const char *const fim_jisatu[N_JISATU];
extern const char *const fim_yari[N_YARI];
extern const char *const fim_yari_op[2];
extern const char *const fim_norm[N_NORM];
extern const char *const fim_norm_op[N_NORM_OP];
extern const char *const fim_carta[N_CARTA];
extern const uint16_t carta_ini[6];
extern const char *const fim_nome[N_FIM];
extern const char *const fim_nome_k[N_FIM + 1];
extern const char *const fim_razao[N_FIM][2];
extern const char *const fim_frase[N_FIM];
extern const char *const fim_creditos[N_CREDITO];
