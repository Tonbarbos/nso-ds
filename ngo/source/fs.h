#pragma once
/* Montagem unica do NitroFS - ver fs.c. */
extern int fs_ok;
int fs_mount(void);
#include <stddef.h>
#include <stdio.h>
/* Leitura conferida (DS Lite real, 2026-11-08): no DS Pico uma leitura pode
   falhar ou voltar curta, e no melonDS nunca. Le n bytes de `off` (off < 0:
   da posicao atual) para dst; tenta de novo ate 3 vezes. 1 se veio tudo. */
int fs_le(FILE *f, long off, void *dst, size_t n);
/* Tamanho do arquivo aberto (volta para o inicio); -1 se falhou. */
long fs_tam(FILE *f);
/* Diagnostico: leituras que precisaram repetir / que falharam de vez. */
extern unsigned fs_repetidas, fs_falhas;
/* Diagnostico no cartao (ngo_diag.txt): amostra da memoria livre (chamar uma
   vez por quadro) e uma linha por dia gravado. */
void fs_diag_amostra(void);
void fs_diag(const char *onde, int data, int dia, int lingua, unsigned vbl);
void fs_bench(const char *txt);   /* ngo_bench.txt (a ROM de benchmark) */
/* Os ultimos arquivos abertos (para a tela da quebra): todo fopen de quem
   inclui o fs.h passa por aqui. fs_arq[0] e o mais recente. */
#define FS_NARQ 3
extern char fs_arq[FS_NARQ][24];
FILE *fs_abre(const char *nome, const char *modo);
#ifndef FS_C
#define fopen(n, m) fs_abre((n), (m))
#endif
/* O arquivo de configuracao no cartao: 1 se leu/gravou. */
typedef struct {
    unsigned endings;
    unsigned char bgm, se, net, adieu;
    unsigned zips;              /* v2: as pastas zip ja abertas (bit z-1) */
    unsigned char himitu;       /* o secret.txt ja foi escondido no quarto */
    unsigned char fotos[16];    /* v3: as fotos de cena ja vistas (bit por foto) */
    unsigned char lingua;       /* v4: o idioma - 0 ingles, 1 japones */
    unsigned short leg_tx, leg_ed;   /* v5: a cor da legenda (texto, borda; RGB15) */
    unsigned char leg_fl;            /* v5: bit0 com borda, bit1 negrito, bit7 valido */
    unsigned char pilulas;           /* os remedios ja abertos (bit por remedio; byte 6, livre antes) */
} sav_t;
int sav_le(sav_t *s);
int sav_grava(const sav_t *s);
#include <stdio.h>
/* O arquivo dos dias do Data n (0..3), aberto para ler e escrever. */
FILE *dados_abre(int n);
/* Sem cartao SD, na ROM de emulador: o chip de save do cartucho (fs.c). */
#include <stdint.h>
int dados_no_chip(void);
int fs_tem_save(void);
extern unsigned short chip_st;   /* SONDA */
uint32_t chip_dias(int n);
int chip_dia_le(int n, int dia, unsigned char *buf, int len);
int chip_dia_grava(int n, int dia, const unsigned char *buf, int len);
