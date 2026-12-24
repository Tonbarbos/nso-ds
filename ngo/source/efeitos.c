/* Os efeitos de tela do jogo original, refeitos a partir dos shaders dele
   (fontes/efeitos/asm). Compartilhado: o jogo (main.c) e a ROM de teste
   dos efeitos (efeitos/) usam ESTE arquivo, entao o que se ve na ROM de
   teste e o que vai para o jogo. */
#include <stdint.h>
#include <math.h>
#include <string.h>
#include <stdlib.h>
#include <nds/ndstypes.h>      /* ITCM_CODE, ARM_CODE */
#include <nds/timers.h>        /* cpuGetTiming: a sonda (PERF_SONDA) */
#include <nds/timers.h>        /* cpuGetTiming: o perfil do GoCrazy */
uint32_t ef_perfil[4];
#include "efeitos.h"

/* O EffectType.horror do jogo, a conta EXATA (extraida do jogo: o perfil
   "PostEffectManager Profile" - ColorBoost hue +0.28, sat +1, brilho -0.35, e o
   ChannelMixer greenOutRedIn -48 - com o peso do volume, 0,13). Em cor linear,
   como o URP: RGB -> HSV, soma, HSV -> RGB, e o verde perde 6% do vermelho.
   Conferido contra o video: as cores medidas batem a poucos tons. */
const uint8_t HR_L5[32] = { 0, 1, 1, 2, 4, 6, 8, 11, 14, 17, 22, 26, 32, 37, 44, 51, 58, 67, 76, 85, 95, 106, 118, 130, 143, 157, 171, 186, 202, 219, 237, 255 };
const uint8_t HR_S8[256] = { 0, 2, 3, 3, 4, 5, 5, 6, 6, 6, 7, 7, 7, 8, 8, 8, 9, 9, 9, 9, 10, 10, 10, 10, 11, 11, 11, 11, 11, 12, 12, 12, 12, 12, 12, 13, 13, 13, 13, 13, 13, 14, 14, 14, 14, 14, 14, 14, 15, 15, 15, 15, 15, 15, 15, 16, 16, 16, 16, 16, 16, 16, 16, 17, 17, 17, 17, 17, 17, 17, 17, 17, 18, 18, 18, 18, 18, 18, 18, 18, 18, 19, 19, 19, 19, 19, 19, 19, 19, 19, 19, 20, 20, 20, 20, 20, 20, 20, 20, 20, 20, 21, 21, 21, 21, 21, 21, 21, 21, 21, 21, 21, 22, 22, 22, 22, 22, 22, 22, 22, 22, 22, 22, 22, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 23, 24, 24, 24, 24, 24, 24, 24, 24, 24, 24, 24, 24, 24, 25, 25, 25, 25, 25, 25, 25, 25, 25, 25, 25, 25, 25, 25, 26, 26, 26, 26, 26, 26, 26, 26, 26, 26, 26, 26, 26, 26, 26, 27, 27, 27, 27, 27, 27, 27, 27, 27, 27, 27, 27, 27, 27, 27, 27, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 29, 29, 29, 29, 29, 29, 29, 29, 29, 29, 29, 29, 29, 29, 29, 29, 29, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31 };
uint16_t hr_cor(uint16_t c)
{
    int r = HR_L5[c & 31], g = HR_L5[(c >> 5) & 31], b = HR_L5[(c >> 10) & 31];
    int mx = r > g ? (r > b ? r : b) : (g > b ? g : b);
    int mn = r < g ? (r < b ? r : b) : (g < b ? g : b);
    int d = mx - mn, h = 0;                      /* h em 0..1535 */
    if (d) {
        if (mx == r) h = (256 * (g - b) / d + 1536) % 1536;
        else if (mx == g) h = 512 + 256 * (b - r) / d;
        else h = 1024 + 256 * (r - g) / d;
    }
    int sv = mx ? d * 256 / mx : 0;              /* s em 0..256 */
    h = (h + 56) % 1536;                         /* hue +0.28 x 0.13 */
    sv += 33; if (sv > 256) sv = 256;            /* sat +1 x 0.13 */
    int v = mx - 12; if (v < 0) v = 0;           /* brilho -0.35 x 0.13 */
    int f = h & 255, p = v * (256 - sv) >> 8;
    int q = v * (256 - (sv * f >> 8)) >> 8, t = v * (256 - (sv * (256 - f) >> 8)) >> 8;
    switch (h >> 8) {
    case 0: r = v; g = t; b = p; break;
    case 1: r = q; g = v; b = p; break;
    case 2: r = p; g = v; b = t; break;
    case 3: r = p; g = q; b = v; break;
    case 4: r = t; g = p; b = v; break;
    default: r = v; g = p; b = q; break;
    }
    g -= r * 16 >> 8;                            /* ChannelMixer: -48% x 0.13 */
    if (g < 0) g = 0;
    if (r > 255) r = 255; if (g > 255) g = 255; if (b > 255) b = 255;
    return (uint16_t)(0x8000 | (HR_S8[b] << 10) | (HR_S8[g] << 5) | HR_S8[r]);
}



/* O Dizziness do jogo (o EffectType.Yugami: Dizziness 0,126), a conta EXATA:
   o gradiente de um ruido simplex 3D (o "snoise" do Ashima) em (uv, tempo x 0,5),
   vezes 42, vezes intensidade x 0,05, somado a coordenada de leitura. E uma
   ondulacao de baixa frequencia - uma dobra do tamanho da tela - e nao um
   estica-encolhe. Aqui as duas telas sao uma imagem so (uv em 256x384); o
   gradiente e calculado numa grade 9x13 e interpolado por pixel. */
static float sx_mod289(float x) { return x - floorf(x * (1.0f / 289.0f)) * 289.0f; }
static float sx_perm(float x) { return sx_mod289(((x * 34.0f) + 1.0f) * x); }
#define SX_F(v) ((int32_t)((v) * 65536.0f))
static int sx_p(int x) { x %= 289; if (x < 0) x += 289; return (34 * x + 1) * x % 289; }

/* O snoise_grad com os 4 cantos em inteiro 16.16 (so o inicio, onde o tempo
   pode ser grande, fica em ponto flutuante). Float no DS e por software: a
   grade 9x13 da ondulacao do Embian, refeita 5 vezes/s em cada tela, levava o
   jogo a ~12 quadros/s. Diferenca para o snoise_grad: ~1e-3 (x 42). */
static void snoise_grad_rapido(float x, float y, float z, float *ogx, float *ogy)
{
    const float C1 = 1.0f / 6.0f, C2 = 1.0f / 3.0f;
    float s_ = (x + y + z) * C2;
    float fi = floorf(x + s_), fj = floorf(y + s_), fk = floorf(z + s_);
    float t_ = (fi + fj + fk) * C1;
    int32_t x0 = SX_F(x - fi + t_), y0 = SX_F(y - fj + t_), z0 = SX_F(z - fk + t_);
    int i = (int)sx_mod289(fi), j = (int)sx_mod289(fj), k = (int)sx_mod289(fk);
    int i1, j1, k1, i2, j2, k2;
    if (x0 >= y0) {
        if (y0 >= z0) { i1 = 1; j1 = 0; k1 = 0; i2 = 1; j2 = 1; k2 = 0; }
        else if (x0 >= z0) { i1 = 1; j1 = 0; k1 = 0; i2 = 1; j2 = 0; k2 = 1; }
        else { i1 = 0; j1 = 0; k1 = 1; i2 = 1; j2 = 0; k2 = 1; }
    } else {
        if (y0 < z0) { i1 = 0; j1 = 0; k1 = 1; i2 = 0; j2 = 1; k2 = 1; }
        else if (x0 < z0) { i1 = 0; j1 = 1; k1 = 0; i2 = 0; j2 = 1; k2 = 1; }
        else { i1 = 0; j1 = 1; k1 = 0; i2 = 1; j2 = 1; k2 = 0; }
    }
    const int32_t c1 = 10923, c2 = 21845, c3 = 32768;
    int32_t xs[4] = { x0, x0 - (i1 << 16) + c1, x0 - (i2 << 16) + c2, x0 - 65536 + c3 };
    int32_t ys[4] = { y0, y0 - (j1 << 16) + c1, y0 - (j2 << 16) + c2, y0 - 65536 + c3 };
    int32_t zs[4] = { z0, z0 - (k1 << 16) + c1, z0 - (k2 << 16) + c2, z0 - 65536 + c3 };
    int oi[4] = { 0, i1, i2, 1 }, oj[4] = { 0, j1, j2, 1 }, ok[4] = { 0, k1, k2, 1 };
    int64_t rx = 0, ry = 0;
    for (int c = 0; c < 4; c++) {
        int32_t m = 39322 - (int32_t)(((int64_t)xs[c] * xs[c] + (int64_t)ys[c] * ys[c]
                                       + (int64_t)zs[c] * zs[c]) >> 16);
        if (m <= 0) continue;
        int p = sx_p(sx_p(sx_p(k + ok[c]) + j + oj[c]) + i + oi[c]);
        int jj = p % 49, xx = jj / 7, yy = jj % 7;
        int32_t gx = xx * 18725 - 60855, gy = yy * 18725 - 60855;
        int32_t gz = 65536 - (gx < 0 ? -gx : gx) - (gy < 0 ? -gy : gy);
        /* o "gz <= 0" exato, em 14 avos: nos 7 casos em que gz da zero, o
           float do DS decide pelo arredondamento - vira so com jj 34, 40, 46 */
        int g14 = 14 - abs(4 * xx - 13) - abs(4 * yy - 13);
        if (g14 < 0 || (g14 == 0 && jj >= 34)) { gx -= ((gx >> 16) * 2 + 1) << 16; gy -= ((gy >> 16) * 2 + 1) << 16; }
        int32_t g2 = (int32_t)(((int64_t)gx * gx + (int64_t)gy * gy + (int64_t)gz * gz) >> 16);
        int32_t nrm = 117496 - (int32_t)(((int64_t)55950 * g2) >> 16);
        gx = (int32_t)(((int64_t)gx * nrm) >> 16); gy = (int32_t)(((int64_t)gy * nrm) >> 16);
        gz = (int32_t)(((int64_t)gz * nrm) >> 16);
        int32_t m2 = (int32_t)(((int64_t)m * m) >> 16), m3 = (int32_t)(((int64_t)m2 * m) >> 16);
        int32_t m4 = (int32_t)(((int64_t)m2 * m2) >> 16);
        int32_t dg = (int32_t)(((int64_t)gx * xs[c] + (int64_t)gy * ys[c] + (int64_t)gz * zs[c]) >> 16);
        int32_t q = (int32_t)(((int64_t)-6 * m3 * dg) >> 16);
        rx += (((int64_t)q * xs[c]) >> 16) + (((int64_t)m4 * gx) >> 16);
        ry += (((int64_t)q * ys[c]) >> 16) + (((int64_t)m4 * gy) >> 16);
    }
    *ogx = (float)(rx * 42) / 65536.0f; *ogy = (float)(ry * 42) / 65536.0f;
}
void snoise_grad(float x, float y, float z, float *gx, float *gy)
{
    const float C1 = 1.0f / 6.0f, C2 = 1.0f / 3.0f;
    float s_ = (x + y + z) * C2;
    float i = floorf(x + s_), j = floorf(y + s_), k = floorf(z + s_);
    float t_ = (i + j + k) * C1;
    float x0 = x - i + t_, y0 = y - j + t_, z0 = z - k + t_;
    int i1, j1, k1, i2, j2, k2;
    if (x0 >= y0) {
        if (y0 >= z0) { i1 = 1; j1 = 0; k1 = 0; i2 = 1; j2 = 1; k2 = 0; }
        else if (x0 >= z0) { i1 = 1; j1 = 0; k1 = 0; i2 = 1; j2 = 0; k2 = 1; }
        else { i1 = 0; j1 = 0; k1 = 1; i2 = 1; j2 = 0; k2 = 1; }
    } else {
        if (y0 < z0) { i1 = 0; j1 = 0; k1 = 1; i2 = 0; j2 = 1; k2 = 1; }
        else if (x0 < z0) { i1 = 0; j1 = 1; k1 = 0; i2 = 0; j2 = 1; k2 = 1; }
        else { i1 = 0; j1 = 1; k1 = 0; i2 = 1; j2 = 1; k2 = 0; }
    }
    float xs[4] = { x0, x0 - i1 + C1, x0 - i2 + 2 * C1, x0 - 1 + 3 * C1 };
    float ys[4] = { y0, y0 - j1 + C1, y0 - j2 + 2 * C1, y0 - 1 + 3 * C1 };
    float zs[4] = { z0, z0 - k1 + C1, z0 - k2 + 2 * C1, z0 - 1 + 3 * C1 };
    int oi[4] = { 0, i1, i2, 1 }, oj[4] = { 0, j1, j2, 1 }, ok[4] = { 0, k1, k2, 1 };
    i = sx_mod289(i); j = sx_mod289(j); k = sx_mod289(k);
    float rx = 0, ry = 0;
    for (int c = 0; c < 4; c++) {
        float p = sx_perm(sx_perm(sx_perm(k + ok[c]) + j + oj[c]) + i + oi[c]);
        float jj = p - 49.0f * floorf(p * (1.0f / 49.0f));
        float xx = floorf(jj * (1.0f / 7.0f)), yy = floorf(jj - 7.0f * xx);
        float gx = xx * (2.0f / 7.0f) - 13.0f / 14.0f, gy = yy * (2.0f / 7.0f) - 13.0f / 14.0f;
        float gz = 1.0f - fabsf(gx) - fabsf(gy);
        if (gz <= 0) {                  /* a0 = b0 + s0 * sh (sh = -1) */
            gx -= floorf(gx) * 2 + 1;
            gy -= floorf(gy) * 2 + 1;
        }
        float nrm = 1.79284291400159f - 0.85373472095314f * (gx * gx + gy * gy + gz * gz);
        gx *= nrm; gy *= nrm; gz *= nrm;
        float m = 0.6f - (xs[c] * xs[c] + ys[c] * ys[c] + zs[c] * zs[c]);
        if (m <= 0) continue;
        float m2 = m * m, m4 = m2 * m2;
        float dg = gx * xs[c] + gy * ys[c] + gz * zs[c];
        rx += -6.0f * m2 * m * xs[c] * dg + m4 * gx;
        ry += -6.0f * m2 * m * ys[c] * dg + m4 * gy;
    }
    *gx = rx * 42.0f; *gy = ry * 42.0f;
}

/* Um campo de ruido numa grade, ANDANDO no tempo. O ruido simplex em ponto
   flutuante por software custa ~12 mil ciclos por ponto: a grade inteira a cada
   tres quadros derrubava o DS para 25 quadros/s. Mas o campo muda devagar, entao
   guardamos a grade em dois instantes (A em ta, B em ta + D), interpolamos entre
   elas, e a proxima (C, em ta + 2D) vai sendo calculada uma linha por vez. O
   resultado e o mesmo campo, liso no tempo, por um decimo do custo. */
typedef void (*ef_no_fn)(int gx, int gy, float t, const void *ctx, int32_t out[2]);
#define CMX 17
#define CMY 13
typedef struct {
    int ok, crow;
    float D, ta;
    int32_t g[3][2][CMY][CMX];
} ef_campo_t;

static void campo_linha(ef_campo_t *c, int k, int gy, float t, int nx, ef_no_fn f, const void *ctx)
{
    int32_t o[2];
    for (int gx = 0; gx < nx; gx++) {
        f(gx, gy, t, ctx, o);
        c->g[k][0][gy][gx] = o[0];
        c->g[k][1][gy][gx] = o[1];
    }
}

static void ef_campo(ef_campo_t *c, int nx, int ny, ef_no_fn f, const void *ctx, float t,
                     int32_t out[2][CMY][CMX])
{
    if (!c->ok || t < c->ta - 0.001f || t > c->ta + 3 * c->D) {   /* comeca de novo */
        for (int gy = 0; gy < ny; gy++) {
            campo_linha(c, 0, gy, t, nx, f, ctx);
            campo_linha(c, 1, gy, t + c->D, nx, f, ctx);
        }
        c->ta = t; c->crow = 0; c->ok = 1;
    }
    while (t >= c->ta + c->D) {           /* o B ficou para tras: C entra */
        while (c->crow < ny) { campo_linha(c, 2, c->crow, c->ta + 2 * c->D, nx, f, ctx); c->crow++; }
        memcpy(c->g[0], c->g[1], sizeof c->g[0]);
        memcpy(c->g[1], c->g[2], sizeof c->g[0]);
        c->ta += c->D; c->crow = 0;
    }
    float u = (t - c->ta) / c->D;
    int quer = (int)(u * ny) + 1;
    if (quer > ny) quer = ny;
    while (c->crow < quer) { campo_linha(c, 2, c->crow, c->ta + 2 * c->D, nx, f, ctx); c->crow++; }
    int ui = (int)(u * 256);
    for (int k = 0; k < 2; k++)
        for (int gy = 0; gy < ny; gy++)
            for (int gx = 0; gx < nx; gx++) {
                int32_t a = c->g[0][k][gy][gx], b = c->g[1][k][gy][gx];
                out[k][gy][gx] = a + (int32_t)(((int64_t)(b - a) * ui) >> 8);
            }
}

/* Cada tela do DS mostra um pedaco diferente da tela original (a webcam, a
   area de trabalho...), e as tabelas dos efeitos dependem disso: uma copia por
   tela, num "slot". No jogo os slots moram na VRAM ociosa (bancos E-H, 128 KB
   seguidos): na RAM nao cabiam - o heap do jogo, em chines, tem menos de 100 KB
   de folga. Na VRAM so vale escrita de 16 ou 32 bits: nada de uint8_t ali.
   ef_usa(id, tipo) aponta os ponteiros de cada efeito para o slot da tela. */
#define EF_T_DIZZY 1
#define EF_T_OD    2
#define EF_T_WEED  3
#define EF_T_PSY   4
#define EF_T_NOISY 5
static void *ef_mem = 0;
void ef_memoria(void *p) { ef_mem = p; }
static void ef_usa(int id, int tipo);          /* (no fim do arquivo) */

#define YG_GX 9
#define YG_GY 13
static int32_t yg_dx[YG_GY][YG_GX], yg_dy[YG_GY][YG_GX];
static ef_campo_t yg_campo = { .D = 0.2f };
static int32_t yg_cru[2][CMY][CMX];
static ef_regiao_t yg_reg;
static void yg_no(int gx, int gy, float t, const void *ctx, int32_t out[2])
{
    const ef_regiao_t *r = ctx;
    float ux = r->u0 + r->uw * gx / (float)(YG_GX - 1);
    float uy = 1.0f - (r->v0 + r->vh * gy / (float)(YG_GY - 1));
    float dx, dy;
    snoise_grad_rapido(ux, uy, t * 0.5f, &dx, &dy);   /* _TimeParameters.x = t, em s */
    out[0] = (int32_t)(dx * 4096.0f);
    out[1] = (int32_t)(dy * 4096.0f);
}
/* intensidade = peso do volume x a do perfil (0..1); t em segundos; alt = 384
   (as duas telas como uma imagem so) ou 192 (so a de cima, bot NULL) */
void ef_dizzy(uint8_t *top, const uint8_t *src_top, uint8_t *bot, const uint8_t *src_bot,
              int alt, float inten, float t, const ef_regiao_t *r)
{
    static const ef_regiao_t TODA = { 0, 0, 1, 1 };
    if (!r) r = &TODA;
    if (memcmp(r, &yg_reg, sizeof yg_reg)) { yg_reg = *r; yg_campo.ok = 0; }
    float k = 0.05f * inten;                     /* o x42 ja esta no gradiente */
    ef_campo(&yg_campo, YG_GX, YG_GY, yg_no, &yg_reg, t, yg_cru);
    /* o deslocamento e em uv da tela original: em px do DS, dividido pelo
       pedaco dela que o DS mostra */
    int kx = (int)(k * 256.0f * 256.0f / r->uw), ky = (int)(k * alt * 256.0f / r->vh);
    for (int gy = 0; gy < YG_GY; gy++)
        for (int gx = 0; gx < YG_GX; gx++) {
            yg_dx[gy][gx] = (int32_t)(((int64_t)yg_cru[0][gy][gx] * kx) >> 12);
            yg_dy[gy][gx] = (int32_t)(-((int64_t)yg_cru[1][gy][gx] * ky) >> 12);
        }
    for (int Y = 0; Y < alt; Y++) {
        uint8_t *d = Y < 192 ? top + Y * 256 : bot + (Y - 192) * 256;
        int gyf = Y * (YG_GY - 1) * 256 / (alt - 1), g0 = gyf >> 8, fy = gyf & 255;
        if (g0 >= YG_GY - 1) { g0 = YG_GY - 2; fy = 256; }
        for (int gx = 0; gx < YG_GX - 1; gx++) {
            int x0 = gx * 32, x1 = x0 + 32;
            int ax = yg_dx[g0][gx] + ((yg_dx[g0 + 1][gx] - yg_dx[g0][gx]) * fy >> 8);
            int bx = yg_dx[g0][gx + 1] + ((yg_dx[g0 + 1][gx + 1] - yg_dx[g0][gx + 1]) * fy >> 8);
            int ay = yg_dy[g0][gx] + ((yg_dy[g0 + 1][gx] - yg_dy[g0][gx]) * fy >> 8);
            int by = yg_dy[g0][gx + 1] + ((yg_dy[g0 + 1][gx + 1] - yg_dy[g0][gx + 1]) * fy >> 8);
            for (int x = x0; x < x1; x++) {
                int f = (x - x0) * 8;           /* 0..255 */
                int sx = x + ((ax + ((bx - ax) * f >> 8)) >> 8);
                int sy = Y + ((ay + ((by - ay) * f >> 8)) >> 8);
                if (sx < 0) sx = 0; if (sx > 255) sx = 255;
                if (sy < 0) sy = 0; if (sy > alt - 1) sy = alt - 1;
                d[x] = sy < 192 ? src_top[sy * 256 + sx] : src_bot[(sy - 192) * 256 + sx];
            }
        }
    }
}

