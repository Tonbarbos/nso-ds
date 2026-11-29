#pragma once
/* O quarto da webcam que muda com o jogo (ngov3.App_Webcam.bgView e
   TenchanView): placa de prata/ouro, um de 3 descansos de tela, sem cadeira.
   As pecas ficam em nitrofs/quarto.dat e cada quadro tem uma mascara de onde
   a Ame/KAngel esta na frente (qtanim.dat, qtlive.dat) - ver
   tools/quarto_comum.py. As cores das pecas moram em 203..234. */
#include <stdint.h>

#define QT_ESC_NADA  0
#define QT_ESC_PRATA 1
#define QT_ESC_OURO  2

/* O estado do quarto. tela: 0 ou 1 = o descanso de sempre, 2 ou 3 = os outros.
   cad_web: sem cadeira na webcam; cad_live: sem cadeira na live. Troca as
   cores das pecas em todas as paletas da webcam; devolve 1 se algo mudou. */
int qt_define(int escudo, int tela, int cad_web, int cad_live);

/* Tipo do quadro: 1 = clipe da Ame (webcam), 2 = live da KAngel. */
/* Quadro da live: prepara a mascara; devolve o tipo (0 = fora do quarto). */
int qt_live_mascara(int frame);
/* So o tipo do quadro da live (sem ler a mascara). */
int qt_live_tipo(int frame);
/* Quadro da webcam (humor, recorte ou ANIM_BASE): 1 se ha peca a colar. */
int qt_anim_mascara(int humor, int patch);
/* Cola as pecas numa linha (y) ou num quadro inteiro, pela ultima mascara. */
void qt_linha(uint8_t *lin, int y, int tipo);
void qt_quadro(uint8_t *buf, int tipo);
/* As cores das pecas da vez na paleta (indices 203..234). */
void qt_pal(uint16_t *pal);
/* 1 se o tipo tem alguma peca a colar no estado atual. */
int qt_ativo(int tipo);
