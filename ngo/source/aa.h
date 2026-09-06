#pragma once
#include <stdint.h>
#define AA_W 240
#define AA_H 178
#define AA_PITCH 30
/* 1 bit por pixel, bit mais alto = pixel mais a esquerda */
extern const uint8_t st_aa[AA_PITCH * AA_H];