/* O mesmo Dizziness numa tela so, com o estado no slot da tela (o Hiprorin
   nas duas telas, cada uma com a sua regiao). */
typedef struct {
    ef_campo_t c; int32_t cru[2][CMY][CMX];
    int32_t dx[YG_GY][YG_GX], dy[YG_GY][YG_GX];
    ef_regiao_t reg;
    int32_t n[2][CMY][CMX];                    /* (os blocos do OD) */
} dz_mem_t;
static dz_mem_t *dzm;
/* Uma linha da ondulacao (o laco de cada pixel), na ITCM em ARM: rodando da
   RAM principal, a tela do Embian levava ~30 ms e o jogo ficava a ~18 voltas/s. */
ITCM_CODE ARM_CODE __attribute__((noinline)) static void dz_linha(uint8_t *d, const uint8_t *src, int Y,
                                                                   int32_t gdx[YG_GY][YG_GX], int32_t gdy[YG_GY][YG_GX])
{
    /* a linha montada na pilha (DTCM) e copiada em palavras: byte a byte na
       RAM principal cada escrita era uma ida ao barramento */
    uint32_t lin32[64];
    uint8_t *lin = (uint8_t *)lin32;
    int gyf = Y * (YG_GY - 1) * 256 / 191, g0 = gyf >> 8, fy = gyf & 255;
    if (g0 >= YG_GY - 1) { g0 = YG_GY - 2; fy = 256; }
    for (int gx = 0; gx < YG_GX - 1; gx++) {
        int x0 = gx * 32, x1 = x0 + 32;
        int ax = gdx[g0][gx] + ((gdx[g0 + 1][gx] - gdx[g0][gx]) * fy >> 8);
        int bx = gdx[g0][gx + 1] + ((gdx[g0 + 1][gx + 1] - gdx[g0][gx + 1]) * fy >> 8);
        int ay = gdy[g0][gx] + ((gdy[g0 + 1][gx] - gdy[g0][gx]) * fy >> 8);
        int by = gdy[g0][gx + 1] + ((gdy[g0 + 1][gx + 1] - gdy[g0][gx + 1]) * fy >> 8);
        /* a mesma conta de antes, somando: (a + ((b-a) f >> 8)) >> 8, com
           f = 8k, e (32 a + (b-a) k) >> 13 - exato, sem multiplicar por pixel */
        int32_t cx = ax * 32, cy = ay * 32, px = bx - ax, py = by - ay;
        int ix0 = cx >> 13, ix1 = (cx + px * 31) >> 13, iy0 = cy >> 13, iy1 = (cy + py * 31) >> 13;
        int mnx = x0 + (ix0 < ix1 ? ix0 : ix1), mxx = x1 - 1 + (ix0 > ix1 ? ix0 : ix1);
        int mny = Y + (iy0 < iy1 ? iy0 : iy1), mxy = Y + (iy0 > iy1 ? iy0 : iy1);
        if (mnx >= 0 && mxx <= 255 && mny >= 0 && mxy <= 191) {
            /* o trecho inteiro cai dentro da tela: sem os limites */
            const uint8_t *s0 = src + Y * 256;
            for (int x = x0; x < x1; x++) {
                lin[x] = s0[((cy >> 13) << 8) + x + (cx >> 13)];
                cx += px; cy += py;
            }
        } else {
            for (int x = x0; x < x1; x++) {
                int sx = x + (cx >> 13), sy = Y + (cy >> 13);
                cx += px; cy += py;
                if (sx < 0) sx = 0; if (sx > 255) sx = 255;
                if (sy < 0) sy = 0; if (sy > 191) sy = 191;
                lin[x] = src[sy * 256 + sx];
            }
        }
    }
    uint32_t *d32 = (uint32_t *)d;
    for (int i = 0; i < 64; i++) d32[i] = lin32[i];
}

void ef_dizzy_tela(int id, uint8_t *dst, const uint8_t *src, float inten, float t, const ef_regiao_t *r)
{
    ef_usa(id, EF_T_DIZZY);
    if (memcmp(r, &dzm->reg, sizeof *r)) { dzm->reg = *r; dzm->c.ok = 0; }
    float k = 0.05f * inten;
    ef_campo(&dzm->c, YG_GX, YG_GY, yg_no, &dzm->reg, t, dzm->cru);
    int kx = (int)(k * 256.0f * 256.0f / r->uw), ky = (int)(k * 192 * 256.0f / r->vh);
    for (int gy = 0; gy < YG_GY; gy++)
        for (int gx = 0; gx < YG_GX; gx++) {
            dzm->dx[gy][gx] = (int32_t)(((int64_t)dzm->cru[0][gy][gx] * kx) >> 12);
            dzm->dy[gy][gx] = (int32_t)(-((int64_t)dzm->cru[1][gy][gx] * ky) >> 12);
        }
    /* a grade copiada para a pilha (a do slot mora na VRAM, lenta de ler) */
    int32_t gdx[YG_GY][YG_GX], gdy[YG_GY][YG_GX];
    memcpy(gdx, dzm->dx, sizeof gdx); memcpy(gdy, dzm->dy, sizeof gdy);
    for (int Y = 0; Y < 192; Y++) dz_linha(dst + Y * 256, src, Y, gdx, gdy);
}

void yugami_quadro(uint8_t *top, const uint8_t *src_top,
                   uint8_t *bot, const uint8_t *src_bot, float inten, float t)
{
    ef_dizzy(top, src_top, bot, src_bot, 384, inten, t, &EF_REG_JINE29);
}

float snoise_val(float x, float y, float z)
{
    const float C1 = 1.0f / 6.0f, C2 = 1.0f / 3.0f;
    float s_ = (x + y + z) * C2;
    float i = floorf(x + s_), j = floorf(y + s_), k = floorf(z + s_);
    float t_ = (i + j + k) * C1;
    float x0 = x - i + t_, y0 = y - j + t_, z0 = z - k + t_;
    int i1, j1, k1, i2, j2, k2;
    if (x0 >= y0) {
        if (y0 >= z0) { i1 = 1; j1 = 0; k1 = 0; i2 = 1; j2 = 1; k2 = 0; }
        else if (x0 >= z0) { i1 = 1; j1 = 0; k1 = 0; i2 = 1; j2 = 0; k2 = 1; }
        else { i1 = 0; j1 = 0; k1 = 1; i2 = 1; j2 = 0; k2 = 1; }
    } else {
        if (y0 < z0) { i1 = 0; j1 = 0; k1 = 1; i2 = 0; j2 = 1; k2 = 1; }
        else if (x0 < z0) { i1 = 0; j1 = 1; k1 = 0; i2 = 0; j2 = 1; k2 = 1; }
        else { i1 = 0; j1 = 1; k1 = 0; i2 = 1; j2 = 1; k2 = 0; }
    }
    float xs[4] = { x0, x0 - i1 + C1, x0 - i2 + 2 * C1, x0 - 1 + 3 * C1 };
    float ys[4] = { y0, y0 - j1 + C1, y0 - j2 + 2 * C1, y0 - 1 + 3 * C1 };
    float zs[4] = { z0, z0 - k1 + C1, z0 - k2 + 2 * C1, z0 - 1 + 3 * C1 };
    int oi[4] = { 0, i1, i2, 1 }, oj[4] = { 0, j1, j2, 1 }, ok[4] = { 0, k1, k2, 1 };
    i = sx_mod289(i); j = sx_mod289(j); k = sx_mod289(k);
    float r = 0;
    for (int c = 0; c < 4; c++) {
        float p = sx_perm(sx_perm(sx_perm(k + ok[c]) + j + oj[c]) + i + oi[c]);
        float jj = p - 49.0f * floorf(p * (1.0f / 49.0f));
        float xx = floorf(jj * (1.0f / 7.0f)), yy = floorf(jj - 7.0f * xx);
        float gx = xx * (2.0f / 7.0f) - 13.0f / 14.0f, gy = yy * (2.0f / 7.0f) - 13.0f / 14.0f;
        float gz = 1.0f - fabsf(gx) - fabsf(gy);
        if (gz <= 0) { gx -= floorf(gx) * 2 + 1; gy -= floorf(gy) * 2 + 1; }
        float nrm = 1.79284291400159f - 0.85373472095314f * (gx * gx + gy * gy + gz * gz);
        float m = 0.6f - (xs[c] * xs[c] + ys[c] * ys[c] + zs[c] * zs[c]);
        if (m <= 0) continue;
        m *= m;
        r += m * m * nrm * (gx * xs[c] + gy * ys[c] + gz * zs[c]);
    }
    return r;                   /* o shader NAO multiplica por 42 */
}

/* O mesmo snoise_val, com a parte cara (os 4 cantos) em inteiro 16.16: so o
   inicio (onde o tempo pode ser grande) fica em ponto flutuante. No DS o float
   e por software e o snoise_val custava ~0,26 ms; os blocos do Depaz/Dylsem
   pedem 20 pontos a cada 0,1 s por tela. Diferenca para o snoise_val: ~1e-4. */
static float snoise_rapido(float x, float y, float z)
{
    const float C1 = 1.0f / 6.0f, C2 = 1.0f / 3.0f;
    float s_ = (x + y + z) * C2;
    float fi = floorf(x + s_), fj = floorf(y + s_), fk = floorf(z + s_);
    float t_ = (fi + fj + fk) * C1;
    int32_t x0 = SX_F(x - fi + t_), y0 = SX_F(y - fj + t_), z0 = SX_F(z - fk + t_);
    int i = (int)sx_mod289(fi), j = (int)sx_mod289(fj), k = (int)sx_mod289(fk);
    int i1, j1, k1, i2, j2, k2;
    if (x0 >= y0) {
        if (y0 >= z0) { i1 = 1; j1 = 0; k1 = 0; i2 = 1; j2 = 1; k2 = 0; }
        else if (x0 >= z0) { i1 = 1; j1 = 0; k1 = 0; i2 = 1; j2 = 0; k2 = 1; }
        else { i1 = 0; j1 = 0; k1 = 1; i2 = 1; j2 = 0; k2 = 1; }
    } else {
        if (y0 < z0) { i1 = 0; j1 = 0; k1 = 1; i2 = 0; j2 = 1; k2 = 1; }
        else if (x0 < z0) { i1 = 0; j1 = 1; k1 = 0; i2 = 0; j2 = 1; k2 = 1; }
        else { i1 = 0; j1 = 1; k1 = 0; i2 = 1; j2 = 1; k2 = 0; }
    }
    const int32_t c1 = 10923, c2 = 21845, c3 = 32768;            /* 1/6, 2/6, 3/6 */
    int32_t xs[4] = { x0, x0 - (i1 << 16) + c1, x0 - (i2 << 16) + c2, x0 - 65536 + c3 };
    int32_t ys[4] = { y0, y0 - (j1 << 16) + c1, y0 - (j2 << 16) + c2, y0 - 65536 + c3 };
    int32_t zs[4] = { z0, z0 - (k1 << 16) + c1, z0 - (k2 << 16) + c2, z0 - 65536 + c3 };
    int oi[4] = { 0, i1, i2, 1 }, oj[4] = { 0, j1, j2, 1 }, ok[4] = { 0, k1, k2, 1 };
    int64_t r = 0;                                                 /* 16.16 */
    for (int c = 0; c < 4; c++) {
        int32_t m = 39322 - (int32_t)(((int64_t)xs[c] * xs[c] + (int64_t)ys[c] * ys[c]
                                       + (int64_t)zs[c] * zs[c]) >> 16);   /* 0,6 - d2 */
        if (m <= 0) continue;
        int p = sx_p(sx_p(sx_p(k + ok[c]) + j + oj[c]) + i + oi[c]);
        int jj = p % 49, xx = jj / 7, yy = jj % 7;
        /* x (2/7) - 13/14 */
        int32_t gx = xx * 18725 - 60855, gy = yy * 18725 - 60855;
        int32_t gz = 65536 - (gx < 0 ? -gx : gx) - (gy < 0 ? -gy : gy);
        /* o "gz <= 0" exato, em 14 avos: nos 7 casos em que gz da zero, o
           float do DS decide pelo arredondamento - vira so com jj 34, 40, 46 */
        int g14 = 14 - abs(4 * xx - 13) - abs(4 * yy - 13);
        if (g14 < 0 || (g14 == 0 && jj >= 34)) { gx -= ((gx >> 16) * 2 + 1) << 16; gy -= ((gy >> 16) * 2 + 1) << 16; }
        int32_t g2 = (int32_t)(((int64_t)gx * gx + (int64_t)gy * gy + (int64_t)gz * gz) >> 16);
        int32_t nrm = 117496 - (int32_t)(((int64_t)55950 * g2) >> 16);
        int32_t m2 = (int32_t)(((int64_t)m * m) >> 16), m4 = (int32_t)(((int64_t)m2 * m2) >> 16);
        int32_t dot = (int32_t)(((int64_t)gx * xs[c] + (int64_t)gy * ys[c] + (int64_t)gz * zs[c]) >> 16);
        r += ((((int64_t)m4 * nrm) >> 16) * dot) >> 16;
    }
    return (float)r / 65536.0f;
}

/* ColorBoost em cor linear: matiz + dh (0..1535 = uma volta), valor - dv. */
uint16_t cb_cor(uint16_t c, int dh, int dv)
{
    int r = HR_L5[c & 31], g = HR_L5[(c >> 5) & 31], b = HR_L5[(c >> 10) & 31];
    int mx = r > g ? (r > b ? r : b) : (g > b ? g : b);
    int mn = r < g ? (r < b ? r : b) : (g < b ? g : b);
    int d = mx - mn, h = 0;
    if (d) {
        if (mx == r) h = (256 * (g - b) / d + 1536) % 1536;
        else if (mx == g) h = 512 + 256 * (b - r) / d;
        else h = 1024 + 256 * (r - g) / d;
    }
    int sv = mx ? d * 256 / mx : 0;
    h = (h + dh) % 1536;
    int v = mx - dv; if (v < 0) v = 0;
    int f = h & 255, p = v * (256 - sv) >> 8;
    int q = v * (256 - (sv * f >> 8)) >> 8, t = v * (256 - (sv * (256 - f) >> 8)) >> 8;
    switch (h >> 8) {
    case 0: r = v; g = t; b = p; break;
    case 1: r = q; g = v; b = p; break;
    case 2: r = p; g = v; b = t; break;
    case 3: r = p; g = q; b = v; break;
    case 4: r = t; g = p; b = v; break;
    default: r = v; g = p; b = q; break;
    }
    return (uint16_t)(0x8000 | (HR_S8[b] << 10) | (HR_S8[g] << 5) | HR_S8[r]);
}


/* A matiz de um anel: o hue->rgb do SinPattern, em cor linear, com o ColorBoost. */
uint16_t ef_matiz(int k, int dh, int dv)
{
    int lin[3];
    for (int c = 0; c < 3; c++) {
        /* frac(h + (1, 2/3, 1/3)) x 6 - 3, |.| - 1, saturado; h no meio do degrau */
        int hh = ((2 * k + 1) * 256 / (2 * EF_AN_N) + (3 - c) * 256 / 3) & 255;
        int x = hh * 6 - 3 * 256; if (x < 0) x = -x;
        x -= 256; if (x < 0) x = 0; if (x > 256) x = 256;
        lin[c] = x > 255 ? 255 : x;
    }
    uint16_t c15 = (uint16_t)((HR_S8[lin[2]] << 10) | (HR_S8[lin[1]] << 5) | HR_S8[lin[0]]);
    return cb_cor(c15, dh, dv);
}

/* O ruido do SinPattern numa grade de 16 px, na regiao r da tela original;
   t em segundos (z = t x 0,1). id: qual campo (um por tela). */
/* D = 1 s: o ruido anda devagar (z = t x 0,1) e cada ponto custa 0,26 ms no DS */
static ef_campo_t an_campo[2] = { { .D = 1.0f }, { .D = 1.0f } };
static ef_regiao_t an_reg[2];
static int32_t an_cru[2][CMY][CMX];
static void an_no(int gx, int gy, float t, const void *ctx, int32_t out[2])
{
    const ef_regiao_t *r = ctx;
    /* (uv - 0,5) x _Resolution x _Scale(1) x 0,001; v cresce para cima */
    float u = r->u0 + r->uw * (gx * 16) / 256.0f;
    float v = 1.0f - (r->v0 + r->vh * (gy * 16) / 192.0f);
    float x = (u - 0.5f) * (EF_RES_W * 0.001f), y = (v - 0.5f) * (EF_RES_H * 0.001f);
    out[0] = (int32_t)(snoise_val(x, y, t * 0.1f) * (420.0f * EF_AN_N * 256.0f));
    out[1] = 0;
}
void ef_aneis_grade(int id, int32_t h[EF_AN_GY][EF_AN_GX], const ef_regiao_t *r, float t)
{
    if (memcmp(r, &an_reg[id], sizeof *r)) { an_reg[id] = *r; an_campo[id].ok = 0; }
    ef_campo(&an_campo[id], EF_AN_GX, EF_AN_GY, an_no, &an_reg[id], t, an_cru);
    memcpy(h, an_cru[0], sizeof(int32_t) * EF_AN_GY * EF_AN_GX);
}

/* O Inverse do Psyche numa cor (a mesma conta do ps_tabela): o valor
   invertido com a matiz original, ao quadrado, misturado pelo peso. E ele que
   faz o preto virar cinza medio no Rainbow Girl (a 0,22: ~130). */
/* (O alvo invertido de cada cor nao depende do peso: guardado numa tabelinha
   por cor. O Rainbow sorteia o peso a cada quadro e repinta as paletas todo
   quadro - as 4 divisoes por cor, por software, pesavam na volta.) */
static uint16_t pi_chave[512];
static uint8_t pi_alvo[512][3];
uint16_t ef_psy_inv(uint16_t p, int w8)
{
    p &= 0x7FFF;
    int c[3] = { HR_L5[p & 31], HR_L5[(p >> 5) & 31], HR_L5[(p >> 10) & 31] };
    unsigned hi = ((unsigned)p * 40503u >> 7) & 511;
    if (pi_chave[hi] != (uint16_t)(p | 0x8000)) {
        int M = c[0] > c[1] ? (c[0] > c[2] ? c[0] : c[2]) : (c[1] > c[2] ? c[1] : c[2]);
        int m = c[0] < c[1] ? (c[0] < c[2] ? c[0] : c[2]) : (c[1] < c[2] ? c[1] : c[2]);
        int v = 255 - m;
        int s = v > 0 ? (M - m) * 256 / v : 0;
        for (int k = 0; k < 3; k++) {
            int h = M > m ? (c[k] - m) * 256 / (M - m) : 0;
            int r = v * (256 + (s * (h - 256) >> 8)) >> 8;
            r = r * r / 255;
            pi_alvo[hi][k] = (uint8_t)(r < 0 ? 0 : r > 255 ? 255 : r);
        }
        pi_chave[hi] = (uint16_t)(p | 0x8000);
    }
    int o[3];
    for (int k = 0; k < 3; k++) {
        int r = pi_alvo[hi][k];
        int x = c[k] + ((r - c[k]) * w8 >> 8);
        o[k] = HR_S8[x < 0 ? 0 : x > 255 ? 255 : x];
    }
    return (uint16_t)(0x8000 | (o[2] << 10) | (o[1] << 5) | o[0]);
}

/* O Psyche fraco do Rainbow Girl (peso 0,2..0,25). Nesse peso o que se ve e o
   overlay dos aneis do SinPattern: forte no cinza do meio, quase nada no
   claro - e por isso uma camada por transparencia nao serve (lavava a arte).
   A conta e a do shader (overlay em cor linear, vezes o peso), numa tabela
   cor x matiz por quadro. A saida e de meia resolucao, entao so vale onde a
   tela e lisa (o bloco 2x2 de uma cor so): no resto - texto, contornos - o
   pixel fica transparente e a tela de 8 bits aparece nitida por baixo. */
static uint16_t an16_t[2][EF_AN_N][256];
/* h: a grade da matiz (EF_AN_GY linhas de nx nos, um a cada 1 << gs px em x
   e 16 px em y) */
