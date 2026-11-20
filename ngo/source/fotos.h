#pragma once
/* As fotos de cena do My Pictures (tools/mkfotos.py). */
#include <stdint.h>
#define N_FOTO 121          /* sem a NoImagePicture, que e a de indice N_FOTO */
#define N_FOTO_PASTAS 11
#define N_TW_IMG_FOTO 102
#define FOTO_AUTO_ENDING 7
#define FOTO_KYOUSO 36
#define FOTO_NETSHUT 105
#define FOTO_ID_WIKI 119
#define FOTO_ID_SEINARU 57
#define FOTO_ID_NEWS 50
#define FOTO_ID_FUTABA2 9
#define FOTO_ID_FUTABA 8
#define FOTO_ID_INSTA 30
#define FOTO_JUUEN 33
#define FOTO_HANA 12
#define FOTO_INK 29
#define FOTO_HAPPY_END 100
#define N_GR_FOTO_FOTO 5
extern const int16_t tw_img_foto[N_TW_IMG_FOTO];   /* tweets[].img -> foto, -1 = nenhuma */
extern const int16_t gr_foto_foto[N_GR_FOTO_FOTO];  /* as fotos do Grand (grand.dat) */
/* As fotos das falas do JINE: miniatura nos indices da paleta do JINE. */
#define N_JF 4
#define JF_W 64
#define JF_H 48
extern const int16_t jf_foto[N_JF];
extern const uint8_t jf_pix[N_JF][JF_W * JF_H];
extern const uint8_t jf_h[N_JF];   /* as linhas de cada miniatura (na proporcao da foto) */
