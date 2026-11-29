// O quarto que muda (ver quarto.h e tools/quarto_comum.py).
#include <nds.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "fs.h"
#include "anim.h"
#include "bank.h"
#include "quarto.h"

#define QT_NG 3                 /* grupos: placas, monitor, cadeira */
#define QT_NV 5                 /* prata, ouro, tela2, tela3, sem cadeira */
enum { GE, GT, GC };
static const uint8_t QT_FAIXA[QT_NG] = { 203, 215, 229 };

static int qt_lido;             /* 0 nao tentou, 1 ok, -1 falhou */
static uint8_t qt_r[QT_NG][4];  /* x, y, w, h */
static uint32_t qt_bit0[QT_NG]; /* onde comeca o grupo na mascara */
static uint32_t qt_nbits;
static uint8_t qt_vg[QT_NV], qt_vn[QT_NV];
static uint16_t qt_vpal[QT_NV][16];
static uint32_t qt_voff[QT_NV], qt_vtam[QT_NV];

static uint8_t *qt_pix[QT_NG];          /* a peca do grupo, 4 bits por pixel */
static int qt_carga[QT_NG] = { -1, -1, -1 };
static int qt_esc, qt_tela, qt_cweb, qt_clive;

static uint8_t *qt_bits;                /* a mascara decodificada: 1 = na frente */

/* qtlive.dat: o tipo de cada quadro fica na RAM; a mascara vem do cartao. */
static uint8_t *ql_tipo;
static uint32_t ql_n;
/* qtanim.dat: o bloco do humor da vez. */
static uint8_t *qa_blk;
static uint32_t qa_tam, qa_cap;
static int qa_humor = -1;
static long qm_ult = -1;               /* a ultima mascara decodificada */

static void qt_le(void)
{
    if (qt_lido) return;
    qt_lido = -1;
#ifdef QT_DESLIGA      /* TESTE (make QTD=1): o quarto que muda desligado, sem ler nada */
    return;
#endif
    if (!fs_mount()) return;
    FILE *f = fopen("quarto.dat", "rb");
    if (!f) return;
    uint8_t cab[4 + QT_NG * 4];
    uint8_t ent[2 + 32 + 8];
    int ok = fs_le(f, 0, cab, sizeof cab) && memcmp(cab, "QRTO", 4) == 0;
    for (int g = 0; ok && g < QT_NG; g++) {
        memcpy(qt_r[g], cab + 4 + g * 4, 4);
        qt_bit0[g] = qt_nbits;
        qt_nbits += qt_r[g][2] * qt_r[g][3];
        if (qt_r[g][0] + qt_r[g][2] > 256 || qt_r[g][1] + qt_r[g][3] > 192 || (qt_r[g][2] & 1)) ok = 0;
    }
    for (int v = 0; ok && v < QT_NV; v++) {
        if (!fs_le(f, (long)(sizeof cab + v * sizeof ent), ent, sizeof ent)) { ok = 0; break; }
        qt_vg[v] = ent[0]; qt_vn[v] = ent[1];
        memcpy(qt_vpal[v], ent + 2, 32);
        memcpy(&qt_voff[v], ent + 34, 4);
        memcpy(&qt_vtam[v], ent + 38, 4);
        if (qt_vg[v] >= QT_NG || qt_vn[v] > 15 ||
            qt_vtam[v] != (uint32_t)(qt_r[qt_vg[v]][2] * qt_r[qt_vg[v]][3] / 2)) ok = 0;
    }
    fclose(f);
    if (!ok) return;
    qt_bits = (uint8_t *)malloc((qt_nbits + 7) / 8);
    if (!qt_bits) return;
    // o tipo de cada quadro da live
    f = fopen("qtlive.dat", "rb");
    if (f) {
        uint32_t h[2];
        if (fs_le(f, 0, h, 8) && h[0] == 0x564C5451 /* 'QTLV' */ && h[1] > 0 && h[1] <= 8192) {
            ql_tipo = (uint8_t *)malloc(h[1]);
            uint8_t e[8];
            if (ql_tipo) {
                ql_n = h[1];
                for (uint32_t i = 0; i < ql_n; i++) {
                    // de 64 em 64 entradas, para nao ler 8 bytes de cada vez
                    static uint8_t lote[64 * 8];
                    if ((i & 63) == 0) {
                        uint32_t k = ql_n - i < 64 ? ql_n - i : 64;
                        if (!fs_le(f, 8 + (long)i * 8, lote, k * 8)) { ql_n = i; break; }
                    }
                    memcpy(e, lote + (i & 63) * 8, 8);
                    ql_tipo[i] = e[6] <= 2 ? e[6] : 0;
                }
            }
        }
        fclose(f);
    }
    qt_lido = 1;
}

