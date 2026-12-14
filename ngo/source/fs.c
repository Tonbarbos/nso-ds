// NitroFS montado uma unica vez.
//
// nitroFSInit() so pode ser chamado uma vez: a segunda chamada devolve ENODEV,
// e como bank.c, live.c e o soundbank montavam cada um por conta propria, o
// primeiro a rodar ficava com o sistema de arquivos e os outros falhavam.
#define FS_C
#include <nds.h>
#include <filesystem.h>
#include <fat.h>
#include <nds/arm9/dldi.h>
#include <stdio.h>
#include <errno.h>
#include <string.h>
#include "fs.h"

int fs_ok;

/* Leitura do cartao pelo ARM7 (DS Pico e outros flashcarts "ARM7 capable"):
 * a libnds limpa o cache do ARM9 ANTES de pedir os setores e nao invalida
 * depois. Se o destino divide uma linha de cache (32 bytes) com outra coisa e
 * algo le essa outra coisa durante a espera, a linha volta para o cache com o
 * conteudo velho - e o jogo le dado velho no comeco/fim do que pediu. No DS
 * Lite isso aparecia como quadros estragados na live e na transformacao
 * (2026-11-28); o melonDS nao tem cache e nunca mostra.
 * Aqui o ARM7 so escreve em memoria que e toda do pedido: o primeiro e o
 * ultimo setor passam por uma ponte alinhada, o meio vai direto. */
extern DISC_INTERFACE __io_dldi_arm7_interface;
/* O mesmo vale para o driver que roda no ARM9 mas entrega a leitura a OUTRO
 * processador: o nds-bootstrap (TWiLight Menu++ no 3DS/DSi pelo cartao SD) faz
 * DC_FlushRange antes, o ARM7 dele escreve no destino e ninguem invalida depois
 * (hb/dldi/source/iointerface.c, lido em 2026-12-08). Relato: a webcam "dando
 * zoom" no 3DS desde o dia 1 = quadros com pedacos velhos. Aqui o cache nao pode
 * ser so invalidado (um driver que copia pela CPU deixa o dado no cache, sujo):
 * depois da leitura o ARM9 faz DC_FlushRange, que grava o sujo e descarta o resto. */
static FN_MEDIUM_READSECTORS fs_le_orig, fs_le_orig9;
static uint8_t fs_ponte[512] __attribute__((aligned(32)));
/* 3DS/DSi pelo TWiLight (nds-bootstrap, driver "DSID"): relatos de webcam com
 * defeito e jogo sem som mesmo depois da correcao do cache (2026-12-09). Nao
 * temos o aparelho: aqui cada leitura desse driver e lida de novo e conferida;
 * se as duas diferem, le ate duas seguidas baterem. O cartao SD do 3DS e
 * rapido, o custo e pequeno. Os outros drivers so repetem a leitura que falha. */
static int fs_confere;
unsigned fs_diverge;
static uint8_t fs_ver[4 * 512] __attribute__((aligned(32)));
/* A pilha mora na DTCM (0x02FF4000), que o nds-bootstrap toma por RAM comum:
 * o ARM7 dele gravaria na RAM escondida atras dela. Vai pela ponte. */
extern char __dtcm_start[], __dtcm_top[];
static int fs_na_dtcm(const void *b, sec_t n)
{
    uintptr_t a = (uintptr_t)b, z = a + n * 512;
    return z > (uintptr_t)__dtcm_start && a < (uintptr_t)__dtcm_top;
}

static bool fs_le_bruto(FN_MEDIUM_READSECTORS le, int arm9, sec_t s, sec_t n, uint8_t *d)
{
    for (int t = 0; t < 4; t++) {
        if (le(s, n, d)) {
            if (arm9) DC_FlushRange(d, n * 512);
            else DC_InvalidateRange(d, n * 512);
#ifdef CONFERE_TESTE   /* TESTE: 1 leitura em 5 vem com 64 bytes estragados */
            static unsigned ct;
            if (++ct % 5 == 0) { for (int i = 0; i < 64; i++) d[i] ^= 0x5A; DC_FlushRange(d, 64); }
#endif
            return true;
        }
        fs_repetidas++;
    }
    return false;
}

/* d: memoria so do pedido (alinhada, linhas inteiras) */
static bool fs_le_certo(FN_MEDIUM_READSECTORS le, int arm9, sec_t s, sec_t n, uint8_t *d)
{
    if (!fs_le_bruto(le, arm9, s, n, d)) return false;
    if (!arm9 || !fs_confere) return true;
    for (sec_t i = 0; i < n; i += 4) {
        sec_t k = n - i < 4 ? n - i : 4;
        uint8_t *p = d + i * 512;
        for (int r = 0; r < 4; r++) {
            if (!fs_le_bruto(le, arm9, s + i, k, fs_ver)) return false;
            if (memcmp(p, fs_ver, k * 512) == 0) break;
            fs_diverge++;
            memcpy(p, fs_ver, k * 512);
            DC_FlushRange(p, k * 512);
        }
    }
    return true;
}

static bool fs_le_um(FN_MEDIUM_READSECTORS le, int arm9, sec_t s, uint8_t *d)
{
    if (!fs_le_certo(le, arm9, s, 1, fs_ponte)) return false;
    memcpy(d, fs_ponte, 512);
    return true;
}

