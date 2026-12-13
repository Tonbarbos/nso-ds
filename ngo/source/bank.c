// Animacao de transformacao lida do NitroFS.
//
// Sao 8,67 MiB de quadros crus - nao cabem nos 4 MB de RAM do DS, entao ficam
// no cartao comprimidos em RLE (formato da BIOS, tipo 0x30) e a decompress()
// da libnds escreve direto na VRAM, o que tambem resolve a restricao de
// escrita de 8 bits.

#include <nds.h>
#include <filesystem.h>
#include "fs.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "bank.h"
#include "quarto.h"

static FILE *fh;
static uint32_t n_frames;
static uint32_t *blob_idx;      /* pares (offset, tamanho) */
// As 185 paletas na RAM eram 92 KB presos a partida inteira. Lidas do arquivo
// uma por vez sai igual ao que o live.c ja fazia pelo mesmo motivo.
static uint32_t pal_off;
static uint16_t pal1[256];
static int pal_cur = -1;
static uint8_t  *buf;        /* maior blob comprimido */
static uint32_t  bufsz;

/* O buffer onde um quadro comprimido e lido do cartao, DIVIDIDO entre a
 * transformacao (bank.dat) e a live (live.dat). Os dois leem e descomprimem
 * na hora para o frame_buf - nada fica guardado nele entre um quadro e outro -
 * e nunca rodam ao mesmo tempo. Separados, eram 34 KB + 45 KB de heap; e a
 * heap do DS tinha 60 KB livres quando a primeira live da partida abria, que
 * pedia 63 KB: a live abria pela metade e o jogo travava (2026-09-23).
 *
 * Quem cresce e o que pede mais: devolve o antigo e pede o maior. Por isso
 * quem usa pede de novo a cada quadro (scratch_para), em vez de guardar o
 * ponteiro. */
static uint8_t  *scratch;
static uint32_t  scratch_sz;

static uint8_t *scratch_para(uint32_t need)
{
    need = (need + 3) & ~3u;
    if (need <= scratch_sz) return scratch;
    free(scratch);
    scratch = (uint8_t *)malloc(need);
    scratch_sz = scratch ? need : 0;
    return scratch;
}

// App_BankView: a variante "_B" (a KAngel de preto) mora no bankb.dat.
static int variante = 0;

/* O formato BNK2 (mkstream.py write_bnk2, 2026-12-09): cada quadro e UM bloco,
   paleta + RLE, lido de uma vez - antes eram duas leituras por quadro, e no
   flashcart lento cada uma custa caro so por existir. Quadro igual ao anterior
   (1 em 4 na transformacao) aponta para o mesmo bloco: ja esta no frame_buf e
   nao e lido de novo. O 'BANK' antigo continua abrindo. */
static int bnk2;
static uint32_t na_ram;    /* bloco que esta no frame_buf agora (0 = nenhum certo) */
static uint32_t pal_blk;   /* bloco de onde veio a pal1 (BNK2) */

#ifdef BANK_PAR
/* TESTE (make PAR=1, 2026-12-10): um leitor em paralelo (cothread) busca o
   PROXIMO quadro da transformacao enquanto o jogo mostra o atual - como o
   FastVideoDS e o Rocket Video fazem. So rende no flashcart cujo driver DLDI
   roda no ARM7 (o BlocksDS ja escolhe isso sozinho): ai o ARM9 cede a vez
   enquanto espera o cartao. Driver so-ARM9, cartucho e emulador: a leitura
   segura o ARM9 como antes - sem ganho, sem perda. Quem le do fh e SO o
   leitor ou o bank_prepare depois de esperar o leitor (par_espera). */
