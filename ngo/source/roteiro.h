#pragma once
#include <stdint.h>
/* Os tipos de passo, na mesma ordem do mkroteiro.py */
#define RP_FIM      0   /* acabou: o jogador assume */
#define RP_JINE     1   /* a: indice em rot_fala */
#define RP_ESPERA   2   /* a: quadros */
#define RP_OPCAO    3   /* a: primeira opcao, b: quantas */
#define RP_TUTORIAL 4   /* a: id do balao */
#define RP_ATALHOS  5   /* a: mascara dos atalhos habilitados */
#define RP_LOGIN    6   /* espera a credencial certa */
#define RP_STATUS   7   /* a: linha de rot_status */
#define RP_LIVE     8   /* ela comeca a transmitir sozinha */
#define RP_DIA      9   /* vira o dia */
#define RP_MAIL     10  /* a janela do PostPet + o som */
#define RP_MAILTXT  11  /* a janela com o texto do e-mail */
#define RP_JINEABRE 12  /* a conversa abre sozinha embaixo */
#define RP_SEP      13  /* separador na conversa; a = qual */
#define N_ROTEIRO   76
#define ROT_DIA3    65   /* onde comeca o e-mail do aluguel */
#define N_ROT_FALA  49
#define N_ROT_STATUS 1
typedef struct { uint8_t kind; int16_t a; int16_t b; } rpasso_t;
extern const rpasso_t roteiro[N_ROTEIRO];
extern const char *const rot_fala[N_ROT_FALA];
extern const int8_t rot_status[N_ROT_STATUS][4];
