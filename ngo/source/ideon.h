#pragma once
#include <stdint.h>
/* Internet Runaway Angel: Be Invoked (tools/mkideon.py) */
#define N_ID_JINE 3   /* Event_150mil, 300mil, 500mil */
#define N_ID_POST 4
#define N_ID_REP 12
#define N_ID_PAG 7
#define ID_PAG_TAIKI 6   /* a sala de espera, com o Stream */
typedef struct {
    const char *janela, *titulo, *sub;
    int8_t img, img2;            /* imagens em ideon.dat, -1 = nada */
    uint8_t n;                   /* linhas da tela de baixo */
    const char *const *nome, *const *txt;
    const char *botao;
} id_pag_t;
extern const char *const ideon_jine[N_ID_JINE];
extern const char *const id_post[N_ID_POST];
extern const char *const id_rep[N_ID_REP];
extern const id_pag_t id_pag[N_ID_PAG];
extern const char *const id_nome;
/* ideon.dat */
#define ID_SPR_TERRA 0    /* 0..4 a Terra clareando; 2 sprites cada (64x128) */
#define ID_SPR_LUA   10   /* 2 sprites */
#define ID_SPR_BRILHO 12  /* ide_earth_shine, 2 sprites */
#define ID_SPR_ESTRELA 14 /* 0..6 as estrelas piscando, 1 sprite cada */
#define ID_N_ESTRELA 7
#define ID_N_IMG 7
#define ID_N_SPR 21
