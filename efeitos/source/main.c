// ROM de teste dos efeitos de tela.
//
// Cada cena pega quadros LIMPOS do video do jogo (bases.c, logo antes de o
// efeito ligar) e aplica por cima o efeito do port - o MESMO codigo do jogo
// (ngo/source/efeitos.c), com a mesma linha do tempo. A gravacao e posta lado a
// lado com o trecho do video em que o efeito liga (tools/compara_efeitos.py).
//
// Cenas de uma tela: a imagem em cima (o meio 4:3 da tela do original) e, em
// baixo, o nome, o instante do video e o custo. Cenas "duas telas": como no
// jogo - em cima a webcam, embaixo o JINE (o recorte que o jogo mostra).
// Antes de cada cena, meio segundo de magenta com c+1 faixas brancas: a marca
// para alinhar a gravacao e saber qual cena e.
//
// Teclas: L/R cena anterior/seguinte, A recomeca a cena, SELECT mostra a base
// sem efeito enquanto estiver apertado. Sem tecla, roda tudo em sequencia.
#include <nds.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "../../ngo/source/efeitos.h"
#include "bases.h"
#include <filesystem.h>

enum { EF_NADA, EF_HORROR, EF_GOCRAZY, EF_GOCRAZY16, EF_YUGAMI, EF_OD, EF_OD2, EF_OD3, EF_WEED, EF_PSYCHE, EF_PSYCHE2, EF_NOISY, EF_KYOU, EF_BLEED };

typedef struct {
    const char *nome, *orig;
    int base, base2, efeito, dur;    /* base2: a de baixo (-1: so uma tela); dur em quadros */
} cena_t;

static const cena_t CENAS[] = {
    { "horror (live DIE)",       "IOD 6:30 (base 1:40)", B_LIVE25, -1, EF_HORROR,  300 },
    { "GoCrazy: o do jogo hoje", "IOD 7:21.4",           B_MESA28, -1, EF_GOCRAZY, 1080 },
    { "GoCrazy exato, 2 telas",  "IOD 7:21.4",           B_CAM28, B_JINE28, EF_GOCRAZY16, 1080 },
    { "Yugami (Dizziness)",      "IOD 11:22.8",          B_ONDA29, -1, EF_YUGAMI,  270 },
    { "Depaz (overdose, OD)",    "OD 0:13.0",            B_DEPAZ, -1, EF_OD,  1164 },
    { "Dylsem (overdose, OD2)",  "OD 0:50.0",            B_DYLSEM, -1, EF_OD2, 1164 },
    { "Hiprorin (overdose, OD3)", "OD 1:31.0",           B_HIPRORIN, -1, EF_OD3, 1164 },
    { "Erva (Weed)",             "OD 2:01.0",            B_ERVA, -1, EF_WEED, 1164 },
    { "Magic Paper (Psyche)",    "OD 2:35.8 (psyche5)",  B_MAGIC, -1, EF_PSYCHE, 1293 },
    { "Magic Paper, meia resol.", "OD 2:35.8 (psyche5)", B_MAGIC, -1, EF_PSYCHE2, 1293 },
    { "Noisy (dia 26)",          "IOD 4:48.9",           B_NOISY26, -1, EF_NOISY, 300 },
    { "Kyouizon (Needy)",        "TODOS 12:40.4",        B_NEEDY, -1, EF_KYOU, 1440 },
    { "Bleeding (Needy)",        "TODOS 13:38.8",        B_NEEDY, -1, EF_BLEED, 240 },
};

/* O deslocamento de cada linha (HorizontalNoise etc.): o DMA 0 escreve o
   BG3X de cima a cada HBlank, de uma tabela por quadro. Duas tabelas: a que
   o DMA le e a que o quadro seguinte prepara. */