static bool fs_le_comum(FN_MEDIUM_READSECTORS le, int arm9, sec_t s, sec_t n, void *buffer)
{
    uint8_t *b = (uint8_t *)buffer;
#ifdef BOOT_TRACE
    {   static int bt_lidas, bt_dentro; void bt(const char *);
        if (!bt_dentro && bt_lidas < 2) {
            static char m[40]; bt_lidas++;
            snprintf(m, sizeof m, "%s leitura %d setor %lu", arm9 ? "arm9" : "arm7", bt_lidas, (unsigned long)s); bt(m);
            bt_dentro = 1; bool r = fs_le_comum(le, arm9, s, n, buffer); bt_dentro = 0;
            bt(r ? "  leu ok" : "  leu FALHOU"); return r;
        }
    }
#endif
    if (n == 0) return true;
    if (arm9 && fs_na_dtcm(b, n)) {
        for (sec_t i = 0; i < n; i++)
            if (!fs_le_um(le, arm9, s + i, b + i * 512)) return false;
        return true;
    }
    if (((uintptr_t)b & 31) == 0)                  /* linhas so dele */
        return fs_le_certo(le, arm9, s, n, b);
    if (n > 2) {
        if (!fs_le_certo(le, arm9, s + 1, n - 2, b + 512)) return false;
        return fs_le_um(le, arm9, s, b) && fs_le_um(le, arm9, s + n - 1, b + (n - 1) * 512);
    }
    for (sec_t i = 0; i < n; i++)
        if (!fs_le_um(le, arm9, s + i, b + i * 512)) return false;
    return true;
}

#if defined(BENCH) && BENCH == 1
unsigned fs_n7, fs_n9;   /* TESTE: leituras de setor pelo DLDI do ARM7 / do ARM9 */
#endif
static bool fs_le_setores(sec_t s, sec_t n, void *buffer)
{
#if defined(BENCH) && BENCH == 1
    fs_n7++;
#endif
    return fs_le_comum(fs_le_orig, 0, s, n, buffer);
}

static bool fs_le_setores9(sec_t s, sec_t n, void *buffer)
{
#if defined(BENCH) && BENCH == 1
    fs_n9++;
#endif
    return fs_le_comum(fs_le_orig9, 1, s, n, buffer);
}

static void fs_protege(void)
{
    if (!fs_le_orig) {
        fs_le_orig = __io_dldi_arm7_interface.readSectors;
        if (fs_le_orig) __io_dldi_arm7_interface.readSectors = fs_le_setores;
    }
    if (!fs_le_orig9 && io_dldi_data) {
        DISC_INTERFACE *io9 = (DISC_INTERFACE *)&io_dldi_data->ioInterface;
        fs_le_orig9 = io9->readSectors;
        if (fs_le_orig9) io9->readSectors = fs_le_setores9;
        fs_confere = io9->ioType == ('D' | 'S' << 8 | 'I' << 16 | 'D' << 24);
#if CONFERE_TESTE == 1
        fs_confere = 1;
#endif
    }
}

static int chip_tem(void);
static void ee_le(u32 a, u8 *d, u32 n);
static void ee_grava(u32 a, const u8 *d, u32 n);
static const char *sav_nome(void);
/* 1 se o cartao e o SD do DSi/3DS pelo nds-bootstrap (DLDI 'DSID'): o aviso
   de dados que nao abrem (main.c) manda abrir em modo DSi. */
int fs_dldi_dsid(void)
{
#if defined(AVISO_TESTE) && AVISO_TESTE == 2
    return 1;
#endif
    return io_dldi_data && io_dldi_data->ioInterface.ioType == ('D' | 'S' << 8 | 'I' << 16 | 'D' << 24);
}

int fs_mount(void)
{
    fs_protege();
#ifdef NITRO_PELO_SD   /* TESTE (make SD=1): le os dados pelo cartao SD, como o DS Pico */
#ifdef DLDI_NO_ARM7   /* TESTE (make SD7=1): o cartao lido pelo ARM7, como o DS Pico faz */
    dldiSetMode(DLDI_MODE_ARM7);
#endif
    if (!fs_ok && fatInitDefault() && nitroFSInit("fat:/ngo.nds")) fs_ok = 1;
    if (!fs_ok) libndsCrash("NITRO PELO SD FALHOU");
#endif
#ifdef FS_DIAG   /* TESTE (make FSD=1): mostra por que o NitroFS nao montou */
    { static char m[64]; snprintf(m, sizeof m, "NITRO %d %s", errno, __NDSHeader->gameCode); consoleDemoInit(); printf("%s\n", m);
        u32 fe = __NDSHeader->filenameOffset; (void)fe;
        u32 mg = __NDSHeader->fatOffset + __NDSHeader->fatSize;
        static u32 bf[128] __attribute__((aligned(32)));
        printf("ROMCTRL %08lx AUX %04x\n", (unsigned long)REG_ROMCTRL, REG_AUXSPICNT);
        { const char *sn = sav_nome(); int ct = chip_tem(); printf("chip %d st %04x sd %s\n", ct, chip_st, sn ? sn : "-");  { static u8 w[4] __attribute__((aligned(4))) = { 0x41, 0x42, 0x43, 0x44 }; static u8 r[8] __attribute__((aligned(4))); { static u8 g[40] __attribute__((aligned(4))); static u8 h[40] __attribute__((aligned(4))); ee_le(0, h, 37); for (int i = 0; i < 37; i++) g[i] = (u8)(0x30 + i); ee_grava(0, g, 37); ee_le(0, h, 37); int bad = 0; for (int i = 0; i < 37; i++) if (h[i] != g[i]) bad++; printf("37b: %d ruins h0=%02x h31=%02x h32=%02x h36=%02x\n", bad, h[0], h[31], h[32], h[36]); } ee_le(8000, r, 4); printf("antes %02x%02x%02x%02x", r[0], r[1], r[2], r[3]); ee_grava(8000, w, 4); ee_le(8000, r, 4); printf(" depois %02x%02x%02x%02x", r[0], r[1], r[2], r[3]); printf(" exm %04x", REG_EXMEMCNT); }}
        u32 fl[6] = { __NDSHeader->cardControl13, 0x20586000, 0x20184000, 0x20000000 | __NDSHeader->cardControlBF, 0x00586000 & ~0x00400000, 0x20406000 };
        printf("ctl %08lx %08lx\nmagic em %08lx exm %04x\n", (unsigned long)fl[0], (unsigned long)__NDSHeader->cardControlBF, (unsigned long)mg, REG_EXMEMCNT);
        sysSetCardOwner(BUS_OWNER_ARM9);
        for (int t = 0; t < 6; t++) {
            memset(bf, 0x55, sizeof bf);
            cardRead(bf, mg & ~0x1FF, 512, fl[t]);
            u8 *q = (u8 *)bf + (mg & 0x1FF);
            printf("%d %06lx: %02x%02x%02x%02x %c%c%c%c id %08lx\n", t, (unsigned long)fl[t], q[0], q[1], q[2], q[3], q[0], q[1], q[2], q[3], (unsigned long)cardReadID(fl[t]));
        }
        for (;;) swiWaitForVBlank(); }
#endif
#ifdef NITRO_SD_DSI   /* TESTE (make SDDSI=1): no modo DSi le a ROM do cartao SD, como o TWiLight (argv) */
    if (!fs_ok && isDSiMode() && nitroFSInit("sd:/ngo.nds")) fs_ok = 1;
#endif
#ifdef BOOT_TRACE
    if (!fs_ok) {
        void bt(const char *); static char m[40];
        if (io_dldi_data) {
            snprintf(m, sizeof m, "dldi %.27s", io_dldi_data->friendlyName); bt(m);
            snprintf(m, sizeof m, "f %lx t %.4s modo %d", (unsigned long)io_dldi_data->ioInterface.features,
                     (const char *)&io_dldi_data->ioInterface.ioType, (int)dldiGetMode()); bt(m);
        } else bt("dldi nenhum");
        bt("fs nitroFSInit...");
    }
    {   int era = fs_ok;
#endif
    if (!fs_ok && nitroFSInit(NULL)) fs_ok = 1;
#ifdef BOOT_TRACE
        if (!era) { void bt(const char *); static char m[40]; snprintf(m, sizeof m, "fs nitro %d errno %d", fs_ok, errno); bt(m); }
    }
#endif
    return fs_ok;
}

