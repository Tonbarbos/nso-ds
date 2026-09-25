#pragma once
#include <stdint.h>
#define MAIL_W 256
#define MAIL_H 154
#define MAIL_NCOR 200
#define MAIL_LINHAS 21
#define MAIL_COLS 38
extern const uint16_t mail_pal[MAIL_NCOR];
extern const char *const mail_txt[MAIL_LINHAS];
#include "cenas.h"   /* imagens no cartao (tools/mkcenas.py) */