// A tabela cor x matiz so muda com a paleta ou o peso: refeita a cada tela
// ela pesava em toda primeira faixa (o Kakusei na mesa do My Religion). O
// Rainbow sorteia o peso a cada quadro, entao ela e refeita sempre: o t16_tick
// a pede em quatro partes de 64 cores (ef_aneis16_etapa), cada uma no lugar
// de uma faixa, e a primeira faixa nao estoura mais o quadro.
static uint32_t an16_chave[2] = { 0xFFFFFFFFu, 0xFFFFFFFFu }, an16_nova[2];
static int an16_pronto[2];
static uint32_t an16_chave_de(const uint16_t *pal, int w)
{
    uint32_t chave = (uint32_t)(w * 256 / 1000) * 2654435761u;
    for (int i = 0; i < 256; i++) chave = (chave ^ pal[i]) * 16777619u;
    return chave;
}
static void an16_tabela(int id, const uint16_t *pal, int w, int i0, int i1)
{
    uint16_t (*T)[256] = an16_t[id];
    {
        int w8 = w * 256 / 1000;
        int ring[EF_AN_N][3];
        for (int k = 0; k < EF_AN_N; k++) {
            uint16_t c = ef_matiz(k, 0, 0);
            ring[k][0] = HR_L5[c & 31]; ring[k][1] = HR_L5[(c >> 5) & 31]; ring[k][2] = HR_L5[(c >> 10) & 31];
        }
        for (int i = i0; i < i1; i++) {
            uint16_t p = pal[i];
            int cc3[3] = { HR_L5[p & 31], HR_L5[(p >> 5) & 31], HR_L5[(p >> 10) & 31] };
            for (int k = 0; k < EF_AN_N; k++) {
                int o[3];
                for (int ch = 0; ch < 3; ch++) {
                    int cc = cc3[ch], rc = ring[k][ch];
                    int ov = cc < 128 ? (cc * rc * 514) >> 16 : 255 - (((255 - cc) * (255 - rc) * 514) >> 16);
                    int v = cc + ((ov - cc) * w8 >> 8);
                    o[ch] = HR_S8[v < 0 ? 0 : v > 255 ? 255 : v];
                }
                T[k][i] = (uint16_t)(0x8000 | (o[2] << 10) | (o[1] << 5) | o[0]);
            }
        }
    }
}
void ef_aneis16_etapa(int id, const uint16_t *pal, int w, int e)
{
    if (e == 0) {
        an16_pronto[id] = 0;
        an16_nova[id] = an16_chave_de(pal, w);
        if (an16_nova[id] == an16_chave[id]) { an16_pronto[id] = 1; return; }
        an16_chave[id] = 0xFFFFFFFFu;            /* (pela metade: nao vale) */
    }
    if (an16_pronto[id]) return;
    an16_tabela(id, pal, w, e * 64, e * 64 + 64);
    if (e == 3) { an16_chave[id] = an16_nova[id]; an16_pronto[id] = 1; }
}
void ef_aneis16(int id, uint16_t *dst, const int32_t *h, int nx, int gs, const uint8_t *src,
                const uint16_t *pal, int w, int ya, int yb)
{
    uint16_t (*T)[256] = an16_t[id];
    static uint16_t puro[EF_AN_N];     /* src NULL: so os aneis, sem a imagem */
    if (!src && !puro[0]) for (int k = 0; k < EF_AN_N; k++) puro[k] = ef_matiz(k, 0, 0) | 0x8000;
    if (ya == 0 && src) {
        if (an16_pronto[id]) an16_pronto[id] = 0;      /* as etapas ja fizeram */
        else {
            uint32_t chave = an16_chave_de(pal, w);
            if (chave != an16_chave[id]) { an16_tabela(id, pal, w, 0, 256); an16_chave[id] = chave; }
        }
    }
    int32_t lin[KK_GX > EF_AN_GX ? KK_GX : EF_AN_GX];
    int msk = (1 << gs) - 1;
    for (int yo = ya; yo < yb; yo++) {
        int y = yo * 2, g0 = y >> 4, fy = y & 15;
        if (g0 >= EF_AN_GY - 1) { g0 = EF_AN_GY - 2; fy = 16; }
        const int32_t *ha = h + g0 * nx, *hb = ha + nx;
        for (int gx = 0; gx < nx; gx++)
            lin[gx] = ha[gx] + (((hb[gx] - ha[gx]) * fy) >> 4);
        uint16_t *d = dst + yo * 128;
        if (!src) {
            for (int xo = 0; xo < 128; xo++) {
                int x = xo * 2, g = x >> gs, fx = x & msk;
                int hv = lin[g] + (((lin[g + 1] - lin[g]) * fx) >> gs);
                d[xo] = puro[(hv >> 8) & (EF_AN_N - 1)];
            }
            continue;
        }
        const uint8_t *s0 = src + y * 256, *s1 = s0 + 256;
        for (int xo = 0; xo < 128; xo++) {
            int x = xo * 2;
            uint8_t c = s0[x];
            if (s0[x + 1] != c || s1[x] != c || s1[x + 1] != c) { d[xo] = 0; continue; }
            int g = x >> gs, fx = x & msk;
            int hv = lin[g] + (((lin[g + 1] - lin[g]) * fx) >> gs);
            d[xo] = T[(hv >> 8) & (EF_AN_N - 1)][c];
        }
    }
}

/* O SinPattern do Kakusei: escala (10, 1) - o ruido anda dez vezes mais
   depressa em x, e os aneis viram listras finas em pe (o "veio de madeira"
   do JINE no video, as linhas onduladas na mesa). A grade de 16 px nao pega
   isso: aqui ela tem um no a cada 8 px em x. Tres quadros-chave por tela,
   1 s entre eles, cada um calculado aos poucos (~13 nos por quadro). */
typedef struct { float ta; int ok, crow; int32_t g[3][EF_AN_GY][KK_GX]; } kk_campo_t;
static kk_campo_t kkc[2];
static void kk_linha(int32_t *o, int gy, float t, const ef_regiao_t *r)
{
    float v = 1.0f - (r->v0 + r->vh * (gy * 16) / 192.0f);
    float y = (v - 0.5f) * (EF_RES_H * 0.001f);
    for (int gx = 0; gx < KK_GX; gx++) {
        float u = r->u0 + r->uw * (gx * 8) / 256.0f;
        float x = (u - 0.5f) * (EF_RES_W * 0.001f) * 10.0f;
        o[gx] = (int32_t)(snoise_val(x, y, t * 0.1f) * (420.0f * EF_AN_N * 256.0f));
    }
}
void ef_kakusei_grade(int id, int32_t h[EF_AN_GY][KK_GX], const ef_regiao_t *r, float t)
{
    kk_campo_t *c = &kkc[id];
    // Os quadros-chave do ruido a cada 4 s (eram 1 s), com a mesma interpolacao
    // entre eles. O ruido e simplex em ponto flutuante (sem FPU no DS): com 1 s
    // a grade ficava para tras, caia no recalculo inteiro (858 pontos de uma vez)
    // e o jogo andava a ~10 quadros/s na mesa do Welcome To My Religion.
    const float D = 4.0f;
    if (!c->ok || t < c->ta - 0.001f || t > c->ta + 3 * D) {
        for (int gy = 0; gy < EF_AN_GY; gy++) {
            kk_linha(c->g[0][gy], gy, t, r);
            kk_linha(c->g[1][gy], gy, t + D, r);
        }
        c->ta = t; c->crow = 0; c->ok = 1;
    }
    while (t >= c->ta + D) {
        while (c->crow < EF_AN_GY) { kk_linha(c->g[2][c->crow], c->crow, c->ta + 2 * D, r); c->crow++; }
        memcpy(c->g[0], c->g[1], sizeof c->g[0]);
        memcpy(c->g[1], c->g[2], sizeof c->g[0]);
        c->ta += D; c->crow = 0;
    }
    float u = (t - c->ta) / D;
    int quer = (int)(u * EF_AN_GY) + 1;
    if (quer > EF_AN_GY) quer = EF_AN_GY;
    while (c->crow < quer) { kk_linha(c->g[2][c->crow], c->crow, c->ta + 2 * D, r); c->crow++; }
    int ui = (int)(u * 256);
    for (int gy = 0; gy < EF_AN_GY; gy++)
        for (int gx = 0; gx < KK_GX; gx++) {
            int32_t a = c->g[0][gy][gx], b = c->g[1][gy][gx];
            h[gy][gx] = a + (int32_t)(((int64_t)(b - a) * ui) >> 8);
        }
}

static const uint8_t AN_BAYER[16] = { 0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5 };

/* Uma tela de aneis, em blocos de 2x2, em dst (linear 256x192, ou no arranjo
   de doze sprites 64x64 de 256 cores se sprite). src e a tela por baixo,
   lida pelo afim af = {pa, pb, pc, pd, x0, y0} (NULL: no mesmo lugar); cov e a
   cobertura 0..16 de cada cor dela; mapa, o indice de cada matiz. dst e a
   VRAM: so escritas de 16 bits. */
void ef_aneis_tela(const int32_t h[EF_AN_GY][EF_AN_GX], uint16_t *dst, int sprite,
                   const uint8_t *src, const uint8_t *cov, const uint8_t *mapa, const int *af)
{
    int32_t lin[EF_AN_GX];
    int pa = 256, pb = 0, pc = 0, pd = 256, x0 = 0, y0 = 0;
    if (af) { pa = af[0]; pb = af[1]; pc = af[2]; pd = af[3]; x0 = af[4]; y0 = af[5]; }
    for (int y = 0; y < 192; y += 2) {
        int g0 = y >> 4, fy = y & 15;
        if (g0 >= EF_AN_GY - 1) { g0 = EF_AN_GY - 2; fy = 16; }
        for (int gx = 0; gx < EF_AN_GX; gx++)
            lin[gx] = h[g0][gx] + (((h[g0 + 1][gx] - h[g0][gx]) * fy) >> 4);
        const uint8_t *bay = AN_BAYER + (((y >> 1) & 3) << 2);
        int tx = x0 + pb * y, ty = y0 + pd * y;
        for (int x = 0; x < 256; x += 2, tx += 2 * pa, ty += 2 * pc) {
            int g = x >> 4, fx = x & 15;
            int hv = lin[g] + (((lin[g + 1] - lin[g]) * fx) >> 4);
            int ix, iy;
            if (af) { ix = tx >> 8; iy = ty >> 8; } else { ix = x; iy = y; }
            int v = 0;
            if (ix >= 0 && ix < 256 && iy >= 0 && iy < 192 &&
                bay[(x >> 1) & 3] < cov[src[iy * 256 + ix]])
                v = mapa[(hv >> 8) & (EF_AN_N - 1)];
            uint16_t vv = (uint16_t)(v | (v << 8));
            if (!sprite) {
                uint16_t *d = dst + ((y * 256 + x) >> 1);
                d[0] = vv; d[128] = vv;
            } else {
                int sp = (x >> 6) + (y >> 6) * 4, px = x & 63, py = y & 63;
                int off = sp * 4096 + ((px >> 3) + (py >> 3) * 8) * 64 + (py & 7) * 8 + (px & 7);
                dst[off >> 1] = vv; dst[(off + 8) >> 1] = vv;
            }
        }
    }
}

/* O peso do GoCrazy c quadros depois do clique (0..1000): DOTween 0 -> 1 em
   1,2 s com Ease.InExpo (quase nada, e tudo no fim), e o ResetShaderCalmly,
   1 -> 0 em 16 s, linear. Medido no Scenario_horror_day4_day_hakkyoed. */
int ef_peso_gocrazy(int c)
{
    if (c <= 0) return 0;
    if (c < 72) return (int)(1000.0f * powf(2.0f, 10.0f * (c / 72.0f - 1.0f)));
    if (c < 72 + 960) return 1000 - 1000 * (c - 72) / 960;
    return 0;
}

/* ------------------------------------------------------------------------
   O GoCrazy INTEIRO (o perfil hakkyou), em cor direta (16 bits por pixel),
   na ordem em que o jogo roda os passes (NgoPostEffectPassSetting):
     SinPattern 0,553 -> RgbBlockNoise 0,39 -> ColorBoost (+0,23 / -0,52)
     -> FullSpectrumHorizontalShift 0,09
   e a ChromaticAberration 1 do URP na leitura. Tudo vezes o peso w.

   O FullSpectrumHorizontalShift (um compute shader, CS_FullSpectrum...asm) e
   o que mais aparece: a imagem e reduzida na horizontal para 16/I colunas
   (I = 0,09 x w: ~177 numa tela de 1920) e cada coluna vira a soma de 16
   vizinhas (-7..+8), cada uma tingida de uma cor do arco-iris (matiz i/16),
   x 0,125. Um arrasto colorido de 9% da tela - nao ha zoom no GoCrazy; o que
   parecia zoom e esse arrasto alargando as janelas.

   Como o arrasto ja joga a imagem para baixa resolucao, o resto (anel, bloco,
   cor) e feito so nas colunas reduzidas: e o que deixa caber no DS. O
   ColorBoost vai na paleta e nas matizes dos aneis antes da mistura (no jogo
   e depois; a diferenca e pequena e poupa um HSV por pixel). */
/* (Na DTCM nao ganhava quase nada e tirava metade da pilha do jogo, que mora
   nela.) As colunas tem 8 de margem de cada lado (a borda repetida), para o
   arrasto nao precisar testar limite. */
static uint8_t gc_lin[256][3];
static int16_t gc_lo[3][256 + 16];
static int16_t gc_sm[256][3];
static int16_t gc_hue[3][16];               /* x 32 = x 0,125 x 256 */

static uint32_t gc_hash(uint32_t x)
{
    x ^= x >> 16; x *= 0x7feb352dU; x ^= x >> 15; x *= 0x846ca68bU; x ^= x >> 16;
    return x;
}

/* O laco quente vai na ITCM, em ARM: rodando em Thumb da RAM principal, o
   quadro custava ~200 ms. Tudo em 32 bits inteiros (o DS nao tem ponto
   flutuante nem multiplicacao de 64 bits rapida). */
typedef struct {
    int WL, alfa, limiar, caq, kx, ky;
    uint32_t semente;
    int off[16];
    /* o arrasto como soma de caixas: (o0, o1, peso) por canal */
    int nb[3];
    int8_t bo0[3][16], bo1[3][16];
    int16_t bd[3][16];
    int16_t col_x[256], col_cx[256];
    uint16_t col_bx[256];
    uint8_t ring[EF_AN_N][3];
} gc_par_t;
static gc_par_t gc_p;
static int32_t gc_P[256 + 24];

ITCM_CODE ARM_CODE __attribute__((noinline)) static void gc_linha(uint16_t *d, const uint8_t *src, int y, int cyq, uint32_t by,
                                       const int32_t *hl)
{
    const gc_par_t *P = &gc_p;
    const int WL = P->WL;
    uint32_t t0 = cpuGetTiming();
    /* 1) as colunas reduzidas: leitura (com a aberracao), anel, bloco */
    uint32_t bx_ant = 0xFFFFFFFF; int preto = 0;
    int cy2 = (cyq * cyq) >> 12;
    for (int j = 0; j < WL; j++) {
        int x = P->col_x[j], cx = P->col_cx[j];
        int d2 = (((cx * cx) >> 12) + cy2) * P->caq >> 12;          /* Q12 */
        int ddx = -(((cx * d2) >> 12) * P->kx >> 12);                 /* px x 256 */
        int ddy = -(((cyq * d2) >> 12) * P->ky >> 12);
        int s0, s1, s2;
        {
            int sx = x, sy = y;
            s0 = gc_lin[src[sy * 256 + sx]][0];
            sx = x + (ddx >> 8); sy = y + (ddy >> 8);
            if (sx < 0) sx = 0; else if (sx > 255) sx = 255;
            if (sy < 0) sy = 0; else if (sy > 191) sy = 191;
            s1 = gc_lin[src[sy * 256 + sx]][1];
            sx = x + ((2 * ddx) >> 8); sy = y + ((2 * ddy) >> 8);
            if (sx < 0) sx = 0; else if (sx > 255) sx = 255;
            if (sy < 0) sy = 0; else if (sy > 191) sy = 191;
            s2 = gc_lin[src[sy * 256 + sx]][2];
        }
        int g = x >> 4;
        int hv = hl[g] + (((hl[g + 1] - hl[g]) * (x & 15)) >> 4);
        const uint8_t *rc = P->ring[(hv >> 8) & (EF_AN_N - 1)];
        int a = P->alfa, ov;
        ov = s0 < 128 ? (s0 * rc[0] * 514) >> 16 : 255 - (((255 - s0) * (255 - rc[0]) * 514) >> 16);
        s0 += (a * (ov - s0)) >> 8;
        ov = s1 < 128 ? (s1 * rc[1] * 514) >> 16 : 255 - (((255 - s1) * (255 - rc[1]) * 514) >> 16);
        s1 += (a * (ov - s1)) >> 8;
        ov = s2 < 128 ? (s2 * rc[2] * 514) >> 16 : 255 - (((255 - s2) * (255 - rc[2]) * 514) >> 16);
        s2 += (a * (ov - s2)) >> 8;
        if (P->limiar > 0) {
            uint32_t bx = P->col_bx[j];
            if (bx != bx_ant) {
                bx_ant = bx;
                preto = (int)(gc_hash(bx * 73856093U ^ by * 19349663U ^ P->semente * 83492791U) & 0xFFFF) < P->limiar;
            }
            if (preto) s0 = s1 = s2 = 0;
        }
        gc_lo[0][8 + j] = (int16_t)s0; gc_lo[1][8 + j] = (int16_t)s1; gc_lo[2][8 + j] = (int16_t)s2;
    }
    for (int c = 0; c < 3; c++)
        for (int k = 0; k < 8; k++) { gc_lo[c][k] = gc_lo[c][8]; gc_lo[c][8 + WL + k] = gc_lo[c][8 + WL - 1]; }
    uint32_t t1 = cpuGetTiming();
    /* 2) o arrasto colorido. As 16 vizinhas tingidas (x 0,125) somadas tap a
       tap eram 48 multiplicacoes por coluna - 400 ms por quadro. O peso de
       cada canal e um trapezio; escrito como duas caixas sobrepostas (mesma
       area), cada caixa sai de uma soma acumulada com duas leituras. */
    for (int c = 0; c < 3; c++) {
        const int16_t *lo = gc_lo[c];
        int32_t *Pp = gc_P;
        Pp[0] = 0;
        for (int k = 0; k < WL + 16; k++) Pp[k + 1] = Pp[k] + lo[k];
        const int nb = P->nb[c];
        const int8_t *o0 = P->bo0[c], *o1 = P->bo1[c];
        const int16_t *bd = P->bd[c];
        for (int j = 0; j < WL; j++) {
            int acc = 0;
            for (int q = 0; q < nb; q++) acc += bd[q] * (Pp[j + 9 + o1[q]] - Pp[j + 8 + o0[q]]);
            acc >>= 8;
            gc_sm[j][c] = (int16_t)(acc > 255 ? 255 : acc);
        }
    }
    uint32_t t2 = cpuGetTiming();
    /* 3) para as 128 colunas da saida, interpolando (o Blit bilinear); o
       hardware amplia de 128 para 256 */
    int passo = (WL << 16) / EF_GC_W, p = (passo >> 1) - 32768;     /* x 65536 */
    for (int x = 0; x < EF_GC_W; x++, p += passo) {
        int j0 = p >> 16, f = (p >> 8) & 255;
        if (p < 0) { j0 = 0; f = 0; }
        int j1 = j0 + 1 < WL ? j0 + 1 : WL - 1;
        int rr = gc_sm[j0][0] + (((gc_sm[j1][0] - gc_sm[j0][0]) * f) >> 8);
        int gg = gc_sm[j0][1] + (((gc_sm[j1][1] - gc_sm[j0][1]) * f) >> 8);
        int bb = gc_sm[j0][2] + (((gc_sm[j1][2] - gc_sm[j0][2]) * f) >> 8);
        d[x] = (uint16_t)(0x8000 | (HR_S8[bb] << 10) | (HR_S8[gg] << 5) | HR_S8[rr]);
    }
    uint32_t t3 = cpuGetTiming();
    ef_perfil[0] += t1 - t0; ef_perfil[1] += t2 - t1; ef_perfil[2] += t3 - t2;
}

void ef_gocrazy16(uint16_t *dst, const uint8_t *src, const uint16_t *pal, int w, float t,
                  const ef_regiao_t *r, const int32_t h[EF_AN_GY][EF_AN_GX], int ya, int yb)
{
    gc_par_t *P = &gc_p;
    float wf = w / 1000.0f;
    int dh = 353 * w / 1000, dv = 133 * w / 1000;
    for (int i = 0; i < 256; i++) {
        uint16_t c = cb_cor(pal[i], dh, dv);
        gc_lin[i][0] = HR_L5[c & 31]; gc_lin[i][1] = HR_L5[(c >> 5) & 31]; gc_lin[i][2] = HR_L5[(c >> 10) & 31];
    }
    for (int k = 0; k < EF_AN_N; k++) {
        uint16_t c = ef_matiz(k, dh, dv);
        P->ring[k][0] = HR_L5[c & 31]; P->ring[k][1] = HR_L5[(c >> 5) & 31]; P->ring[k][2] = HR_L5[(c >> 10) & 31];
    }
    static int hue_ok = 0;
    if (!hue_ok) {
        for (int i = 0; i < 16; i++)
            for (int c = 0; c < 3; c++) {
                float f = i / 16.0f + (3 - c) / 3.0f; f -= floorf(f);
                float v = fabsf(f * 6 - 3) - 1; if (v < 0) v = 0; if (v > 1) v = 1;
                gc_hue[c][i] = (int16_t)(v * 32 + 0.5f);
            }
        hue_ok = 1;
    }
    P->alfa = 553 * w / 1000 * 256 / 1000;            /* SinPattern x w, em /256 */
    /* o arrasto: largura de uma coluna reduzida em px do DS */
    float I = 0.09f * wf;
    float col = I / 16.0f / r->uw * 256.0f;
    /* nunca mais colunas que a saida (128, de 2 px): com a coluna reduzida
       menor que isso, os taps ficam a fracao de coluna, como o sample_scale do
       original faz com o pixel */
    int WL = col > 2.0f ? (int)(256.0f / col) : EF_GC_W;
    if (WL < 8) WL = 8;
    P->WL = WL;
    float passo = col > 2.0f ? 1.0f : col / 2.0f;    /* o sample_scale */
    for (int i = 0; i < 16; i++) P->off[i] = (int)((i - 7) * passo);   /* ftoi: trunca */
    /* o nucleo de cada canal (os taps que caem no mesmo deslocamento somam) em
       caixas: niveis de 16 em 16, cada nivel com o peso 16, contado a partir
       de 8 (assim a area bate com a do trapezio) */
    for (int c = 0; c < 3; c++) {
        int K[16] = { 0 }, mx = 0;
        for (int i = 0; i < 16; i++) K[P->off[i] + 7] += gc_hue[c][i];
        for (int o = 0; o < 16; o++) if (K[o] > mx) mx = K[o];
        int n = 0;
        for (int thr = 8; thr <= mx && n < 16; thr += 16) {
            for (int o = 0; o < 16 && n < 16; o++) {
                if (K[o] < thr || (o > 0 && K[o - 1] >= thr)) continue;
                int e = o;
                while (e + 1 < 16 && K[e + 1] >= thr) e++;
                int q;                        /* a mesma caixa num nivel acima: soma o peso */
                for (q = 0; q < n; q++) if (P->bo0[c][q] == o - 7 && P->bo1[c][q] == e - 7) break;
                if (q < n) P->bd[c][q] += 16;
                else { P->bo0[c][n] = (int8_t)(o - 7); P->bo1[c][n] = (int8_t)(e - 7); P->bd[c][n] = 16; n++; }
            }
        }
        P->nb[c] = n;
    }
    for (int j = 0; j < WL; j++) {
        float xf = (j + 0.5f) * 256.0f / WL;
        float u = r->u0 + r->uw * xf / 256.0f;
        P->col_x[j] = (int16_t)xf;
        P->col_cx[j] = (int16_t)((2 * u - 1) * 4096);            /* Q12 */
        P->col_bx[j] = (uint16_t)(u * (EF_RES_W / 32.0f));       /* bloco de 32 px */
    }
    P->limiar = (int)((2 * 0.39f * wf - 0.5f) * 65536);      /* (rnd + 0,5)/2 <= I */
    P->semente = (uint32_t)(t * 60.0f);
    P->caq = (int)(0.05f * wf * 4096);                        /* ChromaticAberration x 0,05 */
    /* px do DS por uv, /3 (as tres leituras), em Q8 */
    P->kx = (int)(256.0f / r->uw / 3.0f * 256); P->ky = (int)(192.0f / r->vh / 3.0f * 256);
    /* meia resolucao: 128 x 96 (o arrasto ja tira a definicao na horizontal;
       na vertical, linhas de 2 px). Uma linha a cada duas da origem. */
    int32_t hl[EF_AN_GX];
    if (ya < 0) ya = 0;
    if (yb > EF_GC_H) yb = EF_GC_H;
    for (int y2 = ya; y2 < yb; y2++) {
        int y = 2 * y2 + 1;
        int g0 = y >> 4, fy = y & 15;
        if (g0 >= EF_AN_GY - 1) { g0 = EF_AN_GY - 2; fy = 16; }
        float v = r->v0 + r->vh * (y + 0.5f) / 192.0f;
        for (int g = 0; g < EF_AN_GX; g++) hl[g] = h[g0][g] + (((h[g0 + 1][g] - h[g0][g]) * fy) >> 4);
        gc_linha(dst + y2 * EF_GC_W, src, y, (int)((2 * v - 1) * 4096), (uint32_t)(v * (EF_RES_H / 32.0f)), hl);
    }
}

