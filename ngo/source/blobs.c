// Os bitmaps grandes que nao precisam morar na RAM.
//
// O ARM9 tem 3584 KB no BlocksDS e o binario ja ocupava 3192 deles, deixando
// 328 KB de heap - menos do que os 1085 KB do soundbank, entao o malloc do
// audio_init falhava e o jogo ficava inteiro sem som.
//
// Dois blocos eram gordura pura:
//   - as 32 fotos de post (651 KB) para mostrar DUAS de cada vez, a da KAngel
//     na tela de cima e a da Ame na de baixo;
//   - os 9 quadros base da webcam (432 KB) para um humor de cada vez.
//
// Aqui eles vem do cartao, como o bank.dat e o live.dat ja vinham, e ficam em
// RAM so enquanto estao em uso: duas fotos e um quadro base, 89 KB ao todo.

#include <nds.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "fs.h"
#include "tweet.h"
#include "anim.h"
#include "blobs.h"

// --- fotos de post -------------------------------------------------------
// Duas fatias, porque uma pagina do Tweeter desenha duas fotos por quadro
// enquanto os contadores de retweet sobem. Com uma so, cada quadro relia 40 KB
// do cartao.
#define TW_IMG_SZ  (TW_IMG_W * TW_IMG_H)
#define TW_REC     (TW_IMG_SZ + TW_PICN * 2)
#define TW_HDR     20                       /* magica, n, w, h, ncores */
#define TW_SLOTS   2
// A fatia cabe a foto grande (twimg_g.dat) tambem: guarda uma OU outra.
#define TWG_SZ     (TWG_W * TWG_H)
#define TW_SLOT_SZ (TWG_SZ > TW_IMG_SZ ? TWG_SZ : TW_IMG_SZ)

static uint8_t  tw_pix[TW_SLOTS][TW_SLOT_SZ] __attribute__((aligned(4)));
static uint16_t tw_pal[TW_SLOTS][TW_PICN];
static int   tw_qual[TW_SLOTS] = { -1, -1 };  /* foto * 2 + (1 = a grande) */
static int   tw_prox;                       /* proxima fatia a ser gasta */

// Deixa a foto `i` (g = 1: a grande) em RAM e devolve a fatia, ou -1. A
// paleta vem sempre do twimg.dat: e a mesma nos dois tamanhos.
static int tw_slot2(int i, int g)
{
    if (i < 0 || i >= N_TWIMG) return -1;
    for (int s = 0; s < TW_SLOTS; s++)
        if (tw_qual[s] == i * 2 + g) return s;
    // A foto que falhou nao e pedida de novo a cada quadro: abrir o arquivo no
    // cartao do DS Pico custa caro, e a janela ficava segundos na rodinha
    // (DS Lite, 2026-11-07). Volta a tentar depois de ~20 pedidos.
    static int falhou = -1, espera = 0;
    if (falhou == i * 2 + g && espera > 0) { espera--; return -1; }

    // O arquivo abre e FECHA a cada leitura. Deixa-lo aberto somava um quinto
    // descritor sobre o cartao - bank.dat, live.dat, a BGM e o animbase.dat ja
    // estavam abertos - e a janela do Tweeter travava na rodinha ao abrir.
    FILE *f = fs_mount() ? fopen("twimg.dat", "rb") : NULL;
    if (!f) { falhou = i * 2 + g; espera = 20; return -1; }

    int s = tw_prox;
    tw_prox = (tw_prox + 1) % TW_SLOTS;
    tw_qual[s] = -1;              /* leitura pela metade nao vale como cache */
    int ok;
    if (!g) {
        ok = fs_le(f, TW_HDR + (long)i * TW_REC, tw_pix[s], TW_IMG_SZ) &&
             fs_le(f, TW_HDR + (long)i * TW_REC + TW_IMG_SZ, tw_pal[s], TW_PICN * 2);
        fclose(f);
    } else {
        ok = fs_le(f, TW_HDR + (long)i * TW_REC + TW_IMG_SZ, tw_pal[s], TW_PICN * 2);
        fclose(f);
        FILE *fg = ok && fs_mount() ? fopen("twimg_g.dat", "rb") : NULL;
        ok = fg && fs_le(fg, TW_HDR + (long)i * TWG_SZ, tw_pix[s], TWG_SZ);
        if (fg) fclose(fg);
    }
    if (!ok) { falhou = i * 2 + g; espera = 20; return -1; }
    falhou = -1;
    tw_qual[s] = i * 2 + g;
    return s;
}