#include <nds/cothread.h>
static cothread_t par_th;
static volatile int par_pede, par_ocupado, par_pronto, par_fim;
static volatile uint32_t par_o, par_z;
static uint8_t *par_buf;               /* o quadro buscado adiantado */
static uint32_t par_buf_sz;
unsigned par_acertos, par_erros;       /* buscou o quadro certo / errado ou nada */
static int par_corre(void *a)
{
    (void)a;
    while (!par_fim) {
        if (!par_pede) { cothread_yield(); continue; }
        par_pede = 0; par_ocupado = 1;
        par_pronto = fs_le(fh, (long)par_o, par_buf, par_z);
        par_ocupado = 0;
    }
    return 0;
}
static void par_espera(void) { while (par_pede || par_ocupado) cothread_yield(); }
static void par_liga(void)
{
    if (par_th || !bnk2) return;
    par_buf = (uint8_t *)malloc((bufsz + 3) & ~3u);
    if (!par_buf) return;              /* sem memoria: le como antes */
    par_buf_sz = bufsz;
    par_pede = par_ocupado = par_pronto = par_fim = 0;
    par_th = cothread_create(par_corre, NULL, 8 * 1024, 0);
    if (!par_th) { free(par_buf); par_buf = NULL; par_buf_sz = 0; }
}
static void par_desliga(void)
{
    if (par_th) {
        par_espera();
        par_fim = 1;
        while (!cothread_has_joined(par_th)) cothread_yield();
        cothread_delete(par_th);
        par_th = 0;
    }
    free(par_buf); par_buf = NULL; par_buf_sz = 0;
    par_pronto = par_fim = 0;
}
/* pede o proximo bloco diferente do que acabou de ir para a tela */
static void par_proximo(int frame)
{
    if (!par_th) return;
    uint32_t o = blob_idx[frame * 2];
    for (uint32_t f = (uint32_t)frame + 1; f < n_frames; f++) {
        uint32_t o2 = blob_idx[f * 2], z2 = blob_idx[f * 2 + 1];
        if (o2 == o) continue;         /* repetido: nao precisa ler */
        if (z2 > par_buf_sz) return;
        par_pronto = 0;
        par_o = o2; par_z = z2; par_pede = 1;
        return;
    }
}
#endif

int bank_open(void)
{
    uint32_t hdr[4];

    if (fh) return 1;
    if (!fs_mount()) return 0;
    fh = fopen(variante ? "bankb.dat" : "bank.dat", "rb");
    if (!fh) return 0;
    if (fread(hdr, 4, 4, fh) != 4 ||
        (hdr[0] != 0x4B4E4142 /* 'BANK' */ && hdr[0] != 0x324B4E42 /* 'BNK2' */)) {
        fclose(fh); fh = NULL; return 0;
    }
    bnk2 = hdr[0] == 0x324B4E42;
    n_frames = hdr[1];
    long tam = fs_tam(fh);
    if (n_frames == 0 || n_frames > 4096 || tam <= 0) { fclose(fh); fh = NULL; n_frames = 0; return 0; }

    blob_idx = (uint32_t *)malloc(n_frames * 8);
    if (!blob_idx) { bank_close(); return 0; }
    pal_off = hdr[2];
    pal_cur = -1;
    na_ram = 0;
    pal_blk = 0;
    // No DS Pico a leitura pode falhar: um indice com lixo mandava ler e
    // descomprimir de qualquer lugar. Conferido inteiro, ou nao abre.
    if (!fs_le(fh, 16, blob_idx, n_frames * 8) ||
        (!bnk2 && (uint64_t)pal_off + (uint64_t)n_frames * 512 > (uint64_t)tam)) { bank_close(); return 0; }

    /* BNK2: o bloco e a paleta (512) + o RLE, e comeca depois do indice. */
    uint32_t pz = bnk2 ? 512 : 0, o_min = bnk2 ? 16 + n_frames * 8 : 0;
    bufsz = 0;
    for (uint32_t i = 0; i < n_frames; i++) {
        uint32_t o = blob_idx[i * 2], z = blob_idx[i * 2 + 1];
        if (o < o_min || z < pz + 4 || z > pz + 256 * 192 + 4096 || (uint64_t)o + z > (uint64_t)tam) { bank_close(); return 0; }
        if (z > bufsz) bufsz = z;
    }
    buf = scratch_para(bufsz);
    if (!buf) { bank_close(); return 0; }
#ifdef BANK_PAR
    par_liga();
#endif
    return 1;
}

int bank_count(void) { return (int)n_frames; }

void bank_variante(int b)
{
    b = b ? 1 : 0;
    if (b == variante && fh) return;
    bank_close();
    variante = b;
    bank_open();
}

