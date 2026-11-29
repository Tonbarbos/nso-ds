#ifndef EFEITOS_H
#define EFEITOS_H
#include <stdint.h>
/* Os efeitos de tela do original (ver efeitos.c). Cores em RGB15 do DS. */

/* Que pedaco da tela do jogo original (1920x1080) a imagem do DS mostra, em
   uv: u0/v0 o canto de cima a esquerda (v contado de CIMA), uw/vh o tamanho.
   Os efeitos que mexem no espaco (Dizziness, SinPattern...) sao calculados
   sobre a tela inteira do original; o DS mostra uma janela ampliada, entao a
   conta tem de saber qual janela - senao o efeito sai 3 ou 4 vezes mais fraco
   em relacao ao que esta na tela. Medidas no video de referencia. */
typedef struct { float u0, v0, uw, vh; } ef_regiao_t;
#define EF_RES_W 1920.0f
#define EF_RES_H 1080.0f
static const ef_regiao_t EF_REG_JINE29 = { 0.539f, 0.306f, 0.328f, 0.625f };   /* JINE, dia 29 */
static const ef_regiao_t EF_REG_CAM28  = { 0.216f, 0.056f, 0.370f, 0.458f };   /* webcam, dia 28 */
static const ef_regiao_t EF_REG_JINE28 = { 0.550f, 0.325f, 0.320f, 0.614f };   /* JINE, dia 28 */
static const ef_regiao_t EF_REG_43     = { 0.125f, 0.0f,   0.750f, 1.0f   };   /* o meio 4:3 */
extern const uint8_t HR_L5[32];      /* 5 bits sRGB -> linear 0..255 */
extern const uint8_t HR_S8[256];     /* linear 0..255 -> 5 bits sRGB */
uint16_t hr_cor(uint16_t c);                       /* EffectType.horror */
uint16_t cb_cor(uint16_t c, int dh, int dv);
uint16_t ef_psy_inv(uint16_t c, int w8);         /* o Inverse do Psyche, peso /256 */       /* ColorBoost: matiz/1536, brilho linear */
void snoise_grad(float x, float y, float z, float *gx, float *gy);
float snoise_val(float x, float y, float z);       /* sem o x42 */
void ef_dizzy(uint8_t *top, const uint8_t *src_top, uint8_t *bot, const uint8_t *src_bot,
              int alt, float inten, float t, const ef_regiao_t *r);   /* Dizziness */
void yugami_quadro(uint8_t *top, const uint8_t *src_top,
                   uint8_t *bot, const uint8_t *src_bot, float inten, float t);
int ef_peso_gocrazy(int c);          /* 0..1000, c quadros depois do clique */
/* o GoCrazy inteiro em cor direta, em meia resolucao: dst = 128 x 96 em 16 bits
   (linha de 128), para um BG bitmap de 16 bits 128x128 ampliado 2x pelo afim.
   src = a tela de 8 bits (256x192) e a paleta dela. */
#define EF_GC_W 128
#define EF_GC_H 96
void ef_gocrazy16(uint16_t *dst, const uint8_t *src, const uint16_t *pal, int w, float t,
                  const ef_regiao_t *r, const int32_t h[13][17], int ya, int yb);
/* (ya..yb: as linhas de saida desta chamada, 0..96 - para dividir uma tela
   em pedacos e o jogo nao parar enquanto ela e feita) */
#define EF_AN_N  16                  /* matizes dos aneis do SinPattern */
#define EF_AN_GX 17
#define EF_AN_GY 13
uint16_t ef_matiz(int k, int dh, int dv);
void ef_aneis_grade(int id, int32_t h[EF_AN_GY][EF_AN_GX], const ef_regiao_t *r, float t);
/* o Psyche fraco (Rainbow Girl): o overlay dos aneis do SinPattern, em 16 bits
   128x96 (linhas de saida ya..yb); id e a tela; w 0..1000 */
void ef_aneis16(int id, uint16_t *dst, const int32_t *h, int nx, int gs, const uint8_t *src,
                const uint16_t *pal, int w, int ya, int yb);
/* o SinPattern do Kakusei (escala 10 x 1): grade de 8 px em x, KK_GX x EF_AN_GY */
#define KK_GX 33
void ef_kakusei_grade(int id, int32_t h[EF_AN_GY][KK_GX], const ef_regiao_t *r, float t);
void ef_aneis_tela(const int32_t h[EF_AN_GY][EF_AN_GX], uint16_t *dst, int sprite,
                   const uint8_t *src, const uint8_t *cov, const uint8_t *mapa, const int *af);
