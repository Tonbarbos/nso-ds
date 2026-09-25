#pragma once
#include <stdint.h>
#define N_SLOTS 24
/* `fim` e so o rotulo da lista: qual final aquele save esta armado para
   disparar. Os status vem do switch do ST_WELCOME. O Data 8 nao arma nada -
   e uma partida no meio do caminho, para jogar. */
typedef struct { uint8_t num, last_day; const char *fim; } save_slot_t;
extern const uint16_t splash_pal[256];
extern const save_slot_t save_slots[N_SLOTS];
#include "cenas.h"   /* imagens no cartao (tools/mkcenas.py) */