unsigned fs_repetidas, fs_falhas;
char fs_arq[FS_NARQ][24];

FILE *fs_abre(const char *nome, const char *modo)
{
    for (int i = FS_NARQ - 1; i > 0; i--)
        for (int k = 0; k < 24; k++) fs_arq[i][k] = fs_arq[i - 1][k];
    int k = 0;
    const char *b = nome;                    /* sem o "fat:/" e as pastas */
    for (const char *q = nome; *q; q++) if (*q == '/') b = q + 1;
    for (; b[k] && k < 22; k++) fs_arq[0][k] = b[k];
    FILE *f = fopen(nome, modo);
    if (!f && k < 21) fs_arq[0][k++] = '!';  /* "\364\377 !" = nao abriu */
    fs_arq[0][k] = 0;
    return f;
}

int fs_le(FILE *f, long off, void *dst, size_t n)
{
    if (!f || !dst) return 0;
    if (n == 0) return 1;
    if (off < 0) off = ftell(f);
    for (int t = 0; t < 3; t++) {
        if (t) { fs_repetidas++; clearerr(f); }
        if (off < 0 || fseek(f, off, SEEK_SET) != 0) continue;
        if (fread(dst, 1, n, f) == n) return 1;
    }
    fs_falhas++;
    return 0;
}

long fs_tam(FILE *f)
{
    if (!f || fseek(f, 0, SEEK_END) != 0) return -1;
    long n = ftell(f);
    if (fseek(f, 0, SEEK_SET) != 0) return -1;
    return n;
}

// O cartao (DLDI no flashcart e no melonDS, o SD no DSi). Tenta uma vez so.
static int fat_ok = -1;
static const char *sav_nome(void)
{
    fs_protege();
    if (fat_ok < 0) fat_ok = fatInitDefault() ? 1 : 0;
    if (!fat_ok) return 0;
    return isDSiMode() ? "sd:/ngo_ds.sav" : "fat:/ngo_ds.sav";
}

/* Registro de diagnostico para o DS Lite real (2026-11-08): uma linha em
   ngo_diag.txt no cartao a cada dia gravado - menor memoria livre vista,
   leituras repetidas/falhas. Depois de um crash, a ultima linha diz ate onde
   foi. TESTE: desligar na entrega (DIAG_TESTE 0). */
#define DIAG_TESTE 0
#include <malloc.h>
unsigned fs_heap_min = ~0u;
extern unsigned ar_falhas;
static unsigned heap_kb(void)
{
    struct mallinfo mi = mallinfo();
    return (unsigned)(((getHeapLimit() - getHeapEnd()) + mi.fordblks) / 1024);
}
unsigned fs_heap_kb(void) { return heap_kb(); }   /* o teste da letra (BENCH 2) */
void fs_diag_amostra(void)
{
#if DIAG_TESTE
    static unsigned q;
    if ((q++ % 30) != 0) return;          /* mallinfo percorre o heap: 2x/s basta */
    unsigned h = heap_kb();
    if (h < fs_heap_min) fs_heap_min = h;
#endif
}
void fs_diag(const char *onde, int data, int dia, int lingua, unsigned vbl)
{
#if DIAG_TESTE
    if (!sav_nome()) return;
    FILE *f = fopen(isDSiMode() ? "sd:/ngo_diag.txt" : "fat:/ngo_diag.txt", "a");
    if (!f) return;
    fprintf(f, "%s data %d dia %d lingua %d %s heap_min %uK agora %uK repet %u falhas %u rara %u seg %u\n",
            onde, data, dia, lingua, isDSiMode() ? "DSi" : "DS", fs_heap_min == ~0u ? 0 : fs_heap_min,
            heap_kb(), fs_repetidas, fs_falhas, ar_falhas, vbl / 60);
    fclose(f);
#else
    (void)onde; (void)data; (void)dia; (void)lingua; (void)vbl;
#endif
}

