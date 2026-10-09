#pragma once
#include <stdint.h>
/* Imagens de telas que moram no CARTAO, nao na RAM (tools/mkcenas.py).
   Cada grupo e lido na primeira vez que alguem o usa e solto quando o jogo
   volta a area de trabalho. Os nomes sao os de antes: trip_map[i] continua
   valendo, so que agora e uma macro. */
#define CENA_BOOT 0
#define CENA_LSETUP 1
#define CENA_LBG 2
#define CENA_TMAP 3
#define CENA_TSKY 4
#define CENA_TPANEL 5
#define CENA_NEEDY 6
#define CENA_MAIL 7
#define CENA_NET 8
#define CENA_PILL 9
#define N_CENA 10

extern uint8_t *cena_base[N_CENA];
const uint8_t *cena_carrega(int g);
void cena_solta_todas(void);
/* Teste: le cada grupo e confere com o CRC da conversao. Devolve um bit
   por grupo que falhou (0 = tudo certo). */
int cena_confere(void);
static inline const uint8_t *cena_ptr(int g)
{
    return cena_base[g] ? cena_base[g] : cena_carrega(g);
}
extern const uint8_t *cena_din_pic[7];
extern const uint8_t *cena_pill_base[5];

#define splash_pix         (cena_ptr(CENA_BOOT) + 0)   /* 49152 bytes */
#define bios_logo_pix      (cena_ptr(CENA_BOOT) + 49152)   /* 8308 bytes */
#define login_setup_pix    (cena_ptr(CENA_LSETUP) + 0)   /* 49152 bytes */
#define login_setup        (cena_ptr(CENA_LSETUP) + 0)
#define login_pix_         (cena_ptr(CENA_LBG) + 0)   /* 49152 bytes */
#define login_bg           (cena_ptr(CENA_LBG) + 0)
#define trip_map           (cena_ptr(CENA_TMAP) + 0)   /* 49152 bytes */
#define trip_sky           (cena_ptr(CENA_TSKY) + 0)   /* 49152 bytes */
#define trip_panel         (cena_ptr(CENA_TPANEL) + 0)   /* 49152 bytes */
#define needy_cima         (cena_ptr(CENA_NEEDY) + 0)   /* 49152 bytes */
#define needy_baixo        (cena_ptr(CENA_NEEDY) + 49152)   /* 49152 bytes */
#define mail_pix           (cena_ptr(CENA_MAIL) + 0)   /* 39424 bytes */
#define din_0              (cena_ptr(CENA_NET) + 0)   /* 14960 bytes */
#define din_1              (cena_ptr(CENA_NET) + 14960)   /* 14960 bytes */
#define din_2              (cena_ptr(CENA_NET) + 29920)   /* 14960 bytes */
#define din_3              (cena_ptr(CENA_NET) + 44880)   /* 14960 bytes */
#define din_4              (cena_ptr(CENA_NET) + 59840)   /* 14960 bytes */
#define din_5              (cena_ptr(CENA_NET) + 74800)   /* 14960 bytes */
#define din_6              (cena_ptr(CENA_NET) + 89760)   /* 14960 bytes */
#define din_pic            (cena_ptr(CENA_NET) ? cena_din_pic : cena_din_pic)
#define base_0             (cena_ptr(CENA_PILL) + 0)   /* 9744 bytes */
#define base_1             (cena_ptr(CENA_PILL) + 9744)   /* 9744 bytes */
#define base_2             (cena_ptr(CENA_PILL) + 19488)   /* 9744 bytes */
#define base_3             (cena_ptr(CENA_PILL) + 29232)   /* 9744 bytes */
#define base_4             (cena_ptr(CENA_PILL) + 38976)   /* 9744 bytes */
#define pill_base          (cena_ptr(CENA_PILL) ? cena_pill_base : cena_pill_base)