// A variante RLEVram da BIOS (SWI 0x15, por callbacks) nao escreveu nada aqui,
// embora o mesmo fluxo descomprima certinho para a RAM com RLE. Em vez de
// depender dela, descomprime para um buffer de RAM e leva para a VRAM por DMA,
// que transfere em 32 bits e portanto tambem escapa da restricao de escrita de
// 8 bits da VRAM.
static uint8_t frame_buf[256 * 192] __attribute__((aligned(4)));

/* So descomprime um quadro inteiro e de cabecalho RLE certo (tipo 0x30,
   tamanho que cabe no frame_buf): a BIOS escreve quantos bytes o cabecalho
   disser, e um quadro lido com lixo escrevia por cima do resto da RAM. Se a
   leitura falhou fica o quadro anterior na tela. */
/* RLE da BIOS (tipo 0x30) descomprimido aqui, com limite dos dois lados. A
   decompress() da BIOS so para depois de passar do tamanho: com um quadro que
   chegou estragado do cartao ela escrevia ate 130 bytes depois do frame_buf,
   em cima do ponteiro "scratch" logo atras dele - e o free() seguinte quebrava
   (DS Lite com DS Pico, 2026-11-28, "Data abort" na transformacao). */
static int rle_le(const uint8_t *s, uint32_t ns, uint8_t *d, uint32_t nd)
{
    const uint8_t *fim = s + ns;
    uint32_t o = 0;
    s += 4;
    while (o < nd) {
        if (s >= fim) return 0;
        uint32_t f = *s++, k;
        if (f & 0x80) {
            k = (f & 0x7F) + 3;
            if (s >= fim || k > nd - o) return 0;
            memset(d + o, *s++, k);
        } else {
            k = (f & 0x7F) + 1;
            if (k > (uint32_t)(fim - s) || k > nd - o) return 0;
            memcpy(d + o, s, k);
            s += k;
        }
        o += k;
    }
    return 1;
}

/* O RLE ja lido em b (n bytes) para o frame_buf. 1 = quadro inteiro e certo. */
static int quadro_rle(const uint8_t *b, uint32_t n)
{
    uint32_t h = b[0] | (b[1] << 8) | (b[2] << 16) | ((uint32_t)b[3] << 24);
    if ((h & 0xF0) != 0x30 || (h >> 8) == 0 || (h >> 8) > sizeof frame_buf) { fs_falhas++; return 0; }
    if (!rle_le(b, n, frame_buf, h >> 8)) { fs_falhas++; return 0; }
    return 1;
}

static void quadro(FILE *f, uint32_t off, uint32_t n, uint8_t *b)
{
    if (!fs_le(f, (long)off, b, n)) return;
    quadro_rle(b, n);
}

void bank_prepare(int frame)
{
    if (!fh || frame < 0 || (uint32_t)frame >= n_frames) return;
    uint32_t o = blob_idx[frame * 2], z = blob_idx[frame * 2 + 1];
    /* o comeco da animacao le sempre: entre uma transformacao e outra o
       frame_buf foi da live */
    if (frame == 0) na_ram = 0;
#ifdef BANK_PAR
    if (bnk2 && o == na_ram) { if (!par_pede && !par_ocupado && !par_pronto) par_proximo(frame); return; }
#else
    if (bnk2 && o == na_ram) return;    /* o mesmo quadro de antes: ja esta ai */
#endif
    buf = scratch_para(bufsz);          /* a live pode te-lo trocado */
    if (!buf) return;
    if (!bnk2) { quadro(fh, o, z, buf); return; }
    na_ram = 0;
#ifdef BANK_PAR
    if (par_th) {
        par_espera();                   /* o fh e um so: nada de ler junto */
        const uint8_t *b = buf;
        if (par_pronto && par_o == o && par_z == z) { b = par_buf; par_acertos++; }
        else { par_erros++; if (!fs_le(fh, (long)o, buf, z)) { par_pronto = 0; par_proximo(frame); return; } }
        par_pronto = 0;
        memcpy(pal1, b, 512);
        pal_blk = o;
        if (quadro_rle(b + 512, z - 512)) na_ram = o;
        par_proximo(frame);
        return;
    }
#endif
    if (!fs_le(fh, (long)o, buf, z)) return;     /* fica o quadro anterior */
    memcpy(pal1, buf, 512);
    pal_blk = o;
    if (quadro_rle(buf + 512, z - 512)) na_ram = o;
}