/* ngo_perf.txt: os segundos pesados (PERF_TXT no main.c), em bloco. */
void fs_perf(const char *txt)
{
    if (!sav_nome()) return;
    FILE *f = fopen(isDSiMode() ? "sd:/ngo_perf.txt" : "fat:/ngo_perf.txt", "a");
    if (!f) return;
    fputs(txt, f);
    fclose(f);
}

/* TESTE: ngo_sonda.txt, o que a sonda da tela de cima viu (SONDA_CIMA no main.c). */
void fs_sonda(const char *txt)
{
    if (!sav_nome()) return;
    FILE *f = fopen(isDSiMode() ? "sd:/ngo_sonda.txt" : "fat:/ngo_sonda.txt", "a");
    if (!f) return;
    fputs(txt, f);
    fclose(f);
}

/* A ROM de benchmark (BENCH no main.c): uma linha por cena em ngo_bench.txt. */
void fs_bench(const char *txt)
{
    if (!sav_nome()) return;
    FILE *f = fopen(isDSiMode() ? "sd:/ngo_bench.txt" : "fat:/ngo_bench.txt", "a");
    if (!f) return;
    fprintf(f, "%s heap_min %uK agora %uK repet %u falhas %u rara %u %s\n", txt,
            fs_heap_min == ~0u ? 0 : fs_heap_min, heap_kb(), fs_repetidas, fs_falhas, ar_falhas,
            isDSiMode() ? "DSi" : "DS");
    fclose(f);
}

#if defined(BENCH) && BENCH == 1
/* TESTE: o teste do aparelho (ap_roda no main.c) - quem le o cartao. */
void fs_bench_info(char *b, int n, int linha)
{
    if (linha == 0) {
        if (!io_dldi_data) { snprintf(b, n, "DLDI nenhum"); return; }
        unsigned long t = io_dldi_data->ioInterface.ioType;
        char ty[5] = { (char)t, (char)(t >> 8), (char)(t >> 16), (char)(t >> 24), 0 };
        for (int i = 0; i < 4; i++) if (ty[i] < 32 || ty[i] > 126) ty[i] = '?';
        char nm[24]; snprintf(nm, sizeof nm, "%.23s", io_dldi_data->friendlyName);
        for (int i = 0; nm[i]; i++) if (nm[i] < 32 || nm[i] > 126) nm[i] = '?';
        snprintf(b, n, "DLDI %s [%s] f%02lx", nm, ty, io_dldi_data->ioInterface.features & 0xFF);
    } else if (linha == 1) {
        const char *sn = sav_nome();
        snprintf(b, n, "confere %d ARM7 %u ARM9 %u save %s", fs_confere, fs_n7, fs_n9, sn ? sn : "nenhum");
    } else {
        const char *a = "-";
        if (__system_argv->argvMagic == 0x5f617267 && __system_argv->argc > 0 && __system_argv->argv[0])
            a = __system_argv->argv[0];
        snprintf(b, n, "argv %.40s", a);
    }
}
#endif

/* --- O chip de save do cartucho (o .sav do emulador) ----------------------
   So na ROM de emulador (ngo_emu.nds, codigo NGOD no cabecalho): o melonDS
   trata a ROM caseira ("####") sem chip nenhum, e a do celular nao tem o
   cartao SD (DLDI). Ali o chip e uma EEPROM de 8 KB (o padrao do melonDS
   para jogo fora da base dele). Sem o cartao, o port grava nela: as
   configuracoes e, comprimidos, os ultimos dias de cada Data.
   A gravacao e feita byte a byte no SPI (GBATEK), com o ultimo byte de cada
   comando soltando o chip: com o cardWriteEeprom da libnds o melonDS nao
   chegava a gravar o arquivo. */
#define CHIP_TAM   8192            /* o chip pequeno (o padrao do melonDS/DeSmuME) */
#define CHIP_TAM_G 16384           /* o que usamos quando o chip e maior: folga para os
                                      3 Datas ate o dia 30 sem apagar nenhum (~7 KB) */
#define CHIP_CFG   0               /* as configuracoes: 64 bytes */
#define CHIP_DADOS 64              /* e os tres Datas, um pedaco cada */
#define CHIP_DTAM  ((CHIP_TAM - CHIP_DADOS) / 3)
#define SPI_HOLD (CARD_ENABLE | CARD_SPI_ENABLE | CARD_SPI_HOLD)
#define SPI_ULT  (CARD_ENABLE | CARD_SPI_ENABLE)
static u16 spi_mem;
static u32 spi_ime;
/* Sem interrupcao no meio: a musica e lida do cartucho por interrupcao, e uma
   leitura de ROM no meio de um comando de save poe o barramento em modo ROM e
   o comando se perde (no DeSmuME o save saia todo 0xFF). */
static void spi_pega(void)
{
    spi_ime = REG_IME; REG_IME = 0;
    spi_mem = REG_EXMEMCNT; REG_EXMEMCNT &= ~ARM7_OWNS_CARD;
}
static void spi_solta(void)  { REG_AUXSPICNT = 0; REG_EXMEMCNT = spi_mem; REG_IME = spi_ime; }
static void spi_espera(void) { while (REG_AUXSPICNT & CARD_SPI_BUSY); }
static u8 spi_byte(u8 v, int ultimo)
{
    REG_AUXSPICNT = ultimo ? SPI_ULT : SPI_HOLD;
    REG_AUXSPIDATA = v;
    spi_espera();
    return (u8)REG_AUXSPIDATA;
}
/* Cada comando inteiro com o barramento seguro (spi_pega/solta), e entre um
   e outro as interrupcoes voltam: a musica nao para durante um save longo. */
