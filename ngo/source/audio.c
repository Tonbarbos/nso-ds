// Som: BGM por streaming do NitroFS + efeitos pelo soundbank do maxmod.
//
// Os 60 s de InternetOverdose a 16 kHz sao 0,92 MiB - carregar na RAM sairia
// caro, entao o maxmod puxa do cartao em pedacos e o laco reinicia sozinho
// quando o arquivo acaba.

#include <nds.h>
#include <maxmod9.h>
#include <filesystem.h>
#include <stdio.h>
#include <stdlib.h>
#include "fs.h"
#include "audio.h"
#include "sfxids.h"


// A BGM toca por um anel de 64 KiB realimentado no laco principal.
//
// Carregar a faixa inteira na RAM nao servia: o "Approval desire" tem 2,5 MiB
// e o malloc voltava NULL depois que o soundbank (0,7 MiB) ja estava na heap -
// era por isso que a musica da selecao de save nao tocava. E ler o arquivo
// dentro do callback do maxmod tambem nao: ele roda em contexto de interrupcao
// e a I/O de NitroFS corrompia o audio. Entao o callback so copia do anel e
// quem le do cartao e o audio_frame(), uma vez por quadro.
#define BGM_RATE  22050
#define RING_SZ   (64 * 1024)          /* ~3 s de folga a 22 kHz */

static uint8_t  ring[RING_SZ] __attribute__((aligned(4)));
static volatile unsigned ring_r, ring_w;   /* posicoes absolutas, so crescem */
static FILE    *bgm_fh;
static long     bgm_len;
static int      playing;
static int      ok;

volatile int bgm_warp = 0;   /* lido dentro da interrupcao do maxmod */
static unsigned warp_ph = 0;

/* A banda estreita que o Magic Paper DEIXA.
 *
 * No ShaderAudioFader o ramo EffectType.Psyche nao volta ao neutro quando o
 * peso cai a zero: o Lowpass_Cutoff fica em 2000 Hz, o Highpass_Cutoff em 1000
 * e a Lowpass_Resonance em 5, independentes do peso. Ou seja, acabada a
 * alucinacao a musica CONTINUA passando por uma banda de 1 a 2 kHz - e so um
 * ResetShader a desfaz, que e o que o Action_Sleep* faz ao virar o periodo do
 * dia (e o EndScenario, ao fim da live de um final).
 *
 * Medido no video do Welcome To My Religion: em 33:05, ja depois dos 16 s do
 * ResetShaderCalmly, a energia esta 98% entre 1 e 4 kHz e praticamente nada
 * abaixo de 500 Hz; antes do remedio, em 32:10, 99,7% dela esta abaixo de 500.
 *
 * Aqui sao dois polos simples em cascata sobre o PCM de 8 bits, com o estado em
 * 1/256 de amostra para o passa-baixa nao escadear.
 */
volatile int bgm_band = 0;
static int bp_lp, bp_hp;

static void band_block(uint8_t *p, unsigned n)
{
    int lp = bp_lp, hp = bp_hp;
    for (unsigned i = 0; i < n; i++) {
        int x = (int)(int8_t)p[i] << 8;
        lp += (x - lp) >> 1;          /* passa-baixa em ~2 kHz a 22 kHz */
        hp += (lp - hp) >> 2;         /* o que sobra abaixo de ~1 kHz */
        int y = ((lp - hp) * 3) >> 8; /* x3: o ganho que a ressonancia daria */
        if (y > 127) y = 127;
        else if (y < -128) y = -128;
        p[i] = (uint8_t)(int8_t)y;
    }
    bp_lp = lp; bp_hp = hp;
}

static void warp_block(uint8_t *p, unsigned n)
{
    int w = bgm_warp;
    unsigned hold = 1u + (unsigned)((w * 7) / 255);   /* 1 a 8 amostras */
    if (hold > 1)
        for (unsigned i = 0; i < n; i++) {
            unsigned m = i % hold;
            if (m) p[i] = p[i - m];
        }
    warp_ph += n;
    // um pedaco ao contrario de vez em quando: o "engasgo" do glitch
    if (w > 120 && (warp_ph & 0x2000)) {
        unsigned m = n < 256 ? n : 256;
        for (unsigned i = 0; i < m / 2; i++) {
            uint8_t t = p[i];
            p[i] = p[m - 1 - i];
            p[m - 1 - i] = t;
        }
    }
}