// A paleta sozinha (294 bytes), sem ocupar uma fatia de foto: pedir so a
// paleta carregando a foto pequena expulsaria a grande, e com duas fotos por
// pagina o jogo releria o cartao a cada quadro.
static uint16_t tw_pal_so[TW_SLOTS][TW_PICN];
static int tw_pal_qual[TW_SLOTS] = { -1, -1 };
static int tw_pal_prox;

static const uint16_t *tw_pal_de(int i)
{
    if (i < 0 || i >= N_TWIMG) return NULL;
    for (int s = 0; s < TW_SLOTS; s++)
        if (tw_qual[s] >= 0 && tw_qual[s] / 2 == i) return tw_pal[s];
    for (int s = 0; s < TW_SLOTS; s++)
        if (tw_pal_qual[s] == i) return tw_pal_so[s];
    static int falhou = -1, espera = 0;      /* como no tw_slot2: nao insiste a cada quadro */
    if (falhou == i && espera > 0) { espera--; return NULL; }
    FILE *f = fs_mount() ? fopen("twimg.dat", "rb") : NULL;
    if (!f) { falhou = i; espera = 20; return NULL; }
    int s = tw_pal_prox;
    tw_pal_prox = (tw_pal_prox + 1) % TW_SLOTS;
    tw_pal_qual[s] = -1;
    int ok = fs_le(f, TW_HDR + (long)i * TW_REC + TW_IMG_SZ, tw_pal_so[s], TW_PICN * 2);
    fclose(f);
    if (!ok) { falhou = i; espera = 20; return NULL; }
    falhou = -1;
    tw_pal_qual[s] = i;
    return tw_pal_so[s];
}

const uint8_t *tw_img_g(int i)
{
    int s = tw_slot2(i, 1);
    return s < 0 ? NULL : tw_pix[s];
}

// Sem o arquivo, preto e uma paleta vazia: o post continua legivel, so a foto
// e que sai em branco. Melhor do que devolver ponteiro nulo para o memcpy.
static uint8_t  tw_vazio[TW_IMG_SZ] __attribute__((aligned(4)));
static uint16_t tw_pal_vazia[TW_PICN];

const uint8_t *tw_img(int i)
{
    int s = tw_slot2(i, 0);
    return s < 0 ? tw_vazio : tw_pix[s];
}

const uint16_t *tw_img_pal(int i)
{
    const uint16_t *p = tw_pal_de(i);
    return p ? p : tw_pal_vazia;
}

// --- a motosserra do Nerdy Girl Overload --------------------------------
// Dezessete quadros de 56x384 com uma paleta so, em nitrofs/chainsaw.dat: os
// cinco primeiros sao o "idle" e os doze seguintes o "win" do OnFever. Um
// quadro tem 21 KB. Lido do cartao a cada troca (dez por segundo) ele travava a
// cena; agora cada um fica na RAM depois de lido, enquanto sobrar heap com folga, e
// tudo e devolvido no fim (chainsaw_solta). Sem heap, volta a ler a cada troca.
#define CS_HDR  12
unsigned fs_heap_kb(void);
static uint8_t cs_pix[CHAINSAW_W * CHAINSAW_H] __attribute__((aligned(4)));
static int cs_qual = -1;
static uint8_t *cs_mem[CHAINSAW_N];
#define CS_FOLGA 320              /* KB de heap que ficam livres */

int chainsaw_pal(uint16_t *pal)
{
    FILE *f = fs_mount() ? fopen("chainsaw.dat", "rb") : NULL;
    if (!f) return 0;
    uint8_t h[CS_HDR];
    int ok = 0;
    if (fread(h, 1, CS_HDR, f) == CS_HDR && h[0] == 'C' && h[1] == 'H' &&
        h[2] == 'S' && h[3] == 'W') {
        int nc = h[10] | (h[11] << 8);
        if (nc > 64) nc = 64;
        ok = (fread(pal, 2, nc, f) == (size_t)nc);
    }
    fclose(f);
    return ok;
}