static void ee_wip(void)
{
    for (int i = 0; i < 200000; i++) {
        spi_pega();
        spi_byte(0x05, 0);                    /* RDSR */
        int ocupado = spi_byte(0, 1) & 1;
        spi_solta();
        if (!ocupado) break;
    }
}
static void ee_le(u32 a, u8 *d, u32 n)
{
    while (n) {                               /* em pedacos de 256 */
        u32 k = n < 256 ? n : 256;
        spi_pega();
        spi_byte(0x03, 0);
        spi_byte((u8)(a >> 8), 0);
        spi_byte((u8)a, 0);
        for (u32 i = 0; i < k; i++) d[i] = spi_byte(0, i == k - 1);
        spi_solta();
        a += k; d += k; n -= k;
    }
}
/* Cada pagina e conferida e regravada se nao bateu (ate 4 vezes). No DeSmuME
   a primeira gravacao depois de uma leitura grande do cartucho (o bank_open)
   se perdia calada: a config saia 0xFF e o idioma nao ficava salvo. */
static void ee_grava(u32 a, const u8 *d, u32 n)
{
    static u8 conf[32] __attribute__((aligned(4)));
    while (n) {
        u32 pag = 32 - (a & 31), k = n < pag ? n : pag;
        for (int tent = 0; tent < 4; tent++) {
            spi_pega();
            spi_byte(0x06, 1);                /* WREN, sozinho */
            spi_byte(0x02, 0);
            spi_byte((u8)(a >> 8), 0);
            spi_byte((u8)a, 0);
            for (u32 i = 0; i < k; i++) spi_byte(d[i], i == k - 1);
            spi_solta();
            ee_wip();
            ee_le(a, conf, k);
            u32 i = 0;
            while (i < k && conf[i] == d[i]) i++;
            if (i == k) break;
        }
        a += k; d += k; n -= k;
    }
}
/* Tem chip? So na ROM de emulador, e so se ele responde. */
static int chip_ok = -1;
static int chip_tam_g;               /* 1 = chip de 16 KB ou mais (definido abaixo) */
static int chip_tam = CHIP_TAM;      /* 8 KB ou 16 KB (chip_mede) */
static void chip_mede(void);
u16 chip_st = 0xEEEE;   /* SONDA: o que o chip respondeu (WREN, WRDI) */
static int chip_tem(void)
{
    if (chip_ok >= 0) return chip_ok;
    chip_ok = 0;
    if (isDSiMode()) return 0;
    /* ROM unica (2026-11-21): a "####" tambem procura o chip. So chega aqui
       sem cartao SD (dados_no_chip testa o sav_nome antes): o DeSmuME e o
       DraStic dao chip de save ate a ROM caseira; o melonDS nao, e ali o chip
       responde 0xFF e fica sem save, como antes. */
    /* sem chip o barramento le 0xFF. (Exigir o bit WEL depois de um WREN
       falhava no DeSmuME no meio do jogo: o status voltava 00.) */
    spi_pega();
    spi_byte(0x05, 0);                        /* RDSR */
    u8 st = spi_byte(0, 1);
    spi_solta();
    chip_st = st;
    chip_ok = st != 0xFF;
    if (chip_ok) {
        /* O DeSmuME adivinha o chip de um save novo pelo PRIMEIRO comando de
           leitura: conta os bytes depois do 0x03. Tres (endereco de 2 bytes +
           1 lido) = EEPROM de 8 KB, a nossa. Sem isto o primeiro comando era a
           leitura de 37 bytes da config e ele chutava outro chip (save 0xFF). */
        spi_pega();
        spi_byte(0x03, 0);
        spi_byte(0, 0);
        spi_byte(0, 0);
        spi_byte(0, 1);
        /* ele so fecha o palpite no primeiro byte do proximo comando de
           leitura/escrita, e esse comando se perde: uma segunda leitura de 1
           byte, para nao ser a primeira pagina gravada */
        spi_solta();
        spi_pega();
        spi_byte(0x03, 0);
        spi_byte(0, 0);
        spi_byte(0, 0);
        spi_byte(0, 1);
        spi_solta();
    }
    if (chip_ok) chip_mede();
    return chip_ok;
}
#ifdef CHIP_TESTE   /* TESTE (make CHT=n): grava 37 bytes no chip e le de volta, mostra e para */
void fs_chip_teste(const char *onde)
{
    static u8 g[40] __attribute__((aligned(4))), h[40] __attribute__((aligned(4)));
    static const u16 AD[4] = { 0x1000, 0x1100, 0x1200, 0x1300 };
    static const u8 TM[4] = { 5, 16, 31, 32 };
    int ct = chip_tem(); int bad[4];
    for (int t = 0; t < 4; t++) {
        for (int i = 0; i < 40; i++) { g[i] = (u8)(0x30 + i + t); h[i] = 0; }
        if (ct) { ee_grava(AD[t], g, TM[t]); ee_le(AD[t], h, TM[t]); }
        bad[t] = 0; for (int i = 0; i < TM[t]; i++) if (h[i] != g[i]) bad[t]++;
    }
    consoleDemoInit();
    printf("tam %d ", chip_tam); printf("%s: chip %d\n 5b:%d 16b:%d 31b:%d 32b:%d", onde, ct, bad[0], bad[1], bad[2], bad[3]);
    for (;;) swiWaitForVBlank();
}
#endif
/* Os saves vao para o chip: sem cartao e com chip. */
int dados_no_chip(void);

