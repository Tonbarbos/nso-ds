#pragma once
#include <stdint.h>
/* Os textos do final INTERNET OVERDOSE. Gerado por tools/mkkowai.py.
   Uma `io_opc_t` e a resposta do jogador, e `depois` diz atras de qual
   fala ela aparece. */
typedef struct { uint8_t depois; const char *txt; } io_opc_t;

#define N_IO_D1 11
extern const char *const io_d1[N_IO_D1];
#define N_IO_D1_OP 1
extern const io_opc_t io_d1_op[N_IO_D1_OP];

#define N_IO_D4 21
extern const char *const io_d4[N_IO_D4];
#define N_IO_D4_OP 7
extern const io_opc_t io_d4_op[N_IO_D4_OP];

#define N_IO_D5 26
extern const char *const io_d5[N_IO_D5];
#define N_IO_D5_OP 5
extern const io_opc_t io_d5_op[N_IO_D5_OP];

#define N_IO_WC 7
extern const char *const io_wc[N_IO_WC];

/* A busca dela pelo proprio nome nos dias de horror. */
#define N_IO_EGO 32
extern const char *const io_ego[N_IO_EGO];

#define N_IO_FD26A 10
extern const char *const io_fd26a[N_IO_FD26A];
#define N_IO_FD26B 10
extern const char *const io_fd26b[N_IO_FD26B];
#define N_IO_FD27A 5
extern const char *const io_fd27a[N_IO_FD27A];
#define N_IO_FD27B 5
extern const char *const io_fd27b[N_IO_FD27B];
#define N_IO_FD27C 5
extern const char *const io_fd27c[N_IO_FD27C];

/* As 22 janelas-olho do dia 27: elas abrem com um olho desenhado e
   pouco depois o olho da lugar a estes textos. */
#define N_IO_JAN 22
extern const char *const io_jan[N_IO_JAN];

/* A transmissao final do dia 29: o titulo e as dez legendas. */
extern const char *const io_dk_tit;
#define N_IO_CHOU 10
extern const char *const io_chou[N_IO_CHOU];

/* Os titulos das threads do /st/: d26a, d26b, d27a, d27b, d27c. */
extern const char *const io_st_tit[5];

/* Os dois poemas em tela cheia do dia 28. */
extern const char *const io_poema[2];