/* ------------------------------------------------------------------------
   As overdoses de remedio (EffectType.OD, OD2), pela conta do jogo.
   Perfis (fontes/efeitos/volumes2.txt):
     OD  (Depaz):  CrtBlur 0,267 (3x3) - RgbBlockNoise 0,163 (bloco 30,
                   sat 0,654, luz 1) - HorizontalBlockNoise 0,475 (bloco 40) -
                   HorizontalNoise 0,173 - RgbBlockShift 0,059 - ColorBoost
                   (sat -0,14, brilho +0,16) - MotionBlur (sem camera andando,
                   nao faz nada)
     OD2 (Dylsem): CrtBlur 1 (3x3) - RgbBlockNoise 0,32 - HorizontalNoise
                   0,173 - RgbBlockShift 0,14 (bloco 5) - ColorBoost igual
   Tudo vezes o peso (Action_Okusuri...Overdose: InExpo 1,2 s, 2,2 s parado,
   ResetShaderCalmly de 16 s).

   No DS:
   - o CrtBlur 3x3 e um padrao de faixas R/G/B de 1 px do original, menor que
     um pixel do DS: na media, cada canal fica com 1/3 da cor da celula, e 80%
     (a linha apagada da TV). Vira um fator na paleta, como o ColorBoost;
   - o HorizontalNoise (cada linha da tela para o lado, ao acaso) e o
     HorizontalBlockNoise (faixas de 40 px) sao o deslocamento de cada linha:
     no DS, o registrador do fundo trocado a cada linha pelo DMA de HBlank (o
     HorizontalNoise pela media das linhas do original que a do DS cobre);
   - o que as faixas puxam para dentro pela borda e, no original, a paisagem
     das laterais (cinza-escuro depois do efeito): no DS, a cor de fundo;
   - os blocos do RgbBlockNoise sao desenhados com 16 cores reservadas. */

/* O peso de uma overdose c quadros depois de o shader ligar (0..1000). */
int ef_peso_dose(int c)
{
    if (c <= 0) return 0;
    if (c < 72) return (int)(1000.0f * powf(2.0f, 10.0f * (c / 72.0f - 1.0f)));
    if (c < 72 + 132) return 1000;
    if (c < 72 + 132 + 960) return 1000 - 1000 * (c - 72 - 132) / 960;
    return 0;
}

/* Cor em linear: x m/256 (o CrtBlur), depois HSV + (ds/256 de saturacao,
   dv/255 de brilho), com sinal - o ColorBoost geral. */
uint16_t ef_cor_hsv(uint16_t c, int m, int dh, int ds, int dv)
{
    int r = HR_L5[c & 31] * m >> 8, g = HR_L5[(c >> 5) & 31] * m >> 8, b = HR_L5[(c >> 10) & 31] * m >> 8;
    int mx = r > g ? (r > b ? r : b) : (g > b ? g : b);
    int mn = r < g ? (r < b ? r : b) : (g < b ? g : b);
    int d = mx - mn, h = 0;
    if (d) {
        if (mx == r) h = (256 * (g - b) / d + 1536) % 1536;
        else if (mx == g) h = 512 + 256 * (b - r) / d;
        else h = 1024 + 256 * (r - g) / d;
    }
    int sv = mx ? d * 256 / mx : 0;
    h = ((h + dh) % 1536 + 1536) % 1536;
    sv += ds; if (sv < 0) sv = 0; if (sv > 256) sv = 256;
    int v = mx + dv; if (v < 0) v = 0; if (v > 255) v = 255;
    int f = h & 255, p = v * (256 - sv) >> 8;
    int q = v * (256 - (sv * f >> 8)) >> 8, t = v * (256 - (sv * (256 - f) >> 8)) >> 8;
    switch (h >> 8) {
    case 0: r = v; g = t; b = p; break;
    case 1: r = q; g = v; b = p; break;
    case 2: r = p; g = v; b = t; break;
    case 3: r = p; g = q; b = v; break;
    case 4: r = t; g = p; b = v; break;
    default: r = v; g = p; b = q; break;
    }
    return (uint16_t)(0x8000 | (HR_S8[b] << 10) | (HR_S8[g] << 5) | HR_S8[r]);
}

/* rand(co) do shader (frac(sin(dot(co, (12.9898, 78.233))) x 43758.5453)) nao
   vale a pena imitar bit a bit - e ruido; um hash inteiro faz o mesmo papel. */
static uint32_t od_hash(uint32_t a, uint32_t b, uint32_t c)
{
    uint32_t x = a * 73856093U ^ b * 19349663U ^ c * 83492791U;
    x ^= x >> 16; x *= 0x7feb352dU; x ^= x >> 15; x *= 0x846ca68bU; x ^= x >> 16;
    return x;
}

/* O deslocamento de cada linha do DS (px x 256), para o DMA de HBlank:
   HorizontalBlockNoise (faixas de `bloco` px do original, ate +-I x 0,1 da
   largura) + HorizontalNoise (cada linha do original, ate +-I x 0,05). Um
   sorteio novo por quadro, como o _Time do shader. */
void ef_linhas_od(int32_t *dx, int alt, uint32_t quadro, const ef_regiao_t *r,
                  float hbn, int bloco, float hn)
{
    /* Tudo em inteiro por linha: em ponto flutuante (por software no DS) esta
       conta sozinha levava ~18% do tempo do jogo com o Depaz/Dylsem no ar. As
       constantes saem uma vez em float; o resultado e o mesmo de antes (+-1). */
    float kx = 256.0f * 256.0f / r->uw;            /* uv -> px x 256 */
    /* a linha do original em 16.16: A + P*y (o centro da linha DS e +P/2) */
    int32_t A = (int32_t)(r->v0 * EF_RES_H * 65536.0f);
    int32_t P = (int32_t)(r->vh * EF_RES_H * 65536.0f / alt);
    /* (h - 32768) x K >> 16 = o deslocamento em px x 256 */
    int32_t K1 = hbn > 0 ? (int32_t)(hbn * 0.1f * kx / 32768.0f * 65536.0f) : 0;
    int32_t K2 = hn > 0 ? (int32_t)(hn * 0.05f * kx / 32768.0f * 65536.0f) : 0;
    int32_t bl16 = bloco << 16;
    for (int y = 0; y < alt; y++) {
        int32_t o = 0;
        int32_t a = A + P * y;
        if (K1) {
            uint32_t by = (uint32_t)((a + P / 2) / bl16);
            int32_t h = (int32_t)(od_hash(by, quadro, 7) & 0xFFFF) - 32768;
            o += (int32_t)(((int64_t)h * K1) >> 16);
        }
        if (K2) {
            /* cada linha do ORIGINAL anda por conta propria; uma linha do DS
               cobre varias delas, e o que se ve e a media (um borrao leve), nao
               a linha inteira pulando - isso era a estatica do Dylsem */
            int la = a >> 16, lb = (a + P) >> 16;
            if (lb <= la) lb = la + 1;
            int32_t m = 0;
            for (int ly = la; ly < lb; ly++)
                m += (int32_t)(od_hash((uint32_t)ly, quadro, 11) & 0xFFFF) - 32768;
            o += (int32_t)(((int64_t)(m / (lb - la)) * K2) >> 16);
        }
        dx[y] = o;
    }
}

/* Os blocos do RgbBlockNoise: um bloco de `bloco` px do original acende quando
   (n x 8,4 + rnd + 0,5) / 2 <= I, com n o simplex em (2 x uv do bloco,
   0,8 x t) e rnd novo a cada quadro; a cor e luz x (1 + sat x (matiz - 1)),
   com a matiz tambem sorteada - e o indice 240 + matiz/16. Desenha em dst
   (256 x alt, 8 bits). Devolve quantos acendeu. */
static void od_no(int gx, int gy, float t, const void *ctx, int32_t out[2])
{
    const ef_regiao_t *r = ctx;
    /* grade de 5x4: o ruido muda inteiro a cada ~4 quadros (z = 16 t), e cada
       ponto custa 0,26 ms no DS - a 9x7 comia 1/3 do processador por tela */
    float u = r->u0 + r->uw * gx / 4.0f, v = 1.0f - (r->v0 + r->vh * gy / 3.0f);
    out[0] = (int32_t)(snoise_rapido(2 * u, 2 * v, 16.0f * t) * 65536.0f);
    out[1] = 0;
}
int ef_blocos_od(int id, uint8_t *dst, int alt, float t, uint32_t quadro, const ef_regiao_t *r,
                 float I, int bloco, const uint8_t *mapa)
{
    ef_usa(id, EF_T_OD);
    if (memcmp(r, &dzm->reg, sizeof *r)) { dzm->reg = *r; dzm->c.ok = 0; }
    ef_campo(&dzm->c, 5, 4, od_no, &dzm->reg, t, dzm->n);
    int32_t (*od_n)[CMY][CMX] = dzm->n;
    /* as bordas de cada fileira e coluna de blocos, uma vez (ponto flutuante
       por software: por bloco, custava 50 ms por tela) */
    float nbx = EF_RES_W / bloco, nby = EF_RES_H / bloco;
    int bx0 = (int)(r->u0 * nbx), bx1 = (int)((r->u0 + r->uw) * nbx) + 1;
    int by0 = (int)(r->v0 * nby), by1 = (int)((r->v0 + r->vh) * nby) + 1;
    if (bx1 - bx0 > 80) bx1 = bx0 + 80;
    if (by1 - by0 > 48) by1 = by0 + 48;
    int16_t xs[81], ys[49];
    uint8_t gxs[80], gys[48];
    for (int i = 0; i <= bx1 - bx0; i++) {
        int x = (int)(((bx0 + i) / nbx - r->u0) / r->uw * 256);
        xs[i] = (int16_t)(x < 0 ? 0 : x > 256 ? 256 : x);
        if (i < bx1 - bx0) {
            int gx = (int)(((bx0 + i) / nbx - r->u0) / r->uw * 4.0f + 0.5f);
            gxs[i] = (uint8_t)(gx < 0 ? 0 : gx > 4 ? 4 : gx);
        }
    }
    for (int i = 0; i <= by1 - by0; i++) {
        int y = (int)(((by0 + i) / nby - r->v0) / r->vh * alt);
        ys[i] = (int16_t)(y < 0 ? 0 : y > alt ? alt : y);
        if (i < by1 - by0) {
            int gy = (int)(((by0 + i) / nby - r->v0) / r->vh * 3.0f + 0.5f);
            gys[i] = (uint8_t)(gy < 0 ? 0 : gy > 3 ? 3 : gy);
        }
    }
    /* acende se (n x 8,4 + rnd + 0,5) / 2 <= I: tudo x 65536, inteiro */
    int32_t lim = (int32_t)(2 * I * 65536) - 32768;
    int n_aceso = 0;
    for (int j = 0; j < by1 - by0; j++) {
        int y0 = ys[j], y1 = ys[j + 1];
        if (y1 <= y0) continue;
        const int32_t *nl = od_n[0][gys[j]];
        /* n x 8,4 dos 5 pontos da fileira, uma vez (em 64 bits, por bloco, a
           divisao ia para uma rotina de software: ~1/3 do tempo do Depaz) */
        int32_t n84g[5];
        for (int g = 0; g < 5; g++) n84g[g] = (int32_t)(((int64_t)nl[g] * 84) / 10);
        for (int i = 0; i < bx1 - bx0; i++) {
            int x0 = xs[i], x1 = xs[i + 1];
            if (x1 <= x0) continue;
            int32_t n84 = n84g[gxs[i]];
            int32_t rnd = (int32_t)(od_hash(bx0 + i, by0 + j, quadro) & 0xFFFF);
            if (n84 + rnd > lim) continue;
            uint8_t c = mapa ? mapa[od_hash(bx0 + i, by0 + j, quadro + 77777) & 15]
                             : (uint8_t)(240 + (od_hash(bx0 + i, by0 + j, quadro + 77777) & 15));
            for (int y = y0; y < y1; y++) memset(dst + y * 256 + x0, c, x1 - x0);
            n_aceso++;
        }
    }
    return n_aceso;
}

/* O Bloom do URP (perfil do Hiprorin: limiar 0,9, intensidade 1,98) cor a cor:
   o prefiltro do URP (limiar em cor linear, joelho suave de metade do limiar),
   e o borrado dele somado x intensidade. Numa area clara grande o borrado e a
   propria cor filtrada, entao a conta por cor acerta a lavagem; o que falta e
   o halo nas bordas (o texto escuro no meio do branco). in = intensidade x peso. */
uint16_t ef_cor_bloom(uint16_t c, int lim, int in)
{
    int r = HR_L5[c & 31], g = HR_L5[(c >> 5) & 31], b = HR_L5[(c >> 10) & 31];
    int br = r > g ? (r > b ? r : b) : (g > b ? g : b);
    int knee = lim / 2;
    int soft = br - lim + knee; if (soft < 0) soft = 0; if (soft > 2 * knee) soft = 2 * knee;
    soft = knee ? soft * soft / (4 * knee) : 0;
    int ex = br - lim; if (ex < soft) ex = soft;
    if (br > 0 && ex > 0) {
        int mul = ex * in / br;                 /* in em 1/256 */
        r += r * mul >> 8; g += g * mul >> 8; b += b * mul >> 8;
    }
    if (r > 255) r = 255; if (g > 255) g = 255; if (b > 255) b = 255;
    return (uint16_t)(0x8000 | (HR_S8[b] << 10) | (HR_S8[g] << 5) | HR_S8[r]);
}

/* ------------------------------------------------------------------------
   A erva (EffectType.Weed, perfil 03_Weed Volume), pela conta do jogo:
     HappyParticle 1 - 32 quadrados (fontes/efeitos/asm/CS_HappyParticle.asm e
       Unlit_HappyParticle.asm): nascem em (rnd-0,5) x 4 (a tela vai de
       +-1,78 x +-1), vivem 4..12 s, vagam pelo gradiente de um simplex em
       (pos, 0,5 t) x 4,2 (vel x 0,95 por quadro); tamanho 0,1..0,2, angulo
       fixo rnd-0,5 rad, cor = matiz x 5, alfa (1 - |2 vida - 1|)^2 x I,
       mistura pre-multiplicada (One, OneMinusSrcAlpha). Desenhados ANTES dos
       pos-efeitos: ondulam e ganham os aneis junto com a tela.
     Rainbow 0,24 - aneis: a = 2|p| - 0,1 t (p = px do original x 0,001), cor
       = max(0, sin(70 a + (0, 4(1 - |sin(7,96 angulo)|), 4))), multiplica.
     Dizziness 0,3 - a ondulacao do Yugami, mais forte.
     LensDistortion -0,21, Vignette 0,338 (suavidade 0,914), postExposure 1
       (x 2) - o URP, depois.
   Tudo vezes o peso. O fundo em cor direta (256x192, em faixas); os
   quadrados, sprites do DS (ef_weed_sprites). */
#define WP_N 32
typedef struct { float x, y, vx, vy, vida, dur, tam, ang, gx, gy; int cor; } wp_t;
static wp_t wp[WP_N];
static int wp_ok = 0;
static uint32_t wp_semente = 1;
static float wp_rnd(void)
{
    wp_semente = wp_semente * 1664525U + 1013904223U;
    return (wp_semente >> 8) / 16777216.0f;
}
static void wp_nasce(wp_t *p)
{
    p->x = (wp_rnd() - 0.5f) * 4; p->y = (wp_rnd() - 0.5f) * 4;
    p->vx = (wp_rnd() - 0.5f) * 0.1f; p->vy = wp_rnd() * 0.1f;
    p->cor = (int)(wp_rnd() * 1536);
    p->dur = wp_rnd() * 8 + 4;
    p->tam = wp_rnd() * 0.1f + 0.1f;
    p->ang = wp_rnd() - 0.5f;
}
/* um passo da simulacao (dt em s, t = o relogio do shader) */
void ef_weed_passo(float dt, float t, uint32_t semente)
{
    if (!wp_ok) {                       /* o "initialize": vida ja no meio */
        wp_semente = semente | 1;
        for (int i = 0; i < WP_N; i++) { wp_nasce(&wp[i]); wp[i].vida = wp_rnd(); }
        wp_ok = 1;
    }
    /* o gradiente do ruido (0,3 ms cada no DS) e de 8 particulas por quadro,
       em rodizio: as 32 a cada quadro comiam metade do quadro */
    static int vez = 0;
    for (int k = 0; k < 8; k++) {
        wp_t *p = &wp[(vez + k) % WP_N];
        snoise_grad_rapido(p->x, p->y, 0.5f * t, &p->gx, &p->gy);   /* x42 dentro; o kernel nao tem */
    }
    vez = (vez + 8) % WP_N;
    for (int i = 0; i < WP_N; i++) {
        wp_t *p = &wp[i];
        p->vida -= dt / p->dur;
        if (p->vida <= 0) { wp_nasce(p); p->vida = 1; p->gx = p->gy = 0; continue; }
        float gx = p->gx, gy = p->gy;
        p->vx = (p->vx + gx / 42.0f * dt * 4.2f) * 0.95f;
        p->vy = (p->vy + gy / 42.0f * dt * 4.2f) * 0.95f;
        p->x += p->vx * dt; p->y += p->vy * dt;
    }
}
void ef_weed_reinicia(void) { wp_ok = 0; }

/* Os quadrados para o hardware: cada um vira um sprite de bitmap (rotacao e
   alfa proprios do DS), a 60 quadros/s sem custo. Nao ganham os aneis, a
   ondulacao nem a vinheta do original - so a exposicao, na cor. */
int ef_weed_sprites(ef_quad_t *q, int max, const ef_regiao_t *r, int w)
{
    const float AS = EF_RES_W / EF_RES_H;
    int n = 0;
    float pxu = 192.0f / (2 * r->vh);                 /* px do DS por unidade */
    for (int i = 0; i < WP_N && n < max; i++) {
        wp_t *p = &wp[i];
        float a = 1 - fabsf(2 * p->vida - 1); a = a * a * w / 1000.0f;
        int al = (int)(a * 15 + 0.5f);
        if (al <= 0) continue;
        float cu = (p->x / AS + 1) * 0.5f, cv = 1 - (p->y + 1) * 0.5f;
        int x = (int)((cu - r->u0) / r->uw * 256), y = (int)((cv - r->v0) / r->vh * 192);
        if (x < -40 || x > 296 || y < -40 || y > 232) continue;
        q[n].x = (int16_t)x; q[n].y = (int16_t)y;
        q[n].lado = (int16_t)(2 * p->tam * pxu);      /* o quad vai de -1 a +1 */
        q[n].ang = (int16_t)(p->ang * 32768 / 6.2831853f);
        q[n].alfa = (uint8_t)al;
        q[n].matiz = (uint8_t)(p->cor * 24 / 1536);
        n++;
    }
    return n;
}

/* A cor de um quadrado (matiz k de 24): matiz x 5, depois a exposicao 2^w. */
uint16_t ef_weed_cor(int k, int w)
{
    float e = 5.0f * powf(2, w / 1000.0f);
    int c3[3];
    for (int c = 0; c < 3; c++) {
        float f = k / 24.0f + (3 - c) / 3.0f; f -= floorf(f);
        float v = fabsf(f * 6 - 3) - 1; if (v < 0) v = 0; if (v > 1) v = 1;
        v *= e; if (v > 1) v = 1;
        c3[c] = HR_S8[(int)(v * 255)];
    }
    return (uint16_t)(0x8000 | (c3[2] << 10) | (c3[1] << 5) | c3[0]);
}

