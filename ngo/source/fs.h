#pragma once
/* Montagem unica do NitroFS - ver fs.c. */
extern int fs_ok;
int fs_mount(void);
/* O arquivo de configuracao no cartao: 1 se leu/gravou. */
typedef struct {
    unsigned endings;
    unsigned char bgm, se, net, adieu;
    unsigned zips;              /* v2: as pastas zip ja abertas (bit z-1) */
    unsigned char himitu;       /* o secret.txt ja foi escondido no quarto */
    unsigned char fotos[16];    /* v3: as fotos de cena ja vistas (bit por foto) */
    unsigned char lingua;       /* v4: o idioma - 0 ingles, 1 japones */
} sav_t;
int sav_le(sav_t *s);
int sav_grava(const sav_t *s);
#include <stdio.h>
/* O arquivo dos dias do Data n (0..3), aberto para ler e escrever. */
FILE *dados_abre(int n);