const uint8_t *frame_ram(void) { return frame_buf; }

const uint16_t *bank_pal(int frame)
{
    if (!fh || frame < 0 || (uint32_t)frame >= n_frames) return 0;
    if (bnk2) {                         /* a paleta vem no comeco do bloco */
        uint32_t o = blob_idx[frame * 2];
        if (o != pal_blk) {
#ifdef BANK_PAR
            par_espera();
#endif
            if (!fs_le(fh, (long)o, pal1, 512)) { pal_blk = 0; return 0; }
            pal_blk = o;
        }
        return pal1;
    }
    if (frame != pal_cur) {
        if (!fs_le(fh, (long)(pal_off + (uint32_t)frame * 512), pal1, 512)) { pal_cur = -1; return 0; }
        pal_cur = frame;
    }
    return pal1;
}

void bank_close(void)
{
#ifdef BANK_PAR
    par_desliga();
#endif
    if (fh) { fclose(fh); fh = NULL; }
    free(blob_idx); blob_idx = NULL;
    buf = NULL;                          /* o scratch e dividido: fica */
    pal_cur = -1;
    na_ram = 0;
    pal_blk = 0;
}

// ---------------------------------------------------------------------------
// live.dat: os 8 clipes da KAngel usados no roteiro do Day 0.
// Mesmo empacotamento do bank.dat, mais uma tabela de clipes e outra de
// chaves (tick, quadro). Os quadros sao 256x192 inteiros, na proporcao certa.

static FILE *lfh;
static uint32_t l_frames, l_clips, l_pal_off;
static uint32_t *l_idx;
static uint16_t *l_clip, *l_key;
static uint32_t  l_big;            /* o maior quadro da live: o scratch cobre */
// A paleta de cada quadro fica no arquivo e e lida na hora. Guardar as 833 na
// RAM custava 426 KB - com a live inteira empacotada isso passou do que sobra
// dos 4 MB, e o live_open() falhava calado, deixando a tela de cima preta.
static uint16_t l_pal1[256];
static int l_pal_cur = -1;
/* LIV2 (tools/mklive2.py, 2026-12-09): a paleta vem no comeco do bloco de cada
   quadro, lida junto com a imagem - uma leitura do cartao por quadro em vez de
   duas. O 'LIVE' antigo continua abrindo. */
static int l_v2;

