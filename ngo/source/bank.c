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
#include "bank.h"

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

int bank_open(void)
{
    uint32_t hdr[4];

    if (fh) return 1;
    if (!fs_mount()) return 0;
    fh = fopen("bank.dat", "rb");
    if (!fh) return 0;
    if (fread(hdr, 4, 4, fh) != 4 || hdr[0] != 0x4B4E4142 /* 'BANK' */) {
        fclose(fh); fh = NULL; return 0;
    }
    n_frames = hdr[1];

    blob_idx = (uint32_t *)malloc(n_frames * 8);
    if (!blob_idx) { bank_close(); return 0; }
    fread(blob_idx, 8, n_frames, fh);
    pal_off = hdr[2];
    pal_cur = -1;

    bufsz = 0;
    for (uint32_t i = 0; i < n_frames; i++)
        if (blob_idx[i * 2 + 1] > bufsz) bufsz = blob_idx[i * 2 + 1];
    buf = (uint8_t *)malloc((bufsz + 3) & ~3u);
    if (!buf) { bank_close(); return 0; }
    return 1;
}

int bank_count(void) { return (int)n_frames; }

// A variante RLEVram da BIOS (SWI 0x15, por callbacks) nao escreveu nada aqui,
// embora o mesmo fluxo descomprima certinho para a RAM com RLE. Em vez de
// depender dela, descomprime para um buffer de RAM e leva para a VRAM por DMA,
// que transfere em 32 bits e portanto tambem escapa da restricao de escrita de
// 8 bits da VRAM.
static uint8_t frame_buf[256 * 192] __attribute__((aligned(4)));

void bank_prepare(int frame)
{
    if (!fh || frame < 0 || (uint32_t)frame >= n_frames) return;
    fseek(fh, (long)blob_idx[frame * 2], SEEK_SET);
    fread(buf, 1, blob_idx[frame * 2 + 1], fh);
    decompress(buf, frame_buf, RLE);
}

const uint8_t *frame_ram(void) { return frame_buf; }

const uint16_t *bank_pal(int frame)
{
    if (!fh || frame < 0 || (uint32_t)frame >= n_frames) return 0;
    if (frame != pal_cur) {
        fseek(fh, (long)(pal_off + (uint32_t)frame * 512), SEEK_SET);
        if (fread(pal1, 2, 256, fh) != 256) return 0;
        pal_cur = frame;
    }
    return pal1;
}

void bank_close(void)
{
    if (fh) { fclose(fh); fh = NULL; }
    free(blob_idx); blob_idx = NULL;
    free(buf);   buf   = NULL;
    pal_cur = -1;
}

// ---------------------------------------------------------------------------
// live.dat: os 8 clipes da KAngel usados no roteiro do Day 0.
// Mesmo empacotamento do bank.dat, mais uma tabela de clipes e outra de
// chaves (tick, quadro). Os quadros sao 256x192 inteiros, na proporcao certa.

static FILE *lfh;
static uint32_t l_frames, l_clips, l_pal_off;
static uint32_t *l_idx;
static uint16_t *l_clip, *l_key;
static uint8_t  *l_buf;
// A paleta de cada quadro fica no arquivo e e lida na hora. Guardar as 833 na
// RAM custava 426 KB - com a live inteira empacotada isso passou do que sobra
// dos 4 MB, e o live_open() falhava calado, deixando a tela de cima preta.
static uint16_t l_pal1[256];
static int l_pal_cur = -1;

int live_open(void)
{
    uint32_t h[7];

    if (lfh) return 1;
    if (!fs_mount()) return 0;
    lfh = fopen("live.dat", "rb");
    if (!lfh) return 0;
    if (fread(h, 4, 7, lfh) != 7 || h[0] != 0x4556494C /* 'LIVE' */) {
        fclose(lfh); lfh = NULL; return 0;
    }
    l_frames = h[1];
    l_clips  = h[2];
    l_idx  = (uint32_t *)malloc(l_frames * 8);
    l_clip = (uint16_t *)malloc(l_clips * 8);
    if (!l_idx || !l_clip) return 0;
    fread(l_idx, 8, l_frames, lfh);
    l_pal_off = h[3];
    l_pal_cur = -1;
    fseek(lfh, (long)h[4], SEEK_SET);
    fread(l_clip, 8, l_clips, lfh);

    uint32_t nk = 0;
    for (uint32_t i = 0; i < l_clips; i++) nk += l_clip[i * 4 + 1];
    l_key = (uint16_t *)malloc(nk * 4);
    if (!l_key) return 0;
    fseek(lfh, (long)h[5], SEEK_SET);
    fread(l_key, 4, nk, lfh);

    uint32_t big = 0;
    for (uint32_t i = 0; i < l_frames; i++)
        if (l_idx[i * 2 + 1] > big) big = l_idx[i * 2 + 1];
    l_buf = (uint8_t *)malloc((big + 3) & ~3u);
    return l_buf != NULL;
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
    fseek(lfh, (long)l_idx[frame * 2], SEEK_SET);
    fread(l_buf, 1, l_idx[frame * 2 + 1], lfh);
    decompress(l_buf, frame_buf, RLE);
}

const uint16_t *live_frame_pal(int frame)
{
    if (!lfh || frame < 0 || (uint32_t)frame >= l_frames) return 0;
    if (frame != l_pal_cur) {
        fseek(lfh, (long)(l_pal_off + (uint32_t)frame * 512), SEEK_SET);
        if (fread(l_pal1, 2, 256, lfh) != 256) return 0;
        l_pal_cur = frame;
    }
    return l_pal1;
}