static int cs_le(int i, uint8_t *d)
{
    FILE *f = fs_mount() ? fopen("chainsaw.dat", "rb") : NULL;
    if (!f) return 0;
    uint8_t h[CS_HDR];
    int ok = 0;
    if (fread(h, 1, CS_HDR, f) == CS_HDR) {
        long nc = h[10] | (h[11] << 8);
        long off = CS_HDR + nc * 2 + (long)i * (CHAINSAW_W * CHAINSAW_H);
        ok = fseek(f, off, SEEK_SET) == 0 &&
             fread(d, 1, CHAINSAW_W * CHAINSAW_H, f) == CHAINSAW_W * CHAINSAW_H;
    }
    fclose(f);
    return ok;
}

const uint8_t *chainsaw_img(int i)
{
    if (i < 0 || i >= CHAINSAW_N) i = 0;
    if (cs_mem[i]) return cs_mem[i];
    if (cs_qual == i) return cs_pix;
    if (fs_heap_kb() > CS_FOLGA + CHAINSAW_W * CHAINSAW_H / 1024) {
        uint8_t *m = malloc(CHAINSAW_W * CHAINSAW_H);
        if (m && cs_le(i, m)) return cs_mem[i] = m;
        free(m);
    }
    if (cs_le(i, cs_pix)) cs_qual = i;
    return cs_pix;
}

/* Le o proximo quadro que ainda nao esta na RAM (se couber). */
void chainsaw_adianta(void)
{
    if (fs_heap_kb() <= CS_FOLGA + CHAINSAW_W * CHAINSAW_H / 1024) return;
    for (int i = 0; i < CHAINSAW_N; i++)
        if (!cs_mem[i]) { chainsaw_img(i); return; }
}

void chainsaw_solta(void)
{
    for (int i = 0; i < CHAINSAW_N; i++) { free(cs_mem[i]); cs_mem[i] = NULL; }
}

// --- a figura do Welcome To My Religion ---------------------------------
// O desenho a giz de cera que o Ending_kyouso_haishin abre no visualizador de
// imagens, MAXIMIZADO. E uma tela inteira - 48 KB - para os ultimos quinze
// segundos do final, entao nao fica em RAM: vai direto para o buffer de quem
// pediu, que e a tela de cima.
int kyouso_img(uint8_t *dst, uint16_t *pal)
{
    FILE *f = fs_mount() ? fopen("kyouso.img", "rb") : NULL;
    if (!f) return 0;
    uint8_t hdr[12];
    int ok = 0;
    if (fread(hdr, 1, 12, f) == 12 && hdr[0] == 'K' && hdr[1] == 'Y' &&
        hdr[2] == 'I' && hdr[3] == 'M') {
        int ncor = hdr[8] | (hdr[9] << 8);        /* u16 em 8..9 */
        if (ncor > 256) ncor = 256;
        for (int i = 0; i < 256; i++) pal[i] = 0;
        ok = (fread(pal, 2, ncor, f) == (size_t)ncor &&
              fread(dst, 1, 256 * 192, f) == 256 * 192);
    }
    fclose(f);
    return ok;
}

// --- o retrato funerario da transmissao final ---------------------------
// O `stream_cho_horror_iei` do dia 29 do INTERNET OVERDOSE. Mesma historia da
// cartela acima: uma tela inteira que so serve aos ultimos segundos do final,
// entao vem do cartao direto para o buffer de quem pediu.
int iei_img(uint8_t *dst, uint16_t *pal)
{
    FILE *f = fs_mount() ? fopen("iei.img", "rb") : NULL;
    if (!f) return 0;
    uint8_t hdr[12];
    int ok = 0;
    if (fread(hdr, 1, 12, f) == 12 && hdr[0] == 'I' && hdr[1] == 'E' &&
        hdr[2] == 'I' && hdr[3] == 'M') {
        int ncor = hdr[8] | (hdr[9] << 8);        /* u16 em 8..9 */
        if (ncor > 256) ncor = 256;
        for (int i = 0; i < 256; i++) pal[i] = 0;
        ok = (fread(pal, 2, ncor, f) == (size_t)ncor &&
              fread(dst, 1, 256 * 192, f) == 256 * 192);
    }
    fclose(f);
    return ok;
}

