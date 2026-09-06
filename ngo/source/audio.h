#pragma once
#include "soundbank.h"
#include "sfxids.h"


void audio_init(void);
void bgm_start(const char *file);
void bgm_stop(void);
void sfx(int id);
void audio_frame(void);
extern volatile int bgm_warp;   /* 0 = limpa, 255 = totalmente distorcida */
int  audio_ok(void);
long audio_bytes(void);
