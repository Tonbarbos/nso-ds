#pragma once
#include <stdint.h>
#define FONT_W 6
#define FONT_H 8
#define FONT_FIRST 32
#define FONT_LAST 240
/* o desenho (tools/mkfont.py): FONT_ROWS linhas de 16 bits por glifo; a linha
   FONT_TOPO e a linha 0 da celula de sempre (FONT_H, a altura que conta para o
   layout) e o bit k e a coluna x + k. O avanco de cada letra e o font_adv: a letra
   do jogo tem o espacamento do jogo; a antiga (FONTE = "antiga"), 6 em tudo.
   A letra do jogo sobe 1 linha (b/h/l; maiuscula com acento, 3) e desce 2 (g/p/y). */
typedef uint8_t font_t;
#define FONT_ROWS 9
#define FONT_TOPO 1
#define FONT_COLS 8
#define FONT_GLIFO(gi) (&font6x8[((gi) - FONT_FIRST) * FONT_ROWS])
/* o avanco de um byte de texto: fora da fonte (pares de emoji 241+, controle), 6 */
#define FONT_ADV(gi) (((gi) >= FONT_FIRST && (gi) <= FONT_LAST) ? font_adv[(gi) - FONT_FIRST] : FONT_W)
#define N_LINES 8
extern const uint8_t font_adv[209];
extern const font_t font6x8[1881];
extern const char *const ame_lines[N_LINES][4];