#define SAV_MAGIC 0x5347474E   /* "NGGS" */
#define SAV_TAM   44           /* v5 (a cor da legenda); o chip guarda 64 em CHIP_CFG */
int sav_le(sav_t *s)
{
    const char *n = sav_nome();
    unsigned char b[SAV_TAM] = { 0 };
    int lidos;
    if (!n) {
        if (!chip_tem()) return 0;
        static u8 cb[SAV_TAM + 4] __attribute__((aligned(4)));
        ee_le(CHIP_CFG, cb, SAV_TAM);
        for (int i = 0; i < SAV_TAM; i++) b[i] = cb[i];
        lidos = SAV_TAM;
    } else {
        FILE *f = fopen(n, "rb");
        if (!f) return 0;
        lidos = (int)fread(b, 1, SAV_TAM, f);
        fclose(f);
    }
    if (lidos < 16) return 0;
    unsigned m = b[0] | (b[1] << 8) | (b[2] << 16) | ((unsigned)b[3] << 24);
    if (m != SAV_MAGIC || b[4] < 1 || b[4] > 5) return 0;
    // v5: a cor da legenda; antes dela, o bit 7 zerado manda usar a de sempre
    s->leg_fl = (b[4] >= 5 && lidos >= 41) ? b[41] : 0;
    s->leg_tx = (unsigned short)(b[37] | (b[38] << 8));
    s->leg_ed = (unsigned short)(b[39] | (b[40] << 8));
    s->lingua = (b[4] >= 4 && lidos >= 37) ? b[36] : 0;
    // v2: mais 4 bytes, as pastas zip abertas. O v1 fica com elas zeradas.
    for (int i = 0; i < 16; i++) s->fotos[i] = (b[4] >= 3 && lidos >= 36) ? b[20 + i] : 0;
    s->zips = (b[4] >= 2 && lidos >= 20)
              ? (b[16] | (b[17] << 8) | (b[18] << 16) | ((unsigned)b[19] << 24)) : 0;
    s->endings = b[8] | (b[9] << 8) | (b[10] << 16) | ((unsigned)b[11] << 24);
    s->bgm = b[12]; s->se = b[13]; s->net = b[14]; s->adieu = b[15];
    s->himitu = b[5];
    s->pilulas = b[6];     /* (zero nos arquivos de antes: nenhum visto) */
    return 1;
}

int sav_grava(const sav_t *s)
{
    const char *n = sav_nome();
    if (!n && !chip_tem()) return 0;
    unsigned char b[SAV_TAM] = { 0 };
    unsigned m = SAV_MAGIC;
    for (int i = 0; i < 4; i++) {
        b[i] = (m >> (8 * i)) & 255;
        b[8 + i] = (s->endings >> (8 * i)) & 255;
        b[16 + i] = (s->zips >> (8 * i)) & 255;
    }
    b[4] = 5;
    b[36] = s->lingua;
    b[37] = s->leg_tx & 255; b[38] = s->leg_tx >> 8;
    b[39] = s->leg_ed & 255; b[40] = s->leg_ed >> 8;
    b[41] = s->leg_fl;
    for (int i = 0; i < 16; i++) b[20 + i] = s->fotos[i];
    b[12] = s->bgm; b[13] = s->se; b[14] = s->net; b[15] = s->adieu;
    b[5] = s->himitu;
    b[6] = s->pilulas;
    if (!n) {                                  /* sem cartao: o chip */
        static u8 cb[SAV_TAM + 4] __attribute__((aligned(4)));
        for (int i = 0; i < SAV_TAM; i++) cb[i] = b[i];
        ee_grava(CHIP_CFG, cb, SAV_TAM);
        return 1;
    }
    FILE *f = fopen(n, "wb");
    if (!f) return 0;
    int ok = fwrite(b, 1, SAV_TAM, f) == SAV_TAM;
    fclose(f);
    return ok;
}

/* Os saves da partida (EventManager.Save): um arquivo por Data, com um bloco
   de tamanho fixo por dia - o Data{N}_Day{M}.es3 do jogo vira o bloco M-1 de
   ngo_ds_d{N}.sav. Abre para ler e escrever, criando se nao existir. */
FILE *dados_abre(int n)
{
    const char *base = sav_nome();
    if (!base || n < 0 || n > 3) return 0;
    char nome[32];
    snprintf(nome, sizeof nome, "%s:/ngo_ds_d%d.sav", isDSiMode() ? "sd" : "fat", n);
    FILE *f = fopen(nome, "r+b");
    if (!f) f = fopen(nome, "w+b");
    return f;
}


/* O chip tem mais de 8 KB? Escreve um byte em 0x203F e ve se ele caiu em
   0x003F (o chip de 8 KB "da a volta"). Se deu a volta, devolve o byte que
   estava la. 0x3F e um byte livre da config (ela usa 37 dos 64). */
static void chip_mede(void)
{
    static u8 a[4] __attribute__((aligned(4))), m[4] __attribute__((aligned(4))),
              b[4] __attribute__((aligned(4)));
    ee_le(0x3F, a, 1);
    ee_le(0x203F, b, 1);
    m[0] = (u8)(b[0] ^ 0x5A);
    if (m[0] == a[0]) m[0] ^= 0x81;
    ee_grava(0x203F, m, 1);
    ee_le(0x3F, b, 1);
    if (b[0] == m[0]) {                       /* deu a volta: 8 KB */
        ee_grava(0x3F, a, 1);
        chip_tam_g = 0;
    } else {
        chip_tam_g = 1;
    }
    chip_tam = chip_tam_g ? CHIP_TAM_G : CHIP_TAM;
}

