#pragma once
#include "soundbank.h"
#include "sfxids.h"


void audio_init(void);
void bgm_start(const char *file);
void bgm_stop(void);
void sfx(int id);
void audio_frame(void);
extern volatile int bgm_warp;   /* 0 = limpa, 255 = totalmente distorcida */
/* A banda de 1 a 2 kHz que o Magic Paper deixa ligada ate o proximo
   ResetShader - dormir, ou o fim da live de um final. */
extern volatile int bgm_band;
int  audio_ok(void);
long audio_bytes(void);
