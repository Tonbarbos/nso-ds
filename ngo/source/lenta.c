/* TESTE (make LENTA=1): imita o cartao do flashcart. No melonDS a leitura e
 * instantanea; no DS Pico cada leitura demora (microSD). Atrasa toda leitura
 * para expor o que so quebra no console. Sem LENTA, este arquivo fica vazio. */
#ifdef LEITURA_LENTA
#include <stdio.h>
size_t __real_fread(void *p, size_t t, size_t n, FILE *f);
int __real_fseek(FILE *f, long o, int w);
static void espera_us(unsigned us)
{
    /* ARM9 a 67 MHz; o laco gasta ~4 ciclos por volta */
    for (volatile unsigned i = us * 16; i; i--) ;
}
size_t __wrap_fread(void *p, size_t t, size_t n, FILE *f)
{
    espera_us(1500 + (unsigned)(t * n));   /* ~1,5 ms + ~1 MB/s */
    return __real_fread(p, t, n, f);
}
int __wrap_fseek(FILE *f, long o, int w)
{
    espera_us(500);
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