/* --- Os dias de cada Data no chip ------------------------------------------
   Os tres Datas dividem os 8 KB: [0xA7][quantos lo][hi] e os dias, na ordem
   em que foram gravados: [Data][dia][tam lo][tam hi][bytes]. Cada dia e
   guardado como DIFERENCA do dia anterior do mesmo Data (o primeiro, do
   zero): de um dia para o outro muda pouco (medido: ~75 bytes por dia, o
   primeiro ~130), e os 30 dias de um Data ocupam ~2,5 KB.
   Os codigos:   t < 0x80   t+1 bytes novos (seguem)
                 0x80..0xBF  (t & 0x3F) + 4 bytes do dia anterior, de outro
                             lugar (u16 em seguida) - o historico do JINE anda
                 0xC0..0xFF  (t & 0x3F) + 1 bytes iguais ao dia anterior, no
                             mesmo lugar
   Gravar um dia apaga os seguintes do mesmo Data (CleanPassingSaveData). Se
   ainda assim nao couber, sai o dia mais velho do Data que tem mais dias, e
   o seguinte dele vira o primeiro (guardado inteiro). */
int dados_no_chip(void) { return !sav_nome() && chip_tem(); }
/* Ha onde salvar? (cartao SD ou chip). Sem nenhum, a tela de saves avisa. */
int fs_tem_save(void) { return sav_nome() || chip_tem(); }

#define DT_MAX 3200                       /* um dia (o sv_tam e ~3,1 KB, com o tw_seg e o jn_usada) */
/* O tamanho do bloco dos dias depende do chip (chip_mede): 8 KB ou 16 KB. */
#define PL_TAM (chip_tam - CHIP_DADOS)
static u8 pl[CHIP_TAM_G - CHIP_DADOS] __attribute__((aligned(4)));
static u8 dt_ref[DT_MAX], dt_cur[DT_MAX], dt_enc[DT_MAX + DT_MAX / 64 + 8];
static u16 hz_cab[1024], hz_prox[DT_MAX];

static unsigned hz(const u8 *p) { return ((p[0] << 7) ^ (p[1] << 4) ^ (p[2] << 1) ^ p[3]) & 1023; }

/* cur contra ref (n bytes cada); devolve o tamanho, -1 se passar de max */
static int dt_codifica(const u8 *cur, const u8 *ref, int n, u8 *out, int max)
{
    for (int k = 0; k < 1024; k++) hz_cab[k] = 0xFFFF;
    for (int j = 0; j + 4 <= n; j++) { unsigned h = hz(ref + j); hz_prox[j] = hz_cab[h]; hz_cab[h] = (u16)j; }
    int o = 0, lit = -1, nl = 0;          /* lit: onde comeca o literal aberto */
    for (int i = 0; i < n;) {
        int s = 0;
        while (i + s < n && s < 64 && cur[i + s] == ref[i + s]) s++;
        int best = 0, bo = 0;
        if (s < 2 && i + 4 <= n) {
            int vez = 0;
            for (unsigned j = hz_cab[hz(cur + i)]; j != 0xFFFF && vez < 32; j = hz_prox[j], vez++) {
                int L = 0;
                while (i + L < n && (int)j + L < n && L < 67 && cur[i + L] == ref[j + L]) L++;
                if (L > best) { best = L; bo = (int)j; }
            }
        }
        if ((s >= 2 || (s == 1 && nl == 0)) && s >= best) {
            nl = 0;
            if (o + 1 > max) return -1;
            out[o++] = (u8)(0xC0 | (s - 1)); i += s;
        } else if (best >= 4) {
            nl = 0;
            if (o + 3 > max) return -1;
            out[o++] = (u8)(0x80 | (best - 4)); out[o++] = (u8)bo; out[o++] = (u8)(bo >> 8); i += best;
        } else {
            if (nl == 0 || nl == 128) { if (o + 1 > max) return -1; lit = o++; nl = 0; }
            if (o + 1 > max) return -1;
            out[o++] = cur[i++]; nl++; out[lit] = (u8)(nl - 1);
        }
    }
    return o;
}
static int dt_decodifica(const u8 *in, int t, const u8 *ref, u8 *out, int n)
{
    int o = 0;
    for (int i = 0; i < t;) {
        int c = in[i++];
        if (c < 0x80) {
            int k = c + 1;
            if (i + k > t || o + k > n) return -1;
            for (int q = 0; q < k; q++) out[o++] = in[i++];
        } else if (c < 0xC0) {
            int L = (c & 0x3F) + 4;
            if (i + 2 > t) return -1;
            int b = in[i] | (in[i + 1] << 8); i += 2;
            if (o + L > n || b + L > n) return -1;
            for (int q = 0; q < L; q++) out[o++] = ref[b + q];
        } else {
            int L = (c & 0x3F) + 1;
            if (o + L > n) return -1;
            for (int q = 0; q < L; q++, o++) out[o] = ref[o];
        }
    }
    // Um dia gravado por uma versao com o save MENOR (antes do tw_seg e do
    // jn_usada) termina antes: o resto e o que a versao nova acrescentou e vale
    // zero, como num save de cartao antigo. Sem isto o encadeamento quebrava no
    // primeiro dia velho e todos os dias daquele Data sumiam da lista.
    if (o < n) for (; o < n; o++) out[o] = 0;
    return n;
}
static int pl_n(void) { return pl[1] | (pl[2] << 8); }
static int pl_le(void)
{
    ee_le(CHIP_DADOS, pl, PL_TAM);
    if (pl[0] != 0xA7 || pl_n() > 90) { pl[0] = 0xA7; pl[1] = pl[2] = 0; }
    return pl_n();
}
static int pl_t(int p) { return pl[p + 2] | (pl[p + 3] << 8); }
static int pl_fim(void)
{
    int p = 3;
    for (int k = 0; k < pl_n() && p + 4 <= PL_TAM; k++) p += 4 + pl_t(p);
    return p;
}
static void pl_pn(int n) { pl[1] = (u8)n; pl[2] = (u8)(n >> 8); }
/* tira os len bytes em p (o resto anda para tras) */
static void pl_tira(int p, int len)
{
    int f = pl_fim();
    for (int i = p; i + len < f; i++) pl[i] = pl[i + len];
}
/* Decodifica o Data n ate o dia `ate` (inclusive), ou ate o ultimo: dt_ref
   fica com ele. Devolve o dia, 0 se nenhum. */