static int32_t hdma_tab[2][192] __attribute__((aligned(32)));
static volatile int hdma_vez = 0, hdma_on = 0;
static void hdma_quadro(void)            /* no vblank: comeca a tabela pronta */
{
    /* so mexe no canal 0 se for nosso: a leitura do cartao (o video do Magic
       Paper) tambem usa DMA, e zerar o canal no meio dela travava a ROM */
    static int ligado = 0;
    if (!hdma_on) { if (ligado) { DMA_CR(0) = 0; ligado = 0; } return; }
    DMA_CR(0) = 0;
    ligado = 1;
    const int32_t *t = hdma_tab[hdma_vez];
    REG_BG3X = t[0];
    DMA_SRC(0) = (uint32_t)(t + 1);
    DMA_DEST(0) = (uint32_t)&REG_BG3X;
    DMA_CR(0) = DMA_ENABLE | DMA_REPEAT | DMA_START_HBL | DMA_32_BIT | DMA_SRC_INC | DMA_DST_RESET | 1;
}
#define N_CENAS ((int)(sizeof CENAS / sizeof CENAS[0]))
#define MARCA 30                     /* quadros de magenta antes da cena */

static uint8_t tela[256 * 192] __attribute__((aligned(32)));
static uint16_t gc_cima[EF_GC_W * EF_GC_H] __attribute__((aligned(32)));
static uint16_t gc_baixo[EF_GC_W * EF_GC_H] __attribute__((aligned(32)));
static uint16_t pal[256] __attribute__((aligned(32)));
static int32_t an_h[EF_AN_GY][EF_AN_GX];
static uint8_t an_cov[256];
static int bg16_cima, bg16_baixo;    /* os BG2 de 16 bits 128x128 */
static uint16_t *vram16_baixo;

static volatile int vbl = 0;
static void hdma_quadro(void);
/* o DMA das linhas e rearmado AQUI, todo vblank: no laco, um quadro pesado
   o deixava seguir lendo alem da tabela (linhas cinzas pela tela) */
/* Buffer duplo da meia resolucao (128x96 em 16 bits, 24 KB): o BG2 de cima
   mostra a base 4 (64 KB) ou a 6 (96 KB) do banco A; a de tras e desenhada
   aos poucos e so troca no vblank, pronta - escrevendo na que esta na tela, a
   emenda entre o quadro novo e o velho piscava embaixo. */
static volatile int db_pend = -1, db_frente = 4;
static int db_linha = 0;
static void db_vbl(void)
{
    if (db_pend >= 0) {
        REG_BG2CNT = BG_BMP16_128x128 | BG_BMP_BASE(db_pend);
        db_frente = db_pend;
        db_pend = -1;
    }
}
/* a parte de tras; NULL enquanto a troca anterior nao aconteceu */
static uint16_t *db_tras(void)
{
    if (db_pend >= 0) return NULL;
    return (uint16_t *)BG_GFX + (db_frente == 4 ? 6 : 4) * 8192;
}
/* acabou a tela de tras: troca no proximo vblank */
static void db_pronto(void) { db_pend = db_frente == 4 ? 6 : 4; db_linha = 0; }
static void db_base4(void)          /* as outras cenas usam a base 4 */
{
    if (db_frente != 4 || db_pend >= 0) {
        db_pend = -1; db_frente = 4; db_linha = 0;
        REG_BG2CNT = BG_BMP16_128x128 | BG_BMP_BASE(4);
    }
}
static void on_vbl(void) { vbl++; hdma_quadro(); db_vbl(); }

static void mostra(const uint8_t *pix, const uint16_t *p)
{
    DC_FlushRange(pix, 256 * 192);
    DC_FlushRange(p, 512);
    dmaCopy(pix, BG_GFX, 256 * 192);
    dmaCopy(p, BG_PALETTE, 512);
}

static void sprites(int on)
{
    for (int i = 0; i < 12; i++) {
        oamSet(&oamMain, i, (i & 3) * 64, (i >> 2) * 64, 0, 0, SpriteSize_64x64,
               SpriteColorFormat_256Color, SPRITE_GFX + i * 2048, -1, false, !on,
               false, false, true);
        oamSetBlendMode(&oamMain, i, SpriteMode_Blended);
    }
}

static void afim(int ang, int esc, int jx, int jy)
{
    static int ant[4] = { -99999 };
    if (ang == ant[0] && esc == ant[1] && jx == ant[2] && jy == ant[3]) return;   /* ver afim16 */
    ant[0] = ang; ant[1] = esc; ant[2] = jx; ant[3] = jy;
    bgSetCenter(3, 128, 96);
    bgSetScroll(3, 128 + jx, 96 + jy);
    bgSetRotateScale(3, ang, esc, esc);
    bgUpdate();
}

