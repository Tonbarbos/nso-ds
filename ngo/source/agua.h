#pragma once
#include <stdint.h>
/* A agua do INTERNET OVERDOSE: cinco quadros, 15 por segundo.
   Segmentos de agua_runs, pelos indices de agua_ofs:
     [0, N)     o quadro k inteiro
     [N, 2N)    o que ACENDE do quadro k para o k+1
     [2N, 3N)   o que APAGA do quadro k para o k+1 */
#define AGUA_N 5
#define AGUA_PASSO 4      /* quadros de tela por quadro da agua */
typedef struct { uint8_t y, x0, x1; } agua_run_t;   /* x1 inclusivo */
extern const uint16_t agua_ofs[3 * AGUA_N + 1];
extern const agua_run_t agua_runs[];