static int16_t wd_sin[1024];
typedef struct {
    int32_t gdx[13][9], gdy[13][9];       /* deslocamento, px x 256 */
    uint16_t vlut[257];
    int32_t vdx[256], vdy[192];
    int ri, fase;
} wd_par_t;
static uint8_t wd_lin[256][3];            /* a paleta em linear (por chamada: RAM) */
typedef struct {
    wd_par_t p;
    /* os aneis por pixel (128x96 da regiao): a fase (10 bits) e a matiz do
       anel (6 bits, /4) num uint16 so */
    uint16_t tab[96][128];
    ef_regiao_t reg; int tab_ok, tab_lin, w_ant;
    ef_campo_t c; int32_t cru[2][CMY][CMX], cru5[2][CMY][CMX];
    int32_t lens[2][13][9]; int lens_w;   /* a lente (px x 256), por peso */
} wd_mem_t;
static void ps_no(int gx, int gy, float t, const void *ctx, int32_t out[2]);
static wd_mem_t *wdm;
#define wdp (wdm->p)
/* o que cada pixel consulta, copiado da VRAM (o slot) para a ITCM no comeco
   de cada tela: ler da VRAM pixel a pixel deixava a erva a 5 quadros/s */
typedef struct {
    int16_t vdx[256], vdy[192];
    uint16_t vlut[257];
    int32_t gdx[13][9], gdy[13][9];
    int ri, fase;
} wd_quente_t;
static wd_quente_t ITCM_BSS wdq;
/* faz ate n linhas da tabela dos aneis (96 ao todo); devolve 1 quando pronta */
int ef_weed_prepara(int id, const ef_regiao_t *r, int n)
{
    ef_usa(id, EF_T_WEED);
    if (memcmp(r, &wdm->reg, sizeof *r)) {      /* outra regiao: do comeco */
        wdm->reg = *r; wdm->tab_ok = 0; wdm->tab_lin = 0;
        wdm->w_ant = -1; wdm->lens_w = -1; wdm->c.ok = 0;
    }
    if (wdm->tab_ok) return 1;
    if (!wd_sin[256]) for (int i = 0; i < 1024; i++) wd_sin[i] = (int16_t)(sinf(i * 6.2831853f / 1024) * 256);
    for (; n > 0 && wdm->tab_lin < 96; n--) {
        int y = wdm->tab_lin++;
        for (int x = 0; x < 128; x++) {
            float u = r->u0 + r->uw * (x + 0.5f) / 128, v = 1 - (r->v0 + r->vh * (y + 0.5f) / 96);
            float px = (u - 0.5f) * EF_RES_W * 0.001f, py = (v - 0.5f) * EF_RES_H * 0.001f;
            float a = 70.0f * 2.0f * sqrtf(px * px + py * py);
            float g = 4.0f * (1.0f - fabsf(sinf(7.961783f * atan2f(py, px))));
            int rad = (int)(a / 6.2831853f * 1024) & 1023;
            int ang = (int)(g / 6.2831853f * 1024 / 16);           /* 0..40 */
            wdm->tab[y][x] = (uint16_t)(rad | ang << 10);
        }
    }
    if (wdm->tab_lin >= 96) wdm->tab_ok = 1;
    return wdm->tab_ok;
}
void ef_weed_tabelas(int id, const ef_regiao_t *r)
{
    ef_weed_prepara(id, r, 96);
}

/* st = 1: a linha inteira; st = 2: meia resolucao (128 px de saida, d[x/2]) */
ITCM_CODE ARM_CODE __attribute__((noinline)) static void wd_linha(uint16_t *d, const uint8_t *src, int y, int st)
{
    const wd_quente_t *P = &wdq;
    const uint16_t (*tab)[128] = wdm->tab;
    int gyf = y * 12 * 256 / 191, g0 = gyf >> 8, fy = gyf & 255;
    if (g0 >= 12) { g0 = 11; fy = 256; }
    int32_t lx[9], ly[9];
    for (int g = 0; g < 9; g++) {
        lx[g] = P->gdx[g0][g] + ((P->gdx[g0 + 1][g] - P->gdx[g0][g]) * fy >> 8);
        ly[g] = P->gdy[g0][g] + ((P->gdy[g0 + 1][g] - P->gdy[g0][g]) * fy >> 8);
    }
    const int ri = P->ri, fase = P->fase, vy = P->vdy[y];
    for (int x = 0; x < 256; x += st) {
        int g = x >> 5, fx = (x & 31) << 3;
        int sx = x + ((lx[g] + ((lx[g + 1] - lx[g]) * fx >> 8)) >> 8);
        int sy = y + ((ly[g] + ((ly[g + 1] - ly[g]) * fx >> 8)) >> 8);
        if (sx < 0) sx = 0; else if (sx > 255) sx = 255;
        if (sy < 0) sy = 0; else if (sy > 191) sy = 191;
        const uint8_t *s = wd_lin[src[sy * 256 + sx]];
        int c0 = s[0], c1 = s[1], c2 = s[2];
        if (ri) {
            uint16_t tv = tab[sy >> 1][sx >> 1];
            int ph = (tv & 1023) + fase, pg = (tv >> 10) << 4;
            int k0 = wd_sin[ph & 1023], k1 = wd_sin[(ph + pg) & 1023], k2 = wd_sin[(ph + 652) & 1023];
            if (k0 < 0) k0 = 0; if (k1 < 0) k1 = 0; if (k2 < 0) k2 = 0;
            c0 = c0 * (256 - ri + (ri * k0 >> 8)) >> 8;
            c1 = c1 * (256 - ri + (ri * k1 >> 8)) >> 8;
            c2 = c2 * (256 - ri + (ri * k2 >> 8)) >> 8;
        }
        int d2 = (P->vdx[x] + vy) >> 4; if (d2 > 256) d2 = 256;
        int vf = P->vlut[d2];
        c0 = c0 * vf >> 8; c1 = c1 * vf >> 8; c2 = c2 * vf >> 8;
        if (c0 > 255) c0 = 255; if (c1 > 255) c1 = 255; if (c2 > 255) c2 = 255;
        d[st == 1 ? x : x >> 1] = (uint16_t)(0x8000 | (HR_S8[c2] << 10) | (HR_S8[c1] << 5) | HR_S8[c0]);
    }
}

/* O fundo da erva em 256x192, 16 bits (linha de `passo` pixels), linhas ya..yb.
   Os parametros do quadro (grade, vinheta) so quando ya == 0. */
static int wd_q_dono = -1;
void ef_weed_fundo(int id, uint16_t *dst, int passo, const uint8_t *src, const uint16_t *pal, int w,
                   float t, const ef_regiao_t *r, int ya, int yb)
{
    float wf = w / 1000.0f;
    ef_weed_tabelas(id, r);
    wd_par_t *P = &wdp;
    if (ya == 0) {
        for (int i = 0; i < 256; i++) {
            wd_lin[i][0] = HR_L5[pal[i] & 31]; wd_lin[i][1] = HR_L5[(pal[i] >> 5) & 31];
            wd_lin[i][2] = HR_L5[(pal[i] >> 10) & 31];
        }
        /* o Dizziness 0,3 numa grade de 5x7 recalculada a cada 0,5 s (a 9x13
           de 0,2 s comia 15% do processador por tela); a 9x13 sai dela */
        int32_t (*cru)[CMY][CMX] = wdm->cru, (*cru5)[CMY][CMX] = wdm->cru5;
        ef_campo(&wdm->c, 5, 7, ps_no, &wdm->reg, t, cru5);
        for (int k2 = 0; k2 < 2; k2++)
            for (int gy = 0; gy < 13; gy++)
                for (int gx = 0; gx < 9; gx++) {
                    int a0 = gx >> 1, b0 = gy >> 1, fa = gx & 1, fb = gy & 1;
                    cru[k2][gy][gx] = (cru5[k2][b0][a0] + cru5[k2][b0][a0 + fa] + cru5[k2][b0 + fb][a0] + cru5[k2][b0 + fb][a0 + fa]) >> 2;
                }
        /* a lente so muda com o peso: recalculada a cada 1/32 dele (com
           atan/sqrt por software em todo quadro, a erva engasgava) */
        if (w / 32 != wdm->lens_w) {
            wdm->lens_w = w / 32;
            float li = -0.21f * wf * 100;
            float amt = 1.6f * (fabsf(li) > 1 ? fabsf(li) : 1);
            float th = (amt > 160 ? 160 : amt) * 0.0174533f, sg = 2 * tanf(th * 0.5f);
            for (int gy = 0; gy < 13; gy++)
                for (int gx = 0; gx < 9; gx++) {
                    float u = r->u0 + r->uw * gx / 8.0f, v = 1 - (r->v0 + r->vh * gy / 12.0f);
                    float lu = 0, lv = 0;
                    if (li < -0.001f) {
                        float rx = u - 0.5f, ry = v - 0.5f, ru = sqrtf(rx * rx + ry * ry);
                        if (ru > 1e-5f) { float f = (1 / th) * atanf(ru * sg) / ru; lu = rx * (f - 1); lv = ry * (f - 1); }
                    }
                    wdm->lens[0][gy][gx] = (int32_t)(lu / r->uw * 256 * 256);
                    wdm->lens[1][gy][gx] = (int32_t)(-lv / r->vh * 192 * 256);
                }
        }
        /* a ondulacao, em inteiros: cru (x4096) x k, em px x 256 */
        int32_t kx = (int32_t)(0.05f * 0.3f * wf / r->uw * 256 * 256 / 4096 * 65536);
        int32_t ky = (int32_t)(0.05f * 0.3f * wf / r->vh * 192 * 256 / 4096 * 65536);
        for (int gy = 0; gy < 13; gy++)
            for (int gx = 0; gx < 9; gx++) {
                P->gdx[gy][gx] = (int32_t)(((int64_t)cru[0][gy][gx] * kx) >> 16) + wdm->lens[0][gy][gx];
                P->gdy[gy][gx] = -(int32_t)(((int64_t)cru[1][gy][gx] * ky) >> 16) + wdm->lens[1][gy][gx];
            }
        P->ri = (int)(0.24f * wf * 256);
        P->fase = (int)(-0.1f * t * 70 / 6.2831853f * 1024);
        if (w / 32 != wdm->w_ant) {      /* a vinheta so muda com o peso: a cada 1/32 */
            wdm->w_ant = w / 32;
            float vint = 0.338f * wf * 3, vsm = (0.2f + (0.914f - 0.2f) * wf) * 5;
            int expo = (int)(powf(2, wf) * 256);
            for (int i = 0; i <= 256; i++) {
                float q = 1 - i / 256.0f;
                P->vlut[i] = (uint16_t)(q <= 0 ? 0 : powf(q, vsm) * expo);
            }
            for (int x = 0; x < 256; x++) { float d = (r->u0 + r->uw * (x + 0.5f) / 256 - 0.5f) * vint; P->vdx[x] = (int32_t)(d * d * 4096); }
            for (int y = 0; y < 192; y++) { float d = (r->v0 + r->vh * (y + 0.5f) / 192 - 0.5f) * vint; P->vdy[y] = (int32_t)(d * d * 4096); }
        }
    }
    if (ya == 0 || wd_q_dono != id) {   /* a copia quente desta tela */
        for (int x = 0; x < 256; x++) wdq.vdx[x] = (int16_t)P->vdx[x];
        for (int y = 0; y < 192; y++) wdq.vdy[y] = (int16_t)P->vdy[y];
        for (int i = 0; i <= 256; i++) wdq.vlut[i] = P->vlut[i];
        memcpy(wdq.gdx, P->gdx, sizeof wdq.gdx); memcpy(wdq.gdy, P->gdy, sizeof wdq.gdy);
        wdq.ri = P->ri; wdq.fase = P->fase;
        wd_q_dono = id;
    }
    if (passo == 128) {                 /* meia resolucao: ya..yb de 0 a 96 */
        for (int y = ya; y < yb; y++) wd_linha(dst + y * 128, src, 2 * y + 1, 2);
        return;
    }
    for (int y = ya; y < yb; y++) wd_linha(dst + y * passo, src, y, 1);
}

/* ------------------------------------------------------------------------
   O Magic Paper (EffectType.Psyche, perfil 01_Psychedelic Volume), pela conta
   do jogo, por cima do video (Resources/videos/psycheN, 360x202 ampliado):
     EdgeDetect 1 - laplaciano (4c - vizinhos); out = c + |e| x I x (e - c).
       Os vizinhos do original sao a 1 px de 1080p, e o video e ampliado ~5x:
       com os vizinhos do DS (um px do video) o e sai ~5x maior -> x 0,2.
     Inverse 1 - (1 - c)^2 (em cor linear), misturado por I.
     SinPattern 1 - os aneis do GoCrazy, em overlay, com I = 1.
     CrtBlur 1 (14x3) - celulas de 14x3 px do original, cada uma em tres
       listras R/G/B e a linha de cima (20%) apagada. Um px do DS cobre ~1,2
       listras: o que fica e a fracao de cada listra na coluna (tabela) x 0,8.
     Dizziness 0,093 e Warp 0,32 (a lente do centro: 1,1x - o shader mede a
       distancia com as 4 componentes do uv, e zw = 0) - na grade.
     Bloom (limiar 0,9, 1,32), Vignette 0,5 (suavidade 0,2), postExposure
       1,13 (x 2,19) - o URP, por ultimo.
     Photopsia 1 - chamas roxo-escuras dos lados, novas a cada quadro.
   Fora: HorizontalWarp 0,732 (x 0,005 da largura: menos de 1 px do DS).
   Tudo vezes o peso. */

/* A Photopsia (fontes/efeitos/asm/PostEffect_Photopsia.asm): a tela em celulas
   (resolucao / grade: 60 x 33,75 com a grade 32); em cada faixa de celulas,
   d = |x| - 0,4 (n + 0,5), x de -0,5 a 0,5, n um ruido de gradiente em
   (sinal(x) x 5, 5 (rnd(t) x 100 + y)) - rnd sorteado a cada quadro: as
   chamas dos lados mudam todo quadro. De d sai uma cor (branco -> rosa ->
   azul-escuro -> preto, ja em cor linear) e o quanto ela cobre a tela. */
static uint8_t ph_lut[1024][4];          /* d de -1 a 1 em 1/512: r, g, b linear, mistura /255 */
static int ph_lut_ok = 0;
static void ph_tabela(void)
{
    for (int i = 0; i < 1024; i++) {
        float d = (i - 512) / 512.0f;
        float sat_ = 0;
#define SAT(v) ((v) < 0 ? 0 : (v) > 1 ? 1 : (v))
        float a = SAT(d * 4.023638f);
        float y2 = SAT((2 * d - 0.923537f) * 13.078223f);
        float r1x = SAT((2 * d - 0.497063f) * 6.938590f);
        float r1y = SAT((2 * d - 0.641184f) * 2.786944f);
        float r1z = SAT((2 * d - 0.444114f) * 19.998482f);
        float r1w = SAT((2 * d - 0.494118f) * 2.328726f);
        float c0 = 1, c1 = 1 - 0.589623f * a, c2 = 1 - 0.238656f * a;
        c0 += r1x * (0.019224f - c0); c1 += r1x * (0.078070f - c1); c2 += r1x * (0.452830f - c2);
        c0 *= 1 - r1y; c1 *= 1 - r1y; c2 *= 1 - r1y;
        float z = r1w * (1 - r1z * 0.72549f) + r1z * 0.72549f;
        float mix = z * (1 - y2);
        float cc[3] = { c0, c1, c2 };
        for (int k = 0; k < 3; k++) {          /* sRGB -> linear, como no shader */
            float v = cc[k] <= 0.04045f ? cc[k] / 12.92f : powf((cc[k] + 0.055f) / 1.055f, 2.4f);
            ph_lut[i][k] = (uint8_t)(SAT(v) * 255);
        }
        ph_lut[i][3] = (uint8_t)(SAT(mix) * 255);
        (void)sat_;
#undef SAT
    }
    ph_lut_ok = 1;
}
/* ruido de gradiente 1D (o perlin do shader com a coordenada x inteira: so
   os gradientes em y contam), gradiente sorteado por (lado, j) */
static float ph_grad(int lado, int j)
{
    uint32_t x = (uint32_t)j * 73856093U ^ (uint32_t)(lado + 7) * 19349663U;
    x ^= x >> 16; x *= 0x7feb352dU; x ^= x >> 15; x *= 0x846ca68bU; x ^= x >> 16;
    return (x & 0xFFFF) / 32768.0f - 1.0f;
}
static float ph_ruido(int lado, float y)
{
    int j = (int)floorf(y);
    float f = y - j, fd = f * f * f * (f * (f * 6 - 15) + 10);
    float a = ph_grad(lado, j) * f, b = ph_grad(lado, j + 1) * (f - 1);
    return a + (b - a) * fd;
}

typedef struct {
    int32_t gdx[13][9], gdy[13][9];
    uint16_t vlut[257];
    int32_t vdx[256], vdy[192];
    uint16_t crt[256][3];
    int16_t ph_ax[256];                    /* |x| da celula da coluna, /512 */
    uint16_t ph_lado[256], ph_faixa[192];
    int16_t ph_n[2][40];                   /* 0,4 (n + 0,5) por faixa e lado, /512 */
    int phw;
    uint16_t crtv[256][3];                 /* o CrtBlur ja pelo peso, /256 */
    uint16_t ph_pode[256];                 /* coluna onde a Photopsia pode aparecer */                   /* fracao de cada listra na coluna, /256 */
    int w8, edge, inv, crtw, bl_lim, bl_in;
    int32_t h[EF_AN_GY][EF_AN_GX];
} ps_par_t;
static uint8_t ps_lin[256][3];            /* (por chamada: RAM) */
static uint8_t ps_ring[EF_AN_N][3];
typedef struct {
    ps_par_t p;
    ef_regiao_t reg; int reg_ok, w_ant;
    ef_campo_t c; int32_t cru5[2][CMY][CMX], cru[2][CMY][CMX];
} ps_mem_t;
static ps_mem_t *psm;
#define psp (psm->p)



/* A versao rapida. Quase tudo do Magic Paper depende so da COR do pixel (a
   imagem tem 256): a inversao e o overlay dos aneis viram uma tabela por
   quadro, cor x matiz do anel (16 x 256). Por pixel sobra: a leitura com a
   lente, a matiz do anel, a tabela, o CrtBlur da coluna, a vinheta/exposicao
   e a Photopsia so nas colunas onde ela pode aparecer. ~5x mais rapido.
   Fora desta versao: o EdgeDetect (no tamanho do DS: k medio 0,03, nao se ve)
   e o Bloom (depois do CrtBlur nada passa do limiar). */
static uint32_t ITCM_BSS ps_ovt[EF_AN_N][256];      /* r | g << 8 | b << 16 */
/* o que cada pixel consulta, na DTCM (~2,8 KB): no cache de 4 KB, junto com a
   imagem e a tabela, uma linha custava 160 ciclos por pixel */
typedef struct {
    int16_t vdx[256];
    uint16_t vlut[257];
    uint16_t crtv[256][3];
    uint8_t s8[256];
    uint8_t pode[256];                    /* (copia do ph_pode: a VRAM e lenta) */
} ps_quente_t;
static ps_quente_t ITCM_BSS psq;

ITCM_CODE ARM_CODE __attribute__((noinline)) static void ps_linha_r(uint16_t *d, const uint8_t *src, int y)
{
    const ps_par_t *P = &psp;
    ps_quente_t *Q = &psq;
    int gyf = y * 12 * 256 / 191, g0 = gyf >> 8, fy = gyf & 255;
    if (g0 >= 12) { g0 = 11; fy = 256; }
    int32_t lx[9], ly[9];
    for (int g = 0; g < 9; g++) {
        lx[g] = P->gdx[g0][g] + ((P->gdx[g0 + 1][g] - P->gdx[g0][g]) * fy >> 8);
        ly[g] = P->gdy[g0][g] + ((P->gdy[g0 + 1][g] - P->gdy[g0][g]) * fy >> 8);
    }
    int32_t hl[EF_AN_GX];
    {
        int h0 = y >> 4, f1 = y & 15;
        if (h0 >= EF_AN_GY - 1) { h0 = EF_AN_GY - 2; f1 = 16; }
        for (int g = 0; g < EF_AN_GX; g++) hl[g] = P->h[h0][g] + (((P->h[h0 + 1][g] - P->h[h0][g]) * f1) >> 4);
    }
    const int vy = P->vdy[y];
    const uint16_t *fx_ph = P->ph_pode;
    uint32_t *d32 = (uint32_t *)d;
    for (int x0 = 0; x0 < 256; x0 += 32) {
        int g = x0 >> 5;
        int ax = lx[g] + (x0 << 8), ay = ly[g] + (y << 8);   /* (antes somava o y no x: o triangulo) */
        int sxs = ((lx[g + 1] - lx[g]) >> 5) + 256, sys = (ly[g + 1] - ly[g]) >> 5;
        for (int x = x0; x < x0 + 32; x += 2, ax += 2 * sxs, ay += 2 * sys) {
            /* o par divide a leitura (a lente anda menos de 1 px em 2), a matiz
               e a vinheta; a cor e o CrtBlur sao de cada um */
            int sx = ax >> 8, sy = ay >> 8;
            if (sx < 0) sx = 0; else if (sx > 254) sx = 254;
            if (sy < 0) sy = 0; else if (sy > 191) sy = 191;
            int hg = x >> 4;
            int hv = hl[hg] + (((hl[hg + 1] - hl[hg]) * (x & 15)) >> 4);
            const uint32_t *ov = ps_ovt[(hv >> 8) & (EF_AN_N - 1)];
            const uint8_t *sp = src + sy * 256 + sx;
            int d2 = (Q->vdx[x] + vy) >> 4; if (d2 > 256) d2 = 256;
            int vf = Q->vlut[d2];
            uint32_t par = 0;
            for (int k = 0; k < 2; k++) {
                uint32_t v = ov[sp[k]];
                int c0 = v & 255, c1 = (v >> 8) & 255, c2 = v >> 16;
                if (fx_ph[sx + k]) {                            /* a Photopsia */
                    int di = P->ph_ax[sx + k] - P->ph_n[P->ph_lado[sx + k]][P->ph_faixa[sy]] + 512;
                    if (di < 0) di = 0; else if (di > 1023) di = 1023;
                    const uint8_t *L = ph_lut[di];
                    int m = L[3] * P->phw >> 8;
                    c0 += (L[0] - c0) * m >> 8; c1 += (L[1] - c1) * m >> 8; c2 += (L[2] - c2) * m >> 8;
                }
                const uint16_t *kc = Q->crtv[sx + k];
                c0 = (c0 * kc[0] >> 8) * vf >> 8; c1 = (c1 * kc[1] >> 8) * vf >> 8; c2 = (c2 * kc[2] >> 8) * vf >> 8;
                if (c0 > 255) c0 = 255; if (c1 > 255) c1 = 255; if (c2 > 255) c2 = 255;
                par |= (uint32_t)(0x8000 | (Q->s8[c2] << 10) | (Q->s8[c1] << 5) | Q->s8[c0]) << (16 * k);
            }
            d32[x >> 1] = par;
        }
    }
}