/* as camadas de 16 bits: 128x96 ampliado 2x, com o giro */
static int afim16_ant = -99999;
static void afim16(int ang)
{
    /* so quando muda: gravar os registradores afins no meio da varredura faz
       o DS recomecar a imagem do topo dali para baixo (o "flash" embaixo) */
    if (ang == afim16_ant) return;
    afim16_ant = ang;
    int ids[2] = { bg16_cima, bg16_baixo };
    for (int i = 0; i < 2; i++) {
        bgSetCenter(ids[i], 128, 96);
        bgSetScroll(ids[i], 64, 48);
        bgSetRotateScale(ids[i], ang, 128, 128);
    }
    bgUpdate();
}

/* os quadrados da erva: 24 bitmaps de 32x32 a 64 KB do banco B */
#define QUAD_GFX (SPRITE_GFX + 32768)
/* o BG2 de cima: 128x128 a 64 KB (o GoCrazy) ou 256x256 a partir do 0 (a
   erva - em cima do BG3, que fica escondido) */
static void bg2_tela_cheia(int sim)
{
    static int ant = 0;
    if (sim == ant) return;
    ant = sim;
    if (sim) {
        REG_BG2CNT = BG_BMP16_256x256 | BG_BMP_BASE(0);
        bgSetCenter(bg16_cima, 0, 0); bgSetScroll(bg16_cima, 0, 0);
        bgSetRotateScale(bg16_cima, 0, 256, 256);
        bgUpdate();
        afim16_ant = -99999;
    } else { REG_BG2CNT = BG_BMP16_128x128 | BG_BMP_BASE(4); db_frente = 4; db_pend = -1; db_linha = 0; }
}

/* qual camada aparece: 0 = a de 8 bits em cima e o console embaixo;
   1 = as duas de 16 bits (cena de duas telas); 2 = 16 bits em cima e o console */
static void camadas(int duas)
{
    if (duas == 1) { bgHide(3); bgShow(bg16_cima); bgShow(bg16_baixo); bgHide(0 + 4); }
    else if (duas == 2) { bgHide(3); bgShow(bg16_cima); bgHide(bg16_baixo); bgShow(0 + 4); }
    else { bgShow(3); bgHide(bg16_cima); bgHide(bg16_baixo); bgShow(0 + 4); }
}

/* O tranco do DORotate(2.6 graus, OutBounce) do dia 28, como no jogo. */
static const int8_t QUIQUE[31] = {
     10, 30, 55, 80, 100, 112, 118, 116, 108,  98,
     90,  86,  86,  90,  96, 102, 105, 104, 101,  98,
     96,  96,  98, 100, 101, 101, 100, 100, 100, 100, 100
};