int live_open(void)
{
    uint32_t h[7];

    if (lfh) return 1;
    if (!fs_mount()) return 0;
    lfh = fopen("live.dat", "rb");
    if (!lfh) return 0;
    if (fread(h, 4, 7, lfh) != 7 ||
        (h[0] != 0x4556494C /* 'LIVE' */ && h[0] != 0x3256494C /* 'LIV2' */)) {
        fclose(lfh); lfh = NULL; return 0;
    }
    l_v2 = h[0] == 0x3256494C;
    l_frames = h[1];
    l_clips  = h[2];
    long tam = fs_tam(lfh);
    // Tudo conferido contra o arquivo: no DS Pico um indice lido com lixo
    // mandava a live ler de qualquer lugar (ver quadro()).
    if (l_frames == 0 || l_frames > 8192 || l_clips == 0 || l_clips > 4096 || tam <= 0 ||
        (!l_v2 && (uint64_t)h[3] + (uint64_t)l_frames * 512 > (uint64_t)tam)) goto falha;
    l_idx  = (uint32_t *)malloc(l_frames * 8);
    if (!l_idx) goto falha;
    if (!fs_le(lfh, 28, l_idx, l_frames * 8)) goto falha;
    {
        uint32_t big = 0, pz = l_v2 ? 512 : 0, o_min = l_v2 ? h[6] : 0;
        for (uint32_t i = 0; i < l_frames; i++) {
            uint32_t o = l_idx[i * 2], z = l_idx[i * 2 + 1];
            if (o < o_min || z < pz + 4 || z > pz + 256 * 192 + 4096 || (uint64_t)o + z > (uint64_t)tam) goto falha;
            if (z > big) big = z;
        }
        l_big = big;
        if (!scratch_para(big)) goto falha;
    }
    l_clip = (uint16_t *)malloc(l_clips * 8);
    if (!l_clip) goto falha;
    l_pal_off = h[3];
    l_pal_cur = -1;
    if (!fs_le(lfh, (long)h[4], l_clip, l_clips * 8)) goto falha;

    uint32_t nk = 0;
    for (uint32_t i = 0; i < l_clips; i++) nk += l_clip[i * 4 + 1];
    if (nk == 0 || nk > 65536) goto falha;
    for (uint32_t i = 0; i < l_clips; i++)       /* cada clipe dentro da tabela de chaves */
        if ((uint32_t)l_clip[i * 4] + l_clip[i * 4 + 1] > nk) goto falha;
    l_key = (uint16_t *)malloc(nk * 4);
    if (!l_key) goto falha;
    if (!fs_le(lfh, (long)h[5], l_key, nk * 4)) goto falha;
    return 1;

falha:
    // Sem memoria a live fica sem imagem, mas nao pela metade: meio aberta, o
    // live_prepare lia do cartao para um ponteiro nulo e escrevia por cima do
    // codigo do jogo.
    free(l_idx); l_idx = NULL;
    free(l_clip); l_clip = NULL;
    free(l_key); l_key = NULL;
    fclose(lfh); lfh = NULL;
    return 0;
}

int live_clip_nkeys(int clip)
{
    if (!l_clip || clip < 0 || (uint32_t)clip >= l_clips) return 0;
    return l_clip[clip * 4 + 1];
}

int live_clip_len(int clip)
{
    if (!l_clip || clip < 0 || (uint32_t)clip >= l_clips) return 1;
    int n = l_clip[clip * 4 + 2];
    return n > 0 ? n : 1;
}

void live_clip_key(int clip, int i, int *tick, int *frame)
{
    *tick = 0; *frame = 0;
    if (!l_clip || clip < 0 || (uint32_t)clip >= l_clips) return;
    if (i < 0 || i >= l_clip[clip * 4 + 1]) return;
    int k = l_clip[clip * 4] + i;
    *tick  = l_key[k * 2];
    *frame = l_key[k * 2 + 1];
}

void live_prepare(int frame)
{
    if (!lfh || frame < 0 || (uint32_t)frame >= l_frames) return;
    na_ram = 0;                         /* o frame_buf agora e da live */
    uint8_t *lb = scratch_para(l_big);
    if (!lb) return;
    uint32_t o = l_idx[frame * 2], z = l_idx[frame * 2 + 1];
    if (!l_v2) quadro(lfh, o, z, lb);
    else if (fs_le(lfh, (long)o, lb, z)) {
        // as cores vieram junto: o live_frame_pal() seguinte nao vai ao cartao
        memcpy(l_pal1, lb, 512);
        if (qt_live_tipo(frame)) qt_pal(l_pal1);     /* as cores das pecas do quarto */
        l_pal_cur = frame;
        quadro_rle(lb + 512, z - 512);
    }
    // o quarto que muda: as pecas da vez onde ela nao esta na frente
    int qt = qt_live_mascara(frame);
    if (qt) qt_quadro(frame_buf, qt);
}

void live_pal_esquece(void) { l_pal_cur = -1; }

const uint16_t *live_frame_pal(int frame)
{
    if (!lfh || frame < 0 || (uint32_t)frame >= l_frames) return 0;
    if (frame != l_pal_cur) {
        long po = l_v2 ? (long)l_idx[frame * 2] : (long)(l_pal_off + (uint32_t)frame * 512);
        if (!fs_le(lfh, po, l_pal1, 512)) { l_pal_cur = -1; return 0; }
        if (qt_live_tipo(frame)) qt_pal(l_pal1);     /* as cores das pecas do quarto */
        l_pal_cur = frame;
    }
    return l_pal1;
}
