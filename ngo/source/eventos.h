#pragma once
#include <stdint.h>
#define N_EVENTO 32
/* Event_Jisatumisui: a terceira resposta dele e o Blazing Hell. */
#define EV_MVREC 30   /* Event_MV_shuroku: dia 27, 500 mil seguidores */
#define EV_JIKKA 31   /* Scenario_jikka: noite do dia 23, amor 80+ */
#define EV_INSTEAD 2   /* Event_Instead: o teclado, como no PC */
#define EV_JISATU 23
#define EV_JISATU_OK 2   /* qual das tres respostas chama o final */
#define EV_N_FALA 128
#define EV_N_OPC 85

#define EVP_DIA    0
#define EVP_F_HI   1
#define EVP_S_HI   2
#define EVP_S_LO   3
#define EVP_L_HI   4
#define EVP_Y_HI   5
#define EVP_Y_LO   6
#define EVP_SF_HI  7
#define EVP_YL_HI  8
#define EVP_META   9
#define EVP_NUNCA  10
#define N_EVPOOL 11

typedef struct {
    uint8_t pool;
    uint16_t fala0; uint8_t n_fala;
    uint16_t opc0;  uint8_t n_opc;
} evento_t;
extern const evento_t eventos[N_EVENTO];
extern const char *const ev_fala[EV_N_FALA];
extern const char *const ev_resp[EV_N_OPC];
extern const uint8_t ev_anim[EV_N_OPC];
extern const uint16_t ev_pos[EV_N_OPC];