/* A mesma linha em meia resolucao (128 px de saida, linha y da saida = a
   2y+1 do DS): 4x menos pixels, para o hardware ampliar 2x. O CrtBlur fica
   na media de 2 colunas (crt2). */
static uint16_t ITCM_BSS ps_crt2[128][3];
ITCM_CODE ARM_CODE __attribute__((noinline)) static void ps_linha_m(uint16_t *d, const uint8_t *src, int yo)
{
    const ps_par_t *P = &psp;
    ps_quente_t *Q = &psq;
    int y = 2 * yo + 1;
    int gyf = y * 12 * 256 / 191, g0 = gyf >> 8, fy = gyf & 255;
    if (g0 >= 12) { g0 = 11; fy = 256; }
    int32_t lx[9], ly[9];
    for (int g = 0; g < 9; g++) {
        lx[g] = P->gdx[g0][g] + ((P->gdx[g0 + 1][g] - P->gdx[g0][g]) * fy >> 8);
        ly[g] = P->gdy[g0][g] + ((P->gdy[g0 + 1][g] - P->gdy[g0][g]) * fy >> 8);
    }
    int32_t hl[EF_AN_GX];
    {
        int h0 = y >> 4, f1 = y & 15;
        if (h0 >= EF_AN_GY - 1) { h0 = EF_AN_GY - 2; f1 = 16; }
        for (int g = 0; g < EF_AN_GX; g++) hl[g] = P->h[h0][g] + (((P->h[h0 + 1][g] - P->h[h0][g]) * f1) >> 4);
    }
    const int vy = P->vdy[y];
    for (int x0 = 0; x0 < 256; x0 += 32) {
        int g = x0 >> 5;
        int ax = lx[g] + (x0 << 8), ay = ly[g] + (y << 8);   /* (antes somava o y no x: o triangulo) */
        int sxs = ((lx[g + 1] - lx[g]) >> 5) + 256, sys = (ly[g + 1] - ly[g]) >> 5;
        for (int x = x0; x < x0 + 32; x += 2, ax += 2 * sxs, ay += 2 * sys) {
            int sx = ax >> 8, sy = ay >> 8;
            if (sx < 0) sx = 0; else if (sx > 255) sx = 255;
            if (sy < 0) sy = 0; else if (sy > 191) sy = 191;
            int hg = x >> 4;
            int hv = hl[hg] + (((hl[hg + 1] - hl[hg]) * (x & 15)) >> 4);
            uint32_t v = ps_ovt[(hv >> 8) & (EF_AN_N - 1)][src[sy * 256 + sx]];
            int c0 = v & 255, c1 = (v >> 8) & 255, c2 = v >> 16;
            if (Q->pode[sx]) {
                int di = P->ph_ax[sx] - P->ph_n[P->ph_lado[sx]][P->ph_faixa[sy]] + 512;
                if (di < 0) di = 0; else if (di > 1023) di = 1023;
                const uint8_t *L = ph_lut[di];
                int m = L[3] * P->phw >> 8;
                c0 += (L[0] - c0) * m >> 8; c1 += (L[1] - c1) * m >> 8; c2 += (L[2] - c2) * m >> 8;
            }
            int d2 = (Q->vdx[x] + vy) >> 4; if (d2 > 256) d2 = 256;
            int vf = Q->vlut[d2];
            const uint16_t *kc = ps_crt2[sx >> 1];
            c0 = (c0 * kc[0] >> 8) * vf >> 8; c1 = (c1 * kc[1] >> 8) * vf >> 8; c2 = (c2 * kc[2] >> 8) * vf >> 8;
            if (c0 > 255) c0 = 255; if (c1 > 255) c1 = 255; if (c2 > 255) c2 = 255;
            d[x >> 1] = (uint16_t)(0x8000 | (Q->s8[c2] << 10) | (Q->s8[c1] << 5) | Q->s8[c0]);
        }
    }
}

/* a tabela do quadro: cada cor da paleta, invertida (o valor invertido com
   a MATIZ ORIGINAL, ao quadrado - o Inverse do jogo) e misturada em overlay
   com cada matiz do anel, tudo pelo peso */
static void ps_tabela_parte(const uint16_t *pal, int w, int i0, int i1)
{
    int ring[EF_AN_N][3];
    for (int k = 0; k < EF_AN_N; k++) {
        uint16_t c = ef_matiz(k, 0, 0);
        ring[k][0] = HR_L5[c & 31]; ring[k][1] = HR_L5[(c >> 5) & 31]; ring[k][2] = HR_L5[(c >> 10) & 31];
    }
    int w8 = w * 256 / 1000;
    for (int i = i0; i < i1; i++) {
        int c[3] = { HR_L5[pal[i] & 31], HR_L5[(pal[i] >> 5) & 31], HR_L5[(pal[i] >> 10) & 31] };
        int M = c[0] > c[1] ? (c[0] > c[2] ? c[0] : c[2]) : (c[1] > c[2] ? c[1] : c[2]);
        int m = c[0] < c[1] ? (c[0] < c[2] ? c[0] : c[2]) : (c[1] < c[2] ? c[1] : c[2]);
        int v = 255 - m;                                   /* o valor invertido */
        int s = v > 0 ? (M - m) * 256 / v : 0;             /* a saturacao do invertido, /256 */
        int inv[3];
        for (int k = 0; k < 3; k++) {
            int h = M > m ? (c[k] - m) * 256 / (M - m) : 0;     /* a matiz do original, /256 */
            int r = v * (256 + (s * (h - 256) >> 8)) >> 8;      /* 0..255 */
            r = r * r / 255;                                    /* ao quadrado */
            inv[k] = c[k] + ((r - c[k]) * w8 >> 8);
        }
        for (int k = 0; k < EF_AN_N; k++) {
            int o3[3];
            for (int ch = 0; ch < 3; ch++) {
                int cc = inv[ch], rc = ring[k][ch];
                int ov = cc < 128 ? (cc * rc * 514) >> 16 : 255 - (((255 - cc) * (255 - rc) * 514) >> 16);
                o3[ch] = cc + ((ov - cc) * w8 >> 8);
            }
            ps_ovt[k][i] = (uint32_t)(o3[0] | (o3[1] << 8) | (o3[2] << 16));
        }
    }
}

/* o no da grade 5x7 do Dizziness do Magic Paper */
static void ps_no(int gx, int gy, float t, const void *ctx, int32_t out[2])
{
    const ef_regiao_t *r = ctx;
    float ux = r->u0 + r->uw * gx / 4.0f;
    float uy = 1.0f - (r->v0 + r->vh * gy / 6.0f);
    float dx, dy;
    snoise_grad_rapido(ux, uy, t * 0.5f, &dx, &dy);
    out[0] = (int32_t)(dx * 4096.0f);
    out[1] = (int32_t)(dy * 4096.0f);
}

/* A preparacao do quadro (o que o ef_psyche_fundo fazia na primeira faixa),
   em etapas: inteira de uma vez ela custava ~1,5 quadro (contas de ponto
   flutuante por software) e cada imagem nova estourava o quadro - o jogo caia
   a ~30 voltas/s com o Magic Paper. O t16_tick do main.c chama uma etapa por
   vez onde houver folga (ef_psyche_etapa); quem chama o ef_psyche_fundo sem
   as etapas (a ROM de teste dos efeitos) recebe todas de uma vez. A tabela de
   cores (ps_tabela) vai em duas metades. */
static int ps_nova = 0, ps_pronto = -1;   /* ps_pronto: a tela (id) ja preparada */
static void ps_prep(int id, int e, const uint16_t *pal, int w, float t, const ef_regiao_t *r)
{
    ps_par_t *P = &psp;
    float wf = w / 1000.0f;
    (void)wf;
    switch (e) {
    case 0: {
        for (int i = 0; i < 256; i++) {
            ps_lin[i][0] = HR_L5[pal[i] & 31]; ps_lin[i][1] = HR_L5[(pal[i] >> 5) & 31];
            ps_lin[i][2] = HR_L5[(pal[i] >> 10) & 31];
        }
        P->w8 = w * 256 / 1000;
        P->edge = w * 256 / 1000;
        P->inv = w * 256 / 1000;
        P->crtw = w * 256 / 1000;
        P->bl_lim = 201; P->bl_in = (int)(1.32f * 256 * wf);
        /* Photopsia: as celulas (60 x 33,75 na tela inteira) e as chamas do quadro */
        if (!ph_lut_ok) ph_tabela();
        P->phw = w * 256 / 1000;
        ps_nova = !psm->reg_ok || memcmp(r, &psm->reg, sizeof *r);
        int nova = ps_nova;
        if (nova) { psm->reg = *r; psm->reg_ok = 1; psm->c.ok = 0; }
        for (int x = 0; nova && x < 256; x++) {
            float u = r->u0 + r->uw * (x + 0.5f) / 256;
            float xc = floorf(u * 60) / 60 - 0.5f;
            P->ph_ax[x] = (int16_t)(fabsf(xc) * 512); P->ph_lado[x] = xc > 0;
        }
        int fx0 = (int)(r->v0 * 33.75f);
        for (int y = 0; nova && y < 192; y++) {
            int b = (int)((r->v0 + r->vh * (y + 0.5f) / 192) * 33.75f) - fx0;
            P->ph_faixa[y] = (uint16_t)(b < 0 ? 0 : b > 39 ? 39 : b);
        }
        {
            uint32_t q = (uint32_t)(t * 60.0f + 0.5f) * 2654435761U;
            q ^= q >> 15;
            float rnd = (q & 0xFFFF) / 65536.0f;
            for (int lado = 0; lado < 2; lado++)
                for (int b = 0; b < 40; b++) {
                    float yc = (b + fx0) / 33.75f - 0.5f;
                    float n = ph_ruido(lado, 5 * (rnd * 100 + yc));
                    P->ph_n[lado][b] = (int16_t)(0.4f * (n + 0.5f) * 512);
                }
        }
        for (int k = 0; k < EF_AN_N; k++) {
            uint16_t c = ef_matiz(k, 0, 0);
            ps_ring[k][0] = HR_L5[c & 31]; ps_ring[k][1] = HR_L5[(c >> 5) & 31]; ps_ring[k][2] = HR_L5[(c >> 10) & 31];
        }
        break;
    }
    case 1: {
        ef_perfil[1] = cpuGetTiming();
        ef_aneis_grade(id, P->h, r, t);
        ef_perfil[2] = cpuGetTiming();
        break;
    }
    case 2: {
        /* a grade: Warp 0,32 (lente do centro) + Dizziness 0,093 */
        /* o Dizziness aqui e de 0,093 (1 a 3 px do DS): uma grade de 5x7
           recalculada a cada 0,5 s basta, e custa 1/8 da do Yugami. A 9x13
           sai dela por interpolacao. */
        int32_t (*cru5)[CMY][CMX] = psm->cru5, (*cru)[CMY][CMX] = psm->cru;
        ef_campo(&psm->c, 5, 7, ps_no, &psm->reg, t, cru5);
        for (int k2 = 0; k2 < 2; k2++)
            for (int gy = 0; gy < 13; gy++)
                for (int gx = 0; gx < 9; gx++) {
                    int a0 = gx >> 1, b0 = gy >> 1, fa = gx & 1, fb = gy & 1;
                    int a1 = a0 + fa, b1 = b0 + fb;
                    cru[k2][gy][gx] = (cru5[k2][b0][a0] + cru5[k2][b0][a1] + cru5[k2][b1][a0] + cru5[k2][b1][a1]) >> 2;
                }
        float k = 0.05f * 0.093f * wf, wi = 0.32f * wf;
        for (int gy = 0; gy < 13; gy++)
            for (int gx = 0; gx < 9; gx++) {
                float u = r->u0 + r->uw * gx / 8.0f, v = r->v0 + r->vh * gy / 12.0f;
                float rx = u - 0.5f, ry = v - 0.5f, ru = sqrtf(rx * rx + ry * ry + 0.5f);   /* o uv tem zw = 0: entra (0-0,5)^2 x 2 */
                float f = 1 + wi * (ru - 1);               /* uv' = (uv-.5) f + .5 */
                float du = rx * (f - 1), dv = ry * (f - 1);
                P->gdx[gy][gx] = (int32_t)(((cru[0][gy][gx] / 4096.0f) * k + du) / r->uw * 256 * 256);
                P->gdy[gy][gx] = (int32_t)((-(cru[1][gy][gx] / 4096.0f) * k + dv) / r->vh * 192 * 256);
            }
        break;
    }
    case 3: {
        int nova = ps_nova;
        /* o CrtBlur: a fracao de cada listra (R, G, B, de 14/3 px do original)
           em cada coluna do DS, x 0,8 (a linha apagada) */
        for (int x = 0; nova && x < 256; x++) {
            float xa = (r->u0 + r->uw * x / 256.0f) * EF_RES_W, xb = (r->u0 + r->uw * (x + 1) / 256.0f) * EF_RES_W;
            float cov[3] = { 0, 0, 0 };
            for (float xs = xa; xs < xb; xs += 0.25f) {
                float fc = xs / 14.0f; fc -= floorf(fc);
                cov[(int)(fc * 3)] += 0.25f;
            }
            for (int c = 0; c < 3; c++) {
                int v = (int)(cov[c] / (xb - xa) * 0.8f * 256);       /* a parte do px coberta pela listra */
                P->crt[x][c] = (uint16_t)(v > 255 ? 255 : v);
            }
        }
        ef_perfil[3] = cpuGetTiming();
        if (w / 8 != psm->w_ant || nova) {
            psm->w_ant = w / 8;
            float vint = 0.5f * wf * 3;
            /* a suavidade do perfil e a padrao (0,2 x 5 = 1): a potencia e 1,
               a curva e uma reta - sem os 257 powf a cada mudanca de peso */
            int expo = (int)(powf(2, 1.13f * wf) * 256);
            for (int i = 0; i <= 256; i++) P->vlut[i] = (uint16_t)((256 - i) * expo >> 8);
            for (int x = 0; x < 256; x++) { float d = (r->u0 + r->uw * (x + 0.5f) / 256 - 0.5f) * vint; P->vdx[x] = (int32_t)(d * d * 4096); }
            for (int y = 0; y < 192; y++) { float d = (r->v0 + r->vh * (y + 0.5f) / 192 - 0.5f) * vint; P->vdy[y] = (int32_t)(d * d * 4096); }
            for (int i = 0; i <= 256; i++) psq.vlut[i] = P->vlut[i];
            for (int x = 0; x < 256; x++) psq.vdx[x] = (int16_t)P->vdx[x];
        }
        break;
    }
    case 4:
        ps_tabela_parte(pal, w, 0, 128);
        break;
    case 5: {
        ps_tabela_parte(pal, w, 128, 256);
        for (int x = 0; x < 256; x++) {
            for (int c = 0; c < 3; c++) psq.crtv[x][c] = (uint16_t)(256 + ((P->crt[x][c] - 256) * P->crtw >> 8));
            P->ph_pode[x] = P->phw && P->ph_ax[x] > 113;
            psq.pode[x] = (uint8_t)P->ph_pode[x];     /* |x| > 0,222: antes disso a mistura e 0 */     /* |x| > 0,222: antes disso a mistura e 0 */
        }
        for (int i = 0; i < 256; i++) psq.s8[i] = HR_S8[i];
        break;
    }
    }
}
void ef_psyche_etapa(int id, const uint16_t *pal, int w, float t, const ef_regiao_t *r, int e)
{
    ef_usa(id, EF_T_PSY);
    ps_prep(id, e, pal, w, t, r);
    ps_pronto = e == EF_PSY_ETAPAS - 1 ? id : -1;
}

void ef_psyche_fundo(int id, uint16_t *dst, int passo, const uint8_t *src, const uint16_t *pal, int w,
                     float t, const ef_regiao_t *r, int ya, int yb)
{
    ef_usa(id, EF_T_PSY);
    ps_par_t *P = &psp;
    float wf = w / 1000.0f;
    if (ya == 0) {
        if (ps_pronto != id)
            for (int e = 0; e < EF_PSY_ETAPAS; e++) ps_prep(id, e, pal, w, t, r);
        ps_pronto = -1;
    }
    ef_perfil[0] = cpuGetTiming();      /* (o perfil: a preparacao do quadro) */
    if (passo == 128) {                 /* meia resolucao: ya..yb em linhas de saida (0..96) */
        if (ya == 0)
            for (int x = 0; x < 128; x++)
                for (int c = 0; c < 3; c++) ps_crt2[x][c] = (uint16_t)((psq.crtv[2 * x][c] + psq.crtv[2 * x + 1][c]) >> 1);
        for (int y = ya; y < yb; y++) ps_linha_m(dst + y * 128, src, y);
        return;
    }
    for (int y = ya; y < yb; y++) ps_linha_r(dst + y * passo, src, y);
}

/* O peso do Magic Paper (Action_OkusuriPsyche): InExpo 1,2 s; o video entra e
   fica 3 s no maximo; ResetShaderCalmly, 16 s. */
int ef_peso_psyche(int c)
{
    if (c <= 0) return 0;
    if (c < 72) return (int)(1000.0f * powf(2.0f, 10.0f * (c / 72.0f - 1.0f)));
    if (c < 72 + 180) return 1000;
    if (c < 72 + 180 + 960) return 1000 - 1000 * (c - 72 - 180) / 960;
    return 0;
}

/* ------------------------------------------------------------------------
   O Noisy (EffectType.Noisy, perfil 04_Colorful Noise), pela conta do jogo.
   Na ordem dos passes:
     PatternDodge 0,391 - a carinha "pien" (Pien.png) repetida, 8 por altura
       de tela, em "color burn" sobre a imagem: 1 - (1 - carinha) / imagem.
     Boxes 1 (escala 3x10) - 16 grades de retangulos, cada uma com a celula
       crescendo (i+1)/16; cada celula acende com 10% de chance, com uma
       matiz sorteada, e as que acendem se misturam pela metade. Sorteio novo
       a cada quadro (o shader usa sin t). Tambem em "burn": onde nao ha caixa
       a tela queima para o preto - e por isso o Noisy e escuro.
     CrtBlur 1 (3x3) - listras R/G/B de 1 px do original: no DS, x 0,267.
     RgbBlockNoise 0,2 (bloco 4, saturacao 0) - faiscas brancas, em nuvens
       (o ruido simplex em (2 uv, 16 t)).
     HorizontalBlockNoise 0,318 (faixas de 32 px) - as faixas tremidas.
     LensDistortion -0,31 e exposicao +1,42 (x 2,68) - o URP, por ultimo.
   O Bloom (1) fica fora. Tudo vezes o peso; no INTERNET OVERDOSE o peso vai
   a 1 na hora (o SetShaderWeight(1) vem antes do primeiro passo do DOTween).
   Em 16 bits, meia resolucao (128x96). */
#include "pien.h"
typedef struct {
    int32_t gdx[13][9], gdy[13][9];     /* a lente, px x 256 da tela 256x192 */
    int16_t hbn[96];                    /* o deslocamento de cada linha de saida, px x 256 */
    uint32_t box[48][32];               /* a cor das caixas em blocos de 4x2: r|g<<8|b<<16, 0..255 */
    uint16_t faisca[96][128 / 8];       /* 1 bit por pixel (8 por elemento): faisca acesa */
    int w8, crt, expo;
    uint16_t tx[256], ty[192];         /* o texel da carinha por coluna/linha lida */
} nz_par_t;
static uint8_t nz_lin[256][3];            /* (por chamada: RAM) */
typedef struct {
    nz_par_t p;
    ef_regiao_t reg; int w_ant, hbk;
    int32_t bpx[32], bpy[48];
    uint16_t hby[96];
    int16_t acc[48][32][3];
    uint16_t hit_ant[32];
    int16_t hc_ant[32][3];
} nz_mem_t;
static nz_mem_t *nzm;
#define nzp (nzm->p)

static uint32_t nz_hash(uint32_t a, uint32_t b, uint32_t c)
{
    uint32_t x = a * 73856093U ^ b * 19349663U ^ c * 83492791U;
    x ^= x >> 16; x *= 0x7feb352dU; x ^= x >> 15; x *= 0x846ca68bU; x ^= x >> 16;
    return x;
}

/* burn de b sobre a (0..255): 1 - (1 - b) / a, preso em 0..255. A divisao
   (o ARM9 nao tem) vem de uma tabela de 255/a, x 4096. */
static uint32_t DTCM_BSS nz_inv[256];   /* DTCM (2026-12-12): na BlocksDS 2.0 a ITCM ficou 428 bytes curta */
static inline int nz_burn(int a, int b)
{
    int q = (int)(((255 - b) * nz_inv[a]) >> 12);
    return q >= 255 ? 0 : 255 - q;
}