/* as overdoses (OD = Depaz, OD2 = Dylsem): ver efeitos.c */
int ef_peso_dose(int c);                            /* 0..1000 */
uint16_t ef_cor_hsv(uint16_t c, int m, int dh, int ds, int dv);
void ef_linhas_od(int32_t *dx, int alt, uint32_t quadro, const ef_regiao_t *r,
                  float hbn, int bloco, float hn);
int ef_blocos_od(int id, uint8_t *dst, int alt, float t, uint32_t quadro, const ef_regiao_t *r,
                 float I, int bloco, const uint8_t *mapa);
uint16_t ef_cor_bloom(uint16_t c, int lim, int in);   /* Bloom do URP, por cor */
/* a erva (Weed): a simulacao dos quadrados, os quadrados como sprites e o fundo */
typedef struct { int16_t x, y, lado, ang; uint8_t alfa, matiz; } ef_quad_t;
void ef_weed_passo(float dt, float t, uint32_t semente);
void ef_weed_reinicia(void);
void ef_weed_tabelas(int id, const ef_regiao_t *r);
int ef_weed_prepara(int id, const ef_regiao_t *r, int n);   /* n linhas por vez */
int ef_weed_sprites(ef_quad_t *q, int max, const ef_regiao_t *r, int w);
uint16_t ef_weed_cor(int k, int w);              /* matiz k de 24 */
void ef_weed_fundo(int id, uint16_t *dst, int passo, const uint8_t *src, const uint16_t *pal, int w,
                   float t, const ef_regiao_t *r, int ya, int yb);
/* o Magic Paper (Psyche) por cima do video: 256x192 em 16 bits, linhas ya..yb;
   com passo 128, meia resolucao (128x96, ya..yb de 0 a 96) */
/* A preparacao do Magic Paper em etapas (0..EF_PSY_ETAPAS-1), antes da
   primeira faixa (ya == 0) da tela id. */
#define EF_PSY_ETAPAS 6
/* A tabela cor x matiz dos aneis (ef_aneis16) em 4 partes de 64 cores (e 0..3). */
void ef_aneis16_etapa(int id, const uint16_t *pal, int w, int e);
void ef_psyche_etapa(int id, const uint16_t *pal, int w, float t, const ef_regiao_t *r, int e);
void ef_psyche_fundo(int id, uint16_t *dst, int passo, const uint8_t *src, const uint16_t *pal, int w,
                     float t, const ef_regiao_t *r, int ya, int yb);
int ef_peso_psyche(int c);                       /* 0..1000, c quadros depois do SetShader */
/* o Noisy (Colorful Noise): meia resolucao (128x96), linhas de saida ya..yb */
void ef_noisy_fundo(int id, uint16_t *dst, const uint8_t *src, const uint16_t *pal, int w, float t,
                    uint32_t quadro, const ef_regiao_t *r, int ya, int yb);
/* A memoria dos efeitos de droga/Noisy: 2 slots (um por tela do DS) de
   ef_slot_tam() bytes cada, em memoria que aceite so escrita de 16/32 bits
   (no jogo, a VRAM dos bancos E-H). Tem de ser dada antes do primeiro uso. */
void ef_memoria(void *p);
int ef_slot_tam(void);
/* o Dizziness numa tela so, com o estado da tela id */
void ef_dizzy_tela(int id, uint8_t *dst, const uint8_t *src, float inten, float t, const ef_regiao_t *r);
void ef_weed_quadrados16(uint16_t *dst, const ef_regiao_t *r, int w);
/* Needy Girl Overdose: o Kyouizon em resolucao cheia pela paleta (dst e pout
   novos; o texto continua legivel) e o Bleeding (so a paleta) */
extern int ef_ky_borda;   /* as faixas laterais das chamas, em px (0 = sem) */
/* as faixas a cada quadro, no vblank: _pega logo depois de copiar a imagem do
   ef_kyouizon_tela para a VRAM; ef_ky_vivo = 0 para parar */
extern volatile int ef_ky_vivo;
void ef_ky_faixas_pega(void *top, void *bot);
void ef_ky_faixas(uint32_t quadro);
void ef_kyouizon_tela(uint8_t *dst, const uint8_t *src, const uint16_t *pal, uint16_t *pout,
                      int w, uint32_t quadro, const ef_regiao_t *r, int y0, int y1);
void ef_bleeding_pal(uint16_t *pout, const uint16_t *pal, int w);
#endif
