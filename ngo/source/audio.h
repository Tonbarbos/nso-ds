#pragma once
#include "sfxids.h"


void audio_init(void);
void bgm_start(const char *file);
void bgm_stop(void);
void sfx(int id);
void sfx_solto(const char *arq);     /* um efeito longo fora do sfx.dat (se_*.adp): lido na hora */
void sfx_solto_livra(void);
void sfx_vol(int id, int pct);       /* sfx em pct% do volume (as teclas) */
void audio_vbl(void);           /* do vblank: o relogio do audio */
void sfx_quadro(void);                 /* zera o registro do quadro */
void sfx_cala(const int *ids, int n);  /* cala os do quadro com esses ids */
/* Control Panel: My Music e Sound, 0..100 */
void audio_vol(int bgm, int se);
void audio_frame(void);
extern volatile int bgm_warp;   /* 0 = limpa, 255 = totalmente distorcida */
/* A banda de 1 a 2 kHz que o Magic Paper deixa ligada ate o proximo
   ResetShader - dormir, ou o fim da live de um final. */
extern volatile int bgm_band;
extern volatile int bgm_band_q;   /* ressonancia da banda: 0..2 = Q 5..7 */
extern const char *bgm_atual;
/* O mixer do ShaderAudioFader: velocidade e tom em /256 (256 = 1x), distorcao
   0..256, eco em ms com realimentacao, seco e molhado em /256, passa-alta em Hz
   (0 = desligado). Chamado a cada quadro por quem anima o efeito. */
/* O espaco da linha de atraso do eco: emprestado, nunca da heap. */
void audio_fx_mem(void *buf, int bytes);
void audio_mogo(int on);   /* MogoMogo: escolhendo comentario na live (tom 0,8 + abafado) */
void audio_fx(int vel, int ps, int dist, int eco_ms, int eco_fb, int eco_dry,
              int eco_wet, int hp_hz);   /* a faixa no ar, para as sondas de teste */
int  audio_ok(void);
long audio_bytes(void);
