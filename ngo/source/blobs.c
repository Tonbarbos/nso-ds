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
#include <string.h>
#include "fs.h"
#include "tweet.h"
#include "anim.h"

// --- fotos de post -------------------------------------------------------
// Duas fatias, porque uma pagina do Tweeter desenha duas fotos por quadro
// enquanto os contadores de retweet sobem. Com uma so, cada quadro relia 40 KB
// do cartao.
#define TW_IMG_SZ  (TW_IMG_W * TW_IMG_H)
#define TW_REC     (TW_IMG_SZ + TW_PICN * 2)
#define TW_HDR     20                       /* magica, n, w, h, ncores */
#define TW_SLOTS   2

static uint8_t  tw_pix[TW_SLOTS][TW_IMG_SZ] __attribute__((aligned(4)));
static uint16_t tw_pal[TW_SLOTS][TW_PICN];
static int   tw_qual[TW_SLOTS] = { -1, -1 };
static int   tw_prox;                       /* proxima fatia a ser gasta */

// Deixa a foto `i` em RAM e devolve a fatia onde ela ficou, ou -1.
static int tw_slot(int i)
{
    if (i < 0 || i >= N_TWIMG) return -1;
    for (int s = 0; s < TW_SLOTS; s++)
        if (tw_qual[s] == i) return s;

    // O arquivo abre e FECHA a cada leitura. Deixa-lo aberto somava um quinto
    // descritor sobre o cartao - bank.dat, live.dat, a BGM e o animbase.dat ja
    // estavam abertos - e a janela do Tweeter travava na rodinha ao abrir.
    FILE *f = fs_mount() ? fopen("twimg.dat", "rb") : NULL;
    if (!f) return -1;

    int s = tw_prox;
    tw_prox = (tw_prox + 1) % TW_SLOTS;
    tw_qual[s] = -1;              /* leitura pela metade nao vale como cache */
    int ok = fseek(f, TW_HDR + (long)i * TW_REC, SEEK_SET) == 0 &&
             fread(tw_pix[s], 1, TW_IMG_SZ, f) == TW_IMG_SZ &&
             fread(tw_pal[s], 2, TW_PICN, f) == TW_PICN;
    fclose(f);
    if (!ok) return -1;
    tw_qual[s] = i;
    return s;
}

// Sem o arquivo, preto e uma paleta vazia: o post continua legivel, so a foto
// e que sai em branco. Melhor do que devolver ponteiro nulo para o memcpy.
static uint8_t  tw_vazio[TW_IMG_SZ] __attribute__((aligned(4)));
static uint16_t tw_pal_vazia[TW_PICN];

const uint8_t *tw_img(int i)
{
    int s = tw_slot(i);
    return s < 0 ? tw_vazio : tw_pix[s];
}

const uint16_t *tw_img_pal(int i)
{
    int s = tw_slot(i);
    return s < 0 ? tw_pal_vazia : tw_pal[s];
}

// --- a motosserra do Nerdy Girl Overload --------------------------------
// Dezessete quadros de 56x384 com uma paleta so, em nitrofs/chainsaw.dat: os
// cinco primeiros sao o "idle" e os doze seguintes o "win" do OnFever. Um
// quadro tem 21 KB; a dez quadros por segundo isso e menos do que a animacao da
// live ja le do cartao, entao ele vem de la a cada troca em vez de morar na RAM.
#define CS_HDR  12
static uint8_t cs_pix[CHAINSAW_W * CHAINSAW_H] __attribute__((aligned(4)));
static int cs_qual = -1;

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

const uint8_t *chainsaw_img(int i)
{
    if (i < 0 || i >= CHAINSAW_N) i = 0;
    if (cs_qual == i) return cs_pix;
    FILE *f = fs_mount() ? fopen("chainsaw.dat", "rb") : NULL;
    if (!f) return cs_pix;
    uint8_t h[CS_HDR];
    if (fread(h, 1, CS_HDR, f) == CS_HDR) {
        long nc = h[10] | (h[11] << 8);
        long off = CS_HDR + nc * 2 + (long)i * (CHAINSAW_W * CHAINSAW_H);
        if (fseek(f, off, SEEK_SET) == 0 &&
            fread(cs_pix, 1, CHAINSAW_W * CHAINSAW_H, f) ==
                CHAINSAW_W * CHAINSAW_H)
            cs_qual = i;
    }
    fclose(f);
    return cs_pix;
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
    if (fseek(f, AB_HDR + (long)i * AB_SZ, SEEK_SET) == 0 &&
        fread(ab_pix[s], 1, AB_SZ, f) == AB_SZ)
        ab_qual[s] = i;
    fclose(f);
    return ab_pix[s];
}