// --- os sprites da transmissao do dia 25 --------------------------------
// Onze quadros num pacote so (tools/mkcho25.py). A transmissao troca de sprite
// a cada fala dela; cada troca e uma leitura de ~34 KB do cartao direto para o
// buffer de quem pediu. Onze tabelas em RAM nao caberiam - o soundbank ja passa
// raspando -, e imagem parada nao precisa morar la.
#define CHO_MAG 12
int cho25_img(int i, uint8_t *dst, uint16_t *pal)
{
    FILE *f = fs_mount() ? fopen("cho25.dat", "rb") : NULL;
    if (!f) return 0;
    uint8_t hdr[CHO_MAG];
    int ok = 0;
    if (fread(hdr, 1, CHO_MAG, f) == CHO_MAG && hdr[0] == 'C' && hdr[1] == 'H' &&
        hdr[2] == 'O' && hdr[3] == '1') {
        int n = hdr[4] | (hdr[5] << 8);
        int w = hdr[6] | (hdr[7] << 8);
        int h = hdr[8] | (hdr[9] << 8);
        if (i >= 0 && i < n && w == CHO_W && h == CHO_H) {
            uint8_t ob[4];
            if (fseek(f, CHO_MAG + 4 * i, SEEK_SET) == 0 &&
                fread(ob, 1, 4, f) == 4) {
                long off = (long)ob[0] | ((long)ob[1] << 8) |
                           ((long)ob[2] << 16) | ((long)ob[3] << 24);
                uint8_t nb[2];
                if (fseek(f, off, SEEK_SET) == 0 && fread(nb, 1, 2, f) == 2) {
                    int ncor = nb[0] | (nb[1] << 8);
                    if (ncor > 256) ncor = 256;
                    for (int k = 0; k < 256; k++) pal[k] = 0;
                    ok = (fread(pal, 2, ncor, f) == (size_t)ncor &&
                          fread(dst, 1, (size_t)w * h, f) == (size_t)w * h);
                }
            }
        }
    }
    fclose(f);
    return ok;
}

// --- a filmagem real do Magic Paper -------------------------------------
// Cinco clipes de 128x96 a 8 quadros por segundo, em delta+RLE (o formato esta
// no tools/mkpsyche.py). Sao lidos EM FLUXO: descomprimido, um clipe sozinho
// passaria de 2 MB, e o que fica em RAM e so o quadro corrente.
/* O tamanho do quadro vem do cabecalho: o Magic Paper e o videoclipe leve sao
   128x96, o videoclipe nitido (mv_hi.dat) e 192x144. */
#define PV_MAXPIX (192 * 144)
#define PV_BUF 4096
static FILE *pv_f = NULL;
static uint8_t pv_cur[PV_MAXPIX] __attribute__((aligned(4)));
static int pv_w = 128, pv_h = 96;
/* O arquivo aberto e o que deve entrar na proxima emenda (videoclipe: a versao
   nitida ou a leve, trocadas so entre trechos - cada trecho comeca do preto). */
static const char *pv_arq = 0, *pv_quer = 0;
static uint8_t pv_io[PV_BUF];
static int pv_io_n = 0, pv_io_i = 0;
static int pv_n = 0, pv_i = 0;
/* Em sequencia (o videoclipe) ou um trecho so (o Magic Paper). */
static int pv_seq = 0, pv_ntr = 0, pv_tr = 0, pv_acabou = 0;
static uint16_t *pv_pal_dst = 0;   /* onde a paleta do trecho corrente e posta */
static int pv_pal_novo = 0;
static int pv_fps = 0;             /* quadros por segundo, do cabecalho */

/* Enche o buffer do fluxo. No DS Pico uma leitura pode falhar no meio: o
   fluxo e delta+RLE, entao um pedaco perdido virava chuvisco ate o proximo
   trecho (visto no videoclipe, no DS Lite). A posicao e acompanhada aqui e a
   leitura que falhou e repetida do mesmo ponto. */
static long pv_pos = 0;
static int pv_enche(void)
{
    int n = 0;
    for (int t = 0; t < 3; t++) {
        if (t) { fs_repetidas++; clearerr(pv_f); }
        if (t && fseek(pv_f, pv_pos, SEEK_SET) != 0) continue;
        n = (int)fread(pv_io, 1, PV_BUF, pv_f);
        if (n > 0 || feof(pv_f)) break;
    }
    if (n <= 0 && !feof(pv_f)) fs_falhas++;
    if (n > 0) pv_pos += n;
    pv_io_n = n; pv_io_i = 0;
    return n;
}

static int pv_byte(void)
{
    if (pv_io_i >= pv_io_n) {
        if (!pv_f) return -1;
        if (pv_enche() <= 0) return -1;
    }
    return pv_io[pv_io_i++];
}

