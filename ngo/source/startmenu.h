#pragma once
#include <stdint.h>
/* O menu Start (tools/mkstartmenu.py) */
#define SM_ICO 12
/* o Toggle ligado do Control Panel: a KAngel, nas cores da area de trabalho */
extern const uint8_t sm_kangel[SM_ICO * SM_ICO];
/* o logo do botao START (button_start), 0 = transparente */
#define SM_LOGO_W 16
#define SM_LOGO_H 12
extern const uint8_t sm_logo[SM_LOGO_W * SM_LOGO_H];
