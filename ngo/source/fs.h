#pragma once
/* Montagem unica do NitroFS - ver fs.c. */
extern int fs_ok;
int fs_mount(void);
/* O arquivo de configuracao no cartao: 1 se leu/gravou. */
typedef struct {
    unsigned endings;
    unsigned char bgm, se, net, adieu;
} sav_t;
int sav_le(sav_t *s);
int sav_grava(const sav_t *s);