static int pv_le(uint8_t *d, int n)
{
    int feito = 0;
    while (feito < n) {
        if (pv_io_i >= pv_io_n) {
            if (!pv_f) return feito;
            if (pv_enche() <= 0) return feito;
        }
        int q = pv_io_n - pv_io_i;
        if (q > n - feito) q = n - feito;
        memcpy(d + feito, pv_io + pv_io_i, q);
        pv_io_i += q; feito += q;
    }
    return feito;
}

void psy_vid_fecha(void)
{
    if (pv_f) { fclose(pv_f); pv_f = NULL; }
    pv_n = pv_i = 0; pv_io_n = pv_io_i = 0;
    pv_seq = pv_ntr = pv_tr = 0; pv_acabou = 0;
    pv_pal_dst = 0; pv_pal_novo = 0;
    pv_arq = pv_quer = 0;
}

/* Le e confere o cabecalho PSYV: devolve o numero de trechos (0 = invalido). */
static int pv_cabecalho(FILE *f, int *w, int *h, int *fps)
{
    uint8_t c[12];
    if (fseek(f, 0, SEEK_SET) != 0 || fread(c, 1, 12, f) != 12 || c[0] != 'P' || c[1] != 'S' ||
        c[2] != 'Y' || c[3] != 'V') return 0;
    int ww = c[6] | (c[7] << 8), hh = c[8] | (c[9] << 8);
    if (ww <= 0 || hh <= 0 || ww * hh > PV_MAXPIX) return 0;
    *w = ww; *h = hh; *fps = c[10] | (c[11] << 8);
    return c[4] | (c[5] << 8);
}

int psy_vid_w(void) { return pv_w; }
int psy_vid_h(void) { return pv_h; }
const char *psy_vid_arq(void) { return pv_arq; }
/* O videoclipe pede a outra versao: entra na proxima emenda de trecho. */
void psy_vid_prefere(const char *arq) { pv_quer = arq; }

/* Na emenda: troca para o arquivo pedido, no mesmo trecho. Se nao abrir ou nao
   tiver os mesmos trechos, fica no atual. */
static void pv_troca_arq(void)
{
    if (!pv_quer || pv_quer == pv_arq) return;
    const char *q = pv_quer;
    pv_quer = 0;
    FILE *f = fopen(q, "rb");
    if (!f) return;
    int w, h, fps, ntr = pv_cabecalho(f, &w, &h, &fps);
    if (ntr != pv_ntr || fps != pv_fps) { fclose(f); return; }
    fclose(pv_f);
    pv_f = f; pv_arq = q; pv_w = w; pv_h = h;
}

/* Posiciona num trecho: le a entrada da tabela, a paleta dele, e zera o quadro
   anterior - cada trecho e codificado contra PRETO, para poder ser aberto sem
   depender do anterior. */
static int pv_trecho(int tr, uint16_t *pal)
{
    if (!pv_f) return 0;
    uint8_t e[12];
    if (!fs_le(pv_f, 12 + (long)tr * 12, e, 12)) return 0;
    long off = (long)(e[0] | (e[1]<<8) | (e[2]<<16) | ((long)e[3]<<24));
    int nq  = e[8] | (e[9] << 8);
    int nc  = e[10] | (e[11] << 8);
    if (nc > 256) nc = 256;
    if (fseek(pv_f, off, SEEK_SET) != 0) return 0;
    if (pal && !fs_le(pv_f, off, pal, (size_t)nc * 2)) return 0;
    pv_pos = ftell(pv_f);
    pv_n = nq; pv_i = 0;
    pv_io_n = pv_io_i = 0;
    memset(pv_cur, 0, sizeof pv_cur);
    return nq;
}

/* 1 uma unica vez, logo depois de uma emenda: quem desenha tem de repor a
   paleta antes do proximo quadro. */
int psy_vid_pal_novo(void) { int v = pv_pal_novo; pv_pal_novo = 0; return v; }
int psy_vid_fim(void)      { return pv_acabou; }
int psy_vid_fps(void)      { return pv_fps; }

/* `seq` = 0 toca so o trecho `clip` (os cinco clipes do Magic Paper); `seq` = 1
   toca do `clip` ate o fim do arquivo, emendando (o videoclipe). */
