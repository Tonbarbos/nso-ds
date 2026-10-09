// NitroFS montado uma unica vez.
//
// nitroFSInit() so pode ser chamado uma vez: a segunda chamada devolve ENODEV,
// e como bank.c, live.c e o soundbank montavam cada um por conta propria, o
// primeiro a rodar ficava com o sistema de arquivos e os outros falhavam.
#include <nds.h>
#include <filesystem.h>
#include <fat.h>
#include <stdio.h>
#include "fs.h"

int fs_ok;

int fs_mount(void)
{
    if (!fs_ok && nitroFSInit(NULL)) fs_ok = 1;
    return fs_ok;
}

// O cartao (DLDI no flashcart e no melonDS, o SD no DSi). Tenta uma vez so.
static int fat_ok = -1;
static const char *sav_nome(void)
{
    if (fat_ok < 0) fat_ok = fatInitDefault() ? 1 : 0;
    if (!fat_ok) return 0;
    return isDSiMode() ? "sd:/ngo_ds.sav" : "fat:/ngo_ds.sav";
}

#define SAV_MAGIC 0x5347474E   /* "NGGS" */
int sav_le(sav_t *s)
{
    const char *n = sav_nome();
    if (!n) return 0;
    FILE *f = fopen(n, "rb");
    if (!f) return 0;
    unsigned char b[37] = { 0 };
    int lidos = (int)fread(b, 1, 37, f);
    fclose(f);
    if (lidos < 16) return 0;
    unsigned m = b[0] | (b[1] << 8) | (b[2] << 16) | ((unsigned)b[3] << 24);
    if (m != SAV_MAGIC || b[4] < 1 || b[4] > 4) return 0;
    s->lingua = (b[4] >= 4 && lidos >= 37) ? b[36] : 0;
    // v2: mais 4 bytes, as pastas zip abertas. O v1 fica com elas zeradas.
    for (int i = 0; i < 16; i++) s->fotos[i] = (b[4] >= 3 && lidos >= 36) ? b[20 + i] : 0;
    s->zips = (b[4] >= 2 && lidos >= 20)
              ? (b[16] | (b[17] << 8) | (b[18] << 16) | ((unsigned)b[19] << 24)) : 0;
    s->endings = b[8] | (b[9] << 8) | (b[10] << 16) | ((unsigned)b[11] << 24);
    s->bgm = b[12]; s->se = b[13]; s->net = b[14]; s->adieu = b[15];
    s->himitu = b[5];
    return 1;
}

int sav_grava(const sav_t *s)
{
    const char *n = sav_nome();
    if (!n) return 0;
    unsigned char b[37] = { 0 };
    unsigned m = SAV_MAGIC;
    for (int i = 0; i < 4; i++) {
        b[i] = (m >> (8 * i)) & 255;
        b[8 + i] = (s->endings >> (8 * i)) & 255;
        b[16 + i] = (s->zips >> (8 * i)) & 255;
    }
    b[4] = 4;
    b[36] = s->lingua;
    for (int i = 0; i < 16; i++) b[20 + i] = s->fotos[i];
    b[12] = s->bgm; b[13] = s->se; b[14] = s->net; b[15] = s->adieu;
    b[5] = s->himitu;
    FILE *f = fopen(n, "wb");
    if (!f) return 0;
    int ok = fwrite(b, 1, 37, f) == 37;
    fclose(f);
    return ok;
}