static int pl_anda(int n, int ate, int len)
{
    int p = 3, ult = 0;
    for (int i = 0; i < len; i++) dt_ref[i] = 0;
    for (int k = 0; k < pl_n() && p + 4 <= PL_TAM; k++) {
        int t = pl_t(p);
        if (p + 4 + t > PL_TAM) break;
        if (pl[p] == n) {
            if (dt_decodifica(pl + p + 4, t, dt_ref, dt_cur, len) != len) return 0;
            for (int i = 0; i < len; i++) dt_ref[i] = dt_cur[i];
            ult = pl[p + 1];
            if (ult == ate) return ult;
        }
        p += 4 + t;
    }
    return ate == 99 ? ult : 0;
}
uint32_t chip_dias(int n)
{
    if (n < 1 || n > 3 || !pl_le()) return 0;
    uint32_t m = 0;
    int p = 3;
    for (int k = 0; k < pl_n() && p + 4 <= PL_TAM; k++) {
        int d = pl[p + 1];
        if (pl[p] == n && d >= 1 && d <= 30) m |= 1u << (d - 1);
        p += 4 + pl_t(p);
    }
    return m;
}
int chip_dia_le(int n, int dia, u8 *buf, int len)
{
    if (n < 1 || n > 3 || len > DT_MAX || !pl_le()) return 0;
    if (pl_anda(n, dia, len) != dia) return 0;
    for (int i = 0; i < len; i++) buf[i] = dt_ref[i];
    return 1;
}
/* O dia mais velho do Data v sai: o segundo dele passa a ser guardado inteiro. */
static int pl_tira_velho(int v, int len)
{
    int p = 3, p1 = -1, p2 = -1;
    for (int k = 0; k < pl_n(); k++) {
        if (pl[p] == v) { if (p1 < 0) p1 = p; else { p2 = p; break; } }
        p += 4 + pl_t(p);
    }
    if (p1 < 0) return 0;
    if (p2 < 0) { pl_tira(p1, 4 + pl_t(p1)); pl_pn(pl_n() - 1); return 1; }
    for (int i = 0; i < len; i++) dt_ref[i] = 0;
    if (dt_decodifica(pl + p1 + 4, pl_t(p1), dt_ref, dt_cur, len) != len) return 0;
    for (int i = 0; i < len; i++) dt_ref[i] = dt_cur[i];
    if (dt_decodifica(pl + p2 + 4, pl_t(p2), dt_ref, dt_cur, len) != len) return 0;
    for (int i = 0; i < len; i++) dt_ref[i] = 0;
    int tn = dt_codifica(dt_cur, dt_ref, len, dt_enc, (int)sizeof dt_enc);
    if (tn < 0) return 0;
    int d2 = pl[p2 + 1], t2 = pl_t(p2);
    // o segundo sai, o primeiro vira ele (inteiro)
    pl_tira(p2, 4 + t2);
    pl_pn(pl_n() - 1);
    int t1 = pl_t(p1), dif = tn - t1, f = pl_fim();
    if (f + dif > PL_TAM) return 0;
    if (dif > 0) for (int i = f - 1; i >= p1 + 4 + t1; i--) pl[i + dif] = pl[i];
    else if (dif < 0) for (int i = p1 + 4 + t1; i < f; i++) pl[i + dif] = pl[i];
    pl[p1 + 1] = (u8)d2; pl[p1 + 2] = (u8)tn; pl[p1 + 3] = (u8)(tn >> 8);
    for (int i = 0; i < tn; i++) pl[p1 + 4 + i] = dt_enc[i];
    return 1;
}
int chip_dia_grava(int n, int dia, const u8 *buf, int len)
{
    if (n < 1 || n > 3 || len > DT_MAX) return 0;
    pl_le();
    // CleanPassingSaveData: os dias deste Data a partir deste saem
    for (int p = 3, k = 0; k < pl_n();) {
        int t = pl_t(p);
        if (pl[p] == n && pl[p + 1] >= dia) { pl_tira(p, 4 + t); pl_pn(pl_n() - 1); continue; }
        p += 4 + t; k++;
    }
    for (int volta = 0; volta < 100; volta++) {
        pl_anda(n, 99, len);                    /* dt_ref = o dia anterior dele */
        int t = dt_codifica(buf, dt_ref, len, dt_enc, (int)sizeof dt_enc);
        int f = pl_fim();
        if (t >= 0 && f + 4 + t <= PL_TAM) {
            pl[f] = (u8)n; pl[f + 1] = (u8)dia; pl[f + 2] = (u8)t; pl[f + 3] = (u8)(t >> 8);
            for (int i = 0; i < t; i++) pl[f + 4 + i] = dt_enc[i];
            pl_pn(pl_n() + 1);
            ee_grava(CHIP_DADOS, pl, (u32)(f + 4 + t));
            return 1;
        }
        // cheio: sai o dia mais velho do Data com mais dias
        int cont[4] = { 0, 0, 0, 0 };
        for (int p = 3, k = 0; k < pl_n(); k++) { if (pl[p] >= 1 && pl[p] <= 3) cont[pl[p]]++; p += 4 + pl_t(p); }
        // Nenhum Data perde o seu dia mais novo: so sai de quem tem 2 ou mais
        // (o dia que esta sendo gravado agora ja conta como o mais novo dele).
        cont[n]++;
        int v = 0;
        for (int q = 1; q <= 3; q++) if (cont[q] >= 2 && (!v || cont[q] > cont[v])) v = q;
        if (!v || (v == n && cont[n] - 1 < 1) || !pl_tira_velho(v, len)) return 0;
    }
    return 0;
}