ITCM_CODE ARM_CODE __attribute__((noinline)) static void nz_linha(uint16_t *d, const uint8_t *src, int yo)
{
    const nz_par_t *P = &nzp;
    int y = 2 * yo + 1;
    int gyf = y * 12 * 256 / 191, g0 = gyf >> 8, fy = gyf & 255;
    if (g0 >= 12) { g0 = 11; fy = 256; }
    int32_t lx[9], ly[9];
    for (int g = 0; g < 9; g++) {
        lx[g] = P->gdx[g0][g] + ((P->gdx[g0 + 1][g] - P->gdx[g0][g]) * fy >> 8) + P->hbn[yo];
        ly[g] = P->gdy[g0][g] + ((P->gdy[g0 + 1][g] - P->gdy[g0][g]) * fy >> 8);
    }
    const int w8 = P->w8, crt = P->crt, expo = P->expo;
    const int dodge = 391 * w8 / 1000;
    for (int x = 0; x < 256; x += 2) {
        int g = x >> 5, fx = (x & 31) << 3;
        int sx = x + ((lx[g] + ((lx[g + 1] - lx[g]) * fx >> 8)) >> 8);
        int sy = y + ((ly[g] + ((ly[g + 1] - ly[g]) * fx >> 8)) >> 8);
        if (sx < 0) sx = 0; else if (sx > 255) sx = 255;
        if (sy < 0) sy = 0; else if (sy > 191) sy = 191;
        const uint8_t *s = nz_lin[src[sy * 256 + sx]];
        int c0 = s[0], c1 = s[1], c2 = s[2];
        /* PatternDodge: o texel da carinha nesse ponto da tela */
        {
            uint32_t p = pien_lin[P->ty[sy] * 32 + P->tx[sx]];
            int p0 = p & 255, p1 = (p >> 8) & 255, p2 = p >> 16;
            c0 += (nz_burn(c0, p0) - c0) * dodge >> 8;
            c1 += (nz_burn(c1, p1) - c1) * dodge >> 8;
            c2 += (nz_burn(c2, p2) - c2) * dodge >> 8;
        }
        /* Boxes */
        {
            uint32_t b = P->box[sy >> 2][sx >> 3];
            int b0 = b & 255, b1 = (b >> 8) & 255, b2 = (b >> 16) & 255;
            c0 += (nz_burn(c0, b0) - c0) * w8 >> 8;
            c1 += (nz_burn(c1, b1) - c1) * w8 >> 8;
            c2 += (nz_burn(c2, b2) - c2) * w8 >> 8;
        }
        /* CrtBlur, faiscas, exposicao */
        c0 = c0 * crt >> 8; c1 = c1 * crt >> 8; c2 = c2 * crt >> 8;
        if (P->faisca[yo][x >> 4] & (1 << ((x >> 1) & 7))) { c0 = (c0 + 255) >> 1; c1 = (c1 + 255) >> 1; c2 = (c2 + 255) >> 1; }
        c0 = c0 * expo >> 8; c1 = c1 * expo >> 8; c2 = c2 * expo >> 8;
        if (c0 > 255) c0 = 255; if (c1 > 255) c1 = 255; if (c2 > 255) c2 = 255;
        d[x >> 1] = (uint16_t)(0x8000 | (HR_S8[c2] << 10) | (HR_S8[c1] << 5) | HR_S8[c0]);
    }
}


/* Em meia resolucao: dst 128x96 (linha de 128), linhas de saida ya..yb. */
void ef_noisy_fundo(int id, uint16_t *dst, const uint8_t *src, const uint16_t *pal, int w, float t,
                    uint32_t quadro, const ef_regiao_t *r, int ya, int yb)
{
    ef_usa(id, EF_T_NOISY);
    nz_par_t *P = &nzp;
    float wf = w / 1000.0f;
    if (ya == 0) {
        if (!nz_inv[1]) { nz_inv[0] = 0xFFFFFF; for (int i = 1; i < 256; i++) nz_inv[i] = 255 * 4096 / i; }
        for (int i = 0; i < 256; i++) {
            nz_lin[i][0] = HR_L5[pal[i] & 31]; nz_lin[i][1] = HR_L5[(pal[i] >> 5) & 31];
            nz_lin[i][2] = HR_L5[(pal[i] >> 10) & 31];
        }
        P->w8 = w * 256 / 1000;
        P->crt = 256 - (int)(wf * (1 - 0.8f / 3) * 256);
        P->expo = (int)(powf(2, 1.42f * wf) * 256);
        /* o que so depende da regiao e do peso: uma vez (o DS faz ponto
           flutuante por software - refazer isto todo quadro custava 80 ms) */
        int32_t *bpx = nzm->bpx, *bpy = nzm->bpy;   /* (px x 3), (py x 10) das caixas, x 65536 */
        int nova = w != nzm->w_ant || memcmp(r, &nzm->reg, sizeof *r);
        if (nova) {
        nzm->reg = *r; nzm->w_ant = w;
        for (int bx = 0; bx < 32; bx++)
            bpx[bx] = (int32_t)(((r->u0 + r->uw * (bx * 8 + 4) / 256.0f) - 0.5f) * EF_RES_W / EF_RES_H * 3 * 65536);
        for (int by = 0; by < 48; by++)
            bpy[by] = (int32_t)(((1 - (r->v0 + r->vh * (by * 4 + 2) / 192.0f)) - 0.5f) * 10 * 65536);
               /* a carinha: frac((uv - 0,5) x (aspecto x 8, 8) - 0,5), em texels */
        for (int x = 0; x < 256; x++) {
            float f = ((r->u0 + r->uw * (x + 0.5f) / 256) - 0.5f) * (EF_RES_W / EF_RES_H) * 8 - 0.5f;
            P->tx[x] = (uint16_t)((int)floorf((f - floorf(f)) * 32) & 31);
        }
        for (int y = 0; y < 192; y++) {
            float f = (1 - (r->v0 + r->vh * (y + 0.5f) / 192) - 0.5f) * 8 - 0.5f;
            P->ty[y] = (uint16_t)((int)floorf((f - floorf(f)) * 32) & 31);
        }
               /* a lente (LensDistortion do URP, -0,31) */
        float li = -0.31f * wf * 100;
        float amt = 1.6f * (fabsf(li) > 1 ? fabsf(li) : 1);
        float th = (amt > 160 ? 160 : amt) * 0.0174533f, sg = 2 * tanf(th * 0.5f);
        for (int gy = 0; gy < 13; gy++)
            for (int gx = 0; gx < 9; gx++) {
                float u = r->u0 + r->uw * gx / 8.0f, v = r->v0 + r->vh * gy / 12.0f;
                float lu = 0, lv = 0;
                if (li < -0.001f) {
                    float rx = u - 0.5f, ry = v - 0.5f, ru = sqrtf(rx * rx + ry * ry);
                    if (ru > 1e-5f) { float f = (1 / th) * atanf(ru * sg) / ru; lu = rx * (f - 1); lv = ry * (f - 1); }
                }
                P->gdx[gy][gx] = (int32_t)(lu / r->uw * 256 * 256);
                P->gdy[gy][gx] = (int32_t)(lv / r->vh * 192 * 256);
            }
        }
               /* HorizontalBlockNoise: faixas de 32 px do original, +- I x 0,1 da largura */
        if (nova) {
            for (int yo = 0; yo < 96; yo++) nzm->hby[yo] = (uint16_t)((r->v0 + r->vh * (2 * yo + 1) / 192.0f) * EF_RES_H / 32);
            nzm->hbk = (int)(0.318f * wf * 0.1f / r->uw * 256 * 256);
        }
        for (int yo = 0; yo < 96; yo++)
            P->hbn[yo] = (int16_t)((((int)(nz_hash(nzm->hby[yo], quadro, 5) & 0xFFFF) - 32768) * nzm->hbk) >> 15);
               /* Boxes: 16 grades; a celula da grade i tem (16/(i+1)) / (3 x aspecto)
           de largura e (16/(i+1)) / 10 de altura - em uv da tela inteira. A
           celula de cada coluna e de cada linha sai separada (32 + 48 contas
           por grade); a cor se acumula por bloco de 8x4 da tela. */
        int16_t (*acc)[32][3] = nzm->acc;
        uint16_t *hit_ant = nzm->hit_ant;
        int16_t (*hc_ant)[3] = nzm->hc_ant;
        memset(nzm->acc, 0, sizeof nzm->acc);
        for (int i = 0; i < 16; i++) {
            uint32_t ha = nz_hash(i, quadro, 1), hc = nz_hash(i, quadro, 2);
            int32_t ox = (int32_t)((ha & 0xFFFF) * 10), oy = (int32_t)((hc & 0xFFFF) * 10);   /* x 65536 */
            int k = i + 1;                                      /* /16 */
            int cxs[32], cys[48];
            for (int bx = 0; bx < 32; bx++) cxs[bx] = (int)(((int64_t)(bpx[bx] + ox) * k) >> 20);
            for (int by = 0; by < 48; by++) cys[by] = (int)(((int64_t)(bpy[by] + oy) * k) >> 20);
            for (int by = 0; by < 48; by++) {
                /* a celula so muda de tempos em tempos ao longo da linha (e de
                   uma linha para a outra): o sorteio e a cor, so quando muda */
                if (by && cys[by] == cys[by - 1]) {
                    for (int bx = 0; bx < 32; bx++) {
                        int16_t *a3 = acc[by][bx];
                        const int16_t *ac = acc[by - 1][bx];
                        if (hit_ant[bx]) { a3[0] += (hc_ant[bx][0] - a3[0]) >> 1; a3[1] += (hc_ant[bx][1] - a3[1]) >> 1; a3[2] += (hc_ant[bx][2] - a3[2]) >> 1; }
                        (void)ac;
                    }
                    continue;
                }
                int cx_ant = 0x7FFFFFFF, hit = 0, hc3[3] = { 0, 0, 0 };
                for (int bx = 0; bx < 32; bx++) {
                    if (cxs[bx] != cx_ant) {
                        cx_ant = cxs[bx];
                        uint32_t hh = nz_hash((uint32_t)cx_ant * 31 + i, (uint32_t)cys[by], quadro * 7 + 3);
                        hit = (hh & 0xFFFF) < 6554;                      /* 10% */
                        if (hit) {
                            int hue = (int)((hh >> 16) * 256 >> 16);
                            for (int c = 0; c < 3; c++) {
                                int hx = (hue + (3 - c) * 256 / 3) & 255;
                                int vv = hx * 6 - 768; if (vv < 0) vv = -vv; vv -= 256; if (vv < 0) vv = 0; if (vv > 255) vv = 255;
                                hc3[c] = vv;
                            }
                        }
                    }
                    hit_ant[bx] = (uint16_t)hit;
                    hc_ant[bx][0] = (int16_t)hc3[0]; hc_ant[bx][1] = (int16_t)hc3[1]; hc_ant[bx][2] = (int16_t)hc3[2];
                    if (!hit) continue;
                    int16_t *a3 = acc[by][bx];
                    a3[0] += (hc3[0] - a3[0]) >> 1; a3[1] += (hc3[1] - a3[1]) >> 1; a3[2] += (hc3[2] - a3[2]) >> 1;
                }
            }
        }
        for (int by = 0; by < 48; by++)
            for (int bx = 0; bx < 32; bx++)
                P->box[by][bx] = (uint32_t)(acc[by][bx][0] | acc[by][bx][1] << 8 | acc[by][bx][2] << 16);
               /* faiscas: um bloco de 4 px do original acende se (n x 8,4 + rnd + 0,5)/2
           <= I. Um pixel de saida cobre ~7 deles: acende (meio branco) com a
           chance de UM - a media do que se veria, sem virar mancha */
        /* o ruido em z = 16 t muda inteiro a cada ~4 quadros: nada a
           interpolar - uma grade de 5x4, nova a cada quadro (5 ms) */
        float I = 0.2f * wf;
        uint16_t prg[4][5];
        for (int gy = 0; gy < 4; gy++)
            for (int gx = 0; gx < 5; gx++) {
                int32_t o2[2];
                float u = r->u0 + r->uw * (gx + 0.5f) / 5, v = 1 - (r->v0 + r->vh * (gy + 0.5f) / 4);
                o2[0] = (int32_t)(snoise_val(2 * u, 2 * v, 16.0f * t) * 65536.0f);
                float pr = 2 * I - 0.5f - 8.4f * (o2[0] / 65536.0f);
                prg[gy][gx] = (uint16_t)(pr <= 0 ? 0 : pr >= 1 ? 65535 : pr * 65535);
            }
        for (int yo = 0; yo < 96; yo++) {
            int gy = yo * 4 / 96;
            for (int bx = 0; bx < 16; bx++) {
                uint16_t m = 0;
                for (int k = 0; k < 8; k++) {
                    int xo = bx * 8 + k;
                    uint16_t pr = prg[gy][xo * 5 / 128];
                    if (pr && (nz_hash(xo, yo, quadro + 999) & 0xFFFF) < pr) m |= 1 << k;
                }
                P->faisca[yo][bx] = m;
            }
        }
    }
    ef_perfil[0] = cpuGetTiming();
       for (int yo = ya; yo < yb; yo++) nz_linha(dst + yo * 128, src, yo);
   }

/* O slot de cada tela: o estado do efeito que esta rodando nela. */
typedef struct {
    int tipo;
    union { dz_mem_t dz; wd_mem_t wd; ps_mem_t ps; nz_mem_t nz; } u;
} ef_slot_t;
int ef_slot_tam(void) { return (int)sizeof(ef_slot_t); }
static void ef_usa(int id, int tipo)
{
    /* (sem ef_memoria() nao ha onde guardar: quem chama TEM de dar a memoria
       - uma copia na RAM custaria ~80 KB de heap) */
    ef_slot_t *sl = (ef_slot_t *)ef_mem + id;
    if (sl->tipo != tipo) {               /* outro efeito: tudo sera refeito */
        /* zera o slot inteiro (de 32 em 32 bits: pode ser VRAM) - o lixo do
           efeito anterior nao pode virar estado deste */
        for (uint32_t *z = (uint32_t *)&sl->u, *f = (uint32_t *)(&sl->u + 1); z < f; z++) *z = 0;
        sl->tipo = tipo;
        ef_regiao_t zero = { -1, -1, -1, -1 };
        switch (tipo) {
        case EF_T_DIZZY: sl->u.dz.c.ok = 0; sl->u.dz.c.D = 0.2f; sl->u.dz.reg = zero; break;
        case EF_T_OD:    sl->u.dz.c.ok = 0; sl->u.dz.c.D = 0.1f; sl->u.dz.reg = zero; break;
        case EF_T_WEED:  sl->u.wd.tab_ok = 0; sl->u.wd.w_ant = -1; sl->u.wd.lens_w = -1; sl->u.wd.c.ok = 0; sl->u.wd.c.D = 0.5f; break;
        case EF_T_PSY:   sl->u.ps.reg_ok = 0; sl->u.ps.w_ant = -1; sl->u.ps.c.ok = 0; sl->u.ps.c.D = 0.5f; break;
        case EF_T_NOISY: sl->u.nz.w_ant = -1; sl->u.nz.reg = zero; break;
        }
    }
    dzm = &sl->u.dz; wdm = &sl->u.wd; psm = &sl->u.ps; nzm = &sl->u.nz;
}

/* Os quadrados da erva desenhados por software numa tela de 128x96 (16 bits):
   no jogo as duas telas do DS precisam deles, e a VRAM de sprites de baixo
   (16 KB) ja e dos botoes. Mistura pre-multiplicada (One, OneMinusSrcAlpha),
   como o shader; a cor e a do ef_weed_cor. */
void ef_weed_quadrados16(uint16_t *dst, const ef_regiao_t *r, int w)
{
    /* ponto flutuante so por quadrado; por pixel, inteiro (Q12): em float por
       pixel isto custava ~90 ms por tela e a erva engasgava */
    const float AS = EF_RES_W / EF_RES_H;
    for (int i = 0; i < WP_N; i++) {
        wp_t *p = &wp[i];
        float a = 1 - fabsf(2 * p->vida - 1); a = a * a * w / 1000.0f;
        int ai = (int)(a * 256);
        if (ai <= 0) continue;
        uint16_t cor = ef_weed_cor(p->cor * 24 / 1536, w);
        int cr = HR_L5[cor & 31], cg = HR_L5[(cor >> 5) & 31], cb = HR_L5[(cor >> 10) & 31];
        float cu = (p->x / AS + 1) * 0.5f, cv = 1 - (p->y + 1) * 0.5f;
        float ox = (cu - r->u0) / r->uw * 128, oy = (cv - r->v0) / r->vh * 96;
        float sx = 128 / (r->uw * AS * 2), sy = 96 / (r->vh * 2);   /* px por unidade do quad */
        float h = p->tam, rr = h * 1.4143f;
        int x0 = (int)(ox - rr * sx), x1 = (int)(ox + rr * sx) + 1;
        int y0 = (int)(oy - rr * sy), y1 = (int)(oy + rr * sy) + 1;
        if (x0 < 0) x0 = 0; if (x1 > 128) x1 = 128; if (y0 < 0) y0 = 0; if (y1 > 96) y1 = 96;
        if (x0 >= x1 || y0 >= y1) continue;
        float cs = cosf(p->ang), sn = sinf(p->ang);
        /* lx = dx cs + dy sn, ly = -dx sn + dy cs, com dx = (x+.5-ox)/sx e
           dy = -(y+.5-oy)/sy; em Q12, andando de pixel em pixel */
        int32_t ax = (int32_t)(cs / sx * 4096), ay = (int32_t)(-sn / sx * 4096);     /* por x */
        int32_t bx = (int32_t)(-sn / sy * 4096), by = (int32_t)(-cs / sy * 4096);    /* por y */
        float dx0 = (x0 + 0.5f - ox) / sx, dy0 = -(y0 + 0.5f - oy) / sy;
        int32_t lx0 = (int32_t)((dx0 * cs + dy0 * sn) * 4096), ly0 = (int32_t)((-dx0 * sn + dy0 * cs) * 4096);
        int32_t H = (int32_t)(h * 4096);
        for (int y = y0; y < y1; y++, lx0 += bx, ly0 += by) {
            int32_t lx = lx0, ly = ly0;
            uint16_t *d = dst + y * 128;
            for (int x = x0; x < x1; x++, lx += ax, ly += ay) {
                if (lx < -H || lx > H || ly < -H || ly > H) continue;
                uint16_t v = d[x];
                int r0 = HR_L5[v & 31], g0 = HR_L5[(v >> 5) & 31], b0 = HR_L5[(v >> 10) & 31];
                r0 += (cr - r0) * ai >> 8; g0 += (cg - g0) * ai >> 8; b0 += (cb - b0) * ai >> 8;
                d[x] = (uint16_t)(0x8000 | (HR_S8[b0] << 10) | (HR_S8[g0] << 5) | HR_S8[r0]);
            }
        }
    }
}


/* --------------------------------------------------------------------------
   Needy Girl Overdose (Ending_Needy): o Kyouizon e o Bleeding.

   Os dois perfis (fontes/efeitos/volumes.txt):
     Kyouizon: Vignette vermelho-escura (0,81; 0; 0), centro (0,5; 0,28 de
       baixo), intensidade 0,43, suavidade 1, arredondada (aspecto da tela);
       ColorBoost (matiz +0,054, brilho -0,11); Photopsia 1 em grade de 28;
       EdgeDetect 0,245 e HorizontalNoise 0,009 (no tamanho do DS nao se veem).
     Bleeding: ColorAdjustments (exposicao -0,45, filtro (0,915; 0; 0)) e
       Dizziness 0,083.

   O Kyouizon e feito em RESOLUCAO CHEIA, pela paleta: a conversa do JINE
   tem de continuar legivel (na meia resolucao dos outros efeitos o texto
   some). A vinheta vira L faixas (cada uma com a sua copia da paleta ja
   multiplicada), misturadas com pontilhado ordenado; as chamas da Photopsia
   sao mais NF cores. Com as cores que a tela usa (u), L = 255 / (u + NF).
   -------------------------------------------------------------------------- */
#define KY_NF 8
#define KY_NT (KY_NF + 1)                 /* as chamas e o preto das faixas */
static const uint8_t KY_BAYER[4][4] = { { 0, 8, 2, 10 }, { 12, 4, 14, 6 }, { 3, 11, 1, 9 }, { 15, 7, 13, 5 } };
/* As faixas laterais (px de cada lado; 0 = sem faixa). No original as chamas da
   Photopsia moram nos paineis, fora da janela do jogo: a coluna do DS e so o meio da
   tela e elas quase nunca chegavam nela. A faixa mostra o trecho |x| de 0,375 a 0,5
   (o painel) sobre preto, e entra em pontilhado 4x4 enquanto o peso sobe. */
int ef_ky_borda = 0;
#define KY_BORDA_W 300                    /* peso (quadros) ate a faixa fechar */
static uint8_t ky_map[5][256];            /* nivel da vinheta x cor da tela -> indice novo */
/* O que o ef_ky_faixas precisa saber da imagem: a recem-montada e a que esta na tela */
typedef struct { uint8_t u, ke; } ky_faixa_t;
static ky_faixa_t ky_novo[2], ky_tela[2];

/* a vinheta multiplica as cores EM GAMA (o jogo trabalha em gama: medido no
   video, a conta em cor linear nao bate) */
static uint16_t ky_mulg(uint16_t c, int fr, int fg, int fb)
{
    int r = (c & 31) * fr >> 8, g = ((c >> 5) & 31) * fg >> 8, b = ((c >> 10) & 31) * fb >> 8;
    return (uint16_t)(0x8000 | ((b > 31 ? 31 : b) << 10) | ((g > 31 ? 31 : g) << 5) | (r > 31 ? 31 : r));
}
static uint16_t ky_mul(uint16_t c, int fr, int fg, int fb)   /* em cor linear, f /256 */
{
    int r = HR_L5[c & 31] * fr >> 8, g = HR_L5[(c >> 5) & 31] * fg >> 8, b = HR_L5[(c >> 10) & 31] * fb >> 8;
    return (uint16_t)(0x8000 | (HR_S8[b > 255 ? 255 : b] << 10) | (HR_S8[g > 255 ? 255 : g] << 5) | HR_S8[r > 255 ? 255 : r]);
}

