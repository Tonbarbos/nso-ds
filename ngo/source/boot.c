// Sequencia de boot: splash e slots de save.
#include <stdint.h>
#include "en_lugar.h"   /* o ingles do jogo: tools/setup/tira_ingles.py */
#include "boot.h"

/* splash_pix: no cartao, nitrofs/cena_*.dat (tools/mkcenas.py) */
/* splash_pal: no splash.c (tools/mksplash.py), a paleta e do jogo */
// Os tres slots nascem vazios: last_day 0 e "sem save", e o seletor entao so
// oferece o dia 1. Os numeros que estavam aqui vieram do save do jogo original
// do PC e nao tem nada que fazer no port.
// Tres saves de teste, um por final implementado. O main.c completa os status
// de cada um no carregamento; aqui fica so o dia em que param.
const save_slot_t save_slots[N_SLOTS] = {
  { 1, 12, "Ground Control" },   /* amor no teto, ao anoitecer */
  { 2, 29, "Needy Girl OD" },    /* yami e amor altos, na virada do dia 30 */
  { 3, 29, EN_153 },      /* nada se qualifica na escada do dia 30 */
  { 4,  8, EN_154 },      /* escuridao zerada, ao anoitecer */
  { 5,  8, EN_155 },           /* amor zerado, ao anoitecer */
  { 6,  8, EN_156 },         /* falta um turno ignorado dos cinco */
  { 7, 29, EN_157 },    /* so o amor alto, na virada do dia 30 */
  { 8, 15, "Free play" },        /* nenhum final armado: uma partida mesmo */
  { 9,  8, EN_158 },      /* estresse no teto ja estourado, a noite */
  { 10, 8, EN_159 },      /* a setima vez: o final entra sozinho */
  { 11, 29, "No Angels" },       /* so a escuridao alta, na virada do dia 30 */
  { 12, 15, EN_160 },    /* basta transmitir o Sexy Stream 5 */
  { 13, 29, EN_161 },  /* 500 mil seguidores e amor 80, no dia 30 */
  { 14, 20, EN_162 },  /* basta transmitir a Breakdown Stream 5 */
  { 15, 13, "My Religion" },     /* tome Magic Paper e transmita */
  { 16, 29, "Nerdy Girl" },      /* 500 mil seguidores e amor abaixo de 80 */
  { 17, 10, "So Close" },        /* dia 10 com menos de dez mil: anoiteca */
  { 18, 22, EN_163 },    /* escuridao no teto: anoiteca e responda Okay */
  { 19, 18, EN_164 },    /* cinco Magic Paper ja tomados: anoiteca */
  { 20, 28, "Music Video" },     /* avance uma vez e toque na miniatura */
  { 21, 27, "Internet OD" },     /* o surto do dia 27 entra sozinho */
  { 22, 23, "Parents" },         /* anoiteca: a conversa; o dia 24, a visita */
  { 23, 29, "Happy End" },       /* 1 milhao e amor 85: avance para o dia 30 */
  { 24, 29, "Grand" },           /* 1 milhao, amor e yami 85, Angel 5 feita */
  { 25, 15, "Galactic" },        /* chapada e Netlore 5: START, depois Go Out */
  { 26, 18, "Corte" },           /* START: a manha do corte */
  { 27, 18, "Surto" },           /* START: a manha do surto */
  { 28, 20, "Dark Angel" },      /* START: a noite do dia 21 e a ficha 6 */
  { 29, 20, "Be Invoked" },      /* 9.999.999 seguidores: START vira o dia */
  { 30, 29, "Happy World" },     /* (Un)Happy ja visto e Disconnected: START */
  { 31, 1, "Save 0" },           /* Comment te dire adieu, direto */
};