/* A peca v no grupo dela (ou nenhuma, v < 0). */
static void qt_carrega(int g, int v)
{
    if (qt_carga[g] == v) return;
    free(qt_pix[g]); qt_pix[g] = NULL; qt_carga[g] = -1;
    if (v < 0 || qt_lido != 1) return;
    uint8_t *b = (uint8_t *)malloc(qt_vtam[v]);
    if (!b) return;
    FILE *f = fopen("quarto.dat", "rb");
    int ok = f && fs_le(f, (long)qt_voff[v], b, qt_vtam[v]);
    if (f) fclose(f);
    if (!ok) { free(b); return; }
    qt_pix[g] = b;
    qt_carga[g] = v;
}

void qt_pal(uint16_t *pal)
{
    for (int g = 0; g < QT_NG; g++) {
        int v = qt_carga[g];
        if (v < 0) continue;
        for (int k = 0; k < qt_vn[v]; k++) pal[QT_FAIXA[g] + k] = qt_vpal[v][k];
    }
}

int qt_define(int escudo, int tela, int cad_web, int cad_live)
{
    qt_le();
    if (qt_lido != 1) return 0;
    if (tela < 2) tela = 0;
    if (escudo == qt_esc && tela == qt_tela && cad_web == qt_cweb && cad_live == qt_clive)
        return 0;
    qt_esc = escudo; qt_tela = tela; qt_cweb = cad_web; qt_clive = cad_live;
    qt_carrega(GE, escudo == QT_ESC_PRATA ? 0 : escudo == QT_ESC_OURO ? 1 : -1);
    qt_carrega(GT, tela == 2 ? 2 : tela == 3 ? 3 : -1);
    qt_carrega(GC, (cad_web || cad_live) ? 4 : -1);
    for (int i = 0; i < N_ANIM; i++) qt_pal((uint16_t *)ame_anims[i].pal);
    live_pal_esquece();
    qm_ult = -1;
    return 1;
}

static int qt_grupo_on(int g, int tipo)
{
    if (!qt_pix[g]) return 0;
    if (g == GT) return tipo == 1;
    if (g == GC) return tipo == 1 ? qt_cweb : qt_clive;
    return tipo != 0;
}

int qt_ativo(int tipo)
{
    if (qt_lido != 1 || !tipo) return 0;
    for (int g = 0; g < QT_NG; g++)
        if (qt_grupo_on(g, tipo)) return 1;
    return 0;
}

static int qt_decodifica(const uint8_t *m, uint32_t n)
{
    uint32_t nb = (qt_nbits + 7) / 8, pos = 0, i = 0;
    int v = 0;
    memset(qt_bits, 0, nb);
    while (i < n && pos < qt_nbits) {
        uint32_t run = m[i++];
        if (run & 0x80) { if (i >= n) return 0; run = ((run & 0x7F) << 8) | m[i++]; }
        if (pos + run > qt_nbits) return 0;
        if (v) {
            uint32_t a = pos, z = pos + run;
            while (a < z && (a & 7)) { qt_bits[a >> 3] |= 1 << (a & 7); a++; }
            while (a + 8 <= z) { qt_bits[a >> 3] = 0xFF; a += 8; }
            while (a < z) { qt_bits[a >> 3] |= 1 << (a & 7); a++; }
        }
        pos += run;
        v ^= 1;
    }
    return pos == qt_nbits;
}

int qt_live_tipo(int frame)
{
    qt_le();
    if (qt_lido != 1 || !ql_tipo || frame < 0 || (uint32_t)frame >= ql_n) return 0;
    return ql_tipo[frame];
}