/* O miolo de uma linha do Kyouizon (entre as faixas das laterais), em ARM no
   ITCM: era a maior parte dos ~6 quadros por tela, e o surto do Needy
   redesenha as duas telas - o jogo engasgava e a musica estalava. A mesma conta
   do laco de antes, so sem as faixas. */
ITCM_CODE ARM_CODE __attribute__((noinline)) static void ky_linha(uint8_t *dl, const uint8_t *sl,
        int x0, int x1, const int32_t *dx2, int32_t dy2, const uint8_t *lev16, const uint8_t *bay,
        int Lm1, const int16_t *ax, const uint8_t *lado, const int *nb, int phw, int u)
{
    const int S = u + KY_NT;
    for (int x = x0; x < x1; x++) {
        int32_t D = (dx2[x] + dy2) >> 7;
        if (D > 1024) D = 1024;
        int l = (lev16[D] + bay[x & 3]) >> 4;
        if (l > Lm1) l = Lm1;
        int di = ax[x] - nb[lado[x]] + 512;
        if (di > 512 + 100 && di < 1024) {
            int m = ph_lut[di][3] * phw >> 8;
            if (m > bay[x & 3] * 16 + 8) {
                int k = ((di - 512) - 102) * KY_NF / 154;
                if (k < 0) k = 0;
                if (k >= KY_NF) k = KY_NF - 1;
                dl[x] = (uint8_t)(1 + l * S + u + k);
                continue;
            }
        }
        dl[x] = ky_map[l][sl[x]];
    }
}

volatile uint32_t ef_ky_sonda[3];   /* TESTE (PERF_SONDA): total, miolo, laterais */
/* Em pedacos: y0 == 0 prepara a tela (as cores, a paleta, a vinheta) e cada
   chamada faz as linhas y0..y1-1. Inteira ela levava ~7 quadros por tela e o
   jogo parava; as linhas de uma tela tem de vir em ordem e antes da outra tela
   (o preparo e um so, guardado aqui). */
void ef_kyouizon_tela(uint8_t *dst, const uint8_t *src, const uint16_t *pal, uint16_t *pout,
                      int w, uint32_t quadro, const ef_regiao_t *r, int y0, int y1)
{
    uint32_t sd0 = cpuGetTiming();
    static int u, L, borda, ke, phw, rid;
    static float rnd;
    static const int32_t *dx2;
    static const int16_t *ax;
    static const uint8_t *lado;
    static int16_t ab_c[1][9];                         /* |x| da celula da faixa, /512 */
    static uint8_t lev16[1025];                       /* f x (L-1) x 16, por D/512 */
    if (y0 == 0) {
    if (w < 0) w = 0;
    if (w > 1000) w = 1000;
    float wf = w / 1000.0f;
    /* as cores que a tela usa, por frequencia: as KY_U mais usadas ficam; as
       raras vao para a mais parecida delas. Assim sempre cabem 4 faixas de
       vinheta (com a tela inteira em 256 cores sobrava uma so e ela sumia). */
    static uint32_t conta[256];
    memset(conta, 0, sizeof conta);
    {
        const uint32_t *s4 = (const uint32_t *)src;
        for (int i = 0; i < 256 * 192 / 4; i++) {
            uint32_t v = s4[i];
            conta[v & 255]++; conta[(v >> 8) & 255]++; conta[(v >> 16) & 255]++; conta[v >> 24]++;
        }
    }
    enum { KY_U = 42 };                              /* 255 / (42 + 8) = 5 faixas */
    uint8_t lista[256]; u = 0;
    static uint8_t perto[256];                       /* cor da tela -> a que fica */
    {
        uint32_t c2[256];
        memcpy(c2, conta, sizeof c2);
        c2[0] = 0;
        while (u < KY_U) {
            int mi = -1; uint32_t mv = 0;
            for (int i = 1; i < 256; i++) if (c2[i] > mv) { mv = c2[i]; mi = i; }
            if (mi < 0) break;
            lista[u++] = (uint8_t)mi; c2[mi] = 0;
        }
        static uint8_t fica[256];
        memset(fica, 0, sizeof fica);
        for (int j = 0; j < u; j++) fica[lista[j]] = (uint8_t)(j + 1);
        for (int i = 1; i < 256; i++) {
            if (!conta[i]) continue;
            if (fica[i]) { perto[i] = (uint8_t)i; continue; }
            uint16_t c = pal[i];
            int r0 = c & 31, g0 = (c >> 5) & 31, b0 = (c >> 10) & 31, md = 1 << 30, mj = 0;
            for (int j = 0; j < u; j++) {
                uint16_t d = pal[lista[j]];
                int dr = (d & 31) - r0, dg = ((d >> 5) & 31) - g0, db = ((d >> 10) & 31) - b0;
                int e = dr * dr * 3 + dg * dg * 4 + db * db * 2;
                if (e < md) { md = e; mj = j; }
            }
            perto[i] = lista[mj];
        }
        perto[0] = 0;
    }
    L = 255 / (u + KY_NT);
    if (L > 5) L = 5;
    if (L < 1) L = 1;
    /* a paleta: ColorBoost e entao a vinheta de cada faixa (0 = so a cor da
       vinheta, L-1 = sem vinheta) */
    if (!ph_lut_ok) ph_tabela();
    int dh = (int)(0.054f * 1536 * wf), dv = (int)(0.11f * 255 * wf);
    // O peso do Volume mistura TODOS os parametros com o padrao do URP (cor
    // preta, suavidade 0,2, centro no meio), nao so a intensidade: com peso
    // baixo a vinheta e fraca e escura, e o vermelho so aparece no alto.
    // MEDIDO no video (tools: scratchpad ky/ajusta.py, 2288 pontos claros):
    // vermelho 0,71 em gama onde a vinheta e cheia
    const int vr = (int)(222 * wf), vg = 0, vb = 0;   /* (0,87 w; 0; 0) /256 */
    // as faixas cobrem so a variacao que existe neste quadro: do f do canto
    // mais distante ate 1. Com peso baixo elas ficam quase iguais e o
    // pontilhado entre elas nao aparece (com faixas fixas virava granulado)
    float k = 6.3f * wf * wf * wf;                   /* medido: sobe tarde e forte */
    float dmax = 0;
    {
        float ux[2] = { r->u0, r->u0 + r->uw }, vy[2] = { r->v0, r->v0 + r->vh };
        for (int a = 0; a < 2; a++) for (int b = 0; b < 2; b++) {
            float dx = (ux[a] - 0.5f) * 1920.0f / 1080.0f, dy = vy[b] - 0.84f;
            if (dx * dx + dy * dy > dmax) dmax = dx * dx + dy * dy;
        }
    }
    float fmin = expf(-k * dmax);
    pout[0] = pal[0];
    for (int l = 0; l < L; l++) {
        int f = L > 1 ? (int)((fmin + (1 - fmin) * l / (L - 1)) * 256) : 256;
        int fr = vr + (256 - vr) * f / 256, fg = vg + (256 - vg) * f / 256, fb = vb + (256 - vb) * f / 256;
        int base = 1 + l * (u + KY_NT);
        pout[base + u + KY_NF] = 0x8000;        /* o preto da faixa */
        for (int j = 0; j < u; j++) {
            uint16_t c = cb_cor(pal[lista[j]], dh, dv);
            pout[base + j] = ky_mulg(c, fr, fg, fb);
            ky_map[l][lista[j]] = (uint8_t)(base + j);
        }
        for (int k = 0; k < KY_NF; k++) {       /* as chamas: d de 0,2 a 0,5 */
            int di = 512 + (int)((0.2f + 0.3f * (k + 0.5f) / KY_NF) * 512);
            uint16_t c = (uint16_t)(0x8000 | (HR_S8[ph_lut[di][2]] << 10) | (HR_S8[ph_lut[di][1]] << 5) | HR_S8[ph_lut[di][0]]);
            pout[base + u + k] = ky_mulg(c, fr, fg, fb);
        }
        ky_map[l][0] = 0;
        for (int i = 1; i < 256; i++) if (conta[i] && perto[i] != i) ky_map[l][i] = ky_map[l][perto[i]];
    }
    for (int i = 1 + L * (u + KY_NT); i < 256; i++) pout[i] = pal[i];
    borda = ef_ky_borda;
    ke = w * 16 / KY_BORDA_W;
    if (ke > 16) ke = 16;
    {   /* para o ef_ky_faixas, valendo quando esta imagem for para a tela */
        int id = r->v0 > 0.25f;
        ky_novo[id].u = (uint8_t)u; ky_novo[id].ke = (uint8_t)ke;
    }
    /* a vinheta: d = |uv - c| x 1,29 w, d.x x aspecto; f = (1 - d.d)^5 */
    // As tabelas por coluna so dependem da regiao (a de cima ou a de baixo):
    // feitas uma vez. Este processador nao tem conta com virgula no hardware, e
    // refeitas a cada desenho elas custavam caro.
    rid = r->v0 > 0.25f;
    static int32_t dx2_c[2][256];
    static int16_t ax_c[2][256]; static uint8_t lado_c[2][256];
    static uint8_t col_ok[2], ab_ok;
    if (!col_ok[rid]) {
        const float aspecto = 1920.0f / 1080.0f;
        for (int x = 0; x < 256; x++) {
            float uu = r->u0 + r->uw * (x + 0.5f) / 256;
            float d = (uu - 0.5f) * aspecto;
            dx2_c[rid][x] = (int32_t)(d * d * 65536);
            float xc = floorf(uu * 68.57f) / 68.57f - 0.5f;
            ax_c[rid][x] = (int16_t)(fabsf(xc) * 512); lado_c[rid][x] = xc > 0;
        }
        col_ok[rid] = 1;
    }
    if (!ab_ok) {
        for (int c = 0; c < 9; c++) ab_c[0][c] = (int16_t)((0.375f + 0.125f * (c + 0.5f) / 9) * 512);
        ab_ok = 1;
    }
    dx2 = dx2_c[rid];
    // A forma MEDIDA no video: uma gaussiana exp(-k D), k = 5,3, com o centro a
    // 0,84 da altura (o perfil diz 0,28 de baixo; a tela do jogo e outra).
    // Pelo peso: o Volume mistura intensidade (w) e suavidade (0,2 -> 1).
    {   // exp(-k i/512) = r^i: um expf e multiplicacoes inteiras (eram 1025 expf)
        const int topo = (L - 1) * 16;
        if (fmin >= 0.999f) memset(lev16, (uint8_t)topo, sizeof lev16);
        else {
            const int64_t UM = 1LL << 30;
            int64_t rq = (int64_t)(expf(-k / 512.0f) * (float)UM);
            int64_t fq = UM, fm = (int64_t)(fmin * (float)UM);
            int64_t inv = ((int64_t)topo << 32) / (UM - fm);
            for (int i = 0; i <= 1024; i++) {
                int64_t n = fq - fm;
                int v = n <= 0 ? 0 : (int)((n * inv + (1LL << 31)) >> 32);
                lev16[i] = (uint8_t)(v > topo ? topo : v);
                fq = (fq * rq) >> 30;
            }
        }
    }
    /* a Photopsia: celulas de 28 px (68,6 x 38,6 na tela inteira), chamas novas
       a cada quadro */
    ax = ax_c[rid]; lado = lado_c[rid];
    uint32_t qh = quadro * 2654435761U; qh ^= qh >> 15;
    rnd = (qh & 0xFFFF) / 65536.0f;
    phw = w * 256 / 1000;
    }                                                  /* o preparo (y0 == 0) */
    if (y1 > 192) y1 = 192;
    for (int y = y0; y < y1; y++) {
        float vv = r->v0 + r->vh * (y + 0.5f) / 192;          /* de cima */
        float dy = vv - 0.84f;
        int32_t dy2 = (int32_t)(dy * dy * 65536);
        int faixa = (int)(vv * 38.57f);
        float yc = (faixa + 0.5f) / 38.57f - 0.5f;
        int nb[2];
        for (int sd = 0; sd < 2; sd++) nb[sd] = (int)(0.4f * (ph_ruido(sd, 5 * (rnd * 100 + yc)) + 0.5f) * 512);
        const uint8_t *sl = src + y * 256;
        uint8_t *dl = dst + y * 256;
        const uint8_t *bay = KY_BAYER[y & 3];
        // o miolo de uma vez (ky_linha); as laterais com as faixas, aqui
        {
            int m0 = borda < 0 ? 0 : borda > 128 ? 128 : borda;
            uint32_t s1 = cpuGetTiming();
            ky_linha(dl, sl, m0, 256 - m0, dx2, dy2, lev16, bay, L - 1, ax, lado, nb, phw, u);
            ef_ky_sonda[1] += cpuGetTiming() - s1;
        }
        for (int x = 0; x < 256; x++) {
            if (x == borda && borda < 256 - borda) x = 256 - borda;   /* o miolo ja foi */
            if (x >= 256) break;
            int32_t D = (dx2[x] + dy2) >> 7;                   /* /512 */
            if (D > 1024) D = 1024;
            int l = (lev16[D] + bay[x & 3]) >> 4;
            if (l > L - 1) l = L - 1;
            int faixa_x = -1;                                  /* 0 = junto da conversa */
            if (x < borda) faixa_x = borda - 1 - x;
            else if (x >= 256 - borda) faixa_x = x - (256 - borda);
            if (faixa_x >= 0 && bay[x & 3] < ke) {
                // em celulas, como a Photopsia: 8,6 colunas no painel inteiro
                int cel = faixa_x * 9 / borda;
                int ab = ab_c[0][cel];
                int dib = ab - nb[x >= 128] + 512;
                uint8_t cor = (uint8_t)(1 + l * (u + KY_NT) + u + KY_NF);
                if (dib > 512 + 100 && dib < 1024) {
                    int k = ((dib - 512) - 102) * KY_NF / 154;
                    if (k < 0) k = 0;
                    if (k >= KY_NF) k = KY_NF - 1;
                    cor = (uint8_t)(1 + l * (u + KY_NT) + u + k);
                }
                dl[x] = cor;
                continue;
            }
            int di = ax[x] - nb[lado[x]] + 512;
            if (di > 512 + 100 && di < 1024) {
                int m = ph_lut[di][3] * phw >> 8;              /* 0..255 */
                if (m > bay[x & 3] * 16 + 8) {
                    int k = ((di - 512) - 102) * KY_NF / 154;
                    if (k < 0) k = 0;
                    if (k >= KY_NF) k = KY_NF - 1;
                    dl[x] = (uint8_t)(1 + l * (u + KY_NT) + u + k);
                    continue;
                }
            }
            dl[x] = ky_map[l][sl[x]];
        }
    }
    ef_ky_sonda[0] += cpuGetTiming() - sd0;
}

/* As faixas a cada quadro, como no original (56 mudancas/s medidas no video). O
   ef_kyouizon_tela leva 6 quadros por imagem, entao as chamas das faixas nao podem
   depender dele: isto roda no vblank e reescreve so as colunas das faixas, direto na
   VRAM. A mesma conta do ef_kyouizon_tela, em inteiros (sem float nem divisao aqui).
   O nivel da vinheta de cada ponto vem do indice que ja esta la. */
volatile int ef_ky_vivo = 0;
static uint16_t *ky_vram[2];
static uint16_t ky_inv[2];                /* 65536 / (u + KY_NT) */
static int16_t ky_ab[9];                  /* |x| da celula, /512 */
static uint8_t ky_cel[32];                /* distancia da conversa -> celula */
static int ky_lb;                         /* a largura da faixa, par */

void ef_ky_faixas_pega(void *top, void *bot)
{
    ky_vram[0] = top; ky_vram[1] = bot;
    ky_lb = ef_ky_borda & ~1;
    if (ky_lb > 32) ky_lb = 32;
    if (ky_lb <= 0) { ef_ky_vivo = 0; return; }
    for (int i = 0; i < 2; i++) {
        ky_tela[i] = ky_novo[i];
        ky_inv[i] = (uint16_t)(65536 / (ky_tela[i].u + KY_NT) + 1);
    }
    for (int c = 0; c < 9; c++) ky_ab[c] = (int16_t)((0.375f + 0.125f * (c + 0.5f) / 9) * 512);
    for (int i = 0; i < ky_lb; i++) ky_cel[i] = (uint8_t)(i * 9 / ky_lb);
    ef_ky_vivo = 1;
}

/* o ph_ruido em inteiros: y em 16.16, volta em /32768 */
ITCM_CODE ARM_CODE __attribute__((noinline)) static int ky_ruido_i(int lado, int32_t y)
{
    int j = y >> 16, g[2];
    int32_t f = y & 0xFFFF;
    for (int i = 0; i < 2; i++) {
        uint32_t x = (uint32_t)(j + i) * 73856093U ^ (uint32_t)(lado + 7) * 19349663U;
        x ^= x >> 16; x *= 0x7feb352dU; x ^= x >> 15; x *= 0x846ca68bU; x ^= x >> 16;
        g[i] = (int)(x & 0xFFFF) - 32768;
    }
    int32_t q = f >> 4;                                  /* /4096 */
    int32_t c = (q * 6) - (15 << 12);                    /* 6f - 15 */
    c = ((q * c) >> 12) + (10 << 12);                    /* f (6f - 15) + 10 */
    int32_t fd = (((((q * q) >> 12) * q) >> 12) * c) >> 12;
    int32_t a = (g[0] * f) >> 16, b = (g[1] * (f - 65536)) >> 16;
    return a + (((b - a) * fd) >> 12);
}

ITCM_CODE ARM_CODE void ef_ky_faixas(uint32_t quadro)
{
    if (!ef_ky_vivo) return;
    const int lb = ky_lb;
    uint32_t qh = quadro * 2654435761U; qh ^= qh >> 15;
    int32_t r100 = (int32_t)(qh & 0xFFFF) * 100;         /* rnd x 100, em 16.16 */
    uint8_t off[2][9];
    int fx_ant = -1;
    for (int id = 0; id < 2; id++) {
        // Uma tela por vblank, alternando: as duas juntas, com a faixa larga,
        // tomavam quase o quadro inteiro dentro da interrupcao e o laco do jogo
        // parava de rodar - no teclado do dia 30 nenhuma tecla nem toque
        // respondia mais (a tela continuava animando). Cada tela fica a 30 Hz.
        if ((int)(quadro & 1) != id) continue;
        const int ke = ky_tela[id].ke;
        if (ke <= 0) continue;
        const int u = ky_tela[id].u, S = u + KY_NT, inv = ky_inv[id];
        uint16_t *vr = ky_vram[id];
        fx_ant = -1;
        for (int y = 0; y < 192; y++) {
            int gy = y + id * 192;
            int fx = ((2 * gy + 1) * 3291) >> 16;            /* (gy + 0,5) / 384 x 38,57 */
            if (fx != fx_ant) {
                fx_ant = fx;
                int32_t yc = (2 * fx + 1) * 850 - 32768;     /* (fx + 0,5) / 38,57 - 0,5 */
                int32_t yq = 5 * (r100 + yc);
                for (int sd = 0; sd < 2; sd++) {
                    int nb = (205 * (ky_ruido_i(sd, yq) + 16384)) >> 15;
                    for (int c = 0; c < 9; c++) {
                        int dib = ky_ab[c] - nb + 512;
                        int o = u + KY_NF;                   /* o preto */
                        if (dib > 612 && dib < 1024) {
                            int k = ((dib - 614) * 3405) >> 16;   /* x KY_NF / 154 */
                            if (k < 0) k = 0;
                            if (k >= KY_NF) k = KY_NF - 1;
                            o = u + k;
                        }
                        off[sd][c] = (uint8_t)o;
                    }
                }
            }
            const uint8_t *bay = KY_BAYER[y & 3];
            uint16_t *l = vr + y * 128;
            for (int sd = 0; sd < 2; sd++) {
                int x0 = sd ? 256 - lb : 0;
                const uint8_t *of = off[sd];
                for (int i = 0; i < lb; i += 2) {
                    int x = x0 + i;
                    /* i e a distancia da borda de dentro: a esquerda ela conta ao contrario */
                    int c0 = ky_cel[sd ? i : lb - 1 - i], c1 = ky_cel[sd ? i + 1 : lb - 2 - i];
                    uint32_t v = l[x >> 1];
                    uint32_t a = v & 255, b = v >> 8;
                    if (a && bay[x & 3] < ke) a = 1 + (((a - 1) * inv) >> 16) * S + of[c0];
                    if (b && bay[(x + 1) & 3] < ke) b = 1 + (((b - 1) * inv) >> 16) * S + of[c1];
                    l[x >> 1] = (uint16_t)(a | (b << 8));
                }
            }
        }
    }
}

/* O Bleeding na paleta. MEDIDO no video (13:40): quase um vermelho chapado -
   R = 125 + 0,15 R em gama, verde 13, azul 4 - a imagem so sugerida. Pelo peso.
   A Dizziness 0,083 e o ef_dizzy_tela. */
void ef_bleeding_pal(uint16_t *pout, const uint16_t *pal, int w)
{
    if (w < 0) w = 0;
    if (w > 1000) w = 1000;
    for (int i = 0; i < 256; i++) {
        uint16_t c = pal[i];
        int r = (c & 31) * 255 / 31, g = ((c >> 5) & 31) * 255 / 31, b = ((c >> 10) & 31) * 255 / 31;
        int r2 = 125 + r * 15 / 100;
        r = r + (r2 - r) * w / 1000; g = g + (13 - g) * w / 1000; b = b + (4 - b) * w / 1000;
        pout[i] = (uint16_t)(0x8000 | ((b * 31 / 255) << 10) | ((g * 31 / 255) << 5) | (r * 31 / 255));
    }
}