int psy_vid_abre_arq(const char *arq, int clip, int seq, uint16_t *pal)
{
    psy_vid_fecha();
    FILE *f = fs_mount() ? fopen(arq, "rb") : NULL;
    if (!f) return 0;
    int w, h, fps, ntr = pv_cabecalho(f, &w, &h, &fps);
    if (ntr <= 0) { fclose(f); return 0; }
    pv_w = w; pv_h = h; pv_fps = fps; pv_arq = arq;
    if (clip < 0 || clip >= ntr) clip %= ntr;
    pv_f = f;
    pv_ntr = ntr; pv_tr = clip; pv_seq = seq; pv_acabou = 0;
    pv_pal_dst = pal; pv_pal_novo = 0;
    int nq = pv_trecho(clip, pal);
    if (!nq) { psy_vid_fecha(); return 0; }
    return seq ? ntr : nq;
}

int psy_vid_abre(int clip, uint16_t *pal)
{
    return psy_vid_abre_arq("psyche.dat", clip, 0, pal);
}

/* Descomprime o proximo quadro em cima do anterior. No fim do clipe devolve o
   ultimo quadro parado, que e o que o original faz - o video e mais curto que
   a alucinacao em alguns casos. */
const uint8_t *psy_vid_quadro(void)
{
    if (!pv_f) return pv_cur;
    if (pv_i >= pv_n) {
        // Emenda: o trecho acabou. Em sequencia, o proximo entra com a paleta
        // dele; senao o ultimo quadro fica parado, que e o que o Magic Paper
        // quer (o video e mais curto que a alucinacao em alguns clipes).
        if (!pv_seq || pv_tr + 1 >= pv_ntr) { pv_acabou = 1; return pv_cur; }
        pv_tr++;
        pv_troca_arq();                      /* a versao nitida ou a leve */
        if (!pv_trecho(pv_tr, pv_pal_dst)) { pv_acabou = 1; return pv_cur; }
        pv_pal_novo = 1;
    }
    int pos = 0, total = pv_w * pv_h;
    while (pos < total) {
        int c = pv_byte();
        if (c < 0) { pv_i = pv_n; break; }
        if (c < 128) {
            pos += c + 1;                    /* iguais ao quadro anterior */
        } else {
            int n = c - 127;
            if (pos + n > total) n = total - pos;
            if (pv_le(pv_cur + pos, n) != n) { pv_i = pv_n; break; }
            pos += n;
        }
    }
    pv_i++;
    return pv_cur;
}

// --- as duas artes do Rainbow Girl --------------------------------------
// O corpo (160x251, com o indice 0 transparente) e a mao (256x192). Elas nunca
// estao na tela juntas, entao cada uma tem paleta propria e a troca acontece
// quando o corpo sai. Nenhuma das duas mora em RAM fixa: o corpo vai para o
// buffer do Poketter, que nesta cena esta livre, e a mao direto para a tela.
#define MT_MAG 4
static long mt_pula(FILE *f, int *w, int *h, uint16_t *pal)
{
    uint8_t hd[6];
    if (fread(hd, 1, 6, f) != 6) return -1;
    *w = hd[0] | (hd[1] << 8);
    *h = hd[2] | (hd[3] << 8);
    int nc = hd[4] | (hd[5] << 8);
    if (nc > 256) nc = 256;
    if (pal) {
        for (int i = 0; i < 256; i++) pal[i] = 0;
        if (fread(pal, 2, nc, f) != (size_t)nc) return -1;
    } else if (fseek(f, (long)nc * 2, SEEK_CUR) != 0) {
        return -1;
    }
    return (long)(*w) * (*h);
}

int meta_body(uint8_t *dst, uint16_t *pal)
{
    FILE *f = fs_mount() ? fopen("meta.dat", "rb") : NULL;
    if (!f) return 0;
    uint8_t mag[MT_MAG];
    int ok = 0, w, h;
    if (fread(mag, 1, MT_MAG, f) == MT_MAG && mag[0] == 'M' && mag[1] == 'E' &&
        mag[2] == 'T' && mag[3] == 'A') {
        long n = mt_pula(f, &w, &h, pal);
        if (n > 0 && w == META_BW && h == META_BH)
            ok = (fread(dst, 1, (size_t)n, f) == (size_t)n);
    }
    fclose(f);
    return ok;
}

