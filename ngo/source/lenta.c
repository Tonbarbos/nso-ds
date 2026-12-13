/* TESTE (make LENTA=1): imita o cartao do flashcart. No melonDS a leitura e
 * instantanea; no flashcart cada leitura demora (microSD). Atrasa toda leitura
 * para expor o que so quebra no console. Sem LENTA, este arquivo fica vazio.
 * LENTA_LAT = espera fixa por leitura (us); LENTA_KBS = velocidade (KB/s).
 * O padrao (1500 us, ~1 MB/s) e um flashcart mediano; um R4 generico ruim
 * fica perto de LENTA_LAT=4000 LENTA_KBS=500. LENTA_LAT=0 LENTA_KBS=0 so conta. */
#ifdef LEITURA_LENTA
#include <stdio.h>
#include <nds.h>
#ifndef LENTA_LAT
#define LENTA_LAT 1500
#endif
#ifndef LENTA_KBS
#define LENTA_KBS 1000
#endif
size_t __real_fread(void *p, size_t t, size_t n, FILE *f);
int __real_fseek(FILE *f, long o, int w);
/* a sonda (canto da tela de baixo): leituras, bytes e microssegundos de
 * espera; o main.c le e zera uma vez por segundo */
volatile unsigned lenta_n, lenta_b, lenta_us;
volatile unsigned lenta_tot;   /* us de espera desde o boot (nunca zera): a media da transformacao */
static void espera_us(unsigned us)
{
    /* conta linhas de varredura (63,5 us cada): nao depende da velocidade
       do laco nem do cache */
    unsigned linhas = (us * 2 + 63) / 127, v = REG_VCOUNT;
    while (linhas) {
#ifdef BANK_PAR   /* como o DLDI no ARM7: enquanto o cartao responde, o ARM9 faz outra coisa */
        cothread_yield();
#endif
        unsigned a = REG_VCOUNT;
#ifdef BANK_PAR   /* a vez pode voltar muitas linhas depois: conta todas */
        if (a != v) { unsigned d = (a + 263 - v) % 263; v = a; linhas = d >= linhas ? 0 : linhas - d; }
#else
        if (a != v) { v = a; linhas--; }
#endif
    }
}
size_t __wrap_fread(void *p, size_t t, size_t n, FILE *f)
{
    unsigned b = (unsigned)(t * n);
    unsigned us = LENTA_LAT + (LENTA_KBS ? (unsigned)((unsigned long long)b * 1000000u / (LENTA_KBS * 1024u)) : 0);
    lenta_n++; lenta_b += b; lenta_us += us; lenta_tot += us;
    if (us) espera_us(us);
    return __real_fread(p, t, n, f);
}
int __wrap_fseek(FILE *f, long o, int w)
{
    unsigned us = LENTA_LAT / 3;
    lenta_us += us; lenta_tot += us;
    if (us) espera_us(us);
    return __real_fseek(f, o, w);
}
#endif

/* TESTE (make FALHA=1): imita o cartao do DS Pico falhando. Uma em cada ~50
 * leituras volta pela metade (o resto do buffer fica como estava), como um
 * erro de leitura no meio. As primeiras 300 leituras (o boot) passam. */
#ifdef FALHA_LEITURA
#include <stdio.h>
#include <stdint.h>
size_t __real_fread(void *p, size_t t, size_t n, FILE *f);
unsigned falha_injetadas;
size_t __wrap_fread(void *p, size_t t, size_t n, FILE *f)
{
    static uint32_t semente = 0x1234567u, chamadas;
    semente = semente * 1103515245u + 12345u;
    if (++chamadas > 300 && ((semente >> 16) % 50) == 0) {
        falha_injetadas++;
        return __real_fread(p, t, n / 2, f);
    }
    return __real_fread(p, t, n, f);
}
#endif

/* TESTE (make FALHA=1): quem segura a memoria. Todo bloco vivo e todo
 * arquivo aberto ficam na tabela com quem pediu; num travamento, o savestate
 * do melonDS mostra as tabelas (procure "MALLOCTB" na RAM). */
#ifdef FALHA_LEITURA
#include <stdlib.h>
void *__real_malloc(size_t n);
void __real_free(void *p);
FILE *__real_fopen(const char *n, const char *m);
int __real_fclose(FILE *f);
typedef struct { void *p; uint32_t n, quem; } bloco_t;
struct { char mag[8]; bloco_t b[1024]; uint32_t perdidos; bloco_t f[64]; } malloc_tb = { "MALLOCTB" };
static void poe(bloco_t *t, int nt, void *p, uint32_t n, uint32_t q)
{
    for (int i = 0; i < nt; i++)
        if (!t[i].p) { t[i].p = p; t[i].n = n; t[i].quem = q; return; }
    malloc_tb.perdidos++;
}
static void tira(bloco_t *t, int nt, void *p)
{
    for (int i = 0; i < nt; i++)
        if (t[i].p == p) { t[i].p = 0; return; }
}
void *__wrap_malloc(size_t n)
{
    void *p = __real_malloc(n);
    if (p) poe(malloc_tb.b, 1024, p, n, (uint32_t)__builtin_return_address(0));
    return p;
}
void __wrap_free(void *p)
{
    if (p) tira(malloc_tb.b, 1024, p);
    __real_free(p);
}
FILE *__wrap_fopen(const char *n, const char *m)
{
    FILE *f = __real_fopen(n, m);
    if (f) poe(malloc_tb.f, 64, f, 0, (uint32_t)__builtin_return_address(0));
    return f;
}
int __wrap_fclose(FILE *f)
{
    if (f) tira(malloc_tb.f, 64, f);
    return __real_fclose(f);
}
#endif

/* TESTE (make LENTA=1): caixa-preta da webcam - quem trocou paleta/imagem de
 * cima, quadro a quadro. No savestate do melonDS: procure "CAIXAPRT". */
#ifdef LEITURA_LENTA
#include <stdint.h>
struct { char mag[8]; uint32_t n; uint32_t e[1024][4]; } cx_caixa = { "CAIXAPRT" };
void cx(unsigned tag, unsigned vbl, unsigned a, unsigned b)
{
    uint32_t *e = cx_caixa.e[cx_caixa.n & 1023];
    e[0] = tag; e[1] = vbl; e[2] = a; e[3] = b;
    cx_caixa.n++;
}
#endif