static mm_word on_stream(mm_word len, mm_addr dest, mm_stream_formats fmt)
{
    (void)fmt;
    uint8_t *out = (uint8_t *)dest;
    unsigned r = ring_r, avail = ring_w - r;
    mm_word done = 0;

    if (avail > len) avail = len;
    while (done < avail) {
        unsigned off = (r + done) % RING_SZ;
        unsigned n = RING_SZ - off;
        if (n > avail - done) n = avail - done;
        memcpy(out + done, ring + off, n);
        done += n;
    }
    ring_r = r + done;
    if (done < len) memset(out + done, 0, len - done);   /* silencio se faltar */
    // A distorcao e aplicada AQUI, na saida, e nao na entrada do anel: o anel
    // guarda quase 3 s de musica, entao estragar os bytes na hora de ler do
    // cartao so chegava no alto-falante tres segundos depois do glitch visual.
    if (bgm_warp) warp_block(out, len);
    if (bgm_band) band_block(out, len);
    return len;
}

// Distorcao da BGM durante o efeito dos remedios. O jogo faz isso por shader e
// mixer; aqui a musica ja passa por este ponto como PCM de 8 bits com sinal,
// entao da para estragar na entrada do anel: um sample-and-hold com o periodo
// andando (isso puxa a afinacao para baixo e serrilha tudo) e, de vez em
// quando, um bloco tocado ao contrario. `bgm_warp` vai de 0 (limpo) a 255.

// Enche o anel ate o fim, reiniciando o arquivo quando ele acaba (a faixa e um
// loop). Roda no laco principal, nunca dentro da interrupcao.
static void bgm_feed(void)
{
    if (!bgm_fh) return;
    unsigned free_sp = RING_SZ - (ring_w - ring_r);
    while (free_sp > 512) {
        unsigned off = ring_w % RING_SZ;
        unsigned n = RING_SZ - off;
        if (n > free_sp) n = free_sp;
        size_t got = fread(ring + off, 1, n, bgm_fh);
        if (got == 0) {                       // fim da faixa: volta ao inicio
            if (fseek(bgm_fh, 0, SEEK_SET) != 0) return;
            got = fread(ring + off, 1, n, bgm_fh);
            if (got == 0) return;
        }
        ring_w += (unsigned)got;
        free_sp -= (unsigned)got;
    }
}

// MEDIDO: o soundbank vai para a RAM inteiro, e o teto e por volta de 1,3 MiB.
// Acima disso o malloc falha, o audio_init retorna e o jogo fica SEM SOM NENHUM,
// sem erro visivel. Tentei um buffer estatico para o linker reclamar no lugar,
// mas ele nao cabe no BSS: a heap aproveita melhor a memoria que sobra.
// O que resolveu de verdade foi baixar os efeitos para 16 kHz no mkaudio.py -
// 27% menores sem encurtar nenhum. A sonda SND na tela de escolha do dia diz o
// tamanho atual e se ele coube.

// Quanto o soundbank pesa e se ele coube. Sem isto, ficar sem som e uma falha
// silenciosa: o audio_init so retorna e nada avisa.
long snd_bytes = 0;
int  audio_ok(void) { return ok; }
long audio_bytes(void) { return snd_bytes; }