/* um quadro da cena c, f quadros depois de comecar; cru = sem efeito */
static float peso;
static int ms_grade, ms_efeito;          /* quanto custou o ultimo quadro */
static int ms_et[3];                     /* leitura, arrasto, ampliacao */
static int passo;                        /* 1: mudou o terco (20/s): hora de recalcular */
static void quadro(const cena_t *c, int f, int cru)
{
    const uint8_t *bp = base_pix[c->base];
    const uint16_t *bpal = base_pal[c->base];
    peso = 0;
    hdma_on = 0;                     /* so as overdoses mexem nas linhas */
    if (c->efeito == EF_GOCRAZY16) {
        int w = cru ? 0 : ef_peso_gocrazy(f);
        peso = w / 1000.0f;
        int dq = f - 72, giro = cru || dq < 0 ? 0 : dq > 30 ? 100 : QUIQUE[dq];
        sprites(0); bgSetMosaic(0, 0);
        camadas(1);
        db_base4();
        afim16(237 * giro / 100);
        // como no jogo (an_tick): meia tela por volta do laco, na ordem cima
        // 1a metade, cima 2a, baixo 1a, baixo 2a
        static int vez = 0;
        static float ts;
        {
            extern uint32_t ef_perfil[4];
            int baixo = vez >> 1, metade = vez & 1;
            const ef_regiao_t *rg = baixo ? &EF_REG_JINE28 : &EF_REG_CAM28;
            int b = baixo ? c->base2 : c->base;
            uint16_t *vr = baixo ? vram16_baixo : (uint16_t *)bgGetGfxPtr(bg16_cima);
            if (!metade) {
                ts = vbl / 60.0f;
                cpuStartTiming(0);
                ef_aneis_grade(baixo, an_h, rg, ts);
                ms_grade = cpuEndTiming() / 33514;
                ef_perfil[0] = ef_perfil[1] = ef_perfil[2] = 0;
            }
            cpuStartTiming(0);
            ef_gocrazy16(vr, base_pix[b], base_pal[b], w, ts, rg, (const int32_t (*)[17])an_h,
                         metade * EF_GC_H / 2, (metade + 1) * EF_GC_H / 2);
            ms_efeito = cpuEndTiming() / 33514;
            ms_et[0] = ef_perfil[0] / 33514; ms_et[1] = ef_perfil[1] / 33514; ms_et[2] = ef_perfil[2] / 33514;
            vez = (vez + 1) & 3;
        }
        return;
    }
    if ((c->efeito == EF_PSYCHE || c->efeito == EF_PSYCHE2) && !cru) {
        int meia = c->efeito == EF_PSYCHE2;
        // 1,2 s do efeito subindo sobre a mesa; depois o video (30 quadros/s,
        // do cartao), como o VideoPlayer do jogo. A tela inteira por volta.
        static FILE *fv = NULL;
        static uint8_t vpix[256 * 192] __attribute__((aligned(32)));
        static uint16_t vpal[256];
        static int vq = -1;
#ifndef SEM_VIDEO
        if (!fv) fv = fopen("psy5.bin", "rb");
#endif
        int w = ef_peso_psyche(f);
        peso = w / 1000.0f;
        const uint8_t *src = bp;
        const uint16_t *spal = bpal;
        if (f < 6) vq = -1;
        // o video comeca 0,35 s depois de o peso chegar a 1 (medido: o
        // VideoPlayer leva esse tempo para soltar o primeiro quadro)
        if (f >= 93 && fv) {
            int q = (f - 93) / 2;                 /* 30 quadros/s */
            if (q > 599) q = 599;
            if (q != vq && (!meia || db_linha == 0)) {   /* um quadro do video por tela */
                cpuStartTiming(0);
                fseek(fv, (long)q * (512 + 49152), SEEK_SET);
                fread(vpal, 1, 512, fv);
                fread(vpix, 1, 49152, fv);
                ms_grade = cpuEndTiming() / 33514;   /* (a leitura do cartao) */
                vq = q;
            }
            src = vpix; spal = vpal;
        }
        if (meia) {                       /* 128x96, o hardware amplia 2x */
            bg2_tela_cheia(0);
            camadas(2);
            afim16(0);
        } else {
            bg2_tela_cheia(1);
            camadas(2);
        }
        cpuStartTiming(0);
        if (meia) {
            uint16_t *tr = db_tras();
            if (tr) {
                ef_psyche_fundo(0, tr, 128, src, spal, w, vbl / 60.0f, &EF_REG_43, db_linha, db_linha + 24);
                db_linha += 24;
                if (db_linha >= 96) db_pronto();
            }
        } else {
            db_base4();
            ef_psyche_fundo(0, (uint16_t *)BG_GFX, 256, src, spal, w, vbl / 60.0f, &EF_REG_43, 0, 192);
        }
        ms_efeito = cpuEndTiming() / 33514;
        { extern uint32_t ef_perfil[4]; ms_et[0] = ef_perfil[0] / 33514; ms_et[1] = ef_perfil[1] / 33514; ms_et[2] = (ef_perfil[2] - ef_perfil[1]) / 33514; ms_grade = (ef_perfil[3] - ef_perfil[2]) / 33514; }
        return;
    }
    if (c->efeito == EF_NOISY && !cru) {
        // o IOD liga o Noisy com o peso ja em 1, por ~4 s (Constants.SLOW) e
        // o tira de uma vez (ResetShader). Meia resolucao com buffer duplo.
        int w = f < 240 ? 1000 : 0;
        peso = w / 1000.0f;
        bg2_tela_cheia(0);
        camadas(2);
        afim16(0);
        static int f_ant = -1;
        if (f < f_ant) db_linha = 0;
        f_ant = f;
        cpuStartTiming(0);
        uint16_t *tr = db_tras();
        if (tr) {
            ef_noisy_fundo(0, tr, bp, bpal, w, vbl / 60.0f, vbl / 2, &EF_REG_43, db_linha, db_linha + 48);
            { extern uint32_t ef_perfil[4]; ms_et[db_linha ? 1 : 0] = ef_perfil[0] / 33514; ms_et[2] = db_linha; }
            db_linha += 48;
            if (db_linha >= 96) db_pronto();
        }
        ms_efeito = cpuEndTiming() / 33514;
        return;
    }
    if (c->efeito == EF_WEED && !cru) {
        // o peso e o das overdoses (InExpo 1,2 s, 2,2 s, 16 s). Os quadrados
        // andam todo quadro (sprites); o fundo em 4 faixas, ~15 vezes por s
        static int f_ant = -1, faixa = 0, w_cor = -1;
        int w = ef_peso_dose(f);
        peso = w / 1000.0f;
        int novo = f < f_ant || f_ant < 0;
        if (novo) { ef_weed_reinicia(); faixa = 0; }
        float ts = vbl / 60.0f;
        cpuStartTiming(0);
        ef_weed_passo((f_ant < 0 ? 1 : f - f_ant) / 60.0f, ts, 12345);
        f_ant = f;
        ms_grade = cpuEndTiming() / 33514;
        // o fundo em meia resolucao (128x96, o hardware amplia 2x), em faixas
        // de 24 linhas na tela de tras; os quadrados (sprites) a 60/s
        bg2_tela_cheia(0);
        camadas(2);
        afim16(0);
        cpuStartTiming(0);
        if (novo) db_linha = 0;
        {
            uint16_t *tr = db_tras();
            if (tr) {
                ef_weed_fundo(0, tr, 128, bp, bpal, w, ts, &EF_REG_43, db_linha, db_linha + 24);
                db_linha += 24;
                if (db_linha >= 96) db_pronto();
            }
        }
        ms_efeito = cpuEndTiming() / 33514;
        (void)faixa;
        // as cores dos quadrados (com a exposicao) so quando o peso muda
        if (w / 16 != w_cor) {
            w_cor = w / 16;
            for (int k = 0; k < 24; k++) {
                uint16_t cor = ef_weed_cor(k, w);
                uint16_t *g = QUAD_GFX + k * 1024;
                for (int i = 0; i < 1024; i++) g[i] = cor;
            }
        }
        static ef_quad_t q[32];
        int n = ef_weed_sprites(q, 32, &EF_REG_43, w);
        for (int i = 0; i < 32; i++) {
            if (i >= n) { oamClearSprite(&oamMain, 20 + i); continue; }
            // o quadrado de 32 px escalado para o lado dele (256/s = 1/escala)
            int esc = 32 * 256 / (q[i].lado > 4 ? q[i].lado : 4);
            oamRotateScale(&oamMain, i, q[i].ang, esc, esc);
            oamSet(&oamMain, 20 + i, q[i].x - 32, q[i].y - 32, 0, q[i].alfa, SpriteSize_32x32,
                   SpriteColorFormat_Bmp, QUAD_GFX + q[i].matiz * 1024, i, true, false,
                   false, false, false);
        }
        return;
    }
    for (int i = 0; i < 32; i++) oamClearSprite(&oamMain, 20 + i);
    bg2_tela_cheia(0);
    camadas(0);
    if (cru || c->efeito == EF_NADA) {
        sprites(0); bgSetMosaic(0, 0); afim(0, 256, 0, 0);
        mostra(bp, bpal);
        return;
    }
    switch (c->efeito) {
    case EF_HORROR:
        // o volume horror tem peso 1 no jogo; os 0,13 estao dentro do hr_cor
        peso = 1;
        for (int i = 0; i < 256; i++) pal[i] = hr_cor(bpal[i]);
        mostra(bp, pal);
        break;

    case EF_GOCRAZY: {
        // a versao que esta no jogo hoje (8 bits, aneis em sprites)
        int w = ef_peso_gocrazy(f);
        peso = w / 1000.0f;
        int dh = 353 * w / 1000, dv = 133 * w / 1000;
        for (int i = 0; i < 256; i++) {
            uint16_t b = bpal[i];
            int r = HR_L5[b & 31], g = HR_L5[(b >> 5) & 31], bb = HR_L5[(b >> 10) & 31];
            int L = (54 * r + 183 * g + 19 * bb) >> 8;
            int fl = 2 * (L < 255 - L ? L : 255 - L);
            an_cov[i] = (uint8_t)(fl * w * 17 / (1000 * 256));
            pal[i] = cb_cor(b, dh, dv);
        }
        for (int k = 0; k < EF_AN_N; k++) SPRITE_PALETTE[200 + k] = ef_matiz(k, dh, dv);
        int dq = f - 72, giro = dq < 0 ? 0 : dq > 30 ? 100 : QUIQUE[dq];
        int amp = 6 * w / 1000, mos = 9 * w / 1000, esc = 256 - 80 * w / 1000;
        int jx = amp ? (rand() % (2 * amp + 1)) - amp : 0;
        int jy = amp ? (rand() % (amp + 1)) - amp / 2 : 0;
        int ang = 237 * giro / 100;
        afim(ang, esc, jx, jy);
        if (mos) bgMosaicEnable(3); else bgMosaicDisable(3);
        bgSetMosaic(mos, mos / 4);
        oamSetMosaic(mos, mos / 4);
        if (passo) {
            uint8_t mapa[EF_AN_N];
            for (int k = 0; k < EF_AN_N; k++) mapa[k] = (uint8_t)(200 + k);
            int sn = sinLerp((s16)ang), cs = cosLerp((s16)ang), af[6];
            af[0] = (cs * esc) >> 12; af[1] = (-sn * esc) >> 12;
            af[2] = (sn * esc) >> 12; af[3] = (cs * esc) >> 12;
            af[4] = ((128 + jx) << 8) - (128 * af[0] + 96 * af[1]);
            af[5] = ((96 + jy) << 8) - (128 * af[2] + 96 * af[3]);
            ef_aneis_grade(0, an_h, &EF_REG_43, vbl / 60.0f);
            ef_aneis_tela(an_h, SPRITE_GFX, 1, bp, an_cov, mapa, af);
        }
        sprites(w > 0);
        mostra(bp, pal);
        break;
    }

    case EF_OD:
    case EF_OD2: {
        // os dois perfis (volumes2.txt): o Dylsem tem o CrtBlur inteiro, mais
        // blocos e nenhuma faixa (HorizontalBlockNoise)
        int od2 = c->efeito == EF_OD2;
        int w = ef_peso_dose(f);
        peso = w / 1000.0f;
        float crt = od2 ? 1.0f : 0.267f, rbn = od2 ? 0.32f : 0.163f;
        float hbn = od2 ? 0.0f : 0.475f, hn = 0.173f;
        // CrtBlur na media: cada canal 1/3 x 80% (o padrao de faixas e menor
        // que um pixel do DS); ColorBoost sat -0,14, brilho +0,16
        int m = 256 - (int)(crt * peso * (1.0f - 0.8f / 3.0f) * 256);
        int ds = -36 * w / 1000, dv = 41 * w / 1000;
        for (int i = 0; i < 240; i++) pal[i] = ef_cor_hsv(bpal[i], m, 0, ds, dv);
        // o fundo (indice 0): o que entra pela borda quando as faixas andam -
        // no original, a paisagem das laterais, cinza-escuro depois do efeito
        pal[0] = ef_cor_hsv(RGB15(13, 13, 16), m, 0, ds, dv);
        // as cores dos blocos: luz 1 x (1 + 0,654 x (matiz - 1)), com o boost
        for (int k = 0; k < 16; k++) {
            uint16_t mt = ef_matiz(k, 0, 0);
            int r = HR_L5[mt & 31], g = HR_L5[(mt >> 5) & 31], b = HR_L5[(mt >> 10) & 31];
            r = 255 + (654 * (r - 255)) / 1000; g = 255 + (654 * (g - 255)) / 1000; b = 255 + (654 * (b - 255)) / 1000;
            uint16_t cc = (uint16_t)((HR_S8[b] << 10) | (HR_S8[g] << 5) | HR_S8[r]);
            pal[240 + k] = ef_cor_hsv(cc, 256, 0, ds, dv);
        }
        memcpy(tela, bp, sizeof tela);
        ef_blocos_od(0, tela, 192, vbl / 60.0f, vbl, &EF_REG_43, rbn * peso, 30, NULL);
        mostra(tela, pal);
        // as linhas: a tabela do proximo quadro (o DMA esta lendo a outra)
        ef_linhas_od(hdma_tab[hdma_vez ^ 1], 192, vbl, &EF_REG_43, hbn * peso, 40, hn * peso);
        DC_FlushRange(hdma_tab[hdma_vez ^ 1], sizeof hdma_tab[0]);
        hdma_vez ^= 1;
        hdma_on = 1;
        break;
    }

    case EF_OD3: {
        // Hiprorin: Bloom (limiar 0,9 -> 201 em linear, intensidade 1,98) e
        // Dizziness 0,75 - tudo x o peso da overdose
        int w = ef_peso_dose(f);
        peso = w / 1000.0f;
        for (int i = 0; i < 240; i++) pal[i] = ef_cor_bloom(bpal[i], 201, 507 * w / 1000);
        if (passo) {
            ef_dizzy(tela, bp, NULL, NULL, 192, 0.75f * peso, vbl / 60.0f, &EF_REG_43);
            mostra(tela, pal);
        } else {
            DC_FlushRange(pal, 512);
            dmaCopy(pal, BG_PALETTE, 512);
        }
        break;
    }

    case EF_KYOU: {
        // Ending_Needy: o peso sobe 0,001 por quadro e, passando de 1, cai 0,2
        int w = f;
        while (w > 1000) w -= 200;
        peso = w / 1000.0f;
        if (passo) {
            ef_kyouizon_tela(tela, bp, bpal, pal, w, (uint32_t)vbl, &EF_REG_43);
            mostra(tela, pal);
        }
        break;
    }

    case EF_BLEED: {
        // SetShader(Bleeding) com o peso em que o Kyouizon estava (~0,9)
        int w = 900;
        peso = w / 1000.0f;
        ef_bleeding_pal(pal, bpal, w);
        if (passo) {
            ef_dizzy(tela, bp, NULL, NULL, 192, 0.083f * peso, vbl / 60.0f, &EF_REG_43);
            mostra(tela, pal);
        }
        break;
    }

    case EF_YUGAMI: {
        // SetShaderWeight em OutExpo, 2,2 s
        float p = f / 132.0f;
        float w = p >= 1 ? 1 : 1 - powf(2, -10 * p);
        peso = w;
        if (passo) {
            ef_dizzy(tela, bp, NULL, NULL, 192, 0.126f * w, vbl / 60.0f, &EF_REG_43);
            mostra(tela, bpal);
        }
        break;
    }
    }
}

