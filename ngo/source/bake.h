#pragma once
/* O mojibake do DayBaketter (tools/mkbake.py). */
#include <stdint.h>
#define N_BAKE 22
#define BAKE_H 16
extern const uint8_t bake_w[N_BAKE];
extern const uint64_t bake_bits[];   /* BAKE_H linhas por pedaco, bit x = coluna x */