int meta_hand(uint8_t *dst, uint16_t *pal)
{
    FILE *f = fs_mount() ? fopen("meta.dat", "rb") : NULL;
    if (!f) return 0;
    uint8_t mag[MT_MAG];
    int ok = 0, w, h;
    if (fread(mag, 1, MT_MAG, f) == MT_MAG && mag[0] == 'M' && mag[1] == 'E' &&
        mag[2] == 'T' && mag[3] == 'A') {
        long n = mt_pula(f, &w, &h, NULL);          /* pula o corpo */
        if (n > 0 && fseek(f, n, SEEK_CUR) == 0) {
            n = mt_pula(f, &w, &h, pal);
            if (n > 0 && w == 256 && h == 192)
                ok = (fread(dst, 1, (size_t)n, f) == (size_t)n);
        }
    }
    fclose(f);
    return ok;
}

// --- quadro base da webcam ----------------------------------------------
// Duas fatias, e por causa do celular: cada mensagem do JINE troca o humor para
// o ame_sumaho e devolve para o idle logo depois. Com uma fatia so, esse
// vaivem relia 48 KB do cartao duas vezes por mensagem.
#define AB_SZ     (256 * 192)
#define AB_HDR    12                        /* magica, n, tamanho */
#define AB_SLOTS  2

static uint8_t ab_pix[AB_SLOTS][AB_SZ] __attribute__((aligned(4)));
static int   ab_qual[AB_SLOTS] = { -1, -1 };
static int   ab_prox;

const uint8_t *anim_base(int i)
{
    if (i < 0 || i >= N_ANIM) i = 0;
    for (int s = 0; s < AB_SLOTS; s++)
        if (ab_qual[s] == i) return ab_pix[s];

    int s = ab_prox;
    ab_prox = (ab_prox + 1) % AB_SLOTS;
    ab_qual[s] = -1;

    FILE *f = fs_mount() ? fopen("animbase.dat", "rb") : NULL;
    if (!f) return ab_pix[s];
    if (fs_le(f, AB_HDR + (long)i * AB_SZ, ab_pix[s], AB_SZ))
        ab_qual[s] = i;
    fclose(f);
    return ab_pix[s];
}

// --- humores raros da webcam ------------------------------------------------
// Crise, esmalte, penteados e os tres do INTERNET OVERDOSE moram no cartao
// (nitrofs/animrara.dat, do mkanim.py): so o humor raro da vez ocupa a RAM, e
// so do tamanho dele. Trocar de um raro para outro le do cartao de novo - o
// maior (o vomito) tem 186 KB e isso so acontece quando o humor muda.
static uint8_t *ar_buf;
static int ar_qual = -1;

/* O humor raro que falhou nao e lido de novo a cada quadro - mas volta a
   tentar depois de ~1 s (DS Lite real, 2026-11-08: o remedio ficava sem
   animacao a partida inteira depois de UMA leitura que falhou no DS Pico). */
static int ar_falhou = -1, ar_espera = 0;
unsigned ar_falhas;               /* diagnostico */
static const uint8_t *anim_rara(int r)
{
    if (r == ar_qual && ar_buf) return ar_buf;
    if (r == ar_falhou && ar_espera > 0) { ar_espera--; return NULL; }
    free(ar_buf); ar_buf = NULL; ar_qual = -1;
    FILE *f = fs_mount() ? fopen("animrara.dat", "rb") : NULL;
    uint32_t e[2];
    long tam = f ? fs_tam(f) : -1;
    if (f && tam > 0 && fs_le(f, 8 + (long)r * 8, e, 8) &&
        e[1] > 0 && e[1] <= 256 * 1024 && (uint64_t)e[0] + e[1] <= (uint64_t)tam) {
        ar_buf = (uint8_t *)malloc(e[1]);
        if (ar_buf && fs_le(f, (long)e[0], ar_buf, e[1])) {
            ar_qual = r; ar_falhou = -1;
        } else { free(ar_buf); ar_buf = NULL; }
    }
    if (f) fclose(f);
    if (!ar_buf) { ar_falhou = r; ar_espera = 60; ar_falhas++; }
    return ar_buf;
}

const uint8_t *anim_pix(int i, int p)
{
    const anim_t *a = &ame_anims[i];
    const patch_t *q = &a->patches[p];
    if (a->rara < 0) return q->pix;
    const uint8_t *b = anim_rara(a->rara);
    // Sem memoria o recorte nao e desenhado (quem chama checa NULL): ela fica
    // no quadro base, parada - melhor que pixels de lugar nenhum.
    return b ? b + (uintptr_t)q->pix : NULL;
}