int main(void)
{
    // em cima: BG3 = bitmap de 8 bits (0-64 KB), BG2 = 16 bits 128x128 (64-96 KB)
    defaultExceptionHandler();            /* erro do processador: mostra onde */
    videoSetMode(MODE_5_2D);
    vramSetBankA(VRAM_A_MAIN_BG);
    bgInit(3, BgType_Bmp8, BgSize_B8_256x256, 0, 0);
    bg16_cima = bgInit(2, BgType_Bmp16, BgSize_B16_128x128, 4, 0);
    vramSetBankB(VRAM_B_MAIN_SPRITE);
    oamInit(&oamMain, SpriteMapping_Bmp_1D_128, false);   /* os aneis e os quadrados */
    REG_BLDCNT = BLEND_ALPHA | BLEND_DST_BG3 | BLEND_DST_BG2;
    REG_BLDALPHA = (10 << 8) | 6;            /* os aneis a 6/16, como no jogo */
    // embaixo: BG2 = 16 bits 128x128 (0-32 KB), BG0 = o console (96 KB+)
    videoSetModeSub(MODE_5_2D);
    vramSetBankC(VRAM_C_SUB_BG);
    bg16_baixo = bgInitSub(2, BgType_Bmp16, BgSize_B16_128x128, 0, 0);
    vram16_baixo = (uint16_t *)bgGetGfxPtr(bg16_baixo);
    consoleInit(NULL, 0, BgType_Text4bpp, BgSize_T_256x256, 56, 6, false, true);
    bgSetPriority(4, 0);
    irqSet(IRQ_VBLANK, on_vbl);
    irqEnable(IRQ_VBLANK);
    camadas(0);
    // a memoria dos efeitos: a VRAM dos bancos E-H, como no jogo
    vramSetBankE(VRAM_E_LCD); vramSetBankF(VRAM_F_LCD);
    vramSetBankG(VRAM_G_LCD); vramSetBankH(VRAM_H_LCD);
#ifdef MEM_RAM
    static uint32_t mem_ram[2 * 48 * 1024 / 4];
    ef_memoria(mem_ram);
#else
    ef_memoria((void *)VRAM_E);
#endif
    ef_weed_tabelas(0, &EF_REG_43);      /* ~1 s: antes de comecar */
    nitroFSInit(NULL);                   /* o video do Magic Paper */

    // f conta VBLANKS, nao voltas do laco: se um quadro pesado atrasa, o efeito
    // segue no relogio, como no jogo (que mede pelo vbl_count). "atrasados"
    // conta os vblanks perdidos por voltas que custaram mais de um.
#ifndef CENA0
#define CENA0 0                      /* a cena por onde comeca (teste rapido) */
#endif
    int c = CENA0, f = -MARCA - 240, v0 = vbl, ult = -1, atrasados = 0;
    while (1) {
        swiWaitForVBlank();
        int dv = vbl - v0; v0 = vbl;
        if (dv > 1 && f > 0) atrasados += dv - 1;
        f += dv;
        passo = f >= 0 && f / 3 != ult;
        if (passo) ult = f / 3;
        oamUpdate(&oamMain);
        scanKeys();
        int k = keysDown();
        if (k & KEY_R) { c = (c + 1) % N_CENAS; f = -MARCA; ult = -1; }
        if (k & KEY_L) { c = (c + N_CENAS - 1) % N_CENAS; f = -MARCA; ult = -1; }
        if (k & KEY_A) { f = -MARCA; ult = -1; }
        const cena_t *ce = &CENAS[c];
        if (f < 0) {
            // a marca: tela de cima inteira magenta, com c+1 faixas brancas de
            // 8 px no meio da altura (o compara_efeitos.py as conta)
            static uint16_t mag[256];
            for (int i = 0; i < 256; i++) mag[i] = RGB15(31, 0, 31) | 0x8000;
            mag[1] = RGB15(31, 31, 31) | 0x8000;
            memset(tela, 0, sizeof tela);
            for (int i = 0; i <= c; i++)
                for (int y = 80; y < 112; y++) memset(tela + y * 256 + 16 + i * 16, 1, 8);
            camadas(0);
            hdma_on = 0;
            sprites(0); bgSetMosaic(0, 0); afim(0, 256, 0, 0);
            mostra(tela, mag);
        } else quadro(ce, f, keysHeld() & KEY_SELECT);
        static int ult_txt = 0;
        if (vbl - ult_txt >= 10) {      /* o console custa: 6 vezes por segundo */
            ult_txt = vbl;
            printf("\x1b[2J\x1b[0;0H");
            printf("ROM de teste dos efeitos\n\n");
            printf("cena %d/%d\n%s\n\n", c + 1, N_CENAS, ce->nome);
            printf("original: %s\n\n", ce->orig);
            printf("quadro %5d / %d\npeso %.3f\n\n", f < 0 ? 0 : f, ce->dur, peso);
            printf("vblanks perdidos: %d\n", atrasados);
            printf("ms: ruido %d  efeito %d\n", ms_grade, ms_efeito);
            printf("  ler %d arrasto %d ampliar %d\n\n", ms_et[0], ms_et[1], ms_et[2]);
            printf("L/R cena  A recomeca\nSELECT segurado: sem efeito\n");
        }
        if (f >= ce->dur) { c = (c + 1) % N_CENAS; f = -MARCA - 1; ult = -1; atrasados = 0; }
    }
}
