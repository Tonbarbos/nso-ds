#pragma once
#include <stdint.h>
#define N_CAUTION 22
#define SLOT_SZ 30
#define CAUTION_TITLE "! WARNING !"
#define TXT_OK        "OK"
#define TXT_CANCEL    "Cancel"
extern const uint16_t login_pal[256];
extern const uint8_t *const login_setup;   /* fundo do Caution */
extern const uint8_t *const login_bg;      /* moldura rosa do login */
extern const uint8_t *const login_slots;   /* 3 icones de 30x30 em linha */
extern const char *const caution_text[N_CAUTION];
#define LOGO_W 124
#define LOGO_H 67
extern const uint8_t bios_logo_pix[LOGO_W * LOGO_H];