int qt_live_mascara(int frame)
{
    int t = qt_live_tipo(frame);
    if (!t || !qt_ativo(t)) return 0;
    long chave = 0x10000L + frame;
    if (qm_ult == chave) return t;
    qm_ult = -1;
    FILE *f = fopen("qtlive.dat", "rb");
    if (!f) return 0;
    uint8_t e[8];
    static uint8_t m[2048];
    int ok = fs_le(f, 8 + (long)frame * 8, e, 8);
    uint32_t off = e[0] | (e[1] << 8) | (e[2] << 16) | ((uint32_t)e[3] << 24);
    uint32_t n = e[4] | (e[5] << 8);
    ok = ok && off && n > 0 && n <= sizeof m && fs_le(f, (long)off, m, n);
    fclose(f);
    if (!ok || !qt_decodifica(m, n)) return 0;
    qm_ult = chave;
    return t;
}

int qt_anim_mascara(int humor, int patch)
{
    qt_le();
    if (!qt_ativo(1) || humor < 0 || humor >= N_ANIM) return 0;
    int ent = (patch == ANIM_BASE) ? 0 : patch + 1;
    long chave = 0x40000000L + humor * 256 + ent;
    if (qm_ult == chave) return 1;
    qm_ult = -1;
    if (qa_humor != humor) {
        qa_humor = -1;
        FILE *f = fopen("qtanim.dat", "rb");
        if (!f) return 0;
        uint32_t h[2], e[2];
        int ok = fs_le(f, 0, h, 8) && h[0] == 0x4E415451 /* 'QTAN' */ && h[1] == N_ANIM &&
                 fs_le(f, 8 + (long)humor * 8, e, 8) && e[1] >= 2 && e[1] <= 16384;
        if (ok && e[1] > qa_cap) {
            uint8_t *nb = (uint8_t *)realloc(qa_blk, e[1]);
            if (nb) { qa_blk = nb; qa_cap = e[1]; } else ok = 0;
        }
        ok = ok && fs_le(f, (long)e[0], qa_blk, e[1]);
        fclose(f);
        if (!ok) return 0;
        qa_tam = e[1];
        qa_humor = humor;
    }
    uint16_t o0, o1;
    memcpy(&o0, qa_blk + ent * 2, 2);
    // a mascara vai ate o comeco da seguinte (ou o fim do bloco)
    uint32_t nent = 0;
    memcpy(&o1, qa_blk, 2);
    nent = o1 / 2;
    if ((uint32_t)ent >= nent || o0 >= qa_tam) return 0;
    if ((uint32_t)ent + 1 < nent) memcpy(&o1, qa_blk + (ent + 1) * 2, 2);
    else o1 = (uint16_t)qa_tam;
    if (o1 > qa_tam || o1 <= o0) return 0;
    if (!qt_decodifica(qa_blk + o0, o1 - o0)) return 0;
    qm_ult = chave;
    return 1;
}

void qt_linha(uint8_t *lin, int y, int tipo)
{
    if (qm_ult < 0) return;
    for (int g = 0; g < QT_NG; g++) {
        if (!qt_grupo_on(g, tipo)) continue;
        int x0 = qt_r[g][0], y0 = qt_r[g][1], w = qt_r[g][2], h = qt_r[g][3];
        if (y < y0 || y >= y0 + h) continue;
        int r = y - y0;
        const uint8_t *px = qt_pix[g] + (r * w) / 2;
        uint32_t b = qt_bit0[g] + (uint32_t)r * w;
        uint8_t base = QT_FAIXA[g] - 1;
        uint8_t *d = lin + x0;
        for (int c = 0; c < w; c += 2, b += 2) {
            uint8_t v = px[c >> 1];
            if (!v) continue;
            uint8_t lo = v & 15, hi = v >> 4;
            if (lo && !(qt_bits[b >> 3] & (1 << (b & 7)))) d[c] = base + lo;
            uint32_t b1 = b + 1;
            if (hi && !(qt_bits[b1 >> 3] & (1 << (b1 & 7)))) d[c + 1] = base + hi;
        }
    }
}

void qt_quadro(uint8_t *buf, int tipo)
{
    if (qm_ult < 0) return;
    int y0 = 192, y1 = 0;
    for (int g = 0; g < QT_NG; g++) {
        if (!qt_grupo_on(g, tipo)) continue;
        if (qt_r[g][1] < y0) y0 = qt_r[g][1];
        if (qt_r[g][1] + qt_r[g][3] > y1) y1 = qt_r[g][1] + qt_r[g][3];
    }
    for (int y = y0; y < y1; y++) qt_linha(buf + y * 256, y, tipo);
}
