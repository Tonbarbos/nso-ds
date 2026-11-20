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
/* A ressonancia do passa-baixa: 0, 1, 2 = Q 5, 6, 7 (Psyche: 5 + 2w). */
volatile int bgm_band_q = 0;

/* Os dois filtros do ramo Psyche, como o mixer do Unity os tem: passa-baixa
 * em 2 kHz com ressonancia, e passa-alta em 1 kHz. Biquads (a forma do
 * "cookbook" de R. Bristow-Johnson), coeficientes em 1/16384, amostra escalada
 * x64 dentro do filtro.
 *
 * A versao anterior eram dois polos simples, sem ressonancia: a musica saia
 * larga. MEDIDO no video (transformacao do dia 28, 26:48): 97% da energia na
 * oitava de 2 kHz; com estes filtros, na simulacao da mesma conta, 87% - e as
 * variantes mais ingremes testadas ficaram mais longe do original.
 */
static const int16_t BQ_LP[3][5] = {
    { 1228, 2457, 1228, -26177, 14707 },     /* Q 5 */
    { 1239, 2478, 1239, -26402, 14974 },     /* Q 6 */
    { 1247, 2493, 1247, -26565, 15168 },     /* Q 7 */
};
static const int16_t BQ_HP[5] = { 14075, -28151, 14075, -27571, 12346 };
static int bq_l[4], bq_h[4];                  /* x1 x2 y1 y2 de cada um */

static inline int bq(const int16_t *c, int *st, int x)
{
    int acc = c[0] * x + c[1] * st[0] + c[2] * st[1] - c[3] * st[2] - c[4] * st[3];
    int y = acc >> 14;
    st[1] = st[0]; st[0] = x;
    st[3] = st[2]; st[2] = y;
    return y;
}