void audio_init(void)
{
    // mmInitDefault("soundbank.bin") travava a ROM em tela branca. A saida foi
    // ler o soundbank do NitroFS para a RAM e usar mmInitDefaultMem, que nao
    // depende do sistema de arquivos interno do maxmod.
    // Sem nitroFSInit aqui: o bank_open() ja montou o NitroFS e uma segunda
    // montagem devolve ENODEV, o que fazia o soundbank nunca ser lido.
    if (!fs_mount()) return;

    FILE *f = fopen("soundbank.bin", "rb");
    if (!f) return;
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    snd_bytes = n;                 /* para o diagnostico na tela */
    void *buf = malloc((size_t)n);
    if (!buf) { fclose(f); return; }
    fread(buf, 1, (size_t)n, f);
    fclose(f);

    mmInitDefaultMem((mm_addr)buf);
    ok = 1;
    mmLoadEffect(SND_BOOT_PIKO);
    mmLoadEffect(SND_BOOT_HDD);
    mmLoadEffect(SND_BOOT_CAUTION);
    mmLoadEffect(SND_BOOT_JINGLE);
    mmLoadEffect(SND_DAY_START);
    mmLoadEffect(SND_UI_CLICK);
    mmLoadEffect(SND_UI_SELECT);
    mmLoadEffect(SND_UI_CONFIRM);
    mmLoadEffect(SND_UI_CANCEL);
    mmLoadEffect(SND_UI_ERROR);
    mmLoadEffect(SND_JINE_RECEIVE);
    mmLoadEffect(SND_JINE_SEND);
    mmLoadEffect(SND_NOTIFICATION);
    mmLoadEffect(SND_STATUS_SHOWDIFF);
    mmLoadEffect(SND_STATUS_UP);
    mmLoadEffect(SND_STATUS_DOWN);
    mmLoadEffect(SND_NADENADE);
    mmLoadEffect(SND_NADENADE2);
    mmLoadEffect(SND_SUPERCHAT);
    mmLoadEffect(SND_TRASH);
    mmLoadEffect(SND_STREAM_END);
    mmLoadEffect(SND_RESULT_START);
    mmLoadEffect(SND_RENEWAL);
    mmLoadEffect(SND_STRESS_UP1);
    mmLoadEffect(SND_STRESS_UP2);
    mmLoadEffect(SND_STRESS_UP3);
    mmLoadEffect(SND_STRESS_DOWN);
    mmLoadEffect(SND_ZAZAZA);
    mmLoadEffect(SND_PIYO);        /* Yusayusa: um por balanco da janela */
    mmLoadEffect(SND_TETEHEN);     /* ChipGetCover: a janela de ideia nova */
    mmLoadEffect(SND_PIEN);        /* cada atalho que aparece no Dia 2 */
    mmLoadEffect(SND_MAIL);        /* o e-mail do aluguel, no Dia 3 */
    mmLoadEffect(SND_BLUESCREEN);  /* o beep da tela de GAME OVER */
    mmLoadEffect(SND_HEARTBEAT);   /* o quiz do Ending_Needy */
    mmLoadEffect(SND_ZUGOZUGO);
    mmLoadEffect(SND_ZUBASI);
    mmLoadEffect(SND_BUGO);
    mmLoadEffect(SND_SEX_ZUBA);
    mmLoadEffect(SND_SEX_PERO);
    mmLoadEffect(SND_GAMEPLAY);
    mmLoadEffect(SND_TAKEPILL1);
    mmLoadEffect(SND_TAKEPILL2);
    mmLoadEffect(SND_TAKEPILL3);
    mmLoadEffect(SND_TAKEPILL4);
    mmLoadEffect(SND_PILL_SHAKE);
    mmLoadEffect(SND_POKO);
    mmLoadEffect(SND_ZUGYAAN);
    mmLoadEffect(SND_GOSOGOSO);
}

void bgm_start(const char *file)
{
    if (!ok) return;
    if (playing) { mmStreamClose(); playing = 0; }   // troca de faixa
    if (bgm_fh) { fclose(bgm_fh); bgm_fh = NULL; }

    bgm_fh = fopen(file, "rb");
    if (!bgm_fh) return;
    fseek(bgm_fh, 0, SEEK_END);
    bgm_len = ftell(bgm_fh);
    fseek(bgm_fh, 0, SEEK_SET);
    if (bgm_len <= 0) { fclose(bgm_fh); bgm_fh = NULL; return; }

    ring_r = ring_w = 0;
    bgm_feed();                 // abre com o anel cheio, sem engasgo inicial

    mm_stream s;
    s.sampling_rate = BGM_RATE;
    s.buffer_length = 4096;
    s.callback      = on_stream;
    s.format        = MM_STREAM_8BIT_MONO;
    s.timer         = MM_TIMER0;
    s.manual        = 1;   // o main loop chama mmStreamUpdate
    mmStreamOpen(&s);
    playing = 1;
}

void bgm_stop(void)
{
    if (playing) { mmStreamClose(); playing = 0; }
    if (bgm_fh) { fclose(bgm_fh); bgm_fh = NULL; }
}

void sfx(int id)
{
    if (ok) mmEffect((mm_word)id);
}

// O maxmod exige mmStreamUpdate() uma vez por quadro; sem isso o stream
// nao avanca e a ROM trava logo depois do mmStreamOpen.
void audio_frame(void)
{
    if (!ok || !playing) return;
    bgm_feed();          // le do cartao aqui, fora da interrupcao
    mmStreamUpdate();
}