static void band_block(uint8_t *p, unsigned n)
{
    int q = bgm_band_q;
    if (q < 0) q = 0;
    if (q > 2) q = 2;
    const int16_t *lp = BQ_LP[q];
    for (unsigned i = 0; i < n; i++) {
        int x = (int)(int8_t)p[i] << 6;
        int y = bq(BQ_HP, bq_h, bq(lp, bq_l, x)) >> 6;
        if (y > 127) y = 127;
        else if (y < -128) y = -128;
        p[i] = (uint8_t)(int8_t)y;
    }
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

/* O mixer do ShaderAudioFader, na parte que os finais usam: velocidade
 * (Master_Pitch), distorcao (Dist_Level), deslocador de tom (PS_Pitch), eco
 * (Echo_*) e passa-alta (Highpass_Cutoff). Os numeros vem prontos do laco
 * principal (audio_fx); aqui so se aplica, amostra a amostra.
 *
 *   velocidade: le o anel a `fx_vel`/256 amostras por amostra de saida - muda
 *               tom e andamento juntos, como o pitch do grupo do mixer;
 *   tom:        deslocador por linha de atraso, duas leituras meia janela
 *               defasadas e cruzadas em triangulo (o andamento nao muda);
 *   eco:        guardado a meia taxa (11 kHz) para caber os ~0,9 s do OD em
 *               10 KB. NAO sai da heap: a folga dela e menor que isso - o
 *               malloc do eco, no remedio do dia 25, deixava a live seguinte
 *               sem memoria para as tabelas dela, e o jogo travava com a tela
 *               de cima preta. Quem empresta o espaco e o main.c (audio_fx_mem),
 *               com um buffer que esta ocioso quando os efeitos tocam.
 */
volatile int fx_on = 0;
static volatile int fx_vel = 256, fx_ps = 256, fx_dist = 0;
static volatile int fx_eco_n = 0, fx_eco_fb = 0, fx_eco_dry = 256, fx_eco_wet = 0;
static volatile int fx_hp = 256;             /* coeficiente do passa-alta, /256 */
static unsigned fx_pos = 0;                  /* fracao da leitura, em 1/256 */
#define PS_W 1024
static int8_t ps_hist[PS_W];
static unsigned ps_w = 0, ps_ph = 0;         /* ps_ph em 1/256 de amostra */
#define ECO_MAX 10240
static int8_t *eco_buf = 0;
static int eco_max = 0;
static unsigned eco_w = 0, eco_meia = 0;

void audio_fx_mem(void *buf, int bytes)
{
    eco_buf = (int8_t *)buf;
    eco_max = bytes < ECO_MAX ? bytes : ECO_MAX;
}
static int hp_x = 0, hp_y = 0;

void audio_fx(int vel, int ps, int dist, int eco_ms, int eco_fb, int eco_dry,
              int eco_wet, int hp_hz)
{
    if (vel < 26) vel = 26;
    if (vel > 1024) vel = 1024;
    if (ps < 128) ps = 128;
    if (ps > 512) ps = 512;                  /* o PitchShifter do Unity vai a 2x */
    int n = 0;
    if (eco_wet > 0 && eco_ms > 0 && eco_buf && eco_max > 16) {
        // o eco comeca agora: a linha de atraso sai limpa (o buffer e
        // emprestado, e traz o que o dono deixou nele)
        if (!fx_eco_wet) { memset(eco_buf, 0, eco_max); eco_w = 0; }
        n = (eco_ms * (BGM_RATE / 2)) / 1000;
        if (n > eco_max - 1) n = eco_max - 1;
        if (n < 1) n = 1;
    }
    // passa-alta de um polo: a = 1 / (1 + 2 pi fc / fs), em 1/256
    int hp = 256;
    if (hp_hz > 20) hp = (256 * BGM_RATE) / (BGM_RATE + (6 * hp_hz * 314) / 300);
    fx_vel = vel; fx_ps = ps; fx_dist = dist;
    fx_eco_fb = eco_fb; fx_eco_dry = eco_dry; fx_eco_wet = n ? eco_wet : 0;
    fx_eco_n = n;
    fx_hp = hp;
    fx_on = (vel != 256 || ps != 256 || dist > 0 || fx_eco_wet > 0 || hp < 250);
}

static inline int satura(int v)
{
    return v > 127 ? 127 : (v < -128 ? -128 : v);
}

/* ShaderAudioFader.MogoMogo: escolhendo um comentario na live (isGensoku), a
 * musica sai com o tom a 80% (PS_Pitch 0,8; o andamento nao muda) e abafada
 * (Lowpass_Cutoff 1200 Hz). Camada propria, depois dos efeitos dos remedios e
 * dos finais: ligar e desligar aqui nao mexe neles. */
static volatile int mogo_on = 0;
#define MG_W 1024
static int8_t mg_hist[MG_W];
static unsigned mg_w = 0, mg_ph = 0;
static int mg_bq[4];                            /* x1 x2 y1 y2 */
#define MG_PS 205                               /* 0,8 em 1/256 */
/* Lowpass_Cutoff 1200 Hz, Lowpass_Resonance 1 (Q 1): biquad do cookbook, em 1/16384 */
static const int16_t BQ_MOGO[5] = { 406, 812, 406, -26438, 11679 };
void audio_mogo(int on) { mogo_on = on ? 1 : 0; }
static void mogo_block(uint8_t *p, unsigned n)
{
    for (unsigned i = 0; i < n; i++) {
        int x = (int8_t)p[i];
        mg_hist[mg_w % MG_W] = (int8_t)x;
        mg_ph = (mg_ph + (unsigned)(MG_W * 256) - (unsigned)(MG_PS - 256)) % (MG_W * 256);
        unsigned d1 = mg_ph >> 8, d2 = (d1 + MG_W / 2) % MG_W;
        int a = (int)mg_hist[(mg_w - d1 + MG_W) % MG_W];
        int b = (int)mg_hist[(mg_w - d2 + MG_W) % MG_W];
        int g1 = d1 < MG_W / 2 ? d1 : MG_W - d1;
        x = (a * g1 + b * (MG_W / 2 - g1)) / (MG_W / 2);
        mg_w++;
        p[i] = (uint8_t)(int8_t)satura(bq(BQ_MOGO, mg_bq, x << 6) >> 6);
    }
}

/* Tudo menos a velocidade, que mexe na leitura do anel. */
static void fx_block(uint8_t *p, unsigned n)
{
    int dist = fx_dist, ps = fx_ps, en = fx_eco_n, efb = fx_eco_fb;
    int edry = fx_eco_dry, ewet = fx_eco_wet, hp = fx_hp;
    for (unsigned i = 0; i < n; i++) {
        int x = (int8_t)p[i];
        if (dist) x = satura((x * (256 + dist * 8)) >> 8);
        if (ps != 256) {
            ps_hist[ps_w % PS_W] = (int8_t)x;
            // a leitura escorrega (ps-256)/256 amostra por amostra
            ps_ph = (ps_ph + (unsigned)(PS_W * 256) - (unsigned)(ps - 256)) % (PS_W * 256);
            unsigned d1 = ps_ph >> 8, d2 = (d1 + PS_W / 2) % PS_W;
            int a = (int)ps_hist[(ps_w - d1 + PS_W) % PS_W];
            int b = (int)ps_hist[(ps_w - d2 + PS_W) % PS_W];
            // triangulo: peso 1 no meio da janela, 0 nas pontas (onde salta)
            int g1 = d1 < PS_W / 2 ? d1 : PS_W - d1;
            x = (a * g1 + b * (PS_W / 2 - g1)) / (PS_W / 2);
            ps_w++;
        }
        if (ewet && eco_buf) {
            unsigned em = (unsigned)eco_max;
            unsigned ri = (eco_w + em - (unsigned)en) % em;
            int e = eco_buf[ri];
            if (eco_meia & 1) {
                eco_buf[eco_w] = (int8_t)satura(x + ((e * efb) >> 8));
                eco_w = (eco_w + 1) % em;
            }
            eco_meia++;
            x = satura((x * edry + e * ewet) >> 8);
        }
        if (hp < 256) {
            // y[n] = a (y[n-1] + x[n] - x[n-1])
            int y = (hp * (hp_y + x - hp_x)) >> 8;
            hp_x = x; hp_y = y;
            x = satura(y);
        }
        p[i] = (uint8_t)(int8_t)x;
    }
}

// O My Music do Control Panel: a musica sai por aqui, entao o volume dela e
// uma conta na saida (PCM de 8 bits com sinal).
static volatile int vol_bgm = 100; static volatile int vol_se = 100;   /* os efeitos (sfx) */
static void vol_block(uint8_t *out, mm_word len)
{
    if (vol_bgm >= 100) return;
    int v = vol_bgm * 256 / 100;
    for (mm_word i = 0; i < len; i++)
        out[i] = (uint8_t)(int8_t)(((int)(int8_t)out[i] * v) >> 8);
}

void audio_vol(int bgm, int se)
{
    vol_bgm = bgm;
    vol_se = se;   /* os efeitos tocam pelo libnds: o volume vai em cada um */
}

static mm_word on_stream(mm_word len, mm_addr dest, mm_stream_formats fmt)
{
    (void)fmt;
    uint8_t *out = (uint8_t *)dest;
    unsigned r = ring_r, avail = ring_w - r;
    mm_word done = 0;

    // Velocidade fora de 1x: le o anel na razao pedida. So quando ha folga
    // no anel para a leitura inteira; senao, silencio, como no caso normal.
    if (fx_on && fx_vel != 256) {
        int vel = fx_vel;
        unsigned pos = fx_pos;
        unsigned precisa = (unsigned)((((unsigned)len * (unsigned)vel) + pos) >> 8) + 2;
        if (precisa <= avail) {
            for (mm_word i = 0; i < len; i++) {
                out[i] = ring[(r + (pos >> 8)) % RING_SZ];
                pos += (unsigned)vel;
            }
            ring_r = r + (pos >> 8);
            fx_pos = pos & 255;
        } else {
            memset(out, 0, len);
        }
        fx_block(out, len);
        if (mogo_on) mogo_block(out, len);
        if (bgm_warp) warp_block(out, len);
        if (bgm_band) band_block(out, len);
        vol_block(out, len);
        return len;
    }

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
    if (fx_on) fx_block(out, len);
    if (mogo_on) mogo_block(out, len);
    if (bgm_warp) warp_block(out, len);
    if (bgm_band) band_block(out, len);
    vol_block(out, len);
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
        if (got == 0 && !feof(bgm_fh)) {      // erro do cartao (DS Pico), nao o fim:
            clearerr(bgm_fh); fs_repetidas++;  // tenta no proximo quadro, sem
            return;                            // recomecar a musica do zero
        }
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
/* Cada efeito: onde comeca no sfx.dat (na RAM), quantos bytes e a taxa. Tocam
   pelo som do libnds (soundPlaySample): o maxmod daqui mistura por software e
   nao toca ADPCM - com mmEffectEx os efeitos ficavam mudos. */
static struct { const uint8_t *p; uint32_t n; uint16_t hz; } amostra[SFX_N];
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

    // Os efeitos em ADPCM (tools/mksfx_adpcm.py, 2026-11-08): o soundbank de
    // 8 bits ocupava 1,28 MB dos ~1,53 MB de heap e o japones nao cabia (o
    // remedio sem animacao e o Data abort no DS Lite). O ADPCM e metade disso
    // e o hardware de som toca direto. O maxmod so recebe um banco vazio.
    FILE *f = fopen("sfx.dat", "rb");
    if (!f) return;
    long n = fs_tam(f);
    snd_bytes = n;                 /* para o diagnostico na tela */
    void *buf = n > 8 ? malloc((size_t)n) : NULL;
    if (!buf) { fclose(f); return; }
    // Um soundbank lido pela metade (DS Pico) tem ponteiros de lixo para o
    // maxmod: melhor ficar sem som que cair.
    if (n <= 0 || !fs_le(f, 0, buf, (size_t)n)) { free(buf); fclose(f); return; }
    // O ARM7 toca direto desta RAM: o fim do que foi lido nao pode ficar so
    // no cache do ARM9 (ver tools/patch_dma_cache.py).
    DC_FlushAll();
    fclose(f);

    const uint8_t *d = (const uint8_t *)buf;
    uint32_t cnt = d[4] | (d[5] << 8) | (d[6] << 16) | ((uint32_t)d[7] << 24);
    if (d[0] != 'S' || d[1] != 'F' || d[2] != 'X' || d[3] != 'A' || cnt != SFX_N ||
        8 + 12 * cnt > (uint32_t)n) { free(buf); return; }   /* sfx.dat de outra versao */
    for (uint32_t i = 0; i < cnt; i++) {
        const uint32_t *e = (const uint32_t *)(d + 8 + 12 * i);
        if (e[0] + e[1] * 4 > (uint32_t)n) { free(buf); return; }
        amostra[i].p  = d + e[0];
        amostra[i].n  = e[1] * 4;            /* bytes, com o cabecalho ADPCM */
        amostra[i].hz = (uint16_t)e[2];
    }
    DC_FlushAll();   /* o ARM7 le a tabela e os dados direto da RAM: nada so no cache */
    static const uint32_t banco_vazio[4] = { 0 };   /* 0 amostras, 0 musicas */
    mmInitDefaultMem((mm_addr)banco_vazio);
    // O maxmod mexe nos 16 canais e calava o efeito que o libnds punha num
    // canal "livre" para ele: os canais 8..15 ficam so para os efeitos.
    mmLockChannels(0xFF00);
    soundEnable();
    ok = 1;
}

/* A faixa que esta tocando, para as sondas de teste. Os nomes que chegam aqui
   sao literais, entao guardar o ponteiro basta. */
const char *bgm_atual = 0;

void bgm_start(const char *file)
{
    bgm_atual = file;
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
    // 8192 amostras: ~0,37 s de folga. Com 4096 (0,19 s) um quadro pesado (as
    // 22 janelas do dia 27 redesenhadas a cada fechar) esvaziava o buffer e a
    // musica estalava - os "toc toc" baixinhos.
    s.buffer_length = 8192;
    s.callback      = on_stream;
    s.format        = MM_STREAM_8BIT_MONO;
    s.timer         = MM_TIMER0;
    s.manual        = 1;   // o main loop chama mmStreamUpdate
    mmStreamOpen(&s);
    playing = 1;
}

void bgm_stop(void)
{
    bgm_atual = 0;
    if (playing) { mmStreamClose(); playing = 0; }
    if (bgm_fh) { fclose(bgm_fh); bgm_fh = NULL; }
}

/* Os efeitos tocados no quadro corrente: a janela que abre ou fecha troca o
   clique generico de quem a abriu pelo som do WindowManager. */
static struct { int id; int h; } sfx_log[8];
static volatile unsigned au_vbl = 0;   /* quadros (o main o anda no vblank) */
void audio_vbl(void) { au_vbl++; }
static int sfx_n = 0;
static int sfx_pct = 100;   /* sfx_vol: as teclas tocam mais baixo */
void sfx(int id)
{
    if (!ok) return;
    // A campainha nunca toca por cima de outra campainha: o fim do INTERNET
    // OVERDOSE dispara varias seguidas e elas se empilhavam.
    static unsigned chime_vbl = 0;
    static int chime_ja = 0;
    if (id == SND_CHIME && chime_ja && au_vbl - chime_vbl < 134) return;   /* 2,21 s */
    if (id < 0 || id >= SFX_N) return;
    // O canal: o primeiro dos 8 que ja terminou o que tocava (a duracao e
    // conhecida: 2 amostras por byte); sem nenhum livre, o mais antigo.
    static unsigned fim_vbl[8], ini_vbl[8];
    int c = -1;
    for (int k = 0; k < 8; k++)
        if ((int)(au_vbl - fim_vbl[k]) >= 0) { c = k; break; }
    if (c < 0) {
        c = 0;
        for (int k = 1; k < 8; k++) if ((int)(ini_vbl[k] - ini_vbl[c]) < 0) c = k;
    }
    ini_vbl[c] = au_vbl;
    fim_vbl[c] = au_vbl + 1 + (unsigned)((uint64_t)amostra[id].n * 2 * 60 / amostra[id].hz);
    int h = soundPlaySampleChannel(8 + c, amostra[id].p, SoundFormat_ADPCM, amostra[id].n,
                                   amostra[id].hz, (u8)(127 * vol_se / 100 * sfx_pct / 100), 64, false, 0);
    if (id == SND_CHIME) { chime_vbl = au_vbl; chime_ja = 1; }
    if (sfx_n < 8) { sfx_log[sfx_n].id = id; sfx_log[sfx_n].h = h; sfx_n++; }
}
void sfx_vol(int id, int pct) { sfx_pct = pct; sfx(id); sfx_pct = 100; }
void sfx_quadro(void) { sfx_n = 0; }
void sfx_cala(const int *ids, int n)
{
    for (int i = 0; i < sfx_n; i++)
        for (int k = 0; k < n; k++)
            if (sfx_log[i].id == ids[k]) { soundKill(sfx_log[i].h); sfx_log[i].id = -1; }
}

// O maxmod exige mmStreamUpdate() uma vez por quadro; sem isso o stream
// nao avanca e a ROM trava logo depois do mmStreamOpen.
void audio_frame(void)
{
    fs_diag_amostra();   // a menor memoria livre, para o ngo_diag.txt
    if (!ok || !playing) return;
    bgm_feed();          // le do cartao aqui, fora da interrupcao
    mmStreamUpdate();
}
