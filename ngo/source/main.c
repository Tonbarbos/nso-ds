// NEEDY STREAMER OVERLOAD - Nintendo DS
//
// Reproduz o fluxo de inicializacao do jogo original (ngov3.Boot.BootOS):
//   BIOS -> splash -> selecao de conta -> selecao de dia -> desktop
//
// Tela de cima  : a Ame no quarto dela. Palco exclusivo.
// Tela de baixo : o computador - apps, Task Manager, mensagens.
//
// Dados extraidos dos assets: CmdMaster (deltas), LineMaster (falas),
// Data{N}_Day{M}.es3 (slots de save).

#include <nds.h>
#include <time.h>
#include "grand.h"

/* DMA seguro no DS de verdade (tools/patch_dma_cache.py): o DMA nao ve o
   cache de dados do ARM9, entao o que for RAM principal - de onde se le OU
   para onde se escreve - e descarregado antes. No emulador nao faz diferenca;
   no aparelho evita cor errada e pedaco de tela atrasado. */
static inline int dma_na_ram(const void *p)
{
    uintptr_t a = (uintptr_t)p;
    return a >= 0x02000000 && a < 0x02400000;
}
static inline void dma_limpa(const void *src, void *dst, uint32_t n)
{
    int s = dma_na_ram(src), d = dma_na_ram(dst);
    if (!s && !d) return;
    if (n > 4096) { DC_FlushAll(); return; }   /* o cache inteiro e 4 KB */
    if (s) DC_FlushRange(src, n);
    if (d) DC_FlushRange(dst, n);
}
static inline void dma_copia(const void *src, void *dst, uint32_t n)
{
    dma_limpa(src, dst, n);
    dmaCopy(src, dst, n);
}
static inline void dma_copia_ch(uint8_t ch, const void *src, void *dst, uint32_t n)
{
    dma_limpa(src, dst, n);
    dmaCopyHalfWords(ch, src, dst, n);
}
#define dmaCopy(s, d, n)             dma_copia((s), (d), (n))
#define dmaCopyHalfWords(c, s, d, n) dma_copia_ch((c), (s), (d), (n))
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include "fs.h"
#include "anim.h"
#include "blobs.h"
#include "agua.h"
#include "letra.h"
#include "kowai.h"
#include "bottom.h"
#include "font.h"
#include "boot.h"
#include "actions.h"
#include "bank.h"
#include "livescript.h"
#include "chip.h"
#include "tips.h"
#include "cat.h"
#include "epi.h"
#include "neta.h"
#include "anon.h"
#include "emoji.h"
#include "roteiro.h"
#include "mail.h"
#include "finais.h"
#include "eventos.h"
#include "eventos2.h"
#include "fotos.h"
#include "bake.h"
#include "needy.h"
#include "clips.h"
#include "login.h"
#include "jine.h"
#include "tweet.h"
#include "trip.h"
#include "mancha.h"
#include "startmenu.h"
static void sm_desenha(void);    /* o menu Start: o bloco sm_ mora depois do draw_tip */
static void sav_salva(void);     /* o cartao: o bloco mora depois do draw_endings */
static void ft_marca(int i);      /* Settings.addImage: a foto de cena foi vista */
static void jn_foto_fala(int r);  /* a fala da linha r tem foto? (JineCell2D) */
#include "adieu.h"
/* Comment te dire adieu: fora da grade, como o NetShut. */
#define FIM_ADIEU 25
#define FIM_MEGATEN 26   /* Ending_Megaten: fora da grade, sem cartela */
#define MG_TESTE 0       /* 1: o Y de debug abre a cena */
static int ad_on, ad_fim, ad_pend;  /* o Save 0 (bloco ad_, depois do ns_) */
static void ad_comeca(void);
static void ad_pos_fim(void);
static int sm_desk(int k);        /* o menu Start (bloco sm_) */
#include "netshut.h"
/* Happy End World: nao conta na grade (EndingManager tira o NetShut), entao
   fica fora do N_FIM, com o nome e o osimai aqui. */
#define FIM_NETSHUT 24
#define FIM_NOME(q)     ((q) == FIM_NETSHUT ? "Happy End World" : fim_nome[q])
#define FIM_RAZAO(q, l) ((q) == FIM_NETSHUT ? ((l) ? "an angel's smile." : \
                         "A powerful illusion, like that of") : fim_razao[q][l])
static int cp_net;                /* Control Panel: 1 conectado (definido no bloco sm_) */
static void ns_comeca(void);
static void sm_botao(void);
#include "ideon.h"
/* Internet Runaway Angel: o bloco id_ mora depois do da_tick. */
static int id_espaco = 0;        /* a live com a arte encolhida e o espaco */
#define ID_NAVY  235              /* o espaco e os raios: indices livres da live */
#define ID_RAIO  236
#define ID_RAIO2 237
#define ID_MOLD  238              /* a moldura da janela da live */
#define ID_MOLD2 239
static void id_encolhe(void);
static const uint16_t *mt_pal = 0;   /* a paleta que vai junto com o mt_buf */
#include "pills.h"
#include "net.h"
#include "aa.h"
#include "audio.h"

// Valores iniciais do ngov3.StatusManager.NewStatus(): a escuridao comeca em
// 15, nao em 0 - e ela que destrava os remedios a partir de 20.
static int followers = 1, stress = 5, affection = 40, darkness = 15;
/* WebCamManager.WatchSp/Gaming/Movie/GoOut: a variante pelo humor dela. */
static int ame_var(int a, int b, int c, int e, int f, int g)
{
    int y = darkness, l = affection;
#define HUMOR_TESTE 0                /* teste: amor 85 (variante f) */
#if HUMOR_TESTE
    l = 85;
#endif
    if (y >= 80 && l >= 80) return g;
    if (l >= y) { if (l >= 80) return f; if (l >= 60) return e; }
    else        { if (y >= 80) return c; if (y >= 60) return b; }
    return a;
}
#define CAM_GAME()  ame_var(CLIP_STREAM_AME_GAME_A, CLIP_STREAM_AME_GAME_B, CLIP_STREAM_AME_GAME_C, \
                            CLIP_STREAM_AME_GAME_E, CLIP_STREAM_AME_GAME_F, CLIP_STREAM_AME_GAME_G)
#define CAM_MOVIE() ame_var(CLIP_STREAM_AME_MOVIE, CLIP_STREAM_AME_MOVIE_B, CLIP_STREAM_AME_MOVIE_C, \
                            CLIP_STREAM_AME_MOVIE_E, CLIP_STREAM_AME_MOVIE_F, CLIP_STREAM_AME_MOVIE_G)
#define CAM_OUT()   ame_var(CLIP_STREAM_AME_OUT_A, CLIP_STREAM_AME_OUT_B, CLIP_STREAM_AME_OUT_C, \
                            CLIP_STREAM_AME_OUT_E, CLIP_STREAM_AME_OUT_F, CLIP_STREAM_AME_OUT_G)
static int time_pend = 0;         /* periodos do dia esperando o pop-up */
static uint16_t pal_dim[256];     /* paleta escurecida, usada em varias telas */
static void trip_sprite(uint8_t *d, int x0, int y0, int sx, int w, int h);
static void jn_recv(void);
static void enter_cuddle(void);
static void enter_love(void);
static void enter_game(void);
static void enter_pill(void);
static void fx_pal(uint16_t *dst, const uint16_t *src, int g);
static void enter_drug(void);
static void enter_sleep(void);
static void enter_net(void);
static void enter_netrun(void);
static void enter_netapp(int modo);
static void enter_pick(void);

// ===========================================================================
// REMONTADO a partir do log da sessao (tools/remonta_all.py).
// O arquivo original se perdeu; o que segue foi recuperado bloco a bloco e
// ainda precisa de conferencia - ordem, duplicatas e trechos faltando.
// ===========================================================================

typedef enum { ST_BIOS, ST_SPLASH, ST_CAUTION, ST_USER, ST_WELCOME,
               ST_TIMELINE,
               ST_DESKTOP, ST_BANK, ST_LIVE, ST_RESULT, ST_JINE, ST_TWEET,
               ST_MAP, ST_TRIP, ST_LOVE, ST_GAME, ST_PILL, ST_DRUG, ST_SLEEP,
               ST_NET, ST_NETAPP, ST_NETRUN, ST_PICK, ST_EPI,
               /* Nerdy Girl Overload, do fim dos anos em diante: a linha
                  do tempo e a motosserra tomam as duas telas. */
               ST_NGFIM,
               /* o videoclipe do INTERNET OVERDOSE, na tela de cima */
               ST_MV,
               /* o final INTERNET OVERDOSE: o surto do dia 27 */
               ST_IO,
               ST_CUDDLE, ST_LOGINWIN, ST_GAMEOVER, ST_FIMJINE,
               ST_FIMBAD, ST_FIMNEEDY,
               /* (Un)Happy End World: a janela Social Media */
               ST_URA,
               /* Do You Love Me?: o cenario em 3D e a timeline */
               ST_GRAND,
               /* o surto: o GoCrazy nas duas telas */
               ST_SURTO,
               /* Internet Runaway Angel, fora da live */
               ST_IDEON,
               /* as janelas do menu Start: Control Panel, Restart, Shut Down */
               ST_SMJAN,
               /* Happy End World */
               ST_NETSHUT,
               /* Comment te dire adieu: os 30 dias e a area de trabalho vazia */
               ST_ADIEU,
               /* Ending_Megaten: o poema, sem a area de trabalho por baixo */
               ST_MEGATEN,
               /* EndingOmake: as pastas zip de fanart, depois do GAME OVER */
               ST_OMAKE,
               /* os diarios da Ame */
               ST_DIARIO } state_t;
/* tempo, seguidores, stress, yami, amor */
typedef struct { int8_t time, fol, stress, yami, love;
                 const char *nome, *desc; } net_t;

/* --- estado global que o extrator nao alcancou -------------------------- */
static uint8_t *sub_gfx, *main_gfx;
static uint8_t *band_gfx = 0;      /* camada da legenda, misturada pelo DS */
static uint8_t *veu_gfx = 0;       /* veu do atalho indisponivel */
static int veu_bg = -1;
static int bg_cima = -1, bg_baixo = -1;  /* para o tranco do Ending_Needy */
static volatile uint32_t vbl_count;
static uint32_t bank_vbl0;
static int bank_armed;
static int dirty = 1, preview = -1, slide = 0;
static int anim_i = 0, anim_f = 0, anim_k = -1, pet = 0;
static int pet_n = 0, pet_flash = 0, pet_swap = 0;
static int res_livre = 0;
static int jn_boot = 1;
static int st_jien_y = 0;
static int na_ant = 0, na_desliza = 0;
static int live_step = 0, live_sel = 1, live_read_i = 0;
static int live_read_fase = 0;   /* 0 = le o comentario, 1 = responde */
static int live_reading = 0, live_redraw = 0, live_next_slot = 0;
/* A live de comemoracao (isOiwai) sem startRead: no jogo ela nao le nada e
   as vagas de leitura ficam escondidas. */
static int live_sem_ler = 0;
/* Onde a faixa da legenda caiu no ultimo desenho, e quanto ela esta subida
   (a rolagem do BG2) - o DARK ANGEL a tira de cima do braco. */
static int band_y0 = 0, band_h = 0, band_desl = 0;
static uint32_t tr_vbl0;
static uint16_t pal_boot[256], pal_bottom[256], pal_tl[256], pal_top[256],
                pal_login[256], pal_fade[256];
static uint16_t pal_jn[256], pal_tw[256], pal_tw_top[256];
static uint16_t pal_gl_a[256], pal_gl_b[256];
static uint8_t dt_buf[256 * 192], mt_buf[256 * 192], mp_buf[256 * 192];
static uint8_t tr_buf[256 * 192], tw_buf[256 * 192], tw_top[256 * 192];
static uint8_t jn_buf[256 * 192];
// A metade de baixo, quando a conversa ocupa as duas telas.
static uint8_t jn_buf2[256 * 192];
static int jn_duplo = 0;         /* Ending_Needy: o JINE toma tudo */
static int jn_pal_pend = 0;      /* a paleta do JINE vai no vblank, com a imagem */

/* --- indices de cor que so existem em tempo de execucao ----------------- */
#define C_SUBW  245
#define C_DIMBG 235
#define C_PRETO 248
// Medido: a arte do JINE para em 234 e 235..254 ja tem dono - inclusive o 247,
// que e o C_VEU. So o 255 sobrou, entao a borda reusa o C_PANELED.
#define C_OPCV  255   /* o verde das falas dele ja enviadas, parado */
#define C_OPCB  235   /* o verde do quadradinho da resposta, que respira */
/* A janela do fim tem quatro cores proprias, fora da faixa que a arte da area
   de trabalho usa (medido: ela usa 219 indices e deixa livre 221..239). Assim
   a janela fica legivel com a tela escurecida sem acender junto o painel, os
   atalhos e a barra de tarefas. */
#define FD_BG   221
#define FD_ED   222
#define FD_SEL  223
#define FD_TX   224
#define NA_DESL 14
#define WEL_Y   96
/* A fila de toques do teclado do JINE006 (tools/patch_kb_fila.py). */
static int kb_on;
static volatile uint8_t kb_qn = 0;
static volatile uint8_t kb_qx[8], kb_qy[8];
static int kb_segura = 0;
/* Do You Love Me?: toques na timeline, contados no vblank. */
static int dy_toque_on = 0;
static volatile uint8_t dy_toques = 0;
static int dy_toque_seg = 0;
static void on_vblank(void)
{
    vbl_count++;
    if (dy_toque_on) {
        if (keysCurrent() & KEY_TOUCH) {
            if (++dy_toque_seg == 2) dy_toques++;
        } else {
            dy_toque_seg = 0;
        }
    }
    if (!kb_on) { kb_segura = 0; return; }
    if (keysCurrent() & KEY_TOUCH) {
        if (++kb_segura == 2 && kb_qn < 8) {
            touchPosition tp;
            touchRead(&tp);
            kb_qx[kb_qn] = (uint8_t)tp.px;
            kb_qy[kb_qn] = (uint8_t)tp.py;
            kb_qn++;
        }
    } else {
        kb_segura = 0;
    }
}
static int live_ry[12], live_rh[12];   /* onde cada linha do chat caiu */

/* Hang Out: stress, yami, amor, tempo (CmdMaster) */
static const int8_t HG_EF[3][4] = { { -4, 0, 2, 1 },
                                    { -3, 0, 2, 1 },
                                    { -12, -6, 15, 2 } };
/* PlayKimeLove (CmdMaster): o *** no dia em que ela se chapou. */
static const int8_t HG_KIME[4] = { -25, 6, 20, 3 };
static int chapada = 0;          /* isTodayGangimari: some na manha seguinte */
static const int8_t *hg_ef(int i) { return (i == 2 && chapada) ? HG_KIME : HG_EF[i]; }
/* Dormir: [destino][periodo de agora] -> tempo, stress, yami; 0 = nao existe */
static const int8_t SL_EF[3][3][3] = {
    { {  1, -3, -1 }, { 0, 0, 0 },    { 0, 0, 0 }    },
    { {  2, -9, -2 }, { 1, -3, -1 },  { 0, 0, 0 }    },
    { {  3,-18, -4 }, { 2, -9, -2 },  { 1, -6, -2 }  },
};
/* Que acao de cada atalho pode render ficha (Shortcut.AddHint) */
static const uint8_t APP_JK[N_APPS][5] = {
    { 0, 0, 0, 0, 0 },
    { JK_GAME, JK_ICHATUKU, JK_MAKELOVE, 0, 0 },
    { JK_SLEEP_DAY, JK_SLEEP_TOM, 0, 0, 0 },
    { JK_OD_PILL, JK_OD_HIPU, JK_HAPPA, JK_PSYCHE, 0 },
    { JK_YOUTUBE, JK_POKETTER, JK_EGOSA, JK_2CH, JK_DEAI },
    { JK_ODEKAKE, 0, 0, 0, 0 },
};
/* Auge do shader de cada remedio, por faixa de escuridao (Action_Okusuri*Y1..5) */
static const uint8_t DR_PICO[PILL_N][5] = {
    { 255, 204, 153, 102,  51 },
    { 255, 255, 153, 102,  51 },
    { 255, 255, 255, 153,  51 },
    { 255, 255, 255, 255, 204 },
    { 255, 255, 255, 255, 255 },
};


#define BIOS_DELAY  84
#define TL_ANCHOR  128   // x fixo do dia atual
#define TL_SPACING  38   // distancia entre dias
#define TL_TITLE_Y  46
#define TL_NUM_Y   116
#define TL_TICK_Y  140
#define TL_MARK_Y  154
#define TL_SLIDE    40   // frames de rolagem
#define TL_HOLD    110   // frames parados depois da rolagem
#define LIVE_ROWS   12   /* = live_ry; as travadas cabem ~10 */
#define LIVE_SLOTS  2
#define BAR_Y     178          /* barra de blocos, na barra de baixo */
#define BAR_BLK     9
#define BAR_N      24          /* EndingType menos None, Completed e NetShut */
#define SLOT_Y     18
#define DAYBOX_Y   88
#define LOAD_Y    116
#define OVER_Y    140
#define DROP_ROWS   8
#define JN_GRID_Y 118
#define JN_CW      42
#define JN_CH      33
#define PET_GOAL 5
#define HEAD_X0  86
#define HEAD_X1 172
#define HEAD_Y0  14
#define HEAD_Y1  86
#define BGM_RATE 22050
#define JN_ROWS    24           /* mensagens guardadas no historico */
#define JN_TOP     JN_BAR_H     /* primeira linha da area de conversa */
// Pixels que as opcoes do quiz tomam no pe da conversa. As mensagens param
// acima deles - sem isto as opcoes cobriam justamente a pergunta.
static int jn_resv = 0;
// Primeira linha em que uma fala pode aparecer. Fora do Ending_Needy e o
// topo da area de conversa; nele, o topo da janela - acima disso e papel
// de parede, e uma fala escapando para la ficaria boiando no vermelho.
static int jn_clip = JN_TOP;
#define JN_VIEW    (jn_fundo() - jn_resv - jn_clip)
#define JN_BG_CONV 65           /* a cor chapada do fundo da conversa */
/* No Ending_Needy a conversa anda para a direita: a banda preta da esquerda
   chega a 33 px e comia a foto dela. O balao encolhe junto, de 34 para 31
   colunas, para o lado direito continuar terminando em 250.

   Depende do `ky_on`, nao do modo duplo: o Labor is Evil tambem ocupa as duas
   telas e nao tem banda nenhuma, entao ali a conversa fica centrada como
   sempre. */
#define JN_COLS    (KY_SURTO ? 28 : 34)
#define JN_LINE    9
#define JN_GAP     4
#define JN_AVA_X   (KY_SURTO ? 24 : 4)    /* a foto dela */
#define JN_BUB_X   (KY_SURTO ? 50 : 30)   /* onde comeca o balao da Ame */
/* Onde termina o balao do JOGADOR. No surto ele tambem tem de parar antes
   da banda da direita. */
#define JN_BUB_R   (KY_SURTO ? 232 : 250)
#define JN_BUB_W   (250 - JN_BUB_X)
#define JN_CELL_W  60
#define JN_CELL_H  38
#define JK_EMPTY   0
#define JK_TEXT    1            /* jn_txt: >=0 e jine_msg, <0 e reacao */
#define JK_STAMP   2            /* jn_sp: indice na tira de sprites */
#define JK_RENDA   3            /* jn_txt: 0..2 em jine_renda */
#define TW_LIST_Y  (TW_BAR_H + TW_HEAD)
#define TW_LIST_H  (192 - TW_LIST_Y)
#define TW_GAP     7
#define TW_NAMEH   11                    /* linha do nome + arroba */
#define TW_BAR_H   12                    /* barra de titulo da janela */
#define TW_TOP     (TW_BAR_H + TW_HEAD)
#define TW_BOT     176
#define TW_LOADT   90                    /* 1,5 s de carregamento */
#define TW_FOOT    180
#define TW_IMG_BOT 177                   /* ultima linha livre para a foto */
#define MP_SEL_W   9              /* moldura do alfinete escolhido */
#define TR_SAIDA   120            /* 2 s da Ame saindo */
#define TR_VIAGEM  780            /* 13 s de trem, como no jogo */
#define SUB_Y   140                 /* faixa da legenda, suspensa na arte */
#define SUB_H    22
#define TR_CHAO    158            /* faixa de chao logo abaixo das rodas */
#define TR_TRILHO  124            /* topo do trem */
#define TR_HORIZ   118            /* a linha do horizonte, atras de tudo */
/* Os tempos medidos no video, em quadros a 60 Hz. */
#define TR_ENTRA    90            /* comeca a entrar pela direita */
#define TR_PARADO  210            /* chegou no lugar e para de vez */
#define TR_ACEL    600            /* arranca para sair */
#define TR_FORA    720            /* ja saiu inteiro da tela */
#define TR_PARAX    52            /* onde ele fica parado */
#define TR_POSTE   185            /* distancia de um poste ao seguinte */
#define MT_Y 122
#define TR_FIO     118            /* fio da catenaria */
#define TR_CERCA   166            /* cerca do primeiro plano */
#define TR_TREM_X  ((256 - SP_TRAIN0_W) / 2)
#define GO_Y  96
#define TW_TITLE    9                    /* barra com o nome da janela */
#define TW_HEAD    12                    /* faixa com avatar, nome e arroba */
#define TW_COLS    39
#define TW_LINE    9
#define TW_X       8
#define TW_SWIPE   24                    /* arraste que vira troca de pagina */
#define TW_BODY    (17 + TW_TITLE)       /* primeira linha do texto */
#define TW_MAXL    4                     /* linhas de texto quando ha foto */
#define TW_MAXLF   8                     /* ...e o maximo, empurrando a foto */
#define TW_MAXL2   13                    /* quando o post e so texto */
#define TW_IMG_Y   64
#define TW_IMG_X   ((256 - TW_IMG_W) / 2)
#define TW_COM_Y   167                   /* faixa do comentario */
#define TW_T_AME   90                    /* 1,5 s de rodinha ate o post da Ame */
#define TW_T_KAN   180                   /* mais 1,5 s ate o post da KAngel */
#define TW_D_CNT   24                    /* 0,4 s ate os numeros comecarem */
#define TW_D_COM   60                    /* 1 s ate o comentario */
#define TW_CNT_L   30                    /* quadros da subida dos numeros */
#define PV_X   66
#define PV_W  (256 - PV_X - 2)
#define PV_Y    2
#define PV_H  (TASKBAR_Y - 6)
#define PV_SLIDE 8            /* quadros da entrada deslizando */
#define HG_X   10
#define HG_Y   44
#define HG_W   236
#define HG_H   104
#define RES_X   ((256 - TM_PW) / 2)   /* o painel fica no meio da tela */
#define RES_W   224
#define RES_H   120
#define GO_X  118
#define GO_W  134
#define GO_H  20
#define TM_PW 187
#define TM_PH 117
#define RES_Y   34
#define TM_Y     2             /* onde o painel mora na area de trabalho */
#define PG_SOM   150             /* o gamePlay tem 2,5 s: recomeca no meio */
#define SC_TALK    0   /* fala da KAngel */
#define SC_COMMENT 1   /* comentario do chat */
#define SC_READ    2   /* comeca a ler os escolhidos */
#define SC_RAINBOW 3   /* barra de superchat vazia; a cor em bad */
#define CLIP_NONE  0xFFFF   /* tambem no livescript.h: o live.dat passou de 255 clipes */
#define LIVE_TITLE "Here Comes KAngel!"
#define PL_SPR_X   5
#define PL_SPR_Y  38
#define PL_TXT_X  96
#define PL_BAR_Y 178
#define PILL_TODOS 1
/* DEMONSTRACAO dos cinco clipes do Magic Paper: percorre os clipes em ordem e
   nao cobra tempo, para os cinco caberem numa sessao. Fora da gravacao fica
   ZERO - ver spec/magic_paper.md. */
#define PSY_DEMO 0
static const int8_t SIN8[64];   /* a tabela mora la embaixo; o kk() a usa
                                   antes, para a lavagem do Rainbow Girl */
#define SN(i) SIN8[(i) & 63]
#define SL_SAIDA 132             /* Constants.MIDDLE dela saindo */
#define SL_CORT   48             /* 0,8 s da cortina fechando */
#define SL_FUNDO 132             /* Constants.MIDDLE de tela apagada */
#define NR_DIM   45              /* 0,75 s apagando a tela de baixo */
#define NR_CORT  48              /* a cortina do Dinder */
#define NA_ST   0
#define NA_EGO  1
#define NA_DIN  2
#define NA_PASSO 40              /* entre um resultado e o seguinte */
#define NA_LUPA  96              /* 1,6 s de lupa antes do primeiro */
#define EGO_MOSTRA 4             /* quantos resultados a busca traz */
#define ST_TOPO  28              /* janela de leitura do /st/ */
#define ST_FIM  170
/* A janela de leitura e VARIAVEL: no Painful Future o forum e a janela
   maximizada do original e toma as duas telas, entao o mesmo desenho roda duas
   vezes com recortes diferentes. Fora dali estes sao o 28 e o 170 de sempre. */
static int st_dy = 0, st_y0 = ST_TOPO, st_y1 = ST_FIM, st_duplo = 0;
/* E uma thread de fora, quando houver: o Painful Future tem a dele, o grupo
   Charisma - "Anyone here remember KAngel?", 21 posts, anos depois. Com
   st_tab em zero vale a tabela por faixa de seguidor, como sempre. */
static const st_post_t *st_tab = 0;
static int st_ntab = ST_POSTS;
static const char *st_titulo = "Let's talk about KAngel";

/* Quanto da thread cabe na tela - as duas, no modo duplo. */
static int st_vis(void)
{
    return st_duplo ? (192 - ST_TOPO) + ST_FIM : ST_FIM - ST_TOPO;
}
#define DR_ANIM  264             /* Constants.SLOW: 4,4 s dela tomando */
#define DR_RAMP   72             /* 1,2 s do shader subindo (DOTween) */
#define DR_HOLD  300             /* 5 s no auge, antes do post */
#define DR_MOD   150             /* dose recomendada: sem shader nenhum */
#define FX_OD    0
#define FX_OD2   1
#define FX_OD3   2
#define FX_WEED  3
#define FX_PSY   4
/* A filmagem real do Magic Paper: qual clipe esta no ar e onde ele esta. As
   32 cores dele moram nos indices BAIXOS, que durante a alucinacao nao tem mais
   arte nenhuma para mostrar - o fx_pal escurece tudo para um quarto. */
/* O videoclipe. `mv_q` e o quadro do filme; `mv_vbl` o vblank em que ele
   comecou. A 12 fps sao 5 vblanks por quadro, exatos. */
#define MV_SOM      120          /* DelaySkippable(2000): a musica entra aqui */
/* Vblanks por quadro. Sai da taxa gravada no cabecalho do mv.dat, para trocar
   a taxa do clipe nao exigir recompilar. Toda taxa que divide 60 cai exata. */
static int mv_vbl_q = 5;
static int mv_on = 0, mv_q = 0, mv_som = 0;
/* Depois do clipe a 8-bit fica no lugar da faixa da area de trabalho. */
static int mv_8bit = 0;
/* A tarja da legenda. O roxo e o mesmo do Rainbow Girl; os dois indices moram
   na faixa que a arte da area de trabalho deixa livre (221..239). */
/* No MEIO da tela, nao no rodape: a tela de baixo esta preta durante o clipe,
   entao a tarja e a unica coisa nela - encostada embaixo ficava desequilibrada. */
#define MV_LEG_H    38
#define MV_LEG_Y   ((192 - MV_LEG_H) / 2)
#define MV_C_TARJA 225
#define MV_C_TXT   226
static int mv_leg = -2;          /* qual legenda esta desenhada */
/* 1 depois que o dedo saiu da tela pela primeira vez. Sem isto o toque que
   comeca o clipe, na miniatura do post, continua valendo como "pular" no
   primeiro quadro dele - e o clipe morria no mesmo gesto que o abriu. */
static int mv_solto = 0;
static unsigned mv_vbl = 0;
static const uint8_t *mv_pix = 0;
static uint16_t pal_mv[256];
static int pv_on = 0, pv_q = 0;
static unsigned pv_vbl = 0;
static const uint8_t *pv_pix = 0;
static uint16_t pv_pal[256];
#define PSY_VID_NCOR 32
#define PSY0 240                 /* onde mora a rampa de cor dos aneis */
#define PSY_N 15
#define TM_WAIT0   75            /* 1,25 s antes do primeiro status */
#define TM_STEP    48            /* 0,8 s de um status para o outro */
#define TM_BADGE   12            /* 0,2 s do balao entrando */
#define TM_COUNT   36            /* 0,6 s subindo o numero */
#define TM_TAIL    90            /* quanto o balao fica depois do ultimo */
#define HG_COL (PV_W / N_HG)
#define N_HG   3
#define HG_IY  (PV_Y + 21)             /* linha dos tres icones */
#define N_SL 3
#define TM_FALA    240           /* 4 s de balao com a fala, como no jogo */
#define PK_H   13
#define PG_DUR   264             /* 4,4 s a 60 Hz */
#define PG_FADE   45             /* 0,75 s de escurecimento */
#define N_NET 5
#define NT_ICO_Y 18
#define GL_FADE  960             /* 16 s do ResetShaderCalmly */
#define DR_PSY  1200             /* Magic Paper: 20 s de alucinacao */
#define T_ANGEL 11
#define T_IMBOURON 3             /* AlphaType.Imbouron: o assunto da conspiracao */

/* EventManager.isGedatsu: ligado pelo ChipGet_Imbouron_6. Dali em diante a
   proxima transmissao e o Welcome To My Religion, os eventos do dia param e a
   tela inteira fica lavada - o PostEffect Kakusei, que o jogo poe com peso 1 e
   nunca mais tira. */
static int gedatsu = 0;
/* ResetShaderCalmly(Psyche): os 16 s em que o shader do Magic Paper desce ate
   zero. O port nao desenha os aneis nesse rastro - a paleta deles deixa o
   Poketter ilegivel -, so tinge. Sem ele o som mudava na hora e a tela ficava
   igual, que foi o que se notou jogando. */
#define PSY_GLOW 960
static int psy_glow = 0;
/* EffectType.Bleeding, do Nerdy Girl Overload: a tela sangra. O original o poe
   em 0.02 e depois em 0.3; aqui o peso e 0..256 e vale a mesma proporcao. */
static int bleed = 0;
/* Quantas vezes o Magic Paper ja foi tomado nesta partida. */
static int n_psy = 0;
/* EffectType.Psyche do Rainbow Girl, como POS-efeito: a mesa continua visivel,
   so lavada de arco-iris. `arco` gira a cor e `arco_w` e o peso - que o
   `Update()` do original sorteia entre 0,20 e 0,25 A CADA QUADRO. */
static int arco = 0, arco_w = 0;
/* O shader e um estado a PARTE do isGedatsu: o EndScenario da live tira o
   Kakusei - e com ele a lavagem - enquanto o final segue rodando. */
static int kakusei = 0;
static uint16_t kk_buf[256];
/* A cena do INTERNET OVERDOSE, declarada aqui em cima porque o cena_opc - o
   gancho por onde ela oferece resposta - vem antes dela no arquivo. */
#define IO_CURTO 0       /* 1 encurta as conversas, so para teste rapido */
#define CENA_TESTE 1       /* 1 confere os grupos de imagens na tela de saves */
#define IO_SOM_SONDA 0   /* 1 escreve a faixa no ar e o filtro na tela de baixo */
#define IO_SONDA 0       /* 1 escreve os contadores da webcam na tela.
                            Com a inversao do dia 27 ligada os indices 1 e 2
                            saem quase iguais: para ler depois do dia 28,
                            trocar por cores que sobrevivam ao kk(). */
/* A virada de tela do dia 29 (`panel.localScale.y = -1` no original).
 *
 * Ficou desligada por um tempo porque a cena parecia morrer no fim - e nao
 * morria: o que a matava era o roteiro de TESTE, que batia na tela a cada
 * cinco segundos e acabava dispensando o cartao de GAME OVER, devolvendo o
 * jogo ao titulo. Tres rodadas de caca a um bug que era do instrumento. */
#define IO_FLIP_OK 1
static int io_on = 0;           /* a cena do final esta no ar */
static int io_fase = 0;
static int io_opc = -1;          /* que resposta esta sendo oferecida */
static int io_fala = 0;          /* qual fala ja saiu */
static unsigned io_jvbl = 0;     /* quando a ultima fala entrou */
/* A coluna do surto. O `io_giro` vai de 0 a 100 e NAO volta: a mesa fica
   torta ate o fim, como no original. */
static int io_hakkyo = 0;        /* a coluna trocada esta na tela */
static int io_preto;             /* a mesa preta; definido mais abaixo */
static int io_hakdlg = 0;        /* a caixa do AppType.Hakkyo esta aberta */
static int io_hakfeito = 0;      /* o jogador ja clicou; a conversa segue */
static int io_giro = 0;
/* fases */
#define IOF_ABRE    0
#define IOF_OLHOS   1
#define IOF_DIALOGO 2
#define IOF_FRASCOS 3
#define IOF_PULSO   4
#define IOF_INVERTE 5
#define IOF_D28     6            /* a mesa preta, a campainha */
#define IOF_D28J    7            /* a conversa do dia 28 */
#define IOF_POEMA   8
#define IOF_D29J    9            /* a conversa do dia 29, com a tela virando */
#define IOF_D29    10
#define IOF_YUGAMI 11
#define IOF_D28H   13            /* parado, esperando o clique do jogador */
#define IOF_D28G   14            /* a mesa entortando */
#define IOF_TW28   15            /* os cinco posts do fim do dia 28 */
#define IOF_DARK   16            /* Action_HaishinDark: a transmissao do fim */
#define IOF_H25    17            /* a transmissao do dia 25 */
#define IOF_H26    18            /* a transmissao do dia 26 */
#define IOF_H27    19            /* a transmissao do dia 27 */
#define IOF_H28    26            /* a transmissao do dia 28 */
#define IOF_TW25   27            /* os posts do dia 25 */
#define IOF_TW26   28            /* os posts do dia 26 */
static int io_d25_parte = 0;     /* 0 = as tres falas antes da busca */
static int io_toque = 0;         /* o jogador tocou: pula a espera (DelaySkippable) */
/* A resposta que esta chegando: so as `tl_rep_vis` ultimas deste post estao na
   tela. -1 = todas as de todos os posts. */
static int tl_rep_post = -1, tl_rep_vis = 0;
static void som_reset(void);
/* O forum do dia 26 anda em dois tempos, com a transmissao no meio: quando
   subiu o ultimo post, e se ela ja foi ao ar. */
static int io_d26_ult = 0;
static int io_h26_feito = 0;
static int io_remedio = 0;       /* quantos remedios do dia 25 ja tocaram */

/* O retrato funerario tem paleta propria: ele nao e arte da webcam, e uma
   imagem inteira lida do cartao. */
static uint16_t pal_iei[256];
static int io_chou_i = -1;       /* que legenda da transmissao esta no ar */
#define IOF_FIM    12
/* Os dias 25 e 26 vem ANTES do 27, mas ganharam numeros altos: assim
   `io_fase >= IOF_D25J` distingue as telas novas das antigas de uma vez. */
#define IOF_D25J   20            /* a conversa do dia 25 */
#define IOF_D25E   21            /* ela busca o proprio nome */
#define IOF_D26E   22            /* de novo, e pior */
#define IOF_D26F   23            /* e o forum anonimo */
#define IOF_D27F   24            /* os tres fios que abrem o dia 27 */

/* O Kakusei: tudo desbota para o branco guardando o rosa.

   As proporcoes vem de MEDIR a coluna de atalhos do video, que aparece igual
   antes e depois: (199,198,227) vira (238,228,249) - 69% do caminho ate o branco
   no vermelho, 52% no verde e 79% no azul. Com a mesma fracao nos tres a tela
   ficaria cinza; e o verde ficar para tras que deixa o rosa.

   A INTENSIDADE, porem, esta em dois tercos disso. O do jogo e um bloom, nao uma
   lavagem: ele estoura o papel de parede e os icones, que sao claros, e quase
   nao mexe no rosa saturado das janelas. Uma lavagem de paleta nao distingue os
   dois - com os 69% medidos, a janela do JINE sumia junto com o fundo. */
static int io_tinta = 0;         /* o horror da live DIE: ver abaixo */
static const uint16_t *kk(const uint16_t *p)
{
    if ((!kakusei && !psy_glow && !bleed && !arco && !io_tinta) || !p)
        return p;
    // A cor da lavagem e a mesma roda do fx_psyche, mas UNIFORME: o que gira e
    // o tempo, nao o indice - uma lavagem tinge, nao embaralha.
    int ar = 0, ag = 0, ab = 0;
    if (arco) {
        ar = 16 + (SN(arco) * 15 >> 7);
        ag = 16 + (SN(arco + 21) * 15 >> 7);
        ab = 16 + (SN(arco + 42) * 15 >> 7);
    }
    // O rastro do Magic Paper: puxa para o magenta - o verde cai, o vermelho e
    // o azul sobem - com o peso descendo ao longo dos 16 s.
    int w = psy_glow * 256 / PSY_GLOW;
    for (int i = 0; i < 256; i++) {
        uint16_t c = p[i];
        int r = c & 31, g = (c >> 5) & 31, b = (c >> 10) & 31;
        if (w) {
            r += (31 - r) * w / 1024;
            g -= g * w / 768;
            b += (31 - b) * w / 1024;
        }
        if (io_tinta) {
            // haishin_horror_day3.StartScenario liga o efeito horror a 0,13.
            // Ele NAO e um filtro por canal: tinge os claros de magenta (o verde
            // cai ~12%) e gira as cores saturadas para o magenta - o roxo ganha
            // vermelho, o menta perde. MEDIDO no video, 47 cores de areas
            // grandes que sao o MESMO elemento na live normal (Painful Future) e
            // na DIE; ajuste por minimos quadrados, sem termo constante para o
            // preto seguir preto (ver spec/fidelidade_internet_overdose.md, 9).
            // Erro medio contra o original: 0,7 passo de cor do DS (a versao
            // por canal errava 1,3). (A live do dia 28 nao tem: o clique do
            // hakkyo ja desligou o horror com o ResetShader.)
            int r0 = r, g0 = g, b0 = b;
            r = ( 319 * r0 - 100 * g0 +  31 * b0) >> 8;
            g = ( -61 * r0 + 293 * g0 -   6 * b0) >> 8;
            b = ( -66 * r0 +  37 * g0 + 271 * b0) >> 8;
        }
        if (kakusei) {
            r += (31 - r) * 1 / 2;
            g += (31 - g) * 3 / 8;
            b += (31 - b) * 5 / 8;
        }
        if (bleed) {
            // O vermelho sobe e os outros dois descem: a tela vai para o
            // por-do-sol, que e o que se ve no video quando o peso vai a 0,3.
            r += (31 - r) * bleed / 320;
            g -= g * bleed / 400;
            b -= b * bleed / 300;
        }
        if (arco) {
            // O Psyche NAO e uma lavagem de arco-iris. Medido no video do
            // original, o fundo deste final fica em luminancia ~130/255 e
            // saturacao 0,12..0,21 - ou seja quase cinza. O que o shader faz e
            // DESSATURAR e ondular, com uma franja de cor (aberracao cromatica)
            // que uma paleta indexada nao tem como reproduzir. Aqui ele e
            // dessaturacao, com um tint fraco por cima so para nao ficar morto.
            int cinza = (r * 77 + g * 151 + b * 28) >> 8;
            r += ((cinza - r) * arco_w) >> 8;
            g += ((cinza - g) * arco_w) >> 8;
            b += ((cinza - b) * arco_w) >> 8;
            r += ((ar - r) * arco_w) >> 10;
            g += ((ag - g) * arco_w) >> 10;
            b += ((ab - b) * arco_w) >> 10;
        }
        if (r > 31) r = 31; if (g > 31) g = 31; if (b > 31) b = 31;
        if (r < 0) r = 0; if (g < 0) g = 0; if (b < 0) b = 0;
        kk_buf[i] = (uint16_t)(0x8000 | (b << 10) | (g << 5) | r);
    }
    return kk_buf;
}
#define DR_PSY_HOLD 180          /* dela so 3 s ficam no auge */
#define N_SCRIPT (live_len[scr_live])
#define PK_Y0   16
#define PK_X0    1
#define PK_DX  128
#define PK_DY   29
#define PK_ROWS  6
#define C_CHIP_TXT  239          /* o roxo escuro do texto da ficha */
#define C_CHIP_GRAY 238          /* ficha nao descoberta ou ja usada */
#define C_CHIP_SEL  237          /* contorno da que esta marcada */
#define SCR(i)   live_script[live_first[scr_live] + (i)]
#define BOX_Y    34
#define BOX_H    24
#define ROW_H    16
#define BOX_W   124
#define SUB_BOT 185                 /* a base da faixa nao se mexe */
#define SUB_COLS 41
#define SUB_MAXL  4
#define PROG_Y  188                 /* a barra vermelha, colada embaixo */
#define LB_BAR_Y 176
#define FEED_Y   64
#define PROG_H    2
#define PG_GAP    8                 /* Constants.FAST/8 entre um pedaco e outro */
#define FEED_Y0  64                 /* faixa do chat, de cima e de baixo */
#define FEED_TRAVADO 36             /* sem as vagas, o chat sobe ate o cabecalho */
#define FEED_Y1 160
#define FEED_COLS 39
/* As cores de superchat do LiveComment, na ordem do vetor dele. O vermelho
   aparece duas vezes (a primeira e a ultima), entao sai com o dobro da chance -
   e isso e do original, nao um descuido daqui. Os indices sao da arte da area
   de trabalho, que nao esta na tela enquanto a live roda. */
#define SC_N   8
#define C_SC0  205
static const uint16_t sc_rgb[SC_N] = {
    ARGB16(1, 28, 10, 10),   /* Red        */
    ARGB16(1, 20, 22, 29),   /* Blue       */
    ARGB16(1, 17, 26, 31),   /* Cyan       */
    ARGB16(1, 17, 31, 24),   /* LightGreen */
    ARGB16(1, 30, 31, 17),   /* Yellow     */
    ARGB16(1, 31, 25,  2),   /* Orange     */
    ARGB16(1, 28, 19, 28),   /* Magenta    */
    ARGB16(1, 28, 10, 10),   /* Red, de novo */
};
#define C_BAR 250
#define C_TRACK 251
#define C_SEL 252
#define px(x, y, c)  pxb(sub_gfx, (x), (y), (c))
#define C_TEXT 253
#define C_PANEL 254
#define C_PANELBG 240
#define C_PANELED 241
#define C_DOWN 242   /* seta para baixo: vermelho */
#define C_UP   243   /* seta para cima: azul */
#define C_GOOD_BLUE 244  /* azul dos blocos de loading */
#define C_HEART 249
#define BAND_TOP 130                /* de onde a camada da faixa e limpa */
#define ORFA      16                /* sobra menor que isso nao vira pedaco */
#define C_DIMTX 236  /* e o texto dela */
#define TIP_W   214                 /* o gatinho fica ao lado, na direita */
#define TIP_COLS ((TIP_W - 12) / FONT_W)
#define C_BUBED 246                 /* roxo da borda */
/* O gatinho da dica. Ele tinha cinco cores seguidas a partir do 237, o que
   invadia o C_PANELBG (240) e o C_PANELED (241) - e como o laco dele roda
   depois, todo painel da area de trabalho saia com a cor do gato. Os dois
   cores mais claras dele - (255,255,255), (255,246,255) e (246,230,246) - nao
   se distinguem num sprite de 26x26, entao viram uma so e ele cabe em tres
   indices: o 237..239, que em pal_bottom nao tem outro dono (o C_CHIP_* mora na
   paleta da mesa de fichas, que e outro buffer).

   NAO adianta usar o 26: ele nao aparece no bottom_pix, mas aparece no
   bottom_clean - o papel de parede limpo usa 20..41 - e a parede saia manchada. */
static const uint8_t CAT_SLOT[5] = { 237, 237, 237, 238, 239 };
#define ANIM_SUMAHO 2
static int ame_talk(void);           /* a variante dele pelo humor (WatchSp) */
static int anim_e_talk(int i);
// WebCamManager.GetStatusFace: com Yami e Amor em 80+ o rosto dela e o da
// crise. O Ending_Needy exige justamente esse estado, entao e o que ele usa.
#define ANIM_CRISE  3
// Os dias de horror. O jogo troca o sprite da webcam logo no
// Scenario_horror_day1_day e so o devolve no fim: durante o surto inteiro ela
// NAO fica no celular.
#define ANIM_CRAZY  9
#define ANIM_VOMIT 10
// Scenario_horror_day4_day_hakkyoed: depois do clique ela senta quieta, com a
// mao no queixo (stream_ame_idle_happy_d), ate o fim do final.
#define ANIM_HAPPY_D 11
/* O sangue na parede da transmissao do dia 28. Indice livre na paleta de cima:
   a arte dela ocupa 1..234 e a interface 240..254. */
#define IO_SANGUE 235
static int io_sangue = 0;
/* A linha branca que atravessa a tela do dia 28 em diante. No original e o
   objeto `EndingCover/water`: o cenario do surto o LIGA depois do clique e o
   dia 29 o DESLIGA na ultima cena - so isso esta em codigo, o desenho mora na
   cena do Unity. Ela passa por cima de tudo e nao acompanha nada.

   No port ela vai na tela de CIMA. A de baixo e do JINE na maior parte desse
   trecho, e uma linha cruzando a conversa atrapalharia a leitura. */
#define IO_AGUA   236
static int io_agua = 0;
#define SUMAHO_T 390          /* 6,5 s a 60 Hz */
#define SUMAHO_T 390          /* 6,5 s a 60 Hz */
#define BIOS_TYPE   480
#define SPLASH_IN   132
#define SPLASH_HOLD 420
#define BIOS_SHOW 60           /* 1 s de tela preta antes do texto aparecer */
#define SUB_PGL   3                 /* ate tres linhas por pedaco de fala */
#define C_BUB   245                 /* rosa do balao (tela de baixo) */
#define C_VEU 247
#define C_SUBK  246                 /* legenda: quase preto */
#define C_SUBP  247                 /* legenda: rosa */
#define N_SUBST 5
#define EPI_W  204
#define EPI_H  116
#define EPI_X   ((256 - EPI_W) / 2)
#define EPI_Y   32
#define C_EPICAT 228           /* as seis cores do icone do MeTube */
// A arte da area de trabalho vai ate 220; daqui para cima e de quem desenha em
// tempo de execucao. Os anonimos estavam em 229..234, em cima da arte, e
// repintavam 75 pixels do papel de parede.
#define C_ANON0  221           /* 221..226: as fotinhas dos anonimos */
#define C_EMOJI0 227           /* 227..234: a paleta dos emoji */
#define C_EPIDIM 208           /* rampa de 8 tons do fundo apagado */
// Indices proprios: 235/236 sao o fundo apagado (C_DIMBG/C_DIMTX) e 237..239
// sao os da ficha. Reaproveitando aqueles, o "print" escurecido atras da janela
// saia pintado com o azul da barra de titulo e o branco do corpo dela.
#define C_EPIBAR 224          /* barra de titulo */
#define C_EPIBG  225          /* corpo da janela */
#define C_EPIED  226          /* moldura */

static int card = 0, flash = 0, flash_slot = -1;
static int line_idx = 0;
static uint8_t *sub_gfx, *main_gfx;
static int slot_sel = 0, day_sel = 0;
static state_t state = ST_BIOS;
static int t = 0;
static const char BOOT_MSG[] = "Booting Windose20.............................";
static int tl_from = 1, tl_to = 1;
static const uint16_t TL_HEART[8] = {
    0x0C6, 0x1FF, 0x1FF, 0x1FF, 0x0FE, 0x07C, 0x038, 0x010
};
static int  live_line = 0, live_t = 0, live_watch = 192;
static int  live_head = 0;
static int16_t live_row[LIVE_ROWS];
static int16_t live_slot[LIVE_SLOTS];
static int  live_af = 0, live_ak = -1;
static const char *live_say = 0;
static int bg_front, bg_back;
static int bank_f = 0, bank_t = 0;
static const uint16_t *pend_pal;
static int pend = 0;
static int cau_sel = 1;
static int endings = 0;
static int day_open = 0;
static int day_top = 0;
static int n_toast = 0;
static const char *toast_txt[4];   /* o texto de cada notificacao */
static uint8_t toast_chip[4];      /* 1 = e o aviso de ideia nova */
static uint8_t *bgm_buf;
static int jn_head = 0;
static int jn_t = 0;
static int8_t  jn_who[JN_ROWS];
static int16_t jn_txt[JN_ROWS];
static int8_t  jn_stamp[JN_ROWS];
static int jn_scroll = 0;
static int jn_max = 0;
static int jn_drag = -1;
static int8_t  jn_kind[JN_ROWS];
static int8_t  jn_sp[JN_ROWS];
static int8_t  jn_read[JN_ROWS];
static int jn_sent = 0;
static int jn_step = 0;
static int jn_wait = 0;
static int jn_last = 0;
static int jn_pend = 0;
static int tw_scroll = 0, tw_max = 0, tw_drag = -1;
static int tw_sel = 0;
static int tw_load = 0;
static int tw_spin = 0;
static int tw_shown[2];
static uint16_t pal_trip[256];
static int mp_pend = 0, tr_pend = 0;
static int mp_sel = 0;
static int tr_t = 0;
static int tr_fim = 0;
static int mt_pend = 0;
static const char *const MT_PARTE[3] = { "Noon", "Dusk", "Night" };
static const char *const TW_NAME[2]   = { "OMGkawaii Angel-chan", "Ame" };
static const char *const TW_HANDLE[2] = { "@x_angelkawaii_x", "@raincandy_U" };
static uint16_t pal_tw[256], pal_tw_top[256];
static int tw_pend = 0, tw_top_pend = 0;
static uint8_t tw_dia[N_TWPAIR];   /* em que dia cada dupla foi publicada */
static int tw_page = 0;
/* Quando >= 0, estes substituem a dupla que viria do tw_pairs. 255 = sem post
   daquele lado. E como o final do Normie Life rola os posts entre as telas. */
static int tw_ov_k = -1, tw_ov_a = -1;
static int tw_t = 0;
static int tw_visto = 0;
static int tw_zoom_b = 0, tw_zoom_k = 0;
static int tw_iy_b = 0, tw_ih_b = 0;   /* a foto da tela de baixo, como saiu */
static int tw_out = 0;
static const char *const DAYPART[4] = { "Noon", "Dusk", "Night", "Way too late" };
static const char *const HG_SUB[N_HG]  = { "", "Together", "" };
static int dt_pend = 0;
static const uint16_t *dt_pal = 0;
static int pl_sel = 0, pl_dose = 0, pl_shake = 0;
static uint16_t pal_pill[256];
static const int8_t SIN8[64] = {
    0,12,25,37,49,60,71,81,90,98,106,112,117,122,125,126,
    127,126,125,122,117,112,106,98,90,81,71,60,49,37,25,12,
    0,-12,-25,-37,-49,-60,-71,-81,-90,-98,-106,-112,-117,-122,-125,-126,
    -127,-126,-125,-122,-117,-112,-106,-98,-90,-81,-71,-60,-49,-37,-25,-12
};
static int dr_fx = FX_OD;
static unsigned sl_vbl0 = 0;
static int sl_t = 0, sl_fim = 0, sl_dest = 0, sl_de = 0;
static unsigned nr_vbl0 = 0;
static int nr_t = 0, nr_fim = 0, nr_i = 0, nr_dur = 0, nr_escuro = 0, nr_cortina = 0;
static int na_modo = 0, na_n = 0, na_num = 0, na_din = 0, na_match = 0;
static unsigned na_vbl0 = 0;
static uint16_t pal_din[256];
static int na_ego0 = 0, st_scroll = 0, st_alt = 0, st_drag = -1;
static unsigned dr_vbl0 = 0;
static int dr_t = 0, dr_fim = 0, dr_od = 0, dr_pill = 0;
static const uint8_t DR_SE[PILL_N] = { SND_TAKEPILL1, SND_TAKEPILL2,
                                       SND_TAKEPILL3, SND_TAKEPILL4, 0 };
static const uint8_t DR_PAGE[PILL_N] = { TWP_OD1, TWP_OD2, TWP_OD1,
                                         TWP_HAPPA, TWP_PSY };
static const uint8_t DR_PAGE_N[PILL_N] = { TWP_OD1_N, TWP_OD2_N, TWP_OD1_N,
                                           TWP_HAPPA_N, TWP_PSY_N };
/* Os cinco botoes do menu de internet, cada um com o seu grupo. */
static const uint8_t NET_PAGE[5]   = { TWP_NET0, TWP_NET1, TWP_NET2,
                                       TWP_NET3, TWP_NET4 };
static const uint8_t NET_PAGE_N[5] = { TWP_NET0_N, TWP_NET1_N, TWP_NET2_N,
                                       TWP_NET3_N, TWP_NET4_N };

/* Um post sorteado do grupo daquela acao. O jogo tem de 4 a 19 por acao; usar
   um so fazia a Ame publicar sempre o mesmo texto. */
static int tw_parte(void);        /* daypart % 3: mora mais abaixo */
static int tw_grupo(int base, int n)
{
    // TweetFetcher.CommandTweet: FilterHistory (o que ja saiu nao sai de novo)
    // e IsMatchTime (tw_hora). Nada sobrando: nenhum post (ChooseOne -> None).
    int ok[32], k = 0, p = tw_parte();
    for (int i = 0; i < n && k < 32; i++) {
        int d = base + i;
        if (d < 0 || d >= N_TWPAIR || tw_dia[d]) continue;
        if ((tw_hora[d] & 1) && p != 0) continue;
        if ((tw_hora[d] & 2) && p != 2) continue;
        ok[k++] = d;
    }
    return k ? ok[rand() % k] + 1 : 0;
}
static int gl_t = 0;
static uint16_t pal_gl_a[256], pal_gl_b[256];
static const uint8_t DR_FX[PILL_N] = { FX_OD, FX_OD2, FX_OD3, FX_WEED, FX_PSY };
static const uint8_t DR_CLIP[PILL_N] = {
    CLIP_STREAM_AME_DRAG_B,   /* Depaz       - DAYPASS */
    CLIP_STREAM_AME_DRAG_A,   /* Dylsem      - PURON   */
    CLIP_STREAM_AME_DRAG_C,   /* Embian      - HIPURON */
    CLIP_STREAM_AME_DRAG_D,   /* Magic Smoke - HAPPA   */
    CLIP_STREAM_AME_DRAG_G,   /* Magic Paper - PSYCHE  */
};
static int sl_sel = 0;
static int sl_vazio = 0;         /* dormiu: o quarto fica vazio ate o "Go to" */
static int tm_dif[N_STATS];
static int tm_old[N_STATS];
static int tm_ord[N_STATS];
static int tm_n = 0;
static int tm_t = -1;
static const char *const HG_NOME[N_HG] = { "Play Game", "Spend Time Together",
                                           "***" };
/* Ending_Lust: dali em diante a janela do Hang Out so tem uma opcao, repetida
   nas tres posicoes, e nao fecha mais. */
static int lu_so_sexo = 0;
static int lu_vezes = 0;          /* quantas ja foram, de tres */
static const char *hg_nome(int i)
{
    if (lu_so_sexo) return HG_NOME[2];
    return (i == 2 && chapada) ? "Have Chem***" : HG_NOME[i];
}
static int hg_ico(int i) { return lu_so_sexo ? 2 : i; }
static int hg_sel = 0;
static const char *const HG_DESC[N_HG] = { "Let's play a game together!",
                                           "Have a chat with Ame.",
                                           "Love is in the air." };
static const char *const SL_NOME[N_SL] = { "Sleep Until Dusk",
                                           "Sleep Until Night",
                                           "Sleep Until Tomorrow" };
static const char *const SL_DESC[N_SL] = { "Take a little nap.",
                                           "Sleep until you have to stream.",
                                           "Skip the stream and go to bed." };
static unsigned pg_vbl0 = 0;
static int pg_t = 0, pg_fim = 0;
static int nt_sel = 0;
static uint16_t pal_net[256];
static int bn_impact = 0;
static int bn_exp    = 0;
static int bn_game   = 0;
static int bn_cine   = 0;
static int bn_comm   = 0;
static int bn_sns    = 0;
static int bn_haru   = 0;
static int bn_streak = 0;
static int bn_spot   = 0;
static int hoje_live = 0;
static uint8_t chip_lv[N_TOPIC];
static uint8_t chip_used[N_TOPIC];
static const int ANGEL_F[N_LEVEL] = { 10000, 100000, 250000, 500000, 1000000 };
static int gl_pico = 255;
static int pk_sel = 0;
static uint16_t pal_pick[256];
static int scr_live = 0;
static int primeira_live = 1;
static int live_dia0 = 0;        /* a live que acabou foi a primeira (Day0_Poketter_001) */
static int gain_f = 0, gain_s = 0;
static const char *const LIVE_SPD[3] = {
    "Stream Speed: As Usual",
    "Stream Speed: Overexcited Rambler",
    "Stream Speed: Blue Hedgehog",
};
static const int LIVE_SPD_MS[3] = { 3000, 1000, 300 };
static int live_speed = 0;
static uint16_t *l_pal, *l_clip, *l_key;
static int live_hold = 180;
static int live_fim = 0;
static const char *live_pg = 0;
static int live_pglen = 0;
static int live_rev = 0;
static int live_revq = 0;
static int live_more = 0;
static uint16_t pal_boot[256], pal_bottom[256], pal_tl[256], pal_top[256],
                pal_login[256], pal_fade[256];
static int  live_loop = 1;
static int tip_qual = -1;
static int tip_y = 0;
static int tip_x = 40;   /* para onde o rabinho aponta */
static int tip_rosto = 0;
static int daypart = 0, day = 1;
static int epi_pend = -1;

/* --- a maquina de roteiro -------------------------------------------------
   O Dia 1 e o comeco do Dia 2 nao sao jogados: sao encenados. A Ame fala, o
   jogo tranca os atalhos, abre janelas e comeca a transmissao sozinha. Isso nao
   cabe na maquina de estados, que so sabe dizer em que tela o jogador esta.
   Entao o roteiro corre por cima dela: uma fila de passos que anda sozinha e,
   quando precisa de uma tela, chama o mesmo enter_* de sempre e espera. */
static uint16_t rot_i = 0;        /* passo atual */
static int rot_t = -1;            /* quadros neste passo; -1 = ainda nao entrou */
static int rot_on = 0;            /* 0 = fora de roteiro, o jogador manda */
static int rot_ok = 0;            /* o passo atual foi cumprido */
static int rot_logado = 0;        /* ja passou pelo login do Dia 1 */

/* A revelacao dos atalhos no Dia 2: eles entram um por vez. */
#define REV_DUR 22                /* quadros do fade de cada icone */
static int rev_on = 0;            /* a animacao esta correndo */
static int rev_pend = 0;          /* o roteiro liberou; falta o jogador voltar */
static int rev_n = 0;             /* quantos ja entraram por completo */
static int rev_t = 0;             /* quadros dentro do icone atual */
static uint8_t rot_atalhos = 0x3F;/* quais atalhos respondem ao toque */
static int jn_topo = 0;           /* a conversa esta na tela de cima */

/* --- o e-mail do aluguel (Dia 3) ---------------------------------------- */
#define C_MW_BG   200            /* o fundo da janela */
#define C_MW_ED   201            /* a moldura */
#define C_MW_BAR  202            /* a barra de titulo */
#define C_MW_TXT  203            /* o texto */
#define C_MW_TIT  204            /* o texto da barra */
#define MAIL_LIN  9              /* altura de uma linha do e-mail */
#define MAIL_VAZ  4              /* e de uma linha em branco */
static int mail_fase = 0;        /* 0 = fora, 1 = so a sala, 2 = com o texto */
static uint16_t pal_mail[256];

/* --- Ending_Sukisuki: a overdose de amor -------------------------------- */
#define OV_MAX    72             /* quantos "love you" cabem na tela */
#define OV_FALA   34             /* quadros entre uma fala e a seguinte */
#define OV_ROSA   13             /* e entre um "love you" rosa e o seguinte */
#define OV_ANTES   6             /* falas antes de o rosa comecar */
#define OV_PARA   24             /* rosas antes de a janela aparecer */
static int ov_on = 0;            /* a cena esta correndo */
static int ov_t = 0;             /* quadros desde a ultima fala */
static int ov_tr = 0;            /* idem, para o rosa */
static int ov_falas = 0;         /* quantos "I love you" ela ja mandou */
static int ov_n = 0;             /* quantos "love you" rosa ja estao na tela */
static int ov_dlg = 0;           /* a janela de prosseguir esta aberta */
static struct { uint8_t tela, x, y; } ov_pos[OV_MAX];
static uint16_t pal_go[256];
/* --- o que o Ending_Needy vai perguntar ---------------------------------
   O quiz daquele final cobra coisas da run inteira: onde foi o primeiro Go
   Out, quantas vezes o *** aconteceu, qual trauma ela contou. Nao da para
   reconstruir isso depois, entao o port passa a anotar desde ja.

   Com NEEDY_DEBUG ligado eles nascem com valores que fazem o quiz passar, para
   dar para testar o final sem jogar o mes inteiro. */
#define OPC_X   12                /* os botoes de resposta do jogador */
#define OPC_W   232
#define OPC_H   22
#define OPC_GAP 4
#define OPC_COLS ((OPC_W - 30) / FONT_W)   /* cabe no botao, fora o balaozinho */

#define NEEDY_DEBUG 1
static int8_t primeiro_lugar = NEEDY_DEBUG ?  0 : -1;  /* 0 = Kichijoji */
static int8_t vezes_amor     = NEEDY_DEBUG ?  3 :  0;

static int fim_atual = -1;       /* qual final esta acontecendo */
static int fim_pend = -1;        /* qual comeca quando a tela sossegar */
static int fim_dlg = 0;          /* a janela de prosseguir esta aberta */

/* --- Ending_Bad: o mes que nao deu em nada ------------------------------ */
#define BD_FALA   110            /* quadros entre uma fala e a seguinte */
#define BD_ANTES    7            /* falas do primeiro ato, antes da noite */
#define BD_SAIDA  260            /* ela se levanta e sai */
#define BD_TWEET  420            /* os dois posts no ar */
#define BD_RUIDO   70            /* o chuvisco antes do bloqueio */
#define BD_FIMT   150            /* "Ame not found." antes de o Tweeter subir */
#define BD_BLOQT  480            /* 8 s: o texto dos dois posts e longo */
#define BD_DEPOIS 200            /* o bloqueio na tela antes da janela */
// Ending_Hakyoku_System002, uma conta por tela.
static const char *const BD_BLOQ[2] = {
    "@x_angelkawaii_x blocked you.",
    "@raincandy_U blocked you."
};
static int bd_on = 0;
static int bd_f = 0;             /* proxima fala */
static int bd_fase = 0;          /* 0 falas, 1 saida, 2 posts, 3 ruido, 4 fim */
static int bd_t = 0;

/* --- Ending_Needy: a conversa toma as telas ----------------------------- */
/* JineManager.AddJineHistory: a fala aparece na hora e a espera vem DEPOIS
   dela, proporcional ao tamanho do texto - `BodyEn.Length * 120` ms, que a 60 Hz
   da 7,2 quadros por caractere. Era um valor fixo aqui: as falas curtas ficavam
   arrastadas e as longas nao davam tempo de ler. */
#define KY_FALA    45            /* piso: nem a fala mais curta passa voando */

/* JineManager.AddJineHistory: em ingles a espera e o TAMANHO da fala vezes 120
   ms - a 60 Hz, 7,2 quadros por caractere. (JP usa 180, CN/KO/TW usam 200.)

   Sem teto, de proposito: o original tambem nao tem. Quem manda no ritmo e o
   tamanho da fala, e quem tiver pressa aperta - a espera do original chama-se
   DelaySkippable, e o jn_pula e esse clique. */
#define JN_PISO    45            /* nem a fala mais curta passa voando */
static int jn_pula = 0;          /* o toque mantido adianta a espera */
static int jn_espera(const char *t)
{
    int n = 0;
    while (t && t[n]) n++;
    int q = n * 36 / 5;          /* 120 ms por caractere, a 60 Hz */
    return q < JN_PISO ? JN_PISO : q;
}

static int ky_espera(const char *t)
{
    return jn_espera(t);
}
#define KY_ANTES    5            /* falas antes de a conversa tomar tudo */
#define KY_RAMPA  300            /* 5 s: o vortice primeiro, o vermelho depois */
#define KY_FIM    180            /* o que sobra antes da morte */
/* Medido no jine_bg: a arte dele vive toda entre 21 e 77. Tingir so essa faixa
   deixa os baloes, o texto e a barra intactos - que e o que o jogo faz: a
   janela do JINE continua rosa, quem vira vermelho e o fundo em volta. */
#define KY_ART0   21
#define KY_ART1   77
#define KY_PRETO  KY_ART0        /* o indice que as bandas usam: tingido junto */
/* O interior da janela. Medido no jine.c, o 171 nao aparece em nenhuma arte do
   JINE, e esta fora da faixa 21..77 que o vermelho alcanca - entao segura o rosa
   enquanto tudo em volta vira vermelho. O 65 nao servia: e 52,5% do proprio
   papel de parede, e livra-lo do tingimento deixaria metade do fundo rosa. */
#define KY_RED0    22            /* o vermelho do papel de parede */
#define KY_RED1    23            /* e o tom do zigue-zague */
#define KY_ROSA   171
#define KY_BORDA   38            /* a moldura, um tom abaixo */
#define KY_JAN_Y  140            /* primeira linha da janela, no espaco de 384 */
#define KY_JAN_B   44            /* papel de parede embaixo, na tela de baixo */

/* A largura da banda preta na linha y. Comecou como uma tabela de 16 valores,
   um por linha, e ficava dente de serra: a largura saltava 6 px de uma linha
   para a outra, e como o draw_jine so corre a cada 4 quadros o desenho pulava
   varias casas de uma vez - piscava em vez de ondular. Duas senoides de
   periodos primos entre si dao a borda curva do original e nao repetem cedo. */
#define ONDA_A 341               /* 32768/341: um ciclo a cada 96 linhas */
#define ONDA_B 886               /* e outro a cada 37, para nao ficar mecanico */
static int onda(int y)
{
    int a = sinLerp((int16_t)(y * ONDA_A));
    int b = sinLerp((int16_t)(y * ONDA_B));
    // 3..21 px. Eram 3..33 e os baloes passavam por cima delas: com a conversa
    // ja encolhida dos dois lados, mais que isto nao cabe.
    return 12 + (a * 6 + b * 3) / 4096;
}
static int ky_on = 0;
static int ky_f = 0;             /* proxima fala */
static int ky_fase = 0;          /* 0 falas, 1 tomada, 2 falas, 3 entrega */
/* O surto propriamente dito: do OnStartNeedyEnd ate a imagem da facada. E
   variavel, nao expressao sobre o `ky_on`: os efeitos precisam continuar
   durante a morte, que ja e outra cena. */
static int ky_surto = 0;
#define KY_SURTO (ky_surto)
static int ky_anim = 0;          /* so cresce: o ky_t zera a cada fala */
static unsigned ky_vbl = 0;      /* o relogio da cena e o vblank */
static int ky_red = 0;           /* de quantas em quantas voltas redesenha */
static int ky_sfx = 0;           /* quando o ultimo som de chegada tocou */
#define KY_SFX_GAP 24            /* nada de dois sons em menos de 0,4 s */
static void ky_som(void)
{
    if (ky_anim - ky_sfx < KY_SFX_GAP) return;
    ky_sfx = ky_anim;
    sfx(SND_JINE_RECEIVE);
}
static int ky_t = 0;
static int ky_peso = 0;          /* o _shaderWeight do original */
/* O zigue-zague do papel de parede tem periodo 16 nos dois eixos, entao
   dezesseis linhas prontas cobrem a tela inteira a memcpy - por pixel seriam
   92 mil chamadas de jn_px por redesenho. */
static uint8_t ky_papel[16][256];
/* A camada e montada em RAM e entregue por DMA: o BG2 mora em VRAM, e escrita
   de 8 bits em VRAM nao e confiavel. */
static uint8_t ky_ov[256 * 192];
static void ky_monta_papel(void)
{
    for (int py = 0; py < 16; py++)
        for (int x = 0; x < 256; x++) {
            int px = x & 15;
            int d = px < 8 ? px : 15 - px;
            ky_papel[py][x] = (py == d || py == d + 1) ? KY_RED1 : KY_RED0;
        }
}
#define KY_NOPC    4             /* opcoes por pergunta */
// O Utopian Parody oferece CINCO respostas, uma a mais que o surto do Needy:
// quem dimensiona a faixa e o buffer e este, nao o KY_NOPC.
#define OPC_MAX    5
/* Ending_Needy.GetNeedieList: ela repete "you dont do you" dezenove vezes, cada
   vez mais rapido, e so entao vem as quatro ultimas falas. O par e a espera
   ANTES da fala, em quadros de 60 Hz. */
static const struct { uint8_t fala, espera; } NDL[] = {
    { NEEDY_SPAM,   0 }, { NEEDY_SPAM,  30 }, { NEEDY_SPAM,  30 },
    { NEEDY_SPAM,  30 }, { NEEDY_SPAM,  30 }, { NEEDY_SPAM,  18 },
    { NEEDY_SPAM,  18 }, { NEEDY_SPAM,  18 }, { NEEDY_SPAM,  18 },
    { NEEDY_SPAM,   6 }, { NEEDY_SPAM,   6 }, { NEEDY_SPAM,   6 },
    { NEEDY_SPAM,   6 }, { NEEDY_SPAM,   6 }, { NEEDY_SPAM,   6 },
    { NEEDY_SPAM,   6 }, { NEEDY_SPAM,   6 }, { NEEDY_SPAM,   6 },
    { NEEDY_SPAM,   6 },
    { 13, 255 }, { 14, 66 }, { 15, 255 }, { 16, 255 },
};
#define N_NDL ((int)(sizeof NDL / sizeof NDL[0]))
static int ky_dl = 0;            /* onde a lista esta */
static int wk_opc = -1;          /* Ending_Work: primeira das tres respostas */
/* --- as conversas avulsas com escolha ----------------------------------- */
#define EV_FALA   50             /* piso entre as falas do evento */
#define EV_CHANCE 3              /* uma em cada tantas viradas de periodo */
static int ev_on = 0;
static int ev_i = -1;            /* qual evento */
static int ev_f = 0;             /* proxima fala */
static int ev_t = 0;
static int ev_opc = -1;          /* primeira opcao no ar, -1 = nenhuma */
static int ev_pend = -1;         /* a fala dela depois da escolha */
static uint8_t ev_visto[(N_EVENTO + 7) / 8];   /* nao repete na mesma partida */
/* --- ev2_: as conversas da manha que faltavam (eventos2.c) ------------- */
static int ev2_on = 0, ev2_i = -1, ev2_pc = 0, ev2_t = 0, ev2_espera = 0;
static int ev2_opc = -1;         /* pc do E2_OPT no ar, -1 = nenhum */
static int ev2_kb = 0, ev2_kbt = 0;   /* 1 esperando o JINE, 2 digitando */
static int ev2_nade = 0;         /* esperando os tres carinhos */
static int ev2_act = 0;          /* a acao forcada que falta rodar */
static int ev2_call = 0;         /* a janela da ligacao no ar */
static int ev2_mapa = 0;         /* Event_DateHolic: o mapa nao fecha */
static int ev2_manha = 0;        /* a manha pede a conversa do dia */
static int ev2_ult_live = 0;     /* a ultima acao foi uma live */
static int ev2_sem_live = 0;     /* dias seguidos sem live */
static int ev2_egosa = 0;        /* Vanity Search ha pouco */
static uint8_t ev2_visto[(N_EV2 + 7) / 8];
static char ev2_kbtxt[4][201];      /* o que ele digitou (anel; o KB_MAX e 200) */
static char ev2_fmt[4][264];        /* as falas com o {0} preenchido */
static int ev2_nkb = 0, ev2_ult = -1, ev2_nfmt = 0;
static void ev2_ligacao(void);
#define EV2_RARO_TESTE 0         /* 1 Nerarenai, 2 os posts, 3 a peruca: so teste */
static int ev2_bonus = 0;        /* inNightBonus: a acao extra da madrugada */
static int ev2_jinsei = 0;       /* o post de 1% que falta sair (1..5) */
static int ev2_wig = 0;          /* a peruca armada para esta live */
static int ev2_depois = 0;       /* 1 = ao acabar a conversa, a live comeca */
static int ev2_post = 0;         /* o post de um evento (dupla + 1) que falta sair */
static int ev2_forcar = -1;      /* o evento de dia fixo desta manha */
static int ev_wishlist = 0;      /* EventManager.wishlist: a resposta do dia 5 */
static int dr_psy = 0;           /* os diarios do Magic Paper ja no desktop (0..4) */
static int dr_amor = 0;          /* o diario de amor no desktop (1..4 = Diary00N) */
static int sx_escondido = 0;     /* o secret.txt ja esta no quarto dela */
static int sx_fase = 0, sx_t = 0;
static int sx_px = 0, sx_py = 0, sx_vx = 0, sx_vy = 0, sx_quiques = 0;   /* x16 */
#define SX_VAO 24                 /* o vao entre as telas, na queda */
#define SX_G    5                 /* gravidade: 0,3 px/quadro^2 (x16) */
extern const uint8_t ico_txt16[16 * 16];   /* icones.c: icon_desktop_text */
static void io_pre_live(void);
static void sr_pre_live(void);
static void io_live_musica(void);
/* Qual conversa avulsa sai na proxima virada de periodo, sem passar pelo
   sorteio. E o que arma o save de teste do Blazing Hell: o evento dele depende
   de sorte, e a wiki o chama de um dos dois feitos que dependem disso. */
static int ev_forcado = -1;
static int ky_perg = -1;         /* qual pergunta esta no ar: 0, 1, 2 */
static int ky_q = 0;             /* quantas ja foram feitas */
static int ky_certo = 0;         /* qual das opcoes e a correta; -1 = nenhuma */
/* As perguntas que ESTA partida faz, na ordem: 0 lugar, 1 vezes, 2 trauma. */
static int8_t ky_seq[3];
static int ky_nseq = 0;
/* O que ela diz antes da morte, conforme o erro: {fala, espera em quadros}.
   ky_foco = a lista focada do contador zero, que substitui o spam. */
static uint8_t ky_pre[5][2];
static int ky_npre = 0, ky_ipre = 0, ky_foco = 0;
#define PRIM_ZIKKA 100           /* o primeiro encontro foi a casa dos pais */
/* (Un)Happy End World (tools/patch_happy.py) */
static int hp_on = 0, hp_fase = 0, hp_f = 0, hp_t = 0, hp_opc = -1;
static int hp_caixa = 0;         /* 1 = JINE001 no ar, 2 = a notificacao */
static int ura_fase = 0, ura_t = 0, ura_n = 0;
static uint8_t *ura_dat = NULL;  /* nitrofs/ura.dat: paleta, fundos, icones */
static uint16_t ura_pal[256];
/* Do You Love Me? (tools/patch_grand.py) */
static int dy_on = 0, dy_fase = 0, dy_f = 0, dy_t = 0, dy_opc = -1;
static int dy_tl = 0, dy_espera = 0;   /* a timeline: o relogio e a leitura */
static int dy_ritmo = 15000;           /* batidas por segundo x 10000 (Grand 1,5) */
static int dy_rastro = 0;              /* o coracao com rastro (Happy End World) */
/* O teclado do JINE006. Coordenadas do modo duplo (0..383): a tela de baixo e
   192..383. */
#define KB_MAX   200
#define KB_TOP   244             /* topo da faixa do teclado */
#define KB_FLD_H 42              /* o campo: quatro linhas */
#define KB_KY    (KB_TOP + KB_FLD_H + 6)
#define KB_COLS  39
#define KB_MIN   100             /* LongMessageAsync: n.Length >= 100 */
static char kb_buf[KB_MAX + 1];
static int kb_on = 0, kb_n = 0, kb_sh = 0;
static const char *const kb_rows[4] = {
    "1234567890", "qwertyuiop", "asdfghjkl'", "zxcvbnm,.?"
};
/* A fileira de controle, em unidades de tecla (LG_KW): Shift 2, espaco 4,
   apagar 2, Send 2. */
static const uint8_t KB_CTL_W[4] = { 2, 4, 2, 2 };
static const char *const KB_CTL_R[4] = { "Shift", "space", "<-", "Send" };
static void kb_desenha(void);
static int kb_toque(int tx, int ty);
static int kb_passou(void);
static int8_t ky_op[KY_NOPC];    /* o que cada opcao representa */

// As respostas que a cena no ar esta oferecendo. Uma so funcao para as duas:
// o quiz do Needy tem quatro e sorteia a certa; o Work tem tres e todas valem.
static int cena_opc(const char **out);
static int jn_opc_base(void);
static int jn_opc_y0(int n);
static int jn_resv_opc(int n);

// O texto de uma resposta do evento avulso no ar.
static const char *ev_opc_txt(int i)
{
    return ev_resp[ev_opc + i];
}

// O texto de uma opcao da pergunta atual.
static const char *ky_opc_txt(int i)
{
    if (ky_perg == 0) return places[ky_op[i]].nome;
    if (ky_perg == 1) return fim_vezes[ky_op[i]];
    return fim_trauma[ky_op[i]];
}

// Monta as quatro opcoes com a certa numa posicao que varia com a resposta, para
// nao ficar sempre no mesmo lugar.
/* Ending_Yarisute: qual resposta esta no ar. 0 e 1 sao as duas falas do
   p-chan; 2 e a notificacao "..." que adianta o periodo do dia. */
static int ng_opc = -1;

/* Ficam aqui em cima, e nao junto do resto da cena, porque o cena_opc - que e
   quem monta a faixa de respostas - mora antes dela no arquivo. E o nm_trauma
   porque quem o ESCREVE e o Event_LongLine, no dia 15, que vem antes. */
static int nm_on = 0, nm_fase = 0;
static int nm_trauma = -1;       /* qual das cinco ela contou; -1 = nenhuma */

static int cena_opc(const char **out)
{
    if (ky_perg >= 0) {
        for (int i = 0; i < KY_NOPC; i++) out[i] = ky_opc_txt(i);
        return KY_NOPC;
    }
    if (wk_opc >= 0) {
        for (int i = 0; i < 3; i++) out[i] = fim_work_op[wk_opc + i];
        return 3;
    }
    if (hp_opc >= 0 || dy_opc >= 0) { out[0] = "..."; return 1; }
    if (ev2_opc >= 0) {
        const uint16_t *c = &ev2_code[ev2_ini[ev2_i] + ev2_opc];
        int n = c[1] > KY_NOPC ? KY_NOPC : c[1];
        for (int i = 0; i < n; i++) out[i] = ev2_txt[c[2 + 2 * i]];
        return n;
    }
    if (ev_opc >= 0) {
        int n = eventos[ev_i].n_opc;
        if (n > KY_NOPC) n = KY_NOPC;
        for (int i = 0; i < n; i++) out[i] = ev_opc_txt(i);
        return n;
    }
    // INTERNET OVERDOSE: uma resposta de cada vez, como o Nerdy Girl.
    if (io_opc >= 0) {
        if (io_fase == IOF_D25J)      out[0] = io_d1_op[io_opc].txt;
        else if (io_fase == IOF_D29J) out[0] = io_d5_op[io_opc].txt;
        else                          out[0] = io_d4_op[io_opc].txt;
        return 1;
    }
    // Ending_Yarisute: uma resposta so de cada vez. O indice 2 e o
    // AddMaturoNotifier - a notificacao "..." que leva a noite.
    if (ng_opc >= 0) {
        out[0] = ng_opc == 2 ? "..." : fim_yari_op[ng_opc];
        return 1;
    }
    // Ending_Normal: as cinco respostas da pergunta do trauma.
    if (nm_on && nm_fase == 3) {
        for (int i = 0; i < N_NORM_OP; i++) out[i] = fim_norm_op[i];
        return N_NORM_OP;
    }
    return 0;
}

static void ky_monta(int perg, int resposta, int total)
{
    ky_perg = perg;
    jn_resv = jn_resv_opc(KY_NOPC);
    (void)0;
    if (resposta < 0) resposta = 0;
    if (resposta >= total) resposta = total - 1;
    ky_certo = resposta % KY_NOPC;
    int outro = 0;
    for (int i = 0; i < KY_NOPC; i++) {
        if (i == ky_certo) { ky_op[i] = (int8_t)resposta; continue; }
        while (outro == resposta) outro++;
        ky_op[i] = (int8_t)(outro % total);
        outro++;
    }
}

/* --- Ending_Needy: a morte --------------------------------------------- */
#define ND_MUDO   150            /* 2,5 s de silencio antes do baque */
#define ND_TREME  120            /* o zugozugozugo, com a tela sacudindo */
#define ND_VERM    40            /* a tela inteira indo para o vermelho */
#define ND_GLITCH  30            /* 0,5 s de fita rasgando */
#define ND_IMG     90            /* a imagem entra */
#define ND_FACA   120            /* o zubasi */
#define ND_BAQUE  240            /* o bugo, e o solavanco final */
static int nd_on = 0;
static int nd_do_jine = 0;  /* veio do surto: a conversa continua na tela */
static void ky_limpa(void);  /* definido junto com a cena do surto */
static void ky_efeito(void);
static void jn_sumaho(void);
static int fim_a_vista(void);
static int nd_fase = 0;
static int nd_t = 0;
static uint16_t pal_needy[256];
static uint16_t nd_pal0[256], nd_pal1[256];   /* as paletas antes do vermelho */

/* --- Ending_Work: trinta dias, e entao a vida ---------------------------- */
/* As quatro primeiras falas seguem o tamanho do texto, como as do JINE: fixas
   em 1,8 s elas passavam voando. */
#define WK_FALA   150            /* piso entre as quatro primeiras falas */
#define WK_OPC    120            /* 2 s da pergunta ate as respostas */
#define WK_ESPERA 210            /* 3,5 s da resposta dele ate ela responder */
#define WK_ANOS   330            /* 5,5 s de anos passando */
#define WK_ABRE   300            /* a conversa reabre 5 s depois */
#define WK_RESP   270            /* 4,5 s da ultima pergunta ao Ame not found */
#define WK_FIM    360            /* 6 s do "Ame not found." ate a janela */
static int wk_on = 0;
static int wk_fase = 0;
static int wk_t = 0;
static int wk_f = 0;             /* proxima fala */
static int wk_pend = 0;          /* ele respondeu: esperando o silencio */
static int wk_qpend = -1;        /* pergunta a entregar quando o relogio bater */

/* --- Ending_Ntr: a live do principe encantado --------------------------- */
#define NT_DLG   528             /* 8,8 s: os dois Constants.SLOW do original */
static int nt_on = 0;
static int nt_fase = 0;          /* 0 a live, 1 o Tweeter */
static int nt_t = 0;

/* --- Ending_Healthy: a despedida ---------------------------------------- */
#define HL_PASSO 300             /* 5 s entre um post e o seguinte */
static int hl_on = 0;            /* a cena esta correndo */
static int hl_p = 0;             /* qual post ja saiu: 0, 1, 2 */
static int hl_t = 0;             /* relogio proprio: o t global e de estado */

/* --- Ending_Jine: ignorar as mensagens dela ----------------------------- */
#define IG_LIMITE 5              /* midokumushi >= 5 no EventManager */
#define IG_SAIDA  240            /* quadros da animacao dela indo embora */
static int ig_n = 0;             /* turnos em que ele ignorou uma notificacao */
static int ig_on = 0;            /* o post de despedida esta na tela */
static unsigned ig_vbl = 0;      /* o relogio da cena e o vblank, nao a volta */
#define IG_POST  330             /* 5,5 s com o post antes da webcam */
// Onde a area de conversa termina. Na tela de cima nao existe bandeja de
// figurinhas, entao ela ocupa ate o fim da tela.
static int cena_roteiro(void);   /* o corpo dele vive bem depois, no arquivo */
/* A bandeja de figurinhas so existe na conversa LIVRE. Quem desenha e quem
   aceita o toque perguntam aqui, para nao discordarem: antes ela sumia da tela
   numa cena com roteiro, mas o toque naquele lugar continuava mandando
   figurinha. */
static int jn_bandeja(void)
{
    return !jn_topo && !jn_duplo && !cena_roteiro();
}
static int jn_fundo(void)
{
    if (jn_duplo) return 384;    /* as duas telas empilhadas */
    // Com respostas no ar a bandeja de figurinhas nao e desenhada, e a faixa
    // delas desce ate o 188 do jn_opc_base. Parando no JN_TRAY_Y (114), o
    // jn_px cortava da TERCEIRA resposta para baixo - as cinco do Utopian
    // Parody viravam duas e meia. Vale para todo mundo: as quatro de um evento
    // avulso e as tres do Labor is Evil tambem saiam cortadas, o que nunca
    // tinha sido visto porque nenhuma delas chegou a ser conferida na tela.
    if (jn_resv) return 192;
    // Numa cena com roteiro a bandeja de figurinhas nao e desenhada. Reservar
    // o espaco dela mesmo assim deixava uma faixa de cor diferente atravessando
    // a tela, e as falas apertadas na metade de cima por nada.
    return (jn_topo || cena_roteiro()) ? 192 : JN_TRAY_Y;
}

/* Onde a faixa de respostas encosta. A area de conversa acaba no JN_TRAY_Y,
   que e onde comeca a bandeja de figurinhas - mas com respostas no ar a
   bandeja nao serve para nada, e quatro respostas de 22 px somam 108, mais do
   que os 102 px da area. Era por isso que a faixa cobria a tela e a pergunta
   sumia: agora as respostas descem por cima da bandeja e a conversa fica com o
   que sobra em cima delas. */
static int jn_opc_base(void)
{
    return jn_duplo ? 380 : 188;
}

static int jn_opc_y0(int n)
{
    return jn_opc_base() - (n * OPC_H + (n - 1) * OPC_GAP) - 4;
}

static int jn_resv_opc(int n)
{
    // Nao da para usar o jn_fundo() aqui: ele so devolve os 192 DEPOIS de o
    // jn_resv estar valendo, e neste ponto ele ainda e zero. A conta saia curta
    // e as ultimas falas - inclusive a PERGUNTA - ficavam escondidas atras da
    // faixa de respostas.
    int r = (jn_duplo ? 384 : 192) - (jn_opc_y0(n) - 4);
    return r > 0 ? r : 0;
}
static int rot_opc = -1;          /* primeira resposta oferecida, -1 = nenhuma */
static int rot_opc_n = 0;         /* quantas respostas */
/* Quanto ela demora para escrever uma fala: uma base mais o tamanho. Com um
   valor fixo, um recado de uma linha e um de cinco chegavam no mesmo intervalo,
   e a conversa virava bombardeio. */
#define ROT_BASE  120             /* 2 s so para pegar o celular */
#define ROT_CHAR  5               /* e mais isto por caractere */
#define ROT_MAXT  720             /* teto de 12 s, medido no original */
#define ROT_OPCT  300             /* 5 s entre a pergunta e as respostas */

/* --- a janela de login ---------------------------------------------------
   Ela passa a credencial no JINE e o botao so funciona quando o campo bate.
   O teclado e por toque: as quatro fileiras cobrem o que a senha precisa. */
#define LG_SENHA  "angelkawaii2"
#define LG_MAX    16
#define LG_KW     23              /* uma tecla */
#define LG_KH     14
#define LG_KY     98              /* topo da primeira fileira */
#define LG_FLD_Y  74
#define LG_BTN_Y  166
#define LG_BTN_W  84
#define LG_BTN_H  20
static char lg_buf[LG_MAX + 1];
static int lg_n = 0;
static const char *const lg_rows[4] = {
    "1234567890", "qwertyuiop", "asdfghjkl<", "zxcvbnm"
};
/* as tres primeiras fileiras tem dez teclas; a ultima, sete, centralizada */
#define LG_ROW_X(r) ((r) < 3 ? 13 : 47)

// ngov3.Event_CheckBGM: a faixa da area de trabalho muda com os seguidores e
// com o dia. O dia manda mais que o seguidor porque no original as comparacoes
// de DayIndex vem DEPOIS das de Follower e sobrescrevem a escolha.
static const char *const BGM_DT[5] = {
    "bgm_kenjo.raw",    /* padrao */
    "bgm_normal.raw",   /* >= 5.000 seguidores */
    "bgm_yami.raw",     /* >= 10.000 seguidores */
    "bgm_middle.raw",   /* dia >= 11 */
    "bgm_shuban.raw",   /* dia >= 20 */
};
static int bgm_dt = -1;         /* qual faixa do desktop esta no ar */
static int bgm_cena = 0;        /* a faixa de uma conversa esta no ar (ate o dia virar) */

static void bgm_desktop(void)
{
    // Scenario_..._AfterLogin: no Dia 1 a musica so entra DEPOIS do login. Ate
    // la a cena e muda, e e o silencio que faz a conversa pesar.
    // Sem zerar o bgm_dt aqui, na volta q == bgm_dt e o bgm_start nunca
    // acontecia: a musica simplesmente nao entrava depois do login.
    if (rot_on && !rot_logado) { bgm_stop(); bgm_dt = -1; return; }
    if (bgm_cena) return;
    int q = 0;
    if (followers >= 5000)  q = 1;
    if (followers >= 10000) q = 2;
    if (day >= 11)          q = 3;
    if (day >= 20)          q = 4;
    // So troca quando a faixa muda de verdade: reiniciar o mesmo arquivo dava
    // um corte na musica a cada volta para a area de trabalho.
    if (q != bgm_dt) { bgm_dt = q; bgm_start(BGM_DT[q]); }
}

// As outras telas tem musica propria; ao voltar, a do desktop recomeca.
static void bgm_outra(const char *arq)
{
    bgm_dt = -1;
    bgm_cena = 0;
    bgm_start(arq);
}
static int st_alvo = -1;
static int sumaho = 0;
static int anim_base_i = 0;      /* WebCamManager.baseAnim: a pose sorteada */
static const char *const BIOS_LINES[] = {
    "Needy Girl Overdose",
    "Copyright (C) 2020-",
    "",
    "NGO BIOS Rev1.0",
    "",
    "Main Processor : raincandy",
    "Memory Testing : OK",
};
static const uint8_t SUB_FILL[N_SUBST] = { C_SUBW, C_SUBK, C_SUBP, C_SUBW, C_SUBP };
static const uint8_t SUB_EDGE[N_SUBST] = { 255,    255,    255,    C_SUBK, C_SUBK };
static const char *const SUB_NOME[N_SUBST] = {
    "white", "black", "pink", "white+edge", "pink+edge" };
static uint8_t live_hot[LIVE_ROWS];
static uint8_t live_cor[LIVE_ROWS];   /* qual das oito, por linha */
/* A paleta de baixo com as cores de superchat por cima. Nao da para pinta-las
   na pal_bottom de vez: aqueles indices sao da arte da area de trabalho. */
static uint16_t pal_live[256];
static uint8_t live_off[LIVE_ROWS];
static int sub_estilo = 4;

/* --- o que esta la no fim do arquivo, usado aqui em cima --- */
static void enter_epi(void);
static void enter_pick(void);
static void draw_cuddle_side(void);
static void love_dim(int amt);
static void enter_love(void);
static void end_love(void);
static void dim_pal(void);
static void enter_cuddle(void);
static void clamp_stats(void);
static void enter_bank(void);
static void run_action(int i);

/* --- declaracoes antecipadas: a ordem original se perdeu --- */
static void acao_bonus(int jk, const char *lugar);
static void anim_apply(int key);
static void anim_randomize(void);
static void anim_set(int i);
static void anim_tick(void);
static int app_tem_ideia(int i);
static void arrow_r(int x, int y, uint8_t c);
static void arrow_v(int x, int y, int up, uint8_t c);
static void bgm_load(const char *path);
static void bn_soma(int *c, int d, int teto);
static void box(int x, int y, int w, int h, uint8_t c);
static void chip_angel(void);
static int chip_espera(int jk);
static int chip_espera_lugar(const char *lugar);
static int emoji_blit(uint8_t *b, int x, int y, int gi);
static void chip_avisa(int t);
static void chip_marca(uint8_t *d, int bx, int by);
static void chip_hint(int jk, const char *lugar);
static void chip_init(void);
static int chip_piso(int lv);
static void clear_b(uint8_t *b, uint8_t c);
static int dr_peso(void);
static int dr_pico(void);
static void draw_bank_bottom(void);
static void draw_bios(void);
static void draw_blocks(void);
static void draw_caution(void);
static void draw_caution_bottom(void);
static void draw_char(int x, int y, char ch, uint8_t c);
static void draw_char_b(uint8_t *b, int x, int y, char ch, uint8_t c);
static void draw_char_s(uint8_t *b, int x, int y, char ch, uint8_t c, int s);
static void draw_endings(uint8_t *g);
static void draw_epi(void);
static void draw_hang(void);
static void draw_hang_top(void);
static void draw_jine(void);
static void draw_live_bottom(void);
static void draw_live_overlay(void);
static void draw_login_frame(void);
static void draw_logo(uint8_t *g, int x0, int y0);
static void draw_map(void);
static void draw_map_top(void);
static void draw_message(void);
static void draw_net(void);
static void draw_netapp(void);
static void draw_pick(void);
static void draw_pick_top(void);
static void draw_pill(void);
static void draw_result(void);
static void draw_select(int choosing_day);
static void draw_sprite(int x0, int y0, int i, int sz, int clip);
static void draw_text(int x, int y, const char *s, uint8_t c);
static void draw_timeline(void);
static void draw_tip(void);
static void draw_trip(void);
static void draw_user(void);
static void draw_welcome(void);
static void end_drug(void);
static void end_game(void);
static void end_netrun(void);
static void end_sleep(void);
static void enter_drug(void);
static void enter_game(void);
static void enter_live(void);
static void enter_map(void);
static void enter_net(void);
static void enter_netapp(int modo);
static void enter_netrun(void);
static void enter_pill(void);
static void mv_comeca(void);
static void enter_result(void);
static void enter_sleep(void);
static void enter_trip(void);
static int esc256(int f);
static void escurecer_desktop(void);
static void fill(int x, int y, int w, int h, uint8_t c);
static void fill_b(uint8_t *b, int x, int y, int w, int h, uint8_t c);
static void fx_blocos(uint8_t *d, int g, int t);
static void fx_pal(uint16_t *dst, const uint16_t *src, int g);
static void fx_psyche(uint8_t *d, int t);
static void fx_video(uint8_t *d, const uint8_t *v);
static void fx_quadro(int g);
static void fx_warp(uint8_t *dst, const uint8_t *src, int g, int t);
static int ganho_seg(int base, int topico);
static void glitch_copy(uint8_t *dst, const uint8_t *src, int g);
static void glitch_pal(uint16_t *dst, const uint16_t *src, int g);
static void go_avancar(void);
static int go_icone(void);
static const char *go_texto(void);
static int go_y(void);
static void hang_go(void);
static void hg_conversa(void);
static void cf_tick(void);
static void cf_nade(void);
static int hg_cx(int i);
static int hg_hit(int tx, int ty);
static void hg_icone(int i, int x, int y);
static void itoa2(int v, char *out);
static void itoa_n(int v, char *out);
static void jn_add(int who, int kind, int txt, int stamp, int sp);
static void jn_bubble(int x, int y, int w, int h);
static void jn_fill(int x, int y, int w, int h, uint8_t c);
static int jn_height(int r);
static int jn_lines(const char *m);
static void jn_push(int who, int txt, int stamp);
static void jn_px(int x, int y, uint8_t c);
static void jn_recv(void);
static void jn_send(int i);
/* 1 enquanto QUALQUER cena com roteiro esta no ar. Durante uma dessas o
   jogador nao conversa: a bandeja de figurinhas some e ela nao para para
   responder o que ele mandar. */
static int cena_roteiro(void);
static void jn_text_at(int x, int y, const char *t, int n, uint8_t c);
static void jn_tick(void);
static uint8_t jn_wall(int x, int y);
static void live_advance(void);
static void live_diz(const char *t);
static int live_dur(const script_t *e);
static void live_feed_push(int idx, int hot);
static int live_lines(const char *t, const char **ini, int *len);
static void live_page(const char *t);
static void live_show_frame(int frame);
static int mesmo_lugar(const char *a, const char *b);
static void mt_linha(int y, int ico, const char *rot, int atual, int d,
                     int lo, int hi);
static void mt_seta(int x, int y, int cima, uint8_t c);
static void na_lista(int topo, int fim, int n, int rank);
static const net_t *net_cmd(int i);
static void net_linha(int y, const char *lab, int old, int d, int max);
static void nr_dim(int amt);
static void nt_icone(int i, int x, int y);
static void pg_dim(int amt);
static void pill_blit(const uint8_t *p, int w, int h, int x, int y);
static pill_fx_t pill_efeito(void);
static int pill_livre(int i);
static void pill_sprite(const uint8_t *p, int w, int h, int x, int y);
static int pill_tier(void);
static void pk_chip(int t);
static int pk_conta(int x, int y, const char *rot, int atual, int d);
static int pk_live(int t);
static void pk_mult(int y, const char *rot, int cem);
static int pk_pode(int t);
static void pk_texto(int x, int y, const char *s, uint8_t cor);
static int pk_usada(int t);
static int pode_stream(void);
static void pxb(uint8_t *base, int x, int y, uint8_t c);
static void set_top_pal(const uint16_t *art);
static void sl_cortina(int g);
static int sl_hit(int tx, int ty);
static void sl_icone(int i, int x, int y);
static int sl_livre(int i);
static int sl_n(void);
static int slot_days(int i);
static int st_desenha(int medir);
static int st_rank(void);
static void text_b(uint8_t *b, int x, int y, const char *s, uint8_t c);
static void text_n(uint8_t *b, int x, int y, const char *s, int n, uint8_t c);
static void text_s(uint8_t *b, int x, int y, const char *t, uint8_t c, int s);
static int text_wrap(int x, int y, int cols, const char *t, uint8_t c);
static int textw(const char *t);
static int tip_linhas(const char *t);
static void tl_heart(int x, int y, uint8_t c);
static void tl_mark(int x, int y, uint8_t c);
static void tl_tick(int x, int y, uint8_t c);
static int tm_age(int i);
static void tm_begin(const int *dif);
static void tm_sound(int i);
static void tm_tick(void);
static const char *tm_topic(int i, int v);
static void trip_palette(void);
static void trip_sprite(uint8_t *d, int x0, int y0, int sx, int w, int h);
static void tw_draw_post(uint8_t *d, int i, int bottom, int idade);
static void tw_draw_priv(uint8_t *d, int idade);
static void tw_draw_zoom(uint8_t *d, int img);
static void tw_go(int d);
static void tw_num(uint8_t *d, int cx, int y, unsigned v, uint8_t c);
static void tw_palette(uint16_t *pal, int img);
static void tw_px(int x, int y, uint8_t c);
static unsigned tw_ramp(unsigned alvo, int idade);
static void tw_sprite(uint8_t *d, int x0, int y0, int sx, int w, int h);
/* --- a vista de linha do tempo -----------------------------------------
   Ela e desenhada la embaixo, junto do Nerdy Girl, mas as cenas que a usam vem
   antes dela no arquivo - dai o estado e os prototipos morarem aqui. */
#define NG_COL_X   56            /* a coluna do Nerdy Girl, entre as serras */
#define NG_COL_W  144
#define NG_COLS    22            /* (NG_COL_W - 8) / FONT_W */
/* Onde a coluna mora e de quem sao os posts. O Nerdy Girl a aperta entre as
   motosserras (56..199); os outros finais usam a tela inteira, e ai cabem 41
   colunas de texto em vez de 22. */
static int tl_x = NG_COL_X, tl_w = NG_COL_W, tl_cols = NG_COLS;
static const uint16_t *tl_src = 0;
/* 1 enquanto a linha do tempo esta no ar. O tw_frame respeita isto: sem ele o
   Poketter redesenharia a dupla por cima da lista no quadro seguinte. */
static int tl_on = 0;
/* 1 quando quem apresenta o quadro e o ng_quadro - ou seja, quando ha
   motosserra para carimbar por cima da lista. */
static int tl_serra = 0;

static void ng_lista(int n);
static void tl_abre(const uint16_t *src, int x, int w, int serra);
static void tw_str(uint8_t *d, int x, int y, const char *t, int n, uint8_t c);
/* O X que fecha a janela, na ponta da barra de titulo. */
#define XB_SZ 9
#define XB_X  (256 - 4 - XB_SZ)          /* barra que ocupa a tela inteira */
#define XB_Y  1
static void botao_x(uint8_t *d, int x, int y, uint8_t c);
static int toque_fecha(int k);
static void utoa_r(unsigned v, char *out);
static void warp_block(uint8_t *p, unsigned n);
static int wrap_one(const char *t, int cols);
static int tm_now(int i);
static void tm_queue(const int dif[N_STATS]);
static void tm_flush(void);
static void tm_rush(void);
static void tm_panel(int dx, int dy);
static void result_dim(void);
static int pill_is_od(void);
static void sl_reset(void);
static int sl_col(int i);
static void pk_texto2(int x, int y, const char *s, uint8_t cor);
static void draw_bar(int dx, int dy, int y, int v, int max);
static void draw_stat_delta(int x, int y, const char *label, int old, int delta);
static void live_set_clip(int clip, int loop);
static int tw_lines(const char *m, int max);
static void bn_curta(int x, int y, const char *rot, int atual, int d);
static void draw_preview(void);
static void draw_desktop(void);
static void end_trip(void);
static const char *jn_text(int r);
static void tw_frame(int forca);
static void enter_tweet(void);

/* ---------------------------------------------------------------------------
 * Pecas que o log nao devolveu inteiras.
 *
 * O tm_panel, por exemplo, foi criado por um script que montava o corpo dele a
 * partir de outro trecho, entao a funcao nunca existiu escrita de uma vez so no
 * log. Estas aqui foram reescritas a partir do que ficou registrado e do
 * comportamento conhecido; sao as candidatas a precisar de conferencia visual.
 * ------------------------------------------------------------------------- */

/* --- constantes e tabelas que o log nao devolveu ------------------------ */
#define JK_HANG    4              /* jn_txt: 0..4 em jine_hang */
#define JK_SEP     5   /* separador: 0 = Idea get!, 1..3 = periodo do dia */
#define JK_NETA    6   /* jn_txt: indice em neta_talk */
#define JK_SEPDAY  7   /* separador de virada de dia; jn_txt = o dia */
#define JK_ROT     8   /* jn_txt: indice em rot_fala, do roteiro fixo */
#define JK_DOTS    9   /* ela esta digitando; jn_txt e a fala que vem */
#define JK_LOVE   10   /* Ending_Sukisuki: 0 = "p-chan", 1 = "I love you" */
#define JK_BAD    11   /* Ending_Bad: jn_txt e o indice em fim_bad */
#define JK_NEEDY  12   /* Ending_Needy: jn_txt e o indice em fim_needy */
#define JK_QUIZ   13   /* a resposta dele no quiz: jn_txt e pergunta*32+valor */
#define JK_WORK   14   /* Ending_Work: jn_txt e o indice em fim_work */
#define JK_WOPC   15   /* a resposta dele: jn_txt e o indice em fim_work_op */
#define JK_EVENT  16   /* conversa avulsa: jn_txt e o indice em ev_fala */
#define JK_EVOPC  17   /* a resposta dele: jn_txt e o indice em ev_opc */
#define JK_MIDOKU 18   /* aviso do Flatline: jn_txt e o indice em fim_midoku */
#define JK_INRAN  19   /* Ending_Lust: jn_txt e o indice em fim_inran */
#define JK_SUI    20   /* Ending_Sucide: jn_txt e o indice em fim_sui */
#define JK_NORM   21   /* Ending_Normal: jn_txt e o indice em fim_norm */
#define JK_NOPC   22   /* a resposta dele: jn_txt e o indice em fim_norm_op */
#define JK_CARTA  23   /* Event_LongLine: jn_txt e o indice em fim_carta */
#define JK_GEDAT  24   /* ChipGet_Imbouron_6: jn_txt e o indice em fim_gedatsu */
#define JK_YARI   25   /* Ending_Yarisute: jn_txt e o indice em fim_yari */
#define JK_YOPC   26   /* a resposta dele: jn_txt e o indice em fim_yari_op */
#define JK_JIKKA  27   /* Ending_Jikka: jn_txt e o indice em fim_jikka */
#define JK_JISATU 28   /* Blazing Hell: jn_txt e o indice em fim_jisatu */
#define JK_MVJINE 29   /* Event_MV_koukai: jn_txt e o indice em mv_jine */
#define JK_HAPPY  36   /* Ending_Happy: jn_txt e o indice em fim_happy */
#define JK_GRAND  37   /* Ending_Grand: jn_txt e o indice em fim_grand */
#define JK_GINGA  38   /* Event_OpenGinga: jn_txt e o indice em ginga_jine */
#define JK_WC     39   /* Status_Stress1_Day: jn_txt e o indice em io_wc */
#define JK_SURTO  40   /* ChipGet_Darkness_2: jn_txt e o indice em surto_jine */
#define JK_DA     41   /* ChipGet_Angel_6: jn_txt e o indice em da_jine */
#define JK_LIVRE  42   /* Event_Instead: o post que o jogador digitou */
#define JK_IDEON  43   /* Event_150mil/300mil/500mil: indice em ideon_jine */
#define JK_ADIEU  44   /* Save 0: jn_txt e o passo em ad_passo */
#define JK_EV2    45   /* ev2_: fala dela, indice em ev2_txt */
#define JK_EV2OP  46   /* ev2_: a opcao dele, indice em ev2_txt */
#define JK_EV2KB  47   /* ev2_: o que ele digitou, no anel ev2_kbtxt */
#define JK_EV2FMT 48   /* ev2_: fala dela com o {0}, no anel ev2_fmt */
#define JK_FOTO   50   /* a foto de uma fala dela: jn_txt e o indice em jf_foto */
#define JK_EV2SEP 49   /* ev2_: o rotulo (Jine_Label_*), indice em ev2_txt */
#define JK_KBTXT  35   /* a resposta livre do JINE006: o kb_buf */
#define JK_ZIKKA  34   /* Event_Hometown_JINE001: a volta da casa dos pais */
static const char *const fala_zikka =
    "thanks for coming to see my parents with me! a lot has happened since we "
    "moved in together but i think today was the best day ive ever had since "
    "and i hope youll continue to stick with ame and kangel!!";
/* INTERNET OVERDOSE. O DIA vai no indice: abaixo de IO_D29 e o dia 28
   (io_d4), de IO_D29 para cima e o dia 29 (io_d5). Sem isto, redesenhar a
   conversa depois da virada do dia tiraria as falas da tabela errada. */
#define JK_IO     30
#define JK_IOOP   31
#define IO_D29   100
#define JK_IOD1   32   /* a conversa do dia 25, e a resposta dela */
#define JK_IOD1OP 33

static const int TM_MAX[N_STATS] = { 0, 100, 120, 100 };
/* O teto do estresse e 100 ate ela estourar; ai o jogo o sobe para 120
   (UpdateStatusMaxToNumber) e a noite seguinte com o estresse la em cima e o
   Ending_Stressful. E por isso que o teto e variavel e nao esta no TM_MAX. */
static int stress_teto = 100;
/* O teto da afeicao: 100 ate o Scenario_jikka (dia 23), 120 depois. */
static int amor_teto = 100;
static int tm_teto(int i)
{
    return i == 1 ? stress_teto : i == 2 ? amor_teto : TM_MAX[i];
}

/* GraphManager.getTopic: depois do numero subir, o balao troca o delta por uma
   frase da faixa em que o status parou (Status_*00/20/40/60/80). */
static const char *const TM_TOPIC[N_STATS][5] = {
    { 0, 0, 0, 0, 0 },                                   /* Followers nao tem */
    { "Let's go let's go!", "I can keep going!", "I'm kind of tired...",
      "I hate this", "Please kill me" },                 /* Stress */
    { "Indifferent", "FWB", "Taken", "I like you", "I love you!" },
    { "Fine RN", "Shaky", "On the brink", "Trainwreck",
      "Self-destructing" },                              /* Mental Darkness */
};

static int tm_qdif[N_STATS];
static int tm_fila = 0;
static int live_clip = 0;
static int tw_drag0 = 0;


/* As opcoes do menu Internet, com os efeitos do CmdMaster. */
static const net_t NET_YT = { 1, 0, -4, 0, 0, "Video Streaming",
                              "Watch a movie or some anime online." };
static const net_t NET_EG = { 1, 0, 0, 1, -2, "Vanity Search",
                              "See what people are saying about KAngel." };
static const net_t NET_DE = { 2, 0, -8, 4, -10, "Dinder",
                              "De-stress on Dinder." };
/* Tweeter, na ordem do switch do CommandManager */
static const net_t NET_TW[5] = {
    { 1, 1,  2, 0, 0, "Daily Tweet",    "Post something normal." },
    { 1, 2,  5, 0, 0, "Business Tweet", "Advertise KAngel's streams a little." },
    { 1, 0, -4, 3, 0, "Vent on Main",   "Make a vent-y post." },
    { 1, 0, -8, 5, 0, "Bash Others",    "Talk shit on your private account." },
    { 1, 5,  2, 0, 0, "Muse",           "Muse on Tweeter." },
};
/* Forum anonimo, por faixa de escuridao */
static const net_t NET_2CH[3] = {
    { 1, 0,  2, 2, -2, "Search Opinions", "See what the anons are saying." },
    { 1, 0,  2, 4, -2, "Go Undercover",   "Go undercover as an anon." },
    { 1, 0, -2, 6, -2, "Stir Shit",       "Flame other people as an anon." },
};


/* Valor atual de cada status, na ordem em que o Task Manager os mostra. */
static int tm_now(int i)
{
    switch (i) {
    case 0:  return followers;
    case 1:  return stress;
    case 2:  return affection;
    default: return darkness;
    }
}

/* Uma rodada de ganhos entra na fila e so e revelada quando a area de trabalho
   aparece - o jogo conta os status com o jogador olhando, nao no escuro. */
static void tm_queue(const int dif[N_STATS])
{
    for (int i = 0; i < N_STATS; i++) tm_qdif[i] = dif[i];
    tm_fila = 1;
}

static void tm_flush(void)
{
    if (!tm_fila) return;
    tm_fila = 0;
    tm_n = 0;
    for (int i = 0; i < N_STATS; i++) {
        tm_dif[i] = tm_qdif[i];
        tm_old[i] = tm_now(i) - tm_dif[i];
        if (tm_dif[i]) tm_ord[tm_n++] = i;
        tm_qdif[i] = 0;
    }
    if (!tm_n) return;
    tm_t = 0;
    sfx(SND_RENEWAL);      /* StatusManager.DeltaToStatus: SE_renewal */
}

/* Apressa a revelacao: os numeros assentam e os baloes de fala sao pulados.
   Quem ja viu nao precisa esperar os quatro status um por um. */
static void tm_rush(void)
{
    if (tm_t < 0) return;
    for (int k = 0; k < tm_n; k++) tm_sound(tm_ord[k]);
    tm_t = TM_WAIT0 + (tm_n - 1) * TM_STEP + TM_BADGE + TM_COUNT;
    dirty = 1;
}

/* O painel do Task Manager, desenhado em cima da arte que ja vem no fundo da
   area de trabalho. dx/dy deslocam tudo, para o fim de live poder mostrar
   exatamente o mesmo painel no meio da tela. */
static void tm_panel(int dx, int dy)
{
    char buf[12];
    text_b(sub_gfx, dx + TM_X + 3, dy + 3, "Task Manager", C_PANEL);

    for (int i = 0; i < N_STATS; i++) {
        int y = stat_rows[i].y;
        // "Mental Darkness" nao cabe numa linha so
        if (i == 3) {
            text_b(sub_gfx, dx + TM_X + 30, dy + y - 4, "Mental", C_TEXT);
            text_b(sub_gfx, dx + TM_X + 30, dy + y + 5, "Darkness", C_TEXT);
        } else {
            text_b(sub_gfx, dx + TM_X + 30, dy + y, stat_rows[i].label, C_TEXT);
        }

        // Durante a revelacao o numero sobe do valor antigo ate o novo.
        int idade = tm_age(i);
        int v = tm_now(i);
        if (idade > -30000) {
            if (idade < TM_BADGE) v = tm_old[i];
            else if (idade < TM_BADGE + TM_COUNT)
                v = tm_old[i] + tm_dif[i] * (idade - TM_BADGE) / TM_COUNT;
        }

        // vermelho e tremendo quando bate no limite (GraphManager.NewValue)
        uint8_t cor = C_SEL;
        int tremor = 0;
        if ((i == 1 && v >= 80) || (i == 2 && (v == 0 || v >= amor_teto))) {
            cor = C_DOWN;
            tremor = ((t / 3) % 3) - 1;
        }

        utoa_r((unsigned)v, buf);
        int n = 0; while (buf[n]) n++;
        if (i == 0) {
            text_b(sub_gfx, dx + TM_X + 90 + tremor, dy + y, buf, cor);
        } else {
            text_b(sub_gfx, dx + BAR_X - 8 - n * FONT_W + tremor, dy + y, buf, cor);
            draw_bar(dx, dy, y, v, tm_teto(i));
        }

        // A fala da faixa aparece num balao rosa DEPOIS do numero assentar e sai
        // de cena alguns segundos depois (GraphManager troca o delta pelo topico).
        if (i && idade >= TM_BADGE + TM_COUNT &&
            idade < TM_BADGE + TM_COUNT + TM_FALA) {
            const char *tp = tm_topic(i, v);
            if (tp) {
                int nn = 0; while (tp[nn]) nn++;
                int bw = nn * FONT_W + 8;
                // Se o balao cabe no pedaco vazio da propria barra, e la que ele
                // fica. Se nao cabe, sobe para o vao acima da linha.
                int cheio = (v * BAR_W) / tm_teto(i);
                if (cheio > BAR_W) cheio = BAR_W;
                int bx, by;
                if (bw <= BAR_W - cheio - 2) {
                    bx = BAR_X + BAR_W - bw - 1;
                    by = y + 2;
                } else {
                    bx = 250 - bw;
                    if (bx < TM_X + 4) bx = TM_X + 4;
                    by = y - 15;
                }
                fill_b(sub_gfx, dx + bx, dy + by, bw, 13, C_SEL);
                for (int e = 0; e < 2; e++) {      /* cantinhos arredondados */
                    px(dx + bx + e, dy + by, C_PANELBG);
                    px(dx + bx + bw - 1 - e, dy + by, C_PANELBG);
                    px(dx + bx + e, dy + by + 12, C_PANELBG);
                    px(dx + bx + bw - 1 - e, dy + by + 12, C_PANELBG);
                }
                text_b(sub_gfx, dx + bx + 4, dy + by + 3, tp, C_PANELBG);
            }
        }

        // Balao com o delta. Some quando a fala entra: no jogo os dois nunca
        // aparecem juntos.
        if (idade >= 0 && idade < TM_BADGE + TM_COUNT && tm_dif[i]) {
            int d = tm_dif[i];
            char bd[8];
            bd[0] = d > 0 ? '+' : '-';
            utoa_r((unsigned)(d > 0 ? d : -d), bd + 1);
            int bn = 0; while (bd[bn]) bn++;
            // os 0,2 s iniciais embaralham os digitos (ScrambleMode.Numerals)
            if (idade < TM_BADGE)
                for (int j = 1; j < bn; j++) bd[j] = (char)('0' + rand() % 10);
            int bw = bn * FONT_W + 6;
            int bx = BAR_X + BAR_W - bw, by = y - 8;
            fill_b(sub_gfx, dx + bx, dy + by, bw, 11, d > 0 ? C_GOOD_BLUE : C_DOWN);
            text_b(sub_gfx, dx + bx + 3, dy + by + 2, bd, C_PANEL);
        }
    }
}

/* Fim de live: o mesmo chat, com metade do brilho, para o Task Manager ficar em
   evidencia. Duas cores bastam - o fundo claro da janela vira o tom escuro e o
   texto escuro vira o mais escuro ainda. */
static void result_dim(void)
{
    for (int i = 0; i < 256 * 192; i++) {
        uint16_t c = pal_bottom[tr_buf[i]];
        int lum = (c & 31) + ((c >> 5) & 31) + ((c >> 10) & 31);
        tr_buf[i] = (lum >= 48) ? C_DIMBG : C_DIMTX;
    }
    dt_pal = pal_bottom;
    dmaCopy(kk(pal_bottom), BG_PALETTE_SUB, 256 * 2);
}

/* A dose passou da recomendada? */
static int pill_is_od(void)
{
    return pl_dose > pill_rec[pl_sel] || pill_mod[pl_sel].time < 0;
}

/* Marca o primeiro destino de sono que existe no periodo de agora. */
static void sl_reset(void)
{
    for (int i = 0; i < N_SL; i++)
        if (sl_livre(i)) { sl_sel = i; return; }
}

/* Qual coluna o destino i ocupa entre os que existem agora. */
static int sl_col(int i)
{
    int c = 0;
    for (int j = 0; j < i; j++) if (sl_livre(j)) c++;
    return c;
}

/* O texto da ficha, na tela da Epiphany: mesma regra da tela de escolha. */
static void pk_texto2(int x, int y, const char *s, uint8_t cor)
{
    pk_texto(x, y, s, cor);
}

/* --- versoes que o log entregou numa edicao antiga ---------------------- */
static void draw_bar(int dx, int dy, int y, int v, int max)
{
    int filled = (v * BAR_W) / max;
    if (filled > BAR_W) filled = BAR_W;
    for (int i = 0; i < BAR_W; i++)
        for (int k = 0; k < BAR_H; k++)
            px(dx + BAR_X + i, dy + y + 2 + k, i < filled ? C_BAR : C_TRACK);
}

static void draw_stat_delta(int x, int y, const char *label, int old, int delta)
{
    char b[12];
    uint8_t col = (delta > 0) ? C_UP : C_DOWN;
    text_b(sub_gfx, x + 6, y, label, C_TEXT);

    // ngov3.StatusDiffComponent.SetData: delta/2 + 1 setas, no maximo 6. A
    // divisao inteira de C trunca para zero igual a de C#, entao -6 da 4.
    int n = (delta > 0) ? (delta / 2 + 1) : (-(delta / 2) + 1);
    if (n > 6) n = 6;
    for (int i = 0; i < n; i++)
        arrow_v(x + 92 + i * 6, y + 1, delta > 0, col);

    utoa_r((unsigned)old, b);
    int w = textw(b);
    text_b(sub_gfx, x + 88, y + 10, b, C_TEXT);
    arrow_r(x + 92 + w, y + 10, C_TEXT);
    int nv = old + delta;
    if (nv < 0) nv = 0;
    if (nv > 100) nv = 100;
    utoa_r((unsigned)nv, b);
    text_b(sub_gfx, x + 102 + w, y + 10, b, col);
}

static void live_set_clip(int clip, int loop)
{
    // Pedir o MESMO clipe de novo zerava live_af e a animacao recomecava: era
    // isso que fazia ela repetir o "Helloo!" no meio da transmissao.
    if (clip == CLIP_NONE || clip == live_clip) return;
    live_clip = clip;
    live_loop = loop;
    live_af = 0;
    live_ak = -1;
}

static int tw_lines(const char *m, int max)
{
    int n = 0;
    while (*m && n < max) {
        m += wrap_one(m, TW_COLS);
        while (*m == ' ') m++;
        n++;
    }
    return n ? n : 1;
}

/* ---------------------------------------------------------------------------
 * Segunda parte do suplemento: funcoes que o log so devolveu numa versao
 * antiga. Aqui elas estao na forma que o arquivo tinha no fim, remontadas a
 * partir dos patches que passaram por cima delas.
 * ------------------------------------------------------------------------- */

// A secao "Streaming Bonus" do StatusTooltip, na versao curta que cabe nas
// janelinhas: "Bonus: Gamer Girl 8 > 9".
static void bn_curta(int x, int y, const char *rot, int atual, int d)
{
    char b[12];
    text_b(sub_gfx, x, y, "Bonus:", C_SEL);
    x += textw("Bonus:") + 6;
    text_b(sub_gfx, x, y, rot, C_TEXT);
    x += textw(rot) + 6;
    utoa_r((unsigned)atual, b);
    text_b(sub_gfx, x, y, b, C_TEXT);
    x += textw(b) + 2;
    text_b(sub_gfx, x, y, ">", C_PANELED);
    utoa_r((unsigned)(atual + d), b);
    text_b(sub_gfx, x + FONT_W + 2, y, b, C_SEL);
}

static void draw_preview(void)
{
    const action_t *a = &actions[preview];
    int off = (slide < PV_SLIDE) ? (PV_SLIDE - slide) * (PV_W / PV_SLIDE) : 0;
    int x = PV_X + off;
    fill_b(sub_gfx, x, PV_Y, PV_W - off, PV_H, C_PANELBG);
    for (int i = 0; i < PV_H; i++) pxb(sub_gfx, x, PV_Y + i, C_PANELED);
    if (off) return;                    // durante a entrada, so a cortina

    int cols = (PV_W - 10) / FONT_W;

    // O Hang Out escolhe aqui dentro: os tres botoes em cima e, embaixo, o
    // efeito do que estiver marcado - o mesmo formato das outras acoes.
    if (preview == 1) {
        const int8_t *e = hg_ef(hg_sel);
        text_b(sub_gfx, PV_X + 6, PV_Y + 3, "Hang Out", C_TEXT);
        for (int i = 0; i < N_HG; i++) {
            int cx = hg_cx(i);
            if (i == hg_sel) {
                int bx = cx - HG_COL / 2 + 2, bw = HG_COL - 4;
                for (int j = 0; j < bw; j++) {
                    px(bx + j, HG_IY - 7, C_SEL);
                    px(bx + j, HG_IY + HANG_SZ + 4, C_SEL);
                }
                for (int j = -7; j <= HANG_SZ + 4; j++) {
                    px(bx, HG_IY + j, C_SEL);
                    px(bx + bw - 1, HG_IY + j, C_SEL);
                }
            }
            hg_icone(hg_ico(i), cx - HANG_SZ / 2, HG_IY);
            // Sem isto o "!" ficava so no atalho e o jogador tinha que tentar
            // as tres opcoes para descobrir qual delas rendia a ficha.
            static const uint8_t HG_JK[N_HG] = { JK_GAME, JK_ICHATUKU,
                                                 JK_MAKELOVE };
            if (chip_espera(HG_JK[i]))
                chip_marca(sub_gfx, cx + HANG_SZ / 2 - 2, HG_IY - 5);
        }
        int yh = HG_IY + HANG_SZ + 10;
        text_b(sub_gfx, PV_X + (PV_W - textw(hg_nome(hg_sel))) / 2, yh,
               hg_nome(hg_sel), C_SEL);
        text_wrap(PV_X + 6, yh + 11, cols,
                  (hg_sel == 2 && chapada && !lu_so_sexo)
                      ? "You're toxic, I'm slippin' under."
                      : HG_DESC[lu_so_sexo ? 2 : hg_sel], C_TEXT);

        // 18 px por linha e o minimo (o nome em cima, os numeros embaixo); com
        // 20 a linha do bonus nao cabia junto com os tres status do ***.
        int y2 = yh + 22;
        if (e[0]) { draw_stat_delta(PV_X, y2, "Stress",    stress,    e[0]); y2 += 18; }
        if (e[2]) { draw_stat_delta(PV_X, y2, "Affection", affection, e[2]); y2 += 18; }
        if (e[1]) { draw_stat_delta(PV_X, y2, "Darkness",  darkness,  e[1]); y2 += 18; }

        // Jogar sobe o Gamer Girl, que multiplica o seguidor do Letsplay; o
        // carinho e o *** sobem o Experience, do ASMR e do Sexy Stream.
        if (y2 + 8 <= PV_Y + PV_H - 22) {
            if (hg_sel == 0) bn_curta(PV_X + 6, y2, "Gamer Girl", bn_game, 1);
            else             bn_curta(PV_X + 6, y2, "Experience", bn_exp, 1);
        }

        int nh = daypart + e[3];
        const char *dh = (nh >= 3) ? "Tomorrow" : DAYPART[nh];
        int bh = PV_Y + PV_H - 22;
        text_b(sub_gfx, PV_X + 6, bh, DAYPART[daypart], C_TEXT);
        for (int i = 0; i < e[3]; i++) arrow_r(PV_X + 60 + i * 9, bh, C_TEXT);
        text_b(sub_gfx, PV_X + PV_W - 6 - textw(dh), bh, dh, C_TEXT);
        text_b(sub_gfx, PV_X + 6, bh + 11, "A  select      B  back", C_TEXT);
        return;
    }

    // Dormir: mesma janela do Hang Out, so que os botoes que nao existem no
    // periodo de agora nem aparecem.
    if (preview == 2) {
        const int8_t *e = SL_EF[sl_sel][daypart % 3];
        int n = sl_n(), col = PV_W / (n ? n : 1);
        text_b(sub_gfx, PV_X + 6, PV_Y + 3, "Sleep", C_TEXT);
        for (int i = 0; i < N_SL; i++) {
            if (!sl_livre(i)) continue;
            int cx = PV_X + col / 2 + sl_col(i) * col;
            if (i == sl_sel) {
                int bx = cx - col / 2 + 2, bw = col - 4;
                for (int j = 0; j < bw; j++) {
                    px(bx + j, HG_IY - 7, C_SEL);
                    px(bx + j, HG_IY + HANG_SZ + 4, C_SEL);
                }
                for (int j = -7; j <= HANG_SZ + 4; j++) {
                    px(bx, HG_IY + j, C_SEL);
                    px(bx + bw - 1, HG_IY + j, C_SEL);
                }
            }
            sl_icone(i, cx - HANG_SZ / 2, HG_IY);
            if (chip_espera(i == 2 ? JK_SLEEP_TOM : JK_SLEEP_DAY))
                chip_marca(sub_gfx, cx + HANG_SZ / 2 - 2, HG_IY - 5);
        }
        int yh = HG_IY + HANG_SZ + 10;
        text_b(sub_gfx, PV_X + (PV_W - textw(SL_NOME[sl_sel])) / 2, yh,
               SL_NOME[sl_sel], C_SEL);
        int y2 = yh + 11;
        y2 += text_wrap(PV_X + 6, y2, cols, SL_DESC[sl_sel], C_TEXT) * 9 + 6;
        draw_stat_delta(PV_X, y2, "Stress",   stress,   e[1]); y2 += 20;
        draw_stat_delta(PV_X, y2, "Darkness", darkness, e[2]);

        int nh = daypart + e[0];
        const char *dh = (nh >= 3) ? "Tomorrow" : DAYPART[nh];
        int bh = PV_Y + PV_H - 22;
        text_b(sub_gfx, PV_X + 6, bh, DAYPART[daypart], C_TEXT);
        for (int i = 0; i < e[0]; i++) arrow_r(PV_X + 60 + i * 9, bh, C_TEXT);
        text_b(sub_gfx, PV_X + PV_W - 6 - textw(dh), bh, dh, C_TEXT);
        text_b(sub_gfx, PV_X + 6, bh + 11, "A  select      B  back", C_TEXT);
        return;
    }

    text_b(sub_gfx, PV_X + 6, PV_Y + 4, a->label, C_TEXT);
    int y = PV_Y + 16;
    y += text_wrap(PV_X + 6, y, cols, a->desc, C_TEXT) * 9 + 5;

    char b[12];
    if (a->follower) {
        text_b(sub_gfx, PV_X + 6, y, "Followers", C_TEXT);
        utoa_r((unsigned)a->follower, b);
        text_b(sub_gfx, PV_X + 92, y, "+", C_SEL);
        text_b(sub_gfx, PV_X + 92 + FONT_W, y, b, C_SEL);
        y += 13;
    }
    if (a->stress) { draw_stat_delta(PV_X, y, "Stress",    stress,    a->stress); y += 23; }
    if (a->favor)  { draw_stat_delta(PV_X, y, "Affection", affection, a->favor);  y += 23; }
    if (a->yami)   { draw_stat_delta(PV_X, y, "Darkness",  darkness,  a->yami);   y += 23; }

    // custo de tempo
    int ny = daypart + a->time;
    const char *dst = (ny >= 3) ? "Tomorrow" : DAYPART[ny];
    int by = PV_Y + PV_H - 24;
    text_b(sub_gfx, PV_X + 6, by, DAYPART[daypart], C_TEXT);
    for (int i = 0; i < a->time; i++) arrow_r(PV_X + 60 + i * 9, by, C_TEXT);
    text_b(sub_gfx, PV_X + PV_W - 6 - textw(dst), by, dst, C_TEXT);
    text_b(sub_gfx, PV_X + 6, by + 11, "A  select      B  back", C_TEXT);
}

// A area de trabalho e montada em RAM e copiada para a VRAM depois do vblank:
// desenhar direto na tela deixava rastro nas notificacoes.
// A credencial digitada bate com a que ela mandou?
static int lg_certo(void)
{
    // DEBUG: "aaaa" tambem passa. Digitar a credencial inteira custa doze
    // toques em cada rodada de teste, e o teclado ja foi verificado a parte.
    if (lg_n == 4 && lg_buf[0] == 'a' && lg_buf[1] == 'a' &&
        lg_buf[2] == 'a' && lg_buf[3] == 'a') return 1;
    const char *q = LG_SENHA;
    int i = 0;
    for (; q[i]; i++) if (lg_buf[i] != q[i]) return 0;
    return lg_n == i;
}

static void draw_loginwin(void)
{
    dmaCopy(kk(pal_jn), BG_PALETTE_SUB, 256 * 2);
    memcpy(jn_buf, jine_bg, 256 * 192);

    // barra de titulo, igual a do JINE
    fill_b(jn_buf, 0, 0, 256, JN_BAR_H, C_PANEL);
    // So o filete de baixo: a linha branca em cima da barra nao existe em
    // janela nenhuma do jogo e ficava sobrando.
    for (int x = 0; x < 256; x++) pxb(jn_buf, x, JN_BAR_H - 1, C_SEL);
    text_b(jn_buf, 4, 2, "Account Login", C_BAR);
    if (!jn_topo && !jn_duplo) botao_x(jn_buf, XB_X, XB_Y, C_BAR);

    fill_b(jn_buf, 12, 14, 232, 56, C_PANELBG);
    for (int i = 0; i < 232; i++) {
        pxb(jn_buf, 12 + i, 14, C_PANELED);
        pxb(jn_buf, 12 + i, 69, C_PANELED);
    }
    for (int i = 0; i < 56; i++) {
        pxb(jn_buf, 12, 14 + i, C_PANELED);
        pxb(jn_buf, 243, 14 + i, C_PANELED);
    }

    // a foto de perfil dela, dobrada: 22 px sozinhos somem nesta tela
    const uint8_t *av = stamp_pix + SP_AVATAR * STAMP_SZ;
    for (int y = 0; y < AV_SZ; y++)
        for (int x = 0; x < AV_SZ; x++) {
            uint8_t v = av[y * STRIP_W + x];
            if (!v) continue;
            for (int dy = 0; dy < 2; dy++)
                for (int dx = 0; dx < 2; dx++)
                    pxb(jn_buf, 22 + x * 2 + dx, 20 + y * 2 + dy, v);
        }

    // o nome da conta, em destaque
    {
        text_b(jn_buf, 78, 30, "angelkawaii", C_TEXT);
        text_b(jn_buf, 78, 46, "stream account", C_PANELED);
    }

    // o campo, com o cursor piscando no fim do que foi digitado
    fill_b(jn_buf, 28, LG_FLD_Y, 200, 16, C_PANELBG);
    for (int i = 0; i < 200; i++) {
        pxb(jn_buf, 28 + i, LG_FLD_Y, C_PANELED);
        pxb(jn_buf, 28 + i, LG_FLD_Y + 15, C_PANELED);
    }
    for (int i = 0; i < 16; i++) {
        pxb(jn_buf, 28, LG_FLD_Y + i, C_PANELED);
        pxb(jn_buf, 227, LG_FLD_Y + i, C_PANELED);
    }
    text_b(jn_buf, 34, LG_FLD_Y + 4, lg_buf, C_TEXT);
    if ((t / 20) & 1)
        for (int i = 2; i < 12; i++)
            pxb(jn_buf, 34 + lg_n * FONT_W, LG_FLD_Y + i, C_TEXT);

    // o teclado
    for (int r = 0; r < 4; r++) {
        const char *fila = lg_rows[r];
        int y = LG_KY + r * (LG_KH + 2);
        for (int i = 0; fila[i]; i++) {
            int x = LG_ROW_X(r) + i * LG_KW;
            fill_b(jn_buf, x, y, LG_KW - 2, LG_KH, C_PANELBG);
            for (int j = 0; j < LG_KW - 2; j++) {
                pxb(jn_buf, x + j, y, C_PANELED);
                pxb(jn_buf, x + j, y + LG_KH - 1, C_PANELED);
            }
            for (int j = 0; j < LG_KH; j++) {
                pxb(jn_buf, x, y + j, C_PANELED);
                pxb(jn_buf, x + LG_KW - 3, y + j, C_PANELED);
            }
            char rot[2] = { fila[i], 0 };
            text_b(jn_buf, x + (LG_KW - 2 - FONT_W) / 2, y + 3, rot, C_TEXT);
        }
    }

    // o botao: so ganha o "!" quando a credencial bate, como no jogo
    {
        int ok = lg_certo();
        int bx = (256 - LG_BTN_W) / 2;
        fill_b(jn_buf, bx, LG_BTN_Y, LG_BTN_W, LG_BTN_H,
               ok ? C_SEL : C_PANELBG);
        for (int i = 0; i < LG_BTN_W; i++) {
            pxb(jn_buf, bx + i, LG_BTN_Y, C_PANELED);
            pxb(jn_buf, bx + i, LG_BTN_Y + LG_BTN_H - 1, C_PANELED);
        }
        for (int i = 0; i < LG_BTN_H; i++) {
            pxb(jn_buf, bx, LG_BTN_Y + i, C_PANELED);
            pxb(jn_buf, bx + LG_BTN_W - 1, LG_BTN_Y + i, C_PANELED);
        }
        const char *rot = ok ? "Login !" : "Login";
        int w = 0;
        for (const char *p = rot; *p; p++) w += FONT_W;
        text_b(jn_buf, bx + (LG_BTN_W - w) / 2, LG_BTN_Y + 6, rot,
               ok ? C_BAR : C_TEXT);
    }

    dmaCopy(jn_buf, sub_gfx, 256 * 192);
}

// As cores da janela do JINE. Tres telas usam agora: a conversa, a conversa na
// tela de cima e a janela de login.
static void jn_pal_load(void)
{
    memcpy(pal_jn, jine_pal, 256 * 2);
    pal_jn[C_PANELBG] = ARGB16(1, 21, 26, 30);
    pal_jn[C_PANELED] = ARGB16(1, 13, 19, 26);
    pal_jn[C_TRACK]   = ARGB16(1, 27, 24, 29);
    pal_jn[C_SEL]     = ARGB16(1, 30, 12, 22);
    pal_jn[C_TEXT]    = ARGB16(1, 6, 4, 12);
    pal_jn[C_PANEL]   = ARGB16(1, 29, 12, 21);   // barra rosa
    pal_jn[C_BAR]     = ARGB16(1, 31, 31, 31);
    pal_jn[C_OPCV]    = ARGB16(1, 7, 26, 11);    // verde das falas dele
    pal_jn[C_OPCB]    = ARGB16(1, 7, 26, 11);    // e o das respostas, que respira
    for (int e = 0; e < EMOJI_NCOL; e++)
        pal_jn[C_EMOJI0 + e] = emoji_rgb[e];
}

static void enter_loginwin(void)
{
    state = ST_LOGINWIN; t = 0; dirty = 1;
    sfx(SND_UI_CLICK);
    jn_pal_load();
    dmaCopy(kk(pal_jn), BG_PALETTE_SUB, 256 * 2);
}

// Que tecla o toque acertou? Devolve o caractere, 0 se nenhuma.
static char lg_tecla(int px, int py)
{
    for (int r = 0; r < 4; r++) {
        int y = LG_KY + r * (LG_KH + 2);
        if (py < y || py >= y + LG_KH) continue;
        const char *fila = lg_rows[r];
        for (int i = 0; fila[i]; i++) {
            int x = LG_ROW_X(r) + i * LG_KW;
            if (px >= x && px < x + LG_KW - 2) return fila[i];
        }
    }
    return 0;
}

/* A janela que leva ao GAME OVER (NotificationManager.osimai). Pequena, so na
   tela de baixo, e desenhada em qualquer buffer - o final do amor a poe por
   cima da conversa, o de ignorar por cima da area de trabalho. */
#define FDLG_X 20
#define FDLG_Y 62
#define FDLG_W 216
#define FDLG_H 68
#define FDLG_BW 60
#define FDLG_BX (FDLG_X + (FDLG_W - FDLG_BW) / 2)
#define FDLG_BY (FDLG_Y + FDLG_H - 22)
static void draw_fim_dlg(uint8_t *b)
{
    // As quatro cores da janela entram na paleta que estiver no ar, nos indices
    // que so ela usa. Com a tela escurecida elas ficam no brilho cheio e o
    // resto continua escuro.
    // A janela sai em buffers diferentes conforme o final, e cada um tem a
    // SUA paleta no ar: escrever sempre na da area de trabalho deixava a
    // janela preta no Labor is Evil, que roda com a paleta do JINE.
    uint16_t *pal = (b == jn_buf || b == jn_buf2) ? pal_jn
                  : (b == tw_buf) ? pal_tw
                  : (dt_pal ? dt_pal : pal_bottom);

    /* Os quatro indices nao podem ser nenhum dos que o desenho de baixo ja usa.
       Os fixos - 221 a 224 - caem DENTRO da faixa das fotos do Tweeter
       (80..226): abrindo a janela por cima de um post com foto, os pixels da
       foto que usavam esses indices trocavam de cor, e era aquela faixa
       embaralhada atras dela. Aqui eles sao escolhidos olhando o que esta na
       tela. Roda uma vez por final, entao a varredura nao pesa. */
    uint8_t fd_bg = FD_BG, fd_ed = FD_ED, fd_sel = FD_SEL, fd_tx = FD_TX;
    {
        uint8_t uso[256];
        memset(uso, 0, sizeof uso);
        // De 16 em 16 bits: ler a VRAM de byte em byte e legal, mas em palavra
        // e mais rapido e serve para os dois casos.
        const uint16_t *w = (const uint16_t *)b;
        for (int i = 0; i < 256 * 192 / 2; i++) {
            uint16_t v = w[i];
            uso[v & 0xFF] = 1;
            uso[v >> 8] = 1;
        }
        // A faixa 240..255 e da interface em toda paleta do port - o verde
        // do jogador, o texto, a barra. Que nenhum pixel dela esteja na tela
        // neste instante nao a torna livre: repintar um desses indices estraga
        // a cor para o resto da partida.
        for (int i = 240; i < 256; i++) uso[i] = 1;
        uint8_t esc[4] = { FD_BG, FD_ED, FD_SEL, FD_TX };
        int n = 0;
        for (int i = 255; i >= 1 && n < 4; i--)
            if (!uso[i]) esc[n++] = (uint8_t)i;
        fd_bg = esc[0]; fd_ed = esc[1]; fd_sel = esc[2]; fd_tx = esc[3];
    }
    pal[fd_bg]  = pal_bottom[C_PANELBG];
    pal[fd_ed]  = pal_bottom[C_PANELED];
    pal[fd_sel] = pal_bottom[C_SEL];
    pal[fd_tx]  = pal_bottom[C_TEXT];
    dmaCopy(kk(pal), BG_PALETTE_SUB, 256 * 2);
    if (jn_duplo && (b == jn_buf || b == jn_buf2))
        dmaCopy(kk(pal), BG_PALETTE, 256 * 2);

    fill_b(b, FDLG_X, FDLG_Y, FDLG_W, FDLG_H, fd_bg);
    for (int i = 0; i < FDLG_W; i++) {
        pxb(b, FDLG_X + i, FDLG_Y, fd_ed);
        pxb(b, FDLG_X + i, FDLG_Y + FDLG_H - 1, fd_ed);
    }
    for (int i = 0; i < FDLG_H; i++) {
        pxb(b, FDLG_X, FDLG_Y + i, fd_ed);
        pxb(b, FDLG_X + FDLG_W - 1, FDLG_Y + i, fd_ed);
    }
    fill_b(b, FDLG_X + 1, FDLG_Y + 1, FDLG_W - 2, 12, fd_sel);
    // A janela do fim e do sistema, nao da conversa: no jogo ela se chama
    // "the end".
    text_b(b, FDLG_X + 5, FDLG_Y + 3, "the end", fd_bg);
    if (fim_atual >= 0) {
        text_b(b, FDLG_X + 8, FDLG_Y + 22, FIM_RAZAO(fim_atual, 0), fd_tx);
        text_b(b, FDLG_X + 8, FDLG_Y + 32, FIM_RAZAO(fim_atual, 1), fd_tx);
    }
    fill_b(b, FDLG_BX, FDLG_BY, FDLG_BW, 16, fd_sel);
    for (int i = 0; i < FDLG_BW; i++) {
        pxb(b, FDLG_BX + i, FDLG_BY, fd_ed);
        pxb(b, FDLG_BX + i, FDLG_BY + 15, fd_ed);
    }
    // O "OK" sai na cor de fundo da propria janela, que ja esta escolhida.
    // EndingDialog: no Ideon o botao diz "Thank you".
    {
        const char *ok = fim_atual == FIM_IDEON ? "Thank you" : "OK";
        text_b(b, FDLG_BX + (FDLG_BW - textw(ok)) / 2, FDLG_BY + 4, ok, fd_bg);
    }
}

// A fonte do port tem um tamanho so, e a tela de GAME OVER precisa de tres
// alturas: o titulo, o nome do final e os creditos. Entao ela ganha escala.
static void text_esc(uint8_t *b, int x, int y, const char *t, uint8_t c, int e)
{
    for (int j = 0; t[j]; j++) {
        int gi = (unsigned char)t[j];
        if (gi < FONT_FIRST || gi > FONT_LAST) continue;
        const uint8_t *g = &font6x8[(gi - FONT_FIRST) * FONT_H];
        for (int r = 0; r < FONT_H; r++)
            for (int i = 0; i < FONT_W; i++)
                if (g[r] & (1 << i))
                    for (int dy = 0; dy < e; dy++)
                        for (int dx = 0; dx < e; dx++)
                            pxb(b, x + (j * FONT_W + i) * e + dx, y + r * e + dy, c);
    }
}

// O nome do final em corpo duplo, quebrado no espaco para caber nos 256 px.
// "Ground Control to Psychoelectric Angel" tem 38 caracteres: em corpo duplo
// seriam 456 px numa linha so.
static void nome_2x(uint8_t *b, int y, const char *t)
{
    const int COLS = 256 / (FONT_W * 2);      /* 21 caracteres por linha */
    char lin[32];
    int i = 0;
    while (t[i]) {
        int n = 0;
        while (t[i + n] && n < COLS) n++;
        if (t[i + n]) {                       /* nao acabou: quebra num espaco */
            int corte = n;
            while (corte > 0 && t[i + corte] != ' ') corte--;
            if (corte > 0) n = corte;
        }
        int k = 0;
        while (k < n) { lin[k] = t[i + k]; k++; }
        lin[k] = 0;
        text_esc(b, 8, y, lin, 1, 2);
        y += FONT_H * 2 + 2;
        i += n;
        while (t[i] == ' ') i++;
    }
}

// Ending_Healthy. Os tres posts de despedida, na linha do tempo: eles
// EMPILHAM, do mais velho embaixo para o mais novo em cima. Antes iam pela
// dupla do Poketter - uma tela inteira para cada frase de uma linha.
static const uint16_t HL_POST[3] = { TWP_KENJO1, TWP_KENJO2, TWP_KENJO3 };
static void hl_posta(int n)
{
    if (!tl_on) tl_abre(HL_POST, 0, 256, 0);
    ng_lista(n + 1);
}

static void hl_comeca(void)
{
    rot_on = 0;
    rot_atalhos = 0;
    n_toast = 0;
    fim_atual = FIM_HEALTHY;
    fim_dlg = 0;
    hl_on = 1; hl_p = 0; hl_t = 0;
    bgm_outra("bgm_endkenjo.raw");   /* BGM_ending_kenjo */
    tw_visto = 1;
    tw_drag = 0;
    tw_page = 0;
    tw_out = 0;
    state = ST_TWEET; t = 0;
    hl_posta(0);
}

// Avanca o clipe da webcam um quadro e mostra a chave que valer. Tres cenas
// usam isto: a viagem, o Flatline e o Catastrophe.
static void live_clip_passo(void)
{
    int nk = live_clip_nkeys(live_clip), want = -1, wf = 0;
    for (int i = 0; i < nk; i++) {
        int tk, fr;
        live_clip_key(live_clip, i, &tk, &fr);
        if (tk > live_af) break;
        want = i; wf = fr;
    }
    if (want >= 0 && want != live_ak) { live_ak = want; live_show_frame(wf); }
    if (++live_af >= live_clip_len(live_clip))
        live_af = live_clip_len(live_clip);
}

// Ela ja saiu: a cadeira vazia volta para a tela de cima. Sem isto a webcam
// repintava com a paleta que o Tweeter tinha deixado, e a Ame saia psicodelica.
static void live_cadeira_vazia(void)
{
    live_open();
    live_set_clip(CLIP_STREAM_AME_OUT_A, 0);
    live_af = live_clip_len(live_clip);
    live_ak = -1;
    live_clip_passo();
}

// A janela do Tweeter dizendo que a conta bloqueou o jogador.
static void bd_bloqueio(uint8_t *d, int quem)
{
    memcpy(d, tweet_bg, 256 * 192);
    const char *t = BD_BLOQ[quem];
    int n = 0; while (t[n]) n++;
    tw_str(d, (256 - n * FONT_W) / 2, 74, t, n, C_TEXT);
    tw_str(d, (256 - 21 * FONT_W) / 2, 110, "Unable to view twits.", 21,
           C_PANELED);
}

// Chuvisco: o PostEffect Noisy do original. Espalha pontos claros e escuros
// pelas duas telas, sem tocar em paleta nenhuma.
static void bd_ruido(void)
{
    for (int i = 0; i < 1400; i++) {
        int x = rand() % 256, y = rand() % 192;
        uint8_t c = (rand() & 1) ? C_TEXT : C_PANELBG;
        pxb(main_gfx, x, y, c);
        pxb(sub_gfx, rand() % 256, rand() % 192, c);
    }
}

// Ending_Bad. Os dois atos do original correm seguidos aqui: com os atalhos e a
// barra travados o jogador nao tem como fazer a noite chegar, entao esperar por
// ela deixaria a cena parada.
static void bd_comeca(void)
{
    rot_on = 0;
    rot_atalhos = 0;
    n_toast = 0;
    fim_atual = FIM_BAD;
    fim_dlg = 0;
    bd_on = 1; bd_f = 0; bd_fase = 0; bd_t = 0;
    // O go_avancar acabou de carregar a paleta da regua de dias na tela de
    // cima; sem devolver a da webcam, a Ame saia preta.
    anim_set(anim_i);
    anim_tick();
    state = ST_JINE; t = 0;
    jn_pal_load();
    dmaCopy(kk(pal_jn), BG_PALETTE_SUB, 256 * 2);
    jn_scroll = 0;
    draw_jine();
}

static void bd_tick(void)
{
    if (!bd_on || fim_dlg) return;
    bd_t++;
    switch (bd_fase) {
    case 0:                                   /* as falas */
        // Era um valor fixo: as falas longas passavam antes de dar tempo de ler.
        if (bd_t < jn_espera(fim_bad[bd_f]) && !jn_pula) return;
        bd_t = 0;
        if (bd_f == BD_ANTES) bgm_outra("bgm_eyami.raw");  /* BGM_event_yami */
        jn_add(0, JK_BAD, bd_f, 0, 0);
        sfx(SND_JINE_RECEIVE);
        jn_scroll = 0;
        draw_jine();
        if (++bd_f >= N_BAD) { bd_fase = 1; bd_t = 0; }
        return;

    case 1:                                   /* ela se levanta e sai */
        if (bd_t == 1) {
            live_open();
            live_set_clip(CLIP_STREAM_AME_OUT_A, 0);
            live_af = 0; live_ak = -1;
        }
        live_clip_passo();
        if (bd_t >= BD_SAIDA) {
            // a conversa fecha aqui, antes do Tweeter: e o que se ve jogando
            bd_fase = 2; bd_t = 0;
            live_cadeira_vazia();
            jn_add(0, JK_SEP, 5, 0, 0);   /* "Ame not found." */
            jn_scroll = 0;
            draw_jine();
        }
        return;

    case 2:                                   /* o Tweeter sobe depois */
        if (bd_t < BD_FIMT) return;
        bd_fase = 3; bd_t = 0;
        // a conta privada desabafa primeiro, a publica depois: e a ordem que o
        // Tweeter do port ja da sozinho (o de baixo entra antes). Sao dois
        // posts so - a linha do tempo nao pagaria por si aqui.
        tw_ov_a = TWP_BAD_A;
        tw_ov_k = TWP_BAD_K;
        tw_visto = 1; tw_drag = 0; tw_page = 0; tw_out = 0;
        tw_t = 0; tw_spin = 0;
        state = ST_TWEET; t = 0;
        tw_frame(1);
        return;

    case 3:                                   /* os dois posts no ar */
        tw_spin++;
        tw_t++;
        tw_frame(0);
        if (bd_t >= BD_BLOQT) { bd_fase = 4; bd_t = 0; }
        return;

    case 4:                                   /* o chuvisco */
        bd_ruido();
        if (bd_t >= BD_RUIDO) {
            bd_fase = 5; bd_t = 0;
            // as duas contas bloqueiam, uma em cada tela
            bd_bloqueio(tw_top, 0);
            bd_bloqueio(tw_buf, 1);
            tw_palette(pal_tw_top, -1);
            tw_palette(pal_tw, -1);
            tw_top_pend = 1;
            tw_pend = 1;
        }
        return;

    default:                                  /* e a janela */
        if (bd_t >= BD_DEPOIS && !fim_dlg) {
            fim_dlg = 1;
            draw_fim_dlg(sub_gfx);
        }
        return;
    }
}

static void enter_gameover(int qual);

// DieByNeedyEvent: ela atravessa a tela. A imagem ocupa as DUAS - a composicao
// em cima, o glitch descendo embaixo.
static void nd_mostra(void)
{
    // So agora a conversa larga as telas, e as camadas do surto saem com ela.
    if (nd_do_jine) { jn_duplo = 0; ky_surto = 0; ky_limpa(); nd_do_jine = 0; }
    dmaCopy(needy_cima, main_gfx, NEEDY_W * NEEDY_H);
    dmaCopy(needy_baixo, sub_gfx, NEEDY_W * NEEDY_H);
    memcpy(pal_needy, needy_pal, NEEDY_NCOR * 2);
    dmaCopy(kk(pal_needy), BG_PALETTE, 256 * 2);
    dmaCopy(kk(pal_needy), BG_PALETTE_SUB, 256 * 2);
}

// O tranco: os dois planos saem do lugar por alguns quadros. E o DOPunchPosition
// do original, que aqui e so rolagem - mais barato e o efeito e o mesmo.
/* Ending_Needy.DieByNeedyEvent: DORotate(0, 0, 2.4) com Ease.OutBounce em 1 s,
   junto com o SE_bugo. O modo 5 poe os dois BG de bitmap em rotacao/escala, e a
   matriz afim faz isso sem custo de CPU. */
/* O libnds gira o FUNDO no anti-horario, o que faz a imagem girar ao
   contrario. Medido no video, o original baixa o lado direito, entao aqui o
   angulo e negativo. */
#define TILT_GRAUS (-218)        /* 2,4 graus nas unidades do libnds */
#define TILT_DUR     60          /* 1 s */
static int tilt = 0;

/* Ease.OutBounce amostrado de 1/16 em 1/16, com o resto interpolado. A curva
   sobe, bate no 1, recua e bate de novo tres vezes - por isso a tabela nao e
   monotona. */
static const uint8_t BOUNCE[17] = {
    0, 8, 30, 68, 121, 189, 248, 215, 196, 193, 204, 231, 249, 240, 246, 253, 255
};

static void tilt_set(int ang)
{
    tilt = ang;
    if (bg_cima >= 0)
        bgSet(bg_cima, ang, 1 << 8, 1 << 8, 128 << 8, 96 << 8, 128 << 8, 96 << 8);
    if (bg_baixo >= 0)
        bgSet(bg_baixo, ang, 1 << 8, 1 << 8, 128 << 8, 96 << 8, 128 << 8, 96 << 8);
    bgUpdate();
}

// O angulo no quadro t da animacao de 1 s.
static void tilt_anima(int t)
{
    int p, k, f, a, b;
    if (t >= TILT_DUR) { tilt_set(TILT_GRAUS); return; }
    p = t * 16 * 256 / TILT_DUR;
    k = p >> 8; f = p & 255;
    a = BOUNCE[k]; b = BOUNCE[k + 1];
    tilt_set(TILT_GRAUS * (a + (b - a) * f / 256) / 256);
}

// A tela inteira indo para o vermelho, as duas paletas de uma vez.
/* O destino do vermelho e do glitch. Precisa ser estatico: o DMA do ARM9 nao le
   da pilha, que vive na DTCM - com um buffer local o dmaCopy escrevia zeros na
   paleta e a tela inteira saia preta em vez de vermelha. */
static uint16_t nd_pa[256], nd_pb[256];

/* O KyouizonEndAnimation (tools/mkneedyfx.py): quatro quadros de duas telas,
   lidos do cartao quando a tela comeca a tremer e soltos quando a imagem final
   entra. Sem memoria ou sem arquivo, a sequencia so nao aparece. */
#define NDFX_Q   (512 + 2 * 256 * 192)          /* paleta + duas telas */
static uint8_t *nd_fx;
static void nd_fx_le(void)
{
    if (nd_fx) return;
    FILE *f = fs_mount() ? fopen("needy_fx.dat", "rb") : NULL;
    if (!f) return;
    nd_fx = (uint8_t *)malloc(4 * NDFX_Q);
    if (nd_fx && (fseek(f, 8, SEEK_SET) != 0 || fread(nd_fx, 1, 4 * NDFX_Q, f) != 4 * NDFX_Q)) {
        free(nd_fx); nd_fx = NULL;
    }
    fclose(f);
}
static void nd_fx_quadro(int q)
{
    const uint8_t *b = nd_fx + q * NDFX_Q;
    dmaCopy(b + 512, main_gfx, 256 * 192);
    dmaCopy(b + 512 + 256 * 192, sub_gfx, 256 * 192);
    memcpy(nd_pa, b, 512);
    dmaCopy(nd_pa, BG_PALETTE, 256 * 2);
    dmaCopy(nd_pa, BG_PALETTE_SUB, 256 * 2);
}

static void nd_vermelho(int g)
{
    for (int i = 0; i < 256; i++) {
        uint16_t c = nd_pal0[i], d = nd_pal1[i];
        int r = c & 31, gg = (c >> 5) & 31, bb = (c >> 10) & 31;
        nd_pa[i] = ARGB16(1, r + (31 - r) * g / 255, gg * (255 - g) / 255,
                          bb * (255 - g) / 255);
        r = d & 31; gg = (d >> 5) & 31; bb = (d >> 10) & 31;
        nd_pb[i] = ARGB16(1, r + (31 - r) * g / 255, gg * (255 - g) / 255,
                          bb * (255 - g) / 255);
    }
    dmaCopy(nd_pa, BG_PALETTE, 256 * 2);
    dmaCopy(kk(nd_pb), BG_PALETTE_SUB, 256 * 2);
}

static void nd_treme(int forca)
{
    int dx = forca ? (rand() % (2 * forca + 1)) - forca : 0;
    int dy = forca ? (rand() % (2 * forca + 1)) - forca : 0;
    if (bg_cima >= 0) bgSetScroll(bg_cima, dx, dy);
    if (bg_baixo >= 0) bgSetScroll(bg_baixo, dx, dy);
    bgUpdate();
}

static void nd_comeca(void)
{
    rot_on = 0;
    rot_atalhos = 0;
    n_toast = 0;
    fim_atual = FIM_NEEDY;
    fim_dlg = 0;
    nd_on = 1; nd_fase = 0; nd_t = 0;
    if (fim_atual != FIM_NEEDY) nd_do_jine = 0;
    bgm_stop();                      /* AudioManager.StopAll */
    bgHide(veu_bg);
    // Vindo do surto, o que esta na tela e a conversa nas duas telas, e e sobre
    // ELA que o vermelho entra - no original nao ha area de trabalho nenhuma
    // entre o JINE e a facada. Vindo do dia 30 sem o surto, a area de trabalho
    // escurece e a webcam volta, como antes.
    if (!nd_do_jine) {
        escurecer_desktop();
        anim_set(anim_i);
        anim_tick();
    }
    state = ST_FIMNEEDY; t = 0;
}

static void nd_tick(void)
{
    if (!nd_on) return;
    nd_t++;
    // Vindo do surto, os 2,5 s de silencio do original ficavam com a tela
    // parada e pareciam trava. O efeito continua respirando ate a imagem.
    if (nd_do_jine && nd_fase <= 1) {
        ky_anim++;
        if ((nd_t & 3) == 0) { ky_efeito(); draw_jine(); }
    }
    switch (nd_fase) {
    case 0:                                    /* o silencio */
        if (nd_t >= ND_MUDO) { nd_fase = 1; nd_t = 0; sfx(SND_ZUGOZUGO); nd_fx_le(); }
        return;
    case 1:                                    /* a tela sacudindo */
        nd_treme(3);
        if (nd_t >= ND_TREME) {
            nd_fase = 2; nd_t = 0;
            nd_treme(0);
            // Guarda o que esta no ar: e daqui que saem o vermelho e o
            // glitch. As paletas vem das copias em RAM, nao da paleta de
            // video: lida de la ela voltava zerada e a transicao saia preta.
            // Em cima esta a webcam, embaixo a area de trabalho escurecida.
            if (nd_do_jine) {
                // Vindo do surto o que esta nas duas telas e a conversa: e da
                // paleta DELA que o vermelho tem de partir, nao da webcam.
                memcpy(nd_pal0, pal_jn, 256 * 2);
                memcpy(nd_pal1, pal_jn, 256 * 2);
            } else {
                memcpy(nd_pal0, ame_anims[anim_i].pal, 256 * 2);
                memcpy(nd_pal1, pal_dim, 256 * 2);
            }
            // As duas telas saem da VRAM pela CPU. O frame_ram() do quadro da
            // webcam devolvia um buffer vazio aqui e a tela de cima saia preta
            // durante o glitch, enquanto a de baixo rasgava certinho.
            memcpy(jn_buf, main_gfx, 256 * 192);
            memcpy(jn_buf2, sub_gfx, 256 * 192);
        }
        return;

    case 2:                                    /* a tela inteira vermelha */
        nd_vermelho(nd_t * 255 / ND_VERM);
        // O zubasi tocava so depois de a imagem entrar - um segundo e meio
        // atrasado em relacao ao que se ve. O golpe E a tela rasgando: o som
        // sai aqui, no quadro em que o vermelho vira glitch.
        if (nd_t >= ND_VERM) { nd_fase = 3; nd_t = 0; sfx(SND_ZUBASI); }
        return;

    case 3:                                    /* o KyouizonEndAnimation */
        // MEDIDO no video a 20 fps (tools/mkneedyfx.py): 0,15 s da mesa
        // clareada, e entao riscos, magenta com a silhueta, a rachadura e o
        // vidro branco - 0,05 / 0,05 / 0,10 / 0,05 s. Era um "rasgo de fita"
        // inventado de 0,5 s.
        if (nd_t == 1) {
            // As camadas do surto saem AGORA: por cima dos quadros elas lavavam
            // tudo com o zigue-zague do papel de parede (o nd_mostra, que as
            // desligava, so vem depois).
            if (nd_do_jine) { jn_duplo = 0; ky_surto = 0; ky_limpa(); nd_do_jine = 0; }
            memcpy(main_gfx, jn_buf, 256 * 192);
            memcpy(sub_gfx, jn_buf2, 256 * 192);
            for (int i = 0; i < 256; i++) {
                const uint16_t *s2[2] = { nd_pal0, nd_pal1 };
                uint16_t *d2[2] = { nd_pa, nd_pb };
                for (int k = 0; k < 2; k++) {
                    uint16_t c = s2[k][i];
                    int r = c & 31, g = (c >> 5) & 31, b = (c >> 10) & 31;
                    r += (31 - r) * 5 / 8; g += (31 - g) * 5 / 8; b += (31 - b) * 5 / 8;
                    d2[k][i] = (uint16_t)(0x8000 | (b << 10) | (g << 5) | r);
                }
            }
            dmaCopy(nd_pa, BG_PALETTE, 256 * 2);
            dmaCopy(nd_pb, BG_PALETTE_SUB, 256 * 2);
        }
        if (nd_fx) {
            if (nd_t == 10) nd_fx_quadro(0);
            if (nd_t == 13) nd_fx_quadro(1);
            if (nd_t == 16) nd_fx_quadro(2);
            if (nd_t == 22) nd_fx_quadro(3);
        }
        // A paleta vai de novo a CADA quadro: outra rotina a repoe no vblank
        // (visto no emulador - o quadro certo durava um instante e desbotava).
        dmaCopy(nd_pa, BG_PALETTE, 256 * 2);
        dmaCopy(nd_t < 10 ? nd_pb : nd_pa, BG_PALETTE_SUB, 256 * 2);
        if (nd_t >= 25) {
            nd_fase = 4; nd_t = 0; nd_mostra();
            free(nd_fx); nd_fx = NULL;
        }
        return;

    case 4:
        if (nd_t >= ND_IMG) { nd_fase = 5; nd_t = 0; }
        return;
    case 5:
        if (nd_t >= ND_FACA) { nd_fase = 6; nd_t = 0; sfx(SND_BUGO); }
        return;
    default:                                   /* a virada, e acabou */
        // A tela entorta e FICA torta: o GAME OVER deste final e todo torto.
        tilt_anima(nd_t);
        if (nd_t >= ND_BAQUE) {
            nd_on = 0;
            enter_gameover(FIM_NEEDY);
        }
        return;
    }
}

static void ky_vermelho(int fase);   /* definido junto do draw_jine */

// OnStartNeedyEnd: a janela do JINE deixa de ser janela. Ela vai para (0,0) e
// fica infechavel; aqui isso e a conversa ocupando as duas telas.
// O efeito do Ending_Needy, montado para o BG2 das duas engines. O DS ja mistura
// esse BG com o de baixo, entao o vermelho e as bandas passam POR CIMA da
// conversa sem apaga-la - e o que o shader do original faz.
static void ky_efeito(void)
{
    for (int metade = 0; metade < 2; metade++) {
        for (int y = 0; y < 192; y++) {
            uint8_t *d = ky_ov + y * 256;
            memcpy(d, ky_papel[y & 15], 256);
            int gy = y + metade * 192;
            int we = onda(gy + ky_anim / 5);
            int wd = onda(gy * 2 + 71 + ky_anim / 7);
            for (int x = 0; x < we; x++) d[x] = KY_PRETO;
            for (int x = 0; x < wd; x++) d[255 - x] = KY_PRETO;
        }
        dmaCopy(ky_ov, metade ? veu_gfx : band_gfx, 256 * 192);
    }
}

static void ky_toma_telas(void)
{
    jn_duplo = 1;
    ky_surto = 1;
    jn_scroll = 0;
    // 7/16 de camada sobre 9/16 do que ha embaixo. A 6/16 o vermelho escuro so
    // dessaturava; a 9/16 cobria demais e o texto ficava dificil de ler.
    REG_BLDALPHA     = (9 << 8) | 7;
    REG_BLDALPHA_SUB = (9 << 8) | 7;
    // O BG2 de cima esta escondido desde o fim da ultima live (a faixa da
    // legenda). Sem religa-lo o efeito so aparecia na tela de baixo.
    bgShow(2);
    ky_efeito();
    bgm_outra("bgm_kincho.raw");     /* BGM_event_kincho */
    draw_jine();
}

// Devolve as camadas ao que eram: a de cima e a legenda da live, a de baixo o
// veu dos atalhos, cada uma com a sua mistura.
static void ky_limpa(void)
{
    dmaCopy(kk(pal_jn), BG_PALETTE, 256 * 2);
    memset(ky_ov, 0, 256 * 192);
    dmaCopy(ky_ov, band_gfx, 256 * 192);
    dmaCopy(ky_ov, veu_gfx, 256 * 192);
    REG_BLDALPHA     = (4 << 8) | 12;
    REG_BLDALPHA_SUB = (6 << 8) | 10;
    bgHide(2);
}

static void ky_comeca(void)
{
    rot_on = 0;
    rot_atalhos = 0;
    n_toast = 0;
    fim_atual = FIM_NEEDY;
    fim_dlg = 0;
    ky_on = 1; ky_f = 0; ky_fase = 0; ky_t = 0; ky_peso = 0; ky_anim = 0;
    ky_vbl = vbl_count; ky_red = 0;
    ky_perg = -1; ky_q = 0; ky_dl = 0; jn_resv = 0; ky_surto = 0; ky_sfx = 0;
    ky_nseq = 0; ky_npre = ky_ipre = ky_foco = 0; kb_on = 0;
    if (primeiro_lugar >= 0) ky_seq[ky_nseq++] = 0;   /* FirstDate != None */
    ky_seq[ky_nseq++] = 1;
    if (nm_trauma >= 0) ky_seq[ky_nseq++] = 2;       /* Trauma != None */
    ky_monta_papel();
    jn_duplo = 0;
    anim_set(ANIM_CRISE);
    anim_tick();
    state = ST_JINE; t = 0;
    jn_pal_load();
    dmaCopy(kk(pal_jn), BG_PALETTE_SUB, 256 * 2);
    jn_scroll = 0;
    draw_jine();
}

static void nv_comeca(void);

static void ky_tick(void)
{
    if (!ky_on) return;
    // O relogio e o VBLANK, nao a volta do laco. Com o surto no ar cada volta
    // repinta o vermelho, a camada de ondas e as duas telas, e custa varios
    // quadros: contando voltas, a espera de uma fala longa passava de 7 s para
    // mais de 12 e a cena inteira arrastava.
    unsigned agora = vbl_count;
    int d = (int)(agora - ky_vbl);
    if (d < 1) d = 1;
    if (d > 20) d = 20;          /* um engasgo nao pode comer uma fala inteira */
    ky_vbl = agora;
    ky_t += d;
    ky_anim += d;
    // O vermelho sobe de a pouco e recua ao estourar, como o _shaderWeight.
    if (ky_fase >= 1) {
        // Sobe de a pouco e, chegando ao teto, recua um tanto - o
        // _shaderWeight do original, que soma 0,001 e tira 0,2 ao estourar.
        if (ky_fase == 1) { ky_peso += d; if (ky_peso > 255) ky_peso = 255; }
        else { ky_peso += 2 * d; if (ky_peso > 255) ky_peso -= 51; }
        // O redesenho continua contando VOLTAS: com o ky_t andando de tantos em
        // tantos quadros, o "& 3" caia em qualquer lugar e o efeito piscava.
        if ((++ky_red & 3) == 0) { ky_vermelho(ky_peso); ky_efeito(); draw_jine(); }
    }
    switch (ky_fase) {
    case 0:                                   /* as cinco primeiras falas */
        if (ky_t < ky_espera(fim_needy[ky_f])) return;
        ky_t = 0;
        jn_add(0, JK_NEEDY, ky_f, 0, 0);
        sfx(SND_JINE_RECEIVE);
        jn_scroll = 0;
        draw_jine();
        if (++ky_f >= KY_ANTES) { ky_fase = 1; ky_t = 0; ky_toma_telas(); }
        return;

    case 1:                                   /* o vermelho entrando */
        if (ky_t >= KY_RAMPA) { ky_fase = 2; ky_t = 0; }
        return;

    case 2:                                   /* mais duas falas */
        if (ky_t < ky_espera(fim_needy[ky_f])) return;
        ky_t = 0;
        jn_add(0, JK_NEEDY, ky_f, 0, 0);
        sfx(SND_HEARTBEAT);
        jn_scroll = 0;
        draw_jine();
        if (++ky_f >= 7) { ky_fase = 3; ky_t = 0; ky_q = 0; }
        return;

    case 3:                                   /* as tres perguntas */
        if (ky_perg >= 0) return;             /* esperando a resposta */
        {
        int pg = ky_seq[ky_q];
        if (ky_t < ky_espera(fim_needy[7 + pg])) return;
        ky_t = 0;
        jn_add(0, JK_NEEDY, 7 + pg, 0, 0);
        sfx(SND_JINE_RECEIVE);
        sfx(SND_HEARTBEAT);
        jn_scroll = 0;
        if (pg == 0) {
            ky_monta(0, primeiro_lugar == PRIM_ZIKKA ? 0 : primeiro_lugar, N_PLACE);
            if (primeiro_lugar == PRIM_ZIKKA) ky_certo = -1;
        } else if (pg == 1) {
            ky_monta(1, vezes_amor - 1, 5);
            if (vezes_amor <= 0) ky_certo = -1;
        } else {
            ky_monta(2, nm_trauma, 5);
        }
        }
        draw_jine();
        return;

    case 5:                                   /* GetNeedieList: o surto */
        if (ky_ipre < ky_npre) {
            if (ky_t < ky_pre[ky_ipre][1]) return;
            ky_t = 0;
            jn_add(0, JK_NEEDY, ky_pre[ky_ipre][0], 0, 0);
            ky_som();
            jn_scroll = 0;
            draw_jine();
            if (++ky_ipre >= ky_npre && ky_foco) ky_dl = N_NDL;  /* sem o spam */
            return;
        }
        if (ky_dl < N_NDL) {
            if (ky_t < NDL[ky_dl].espera) return;
            ky_t = 0;
            jn_add(0, JK_NEEDY, NDL[ky_dl].fala, 0, 0);
            ky_som();
            jn_scroll = 0;
            draw_jine();
            ky_dl++;
            return;
        }
        if (ky_t < KY_FIM) return;
        // A conversa NAO sai da tela: o vermelho e o glitch acontecem sobre
        // ela, e so a imagem da facada a substitui. O ky_limpa vai junto com a
        // imagem, la no nd_mostra.
        ky_on = 0;
        jn_resv = 0;
        nd_do_jine = 1;
        nd_comeca();
        return;

    case 6:                                   /* JINE006 e o teclado */
        if (ky_t < ky_espera(fim_needy[10])) return;
        ky_t = 0;
        jn_add(0, JK_NEEDY, 10, 0, 0);        /* "do you ACTUALLY like me?" */
        sfx(SND_JINE_RECEIVE);
        sfx(SND_HEARTBEAT);
        kb_qn = 0;
        kb_on = 1; kb_n = 0; kb_sh = 0; kb_buf[0] = 0;
        jn_resv = 384 - (KB_TOP - 6);
        ky_fase = 8;
        jn_scroll = 0;
        draw_jine();
        return;

    case 8:                                   /* esperando o Send */
        return;

    case 7:                                   /* Delay(3500) e o veredito */
        if (ky_t < 210) return;
        ky_t = 0;
        if (kb_passou()) { ky_fase = 4; ky_t = KY_FIM; }
        else { ky_fase = 5; ky_dl = 0; ky_npre = ky_ipre = ky_foco = 0; }
        return;

    default:                                  /* acabou: vive ou morre */
        if (ky_t < KY_FIM) return;
        // AliveRoute: o vermelho sai, a webcam volta e ela manda o JINE007.
        ky_on = 0;
        jn_duplo = 0;
        jn_resv = 0;
        ky_limpa();
        anim_randomize();           /* o rosto dela volta ao normal */
        memcpy(pal_jn, jine_pal, 256 * 2);
        jn_pal_load();
        dmaCopy(kk(pal_jn), BG_PALETTE_SUB, 256 * 2);
        jn_add(0, JK_NEEDY, 11, 0, 0);  /* "you know what to do right?" */
        sfx(SND_JINE_RECEIVE);
        jn_scroll = 0;
        draw_jine();
        nv_comeca();
        return;
    }
}

/* yearsPass(): a tela escurece e um contador de quatro digitos gira sem nunca
   fechar num numero - anos passam, nao se sabe quantos. As faixas horizontais
   deslizam por tras. Vai nas duas telas, com paleta propria. */
static void wk_anos(int f)
{
    // Vai pelo mesmo caminho da conversa em modo duplo: o copiador do vblank
    // entrega pixels E paleta nas duas telas. Entregando por fora, a tela de
    // baixo saia lavada de branco - os pixels certos, a cor de outro.
    // As mesmas tres cores da virada de dia: preto, o cinza dos tracinhos e o
    // branco do texto.
    pal_jn[1] = ARGB16(1,  0,  0,  0);
    pal_jn[2] = ARGB16(1, 13, 13, 15);
    pal_jn[3] = ARGB16(1, 30, 30, 31);
    // A mesma linguagem da virada de dia: fundo preto, "DAY" em corpo dobrado e
    // a regua de dias correndo. So que aqui o numero nunca fecha e a regua nao
    // para - sao anos, nao um dia.
    memset(jn_buf, 1, 256 * 192);
    memset(jn_buf2, 1, 256 * 192);
    {
        static const char ROLO[] = "0123456789??";
        char b[5];
        for (int i = 0; i < 4; i++)
            b[i] = ROLO[((f / (2 + i)) + i * 5) % 12];
        b[4] = 0;
        int tw = 8 * FONT_W * 2;
        text_s(jn_buf, 128 - tw / 2, TL_TITLE_Y, "DAY ", 3, 2);
        text_s(jn_buf, 128 - tw / 2 + 4 * FONT_W * 2, TL_TITLE_Y, b, 3, 2);
    }
    {   // a regua correndo, com os numeros ilegiveis de tao rapidos
        static const char ROLO[] = "0123456789??";
        int base = -((f * 5) % TL_SPACING);
        for (int d = 0; d < 12; d++) {
            int cx = base + d * TL_SPACING;
            if (cx < -24 || cx > 280) continue;
            char b[3];
            b[0] = ROLO[(f / 2 + d * 3) % 12];
            b[1] = ROLO[(f / 3 + d * 7) % 12];
            b[2] = 0;
            text_s(jn_buf, cx - 2 * FONT_W, TL_NUM_Y, b, 3, 2);
            for (int k = 0; k < 3; k++)
                for (int r = 0; r < 5; r++) {
                    int w = (r < 3) ? r + 1 : 5 - r;
                    for (int i = 0; i < w; i++)
                        pxb(jn_buf, cx + 6 + k * 10 + i, TL_NUM_Y + 22 + r, 2);
                }
        }
    }
    jn_pend = 1;
}

static void wk_comeca(void)
{
    rot_on = 0;
    rot_atalhos = 0;             /* SetShortcutState(false) */
    n_toast = 0;
    fim_atual = FIM_WORK;
    fim_dlg = 0;
    wk_on = 1; wk_fase = 0; wk_t = 0; wk_f = 0; wk_opc = -1;
    wk_pend = 0; wk_qpend = -1;
    jn_duplo = 0; jn_resv = 0;
    bgm_outra("bgm_emo.raw");    /* BGM_event_emo */
    anim_set(anim_i);
    anim_tick();
    state = ST_JINE; t = 0;
    jn_pal_load();
    dmaCopy(kk(pal_jn), BG_PALETTE_SUB, 256 * 2);
    jn_scroll = 0;
    draw_jine();
}

/* A fala dela entra em duas etapas, como no jogo: primeiro o balao de
   reticencias, e o texto so no lugar dele depois. */
static void wk_digita(void)
{
    jn_add(0, JK_DOTS, 0, 0, 0);
    jn_scroll = 0;
    draw_jine();
}

static void wk_fala(int i)
{
    int r = JN_ROWS - 1;
    if (jn_kind[r] == JK_DOTS) { jn_kind[r] = JK_WORK; jn_txt[r] = (int16_t)i; }
    else jn_add(0, JK_WORK, i, 0, 0);
    sfx(SND_JINE_RECEIVE);
    jn_scroll = 0;
    draw_jine();
}

// Uma rodada de tres respostas. `i` e a primeira delas em fim_work_op.
static void wk_pergunta(int i)
{
    wk_opc = i;
    jn_resv = jn_resv_opc(3);
    jn_scroll = 0;
    draw_jine();
}

static void wk_tick(void)
{
    if (!wk_on) return;
    wk_t++;
    switch (wk_fase) {
    case 0: {                                 /* as quatro primeiras falas */
        int espera = jn_espera(fim_work[wk_f]);
        if (jn_pula) espera = wk_t + 1;
        // Metade da espera com as reticencias no ar, metade depois da fala.
        if (wk_t == espera / 2) { wk_digita(); return; }
        if (wk_t < espera) return;
        wk_t = 0;
        wk_fala(wk_f);
        // O event_emo toca em loop do comeco ao fim: era eu que o parava.
        if (++wk_f >= 4) { wk_fase = 1; wk_t = 0; }
        return;
    }

    case 1:                                   /* os anos passando */
        if (wk_t == 1) jn_duplo = 1;   /* o copiador entrega as duas telas */
        wk_anos(wk_t);
        if (wk_t >= WK_ANOS) {
            // CleanAll + a janela reabrindo em (0,0): aqui, as duas telas.
            wk_fase = 2; wk_t = 0;
            for (int r = 0; r < JN_ROWS; r++) jn_kind[r] = JK_EMPTY;
            memcpy(pal_jn, jine_pal, 256 * 2);   /* desfaz as cores da rampa */
            jn_pal_load();
            dmaCopy(kk(pal_jn), BG_PALETTE_SUB, 256 * 2);
            jn_scroll = 0;
            draw_jine();
        }
        return;

    case 2:                                   /* a conversa reabre */
        if (wk_t < WK_ABRE) return;
        wk_t = 0; wk_fase = 3;
        wk_fala(4);                           /* im SO tired from work!!! */
        wk_qpend = 0;                         /* as respostas vem 2 s depois */
        return;

    case 3:                                   /* esperando a resposta */
    case 4:
    case 5:
    case 6:
        // A pergunta ja esta no ar; as respostas entram depois de um silencio,
        // surgindo aos poucos em vez de aparecerem de uma vez.
        if (wk_qpend >= 0) {
            if (wk_t < WK_OPC) return;
            wk_t = 0;
            wk_pergunta(wk_qpend);
            wk_qpend = -1;
            return;
        }
        if (!wk_pend) return;                 /* esperando o toque dele */
        // Depois do Labor is Evil ela some: a mensagem dele fica no ar sem
        // resposta por uns segundos antes de a proxima chegar.
        if (wk_t < WK_ESPERA) return;
        wk_t = 0; wk_pend = 0;
        if (wk_fase == 3) {
            wk_fase = 4;
            wk_fala(5);
            wk_qpend = 3;
        } else if (wk_fase == 4) {
            wk_fase = 5; wk_qpend = 6;
        } else if (wk_fase == 5) {
            wk_fase = 6; wk_qpend = 9;
        } else {
            wk_fase = 7;
            draw_jine();
        }
        return;

    case 7:                                   /* Ame not found. */
        if (wk_t < WK_RESP) return;
        wk_t = 0; wk_fase = 8;
        jn_add(0, JK_SEP, 5, 0, 0);           /* o mesmo separador do Bad */
        jn_scroll = 0;
        draw_jine();
        bgm_outra("bgm_endkenjo.raw");           /* BGM_ending_kenjo */
        return;

    default:                                  /* e a janela do fim */
        if (wk_t >= WK_FIM && !fim_dlg) {
            fim_dlg = 1;
            draw_fim_dlg(jn_buf2);
            jn_pend = 1;
        }
        return;
    }
}

// Ending_Ntr: a live que o final impoe. O jogador nao escolhe a ficha nem le
// comentario nenhum - o isUncontrollable do original vira o nt_on aqui.
static void nt_comeca(void)
{
    rot_on = 0;
    rot_atalhos = 0;             /* SetShortcutState(false) */
    n_toast = 0;
    fim_atual = FIM_NTR;
    fim_dlg = 0;
    nt_on = 1; nt_fase = 0; nt_t = 0;
    // Quem indexa o roteiro e o scr_live, nao o live_sel: este e so a ficha
    // escolhida. Setando so ele, a cena rodava a live do Dia 0.
    live_sel = scr_live = LIVE_NTR;
    enter_live();
    bgm_outra("bgm_endkenjo.raw");  /* BGM_ending_kenjo, depois do enter_live */
}

// Ending_Ntr_AfterHaishin: acabada a live, o post sobe sozinho - sem passar
// pelo Task Manager, que este final nao tem.
static void nt_pos_live(void)
{
    nt_fase = 1; nt_t = 0;
    // Quem apaga a faixa da legenda e o end_live, que esta cena pula: sem isto
    // a ultima legenda da live ficava no ar ate a BIOS.
    clear_b(band_gfx, 0);
    bgHide(2);
    tw_ov_k = TWP_NTR_K;         /* so a conta aberta posta */
    tw_visto = 1; tw_drag = 0; tw_page = 0; tw_out = 0;
    tw_t = 0; tw_spin = 0;
    bgm_stop();
    state = ST_TWEET; t = 0;
    tw_frame(1);
}

static void nt_tick(void)
{
    if (!nt_on || nt_fase == 0) return;
    nt_t++;
    tw_spin++;
    tw_t++;
    tw_frame(0);
    if (nt_t >= NT_DLG && !fim_dlg) {
        fim_dlg = 1;
        // A janela vai direto na tela, mas quem esta no ar e a paleta do
        // Tweeter: sem isto o draw_fim_dlg copiava a da area de trabalho por
        // cima e a foto do post virava lixo colorido.
        dt_pal = pal_tw;
        draw_fim_dlg(sub_gfx);
    }
}

/* Event_LongLine (dia 15): a carta do trauma. Com amor e escuridao ambos em 60
   ou mais ela manda uma das cinco, sorteada, e e ESSA que a pergunta do Utopian
   Parody cobra no dia 30. Sem ela o final sai na variacao curta, sem pergunta.

   A carta e longa - de 527 a 976 caracteres - e vem quebrada em paragrafos, um
   por mensagem. No ritmo do original (120 ms por caractere) a maior leva quase
   dois minutos; o toque mantido adianta, como o DelaySkippable de la. */
static int ll_on = 0, ll_pend = 0, ll_f = 0, ll_fim = 0;
static unsigned ll_vbl = 0;

static void ll_comeca(void)
{
    nm_trauma = rand() % 5;          /* Random.Range(0, 5) */
    ll_on = 1;
    ll_f = carta_ini[nm_trauma];
    ll_fim = carta_ini[nm_trauma + 1];
    ll_vbl = vbl_count;
    state = ST_JINE; t = 0;
    jn_pal_load();
    dmaCopy(kk(pal_jn), BG_PALETTE_SUB, 256 * 2);
    jn_scroll = 0;
    draw_jine();
}

/* Event_MV_koukai: o lancamento do videoclipe, no dia 29. Separador, tres
   falas e o post - nenhuma escolha, e por isso ele nao cabe na tabela de
   eventos. */
static int mvk_pend = 0, mvk_on = 0, mvk_f = 0;
/* Action_OdekakeZikka: a saida do dia 24. zk_falou = o Scenario_jikka ja
   saiu nesta partida. */
static int zk_pend = 0, zk_on = 0, zk_falou = 0;
/* Galactic Express. gx_fase: 0 a viagem, 1 a live, 2 o osimai. */
static int gx_on = 0, gx_fase = 0;
static int gx_aberto = 0;        /* isOpenGinga: a historia do trem ja foi contada */
static int gx_ok = 0;            /* o ginga.dat ja esta na VRAM */
/* DARK ANGEL: a ficha 6, as mensagens dela e o final. */
static int da_chip = 0, da_msg = -1, da_fim_pend = 0, da_on = 0, da_fase = 0;
static unsigned da_vbl = 0;
static int gx_conta = 0;         /* a historia vai depois do separador */
#define T_KAIDAN 4               /* AlphaType.Kaidan: o Netlore */
// Odekake.Awake: a estacao so aparece com a Ame chapada hoje e o Netlore 5
// ja transmitido.
static int gx_estacao(void)
{
    return chapada && chip_used[T_KAIDAN] >= 5 && fim_atual < 0;
}
// Os lugares do mapa, com a estacao no fim quando ela esta la.
static int pl_n(void) { return N_PLACE + (gx_estacao() ? 1 : 0); }
static const place_t *pl_de(int i)
{
    return i >= N_PLACE ? &pl_ginga : &places[i];
}
static const place_t PL_ZIKKA = { 0, 0, -10, 6, 0, 2, -1,
                                  "Ame's Parents'", "Let's visit Ame's parents." };
static unsigned mvk_vbl = 0;
static int mv_gravou = 0;        /* isShurokued */

static void mvk_comeca(void)
{
    mvk_on = 1; mvk_f = 0; mvk_vbl = vbl_count;
    jn_add(0, JK_SEP, 0, 0, 0);      /* Jine_Label_days */
    state = ST_JINE; t = 0;
    // Sem estas duas a tela de baixo entrava PRETA: a paleta do JINE nao e a
    // da area de trabalho, e quem a carrega e o jn_pal_load. O ll_ e o gd_ ja
    // faziam; eu tinha esquecido.
    jn_pal_load();
    dmaCopy(kk(pal_jn), BG_PALETTE_SUB, 256 * 2);
    jn_scroll = 0;
    draw_jine();
}

static void enter_trip(void);
static void zk_tick(void)
{
    if (!zk_pend || state != ST_DESKTOP || fim_atual >= 0 || fim_pend >= 0)
        return;
    zk_pend = 0;
    zk_on = 1;
    time_pend = 0;               /* a saida e que faz o tempo andar */
    preview = -1;                /* o painel do sono nao fica por baixo */
    dirty = 1;
    bgm_outra("bgm_emo.raw");    /* Action_OdekakeZikka */
    enter_trip();
}

static void mvk_tick(void)
{
    // ESPERA a regua de virada de dia sair. O go_avancar poe o ST_TIMELINE e
    // troca a paleta da tela de CIMA para a dela; abrir o JINE por cima disso
    // deixava a arte dela pintada com a paleta da regua - preta, com a
    // silhueta aparecendo. Quem repoe a paleta e a saida do ST_TIMELINE.
    if (mvk_pend && state != ST_TIMELINE) { mvk_pend = 0; mvk_comeca(); return; }
    if (!mvk_on || fim_atual >= 0) return;
    if ((int)(vbl_count - mvk_vbl) < jn_espera(mv_jine[mvk_f]) && !jn_pula)
        return;
    mvk_vbl = vbl_count;
    jn_add(0, JK_MVJINE, mvk_f, 0, 0);
    sfx(SND_JINE_RECEIVE);
    jn_scroll = 0;
    draw_jine();
    if (++mvk_f >= N_MVJINE) {
        mvk_on = 0;
        // AddTweet(TweetType.Event_PV_toukou): o post com a miniatura.
        tw_out = tw_grupo(TWP_MV, 1);
        enter_tweet();
    }
}

static int bm_t = -1;            /* Scenario_trauma_bimyou: quadros desde a carta */
static void ll_tick(void)
{
    // Scenario_trauma_bimyou: a carta acabou; SLOW e o Poketter abre com os
    // dois posts da conta privada.
    if (bm_t >= 0 && ++bm_t >= 264 && (state == ST_DESKTOP || state == ST_JINE) &&
        !ev_on && !ev2_on && fim_atual < 0) {
        bm_t = -1;
        tw_dia[TWP_TRAUMA] = (uint8_t)day;     /* o primeiro ja saiu */
        tw_out = TWP_TRAUMA + 2;               /* e o segundo abre a janela */
        enter_tweet();
        return;
    }
    // A abertura espera um quadro: o go_avancar ainda escreve o separador de
    // periodo e chama o jn_recv depois do gancho, e abrir a conversa no meio
    // disso embaralhava a ordem das falas.
    // Mesmo motivo do mvk_tick: a regua de virada de dia tem de sair antes,
    // senao a tela de cima fica com a paleta dela.
    if (ll_pend && state != ST_TIMELINE) { ll_pend = 0; ll_comeca(); return; }
    if (!ll_on || fim_atual >= 0) return;
    if ((int)(vbl_count - ll_vbl) < jn_espera(fim_carta[ll_f]) && !jn_pula)
        return;
    ll_vbl = vbl_count;
    jn_add(0, JK_CARTA, ll_f, 0, 0);
    sfx(SND_JINE_RECEIVE);
    jn_scroll = 0;
    draw_jine();
    if (++ll_f >= ll_fim) {
        ll_on = 0;
        bgm_outra("bgm_kincho.raw");     /* Scenario_trauma_bimyou */
        bgm_cena = 1;
        bm_t = 0;
    }
}

/* ChipGet_Imbouron_6: a iluminacao. Dez falas; na sexta o Kakusei sobe de 0.2
   para 1 e a tela inteira desbota - dali em diante ela nao volta. No fim o post
   da conta aberta e o isGedatsu, que arma o final. */
#define GD_LAVA   5              /* a fala em que o Kakusei vai a peso 1 */
static int gd_pend = 0, gd_on = 0, gd_f = 0;
static unsigned gd_vbl = 0;

static void gd_comeca(void)
{
    gd_on = 1; gd_f = 0; gd_vbl = vbl_count;
    jn_add(0, JK_SEP, 6, 0, 0);      /* Jine_Label_Awake: "Wake up" */
    state = ST_JINE; t = 0;
    jn_pal_load();
    dmaCopy(kk(pal_jn), BG_PALETTE_SUB, 256 * 2);
    jn_scroll = 0;
    draw_jine();
}

static void gd_tick(void)
{
    // Mesma espera de um quadro do Event_LongLine: o gancho vem de dentro do
    // fim da acao, e abrir a conversa ali embaralhava a ordem das falas.
    if (!gd_on) return;
    if ((int)(vbl_count - gd_vbl) < jn_espera(fim_gedatsu[gd_f]) && !jn_pula)
        return;
    gd_vbl = vbl_count;
    jn_add(0, JK_GEDAT, gd_f, 0, 0);
    sfx(SND_JINE_RECEIVE);
    jn_scroll = 0;
    if (++gd_f == GD_LAVA) {
        // PostEffectManager.SetShader(Kakusei) + SetShaderWeight(1f). No jogo
        // ele entra em 0.2, espera um FAST e vai a 1; aqui a lavagem e uma so.
        gedatsu = kakusei = 1;
        jn_pal_load();
        dmaCopy(kk(pal_jn), BG_PALETTE_SUB, 256 * 2);
        // A de CIMA tambem: ela so troca de paleta quando o humor muda, entao
        // sem isto a webcam ficava com a cor de antes ate a proxima acao.
        dmaCopy(kk(pal_top), BG_PALETTE, 256 * 2);
        sfx(SND_TETEHEN);
    }
    draw_jine();
    if (gd_f >= N_GEDATSU) {
        gd_on = 0;
        // AddQueueWithKusoreps(Scenario_gedatsu_Tweet001) e entao
        // NewWindow(AppType.Result) + shootTweetAll: o post sobe na hora, nao
        // na proxima virada de tempo. E o ultimo antes de a transmissao
        // seguinte virar o final.
        // So a conta aberta postou: no port o post solitario vai EMBAIXO e a
        // tela de cima fica com a webcam. Deixando a dupla como esta na tabela,
        // o lado de baixo ficava na rodinha de carregar para sempre - o
        // tw_frame so sabe tratar o caso simetrico.
        tw_ov_k = TW_SO_URA;
        tw_ov_a = tw_pairs[TWP_GEDATSU].k;
        tw_out = 0;
        enter_tweet();
        tw_t = 0; tw_spin = 0;
        tw_frame(1);
    }
}

/* --- Ending_Kyouso (Welcome To My Religion) -----------------------------
   Com o isGedatsu ligado o atalho de transmissao deixa de abrir a escolha de
   ficha e chama o Action_HaishinStart direto; a Live.SetScenario entao devolve
   o Ending_kyouso_haishin, a maior live do jogo. */
#define KG_ESPERA  132           /* Constants.MIDDLE antes da figura */
#define KG_FIG     264           /* Constants.SLOW com ela na tela */
#define KG_LER    1320           /* DelaySkippable(SLOW * 5) ate a cartela */
#define KG_TOPO    12            /* a barra de titulo, na tela de cima */
#define KG_C_BAR  201            /* a figura usa 1..200; estes tres sobram */
#define KG_C_ED   202
#define KG_C_TX   203
static int kg_on = 0, kg_fase = 0;
static unsigned kg_vbl = 0;
static uint16_t pal_kg[256];

static void kg_comeca(void)
{
    fim_atual = FIM_KYOUSO;
    fim_dlg = 0;
    kg_on = 1; kg_fase = 0; kg_vbl = vbl_count;
    rot_on = 0;
    rot_atalhos = 0;             /* SetShortcutState(false) */
    n_toast = 0;
    preview = -1;
    // Quem indexa o roteiro e o scr_live, nao o live_sel.
    live_sel = scr_live = LIVE_KYOUSO;
    // O Action_HaishinStart e o mesmo de sempre: a transformacao vem antes da
    // live tambem aqui. Quem poe a faixa do final e o fim dela - a
    // BankAnimation toca a bank.raw por cima de qualquer coisa que se ponha
    // agora.
    enter_bank();
}

/* --- (Un)Happy End World ------------------------------------------------ */
static void tw_str(uint8_t *d, int x, int y, const char *t, int n, uint8_t c);
static void hp_noite(void);
static void hp_pos_live(void);
static void hp_ura_abre(void);
static int hp_toca_caixa(void);
static void ura_toque(int k);
static void ura_desenha(void);

#define HP_JINE   180            /* o JINE001 chega 3 s depois do post */
#define HP_NOTIF  420            /* e a notificacao, 4 s depois dele */
#define URA_PASSO 132            /* DOFade(1, 2.2f) e os Delay(MIDDLE) */
/* As cores da janela, acima das 199 do ura.dat. */
#define U_CARD  200
#define U_EDGE  201
#define U_TEXT  202
#define U_NAME  203
#define U_BTN   204
#define U_BTNE  205
#define U_HL    206              /* a dica sobre a conta do Abyss */
#define U_FADE  207              /* o post que esta entrando */
#define U_FADEN 208
#define U_BAR   209
#define U_BARTX 210
#define U_LINE  211
#define URA_IC  18
#define URA_CX  8                /* o cartao */
#define URA_CY  26
#define URA_CW  240
#define URA_CH  162

static void hp_comeca(void)
{
    rot_on = 0;
    rot_atalhos = 0;             /* SetShortcutState(false) */
    n_toast = 0;
    fim_atual = FIM_HAPPY;
    fim_dlg = 0;
    hp_on = 1; hp_fase = 0; hp_f = 0; hp_t = 0; hp_opc = -1; hp_caixa = 0;
    jn_duplo = 0; jn_resv = 0;
    bgm_outra("bgm_happy.raw");  /* BGM_event_happy */
    anim_set(anim_i);
    anim_tick();
    state = ST_JINE; t = 0;
    jn_pal_load();
    dmaCopy(kk(pal_jn), BG_PALETTE_SUB, 256 * 2);
    jn_scroll = 0;
    draw_jine();
}

// AddMaturoNotifier: o toque no "..." poe o DayPart em 3 - e a live.
static void hp_noite(void)
{
    hp_opc = -1; jn_resv = 0;
    daypart = 2;
    jn_add(0, JK_SEP, 1 + (daypart % 3), 0, 0);
    hp_fase = 2;
    preview = -1;
    // Ending_Happy: com o (Un)Happy ja visto o jogo testa a internet
    // (GetRequestAsync em weibo.com); sem ela e o GoNetshut. No DS, o "tirar o
    // cabo" e o Disconnected do Control Panel.
    if ((endings & (1 << FIM_HAPPY)) && !cp_net) { ns_comeca(); return; }
    // GoHappy: nowEnding = Ending_Happy e o Action_HaishinStart de sempre - a
    // transformacao vem antes, e o roteiro e o Haishin_Happyend.
    live_sel = scr_live = LIVE_HAPPY;
    enter_bank();
}

// Ending_Happy_AfterHaishin: a live fecha e o Poketter abre maximizado com a
// agenda da semana.
static void hp_pos_live(void)
{
    hp_fase = 3; hp_t = 0; hp_caixa = 0;
    clear_b(band_gfx, 0);
    bgHide(2);
    // A agenda da semana: a dupla dela e so da conta aberta. O tw_ov_k e
    // indice de POST, nao de dupla - por isso vai pela pagina.
    tw_ov_k = tw_ov_a = -1;
    tw_visto = 1; tw_drag = 0; tw_page = TWP_HAPPY; tw_out = 0;
    tw_t = 0; tw_spin = 0;
    state = ST_TWEET; t = 0;
    tw_frame(1);
    // Embaixo, o JINE: e nele que ela manda o JINE001. O post da agenda e so
    // da conta aberta, e a de baixo ficaria na rodinha.
    tw_pend = 0;
    jn_duplo = 0;
    jn_pal_load();
    dmaCopy(kk(pal_jn), BG_PALETTE_SUB, 256 * 2);
    jn_scroll = 0;
    draw_jine();
}

// Uma caixa de notificacao no pe da tela de baixo, por cima do Poketter.
#define HP_CX 8
#define HP_CY 150
#define HP_CW 240
#define HP_CH 34
static void hp_desenha_caixa_em(uint8_t *d);
static void hp_desenha_caixa(void) { hp_desenha_caixa_em(sub_gfx); }
static void hp_desenha_caixa_em(uint8_t *sub_gfx)
{
    const char *tit = hp_caixa == 1 ? "JINE" : "Social Media";
    const char *m = hp_caixa == 1 ? fim_happy[N_HAPPY - 1] : hp_ura_novo;
    fill_b(sub_gfx, HP_CX, HP_CY, HP_CW, HP_CH, C_PANELBG);
    for (int i = 0; i < HP_CW; i++) {
        pxb(sub_gfx, HP_CX + i, HP_CY, C_PANELED);
        pxb(sub_gfx, HP_CX + i, HP_CY + HP_CH - 1, C_PANELED);
    }
    for (int j = 0; j < HP_CH; j++) {
        pxb(sub_gfx, HP_CX, HP_CY + j, C_PANELED);
        pxb(sub_gfx, HP_CX + HP_CW - 1, HP_CY + j, C_PANELED);
    }
    fill_b(sub_gfx, HP_CX + 1, HP_CY + 1, HP_CW - 2, 10, C_PANELED);
    text_b(sub_gfx, HP_CX + 4, HP_CY + 2, tit, C_PANELBG);
    for (int l = 0, y = HP_CY + 13; l < 2 && *m; l++, y += 9) {
        int w = wrap_one(m, 38);
        tw_str(sub_gfx, HP_CX + 5, y, m, w, C_TEXT);
        m += w; while (*m == ' ') m++;
    }
}

static int hp_toca_caixa(void)
{
    touchPosition tp;
    touchRead(&tp);
    return tp.px >= HP_CX && tp.px < HP_CX + HP_CW &&
           tp.py >= HP_CY && tp.py < HP_CY + HP_CH;
}

static void hp_tick(void)
{
    if (!hp_on) return;
    hp_t++;
    if (hp_fase == 0) {                       /* as seis falas */
        int espera = jn_espera(fim_happy[hp_f]);
        if (hp_t < espera && !jn_pula) return;
        hp_t = 0;
        jn_add(0, JK_HAPPY, hp_f, 0, 0);
        sfx(SND_JINE_RECEIVE);
        jn_scroll = 0;
        if (++hp_f >= HAPPY_NOITE) {
            hp_fase = 1;
            hp_opc = 0;                       /* o "..." */
            jn_resv = jn_resv_opc(1);
        }
        draw_jine();
        return;
    }
    if (hp_fase == 3) {                       /* o Poketter, o JINE, a notificacao */
        tw_spin++;
        tw_t++;
        tw_frame(0);
        tw_pend = 0;                  /* a tela de baixo e do JINE */
        if (hp_t == HP_JINE) {
            jn_add(0, JK_HAPPY, N_HAPPY - 1, 0, 0);
            sfx(SND_JINE_RECEIVE);
            jn_scroll = 0;
            draw_jine();
        }
        if (hp_t == HP_NOTIF) {
            sfx(SND_NOTIFICATION);
            hp_caixa = 2;
            draw_jine();              /* o aviso vai por cima da conversa */
        }
        return;
    }
    if (hp_fase == 4) {                       /* a janela Social Media */
        ura_t++;
        if (ura_fase == 1) {
            // Os posts entram um a um, 2,2 s de fade cada, o mais novo em cima.
            if (ura_n < 5 && ura_t >= URA_PASSO * ura_n) ura_n++;
        } else if (ura_fase == 2 && ura_t >= URA_PASSO) {
            sfx(SND_UI_ERROR);                /* SE_Error: o bloqueio */
            ura_fase = 3; ura_t = 0;
        } else if (ura_fase == 3 && ura_t >= URA_PASSO) {
            ura_fase = 4; ura_t = 0;
            fim_dlg = 1;
            dt_pal = ura_pal;
            draw_fim_dlg(sub_gfx);
            return;
        }
        if (ura_fase < 4) ura_desenha();
    }
}

static uint16_t ura_mix(uint16_t a, uint16_t b, int k)      /* k 0..256 */
{
    int r = ((a & 31) * (256 - k) + (b & 31) * k) >> 8;
    int g = (((a >> 5) & 31) * (256 - k) + ((b >> 5) & 31) * k) >> 8;
    int z = (((a >> 10) & 31) * (256 - k) + ((b >> 10) & 31) * k) >> 8;
    return (uint16_t)(0x8000 | (z << 10) | (g << 5) | r);
}

static void ura_icone(uint8_t *d, int x, int y, int i)
{
    const uint8_t *ic = ura_dat + 4 + 512 + 2 * 256 * 192 + i * URA_IC * URA_IC;
    for (int r = 0; r < URA_IC; r++)
        for (int c = 0; c < URA_IC; c++)
            if (ic[r * URA_IC + c]) pxb(d, x + c, y + r, ic[r * URA_IC + c]);
}

static void ura_botao(uint8_t *d, const char *rot, int ativo)
{
    int n = 0; while (rot[n]) n++;
    int w = n * FONT_W + 12, x = 256 - 8 - w, y = 5;
    fill_b(d, x, y, w, 15, ativo ? U_BTN : U_CARD);
    for (int i = 0; i < w; i++) { pxb(d, x + i, y, U_BTNE); pxb(d, x + i, y + 14, U_BTNE); }
    for (int j = 0; j < 15; j++) { pxb(d, x, y + j, U_BTNE); pxb(d, x + w - 1, y + j, U_BTNE); }
    text_b(d, x + 6, y + 4, rot, ativo ? U_TEXT : U_EDGE);
}

static void ura_desenha(void)
{
    // A paleta: as cores que respiram mudam a cada quadro.
    uint16_t card = ARGB16(1, 30, 29, 31);
    ura_pal[U_CARD] = card;
    {   // Hint: DOFade(1, 1f) ioio - 1 s para acender, 1 s para apagar.
        int f = ura_t % 120; f = f < 60 ? f : 120 - f;
        ura_pal[U_HL] = ura_mix(card, ARGB16(1, 25, 28, 31), f * 256 / 60);
    }
    {
        // so a entrada dos posts faz fade: o "Send Follow Request" zera o
        // ura_t, e o post do topo sumia de novo
        int f = (ura_fase == 1 && ura_n) ? ura_t - URA_PASSO * (ura_n - 1) : URA_PASSO;
        if (f > URA_PASSO) f = URA_PASSO;
        if (f < 0) f = 0;
        ura_pal[U_FADE]  = ura_mix(card, ura_pal[U_TEXT], f * 256 / URA_PASSO);
        ura_pal[U_FADEN] = ura_mix(card, ura_pal[U_NAME], f * 256 / URA_PASSO);
    }
    dmaCopy(kk(ura_pal), BG_PALETTE, 256 * 2);
    dmaCopy(kk(ura_pal), BG_PALETTE_SUB, 256 * 2);

    // Cima: o ceu, as nuvens e a barra da janela.
    memcpy(mt_buf, ura_dat + 4 + 512, 256 * 192);
    fill_b(mt_buf, 0, 0, 256, 11, U_BAR);
    text_b(mt_buf, 4, 2, "Social Media", U_BARTX);
    mt_pend = 1;

    // Baixo: o cabecalho e o cartao.
    uint8_t *d = dt_buf;
    memcpy(d, ura_dat + 4 + 512 + 256 * 192, 256 * 192);
    if (ura_fase == 0) {
        ura_icone(d, 8, 4, 0);
        text_b(d, 30, 9, "<3Ame<3 @raincandy_U", U_NAME);
        ura_botao(d, hp_ura_seguir, 0);
    } else {
        ura_icone(d, 8, 4, 3);
        text_b(d, 30, 9, hp_ura_seg[0], U_NAME);
        ura_botao(d, hp_ura_pedido, ura_fase == 1);
    }
    fill_b(d, URA_CX, URA_CY, URA_CW, URA_CH, U_CARD);
    for (int i = 0; i < URA_CW; i++) pxb(d, URA_CX + i, URA_CY + URA_CH - 1, U_EDGE);
    if (ura_fase == 0) {
        text_b(d, 128 - 9 * FONT_W / 2, URA_CY + 7, "Followers", U_TEXT);
        for (int x = 40; x < 216; x++) pxb(d, x, URA_CY + 18, U_LINE);
        // A ordem da tela: BEE, Tomoko e o Abyss, que e ela - com a dica.
        static const uint8_t ORD[3] = { 2, 1, 0 };
        static const uint8_t ICO[3] = { 1, 2, 3 };
        for (int k = 0; k < 3; k++) {
            int y = URA_CY + 26 + k * 26;
            if (k == 2) fill_b(d, 34, y - 3, 188, 24, U_HL);
            ura_icone(d, 40, y, ICO[k]);
            text_b(d, 64, y + 5, hp_ura_seg[ORD[k]], U_TEXT);
        }
    } else if (ura_fase <= 2) {
        int y = URA_CY + 4;
        for (int k = ura_n - 1; k >= 0 && y < URA_CY + URA_CH - 12; k--) {
            int novo = (ura_fase == 1 && k == ura_n - 1);
            ura_icone(d, 14, y, 3);          /* o avatar entra com o post */
            text_b(d, 36, y, hp_ura_seg[0], novo ? U_FADEN : U_NAME);
            const char *m = hp_ura_tw[k];
            int yy = y + 10;
            while (*m) {
                int w = wrap_one(m, 34);
                tw_str(d, 36, yy, m, w, novo ? U_FADE : U_TEXT);
                m += w; while (*m == ' ') m++;
                yy += 9;
            }
            y = (yy > y + URA_IC ? yy : y + URA_IC) + 3;
            for (int x = 14; x < 242; x++) pxb(d, x, y - 2, U_LINE);
        }
    } else {
        // _blocked: o cartao some e so fica o aviso.
        int n = 0; while (hp_ura_bloq[n]) n++;
        text_b(d, 128 - n * FONT_W / 2, URA_CY + 56, hp_ura_bloq, U_TEXT);
        text_b(d, 128 - 21 * FONT_W / 2, URA_CY + 70, "Unable to view twits.", U_TEXT);
    }
    dmaCopy(d, sub_gfx, 256 * 192);
}

static void hp_ura_abre(void)
{
    // AddUrauraNotifier.clickedAction: a janela maximizada, trancada, e a
    // musica PARA.
    bgm_stop();
    if (!ura_dat) {
        FILE *f = fs_mount() ? fopen("ura.dat", "rb") : NULL;
        if (f) {
            fseek(f, 0, SEEK_END);
            long n = ftell(f);
            fseek(f, 0, SEEK_SET);
            ura_dat = (uint8_t *)malloc((size_t)n);
            if (ura_dat && fread(ura_dat, 1, (size_t)n, f) != (size_t)n) {
                free(ura_dat); ura_dat = NULL;
            }
            fclose(f);
        }
    }
    if (!ura_dat) {                           /* sem o arquivo: direto ao fim */
        hp_fase = 4; ura_fase = 3; ura_t = URA_PASSO;
        state = ST_URA; t = 0;
        return;
    }
    memcpy(ura_pal, ura_dat + 4, 512);
    ura_pal[U_EDGE]  = ARGB16(1, 24, 21, 28);
    ura_pal[U_TEXT]  = ARGB16(1, 6, 4, 12);
    ura_pal[U_NAME]  = ARGB16(1, 17, 12, 25);
    ura_pal[U_BTN]   = ARGB16(1, 30, 27, 31);
    ura_pal[U_BTNE]  = ARGB16(1, 19, 15, 26);
    ura_pal[U_BAR]   = ARGB16(1, 22, 16, 28);
    ura_pal[U_BARTX] = ARGB16(1, 31, 31, 31);
    ura_pal[U_LINE]  = ARGB16(1, 25, 24, 28);
    hp_caixa = 0;
    hp_fase = 4; ura_fase = 0; ura_t = 0; ura_n = 0;
    state = ST_URA; t = 0;
    ura_desenha();
}

static void ura_toque(int k)
{
    if (ura_fase == 4) {                      /* a janela de fim */
        if (fim_dlg && (k & KEY_TOUCH)) {
            touchPosition tp;
            touchRead(&tp);
            if (tp.px >= FDLG_BX && tp.px < FDLG_BX + FDLG_BW &&
                tp.py >= FDLG_BY && tp.py < FDLG_BY + 16) {
                sfx(SND_UI_CONFIRM);
                hp_on = 0; fim_dlg = 0;
                tw_ov_k = tw_ov_a = -1;
                if (ura_dat) { free(ura_dat); ura_dat = NULL; }
                enter_gameover(FIM_HAPPY);
            }
        }
        return;
    }
    if (!(k & KEY_TOUCH)) return;
    touchPosition tp;
    touchRead(&tp);
    if (ura_fase == 0) {
        // _uraUraAccount: a conta do Abyss, a que a dica aponta.
        int y = URA_CY + 26 + 2 * 26;
        if (tp.px >= 34 && tp.px < 222 && tp.py >= y - 3 && tp.py < y + 21) {
            sfx(SND_UI_CONFIRM);
            ura_fase = 1; ura_t = 0; ura_n = 0;
        }
        return;
    }
    if (ura_fase == 1 && tp.py >= 5 && tp.py < 20 && tp.px >= 120) {
        sfx(SND_UI_SELECT);                   /* SE_piporo */
        ura_fase = 2; ura_t = 0;
    }
}

/* --- Do You Love Me? ---------------------------------------------------- */
static void dy_noite(void);
static void dy_tl_abre(void);
static void dy_tl_fecha(void);
#define DY_JANELA 6360           /* Delay(106000) */
#define DY_FX 4096               /* ponto fixo do 3D */
/* A paleta da tela de cima: 1..15 as estatuas, 16..63 o fundo, 64..95 o sol. */
#define GP_EST  1
#define GP_BG   16
#define GP_SOL  64
/* A de baixo: 1..127 as fotos e os icones (grand.dat); daqui para cima, a UI. */
#define GU_FUNDO 200
#define GU_CARD  201
#define GU_TX    202
#define GU_NOME  203
#define GU_ED    204
#define GU_RT    205
#define GU_FAV   206
static uint8_t *dy_dat = NULL;   /* nitrofs/grand.dat */
static FILE *dy_est = NULL;      /* nitrofs/estatua.dat, lido quadro a quadro */
static int dy_est_w, dy_est_h, dy_est_nt, dy_est_na, dy_est_q = -1;
static uint8_t *dy_est_px = NULL;
static uint16_t dy_pal_c[256], dy_pal_b[256];
static int dy_rolo = 0, dy_lv = -1;
static int32_t dy_giro = 0;      /* graus * 64 */
static unsigned dy_vbl0 = 0;     /* o relogio e o vblank: a cena roda a 30 q/s */
static int dy_dq = 1;            /* quadros de 60 Hz desde o tique anterior */

static void dy_comeca(void)
{
    rot_on = 0;
    rot_atalhos = 0;
    n_toast = 0;
    fim_atual = FIM_GRAND;
    fim_dlg = 0;
    dy_on = 1; dy_fase = 0; dy_f = 0; dy_t = 0; dy_opc = -1;
    dy_ritmo = 15000; dy_rastro = 0;      /* o Grand fica com o coracao do jogo (o rastro mexia o sol) */
    jn_duplo = 0; jn_resv = 0;
    anim_set(anim_i);
    anim_tick();
    state = ST_JINE; t = 0;
    jn_pal_load();
    dmaCopy(kk(pal_jn), BG_PALETTE_SUB, 256 * 2);
    jn_scroll = 0;
    draw_jine();
}

static void dy_noite(void)
{
    dy_opc = -1; jn_resv = 0;
    daypart = 2;
    jn_add(0, JK_SEP, 1 + (daypart % 3), 0, 0);
    dy_fase = 2; dy_t = 0;
    preview = -1;
    dy_tl_abre();
}

/* --- o cenario ------------------------------------------------------------ */
static uint16_t dy_rgb(int r, int g, int b)          /* 0..255 */
{
    if (r > 255) r = 255;
    if (g > 255) g = 255;
    if (b > 255) b = 255;
    return ARGB16(1, r >> 3, g >> 3, b >> 3);
}

// Qual nivel de pos-efeito esta no ar (0..8: LV1..LV6, LV6G, LV7, LV8).
static int dy_nivel(void)
{
    int n = 0;
    for (int i = 0; i < N_GR_LV; i++) if (dy_tl >= gr_lv[i]) n = i;
    return n;
}

// SidePanelBackground (degrade de color1 a color2) e o sol, cujas cores nao
// mudam. O LV8 troca o fundo para o azul.
static void dy_paleta_cima(int lv)
{
    int r1 = 0, g1 = 0, b1 = 0, r2 = 60, g2 = 0, b2 = 51;
    if (lv >= 8) { r1 = 58; g1 = 0; b1 = 132; r2 = 16; g2 = 129; b2 = 224; }
    // o Bloom e o CrtBlur do jogo clareiam tudo: o fundo sai o dobro
    for (int i = 0; i < 48; i++) {
        int k = i * 256 / 47;
        dy_pal_c[GP_BG + i] = dy_rgb(2 * (r1 * (256 - k) + r2 * k) >> 8,
                                     2 * (g1 * (256 - k) + g2 * k) >> 8,
                                     2 * (b1 * (256 - k) + b2 * k) >> 8);
    }
    for (int i = 0; i < 32; i++) {              /* color1 magenta -> color2 amarelo */
        int k = i * 256 / 31;
        dy_pal_c[GP_SOL + i] = dy_rgb(255, 235 * k >> 8, 255 * (256 - k) >> 8);
    }
    dy_pal_c[0] = dy_pal_c[GP_BG];
    dmaCopy(kk(dy_pal_c), BG_PALETTE, 256 * 2);
}

static void dy_fundo(void)
{
    uint8_t *d = mt_buf;
    for (int y = 0; y < 192; y++)
        memset(d + y * 256, GP_BG + (191 - y) * 47 / 191, 256);
    // SidePanelSun: offset 0,73/0,14 e escala 0,48 - a direita, acima do meio
    int cx = 190, cy = 70, R = 44;
    for (int y = cy - R; y < cy + R; y++) {
        int dy = y - cy;
        if (dy > 4 && ((dy - 4) % 10) < 1 + (dy - 4) / 10) continue;  /* as faixas */
        for (int x = cx - R; x < cx + R; x++) {
            int dx = x - cx;
            if (dx * dx + dy * dy <= R * R)
                d[y * 256 + x] = GP_SOL + (y - (cy - R)) * 31 / (2 * R);
        }
    }
    dmaCopy(d, main_gfx, 256 * 192);
}

static int32_t dy_sn(int a) { return sinLerp((int16_t)a); }
static int32_t dy_cs(int a) { return cosLerp((int16_t)a); }

// SidePanelGridTerrain: o tunel de arame (piso e teto), torcido com a
// distancia e correndo para a camera. Poligono com alfa 0 = so as arestas.
static int dy_fa = 0, dy_fb = 0;     /* a fase das ondas, sorteada por batida */
static void dy_terreno(int speed, int escala, int twist, uint16_t linha, uint16_t esfera)
{
    const int passo = DY_FX * 3 / 2, NZ = 14, NX = 12;
    dy_rolo = (dy_rolo + speed * dy_dq / 60) % passo;
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glScalef32(4 * DY_FX, 4 * DY_FX, 4 * DY_FX);     /* o v16 so vai a +-8 */
    static v16 vx[2][15][13], vy[2][15][13], vz[2][15][13];
    int tk = dy_t;
    // O twist: um balanco lento da malha inteira, nao um funil.
    int ang = (int)((int64_t)twist * dy_sn(tk * 55) / DY_FX * 440 / DY_FX);
    for (int lado = 0; lado < 2; lado++)
        for (int j = 0; j <= NZ; j++)
            for (int i = 0; i <= NX; i++) {
                int x = (i - NX / 2) * passo;
                int z = -(j * passo) + dy_rolo - DY_FX;
                int h = (escala * ((dy_sn(x / 3 + tk * 60 + dy_fa) + dy_cs(z / 3 - tk * 85 + dy_fb)) >> 1)) / DY_FX;
                int y = -DY_FX * 3 / 2 + h;
                if (lado) y = -y;
                (void)z;
                vx[lado][j][i] = (x * dy_cs(ang) - y * dy_sn(ang)) / DY_FX / 4;
                vy[lado][j][i] = (x * dy_sn(ang) + y * dy_cs(ang)) / DY_FX / 4;
                vz[lado][j][i] = z / 4;
            }
    glPolyFmt(POLY_ALPHA(0) | POLY_CULL_NONE);
    glColor(linha);
    glBegin(GL_QUADS);
    for (int lado = 0; lado < 2; lado++)
        for (int j = 0; j < NZ; j++)
            for (int i = 0; i < NX; i++) {
                glVertex3v16(vx[lado][j][i], vy[lado][j][i], vz[lado][j][i]);
                glVertex3v16(vx[lado][j][i + 1], vy[lado][j][i + 1], vz[lado][j][i + 1]);
                glVertex3v16(vx[lado][j + 1][i + 1], vy[lado][j + 1][i + 1], vz[lado][j + 1][i + 1]);
                glVertex3v16(vx[lado][j + 1][i], vy[lado][j + 1][i], vz[lado][j + 1][i]);
            }
    glEnd();
    glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(1));
    glColor(esfera);                             /* sphereColor */
    glBegin(GL_QUADS);
    const int r = DY_FX / 64;
    for (int lado = 0; lado < 2; lado++)
        for (int j = 0; j <= NZ; j++)
            for (int i = 0; i <= NX; i++) {
                int x = vx[lado][j][i], y = vy[lado][j][i], z = vz[lado][j][i];
                glVertex3v16(x - r, y - r, z);
                glVertex3v16(x + r, y - r, z);
                glVertex3v16(x + r, y + r, z);
                glVertex3v16(x - r, y + r, z);
            }
    glEnd();
}

/* --- os side panels planos: ortografica em px/32 (o v16 vai a 8.0) ------ */
#define DY_PX(p) ((v16)((p) * 64))       /* 64 px por unidade: 256 px = 4.0 */
static void dy_orto(void)
{
    glEnable(GL_BLEND);
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    glOrthof32(0, 4 * DY_FX, 3 * DY_FX, 0, -DY_FX, DY_FX);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

static void dy_orto_fim(void)
{
    glMatrixMode(GL_PROJECTION);
    glPopMatrix(1);
    glMatrixMode(GL_MODELVIEW);
}

// Um traco grosso de (x0,y0) a (x1,y1), em pixels, como um quad.
static void dy_traco(int x0, int y0, int x1, int y1, int w)
{
    int dx = x1 - x0, dy = y1 - y0;
    int n = (int)sqrt32(dx * dx + dy * dy);   /* a raiz do hardware */
    if (n < 1) return;
    int ox = -dy * w / (2 * n), oy = dx * w / (2 * n);
    glVertex3v16(DY_PX(x0 + ox), DY_PX(y0 + oy), 0);
    glVertex3v16(DY_PX(x1 + ox), DY_PX(y1 + oy), 0);
    glVertex3v16(DY_PX(x1 - ox), DY_PX(y1 - oy), 0);
    glVertex3v16(DY_PX(x0 - ox), DY_PX(y0 - oy), 0);
}

static uint16_t dy_matiz(int h)                 /* HSV(h/360, 1, 1) */
{
    h %= 360;
    int f = (h % 60) * 31 / 60, q = 31 - f;
    switch (h / 60) {
    case 0: return RGB15(31, f, 0);
    case 1: return RGB15(q, 31, 0);
    case 2: return RGB15(0, 31, f);
    case 3: return RGB15(0, q, 31);
    case 4: return RGB15(f, 0, 31);
    default: return RGB15(31, 0, q);
    }
}

// num: a posicao na batida, 0..59. lv: o nivel. anim: o VaporWaveAnimator no ar.
// Um coracao de contorno: tempo como o SidePanelHeart (30 = 0,3), alfa 1..31.
static void dy_coracao(int tempo, int alfa, int id, uint16_t cor)
{
    if (alfa < 1) return;                 /* alfa 0 no DS e arame, nao invisivel */
    if (alfa > 31) alfa = 31;
    int k = tempo * 55 / 100;
    glPolyFmt(POLY_ALPHA(alfa) | POLY_CULL_NONE | POLY_ID(id));
    glColor(cor);
    glBegin(GL_QUADS);
    int px0 = 0, py0 = 0;
    for (int i = 0; i <= 32; i++) {
        int a = i * 32768 / 32;
        int32_t s1 = sinLerp((int16_t)a), c1 = cosLerp((int16_t)a);
        int32_t s3 = (s1 * s1 / 4096) * s1 / 4096;
        int x = 128 + (int)(16 * s3 * k / 4096 / 16);
        int y = 96 - (int)((13 * c1 - 5 * cosLerp((int16_t)(2 * a)) - 2 * cosLerp((int16_t)(3 * a))
                            - cosLerp((int16_t)(4 * a))) * k / 4096 / 16);
        if (i) dy_traco(px0, py0, x, y, 2);
        px0 = x; py0 = y;
    }
    glEnd();
}

static void dy_paineis(int num, int lv, int anim)
{
    dy_orto();
    int bt = (int)((int64_t)dy_t * dy_ritmo / 10000 / 60);
    // SidePanelWave: o losango, meia intensidade. Sem o animator o time e o
    // do perfil (0,42/0,55); com ele, lerp(0,3, 0,8, sqrt(num)).
    {
        int tempo = anim ? 30 + 50 * (int)sqrt32(num * 60) / 60 : (lv == 1 ? 55 : 42);
        int r = tempo * 190 / 100;                        /* o meio-eixo, em px */
        int w = (lv == 0 || lv == 1) ? 5 : 2;             /* width 0,087 / 0,027 */
        uint16_t cor = anim ? dy_matiz(bt * 108) : RGB15(31, 28, 9);
        glPolyFmt(POLY_ALPHA(8) | POLY_CULL_NONE | POLY_ID(2));
        glColor(cor);
        glBegin(GL_QUADS);
        dy_traco(128, 96 - r, 128 + r * 4 / 3, 96, w);
        dy_traco(128 + r * 4 / 3, 96, 128, 96 + r, w);
        dy_traco(128, 96 + r, 128 - r * 4 / 3, 96, w);
        dy_traco(128 - r * 4 / 3, 96, 128, 96 - r, w);
        glEnd();
    }
    // SidePanelHeart: o coracao, lerp(0,3, 1,5, num) - cresce ate sair da tela.
    if (dy_rastro && anim) {
        static const uint16_t ROSA[4] = { RGB15(31, 0, 13), RGB15(31, 4, 19),
                                          RGB15(29, 0, 9), RGB15(31, 8, 16) };
        // a fase fina da batida, em 1/600 (num so tem 60 degraus)
        int fino = (int)((int64_t)dy_t * dy_ritmo / 1000 % 600);
        static const uint8_t ID[2][3] = { { 3, 5, 8 }, { 6, 7, 9 } };
        for (int q = 1; q >= 0; q--) {            /* o mais velho primeiro */
            int b = bt - q;
            uint16_t cor = ROSA[((unsigned)b * 2654435761u) >> 30];
            for (int r = 2; r >= 0; r--) {        /* rastros: 0,1 e 0,05 batida atras */
                int u = q * 600 + fino - r * 30;  /* a idade, em 1/600 de batida */
                if (u < 0) continue;
                // ease-out em 2 batidas: tempo 30 -> 200, sem degrau
                int v = 1200 - u;                 /* 1200..0 */
                int tempo = 30 + 170 - 170 * v / 1200 * v / 1200;
                // fade in no primeiro 1/8 de batida, depois se apaga devagar
                int a = u < 75 ? 1 + u * 11 / 75 : 12 - 12 * (u - 75) / (1200 - 75);
                a = a * (3 - r) / 3;
                dy_coracao(tempo, a, ID[q][r], cor);
            }
        }
    } else {
        int tempo = anim ? 30 + 120 * num / 60 : 74;
        int k = tempo * 55 / 100;
        glPolyFmt(POLY_ALPHA(10) | POLY_CULL_NONE | POLY_ID(3));
        glColor(RGB15(31, 0, 13));
        glBegin(GL_QUADS);
        int px0 = 0, py0 = 0;
        for (int i = 0; i <= 32; i++) {
            int a = i * 32768 / 32;                       /* 0..2pi */
            int32_t s1 = sinLerp((int16_t)a), c1 = cosLerp((int16_t)a);
            int32_t s3 = (s1 * s1 / 4096) * s1 / 4096;
            // x = 16 sin^3 t; y = 13cos t - 5cos 2t - 2cos 3t - cos 4t
            int x = 128 + (int)(16 * s3 * k / 4096 / 16);
            int y = 96 - (int)((13 * c1 - 5 * cosLerp((int16_t)(2 * a)) - 2 * cosLerp((int16_t)(3 * a))
                                - cosLerp((int16_t)(4 * a))) * k / 4096 / 16);
            if (i) dy_traco(px0, py0, x, y, 2);
            px0 = x; py0 = y;
        }
        glEnd();
    }
    // SidePanelStream: os riscos dourados no horizonte. Com o animator eles
    // somem na primeira metade da batida (intensity 1 -> 0).
    {
        int inten = anim ? 31 - 31 * (num * 2 > 60 ? 60 : num * 2) / 60 : 31;
        if (inten > 2) {
            static const int8_t VEL[9] = { 12, 12, 20, -15, -15, -15, -15, -15, -15 };
            uint16_t cor = lv == 2 ? RGB15(30, 31, 0) : RGB15(31, 22, 0);
            glPolyFmt(POLY_ALPHA(inten) | POLY_CULL_NONE | POLY_ID(4));
            glColor(cor);
            glBegin(GL_QUADS);
            for (int i = 0; i < 14; i++) {
                unsigned h = (unsigned)(i * 2654435761u);
                int y = 84 + (int)(h >> 27);                /* a faixa do horizonte */
                int len = 14 + (int)((h >> 20) & 15);
                int x = (int)((h >> 8) & 255) + dy_t * VEL[lv] / 6;
                x = ((x % 300) + 300) % 300 - 22;
                dy_traco(x, y, x + len, y, 1 + (int)((h >> 16) & 1));
            }
            glEnd();
        }
    }
    dy_orto_fim();
}

/* --- HappyParticle: sprites da tela de cima ------------------------------- */
#define DY_NPART 24
static uint16_t *dy_spr_gfx[16];
static int dy_spr_ok = 0;
static struct { int16_t x, y, vx, vy; uint8_t tipo, cor, vida, idade; } dy_part[DY_NPART];

static void dy_part_abre(void)
{
    if (dy_spr_ok || !dy_dat) return;
    vramSetBankB(VRAM_B_MAIN_SPRITE);
    oamInit(&oamMain, SpriteMapping_1D_32, false);
    const uint8_t *b = dy_dat + 10 + 256 + N_GR_FOTO * GR_FW * GR_FH;
    int nic = b[0] | (b[1] << 8), lado = b[2] | (b[3] << 8);
    const uint8_t *sp = b + 4 + nic * lado * lado + 2;
    for (int q = 0; q < 16; q++) {
        dy_spr_gfx[q] = oamAllocateGfx(&oamMain, SpriteSize_32x32, SpriteColorFormat_16Color);
        dmaCopy(sp + q * 512, dy_spr_gfx[q], 512);
    }
    // Oito cores neon, uma por paleta: 1 o traco, 2 a borda.
    static const uint16_t NEON[8] = {
        RGB15(31, 31, 4), RGB15(8, 31, 8), RGB15(31, 6, 20), RGB15(6, 30, 31),
        RGB15(10, 14, 31), RGB15(31, 18, 2), RGB15(28, 6, 31), RGB15(31, 31, 31) };
    for (int p = 0; p < 8; p++) {
        uint16_t c = NEON[p];
        SPRITE_PALETTE[p * 16 + 1] = c;
        SPRITE_PALETTE[p * 16 + 2] = ((c >> 1) & 0x3DEF);
    }
    for (int i = 0; i < DY_NPART; i++) dy_part[i].vida = 0;
    dy_spr_ok = 1;
}

static void dy_part_fecha(void)
{
    if (!dy_spr_ok) return;
    oamClear(&oamMain, 0, 0);
    oamUpdate(&oamMain);
    for (int q = 0; q < 16; q++) oamFreeGfx(&oamMain, dy_spr_gfx[q]);
    REG_DISPCNT &= ~DISPLAY_SPR_ACTIVE;
    dy_spr_ok = 0;
}

// A live final: oito neons parados nas laterais, so animando os quadros.
static void dy_part_live(void)
{
    static const int16_t LUGAR[8][2] = {
        { 2, 6 }, { 30, 58 }, { 4, 112 }, { 38, 148 },
        { 214, 10 }, { 224, 66 }, { 196, 118 }, { 222, 150 } };
    static const uint8_t TIPO[8] = { 0, 1, 2, 1, 1, 3, 0, 2 };
    static const uint8_t COR[8] = { 0, 2, 1, 3, 5, 4, 6, 1 };
    if (!dy_spr_ok) return;
    REG_DISPCNT |= DISPLAY_SPR_ACTIVE | DISPLAY_SPR_1D;
    for (int i = 0; i < DY_NPART; i++) {
        if (i < 8) {
            int q = TIPO[i] * 4 + (int)((vbl_count / 10 + i * 3) % 4);
            oamSet(&oamMain, i, LUGAR[i][0], LUGAR[i][1], 0, COR[i],
                   SpriteSize_32x32, SpriteColorFormat_16Color, dy_spr_gfx[q],
                   -1, false, false, false, false, false);
        } else {
            oamClearSprite(&oamMain, i);
        }
    }
    oamUpdate(&oamMain);
}

// n: quantas ficam no ar (instanceCount * intensity, no tamanho do DS).
static void dy_part_tique(int n)
{
    if (!dy_spr_ok) return;
    REG_DISPCNT |= DISPLAY_SPR_ACTIVE | DISPLAY_SPR_1D;
    for (int i = 0; i < DY_NPART; i++) {
        if (!dy_part[i].vida && i < n && rand() % 20 == 0) {
            dy_part[i].x = (int16_t)((rand() % 240 - 8) * 16);
            dy_part[i].y = (int16_t)((rand() % 176 - 8) * 16);
            dy_part[i].vx = (int16_t)(rand() % 13 - 6);
            dy_part[i].vy = (int16_t)(-(rand() % 10) - 3);
            dy_part[i].tipo = (uint8_t)(rand() % 4);
            dy_part[i].cor = (uint8_t)(rand() % 8);
            dy_part[i].vida = (uint8_t)(90 + rand() % 90);
            dy_part[i].idade = 0;
        }
        if (dy_part[i].vida) {                   /* x e y em 1/16 de pixel */
            dy_part[i].x += dy_part[i].vx * dy_dq;
            dy_part[i].y += dy_part[i].vy * dy_dq;
            dy_part[i].idade = (uint8_t)(dy_part[i].idade + dy_dq > 255 ? 255 : dy_part[i].idade + dy_dq);
            if (dy_part[i].idade >= dy_part[i].vida || i >= n) dy_part[i].vida = 0;
        }
        if (dy_part[i].vida) {
            int q = dy_part[i].tipo * 4 + (dy_part[i].idade / 8) % 4;
            oamSet(&oamMain, i, dy_part[i].x >> 4, dy_part[i].y >> 4, 0, dy_part[i].cor,
                   SpriteSize_32x32, SpriteColorFormat_16Color, dy_spr_gfx[q],
                   -1, false, false, false, false, false);
        } else {
            oamClearSprite(&oamMain, i);
        }
    }
    oamUpdate(&oamMain);
}

// As duas estatuas: o quadro (tamanho de voxel, angulo) vem do cartao so quando
// muda. A da direita gira ao contrario (Quaternion.AngleAxis(-t*180+180)).
static void dy_estatua_quadro(int tam, int ang)
{
    int q = tam * dy_est_na + ang;
    if (q == dy_est_q || !dy_est || !dy_est_px) return;
    int n = dy_est_w * dy_est_h;
    if (fseek(dy_est, 12 + 32 + (long)q * n, SEEK_SET) == 0 &&
        fread(dy_est_px, 1, (size_t)n, dy_est) == (size_t)n)
        dy_est_q = q;
}

static void dy_estatua_blit(int x0, int espelho)
{
    int y0 = 192 - dy_est_h;
    for (int y = 0; y < dy_est_h; y++) {
        uint8_t *d = tr_buf + (y0 + y) * 256;
        const uint8_t *s = dy_est_px + y * dy_est_w;
        for (int x = 0; x < dy_est_w; x++) {
            int xx = x0 + (espelho ? dy_est_w - 1 - x : x);
            if ((unsigned)xx < 256 && s[x]) d[xx] = s[x];
        }
    }
}

static void dy_estatuas(int tam, int speed64)
{
    if (!dy_est_px) return;
    dy_giro += speed64 * dy_dq;                   /* graus*64 por quadro */
    int a1 = ((dy_giro / 64) % 360 + 360) % 360;
    int a2 = ((180 - dy_giro / 64) % 360 + 360) % 360;
    memset(tr_buf, 0, 256 * 192);
    dy_estatua_quadro(tam, a1 * dy_est_na / 360);
    dy_estatua_blit(-30, 0);
    dy_estatua_quadro(tam, a2 * dy_est_na / 360);
    dy_estatua_blit(256 - dy_est_w + 30, 1);
    dmaCopy(tr_buf, band_gfx, 256 * 192);
}

/* --- a timeline ---------------------------------------------------------- */
static const uint8_t *dy_foto(int i)
{
    const uint8_t *b = dy_dat + 10 + 256;     /* 4s + 3 x u16, e a paleta */
    return b + i * GR_FW * GR_FH;
}

static void dy_icone(uint8_t *d, int x, int y, int i)
{
    const uint8_t *b = dy_dat + 10 + 256 + N_GR_FOTO * GR_FW * GR_FH;
    int lado = b[2] | (b[3] << 8);
    const uint8_t *ic = b + 4 + i * lado * lado;
    for (int r = 0; r < lado; r++) {
        int yy = y + r;
        if (yy < 0 || yy >= 192) continue;
        for (int c = 0; c < lado; c++)
            if (ic[r * lado + c]) d[yy * 256 + x + c] = ic[r * lado + c];
    }
}

// Texto quebrado em `cols`, a partir de y; devolve a altura. Com `d` nulo so
// mede.
static int dy_texto(uint8_t *d, int x, int y, const char *m, int cols, uint8_t c)
{
    int h = 0;
    while (*m) {
        int w = wrap_one(m, cols);
        if (d && y + h > -9 && y + h < 192) tw_str(d, x, y + h, m, w, c);
        m += w; while (*m == ' ') m++;
        h += 9;
    }
    return h;
}

static int dy_alt_post(int i)
{
    int h = 12 + (gr_post[i].txt[0] ? dy_texto(NULL, 0, 0, gr_post[i].txt, 36, 0) : 0);
    if (gr_post[i].foto >= 0) h += GR_FH + 4;
    return h + 12;
}

static int dy_alt_rep(int r)
{
    int h = dy_texto(NULL, 0, 0, gr_rep[r].txt, 35, 0);
    return (h < 16 ? 16 : h) + 5;
}

// Os dois icones das contagens, 11x9, desenhados em pixel: reduzidos de 128 px
// para 16 eles viravam borrao.
static const char *const DY_RT[9] = {
    "..#........",
    ".###.#####.",
    "#.#.......#",
    "..#.......#",
    "..#.......#",
    "#.......#..",
    "#.......#.#",
    ".#####.###.",
    "........#..",
};
static const char *const DY_ESTRELA[9] = {
    ".....#.....",
    "....#.#....",
    "#####.#####",
    ".#.......#.",
    "..#.....#..",
    ".#...#...#.",
    ".#..#.#..#.",
    "#..#...#..#",
    "###.....###",
};
static void dy_pix(uint8_t *d, int x, int y, const char *const *m, uint8_t c)
{
    for (int r = 0; r < 9; r++)
        for (int k = 0; m[r][k]; k++)
            if (m[r][k] == '#' && y + r >= 0 && y + r < 192) d[(y + r) * 256 + x + k] = c;
}

// O post que esta no ar: o mais novo entre os ativos.
static int dy_post_no_ar(void)
{
    int p = -1;
    for (int i = 0; i < N_GR_POST; i++)
        if (dy_tl >= gr_post[i].ini && dy_tl < gr_post[i].fim) p = i;
    return p;
}

static void dy_desenha_tl(void)
{
    uint8_t *d = dt_buf;
    memset(d, GU_FUNDO, 256 * 192);
    int p = dy_post_no_ar();
    if (p < 0) { dmaCopy(d, sub_gfx, 256 * 192); return; }

    // O post, fixo no alto.
    int y = 3, h = dy_alt_post(p);
    for (int yy = y; yy < y + h - 2 && yy < 192; yy++) memset(d + yy * 256 + 3, GU_CARD, 250);
    dy_icone(d, 6, y + 2, 0);
    tw_str(d, 26, y + 3, "OMGkawaii Angel-chan @x_angelkawaii_x", 37, GU_NOME);
    int yy = y + 13;
    if (gr_post[p].txt[0]) yy += dy_texto(d, 26, yy, gr_post[p].txt, 36, GU_TX);
    if (gr_post[p].foto >= 0) {
        _Static_assert(N_GR_FOTO_FOTO == N_GR_FOTO, "rode o mkfotos.py depois do mkgrand.py");
        ft_marca(gr_foto_foto[gr_post[p].foto]);   /* PoketterCellStatic: addImage */
        const uint8_t *f = dy_foto(gr_post[p].foto);
        for (int r = 0; r < GR_FH && yy + r < 192; r++)
            memcpy(d + (yy + r) * 256 + 36, f + r * GR_FW, GR_FW);
        yy += GR_FH + 4;
    }
    if (yy < 184) {
        // FavRtMove: as contagens sobem enquanto o post esta no ar.
        int idade = dy_tl - gr_post[p].ini;
        unsigned rt = (unsigned)idade * (23 + p * 7) / 4 + 120;
        unsigned fav = rt * 4 + (unsigned)idade * 3;
        char nb[12];
        dy_pix(d, 26, yy - 1, DY_RT, GU_RT);
        utoa_r(rt, nb);
        text_b(d, 40, yy, nb, GU_RT);
        dy_pix(d, 106, yy - 1, DY_ESTRELA, GU_FAV);
        utoa_r(fav, nb);
        text_b(d, 120, yy, nb, GU_FAV);
    }
    int topo = y + h;

    // As respostas dele que estao no ar, as mais novas por ultimo; entram as
    // que cabem, contando de tras para frente.
    static int lista[N_GR_REP];
    int n = 0;
    for (int r = 0; r < N_GR_REP; r++)
        if (gr_rep[r].post == p && gr_rep[r].txt[0] &&
            dy_tl >= gr_rep[r].ini && dy_tl < gr_rep[r].fim)
            lista[n++] = r;
    int k = n, livre = 181 - topo;
    while (k > 0 && dy_alt_rep(lista[k - 1]) <= livre) livre -= dy_alt_rep(lista[--k]);
    y = topo;
    for (int j = k; j < n; j++) {
        int r = lista[j], hr = dy_alt_rep(r);
        for (int y2 = y; y2 < y + hr - 1 && y2 < 192; y2++) memset(d + y2 * 256 + 3, GU_CARD, 250);
        tw_str(d, 10, y + 4, ">", 1, GU_ED);
        dy_icone(d, 20, y + 1, 1 + gr_rep[r].icone);
        dy_texto(d, 40, y + 4, gr_rep[r].txt, 35, GU_TX);
        y += hr;
    }
    tw_str(d, 256 - 13 * FONT_W - 4, 183, "touch: next >", 13, GU_ED);
    dmaCopy(d, sub_gfx, 256 * 192);
}

static void dy_tl_abre(void)
{
    // CleanAll e a janela trancada; a musica da timeline.
    bgm_outra("bgm_grand.raw");            /* BGM_ending_grand */
    FILE *f = fs_mount() ? fopen("grand.dat", "rb") : NULL;
    if (f) {
        fseek(f, 0, SEEK_END);
        long n = ftell(f);
        fseek(f, 0, SEEK_SET);
        dy_dat = (uint8_t *)malloc((size_t)n);
        if (dy_dat && fread(dy_dat, 1, (size_t)n, f) != (size_t)n) { free(dy_dat); dy_dat = NULL; }
        fclose(f);
    }
    dy_est = fs_mount() ? fopen("estatua.dat", "rb") : NULL;
    if (dy_est) {
        uint8_t h[12];
        if (fread(h, 1, 12, dy_est) == 12) {
            dy_est_w = h[4] | (h[5] << 8);  dy_est_h = h[6] | (h[7] << 8);
            dy_est_nt = h[8] | (h[9] << 8); dy_est_na = h[10] | (h[11] << 8);
            uint16_t pe[16];
            if (fread(pe, 2, 16, dy_est) == 16)
                for (int i = 1; i < 16; i++) dy_pal_c[GP_EST + i - 1] = pe[i];
            dy_est_px = (uint8_t *)malloc((size_t)dy_est_w * dy_est_h);
        }
    }
    // A paleta de baixo: as fotos e os icones, e a janela do Poketter.
    memset(dy_pal_b, 0, sizeof dy_pal_b);
    if (dy_dat) memcpy(dy_pal_b, dy_dat + 10, 256);
    dy_pal_b[GU_FUNDO] = ARGB16(1, 26, 24, 30);
    dy_pal_b[GU_CARD]  = ARGB16(1, 31, 31, 31);
    dy_pal_b[GU_TX]    = ARGB16(1, 6, 4, 12);
    dy_pal_b[GU_NOME]  = ARGB16(1, 15, 10, 24);
    dy_pal_b[GU_ED]    = ARGB16(1, 20, 18, 26);
    dy_pal_b[GU_RT]    = ARGB16(1, 4, 20, 10);
    dy_pal_b[GU_FAV]   = ARGB16(1, 28, 10, 18);
    dmaCopy(kk(dy_pal_b), BG_PALETTE_SUB, 256 * 2);
    dt_pal = dy_pal_b;

    // A tela de cima vira 3D: BG3 o fundo, BG0 o tunel, BG2 as estatuas.
    videoSetMode(MODE_5_3D);
    bgShow(bg_cima);
    bgShow(2);
    bgSetPriority(2, 0);
    bgSetPriority(0, 1);
    bgSetPriority(bg_cima, 2);
    REG_BLDCNT = BLEND_ALPHA | BLEND_SRC_BG2 | BLEND_DST_BG0 | BLEND_DST_BG3;
    REG_BLDALPHA = (0 << 8) | 16;
    glInit();
    glEnable(GL_ANTIALIAS);
    glClearColor(0, 0, 0, 0);                   /* transparente: o BG3 aparece */
    glClearPolyID(63);
    glClearDepth(0x7FFF);
    glViewport(0, 0, 255, 191);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(30, 256.0f / 192.0f, 0.1f, 60);
    dy_lv = -1; dy_rolo = 0; dy_giro = 0; dy_est_q = -1;
    dy_vbl0 = vbl_count; dy_t = 0;
    dy_tl = 0; dy_espera = 0;
    dy_toques = 0; dy_toque_on = 1;
    clear_b(band_gfx, 0);
    dy_paleta_cima(0);
    dy_fundo();
    state = ST_GRAND; t = 0;
}

static void dy_part_fecha(void);
static void dy_tl_fecha(void)
{
    // Volta a tela de cima ao 2D de sempre, do jeito que o main() a deixou.
    videoSetMode(MODE_5_2D);
    bgShow(bg_cima);
    bgHide(2);
    bgSetPriority(2, 0);
    bgSetPriority(bg_cima, 1);
    REG_BLDCNT = BLEND_ALPHA | BLEND_SRC_BG2 | BLEND_DST_BG3;
    REG_BLDALPHA = (4 << 8) | 12;
    clear_b(band_gfx, 0);
    if (dy_est) { fclose(dy_est); dy_est = NULL; }
    if (dy_est_px) { free(dy_est_px); dy_est_px = NULL; }
    if (dy_dat) { free(dy_dat); dy_dat = NULL; }
}

// Quanto tempo segurar o que acabou de aparecer no instante tl.
static int dy_leitura(int tl)
{
    int n = 0, p = -1;
    for (int i = 0; i < N_GR_POST; i++)
        if (gr_post[i].ini == tl) {
            p = i;
            n += 90 + 2 * (int)strlen(gr_post[i].txt) + (gr_post[i].foto >= 0 ? 45 : 0);
        }
    if (p < 0) p = dy_post_no_ar();
    for (int r = 0; r < N_GR_REP; r++)
        if (gr_rep[r].ini == tl && gr_rep[r].post == p && gr_rep[r].txt[0])
            n += 30 + 3 * (int)strlen(gr_rep[r].txt) / 2;
    return n;
}

// O proximo instante em que algo entra ou sai da timeline.
static int dy_proximo(int tl)
{
    int m = DY_JANELA;
    for (int i = 0; i < N_GR_POST; i++) {
        if (gr_post[i].ini > tl && gr_post[i].ini < m) m = gr_post[i].ini;
        if (gr_post[i].fim > tl && gr_post[i].fim < m) m = gr_post[i].fim;
    }
    for (int r = 0; r < N_GR_REP; r++) {
        if (gr_rep[r].ini > tl && gr_rep[r].ini < m) m = gr_rep[r].ini;
        if (gr_rep[r].fim > tl && gr_rep[r].fim < m) m = gr_rep[r].fim;
    }
    return m;
}

// A timeline anda com o tempo real, mas para o tempo de ler cada coisa nova;
// um toque pula direto ao proximo evento.
static void dy_avanca_tl(void)
{
    int pula = 0;
    if (dy_toques) { dy_toques = 0; pula = 1; }
    if (dy_espera > 0 && !pula) { dy_espera -= dy_dq; return; }
    dy_espera = 0;
    int prox = dy_proximo(dy_tl);
    int passo = pula ? prox - dy_tl : dy_dq;
    if (dy_tl + passo >= prox) {
        dy_tl = prox;
        dy_espera = dy_leitura(prox);
    } else {
        dy_tl += passo;
    }
}

static void dy_tick(void)
{
    if (!dy_on) return;
    if (dy_fase == 0) {                          /* as quatro falas */
        dy_t++;
        int espera = jn_espera(fim_grand[dy_f]);
        if (dy_t < espera && !jn_pula) return;
        dy_t = 0;
        jn_add(0, JK_GRAND, dy_f, 0, 0);
        sfx(SND_JINE_RECEIVE);
        // PlayBgmByType(BGM_endng_normal) logo depois da primeira fala
        if (dy_f == 0) bgm_outra("bgm_endnorm.raw");
        jn_scroll = 0;
        if (++dy_f >= N_GRAND) {
            dy_fase = 1;
            dy_opc = 0;
            jn_resv = jn_resv_opc(1);
        }
        draw_jine();
        return;
    }
    if (dy_fase == 3) {
        int agora = (int)(vbl_count - dy_vbl0);
        dy_dq = agora - dy_t;
        if (dy_dq < 1) dy_dq = 1;
        dy_t = agora;
        dy_part_live();
        // BloomLight: no jogo o sorteio por quadro entra com peso 0,17 e mal se
        // ve; no DS, em degraus de 1/16, virava pisca-pisca. Fica de fora.
        return;
    }
    if (dy_fase != 2) return;
    {
        int agora = (int)(vbl_count - dy_vbl0);
        dy_dq = agora - dy_t;
        if (dy_dq < 1) dy_dq = 1;
        dy_t = agora;
    }
    dy_avanca_tl();
    int lv = dy_nivel();
    if (lv != dy_lv) { dy_lv = lv; dy_paleta_cima(lv); }
    // Os parametros do nivel (perfis LV1..LV8). Do LV4 em diante o
    // VaporWaveAnimator pulsa tudo a 1,5 batida por segundo.
    int anim = lv >= 3;
    int num = (dy_t * 3 / 2) % 60, sv = num * 2 > 60 ? 60 : num * 2;   /* 0..60 */
    {   // As ondas derivam sem parar; a cada ~4 s sorteia so a velocidade da
        // deriva, que muda aos poucos. Nunca repete e nunca salta.
        static int va = 40, vb = -30, ava = 40, avb = -30, troca = 0;
        if ((troca -= dy_dq) <= 0) {
            troca = 200 + rand() % 120;
            ava = rand() % 121 - 60;
            avb = rand() % 121 - 60;
        }
        va += (ava - va) / 16;
        vb += (avb - vb) / 16;
        dy_fa = (dy_fa + va * dy_dq) & 0x7FFF;
        dy_fb = (dy_fb + vb * dy_dq) & 0x7FFF;
    }
    // VaporWaveAnimatorRand (LV7, LV8): um valor novo a cada quadro.
    if (lv >= 7) sv = rand() % 61;
    int speed, esc, tw, tam, rot;
    if (anim) {
        speed = (4 * DY_FX * (60 - sv) + DY_FX * sv) / 60;
        esc = (DY_FX * 16 / 10 * (60 - sv) + DY_FX * 6 / 10 * sv) / 60;
        tw = (DY_FX * 16 / 10 * (60 - sv) + DY_FX * sv) / 60;
        tam = (sv * (dy_est_nt - 1) + 30) / 60;            /* voxel 0,3 -> 0,04 */
        rot = (int)((4 * (60 - sv) + sv / 2) * 180 * 64 / 60 / 60);
        // o Gyaku (LV6G) nao mexe na velocidade: fica a do perfil, -1,05
        if (lv == 6) rot = -105 * 180 * 64 / 100 / 60;
    } else {
        speed = DY_FX * 213 / 100;
        esc = DY_FX * 63 / 100;
        tw = DY_FX * 16 / 10;
        tam = 2;                                             /* voxel 0,142 */
        rot = 49 * 180 * 64 / 100 / 60;
    }
    uint16_t linha = lv >= 8 ? RGB15(30, 16, 23) : RGB15(0, 17, 31);
    // sphereColor: do magenta (10, 0, 4) ao ciano (0, 4, 4) com a batida. No
    // Rand o sorteio cru trocava a cor das bolinhas a cada quadro (o roxo
    // piscando): a cor segue um filtro, como os paineis.
    int sve = sv;
    {
        static int fe = 0;
        if (lv >= 7) { fe += (sv - fe) / 8; sve = fe; } else fe = sv;
    }
    uint16_t esfera = anim ? RGB15(31 * (60 - sve) / 60, 31 * sve / 60, 12 + 19 * sve / 60)
                           : RGB15(15, 28, 31);
    // No DS o pulso inteiro, a esta distancia, parecia um laco curto: metade
    // da velocidade e metade da variacao da batida no tunel.
    speed /= 2;
    esc = (esc + DY_FX * 63 / 100) / 2;
    tw = (tw + DY_FX * 13 / 10) / 2;
    {   // o terreno segue o alvo devagar: a batida vira respiracao
        static int fsp = -1, fes, ftw;
        if (fsp < 0) { fsp = speed; fes = esc; ftw = tw; }
        fsp += (speed - fsp) / 12;
        fes += (esc - fes) / 12;
        ftw += (tw - ftw) / 12;
        speed = fsp; esc = fes; tw = ftw;
    }
    dy_terreno(speed, esc, tw, linha, esfera);
    {   // No Rand o valor muda a cada quadro: os paineis o seguem por um
        // filtro, senao o losango e o coracao piscavam de tamanho.
        static int pn = 0;
        int alvo = lv >= 7 ? (sv > 59 ? 59 : sv) : num;
        if (lv >= 7) { pn += (alvo - pn) / 8; alvo = pn; } else pn = alvo;
        dy_paineis(alvo, lv, anim);
    }
    glFlush(0);
    dy_estatuas(tam, rot);
    // HappyParticle: 32 x 0,276 no LV6..LV7, 76 x 0,97 no LV8 (no DS, 8 e 24).
    if (lv >= 5) { dy_part_abre(); dy_part_tique(lv >= 8 ? 24 : 8); }
    // SidePanelStatue.intensity: a estatua aparece aos poucos conforme o nivel.
    {
        static const uint8_t INT16[9] = { 2, 6, 2, 2, 12, 11, 11, 11, 11 };
        int e = INT16[lv];
        REG_BLDALPHA = ((16 - e) << 8) | e;
    }
    // Os flashes de ruido (PostEffectManagernoise): a imagem de cima treme.
    {
        static int resta = 0, visto = -1;
        if (dy_tl == 0) visto = -1;
        for (int i = 0; i < N_GR_RUIDO; i++)
            if (i > visto && dy_tl >= gr_ruido[i][0]) {
                visto = i;
                resta = gr_ruido[i][1] - gr_ruido[i][0];
            }
        int ru = resta > 0;
        if (resta > 0) resta -= dy_dq;
        bgSetScroll(bg_cima, ru ? (rand() % 17) - 8 : 0, 0);
        bgSetScroll(2, ru ? (rand() % 17) - 8 : 0, 0);
        bgUpdate();
    }
    if (dy_dat) dy_desenha_tl();
    if (dy_tl >= DY_JANELA) {
        dy_toque_on = 0;
        // LiveDark e a Ending_Grand_haishin: sem transformacao.
        bgSetScroll(bg_cima, 0, 0);
        bgSetScroll(2, 0, 0);
        bgUpdate();
        dy_tl_fecha();
        dy_fase = 3;
        live_sel = scr_live = LIVE_GRAND;
        enter_live();
    }
}

/* LiveScenario.EndScenario: ObiActive(true) e ResetShader(). E aqui que o
   Kakusei sai - a area de trabalho volta a cor normal, o que da para ver no
   video quando a figura aparece - e com ele some a banda estreita que o Magic
   Paper tinha deixado na musica. */
static void kg_pos_live(void)
{
    kg_fase = 1; kg_vbl = vbl_count;
    clear_b(band_gfx, 0);
    bgHide(2);
    kakusei = 0;
    bgm_band = 0;
}

// A janela de imagem, maximizada: a figura na tela de cima e o corpo da janela
// na de baixo, que e onde a cartela cabe.
static void kg_figura(void)
{
    if (!kyouso_img(mt_buf, pal_kg)) {
        // Sem o arquivo a cena continua: branco no lugar da figura.
        memset(mt_buf, 0, 256 * 192);
        for (int i = 0; i < 256; i++) pal_kg[i] = ARGB16(1, 31, 31, 31);
    }
    // A barra de titulo vai na tela de CIMA, que e onde a figura esta - e ela
    // cabe exatamente na tarja branca de cima do 16:9. A figura usa 1..200,
    // entao a barra leva tres indices dos que sobram.
    pal_kg[KG_C_BAR] = pal_bottom[C_PANELBG];
    pal_kg[KG_C_ED]  = pal_bottom[C_PANELED];
    pal_kg[KG_C_TX]  = pal_bottom[C_TEXT];
    fill_b(mt_buf, 0, 0, 256, KG_TOPO, KG_C_BAR);
    for (int x = 0; x < 256; x++) mt_buf[(KG_TOPO - 1) * 256 + x] = KG_C_ED;
    text_b(mt_buf, 4, 2, "Picture", KG_C_TX);
    mt_pend = 1;
    dmaCopy(kk(pal_kg), BG_PALETTE, 256 * 2);

    uint8_t *vram = sub_gfx;
    sub_gfx = dt_buf;
    fill_b(sub_gfx, 0, 0, 256, 192, C_PANEL);
    sub_gfx = vram;
    dt_pal = pal_bottom;
    dt_pend = 1;
}

static void kg_tick(void)
{
    if (!kg_on || kg_fase == 0) return;
    int dt = (int)(vbl_count - kg_vbl);

    if (kg_fase == 1) {                   /* MIDDLE com o ultimo quadro */
        if (dt < KG_ESPERA) return;
        kg_vbl = vbl_count;
        kg_fase = 2;
        kg_figura();
        sfx(SND_UI_CONFIRM);
        return;
    }

    if (kg_fase == 2) {                   /* SLOW + SLOW*5 lendo a figura */
        if (dt < KG_FIG + KG_LER || fim_dlg) return;
        fim_dlg = 1;
        draw_fim_dlg(dt_buf);
        dt_pend = 1;
        return;
    }
}

/* A linha do tempo do Nerdy Girl Overload: uma coluna so atravessando as duas
   telas, o post mais novo no topo, o mais velho caindo fora embaixo. Nao ha
   rolagem porque o original tambem nao rola - ele segura a vista no topo.

   A coluna e estreita de proposito: as bordas sao das motosserras. 144 px dao
   22 colunas de texto, medido com a fonte do port antes de escrever isto. */
/* A altura do cabecalho ate a primeira linha de texto: 2 de folga, a faixa de
   12 com o avatar, e mais 2. */
#define NG_CAB     16
/* A moldura da janela do Poketter, medida no tweet_bg: 3 px de roxo, agua e
   roxo em volta de um corpo quase branco. Sao indices do tweet_pal, e por isso
   a paleta da vista e a do Poketter. */
#define TL_ROXO    77
#define TL_AGUA    11
#define TL_CORPO    2
#define TL_BORDA    3            /* espessura da moldura */
#define TL_TXT      (TL_BORDA + 6)   /* margem do texto dentro da janela */
static uint16_t pal_ng[256];


/* Quantas linhas o corpo do post ocupa. */
static int ng_linhas(const char *m)
{
    int n = 0;
    while (*m) {
        int w = wrap_one(m, tl_cols);
        m += w;
        while (*m == ' ') m++;
        n++;
    }
    return n ? n : 1;
}

/* Desenha um post na coluna. Devolve a altura que ele ocupou. `y` pode ser
   negativo ou passar do fim: quem recorta e o pxb de cada tela. */
static int ng_post(uint8_t *b, int dy, int y, int i)
{
    const tweet_t *p = &tweets[i];
    int lin = ng_linhas(p->body);
    // Depois do texto vem a linha de icones (10 px) e o risco, com dois pixels
    // de folga em cada junta e tres antes do post seguinte.
    int alt = NG_CAB + lin * 9 + 15;
    // A faixa da conta, igual a do Poketter: fundo roxo, avatar, nome em
    // branco e arroba em cinza-claro. O que nao couber na largura da coluna e
    // cortado - na do Nerdy Girl, entre as motosserras, a arroba nao entra.
    {
        int fy = y - dy + 2;
        fill_b(b, tl_x + TL_BORDA, fy, tl_w - 2 * TL_BORDA, TW_HEAD, C_PANEL);
        tw_sprite(b, tl_x + TL_BORDA + 3, fy, TWO_AV(p->who), TW_AV, TW_AV);
        int cabe = (tl_w - 2 * TL_BORDA - 22) / FONT_W;
        int tx = tl_x + TL_BORDA + 19;
        const char *nome = TW_NAME[p->who], *arr = TW_HANDLE[p->who];
        int n = 0; while (nome[n]) n++;
        int a = 0; while (arr[a]) a++;
        // Cortar no meio da palavra ficava feio ("OMGkawaii Angel-cha"), entao
        // o cabecalho escolhe o que cabe inteiro. Na coluna estreita do Nerdy
        // Girl so a arroba entra - e ela identifica a conta do mesmo jeito.
        if (n + 1 + a <= cabe) {
            for (int i = 0; i < n; i++)
                draw_char_b(b, tx + i * FONT_W, fy + 2, nome[i], C_BAR);
            for (int i = 0; i < a; i++)
                draw_char_b(b, tx + (n + 1 + i) * FONT_W, fy + 2, arr[i],
                            C_PANELBG);
        } else if (n <= cabe) {
            for (int i = 0; i < n; i++)
                draw_char_b(b, tx + i * FONT_W, fy + 2, nome[i], C_BAR);
        } else {
            for (int i = 0; i < a && i < cabe; i++)
                draw_char_b(b, tx + i * FONT_W, fy + 2, arr[i], C_BAR);
        }
    }
    const char *m = p->body;
    for (int l = 0; l < lin && *m; l++) {
        int w = wrap_one(m, tl_cols);
        for (int j = 0; j < w; j++)
            draw_char_b(b, tl_x + TL_TXT + j * FONT_W,
                        y - dy + NG_CAB + l * 9, m[j], C_TEXT);
        m += w;
        while (*m == ' ') m++;
    }
    // A linha de retweet e favorito, nas cores do proprio Poketter: o retweet
    // azul e o favorito vermelho (tw_draw_post faz assim). Estava em C_TRACK,
    // que na paleta de baixo e o trilho vazio da barra de progresso - a dois
    // passos de 31 da cor do painel, ou seja, invisivel.
    {
        char nb[12];
        int yy = y - dy + NG_CAB + lin * 9 + 2;
        // Os icones de retweet e coracao da propria tira do Poketter, com a
        // contagem ao lado - a conta trancada mostra um traco no lugar.
        int rx = tl_x + TL_TXT, fx = tl_x + TL_TXT + 60;
        tw_sprite(b, rx, yy - 1, TWO_IC(0), TW_IC, TW_IC);
        tw_sprite(b, fx, yy - 1, TWO_IC(1), TW_IC, TW_IC);
        if (p->who) {
            text_b(b, rx + 12, yy, "-", C_GOOD_BLUE);
            text_b(b, fx + 12, yy, "-", C_HEART);
        } else {
            utoa_r((unsigned)p->rt, nb);
            text_b(b, rx + 12, yy, nb, C_GOOD_BLUE);
            utoa_r((unsigned)p->fav, nb);
            text_b(b, fx + 12, yy, nb, C_HEART);
        }
    }
    // As respostas de hater, debaixo do post: um gancho, o icone de quem
    // respondeu e o texto. Na ordem da tl_rep, que ja e a da tela.
    {
        int tot = 0;
        for (int r = 0; r < N_TLREP; r++) if (tl_rep[r][0] == i) tot++;
        int vis = (i == tl_rep_post) ? tl_rep_vis : tot;
        int pula = tot - vis;           /* as que ainda nao chegaram */
        int yy = y + NG_CAB + lin * 9 + 15;
        int tx = tl_x + TL_TXT + 30;
        int cols = (tl_x + tl_w - TL_BORDA - 4 - tx) / FONT_W;
        for (int r = 0; r < N_TLREP; r++) {
            if (tl_rep[r][0] != i) continue;
            if (pula > 0) { pula--; continue; }
            const twcom_t *cm = &tw_coms[tl_rep[r][1]];
            int nl = 0;
            for (const char *m2 = cm->body; *m2; nl++) {
                m2 += wrap_one(m2, cols);
                while (*m2 == ' ') m2++;
            }
            int h = nl * 9 > TW_COM_AV ? nl * 9 : TW_COM_AV;
            int gy = yy - dy;
            int gx = tl_x + TL_TXT + 3;
            for (int k = 0; k < 6; k++) pxb(b, gx, gy + 2 + k, C_PANELED);
            for (int k = 0; k < 6; k++) pxb(b, gx + k, gy + 7, C_PANELED);
            tw_sprite(b, tl_x + TL_TXT + 11, gy, TWO_COM(cm->icon),
                      TW_COM_AV, TW_COM_AV);
            const char *m2 = cm->body;
            for (int l = 0; l < nl && *m2; l++) {
                int w = wrap_one(m2, cols);
                for (int j = 0; j < w; j++)
                    draw_char_b(b, tx + j * FONT_W, gy + 1 + l * 9, m2[j], C_TEXT);
                m2 += w;
                while (*m2 == ' ') m2++;
            }
            yy += h + 4;
            alt += h + 4;
        }
    }
    // o risco que separa um post do outro
    for (int x = tl_x + TL_BORDA + 2; x < tl_x + tl_w - TL_BORDA - 2; x++)
        pxb(b, x, y - dy + alt - 2, C_PANELED);
    return alt;
}

/* A motosserra: qual quadro esta no ar, e se ja e o fever. As cores dela moram
   nos indices BAIXOS do pal_ng - nesta cena a coluna de posts so usa a faixa
   240+ da interface, entao 1..41 estao livres. */
#define NG_CS_X    0             /* onde a de baixo encosta na borda */
#define NG_CS_Y    0             /* ela cobre as duas telas inteiras */
#define NG_CS_COR 100            /* primeira cor dela no pal_ng: 100..139.
                                    Morava em 1, mas 1..70 e dos avatares. */
#define NG_CS_PASSO 6            /* seis vblanks por quadro: dez por segundo */
static int ng_cs = -1;           /* -1 = ainda nao subiu */
static int ng_fever = 0, ng_cs_t = 0;

/* Carimba a motosserra nas duas telas, espelhada na direita. */
static void ng_serra(void)
{
    if (ng_cs < 0) return;
    const uint8_t *p = chainsaw_img(ng_cs);
    for (int y = 0; y < CHAINSAW_H; y++) {
        int ys = NG_CS_Y + y;
        uint8_t *b = ys < 192 ? mt_buf : dt_buf;
        int yy = ys < 192 ? ys : ys - 192;
        if (ys < 0 || ys >= 384) continue;
        const uint8_t *l = p + y * CHAINSAW_W;
        for (int x = 0; x < CHAINSAW_W; x++) {
            uint8_t v = l[x];
            if (!v) continue;
            uint8_t c = (uint8_t)(NG_CS_COR + v - 1);
            pxb(b, NG_CS_X + x, yy, c);
            pxb(b, 255 - NG_CS_X - x, yy, c);
        }
    }
}

/* Monta o quadro: a lista limpa por baixo, a motosserra por cima. */
static void ng_quadro(void)
{
    memcpy(mt_buf, tw_top, 256 * 192);
    memcpy(dt_buf, tw_buf, 256 * 192);
    ng_serra();
    mt_pend = 1;
    dt_pend = 1;
    dt_pal = pal_ng;
    dmaCopy(kk(pal_ng), BG_PALETTE, 256 * 2);
}

/* Redesenha as duas telas com os `n` primeiros posts ja publicados. */
static void ng_lista(int n)
{
    for (int tela = 0; tela < 2; tela++) {
        uint8_t *b = tela ? tw_buf : tw_top;
        int dy = tela ? 192 : 0;
        clear_b(b, C_PRETO);
        // o corpo da janela, so na coluna
        // O corpo da janela e a moldura de 3 px. Ela e alta de DUAS telas,
        // entao a borda de cima so sai na tela de cima e a de baixo so na de
        // baixo: na dobra a janela segue reta.
        fill_b(b, tl_x, 0, tl_w, 192, TL_CORPO);
        for (int a = 0; a < TL_BORDA; a++) {
            uint8_t c = (a == 1) ? TL_AGUA : TL_ROXO;
            for (int yy2 = 0; yy2 < 192; yy2++) {
                pxb(b, tl_x + a, yy2, c);
                pxb(b, tl_x + tl_w - 1 - a, yy2, c);
            }
            for (int x = tl_x; x < tl_x + tl_w; x++) {
                if (!tela) pxb(b, x, a, c);
                else       pxb(b, x, 191 - a, c);
            }
        }
        // A barra de titulo so e DESENHADA na tela de cima - e uma janela so -,
        // mas a altura dela conta para as DUAS: o `y` e a coordenada dentro da
        // janela inteira, nao dentro da tela. Comecar a lista mais abaixo so em
        // cima punha as duas metades dez pixels fora de registro, e na dobra os
        // pedacos de cada linha de texto nao se encontravam.
        if (!tela) {
            fill_b(b, tl_x + TL_BORDA, TL_BORDA, tl_w - 2 * TL_BORDA,
                   TW_TITLE, C_PANEL);
            for (int x = tl_x + TL_BORDA; x < tl_x + tl_w - TL_BORDA; x++)
                pxb(b, x, TL_BORDA + TW_TITLE - 1, C_SEL);
            text_b(b, tl_x + TL_BORDA + 4, TL_BORDA, "Tweeter", C_BAR);
            botao_x(b, tl_x + tl_w - TL_BORDA - 13, TL_BORDA, C_BAR);
        }
        int y = TL_BORDA + TW_TITLE + 1;
        for (int i = n - 1; i >= 0 && y - dy < 192; i--) {
            int alt = ng_post(b, dy, y, tl_src[i]);
            y += alt;
        }
    }
    if (tl_serra) {
        ng_quadro();              /* la a motosserra carimba por cima */
        return;
    }
    // Sem motosserra a lista vai direto pelo caminho do Poketter: os buffers
    // ja sao os dele.
    memcpy(pal_tw, pal_ng, 256 * 2);
    memcpy(pal_tw_top, pal_ng, 256 * 2);
    tw_pend = tw_top_pend = 1;
}

/* Abre a linha do tempo: escolhe a coluna, a lista e a paleta. */
static void tl_abre(const uint16_t *src, int x, int w, int serra)
{
    tl_on = 1;
    tl_serra = serra;
    tl_src = src;
    tl_x = x;
    tl_w = w;
    tl_cols = (w - 2 * TL_BORDA - 12) / FONT_W;
    // A paleta do proprio Poketter: ela ja traz a moldura (2, 11, 77), os
    // avatares (1..70), os icones e as cores de interface. Sem foto, o bloco
    // 80..226 fica livre - e dali que a motosserra tira os 100..139 dela.
    tw_palette(pal_ng, -1);
}

/* --- Ending_Meta (Rainbow Girl) ----------------------------------------
   Cinco Magic Paper, e ao anoitecer ela para de falar com o p-chan e passa a
   falar com o JOGADOR. Ver spec/rainbow_girl.md - as tres decisoes de porte
   estao no cabecalho do tools/patch_rainbow.py. */
#define RB_A   132               /* Constants.MIDDLE: a lavagem assenta */
#define RB_B   (RB_A + 300)      /* 5 s: os atalhos comecam a girar */
#define RB_C   (RB_B + 240)      /* 4 s: o papel de parede apaga */
#define RB_D   (RB_C + 180)      /* 3 s: a barra de tarefas some */
#define RB_E   (RB_D + 120)      /* 2 s */
#define RB_F   (RB_E + 60)       /* 1 s: comeca a transmissao */
#define RB_CRESCE 3600           /* 60 s de escala */
#define RB_H0   90               /* altura dela ao comecar */
#define RB_H1  540               /* e no fim: seis vezes */
#define RB_CHAR 18               /* 0,3 s por caractere, como o Speak() */
#define RB_PAUSA 132             /* MIDDLE no fim de cada fala */
#define RB_FIM  264              /* Constants.SLOW antes da tela azul */
#define RB_PASSO 6               /* a tela de cima e refeita a 10 Hz */
#define RB_MOLD  10              /* a faixa de ondulado em volta da janela */
#define RB_C_MIOLO 199           /* o claro do miolo, posto no pal_meta */
#define RB_LEG_Y 116             /* onde comeca a tarja da legenda */
static int rb_on = 0, rb_fase = 0, rb_f = 0, rb_t = 0, rb_ch = 0;
static int rb_esc = -1;          /* qual parada de escolha esta no ar */
static unsigned rb_vbl = 0;
static uint16_t pal_meta[256];
/* A tela de baixo tem paleta PROPRIA: a tarja da legenda precisa de uma cor que
   a paleta da area de trabalho nao tem, e mexer nela direto estragaria o papel
   de parede depois (o bottom_pix usa 1..220). */
static uint16_t pal_rb[256];
#define RB_C_TARJA 100           /* o roxo da tarja, medido no original */
#define RB_C_TXT   101           /* o branco DELA - o C_BAR e da barra de titulo */

/* A tela de cima: os aneis e ela por cima, ou a mao no fim. */
static void rb_topo(void)
{
    if (rb_f >= META_MAO) return;          /* a mao ja esta na tela, parada */
    // A tela de cima E a janela do cast. No original o ondulado fica DO LADO DE
    // FORA dela: por dentro o fundo e claro, e e sobre ele que ela aparece. Eu
    // desenhava os aneis atras dela, o que a afogava. Agora eles ficam so na
    // moldura, e o miolo e o claro da janela.
    fx_psyche(mt_buf, (int)vbl_count);
    fill_b(mt_buf, RB_MOLD, RB_MOLD, 256 - 2 * RB_MOLD, 192 - 2 * RB_MOLD,
           RB_C_MIOLO);
    // A escala: da altura RB_H0 a RB_H1 ao longo de um minuto. A ancora e o
    // ROSTO - a fonte (80,45) cai sempre no centro da tela -, senao o
    // enquadramento do fim sairia dela.
    int p = (int)(vbl_count - rb_vbl);
    if (p > RB_CRESCE) p = RB_CRESCE;
    int h = RB_H0 + (RB_H1 - RB_H0) * p / RB_CRESCE;
    if (h < 1) h = 1;
    int passo = (META_BH << 8) / h;        /* fonte por pixel de destino */
    for (int y = 0; y < 192; y++) {
        int sy = 45 + (((y - 96) * passo) >> 8);
        if (sy < 0 || sy >= META_BH) continue;
        const uint8_t *l = tw_top + sy * META_BW;
        uint8_t *d = mt_buf + y * 256;
        for (int x = 0; x < 256; x++) {
            int sx = 80 + (((x - 128) * passo) >> 8);
            if (sx < 0 || sx >= META_BW) continue;
            uint8_t v = l[sx];
            if (v) d[x] = v;
        }
    }
    mt_pend = 1;
}

/* So a tarja da legenda. E ela que muda a cada caractere: redesenhar a tela
   inteira a cada letra derrubava o quadro abaixo dos 60 Hz, e a cena - que ja e
   longa - esticava um terco. */
static void rb_legenda(void)
{
    fill_b(dt_buf, 4, RB_LEG_Y, 248, 34, RB_C_TARJA);   /* o roxo do original */
    if (rb_f < N_META) {
        const char *m = fim_meta[rb_f];
        int col = 0, lin = 0;
        for (int i = 0; m[i] && i < rb_ch; i++) {
            if (col >= 40) { col = 0; lin++; }
            draw_char_b(dt_buf, 6 + col * FONT_W, RB_LEG_Y + 3 + lin * 10,
                        m[i], RB_C_TXT);
            col++;
        }
    }
    dt_pend = 1;
    dt_pal = pal_rb;
}

/* A tela de baixo inteira: a janela da propria transmissao. */
static void rb_baixo(void)
{
    char nb[12];
    clear_b(dt_buf, C_PANELBG);
    fill_b(dt_buf, 0, 0, 256, 12, C_PANEL);
    text_b(dt_buf, 4, 2, "* live", C_BAR);
    text_b(dt_buf, 4, 15, fim_meta_tit, C_TEXT);
    // Live.cs: com este final no ar o contador de espectadores fica em ZERO e a
    // barra de progresso para. O chat nao recebe nada - e o assunto da cena.
    text_b(dt_buf, 4, 25, "0 watching now  -  DAY", C_TEXT);
    utoa_r((unsigned)day, nb);
    text_b(dt_buf, 4 + 23 * FONT_W, 25, nb, C_TEXT);
    for (int x = 2; x < 254; x++) pxb(dt_buf, x, 36, C_PANELED);

    // os botoes das paradas de escolha
    if (rb_esc >= 0) {
        int n = (rb_esc == 2) ? 2 : 1;
        for (int b = 0; b < n; b++) {
            int y = 156 + b * 18;
            fill_b(dt_buf, OPC_X, y, OPC_W, 16, C_PANELBG);
            for (int i = 0; i < OPC_W; i++) {
                pxb(dt_buf, OPC_X + i, y, C_SEL);
                pxb(dt_buf, OPC_X + i, y + 15, C_SEL);
            }
            text_b(dt_buf, OPC_X + 8, y + 4,
                   fim_meta_op[rb_esc + b], C_TEXT);
        }
    }
    rb_legenda();                /* ela desenha a tarja e levanta o pend */
}

static void rb_comeca(void)
{
    rot_on = 0;
    rot_atalhos = 0;             /* SetShortcutState(false) */
    n_toast = 0;
    fim_atual = FIM_META;
    fim_dlg = 0;
    rb_on = 1; rb_fase = 0; rb_f = 0; rb_t = 0; rb_ch = 0; rb_esc = -1;
    ev_on = 0; ev_opc = -1; ev_pend = -1; jn_resv = 0;
    arco = 1; arco_w = 56;
    // O ramo Psyche do ShaderAudioFader: o som fica distorcido a cena inteira,
    // como no Magic Paper.
    bgm_band = 1;
    dirty = 1;
    state = ST_DESKTOP; t = 0;
    draw_desktop();
}

/* Acabada a transformacao, a transmissao comeca. Chamada pelo ST_BANK. */
static void rb_cast(void)
{
    rb_fase = 1; rb_t = 0; rb_f = 0; rb_ch = 0;
    rb_vbl = vbl_count;
    // A arte: o corpo vai para o buffer do Poketter, que esta livre.
    memcpy(pal_meta, pal_top, 256 * 2);
    meta_body(tw_top, pal_meta);
    for (int i = 0; i < PSY_N; i++) {
        // Medido no video do original, no MESMO ponto da cena: o fundo fica
        // em luminancia ~130/255 (16 de 31) e saturacao 0,12..0,21. Ou seja
        // cinza medio com um tom de cor, e nao o arco-iris que eu tinha posto -
        // a primeira versao media 0,26 de saturacao e 176 de luminancia.
        int h = i * 6 * 64 / PSY_N;
        int r = 16 + (SN(h) * 6 >> 8);
        int gg = 16 + (SN(h + 21) * 6 >> 8);
        int b = 16 + (SN(h + 42) * 6 >> 8);
        pal_meta[PSY0 + i] = (uint16_t)(0x8000 | (b << 10) | (gg << 5) | r);
    }
    // O claro do miolo da janela, medido no video do original: (225,219,230).
    pal_meta[RB_C_MIOLO] = ARGB16(1, 27, 26, 28);
    // E a tarja da legenda: (100,75,205), o violeta medido no original.
    memcpy(pal_rb, pal_bottom, 256 * 2);
    pal_rb[RB_C_TARJA] = ARGB16(1, 12, 9, 24);
    // O branco da legenda tem indice PROPRIO: pintar o C_BAR de branco apagava
    // o "* live" da barra de titulo, que e clara e usa o mesmo indice.
    pal_rb[RB_C_TXT] = ARGB16(1, 31, 31, 31);
    memcpy(pal_top, pal_meta, 256 * 2);
    bgm_outra("bgm_emo.raw");   /* BGM_event_emo */
    state = ST_DESKTOP; t = 0;
    rb_baixo();
}

static void rb_tick(void)
{
    if (!rb_on) return;
    rb_t++;
    // O peso oscila a cada quadro, como o Update() do original.
    arco = (arco + 1) & 63;
    if (!arco) arco = 1;
    arco_w = 51 + (rand() % 14);
    if (rb_fase != 4) {          /* na transformacao quem manda e o ST_BANK */
        dmaCopy(kk(pal_top), BG_PALETTE, 256 * 2);
        dmaCopy(kk(rb_fase >= 1 ? pal_rb : pal_bottom), BG_PALETTE_SUB,
                256 * 2);
    }

    if (rb_fase == 0) {
        // A mesa se desfazendo. Depois do papel de parede apagar quem desenha a
        // tela de baixo somos nos, entao a barra de tarefas ja sai junto.
        if (rb_t >= RB_C) {
            // CloseApp(Webcam) + MainPanel preto: as DUAS telas apagam. Sem
            // isto a webcam ficava no ar ate a transmissao comecar.
            clear_b(dt_buf, C_PRETO);
            clear_b(mt_buf, C_PRETO);
            mt_pend = 1;
        } else {
            draw_desktop();
        }
        dt_pend = 1;
        dt_pal = pal_bottom;
        if (rb_t >= RB_F) {
            // NewWindow(AppType.Bank): a TRANSFORMACAO. No video ela toca numa
            // janela entre 7:44 e 7:52, antes de a transmissao comecar - eu
            // tinha pulado por achar que era so a janela do banco. O port ja
            // tem a sequencia inteira no ST_BANK; quando ela acabar, quem
            // assume e o rb_cast, e nao o enter_live de sempre.
            rb_fase = 4;
            enter_bank();
            // A mesa ja se desfez: a transformacao toca sobre o preto, e nao
            // sobre o Task Manager que o draw_bank_bottom repoe.
            clear_b(dt_buf, C_PRETO);
            dt_pend = 1;
        }
        return;
    }

    if (rb_fase == 4) return;    /* a transformacao esta tocando */

    if (rb_fase == 1) {
        if ((rb_t % RB_PASSO) == 0) rb_topo();
        if (rb_esc >= 0) return;            /* esperando o toque */
        if (rb_f >= N_META) {
            if (rb_t >= RB_FIM) {
                rb_on = 0; arco = 0;
                enter_gameover(FIM_META);
            }
            return;
        }
        const char *m = fim_meta[rb_f];
        int n = 0; while (m[n]) n++;
        if (rb_ch < n) {
            if ((rb_t % RB_CHAR) == 0) { rb_ch++; rb_legenda(); }
            return;
        }
        if (rb_t < n * RB_CHAR + RB_PAUSA) return;
        // A fala acabou: ou vem uma parada de escolha, ou a proxima.
        if (rb_f == META_OP1) { rb_esc = 0; rb_baixo(); return; }
        if (rb_f == META_OP2) { rb_esc = 1; rb_baixo(); return; }
        if (rb_f == META_OP3) { rb_esc = 2; rb_baixo(); return; }
        rb_f++; rb_ch = 0; rb_t = 0;
        if (rb_f == META_MAO) {
            // O corpo sai e entra a mao: uma tela cheia, com paleta propria.
            meta_hand(mt_buf, pal_meta);
            memcpy(pal_top, pal_meta, 256 * 2);
            mt_pend = 1;
        }
        rb_baixo();
        return;
    }
}

/* O toque num dos botoes. As duas ultimas opcoes dao no mesmo. */
static void rb_escolhe(int b)
{
    (void)b;
    rb_esc = -1;
    rb_f++; rb_ch = 0; rb_t = 0;
    rb_baixo();
}

/* --- Ending_Jisatu (Blazing Hell) --------------------------------------
   O unico final que NAO termina. Ele nasce de uma conversa avulsa - o
   Event_Jisatumisui, que ja estava no port, sorteado com a escuridao acima de
   60 - e so a TERCEIRA resposta ("Okay.") o dispara; as outras duas sao saidas
   inofensivas que ate tiram um ponto de estresse.

   A tela azul aparece de verdade e conta como conquista, mas o clique devolve o
   jogador a mesma partida: no original isso e uma excecao dentro do
   EndingManager, aqui e uma segunda saida do ST_GAMEOVER. Depois vem a volta,
   com a webcam MAXIMIZADA, nove falas e o dia sendo pulado. */
#define BZ_FALA   66             /* Constants.FAST entre as duas despedidas */
#define BZ_ANTES  90             /* 1,5 s da volta ate a primeira fala */
#define BZ_FIM   132             /* Constants.MIDDLE: da ultima fala a tela azul */
static int bz_on = 0, bz_fase = 0, bz_f = 0, bz_t = 0;
/* A webcam maximizada. Ela fica MAIOR, e so: nada dela pode sair do quadro.
   Medido no proprio quadro do port, o cabelo vai de y=23 a y=191 - ou seja, ja
   encosta na borda de baixo - e de x=73 a x=185. O maior recorte 4:3 que
   preserva isso e 224x168 com a base rente, o que da 1,14x. A primeira versao
   usava 1,6x e cortava o topo da cabeca e as pontas das maria-chiquinhas.
   Com 224/256 e 168/192 a conta ainda e exata (7/8), entao nao ha distorcao. */
static int bz_zoom = 0;
#define BZ_CW 224
#define BZ_CH 168
#define BZ_CX ((256 - BZ_CW) / 2)
#define BZ_CY (192 - BZ_CH)
static int bz_af = 0, bz_ak = -1;

/* Compoe o quadro da webcam num buffer livre e amplia dali para a tela de cima.
   O buffer e o do Poketter, que nesta cena nao esta no ar. */
static void bz_tela(void)
{
    const anim_t *a = &ame_anims[anim_i];
    int want = -1;
    for (int i = 0; i < a->n_keys; i++) {
        if (a->keys[i].frame > bz_af) break;
        want = i;
    }
    if (++bz_af >= a->len) { bz_af = 0; bz_ak = -1; }
    if (want < 0 || want == bz_ak) return;
    bz_ak = want;
    memcpy(tw_top, anim_base(anim_i), 256 * 192);
    uint8_t p = a->keys[want].patch;
    const uint8_t *px = (p != ANIM_BASE && p < a->n_patches)
                        ? anim_pix(anim_i, p) : NULL;
    if (px) {
        const patch_t *q = &a->patches[p];
        for (int r = 0; r < q->h; r++)
            memcpy(tw_top + (q->y + r) * 256 + q->x, px + r * q->w, q->w);
    }
    for (int y = 0; y < 192; y++) {
        const uint8_t *l = tw_top + (BZ_CY + y * BZ_CH / 192) * 256 + BZ_CX;
        uint8_t *d = mt_buf + y * 256;
        for (int x = 0; x < 256; x++) d[x] = l[x * BZ_CW / 256];
    }
    mt_pend = 1;
}

/* A terceira resposta foi escolhida: faltam duas falas e entao a tela azul. */
static void bz_comeca(void)
{
    bz_on = 1; bz_fase = 0; bz_f = 0; bz_t = 0;
    bz_zoom = 0; bz_af = 0; bz_ak = -1;
}

/* O clique na tela azul: o jogo VOLTA. */
static void bz_volta(void)
{
    fim_atual = -1;              /* a partida continua */
    bz_fase = 2; bz_f = JISATU_VOLTA; bz_t = 0;
    bz_zoom = 1; bz_af = 0; bz_ak = -1;
    rot_atalhos = 0;             /* SetShortcutState(false) */
    // PlayAnim("stream_ame_smile"): o idle feliz, e a janela da webcam
    // MAXIMIZADA - que no port e a tela de cima ampliada.
    anim_set(1);
    set_top_pal(ame_anims[anim_i].pal);
    bz_tela();
    dt_pal = pal_bottom;
    dmaCopy(kk(pal_bottom), BG_PALETTE_SUB, 256 * 2);
    state = ST_DESKTOP; t = 0;
    dirty = 1;
}

static void bz_tick(void)
{
    if (!bz_on) return;
    if (bz_zoom) bz_tela();
    bz_t++;
    if (bz_fase == 0) {
        // A primeira resposta dela e postada pelo proprio ev_tick; estas duas
        // sao as que faltavam.
        if (ev_on) { bz_t = 0; return; }
        if (bz_t < BZ_FALA && !jn_pula) return;
        bz_t = 0;
        jn_add(0, JK_JISATU, bz_f, 0, 0);
        sfx(SND_JINE_RECEIVE);
        jn_scroll = 0;
        if (state == ST_JINE) draw_jine();
        else { jn_sumaho(); dirty = 1; }
        // A ultima fala precisa de um respiro: chamar a tela azul no MESMO
        // quadro em que ela e postada nao deixa ninguem le-la.
        if (++bz_f >= JISATU_VOLTA) { bz_fase = 4; bz_t = 0; }
        return;
    }
    if (bz_fase == 4) {
        if (bz_t < BZ_FIM) return;
        bz_fase = 1;
        // AchievementStatsUpdater + CallEnding: a tela azul, com o nome e o som
        // de sempre. O bz_on e que diz ao ST_GAMEOVER que este final tem uma
        // segunda saida.
        enter_gameover(FIM_JISATU);
        return;
    }
    if (bz_fase == 1) return;    /* esperando o clique na tela azul */
    if (bz_fase == 2) {
        if (bz_f == JISATU_VOLTA && bz_t < BZ_ANTES) return;
        const char *t2 = fim_jisatu[bz_f];
        if (bz_t < jn_espera(t2) && !jn_pula) return;
        bz_t = 0;
        jn_add(0, JK_JISATU, bz_f, 0, 0);
        sfx(SND_JINE_RECEIVE);
        jn_scroll = 0;
        // Com a conversa fechada cada fala vira notificacao no canto, como
        // qualquer mensagem dela. Sao NOVE e a bandeja guarda quatro, entao a
        // mais velha cai fora - no original elas tambem vao se empilhando
        // enquanto a webcam fica maximizada.
        if (state != ST_JINE && !jn_topo) {
            if (n_toast >= 4) {
                for (int i = 1; i < 4; i++) {
                    toast_chip[i - 1] = toast_chip[i];
                    toast_txt[i - 1] = toast_txt[i];
                }
                n_toast = 3;
            }
            toast_chip[n_toast] = 0;
            toast_txt[n_toast++] = t2;
        }
        if (state == ST_JINE) draw_jine();
        else dirty = 1;
        if (++bz_f >= N_JISATU) {
            // AddTimePassingNotifier(3): o periodo vai para o fim do dia, entao
            // o que aparece e o "Go to Tomorrow" - o dia corrente e pulado.
            time_pend = 3 - daypart;
            if (time_pend < 1) time_pend = 3;
            bz_fase = 3; bz_on = 0;
        }
        return;
    }
}

/* --- Ending_Jikka (So Close Yet So Far) --------------------------------
   A noite do dia 10 com menos de dez mil seguidores: a monetizacao nao saiu, o
   aluguel nao fecha e ela volta para a casa dos pais. E o final mais curto do
   jogo - duas falas, a cadeira vazia e a cartela -, e no original dura seis
   segundos. O jogo avisa dois dias antes, no dia 8, com o susto do aluguel. */
#define JIK_SAIDA 240            /* ela se levanta e sai do quarto */
#define JIK_SAIU  132            /* Constants.MIDDLE, da saida ate a cartela */
static int jk_on = 0, jk_f = 0, jk_t = 0, jk_fase = 0;

static void jk_comeca(void)
{
    rot_on = 0;
    rot_atalhos = 0;             /* SetShortcutState(false) */
    n_toast = 0;
    fim_atual = FIM_JIKKA;
    fim_dlg = 0;
    jk_on = 1; jk_f = 0; jk_t = 0; jk_fase = 0;
    // Se alguma conversa avulsa ainda estiver no ar, ela sai: a cena e
    // exclusiva, e as opcoes dela roubariam o toque da cartela.
    ev_on = 0; ev_opc = -1; ev_pend = -1; ev_i = -1; jn_resv = 0;
    bgm_outra("bgm_endkenjo.raw");  /* BGM_ending_kenjo */
    state = ST_JINE; t = 0;
    jn_pal_load();
    dmaCopy(kk(pal_jn), BG_PALETTE_SUB, 256 * 2);
    jn_scroll = 0;
    draw_jine();
}

static void jk_tick(void)
{
    if (!jk_on) return;
    jk_t++;
    if (jk_f < N_JIKKA) {
        int espera = jn_espera(fim_jikka[jk_f]);
        if (jk_t < espera && !jn_pula) return;
        jk_t = 0;
        jn_add(0, JK_JIKKA, jk_f, 0, 0);
        sfx(SND_JINE_RECEIVE);
        jn_scroll = 0;
        draw_jine();
        if (++jk_f >= N_JIKKA) {
            // SetBaseAnim("stream_ame_out_a"): ela se levanta e sai. O clipe
            // TEM de ser tocado quadro a quadro - chamar o live_cadeira_vazia
            // direto aqui so abria a vista e deixava ela sentada, porque o
            // live_open ainda nao tinha assentado quando o unico passo rodou.
            live_open();
            live_set_clip(CLIP_STREAM_AME_OUT_A, 0);
            live_af = 0; live_ak = -1;
            jk_fase = 1; jk_t = 0;
        }
        return;
    }
    if (jk_fase == 1) {
        live_clip_passo();
        if (jk_t < JIK_SAIDA) return;
        // Passada a saida, a cadeira fica vazia e assim continua.
        live_cadeira_vazia();
        jk_fase = 2; jk_t = 0;
        return;
    }
    if (jk_t >= JIK_SAIU && !fim_dlg) {
        fim_dlg = 1;
        draw_fim_dlg(jn_buf);
        jn_pend = 1;
    }
}

/* --- Ending_Yarisute (Nerdy Girl Overload) ------------------------------
   Dia 30 com meio milhao de seguidores e o amor abaixo de 80. A agencia MUUU
   leva a KAngel, e o que sobra do p-chan e ver pela linha do tempo o namorado
   streamer que veio depois usa-la e sumir.

   Atos 1 a 3 aqui: a conversa, as duas respostas e os anos. */
#define NG_RESP   150            /* 2500 ms entre a resposta dele e a fala dela */
#define NG_SLOW   264            /* Constants.SLOW */
static int ng_on = 0, ng_fase = 0, ng_f = 0, ng_t = 0;

static void ng_fala(int i)
{
    jn_add(0, JK_YARI, i, 0, 0);
    sfx(SND_JINE_RECEIVE);
    jn_scroll = 0;
    draw_jine();
}

static void ng_comeca(void)
{
    rot_on = 0;
    rot_atalhos = 0;             /* SetShortcutState(false) */
    n_toast = 0;
    fim_atual = FIM_YARISUTE;
    fim_dlg = 0;
    ng_on = 1; ng_fase = 0; ng_f = 0; ng_t = 0; ng_opc = -1;
    jn_duplo = 0; jn_resv = 0;
    bgm_outra("bgm_endnorm.raw");    /* BGM_endng_normal */
    anim_set(anim_i);
    anim_tick();
    state = ST_JINE; t = 0;
    jn_pal_load();
    dmaCopy(kk(pal_jn), BG_PALETTE_SUB, 256 * 2);
    jn_scroll = 0;
    draw_jine();
}

// O toque na pilula: ou o "..." que leva a noite, ou uma das duas respostas.
static void ng_escolhe(void)
{
    if (ng_opc == 2) {
        // AddMaturoNotifier: a notificacao poe o DayPart em 3. Aqui ela tambem
        // marca o separador de periodo, como qualquer anoitecer do port.
        ng_opc = -1; jn_resv = 0;
        daypart = 2;
        jn_add(0, JK_SEP, 1 + (daypart % 3), 0, 0);
        bgm_outra("bgm_happy.raw");  /* BGM_event_happy */
        ng_fase = 2; ng_t = 0;
        jn_scroll = 0;
        draw_jine();
        return;
    }
    jn_add(1, JK_YOPC, ng_opc, 0, 0);
    sfx(SND_JINE_SEND);
    ng_fase = (ng_opc == 0) ? 4 : 6;
    ng_opc = -1; jn_resv = 0; ng_t = 0;
    jn_scroll = 0;
    draw_jine();
}

static void ng_tick(void)
{
    if (!ng_on) return;
    ng_t++;
    // A motosserra gira por conta propria, sem obrigar a lista a ser
    // redesenhada: o quadro limpo dela esta guardado.
    if (ng_cs >= 0 && !fim_dlg && ++ng_cs_t >= NG_CS_PASSO) {
        ng_cs_t = 0;
        if (ng_fever)
            ng_cs = CHAINSAW_FEVER + (ng_cs - CHAINSAW_FEVER + 1) %
                    (CHAINSAW_N - CHAINSAW_FEVER);
        else
            ng_cs = (ng_cs + 1) % CHAINSAW_FEVER;
        ng_quadro();
    }
    switch (ng_fase) {
    case 0: {                                 /* as tres falas do mes que passou */
        // `espera = ng_t + 1` deixava `ng_t < espera` verdadeiro para sempre:
        // segurar o dedo CONGELAVA a fala em vez de adianta-la. O resto do port
        // usa esta forma.
        int espera = jn_espera(fim_yari[ng_f]);
        if (ng_t < espera && !jn_pula) return;
        ng_t = 0;
        ng_fala(ng_f);
        if (++ng_f >= YARI_NOITE) {
            ng_fase = 1;
            ng_opc = 2;                       /* a notificacao "..." */
            jn_resv = jn_resv_opc(1);
            draw_jine();
        }
        return;
    }

    case 1:                                   /* esperando o toque no "..." */
        return;

    case 2: {                                 /* a proposta, ate a primeira parada */
        int espera = jn_espera(fim_yari[ng_f]);
        if (ng_t < espera && !jn_pula) return;
        ng_t = 0;
        ng_fala(ng_f);
        if (ng_f++ == YARI_OP1) {
            ng_fase = 3;
            ng_opc = 0;
            jn_resv = jn_resv_opc(1);
            draw_jine();
        }
        return;
    }

    case 3:                                   /* esperando "Of course..." */
    case 5:                                   /* esperando "I love you." */
        return;

    case 4:                                   /* 2500 ms, a fala, e a segunda parada */
        if (ng_t < NG_RESP) return;
        ng_t = 0;
        ng_fala(YARI_OP2);
        ng_f = YARI_OP2 + 1;
        ng_fase = 5;
        ng_opc = 1;
        jn_resv = jn_resv_opc(1);
        draw_jine();
        return;

    case 6:                                   /* 2500 ms, a ultima fala, e os anos */
        if (ng_t < NG_RESP) return;
        ng_t = 0;
        ng_fala(N_YARI - 1);
        ng_fase = 7;
        return;

    case 7:                                   /* SLOW com a fala no ar */
        if (ng_t < NG_SLOW) return;
        ng_t = 0; ng_fase = 8;
        // CleanAll + HideShortcut + yearsPass: os mesmos anos do Labor is Evil,
        // nas duas telas.
        jn_duplo = 1;
        for (int r = 0; r < JN_ROWS; r++) jn_kind[r] = JK_EMPTY;
        return;

    case 8:                                   /* os anos passando */
        wk_anos(ng_t);
        if (ng_t < WK_ANOS) return;
        ng_t = 0; ng_fase = 9; ng_f = 0;
        jn_duplo = 0;
        // O Poketter abre MAXIMIZADO e sem fechar. A paleta e a de baixo, nas
        // duas telas: a coluna atravessa a dobra.
        state = ST_NGFIM; t = 0;
        // A lista mora nos buffers do Poketter, que nesta cena estao livres.
        // Se o vblank ainda tivesse copia pendente deles, ela iria para a tela
        // no meio da montagem.
        tw_pend = tw_top_pend = pend = jn_pend = 0;
        // A coluna estreita, porque aqui as bordas sao das motosserras.
        tl_abre(yari_post, NG_COL_X, NG_COL_W, 1);
        // A motosserra mora em 100..139, fora do caminho dos avatares. O -1
        // e porque a cor 0 do arquivo e o transparente.
        chainsaw_pal(pal_ng + NG_CS_COR - 1);
        ng_cs = -1; ng_fever = 0; ng_cs_t = 0;
        bgm_outra("bgm_endkenjo.raw");           /* BGM_ending_kenjo */
        ng_lista(0);
        return;

    case 9:                                   /* os dezenove posts */
        if (ng_t < NG_SLOW) return;
        ng_t = 0;
        ng_f++;
        // Os pesos do Bleeding e as trocas de faixa, nos mesmos postos do
        // original: o segundo post, o nono e o decimo quarto.
        if (ng_f == 2)  bleed = 5;            /* SetShaderWeight(0.02f) */
        if (ng_f == 9)  { bleed = 77;         /* 0.3f */
                          bgm_outra("bgm_eyami.raw"); }   /* BGM_event_yami */
        if (ng_f == 14) {
            // ResetShaderCalmly + OnReach(Chainsaw): a tela para de sangrar e a
            // motosserra sobe.
            bleed = 0;
            bgm_outra("bgm_kincho.raw");      /* BGM_event_kincho */
            ng_cs = 0; ng_cs_t = 0;
            sfx(SND_ZUGYAAN);
        }
        // Yarisutend: o OnFever vem ANTES do ultimo post.
        if (ng_f == N_YARI_POST - 1 && !ng_fever) {
            ng_fever = 1; ng_cs = CHAINSAW_FEVER; ng_cs_t = 0;
        }
        ng_lista(ng_f);
        sfx(SND_NOTIFICATION);
        if (ng_f >= N_YARI_POST) { ng_fase = 10; ng_t = 0; }
        return;

    default:                                  /* a cartela */
        if (ng_t >= NG_SLOW * 2 && !fim_dlg) {
            fim_dlg = 1;
            draw_fim_dlg(dt_buf);
            dt_pend = 1;
        }
        return;
    }
}

/* --- Ending_Normal (Utopian Parody) ------------------------------------- */

/* EffectType.Noisy, o glitch do BlockedByeBye. Medido no video: a tela rasgada
   em faixas horizontais, cada uma corrida para o lado sobre preto e com as cores
   trocadas. A troca e um XOR no INDICE do pixel - num framebuffer paletado isso
   e a coisa mais barata que existe -, e so vale na parte COPIADA: o que sobra
   fica preto, porque 0 XOR chave daria cor onde deveria haver vazio. */
#define NM_BANDA  6              /* altura de cada faixa rasgada */
#define NM_COR0   1              /* onde comeca a paleta do glitch */
#define NM_NCOR  15              /* quantas cores ela tem */

/* A paleta do proprio glitch. Na primeira versao eu so embaralhava o INDICE e
   deixava a paleta que estivesse no ar resolver - e o resultado foi uma tela
   PRETA, porque os indices embaralhados caem justamente na faixa que a paleta
   do Tweeter nao usa. Agora as cores sao instaladas aqui, saturadas como no
   video, e o rasgo so escolhe entre elas: nao depende de mais nada. */
static void nm_paleta(void)
{
    BG_PALETTE[0] = BG_PALETTE_SUB[0] = ARGB16(1, 0, 0, 0);
    for (int i = 0; i < NM_NCOR; i++) {
        unsigned h = (unsigned)(i + 1) * 2654435761u;
        int r = (h & 1) ? 31 : (h >> 1 & 1) ? 14 : 0;
        int g = (h >> 2 & 1) ? 31 : (h >> 3 & 1) ? 14 : 0;
        int b = (h >> 4 & 1) ? 31 : (h >> 5 & 1) ? 14 : 0;
        if (!r && !g && !b) r = g = 31;          /* nenhuma cor apagada */
        uint16_t c = ARGB16(1, r, g, b);
        BG_PALETTE[NM_COR0 + i] = c;
        BG_PALETTE_SUB[NM_COR0 + i] = c;
    }
}

static void nm_rasga(uint8_t *dst, const uint8_t *src, unsigned semente)
{
    for (int y = 0; y < 192; y += NM_BANDA) {
        semente = semente * 1103515245u + 12345u;
        int off = (int)((semente >> 16) % 97) - 48;
        uint8_t key = (uint8_t)(semente >> 9);
        int some = ((semente >> 26) & 7) == 0;       /* uma faixa em oito apaga */
        int n = 256 - (off < 0 ? -off : off);
        for (int r = 0; r < NM_BANDA && y + r < 192; r++) {
            // A linha e montada na RAM e so entao copiada. A VRAM do DS NAO
            // aceita escrita de 8 bits - e por isso que existe o pxb, com a sua
            // leitura-modificacao-escrita de 16. Escrevendo byte a byte direto
            // ali, o memset (que sai em palavras) pegava e o resto era
            // descartado: a tela ficava toda PRETA.
            uint8_t linha[256];
            memset(linha, 0, sizeof linha);
            if (!some) {
                const uint8_t *ss = src + (y + r) * 256 + (off > 0 ? off : 0);
                uint8_t *dd = linha + (off < 0 ? -off : 0);
                // O desenho de baixo ainda manda - o que era fundo continua
                // sendo fundo -, mas a cor sai da paleta do glitch.
                for (int x = 0; x < n; x++)
                    dd[x] = (uint8_t)(NM_COR0 + (((ss[x] ^ key) >> 2) % NM_NCOR));
            }
            memcpy(dst + (y + r) * 256, linha, 256);
        }
    }
    // as faiscas brancas, pelo pxb - mesma razao
    for (int i = 0; i < 40; i++) {
        semente = semente * 1103515245u + 12345u;
        pxb(dst, (int)((semente >> 20) % 256), (int)((semente >> 8) % 192),
            NM_COR0);
    }
}

#define NM_PASSO  264            /* Constants.SLOW: 4400 ms entre um post e o
                                    seguinte. O de cima gasta 1,5 s so para
                                    assentar (TW_T_KAN), entao sobram uns 2,5 s
                                    de leitura - que e o do original. */
#define NM_GLITCH 132            /* 2,2 s de tela rasgada (MIDDLE) */
#define NM_BLOCK  270            /* 4,5 s do bloqueio ate a cartela */
static int nm_f = 0;
static unsigned nm_vbl = 0;

/* Os sete posts, na ordem do original: tres da conta aberta na noite do dia 30
   e, depois dos anos, tres da privada e o ultimo da aberta. */
static const uint16_t NM_POST[7] = {
    TWP_NORM_K1, TWP_NORM_K2, TWP_NORM_K3,
    TWP_NORM_A1, TWP_NORM_A2, TWP_NORM_A3, TWP_NORM_K4,
};

/* O novo entra EM CIMA e o anterior desce, que e como o port mostra qualquer
   dupla de posts - uma tela cada. Punha um lado so e a outra tela ficava com a
   webcam no ar, que e o que dava a Ame perdida no meio do Tweeter. A cadeia
   atravessa a pergunta: o post 3 entra com o 2 embaixo. */
static void nm_posta(int n)
{
    tw_ov_k = NM_POST[n];
    tw_ov_a = n ? NM_POST[n - 1] : TW_SO_URA;
    tw_t = n ? TW_T_AME : 0;
    tw_spin = 0;
    tw_frame(1);
}

static void nm_comeca(void)
{
    rot_on = 0;
    rot_atalhos = 0;             /* SetShortcutState(false) */
    n_toast = 0;
    fim_atual = FIM_NORMAL;
    fim_dlg = 0;
    nm_on = 1; nm_fase = 0; nm_f = 0; nm_vbl = vbl_count;
    anim_set(anim_i);
    anim_tick();
    state = ST_JINE; t = 0;
    jn_pal_load();
    dmaCopy(kk(pal_jn), BG_PALETTE_SUB, 256 * 2);
    // A conversa toma as DUAS telas, como no Ending_Needy. Sem isto a de cima
    // ficava com a webcam rodando por baixo da paleta do JINE - era aquela Ame
    // com as cores trocadas.
    jn_duplo = 1;
    jn_scroll = 0;
    draw_jine();
}

// O bloqueio: o glitch, o Poketter dizendo que ela te bloqueou, e a cartela.
static void nm_bloqueia(void)
{
    nm_fase = 8; nm_vbl = vbl_count;
    // Sai do ST_JINE: vindo do caminho do ERRO a cena estava na conversa, e o
    // anim_tick de la continuava desenhando a Ame na tela de cima por cima de
    // tudo. No ST_TWEET o nm_on corta o caso inteiro.
    jn_duplo = 0; jn_pend = 0;
    state = ST_TWEET; t = 0;
    // O que estiver no ar e o que vai ser rasgado. As duas telas sao salvas
    // agora porque o rasgo e refeito do zero a cada quadro.
    memcpy(mt_buf, main_gfx, 256 * 192);
    memcpy(tr_buf, sub_gfx, 256 * 192);
    nm_paleta();
    bgm_stop();
}

static void nm_tick(void)
{
    if (!nm_on || fim_dlg) return;
    int dt = (int)(vbl_count - nm_vbl);

    switch (nm_fase) {
    case 0:                                   /* as tres falas da manha */
        if (dt < jn_espera(fim_norm[nm_f]) && !jn_pula) return;
        nm_vbl = vbl_count;
        jn_add(0, JK_NORM, nm_f, 0, 0);
        sfx(SND_JINE_RECEIVE);
        jn_scroll = 0;
        draw_jine();
        if (++nm_f >= NORM_NOITE) {
            nm_fase = 1;
            // BGM_event_kincho: a noite comeca com os tres posts da conta
            // aberta, que e onde ela desabafa sobre os numeros.
            bgm_outra("bgm_kincho.raw");
            tw_visto = 1; tw_drag = 0; tw_page = 0; tw_out = 0;
            jn_duplo = 0;
            state = ST_TWEET; t = 0;
            nm_f = 0;
            nm_posta(0);
        }
        return;

    case 1:                                   /* os tres posts da noite */
        // O relogio do Tweeter tem de andar: o post de CIMA so aparece quando o
        // tw_t chega ao TW_T_KAN, e o caso ST_TWEET nao roda (o nm_on corta ele
        // inteiro). Sem isto a tela de cima ficava na rodinha para sempre.
        tw_spin++; tw_t++; tw_frame(0);
        if (dt < NM_PASSO) return;
        nm_vbl = vbl_count;
        if (nm_f < 2) nm_posta(++nm_f);
        else {
            // de volta para a conversa: as duas falas e a pergunta
            nm_fase = 2; nm_f = NORM_NOITE;
            state = ST_JINE; t = 0;
            jn_pal_load();
            dmaCopy(kk(pal_jn), BG_PALETTE_SUB, 256 * 2);
            jn_duplo = 1;
            jn_scroll = 0;
            draw_jine();
        }
        return;

    case 2:                                   /* JINE001..004 */
        if (dt < jn_espera(fim_norm[nm_f]) && !jn_pula) return;
        nm_vbl = vbl_count;
        jn_add(0, JK_NORM, nm_f, 0, 0);
        sfx(SND_JINE_RECEIVE);
        jn_scroll = 0;
        if (nm_f == NORM_PERG) {
            // StartOption(resList): as cinco respostas entram e a cena para
            // ate ele escolher.
            jn_resv = jn_resv_opc(N_NORM_OP);
            nm_fase = 3;
        } else {
            nm_f++;
        }
        draw_jine();
        return;

    case 4:                                   /* as quatro falas do acerto */
        if (dt < jn_espera(fim_norm[nm_f]) && !jn_pula) return;
        nm_vbl = vbl_count;
        jn_add(0, JK_NORM, nm_f, 0, 0);
        sfx(SND_JINE_RECEIVE);
        jn_scroll = 0;
        draw_jine();
        if (++nm_f >= N_NORM) {
            // hibi(): passam os anos, e o Poketter abre travado.
            // A cadeia continua de onde parou: o post 3 entra com o 2 embaixo.
            nm_fase = 5; nm_f = 3;
            bgm_outra("bgm_endkenjo.raw");       /* BGM_ending_kenjo */
            tw_visto = 1; tw_drag = 0; tw_page = 0; tw_out = 0;
            jn_duplo = 0;
            state = ST_TWEET; t = 0;
            nm_posta(3);
        }
        return;

    case 5:                                   /* os anos, na conta privada */
        tw_spin++; tw_t++; tw_frame(0);
        if (dt < NM_PASSO) return;
        nm_vbl = vbl_count;
        if (nm_f < 6) nm_posta(++nm_f);
        else          nm_bloqueia();
        return;

    case 8:                                   /* o glitch */
        {
            // O laco tem um bloco de flush que copia tw_buf/tw_top por cima das
            // duas telas E repoe a paleta do Tweeter. Era ele que apagava o
            // glitch inteiro - a tela saia PRETA. Aqui as pendencias sao
            // derrubadas antes de desenhar, e a paleta reposta todo quadro.
            tr_pend = tw_pend = tw_top_pend = mt_pend = pend = 0;
            nm_paleta();
            // Refeito a cada quadro, com semente nova: e o que faz a tela
            // FERVER em vez de congelar num rasgo so.
            unsigned sem = (unsigned)vbl_count * 2654435761u;
            nm_rasga(main_gfx, mt_buf, sem);
            nm_rasga(sub_gfx, tr_buf, sem ^ 0x5bd1e995u);
        }
        if (dt < NM_GLITCH) return;
        nm_vbl = vbl_count;
        nm_fase = 9;
        // isBlocked: o Poketter vira o aviso, e nada mais. A paleta do glitch
        // sai de cena aqui. NAO pode ser a do Tweeter: vindo do caminho do erro
        // o jogador nunca passou por ele, e o pal_tw traz as cores da ultima
        // foto carregada - era isso que deixava o aviso e a cartela ilegiveis.
        // A da area de trabalho existe sempre.
        dt_pal = pal_bottom;
        dmaCopy(kk(pal_bottom), BG_PALETTE_SUB, 256 * 2);
        dmaCopy(kk(pal_bottom), BG_PALETTE, 256 * 2);
        fill_b(sub_gfx, 0, 0, 256, 192, C_PANELBG);
        fill_b(main_gfx, 0, 0, 256, 192, C_PANELBG);
        text_b(sub_gfx, 128 - textw("@x_angelkawaii_x blocked you.") / 2, 88,
               "@x_angelkawaii_x blocked you.", C_TEXT);
        return;

    case 9:                                   /* e a cartela */
        if (dt < NM_BLOCK || fim_dlg) return;
        fim_dlg = 1;
        draw_fim_dlg(sub_gfx);
        return;
    }
}

/* --- Ending_Yami (Painful Future) ---------------------------------------
   Gatilho gemeo do Fallen Angel - o StartHaishin enfileira este final quando a
   ficha e a Breakdown Stream 5 e da um return. So que aqui a live ACONTECE: ela
   e o segundo ato, entre os seis posts e o epilogo. */
#define YM_ESPERA 792            /* tres SLOW depois do ultimo post */
#define YM_FIMLER  120           /* 2 s depois de chegar ao fim da thread */
#define YM_LIVE   LIVE_OF(9, 5)  /* Breakdown Stream 5 */
static int ym_on = 0, ym_fase = 0, ym_f = 0;
static unsigned ym_vbl = 0;

/* Os seis posts empilham na linha do tempo. Sao seis frases de uma linha: na
   dupla do Poketter cada uma comia uma tela e so duas ficavam visiveis, o que
   e o oposto do muro de posts que o original mostra. */
static uint16_t YM_POST[N_TWP_YAMI];
static void ym_posta(int n)
{
    if (!tl_on) {
        for (int i = 0; i < N_TWP_YAMI; i++)
            YM_POST[i] = (uint16_t)(TWP_YAMI0 + i);
        tl_abre(YM_POST, 0, 256, 0);
    }
    ng_lista(n + 1);
}

static void ym_comeca(void)
{
    rot_on = 0;
    rot_atalhos = 0;             /* SetShortcutState(false) */
    n_toast = 0;
    fim_atual = FIM_YAMI;
    fim_dlg = 0;
    ym_on = 1; ym_fase = 0; ym_f = 0; ym_vbl = vbl_count;
    preview = -1;
    tw_visto = 1; tw_drag = 0; tw_page = 0; tw_out = 0;
    dt_pal = pal_bottom;
    state = ST_TWEET; t = 0;
    ym_posta(0);
}

// Acabada a live vem o epilogo: os anos, e depois o forum anonimo.
static void ym_pos_live(void)
{
    tl_on = 0;                   /* a linha do tempo ja saiu de cena */
    ym_fase = 3; ym_vbl = vbl_count;
    clear_b(band_gfx, 0);
    bgHide(2);
    dt_pal = pal_bottom;         /* a paleta da live sai junto com ela */
    // CleanAll + yearsPass: os mesmos anos do Labor is Evil, nas duas telas.
    jn_duplo = 1;
    state = ST_JINE; t = 0;
}

static void ym_tick(void)
{
    if (!ym_on || fim_dlg) return;
    int dt = (int)(vbl_count - ym_vbl);

    if (ym_fase == 0) {                   /* os seis posts */
        tw_spin++; tw_t++; tw_frame(0);
        if (dt < NM_PASSO) return;
        ym_vbl = vbl_count;
        if (ym_f < N_TWP_YAMI - 1) ym_posta(++ym_f);
        else ym_fase = 1;
        return;
    }

    if (ym_fase == 1) {                   /* as tres esperas, e a live */
        tw_spin++; tw_t++; tw_frame(0);
        if (dt < YM_ESPERA) return;
        ym_fase = 2;
        // Quem indexa o roteiro e o scr_live, nao o live_sel.
        live_sel = scr_live = YM_LIVE;
        enter_live();
        // Netatip_Yamihaishin_Level5.StartScenario: esta live tem faixa propria.
        bgm_outra("bgm_kincho.raw");      /* BGM_event_kincho */
        return;
    }

    if (ym_fase == 3) {                   /* os anos passando */
        wk_anos(dt);
        if (dt < WK_ANOS) return;
        ym_vbl = vbl_count;
        ym_fase = 4;
        jn_duplo = 0;
        jn_pend = 0;
        bgm_outra("bgm_dead.raw");        /* BGM_ending_dead */
        // HideShortcut + a janela do forum, MAXIMIZADA como no original: ela
        // toma as duas telas. Sem isto a de cima ficava com o ultimo quadro dos
        // ANOS congelado, porque o ym_on corta o caso ST_NETAPP - e e ele quem
        // normalmente desenharia a Ame no computador la em cima. Aqui ela nao
        // esta mais: sao anos depois.
        tr_pend = tw_top_pend = pend = 0;
        st_duplo = 1;
        st_tab = st_charisma;
        st_ntab = N_ST_CARISMA;
        st_titulo = st_tit_carisma;
        enter_netapp(NA_ST);
        dmaCopy(kk(pal_bottom), BG_PALETTE, 256 * 2);
        draw_netapp();
        return;
    }

    if (ym_fase == 4) {                   /* o forum */
        // A cartela nao vem por relogio: ela espera o jogador CHEGAR AO FIM da
        // thread, e ainda segura dois segundos ali. Enquanto ele nao chegar, o
        // relogio fica sendo zerado.
        if (st_alt > st_vis() && st_scroll < st_alt - st_vis()) {
            ym_vbl = vbl_count;
            return;
        }
        if (dt < YM_FIMLER || fim_dlg) return;
        fim_dlg = 1;
        draw_fim_dlg(sub_gfx);
        return;
    }
}

// Ending_Av (Fallen Angel). O gatilho nao e do dia 30: o StartHaishin do
// original enfileira este final e da um RETURN antes do Action_HaishinStart, ou
// seja escolher o Sexy Stream 5 ja e o final - a live nem chega a comecar.
#define AV_SAIDA  210            /* 3,5 s dela saindo do quarto */
#define AV_VAZIO  150            /* 2,5 s de cadeira vazia antes do resultado */
#define AV_POST   240            /* 4 s do post ate a cartela */
static int av_on = 0, av_fase = 0;
static unsigned av_vbl = 0;

static void av_comeca(void)
{
    rot_on = 0;
    rot_atalhos = 0;             /* SetShortcutState(false) */
    n_toast = 0;
    fim_atual = FIM_AV;
    fim_dlg = 0;
    av_on = 1; av_fase = 0; av_vbl = vbl_count;
    preview = -1;
    // WebCamManager.GoOut(): ela sai do quarto.
    live_open();
    live_set_clip(CAM_OUT(), 0);
    live_af = 0; live_ak = -1;
    sfx(SND_ZAZAZA);
    dt_pal = pal_bottom;
    dmaCopy(kk(pal_bottom), BG_PALETTE_SUB, 256 * 2);
    state = ST_DESKTOP; t = 0;
    dirty = 1;
}

static void av_tick(void)
{
    if (!av_on || fim_dlg) return;
    int dt = (int)(vbl_count - av_vbl);

    if (av_fase == 0) {                   /* ela sai do quarto */
        live_clip_passo();
        if (dt < AV_SAIDA) return;
        av_vbl = vbl_count;
        // SE_zugyaaaann e HideGirl(): a cadeira fica vazia e assim continua.
        sfx(SND_ZUGYAAN);
        live_cadeira_vazia();
        av_fase = 1;
        return;
    }

    if (av_fase == 1) {                   /* a janela de resultado */
        if (dt < AV_VAZIO) return;
        av_vbl = vbl_count;
        bgm_outra("bgm_endkenjo.raw");       /* BGM_ending_kenjo */
        // UpdateStatus(Follower, 50000). E a janela de Resultado que faz o
        // numero subir - por isso ela abre mesmo sem ter havido live nenhuma.
        sfx(SND_WOW);
        {
            int d[N_STATS] = { 50000, 0, 0, 0 };
            followers += 50000;
            tm_queue(d);
        }
        enter_result();
        // O enter_result poe o "SEE YOU" na tela de cima; aqui nao houve live,
        // e o que fica e a cadeira vazia.
        live_cadeira_vazia();
        av_fase = 2;
        return;
    }

    if (av_fase == 3) {                   /* o post, e entao a cartela */
        tw_spin++;
        tw_t++;
        tw_frame(0);
        if (dt >= AV_POST && !fim_dlg) {
            fim_dlg = 1;
            // Idem: a paleta no ar e a do Tweeter, nao a da area de trabalho.
            dt_pal = pal_tw;
            draw_fim_dlg(sub_gfx);
        }
        return;
    }
}

// Ending_Sucide (There Are No Angels). Seis falas de manha, quatro a noite
// pedindo a ultima live, e a live do terraco.
//
// As quatro da noite nao esperam anoitecer: o original assina o DayPart e so
// age quando ele chega a 3, mas aqui os atalhos ja estao travados e o jogador
// nao teria como fazer a noite chegar - a cena ficaria parada. Correm seguidas,
// como no Catastrophe.
#define SU_FALA  150             /* 2,5 s entre uma fala e a seguinte */
#define SU_LIVE  210             /* 3,5 s da ultima fala ate a live comecar */
#define SU_DLG   240             /* 4 s do fim da live ate a cartela */
static int su_on = 0, su_fase = 0, su_f = 0;
static unsigned su_vbl = 0;

static void su_comeca(void)
{
    rot_on = 0;
    rot_atalhos = 0;             /* SetShortcutState(false) */
    n_toast = 0;
    fim_atual = FIM_SUCIDE;
    fim_dlg = 0;
    su_on = 1; su_fase = 0; su_f = 0; su_vbl = vbl_count;
    // Como no Catastrophe: o go_avancar acabou de por a paleta da regua de dias
    // na tela de cima, e sem devolver a da webcam a Ame sai preta.
    anim_set(anim_i);
    anim_tick();
    state = ST_JINE; t = 0;
    jn_pal_load();
    dmaCopy(kk(pal_jn), BG_PALETTE_SUB, 256 * 2);
    jn_scroll = 0;
    draw_jine();
    bgm_outra("bgm_dead.raw");   /* BGM_ending_dead */
}

// Acabada a live nao ha post nenhum: o original chama o osimai() direto, que e
// a cartela. O ceu com a antena - o ultimo quadro do sayonara3 - fica na tela
// de cima ate ela subir.
static void su_pos_live(void)
{
    su_fase = 3; su_vbl = vbl_count;
    // Quem apaga a faixa da legenda e o end_live, que esta cena pula: sem isto
    // a ultima legenda ficaria no ar por cima da cartela.
    clear_b(band_gfx, 0);
    bgHide(2);
}

static void su_tick(void)
{
    if (!su_on || fim_dlg) return;
    if (su_fase == 2) return;            /* a live corre no ST_LIVE */
    int dt = (int)(vbl_count - su_vbl);
    if (su_fase == 0) {                  /* as dez falas */
        if (dt < jn_espera(fim_sui[su_f]) && !jn_pula) return;
        su_vbl = vbl_count;
        jn_add(0, JK_SUI, su_f, 0, 0);
        sfx(SND_JINE_RECEIVE);
        jn_scroll = 0;
        draw_jine();
        if (++su_f >= N_SUI) su_fase = 1;
        return;
    }
    if (su_fase == 1) {                  /* e entao a live do terraco */
        if (dt < SU_LIVE) return;
        su_fase = 2;
        // Quem indexa o roteiro e o scr_live, nao o live_sel - o mesmo cuidado
        // do Cucked, senao roda a live do Dia 0.
        live_sel = scr_live = LIVE_SUI;
        // AudioManager.StopAll() e entao o BGM_wind, em laco: o vento do
        // terraco. Depois do enter_live, que agora poe o instrumental.
        enter_live();
        bgm_outra("bgm_wind.raw");
        return;
    }
    if (dt >= SU_DLG && !fim_dlg) {      /* a cartela */
        fim_dlg = 1;
        draw_fim_dlg(sub_gfx);
    }
}

/* Qual grupo de evento cabe no estado dela agora. Sao as mesmas condicoes que
   dao nome aos grupos do EventChooser. */
static int ev_pool_ok(int p)
{
    switch (p) {
    case EVP_DIA:   return 1;
    case EVP_F_HI:  return followers >= 100000;
    case EVP_S_HI:  return stress >= 60;
    case EVP_S_LO:  return stress <= 20;
    case EVP_L_HI:  return affection >= 60;
    case EVP_Y_HI:  return darkness >= 60;
    case EVP_Y_LO:  return darkness <= 20;
    case EVP_SF_HI: return stress >= 60 && followers >= 100000;
    case EVP_YL_HI: return darkness >= 60 && affection >= 60;
    // NUNCA: o MV_shuroku nao e sorteado - quem o chama e a condicao de dia 27
    // logo abaixo, pelo ev_forcado.
    case EVP_NUNCA: return 0;
    default:        return 0;   /* META: o Pinojien pede campo de texto */
    }
}

// Comeca uma conversa avulsa, se houver alguma que caiba e ainda nao tenha
// saido nesta partida.
static int sr_ocupado(void);
static void ev2_escolhe(void);
static void ev2_comeca(int i);
static void ev_talvez(void)
{
    int manha = ev2_manha;
    ev2_manha = 0;                   /* a conversa e da manha: nao fica para depois */
    if (sr_ocupado()) return;        /* a manha do corte/surto e so dela */
    // O fim_a_vista pelo mesmo motivo do jn_recv: quando o go_avancar chama
    // aqui, o final do dia 30 ainda nao foi marcado - a escada dele roda
    // depois. Sem isto a conversa avulsa caia dentro do final.
    if (ev_on || ev2_on || rot_on || fim_atual >= 0 || fim_pend >= 0 || fim_a_vista())
        return;
    if (ev2_forcar >= 0) {                 /* Event_Day20, Wishlist_day2, o trauma */
        int f = ev2_forcar;
        ev2_forcar = -1;
        ev2_comeca(f);
        return;
    }
    if (ev_forcado >= 0) {
        ev_i = ev_forcado; ev_forcado = -1;
        // Scenario_jikka: PlayBgmByType(BGM_event_emo) antes da primeira fala.
        if (ev_i == EV_JIKKA) { bgm_outra("bgm_emo.raw"); bgm_cena = 1; }
        ev_visto[ev_i >> 3] |= (uint8_t)(1 << (ev_i & 7));
        ev_on = 1; ev_f = 0; ev_t = 0; ev_opc = -1; ev_pend = -1;
        return;
    }
    // FetchDayEvent -> FetchDialog: a manha sem roteiro sorteia UMA conversa
    // (Event_Uzagarami_Kaiwa); com estresse 80+ e o Event_CheckBGM no lugar.
    if (!manha) return;
    if (day == 5 && EV2_VELHO_WISHLIST >= 0 &&
        !(ev_visto[EV2_VELHO_WISHLIST >> 3] & (1 << (EV2_VELHO_WISHLIST & 7)))) {
        ev_i = EV2_VELHO_WISHLIST;       /* Event_Wishlist_day1: o dia 5 e dele */
        ev_visto[ev_i >> 3] |= (uint8_t)(1 << (ev_i & 7));
        ev_on = 1; ev_f = 0; ev_t = 0; ev_opc = -1; ev_pend = -1;
        return;
    }
    if (stress >= 80) return;
    ev2_escolhe();
}

/* O balao de reticencias das conversas (so do port). 1 = ev_, 2 = ev2_. */
static int jn_dots_dono = 0;
static int jn_dots_row(void)
{
    for (int r = JN_ROWS - 1; r >= JN_ROWS - 4 && r >= 0; r--)
        if (jn_kind[r] == JK_DOTS && jn_who[r] == 0) return r;
    return -1;
}

static void jn_digita(int dono)
{
    if (jn_dots_row() < 0) {
        jn_add(0, JK_DOTS, 0, 0, 0);
        jn_dots_dono = dono;
        if (state == ST_JINE) { jn_scroll = 0; draw_jine(); }
    } else if (state == ST_JINE && (vbl_count % 14) == 0) {
        draw_jine();                      /* os pontinhos andam */
    }
}

/* A fala chega: o balao vira ela. 0 = nao havia balao (o chamador poe a fala). */
static int jn_digita_vira(int kind, int txt)
{
    int r = jn_dots_row();
    if (r < 0) return 0;
    jn_kind[r] = (int8_t)kind;
    jn_txt[r] = (int16_t)txt;
    jn_dots_dono = 0;
    jn_foto_fala(r);
    return 1;
}

/* A conversa acabou sem a fala (um final a cortou): o balao sai. */
static void jn_digita_limpa(void)
{
    if (!jn_dots_dono) return;
    if ((jn_dots_dono == 1 && ev_on) || (jn_dots_dono == 2 && ev2_on)) return;
    int r = jn_dots_row();
    if (r >= 0) jn_kind[r] = JK_EMPTY;
    jn_dots_dono = 0;
    if (state == ST_JINE) draw_jine();
}

/* --- os diarios e o secret.txt na area de trabalho ------------------------ */
#define SX_X  84                  /* o secret.txt, embaixo do Task Manager */
#define SX_Y 122
#define DR_X  84                  /* o Diary, embaixo dele */
#define DR_Y 148
#define SX_QX 220                 /* onde ela o esconde no quarto (tela de cima) */
#define SX_QY  80
#define DR_MAXP 12                /* paginas de um diario */
static int dr_lista[5], dr_n = 0;          /* os textos (indice em ev2_txt) */
static int dr_sel = -1;                    /* o aberto; -1 = a lista */
static const char *dr_pags[DR_MAXP];
static int dr_npag = 0;
static const char *dr_prox = 0;

static void anim_forca(int i);
static int dr_tem(void) { return dr_psy > 0 || dr_amor > 0; }
/* O icone de texto em codigos (0 nada, 1 folha, 2 linha, 3 borda, 4 sombra);
   cada tela da o indice de cada codigo na paleta dela. */
static void ico_txt(uint8_t *d, int x, int y, const uint8_t *cor)
{
    for (int r = 0; r < 16; r++)
        for (int c = 0; c < 16; c++) {
            uint8_t v = ico_txt16[r * 16 + c];
            if (v) pxb(d, x + c, y + r, cor[v]);
        }
}

static void icone_rotulo(uint8_t *d, int cx, int y, const char *t)
{
    int n = 0; while (t[n]) n++;
    int x = cx - n * 5 / 2;
    for (int i = 0; t[i]; i++) draw_char_b(d, x + i * 5, y, t[i], C_TEXT);
}

/* Os dois icones da area de trabalho (no desenho dela, antes do menu Start). */
static void dr_icones(void)
{
    if (rot_on || ad_on || fim_atual >= 0) return;
    uint8_t *d = sub_gfx;
    static const uint8_t COR[5] = { 0, C_PANEL, C_TEXT, C_BUBED, C_PANELED };
    if (!sx_escondido && sx_fase < 3) {
        ico_txt(d, SX_X, SX_Y, COR);
        icone_rotulo(d, SX_X + 8, SX_Y + 17, "secret.txt");
    } else if (sx_fase == 3 && sx_py / 16 < 192) {
        ico_txt(d, sx_px / 16, sx_py / 16, COR);     /* subindo e caindo */
    }
    if (dr_tem()) {
        ico_txt(d, DR_X, DR_Y, COR);
        icone_rotulo(d, DR_X + 8, DR_Y + 17, "Diary");
    }
}

/* Uma pagina do diario aberto (o mesmo desenho da carta do Save 0). */
static void dr_pagina(void)
{
    uint8_t *b = dt_buf;
    fill_b(b, 0, 0, 256, 192, C_PANELBG);
    fill_b(b, 0, 0, 256, 12, C_PANEL);
    text_b(b, 4, 2, "Diary", C_TEXT);
    botao_x(b, 243, 1, C_TEXT);
    if (dr_sel < 0) {
        // a lista: cada diario numa linha
        for (int i = 0; i < dr_n; i++) {
            int y = 20 + i * 20;
            fill_b(b, 12, y, 232, 16, C_PANEL);
            for (int k = 0; k < 232; k++) { pxb(b, 12 + k, y, C_PANELED); pxb(b, 12 + k, y + 15, C_PANELED); }
            char t[16] = "Diary";
            if (dr_lista[i] >= EV2_TXT_PSY && dr_lista[i] < EV2_TXT_PSY + 4) {
                t[5] = ' '; t[6] = (char)('1' + dr_lista[i] - EV2_TXT_PSY); t[7] = 0;
            }
            text_b(b, 20, y + 4, t, C_TEXT);
        }
    } else {
        const char *t = dr_pags[dr_npag - 1];
        int y = 16;
        while (*t == '\n' || *t == ' ') t++;
        while (*t && y < 176) {
            if (*t == '\n') { t++; while (*t == ' ') t++; y += 5; continue; }
            const char *q = t;
            while (*q && *q != '\n') q++;
            int w = wrap_one(t, 41);
            if (t + w > q) w = (int)(q - t);
            for (int i = 0; i < w; i++) draw_char_b(b, 3 + i * FONT_W, y, t[i], C_TEXT);
            t += w; while (*t == ' ') t++;
            y += 9;
        }
        dr_prox = *t ? t : 0;
        if (dr_npag > 1 || dr_n > 1) text_b(b, 4, 182, "< back", C_SEL);
        if (dr_prox) text_b(b, 256 - 6 * FONT_W - 4, 182, "next >", C_SEL);
    }
    dt_pal = pal_bottom;
    dt_pend = 1;
}

static void dr_abre_texto(int k)
{
    dr_sel = k;
    dr_npag = 1;
    dr_pags[0] = ev2_txt[dr_lista[k]];
    dr_pagina();
}

static void dr_abre(void)
{
    dr_n = 0;
    if (dr_amor) dr_lista[dr_n++] = EV2_TXT_DIARIO + dr_amor - 1;
    for (int i = 0; i < dr_psy; i++) dr_lista[dr_n++] = EV2_TXT_PSY + i;
    if (!dr_n) return;
    sfx(SND_UI_CLICK);
    state = ST_DIARIO; t = 0;
    if (dr_n == 1) dr_abre_texto(0);
    else { dr_sel = -1; dr_pagina(); }
}

static void dr_input(int k)
{
    anim_tick();                                   /* a webcam segue viva */
    touchPosition tp = { 0 };
    int toque = (k & KEY_TOUCH) != 0;
    if (toque) touchRead(&tp);
    int fecha = (toque && tp.px >= 236 && tp.py < 13) || ((k & KEY_B) && (dr_sel < 0 || dr_n == 1));
    if (fecha) {
        sfx(SND_UI_CANCEL);
        state = ST_DESKTOP; t = 0;
        dt_pal = pal_bottom;
        dirty = 1;
        return;
    }
    if (dr_sel < 0) {
        if (!toque) return;
        for (int i = 0; i < dr_n; i++) {
            int y = 20 + i * 20;
            if (tp.py >= y && tp.py < y + 16 && tp.px >= 12 && tp.px < 244) {
                sfx(SND_UI_SELECT);
                dr_abre_texto(i);
                return;
            }
        }
        return;
    }
    int volta = (toque && tp.px < 128 && tp.py >= 13) || (k & (KEY_B | KEY_LEFT));
    int vai = !volta && ((toque && tp.py >= 13) || (k & (KEY_A | KEY_RIGHT)));
    if (volta) {
        if (dr_npag > 1) { sfx(SND_UI_SELECT); dr_npag--; dr_pagina(); }
        else if (dr_n > 1) { sfx(SND_UI_CANCEL); dr_sel = -1; dr_pagina(); }
        return;
    }
    if (vai && dr_prox && dr_npag < DR_MAXP) {
        sfx(SND_UI_SELECT);
        dr_pags[dr_npag++] = dr_prox;
        dr_pagina();
    }
}

/* A cena do secret.txt: a Ame desce (as telas trocam), sorri, pega o arquivo e
   sobe com ele. Devolve 1 enquanto a cena esta no ar (a area de trabalho nao
   responde). */
static int sx_tick(void)
{
    if (!sx_fase) return 0;
    sx_t++;
    if (sx_fase == 1) {                   /* ela aparece embaixo, sorrindo */
        anim_tick();
        if (sx_t < 30) return 1;
        sx_fase = 2; sx_t = 0;
        sfx(SND_PILL_SHAKE);              /* a tela de cima chacoalha */
        return 1;
    }
    if (sx_fase == 2) {
        anim_tick();
        int dx = sx_t < 36 ? ((sx_t & 2) ? 3 : -3) * (36 - sx_t) / 36 : 0;
        REG_BG3X_SUB = dx << 8;           /* a area de trabalho e a tela de cima agora */
        if (sx_t < 36) return 1;
        REG_BG3X_SUB = 0;
        // o pulo: sobe, cai pelo vao e vem para o computador dela
        sx_fase = 3; sx_t = 0;
        sx_px = SX_X * 16; sx_py = SX_Y * 16;
        sx_vy = -5 * 16;
        sx_vx = (SX_QX - SX_X) * 16 / 54;
        sx_quiques = 0;
        sfx(SND_POKO);
        return 1;
    }
    if (sx_fase == 3) {
        sx_vy += SX_G;
        sx_py += sx_vy;
        sx_px += sx_vx;
        if ((sx_vx > 0 && sx_px > SX_QX * 16) || (sx_vx < 0 && sx_px < SX_QX * 16)) {
            sx_px = SX_QX * 16; sx_vx = 0;
        }
        int chao = (192 + SX_VAO + SX_QY) * 16;
        if (sx_py >= chao && sx_vy > 0) {
            sx_py = chao;
            if (++sx_quiques >= 3 || sx_vy < 24) {
                // parou: fica no quarto dela
                sx_fase = 4; sx_t = 0;
                sx_px = SX_QX * 16;
                sx_escondido = 1;
                sav_salva();
                sfx(SND_KIRARIN);
            } else {
                sx_vy = -sx_vy * 45 / 100;
                sfx(SND_POKO);
            }
        }
        dirty = 1;                        /* a area de trabalho (em cima) */
        anim_k = -1;                      /* e o quarto (embaixo): quadro inteiro */
        anim_tick();
        return 1;
    }
    // sx_fase == 4: um respiro com ele la, e as telas voltam
    anim_tick();
    if (sx_t < 40) return 1;
    lcdSwap();
    sx_fase = 0;
    sfx(SND_UI_SELECT);
    anim_set(anim_base_i);
    dirty = 1;
    return 1;
}

static int dr_toque(int k)
{
    if (!(k & KEY_TOUCH) || rot_on || ad_on || fim_atual >= 0 || preview >= 0) return 0;
    touchPosition tp;
    touchRead(&tp);
    if (tp.px < SX_X - 18 || tp.px >= SX_X + 32) return 0;
    if (!sx_escondido && tp.py >= SX_Y && tp.py < SX_Y + 26) {
        sfx(SND_UI_CLICK);
        lcdSwap();                        /* a Ame desce para a tela de baixo */
        anim_forca(1);                    /* sorrindo */
        sfx(SND_PIYO);
        sx_fase = 1; sx_t = 0;
        return 1;
    }
    if (dr_tem() && tp.py >= DR_Y && tp.py < DR_Y + 26) {
        dr_abre();
        return 1;
    }
    return 0;
}

/* A janela "Calling" (App Calling): enquanto o telefone toca, por cima da area
   de trabalho. So se ve ali - com o JINE aberto, fica o som. */
static uint8_t *lig_buf = NULL;         /* a tela App_JINECall, do cartao */
static int lig_w = 0, lig_h = 0;

static void lig_abre(void)
{
    if (lig_buf) return;
    FILE *f = fs_mount() ? fopen("ligacao.dat", "rb") : NULL;
    if (!f) return;
    uint8_t h[8];
    uint16_t cor[64];
    if (fread(h, 1, 8, f) == 8) {
        lig_w = h[0] | (h[1] << 8);
        lig_h = h[2] | (h[3] << 8);
        int nc = h[4] | (h[5] << 8);
        if (nc > 64) nc = 64;
        fread(cor, 2, nc, f);
        lig_buf = (uint8_t *)malloc(lig_w * lig_h);
        if (lig_buf && fread(lig_buf, 1, lig_w * lig_h, f) != (size_t)(lig_w * lig_h)) {
            free(lig_buf); lig_buf = NULL;
        }
        if (lig_buf) {
            // cada cor da arte vira a mais proxima do pal_bottom NO AR (o port
            // reescreve indices dele durante o jogo; a do arquivo nao serve)
            uint8_t mapa[64];
            for (int c = 0; c < nc; c++) {
                int r = cor[c] & 31, g = (cor[c] >> 5) & 31, b = (cor[c] >> 10) & 31;
                int melhor = 1, md = 1 << 30;
                for (int i = 1; i < 255; i++) {
                    if (i == 26) continue;
                    uint16_t v = pal_bottom[i];
                    int dr = (v & 31) - r, dg = ((v >> 5) & 31) - g, db = ((v >> 10) & 31) - b;
                    int d = dr * dr * 3 + dg * dg * 4 + db * db * 2;
                    if (d < md) { md = d; melhor = i; }
                }
                mapa[c] = (uint8_t)melhor;
            }
            for (int k = 0; k < lig_w * lig_h; k++) lig_buf[k] = mapa[lig_buf[k] < nc ? lig_buf[k] : 0];
        }
    }
    fclose(f);
}

static void lig_fecha(void)
{
    free(lig_buf); lig_buf = NULL;
}

static void ev2_ligacao(void)
{
    if (!ev2_call) return;
    if (lig_buf) {
        // o celular em pe, na altura toda, com a area de trabalho dos lados
        int x0 = (256 - lig_w) / 2;
        for (int r = 0; r < lig_h && r < 192; r++)
            memcpy(sub_gfx + r * 256 + x0, lig_buf + r * lig_w, lig_w);
        return;
    }
    int w = 150, h = 58, x = (256 - w) / 2, y = 40;      /* sem o cartao */
    fill_b(sub_gfx, x, y, w, h, C_PANELBG);
    fill_b(sub_gfx, x, y, w, 12, C_PANEL);
    text_b(sub_gfx, x + 4, y + 2, "JINE", C_TEXT);
    text_b(sub_gfx, x + 12, y + 20, "Incoming call...", C_TEXT);
}

static void ev2_redesenha(void)
{
    jn_scroll = 0;
    if (state == ST_JINE) draw_jine();
    else { jn_sumaho(); dirty = 1; }
}

static void ev2_para(void)
{
    if (ev2_depois) {
        // Action_HaishinStart: MinifyApp(Jine) e startCast
        ev2_depois = 0;
        ev2_on = 0; jn_resv = 0;
        bgm_desktop();
        io_pre_live();
        sr_pre_live();
        enter_live();
        io_live_musica();
        return;
    }
    if (ev2_kb == 2) { kb_on = 0; jn_duplo = 0; }
    ev2_on = 0; ev2_opc = -1; ev2_kb = 0; ev2_nade = 0; ev2_act = 0;
    if (ev2_call) { ev2_call = 0; lig_fecha(); dirty = 1; }
    jn_resv = 0;
}

static int ev2_pontos = 0;       /* Event_Dialog.point */
static void ev2_comeca(int i)
{
    ev2_pontos = 0;
    ev2_i = i; ev2_pc = 0; ev2_t = 0; ev2_espera = 0;
    ev2_opc = -1; ev2_kb = 0; ev2_nade = 0; ev2_act = 0; ev2_call = 0;
    ev2_visto[i >> 3] |= (uint8_t)(1 << (i & 7));
    ev2_on = 1;
}

/* Fecha o teclado. envia = o Send (a fala dele entra); 0 = acabou o tempo. */
static void ev2_kb_fecha(int envia)
{
    kb_on = 0; jn_resv = 0; jn_duplo = 0;
    if (envia) {
        int s = ev2_nkb++ & 3;
        strncpy(ev2_kbtxt[s], kb_buf, sizeof ev2_kbtxt[0] - 1);
        ev2_kbtxt[s][sizeof ev2_kbtxt[0] - 1] = 0;
        ev2_ult = s;
        jn_add(1, JK_EV2KB, s, 0, 0);
        sfx(SND_JINE_SEND);
    }
    ev2_kb = 0; ev2_t = 0;
    anim_set(anim_i);            /* a webcam volta para cima */
    jn_pal_load();
    dmaCopy(kk(pal_jn), BG_PALETTE_SUB, 256 * 2);
    jn_scroll = 0;
    if (state == ST_JINE) draw_jine();
}

/* "i love you" no que ele escreveu, sem caixa (Event_Yandeiru). */
static int ev2_disse_te_amo(void)
{
    if (ev2_ult < 0) return 0;
    const char *s = ev2_kbtxt[ev2_ult], *p = "i love you";
    for (; *s; s++) {
        int k = 0;
        while (p[k] && s[k] && (s[k] | 32) == (p[k] | 32)) k++;
        if (!p[k]) return 1;
    }
    return 0;
}

static void ev2_tick(void)
{
    jn_digita_limpa();
    if (ev2_post && !ev2_on && !ev_on && state == ST_DESKTOP && preview < 0) {
        tw_out = ev2_post;
        ev2_post = 0;
        enter_tweet();
        return;
    }
    if (ev2_jinsei && state == ST_DESKTOP && preview < 0 && time_pend == 0) {
        tw_out = TWP_JINSEI + ev2_jinsei;    /* a dupla + 1 */
        ev2_jinsei = 0;
        enter_tweet();
        return;
    }
    if (!ev2_on) return;
    if (fim_atual >= 0 || fim_pend >= 0) { ev2_para(); return; }
    if (ev2_opc >= 0 || ev2_nade) return;
    const uint16_t *c = &ev2_code[ev2_ini[ev2_i]];
    ev2_t++;
    if (ev2_kb == 1) {
        // StartMessage: o teclado so abre com o JINE na frente
        if (ev2_t < 96 || state != ST_JINE) return;
        ev2_kb = 2;
        kb_qn = 0;
        kb_on = 1; kb_n = 0; kb_sh = 0; kb_buf[0] = 0;
        jn_duplo = 1;
        jn_resv = 384 - (KB_TOP - 6);
        jn_scroll = 0;
        draw_jine();
        return;
    }
    if (ev2_kb == 2) {
        // Event_Suki10: o tempo acaba e o teclado fecha sem mandar nada
        if (ev2_kbt > 0 && --ev2_kbt == 0) ev2_kb_fecha(0);
        return;
    }
    if (ev2_act) {
        if (state != ST_DESKTOP || preview >= 0) return;
        int a = ev2_act;
        ev2_act = 0;
        if (a == 1) { sl_sel = 2; enter_sleep(); }       /* SleepToTomorrow */
        else if (a == 2) enter_game();                   /* EntameGame */
        else if (a == 4) { hg_sel = 2; hang_go(); }      /* PlayMakeLove */
        else { ev2_mapa = 1; enter_map(); }              /* o GoOut que nao fecha */
        return;
    }
    if (ev2_espera > 0) {
        if (jn_pula) ev2_espera = 0; else { ev2_espera--; return; }
    }
    for (int n = 0; n < 16; n++) {
        const uint16_t *p = &c[ev2_pc];
        switch (p[0]) {
        case E2_END:
            ev2_para();
            return;
        case E2_SEP:
            jn_add(0, JK_EV2SEP, p[1], 0, 0);
            ev2_pc += 2;
            break;
        case E2_MSG:
        case E2_MSGF: {
            const char *tx = ev2_txt[p[1]];
            // CloseApp(Calling): o telefone para de tocar logo depois do FAST
            if (ev2_call) { ev2_call = 0; lig_fecha(); dirty = 1; }
            if (ev2_t < jn_espera(tx) && !jn_pula) { jn_digita(2); return; }
            ev2_t = 0;
            if (ev2_call) { ev2_call = 0; lig_fecha(); dirty = 1; }
            if (p[0] == E2_MSG) {
                if (!jn_digita_vira(JK_EV2, p[1])) jn_add(0, JK_EV2, p[1], 0, 0);
            } else {
                // o {0} vira o que ele digitou (Event_Test)
                int s = ev2_nfmt++ & 3, o = 0;
                const char *dig = ev2_ult >= 0 ? ev2_kbtxt[ev2_ult] : "";
                for (const char *q = tx; *q && o < (int)sizeof ev2_fmt[0] - 1; q++) {
                    if (q[0] == '{' && q[1] == '0' && q[2] == '}') {
                        for (const char *d = dig; *d && o < (int)sizeof ev2_fmt[0] - 1; d++)
                            ev2_fmt[s][o++] = *d;
                        q += 2;
                    } else ev2_fmt[s][o++] = *q;
                }
                ev2_fmt[s][o] = 0;
                if (!jn_digita_vira(JK_EV2FMT, s)) jn_add(0, JK_EV2FMT, s, 0, 0);
            }
            // Fora do JINE a fala vira notificacao na barra, como qualquer
            // mensagem dela.
            if (state != ST_JINE && n_toast < 4) {
                toast_chip[n_toast] = 0;
                toast_txt[n_toast++] = p[0] == E2_MSG ? tx : ev2_fmt[(ev2_nfmt - 1) & 3];
                sfx(SND_NOTIFICATION);
            } else sfx(SND_JINE_RECEIVE);
            ev2_pc += 2;
            ev2_redesenha();
            return;                       /* uma fala por vez */
        }
        case E2_WAIT:
            ev2_espera = p[1];
            ev2_pc += 2;
            return;
        case E2_CALL:
            lig_abre();
            ev2_call = 1;
            sfx(SND_LINE_CALL);
            dirty = 1;
            ev2_pc += 1;
            break;
        case E2_ST: {
            int d = (int16_t)p[2];
            int dif[N_STATS] = { 0, 0, 0, 0 };
            dif[p[1]] = d;
            if (p[1] == 0) followers += d;
            else if (p[1] == 1) stress += d;
            else if (p[1] == 2) affection += d;
            else darkness += d;
            clamp_stats();
            tm_queue(dif);
            dirty = 1;
            ev2_pc += 3;
            break;
        }
        case E2_OPT:
            ev2_opc = ev2_pc;
            jn_resv = jn_resv_opc(p[1] > KY_NOPC ? KY_NOPC : p[1]);
            ev2_redesenha();
            return;
        case E2_JMP:
            ev2_pc = p[1];
            break;
        case E2_KB:
            ev2_kb = 1; ev2_kbt = p[1]; ev2_t = 0;
            ev2_pc += 2;
            return;
        case E2_IFLOVE:
            ev2_pc = ev2_disse_te_amo() ? p[1] : p[2];
            break;
        case E2_NADE:
            // NadeNade: a webcam com a dica, tres carinhos. Espera ele estar
            // na area de trabalho ou no JINE.
            if (state != ST_DESKTOP && state != ST_JINE) return;
            ev2_pc += 1;
            ev2_nade = 1;
            enter_cuddle();
            return;
        case E2_ACT:
            ev2_act = p[1];
            ev2_pc += 2;
            return;
        case E2_TW:
            ev2_post = TWP_EV2 + p[1];    /* AddQueueWithKusoreps: a dupla + 1 */
            ev2_pc += 2;
            break;
        case E2_PT:                       /* Event_Dialog: point++ */
            ev2_pontos++;
            ev2_pc += 1;
            break;
        case E2_TWPT:                     /* Event_Dialog.lastTweet */
            ev2_post = TWP_DIALOG + (ev2_pontos > 6 ? 0 : ev2_pontos >= 3 ? 1 : 2) + 1;
            ev2_pc += 1;
            break;
        case E2_POSE:                     /* SetBaseAnim */
            if (p[1] < N_ANIM) { anim_base_i = p[1]; anim_forca(p[1]); }
            ev2_pc += 2;
            break;
        case E2_BGM: {                    /* PlayBgmByType(BGM_event_*) */
            static const char *const ARQ[5] = { "bgm_eyami.raw", "bgm_kincho.raw",
                                                "bgm_happy.raw", "bgm_emo.raw",
                                                "bgm_zara.raw" };   /* zarazaranoise_lv2 */
            if (p[1] < 5) { bgm_outra(ARQ[p[1]]); bgm_cena = 1; }
            ev2_pc += 2;
            break;
        }
        default:
            ev2_para();
            return;
        }
    }
}

/* Event_Uzagarami_Kaiwa.getUniqueUzagaramiId: as condicoes de cada lista. */
static int ev2_lista_ok(int l)
{
    int f = followers, s = stress, a = affection, y = darkness;
    int teto120 = stress_teto >= 120;
    switch (l) {
    case EVL_YamiLow20: return y < 20;
    case EVL_YamiLow15: return y < 15;
    case EVL_YamiLow10: return y < 10;
    case EVL_YamiLow5:  return y < 5;
    case EVL_YLHigh1:   return y > 40 && a > 40;
    case EVL_YLHigh2:   return y > 60 && a > 60;
    case EVL_YLHigh4:   return y > 80 && a > 80;
    case EVL_SFHigh1:   return teto120 && f > 100000;
    case EVL_SFHigh2:   return teto120 && f > 250000;
    case EVL_SFHigh3:   return teto120 && f > 500000;
    case EVL_SFHigh4:   return teto120 && f > 1000000;
    case EVL_YFHigh3:   return y > 60 && f > 250000;
    case EVL_YFHigh4:   return y > 60 && f > 500000;
    case EVL_YFHigh5:   return y > 60 && f > 1000000;
    case EVL_FollowerHigh: return f > 500000;
    case EVL_FollowerLow:  return f < 100000;
    case EVL_FollowerLowAfterHaishin: return f < 100000 && ev2_ult_live;
    case EVL_LoveHigh:  return a > 60;
    case EVL_LoveLow:   return a < 20;
    case EVL_YamiHigh:  return y > 60;
    case EVL_YamiLow:   return y < 40;
    case EVL_StressHigh: return s > 60;
    case EVL_StressHigh_egosa: return s > 60 && ev2_egosa > 0;
    case EVL_StressLow: return s < 20;
    // 12 acoes sem live: no port, quatro dias
    case EVL_HaishinSiyou: return f > 10000 && ev2_sem_live >= 4;
    default: return 0;               /* heijou: so na falta; YLHigh3 nao e usada */
    }
}

static int ev2_item_visto(int it)
{
    if (it > 0) { int i = it - 1; return (ev_visto[i >> 3] >> (i & 7)) & 1; }
    int i = -it - 1;
    return (ev2_visto[i >> 3] >> (i & 7)) & 1;
}

static void ev2_escolhe(void)
{
    int cand[EV2_N_ITEM], n = 0;
    for (int pass = 0; pass < 2; pass++) {
        for (int l = 0; l < EVL_N; l++) {
            if (pass == 0 ? !ev2_lista_ok(l) : l != EVL_heijouEvents) continue;
            for (int k = ev2_lista[l]; k < ev2_lista[l + 1]; k++) {
                int it = ev2_item[k], dup = 0;
                if (ev2_item_visto(it)) continue;
                for (int j = 0; j < n; j++) if (cand[j] == it) dup = 1;
                if (!dup) cand[n++] = it;
            }
        }
        if (n >= 5) break;               /* menos de cinco: entram as do dia a dia */
    }
    if (!n) return;                      /* Event_tekiTalk: nada */
    int it = cand[rand() % n];
    if (it < 0) { ev2_comeca(-it - 1); return; }
    ev_i = it - 1;
    ev_visto[ev_i >> 3] |= (uint8_t)(1 << (ev_i & 7));
    ev_on = 1; ev_f = 0; ev_t = 0; ev_opc = -1; ev_pend = -1;
}

static int ev_kb = 0;            /* Event_Instead: 1 esperando, 2 digitando */
static void ev_tick(void)
{
    if (!ev_on || ev_opc >= 0) return;
    const evento_t *e = &eventos[ev_i];
    ev_t++;
    if (ev_kb == 1) {
        // DelaySkippable(1600) e o StartMessage: o JINE nas duas telas, a
        // conversa em cima e o teclado embaixo
        if (ev_t < 96 || state != ST_JINE) return;
        ev_kb = 2;
        kb_qn = 0;
        kb_on = 1; kb_n = 0; kb_sh = 0; kb_buf[0] = 0;
        jn_duplo = 1;
        jn_resv = 384 - (KB_TOP - 6);
        jn_scroll = 0;
        draw_jine();
        return;
    }
    if (ev_kb == 2) return;          /* esperando o Send */
    // A resposta dela a escolha do jogador. Sem ela a conversa terminava no
    // silencio, que e o que se via jogando.
    if (ev_pend >= 0) {
        if (ev_t < EV_FALA) { jn_digita(1); return; }
        ev_t = 0;
        if (!jn_digita_vira(JK_EVENT, ev_pend)) jn_add(0, JK_EVENT, ev_pend, 0, 0);
        sfx(SND_JINE_RECEIVE);
        ev_pend = -1;
        ev_on = 0;
        jn_scroll = 0;
        if (state == ST_JINE) draw_jine();
        else { jn_sumaho(); dirty = 1; }
        return;
    }
    if (ev_f >= e->n_fala) return;
    const char *t = ev_fala[e->fala0 + ev_f];
    int espera = jn_espera(t);
    if (ev_t < espera && !jn_pula) { jn_digita(1); return; }
    ev_t = 0;
    if (!jn_digita_vira(JK_EVENT, e->fala0 + ev_f))
        jn_add(0, JK_EVENT, e->fala0 + ev_f, 0, 0);
    sfx(SND_JINE_RECEIVE);
    jn_scroll = 0;
    if (++ev_f >= e->n_fala && ev_i == EV_INSTEAD) {
        ev_kb = 1; ev_t = 0;         /* no PC nao ha opcoes: e o teclado */
    } else if (ev_f >= e->n_fala) {
        // Acabaram as falas: entram as respostas.
        ev_opc = e->opc0;
        jn_resv = jn_resv_opc(e->n_opc > KY_NOPC ? KY_NOPC : e->n_opc);
    }
    if (state == ST_JINE) draw_jine();
    else { jn_sumaho(); dirty = 1; }
}

// Ending_Jine (Flatline). O jogo NAO abre o JINE aqui: o que ele faz e publicar
// o ultimo post dela na conta privada - "its really over for us. goodbye
// p-chan" - e so depois a webcam mostra ela saindo do quarto. A animacao e a
// mesma do Go Out, que e o que o EventManager chama (Webcam + GoOut()).
/* Ending_Stressful (Bomber Girl). Tres posts na conta privada e a conta aberta
   some: os fas nunca ficam sabendo por que ela parou. */
#define BM_PASSO 150             /* 2,5 s entre um post e o seguinte */
#define BM_SUMIR 180             /* 3 s do ultimo post ate a conta sumir */
#define BM_FIM   240             /* 4 s da conta sumida ate a janela */
static int bm_on = 0, bm_p = 0, bm_fase = 0;
static unsigned bm_vbl = 0;

// Os tres posts rolam pelas duas telas, como no Healthy: o novo entra em cima e
// empurra o anterior para baixo. O primeiro sai sozinho, embaixo.
static void bm_posta(int n)
{
    if (n == 0) {
        tw_ov_a = tw_pairs[TWP_BOMBER].a;
        tw_ov_k = TW_SO_URA;
    } else {
        tw_ov_a = tw_pairs[TWP_BOMBER + n - 1].a;
        tw_ov_k = tw_pairs[TWP_BOMBER + n].a;
    }
    // O de baixo ja esta assentado nos seguintes; so o de cima carrega.
    tw_t = n ? TW_T_AME : 0;
    tw_spin = 0;
    tw_frame(1);
}

// A pagina que sobra no lugar do perfil. Cada tela mostra a SUA conta: a aberta
// em cima e a privada embaixo - as duas somem, nao so a da KAngel.
static void bm_pagina(uint8_t *d, const char *arroba, int n)
{
    memcpy(d, tweet_bg, 256 * 192);
    fill_b(d, 3, 3, 250, TW_TITLE, C_PANEL);
    for (int x = 3; x < 253; x++) pxb(d, x, 3 + TW_TITLE - 1, C_SEL);
    tw_str(d, 7, 3, "Tweeter", 7, C_BAR);
    tw_str(d, 8, 60, "The user", 8, C_TEXT);
    tw_str(d, 8 + 9 * FONT_W, 60, arroba, n, C_TEXT);
    tw_str(d, 8, 72, "does not exist.", 15, C_TEXT);
    tw_str(d, 8, 96, "What would you like to", 22, C_PANELED);
    tw_str(d, 8, 108, "search for?", 11, C_PANELED);
}

static void bm_sumiu(void)
{
    bm_pagina(tw_buf, TW_HANDLE[1], 12);       /* @raincandy_U, a privada */
    tw_palette(pal_tw, -1);
    tw_pend = 1;
    bm_pagina(tw_top, TW_HANDLE[0], 16);       /* @x_angelkawaii_x, a aberta */
    memcpy(pal_tw_top, pal_tw, 256 * 2);
    tw_top_pend = 1;
}

static void bm_comeca(void)
{
    rot_on = 0;
    rot_atalhos = 0;
    n_toast = 0;
    fim_atual = FIM_STRESSFUL;
    fim_dlg = 0;
    bgm_outra("bgm_kincho.raw");          /* BGM_event_kincho */
    bm_on = 1; bm_p = 0; bm_fase = 0; bm_vbl = vbl_count;
    enter_tweet();
    // O post ja entra assentado: a cena nao comeca com a rodinha de carregar.
    bm_posta(0);
    tw_t = TW_T_AME;
}

static void bm_tick(void)
{
    if (!bm_on) return;
    int dt = (int)(vbl_count - bm_vbl);
    if (bm_fase == 0) {                   /* os tres posts, um por vez */
        if (dt < BM_PASSO) return;
        bm_vbl = vbl_count;
        if (++bm_p < 3) {
            bm_posta(bm_p);
            tw_t = TW_T_AME;
            return;
        }
        bm_fase = 1;
        return;
    }
    if (bm_fase == 1) {                   /* e a conta aberta some */
        if (dt < BM_SUMIR) return;
        bm_vbl = vbl_count;
        bm_fase = 2;
        tw_ov_k = tw_ov_a = -1;
        bm_sumiu();
        return;
    }
    if (dt < BM_FIM || fim_dlg) return;
    fim_dlg = 1;
    draw_fim_dlg(tw_buf);
    tw_pend = 1;
}

/* Ending_Lust (Nymphomania). Duas falas dela e a janela do Hang Out virando uma
   opcao so, sem como fechar - o AsobuLust + Uncloseable do jogo. */
#define LU_FALA  150             /* 2,5 s entre as duas falas */
#define LU_ABRE  210             /* 3,5 s da segunda fala ate a janela */
#define LU_FIM   180             /* 3 s da terceira vez ate a janela do fim */
#define LU_CICLO  120            /* 2 s por leva de fogos, e recomeca */
#define LU_SAIDA  210            /* 3,5 s dela saindo do quarto */
#define LU_CENA   300            /* 5 s de cena do *** */
#define LU_JANELA 3              /* fase: a janela no ar, esperando a escolha */
#define LU_SAINDO 4              /* fase: ela saindo (so na primeira vez) */
#define LU_EFEITO 5              /* fase: os coracoes e o balanco */
#define LU_ACABOU 9              /* fase: as tres vezes ja foram */
static int lu_wf = 0;            /* ultimo quadro vivo mostrado */
static int lu_saiu = 0;          /* ela ja saiu do quarto e nao volta */

/* A cena do *** mora la embaixo, junto do pal_love: e de la que sai a cor da
   parede em que os coracoes se dissolvem. */
static void lv_cena(int f);
static void lu_fogo(int f);

static int lu_on = 0, lu_fase = 0;
static unsigned lu_vbl = 0;
/* Ending_Needy vivo: roda pela mesma maquina do Lust. */
static int lu_vivo = 0;
#define NV_ABRE   132            /* MIDDLE: do JINE007 ate a janela */
#define NV_SAIDA  360            /* Delay(6000) depois do stream_ame_out_e */
#define NV_CENA   192            /* um Yusayusa: 8 balancos de 0,4 s */
#define NV_RABO   204            /* Delay(3400) */
#define LU_POSTA  10             /* fase: os dois posts, e a janela de fim */
#define NV_POSTS  204            /* Delay(3400) com o Poketter no ar */
#define NV_FADE    60            /* o Otona entrando: o LV_FADE do *** */

// Uma das tres vezes. Ela sai do quarto e NAO volta: e o mesmo clipe do ***, e
// o ultimo quadro dele - a cadeira vazia - fica na tela.
static void lu_escolhe(void)
{
    sfx(SND_UI_CONFIRM);
    lu_vezes++;
    lu_vbl = vbl_count;
    // Zero, nao 256: conferido no video, neste final a tela NUNCA apaga
    // durante o ***. Com 256 a de baixo saia escura na primeira vez e a de cima
    // na segunda - na primeira o quadro vivo do clipe repunha a paleta de cima,
    // na segunda nao ha clipe nenhum para repor. A chamada fica porque e ela
    // que arruma o pal_love e o pend_pal; so o escurecimento sai.
    love_dim(0);
    if (lu_saiu) {
        // Ela JA esta fora do quarto: nao ha saida para mostrar de novo. Era
        // isso que a fazia nascer na cadeira a cada escolha.
        lu_fase = LU_EFEITO;
        sfx(SND_SEX_ZUBA);
        return;
    }
    lu_fase = LU_SAINDO;
    live_open();
    live_set_clip(CLIP_STREAM_AME_OUT_E, 0);
    live_af = 0; live_ak = -1;
    sfx(SND_ZAZAZA);
}

static void lu_comeca(void)
{
    rot_on = 0;
    rot_atalhos = 0;
    n_toast = 0;
    fim_atual = FIM_LUST;
    fim_dlg = 0;
    lu_on = 1; lu_fase = 0; lu_vbl = vbl_count;
    // A conversa abre sozinha: e por ela que ele fica sabendo.
    state = ST_JINE; t = 0;
    jn_pal_load();
    dmaCopy(kk(pal_jn), BG_PALETTE_SUB, 256 * 2);
    draw_jine();
}

static void nv_comeca(void)
{
    rot_on = 0;
    rot_atalhos = 0;
    n_toast = 0;
    fim_atual = FIM_NEEDY;
    fim_dlg = 0;
    lu_on = 1; lu_vivo = 1; lu_vezes = 0; lu_saiu = 0;
    lu_fase = N_INRAN;           /* sem as falas do Lust: direto a janela */
    lu_vbl = vbl_count;
}

static void lu_tick(void)
{
    if (!lu_on) return;
    int dt = (int)(vbl_count - lu_vbl);
    if (lu_vivo && lu_fase == LU_SAINDO && dt <= NV_FADE)
        love_dim(dt * 256 / NV_FADE);          /* o Otona do Action_Needy */
    if (lu_vivo && lu_fase == LU_POSTA) {
        tw_spin++; tw_t++;
        tw_frame(0);
        if (dt >= NV_POSTS && !fim_dlg) {
            fim_dlg = 1;
            dt_pal = pal_tw;             /* a paleta no ar e a do Tweeter */
            draw_fim_dlg(sub_gfx);
        }
        return;
    }
    if (lu_fase < N_INRAN) {
        if (dt < jn_espera(fim_inran[lu_fase]) && !jn_pula) return;
        lu_vbl = vbl_count;
        jn_add(0, JK_INRAN, lu_fase, 0, 0);
        sfx(SND_JINE_RECEIVE);
        jn_scroll = 0;
        draw_jine();
        lu_fase++;
        return;
    }
    if (lu_fase == LU_SAINDO) {           /* ela saindo do quarto */
        int nk = live_clip_nkeys(live_clip), want = -1, wf = 0;
        for (int i = 0; i < nk; i++) {
            int tk, fr;
            live_clip_key(live_clip, i, &tk, &fr);
            if (tk > live_af) break;
            want = i; wf = fr;
        }
        if (want >= 0 && want != live_ak) {
            live_ak = want; lu_wf = wf; live_show_frame(wf);
        }
        if (++live_af >= live_clip_len(live_clip))
            live_af = live_clip_len(live_clip);
        if (dt < (lu_vivo ? NV_SAIDA : LU_SAIDA)) return;
        lu_vbl = vbl_count;
        // O out_e acaba com ela de pe, nao com o quarto vazio - e no video a
        // cadeira fica VAZIA. O ultimo quadro do out_a e esse quarto vazio, e
        // e ele que fica dali em diante. Guardado no tr_buf, e sobre ele que a
        // cena desenha.
        live_set_clip(CLIP_STREAM_AME_OUT_A, 0);
        {
            int nk = live_clip_nkeys(live_clip);
            if (nk > 0) {
                int tk, fr;
                live_clip_key(live_clip, nk - 1, &tk, &fr);
                lu_wf = fr;
                live_show_frame(fr);
            }
        }
        dmaCopy(main_gfx, tr_buf, 256 * 192);
        lu_saiu = 1;
        lu_fase = LU_EFEITO;
        sfx(SND_SEX_ZUBA);
        return;
    }
    if (lu_fase == LU_EFEITO) {           /* os coracoes e o balanco */
        int f = dt;
        if (lu_vivo && f >= NV_CENA) {    /* o Delay(3400): quarto parado */
            if (f == NV_CENA) { memcpy(mt_buf, tr_buf, 256 * 192); mt_pend = 1; }
            if (f < NV_CENA + NV_RABO) return;
        }
        if (f == LU_CENA / 2) sfx(SND_SEX_PERO);
        lv_cena(f);               /* a mesma cena do Hang Out */
        if (!lu_vivo) lu_fogo(f); /* e os fogos, que so o Lust tem */
        if (f < (lu_vivo ? NV_CENA + NV_RABO : LU_CENA)) return;
        if (lu_vivo) {
            // A webcam fecha, o Otona sai, e os dois posts com o Poketter
            // maximizado.
            love_dim(0);
            lu_vbl = vbl_count;
            lu_fase = LU_POSTA;
            anim_randomize();
            dirty = 1;
            dt_pal = pal_bottom;
            tw_out = tw_grupo(TWP_NDVIVO, 1);
            enter_tweet();
            return;
        }
        lu_vbl = vbl_count;
        // O quarto limpo volta: sem isto os coracoes da cena ficavam parados na
        // tela enquanto a janela esperava a proxima escolha.
        memcpy(mt_buf, tr_buf, 256 * 192);
        mt_pend = 1;
        // Duas vezes: a segunda ja fecha com a janela do fim.
        if (lu_vezes >= 2) { lu_fase = LU_ACABOU; return; }
        lu_fase = LU_JANELA;
        dirty = 1;
        return;
    }
    if (lu_fase == LU_ACABOU) {           /* as tres ja foram */
        if (dt < LU_FIM || fim_dlg) return;
        fim_dlg = 1;
        dirty = 0;
        draw_fim_dlg(sub_gfx);
        return;
    }
    if (lu_fase == LU_JANELA) return;     /* esperando a escolha dele */
    if (lu_fase == N_INRAN) {
        if (dt < (lu_vivo ? NV_ABRE : LU_ABRE)) return;
        lu_vbl = vbl_count;
        lu_fase = LU_JANELA;
        // A janela do Hang Out abre sozinha, com tudo virado em "***".
        lu_so_sexo = 1;
        state = ST_DESKTOP; t = 0;
        // O painel entra JA ABERTO: o `slide` so avanca no laco normal da
        // area de trabalho, e a cena nao passa por ele - com slide 0 o painel
        // ficava desenhado inteiro fora da tela.
        preview = 1; hg_sel = 2; slide = PV_SLIDE;
        dt_pal = pal_bottom;
        dmaCopy(kk(pal_bottom), BG_PALETTE_SUB, 256 * 2);
        dirty = 1;
        return;
    }
}

static void ig_webcam(void)
{
    ig_on = 0;
    tw_ov_k = tw_ov_a = -1;
    live_open();
    live_set_clip(CLIP_STREAM_AME_OUT_A, 0);
    live_af = 0; live_ak = -1;
    escurecer_desktop();
    state = ST_FIMJINE; t = 0;
}

// O post de despedida fica alguns segundos na tela e entrega a webcam. Como os
// outros finais, o relogio corre no laco principal e conta VBLANK: contar
// voltas daria duracao diferente conforme o peso da tela.
static void ig_tick(void)
{
    if (!ig_on) return;
    if ((int)(vbl_count - ig_vbl) >= IG_POST) ig_webcam();
}

static void ig_comeca(void)
{
    rot_on = 0;
    rot_atalhos = 0;
    n_toast = 0;
    fim_atual = FIM_JINE;
    fim_dlg = 0;
    bgm_stop();
    // O post de despedida entra sozinho e sem nada para responder: e por ele
    // que o jogador fica sabendo, nao por uma janela de aviso.
    ig_on = 1; ig_vbl = vbl_count;
    tw_ov_k = TW_SO_URA;
    tw_ov_a = tw_pairs[TWP_MIDOKU + IG_LIMITE - 1].a;
    enter_tweet();
    // O post ja entra assentado: a cena nao comeca com a rodinha de carregar,
    // e o relogio dela nao depende do quadro em que o post finalmente aparece.
    tw_t = TW_T_AME; tw_spin = 0;
    tw_frame(1);
}

// Uma acao comecou. Se havia notificacao dela na tela sem ninguem ler, conta.
// EventManager: `isThisTurnMidokuMushi = !checkTuutiCleaned()`.
static void ig_conta(void)
{
    if (fim_atual >= 0 || n_toast == 0) return;
    ++ig_n;
    // MidokuMushiTweet: cada recado ignorado custa Stress +4 e Amor -5 e rende
    // um post na conta privada dela, cada vez mais irritado.
    stress += 4;
    affection -= 5;
    clamp_stats();
    if (ig_n <= IG_LIMITE) tw_out = TWP_MIDOKU + ig_n;
    // Event_4timesJINE: no quarto ela pergunta, de quatro jeitos, se ele gosta
    // dela mesmo. E o unico aviso que o jogo da antes do final.
    if (ig_n == IG_LIMITE - 1) {
        stress += 2;
        clamp_stats();
        jn_add(0, JK_SEP, 4, 0, 0);            /* Jine_Label_Status_Y */
        for (int i = 0; i < N_MIDOKU; i++) {
            jn_add(0, JK_MIDOKU, i, 0, 0);
            if (n_toast < 4) { toast_chip[n_toast] = 0;
                               toast_txt[n_toast++] = fim_midoku[i]; }
        }
    }
    // ANOTA o final; quem o comeca e o laco principal, com o jogador de volta
    // na area de trabalho. Comecar aqui punha o Tweeter na tela e logo em
    // seguida o despacho da acao abria a tela dela por cima.
    if (ig_n >= IG_LIMITE) fim_pend = FIM_JINE;
}

// Ending_Sukisuki. Comeca com a conversa aberta: a cena inteira acontece nela.
static void ov_comeca(void)
{
    ov_on = 0;                      /* so depois de a webcam fechar o quadro */
    ov_t = 0; ov_tr = 0; ov_falas = 0; ov_n = 0; ov_dlg = 0;
    // A cena congela a webcam. Sem fechar um quadro antes, ela ficava parada no
    // meio de um desenho e a Ame saia suja.
    anim_set(anim_i);
    anim_tick();
    ov_on = 1;
    rot_on = 0;                     /* nenhum outro roteiro manda aqui */
    rot_atalhos = 0;                /* SetShortcutState(false) */
    n_toast = 0;
    state = ST_JINE; t = 0;
    jn_pal_load();
    dmaCopy(kk(pal_jn), BG_PALETTE_SUB, 256 * 2);
    jn_scroll = 0;
    jn_add(0, JK_SEP, 4, 0, 0);
    draw_jine();
}

// A tela de GAME OVER: as duas telas em azul, a grade dos finais e os creditos
// em cima, o agradecimento embaixo.
static void draw_gameover(void)
{
    memset(main_gfx, 0, 256 * 192);
    memset(sub_gfx, 0, 256 * 192);

    // a grade: um quadradinho por final, cheio nos que o jogador ja viu
    text_b(main_gfx, 8, 10, "ENDING", 1);
    {
        int x0 = 56;
        for (int i = 0; i < N_FIM; i++) {
            int x = x0 + i * 8;
            if (endings & (1 << i)) fill_b(main_gfx, x, 8, 6, 7, 1);
            else for (int k = 0; k < 6; k++) {
                pxb(main_gfx, x + k, 8, 1); pxb(main_gfx, x + k, 14, 1);
                pxb(main_gfx, x, 8 + k, 1); pxb(main_gfx, x + 5, 8 + k, 1);
            }
        }
    }
    text_esc(main_gfx, 8, 20, "GAME OVER", 1, 3);
    nome_2x(main_gfx, 50, FIM_NOME(fim_atual));
    // 11 linhas a 9 px terminam em 189: e o que cabe abaixo do nome.
    for (int i = 0; i < N_CREDITO; i++)
        text_b(main_gfx, 8, 90 + i * 9, fim_creditos[i], 1);

    text_b(sub_gfx, 8, 150, "Thank You for Dosing!", 1);
    text_b(sub_gfx, 8, 162, "Press Anywhere to Proceed", 1);
    dmaCopy(kk(pal_go), BG_PALETTE, 256 * 2);
    dmaCopy(kk(pal_go), BG_PALETTE_SUB, 256 * 2);
}

static void enter_gameover(int qual)
{
    fim_atual = qual;
    // as imagens que o jogo guarda no fim de cada um destes
    if (qual == FIM_KYOUSO) ft_marca(FOTO_KYOUSO);
    if (qual == FIM_NETSHUT) ft_marca(FOTO_NETSHUT);
    if (qual == FIM_IDEON) {
        ft_marca(FOTO_ID_WIKI); ft_marca(FOTO_ID_SEINARU); ft_marca(FOTO_ID_NEWS);
        ft_marca(FOTO_ID_FUTABA2); ft_marca(FOTO_ID_FUTABA); ft_marca(FOTO_ID_INSTA);
    }
    band_desl = 0; band_h = 0;
    bgSetScroll(2, 0, 0);
    bgUpdate();
    tl_on = tl_serra = 0;
    arco = 0;
    bleed = 0;
    bgm_band = 0;
    bgm_warp = 0;
    gedatsu = kakusei = 0;
    // A inversao do dia 27 e permanente DENTRO da partida, mas tem de morrer
    // com ela: sem isto o cartao, o menu e a tela de titulo saiam invertidos.
    endings |= (1 << qual);
    sav_salva();
    for (int i = 0; i < 256; i++) pal_go[i] = ARGB16(1, 0, 1, 31);
    pal_go[1] = ARGB16(1, 31, 31, 31);
    // EndingManager: StopAll() e entao SE_bluescreen - o beep longo da tela
    // azul. E a unica coisa que se ouve aqui.
    bgm_stop();
    sfx(SND_BLUESCREEN);
    bgHide(veu_bg);
    state = ST_GAMEOVER; t = 0;
    draw_gameover();
}

// Um passo da cena. Ela fala; passadas OV_ANTES falas, o "love you" comeca a
// aparecer em rosa nas duas telas; passados OV_PARA deles, abre a janela.
static void ov_tick(void)
{
    if (!ov_on || ov_dlg) return;
    if (++ov_t >= OV_FALA) {
        ov_t = 0;
        jn_add(0, JK_LOVE, ov_falas == 0 ? 0 : 1, 0, 0);
        ov_falas++;
        sfx(SND_JINE_RECEIVE);
        draw_jine();
    }
    if (ov_falas < OV_ANTES || ov_n >= OV_MAX) return;
    if (++ov_tr < OV_ROSA) return;
    ov_tr = 0;
    // um lugar qualquer, alternando as telas para as duas se encherem
    ov_pos[ov_n].tela = (uint8_t)(ov_n & 1);
    ov_pos[ov_n].x = (uint8_t)(8 + (rand() % 180));
    ov_pos[ov_n].y = (uint8_t)(16 + (rand() % 160));
    if (ov_pos[ov_n].tela == 0)
        text_b(main_gfx, ov_pos[ov_n].x, ov_pos[ov_n].y, "love you", C_SEL);
    ov_n++;
    if (ov_n >= OV_PARA) {              /* NotificationManager.osimai() */
        ov_dlg = 1; fim_dlg = 1; fim_atual = FIM_SUKISUKI;
    }
    draw_jine();
}

// A janela de e-mail, na tela de cima. Na fase 1 so a sala do PostPet; na 2, a
// janela com o texto por cima dela, como no jogo.
static void draw_mail(void)
{
    const int AY = 21;                       /* onde a sala comeca */
    memset(main_gfx, C_MW_BG, 256 * 192);
    memcpy(main_gfx + AY * 256, mail_pix, MAIL_W * MAIL_H);

    // a barra de titulo da janela da sala
    fill_b(main_gfx, 0, 8, 256, 13, C_MW_BAR);
    text_b(main_gfx, 4, 11, "E-Mail", C_MW_TIT);
    text_b(main_gfx, 238, 11, "X", C_MW_TIT);
    for (int x = 0; x < 256; x++) {
        pxb(main_gfx, x, 8, C_MW_ED);
        pxb(main_gfx, x, AY + MAIL_H, C_MW_ED);
    }

    if (mail_fase < 2) return;

    // a janela do texto, por cima e recuada, como no original
    const int X = 4, Y = 12, W = 248, H = 176;
    fill_b(main_gfx, X, Y, W, H, C_MW_BG);
    for (int i = 0; i < W; i++) {
        pxb(main_gfx, X + i, Y, C_MW_ED);
        pxb(main_gfx, X + i, Y + H - 1, C_MW_ED);
    }
    for (int i = 0; i < H; i++) {
        pxb(main_gfx, X, Y + i, C_MW_ED);
        pxb(main_gfx, X + W - 1, Y + i, C_MW_ED);
    }
    fill_b(main_gfx, X + 1, Y + 1, W - 2, 12, C_MW_BAR);
    text_b(main_gfx, X + 4, Y + 3, "E-Mail", C_MW_TIT);
    text_b(main_gfx, X + W - 12, Y + 3, "X", C_MW_TIT);
    int y = Y + 17;
    for (int i = 0; i < MAIL_LINHAS; i++) {
        if (!mail_txt[i][0]) { y += MAIL_VAZ; continue; }
        text_b(main_gfx, X + 6, y, mail_txt[i], C_MW_TXT);
        y += MAIL_LIN;
    }
}

static void mail_abre(void)
{
    mail_fase = 1;
    memcpy(pal_mail, mail_pal, MAIL_NCOR * 2);
    pal_mail[C_MW_BG]  = ARGB16(1, 31, 31, 31);
    pal_mail[C_MW_ED]  = ARGB16(1, 4, 4, 12);
    pal_mail[C_MW_BAR] = ARGB16(1, 10, 10, 24);
    pal_mail[C_MW_TXT] = ARGB16(1, 5, 5, 14);
    pal_mail[C_MW_TIT] = ARGB16(1, 31, 31, 31);
    sfx(SND_MAIL);
    draw_mail();
    dmaCopy(kk(pal_mail), BG_PALETTE, 256 * 2);
    // a tela de baixo apaga e para de responder ate a conversa abrir
    escurecer_desktop();
}

// Fim do evento: a webcam volta para cima e a area de trabalho acende.
static void mail_fecha(void)
{
    mail_fase = 0;
    anim_set(anim_i);
    state = ST_DESKTOP; t = 0; dirty = 1;
    dt_pal = pal_bottom;
    dmaCopy(kk(pal_bottom), BG_PALETTE_SUB, 256 * 2);
    sfx(SND_UI_CANCEL);
}

// Um passo do fade. O icone que esta entrando fica pintado na camada de veu
// com o papel de parede limpo, e o REG_BLDALPHA_SUB varre de "so veu" (icone
// invisivel) para "so arte" (icone inteiro).
static void rev_tick(void)
{
    if (!rev_on) return;
    if (rev_t == 0) {
        // pinta na camada de veu a forma do icone, com o fundo limpo
        fill_b(veu_gfx, 0, 0, 256, 192, 0);
        const app_slot_t *a = &app_slots[rev_n];
        for (int y = a->y; y < a->y + a->h; y++)
            for (int x = a->x; x < a->x + a->w; x++) {
                int q = y * 256 + x;
                if (bottom_pix[q] != bottom_clean[q])
                    pxb(veu_gfx, x, y, bottom_clean[q]);
            }
        sfx(SND_PIEN);
        dirty = 1;                 /* o icone passa a ser desenhado */
    }
    int ev = 16 - 16 * rev_t / REV_DUR;      /* 16 = so veu, 0 = so arte */
    REG_BLDALPHA_SUB = (uint16_t)(((16 - ev) << 8) | ev);
    if (++rev_t < REV_DUR) return;
    rev_t = 0;
    if (++rev_n >= N_APPS) {
        rev_on = 0;
        rev_n = N_APPS;
        fill_b(veu_gfx, 0, 0, 256, 192, 0);
        REG_BLDALPHA_SUB = (6 << 8) | 10;    /* o veu volta ao normal */
        dirty = 1;
    }
}

// Os pontinhos que aparecem enquanto ela digita, um por vez. A largura nao
// muda para o balao nao ficar pulando de tamanho.
static const char *jn_dots(void)
{
    static const char *const D[3] = { ".  ", ".. ", "..." };
    // Anda pelo relogio de video, nao pelo rot_t: fora do roteiro - no
    // Ending_Work, por exemplo - o rot_t nao corre e as reticencias congelavam.
    return D[((vbl_count / 14) % 3)];
}

// O tempo de digitar uma fala.
static int rot_espera(int fala)
{
    const char *m = rot_fala[fala];
    int n = 0;
    while (m[n]) n++;
    int q = ROT_BASE + n * ROT_CHAR;
    return q > ROT_MAXT ? ROT_MAXT : q;
}

// DelaySkippable: um toque adianta o que estiver sendo esperado.
static void rot_pula(void)
{
    if (!rot_on || rot_i >= N_ROTEIRO) return;
    const rpasso_t *p = &roteiro[rot_i];
    if (p->kind == RP_JINE)   rot_t = rot_espera(p->a);
    if (p->kind == RP_ESPERA) rot_t = p->a;
    if (p->kind == RP_OPCAO && rot_t < ROT_OPCT) rot_t = ROT_OPCT - 1;
}

// A acao de entrada de um passo: roda uma vez, quando a fila chega nele.
static void rot_inicia(const rpasso_t *p)
{
    switch (p->kind) {
    case RP_JINE:
        // Entra so o balao de reticencias; a fala mesmo chega no rot_termina.
        jn_add(0, JK_DOTS, p->a, 0, 0);
        if (state == ST_JINE || jn_topo) draw_jine();
        break;

    case RP_ATALHOS:
        // No Dia 1 quase tudo fica escuro: so o atalho de transmitir responde,
        // e nele o rotulo vira "Login".
        rot_atalhos = (uint8_t)p->a;
        // Liberar tudo e o momento da revelacao. Ela nao comeca aqui: espera o
        // jogador sair do JINE, que e onde ele esta quando isto acontece.
        if (p->a == (1 << N_APPS) - 1) { rev_pend = 1; rev_n = 0; rev_t = 0; }
        dirty = 1;
        break;

    case RP_TUTORIAL:
        tip_qual = (int)p->a;
        tip_rosto = 1;
        tip_y = 40;
        tip_x = 40;
        dirty = 1;
        break;

    case RP_OPCAO:
        // Ainda nao: elas entram no rot_tick, depois do tempo de leitura.
        rot_opc = -1;
        break;

    case RP_STATUS: {
        // Os valores fixos que o login atribui, com o Task Manager contando.
        const int8_t *st = rot_status[p->a];
        int dif[N_STATS] = { st[0] - followers, st[1] - stress,
                             st[2] - affection, st[3] - darkness };
        followers = st[0]; stress = st[1];
        affection = st[2]; darkness = st[3];
        tm_queue(dif);
        break;
    }

    case RP_LOGIN:
        // Nada a fazer: o atalho ja foi liberado no passo anterior e a fila
        // fica aqui ate o botao da janela resolver.
        break;

    case RP_LIVE:
        // Action_HaishinStart: no Dia 1 ela nao pergunta o assunto. O jogador
        // ainda nao tem ficha nenhuma - e por isso que o jogo pula a escolha e
        // entra direto na transformacao, com o roteiro fixo do Day 0.
        live_sel = LIVE_OF(0, 1);   /* so serve para o post do Tweeter */
        scr_live = 0;               /* Live.SetScenario(Day0) */
        preview = -1;
        enter_bank();
        break;

    case RP_MAIL:
        mail_abre();
        break;

    case RP_MAILTXT:
        mail_fase = 2;
        draw_mail();
        break;

    case RP_JINEABRE:
        // A conversa abre sozinha: e ela que explica o que aquele e-mail quer
        // dizer, e o jogador nao tem escolha de ignorar.
        n_toast = 0;
        state = ST_JINE; t = 0;
        jn_pal_load();
        dmaCopy(kk(pal_jn), BG_PALETTE_SUB, 256 * 2);
        jn_scroll = 0;
        draw_jine();
        break;

    case RP_SEP:
        jn_add(0, JK_SEP, 4, 0, 0);      /* Jine_Label_Aim: "Goal" */
        if (state == ST_JINE) draw_jine();
        break;

    case RP_DIA:
        // StatusManager.timePassingToNextMorning: o DayPassing do fim do Dia 1
        // nao avanca UM periodo, pula para a manha seguinte. Com time_pend++ a
        // noite so virava madrugada e o dia nunca mudava.
        time_pend = 3 - daypart;
        go_avancar();
        break;
    }
}

// A acao de saida: o balao de reticencias vira a fala.
static void rot_termina(const rpasso_t *p)
{
    if (p->kind != RP_JINE) return;
    for (int r = JN_ROWS - 1; r >= 0; r--)
        if (jn_kind[r] == JK_DOTS) { jn_kind[r] = JK_ROT; break; }
    sfx(SND_JINE_RECEIVE);
    // Com a conversa fechada a fala vira notificacao no canto, como qualquer
    // mensagem dela: e por ela que o jogador abre o JINE.
    if (state != ST_JINE && !jn_topo && n_toast < 4) {
        toast_chip[n_toast] = 0;
        toast_txt[n_toast++] = rot_fala[p->a];
    }
    if (state == ST_JINE || jn_topo) draw_jine(); else dirty = 1;
}

// O passo acabou? Os que abrem tela esperam alguem avisar pelo rot_ok.
static int rot_pronto(const rpasso_t *p)
{
    switch (p->kind) {
    case RP_ESPERA:   return rot_t >= p->a;
    case RP_JINE:     return rot_t >= rot_espera(p->a);
    case RP_TUTORIAL:
        // Nao bloqueia. No original o ShowTutorial roda junto com o StartOption:
        // o balao esta ali para explicar as opcoes, entao esperar que o jogador
        // o feche antes de oferecer a resposta inverte a cena.
        return 1;
    case RP_OPCAO:
        // So depois de as respostas terem aparecido E ele ter escolhido.
        return rot_t > ROT_OPCT && rot_opc < 0;
    case RP_LOGIN:    return rot_ok;
    case RP_LIVE:
        // Comecou saindo da area de trabalho; acabou quando o jogador volta a
        // ela, ja depois do resultado e dos dois posts do Tweeter. Os primeiros
        // quadros ainda sao ST_DESKTOP, antes de a transformacao assumir.
        return rot_t > 4 && state == ST_DESKTOP;
    default:          return 1;                 /* acao instantanea */
    }
}

// Uma batida da fila. Chamada em TODO quadro, seja qual for a tela: o roteiro
// atravessa a stream, o Tweeter e a virada de dia sem perder o lugar.
static void rot_tick(void)
{
    if (!rot_on || rot_i >= N_ROTEIRO) return;
    const rpasso_t *p = &roteiro[rot_i];
    if (rot_t < 0) { rot_t = 0; rot_inicia(p); } else { rot_t++; }
    if (p->kind == RP_OPCAO && rot_t == ROT_OPCT) {
        // A pergunta fica sozinha na tela primeiro; so entao as respostas.
        rot_opc = (int)p->a;
        rot_opc_n = (int)p->b;
        if (state == ST_JINE) draw_jine(); else dirty = 1;
    }
    if (!rot_pronto(p)) {
        // os pontinhos animam: um redesenho a cada troca de fase, nao por quadro
        if (p->kind == RP_JINE && rot_t % 14 == 0 &&
            (state == ST_JINE || jn_topo)) draw_jine();
        return;
    }
    rot_termina(p);
    rot_ok = 0;
    rot_t = -1;
    if (++rot_i >= N_ROTEIRO || roteiro[rot_i].kind == RP_FIM) {
        rot_on = 0;
        rot_atalhos = 0x3F;      /* seja como for, o jogador assume no fim */
        dirty = 1;
    }
}

// Antes do Dia 2 os atalhos nem estao na tela; durante a revelacao, so os que
// ja entraram. Fora do roteiro, todos.
static int app_visivel(int i)
{
    if (ad_on) return 0;                 /* Ending_Completed: ShortCutParent apagado */
    if (!rot_on) return 1;
    if (rev_on) return i <= rev_n;
    if (rot_atalhos == (1 << N_APPS) - 1) return 1;
    return (rot_atalhos >> i) & 1;
}

/* Que dia vai na tela.
 *
 * O save de teste pode estar em qualquer dia, e o `day` global e o dele. Mas a
 * cena do INTERNET OVERDOSE anda do 25 ao 29 por conta propria, e era esse o
 * numero que aparecia errado na barra de tarefas e na transmissao. Deduzir da
 * FASE evita o que daria errado de outro jeito: uma variavel a mais para
 * lembrar de atualizar em cada uma das dezessete transicoes. */
static int dia_tela(void)
{
    if (io_on) switch (io_fase) {
    case IOF_D25J: case IOF_D25E: case IOF_H25: case IOF_TW25:   return 25;
    case IOF_D26E: case IOF_D26F: case IOF_H26: case IOF_TW26:   return 26;
    case IOF_D27F: case IOF_ABRE:  case IOF_OLHOS:
    case IOF_DIALOGO: case IOF_FRASCOS: case IOF_PULSO:
    case IOF_INVERTE: case IOF_H27:                              return 27;
    case IOF_D28:  case IOF_D28H:  case IOF_D28G:
    case IOF_D28J: case IOF_TW28:  case IOF_POEMA: case IOF_H28: return 28;
    case IOF_D29J: case IOF_D29:   case IOF_YUGAMI:
    case IOF_DARK:                                               return 29;
    default: break;
    }
    return day;
}

static void sr_mesa(uint8_t *d);
static void draw_desktop(void)
{
    char buf[12];
    uint8_t *vram = sub_gfx;
    sub_gfx = dt_buf;               /* monta em RAM, copia depois do vblank */
    memcpy(sub_gfx, bottom_pix, 256 * 192);

    // O veu do atalho de transmitir, fora da noite. So e redesenhado quando
    // muda de estado: refazendo a cada quadro, a limpeza aparecia como um
    // piscar do retangulo sempre que a area de trabalho era redesenhada.
    // Os icones vem desenhados dentro do bottom_pix, entao esconder um e
    // repintar o retangulo dele com o papel de parede limpo.
    for (int i = 0; i < N_APPS; i++) {
        if (app_visivel(i)) continue;
        const app_slot_t *a = &app_slots[i];
        for (int y = a->y; y < a->y + a->h; y++)
            for (int x = a->x; x < a->x + a->w; x++)
                pxb(sub_gfx, x, y, bottom_clean[y * 256 + x]);
    }

    int trancado;
    if (rot_on) trancado = (~rot_atalhos) & ((1 << N_APPS) - 1);
    else        trancado = pode_stream() ? 0 : 1;
    // A coluna do surto acende TUDO: e o convite para clicar.
    if (io_hakkyo) trancado = 0;
    for (int i = 0; i < N_APPS; i++)
        if (!app_visivel(i)) trancado &= ~(1 << i);   /* escondido nao se veste */
    {
        // Um atalho trancado fica escuro, com o mesmo veu de quando ela nao
        // pode transmitir - mas com a FORMA do icone, nao um retangulo em cima
        // dele. O que difere do papel de parede limpo E o desenho do icone,
        // entao a propria arte diz onde o veu deve cair.
        static int veu_on = -1;
        if (trancado != veu_on) {
            fill_b(veu_gfx, 0, 0, 256, 192, 0);
            for (int i = 0; i < N_APPS; i++)
                if (trancado & (1 << i)) {
                    const app_slot_t *a = &app_slots[i];
                    for (int y = a->y; y < a->y + a->h; y++)
                        for (int x = a->x; x < a->x + a->w; x++) {
                            int p = y * 256 + x;
                            if (bottom_pix[p] != bottom_clean[p])
                                pxb(veu_gfx, x, y, C_VEU);
                        }
                }
            veu_on = trancado;
        }
    }

    // rotulo de cada icone, centralizado na coluna. No Dia 1 o atalho de
    // transmitir se chama "Login", e o que o roteiro nao liberou fica apagado.
    for (int i = 0; i < N_APPS; i++) {
        if (!app_visivel(i)) continue;
        // O rotulo e escrito em tempo de execucao, entao nao entra no veu e nao
        // tem como esmaecer junto. Ele espera o icone dele acabar de entrar -
        // caindo sozinho, o texto aparecia solido sobre um icone fantasma.
        if (rev_on && i >= rev_n) continue;
        const app_slot_t *a = &app_slots[i];
        // "Login" so enquanto o roteiro esta na fase de logar, isto e,
        // quando ele liberou ESSE atalho e mais nenhum.
        // No dia 28 todo atalho se chama "<". O jogo nao explica; e so o que
        // sobrou do nome.
        const char *rot = io_hakkyo ? "<"
                        : ((i == 0 && rot_atalhos == 0x01) ? "Login" : a->label);
        int w = 0;
        for (const char *p = rot; *p; p++) w += FONT_W;
        // O icone escurece (perde a cor); o rotulo DESBOTA. Medido no traco da
        // letra: 69 quando livre, 126 desbotado. Escurecer o texto o deixava em
        // 48, mais forte que o livre - o contrario de desabilitado.
        text_b(sub_gfx, a->x + (COL_W - w) / 2, a->y + ICO_SZ + 1, rot,
               (trancado & (1 << i)) ? C_PANELED : C_TEXT);
    }

    // o "!" de novidade nos atalhos
    for (int i = 0; i < N_APPS; i++) {
        if (!io_hakkyo && !app_tem_ideia(i)) continue;   /* no surto, todos */
        // Na mesa preta do dia 28 o "!" so existe na coluna acesa: antes e
        // depois dela os atalhos estao desligados, e no original nao anunciam.
        if (io_on && io_preto >= 2 && !io_hakkyo) continue;
        if (!app_visivel(i)) continue;
        if (trancado & (1 << i)) continue;   /* trancado nao anuncia nada */
        const app_slot_t *a = &app_slots[i];
        chip_marca(sub_gfx, a->x + COL_W / 2 + 8, a->y + 1);
    }

    tm_panel(0, 0);

    // taskbar: o relogio troca com o periodo do dia
    for (int wy = 0; wy < WATCH_SZ; wy++)
        for (int wx = 0; wx < WATCH_SZ; wx++) {
            uint8_t v = watch_ico[(daypart % 3) * WATCH_SZ * WATCH_SZ
                                  + wy * WATCH_SZ + wx];
            if (v) px(196 + wx, TASKBAR_Y + 3 + wy, v);
        }
    sm_botao();                      /* o START, com o logo do Windose */
    text_b(sub_gfx, 212, TASKBAR_Y + 5, "DAY", C_PANEL);
    utoa_r((unsigned)dia_tela(), buf);
    text_b(sub_gfx, 212 + 4 * FONT_W, TASKBAR_Y + 5, buf, C_PANEL);

    // Notificacao: o rostinho da Ame a esquerda e o texto cortado DENTRO da
    // caixa - antes as reticencias caiam fora da barra.
    for (int i = 0; i < n_toast; i++) {
        int y = TASKBAR_Y - 16 - i * 14;
        fill_b(sub_gfx, 118, y, 134, 14, C_PANELBG);
        for (int k = 0; k < 134; k++) { px(118 + k, y, C_PANELED);
                                        px(118 + k, y + 13, C_PANELED); }
        for (int fy = 0; fy < FACE_SZ; fy++)
            for (int fx = 0; fx < FACE_SZ; fx++) {
                uint8_t v = ame_face[fy * FACE_SZ + fx];
                if (v) px(119 + fx, y + fy, v);
            }
        const char *m = toast_txt[i];
        int cabe = (252 - 136) / FONT_W;          /* caracteres ate a borda */
        int j = 0;
        for (; j < cabe - 3 && m[j]; j++)
            draw_char_b(sub_gfx, 136 + j * FONT_W, y + 3, m[j], C_TEXT);
        if (m[j]) text_b(sub_gfx, 136 + j * FONT_W, y + 3, "...", C_TEXT);
    }

    // o painel de escolha do Hang Out / do Sleep, quando esta aberto
    if (preview >= 0) draw_preview();

    if (flash > 0 && flash_slot >= 0) {
        const app_slot_t *a = &app_slots[flash_slot];
        box(a->x + 1, a->y - 1, a->w - 2, a->h, C_SEL);
    }

    // Pop-up de passagem de tempo: o relogio so anda quando o jogador clica
    // aqui (System_GO_Daypart1/2 e System_GO_NextDay). So aparece depois que o
    // Task Manager terminou de contar, e sobe junto com as notificacoes.
    if (time_pend > 0 && tm_t < 0 && preview < 0 && !rot_on) {
        int gy = go_y();
        fill_b(sub_gfx, GO_X, gy, GO_W, GO_H, C_PANELBG);
        for (int i = 0; i < GO_W; i++) { px(GO_X + i, gy, C_SEL);
                                         px(GO_X + i, gy + GO_H - 1, C_SEL); }
        for (int i = 0; i < GO_H; i++) { px(GO_X, gy + i, C_SEL);
                                         px(GO_X + GO_W - 1, gy + i, C_SEL); }
        trip_sprite(sub_gfx, GO_X + 5, gy + 3, go_icone(), SP_WATCH, SP_WATCH);
        text_b(sub_gfx, GO_X + 24, gy + 6, go_texto(), C_TEXT);
    }

    draw_tip();
    sr_mesa(dt_buf);
    dr_icones();                     /* o secret.txt e o Diary */
    ev2_ligacao();                   /* Event_Amecalling: o telefone tocando */
    sm_desenha();                    /* o menu Start fica por cima de tudo */
    sub_gfx = vram;
    dt_pend = 1;
    if (!dt_pal) dt_pal = pal_bottom;
}

// Chegou de volta: aplica os efeitos, o Task Manager conta e sai um post.
static void end_trip(void)
{
    if (tr_fim) return;
    tr_fim = 1;
    const place_t *p = zk_on ? &PL_ZIKKA : &places[mp_sel];
    stress    += p->stress;
    affection += p->favor;
    darkness  += p->yami;
    clamp_stats();
    acao_bonus(JK_ODEKAKE, p->nome);
    time_pend += p->tempo;        // o relogio so anda pelo pop-up
    {
        int d2[N_STATS] = { 0, p->stress, p->favor, p->yami };
        tm_queue(d2);
    }
    {   // o post de saida: CommandType.Odekake_<lugar>; Odaiba nao tem
        static const int16_t LI[N_PLACE] = TWP_LUGAR_INI, LN[N_PLACE] = TWP_LUGAR_N;
        tw_out = mp_sel >= N_PLACE ? tw_grupo(TWP_ODEKAKE, TWP_ODEKAKE_N)
               : LN[mp_sel] ? tw_grupo(LI[mp_sel], LN[mp_sel]) : 0;
    }
    if (zk_on) {
        // Event_Hometown: o JINE de agradecimento e o post da visita, no lugar
        // da HangOut_LINE e do post de saida de sempre.
        zk_on = 0;
        tw_out = tw_grupo(TWP_ZIKKA, 1);
        jn_add(0, JK_ZIKKA, 0, 0, 0);
        if (n_toast < 4) { toast_chip[n_toast] = 0;
                           toast_txt[n_toast++] = fala_zikka;
                           sfx(SND_NOTIFICATION); }
    } else
    {   // NgoEvent.BackFromOdekake: voltando do role ela sorteia uma
        // HangOut_LINE em vez da conversa avulsa do dia
        int h = rand() % N_HANG;
        jn_add(0, JK_HANG, h, 0, 0);
        if (n_toast < 4) { toast_chip[n_toast] = 0;
                           toast_txt[n_toast++] = jine_hang[h];
                           sfx(SND_NOTIFICATION); }
    }
    anim_randomize();
    dirty = 1;
    bgm_desktop();
    // O post vem primeiro; o Task Manager e o relogio ficam para quando ela
    // estiver de volta no quarto.
    enter_tweet();
}

// jn_txt >= 0 e uma mensagem avulsa; negativo e a reacao a uma figurinha,
// codificada como -1 - indice_da_variante.
static const char *jn_text(int r)
{
    if (jn_kind[r] == JK_FOTO) return "";
    if (jn_kind[r] == JK_RENDA) return jine_renda[jn_txt[r]];
    if (jn_kind[r] == JK_HANG)  return jine_hang[jn_txt[r]];
    if (jn_kind[r] == JK_NETA)  return neta_talk[jn_txt[r]];
    if (jn_kind[r] == JK_DOTS)  return jn_dots();
    if (jn_kind[r] == JK_LOVE)  return jn_txt[r] ? "I love you" : "p-chan";
    if (jn_kind[r] == JK_BAD)   return fim_bad[jn_txt[r]];
    if (jn_kind[r] == JK_NEEDY) return fim_needy[jn_txt[r]];
    if (jn_kind[r] == JK_WORK)  return fim_work[jn_txt[r]];
    if (jn_kind[r] == JK_WOPC)  return fim_work_op[jn_txt[r]];
    if (jn_kind[r] == JK_EVENT) return ev_fala[jn_txt[r]];
    if (jn_kind[r] == JK_EV2 || jn_kind[r] == JK_EV2OP) return ev2_txt[jn_txt[r]];
    if (jn_kind[r] == JK_EV2KB)  return ev2_kbtxt[jn_txt[r] & 3];
    if (jn_kind[r] == JK_EV2FMT) return ev2_fmt[jn_txt[r] & 3];
    if (jn_kind[r] == JK_EVOPC) return ev_resp[jn_txt[r]];
    if (jn_kind[r] == JK_MIDOKU) return fim_midoku[jn_txt[r]];
    if (jn_kind[r] == JK_INRAN)  return fim_inran[jn_txt[r]];
    if (jn_kind[r] == JK_SUI)    return fim_sui[jn_txt[r]];
    if (jn_kind[r] == JK_NORM)   return fim_norm[jn_txt[r]];
    if (jn_kind[r] == JK_NOPC)   return fim_norm_op[jn_txt[r]];
    if (jn_kind[r] == JK_CARTA)  return fim_carta[jn_txt[r]];
    if (jn_kind[r] == JK_GEDAT)  return fim_gedatsu[jn_txt[r]];
    if (jn_kind[r] == JK_YARI)   return fim_yari[jn_txt[r]];
    if (jn_kind[r] == JK_YOPC)   return fim_yari_op[jn_txt[r]];
    if (jn_kind[r] == JK_JIKKA)  return fim_jikka[jn_txt[r]];
    if (jn_kind[r] == JK_JISATU) return fim_jisatu[jn_txt[r]];
    if (jn_kind[r] == JK_MVJINE) return mv_jine[jn_txt[r]];
    if (jn_kind[r] == JK_ZIKKA)  return fala_zikka;
    if (jn_kind[r] == JK_KBTXT)  return kb_buf;
    if (jn_kind[r] == JK_HAPPY)  return fim_happy[jn_txt[r]];
    if (jn_kind[r] == JK_GRAND)  return fim_grand[jn_txt[r]];
    if (jn_kind[r] == JK_GINGA)  return ginga_jine[jn_txt[r]];
    if (jn_kind[r] == JK_WC)     return io_wc[jn_txt[r]];
    if (jn_kind[r] == JK_SURTO)  return surto_jine[jn_txt[r]];
    if (jn_kind[r] == JK_DA)     return da_jine[jn_txt[r]];
    if (jn_kind[r] == JK_LIVRE)  return tw_livre;
    if (jn_kind[r] == JK_IDEON)  return ideon_jine[jn_txt[r] % N_ID_JINE];
    if (jn_kind[r] == JK_ADIEU)
        return (jn_txt[r] >= 0 && jn_txt[r] < N_AD_PASSO && ad_passo[jn_txt[r]].txt)
               ? ad_passo[jn_txt[r]].txt : "";
    // As duas do INTERNET OVERDOSE vem com o indice CONFERIDO. O historico do
    // JINE guarda 24 mensagens e estas conversas tem mais que isso, entao elas
    // dao a volta nele - e um indice fora de faixa aqui viraria um ponteiro
    // qualquer entregue ao desenho de texto. Fora de faixa, devolve vazio: um
    // buraco na tela se ve e se conserta; um ponteiro solto derruba o ARM9.
    if (jn_kind[r] == JK_IOD1) {
        int i = jn_txt[r];
        return (i >= 0 && i < N_IO_D1) ? io_d1[i] : "";
    }
    if (jn_kind[r] == JK_IOD1OP) {
        int i = jn_txt[r];
        return (i >= 0 && i < N_IO_D1_OP) ? io_d1_op[i].txt : "";
    }
    if (jn_kind[r] == JK_IO) {
        int i = jn_txt[r];
        if (i >= IO_D29) {
            i -= IO_D29;
            return (i >= 0 && i < N_IO_D5) ? io_d5[i] : "";
        }
        return (i >= 0 && i < N_IO_D4) ? io_d4[i] : "";
    }
    if (jn_kind[r] == JK_IOOP) {
        int i = jn_txt[r];
        if (i >= IO_D29) {
            i -= IO_D29;
            return (i >= 0 && i < N_IO_D5_OP) ? io_d5_op[i].txt : "";
        }
        return (i >= 0 && i < N_IO_D4_OP) ? io_d4_op[i].txt : "";
    }
    if (jn_kind[r] == JK_QUIZ) {
        int p = jn_txt[r] >> 5, v = jn_txt[r] & 31;
        if (p == 0) return places[v].nome;
        if (p == 1) return fim_vezes[v];
        return fim_trauma[v];
    }
    if (jn_kind[r] == JK_ROT)   return rot_fala[jn_txt[r]];
    if (jn_txt[r] >= 0) return jine_msg[jn_txt[r]];
    return jine_stamps[jn_stamp[r]].reply[-1 - jn_txt[r]];
}

// A janela do Tweeter em um quadro: cada post so e redesenhado enquanto esta
// "vivo" (entrando, ou com comentario novo), para nao piscar a tela toda.
static void tw_frame(int forca)
{
    // Com a linha do tempo no ar quem manda nas telas e ela: as cenas que a
    // usam continuam chamando o tw_frame no tique, e sem esta saida o Poketter
    // redesenhava a dupla por cima da lista no quadro seguinte.
    if (tl_on) return;
    const twpair_t *pr = &tw_pairs[tw_page];
    int p_k = (tw_ov_k >= 0) ? tw_ov_k : pr->k;
    int p_a = (tw_ov_a >= 0) ? tw_ov_a : pr->a;
    int ia = tw_t - TW_T_AME;                 /* idade do post da Ame */
    int ik = tw_t - TW_T_KAN;                 /* idade do post da KAngel */
    // Lado sem post (255 na tabela, ou o primeiro passo do Normie Life) fica na
    // rodinha para sempre: com idade negativa o tw_draw_post desenha o
    // "loading" e nem chega a indexar o tweets[].
    if (p_a >= N_TWEET) ia = (tw_ov_a < 0 && pr->a >= N_TWEET) ? -2 : -1;
    if (p_k >= N_TWEET) ik = -1;

    int vive_a = (ia >= 0 && ia <= TW_D_COM) || forca;
    int vive_k = (ik >= 0 && ik <= TW_D_COM) || forca;
    if (ia == -1 && (tw_t % 7) == 0) vive_a = 1;   /* rodinha girando */
    if (ik < 0 && (tw_t % 7) == 0) vive_k = 1;

    if (vive_a) {
        if (p_a < N_TWEET && tw_zoom_b && tweets[p_a].img >= 0)
            tw_draw_zoom(tw_buf, tweets[p_a].img);
        else
            tw_draw_post(tw_buf, p_a, 1, ia);
        tw_palette(pal_tw, p_a < N_TWEET ? tweets[p_a].img : -1);
        tw_pend = 1;
    }
    if (vive_k) {
        // A dupla em que so a conta privada tem post mostra em cima o aviso de
        // que nada foi para a timeline.
        if (p_k == TW_SO_URA) {
            // So a conta privada postou: nao ha o que mostrar em cima, entao a
            // tela fica na webcam dela - no celular enquanto o post nao sai.
            if (ik < 0) {
                if (anim_i != ame_talk()) anim_set(ame_talk());
            } else if (anim_e_talk(anim_i)) {
                anim_set(anim_base_i);    /* de volta a pose de antes do celular */
            }
            // A tela de cima ainda esta com a paleta do post anterior e com os
            // pixels dele: sem repor as duas, a Ame saia com as cores do
            // Tweeter. O anim_k = -1 obriga o anim_tick a redesenhar o quadro.
            set_top_pal(ame_anims[anim_i].pal);
            anim_k = -1;
            tw_top_pend = 0;
            return;
        } else if (tw_zoom_k && tweets[p_k].img >= 0) {
            tw_draw_zoom(tw_top, tweets[p_k].img);
            tw_palette(pal_tw_top, tweets[p_k].img);
        } else {
            tw_draw_post(tw_top, p_k, 0, ik);
            tw_palette(pal_tw_top, ik >= 0 ? tweets[p_k].img : -1);
        }
        tw_top_pend = 1;
    }
}

static void enter_tweet(void)
{
    // O Poketter de verdade nunca abre com a linha do tempo no ar: se a
    // bandeira ficasse presa de um final, a janela subiria em branco - o
    // tw_frame sai cedo quando ela esta ligada.
    tl_on = tl_serra = 0;
    int novo = tw_out;            /* tem post novo para buscar? */
    state = ST_TWEET; t = 0;
    // A rodinha so faz sentido quando ha coisa nova chegando: reabrir a janela
    // sem post novo entra direto na timeline.
    tw_t = (tw_visto && !novo) ? TW_T_KAN : 0;
    tw_visto = 1;
    tw_spin = 0;
    tw_page = novo ? novo - 1 : 0;
    if (novo && tw_page < N_TWPAIR && !tw_dia[tw_page])
        tw_dia[tw_page] = (uint8_t)day;
    tw_out = 0;
    tw_drag = 0;
    sfx(SND_UI_CONFIRM);
    tw_frame(1);
}



static void draw_char(int x, int y, char ch, uint8_t c)
{
    int gi = (unsigned char)ch;   /* emoji sao 127+: com char
                                        assinado eles viriam negativos */
    if (emoji_blit(sub_gfx, x, y, gi)) return;
    if (gi < FONT_FIRST || gi > FONT_LAST) return;
    const uint8_t *g = &font6x8[(gi - FONT_FIRST) * FONT_H];
    for (int r = 0; r < FONT_H; r++)
        for (int b = 0; b < FONT_W; b++)
            if (g[r] & (1 << b)) px(x + b, y + r, c);
}

static void draw_text(int x, int y, const char *s, uint8_t c)
{
    for (; *s; s++, x += FONT_W) draw_char(x, y, *s, c);
}

static void fill(int x, int y, int w, int h, uint8_t c)
{
    for (int j = 0; j < h; j++)
        for (int i = 0; i < w; i++) px(x + i, y + j, c);
}

static void draw_message(void)
{
    fill(6, 142, 244, 44, C_PANEL);
    for (int i = 0; i < 4; i++) {
        const char *t = ame_lines[line_idx][i];
        if (t && *t) draw_text(10, 145 + i * 10, t, C_TEXT);
    }
}

static void itoa2(int v, char *out)
{
    out[0] = (char)('0' + (v / 10) % 10);
    out[1] = (char)('0' + v % 10);
    out[2] = 0;
}

static void draw_bios(void)
{
    clear_b(main_gfx, 1);
    if (t < BIOS_SHOW) return;           // SE_BIOS_piko antes do texto
    for (int i = 0; i < 7; i++)
        text_b(main_gfx, 16, 10 + i * 9, BIOS_LINES[i], C_TEXT);
    if (t > BIOS_DELAY) {
        int e = t - BIOS_DELAY;
        if (e > BIOS_TYPE) e = BIOS_TYPE;
        int r = BIOS_TYPE - e;
        int q = 1000 - (r * r) / ((BIOS_TYPE * BIOS_TYPE) / 1000);
        int n = (int)(sizeof(BOOT_MSG) - 1) * q / 1000;
        // O "Booting Windose20..." fica so na tela de baixo, junto da logo.
        text_n(sub_gfx, 16, 150, BOOT_MSG, n, C_TEXT);
    }
}

static void draw_select(int choosing_day)
{
    clear_b(main_gfx, 1);
    text_b(main_gfx, 8, 8, choosing_day ? "SELECT DAY" : "SELECT ACCOUNT", C_TEXT);

    char buf[4];
    if (!choosing_day) {
        // Oito linhas: com o passo de 22 px a ultima batia na dica do rodape.
        for (int i = 0; i < N_SLOTS; i++) {
            int y = 32 + i * 18;
            if (i == slot_sel) fill_b(main_gfx, 12, y - 3, 232, 17, C_PANEL);
            uint8_t col = (i == slot_sel) ? 1 : C_TEXT;
            text_b(main_gfx, 20, y, "Data", col);
            itoa2(save_slots[i].num, buf);
            text_b(main_gfx, 20 + 4 * FONT_W, y, buf + 1, col);
            if (save_slots[i].last_day) {
                text_b(main_gfx, 74, y, "Day", col);
                itoa2(save_slots[i].last_day, buf);
                text_b(main_gfx, 74 + 4 * FONT_W, y, buf, col);
            } else {
                text_b(main_gfx, 74, y, "-- new --", col);
            }
            // O rotulo do final: sem ele a lista era so numero e dia, e nao
            // dava para saber qual save estava armado para o que.
            if (save_slots[i].fim)
                text_b(main_gfx, 132, y, save_slots[i].fim, col);
        }
        text_b(main_gfx, 8, 168, "UP/DOWN escolhe   A confirma", C_TEXT);

    } else {
        int last = save_slots[slot_sel].last_day;
        if (last < 1) last = 1;
        text_b(main_gfx, 20, 34, "Data", C_TEXT);
        itoa2(save_slots[slot_sel].num, buf);
        text_b(main_gfx, 20 + 4 * FONT_W, 34, buf + 1, C_TEXT);
        for (int i = 0; i < 5; i++) {
            int d = last - day_sel + 2 - i;
            if (d < 1 || d > last) continue;
            int y = 66 + i * 16;
            int cur = (i == 2);
            if (cur) fill_b(main_gfx, 12, y - 3, 232, 15, C_PANEL);
            uint8_t col = cur ? 1 : C_TEXT;
            text_b(main_gfx, 24, y, "Day", col);
            itoa2(d, buf);
            text_b(main_gfx, 24 + 4 * FONT_W, y, buf, col);
        }
        text_b(main_gfx, 8, 168, "UP/DOWN dia  A inicia  B volta", C_TEXT);
    }
}

static void draw_char_s(uint8_t *b, int x, int y, char ch, uint8_t c, int s)
{
    int gi = (unsigned char)ch;   /* emoji sao 127+: com char
                                        assinado eles viriam negativos */
    if (gi < FONT_FIRST || gi > FONT_LAST) return;
    const uint8_t *g = &font6x8[(gi - FONT_FIRST) * FONT_H];
    for (int r = 0; r < FONT_H; r++)
        for (int i = 0; i < FONT_W; i++)
            if (g[r] & (1 << i))
                for (int dy = 0; dy < s; dy++)
                    for (int dx = 0; dx < s; dx++)
                        pxb(b, x + i * s + dx, y + r * s + dy, c);
}

static void text_s(uint8_t *b, int x, int y, const char *t, uint8_t c, int s)
{
    for (; *t; t++, x += FONT_W * s) draw_char_s(b, x, y, *t, c, s);
}

// Setinha ">" de 3x5 e triangulo "^" de 9x5, ambos cheios.
static void tl_tick(int x, int y, uint8_t c)
{
    for (int r = 0; r < 5; r++) {
        int w = (r < 3) ? r + 1 : 5 - r;
        for (int i = 0; i < w; i++) pxb(main_gfx, x + i, y + r, c);
    }
}

static void tl_mark(int x, int y, uint8_t c)
{
    for (int r = 0; r < 5; r++)
        for (int i = -r; i <= r; i++) pxb(main_gfx, x + i, y + 4 - r, c);
}

static void itoa_n(int v, char *out)
{
    int n = 0;
    if (v >= 10) out[n++] = (char)('0' + (v / 10) % 10);
    out[n++] = (char)('0' + v % 10);
    out[n] = 0;
}

/* DayBaketter.AddBake: o pedaco de mojibake de cada dia, sorteado quando o
   horror liga. */
#define BAKE_TESTE 0                 /* teste: a regua sempre embaralhada */
static uint8_t tl_bake[31];
static int tl_bake_ok = 0;
static void tl_bake_desenha(int cx, int y, int i, uint8_t c)
{
    int w = bake_w[i];
    const uint64_t *b = bake_bits + i * BAKE_H;
    for (int r = 0; r < BAKE_H; r++)
        for (int x = 0; x < w; x++)
            if ((b[r] >> x) & 1) {
                int px = cx - w / 2 + x;
                if (px >= 0 && px < 256) pxb(main_gfx, px, y + r, c);
            }
}

static void draw_timeline(void)
{
    char buf[4];
    clear_b(main_gfx, 1);
    int bake = io_on || BAKE_TESTE;
    if (!bake) tl_bake_ok = 0;
    else if (!tl_bake_ok) {
        for (int d = 0; d <= 30; d++) tl_bake[d] = (uint8_t)(rand() % N_BAKE);
        tl_bake_ok = 1;
    }

    // titulo "DAY N" em corpo dobrado, centralizado
    itoa_n(tl_to, buf);
    int tw = (4 + (int)strlen(buf)) * FONT_W * 2;
    text_s(main_gfx, 128 - tw / 2, TL_TITLE_Y, "DAY ", C_TEXT, 2);
    text_s(main_gfx, 128 - tw / 2 + 4 * FONT_W * 2, TL_TITLE_Y, buf, C_TEXT, 2);

    // rolagem com easing OutQuad, igual ao DOTween do original
    int e = t < TL_SLIDE ? t : TL_SLIDE;
    int r = TL_SLIDE - e;
    int q = 1000 - (r * r) * 1000 / (TL_SLIDE * TL_SLIDE);
    int cur = tl_from * 1000 + (tl_to - tl_from) * q;   // dia atual x1000

    // origem da regua (posicao do "dia 0", onde fica o coracao)
    int base = TL_ANCHOR - (cur * TL_SPACING) / 1000;

    tl_heart(base - 4, TL_NUM_Y + 3, C_HEART);

    for (int d = 1; d <= 30; d++) {
        int cx = base + d * TL_SPACING;
        if (cx < -24 || cx > 280) continue;
        if (bake) {
            tl_bake_desenha(cx, TL_NUM_Y, tl_bake[d], C_TEXT);
        } else {
            itoa_n(d, buf);
            int n = (int)strlen(buf);
            text_s(main_gfx, cx - n * FONT_W, TL_NUM_Y, buf, C_TEXT, 2);
        }
        if (d < 30)
            for (int k = 0; k < 3; k++)
                tl_tick(cx + 6 + k * 10, TL_TICK_Y, C_TRACK);
    }

    tl_mark(TL_ANCHOR, TL_MARK_Y, C_TEXT);
}

static void tl_heart(int x, int y, uint8_t c)
{
    for (int r = 0; r < 8; r++)
        for (int i = 0; i < 9; i++)
            if (TL_HEART[r] & (1 << i))
                for (int dy = 0; dy < 2; dy++)
                    for (int dx = 0; dx < 2; dx++)
                        pxb(main_gfx, x + i * 2 + dx, y + r * 2 + dy, c);
}

/* A agua mora na camada da legenda (BG2), sobreposta a arte: indice 0
   transparente. Assim anima-la nunca toca na webcam - a versao que a desenhava
   DENTRO da webcam forcava repintar a tela inteira, e isso aparecia como
   piscada.

   A arte e a do jogo (water_1..5, ver tools/mkagua.py), guardada em corridas:
   o quadro inteiro, para quando liga, e de um quadro para o seguinte so o que
   acende e o que apaga. Acendendo antes de apagar, nunca ha instante sem
   linha na tela. */
static int agua_viva = 0;
static int agua_q = -1;          /* o quadro que esta na tela; -1 = nenhum */

static void agua_seg(int seg, uint8_t c)
{
    for (int i = agua_ofs[seg]; i < agua_ofs[seg + 1]; i++) {
        const agua_run_t *r = &agua_runs[i];
        for (int x = r->x0; x <= r->x1; x++) pxb(band_gfx, x, r->y, c);
    }
}

static void io_agua_liga(int sim)
{
    clear_b(band_gfx, 0);
    agua_q = -1;
    agua_viva = sim;
    // A camada e misturada a 12/16 com a arte - bom para a legenda da live,
    // mas deixa uma linha branca sumindo sobre o rosa claro do quarto. Enquanto
    // a agua esta ligada ela fica opaca, e volta ao normal quando desliga.
    REG_BLDALPHA = sim ? ((0 << 8) | 16) : ((4 << 8) | 12);
    if (sim) bgShow(2); else bgHide(2);
}

/* Um passo da agua. MEDIDO no video de referencia: cada quadro fica 4 quadros
   de tela, e o ciclo inteiro - argola no alto, argola chegando, coroa, coroa
   com gotinhas, repique - leva 1/3 s. */
static void io_agua_passo(void)
{
    // Ligada so do clique na coluna do surto ate a transmissao final, e
    // escondida enquanto o Poketter e dono da tela de cima (a paleta dele e
    // outra, e o indice da linha sairia de outra cor).
    int quer = io_agua && io_fase != IOF_TW28 && io_fase != IOF_DARK &&
               !(io_fase == IOF_H28 && state == ST_LIVE);
    if (quer != agua_viva) io_agua_liga(quer);
    if (!agua_viva) return;
    int q = (int)((vbl_count / AGUA_PASSO) % AGUA_N);
    if (agua_q < 0) {
        agua_seg(q, IO_AGUA);
        agua_q = q;
        return;
    }
    // normalmente um passo so; se o jogo engasgou, os que faltam em ordem
    while (agua_q != q) {
        agua_seg(AGUA_N + agua_q, IO_AGUA);        /* o que acende */
        agua_seg(2 * AGUA_N + agua_q, 0);          /* o que apaga */
        agua_q = (agua_q + 1) % AGUA_N;
    }
}

/* Escorridos na parede do quarto, atras dela. Ficam nas laterais de proposito:
   no meio esta ela, e o sangue por cima da Ame viraria outra coisa. */
static void io_parede(uint8_t *d)
{
    static const uint8_t X[7]  = {  14,  30,  46,  206, 222, 238, 250 };
    static const uint8_t Y0[7] = {  18,  10,  26,   14,  22,  12,  30 };
    static const uint8_t H[7]  = {  62,  94,  44,   78,  50,  88,  40 };
    for (int i = 0; i < 7; i++) {
        int x = X[i], y = Y0[i], h = H[i];
        for (int k = 0; k < h; k++) {
            pxb(d, x, y + k, IO_SANGUE);
            // o escorrido engrossa perto do fim, como pinga de verdade
            if (k > h - 12) pxb(d, x + 1, y + k, IO_SANGUE);
        }
        for (int j = -2; j <= 2; j++)          /* a gota que ficou pendurada */
            for (int k = -2; k <= 2; k++)
                if (j * j + k * k <= 4) pxb(d, x + j, y + h + k, IO_SANGUE);
    }
}

static void anim_apply(int key)
{
    const anim_t *a = &ame_anims[anim_i];
    dmaCopy(anim_base(anim_i), main_gfx, 256 * 192);
    uint8_t p = a->keys[key].patch;
    const uint8_t *px = (p != ANIM_BASE && p < a->n_patches)
                        ? anim_pix(anim_i, p) : NULL;   /* raro: do cartao */
    if (px) {
        const patch_t *q = &a->patches[p];
        for (int r = 0; r < q->h; r++)
            dmaCopyHalfWords(3, px + r * q->w,
                             main_gfx + ((q->y + r) * 256 + q->x), q->w);
    }
    anim_k = key;
    // O sangue e repintado AQUI porque o anim_apply acabou de escrever o quadro
    // inteiro por cima: pintar uma vez so o apagaria no proximo piscar dela.
    if (io_sangue) io_parede(main_gfx);
    // o secret.txt que ela escondeu: na prateleira, atras dos bichinhos
    {
        // o mesmo icone, sem nome, na tela do computador dela - a vista, mas
        // fora do alcance do toque
        static const uint8_t COR_CIMA[5] = { 0, IO_AGUA, C_TEXT, C_PANELED, C_TRACK };
        if (sx_escondido && !ad_fim)
            ico_txt(main_gfx, SX_QX, SX_QY, COR_CIMA);
        else if (sx_fase == 3 && sx_py / 16 > 192 + SX_VAO - 16)
            ico_txt(main_gfx, sx_px / 16, sx_py / 16 - 192 - SX_VAO, COR_CIMA);   /* caindo */
    }
}

static void anim_tick(void)
{
    if (sl_vazio) return;            /* ela saiu do quarto para dormir */
    const anim_t *a = &ame_anims[anim_i];
    int want = -1;
    for (int i = 0; i < a->n_keys; i++) {
        if (a->keys[i].frame > anim_f) break;
        want = i;
    }
    if (want >= 0 && want != anim_k) anim_apply(want);
    if (++anim_f >= a->len) { anim_f = 0; anim_k = -1; }
}

// ngov3.WebCamManager.GetStatusFace: com Yami e Love abaixo de 60 e Stress
// abaixo de 60, o jogo sorteia dentro do grupo "normal" - e tanto o
// idle_normal_a quanto o idle_happy_a estao nesse grupo. Com so esses dois
// convertidos, sortear entre eles reproduz o comportamento.
static int sr_rosto(void);
static int anim_grupo(uint8_t *g);
static void anim_randomize(void)
{
    // RandomizeAmeAnimation: uma pose do grupo, e ela vira a base
    uint8_t g[9];
    int n = anim_grupo(g);
    anim_base_i = sr_rosto() ? ANIM_CRAZY : g[rand() % n];
    anim_set(anim_base_i);
}

static void utoa_r(unsigned v, char *out)
{
    char tmp[11];
    int n = 0;
    do { tmp[n++] = (char)('0' + v % 10); v /= 10; } while (v && n < 10);
    for (int i = 0; i < n; i++) out[i] = tmp[n - 1 - i];
    out[n] = 0;
}

/* WebCamManager.GetStatusFace: o rosto do idle sai de Estresse/Escuridao/Amor,
   e vale SEMPRE - nao so quando o humor e sorteado. Quem pede "o idle" (0 ou 1)
   leva o que os numeros mandam; quem pede um humor especifico - o celular, o
   esmalte, os penteados, o surto do Ending_Needy - passa direto.

   O port tem UM rosto de crise, o stream_ame_idle_anxiety_g, que e o conjunto
   de escuridao E amor em 80+. Ele cobre tambem o de escuridao sozinha em 80+
   (o conjunto _c), que os outros ~90 KB de RAM por humor nao deixam ter. */
static int sr_rosto(void);
/* Os humores do mkanim.py (MOODS), na ordem do contrato. */
enum { AM_NORMAL_A = 0, AM_HAPPY_A = 1, AM_ANXIETY_G = 3, AM_NAIL = 4,
       AM_SPINNER = 12, AM_HEADPH, AM_IDLE, AM_SELFIE, AM_SLEEP, AM_VOICE,
       AM_IRAIRA_A, AM_ANXIETY_A,
       AM_NORMAL_B, AM_HAPPY_B, AM_IRAIRA_B, AM_ANXIETY_B,
       AM_NORMAL_C, AM_HAPPY_C, AM_IRAIRA_C, AM_ANXIETY_C,
       AM_NORMAL_E, AM_HAPPY_E, AM_IRAIRA_E, AM_ANXIETY_E,
       AM_NORMAL_F, AM_HAPPY_F, AM_IRAIRA_F, AM_ANXIETY_F,
       AM_NORMAL_G, AM_HAPPY_G, AM_IRAIRA_G,
       AM_TALK_B, AM_TALK_C, AM_TALK_E, AM_TALK_F, AM_TALK_G, AM_SMILE };
/* WatchSp: ela no celular, conforme o humor (o "a" e o ANIM_SUMAHO). */
static int ame_talk(void)
{
    return ame_var(ANIM_SUMAHO, AM_TALK_B, AM_TALK_C, AM_TALK_E, AM_TALK_F, AM_TALK_G);
}
static int anim_e_talk(int i) { return i == ANIM_SUMAHO || (i >= AM_TALK_B && i <= AM_TALK_G); }

/* WebCamManager.GetStatusFace: o grupo de poses que os status pedem. Devolve
   quantas; o grupo "normal" e o unico com mais de duas. */
static int anim_grupo(uint8_t *g)
{
    static const uint8_t NORMAL[9] = { AM_SPINNER, AM_HEADPH, AM_IDLE, AM_NAIL,
        AM_SELFIE, AM_SLEEP, AM_VOICE, AM_NORMAL_A, AM_HAPPY_A };
    int s = stress >= 60, y = darkness, l = affection;
    int a = -1, b = -1;
    if (y >= 80 && l >= 80) { a = s ? AM_IRAIRA_G : AM_NORMAL_G; b = s ? AM_ANXIETY_G : AM_HAPPY_G; }
    else if (l >= y && l >= 80) { a = s ? AM_IRAIRA_F : AM_NORMAL_F; b = s ? AM_ANXIETY_F : AM_HAPPY_F; }
    else if (l >= y && l >= 60) { a = s ? AM_IRAIRA_E : AM_NORMAL_E; b = s ? AM_ANXIETY_E : AM_HAPPY_E; }
    else if (l < y && y >= 80)  { a = s ? AM_IRAIRA_C : AM_NORMAL_C; b = s ? AM_ANXIETY_C : AM_HAPPY_C; }
    else if (l < y && y >= 60)  { a = s ? AM_IRAIRA_B : AM_NORMAL_B; b = s ? AM_ANXIETY_B : AM_HAPPY_B; }
    else if (s)                 { a = AM_IRAIRA_A; b = AM_ANXIETY_A; }
    if (a < 0) { for (int i = 0; i < 9; i++) g[i] = NORMAL[i]; return 9; }
    g[0] = (uint8_t)a; g[1] = (uint8_t)b;
    return 2;
}

/* Quem pede "o idle" (0) ou "o feliz" (1) leva o do conjunto que os status
   mandam; quem pede um humor especifico passa direto. */
static int anim_humor(int i)
{
    if (i != 0 && i != 1) return i;
    if (sr_rosto()) return ANIM_CRAZY;   /* o corte e o surto: SetBaseAnim */
    uint8_t g[9];
    if (anim_grupo(g) == 2) return g[i];
    return i;
}

/* Troca o humor SEM passar pelo anim_humor. Aquele filtro existe para o JOGO
   escolher o rosto pelas estatisticas dela; quando e a CENA que manda, o rosto
   e o que a cena disse. Sem isto o idle calmo do fim do dia 28 virava o rosto
   da crise, porque a escuridao dela ja esta no teto. */
static void anim_forca(int i)
{
    if (i < 0 || i >= N_ANIM) return;
    anim_i = i;
    anim_f = 0;
    anim_k = -1;
    if (sl_vazio) return;            /* a paleta do quarto vazio fica */
    set_top_pal(ame_anims[i].pal);
}

static void anim_set(int i)
{
    i = anim_humor(i);
    if (i < 0 || i >= N_ANIM) i = 0;
    anim_i = i;
    anim_f = 0;
    anim_k = -1;
    if (sl_vazio) return;            /* a paleta do quarto vazio fica */
    set_top_pal(ame_anims[i].pal);
}

// interface desenhada em tempo de execucao (legenda, caixas de superchat).
static void set_top_pal(const uint16_t *art)
{
    memcpy(pal_top, art, 256 * 2);
    pal_top[IO_SANGUE] = ARGB16(1, 18, 0, 2);
    pal_top[IO_AGUA]   = ARGB16(1, 31, 31, 31);
    pal_top[C_PANELBG] = ARGB16(1, 21, 26, 30);
    pal_top[C_PANELED] = ARGB16(1, 13, 19, 26);
    pal_top[C_TRACK]   = ARGB16(1, 17, 15, 21);
    pal_top[C_SEL]     = ARGB16(1, 31, 14, 24);
    pal_top[C_TEXT]    = ARGB16(1, 7, 5, 14);
    dmaCopy(kk(pal_top), BG_PALETTE, 256 * 2);
}

static void live_feed_push(int idx, int hot)
{
    for (int r = 0; r < LIVE_ROWS - 1; r++) {
        live_row[r] = live_row[r + 1];
        live_hot[r] = live_hot[r + 1];
        live_cor[r] = live_cor[r + 1];
    }
    live_row[LIVE_ROWS - 1] = (int16_t)idx;
    live_hot[LIVE_ROWS - 1] = (uint8_t)hot;
    // Random.Range(0, _superchats.Length): uniforme nos oito.
    live_cor[LIVE_ROWS - 1] = (uint8_t)(rand() % SC_N);
}

static void enter_result(void)
{
    int tick, frame;
    sfx(SND_RESULT_START);
    // Sem isto a tela de cima ficava no ultimo quadro da live e o "SEE YOU..."
    // era escrito por cima dele.
    live_clip_key(CLIP_END, 0, &tick, &frame);   /* stream_cho_end */
    live_show_frame(frame);
    res_livre = 100000;              /* so libera quando o Task Manager parar */
    bgHide(2);                       /* a faixa da legenda sai de cena */
    memcpy(tr_buf, dt_buf, 256 * 192);   /* o chat como ele estava */
    result_dim();
    tm_flush();                      /* comeca a contagem do que a live rendeu */
    state = ST_RESULT;
    t = 0;
}

// Blocos azuis correndo, como o loading do Windose.
static void draw_blocks(void)
{
    int head = (t / 4) % (BAR_N + 4);
    for (int i = 0; i < BAR_N; i++) {
        int x = 40 + i * BAR_BLK;
        uint8_t c = (i <= head) ? C_GOOD_BLUE : C_TRACK;
        fill_b(main_gfx, x, BAR_Y, BAR_BLK - 2, 8, c);
    }
}

static void draw_login_frame(void)
{
    dmaCopy(login_bg, main_gfx, 256 * 192);
    draw_blocks();
}

static void grade_balao(uint8_t *g);
static void draw_user(void)
{
    char buf[8];
    dmaCopy(login_bg, sub_gfx, 256 * 192);
    draw_endings(sub_gfx);

    // icone do slot, centralizado
    int ix = (256 - SLOT_SZ) / 2;
    for (int r = 0; r < SLOT_SZ; r++)
        dmaCopyHalfWords(3, login_slots + r * SLOT_SZ * 3 + (slot_sel % 3) * SLOT_SZ,
                         sub_gfx + ((SLOT_Y + r) * 256 + ix), SLOT_SZ);
    box(ix - 2, SLOT_Y - 2, SLOT_SZ + 4, SLOT_SZ + 4, C_SEL);

    {   /* SONDA: o soundbank coube na RAM? */
        char b[24];
        utoa_r((unsigned)(audio_bytes() / 1024), b);
        // (a partir de x=28: no canto esta o icone do Control Panel)
        text_b(sub_gfx, 28, 4, audio_ok() ? "SND OK" : "SND FALHOU", C_SEL);
        text_b(sub_gfx, 94, 4, b, C_SEL);
        {   /* SONDA: a heap que o DS ainda tem livre (o que sobra ate o
               limite da libnds). A primeira live da partida pede ~28 KB dela. */
            char h[16];
            utoa_r((unsigned)((getHeapLimit() - getHeapEnd()) / 1024), h);
            text_b(sub_gfx, 124, 4, isDSiMode() ? "DSI" : "HEAP", C_SEL);
            text_b(sub_gfx, 152, 4, h, C_SEL);
            text_b(sub_gfx, 176, 4, "K", C_SEL);
        }
#if CENA_TESTE
        {   /* TESTE: cada grupo de imagens lido do cartao bate com a conversao? */
            static int r = -1;
            if (r < 0) r = cena_confere();
            char h[8];
            utoa_r((unsigned)r, h);
            text_b(sub_gfx, 180, 4, r ? "CENA X" : "CENA OK", C_SEL);
            if (r) text_b(sub_gfx, 230, 4, h, C_SEL);
        }
#endif
    }
    text_b(sub_gfx, 110, SLOT_Y + SLOT_SZ + 5, "Data", C_SEL);
    utoa_r((unsigned)save_slots[slot_sel].num, buf);
    text_b(sub_gfx, 110 + 4 * FONT_W, SLOT_Y + SLOT_SZ + 5, buf, C_SEL);
    // DEBUG: qual final aquele save esta armado para disparar. Sem isto a tela
    // so diz "Data N" e nao da para saber o que se esta prestes a testar.
    if (save_slots[slot_sel].fim) {
        const char *f = save_slots[slot_sel].fim;
        text_b(sub_gfx, 128 - textw(f) / 2, SLOT_Y + SLOT_SZ + 17, f, C_TEXT);
    }

    // caixa do dia + setinha
    fill_b(sub_gfx, 60, DAYBOX_Y, 136, 18, C_PANELBG);
    text_b(sub_gfx, 84, DAYBOX_Y + 5, "DAY", C_TEXT);
    utoa_r((unsigned)(slot_days(slot_sel) - day_sel), buf);
    text_b(sub_gfx, 84 + 4 * FONT_W, DAYBOX_Y + 5, buf, C_TEXT);
    for (int r = 0; r < 5; r++)
        for (int i = -(4 - r); i <= (4 - r); i++)
            pxb(sub_gfx, 170 + i, DAYBOX_Y + 6 + r, C_SEL);

    // Load Game
    fill_b(sub_gfx, 70, LOAD_Y, 116, 16, C_PANELBG);
    for (int k = 0; k < 116; k++) { px(70 + k, LOAD_Y, C_PANELED);
                                    px(70 + k, LOAD_Y + 15, C_PANELED); }
    for (int k = 0; k < 16; k++) { px(70, LOAD_Y + k, C_PANELED);
                                   px(185, LOAD_Y + k, C_PANELED); }
    text_b(sub_gfx, 100, LOAD_Y + 4, "Load Game", C_TEXT);

    // Start Over (sublinhado, como o link do jogo)
    text_b(sub_gfx, 98, OVER_Y, "Start Over", C_GOOD_BLUE);
    for (int k = 0; k < 10 * FONT_W; k++) px(98 + k, OVER_Y + 8, C_GOOD_BLUE);

    // dropdown dos dias, so quando aberto
    if (day_open) {
        int last = slot_days(slot_sel);
        fill_b(sub_gfx, 60, DAYBOX_Y + 18, 136, DROP_ROWS * 12 + 2, C_PANELBG);
        for (int r = 0; r < DROP_ROWS; r++) {
            int d = last - (day_top + r);
            if (d < 1) break;
            int y = DAYBOX_Y + 20 + r * 12;
            if (day_top + r == day_sel) fill_b(sub_gfx, 62, y - 2, 132, 12, C_TRACK);
            text_b(sub_gfx, 84, y, "DAY", C_SEL);
            utoa_r((unsigned)d, buf);
            text_b(sub_gfx, 84 + 4 * FONT_W, y, buf, C_SEL);
        }
        // barra de rolagem
        for (int k = 0; k < DROP_ROWS * 12; k++) px(190, DAYBOX_Y + 20 + k, C_TRACK);
        int th = DROP_ROWS * 12 * DROP_ROWS / (last > DROP_ROWS ? last : DROP_ROWS);
        int ty = DAYBOX_Y + 20 + (DROP_ROWS * 12 - th) * day_top /
                 (last > DROP_ROWS ? last - DROP_ROWS : 1);
        for (int k = 0; k < th; k++) { px(189, ty + k, C_SEL); px(190, ty + k, C_SEL);
                                       px(191, ty + k, C_SEL); }
    }
    grade_balao(sub_gfx);          /* o tooltip da grade, por cima */
}

// ngov3.Boot.ShowEnds: um bloco por EndingType, _achievedBlock (azul) para os
// que o jogador ja viu e _unachievedBlock (branco) para o resto. Sem nenhum
// final desbloqueado, a fila fica toda branca - nao e barra de carregamento.
static void draw_endings(uint8_t *g)
{
    int x0 = (256 - BAR_N * BAR_BLK) / 2;
    for (int i = 0; i < BAR_N; i++) {
        int x = x0 + i * BAR_BLK;
        uint8_t c = (endings & (1 << i)) ? C_GOOD_BLUE : C_PANELBG;
        fill_b(g, x, BAR_Y, BAR_BLK - 2, 7, c);
        for (int k = 0; k < BAR_BLK - 2; k++) {
            pxb(g, x + k, BAR_Y, C_PANELED);
            pxb(g, x + k, BAR_Y + 6, C_PANELED);
        }
        for (int k = 0; k < 7; k++) {
            pxb(g, x, BAR_Y + k, C_PANELED);
            pxb(g, x + BAR_BLK - 3, BAR_Y + k, C_PANELED);
        }
    }
}

static int cp_bgm, cp_se;         /* o Control Panel (definidos no bloco sm_) */

/* --- a grade de finais (Boot.ShowEnds) e o balao de cada um ------------------ */
static int grade_sel = -1;
static int adieu = 0;             /* o Save 0 ja acabou: o jogo fica no fim */
static unsigned om_zips = 0;      /* Settings.unLockedZip: as pastas ja abertas */
static uint8_t ft_visto[16];      /* Settings.imageHistory: as fotos de cena vistas */
static int ft_viu(int i) { return i >= 0 && i < N_FOTO && ((ft_visto[i >> 3] >> (i & 7)) & 1); }
static void ft_marca(int i)
{
    if (i < 0 || i >= N_FOTO || ft_viu(i)) return;
    ft_visto[i >> 3] |= (uint8_t)(1 << (i & 7));
    sav_salva();                   /* addImage(doSave: true) */
}

static void sav_salva(void)
{
    sav_t s;
    s.endings = (unsigned)endings;
    s.bgm = (unsigned char)cp_bgm; s.se = (unsigned char)cp_se;
    s.net = (unsigned char)cp_net; s.adieu = (unsigned char)adieu;
    s.zips = om_zips;
    memcpy(s.fotos, ft_visto, 16);
    s.himitu = (unsigned char)sx_escondido;
    sav_grava(&s);
}

static void sav_carrega(void)
{
    sav_t s;
    if (!sav_le(&s)) return;
    endings = (int)s.endings;
    cp_bgm = s.bgm > 100 ? 100 : s.bgm;
    cp_se = s.se > 100 ? 100 : s.se;
    cp_net = s.net ? 1 : 0;
    adieu = s.adieu;
    om_zips = s.zips;
    memcpy(ft_visto, s.fotos, 16);
    sx_escondido = s.himitu ? 1 : 0;
    audio_vol(cp_bgm, cp_se);
}

// O rosto da Ame vem nos indices da area de trabalho; aqui a paleta e a da
// tela de saves. Cada indice vai para a cor mais proxima dela, uma vez.
static uint8_t grade_rosto(uint8_t v)
{
    static uint8_t mapa[256];
    static int pronto = 0;
    if (!pronto) {
        for (int i = 0; i < 256; i++) {
            uint16_t c = bottom_pal[i];
            int r = c & 31, g = (c >> 5) & 31, b = (c >> 10) & 31, melhor = 1, md = 1 << 30;
            for (int j = 1; j <= 234; j++) {
                uint16_t d = pal_login[j];
                int dr = (d & 31) - r, dg = ((d >> 5) & 31) - g, db = ((d >> 10) & 31) - b;
                int e = dr * dr + dg * dg + db * db;
                if (e < md) { md = e; melhor = j; }
            }
            mapa[i] = (uint8_t)melhor;
        }
        pronto = 1;
    }
    return mapa[v];
}

/* O Data0: aparece com os 24 finais da grade vistos. */
#define D0_X 10
#define D0_Y 18
#define D0_L 30
static int d0_perg = 0;
static int d0_livre(void) { return (endings & 0xFFFFFF) == 0xFFFFFF; }

static void d0_desenha(uint8_t *g)
{
    if (!d0_livre()) return;
    fill_b(g, D0_X, D0_Y, D0_L, D0_L, C_TEXT);                /* o icone escuro */
    for (int i = 0; i < D0_L; i++) { pxb(g, D0_X + i, D0_Y, C_SEL); pxb(g, D0_X + i, D0_Y + D0_L - 1, C_SEL); }
    for (int i = 0; i < D0_L; i++) { pxb(g, D0_X, D0_Y + i, C_SEL); pxb(g, D0_X + D0_L - 1, D0_Y + i, C_SEL); }
    text_b(g, D0_X + 1, D0_Y + D0_L + 3, "Data0", C_SEL);
    if (!d0_perg) return;
    // adieuDialog
    int x = 16, y = 60, w = 224, h = 64;
    fill_b(g, x, y, w, h, C_PANELBG);
    for (int i = 0; i < w; i++) { pxb(g, x + i, y, C_PANELED); pxb(g, x + i, y + h - 1, C_PANELED); }
    for (int i = 0; i < h; i++) { pxb(g, x, y + i, C_PANELED); pxb(g, x + w - 1, y + i, C_PANELED); }
    fill_b(g, x + 1, y + 1, w - 2, 11, C_PANEL);
    const char *m = "You will not be able to return.";
    text_b(g, x + (w - textw(m)) / 2, y + 18, m, C_TEXT);
    text_b(g, x + (w - textw("Continue?")) / 2, y + 28, "Continue?", C_TEXT);
    fill_b(g, x + 16, y + 44, 80, 14, C_PANEL);
    text_b(g, x + 16 + (80 - textw("Cancel")) / 2, y + 47, "Cancel", C_TEXT);
    fill_b(g, x + 128, y + 44, 80, 14, C_PANEL);
    text_b(g, x + 128 + (80 - textw("OK")) / 2, y + 47, "OK", C_TEXT);
}

static void grade_balao(uint8_t *g)
{
    d0_desenha(g);
    if (grade_sel < 0) return;
    const char *nome = fim_nome[grade_sel], *fr = fim_frase[grade_sel];
    // a largura: a linha mais longa, ate 40 colunas
    int cols = 40, nl = 0;
    { const char *t = fr; while (*t) { int w = wrap_one(t, cols); t += w; while (*t == ' ') t++; nl++; } }
    int w = textw(nome);
    { const char *t = fr; while (*t) { int k = wrap_one(t, cols); if (k * FONT_W > w) w = k * FONT_W;
                                       t += k; while (*t == ' ') t++; } }
    w += 12;
    if (w < 60) w = 60;
    int h = 14 + 9 + nl * 9 + 5;
    int x0 = (256 - BAR_N * BAR_BLK) / 2;
    int qx = x0 + grade_sel * BAR_BLK + BAR_BLK / 2;
    int x = qx - 8;
    if (x + w > 254) x = 254 - w;
    if (x < 2) x = 2;
    int y = BAR_Y - 7 - h;
    fill_b(g, x, y, w, h, C_BUB);
    for (int i = 0; i < w; i++) { pxb(g, x + i, y, C_BUBED); pxb(g, x + i, y + h - 1, C_BUBED); }
    for (int i = 0; i < h; i++) { pxb(g, x, y + i, C_BUBED); pxb(g, x + w - 1, y + i, C_BUBED); }
    // o rabinho, descendo para o quadradinho
    for (int i = 0; i < 6; i++) {
        for (int j = 0; j <= 5 - i; j++) pxb(g, qx - 2 + j, y + h + i, C_BUB);
        pxb(g, qx - 3, y + h + i, C_BUBED); pxb(g, qx + 3 - i, y + h + i, C_BUBED);
    }
    for (int fy = 0; fy < FACE_SZ; fy++)
        for (int fx = 0; fx < FACE_SZ; fx++) {
            uint8_t v = ame_face[fy * FACE_SZ + fx];
            if (v) pxb(g, x + 4 + fx, y + 2 + fy, grade_rosto(v));
        }
    text_b(g, x + 22, y + 5, "Ame", C_BUBED);
    text_b(g, x + 5, y + 18, nome, C_BUBED);
    int ty = y + 27;
    const char *t = fr;
    while (*t) {
        int k = wrap_one(t, cols);
        for (int i = 0; i < k; i++) draw_char_b(g, x + 5 + i * FONT_W, ty, t[i], C_BUBED);
        t += k; while (*t == ' ') t++;
        ty += 9;
    }
}

static int slot_days(int i)
{
    int d = save_slots[i].last_day;
    return d < 1 ? 1 : d;
}

static void draw_welcome(void)
{
    dmaCopy(login_bg, main_gfx, 256 * 192);
    // "Welcome" a esquerda, uma linha vertical no centro, o icone a direita
    text_b(main_gfx, 66, WEL_Y + 11, "Welcome", C_SEL);
    for (int y = WEL_Y - 14; y < WEL_Y + SLOT_SZ + 14; y++)
        pxb(main_gfx, 128, y, C_PANELED);
    for (int r = 0; r < SLOT_SZ; r++)
        dmaCopyHalfWords(3, login_slots + r * SLOT_SZ * 3 + (slot_sel % 3) * SLOT_SZ,
                         main_gfx + ((WEL_Y + r) * 256 + 150), SLOT_SZ);
}

     static void bgm_load(const char *path)
     { /* frees bgm_buf BEFORE malloc of the new track */ }

static void jn_push(int who, int txt, int stamp)
{
    for (int r = 0; r < JN_ROWS - 1; r++) {
        jn_who[r] = jn_who[r + 1];
        jn_txt[r] = jn_txt[r + 1];
        jn_stamp[r] = jn_stamp[r + 1];
    }
    jn_who[JN_ROWS - 1] = (int8_t)who;
    jn_txt[JN_ROWS - 1] = (int16_t)txt;
    jn_stamp[JN_ROWS - 1] = (int8_t)stamp;
}

static void draw_caution_bottom(void)
{
    dmaCopy(login_setup, sub_gfx, 256 * 192);   // mesmo fundo azul do Setup
    for (int i = 0; i < 2; i++) {
        int x = 24 + i * 108;
        uint8_t c = (cau_sel == i) ? C_SEL : C_PANELED;
        fill_b(sub_gfx, x, 80, 100, 24, C_PANELBG);
        for (int k = 0; k < 100; k++) { px(x + k, 80, c); px(x + k, 103, c); }
        for (int k = 0; k < 24; k++) { px(x, 80 + k, c); px(x + 99, 80 + k, c); }
        const char *l = i ? TXT_OK : TXT_CANCEL;
        int w = 0;
        for (const char *p = l; *p; p++) w += FONT_W;
        text_b(sub_gfx, x + (100 - w) / 2, 88, l, C_TEXT);
    }
    text_b(sub_gfx, 24, 130, "LEFT/RIGHT choose     A confirm", C_TEXT);
}

static void fill_b(uint8_t *b, int x, int y, int w, int h, uint8_t c)
{
    // RECORTA antes de escrever. O caminho rapido escreve por DMA direto no
    // ponteiro, sem passar pelo pxb, entao um y negativo ia para ANTES do
    // buffer - e no arranjo da RAM isso caiu no FIM do buffer da outra tela.
    // Foi assim que a faixa de conta de um post que comecava acima da dobra
    // apagou as ultimas linhas da tela de cima, comendo a metade de cima da
    // linha de texto que atravessava a juncao.
    if (x < 0) { w += x; x = 0; }
    if (y < 0) { h += y; y = 0; }
    if (x + w > 256) w = 256 - x;
    if (y + h > 192) h = 192 - y;
    if (w <= 0 || h <= 0) return;
    if (!((x | w) & 1)) {          // x e largura pares: da para usar DMA
        uint16_t v = (uint16_t)((c << 8) | c);
        for (int j = 0; j < h; j++)
            dmaFillHalfWords(v, b + (y + j) * 256 + x, w);
        return;
    }
    for (int j = 0; j < h; j++)
        for (int i = 0; i < w; i++) pxb(b, x + i, y + j, c);
}

/* A foto de uma fala, ampliada na tela de cima (o toque na miniatura). */
static int jf_aberta = 0;
static int16_t jf_y[JN_ROWS];       /* onde cada miniatura saiu no ultimo desenho */
static uint16_t pal_jf[256];
static void jf_abre(int foto)
{
    FILE *f = fs_mount() ? fopen("fotos.dat", "rb") : NULL;
    uint8_t h[12];
    if (!f || fread(h, 1, 12, f) != 12 || memcmp(h, "FANA", 4)) {
        if (f) fclose(f);
        sfx(SND_UI_ERROR);
        return;
    }
    int n = h[4] | (h[5] << 8), tw = h[6] | (h[7] << 8), th = h[8] | (h[9] << 8);
    long off = 12 + 512 + 3 * 1024 + (long)n * 24 + (long)n * tw * th +
               (long)foto * (512 + 256 * 192);
    fseek(f, off, SEEK_SET);
    fread(pal_jf, 2, 256, f);
    fread(mt_buf, 1, 256 * 192, f);
    fclose(f);
    pal_jf[0] = ARGB16(1, 0, 0, 0);
    mt_pal = pal_jf;
    mt_pend = 1;
    jf_aberta = 1;
    sfx(SND_UI_SELECT);
}
static void jf_fecha(void)
{
    jf_aberta = 0;
    set_top_pal(ame_anims[anim_i].pal);   /* a webcam volta, quadro inteiro */
    anim_k = -1;
    sfx(SND_UI_CANCEL);
}

static void draw_jine(void)
{
    memcpy(jn_buf, jine_bg, 256 * 192);
    for (int r = 0; r < JN_ROWS; r++) jf_y[r] = -1000;
    // A faixa da bandeja e pintada com outra cor dentro do jine_bg (40 contra
    // 65 da conversa). Na tela de cima ela nao existe, e sem cobri-la a
    // conversa terminava numa emenda que denunciava a bandeja ausente.
    jn_clip = JN_TOP;
    if (jn_topo || jn_duplo)
        memset(jn_buf + JN_TRAY_Y * 256, JN_BG_CONV, (192 - JN_TRAY_Y) * 256);
    // No Ending_Needy o fundo e o papel de parede de verdade, nao a cor chapada:
    // e ele que o vermelho tinge, e e o zigue-zague dele que aparece em volta da
    // janela. Como so ha 192 linhas de arte, a metade de baixo repete.
    // A conversa ocupa as duas telas inteiras: o fundo dela e a propria arte da
    // janela do JINE, sem recorte nenhum. O efeito nao mora mais aqui.
    // A arte do JINE tem 192 linhas e as ultimas sao a faixa clara da bandeja
    // de figurinhas. Repetindo a imagem inteira embaixo, essa faixa reaparecia
    // no meio da tela como uma barra. So a parte de conversa se repete.
    if (jn_duplo) {
        // So a parte de CONVERSA da arte, nas duas telas e em sequencia. Usando
        // ate a linha 192 vinha junto a faixa clara da bandeja de figurinhas, e
        // ela aparecia como uma barra atravessando o meio.
        int alt = JN_TRAY_Y - JN_TOP;
        for (int y = JN_TOP; y < 192; y++)
            memcpy(jn_buf + y * 256,
                   jine_bg + (JN_TOP + (y - JN_TOP) % alt) * 256, 256);
        for (int y = 0; y < 192; y++)
            memcpy(jn_buf2 + y * 256,
                   jine_bg + (JN_TOP + (y + 192 - JN_TOP) % alt) * 256, 256);
    }

    // As bandas pretas que ondulam nas laterais. Elas vao TAMBEM no buffer da
    // conversa, e nao so na camada: a 9/16 uma banda preta na camada vira um
    // lilas, longe do preto do original. Solidas aqui, com a camada por cima,
    // voltam a ser pretas de verdade.
    if (KY_SURTO) {
        for (int y = JN_TOP; y < 384; y++) {
            int we = onda(y + ky_anim / 5);
            int wd = onda(y * 2 + 71 + ky_anim / 7);
            for (int x = 0; x < we; x++) jn_px(x, y, KY_PRETO);
            for (int x = 0; x < wd; x++) jn_px(255 - x, y, KY_PRETO);
        }
    }

    // --- historico, empilhado de baixo para cima ---------------------------
    int total = 0;
    for (int r = 0; r < JN_ROWS; r++)
        if (jn_kind[r] != JK_EMPTY) total += jn_height(r) + JN_GAP;
    jn_max = total - JN_VIEW + 4;
    if (jn_max < 0) jn_max = 0;
    if (jn_scroll > jn_max) jn_scroll = jn_max;
    if (jn_scroll < 0) jn_scroll = 0;

    int y = jn_fundo() - 2 - jn_resv + jn_scroll;
    // Com a conversa nas duas telas e poucas falas, empilhar de baixo para cima
    // deixava a tela de cima vazia e as falas subindo do rodape. Enquanto
    // couber, ela cresce a partir do TOPO, como no original.
    // O +6 e para a foto dela nao colar na barra do JINE.
    if (jn_duplo && total < JN_VIEW) y = jn_clip + total + 6;
    for (int r = JN_ROWS - 1; r >= 0; r--) {
        if (jn_kind[r] == JK_EMPTY) continue;
        int h = jn_height(r);
        y -= h + JN_GAP;
        if (y > jn_fundo()) continue;         // ainda abaixo da janela
        if (y + h < jn_clip) break;           // ja passou do topo

        if (jn_kind[r] == JK_SEP || jn_kind[r] == JK_SEPDAY || jn_kind[r] == JK_EV2SEP) {
            // A pilula que marca a passagem do tempo e a conversa de ideia
            // nova, como os Separator_* do jogo.
            char b[12];
            const char *t;
            if (jn_kind[r] == JK_SEPDAY) {
                b[0] = 'D'; b[1] = 'A'; b[2] = 'Y'; b[3] = ' ';
                utoa_r((unsigned)jn_txt[r], b + 4);
                t = b;
            } else if (jn_kind[r] == JK_EV2SEP) {
                t = ev2_txt[jn_txt[r]];  /* Jine_Label_Status_*: o porque da conversa */
            } else if (jn_txt[r] == 0) {
                t = "Idea get!";
            } else if (jn_txt[r] == 4) {
                t = "Goal";              /* Jine_Label_Aim */
            } else if (jn_txt[r] == 5) {
                t = fim_bad_sep;         /* Ending_Work_Last: "Ame not found." */
            } else if (jn_txt[r] == 6) {
                t = "Wake up";           /* Jine_Label_Awake */
            } else {
                t = DAYPART[jn_txt[r] - 1];
            }
            int n = 0; while (t[n]) n++;
            int w = n * FONT_W + 14, sx = (256 - w) / 2;
            jn_fill(sx, y + 1, w, 10, C_SEL);
            for (int e = 0; e < 2; e++) {   /* cantinhos arredondados */
                jn_px(sx + e, y + 1, C_PANELBG);
                jn_px(sx + w - 1 - e, y + 1, C_PANELBG);
                jn_px(sx + e, y + 10, C_PANELBG);
                jn_px(sx + w - 1 - e, y + 10, C_PANELBG);
            }
            jn_text_at(sx + 7, y + 3, t, n, C_BAR);
            continue;
        }
        if (jn_who[r] == 1 && jn_kind[r] != JK_STAMP) {
            // A resposta que ele escolheu: balao verde encostado na direita.
            // Sem este ramo ela caia no de figurinha logo abaixo e saia como a
            // primeira da tira, o "OK".
            const char *m = jn_text(r);
            int lines = jn_lines(m), wmax = 0;
            const char *p = m;
            for (int l = 0; l < lines && *p; l++) {
                int w = wrap_one(p, JN_COLS);
                if (w > wmax) wmax = w;
                p += w; while (*p == ' ') p++;
            }
            int bw = wmax * FONT_W + 8;
            if (bw > JN_BUB_W) bw = JN_BUB_W;
            int bx = JN_BUB_R - bw;
            jn_fill(bx, y, bw, h, C_OPCV);
            for (int e = 0; e < 2; e++) {        /* cantos, como no dela */
                jn_px(bx + e, y, jn_wall(bx + e, y));
                jn_px(bx + bw - 1 - e, y, jn_wall(bx + bw - 1 - e, y));
                jn_px(bx + e, y + h - 1, jn_wall(bx + e, y + h - 1));
                jn_px(bx + bw - 1 - e, y + h - 1,
                      jn_wall(bx + bw - 1 - e, y + h - 1));
            }
            p = m;
            for (int l = 0; l < lines && *p; l++) {
                int w = wrap_one(p, JN_COLS);
                jn_text_at(bx + 4, y + 3 + l * JN_LINE, p, w, C_TEXT);
                p += w; while (*p == ' ') p++;
            }
            if (jn_read[r])
                jn_text_at(bx - 28, y + h - 9, "Read", 4, C_PANELED);
        } else if (jn_who[r] == 1) {          // jogador: figurinha a direita
            draw_sprite(JN_BUB_R - STAMP_SZ, y, jn_sp[r], STAMP_SZ, 1);
            if (jn_read[r])
                jn_text_at(JN_BUB_R - STAMP_SZ - 28, y + STAMP_SZ - 9, "Read", 4,
                           C_PANELED);
        } else if (jn_kind[r] == JK_FOTO) {   // a foto da fala (JineCell2D)
            draw_sprite(JN_AVA_X, y + h - AV_SZ, SP_AVATAR, AV_SZ, 1);
            const uint8_t *f = jf_pix[jn_txt[r]];
            for (int j = 0; j < JF_H; j++)
                for (int i = 0; i < JF_W; i++)
                    jn_px(JN_BUB_X + i, y + 2 + j, f[j * JF_W + i]);
            jf_y[r] = (int16_t)(y + 2);
        } else if (jn_kind[r] == JK_STAMP) {  // Ame respondeu com figurinha
            draw_sprite(JN_AVA_X, y + h - AV_SZ, SP_AVATAR, AV_SZ, 1);
            draw_sprite(JN_BUB_X, y, jn_sp[r], STAMP_SZ, 1);
        } else {                              // Ame: avatar + balao azul
            draw_sprite(JN_AVA_X, y + h - AV_SZ, SP_AVATAR, AV_SZ, 1);
            const char *m = jn_text(r);
            int lines = jn_lines(m), wmax = 0;
            const char *p = m;
            for (int l = 0; l < lines && *p; l++) {
                int w = wrap_one(p, JN_COLS);
                if (w > wmax) wmax = w;
                p += w; while (*p == ' ') p++;
            }
            int bw = wmax * FONT_W + 8;
            if (bw > JN_BUB_W) bw = JN_BUB_W;
            jn_bubble(JN_BUB_X, y, bw, h);
            p = m;
            for (int l = 0; l < lines && *p; l++) {
                int w = wrap_one(p, JN_COLS);
                jn_text_at(JN_BUB_X + 4, y + 3 + l * JN_LINE, p, w, C_TEXT);
                p += w; while (*p == ' ') p++;
            }
        }
    }

    // --- barra de titulo ---------------------------------------------------
    fill_b(jn_buf, 0, 0, 256, JN_BAR_H, C_PANEL);
    // So o filete de baixo: a linha branca em cima da barra nao existe em
    // janela nenhuma do jogo e ficava sobrando.
    for (int x = 0; x < 256; x++) pxb(jn_buf, x, JN_BAR_H - 1, C_SEL);
    text_b(jn_buf, 4, 2, "JINE", C_BAR);
    // Na tela de cima nao ha toque: um X ali seria um botao que nao e botao.
    if (!jn_topo && !jn_duplo) botao_x(jn_buf, XB_X, XB_Y, C_BAR);

    // --- barra de rolagem --------------------------------------------------
    if (jn_max > 0) {
        int track = JN_VIEW - 4;
        int th = track * JN_VIEW / (JN_VIEW + jn_max);
        if (th < 10) th = 10;
        int ty = JN_TOP + 2 + (track - th) * (jn_max - jn_scroll) / jn_max;
        for (int k = 0; k < track; k++) jn_px(253, JN_TOP + 2 + k, C_TRACK);
        for (int k = 0; k < th; k++) {
            jn_px(252, ty + k, C_SEL); jn_px(253, ty + k, C_SEL);
            jn_px(254, ty + k, C_SEL);
        }
    }

    // --- bandeja de figurinhas, ou as respostas do jogador -----------------
    // Com respostas na tela as figurinhas somem: e para abrir espaco e para ele
    // so poder responder o que foi oferecido. Na tela de cima elas tambem nao
    // aparecem, porque la o toque nao alcanca.
    const char *cop[OPC_MAX];
    int cn = cena_opc(cop);
    if (cn > 0) {
        // As mesmas pilulas das respostas do roteiro, mas ancoradas no fim da
        // area de conversa - que no modo duplo tem 384 px, nao 192.
        int y0 = jn_opc_y0(cn);
        // O fundo da faixa, senao as mensagens aparecem pelos vaos. As bandas
        // voltam por cima dele: o preenchimento as apagava, e a faixa das
        // opcoes ficava sendo o unico pedaco da tela sem o efeito.
        for (int y = y0 - 4; y < jn_opc_base(); y++) {
            for (int x = 0; x < 256; x++) jn_px(x, y, JN_BG_CONV);
            if (!KY_SURTO) continue;
            int we = onda(y + ky_anim / 5);
            int wd = onda(y * 2 + 71 + ky_anim / 7);
            for (int x = 0; x < we; x++) jn_px(x, y, KY_PRETO);
            for (int x = 0; x < wd; x++) jn_px(255 - x, y, KY_PRETO);
        }
        for (int b = 0; b < cn; b++) {
            int y = y0 + b * (OPC_H + OPC_GAP);
            for (int j = 0; j < OPC_H; j++) {
                int corta = (j == 0 || j == OPC_H - 1) ? 2 : 0;
                for (int i = corta; i < OPC_W - corta; i++)
                    jn_px(OPC_X + i, y + j, C_PANELBG);
            }
            for (int i = 2; i < OPC_W - 2; i++) {
                jn_px(OPC_X + i, y, C_PANELED);
                jn_px(OPC_X + i, y + OPC_H - 1, C_PANELED);
            }
            for (int j = 2; j < OPC_H - 2; j++) {
                jn_px(OPC_X, y + j, C_PANELED);
                jn_px(OPC_X + OPC_W - 1, y + j, C_PANELED);
            }
            // O balaozinho verde, IGUAL ao do caminho do roteiro: sem o
            // rabinho embaixo ele nao le como balao, le como um quadrado de
            // cor solta no meio da pilula.
            for (int j = 0; j < 10; j++)
                for (int i = 0; i < 12; i++)
                    jn_px(OPC_X + 6 + i, y + 5 + j, C_OPCB);
            for (int j = 0; j < 3; j++)
                for (int i = 0; i < 3 - j; i++)
                    jn_px(OPC_X + 9 + i, y + 15 + j, C_OPCB);
            {
                char cut[OPC_COLS + 1];
                const char *m = cop[b];
                int i = 0;
                while (m[i] && i < OPC_COLS) { cut[i] = m[i]; i++; }
                if (m[i]) { cut[OPC_COLS - 3] = cut[OPC_COLS - 2] =
                            cut[OPC_COLS - 1] = '.'; cut[OPC_COLS] = 0; }
                else cut[i] = 0;
                jn_text_at(OPC_X + 24, y + 7, cut, (int)strlen(cut), C_TEXT);
            }
        }
    } else if (rot_opc >= 0) {
        int total = rot_opc_n * OPC_H + (rot_opc_n - 1) * OPC_GAP;
        int y0 = JN_TRAY_Y + 2 + (192 - JN_TRAY_Y - 2 - total) / 2;
        for (int b = 0; b < rot_opc_n; b++) {
            int y = y0 + b * (OPC_H + OPC_GAP);
            // a pilula: cantos cortados, como os baloes da conversa
            for (int j = 0; j < OPC_H; j++) {
                int corta = (j == 0 || j == OPC_H - 1) ? 2 : 0;
                for (int i = corta; i < OPC_W - corta; i++)
                    pxb(jn_buf, OPC_X + i, y + j, C_PANELBG);
            }
            for (int i = 2; i < OPC_W - 2; i++) {
                pxb(jn_buf, OPC_X + i, y, C_PANELED);
                pxb(jn_buf, OPC_X + i, y + OPC_H - 1, C_PANELED);
            }
            for (int j = 2; j < OPC_H - 2; j++) {
                pxb(jn_buf, OPC_X, y + j, C_PANELED);
                pxb(jn_buf, OPC_X + OPC_W - 1, y + j, C_PANELED);
            }
            // o balaozinho verde a esquerda, com o rabinho embaixo
            for (int j = 0; j < 10; j++)
                for (int i = 0; i < 12; i++)
                    pxb(jn_buf, OPC_X + 6 + i, y + 5 + j, C_OPCB);
            for (int j = 0; j < 3; j++)
                for (int i = 0; i < 3 - j; i++)
                    pxb(jn_buf, OPC_X + 9 + i, y + 15 + j, C_OPCB);
            // o texto, cortado com "..." quando nao cabe
            {
                char cut[OPC_COLS + 1];
                const char *m = rot_fala[rot_opc + b];
                int i = 0;
                while (m[i] && i < OPC_COLS) { cut[i] = m[i]; i++; }
                if (m[i]) { cut[OPC_COLS - 3] = cut[OPC_COLS - 2] =
                            cut[OPC_COLS - 1] = '.'; cut[OPC_COLS] = 0; }
                else cut[i] = 0;
                text_b(jn_buf, OPC_X + 24, y + 7, cut, C_TEXT);
            }
        }
    } else if (jn_bandeja()) {
        // A bandeja de figurinhas so existe na conversa LIVRE. Com uma cena no
        // ar o jogador assiste e responde o que for oferecido - mandar
        // figurinha no meio de um dialogo era coisa que o jogo nao deixa.
        for (int x = 0; x < 256; x++) pxb(jn_buf, x, JN_TRAY_Y, C_SEL);
        for (int i = 0; i < N_STAMP; i++)
            draw_sprite(12 + (i % 4) * JN_CELL_W,
                        JN_TRAY_Y + 2 + (i / 4) * JN_CELL_H, i, STAMP_SZ, 0);
    }

    if (kb_on) kb_desenha();

    // Os "love you" rosa da tela de baixo sao repintados aqui: o jn_buf e
    // remontado a cada desenho, entao eles nao sobreviveriam sozinhos.
    if (ov_on)
        for (int i = 0; i < ov_n; i++)
            if (ov_pos[i].tela == 1)
                text_b(jn_buf, ov_pos[i].x, ov_pos[i].y, "love you", C_SEL);

    if (fim_dlg) draw_fim_dlg(jn_buf);
    // (Un)Happy End World: o aviso do Social Media por cima do JINE
    if (hp_on && hp_fase == 3 && hp_caixa == 2) hp_desenha_caixa_em(jn_buf);

    jn_pend = 1;          // o laco principal copia logo depois do vblank
}

// O fundo do Ending_Needy. Ate a metade da rampa ele vai para o azul-arroxeado
// escuro do vortice; da metade em diante, para o vermelho. E a ordem do video.
/* Um tom na fase `fase` da rampa. Ate a metade ele vai para o azul-arroxeado
   escuro do vortice; da metade em diante, para o vermelho - e o vermelho guarda
   a luminancia de origem, senao tudo vira um chapado so. */
static uint16_t ky_tom(int r, int g, int b, int fase)
{
    if (fase < 128) {
        int f = fase * 2;
        return ARGB16(1, r * (255 - f) / 255 + 8 * f / 255,
                         g * (255 - f) / 255,
                         b * (255 - f) / 255 + 14 * f / 255);
    }
    int f = (fase - 128) * 2;
    int lum = (r * 77 + g * 151 + b * 28) >> 8;      /* 0..31 */
    int alvo = 6 + lum * 25 / 31;
    return ARGB16(1, 8 + (alvo - 8) * f / 255, 0, 14 * (255 - f) / 255);
}

/* So a camada muda de cor: a conversa embaixo fica com as cores dela, e quem
   avermelha tudo e a mistura do BG2. Tingir a arte do JINE, como antes, deixava
   o fundo vermelho E a conversa intacta - o oposto do original. */
static void ky_vermelho(int fase)
{
    pal_jn[KY_PRETO] = ARGB16(1, 0, 0, 0);   /* as bandas escurecem o que ha */
    /* Os dois tons da camada. O ky_tom serve para a arte, onde o vermelho tem de
       guardar o desenho; aqui e o contrario - a camada precisa de vermelho CHEIO,
       senao a 9/16 ela so dessatura a conversa em vez de avermelhar. */
    if (fase < 128) {                    /* o vortice: roxo escuro */
        int f = fase * 2;
        pal_jn[KY_RED0] = ARGB16(1, 24 - 16 * f / 255, 14 - 14 * f / 255,
                                    24 - 10 * f / 255);
        pal_jn[KY_RED1] = ARGB16(1, 29 - 23 * f / 255, 21 - 21 * f / 255,
                                    29 - 17 * f / 255);
    } else {                             /* e entao o vermelho */
        int f = (fase - 128) * 2;
        pal_jn[KY_RED0] = ARGB16(1, 8 + 23 * f / 255, 0, 14 - 14 * f / 255);
        pal_jn[KY_RED1] = ARGB16(1, 6 + 14 * f / 255, 0, 12 - 12 * f / 255);
    }
    // A entrega fica para o vblank, junto com a dos pixels: feita aqui, no meio
    // do quadro, a paleta trocava com a tela desenhando.
}

static int jn_lines(const char *m)
{
    int n = 0;
    while (*m && n < 12) {
        m += wrap_one(m, JN_COLS);
        while (*m == ' ') m++;
        n++;
    }
    return n ? n : 1;
}

static void jn_text_at(int x, int y, const char *t, int n, uint8_t c)
{
    for (int j = 0; j < n && t[j]; j++) {
        char ch = t[j];
        int gi = (unsigned char)ch;   /* emoji sao 127+: com char
                                            assinado eles viriam negativos */
        if (gi == EMOJI_N) continue;
        if (gi >= EMOJI_1 && gi < EMOJI_1 + N_EMOJI) {
            // aqui o recorte e do jn_px, entao o emoji nao passa pelo ajudante
            const uint8_t *e = emoji_pix[gi - EMOJI_1];
            for (int r = 0; r < EMOJI_H; r++)
                for (int i = 0; i < EMOJI_W; i++) {
                    uint8_t v = e[r * EMOJI_W + i];
                    if (v) jn_px(x + j * FONT_W + i, y + r,
                                 (uint8_t)(C_EMOJI0 + v - 1));
                }
            continue;
        }
        if (gi < FONT_FIRST || gi > FONT_LAST) continue;
        const uint8_t *g = &font6x8[(gi - FONT_FIRST) * FONT_H];
        for (int r = 0; r < FONT_H; r++)
            for (int i = 0; i < FONT_W; i++)
                if (g[r] & (1 << i)) jn_px(x + j * FONT_W + i, y + r, c);
    }
}

static void draw_sprite(int x0, int y0, int i, int sz, int clip)
{
    const uint8_t *p = stamp_pix + i * STAMP_SZ;
    for (int y = 0; y < sz; y++)
        for (int x = 0; x < sz; x++) {
            uint8_t v = p[y * STRIP_W + x];
            if (!v) continue;
            if (clip) jn_px(x0 + x, y0 + y, v);
            else if (y0 + y >= 0 && y0 + y < 192) pxb(jn_buf, x0 + x, y0 + y, v);
        }
}

// Cantos arredondados: o balao do jogo nao e um retangulo seco.
static void jn_bubble(int x, int y, int w, int h)
{
    jn_fill(x, y, w, h, C_PANELBG);
    for (int i = 0; i < 2; i++) {
        jn_px(x + i, y, jn_wall(x + i, y));
        jn_px(x + w - 1 - i, y, jn_wall(x + w - 1 - i, y));
        jn_px(x + i, y + h - 1, jn_wall(x + i, y + h - 1));
        jn_px(x + w - 1 - i, y + h - 1, jn_wall(x + w - 1 - i, y + h - 1));
    }
    jn_px(x, y + 1, jn_wall(x, y + 1));
    jn_px(x + w - 1, y + 1, jn_wall(x + w - 1, y + 1));
    jn_px(x, y + h - 2, jn_wall(x, y + h - 2));
    jn_px(x + w - 1, y + h - 2, jn_wall(x + w - 1, y + h - 2));
}

static void jn_add(int who, int kind, int txt, int stamp, int sp)
{
    for (int r = 0; r < JN_ROWS - 1; r++) {
        jn_who[r] = jn_who[r + 1];   jn_kind[r] = jn_kind[r + 1];
        jn_txt[r] = jn_txt[r + 1];   jn_stamp[r] = jn_stamp[r + 1];
        jn_sp[r]  = jn_sp[r + 1];    jn_read[r] = jn_read[r + 1];
    }
    int e = JN_ROWS - 1;
    jn_who[e] = (int8_t)who;   jn_kind[e] = (int8_t)kind;
    jn_txt[e] = (int16_t)txt;  jn_stamp[e] = (int8_t)stamp;
    jn_sp[e]  = (int8_t)sp;    jn_read[e] = 0;
    if (who == 0 && kind != JK_FOTO) jn_foto_fala(e);
}

// JineCell2D: a fala com imagem guarda a foto no My Pictures e a mostra logo
// abaixo. Pelo texto, para nao depender do indice de cada tabela.
static void jn_foto_fala(int e)
{
    {
        static const struct { const char *t; int16_t f; } COM_FOTO[] = {
            { "pachinko allowance", FOTO_JUUEN },           /* LineWeekDay022 */
            { "look! i got some flowers", FOTO_HANA },      /* Event_Flower */
            { "rorshach test", FOTO_INK },                  /* Event_Test */
            { "im happy, life is good, and its all thanks", FOTO_HAPPY_END },
        };
        const char *tx = jn_text(e);
        for (unsigned i = 0; tx && i < sizeof COM_FOTO / sizeof COM_FOTO[0]; i++)
            if (strstr(tx, COM_FOTO[i].t)) {
                ft_marca(COM_FOTO[i].f);
                // a miniatura, na mesma ordem do jf_foto (mkfotos.py)
                for (int j = 0; j < N_JF; j++)
                    if (jf_foto[j] == COM_FOTO[i].f) jn_add(0, JK_FOTO, j, 0, 0);
                break;
            }
    }
}

// O pixel do papel de parede naquele ponto. Ler direto de jine_bg[] estourava
// o vetor quando a mensagem estava so meio visivel e o y ficava negativo.
static uint8_t jn_wall(int x, int y)
{
    if (x < 0 || x > 255 || y < 0 || y > 191) return C_PANELBG;
    return jine_bg[y * 256 + x];
}

static void tw_px(int x, int y, uint8_t c)
{
    if (y >= TW_TOP && y < TW_BOT && x >= 5 && x < 251) pxb(tw_buf, x, y, c);
}

/* O X que fecha a janela. Um quadradinho na ponta da barra de titulo, no
   lugar do "B close" escrito por extenso. */
static void botao_x(uint8_t *d, int x, int y, uint8_t c)
{
    for (int i = 0; i < XB_SZ; i++) {
        pxb(d, x + i, y, c);
        pxb(d, x + i, y + XB_SZ - 1, c);
        pxb(d, x, y + i, c);
        pxb(d, x + XB_SZ - 1, y + i, c);
    }
    for (int i = 2; i < XB_SZ - 2; i++) {
        pxb(d, x + i, y + i, c);
        pxb(d, x + XB_SZ - 1 - i, y + i, c);
    }
}

/* O dedo e mais grosso que 9 px: a area que vale e maior que o desenho. Ela
   fica toda dentro da barra de titulo, onde nenhuma tela tem outro alvo, entao
   nao rouba o toque de quem so quer passar a fala adiante. */
static int toque_fecha(int k)
{
    if (!(k & KEY_TOUCH)) return 0;
    touchPosition tp;
    touchRead(&tp);
    return tp.px >= XB_X - 5 && tp.py >= 0 && tp.py < XB_Y + XB_SZ + 3;
}

static void tw_str(uint8_t *d, int x, int y, const char *t, int n, uint8_t c)
{
    for (int j = 0; j < n && t[j]; j++) {
        char ch = t[j];
        int gi = (unsigned char)ch;   /* emoji sao 127+: com char
                                            assinado eles viriam negativos */
        if (emoji_blit(d, x + j * FONT_W, y, gi)) continue;
        if (gi < FONT_FIRST || gi > FONT_LAST) continue;
        const uint8_t *g = &font6x8[(gi - FONT_FIRST) * FONT_H];
        for (int r = 0; r < FONT_H; r++)
            for (int i = 0; i < FONT_W; i++)
                if (g[r] & (1 << i)) pxb(d, x + j * FONT_W + i, y + r, c);
    }
}

static void tw_go(int d)
{
    int n = tw_page + d;
    if (n < 0 || n >= N_TWPAIR) return;
    tw_page = n;
    tw_t = TW_T_AME;              // a pagina seguinte ja entra carregada
    sfx(SND_UI_SELECT);
    tw_frame(1);
}

// Monta a paleta daquela tela: arte fixa, o bloco de cores da foto e a
// interface.
static void tw_palette(uint16_t *pal, int img)
{
    if (img >= 0 && img < N_TW_IMG_FOTO) ft_marca(tw_img_foto[img]);   /* PoketterCell: addImage */
    memcpy(pal, tweet_pal, 256 * 2);
    if (img >= 0) memcpy(pal + TW_PIC0, tw_img_pal(img), TW_PICN * 2);
    pal[C_PANEL]     = ARGB16(1, 18, 14, 28);   // roxo da faixa da conta
    pal[C_PANELBG]   = ARGB16(1, 26, 24, 31);
    pal[C_PANELED]   = ARGB16(1, 17, 16, 19);   // cinza dos detalhes
    pal[C_TEXT]      = ARGB16(1, 7, 8, 16);
    pal[C_SEL]       = ARGB16(1, 16, 10, 26);
    pal[C_HEART]     = ARGB16(1, 28, 6, 15);
    pal[C_GOOD_BLUE] = ARGB16(1, 6, 18, 10);
    pal[C_BAR]       = ARGB16(1, 31, 31, 31);
    // Sem isto os emoji saiam como bloco preto aqui: a faixa 227..234 e deles,
    // e so a area de trabalho e o JINE a preenchiam.
    for (int e = 0; e < EMOJI_NCOL; e++) pal[C_EMOJI0 + e] = emoji_rgb[e];
}

// Desenha um post inteiro numa tela. `idade` conta os quadros desde que ele
// entrou; -1 quer dizer que ainda esta carregando.
static void tw_draw_post(uint8_t *d, int i, int bottom, int idade)
{
    memcpy(d, tweet_bg, 256 * 192);

    // A barra de titulo da janela. A moldura do port foi remontada sem ela para
    // ganhar linhas de conteudo, e o nome da janela sumiu junto - mas e ele que
    // diz onde o jogador esta. O X so na tela de baixo, que e a que responde.
    fill_b(d, 3, 3, 250, TW_TITLE, C_PANEL);
    for (int x = 3; x < 253; x++) pxb(d, x, 3 + TW_TITLE - 1, C_SEL);
    tw_str(d, 7, 3, "Tweeter", 7, C_BAR);
    if (bottom) botao_x(d, 240, 3, C_BAR);

    if (idade == -2) {
        // Dupla sem post da conta privada: a conta dela, sem nada novo.
        fill_b(d, 3, 3 + TW_TITLE, 250, TW_HEAD, C_PANEL);
        tw_sprite(d, 6, 3 + TW_TITLE, TWO_AV(1), TW_AV, TW_AV);
        int n = 0; while (TW_NAME[1][n]) n++;
        tw_str(d, 22, 5 + TW_TITLE, TW_NAME[1], n, C_BAR);
        tw_str(d, 22 + (n + 1) * FONT_W, 5 + TW_TITLE, TW_HANDLE[1], 20, C_PANELBG);
        tw_str(d, 128 - 13 * FONT_W / 2, 100, "No new posts.", 13, C_PANELED);
        return;
    }
    if (idade < 0) {                       // rodinha do icon_loading_poketter
        tw_sprite(d, 119, 88, TWO_LOAD((tw_spin / 7) % 8), TW_LOAD, TW_LOAD);
        tw_str(d, 96, 112, "loading...", 10, C_PANELED);
        return;
    }

    const tweet_t *p = &tweets[i];

    // faixa da conta: avatar, nome e arroba na mesma linha
    if (p->img >= 0) {
        const char *dica = !bottom ? "(Press Y to enlarge)"
                         : (tw_page == TWP_MV) ? "(Tap photo to play)"
                                               : "(Tap photo to enlarge)";
        int nd = 0; while (dica[nd]) nd++;
        tw_str(d, 7 + 8 * FONT_W, 3, dica, nd, C_PANELBG);
    }
    fill_b(d, 3, 3 + TW_TITLE, 250, TW_HEAD, C_PANEL);
    tw_sprite(d, 6, 3 + TW_TITLE, TWO_AV(p->who), TW_AV, TW_AV);
    int n = 0; while (TW_NAME[p->who][n]) n++;
    tw_str(d, 22, 5 + TW_TITLE, TW_NAME[p->who], n, C_BAR);
    tw_str(d, 22 + (n + 1) * FONT_W, 5 + TW_TITLE, TW_HANDLE[p->who], 20,
           C_PANELBG);

    // texto
    const char *m = p->body;
    int lines = tw_lines(m, (p->img >= 0) ? TW_MAXLF : TW_MAXL2);
    // Onde a foto comeca: logo abaixo do texto, se ele passou das 4 linhas. A
    // base nao muda; o que se perde e o alto e o baixo da foto, por igual.
    int iy = TW_BODY + lines * TW_LINE + 2;
    if (iy < TW_IMG_Y) iy = TW_IMG_Y;
    // Sem comentario a foto pode descer ate o rodape.
    int ibase = (p->com >= 0) ? TW_IMG_Y + TW_IMG_H : TW_IMG_BOT;
    int ih = ibase - iy;
    if (ih > TW_IMG_H) { iy += (ih - TW_IMG_H) / 2; ih = TW_IMG_H; }
    int icorte = (TW_IMG_H - ih) / 2;
    if (bottom) { tw_iy_b = iy; tw_ih_b = ih; }
    int ty = TW_BODY;
    for (int l = 0; l < lines && *m; l++) {
        int w = wrap_one(m, TW_COLS);
        tw_str(d, TW_X, ty, m, w, C_TEXT);
        m += w; while (*m == ' ') m++;
        ty += TW_LINE;
    }

    // foto, com as contagens nas margens dos dois lados. Sem foto elas ficam
    // logo abaixo da ultima linha escrita: presas numa altura fixa, os posts
    // compridos passavam por cima delas. O icone e desenhado 12 px ACIMA de cy,
    // entao a folga tem que caber os dois.
    int cy = (p->img >= 0) ? iy + ih / 2
                           : TW_BODY + lines * TW_LINE + 24;
    if (p->img >= 0) {
        const uint8_t *src = tw_img(p->img);
        for (int y = 0; y < ih; y++)
            memcpy(d + (iy + y) * 256 + TW_IMG_X,
                   src + (y + icorte) * TW_IMG_W, TW_IMG_W);
        for (int x = -1; x <= TW_IMG_W; x++) {
            pxb(d, TW_IMG_X + x, iy - 1, C_PANELED);
            pxb(d, TW_IMG_X + x, iy + ih, C_PANELED);
        }
        for (int y = -1; y <= ih; y++) {
            pxb(d, TW_IMG_X - 1, iy + y, C_PANELED);
            pxb(d, TW_IMG_X + TW_IMG_W, iy + y, C_PANELED);
        }
    }
    if (cy > 150) cy = 150;
    int lx = TW_IMG_X / 2, rx = TW_IMG_X + TW_IMG_W + TW_IMG_X / 2;
    tw_sprite(d, lx - TW_IC / 2, cy - 12, TWO_IC(0), TW_IC, TW_IC);
    tw_num(d, lx, cy + 2, tw_ramp(p->rt, idade), C_GOOD_BLUE);
    tw_sprite(d, rx - TW_IC / 2, cy - 12, TWO_IC(1), TW_IC, TW_IC);
    tw_num(d, rx, cy + 2, tw_ramp(p->fav, idade), C_HEART);

    // comentario: chega 1 s depois do post
    int sep = (p->img >= 0) ? TW_IMG_Y + TW_IMG_H + 1 : TW_COM_Y - 4;
    // Sem comentario e com foto, a foto ja ocupa a faixa: nada de risco no meio.
    if (p->img < 0 || p->com >= 0)
        for (int x = TW_X; x < 248; x++) pxb(d, x, sep, C_PANELED);
    if (p->com >= 0 && idade >= TW_D_COM) {
        const twcom_t *cm = &tw_coms[p->com];
        tw_sprite(d, TW_X + 2, TW_COM_Y, TWO_COM(cm->icon), TW_COM_AV, TW_COM_AV);
        const char *t = cm->body;
        for (int l = 0; l < 2 && *t; l++) {
            int w = wrap_one(t, 34);
            tw_str(d, TW_X + 24, TW_COM_Y + 1 + l * TW_LINE, t, w, C_TEXT);
            t += w; while (*t == ' ') t++;
        }
    }

    // dia e, na tela de baixo, a pagina
    char b[12];
    // O dia em que ESTE post saiu, nao o de hoje: da para descer a linha do
    // tempo e ver os antigos.
    tw_str(d, 196, 182, "DAY", 3, C_PANELED);
    int dd = tw_dia[tw_page] ? tw_dia[tw_page] : day;
    // Os posts do INTERNET OVERDOSE sao postados pela cena, na hora: o dia e o
    // dela, nao o do save.
    if (io_on && tw_ov_k >= 0) dd = dia_tela();
    utoa_r((unsigned)dd, b);
    tw_str(d, 196 + 4 * FONT_W, 182, b, 3, C_PANELED);
    if (bottom) {
        // A posicao do "/" era fixa e supunha um digito so. Com 158 paginas
        // o numero da pagina passava por cima dele.
        char b2[12];
        utoa_r((unsigned)(tw_page + 1), b);
        utoa_r((unsigned)N_TWPAIR, b2);
        int nb = 0; while (b[nb]) nb++;
        int n2 = 0; while (b2[n2]) n2++;
        tw_str(d, TW_X, 182, b, nb, C_SEL);
        tw_str(d, TW_X + nb * FONT_W, 182, "/", 1, C_PANELED);
        tw_str(d, TW_X + (nb + 1) * FONT_W, 182, b2, n2, C_PANELED);
    }
}

// Numero centrado numa coluna estreita - as contagens ficam nas margens da foto.
static void tw_num(uint8_t *d, int cx, int y, unsigned v, uint8_t c)
{
    char b[12];
    utoa_r(v, b);
    int n = 0; while (b[n]) n++;
    tw_str(d, cx - n * FONT_W / 2, y, b, n, c);
}

// Quanto de um numero ja subiu: sai do zero e chega ao valor cheio em meio
// segundo, comecando 0,4 s depois do post aparecer.
static unsigned tw_ramp(unsigned alvo, int idade)
{
    if (idade < TW_D_CNT) return 0;
    int p = idade - TW_D_CNT;
    if (p >= TW_CNT_L) return alvo;
    return (unsigned)((alvo * (unsigned)p) / TW_CNT_L);
}

// Som de cada status, exatamente como o StatusManager escolhe.
static void tm_sound(int i)
{
    int d = tm_dif[i];
    if (i == 0 || i == 2) {                 /* Followers, Affection */
        sfx(d > 0 ? SND_STATUS_UP : SND_STATUS_DOWN);
    } else {                                /* Stress, Darkness */
        if (d > 18)      sfx(SND_STRESS_UP3);
        else if (d > 10) sfx(SND_STRESS_UP2);
        else if (d > 0)  sfx(SND_STRESS_UP1);
        else             sfx(SND_STRESS_DOWN);
    }
}

// Comeca a revelacao. Os valores de verdade ja mudaram; aqui so guardamos de
// onde cada um saiu para o numero poder subir na tela.
static void tm_begin(const int *dif)
{
    tm_n = 0;
    for (int i = 0; i < N_STATS; i++) {
        tm_dif[i] = dif[i];
        tm_old[i] = tm_now(i) - dif[i];
        if (dif[i]) tm_ord[tm_n++] = i;
    }
    if (!tm_n) { tm_t = -1; return; }
    tm_t = 0;
    sfx(SND_RENEWAL);
}

static void tm_tick(void)
{
    if (tm_t < 0) return;
    int antes = tm_t++;
    for (int k = 0; k < tm_n; k++) {
        int em = TM_WAIT0 + k * TM_STEP;
        if (antes < em && tm_t >= em) tm_sound(tm_ord[k]);
    }
    if (tm_t > TM_WAIT0 + (tm_n - 1) * TM_STEP + TM_COUNT + TM_TAIL) tm_t = -1;
    dirty = 1;
}

// Quantos quadros esse status ja tem de revelacao; <0 = ainda nao chegou a vez,
// INT_MIN quer dizer que ele nao entra nesta rodada.
static int tm_age(int i)
{
    if (tm_t < 0) return -30000;
    for (int k = 0; k < tm_n; k++)
        if (tm_ord[k] == i) return tm_t - (TM_WAIT0 + k * TM_STEP);
    return -30000;
}

static void trip_sprite(uint8_t *d, int x0, int y0, int sx, int w, int h)
{
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) {
            uint8_t v = trip_sp[y * TRIP_STRIP + sx + x];
            if (v) pxb(d, x0 + x, y0 + y, v);
        }
}

// --- mapa ------------------------------------------------------------------
static void draw_map(void)
{
    memcpy(mp_buf, trip_map, 256 * 192);
    fill_b(mp_buf, 0, 0, 256, MAP_Y, C_PANEL);
    text_b(mp_buf, 4, 4, "Go Out", C_BAR);
    botao_x(mp_buf, XB_X, XB_Y + 2, C_BAR);

    // A Galaxy Station: o simbolo fica no mapa, embaixo do alfinete.
    if (gx_estacao())
        trip_sprite(mp_buf, GX_EST_X - SP_STATION_W / 2, GX_EST_Y - SP_STATION_H / 2,
                    SP_STATION_X, SP_STATION_W, SP_STATION_H);
    for (int i = 0; i < pl_n(); i++) {
        const place_t *p = pl_de(i);
        int x = p->x - SP_PIN_W / 2, y = p->y - SP_PIN_H;
        if (i == mp_sel) {
            // o escolhido ganha uma moldura, ja que o nome nao cabe no mapa
            for (int k = -2; k < SP_PIN_W + 2; k++) {
                pxb(mp_buf, x + k, y - 2, C_BAR);
                pxb(mp_buf, x + k, y + SP_PIN_H + 1, C_BAR);
            }
            for (int k = -2; k < SP_PIN_H + 2; k++) {
                pxb(mp_buf, x - 2, y + k, C_BAR);
                pxb(mp_buf, x + SP_PIN_W + 1, y + k, C_BAR);
            }
        }
        trip_sprite(mp_buf, x, y, SP_PIN_X, SP_PIN_W, SP_PIN_H);
        // O "!" tambem no mapa: sem ele o atalho do Go Out avisava que havia
        // ideia mas nao dizia em qual bairro.
        if (chip_espera_lugar(p->nome))
            chip_marca(mp_buf, x + SP_PIN_W - 2, y - 3);
    }
    mp_pend = 1;
}

// --- viagem ----------------------------------------------------------------
// Ceu parado, cidade e montanha rolando devagar, poste e trem rolando rapido:
// e o que da a sensacao de movimento com tao poucas pecas.
static void draw_trip(void)
{
    memcpy(tr_buf, trip_sky, 256 * 192);

    int f = tr_t - TR_SAIDA;
    if (f < 0) f = 0;

    // O mundo corre sempre na mesma velocidade: medindo o video, um poste
    // passa a cada 2 s, o que da 1,55 px por quadro. Eu tinha feito o cenario
    // acelerar junto com o trem, e no jogo isso nao acontece.
    int rol = f * 31 / 20;

    for (int x = 0; x < 256; x++) pxb(tr_buf, x, TR_HORIZ, C_PANELED);

    for (int i = -1; i * SP_TOWN_W < 256 + SP_TOWN_W; i++)
        trip_sprite(tr_buf, i * SP_TOWN_W - (rol / 6) % SP_TOWN_W,
                    TR_CHAO - 6 - SP_TOWN_H, SP_TOWN_X, SP_TOWN_W, SP_TOWN_H);
    trip_sprite(tr_buf, 200 - (rol / 10) % 360, TR_CHAO - 6 - SP_MOUNT_H,
                SP_MOUNT_X, SP_MOUNT_W, SP_MOUNT_H);

    for (int i = 0; i * SP_GROUND_W < 256 + SP_GROUND_W; i++)
        trip_sprite(tr_buf, i * SP_GROUND_W - rol % SP_GROUND_W, TR_CHAO,
                    SP_GROUND_X, SP_GROUND_W, SP_GROUND_H);
    fill_b(tr_buf, 0, TR_CHAO + SP_GROUND_H, 256,
           192 - TR_CHAO - SP_GROUND_H, SP_GROUND_FILL);

    // Entra em 2 s, fica PARADO seis segundos e meio, e sai correndo nos dois
    // ultimos. As duas tentativas anteriores deixavam ele derivando o tempo
    // todo, e era isso que nao batia com o jogo.
    int q = ((f / 6) & 1) ? SP_TRAIN1_X : SP_TRAIN0_X;
    int tx;
    if (f < TR_ENTRA)
        tx = 256;
    else if (f < TR_PARADO)
        tx = 256 - (256 - TR_PARAX) * (f - TR_ENTRA) / (TR_PARADO - TR_ENTRA);
    else if (f < TR_ACEL)
        tx = TR_PARAX;
    else if (f < TR_FORA)
        tx = TR_PARAX - (TR_PARAX + 165) * (f - TR_ACEL) / (TR_FORA - TR_ACEL);
    else
        tx = -165;
    trip_sprite(tr_buf, tx, TR_TRILHO, q, SP_TRAIN0_W, SP_TRAIN0_H);

    // Poste e mureta passam JUNTOS, na frente do trem: a mureta e o pedaco de
    // guarda-corpo de cada poste, nao uma cerca ao longo da estrada inteira.
    for (int i = -1; i * TR_POSTE < 256 + TR_POSTE; i++) {
        int bx = i * TR_POSTE - rol % TR_POSTE;
        trip_sprite(tr_buf, bx + SP_POLE_W / 2 - SP_FENCE_W / 2, TR_CHAO - 2,
                    SP_FENCE_X, SP_FENCE_W, SP_FENCE_H);
        // O mastro se PLANTA abaixo da grama, nao em cima do deck: medindo o
        // video, a base dele fica uns 20 px abaixo do topo do chao. Parando na
        // altura dos trilhos ele parecia flutuar.
        trip_sprite(tr_buf, bx, TR_CHAO + 20 - SP_POLE_H,
                    SP_POLE_X, SP_POLE_W, SP_POLE_H);
    }

    fill_b(tr_buf, 0, 0, 256, 12, C_PANEL);
    text_b(tr_buf, 4, 2, "Travel", C_BAR);
    text_b(tr_buf, 180, 2, "touch skip", C_BAR);
    tr_pend = 1;
}

/* --- Train_Ginga ---------------------------------------------------------- */
#define GX_U(u) ((u) * 256 / 524)          /* da janela do jogo para a tela */
static const uint8_t *gx_ceu = (const uint8_t *)VRAM_D;
static const uint8_t *gx_trem = (const uint8_t *)VRAM_B;
static const uint8_t *gx_brilho = (const uint8_t *)VRAM_B + 4 * GX_TREM_W * GX_TREM_H;

// Le o nitrofs/ginga.dat para os bancos D (o ceu) e B (locomotiva e brilho).
// A VRAM so aceita escrita de 16 bits: o arquivo passa pelo mp_buf (o mapa ja
// saiu da tela) e e copiado de dois em dois bytes.
static void gx_carrega(void)
{
    vramSetBankD(VRAM_D_LCD);
    vramSetBankB(VRAM_B_LCD);
    FILE *f = fs_mount() ? fopen("ginga.dat", "rb") : NULL;
    if (!f) return;
    fseek(f, 20, SEEK_SET);
    int n_ceu = GX_CEU_W * GX_CEU_H;
    int n_resto = 4 * GX_TREM_W * GX_TREM_H + 5 * GX_BRILHO * GX_BRILHO;
    for (int parte = 0; parte < 2; parte++) {
        uint16_t *dst = parte ? (uint16_t *)VRAM_B : (uint16_t *)VRAM_D;
        int falta = parte ? n_resto : n_ceu;
        while (falta > 0) {
            int n = falta > (int)sizeof(mp_buf) ? (int)sizeof(mp_buf) : falta;
            n = (int)fread(mp_buf, 1, (size_t)n, f);
            if (n <= 0) { falta = 0; break; }
            for (int i = 0; i + 1 < n; i += 2)
                *dst++ = (uint16_t)(mp_buf[i] | (mp_buf[i + 1] << 8));
            falta -= n;
        }
    }
    fclose(f);
}

// Uma peca lida da VRAM, com o 0 transparente.
static void gx_sprite(const uint8_t *src, int x0, int y0, int w, int h)
{
    for (int y = 0; y < h; y++) {
        int yy = y0 + y;
        if (yy < 12 || yy >= 192) continue;
        for (int x = 0; x < w; x++) {
            int xx = x0 + x;
            if (xx < 0 || xx >= 256) continue;
            uint8_t v = src[y * w + x];
            if (v) tr_buf[yy * 256 + xx] = v;
        }
    }
}

// Um valor da curva: de (t0, v0) a (t1, v1), em quadros.
static int gx_lerp(int f, int t0, int v0, int t1, int v1)
{
    if (f <= t0) return v0;
    if (f >= t1) return v1;
    return v0 + (v1 - v0) * (f - t0) / (t1 - t0);
}

static void draw_trip_ginga(void)
{
    int f = tr_t - TR_SAIDA;
    if (f < 0) f = 0;
    // 7 s a 10,5 s: a camera sobe - tudo desce 332 (o ceu, 329).
    int sobe = GX_U(gx_lerp(f, 421, 0, 630, 332));
    int sobe_ceu = GX_U(gx_lerp(f, 421, 0, 630, 329));
    // O ceu alto: o topo dele comeca 162 px acima da tela.
    int topo = 99 - GX_U(534) + sobe_ceu;
    for (int y = 0; y < 192; y++) {
        int r = y - topo;
        if (r < 0) r = 0;
        if (r >= GX_CEU_H) r = GX_CEU_H - 1;
        memcpy(tr_buf + y * 256, gx_ceu + r * GX_CEU_W, 256);
    }
    // Cidade e montanha quase paradas; o chao corre para a direita, 555 da
    // janela por segundo, e nao ha poste nenhum (o Pole fica desligado).
    int deriva = f * 8 / 720;
    for (int i = -1; i * SP_TOWN_W < 256 + SP_TOWN_W; i++)
        trip_sprite(tr_buf, i * SP_TOWN_W + deriva, TR_CHAO - 6 - SP_TOWN_H + sobe,
                    SP_TOWN_X, SP_TOWN_W, SP_TOWN_H);
    trip_sprite(tr_buf, 200 + deriva, TR_CHAO - 6 - SP_MOUNT_H + sobe,
                SP_MOUNT_X, SP_MOUNT_W, SP_MOUNT_H);
    int rol = (f * GX_U(555) / 60) % SP_GROUND_W;
    for (int i = -1; i * SP_GROUND_W < 256 + SP_GROUND_W; i++)
        trip_sprite(tr_buf, i * SP_GROUND_W + rol, TR_CHAO + sobe,
                    SP_GROUND_X, SP_GROUND_W, SP_GROUND_H);
    if (TR_CHAO + SP_GROUND_H + sobe < 192)
        fill_b(tr_buf, 0, TR_CHAO + SP_GROUND_H + sobe, 256,
               192 - TR_CHAO - SP_GROUND_H - sobe, SP_GROUND_FILL);
    // A mureta segue ligada ate 11,9 s, correndo com o chao.
    if (f < 715)
        for (int i = -1; i * TR_POSTE < 256 + TR_POSTE; i++)
            trip_sprite(tr_buf, i * TR_POSTE + (f * GX_U(555) / 60) % TR_POSTE,
                        TR_CHAO - 2 + sobe, SP_FENCE_X, SP_FENCE_W, SP_FENCE_H);
    // A locomotiva: 443 -> 0 de 1,17 s a 3,15 s, parada, 0 -> -443 de 7 s a 9 s.
    int ux = f < 421 ? gx_lerp(f, 70, 443, 189, 0) : gx_lerp(f, 420, 0, 540, -443);
    int q = (f / 10) & 3;
    gx_sprite(gx_trem + q * GX_TREM_W * GX_TREM_H,
              128 + GX_U(ux) - GX_TREM_W / 2, TR_CHAO - GX_TREM_H + sobe,
              GX_TREM_W, GX_TREM_H);
    // O brilho, dos 9,75 s em diante, subindo para o meio do ceu.
    if (f >= 600) {
        int bx = gx_lerp(f, 585, -268, 780, -4), by = gx_lerp(f, 585, -27, 780, 60);
        int b = (f / 10) & 1;
        gx_sprite(gx_brilho + b * GX_BRILHO * GX_BRILHO,
                  128 + GX_U(bx) - GX_BRILHO / 2, 99 - GX_U(by) - GX_BRILHO / 2,
                  GX_BRILHO, GX_BRILHO);
    }
    fill_b(tr_buf, 0, 0, 256, 12, C_PANEL);
    text_b(tr_buf, 4, 2, "Travel", C_BAR);
    tr_pend = 1;
}

// Depois dos 13 s: a BGM_ending_ginga e a live, na LiveDark.
static void gx_live(void)
{
    gx_fase = 1;
    live_sel = scr_live = LIVE_GINGA;
    enter_live();
}

static void enter_trip(void)
{
    // EventManager.FirstDate: so o PRIMEIRO conta, e o final pergunta por ele
    // ExecuteActionConfirmed: qualquer Odekake* e o FirstDate, inclusive a
    // visita aos pais.
    // Action_OdekakeGinga: o final comeca aqui, na saida.
    gx_on = !zk_on && mp_sel >= N_PLACE;
    if (gx_on) {
        gx_fase = 0; gx_ok = 0;
        fim_atual = FIM_GINGA;
        fim_dlg = 0;
        n_toast = 0;
    } else if (primeiro_lugar < 0) {
        primeiro_lugar = zk_on ? PRIM_ZIKKA : (int8_t)mp_sel;
    }
    state = ST_TRIP; t = 0;
    tr_t = 0;
    // O laco conta pelo VBLANK: sem zerar tr_vbl0 aqui, tr_t ja nascia com
    // dezenas de milhares e a viagem nunca saia do lugar.
    tr_vbl0 = vbl_count;
    tr_fim = 0;
    live_open();               /* pode nao ter havido live ainda hoje */
    live_set_clip(CAM_OUT(), 0);               /* WebCamManager.GoOut */
    live_af = 0;
    live_ak = -1;
    escurecer_desktop();
    sfx(SND_ZAZAZA);              // a Ame saindo de casa
    // A Ame fica na tela por esses 2 s (nao ha animacao dela saindo entre os
    // sprites extraidos); o corte para o trem vem depois, junto com a paleta.
}

static void live_show_frame(int frame)
{
    live_prepare(frame);
    if (id_espaco) id_encolhe();
    const uint16_t *p = live_frame_pal(frame);
    if (p) {
        memcpy(pal_top, p, 256 * 2);
        pal_top[C_PANELBG] = ARGB16(1, 21, 26, 30);
        pal_top[C_PANELED] = ARGB16(1, 13, 19, 26);
        pal_top[C_TRACK]   = ARGB16(1, 17, 15, 21);
        pal_top[C_SEL]     = ARGB16(1, 31, 14, 24);
        pal_top[C_TEXT]    = ARGB16(1, 7, 5, 14);
        pal_top[C_PANEL]   = ARGB16(1, 10, 8, 19);   /* indigo da legenda */
        /* pal_top[C_BAR] = ARGB16(1, 31, 31, 31); */  /* branco: pode ficar
           melhor num DS de verdade, que e mais escuro que o emulador */
        pal_top[C_BAR]     = ARGB16(1, 2, 1, 6);     /* texto da legenda */
        pal_top[C_DOWN]    = ARGB16(1, 28, 3, 6);    /* barra de progresso */
        pal_top[C_SUBW]    = ARGB16(1, 31, 31, 31);  /* legenda: branco */
        pal_top[C_SUBK]    = ARGB16(1, 2, 1, 6);     /* legenda: quase preto */
        pal_top[C_SUBP]    = ARGB16(1, 31, 11, 23);  /* legenda: rosa */
        if (id_espaco) {
            // o espaco em volta da live e os raios do ide_invoke
            pal_top[ID_NAVY]  = ARGB16(1, 2, 3, 9);
            pal_top[ID_RAIO]  = ARGB16(1, 31, 31, 31);
            pal_top[ID_RAIO2] = ARGB16(1, 31, 13, 21);
            pal_top[ID_MOLD]  = ARGB16(1, 27, 25, 31);
            pal_top[ID_MOLD2] = ARGB16(1, 12, 9, 26);
        }
        pend_pal = pal_top;
    } else {
        pend_pal = 0;
    }
    pend = 1;
}

// jogo que um "^" ou um "v" da fonte.
static void mt_seta(int x, int y, int cima, uint8_t c)
{
    for (int r = 0; r < 4; r++) {
        int w = cima ? r : 3 - r;
        for (int i = -w; i <= w; i++) pxb(mt_buf, x + 2 + i, y + r, c);
    }
    for (int r = 4; r < 9; r++) { pxb(mt_buf, x + 1, y + r, c);
                                  pxb(mt_buf, x + 2, y + r, c); }
}

// nunca por cima delas.
static int go_y(void)
{
    // Com quatro notificacoes o botao subia ate a linha do Mental Darkness e
    // escondia o numero. Ele para logo abaixo do painel: cobrir notificacao nao
    // custa nada, que a conversa ja diz o que ela perguntou.
    int y = TASKBAR_Y - 16 - n_toast * 14 - GO_H;
    return y < TM_Y + TM_PH ? TM_Y + TM_PH : y;
}

// indices da interface (240..254) so para dois tercos, para o texto continuar
// legivel.
static void escurecer_desktop(void)
{
    draw_desktop();                      /* monta tudo, textos inclusive */
    // Um "print" da area de trabalho com o brilho pela metade: dividir a arte e
    // a interface por fatores diferentes baguncava o contraste e os textos
    // ficavam estranhos.
    memcpy(pal_dim, pal_bottom, 256 * 2);   /* a copia viva, com a interface */
    for (int i = 0; i < 256; i++) {
        uint16_t c = pal_dim[i];
        pal_dim[i] = (uint16_t)(0x8000 | ((((c >> 10) & 31) / 2) << 10)
                                | ((((c >> 5) & 31) / 2) << 5) | ((c & 31) / 2));
    }
    // Sem isto o vblank seguinte trocava a paleta de volta pela do desktop e a
    // tela voltava acesa no meio da transicao.
    dt_pal = pal_dim;
    dmaCopy(kk(pal_dim), BG_PALETTE_SUB, 256 * 2);
}

// uma segunda copia maior de cada foto so para isso - sao 39 KB por imagem.
static void tw_draw_zoom(uint8_t *d, int img)
{
    memset(d, 0, 256 * 192);
    const uint8_t *src = tw_img(img);
    const int W2 = 256, H2 = 152, Y0 = (192 - H2) / 2;
    for (int y = 0; y < H2; y++) {
        const uint8_t *l = src + (y * TW_IMG_H / H2) * TW_IMG_W;
        uint8_t *o = d + (Y0 + y) * 256;
        for (int x = 0; x < W2; x++) o[x] = l[x * TW_IMG_W / W2];
    }
    fill_b(d, 0, 0, 256, 12, C_PANEL);
    text_b(d, 4, 2, "photo", C_BAR);
    text_b(d, 176, 2, "close", C_BAR);
}

// Quebra por palavra; devolve quantas linhas escreveu.
static int text_wrap(int x, int y, int cols, const char *t, uint8_t c)
{
    int line = 0;
    while (*t && line < 7) {
        int n = 0, brk = 0;
        while (t[n] && n < cols) { if (t[n] == ' ') brk = n; n++; }
        if (t[n] && brk) n = brk;
        for (int i = 0; i < n; i++)
            draw_char_b(sub_gfx, x + i * FONT_W, y + line * 9, t[i], c);
        t += n;
        while (*t == ' ') t++;
        line++;
    }
    return line;
}

static int textw(const char *t)
{
    int w = 0;
    for (; *t; t++) w += FONT_W;
    return w;
}

// Seta "->" de 7x5 e as setinhas verticais de magnitude.
static void arrow_r(int x, int y, uint8_t c)
{
    for (int i = 0; i < 5; i++) pxb(sub_gfx, x + i, y + 2, c);
    for (int r = 1; r < 3; r++) {
        pxb(sub_gfx, x + 5 - r, y + 2 - r, c);
        pxb(sub_gfx, x + 5 - r, y + 2 + r, c);
    }
}

static void arrow_v(int x, int y, int up, uint8_t c)
{
    for (int r = 0; r < 4; r++)
        for (int i = -r; i <= r; i++)
            pxb(sub_gfx, x + i, y + (up ? r : 3 - r), c);
}

// A tela de cima mostra o que a escolha faz, no mesmo formato do painel de
// confirmacao do Go Out.
static void draw_hang_top(void)
{
    const int8_t *e = hg_ef(hg_sel);
    memcpy(mt_buf, trip_panel, 256 * 192);
    text_b(mt_buf, 10, 10, hg_nome(hg_sel), C_SEL);
    for (int x = 10; x < 246; x++) pxb(mt_buf, x, 22, C_PANEL);
    static const char *const DESC[N_HG] = {
        "Let's play a game together!",
        "Have a chat with Ame.",
        "Love is in the air.",
    };
    text_b(mt_buf, 10, 30, (hg_sel == 2 && chapada)
                           ? "You're toxic, I'm slippin' under." : DESC[hg_sel],
           C_TEXT);

    int y = 72;
    if (e[0]) { mt_linha(y, 1, "Stress",    stress,    e[0], 0, 100); y += 24; }
    if (e[2]) { mt_linha(y, 2, "Affection", affection, e[2], 0, amor_teto); y += 24; }
    if (e[1]) { mt_linha(y, 3, "Darkness",  darkness,  e[1], 0, 100); y += 24; }

    int de = daypart % 3, para = (daypart + e[3]) % 3;
    text_b(mt_buf, 10, 152, MT_PARTE[de], C_SEL);
    text_b(mt_buf, 118, 152, ">>", C_PANEL);
    int n = 0; while (MT_PARTE[para][n]) n++;
    text_b(mt_buf, 246 - n * FONT_W, 152, MT_PARTE[para], C_SEL);
    text_b(mt_buf, 214, 168, "A go", C_PANELED);
    mt_pend = 1;
}

static void draw_hang(void)
{
    uint8_t *vram = sub_gfx;
    sub_gfx = dt_buf;
    memcpy(sub_gfx, bottom_pix, 256 * 192);

    fill_b(sub_gfx, HG_X, HG_Y, HG_W, HG_H, C_PANELBG);
    for (int i = 0; i < HG_W; i++) { px(HG_X + i, HG_Y, C_SEL);
                                     px(HG_X + i, HG_Y + HG_H - 1, C_SEL); }
    for (int i = 0; i < HG_H; i++) { px(HG_X, HG_Y + i, C_SEL);
                                     px(HG_X + HG_W - 1, HG_Y + i, C_SEL); }
    fill_b(sub_gfx, HG_X, HG_Y, HG_W, 12, C_PANEL);
    text_b(sub_gfx, HG_X + 4, HG_Y + 2, "Hang Out", C_BAR);
    botao_x(sub_gfx, HG_X + HG_W - 4 - XB_SZ, HG_Y + 2, C_BAR);

    hg_icone(3, HG_X + 6, HG_Y + 15);          /* o icone do proprio app */
    text_b(sub_gfx, HG_X + 42, HG_Y + 24, "Hang Out", C_SEL);

    for (int i = 0; i < N_HG; i++) {
        int cx = HG_X + 6 + i * HG_COL + HG_COL / 2;
        int iy = HG_Y + 50;
        if (i == hg_sel) {                     /* moldura no escolhido */
            int bx = cx - HG_COL / 2 + 2, bw = HG_COL - 4;
            for (int k = 0; k < bw; k++) { px(bx + k, iy - 6, C_SEL);
                                           px(bx + k, iy + 44, C_SEL); }
            for (int k = -6; k <= 44; k++) { px(bx, iy + k, C_SEL);
                                             px(bx + bw - 1, iy + k, C_SEL); }
        }
        hg_icone(hg_ico(i), cx - HANG_SZ / 2, iy);
        int n = 0; while (hg_nome(i)[n]) n++;
        text_b(sub_gfx, cx - n * FONT_W / 2, iy + HANG_SZ + 2, hg_nome(i), C_TEXT);
        n = 0; while (HG_SUB[i][n]) n++;
        if (n) text_b(sub_gfx, cx - n * FONT_W / 2, iy + HANG_SZ + 11,
                      HG_SUB[i], C_TEXT);
    }

    sub_gfx = vram;
    dt_pend = 1;
    dt_pal = pal_bottom;
}

static void draw_result(void)
{
    if (t == 2) {              /* depois que o quadro do fim chegou na VRAM */
        /* so a arte e o cartao: o quadro do fim ja cobriu a tela inteira */
        fill_b(main_gfx, 168, 84, 84, 14, C_PANELBG);
        // No Fallen Angel nao houve live nenhuma - a janela de resultado so
        // abre para mostrar os 50 mil entrando -, entao a despedida da stream
        // nao tem o que despedir.
        if (!av_on) text_b(main_gfx, 174, 87, "SEE YOU...", C_TEXT);
    }

    // Monta em RAM sobre o retrato do chat: desenhar 22 mil pixels direto na
    // VRAM a cada quadro rasgava a imagem.
    uint8_t *vram = sub_gfx;
    sub_gfx = dt_buf;
    memcpy(sub_gfx, tr_buf, 256 * 192);

    // O painel e o MESMO da area de trabalho: a moldura, a barra de titulo e
    // os quatro icones saem recortados do fundo, e o tm_panel escreve os
    // numeros por cima com o deslocamento.
    for (int r = 0; r < TM_PH; r++)
        for (int c = 0; c < TM_PW; c++)
            px(RES_X + c, RES_Y + r, bottom_pix[(TM_Y + r) * 256 + TM_X + c]);
    tm_panel(RES_X - TM_X, RES_Y - TM_Y);

    // O Task Manager conta tudo e meio segundo depois e que o convite aparece.
    if (tm_t < 0 && res_livre == 100000) res_livre = t + 30;

    // Numa faixa propria: escrito direto no chat pontilhado, o texto saia na
    // mesma cor do pontilhado e sumia.
    // O fechar da janela, como nas outras do port: o X com o (A) ao lado.
    if (tm_t < 0) {
        int bx = RES_X + TM_PW - XB_SZ - 3, by = RES_Y + 1;
        text_b(sub_gfx, bx - 3 * FONT_W - 2, by + 1, "(A)", C_BAR);
        botao_x(sub_gfx, bx, by, C_BAR);
    }

    sub_gfx = vram;
    dt_pend = 1;
}

// "N/A" em todos os registros), a tela de cima nao tem post nenhum para
// mostrar: fica o cartao do @raincandy_U dizendo por que.
static void tw_draw_priv(uint8_t *d, int idade)
{
    memcpy(d, tweet_bg, 256 * 192);
    if (idade < 0) {
        tw_sprite(d, 119, 84, TWO_LOAD((tw_spin / 7) % 8), TW_LOAD, TW_LOAD);
        tw_str(d, 96, 108, "loading...", 10, C_PANELED);
        return;
    }
    fill_b(d, 3, 3, 250, TW_HEAD, C_PANEL);
    tw_sprite(d, 6, 3, TWO_AV(1), TW_AV, TW_AV);
    int n = 0; while (TW_NAME[1][n]) n++;
    tw_str(d, 22, 5, TW_NAME[1], n, C_BAR);
    tw_str(d, 22 + (n + 1) * FONT_W, 5, TW_HANDLE[1], 20, C_PANELBG);

    // O avatar da conta privada aparece grande. A tira de sprites so tem a
    // versao 12x12 e so 18 px de altura, entao ele e AMPLIADO tres vezes: pedir
    // 36 px de altura da tira lia o que vinha depois dela, e era isso que saia
    // como uma barra azul debaixo da foto.
    {
        int ax = (256 - TW_AV * 3) / 2;
        for (int y = 0; y < TW_AV * 3; y++)
            for (int x = 0; x < TW_AV * 3; x++) {
                uint8_t v = tweet_sp[(y / 3) * TW_STRIP + TWO_AV(1) + x / 3];
                if (v) pxb(d, ax + x, 56 + y, v);
            }
    }
    tw_str(d, (256 - 15 * FONT_W) / 2, 96, "Private account", 15, C_TEXT);
    tw_str(d, (256 - 27 * FONT_W) / 2, 110,
           "Nothing went to the timeline", 27, C_PANELED);
    for (int x = 40; x < 216; x++) pxb(d, x, 128, C_PANELED);
    tw_str(d, (256 - 24 * FONT_W) / 2, 138,
           "Only Ame reads this one.", 24, C_PANELED);
}

static void end_game(void)
{
    if (pg_fim) return;
    pg_fim = 1;
    stress    += HG_EF[0][0];
    affection += HG_EF[0][2];
    clamp_stats();
    acao_bonus(JK_GAME, 0);
    time_pend += HG_EF[0][3];
    {
        int d2[N_STATS] = { 0, HG_EF[0][0], HG_EF[0][2], 0 };
        tm_queue(d2);
    }
    jn_recv();
    anim_randomize();
    dirty = 1;
    dt_pal = bottom_pal;
    dmaCopy(kk(pal_bottom), BG_PALETTE_SUB, 256 * 2);
    // O post do Amechan_game so existe na conta privada: as tres paginas do
    // fim da tabela sao dele, sorteadas a cada sessao.
    tw_out = tw_grupo(TWP_GAME, TWP_GAME_N);
    enter_tweet();
}

// Um pedaco da tira tweet_sp: avatar, icone, quadro da rodinha ou foto de
// perfil de quem comentou.
static void tw_sprite(uint8_t *d, int x0, int y0, int sx, int w, int h)
{
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) {
            uint8_t v = tweet_sp[y * TW_STRIP + sx + x];
            if (v) pxb(d, x0 + x, y0 + y, v);
        }
}

static void pill_sprite(const uint8_t *p, int w, int h, int x, int y)
{
    for (int r = 0; r < h; r++)
        for (int c = 0; c < w; c++) {
            uint8_t v = p[r * w + c];
            if (v) px(x + c, y + r, v);
        }
}

static void mv_fim(void);

/* Comeca o videoclipe. Quem chama, no jogo, e o toque na miniatura do post
   Event_PV_toukou - o `FetchTweetImage` trata o ImageId "MV_thumbnail" como
   caso especial e pendura um PlayMV() no clique, em vez do visualizador de
   imagem de sempre. */
static void mv_comeca(void)
{
    mv_on = psy_vid_abre_arq("mv.dat", 0, 1, pal_mv) > 0;
    if (!mv_on) return;
    mv_q = 0; mv_som = 0; mv_pix = 0; mv_solto = 0;
    {
        int fps = psy_vid_fps();
        if (fps < 1) fps = 12;
        mv_vbl_q = 60 / fps;
        if (mv_vbl_q < 1) mv_vbl_q = 1;
    }
    mv_vbl = vbl_count;
    state = ST_MV; t = 0;
    // A tela de baixo apaga: durante o clipe so existem ele e a legenda.
    mv_leg = -2;
    pal_bottom[C_PRETO]    = ARGB16(1, 0, 0, 0);
    pal_bottom[MV_C_TARJA] = ARGB16(1, 12, 9, 24);
    pal_bottom[MV_C_TXT]   = ARGB16(1, 31, 31, 31);
    clear_b(dt_buf, C_PRETO);
    dt_pend = 1;
    dt_pal = pal_bottom;
    dmaCopy(kk(pal_bottom), BG_PALETTE_SUB, 256 * 2);
    // A tela de cima passa a ser o filme e mais nada: a paleta dele mora nos
    // indices baixos e o resto vai a preto, senao sobra cor da arte anterior.
    for (int i = 64; i < 256; i++) pal_mv[i] = 0x8000;
    dmaCopy(kk(pal_mv), BG_PALETTE, 256 * 2);
    bgm_stop();
}

/* Desenha a tarja com a legenda `i` (-1 = vazia). Duas linhas no maximo, sem
   cortar palavra, centralizadas. */
static void mv_tarja(int i)
{
    fill_b(dt_buf, 4, MV_LEG_Y, 248, MV_LEG_H, MV_C_TARJA);
    const char *txt = (i >= 0 && i < N_LETRA) ? letra_mv[i].txt : "";
    int n = 0;
    while (txt[n]) n++;
    int ini = 0, lin = 0;
    while (ini < n && lin < 2) {
        int fim = ini + LETRA_COLS;
        if (fim >= n) {
            fim = n;
        } else {
            int q = fim;                      /* volta ate o espaco anterior */
            while (q > ini && txt[q] != ' ') q--;
            if (q > ini) fim = q;
        }
        int larg = (fim - ini) * FONT_W;
        text_n(dt_buf, (256 - larg) / 2, MV_LEG_Y + 7 + lin * 12,
               txt + ini, fim - ini, MV_C_TXT);
        ini = fim;
        while (ini < n && txt[ini] == ' ') ini++;
        lin++;
    }
    dt_pend = 1;
    dt_pal = pal_bottom;
}

/* Um quadro do videoclipe. */
static void mv_tick(void)
{
    if (!mv_on) return;
    int dt_v = (int)(vbl_count - mv_vbl);

    // DelaySkippable(2000) e so entao a musica: os dois segundos existem para
    // a faixa (220,9 s) casar com o filme (222,8 s).
    if (!mv_som && dt_v >= MV_SOM) {
        mv_som = 1;
        bgm_outra("bgm_mv.raw");        /* BGM_InternetOverdose */
    }

    // Quem diz que acabou e o decodificador, quando o ultimo trecho termina -
    // nao um numero de quadros escrito aqui.
    // A legenda. A tabela esta em ordem, entao basta andar ate a ultima cujo
    // tempo ja passou - e so redesenhar quando ela TROCA.
    {
        int li = -1;
        for (int i = 0; i < N_LETRA; i++) {
            if (letra_mv[i].vbl > dt_v) break;
            li = i;
        }
        if (li != mv_leg) { mv_leg = li; mv_tarja(li); }
    }

    int q = dt_v / mv_vbl_q;
    while (mv_q < q && !psy_vid_fim()) {
        mv_pix = psy_vid_quadro();
        mv_q++;
        if (psy_vid_pal_novo()) {
            // emenda de trecho: a paleta nova tem de entrar ANTES do quadro
            for (int i = 64; i < 256; i++) pal_mv[i] = 0x8000;
            dmaCopy(kk(pal_mv), BG_PALETTE, 256 * 2);
        }
    }
    if (mv_pix) {
        fx_video(mt_buf, mv_pix);
        mt_pend = 1;
    }
    if (psy_vid_fim()) mv_fim();
}

/* Acabou (ou o jogador pulou). O Tweeter volta a responder e quem fica tocando
   e a versao 8-bit da musica, em laco - para o resto da partida. O
   `bgm_feed` ja da a volta sozinho no fim do arquivo, entao o laco sai de
   graca. */
static void mv_fim(void)
{
    if (!mv_on) return;
    mv_on = 0;
    psy_vid_fecha();
    bgm_outra("bgm_mv8bit.raw");   /* BGM_InternetOverdose8bit, isLoop: true */
    mv_8bit = 1;
    mv_leg = -2;
    state = ST_DESKTOP; t = 0; dirty = 1;
    dt_pal = pal_bottom;
    anim_set(anim_i);          /* ele ja repoe a paleta da tela de cima */
    dmaCopy(kk(pal_bottom), BG_PALETTE_SUB, 256 * 2);
}

/* =======================================================================
 * INTERNET OVERDOSE - o surto do dia 27
 * ===================================================================== */
/* As cores moram na faixa que a arte da area de trabalho deixa livre
   (medido: ela usa 219 indices e deixa 221..239; o 221..224 e da janela do
   fim). */
#define IO_PRETO  225            /* o miolo preto das janelas */
#define IO_BORDA  226
#define IO_TIT    227            /* a barra de titulo */
#define IO_TXT    228            /* o rosa do texto */
#define IO_OLHO   229            /* o vermelho do olho */
#define IO_DIE    230            /* a palavra DIE na mesa */
#define IO_DLG    231            /* o dialogo claro */
#define IO_DLGT   232
#define IO_PELE   233            /* o braco, no pop-up do pulso */
#define IO_FUNDO  234            /* a mesa preta do dia 28 */
#define IO_F_VD   235            /* as formas flutuantes do dia 28 */
#define IO_F_AM   236

#define IO_JW     110            /* a janela-olho */
#define IO_JH      84
#define IO_JCOLS  ((IO_JW - 8) / FONT_W)
#define IO_PASSO    7            /* 120 ms entre uma janela e a proxima */
#define IO_VIRA    48            /* quadros ate o olho dar lugar ao texto */
#define IO_NDIE    44            /* quantos "DIE" caem na mesa */
#define IO_NFRASCO 20


/* Dia 28: o "DIE" passa a ser vermelho sobre preto, e os atalhos viram outra
   coisa. Dia 29: a tela vira. */
static int io_preto = 0;         /* a mesa esta preta */
static uint8_t io_esc[256];      /* cada cor escurecida: ver io_escuro_lut */
static int io_esc_k = -1;        /* a quantos dezesseis avos; -1 = refazer */
static int io_flip = 0;          /* a tela esta de cabeca para baixo */
static int io_lista = 0;         /* quantos itens da lista ja entraram */
/* Quadros que faltam para a webcam voltar a animacao BASE.
 *
 * O jogo tem duas chamadas diferentes: `SetBaseAnim` troca a base - a que roda
 * em laco - e `PlayAnim` dispara uma por cima sem virar base. Nos dias do
 * surto a base e o rosto das maos na cara (essa FICA em laco mesmo), e o
 * vomito entra por PlayAnim: toca uma vez e devolve o lugar. Eu tratava os
 * dois como humor fixo, e o vomito ficava repetindo sem parar. */
static int io_volta = 0;
static int io_tw = 0;            /* qual dos cinco posts do dia 28 */
/* Os frascos do dia 27. O original abre 20 janelas em posicao SORTEADA, uma a
   cada 30 ms; depois, na ordem inversa, da quatro doses em cada uma e a fecha.
   A grade certinha que eu tinha era invencao minha. */
static uint8_t io_fx[IO_NFRASCO], io_fy[IO_NFRASCO];
static uint8_t io_fdose[IO_NFRASCO];   /* 0..4 doses tomadas */
static int io_ffecha = IO_NFRASCO;     /* daqui para cima ja fechou */

/* O pop-up do pulso: onde cada corte caiu, e onde a barra esta agora. */
#define IO_NCUT 5
static uint8_t io_cut_y[IO_NCUT];
static int io_barra = -1;        /* 0..255 ao longo do braco; -1 = escondida */
static int io_pnum = 0;          /* qual dos dois poemas */
static int io_pch = 0;           /* quantos caracteres dele ja sairam */

static int io_n = 0, io_pend = 0;
static int io_corte = 0, io_prox = 0;
static unsigned io_vbl = 0;
static uint8_t io_jx[N_IO_JAN], io_jy[N_IO_JAN];
static int16_t io_jq[N_IO_JAN];  /* em que quadro cada janela abriu */

/* Um olho: duas curvas de palpebra e a iris. Desenhado em codigo - no video
   ele e traco vermelho sobre preto, sem preenchimento, e nao vale a pena
   gastar arte com isso. */
static void io_olho(uint8_t *d, int x, int y, int w, int h)
{
    int cx = x + w / 2, cy = y + h / 2;
    int rx = w / 3, ry = h / 4;
    if (rx < 3 || ry < 2) return;
    for (int i = -rx; i <= rx; i++) {
        int dy = (ry * (rx * rx - i * i)) / (rx * rx);
        pxb(d, cx + i, cy - dy, IO_OLHO);
        pxb(d, cx + i, cy + dy, IO_OLHO);
    }
    int ir = ry * 3 / 4;
    for (int j = -ir; j <= ir; j++)
        for (int i = -ir; i <= ir; i++)
            if (i * i + j * j <= ir * ir) pxb(d, cx + i, cy + j, IO_OLHO);
    /* dois cilios, so para nao parecer um alvo */
    for (int k = 0; k < 4; k++) {
        pxb(d, cx - rx + k, cy - ry / 2 - k, IO_OLHO);
        pxb(d, cx + rx - k, cy - ry / 2 - k, IO_OLHO);
    }
}

/* Uma janela: moldura, barra de titulo, e dentro o olho ou o texto. */
static void io_janela(uint8_t *d, int i, int com_texto)
{
    int x = io_jx[i], y = io_jy[i];
    fill_b(d, x, y, IO_JW, IO_JH, IO_PRETO);
    for (int k = 0; k < IO_JW; k++) {
        pxb(d, x + k, y, IO_BORDA);
        pxb(d, x + k, y + IO_JH - 1, IO_BORDA);
    }
    for (int k = 0; k < IO_JH; k++) {
        pxb(d, x, y + k, IO_BORDA);
        pxb(d, x + IO_JW - 1, y + k, IO_BORDA);
    }
    fill_b(d, x + 1, y + 1, IO_JW - 2, 9, IO_TIT);
    if (!com_texto) {
        io_olho(d, x + 3, y + 12, IO_JW - 6, IO_JH - 16);
        return;
    }
    const char *m = io_jan[i % N_IO_JAN];
    int n = 0;
    while (m[n]) n++;
    int ini = 0, lin = 0;
    while (ini < n && lin < (IO_JH - 16) / 10) {
        int fim = ini + IO_JCOLS;
        if (fim >= n) fim = n;
        else {
            int q = fim;
            while (q > ini && m[q] != ' ') q--;
            if (q > ini) fim = q;
        }
        text_n(d, x + 4, y + 13 + lin * 10, m + ini, fim - ini, IO_TXT);
        ini = fim;
        while (ini < n && m[ini] == ' ') ini++;
        lin++;
    }
}

/* O pop-up do `WristcutView`. No jogo ele mostra o ANTEBRACO dela e o jogador
   arrasta para cortar; aqui, como no `Scenario_horror_day3_day_AfterSine`, os
   botoes estao ESCONDIDOS e quem corta e o proprio jogo - cinco vezes, com o
   intervalo encurtando. */
#define IO_WX  36
#define IO_WY  40
#define IO_WW 184
#define IO_WH 112
static void io_pulso(uint8_t *d)
{
    fill_b(d, IO_WX, IO_WY, IO_WW, IO_WH, IO_DLG);
    for (int k = 0; k < IO_WW; k++) {
        pxb(d, IO_WX + k, IO_WY, IO_DLGT);
        pxb(d, IO_WX + k, IO_WY + IO_WH - 1, IO_DLGT);
    }
    for (int k = 0; k < IO_WH; k++) {
        pxb(d, IO_WX, IO_WY + k, IO_DLGT);
        pxb(d, IO_WX + IO_WW - 1, IO_WY + k, IO_DLGT);
    }
    fill_b(d, IO_WX + 1, IO_WY + 1, IO_WW - 2, 11, IO_TIT);
    text_b(d, IO_WX + 5, IO_WY + 3, "Self-Destruct", IO_BORDA);
    fill_b(d, IO_WX + 6, IO_WY + 16, IO_WW - 12, IO_WH - 24, IO_PRETO);

    // O antebraco fica EM PE, como no original: a barra do jogo varre em Y
    // (DOAnchorPosY) e o corte e cravado na altura em que ela estava, entao o
    // braco so faz sentido deitado ao longo desse eixo.
    int cx = IO_WX + IO_WW / 2;
    int topo = IO_WY + 20, base = IO_WY + IO_WH - 26;
    for (int y = topo; y <= base; y++) {
        int f = ((y - topo) * 256) / (base - topo);   /* 0 no pulso */
        int meia = 9 + (f * 7) / 256;                 /* engrossa para o cotovelo */
        for (int i = -meia; i <= meia; i++) pxb(d, cx + i, y, IO_PELE);
    }
    // A mao fica DENTRO da caixa preta: antes ela subia acima do topo e
    // vazava por cima da barra de titulo da janela.
    int miolo = IO_WY + 16;
    for (int j = -10; j <= 10; j++)
        for (int i = -11; i <= 11; i++) {
            int py = topo - 4 + j;
            if (py <= miolo + 1) continue;
            if (i * i * 2 + j * j * 3 < 320) pxb(d, cx + i, py, IO_PELE);
        }

    // Os cortes ficam ONDE a barra estava quando cada um caiu - nao em
    // posicoes fixas. O io_cut_y guarda a altura de cada um.
    for (int c = 0; c < io_corte && c < IO_NCUT; c++) {
        int y = io_cut_y[c];
        int f = ((y - topo) * 256) / (base - topo);
        int meia = 9 + (f * 7) / 256;
        for (int i = -meia + 1; i <= meia - 1; i++) {
            pxb(d, cx + i, y, IO_OLHO);
            pxb(d, cx + i, y + 1, IO_OLHO);
        }
        for (int k = 0; k < 5 + c * 2; k++)           /* o escorrido */
            pxb(d, cx + meia - 2, y + 2 + k, IO_OLHO);
    }

    // A barra que varre: 3 s para descer e 3 s para subir, linear e em laco.
    if (io_barra >= 0) {
        int by = topo + ((base - topo) * io_barra) / 255;
        for (int i = -20; i <= 20; i++) pxb(d, cx + i, by, IO_BORDA);
        pxb(d, cx - 21, by - 1, IO_BORDA); pxb(d, cx - 21, by + 1, IO_BORDA);
        pxb(d, cx + 21, by - 1, IO_BORDA); pxb(d, cx + 21, by + 1, IO_BORDA);
    }

    // O contador do original conta PARA TRAS, no lugar do rotulo do botao.
    {
        char nb[8];
        int falta = IO_NCUT - io_corte;
        itoa2(falta < 0 ? 0 : falta, nb);
        text_b(d, IO_WX + IO_WW - 30, IO_WY + IO_WH - 16, nb, IO_DLGT);
    }
}

/* Quebra `m` em linhas de ate `cols` caracteres. Com `d` nulo ela so CONTA as
   linhas, sem desenhar - e assim que a janela de lista descobre quantos itens
   cabem antes de comecar a pintar. */
static int io_quebra(uint8_t *d, int x, int y, const char *m, int cols,
                     int maxlin, uint8_t cor)
{
    int n = 0;
    while (m[n]) n++;
    int ini = 0, lin = 0;
    while (ini < n && lin < maxlin) {
        int fim = ini + cols;
        if (fim >= n) fim = n;
        else {
            int q = fim;
            while (q > ini && m[q] != ' ') q--;
            if (q > ini) fim = q;
        }
        if (d) text_n(d, x, y + lin * 10, m + ini, fim - ini, cor);
        ini = fim;
        while (ini < n && m[ini] == ' ') ini++;
        lin++;
    }
    return lin ? lin : 1;
}

/* Uma janela com uma lista que cresce. As duas telas que faltavam sao a mesma
   coisa por baixo - uma lista de textos que vai enchendo - e a unica diferenca
   e o forum trazer o autor em cima de cada post. Os itens entram por baixo e a
   janela rola sozinha, mostrando sempre os mais novos. */
static void io_lista_janela(uint8_t *d, const char *titulo,
                            const char *const *tab, int n, int quantos,
                            int x, int y, int w, int alt, int maxlin, int autor)
{
    if (quantos > n) quantos = n;
    fill_b(d, x, y, w, alt, IO_DLG);
    for (int k = 0; k < w; k++) {
        pxb(d, x + k, y, IO_DLGT); pxb(d, x + k, y + alt - 1, IO_DLGT);
    }
    for (int k = 0; k < alt; k++) {
        pxb(d, x, y + k, IO_DLGT); pxb(d, x + w - 1, y + k, IO_DLGT);
    }
    fill_b(d, x + 1, y + 1, w - 2, 11, IO_TIT);
    text_b(d, x + 5, y + 3, titulo, IO_BORDA);
    botao_x(d, x + w - 14, y + 2, IO_BORDA);
    if (quantos <= 0) return;

    int cols = (w - 10) / FONT_W;
    int topo = y + 15, fundo = y + alt - 4;
    int cab = autor ? 10 : 0;          /* a linha do autor, no forum */

    /* de tras para frente, ate encher a janela */
    int prim = quantos, usado = 0;
    while (prim > 0) {
        int h = cab + io_quebra(0, 0, 0, tab[prim - 1], cols, maxlin, 0) * 10 + 6;
        if (usado + h > fundo - topo && prim < quantos) break;
        usado += h;
        prim--;
        if (usado >= fundo - topo) break;
    }

    int yy = topo;
    for (int i = prim; i < quantos; i++) {
        int lin;
        if (autor) {
            char nb[8];
            itoa2(i + 1, nb);
            text_b(d, x + 5, yy, nb, IO_DLGT);
            text_b(d, x + 22, yy, "Anonymous", IO_TIT);
            lin = io_quebra(d, x + 5, yy + cab, tab[i], cols, maxlin, IO_DLGT);
        } else {
            lin = io_quebra(d, x + 5, yy, tab[i], cols, maxlin, IO_DLGT);
        }
        yy += cab + lin * 10 + 6;
        if (yy < fundo - 2)
            for (int k = 0; k < w - 20; k++) pxb(d, x + 10 + k, yy - 3, IO_TIT);
    }
}

/* As formas que flutuam na mesa preta do dia 28. No original sao contornos
   coloridos - aneis, elipses e curvas em ciano, magenta, verde e amarelo -
   espalhados sobre o preto, junto com o "DIE". Nao estao no codigo que da para
   ler, so no video; e sao olhos e bocas estilizados, desenhados a linha. */
static void io_forma(uint8_t *d, int cx, int cy, int rx, int ry, uint8_t c)
{
    // elipse em contorno, por passos de angulo - barato e sem tabela de seno
    int n = (rx + ry) * 3;
    if (n < 24) n = 24;
    for (int i = 0; i < n; i++) {
        // aproximacao poligonal: o passo anda pelo perimetro
        int q = (i * 4) / n;             /* quadrante */
        int t = (i * 4) % n;             /* posicao dentro dele */
        int a = (t * 256) / n;           /* 0..255 dentro do quadrante */
        // um quarto de elipse por interpolacao de x e y pela raiz
        int u = 256 - a;
        int px = (rx * u * u) / 65536, py = (ry * a * a) / 65536;
        int dx = rx - px, dy = ry - py;
        int x = (q == 0 || q == 3) ? cx + dx : cx - dx;
        int y = (q < 2) ? cy - dy : cy + dy;
        pxb(d, x, y, c);
        pxb(d, x + 1, y, c);
    }
}

static void io_formas(uint8_t *d)
{
    // Posicoes fixas: sorteadas uma vez e congeladas, para a tela nao ferver.
    static const uint8_t FX[10] = { 96, 148, 210, 118, 178, 236, 88, 160, 224, 130 };
    static const uint8_t FY[10] = { 30,  58,  40,  96, 118,  84, 148, 160, 132,  26 };
    static const uint8_t FR[10] = { 14,   9,  18,  11,  16,   8, 12,  10,  15,   7 };
    static const uint8_t FC[10] = { IO_BORDA, IO_TXT, IO_F_VD, IO_F_AM, IO_BORDA,
                                    IO_TXT, IO_F_VD, IO_F_AM, IO_TXT, IO_BORDA };
    for (int i = 0; i < 10; i++) {
        int rx = FR[i], ry = (i & 1) ? FR[i] / 2 + 2 : FR[i];
        io_forma(d, FX[i], FY[i], rx, ry, FC[i]);
        // os pares ganham a pupila: o contorno de dentro faz virar OLHO
        if ((i & 3) == 0) io_forma(d, FX[i], FY[i], rx / 3 + 1, ry / 3 + 1, FC[i]);
    }
}

/* A chuva de "DIE" pela mesa (AppType.Die). Posicoes fixas, tiradas de uma
   sequencia propria - nao podem dancar de um quadro para o outro. */
static void io_chuva(uint8_t *d, int quantos)
{
    unsigned s1 = 0x9E3779B9u;
    for (int i = 0; i < quantos; i++) {
        s1 = s1 * 1664525u + 1013904223u;
        int x = (int)((s1 >> 16) % 232);
        s1 = s1 * 1664525u + 1013904223u;
        int y = 4 + (int)((s1 >> 16) % 168);
        text_b(d, x, y, "DIE", IO_DIE);
    }
}

/* O dialogo do dia 27: a palavra, e DOIS botoes que os dois dizem "OK". */
#define IO_DX  48
#define IO_DY  62
#define IO_DW 160
#define IO_DH  68
static void io_dialogo(uint8_t *d)
{
    fill_b(d, IO_DX, IO_DY, IO_DW, IO_DH, IO_DLG);
    for (int k = 0; k < IO_DW; k++) {
        pxb(d, IO_DX + k, IO_DY, IO_DLGT);
        pxb(d, IO_DX + k, IO_DY + IO_DH - 1, IO_DLGT);
    }
    for (int k = 0; k < IO_DH; k++) {
        pxb(d, IO_DX, IO_DY + k, IO_DLGT);
        pxb(d, IO_DX + IO_DW - 1, IO_DY + k, IO_DLGT);
    }
    text_b(d, IO_DX + IO_DW / 2 - 9, IO_DY + 20, "DIE", IO_DLGT);
    for (int b = 0; b < 2; b++) {
        int bx = IO_DX + 16 + b * 74, by = IO_DY + IO_DH - 22;
        fill_b(d, bx, by, 58, 14, IO_DLG);
        for (int k = 0; k < 58; k++) {
            pxb(d, bx + k, by, IO_DLGT); pxb(d, bx + k, by + 13, IO_DLGT);
        }
        for (int k = 0; k < 14; k++) {
            pxb(d, bx, by + k, IO_DLGT); pxb(d, bx + 57, by + k, IO_DLGT);
        }
        text_b(d, bx + 23, by + 4, "OK", IO_DLGT);
    }
}

/* Um frasco de remedio do surto, e o mesmo esvaziado. */
static void io_frasco(uint8_t *d, int x, int y, int doses)
{
    fill_b(d, x, y, 34, 26, IO_DLG);
    for (int k = 0; k < 34; k++) { pxb(d, x+k, y, IO_DLGT); pxb(d, x+k, y+25, IO_DLGT); }
    for (int k = 0; k < 26; k++) { pxb(d, x, y+k, IO_DLGT); pxb(d, x+33, y+k, IO_DLGT); }
    for (int i = 0; i < 4; i++) {
        if (i < doses) continue;              /* ja tomada */
        int cx = x + 7 + (i % 2) * 14, cy = y + 7 + (i / 2) * 10;
        for (int j = -3; j <= 3; j++)
            for (int k = -4; k <= 4; k++)
                if (k*k + j*j*2 <= 16) pxb(d, cx + k, cy + j, IO_OLHO);
    }
}

/* As cores da cena, diretas.
 *
 * Por um tempo o port inverteu a PALETA INTEIRA do fim do dia 27 em diante,
 * imitando o EffectType.Invert do original. Numa tela indexada isso custa nada
 * - sao 256 entradas, nao 49152 pixels -, mas o resultado nao e o do jogo: la
 * a mesa continua rosa e ela aparece com as cores dela, enquanto aqui o final
 * inteiro virava negativo. Removido. Se algum dia voltar, volta medido contra
 * o video, e nao pelo nome do shader. */
static uint16_t io_cor(int r, int g, int b)
{
    return ARGB16(1, r, g, b);
}

static void io_pal(void)
{
    pal_bottom[IO_PRETO] = io_cor(0, 0, 0);
    pal_bottom[IO_BORDA] = io_cor(24, 26, 31);
    pal_bottom[IO_TIT]   = io_cor(13, 14, 24);
    pal_bottom[IO_TXT]   = io_cor(31, 12, 22);
    pal_bottom[IO_OLHO]  = io_cor(28, 2, 4);
    pal_bottom[IO_DIE]   = io_cor(14, 2, 2);
    pal_bottom[IO_DLG]   = io_cor(28, 28, 27);
    pal_bottom[IO_DLGT]  = io_cor(3, 2, 5);
    pal_bottom[IO_PELE]  = io_cor(31, 25, 23);
    pal_bottom[IO_FUNDO] = io_cor(0, 0, 0);
    pal_bottom[IO_F_VD]  = io_cor(6, 31, 14);
    pal_bottom[IO_F_AM]  = io_cor(31, 30, 6);
    dt_pal = pal_bottom;
    dmaCopy(kk(pal_bottom), BG_PALETTE_SUB, 256 * 2);
    io_esc_k = -1;                 /* a paleta mudou: a tabela escura tambem */
}

/* Cada cor da paleta de baixo escurecida a k/16, trocada pela cor mais proxima
   que JA existe na paleta. E assim que os atalhos ficam apagados sobre a mesa
   preta sem a camada de veu - ela escureceria tambem o que passa por cima. */
static void io_escuro_lut(int k)
{
    if (io_esc_k == k) return;
    for (int i = 0; i < 256; i++) {
        uint16_t c = pal_bottom[i];
        int r = (c & 31) * k / 16, g = ((c >> 5) & 31) * k / 16,
            b = ((c >> 10) & 31) * k / 16;
        int melhor = IO_FUNDO, md = 1 << 30;
        for (int j = 1; j < 256; j++) {       /* o 0 e o fundo do hardware */
            uint16_t e = pal_bottom[j];
            int dr = (e & 31) - r, dg = ((e >> 5) & 31) - g,
                db = ((e >> 10) & 31) - b;
            int d = dr * dr + dg * dg + db * db;
            if (d < md) { md = d; melhor = j; }
        }
        io_esc[i] = (uint8_t)melhor;
    }
    io_esc_k = k;
}

/* O fundo dos poemas: uma REDE - nos ligados por linhas -, e nao um ceu
   estrelado. E o que se ve no video, e e a imagem certa para a cena. */
#define IO_NNO 26
static void io_rede(uint8_t *d, int t)
{
    clear_b(d, IO_PRETO);
    // Um campo de nos com PROFUNDIDADE, vindo na direcao de quem olha. No
    // original o fundo do poema nao esta parado: ele se aproxima devagar e no
    // fim toma a tela. Cada no tem um z que diminui com o tempo e volta ao
    // fundo quando passa; a projecao e a divisao de sempre.
    static const uint8_t SX[IO_NNO] = {
        18, 210, 96, 144, 60, 236, 12, 178, 120, 42, 200, 84, 156, 30,
        222, 108, 66, 190, 138, 24, 246, 72, 168, 102, 54, 216 };
    static const uint8_t SY[IO_NNO] = {
        30, 150, 66, 126, 96, 42, 174, 108, 18, 138, 84, 162, 54, 114,
        24, 144, 72, 36, 156, 90, 120, 48, 132, 168, 60, 102 };
    static const uint8_t SZ[IO_NNO] = {
        10, 34, 58, 82, 106, 130, 22, 46, 70, 94, 118, 16, 40, 64,
        88, 112, 28, 52, 76, 100, 124, 34, 58, 82, 106, 130 };
    int px[IO_NNO], py[IO_NNO], pz[IO_NNO];
    for (int i = 0; i < IO_NNO; i++) {
        int z = SZ[i] * 2 - (t / 3) % 288;
        while (z < 16) z += 288;                 /* volta para o fundo */
        pz[i] = z;
        px[i] = 128 + ((SX[i] - 128) * 160) / z;
        py[i] = 96 + ((SY[i] - 96) * 160) / z;
    }
    // as linhas ligam os que estao perto NA TELA, entao a malha se abre junto
    for (int i = 0; i < IO_NNO; i++) {
        if (px[i] < -60 || px[i] > 316) continue;
        for (int j = i + 1; j < IO_NNO; j++) {
            int dx = px[j] - px[i], dy = py[j] - py[i];
            if (dx * dx + dy * dy > 5000) continue;
            int n = (dx < 0 ? -dx : dx) + (dy < 0 ? -dy : dy);
            if (n < 2) continue;
            for (int k = 0; k <= n; k += 2)
                pxb(d, px[i] + dx * k / n, py[i] + dy * k / n, IO_TIT);
        }
    }
    for (int i = 0; i < IO_NNO; i++) {
        int r = pz[i] < 60 ? 3 : (pz[i] < 140 ? 2 : 1);   /* perto = maior */
        for (int j = -r; j <= r; j++)
            for (int k = -r; k <= r; k++)
                if (j * j + k * k <= r * r + 1)
                    pxb(d, px[i] + k, py[i] + j, IO_BORDA);
    }
}

/* Um poema, escrito linha a linha sobre a rede. */
static void io_escreve(uint8_t *d, const char *m, int quantos)
{
    int n = 0;
    while (m[n]) n++;
    if (quantos > n) quantos = n;
    int ini = 0, lin = 0;
    while (ini < n && lin < 14) {
        int fim = ini + 40;
        if (fim >= n) fim = n;
        else {
            int q = fim;
            while (q > ini && m[q] != ' ') q--;
            if (q > ini) fim = q;
        }
        int ate = fim;
        if (ate > quantos) ate = quantos;
        if (ate > ini)
            text_n(d, 8, 22 + lin * 11, m + ini, ate - ini, IO_BORDA);
        if (fim >= quantos) break;
        ini = fim;
        while (ini < n && m[ini] == ' ') ini++;
        lin++;
    }
}

/* Espelha a tela de baixo na vertical - o panel.localScale.y = -1 do dia 29.
   Serve tanto para a mesa quanto para a conversa, entao vive sozinha. */
static void io_vira_tela(void)
{
    for (int y = 0; y < 96; y++) {
        uint8_t *a = dt_buf + y * 256, *b = dt_buf + (191 - y) * 256;
        for (int x = 0; x < 256; x++) {
            uint8_t t = a[x]; a[x] = b[x]; b[x] = t;
        }
    }
    dt_pend = 1;
}

/* A caixa do `AppType.Hakkyo`. O texto e o do jogo, e os dois botoes fazem a
   mesma coisa - no original o `_submitButton` e o `_dismissButton` chamam o
   mesmo `OnSubmit`. */
#define IO_HX  62
#define IO_HY  66
#define IO_HW 132
#define IO_HH  62
static void io_hakdialogo(uint8_t *d)
{
    fill_b(d, IO_HX, IO_HY, IO_HW, IO_HH, IO_DLG);
    for (int k = 0; k < IO_HW; k++) {
        pxb(d, IO_HX + k, IO_HY, IO_DLGT);
        pxb(d, IO_HX + k, IO_HY + IO_HH - 1, IO_DLGT);
    }
    for (int k = 0; k < IO_HH; k++) {
        pxb(d, IO_HX, IO_HY + k, IO_DLGT);
        pxb(d, IO_HX + IO_HW - 1, IO_HY + k, IO_DLGT);
    }
    fill_b(d, IO_HX + 1, IO_HY + 1, IO_HW - 2, 11, IO_TIT);
    text_b(d, IO_HX + IO_HW / 2 - 15, IO_HY + 22, "Gjhf.", IO_DLGT);
    static const char *const BT[2] = { "OK", "Cancel" };
    for (int b = 0; b < 2; b++) {
        int bx = IO_HX + 8 + b * 60, by = IO_HY + IO_HH - 20;
        fill_b(d, bx, by, 56, 14, IO_DLG);
        for (int k = 0; k < 56; k++) {
            pxb(d, bx + k, by, IO_DLGT); pxb(d, bx + k, by + 13, IO_DLGT);
        }
        for (int k = 0; k < 14; k++) {
            pxb(d, bx, by + k, IO_DLGT); pxb(d, bx + 55, by + k, IO_DLGT);
        }
        int w = 0;
        for (const char *p = BT[b]; *p; p++) w += FONT_W;
        text_b(d, bx + (56 - w) / 2, by + 4, BT[b], IO_DLGT);
    }
}

/* A tela ESCORRENDO. Do giro do dia 28 em diante o original sangra o conteudo
   para baixo em riscos verticais, como tinta correndo pela parede - e e isso,
   mais que a inclinacao, que faz a mesa parecer derretendo.

   Cada risco procura de cima para baixo a primeira cor que nao e o fundo e a
   arrasta. Assim ele escorre do que ESTIVER na tela, sem precisar saber o que
   e - serve para a chuva de DIE, para a barra de tarefas e para as janelas. */
static void io_pinga(uint8_t *d, int t)
{
    static const uint8_t COL[24] = {
        6, 19, 27, 38, 51, 63, 74, 88, 97, 110, 121, 133,
        142, 155, 166, 178, 187, 199, 208, 219, 228, 237, 246, 252 };
    static const uint8_t COMP[24] = {
        14, 31, 9, 22, 40, 17, 27, 11, 35, 20, 44, 13,
        25, 38, 16, 29, 47, 12, 21, 33, 18, 26, 41, 15 };
    for (int i = 0; i < 24; i++) {
        int x = COL[i];
        int lim = COMP[i] + (t / 8) % 18;          /* cresce devagar */
        if (lim > 58) lim = 58;
        // de onde pinga: a primeira cor viva da coluna, de cima para baixo
        int y0 = -1;
        uint8_t c = 0;
        for (int y = 14; y < TASKBAR_Y - 4; y++) {
            uint8_t v = d[y * 256 + x];
            if (v != IO_FUNDO && v != IO_PRETO) { y0 = y; c = v; break; }
        }
        if (y0 < 0) continue;
        for (int k = 1; k <= lim; k++) {
            int y = y0 + k;
            if (y >= TASKBAR_Y) break;
            // afina no fim: um a cada dois pixels nos ultimos tercos
            if (k > lim * 2 / 3 && (k & 1)) continue;
            pxb(d, x, y, c);
        }
    }
}

/* O giro de 2,6 graus do `hakkyoRotationObjectTr`. Inclinar - deslocar cada
   linha um pouco mais que a de cima - da a mesma leitura que girar e custa uma
   passada pelo buffer, que e o que cabe num DS. */
static void io_inclina(uint8_t *d)
{
    static uint8_t lin[256];
    for (int y = 0; y < 192; y++) {
        int dx = ((y - 96) * io_giro) / 2200;
        if (!dx) continue;
        uint8_t *r = d + y * 256;
        memcpy(lin, r, 256);
        for (int x = 0; x < 256; x++) {
            int o = x - dx;
            r[x] = (o >= 0 && o < 256) ? lin[o] : IO_FUNDO;
        }
    }
}

/* Um dos cinco posts do fim do dia 28. No original e um `AddTweet` seguido de
   um `shootTweetAll()` - cada post entra sozinho e a linha do tempo anda. */
static void io_posta(int n)
{
    // Os cinco posts do dia 28 saem em rajada (um shootTweetAll a cada
    // Constants.SLOW) e EMPILHAM: na linha do tempo, uma coluna so
    // atravessando as duas telas, como no Healthy e no Nerdy Girl. Antes cada
    // um tomava uma tela inteira e o anterior sumia.
    if (!tl_on) tl_abre(kowai_post, 0, 256, 0);
    ng_lista(n + 1);
}

/* A transmissao final (`AppType.LiveDark`). Uma janela escura, sem comentario
   nenhum - ninguem esta assistindo. O titulo e a frase de fecho vem CIFRADOS em
   ROT13, e o jogo nao os decifra: quem le, le cifrado. E a ultima coisa na tela
   antes do cartao. */
static void io_dark(uint8_t *d, int fase, int linha)
{
    clear_b(d, IO_FUNDO);
    fill_b(d, 6, 14, 244, 164, IO_PRETO);
    for (int k = 0; k < 244; k++) {
        pxb(d, 6 + k, 14, IO_DLGT); pxb(d, 6 + k, 177, IO_DLGT);
    }
    for (int k = 0; k < 164; k++) {
        pxb(d, 6, 14 + k, IO_DLGT); pxb(d, 249, 14 + k, IO_DLGT);
    }
    // o ponto de "no ar", piscando
    if ((fase / 30) & 1)
        for (int j = -3; j <= 3; j++)
            for (int k = -3; k <= 3; k++)
                if (j * j + k * k <= 9) pxb(d, 20 + k, 28 + j, IO_OLHO);
    text_b(d, 32, 24, "LIVE", IO_OLHO);
    // O titulo vem CIFRADO da tabela do jogo, e o jogo nao o decifra.
    io_quebra(d, 16, 42, io_dk_tit, 38, 2, IO_TXT);
    // e a fala corrente, embaixo, como a legenda de qualquer transmissao
    if (linha >= 0 && linha < N_IO_CHOU)
        io_quebra(d, 16, 98, io_chou[linha], 38, 4, IO_BORDA);
}

/* Poe o retrato funerario na tela de cima. E a UNICA coisa do final que para
   para carregar: 50 KB lidos do cartao na hora, para nao ficarem em RAM o jogo
   inteiro por causa de trinta segundos. */
static void io_retrato(void)
{
    if (!iei_img(mt_buf, pal_iei)) {
        // Sem o arquivo a cena continua: preto no lugar da imagem.
        memset(mt_buf, 0, 256 * 192);
        for (int i = 0; i < 256; i++) pal_iei[i] = ARGB16(1, 0, 0, 0);
    }
    // Sem kk(): a imagem da transmissao NAO entra na inversao do dia 27 - no
    // original ela aparece com as cores dela, que e o ponto de ser um retrato.
    dmaCopy(pal_iei, BG_PALETTE, 256 * 2);
    mt_pend = 1;
}

/* O YamiNoise no fim de cada poema: blocos de ruido colorido nas bordas,
   sorteados de novo a cada quadro. */
static uint16_t pal_poema[256];
static void io_ruido(uint8_t *d)
{
    static const uint8_t COR[5] = { IO_F_VD, IO_F_AM, IO_OLHO, IO_TXT, IO_TIT };
    for (int lado = 0; lado < 2; lado++) {
        int x0 = lado ? 256 - 36 : 0;
        for (int y = 0; y < 192; y += 4)
            for (int x = x0; x < x0 + 36; x += 6)
                if ((rand() & 3) == 0) fill_b(d, x, y, 6, 4, COR[rand() % 5]);
    }
}

/* --- as pastas zip do fim de partida (ngov3.EndingOmake) ----------------- */
#define OM_ZIPS  30
#define OM_TODAS ((1u << OM_ZIPS) - 1)
#define OM_MAX   16               /* miniaturas de uma pasta (o jogo: 13..14) */
#define OM_CX 176                 /* o Continue */
#define OM_CY 172
#define OM_CW 76
#define OM_CH 16
static FILE *om_f = NULL;
static int om_n = 0, om_tw = 48, om_th = 36;
static long om_off_mini = 0, om_off_full = 0;
static uint16_t pal_om[256], pal_omf[256];
static uint8_t *om_ic = NULL;              /* 3 x 32x32: zip, aberta, aberta vazia */
static uint8_t *om_pasta = NULL;           /* a pasta de cada fanart */
static char *om_tit = NULL;                /* 23 bytes por fanart: o @ do artista */
static uint8_t *om_mini = NULL;            /* as miniaturas da pasta aberta */
static int om_lista[OM_MAX], om_nl = 0, om_vistas = 0;
static int om_zip = 0;                     /* a pasta aberta agora; 0 = escolhendo */
static int om_sel = -1;                    /* a fanart que esta em cima */
static int om_nova = 0;                    /* abriu uma nesta partida */
static unsigned om_vbl = 0;
static int om_modo = 0;                    /* 0 fim de partida, 1 My Pictures */
static int om_fonte = 0;                   /* 0 as fanarts (zip), 1 as fotos de cena */
static int om_nz(void) { return om_fonte ? N_FOTO_PASTAS : OM_ZIPS; }
static int om_aberta(int z) { return om_fonte ? 1 : (int)((om_zips >> z) & 1); }
/* A imagem que vai para a tela: a foto de cena nao vista e a NoImagePicture,
   que o fotos.dat guarda logo depois das outras (indice N_FOTO). */
static int om_img(int i) { return (om_fonte && !ft_viu(i)) ? N_FOTO : i; }
static int om_volta = 0;                   /* de onde o My Pictures foi aberto */
#define OM_BX 4                            /* o Back */
#define OM_BW 60
static int om_espera = 0;                  /* os 1,4 s depois do clique no GAME OVER */

static int om_continue(void) { return !om_modo && (om_nova || om_zips == OM_TODAS); }

static void om_blit(uint8_t *d, int x, int y, const uint8_t *s, int w, int h)
{
    for (int r = 0; r < h; r++) memcpy(d + (y + r) * 256 + x, s + r * w, w);
}

/* A tela de cima: a fanart escolhida, com o @ do artista; ou o convite. */
static void om_cima(void)
{
    uint8_t *d = mt_buf;
    if (om_sel < 0 || !om_f) {
        memset(d, 0, 256 * 192);
        memset(pal_omf, 0, sizeof pal_omf);
        pal_omf[0] = pal_bottom[C_PANELBG];    /* o fundo da janela de baixo */
        pal_omf[253] = pal_bottom[C_TEXT];
        pal_omf[252] = pal_bottom[C_SEL];
        const char *cv = om_modo ? "Choose a folder." : "Choose a zip to unzip.";
        int cn = 0; while (cv[cn]) cn++;
        text_b(d, 128 - cn * FONT_W / 2, 80, cv, 253);
        char b[16];
        int n = 0;
        int tot = om_fonte ? N_FOTO : OM_ZIPS;
        if (om_fonte) { for (int j = 0; j < N_FOTO; j++) n += ft_viu(j); }
        else for (int z = 0; z < OM_ZIPS; z++) if (om_zips & (1u << z)) n++;
        utoa_r((unsigned)n, b);
        int k = 0; while (b[k]) k++;
        b[k++] = '/';
        utoa_r((unsigned)tot, b + k);
        text_b(d, 128 - k * FONT_W / 2, 96, b, 252);
    } else {
        int i = om_img(om_lista[om_sel]);
        fseek(om_f, om_off_full + (long)i * (512 + 256 * 192), SEEK_SET);
        fread(pal_omf, 2, 256, om_f);
        fread(d, 1, 256 * 192, om_f);
        pal_omf[0] = pal_bottom[C_PANELBG];    /* as sobras da fanart em pe */
    }
    mt_pal = pal_omf;
    mt_pend = 1;
}

/* A janela de baixo: as 30 pastas, ou a pasta aberta. */
static void om_desenha(void)
{
    uint8_t *d = dt_buf;
    fill_b(d, 0, 0, 256, 192, C_PANELBG);
    fill_b(d, 0, 0, 256, 12, C_PANEL);
    for (int i = 0; i < 256; i++) { pxb(d, i, 12, C_PANELED); pxb(d, i, 191, C_PANELED); }
    char tit[24] = "Fan Art";
    if (om_modo) memcpy(tit, "My Pictures", 12);
    if (om_zip) {
        char nb[8];
        utoa_r((unsigned)om_zip, nb);
        int k = om_modo ? 11 : 7; tit[k++] = ' '; tit[k++] = '-'; tit[k++] = ' ';
        for (int j = 0; nb[j]; j++) tit[k++] = nb[j];
        tit[k++] = '.'; tit[k++] = 'z'; tit[k++] = 'i'; tit[k++] = 'p'; tit[k] = 0;
        if (om_fonte) {                   /* "New Folder N" no jogo */
            k = 11; tit[k++] = ' '; tit[k++] = '-'; tit[k++] = ' ';
            const char *fd = "Folder ";
            for (int j = 0; fd[j]; j++) tit[k++] = fd[j];
            for (int j = 0; nb[j]; j++) tit[k++] = nb[j];
            tit[k] = 0;
        }
    }
    text_b(d, 4, 2, tit, C_TEXT);
    if (om_zip && om_sel >= 0) {
        // o Title da fanart (o @ do artista), ao lado do nome da pasta
        int w = 0; while (tit[w]) w++;
        const char *tt = om_tit + om_lista[om_sel] * 23;
        if (om_img(om_lista[om_sel]) == N_FOTO) tt = "???";   /* ainda nao vista */
        int n = 0; while (n < 22 && tt[n]) n++;
        text_b(d, 4 + w * FONT_W, 2, " - ", C_TEXT);
        text_n(d, 4 + (w + 3) * FONT_W, 2, tt, n, C_SEL);
    }
    if (!om_zip) {
        for (int z = 0; z < om_nz(); z++) {
            int x = 4 + (z % 6) * 42, y = 16 + (z / 6) * 31;
            int aberta = om_aberta(z);
            // no fim de partida a aberta ja foi (vazia); no My Pictures e ela
            // que se abre (a pasta com a foto), e a fechada fica trancada
            int ico = aberta ? (om_modo ? 1 : 2) : 0;
            if (om_ic) om_blit(d, x + 5, y, om_ic + ico * 1024, 32, 32);
            char nb[4];
            utoa_r((unsigned)(z + 1), nb);
            // o numero numa etiqueta no canto, fora do ziper
            int n = nb[1] ? 2 : 1, ew = n * FONT_W + 3;
            fill_b(d, x + 38 - ew, y + 20, ew, 10, C_PANEL);
            text_b(d, x + 39 - ew + 1, y + 21, nb,
                   (aberta != om_modo) ? C_PANELED : C_TEXT);
        }
        if (!om_modo && !om_continue()) text_b(d, 6, OM_CY + 4, "Choose a zip.", C_TEXT);
    } else {
        for (int k = 0; k < om_vistas; k++) {
            int x = 5 + (k % 5) * 50, y = 18 + (k / 5) * 40;
            om_blit(d, x, y, om_mini + k * om_tw * om_th, om_tw, om_th);
            if (k == om_sel) {
                for (int i = -1; i <= om_tw; i++) { pxb(d, x + i, y - 1, C_SEL); pxb(d, x + i, y + om_th, C_SEL); }
                for (int i = -1; i <= om_th; i++) { pxb(d, x - 1, y + i, C_SEL); pxb(d, x + om_tw, y + i, C_SEL); }
            }
        }
        if (om_nl == 0) text_b(d, 8, 40, "(empty)", C_PANELED);
    }
    if (om_modo) {
        // o X da janela, e o Back com uma pasta aberta
        botao_x(d, 243, 1, C_TEXT);
        if (!om_zip) {
            const char *bt = om_fonte ? "Fan Art >" : "< Photos";
            fill_b(d, OM_CX, OM_CY, OM_CW, OM_CH, C_PANEL);
            for (int i = 0; i < OM_CW; i++) { pxb(d, OM_CX + i, OM_CY, C_SEL); pxb(d, OM_CX + i, OM_CY + OM_CH - 1, C_SEL); }
            for (int i = 0; i < OM_CH; i++) { pxb(d, OM_CX, OM_CY + i, C_SEL); pxb(d, OM_CX + OM_CW - 1, OM_CY + i, C_SEL); }
            int n = 0; while (bt[n]) n++;
            text_b(d, OM_CX + (OM_CW - n * FONT_W) / 2, OM_CY + 4, bt, C_TEXT);
        }
        if (om_zip) {
            fill_b(d, OM_BX, OM_CY, OM_BW, OM_CH, C_PANEL);
            for (int i = 0; i < OM_BW; i++) { pxb(d, OM_BX + i, OM_CY, C_SEL); pxb(d, OM_BX + i, OM_CY + OM_CH - 1, C_SEL); }
            for (int i = 0; i < OM_CH; i++) { pxb(d, OM_BX, OM_CY + i, C_SEL); pxb(d, OM_BX + OM_BW - 1, OM_CY + i, C_SEL); }
            text_b(d, OM_BX + (OM_BW - 4 * FONT_W) / 2, OM_CY + 4, "Back", C_TEXT);
        }
    }
    if (om_continue() && (!om_zip || om_vistas >= om_nl)) {
        fill_b(d, OM_CX, OM_CY, OM_CW, OM_CH, C_PANEL);
        for (int i = 0; i < OM_CW; i++) { pxb(d, OM_CX + i, OM_CY, C_SEL); pxb(d, OM_CX + i, OM_CY + OM_CH - 1, C_SEL); }
        for (int i = 0; i < OM_CH; i++) { pxb(d, OM_CX, OM_CY + i, C_SEL); pxb(d, OM_CX + OM_CW - 1, OM_CY + i, C_SEL); }
        text_b(d, OM_CX + (OM_CW - 8 * FONT_W) / 2, OM_CY + 4, "Continue", C_TEXT);
    }
    dt_pal = pal_om;
    dt_pend = 1;
}

static void om_fecha(void)
{
    if (om_f) { fclose(om_f); om_f = NULL; }
    free(om_ic); om_ic = NULL;
    free(om_pasta); om_pasta = NULL;
    free(om_tit); om_tit = NULL;
    free(om_mini); om_mini = NULL;
}

/* Fecha o My Pictures: a tela de onde ele foi aberto, e a webcam volta. */
static void ad_pos_fim(void);
static void om_sai(void)
{
    om_fecha();
    om_modo = 0;
    om_fonte = 0;
    if (om_volta == ST_ADIEU) { ad_pos_fim(); return; }
    state = ST_DESKTOP; t = 0;
    set_top_pal(ame_anims[anim_i].pal);
    anim_k = -1;
    dt_pal = pal_bottom;
    dmaCopy(kk(pal_bottom), BG_PALETTE_SUB, 256 * 2);
    dirty = 1;
}

static void om_comeca(void);
static void om_mypics(void)
{
    om_volta = state;
    om_modo = 1;
    om_fonte = 1;                         /* as fotos de cena primeiro */
    om_comeca();
}

static void om_comeca(void)
{
    om_zip = 0; om_sel = -1; om_nova = 0; om_nl = om_vistas = 0;
    // EndingManager: checkAllZipUnlocked() ? "BiosToLoad" : "ChooseZip"
    if (!om_modo && om_zips == OM_TODAS) { state = ST_BIOS; t = 0; return; }
    if (!om_modo) om_fonte = 0;           /* no fim de partida, so as zips */
    om_f = fs_mount() ? fopen(om_fonte ? "fotos.dat" : "fanart.dat", "rb") : NULL;
    uint8_t h[12];
    if (!om_f || fread(h, 1, 12, om_f) != 12 || memcmp(h, "FANA", 4)) {
        if (om_f) { fclose(om_f); om_f = NULL; }
        if (om_modo) { om_modo = 0; sfx(SND_UI_ERROR); return; }
        state = ST_BIOS; t = 0;           /* sem as fanarts: o de antes */
        return;
    }
    om_n = h[4] | (h[5] << 8);
    om_tw = h[6] | (h[7] << 8);
    om_th = h[8] | (h[9] << 8);
    fread(pal_om, 2, 256, om_f);
    pal_om[0] = pal_bottom[C_PANELBG];
    for (int i = 240; i < 256; i++) pal_om[i] = pal_bottom[i];   /* a interface */
    om_ic = (uint8_t *)malloc(3 * 1024);
    om_pasta = (uint8_t *)malloc(om_n ? om_n : 1);
    om_tit = (char *)malloc(om_n ? om_n * 23 : 1);
    om_mini = (uint8_t *)malloc(OM_MAX * om_tw * om_th);
    if (!om_ic || !om_pasta || !om_tit || !om_mini) { om_fecha(); state = ST_BIOS; t = 0; return; }
    fread(om_ic, 1, 3 * 1024, om_f);
    for (int i = 0; i < om_n; i++) {
        uint8_t r[24];
        fread(r, 1, 24, om_f);
        om_pasta[i] = r[0];
        memcpy(om_tit + i * 23, r + 1, 23);
        om_tit[i * 23 + 22] = 0;
    }
    om_off_mini = 12 + 512 + 3 * 1024 + (long)om_n * 24;
    om_off_full = om_off_mini + (long)om_n * om_tw * om_th;
    state = ST_OMAKE; t = 0;
    setBrightness(3, 0);
    bgHide(2);
    om_cima();
    om_desenha();
}

static void om_tick(void)
{
    if (om_modo && om_zip && om_vistas < om_nl) {
        // My Pictures: a pasta ja aberta mostra tudo de uma vez
        while (om_vistas < om_nl) {
            fseek(om_f, om_off_mini + (long)om_img(om_lista[om_vistas]) * om_tw * om_th, SEEK_SET);
            fread(om_mini + om_vistas * om_tw * om_th, 1, om_tw * om_th, om_f);
            om_vistas++;
        }
        om_desenha();
        return;
    }
    // as fanarts da pasta entram uma a uma (UniTask.Delay(120) + SE_tweet_load)
    if (!om_zip || om_vistas >= om_nl) return;
    if ((int)(vbl_count - om_vbl) < 7) return;
    om_vbl = vbl_count;
    fseek(om_f, om_off_mini + (long)om_lista[om_vistas] * om_tw * om_th, SEEK_SET);
    fread(om_mini + om_vistas * om_tw * om_th, 1, om_tw * om_th, om_f);
    om_sel = om_vistas++;
    sfx(SND_TWEET_LOAD);                  /* SE_tweet_load */
    om_cima();
    om_desenha();
}

static void om_sai(void);
static void om_input(int k)
{
    int cont = om_continue() && (!om_zip || om_vistas >= om_nl);
    touchPosition tp = { 0 };
    if (k & KEY_TOUCH) touchRead(&tp);
    if (om_modo) {
        int toque = (k & KEY_TOUCH) != 0;
        if ((toque && tp.px >= 236 && tp.py < 13) || ((k & KEY_B) && !om_zip)) {
            sfx(SND_UI_CANCEL);           /* o X: fecha a janela */
            om_sai();
            return;
        }
        if (om_zip && (((k & KEY_B)) || (toque && tp.px >= OM_BX && tp.px < OM_BX + OM_BW &&
                                         tp.py >= OM_CY && tp.py < OM_CY + OM_CH))) {
            sfx(SND_UI_CANCEL);           /* ReturnToChooseFile */
            om_zip = 0; om_sel = -1; om_nl = om_vistas = 0;
            om_cima();
            om_desenha();
            return;
        }
        if (!toque) return;
        if (!om_zip && tp.px >= OM_CX && tp.px < OM_CX + OM_CW &&
            tp.py >= OM_CY && tp.py < OM_CY + OM_CH) {
            // fotos de cena <-> fanarts
            sfx(SND_UI_SELECT);
            om_fecha();
            om_fonte ^= 1;
            om_comeca();
            return;
        }
        if (!om_zip) {
            for (int z = 0; z < om_nz(); z++) {
                int x = 4 + (z % 6) * 42, y = 16 + (z / 6) * 31;
                if (tp.px < x || tp.px >= x + 42 || tp.py < y || tp.py >= y + 31) continue;
                if (!om_aberta(z)) return;   /* trancada */
                sfx(SND_UI_SELECT);                  /* SE_piporo */
                om_zip = z + 1;
                om_nl = om_vistas = 0;
                for (int i = 0; i < om_n && om_nl < OM_MAX; i++)
                    if (om_pasta[i] == om_zip) om_lista[om_nl++] = i;
                om_sel = om_nl ? 0 : -1;
                om_tick();
                om_cima();
                return;
            }
            return;
        }
        for (int j = 0; j < om_vistas; j++) {
            int x = 5 + (j % 5) * 50, y = 18 + (j / 5) * 40;
            if (tp.px >= x && tp.px < x + om_tw && tp.py >= y && tp.py < y + om_th) {
                if (j != om_sel) { om_sel = j; sfx(SND_UI_CLICK); om_cima(); om_desenha(); }
                return;
            }
        }
        return;
    }
    if (cont && ((k & KEY_A) || ((k & KEY_TOUCH) && tp.px >= OM_CX && tp.px < OM_CX + OM_CW &&
                                  tp.py >= OM_CY && tp.py < OM_CY + OM_CH))) {
        // Continue: SceneManager.LoadScene("BiosToLoad")
        sfx(SND_UI_CONFIRM);
        om_fecha();
        state = ST_BIOS; t = 0;
        return;
    }
    if (!(k & KEY_TOUCH)) return;
    if (!om_zip) {
        for (int z = 0; z < OM_ZIPS; z++) {
            int x = 4 + (z % 6) * 42, y = 16 + (z / 6) * 31;
            if (tp.px < x || tp.px >= x + 42 || tp.py < y || tp.py >= y + 31) continue;
            if ((om_zips >> z) & 1) return;      /* ja aberta: nao responde */
            sfx(SND_UI_SELECT);                  /* SE_piporo */
            om_zip = z + 1;
            om_nl = om_vistas = 0;
            for (int i = 0; i < om_n && om_nl < OM_MAX; i++)
                if (om_pasta[i] == om_zip) om_lista[om_nl++] = i;
            om_zips |= 1u << z;                  /* Settings.OpenZip */
            om_nova = 1;
            sav_salva();
            om_vbl = vbl_count;
            om_desenha();
            return;
        }
        return;
    }
    for (int j = 0; j < om_vistas; j++) {
        int x = 5 + (j % 5) * 50, y = 18 + (j / 5) * 40;
        if (tp.px >= x && tp.px < x + om_tw && tp.py >= y && tp.py < y + om_th) {
            if (j != om_sel) { om_sel = j; sfx(SND_UI_CLICK); om_cima(); om_desenha(); }
            return;
        }
    }
}

/* --- Ending_Megaten ------------------------------------------------------ */
#define MG_LETRA 7                /* 0,12 s por letra */
static int mg_on = 0, mg_fase = 0, mg_n = 0;
static unsigned mg_vbl = 0;
static void ev2_para(void);

static void mg_comeca(void)
{
    fim_atual = FIM_MEGATEN; fim_dlg = 0;
    n_toast = 0; rot_atalhos = 0;             /* SetShortcutState(false) */
    ev_on = 0; ev_opc = -1; ev_pend = -1; jn_resv = 0;
    ev2_para();
    anim_forca(ANIM_CRAZY);                   /* stream_ame_craziness */
    mg_on = 1; mg_fase = 0; mg_n = 0; mg_vbl = vbl_count;
    state = ST_DESKTOP; t = 0; dirty = 1;
}

static void mg_tick(void)
{
    if (!mg_on) return;
    int dv = (int)(vbl_count - mg_vbl);
    if (mg_fase == 0) {                       /* MIDDLE */
        if (dv < 132) return;
        // GetWindowFromApp(Webcam).Maximize(): a tela de cima ampliada
        mg_fase = 1; mg_vbl = vbl_count;
        bz_zoom = 1; bz_af = 0; bz_ak = -1;
        set_top_pal(ame_anims[anim_i].pal);
        bz_tela();
        return;
    }
    if (mg_fase == 1) {                       /* MIDDLE, maximizada */
        bz_tela();
        if (dv < 132) return;
        // CleanAll e o Poem: a tela toda e dele
        mg_fase = 2; mg_vbl = vbl_count;
        bz_zoom = 0;
        setBrightness(1, -16);
        io_pal();
        state = ST_MEGATEN; t = 0;
        return;
    }
    const char *m = ev2_txt[EV2_TXT_MEGA_POEMA];
    int n = 0;
    while (m[n]) n++;
    if (mg_fase == 2) {                       /* o poema */
        int q = (dv - 24) / MG_LETRA;         /* 0,4 s de fade antes da letra */
        if (q < 0) q = 0;
        if (q > n) q = n;
        io_rede(dt_buf, dv);
        io_escreve(dt_buf, m, q);
        memcpy(pal_poema, pal_bottom, 256 * 2);
        int ruido = dv - 24 - n * MG_LETRA;
        if (ruido >= 0) {                     /* o YamiNoise sobe e fica 1,8 s */
            pal_poema[IO_PRETO] = ARGB16(1, 1, 3, 8);
            pal_poema[IO_TIT]   = ARGB16(1, 4, 24, 31);
            pal_poema[IO_BORDA] = ARGB16(1, 20, 31, 31);
            io_ruido(dt_buf);
        }
        if (dv < 24) setBrightness(2, -16 + 16 * dv / 24);
        else if (dv == 24) setBrightness(2, 0);
        dt_pend = 1; dt_pal = pal_poema;
        if (ruido >= 120) { mg_fase = 3; mg_vbl = vbl_count; }
        return;
    }
    if (mg_fase == 3) {                       /* CleanPoem: 1,4 s */
        io_rede(dt_buf, dv + 1000);
        io_escreve(dt_buf, m, n);
        dt_pend = 1; dt_pal = pal_poema;
        setBrightness(2, -16 * (dv > 84 ? 84 : dv) / 84);
        if (dv < 84) return;
        mg_fase = 4; mg_vbl = vbl_count;
        state = ST_JINE; t = 0;
        jn_pal_load();
        dmaCopy(kk(pal_jn), BG_PALETTE_SUB, 256 * 2);
        setBrightness(2, 0);
        jn_add(0, JK_SEP, 0, 0, 0);
        jn_scroll = 0;
        draw_jine();
        return;
    }
    if (mg_fase == 4) {                       /* 30x o grito, 30 ms cada */
        if (mg_n < 30) {
            if (dv < 2) return;
            mg_vbl = vbl_count;
            jn_add(0, JK_EV2, EV2_TXT_MEGA_JINE, 0, 0);
            sfx(SND_JINE_RECEIVE);
            mg_n++;
            jn_scroll = 0;
            draw_jine();
            return;
        }
        if (dv < 60) return;
        // SceneManager.LoadScene("BiosToLoad"): o jogo recomeca
        mg_on = 0;
        setBrightness(3, 0);
        bgm_stop();
        state = ST_BIOS; t = 0;
    }
}

/* O clarao: um quadro so, uma mancha branca no canto de cima (28:29,5). */
static void io_clarao(uint8_t *d)
{
    for (int y = 0; y < 50; y++)
        for (int x = 0; x < 64; x++) {
            int dx = x - 14, dy = y - 8, q = dx * dx + dy * dy;
            if (q < 22 * 22 || (q < 34 * 34 && ((x + y) & 1)))
                pxb(d, x, y, IO_DLG);
        }
}
#define IO_POEMA_HOLD  120       /* YamiNoise: 0,2 s de subida + 1,8 s */
#define IO_POEMA2_HOLD 147       /* o do HELP ME ate o cartao: 2,45 s */
#define IO_CLARAO       96       /* 1,6 s depois de a rede voltar */

/* Redesenha a mesa do jeito que a fase pede. */
static void io_desenha(void)
{
    if (io_fase == IOF_POEMA) {
        const char *m = io_poema[io_pnum];
        int n = 0;
        while (m[n]) n++;
        int tt = (int)(vbl_count - io_vbl);
        int ruido = tt - n * 6 - 6;              /* 0,2 s de subida */
        if (io_pnum == 1 && ruido < 0) {
            // HELP ME sobre a mesa escura, a 40% (a janela quase transparente)
            int f = io_fase;
            io_fase = IOF_D28G; io_desenha(); io_fase = f;
            for (int i = 0; i < 256; i++) {
                uint16_t c = pal_bottom[i];
                pal_poema[i] = (uint16_t)(0x8000
                    | ((((c >> 10) & 31) * 2 / 5) << 10)
                    | ((((c >> 5) & 31) * 2 / 5) << 5) | ((c & 31) * 2 / 5));
            }
            pal_poema[IO_BORDA] = pal_bottom[IO_BORDA];
            text_n(dt_buf, 8, 100, m, io_pch, IO_BORDA);
            dt_pend = 1; dt_pal = pal_poema;
            return;
        }
        io_rede(dt_buf, tt);
        if (io_pnum == 0) io_escreve(dt_buf, m, io_pch);
        memcpy(pal_poema, pal_bottom, 256 * 2);
        if (ruido >= 0) {
            // a rede acende em ciano
            pal_poema[IO_PRETO] = ARGB16(1, 1, 3, 8);
            pal_poema[IO_TIT]   = ARGB16(1, 4, 24, 31);
            pal_poema[IO_BORDA] = ARGB16(1, 20, 31, 31);
            io_ruido(dt_buf);
            if (io_pnum == 1 && ruido == IO_CLARAO) io_clarao(dt_buf);
        }
        dt_pend = 1; dt_pal = pal_poema;
        return;
    }
    if (io_fase == IOF_DARK) {
        io_dark(dt_buf, (int)(vbl_count - io_vbl), io_chou_i);
        dt_pend = 1; dt_pal = pal_bottom;
        return;
    }
    if (io_fase >= IOF_D25J && io_fase <= IOF_D27F) {
        // Dias 25 e 26: a mesa ainda e a mesa. Nada de chuva de DIE nem de
        // janelas-olho - isso so comeca no 27.
        draw_desktop();
        if (io_fase == IOF_D25E || io_fase == IOF_D26E)
            io_lista_janela(dt_buf, "Vanity Search", io_ego, N_IO_EGO,
                            io_lista, 4, 10, 248, 162, 3, 0);
        if (io_fase == IOF_D26F) {
            // A busca fica aberta atras; o forum abre por cima dela. Primeiro
            // o fio de antes da transmissao, depois o de depois - que e onde
            // eles descobrem quem ela e.
            io_lista_janela(dt_buf, "Vanity Search", io_ego, N_IO_EGO,
                            N_IO_EGO, 4, 10, 248, 162, 3, 0);
            if (io_lista <= N_IO_FD26A)
                io_lista_janela(dt_buf, "/st/ kangel thread", io_fd26a,
                                N_IO_FD26A, io_lista, 14, 26, 228, 140, 3, 1);
            else
                io_lista_janela(dt_buf, "/st/ who is she", io_fd26b,
                                N_IO_FD26B, io_lista - N_IO_FD26A,
                                14, 26, 228, 140, 3, 1);
        }
        if (io_fase == IOF_D27F) {
            // Tres janelas empilhadas, uma abrindo depois da outra. Os posts
            // do dia 27 sao longos, entao cada janela mostra um por vez.
            if (io_lista > 0)
                io_lista_janela(dt_buf, "/st/", io_fd27a, N_IO_FD27A,
                                io_lista, 2, 8, 168, 100, 6, 1);
            if (io_lista > N_IO_FD27A)
                io_lista_janela(dt_buf, "/st/", io_fd27b, N_IO_FD27B,
                                io_lista - N_IO_FD27A, 86, 36, 168, 100, 6, 1);
            if (io_lista > N_IO_FD27A + N_IO_FD27B)
                io_lista_janela(dt_buf, "/st/", io_fd27c, N_IO_FD27C,
                                io_lista - N_IO_FD27A - N_IO_FD27B,
                                44, 68, 168, 100, 6, 1);
        }
        dt_pend = 1; dt_pal = pal_bottom;
        return;
    }
    if (io_fase == IOF_PULSO || io_fase == IOF_INVERTE) {
        // MainPanel.color = (1,0,0): a mesa inteira fica VERMELHA durante o
        // corte, e assim segue ate a transformacao - nada a devolve antes.
        draw_desktop();
        for (int y = 0; y < TASKBAR_Y; y++)
            for (int x = 0; x < 256; x++)
                dt_buf[y * 256 + x] = IO_OLHO;
    } else if (io_preto >= 2) {
        // Dia 28: o MainPanel fica preto e a barra de tarefas continua. O preto
        // vale para a mesa INTEIRA: no original os atalhos ficam soltos sobre
        // ele, sem papel de parede atras. Sobrevive so o que nao e o papel de
        // parede limpo - a arte dos icones e o que foi escrito por cima dela,
        // rotulos e "!".
        //
        // MEDIDO no video: antes de a coluna acender eles quase somem; acesa,
        // cor cheia; depois do clique, meia-luz e o nome de sempre.
        draw_desktop();
        int k = io_hakkyo ? 16 : (io_preto == 2 ? 5 : 10);
        if (k < 16) io_escuro_lut(k);
        for (int y = 0; y < TASKBAR_Y; y++)
            for (int x = 0; x < 256; x++) {
                int p = y * 256 + x;
                if (x < COL_W + 2 && dt_buf[p] != bottom_clean[p]) {
                    if (k < 16) dt_buf[p] = io_esc[dt_buf[p]];
                    continue;
                }
                dt_buf[p] = IO_FUNDO;
            }
    } else if (!io_preto) {
        draw_desktop();               /* a mesa, por baixo de tudo */
    } else {
        // MainPanel.color = preto. Com a mesa apagada, redesenhar a area de
        // trabalho inteira so para pinta-la por cima e trabalho jogado fora -
        // e nas fases que redesenham a cada poucos quadros isso e caro.
        clear_b(dt_buf, IO_FUNDO);
    }
    if (io_preto) io_formas(dt_buf);   /* por baixo do DIE, como no original */
    // A chuva de DIE tambem sai com o CleanAll: nos remedios, no corte e no
    // vermelho ate a transformacao, o original nao tem nenhuma.
    if (io_fase != IOF_FRASCOS && io_fase != IOF_PULSO && io_fase != IOF_INVERTE)
        io_chuva(dt_buf, IO_NDIE);
    // As janelas do dia 27 vao ate a inversao: o dia 28 abre com um DieOut()
    // e um CloseApp(), e a mesa dele esta LIMPA - so o preto e a chuva de DIE.
    // Scenario_horror_day3_day_AfterSine abre com um CleanAll(): dos remedios
    // em diante nao sobra janela nenhuma - so os frascos, e depois o vermelho
    // com a webcam e o Self-Destruct (conferido no video).
    if (io_fase == IOF_OLHOS || io_fase == IOF_DIALOGO) {
        int lim = (io_fase == IOF_OLHOS) ? io_n : N_IO_JAN;
        for (int i = 0; i < lim; i++) {
            int idade = (int)(vbl_count - io_vbl) - io_jq[i];
            io_janela(dt_buf, i, io_fase > IOF_OLHOS || idade >= IO_VIRA);
        }
    }
    if (io_fase == IOF_DIALOGO) io_dialogo(dt_buf);
    if (io_fase == IOF_FRASCOS) {
        for (int i = 0; i < io_n && i < IO_NFRASCO; i++) {
            if (i >= io_ffecha) continue;          /* esta ja fechou */
            io_frasco(dt_buf, io_fx[i], io_fy[i], io_fdose[i]);
        }
    }
    if (io_fase == IOF_PULSO) io_pulso(dt_buf);
    if (io_hakdlg) io_hakdialogo(dt_buf);
    if (io_giro) {
        io_pinga(dt_buf, (int)(vbl_count - io_vbl));
        io_inclina(dt_buf);            /* por ultimo: entorta tudo junto */
    }
    dt_pend = 1;
    dt_pal = pal_bottom;
}

/* A musica de cada transmissao do fim, posta quando a transformacao acaba
   (startCast / StartScenario). As dos dias 25 e 26 ficam com a do DIA: o jogo
   nao tem musica de live - o instrumental de Internet Overdose que o
   enter_live poe nao e tocado por nenhum codigo do original. Deixado ali, ele
   ainda seguia tocando depois da live, ate o corte do dia 27 (visto pela
   sonda de som). */
/* A transformacao se pula com um toque (DelaySkippable do
   Action_HaishinStart) - menos a do dia 28 do INTERNET OVERDOSE: o
   Scenario_horror_day4_day_hakkyoed a espera com UniTask.Delay, 16 s cheios. */
static int bank_pulavel(void)
{
    if (io_on && io_fase == IOF_H28) return 0;
#if IO_SOM_SONDA
    if (io_on) return 0;   /* teste: os toques do roteiro nao a cortam */
#endif
    return 1;
}

/* Os posts do fim na linha do tempo: os `n` primeiros da lista, o ultimo no
   topo. */
static void io_tl(const uint16_t *lista, int n)
{
    if (!tl_on) {
        tl_abre(lista, 0, 256, 0);
        tw_visto = 1; tw_drag = 0; tw_page = 0; tw_out = 0;
        state = ST_TWEET; t = 0;
    }
    ng_lista(n);
}

/* De volta ao JINE: a conversa embaixo e a webcam em cima, cada uma com a sua
   paleta (a linha do tempo tinha trocado as duas). */
static void io_tl_jine(void)
{
    tl_on = 0; tl_rep_post = -1;
    state = ST_JINE; t = 0;
    jn_pal_load();
    dmaCopy(kk(pal_jn), BG_PALETTE_SUB, 256 * 2);
    set_top_pal(ame_anims[anim_i].pal);
    anim_k = -1;
    jn_scroll = 0;
    draw_jine();
}


static void io_pre_live(void)
{
    // O horror a 0,13 entra com a live DIE, antes de o enter_live subir as
    // paletas dela.
    // A do dia 26 tambem: o Scenario_horror_day2_day liga o AnmakuWeight(0.3)
    // antes do HaishinStart, e MEDIDO no video (21:13-21:29) o tom e o mesmo
    // da DIE - o corpo da janela da (248,216,239) nas duas.
    if (io_on && (io_fase == IOF_H27 || io_fase == IOF_H26)) io_tinta = 1;
    // A agua do dia 28 mora na camada da legenda: sai ANTES do enter_live,
    // que a limpa e mostra para a live. Depois disso o io_agua_liga(0) a
    // esconderia.
    if (io_on && io_fase == IOF_H28 && agua_viva) io_agua_liga(0);
}

static void io_live_musica(void)
{
    if (!io_on) return;
    if (io_fase == IOF_H25 || io_fase == IOF_H26) {
        bgm_desktop();
    } else if (io_fase == IOF_H27) {
        // A estatica, e o som do corte acaba AQUI: medido no video, a
        // transformacao ainda sai arrastada e sem graves, a estatica nao.
        bgm_warp = 0; bgm_band = 0;
        bgm_outra("bgm_zara.raw");         /* BGM_zarazaranoise_lv2 */
    } else if (io_fase == IOF_H28) {
        bgm_outra("bgm_horrorb.raw");      /* BGM_horrornoise_B */
        som_reset(); bgm_band = 0;         /* medido: a live sai limpa */
    }
}

/* O ShaderAudioFader, animado: o tipo, a subida (de p0 a p1 em `dur` quadros,
   InExpo aproximado por t^5), uma espera, e a descida do ResetShaderCalmly
   (linear ate 0 em 16 s). Pesos em 1/1000. */
#define SOM_OD    1
#define SOM_CRAZY 2
#define SOM_PSY   3
#define SOM_WRIST 4                          /* o ramo WristCut */
#define SOM_CALMO 960                        /* 16 s */
static int som_tipo = 0, som_p0 = 0, som_p1 = 0, som_dur = 0, som_espera = 0;
static unsigned som_vbl = 0;

static void som_efeito(int tipo, int p0, int p1, int dur, int espera)
{
    som_tipo = tipo; som_p0 = p0; som_p1 = p1;
    som_dur = dur; som_espera = espera;
    som_vbl = vbl_count;
}

/* ResetShader: tudo de volta ao neutro, na hora. */
static int som_w = 0;                        /* o peso agora, para a sonda */
static void som_reset(void)
{
    if (som_tipo) audio_fx(256, 256, 0, 0, 0, 256, 0, 0);
    som_tipo = 0; som_w = 0;
    bgm_band_q = 0;                              /* a do Magic Paper: Q 5 */
}

static void som_tick(void)
{
    if (!som_tipo) return;
    int tt = (int)(vbl_count - som_vbl), w;
    if (tt < som_dur) {
        int f = (tt * 1000) / som_dur;               /* 0..1000 */
        int e = f;                                   /* t^5, em 1/1000 */
        for (int i = 0; i < 4; i++) e = (e * f) / 1000;
        w = som_p0 + ((som_p1 - som_p0) * e) / 1000;
    } else if (tt < som_dur + som_espera) {
        w = som_p1;
    } else {
        int c = tt - som_dur - som_espera;
        if (c >= SOM_CALMO) { som_reset(); return; }
        w = som_p1 - (som_p1 * c) / SOM_CALMO;
    }
    som_w = w;
    switch (som_tipo) {
    case SOM_OD:
        audio_fx(256 + (512 * w) / 1000, 256, 0,
                 800 + (100 * w) / 1000, 179 - (85 * w) / 1000,
                 256 - (256 * w) / 1000, (256 * w) / 1000, 0);
        break;
    case SOM_CRAZY:
        audio_fx(256 + (26 * w) / 1000, 256 + (512 * w) / 1000, (64 * w) / 1000,
                 150 - (10 * w) / 1000, 154,
                 256 - (256 * w) / 1000, (256 * w) / 1000, 10 + (5000 * w) / 1000);
        break;
    case SOM_WRIST:
        // Master_Pitch 1-0,9w, PS_Pitch 1+w, Dist w/2, eco 150-10w a 0,6,
        // passa-alta 10+3000w
        audio_fx(256 - (230 * w) / 1000, 256 + (256 * w) / 1000, (128 * w) / 1000,
                 150 - (10 * w) / 1000, 154,
                 256 - (256 * w) / 1000, (256 * w) / 1000, 10 + (3000 * w) / 1000);
        break;
    case SOM_PSY:
        audio_fx(256 + (256 * w) / 1000, 256 + (512 * w) / 1000, 0,
                 0, 0, 256, 0, 0);
        bgm_band_q = w >= 750 ? 2 : (w >= 250 ? 1 : 0);   /* Q 5 + 2w */
        break;
    }
}

/* O cartao "DAY N" dentro do final (timePassingToNextMorning). A cena ja
   esta na fase do dia novo; o cartao so a segura enquanto roda, e o io_tick
   espera. `jine` diz para onde voltar: a conversa ou a mesa. */
static int io_card_on = 0, io_card_jine = 0;
static void io_cartao(int dia, int jine)
{
    tl_from = dia - 1; tl_to = dia;
    io_card_on = 1; io_card_jine = jine;
    if (agua_viva) io_agua_liga(0);          /* volta sozinha depois */
    // A tela de baixo apaga no primeiro quadro do cartao; uma copia pendente
    // da cena (desenhada logo antes) chegaria DEPOIS e a traria de volta.
    dt_pend = 0; jn_pend = 0; tw_pend = 0;
    state = ST_TIMELINE; t = 0;
    dmaCopy(kk(pal_tl), BG_PALETTE, 256 * 2);
}

static void io_cartao_fim(void)
{
    io_card_on = 0;
    io_vbl = vbl_count; io_jvbl = vbl_count;
    set_top_pal(ame_anims[anim_i].pal);
    anim_k = -1;                             /* a webcam volta a tela de cima */
    if (io_card_jine) {
        state = ST_JINE; t = 0;
        jn_pal_load();
        dmaCopy(kk(pal_jn), BG_PALETTE_SUB, 256 * 2);
        jn_scroll = 0;
        draw_jine();
    } else {
        state = ST_IO; t = 0;
        io_pal();
        io_desenha();
    }
}

/* Acabada uma transmissao, a cena segue. A do dia 25 leva ao dia 26; a do 26
   volta ao forum para o fio de depois (Scenario_horror_day2_Afterhaisin), e
   la ela abre com o vomito - PlayAnim("stream_ame_vomiting1"), disparo unico. */
static void io_pos_live(void)
{
    io_tinta = 0;                /* o fim da live zera os efeitos (ResetShader) */
    som_reset();
    clear_b(band_gfx, 0);        /* a faixa da legenda, que o end_live apagaria */
    bgHide(2);
    if (io_fase == IOF_H26) {
        io_fase = IOF_D26F; io_lista = N_IO_FD26A; io_d26_ult = 0;
        anim_forca(ANIM_VOMIT); io_volta = ame_anims[ANIM_VOMIT].len;
    } else if (io_fase == IOF_H27) {
        // Dia 28: MainPanel.color = preto, e a campainha comeca (o tique a
        // toca no primeiro quadro, depois do cartao).
        io_fase = IOF_D28;
        io_preto = 2;              /* preto, mas com a coluna a mostra */
        anim_forca(anim_i);        /* a live pintou a tela de cima: repinta */
    } else if (io_fase == IOF_H28) {
        // Scenario_horror_day4_Afterhaisin: os dois poemas.
        io_fase = IOF_POEMA; io_pnum = 0; io_pch = 0;
        io_sangue = 1;
        anim_forca(anim_i);        /* paleta e repinte da webcam, com o sangue */
    } else {
        io_fase = IOF_D26E; io_lista = 12;
        anim_set(ANIM_CRAZY);
    }
    io_vbl = vbl_count;
    state = ST_IO; t = 0;
    io_pal();
    io_desenha();
    if (io_fase == IOF_D26E) io_cartao(26, 0);
    else if (io_fase == IOF_D28) io_cartao(28, 0);
}

static void io_comeca(void)
{
    io_on = 1; io_fase = IOF_D25J; io_n = 0; io_corte = 0; io_prox = 0;
    io_barra = -1;
    io_lista = 0; io_fala = 0; io_opc = -1; io_jvbl = vbl_count;
    io_preto = 0; io_flip = 0;
    io_hakkyo = 0; io_hakdlg = 0; io_hakfeito = 0; io_giro = 0;
    io_sangue = 0; io_chou_i = -1; io_agua = 0; io_volta = 0;
    if (agua_viva) io_agua_liga(0);   /* um final interrompido nao deixa agua */
    io_tinta = 0;
    io_d26_ult = 0; io_h26_feito = 0; io_remedio = 0;
    io_d25_parte = 0; io_toque = 0; tl_rep_post = -1; tl_rep_vis = 0;
    io_card_on = 0;
    som_reset();
    io_vbl = vbl_count;
    rot_atalhos = 0;                  /* SetShortcutState(false) */
    // As posicoes das janelas, sorteadas uma vez. O setRandomPosition do jogo
    // e por janela, e elas se sobrepoem de proposito.
    for (int i = 0; i < N_IO_JAN; i++) {
        io_jx[i] = (uint8_t)(rand() % (256 - IO_JW));
        io_jy[i] = (uint8_t)(12 + rand() % (176 - IO_JH));
        io_jq[i] = 0;
    }
    // A tela de cima estava com a regua de virada de dia; ela volta a ser ela -
    // e com o rosto do surto, que e o que ela usa do dia 25 ao 29.
    anim_set(ANIM_CRAZY);
    anim_tick();
    io_pal();
    // O dia 25 comeca com ela FALANDO - a busca so vem depois.
    state = ST_JINE; t = 0;
    jn_add(0, JK_SEP, 0, 0, 0);
    jn_pal_load();
    dmaCopy(kk(pal_jn), BG_PALETTE_SUB, 256 * 2);
    jn_scroll = 0;
    draw_jine();
}

/* --- o corte e o surto (Status_Stress1/2) ---------------------------------- */
static int sr_antes = 0, sr_corte = 0, sr_surto = 0;   /* beforeWristCut, isWristCut, isHakkyo */
static int sr_pend = 0;          /* 1 o corte, 2 o surto, 3/4 a live da noite */
static int sr_on = 0, sr_fase = 0, sr_f = 0, sr_live = 0;
static unsigned sr_vbl = 0;
static int sr_vermelho = 0;      /* MainPanel.color = vermelho, ate a live */
static int sr_torto = 0;         /* a mesa a 2,6 graus: 0..100 */
static int sr_n = 0, sr_barra = 0;
static uint8_t sr_cut_y[3];
static uint16_t sr_guarda[12];
static int sr_guardou = 0;
static int sr_dr_fx = 0;
static uint16_t pal_sr[256];
static int sr_rosto(void) { return sr_on || sr_vermelho || sr_torto; }
static int sr_ocupado(void) { return sr_on || (sr_pend && sr_pend <= 2); }
#define SR_NCUT 3                /* WristcutModel.FetchCutCount */
#define SRA_FALA   1             /* as quatro mensagens */
#define SRA_PULSO  2             /* a janela Self-Destruct */
#define SRA_ACAO   3             /* os tres cortes feitos: a acao */
#define SRB_ESPERA 4             /* MIDDLE antes do GoCrazy */
#define SRB_POSTOU 5             /* voltou do post: as mensagens */
#define SR_NOITE   6             /* travado, esperando a noite */
#define SRB_GLITCH 7             /* o GoCrazy no ar (ST_SURTO) */
#define SR_BOTAO_X (IO_WX + IO_WW - 46)
#define SR_BOTAO_Y (IO_WY + IO_WH - 19)

// As cores da janela do corte moram nos indices do INTERNET OVERDOSE, que fora
// dele sao de outras coisas: guardadas antes, devolvidas depois.
static void sr_cores(int liga)
{
    static const uint8_t IDX[12] = { IO_PRETO, IO_BORDA, IO_TIT, IO_TXT, IO_OLHO,
                                     IO_DIE, IO_DLG, IO_DLGT, IO_PELE, IO_FUNDO,
                                     IO_F_VD, IO_F_AM };
    if (liga && !sr_guardou) {
        for (int i = 0; i < 12; i++) sr_guarda[i] = pal_bottom[IDX[i]];
        sr_guardou = 1;
        io_pal();
    } else if (!liga && sr_guardou) {
        for (int i = 0; i < 12; i++) pal_bottom[IDX[i]] = sr_guarda[i];
        sr_guardou = 0;
        dt_pal = pal_bottom;
        dmaCopy(kk(pal_bottom), BG_PALETTE_SUB, 256 * 2);
    }
}

// A janela Self-Destruct do jogador: a do dia 27 (io_pulso), mas com os tres
// cortes do WristcutModel e o botao que o original mostra.
static void sr_pulso(uint8_t *d)
{
    fill_b(d, IO_WX, IO_WY, IO_WW, IO_WH, IO_DLG);
    for (int k = 0; k < IO_WW; k++) {
        pxb(d, IO_WX + k, IO_WY, IO_DLGT);
        pxb(d, IO_WX + k, IO_WY + IO_WH - 1, IO_DLGT);
    }
    for (int k = 0; k < IO_WH; k++) {
        pxb(d, IO_WX, IO_WY + k, IO_DLGT);
        pxb(d, IO_WX + IO_WW - 1, IO_WY + k, IO_DLGT);
    }
    fill_b(d, IO_WX + 1, IO_WY + 1, IO_WW - 2, 11, IO_TIT);
    text_b(d, IO_WX + 5, IO_WY + 3, "Self-Destruct", IO_BORDA);
    fill_b(d, IO_WX + 6, IO_WY + 16, IO_WW - 58, IO_WH - 24, IO_PRETO);
    int cx = IO_WX + 6 + (IO_WW - 58) / 2;
    int topo = IO_WY + 20, base = IO_WY + IO_WH - 12;
    for (int y = topo; y <= base; y++) {
        int f = ((y - topo) * 256) / (base - topo);
        int meia = 9 + (f * 7) / 256;
        for (int i = -meia; i <= meia; i++) pxb(d, cx + i, y, IO_PELE);
    }
    for (int j = -10; j <= 10; j++)
        for (int i = -11; i <= 11; i++) {
            int py = topo - 4 + j;
            if (py <= IO_WY + 17) continue;
            if (i * i * 2 + j * j * 3 < 320) pxb(d, cx + i, py, IO_PELE);
        }
    for (int c = 0; c < sr_n && c < SR_NCUT; c++) {
        int y = sr_cut_y[c];
        int f = ((y - topo) * 256) / (base - topo);
        int meia = 9 + (f * 7) / 256;
        for (int i = -meia + 1; i <= meia - 1; i++) {
            pxb(d, cx + i, y, IO_OLHO);
            pxb(d, cx + i, y + 1, IO_OLHO);
        }
        for (int k = 0; k < 5 + c * 2; k++) pxb(d, cx + meia - 2, y + 2 + k, IO_OLHO);
    }
    {   // a barra que varre, 3 s para cada lado
        int by = topo + ((base - topo) * sr_barra) / 255;
        for (int i = -20; i <= 20; i++) pxb(d, cx + i, by, IO_BORDA);
    }
    // O botao: "GO" antes do primeiro corte; depois, os que faltam.
    fill_b(d, SR_BOTAO_X, SR_BOTAO_Y, 40, 15, IO_TIT);
    {
        char nb[8];
        const char *rot = "GO";
        if (sr_n > 0) { itoa2(SR_NCUT - sr_n, nb); rot = nb; }
        text_b(d, SR_BOTAO_X + 20 - textw(rot) / 2, SR_BOTAO_Y + 4, rot, IO_BORDA);
    }
}

static void sr_mesa(uint8_t *d)
{
    if (sr_vermelho)
        for (int p = 0; p < TASKBAR_Y * 256; p++)
            if (d[p] == bottom_clean[p]) d[p] = IO_OLHO;
    if (sr_on && sr_fase == SRA_PULSO) sr_pulso(d);
    if (sr_torto) {
        // o giro do io_inclina, mas a borda repete a propria linha: o indice
        // da mesa preta do dia 28 aqui e outra cor
        static uint8_t lin[256];
        for (int y = 0; y < 192; y++) {
            int dx = ((y - 96) * sr_torto) / 2200;
            if (!dx) continue;
            uint8_t *r = d + y * 256;
            memcpy(lin, r, 256);
            for (int x = 0; x < 256; x++) {
                int o = x - dx;
                r[x] = lin[o < 0 ? 0 : o > 255 ? 255 : o];
            }
        }
    }
}

// Action_HaishinStart com alpha Darkness: a transformacao sai INVERTIDA.
static const uint16_t *sr_inverte(const uint16_t *p)
{
    if (!sr_live || !p) return p;
    for (int i = 0; i < 256; i++)
        pal_sr[i] = (uint16_t)(0x8000 | ((~p[i]) & 0x7FFF));
    return pal_sr;
}

// startCast: o ResetShaderCalmly e a mesa de volta a cor normal.
static void sr_pre_live(void)
{
    if (!sr_live) return;
    som_reset();
    sr_vermelho = 0;
    sr_cores(0);
}

static void sr_trava(void)
{
    sr_on = 1;
    n_toast = 0;
    anim_forca(ANIM_CRAZY);               /* SetBaseAnim("stream_ame_craziness") */
    dirty = 1;
}

// O corte e o surto: as mensagens abrem o JINE (os atalhos estao travados).
static void sr_fala(int kind, int i)
{
    jn_add(0, kind, i, 0, 0);
    sfx(SND_JINE_RECEIVE);
    if (state == ST_DESKTOP) {
        state = ST_JINE; t = 0;
        jn_duplo = 0;
        jn_pal_load();
        dmaCopy(kk(pal_jn), BG_PALETTE_SUB, 256 * 2);
    }
    jn_scroll = 0;
    if (state == ST_JINE) draw_jine();
}

static void sr_msg(int kind, int i, const char *t)
{
    jn_add(0, kind, i, 0, 0);
    if (n_toast < 4) { toast_chip[n_toast] = 0; toast_txt[n_toast++] = t; }
    sfx(SND_NOTIFICATION);
    dirty = 1;
}

// Aplica uma das duas acoes do Darkness (CmdMaster DarknessS1/S2).
static void sr_acao(int st, int yami, int amor)
{
    stress += st; darkness += yami; affection += amor;
    clamp_stats();
    time_pend += 2;
    int dif[N_STATS] = { 0, st, amor, yami };
    tm_queue(dif);
}

static void da_tick(void)
{
    if (da_fim_pend && state == ST_DESKTOP && tm_t < 0) {
        // Ending_DarkAngel: SetShortcutState(false) e o Action_HaishinStart
        da_fim_pend = 0;
        da_on = 1; da_fase = 0; da_msg = -1;
        fim_atual = FIM_DARKANGEL;
        fim_dlg = 0; n_toast = 0;
        live_sel = scr_live = LIVE_DARKANGEL;
        enter_bank();
        return;
    }
    // ChipGet_Angel_6: a BGM_event_yami e as nove mensagens
    if (da_msg >= 0 && state == ST_DESKTOP && tm_t < 0) {
        if (da_msg == 0 && !da_vbl) { bgm_outra("bgm_eyami.raw"); da_vbl = vbl_count; }
        int dv = (int)(vbl_count - da_vbl);
        if (dv >= (da_msg == 0 ? 90 : jn_espera(da_jine[da_msg - 1]))) {
            sr_msg(JK_DA, da_msg, da_jine[da_msg]);
            da_vbl = vbl_count;
            if (++da_msg >= N_DA_JINE) { da_msg = -1; da_vbl = 0; }
        }
    }
}

/* --- Internet Runaway Angel: Be Invoked (Ending_Ideon) ------------------- */
/* Ver spec/ideon.md. id_fase: 1 o Task Manager, 2 o Poketter, 3 as janelas,
   4 a live, 5 o branco e a webcam vazia, 6 o osimai. */
static int id_150 = 0, id_300 = 0, id_500 = 0;   /* is150mil, is300mil, is500mil */
static int id_msg = -1, id_pend = 0, id_on = 0, id_fase = 0;
static unsigned id_vbl0 = 0;
static uint8_t *id_dat = NULL;
static const uint8_t *id_px[ID_N_IMG];
static const uint16_t *id_ipal[ID_N_IMG];
static int id_iw[ID_N_IMG], id_ih[ID_N_IMG];
static const uint16_t *id_spal = NULL;
static const uint8_t *id_spx = NULL;
static const uint16_t *id_icpal = NULL;
static const uint8_t *id_icpx = NULL;
static int id_icl = 16;
static uint16_t id_pc[256], id_pb[256];          /* as paletas de cima e de baixo */
static uint16_t id_pdt[256];                      /* a area de trabalho apagada, no fim */
static int id_item = 0, id_espera = 0;            /* o Poketter */
static int id_pg = 0, id_rol = 0, id_rol_prox = -1, id_kari = 0;   /* as janelas */
static int id_topo_n = 0;                        /* respostas do /st/ ja em cima */
static int id_val[4], id_dif[4], id_hist[3][30];  /* o Task Manager */
static int id_inv = -1;                           /* vblank do ide_invoke */
static unsigned id_inv0 = 0, id_live0 = 0, id_e0 = 0;
static int id_arte_ok = 0, id_vel = 0;
static int id_sub = 0;                           /* a etapa dentro da fase */
static uint16_t *id_sg[7];
static int id_spr_ok = 0, id_terra_q = -1, id_estr_q = -1;

/* A cima: as imagens usam 1..223. */
#define IC_FUNDO  224
#define IC_BARRA  225
#define IC_BTX    226
#define IC_TX     227
#define IC_PAINEL 228
#define IC_CIANO  229
#define IC_ROSA   230
#define IC_TX2    231
#define IC_BRANCO 232
#define IC_AMAR   233   /* o numero do ranking, 1..3 */
#define IC_CINZA  234   /* 4 e 5 */
#define IC_LINK   235   /* o titulo, azul sublinhado */
#define IC_ROXO   236   /* os icones dos contadores */
#define IC_LARAN  237   /* o presente */
#define IC_OURO   238   /* a moldura da miniatura */
#define IC_VERM   239   /* o aspas vermelho das janelas "?" */
/* Embaixo: os icones usam 1..63. */
#define IB_FUNDO 200
#define IB_CARD  201
#define IB_TX    202
#define IB_NOME  203
#define IB_ED    204
#define IB_BARRA 205
#define IB_BTX   206
#define IB_BOT   207
#define IB_AMAR  208
#define IB_CINZA 209
#define IB_LINK  210
#define IB_ROXO  211
#define IB_LARAN 212
#define IB_OURO  213
/* A live: a arte encolhida e o espaco em volta (indices livres da live). */
#define ID_AX 32
#define ID_AY 4
#define ID_AW 192
#define ID_AH 144

static void id_cores(void)
{
    id_pc[0] = ARGB16(1, 29, 27, 31);
    id_pc[IC_FUNDO]  = ARGB16(1, 29, 27, 31);
    id_pc[IC_BARRA]  = ARGB16(1, 10, 8, 19);
    id_pc[IC_BTX]    = ARGB16(1, 31, 31, 31);
    id_pc[IC_TX]     = ARGB16(1, 7, 5, 14);
    id_pc[IC_PAINEL] = ARGB16(1, 25, 22, 30);
    id_pc[IC_CIANO]  = ARGB16(1, 11, 24, 30);
    id_pc[IC_ROSA]   = ARGB16(1, 31, 16, 25);
    id_pc[IC_TX2]    = ARGB16(1, 15, 10, 24);
    id_pc[IC_BRANCO] = ARGB16(1, 31, 31, 31);
    id_pc[IC_AMAR]   = ARGB16(1, 31, 27, 8);
    id_pc[IC_CINZA]  = ARGB16(1, 19, 19, 22);
    id_pc[IC_LINK]   = ARGB16(1, 9, 13, 28);
    id_pc[IC_ROXO]   = ARGB16(1, 14, 6, 25);
    id_pc[IC_LARAN]  = ARGB16(1, 31, 12, 6);
    id_pc[IC_OURO]   = ARGB16(1, 31, 25, 9);
    id_pc[IC_VERM]   = ARGB16(1, 28, 4, 6);
    id_pb[0] = ARGB16(1, 26, 24, 30);
    id_pb[IB_FUNDO] = ARGB16(1, 26, 24, 30);
    id_pb[IB_CARD]  = ARGB16(1, 31, 31, 31);
    id_pb[IB_TX]    = ARGB16(1, 6, 4, 12);
    id_pb[IB_NOME]  = ARGB16(1, 15, 10, 24);
    id_pb[IB_ED]    = ARGB16(1, 20, 18, 26);
    id_pb[IB_BARRA] = ARGB16(1, 10, 8, 19);
    id_pb[IB_BTX]   = ARGB16(1, 31, 31, 31);
    id_pb[IB_BOT]   = ARGB16(1, 31, 14, 24);
    id_pb[IB_AMAR]  = ARGB16(1, 31, 27, 8);
    id_pb[IB_CINZA] = ARGB16(1, 19, 19, 22);
    id_pb[IB_LINK]  = ARGB16(1, 9, 13, 28);
    id_pb[IB_ROXO]  = ARGB16(1, 14, 6, 25);
    id_pb[IB_LARAN] = ARGB16(1, 31, 12, 6);
    id_pb[IB_OURO]  = ARGB16(1, 31, 25, 9);
    if (id_icpal) memcpy(id_pb, id_icpal, 64 * 2);
}

static int id_carrega(void)
{
    if (id_dat) return 1;
    FILE *f = fs_mount() ? fopen("ideon.dat", "rb") : NULL;
    if (!f) return 0;
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    id_dat = (uint8_t *)malloc((size_t)n);
    if (!id_dat || fread(id_dat, 1, (size_t)n, f) != (size_t)n) {
        free(id_dat); id_dat = NULL; fclose(f); return 0;
    }
    fclose(f);
    const uint8_t *p = id_dat + 4;
    int ni = p[0] | (p[1] << 8); p += 2;
    for (int i = 0; i < ni; i++) {
        int w = p[0] | (p[1] << 8), h = p[2] | (p[3] << 8);
        p += 4;
        if (i < ID_N_IMG) { id_iw[i] = w; id_ih[i] = h; id_ipal[i] = (const uint16_t *)p; }
        p += 512;
        if (i < ID_N_IMG) id_px[i] = p;
        p += w * h;
    }
    int ns = p[0] | (p[1] << 8); p += 2;
    id_spal = (const uint16_t *)p; p += 512;
    id_spx = p; p += ns * 4096;
    p += 2;                                   /* n_ico */
    id_icl = p[0] | (p[1] << 8); p += 2;
    id_icpal = (const uint16_t *)p; p += 128;
    id_icpx = p;
    return 1;
}

static void id_fecha_dat(void)
{
    if (id_dat) { free(id_dat); id_dat = NULL; }
    for (int i = 0; i < ID_N_IMG; i++) id_px[i] = NULL;
    id_spx = NULL; id_spal = NULL; id_icpx = NULL; id_icpal = NULL;
}

static void id_blit(uint8_t *d, int i, int x0, int y0)
{
    if (i < 0 || i >= ID_N_IMG || !id_px[i]) return;
    for (int y = 0; y < id_ih[i]; y++) {
        int yy = y0 + y;
        if (yy < 0 || yy >= 192) continue;
        const uint8_t *s = id_px[i] + y * id_iw[i];
        for (int x = 0; x < id_iw[i]; x++) {
            int xx = x0 + x;
            if (xx >= 0 && xx < 256) d[yy * 256 + xx] = s[x];
        }
    }
}

static void id_icone(uint8_t *d, int x, int y, int i)
{
    if (!id_icpx) return;
    const uint8_t *ic = id_icpx + i * id_icl * id_icl;
    for (int r = 0; r < id_icl; r++) {
        int yy = y + r;
        if (yy < 0 || yy >= 192) continue;
        for (int c = 0; c < id_icl; c++)
            if (ic[r * id_icl + c]) d[yy * 256 + x + c] = ic[r * id_icl + c];
    }
}

/* Um numero com sinal, para os baloes do Task Manager. */
static void id_num(char *b, int v)
{
    if (v < 0) { b[0] = '-'; utoa_r((unsigned)-v, b + 1); }
    else { b[0] = '+'; utoa_r((unsigned)v, b + 1); }
}

/* --- 1: o Task Manager, maximizado na tela de cima ------------------------ */
static void id_tm_desenha(int fora)
{
    static const char *const ROT[3] = { "Stress", "Affection", "Mental Darkness" };
    uint8_t *d = mt_buf;
    memset(d, IC_FUNDO, 256 * 192);
    fill_b(d, 0, 0, 256, 12, IC_BARRA);
    text_b(d, 4, 2, "Task Manager", IC_BTX);
    char b[16];
    text_b(d, 6, 16, "Followers", IC_TX2);
    utoa_r((unsigned)id_val[0], b);
    text_esc(d, 6, 26, b, IC_TX, 2);
    if (fora) {
        id_num(b, id_dif[0]);
        fill_b(d, 150, 28, 100, 12, IC_ROSA);
        text_b(d, 154, 30, b, IC_BTX);
    }
    for (int r = 0; r < 3; r++) {
        int y0 = 48 + r * 48;
        text_b(d, 4, y0, ROT[r], IC_TX2);
        utoa_r((unsigned)id_val[r + 1], b);
        text_esc(d, 4, y0 + 12, b, IC_TX, 2);
        text_b(d, 4 + textw(b) * 2 + 2, y0 + 20, "/100", IC_TX2);
        fill_b(d, 70, y0, 182, 42, IC_PAINEL);
        for (int i = 0; i < 30; i++) {
            int hh = id_hist[r][i] * 40 / 100;
            if (hh > 0) fill_b(d, 71 + i * 6, y0 + 41 - hh, 6, hh, IC_CIANO);
        }
        if (fora) {
            id_num(b, id_dif[r + 1]);
            fill_b(d, 140, y0 + 15, 48, 11, IC_ROSA);
            text_b(d, 143, y0 + 17, b, IC_BTX);
        }
    }
    mt_pal = id_pc;
    mt_pend = 1;
}

static void id_tm_sorteia(void)
{
    // Ending_Ideon: a cada quadro, seguidores 1..9999999 e os outros 1..100.
    int nv[4];
    nv[0] = 1 + rand() % 9999999;
    for (int i = 1; i < 4; i++) nv[i] = 1 + rand() % 99;
    for (int i = 0; i < 4; i++) { id_dif[i] = nv[i] - id_val[i]; id_val[i] = nv[i]; }
    for (int r = 0; r < 3; r++) {
        memmove(id_hist[r], id_hist[r] + 1, 29 * sizeof(int));
        id_hist[r][29] = id_val[r + 1];
    }
}

/* --- 2: o Poketter ---------------------------------------------------------- */
static int id_alt_post(int i) { return 14 + dy_texto(NULL, 0, 0, id_post[i], 36, 0) + 4; }
static int id_alt_rep(int r)
{
    int h = dy_texto(NULL, 0, 0, id_rep[r], 35, 0);
    return (h < 16 ? 16 : h) + 5;
}

static int id_card_post(uint8_t *d, int y, int i)
{
    int h = id_alt_post(i);
    for (int yy = y; yy < y + h - 2 && yy < 192; yy++) memset(d + yy * 256 + 3, IB_CARD, 250);
    id_icone(d, 6, y + 2, 0);
    tw_str(d, 26, y + 3, id_nome, 36, IB_NOME);
    dy_texto(d, 26, y + 13, id_post[i], 36, IB_TX);
    return y + h;
}

static void id_posts_desenha(void)
{
    uint8_t *d = dt_buf;
    memset(d, IB_FUNDO, 256 * 192);
    fill_b(d, 0, 0, 256, 12, IB_BARRA);
    text_b(d, 4, 2, "Tweeter", IB_BTX);
    int y = 14;
    if (id_item < N_ID_POST) {
        // Os posts, o mais novo em cima.
        for (int i = id_item; i >= 0; i--) {
            if (y + id_alt_post(i) > 181) break;     /* nao encosta na dica */
            y = id_card_post(d, y, i);
        }
    } else {
        // O quarto post, fixo, e as respostas embaixo dele; entram as que
        // cabem, as mais novas por ultimo.
        y = id_card_post(d, y, N_ID_POST - 1);
        int n = id_item - N_ID_POST + 1, k = n, livre = 181 - y;
        while (k > 0 && id_alt_rep(k - 1) <= livre) livre -= id_alt_rep(--k);
        for (int r = k; r < n; r++) {
            int hr = id_alt_rep(r);
            for (int y2 = y; y2 < y + hr - 1 && y2 < 192; y2++) memset(d + y2 * 256 + 3, IB_CARD, 250);
            tw_str(d, 10, y + 4, ">", 1, IB_ED);
            id_icone(d, 20, y + 1, 1 + r % 5);
            dy_texto(d, 40, y + 4, id_rep[r], 35, IB_TX);
            y += hr;
        }
    }
    tw_str(d, 256 - 13 * FONT_W - 4, 183, "touch: next >", 13, IB_ED);
    dt_pal = id_pb;
    dt_pend = 1;
}

/* Quanto tempo segurar o item que acabou de entrar: o do jogo (2 s entre os
   posts, 14 s para as doze respostas) ou o de ler, o que for maior. */
static int id_leitura(int item)
{
    if (item < N_ID_POST) {
        int n = 60 + 2 * (int)strlen(id_post[item]);
        return n < 120 ? 120 : n;
    }
    int n = 30 + 3 * (int)strlen(id_rep[item - N_ID_POST]) / 2;
    return n < 70 ? 70 : n;
}

/* --- 3: as janelas ---------------------------------------------------------- */
/* Os tres icones dos contadores do ranking (App_ideonNico), 7x7. */
static const char *const ID_PLAY[7] = { "#......", "###....", "#####..", "#######", "#####..", "###....", "#......" };
static const char *const ID_CORA[7] = { ".##.##.", "#######", "#######", "#######", ".#####.", "..###..", "...#..." };
static const char *const ID_PRES[7] = { "#######", "#..#..#", "#######", ".#.#.#.", ".#.#.#.", ".#.#.#.", ".#####." };
static void id_pix7(uint8_t *d, int x, int y, const char *const *m, uint8_t c)
{
    for (int r = 0; r < 7; r++)
        for (int k = 0; m[r][k]; k++)
            if (m[r][k] == '#') pxb(d, x + k, y + r, c);
}

/* Uma linha do ranking: o numero, a miniatura com a moldura dourada, os
   contadores e o titulo como link. `b` escolhe as cores da tela de baixo. */
static void id_nico_linha(uint8_t *d, int y, int i, int b)
{
    uint8_t amar = b ? IB_AMAR : IC_AMAR, cinza = b ? IB_CINZA : IC_CINZA;
    uint8_t link = b ? IB_LINK : IC_LINK, roxo = b ? IB_ROXO : IC_ROXO;
    uint8_t laran = b ? IB_LARAN : IC_LARAN, ouro = b ? IB_OURO : IC_OURO;
    char n[2] = { (char)('1' + i), 0 };
    text_esc(d, 4, y + 14, n, i < 3 ? amar : cinza, 2);
    fill_b(d, 20, y, 76, 51, ouro);
    if (id_px[3]) {
        const uint8_t *s = id_px[3] + i * 47 * id_iw[3];
        for (int r = 0; r < 47 && y + 2 + r < 192; r++)
            memcpy(d + (y + 2 + r) * 256 + 22, s + r * id_iw[3], 72);
    }
    int x = 100;
    id_pix7(d, x, y + 3, ID_PLAY, roxo);       text_b(d, x + 9, y + 3, "5798234971", roxo);
    x += 9 + 10 * FONT_W + 3;
    id_pix7(d, x, y + 3, ID_CORA, roxo);       text_b(d, x + 9, y + 3, "105239", roxo);
    x += 9 + 6 * FONT_W + 3;
    id_pix7(d, x, y + 3, ID_PRES, laran);
    const char *m = id_pag[3].txt[i];
    int yy = y + 16;
    while (*m && yy < y + 50) {
        int w = wrap_one(m, 25);
        tw_str(d, 100, yy, m, w, link);
        for (int k = 0; k < w * FONT_W; k++) pxb(d, 100 + k, yy + 8, link);
        m += w; while (*m == ' ') m++;
        yy += 11;
    }
}

static void id_pag_desenha(void)
{
    const id_pag_t *p = &id_pag[id_pg];
    id_topo_n = 0;
    // Em cima: a foto e o titulo.
    uint8_t *d = mt_buf;
    memset(id_pc, 0, sizeof id_pc);
    if (p->img >= 0 && id_ipal[p->img]) memcpy(id_pc, id_ipal[p->img], 224 * 2);
    id_cores();
    memset(d, IC_FUNDO, 256 * 192);
    fill_b(d, 0, 0, 256, 12, IC_BARRA);
    text_b(d, 4, 2, p->janela, IC_BTX);
    // As janelas "?" do video abrem com um aspas vermelho grande.
    int oy = 16;
    if (p->janela[0] == '?') { text_esc(d, 6, 13, "\"", IC_VERM, 3); oy = 30; }
    int ty, tx, cols;
    if (id_pg == 3) {
        // o ranking: as tres primeiras em cima, a 4 e a 5 embaixo
        for (int i = 0; i < 3; i++) id_nico_linha(d, oy + i * 53, i, 0);
        tx = ty = cols = 0;
    } else if (p->img2 >= 0) {
        int w = id_iw[p->img] + id_iw[p->img2] + 4;
        int x0 = (256 - w) / 2;
        id_blit(d, p->img, x0, oy);
        id_blit(d, p->img2, x0 + id_iw[p->img] + 4, oy);
        ty = oy + id_ih[p->img] + 4; tx = 6; cols = 40;
    } else if (p->img >= 0 && id_iw[p->img] <= 150) {
        id_blit(d, p->img, 4, oy);
        tx = 4 + id_iw[p->img] + 6; ty = oy + 2; cols = (256 - tx - 4) / FONT_W;
    } else if (p->img >= 0) {
        id_blit(d, p->img, (256 - id_iw[p->img]) / 2, oy);
        ty = oy + id_ih[p->img] + 6; tx = 6; cols = 40;
    } else {
        tx = 6; ty = 40; cols = 40;
    }
    if (id_pg == 3) {
        /* ja desenhado */
    } else if (p->img < 0) {
        // O /st/: o titulo da thread, grande, e as primeiras respostas logo
        // embaixo - o que couber; o resto segue na tela de baixo.
        const char *m = p->titulo;
        ty = 18;
        while (*m && ty < 170) {
            char lin[24];
            int w = wrap_one(m, 20);
            memcpy(lin, m, w); lin[w] = 0;
            text_esc(d, 8, ty, lin, IC_TX, 2);
            m += w; while (*m == ' ') m++;
            ty += 18;
        }
        ty += 4;
        for (int i = 0; i < p->n; i++) {
            int h = dy_texto(NULL, 0, 0, p->txt[i], 40, 0) + 16;
            if (ty + h > 190) break;
            for (int yy = ty; yy < ty + h - 2; yy++) memset(d + yy * 256 + 3, IC_BRANCO, 250);
            tw_str(d, 8, ty + 3, p->nome[i], 40, IC_TX2);
            dy_texto(d, 8, ty + 13, p->txt[i], 40, IC_TX);
            ty += h;
            id_topo_n = i + 1;
        }
    } else {
        ty += dy_texto(d, tx, ty, p->titulo, cols, IC_TX) + 4;
        if (p->sub[0]) dy_texto(d, tx, ty, p->sub, cols, IC_TX2);
    }
    mt_pal = id_pc;
    mt_pend = 1;

    // Embaixo: o texto e o botao.
    uint8_t *b = dt_buf;
    memset(b, IB_FUNDO, 256 * 192);
    fill_b(b, 0, 0, 256, 12, IB_BARRA);
    text_b(b, 4, 2, p->janela, IB_BTX);
    int y = 15;
    id_rol_prox = -1;
    if (id_pg == 3) {
        // a miniatura da 4 e da 5 usa a paleta da folha, que fica em 1..190
        if (id_ipal[3]) memcpy(id_pb + 1, id_ipal[3] + 1, 190 * 2);
        for (int i = 3; i < 5; i++) id_nico_linha(b, 18 + (i - 3) * 56, i, 1);
    }
    if (id_rol < id_topo_n) id_rol = id_topo_n;     /* as que ja estao em cima */
    for (int i = id_pg == 3 ? p->n : id_rol; i < p->n; i++) {
        int h = dy_texto(NULL, 0, 0, p->txt[i], 40, 0) + (p->nome[i][0] ? 10 : 0) + 6;
        if (y + h > 166 && i > id_rol) { id_rol_prox = i; break; }
        for (int yy = y; yy < y + h - 2 && yy < 192; yy++) memset(b + yy * 256 + 3, IB_CARD, 250);
        int yt = y + 3;
        if (p->nome[i][0]) { tw_str(b, 8, yt, p->nome[i], 40, IB_NOME); yt += 10; }
        dy_texto(b, 8, yt, p->txt[i], 40, IB_TX);
        y += h;
    }
    const char *bt = id_rol_prox >= 0 ? "more" : p->botao;
    int bw = id_pg == ID_PAG_TAIKI ? 120 : 80;
    int bx = id_pg == ID_PAG_TAIKI ? (256 - bw) / 2 : 256 - bw - 4;
    fill_b(b, bx, 170, bw, 18, IB_BOT);
    text_b(b, bx + (bw - textw(bt)) / 2, 175, bt, IB_BTX);
    dt_pal = id_pb;
    dt_pend = 1;
}

/* --- 4: a live, com o espaco em volta --------------------------------------- */
static void id_sprites_abre(void)
{
    if (id_spr_ok || !id_spx) return;
    vramSetBankB(VRAM_B_MAIN_SPRITE);
    oamInit(&oamMain, SpriteMapping_1D_128, false);
    for (int i = 0; i < 7; i++)
        id_sg[i] = oamAllocateGfx(&oamMain, SpriteSize_64x64, SpriteColorFormat_256Color);
    dmaCopy(id_spal, SPRITE_PALETTE, 512);
    // a faixa da legenda (BG2) e translucida: sem os sprites no destino da
    // mistura ela ficava de outra cor em cima da Terra
    REG_BLDCNT |= BLEND_DST_SPRITE;
    // a Lua (2 blocos) e as estrelas, uma vez; a Terra troca de quadro
    dmaCopy(id_spx + ID_SPR_LUA * 4096, id_sg[2], 4096);
    dmaCopy(id_spx + (ID_SPR_LUA + 1) * 4096, id_sg[3], 4096);
    dmaCopy(id_spx + ID_SPR_BRILHO * 4096, id_sg[4], 4096);
    dmaCopy(id_spx + (ID_SPR_BRILHO + 1) * 4096, id_sg[5], 4096);
    id_terra_q = -1; id_estr_q = -1;
    id_spr_ok = 1;
}

static void id_sprites_fecha(void)
{
    if (!id_spr_ok) return;
    oamClear(&oamMain, 0, 0);
    oamUpdate(&oamMain);
    for (int i = 0; i < 7; i++) oamFreeGfx(&oamMain, id_sg[i]);
    REG_DISPCNT &= ~DISPLAY_SPR_ACTIVE;
    REG_BLDCNT &= ~BLEND_DST_SPRITE;
    id_spr_ok = 0;
}

/* A arte da live, 256x192, encolhida para o retangulo do meio. */
static void id_encolhe(void)
{
    // Os clipes desta live (variante _IDEON do live.dat) ja vem reduzidos,
    // com filtro, no retangulo do meio: e so copiar a janela.
    const uint8_t *s = frame_ram();
    for (int y = ID_AY; y < ID_AY + ID_AH; y++)
        memcpy(mt_buf + y * 256 + ID_AX, s + y * 256 + ID_AX, ID_AW);
    id_arte_ok = 1;
}

static int id_na_arte(int x, int y)
{
    return x >= ID_AX - 2 && x < ID_AX + ID_AW + 2 && y >= ID_AY - 2 && y < ID_AY + ID_AH + 2;
}

static void id_ponto(int x, int y, uint8_t c)
{
    if (x < 0 || x >= 256 || y < 0 || y >= 192 || id_na_arte(x, y)) return;
    mt_buf[y * 256 + x] = c;
}

/* Um raio saindo da Terra (na borda da esquerda, acima da legenda), de r0 a r1,
   no angulo a (0..90 graus, em 1/64 de volta do sinLerp). */
static void id_raio(int a, int r0, int r1, int esp, uint8_t c)
{
    int32_t cs = cosLerp((int16_t)a), sn = sinLerp((int16_t)a);
    for (int r = r0; r < r1; r++) {
        int x = 2 + (int)(r * cs >> 12), y = 150 - (int)(r * sn >> 12);
        for (int e = 0; e < esp; e++) id_ponto(x + e, y, c);
    }
}

static void id_borda(int ti)
{
    uint8_t *d = mt_buf;
    memset(d, ID_NAVY, ID_AY * 256);
    memset(d + (ID_AY + ID_AH) * 256, ID_NAVY, (192 - ID_AY - ID_AH) * 256);
    for (int y = ID_AY; y < ID_AY + ID_AH; y++) {
        memset(d + y * 256, ID_NAVY, ID_AX);
        memset(d + y * 256 + ID_AX + ID_AW, ID_NAVY, 256 - ID_AX - ID_AW);
    }
    if (ti >= 0) {
        // ide_invoke (16 s): os raios de luz. Ate 4,2 s o leque branco e rosa
        // piscando (light_001/002); ate 7 s as faixas (005/006); ate 10,2 s os
        // riscos (003/004) e os tracos (007/008); depois vao sumindo.
        int s10 = ti / 6;                           /* decimos de segundo */
        if (ti < 252) {
            uint8_t c = (s10 & 1) ? ID_RAIO2 : ID_RAIO;
            for (int k = 0; k < 9; k++) id_raio(k * 1024 + 512 * (s10 & 1), 30, 330, 2, c);
        } else if (ti < 420) {
            uint8_t c = (s10 & 1) ? ID_RAIO2 : ID_RAIO;
            for (int k = 0; k < 4; k++) id_raio(1200 + k * 2000 + (ti % 60) * 20, 20, 330, 9, c);
        } else if (ti < 612) {
            for (int k = 0; k < 14; k++) {
                int a = (k * 1171 + s10 * 331) % 8192;
                int r0 = 40 + (k * 37 + ti * 5) % 200;
                id_raio(a, r0, r0 + 16, 1, (k & 1) ? ID_RAIO2 : ID_RAIO);
            }
        } else if (ti < 900) {
            int n = (900 - ti) / 40;
            for (int k = 0; k < n; k++) id_raio(k * 1100 + 300, 30, 330, 1, ID_RAIO);
        }
    }
    // A moldura da janela da live: a Terra e a Lua do jogo ja vem cortadas
    // na borda dela.
    for (int x = ID_AX - 2; x < ID_AX + ID_AW + 2; x++) {
        d[(ID_AY - 2) * 256 + x] = ID_MOLD2; d[(ID_AY - 1) * 256 + x] = ID_MOLD;
        d[(ID_AY + ID_AH) * 256 + x] = ID_MOLD; d[(ID_AY + ID_AH + 1) * 256 + x] = ID_MOLD2;
    }
    for (int y = ID_AY - 2; y < ID_AY + ID_AH + 2; y++) {
        d[y * 256 + ID_AX - 2] = ID_MOLD2; d[y * 256 + ID_AX - 1] = ID_MOLD;
        d[y * 256 + ID_AX + ID_AW] = ID_MOLD; d[y * 256 + ID_AX + ID_AW + 1] = ID_MOLD2;
    }
    // a barra de progresso, que a copia do quadro apagaria
    int nn = N_SCRIPT ? N_SCRIPT : 1;
    int p = live_step * 256 / nn;
    if (p > 256) p = 256;
    for (int y = PROG_Y; y < PROG_Y + PROG_H; y++)
        for (int x = 0; x < 256; x++) d[y * 256 + x] = x < p ? C_DOWN : C_TRACK;
}

static void id_live_tick(void)
{
    if (!id_arte_ok) return;
    int ti = id_inv >= 0 ? (int)(vbl_count - id_inv0) : -1;
    // A Terra clareando no ide_invoke: 000 ate 1,25 s, depois 001..004 a cada
    // 0,42 s, branca de 2,5 s ate o fim.
    int q = 0;
    if (ti >= 150) q = 4;
    else if (ti >= 125) q = 3;
    else if (ti >= 100) q = 2;
    else if (ti >= 75) q = 1;
    if (id_spr_ok) {
        if (q != id_terra_q) {
            dmaCopy(id_spx + (ID_SPR_TERRA + q * 2) * 4096, id_sg[0], 4096);
            dmaCopy(id_spx + (ID_SPR_TERRA + q * 2 + 1) * 4096, id_sg[1], 4096);
            id_terra_q = q;
        }
        // As estrelas: paradas ate o Ide2; entao 3,6 s acendendo e o laco de
        // 1 s piscando entre os dois ultimos quadros.
        int e = 0;
        if (live_step >= IDEON_PASSO_IDE2) {
            if (!id_e0) id_e0 = vbl_count;
            int te = (int)(vbl_count - id_e0);
            e = te < 216 ? te * 7 / 216 : 5 + ((te / 5) & 1);
            if (e > 6) e = 6;
        }
        if (e != id_estr_q) {
            dmaCopy(id_spx + (ID_SPR_ESTRELA + e) * 4096, id_sg[6], 4096);
            id_estr_q = e;
        }
        // prioridade 1: por baixo da faixa da legenda (BG2, prioridade 0) - a
        // Terra tapava o texto dela.
        oamSet(&oamMain, 0, ID_AX - 2 - 60, 96, 1, 0, SpriteSize_64x64, SpriteColorFormat_256Color,
               id_sg[0], -1, false, false, false, false, false);
        oamSet(&oamMain, 1, ID_AX - 2 - 60, 160, 1, 0, SpriteSize_64x64, SpriteColorFormat_256Color,
               id_sg[1], -1, false, false, false, false, false);
        oamSet(&oamMain, 2, ID_AX + ID_AW + 2, 8, 1, 0, SpriteSize_64x64, SpriteColorFormat_256Color,
               id_sg[2], -1, false, false, false, false, false);
        oamSet(&oamMain, 3, ID_AX + ID_AW + 2, 72, 1, 0, SpriteSize_64x64, SpriteColorFormat_256Color,
               id_sg[3], -1, false, false, false, false, false);
        oamSet(&oamMain, 4, -24, 70, 1, 0, SpriteSize_64x64, SpriteColorFormat_256Color,
               id_sg[4], -1, false, true, false, false, false);   /* sem o brilho */
        oamSet(&oamMain, 5, -24, 134, 1, 0, SpriteSize_64x64, SpriteColorFormat_256Color,
               id_sg[5], -1, false, true, false, false, false);
        oamSet(&oamMain, 6, -6, 12, 1, 0, SpriteSize_64x64, SpriteColorFormat_256Color,
               id_sg[6], -1, false, false, false, false, false);
        oamSet(&oamMain, 7, 224, 122, 1, 0, SpriteSize_64x64, SpriteColorFormat_256Color,
               id_sg[6], -1, false, false, false, false, false);
        oamSet(&oamMain, 8, 226, 150, 1, 0, SpriteSize_64x64, SpriteColorFormat_256Color,
               id_sg[6], -1, false, false, true, false, false);
        oamUpdate(&oamMain);
    }
    id_borda(ti);
    pend = 1;
}

static void id_live_comeca(void)
{
    id_fase = 4;
    id_sprites_abre();
    id_espaco = 1; id_arte_ok = 0; id_inv = -1; id_e0 = 0;
    id_live0 = vbl_count;
    // Ending_Ideon_haishin: a velocidade vem travada, sem o botao. O jogo pede
    // o Speed 3, mas no video a live dura ~170 s (2:11 a 5:00), que e o que
    // os 124 passos dao no As Usual do port; no Blue Hedgehog seriam ~65 s.
    id_vel = live_speed;
    live_speed = 0;
    live_sel = scr_live = LIVE_IDEON;
    enter_live();
    live_set_clip(CLIP_KASHIKOMA_IDEON, 1);
    live_watch = 100000000;                   /* Live.Awake: o Ideon */
    draw_live_bottom();
}

/* --- o fluxo ---------------------------------------------------------------- */
static void id_comeca(void)
{
    id_pend = 0; id_on = 1; id_fase = 1; id_sub = 0;
    id_vbl0 = vbl_count;
    fim_atual = FIM_IDEON; fim_dlg = 0; n_toast = 0;
    rot_atalhos = 0;
    bgm_stop(); bgm_dt = -1;                  /* StopBgm */
    id_carrega();
    memset(id_pc, 0, sizeof id_pc);
    id_cores();
    id_val[0] = followers; id_val[1] = stress; id_val[2] = affection; id_val[3] = darkness;
    for (int r = 0; r < 3; r++)
        for (int i = 0; i < 30; i++) id_hist[r][i] = id_val[r + 1];
    for (int i = 0; i < 4; i++) id_dif[i] = 0;
    state = ST_IDEON; t = 0;
}

static void id_fecha(void)
{
    setBrightness(3, 0);
    id_sprites_fecha();
    id_espaco = 0;
    id_on = 0; id_fase = 0;
    id_fecha_dat();
    live_speed = id_vel;
}

static void id_tick(void)
{
    if (followers > 9999999) followers = 9999999;   /* o teto do StatusManager */
    // Event_150mil / 300mil / 500mil: a mensagem da noite.
    if (id_msg >= 0 && state == ST_DESKTOP && tm_t < 0) {
        sr_msg(JK_IDEON, id_msg, ideon_jine[id_msg]);
        id_msg = -1;
    }
    if (id_pend && state == ST_DESKTOP && tm_t < 0) { id_comeca(); return; }
    if (!id_on) return;
    int tt = (int)(vbl_count - id_vbl0);
    switch (id_fase) {
    case 1:
        // 0,5 s parado; o Task Manager maximizado; 0,6 + 0,6 s; a BGM e os 9 s
        // de sorteio, com o bloom subindo dos 2 s aos 9 s.
        // (Por etapa, e nao por quadro exato: um quadro perdido nao pode
        // travar a cena.)
        if (id_sub == 0 && tt >= 30) { id_tm_desenha(0); id_sub = 1; }
        if (id_sub == 1 && tt >= 102) { bgm_outra("bgm_endnorm.raw"); id_sub = 2; }
        if (id_sub == 2 && tt < 642) {
            id_tm_sorteia();
            id_tm_desenha(1);
            int t2 = tt - 102;
            setBrightness(3, t2 < 120 ? 0 : (t2 - 120) * 16 / 420);
        }
        if (id_sub == 2 && tt >= 642) {
            // ResetShader e o Poketter.
            id_sub = 0;
            setBrightness(3, 0);
            id_fase = 2; id_vbl0 = vbl_count;
            id_item = 0;
            id_espera = id_leitura(0);
            anim_set(anim_i);
            sfx(SND_NOTIFICATION);
            id_posts_desenha();
        }
        break;
    case 2:
        anim_tick();                              /* a webcam segue viva */
        if (--id_espera <= 0) {
            if (id_item + 1 < N_ID_POST + N_ID_REP) {
                id_item++;
                id_espera = id_leitura(id_item);
                if (id_item < N_ID_POST) sfx(SND_NOTIFICATION);
                id_posts_desenha();
            } else {
                // As sete janelas entram, cada uma com o SE_kari.
                id_fase = 3; id_vbl0 = vbl_count;
                pend = 0;
                id_pg = 0; id_rol = 0; id_kari = 7;
                id_pag_desenha();
            }
        }
        break;
    case 3:
        if (id_kari > 0 && tt >= (7 - id_kari) * 6) { sfx(SND_KARI); id_kari--; }
        break;
    case 4:
        if (id_inv < 0 && live_step >= IDEON_PASSO_INVOKE) {
            id_inv = 1; id_inv0 = vbl_count;
            sfx(SND_IDEON);                       /* SE_ideonSound */
        }
        id_live_tick();
        break;
    case 5:
        // O fim da live: vai ao branco, limpa tudo, 4 s, a webcam vazia.
        if (id_sub == 0 && tt < 60) { setBrightness(3, tt * 16 / 60); id_live_tick(); }
        if (id_sub == 0 && tt >= 60) {
            id_sub = 1;
            id_sprites_fecha();
            id_espaco = 0;
            clear_b(band_gfx, 0);
            bgHide(2);
            bgm_stop();
            live_speed = id_vel;
            memset(id_pc, 0, sizeof id_pc);
            id_cores();
            // CleanAll: tudo branco por 4 s
            memset(mt_buf, IC_BRANCO, 256 * 192);
            mt_pal = id_pc; mt_pend = 1;
            memset(dt_buf, IB_CARD, 256 * 192);
            dt_pal = id_pb; dt_pend = 1;
            pend = 0;
            state = ST_IDEON; t = 0;
        }
        if (id_sub == 1 && tt <= 120) setBrightness(3, 16 - (tt - 60) * 16 / 60);
        if (id_sub == 1 && tt >= 300) {
            id_sub = 2;
            // Ideon_webcam: como se voltasse a area de trabalho - so que ela
            // nao esta la. Em cima a webcam, o quarto vazio (o ultimo quadro do
            // stream_ame_out_a), ainda lavado de branco; embaixo a area de
            // trabalho apagada.
            live_set_clip(CLIP_STREAM_AME_OUT_A, 0);
            {
                int nk = live_clip_nkeys(live_clip);
                if (nk > 0) {
                    int tk, fr;
                    live_clip_key(live_clip, nk - 1, &tk, &fr);
                    live_show_frame(fr);
                    for (int i = 1; i < 256; i++) {
                        uint16_t c = pal_top[i];
                        int r = c & 31, g = (c >> 5) & 31, bb = (c >> 10) & 31;
                        pal_top[i] = ARGB16(1, r + (31 - r) * 2 / 5, g + (31 - g) * 2 / 5,
                                            bb + (31 - bb) * 2 / 5);
                    }
                }
            }
            draw_desktop();
            memcpy(id_pdt, pal_bottom, sizeof id_pdt);
            for (int i = 0; i < 256; i++) {
                uint16_t c = id_pdt[i];
                int r = c & 31, g = (c >> 5) & 31, bb = (c >> 10) & 31;
                id_pdt[i] = ARGB16(1, r + (31 - r) * 3 / 5, g + (31 - g) * 3 / 5,
                                   bb + (31 - bb) * 3 / 5);
            }
            dt_pal = id_pdt; dt_pend = 1;
        }
        if (id_sub == 2 && tt >= 300 + 480) {
            id_sub = 3;
            setBrightness(3, 0);
            id_fase = 6;
            fim_dlg = 1;
            draw_fim_dlg(dt_buf);
            dt_pend = 1;
        }
        break;
    }
}


/* --- Happy End World (Ending_NetShut) --------------------------------------- */
static int ns_on = 0, ns_fase = 0;             /* 1 a timeline, 2 o osimai */
static int ns_tl = 0, ns_espera = 0, ns_toque = 0, ns_dq = 1;
static unsigned ns_vbl0 = 0;
static int ns_relogio = 0;
static uint8_t *ns_dat = NULL;
static uint16_t ns_pb[256], ns_pbt[256];
static int ns_pchave = -1;                     /* o perfil + tinta no ar em cima */
#define NS_FUNDO 200
#define NS_CARD  201
#define NS_TX    202
#define NS_NOME  203
#define NS_ED    204
#define NS_BARRA 205
#define NS_BTX   206

static const uint8_t *ns_foto(int i)
{
    return ns_dat + 10 + 256 + i * NS_FW * NS_FH;
}

static void ns_icone(uint8_t *d, int x, int y, int i)
{
    const uint8_t *b = ns_dat + 10 + 256 + NS_N_FOTO * NS_FW * NS_FH;
    int lado = b[2] | (b[3] << 8);
    const uint8_t *ic = b + 4 + i * lado * lado;
    for (int r = 0; r < lado; r++) {
        int yy = y + r;
        if (yy < 0 || yy >= 192) continue;
        for (int c = 0; c < lado; c++)
            if (ic[r * lado + c]) d[yy * 256 + x + c] = ic[r * lado + c];
    }
}

static int ns_ativo(int i) { return ns_tl >= ns_item[i].ini && ns_tl < ns_item[i].fim; }

static int ns_alt(int i)
{
    const ns_item_t *e = &ns_item[i];
    int h = (e->nome[0] ? 10 : 0) + dy_texto(NULL, 0, 0, e->txt, 36, 0) + 8;
    if (e->foto >= 0) h += NS_FH + 4;
    return h < 22 ? 22 : h;
}

// A lista do App_Poketter2D_NetShut: os ativos, o mais novo em cima.
static void ns_desenha(void)
{
    uint8_t *d = dt_buf;
    memset(d, NS_FUNDO, 256 * 192);
    fill_b(d, 0, 0, 256, 12, NS_BARRA);
    text_b(d, 4, 2, "Tweeter", NS_BTX);
    int y = 14;
    // Duas passadas: primeiro os posts (com nome) fixos no alto, depois as
    // respostas, a mais nova em cima.
    for (int k = 0; k < 2 * N_NS_ITEM && y < 186; k++) {
        int i = N_NS_ITEM - 1 - (k % N_NS_ITEM);
        if (!ns_ativo(i)) continue;
        if ((ns_item[i].nome[0] != 0) != (k < N_NS_ITEM)) continue;
        const ns_item_t *e = &ns_item[i];
        int h = ns_alt(i);
        if (y + h - 2 > 181) break;           /* o rodape fica livre */
        for (int yy = y; yy < y + h - 2 && yy < 192; yy++) memset(d + yy * 256 + 3, NS_CARD, 250);
        if (ns_dat) ns_icone(d, 6, y + 3, e->icone);
        int ty = y + 4;
        if (e->nome[0]) { tw_str(d, 26, ty, e->nome, 36, NS_NOME); ty += 10; }
        ty += dy_texto(d, 26, ty, e->txt, 36, NS_TX);
        if (e->foto >= 0 && ns_dat) {
            const uint8_t *f = ns_foto(e->foto);
            for (int r = 0; r < NS_FH && ty + 2 + r < 192; r++)
                memcpy(d + (ty + 2 + r) * 256 + 36, f + r * NS_FW, NS_FW);
        }
        y += h;
    }
    if (ns_fase == 1) tw_str(d, 256 - 13 * FONT_W - 4, 183, "touch: next >", 13, NS_ED);
    dt_pend = 1;
}

/* Os efeitos no ar agora (bits por tipo). */
static int ns_efeitos(void)
{
    int m = 0;
    for (int i = 0; i < N_NS_EF; i++)
        if (ns_tl >= ns_ef[i].ini && ns_tl < ns_ef[i].fim) m |= 1 << ns_ef[i].tipo;
    return m;
}

/* O perfil de fundo: o netshut1 que entrou por ultimo (o LV4 so pisca). */
static int ns_perfil(int m)
{
    if (m & (1 << NS_LV4)) return NS_LV4;
    int p = NS_L2B, ini = -1;
    for (int i = 0; i < N_NS_EF; i++) {
        int k = ns_ef[i].tipo;
        if ((k == NS_L2 || k == NS_L2B || k == NS_L2C || k == NS_LV1) &&
            ns_tl >= ns_ef[i].ini && ns_tl < ns_ef[i].fim && ns_ef[i].ini >= ini) {
            p = k; ini = ns_ef[i].ini;
        }
    }
    return p;
}

// EndOfInternet (LVMAX, huwa): ColorAdjustments com o filtro ciano. Mexe na cor
// inteira; o huwa pesa 0,25 e ainda puxa um pouco de Inverse.
static uint16_t ns_tinge(uint16_t c, int forte)
{
    int r = c & 31, g = (c >> 5) & 31, b = (c >> 10) & 31;
    if (forte) { r = r * 18 / 32; g = g * 27 / 32; b = b * 31 / 32 + 1; }
    else { r = r * 27 / 32 + (31 - r) / 8; g = g * 30 / 32 + (31 - g) / 10; b = b * 31 / 32 + (31 - b) / 8; }
    if (b > 31) b = 31;
    return ARGB16(1, r, g, b);
}

// SidePanelBackground (color1 -> color2) e o SidePanelSun, por perfil.
static void ns_cima_fundo(int p, int tinta)
{
    static const uint8_t COR[5][6] = {
        { 7, 5, 6, 0, 1, 38 },          /* NS_L2    netshut1 1 */
        { 4, 15, 55, 226, 238, 255 },   /* NS_L2B   netshut1 2 */
        { 7, 5, 6, 0, 1, 38 },          /* NS_L2C   netshut1 3 (com o sol) */
        { 128, 91, 116, 0, 1, 38 },     /* NS_LV1   netshut1 */
        { 0, 0, 0, 120, 0, 102 },       /* NS_LV4   grandendlv4 (o Bloom dobra) */
    };
    const uint8_t *c = COR[p];
    for (int i = 0; i < 48; i++) {
        int k = i * 256 / 47;
        uint16_t v = dy_rgb((c[0] * (256 - k) + c[3] * k) >> 8,
                            (c[1] * (256 - k) + c[4] * k) >> 8,
                            (c[2] * (256 - k) + c[5] * k) >> 8);
        dy_pal_c[GP_BG + i] = tinta ? ns_tinge(v, tinta == 2) : v;
    }
    for (int i = 0; i < 32; i++) {
        int k = i * 256 / 31;
        uint16_t v = dy_rgb(255, 235 * k >> 8, 255 * (256 - k) >> 8);
        dy_pal_c[GP_SOL + i] = tinta ? ns_tinge(v, tinta == 2) : v;
    }
    dy_pal_c[0] = dy_pal_c[GP_BG];
    dmaCopy(kk(dy_pal_c), BG_PALETTE, 256 * 2);
    uint8_t *d = mt_buf;
    for (int y = 0; y < 192; y++) memset(d + y * 256, GP_BG + (191 - y) * 47 / 191, 256);
    if (p == NS_L2C || p == NS_LV4) {
        // SidePanelSun: offset 0,75/0,21, escala 0,44 (o do Grand: 0,73/0,14)
        int cx = 190, cy = 64, R = 40;
        for (int y = cy - R; y < cy + R; y++) {
            int dy = y - cy;
            if (dy > 4 && ((dy - 4) % 10) < 1 + (dy - 4) / 10) continue;
            for (int x = cx - R; x < cx + R; x++) {
                int dx = x - cx;
                if (dx * dx + dy * dy <= R * R) d[y * 256 + x] = GP_SOL + (y - (cy - R)) * 31 / (2 * R);
            }
        }
    }
    dmaCopy(d, main_gfx, 256 * 192);
}

// A cena de cima: a grade e os paineis, animados pelo VaporWaveAnimator_netshut
// (o mesmo pulso do Grand: 1,47 batida por segundo).
static void ns_cima_3d(int p)
{
    // VaporWaveAnimator_netshut: Time.time * 1.4723927 (88 por minuto)
    dy_ritmo = 14724; dy_rastro = 1;
    int num = (int)((int64_t)dy_t * 14724 / 10000 % 60), sv = num * 2 > 60 ? 60 : num * 2;
    int speed = (4 * DY_FX * (60 - sv) + DY_FX * sv) / 60;
    int esc = (DY_FX * 16 / 10 * (60 - sv) + DY_FX * 6 / 10 * sv) / 60;
    int tw = (DY_FX * 16 / 10 * (60 - sv) + DY_FX * sv) / 60;
    speed /= 2;
    esc = (esc + DY_FX * 63 / 100) / 2;
    tw = (tw + DY_FX * 13 / 10) / 2;
    {   // como no Grand: as ondas derivam sem parar, a velocidade da deriva
        // sorteada a cada ~4 s e mudando aos poucos. Nunca repete.
        static int va = 40, vb = -30, ava = 40, avb = -30, troca = 0;
        if ((troca -= dy_dq) <= 0) {
            troca = 200 + rand() % 120;
            ava = rand() % 121 - 60;
            avb = rand() % 121 - 60;
        }
        va += (ava - va) / 16;
        vb += (avb - vb) / 16;
        dy_fa = (dy_fa + va * dy_dq) & 0x7FFF;
        dy_fb = (dy_fb + vb * dy_dq) & 0x7FFF;
    }
    {   // o terreno segue o alvo devagar: a batida vira respiracao
        static int fsp = -1, fes, ftw;
        if (fsp < 0) { fsp = speed; fes = esc; ftw = tw; }
        fsp += (speed - fsp) / 12;
        fes += (esc - fes) / 12;
        ftw += (tw - ftw) / 12;
        speed = fsp; esc = fes; tw = ftw;
    }
    // A grade dos perfis netshut1 e fraca (intensity 0,13..0,19); a do LV4 e a
    // azul do Grand.
    uint16_t linha = p == NS_LV4 ? RGB15(0, 17, 31)
                   : p == NS_LV1 ? RGB15(0, 12, 13)
                   : p == NS_L2B ? RGB15(8, 14, 26) : RGB15(0, 6, 8);
    uint16_t esfera = RGB15(31 * (60 - sv) / 60, 31 * sv / 60, 12 + 19 * sv / 60);
    if (p != NS_LV4) esfera = RGB15((31 * (60 - sv) / 60) / 3, (31 * sv / 60) / 3, (12 + 19 * sv / 60) / 3);
    dy_terreno(speed, esc, tw, linha, esfera);
    dy_paineis(num, 3, 1);
    glFlush(0);
}

static void ns_abre(void)
{
    if (!ns_dat) {
        FILE *f = fs_mount() ? fopen("netshut.dat", "rb") : NULL;
        if (f) {
            fseek(f, 0, SEEK_END);
            long n = ftell(f);
            fseek(f, 0, SEEK_SET);
            ns_dat = (uint8_t *)malloc((size_t)n);
            if (ns_dat && fread(ns_dat, 1, (size_t)n, f) != (size_t)n) { free(ns_dat); ns_dat = NULL; }
            fclose(f);
        }
    }
    memset(ns_pb, 0, sizeof ns_pb);
    if (ns_dat) memcpy(ns_pb, ns_dat + 10, 256);
    ns_pb[NS_FUNDO] = ARGB16(1, 26, 24, 30);
    ns_pb[NS_CARD]  = ARGB16(1, 31, 31, 31);
    ns_pb[NS_TX]    = ARGB16(1, 6, 4, 12);
    ns_pb[NS_NOME]  = ARGB16(1, 15, 10, 24);
    ns_pb[NS_ED]    = ARGB16(1, 20, 18, 26);
    ns_pb[NS_BARRA] = ARGB16(1, 10, 8, 19);
    ns_pb[NS_BTX]   = ARGB16(1, 31, 31, 31);
    dt_pal = ns_pb;
    // A tela de cima vira 3D, como no Grand, mas sem as estatuas.
    videoSetMode(MODE_5_3D);
    bgShow(bg_cima);
    bgHide(2);
    bgSetPriority(0, 0);
    bgSetPriority(bg_cima, 1);
    REG_BLDCNT = 0;
    glInit();
    glEnable(GL_ANTIALIAS);
    glClearColor(0, 0, 0, 0);
    glClearPolyID(63);
    glClearDepth(0x7FFF);
    glViewport(0, 0, 255, 191);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(30, 256.0f / 192.0f, 0.1f, 60);
    bgMosaicEnable(bg_cima);
    bgMosaicEnable(bg_baixo);
    ns_pchave = -1;
}

static void ns_fecha(void)
{
    bgSetMosaic(0, 0);
    bgSetMosaicSub(0, 0);
    bgMosaicDisable(bg_cima);
    bgMosaicDisable(bg_baixo);
    REG_BG3X = 0;
    REG_BG3X_SUB = 0;
    REG_BG0HOFS = 0;
    videoSetMode(MODE_5_2D);
    bgShow(bg_cima);
    bgHide(2);
    bgSetPriority(2, 0);
    bgSetPriority(bg_cima, 1);
    REG_BLDCNT = BLEND_ALPHA | BLEND_SRC_BG2 | BLEND_DST_BG3;
    REG_BLDALPHA = (4 << 8) | 12;
    if (ns_dat) { free(ns_dat); ns_dat = NULL; }
    ns_on = 0; ns_fase = 0;
}

// Quanto segurar o que acabou de entrar no instante tl (o de ler; o toque pula).
static int ns_leitura(int tl)
{
    int n = 0;
    for (int i = 0; i < N_NS_ITEM; i++)
        if (ns_item[i].ini == tl)
            n += (i == 0 ? 90 : 30) + 3 * (int)strlen(ns_item[i].txt) / 2 +
                 (ns_item[i].foto >= 0 ? 60 : 0);
    return n;
}

static int ns_proximo(int tl)
{
    int m = NS_FIM;
    for (int i = 0; i < N_NS_ITEM; i++) {
        if (ns_item[i].ini > tl && ns_item[i].ini < m) m = ns_item[i].ini;
        if (ns_item[i].fim > tl && ns_item[i].fim < m) m = ns_item[i].fim;
    }
    return m;
}

static void ns_comeca(void)
{
    hp_on = 0;
    ns_on = 1; ns_fase = 1;
    fim_atual = FIM_NETSHUT;
    fim_dlg = 0; n_toast = 0;
    jn_duplo = 0; jn_resv = 0;
    // Ending_NetShut: some a barra e os atalhos, CleanAll, BGM 8-bit.
    bgm_outra("bgm_mv8bit.raw");
    ns_abre();
    ns_tl = 0; ns_toque = 0;
    ns_espera = ns_leitura(0);
    ns_vbl0 = vbl_count; ns_relogio = 0;
    dy_t = 0; dy_dq = 1;
    ns_desenha();
    state = ST_NETSHUT; t = 0;
}

static void ns_tick(void)
{
    if (!ns_on) return;
    {
        int agora = (int)(vbl_count - ns_vbl0);
        ns_dq = agora - ns_relogio;
        if (ns_dq < 1) ns_dq = 1;
        ns_relogio = agora;
        dy_t = agora; dy_dq = ns_dq;
    }
    int m = ns_efeitos();
    int p = ns_perfil(m);
    int tinta = (m & (1 << NS_MAX)) ? 2 : (m & (1 << NS_HUWA)) ? 1 : 0;
    int chave = p * 4 + tinta;
    if (chave != ns_pchave) {
        ns_pchave = chave;
        ns_cima_fundo(p, tinta);
        for (int i = 0; i < 256; i++) ns_pbt[i] = tinta ? ns_tinge(ns_pb[i], tinta == 2) : ns_pb[i];
        dt_pal = ns_pbt;
        dt_pend = 1;
    }
    ns_cima_3d(p);
    // CrtBlur (CRT xRes 74, CRTLv2 39, LVMAX 19): no DS, o mosaico horizontal.
    int mos = (m & (1 << NS_MAX)) ? 3 : (m & (1 << NS_CRT2)) ? 4 : (m & (1 << NS_CRT)) ? 2 : 0;
    int mosv = (m & (1 << NS_CRT2)) ? 1 : 0;
    bgSetMosaic(mos, mosv);
    // Embaixo e o texto que o jogador le: so o CRT de verdade borra um pouco, e
    // o aviso do fim fica limpo.
    bgSetMosaicSub(ns_fase == 1 && (m & ((1 << NS_CRT) | (1 << NS_CRT2))) ? 1 : 0, 0);
    // Whitenoise (RgbBlockShift) e Boyake (FullSpectrumHorizontalShift): tremor.
    int tr = (m & (1 << NS_BOYAKE)) ? 10 : (m & (1 << NS_RUIDO)) ? 6 : 0;
    // huwa: Dizziness 0,15 - um balanco lento
    int bal = (m & (1 << NS_HUWA)) ? (sinLerp((int16_t)(dy_t * 200)) * 3 >> 12) : 0;
    int dx = tr ? (rand() % (2 * tr + 1)) - tr : bal;
    // Direto nos registradores da camada de bitmap (BG3, afim): so o
    // deslocamento horizontal. O bgSetScroll recalculava o vertical da tela de
    // baixo e a lista aparecia dobrada.
    REG_BG3X = dx << 8;
    REG_BG3X_SUB = dx << 8;
    REG_BG0HOFS = (uint16_t)dx;

    if (ns_fase != 1) return;
    // A timeline anda com o tempo, mas segura o tempo de ler cada coisa nova;
    // o toque pula direto para a proxima.
    int pula = ns_toque;
    ns_toque = 0;
    if (ns_espera > 0 && !pula) { ns_espera -= ns_dq; return; }
    ns_espera = 0;
    int prox = ns_proximo(ns_tl);
    int passo = pula ? prox - ns_tl : ns_dq;
    int antes = ns_tl;
    if (ns_tl + passo >= prox) {
        ns_tl = prox;
        ns_espera = ns_leitura(prox);
    } else {
        ns_tl += passo;
    }
    for (int i = 0; i < N_NS_ITEM; i++)
        if ((ns_item[i].ini > antes && ns_item[i].ini <= ns_tl) ||
            (ns_item[i].fim > antes && ns_item[i].fim <= ns_tl)) { ns_desenha(); break; }
    if (ns_tl >= NS_FIM) {
        // 120 s: o osimai
        ns_fase = 2;
        fim_dlg = 1;
        ns_desenha();                     /* a lista sem o "touch: next" */
        draw_fim_dlg(dt_buf);
        dt_pend = 1;
    }
}

static void ns_input(int k)
{
    if (!ns_on) return;
    if (ns_fase == 1 && (k & (KEY_TOUCH | KEY_A))) { ns_toque = 1; return; }
    if (ns_fase == 2 && fim_dlg && (k & KEY_TOUCH)) {
        touchPosition tp;
        touchRead(&tp);
        if (tp.px >= FDLG_BX && tp.px < FDLG_BX + FDLG_BW &&
            tp.py >= FDLG_BY && tp.py < FDLG_BY + 16) {
            sfx(SND_UI_CONFIRM);
            fim_dlg = 0;
            ns_fecha();
            enter_gameover(FIM_NETSHUT);
        }
    }
}


/* --- Comment te dire adieu (o Save 0) --------------------------------------- */
static int ad_on = 0, ad_fim = 0;       /* a cena; ad_fim: a area de trabalho vazia */
static int ad_i = 0, ad_espera = 0, ad_escala = 6, ad_painel = 0;
static int ad_clip = 0, ad_vazio = 0, ad_carta = 0, ad_pisca = 0, ad_pend = 0;
static unsigned ad_vbl0 = 0;
static const char *ad_jine[4];
static int ad_nj = 0;
static const char *ad_post[4];
static uint8_t ad_resp[4];
static int ad_np = 0;
static int ad_live = -1;
static int ad_live_on = 0;              /* a live esta no ST_LIVE de verdade */
static int ad_tw = -1, ad_tw_idade = 0; /* o post no Tweeter */

static int ad_quadros(int ms)
{
    return (ms * 60 / 1000 + ad_escala - 1) / ad_escala;
}

static void ad_jine_add(const char *t)
{
    if (ad_nj == 4) { for (int i = 0; i < 3; i++) ad_jine[i] = ad_jine[i + 1]; ad_nj = 3; }
    ad_jine[ad_nj++] = t;
}

static void ad_post_add(const char *t, int resp)
{
    if (!resp && ad_np == 4) {
        for (int i = 0; i < 3; i++) { ad_post[i] = ad_post[i + 1]; ad_resp[i] = ad_resp[i + 1]; }
        ad_np = 3;
    }
    if (resp && ad_np == 4) {
        for (int i = 0; i < 3; i++) { ad_post[i] = ad_post[i + 1]; ad_resp[i] = ad_resp[i + 1]; }
        ad_np = 3;
    }
    ad_post[ad_np] = t; ad_resp[ad_np] = (uint8_t)resp; ad_np++;
}

// O secret.txt (himitu): no Save 0 a webcam foge para cima dele
// (EventKakusinikuru); depois do fim ele abre.
#define AD_ICO_X 18
#define AD_ICO_Y 20
static void ad_icone(uint8_t *b)
{
    fill_b(b, AD_ICO_X, AD_ICO_Y, 18, 22, C_PANEL);
    for (int i = 0; i < 18; i++) { pxb(b, AD_ICO_X + i, AD_ICO_Y, C_TEXT); pxb(b, AD_ICO_X + i, AD_ICO_Y + 21, C_TEXT); }
    for (int i = 0; i < 22; i++) { pxb(b, AD_ICO_X, AD_ICO_Y + i, C_TEXT); pxb(b, AD_ICO_X + 17, AD_ICO_Y + i, C_TEXT); }
    for (int l = 0; l < 5; l++)
        for (int i = 3; i < 15; i++) pxb(b, AD_ICO_X + i, AD_ICO_Y + 4 + l * 3, C_TEXT);
    text_b(b, 2, AD_ICO_Y + 25, "secret.txt", C_TEXT);
}

// A tela de baixo: 0 a area de trabalho (o Task Manager), 1 o JINE, 2 o
// Tweeter - as telas de verdade do port. A live (3) e o proprio ST_LIVE.
static void ad_baixo(void)
{
    // so a ultima tela desenhada vai para o vblank
    if (!ad_fim && ad_painel == 1) {
        jn_scroll = 0;
        draw_jine();
        dt_pend = 0; tw_pend = 0;
        return;
    }
    if (!ad_fim && ad_painel == 2 && ad_tw >= 0) {
        tw_draw_post(tw_buf, ad_tw, 1, ad_tw_idade);
        tw_palette(pal_tw, tweets[ad_tw].img);
        tw_pend = 1;
        dt_pend = 0; jn_pend = 0; jn_pal_pend = 0;
        return;
    }
    tw_pend = 0; jn_pend = 0; jn_pal_pend = 0;
    draw_desktop();
    uint8_t *b = dt_buf;
    if (ad_fim) ad_icone(b);
    int x = TM_X, y = 114, w = 256 - TM_X - 2, h = TASKBAR_Y - 2 - y;
    if (1) { dt_pal = pal_bottom; dt_pend = 1; return; }
    fill_b(b, x, y, w, h, C_PANELBG);
    for (int i = 0; i < w; i++) { pxb(b, x + i, y, C_PANELED); pxb(b, x + i, y + h - 1, C_PANELED); }
    for (int i = 0; i < h; i++) { pxb(b, x, y + i, C_PANELED); pxb(b, x + w - 1, y + i, C_PANELED); }
    fill_b(b, x + 1, y + 1, w - 2, 10, C_PANEL);
    int cols = (w - 8) / FONT_W;
    if (ad_painel == 1) {
        text_b(b, x + 4, y + 2, "JINE", C_TEXT);
        // as mensagens mais novas embaixo, as que couberem
        int yy = y + h - 3;
        for (int i = ad_nj - 1; i >= 0; i--) {
            int hh = dy_texto(NULL, 0, 0, ad_jine[i], cols - 2, 0) + 4;
            if (yy - hh < y + 12) break;
            yy -= hh;
            fill_b(b, x + 4, yy, w - 8, hh - 2, C_BUB);
            dy_texto(b, x + 7, yy + 1, ad_jine[i], cols - 2, C_BUBED);
        }
    } else if (ad_painel == 2) {
        text_b(b, x + 4, y + 2, "Tweeter", C_TEXT);
        int yy = y + 13;
        for (int i = ad_np - 1; i >= 0 && yy < y + h - 9; i--) {
            // do post mais novo para tras; as respostas ficam embaixo dele
            int j = i;
            while (j > 0 && ad_resp[j]) j--;
            for (int k = j; k <= i && yy < y + h - 9; k++) {
                int ind = ad_resp[k] ? 8 : 0;
                int hh = dy_texto(NULL, 0, 0, ad_post[k], cols - 1 - ind / FONT_W, 0);
                dy_texto(b, x + 4 + ind, yy, ad_post[k], cols - 1 - ind / FONT_W, ad_resp[k] ? C_PANELED : C_TEXT);
                yy += hh + 2;
            }
            i = j;
        }
    } else if (ad_painel == 3 && ad_live >= 0) {
        text_b(b, x + 4, y + 2, "* live", C_TEXT);
        dy_texto(b, x + 4, y + 14, live_title[ad_live], cols, C_TEXT);
        text_b(b, x + 4, y + h - 12, "streaming...", C_SEL);
    }
    dt_pend = 1;
}

static void ad_painel_poe(int p)
{
    ad_painel = p;
    if (p == 1) {
        jn_pal_load();
        jn_pal_pend = 1;                  /* junto com a imagem, no vblank */
        dt_pend = 0;
    } else if (p == 0) {
        dt_pal = pal_bottom;              /* o dt_pend leva a paleta junto */
    }
    ad_baixo();
}

static void ad_webcam(void)
{
    ad_clip = 0; ad_vazio = 0;
    anim_set(anim_i);
    anim_tick();
}

static void ad_clipe(int c, int laco)
{
    live_set_clip(c, laco);
    live_af = 0; live_ak = -1;
    ad_clip = 1; ad_vazio = 0;
}

static void ad_clip_tick(void)
{
    int nk = live_clip_nkeys(live_clip), want = -1, wf = 0;
    for (int i = 0; i < nk; i++) {
        int tk, fr;
        live_clip_key(live_clip, i, &tk, &fr);
        if (tk > live_af) break;
        want = i; wf = fr;
    }
    if (want >= 0 && want != live_ak) { live_ak = want; live_show_frame(wf); }
    // o jogo corre a 6x: o clipe tambem
    live_af += ad_escala;
    if (live_af >= live_clip_len(live_clip)) {
        if (live_loop) { live_af = 0; live_ak = -1; }
        else live_af = live_clip_len(live_clip);
    }
}

// A area de trabalho vazia, para sempre (Ending_Completed_Day30_afterOut).
static void ad_pos_fim(void)
{
    ad_on = 1; ad_fim = 1; ad_carta = 0;
    fim_atual = FIM_ADIEU; fim_dlg = 0;
    n_toast = 0; time_pend = 0;
    rot_on = 0; tip_qual = -1;
    setBrightness(1, 0);
    bgm_outra("bgm_emo.raw");                    /* BGM_event_emo em laco */
    day = 30; daypart = 2;
    // o Data0_Day30: os status com que ela terminou
    for (int i = N_AD_PASSO - 1; i >= 0; i--)
        if (ad_passo[i].op == AD_STATUS) {
            followers = ad_passo[i].st[0]; stress = ad_passo[i].st[1];
            affection = ad_passo[i].st[2]; darkness = ad_passo[i].st[3];
            break;
        }
    live_open();
    ad_clipe(CLIP_STREAM_AME_OUT_A, 0);
    live_af = live_clip_len(live_clip);          /* o ultimo quadro: o quarto vazio */
    ad_clip_tick();
    ad_clip = 0; ad_vazio = 1;
    ad_pisca = 0; ad_vbl0 = vbl_count;
    dt_pal = pal_bottom;
    dmaCopy(kk(pal_bottom), BG_PALETTE_SUB, 256 * 2);
    ad_painel = 0;
    ad_baixo();
    state = ST_ADIEU; t = 0;
}

static void ad_comeca(void)
{
    ad_on = 1; ad_fim = 0;
    ad_i = 0; ad_espera = 0; ad_escala = 6; ad_painel = 0;
    ad_nj = 0; ad_np = 0; ad_live = -1; ad_clip = 0; ad_vazio = 0;
    fim_atual = FIM_ADIEU; fim_dlg = 0; fim_pend = -1;
    n_toast = 0; time_pend = 0; tip_qual = -1;
    rot_on = 0;
    for (int r = 0; r < JN_ROWS; r++) jn_kind[r] = JK_EMPTY;
    jn_scroll = 0; jn_duplo = 0; jn_topo = 0; jn_resv = 0;
    ad_tw = -1; ad_tw_idade = 0; ad_live_on = 0;
    // NewStatus: tudo do comeco
    day = 1; daypart = 2;
    followers = 1; stress = 5; affection = 40; darkness = 15;
    bgm_desktop();
    live_open();
    anim_set(0);
    anim_tick();
    dt_pal = pal_bottom;
    dmaCopy(kk(pal_bottom), BG_PALETTE_SUB, 256 * 2);
    ad_baixo();
    state = ST_ADIEU; t = 0;
}

// Um passo do roteiro; devolve 1 se parou para esperar.
static int ad_passo_faz(void)
{
    const ad_passo_t *p = &ad_passo[ad_i++];
    switch (p->op) {
    case AD_FIM:
        ad_pos_fim();
        return 1;
    case AD_DIA:
        day = p->arg; daypart = p->arg == 1 ? 2 : 0;
        jn_add(0, JK_SEPDAY, day, 0, 0);          /* o separador do dia no JINE */
        dirty = 1;
        break;
    case AD_ESCALA:
        ad_escala = p->arg;
        break;
    case AD_DLY:
        ad_espera = ad_quadros(p->arg);
        return 1;
    case AD_JINE:
        ad_jine_add(p->txt);
        jn_add(0, JK_ADIEU, ad_i - 1, 0, 0);
        sfx(SND_JINE_RECEIVE);
        ad_painel_poe(1);
        // AddJineHistory espera o tempo de ler (tambem a 6x)
        ad_espera = (jn_espera(p->txt) + ad_escala - 1) / ad_escala;
        return 1;
    case AD_PAINEL:
        if (p->arg == 2 && ad_tw < 0) break;      /* Poketter sem post: fica */
        ad_painel_poe(p->arg);
        break;
    case AD_CAM:
        ad_clipe(p->arg, p->arg == CLIP_STREAM_AME_GAME_A || p->arg == CLIP_STREAM_AME_MOVIE_A ||
                         p->arg == CLIP_STREAM_AME_EGOSEARCHING);
        break;
    case AD_CAMVOLTA:
        ad_webcam();
        break;
    case AD_VAZIO:
        ad_clip = 0; ad_vazio = 1;
        break;
    case AD_SE:
        sfx(p->arg);
        break;
    case AD_SEPARA:
        break;
    case AD_POST:
        ad_post_add(p->txt, 0);
        // o post na tabela do port; as saidas que ele nao tem usam as dele
        if (p->arg >= 0) ad_tw = p->arg;
        else {
            const twpair_t *pr = &tw_pairs[TWP_ODEKAKE + ((-p->arg - 1) % TWP_ODEKAKE_N)];
            ad_tw = pr->k < N_TWEET ? pr->k : pr->a;
        }
        ad_tw_idade = 0;
        sfx(SND_NOTIFICATION);
        if (ad_painel == 2) ad_baixo();
        break;
    case AD_RESP:
        break;                                    /* o post ja traz os comentarios */
    case AD_LIVE:
        // o Broadcast por 6 s (do jogo): a live de verdade, no ST_LIVE
        ad_live = p->arg;
        ad_painel = 3;
        ad_clip = 0; ad_vazio = 0;
        psy_glow = 0;
        live_sel = scr_live = ad_live;
        enter_live();
        ad_live_on = 1;
        break;
    case AD_LIVEFIM:
        // CloseApp(Broadcast): a faixa da legenda some, a webcam volta
        ad_live_on = 0;
        clear_b(band_gfx, 0);
        bgHide(2);
        state = ST_ADIEU; t = 0;
        ad_webcam();
        ad_painel_poe(0);
        break;
    case AD_TEMPO:
        daypart += p->arg;
        if (daypart > 2) daypart = 2;
        dirty = 1;
        break;
    case AD_ESCURO:
        setBrightness(1, p->arg ? -12 : 0);      /* AnmakuWeight: a tela escurece */
        break;
    case AD_OD:
        if (p->arg) psy_glow = PSY_GLOW / 6;     /* o shader do remedio, a 6x */
        break;
    case AD_STATUS: {
        ad_painel_poe(0);                         /* DeltaToStatus: o Task Manager */
        int dif[N_STATS] = { (int)p->st[0] - followers, (int)p->st[1] - stress,
                             (int)p->st[2] - affection, (int)p->st[3] - darkness };
        followers = p->st[0]; stress = p->st[1]; affection = p->st[2]; darkness = p->st[3];
        tm_queue(dif);
        tm_flush();
        break;
    }
    case AD_ADIEU:
        adieu = 1;
        sav_salva();                              /* Settings.adieu e o save */
        break;
    }
    return 0;
}

static void ad_tick(void)
{
    if (!ad_on) return;
    if (ad_live_on && state == ST_LIVE) {
        // a live corre sozinha no ST_LIVE; aqui so o relogio do roteiro
        if (ad_espera > 0) { ad_espera--; return; }
        for (int n = 0; n < 40 && ad_live_on; n++)
            if (ad_passo_faz()) break;
        return;
    }
    if (state != ST_ADIEU) return;
    // o Tweeter: os numeros sobem e os comentarios entram (a 6x)
    if (!ad_fim && ad_painel == 2 && ad_tw >= 0 && ad_tw_idade <= TW_D_COM) {
        ad_tw_idade += ad_escala;
        if ((t & 3) == 0) ad_baixo();
    }
    if (ad_carta) return;
    if (ad_clip) ad_clip_tick();
    else if (!ad_vazio) anim_tick();
    tm_tick();
    if (dirty) { if (ad_painel == 0 || ad_fim) ad_baixo(); dirty = 0; }
    if (ad_fim) {
        // w.setInActive/setActive a cada 1 s, quatro vezes: a webcam pisca
        return;
    }
    if (ad_espera > 0) { ad_espera--; return; }
    for (int n = 0; n < 40 && ad_on && !ad_fim; n++)
        if (ad_passo_faz()) break;
}

static uint8_t *ad_des = NULL;
static const char *ad_pag = 0, *ad_pag_prox = 0;
static const char *ad_pags[8];
static int ad_npag = 0;
static void ad_carta_pagina(void)
{
    uint8_t *b = dt_buf;
    fill_b(b, 0, 0, 256, 192, C_PANELBG);
    fill_b(b, 0, 0, 256, 12, C_PANEL);
    text_b(b, 4, 2, "secret.txt", C_TEXT);
    text_b(b, 244, 2, "x", C_TEXT);
    const char *t = ad_pag;
    int y = 16;
    while (*t == '\n' || *t == ' ') t++;
    while (*t && y < 176) {
        if (*t == '\n') { t++; while (*t == ' ') t++; y += 5; continue; }
        const char *q = t;
        while (*q && *q != '\n') q++;
        int w = wrap_one(t, 41);
        if (t + w > q) w = (int)(q - t);
        for (int i = 0; i < w; i++) draw_char_b(b, 3 + i * FONT_W, y, t[i], C_TEXT);
        t += w; while (*t == ' ') t++;
        y += 9;
    }
    ad_pag_prox = *t ? t : 0;
    if (ad_npag > 1) text_b(b, 4, 182, "< back", C_SEL);
    if (ad_pag_prox) text_b(b, 256 - 6 * FONT_W - 4, 182, "next >", C_SEL);
    dt_pal = pal_bottom;
    dt_pend = 1;
}

static void ad_carta_abre(void)
{
    ft_marca(FOTO_AUTO_ENDING);          /* App_TextEditor: addImage("auto_ending") */
    // a carta embaixo, o desenho em cima
    ad_carta = 1;
    sfx(SND_UI_CLICK);
    if (!ad_des) {
        FILE *f = fs_mount() ? fopen("adieu.dat", "rb") : NULL;
        if (f) {
            ad_des = (uint8_t *)malloc(4 + 512 + 256 * 192);
            if (ad_des && fread(ad_des, 1, 4 + 512 + 256 * 192, f) != 4 + 512 + 256 * 192) { free(ad_des); ad_des = NULL; }
            fclose(f);
        }
    }
    if (ad_des) {
        setBrightness(1, 0);
        dmaCopy(ad_des + 4 + 512, main_gfx, 256 * 192);
        dmaCopy(kk((const uint16_t *)(ad_des + 4)), BG_PALETTE, 512);
    }
    ad_pag = AD_SEGREDO;
    ad_npag = 1; ad_pags[0] = ad_pag;
    ad_carta_pagina();
}

static void ad_input(int k)
{
    if (!ad_on) return;
    if (ad_carta) {
        touchPosition tc = { 0 };
        if (k & KEY_TOUCH) touchRead(&tc);
        int fecha = (k & KEY_TOUCH) && tc.py < 14 && tc.px >= 236;
        int volta = !fecha && (((k & KEY_TOUCH) && tc.px < 128) || (k & (KEY_B | KEY_LEFT)));
        int vai = !fecha && !volta && (k & (KEY_TOUCH | KEY_A | KEY_RIGHT));
        if (volta && ad_npag > 1) {
            sfx(SND_UI_SELECT);
            ad_npag--;
            ad_pag = ad_pags[ad_npag - 1];
            ad_carta_pagina();
            return;
        }
        if (vai && ad_pag_prox && ad_npag < 8) {
            sfx(SND_UI_SELECT);
            ad_pag = ad_pag_prox;
            ad_pags[ad_npag++] = ad_pag;
            ad_carta_pagina();
            return;
        }
        if (fecha || (k & KEY_B) || (vai && !ad_pag_prox)) {
            ad_carta = 0;
            sfx(SND_UI_CANCEL);
            // a webcam volta: o quarto vazio
            live_show_frame(live_af >= 0 ? live_ak : 0);
            ad_clipe(CLIP_STREAM_AME_OUT_A, 0);
            live_af = live_clip_len(live_clip);
            ad_clip_tick();
            ad_clip = 0; ad_vazio = 1;
            ad_baixo();
        }
        return;
    }
    if (!ad_fim) return;                          /* os 30 dias so se assistem */
    if (sm_desk(k)) { ad_baixo(); return; }
    if (k & KEY_TOUCH) {
        touchPosition tp;
        touchRead(&tp);
        if (tp.px >= AD_ICO_X - 6 && tp.px < AD_ICO_X + 24 && tp.py >= AD_ICO_Y && tp.py < AD_ICO_Y + 34)
            ad_carta_abre();
    }
}

/* O toque e o A na tela do final (fora da live). */
static void id_input(int k)
{
    if (!id_on) return;
    touchPosition tp;
    int toque = (k & KEY_TOUCH) != 0;
    if (toque) touchRead(&tp);
    if (id_fase == 2 && (toque || (k & KEY_A))) {
        id_espera = 0;                            /* DelaySkippable */
        return;
    }
    if (id_fase == 3 && (toque || (k & KEY_A))) {
        int bw = id_pg == ID_PAG_TAIKI ? 120 : 80;
        int bx = id_pg == ID_PAG_TAIKI ? (256 - bw) / 2 : 256 - bw - 4;
        if (toque && !(tp.px >= bx && tp.px < bx + bw && tp.py >= 166 && tp.py < 192))
            return;
        if (id_rol_prox >= 0) {
            sfx(SND_UI_SELECT);
            id_rol = id_rol_prox;
            id_pag_desenha();
        } else if (id_pg < N_ID_PAG - 1) {
            sfx(SND_UI_CANCEL);                   /* a janela fechando */
            id_pg++; id_rol = 0;
            id_pag_desenha();
        } else {
            // ActionIdeon -> HaishinStart_Ideon: o Stream.
            sfx(SND_UI_CONFIRM);
            id_live_comeca();
        }
        return;
    }
    if (id_fase == 6 && fim_dlg && toque &&
        tp.px >= FDLG_BX && tp.px < FDLG_BX + FDLG_BW &&
        tp.py >= FDLG_BY && tp.py < FDLG_BY + 16) {
        sfx(SND_UI_CONFIRM);
        fim_dlg = 0;
        id_fecha();
        enter_gameover(FIM_IDEON);
    }
}

// A metade de cima da mancha vai NO quadro da live que o vblank copia: pintada
// direto na tela, a copia seguinte passava por cima.
static void da_mancha_topo(void)
{
    uint8_t *f = (uint8_t *)frame_ram();
    for (int i = 0; i < 256 * 192; i++)
        if (mancha_bits[i >> 3] & (1 << (i & 7))) f[i] = C_HEART;
    pal_top[C_HEART] = MANCHA_COR;
    pend_pal = pal_top;
    pend = 1;
}

// OnEndStream: a mancha rosa por cima das duas telas.
static void da_mancha(void)
{
    clear_b(band_gfx, 0);
    bgHide(2);
    da_mancha_topo();
    pal_live[C_HEART] = MANCHA_COR;
    dt_pal = pal_live;
    for (int y = 0; y < 192; y++)
        for (int x = 0; x < 256; x++) {
            int i = (y + 192) * 256 + x;
            if (mancha_bits[i >> 3] & (1 << (i & 7))) dt_buf[y * 256 + x] = C_HEART;
        }
    dt_pend = 1;
}

static void sr_tick(void)
{
    if (sr_pend && state == ST_DESKTOP && tm_t < 0 && fim_atual < 0) {
        int p = sr_pend;
        sr_pend = 0;
        if (p == 1) {                     /* Status_Stress1_Day */
            sr_trava();
            sr_cores(1);
            sr_vermelho = 1;
            // o WristCut no som: sobe e fica ate a live da noite
            som_efeito(SOM_WRIST, 0, 1000, 72, 60 * 60 * 60);
            sr_fase = SRA_FALA; sr_f = 0; sr_vbl = vbl_count;
        } else if (p == 2) {              /* Status_Stress2_Day */
            sr_trava();
            sr_fase = SRB_ESPERA; sr_vbl = vbl_count;
        } else {                          /* Status_Stress1/2_Night */
            anim_forca(ANIM_CRAZY);
            sr_torto = 0;                 /* MainPanel.DORotate(0) */
            sr_on = 0;
            sr_live = p - 2;
            live_sel = scr_live = sr_live == 1 ? LIVE_DARK1 : LIVE_DARK2;
            enter_bank();
        }
        return;
    }
    if (!sr_on) return;
    int dv = (int)(vbl_count - sr_vbl);
    switch (sr_fase) {
    case SRA_FALA:
        // Event_Wristcat_JINE004..007, no ritmo de leitura
        if (sr_f < 4) {
            if (dv >= (sr_f == 0 ? 60 : jn_espera(io_wc[3 + sr_f - 1]))) {
                sr_fala(JK_WC, 3 + sr_f);
                sr_f++; sr_vbl = vbl_count;
            }
        } else if (dv >= 264) {           /* SLOW, e a janela Darkness */
            sr_fase = SRA_PULSO; sr_n = 0; sr_vbl = vbl_count;
            n_toast = 0;
            if (state == ST_JINE) {       /* a janela abre por cima da mesa */
                state = ST_DESKTOP; t = 0;
                dmaCopy(kk(pal_bottom), BG_PALETTE_SUB, 256 * 2);
            }
            dirty = 1;
        }
        break;
    case SRA_PULSO: {
        int f = dv % 360;
        int nova = (f < 180) ? (f * 255) / 180 : ((360 - f) * 255) / 180;
        if (nova != sr_barra) { sr_barra = nova; dirty = 1; }
        break;
    }
    case SRA_ACAO:
        // OnCompleted: 80 ms e o botao de fim; a acao Cut Wrists e o post
        if (dv >= 5) {
            sr_acao(-15, 10, -20);
            sr_fase = SR_NOITE;
            dirty = 1;
            tw_out = tw_grupo(TWP_WRIST, TWP_WRIST_N);
            enter_tweet();
        }
        break;
    case SRB_ESPERA:
        if (dv >= 132) {                  /* MIDDLE, e o GoCrazy */
            som_efeito(SOM_CRAZY, 0, 1000, 72, 264);
            sr_dr_fx = dr_fx; dr_fx = FX_OD3;
            sr_fase = SRB_GLITCH;
            // a webcam como esta agora: e ela que o efeito entorta em cima
            memcpy(mp_buf, main_gfx, 256 * 192);
            draw_desktop();
            memcpy(tr_buf, dt_buf, 256 * 192);
            sr_vbl = vbl_count; sr_f = 0;
            state = ST_SURTO; t = 0;
        }
        break;
    case SRB_POSTOU:
        // ChipGet_Darkness_2: tres mensagens, e o dia anda (TimePassing2)
        if (state != ST_DESKTOP && state != ST_JINE) break;
        if (sr_f < N_SURTO_JINE) {
            if (dv >= (sr_f == 0 ? 132 : jn_espera(surto_jine[sr_f - 1]))) {
                sr_fala(JK_SURTO, sr_f);
                sr_f++; sr_vbl = vbl_count;
            }
        } else {
            sr_fase = SR_NOITE;
        }
        break;
    }
}

// ST_SURTO: o GoCrazy. 1,2 s subindo (InExpo), 4,4 s no alto e o
// ResetShaderCalmly - que no video leva uns dez segundos para limpar. A mesa
// entorta e a acao entra quando ele comeca a baixar.
#define SR_SOBE  72
#define SR_ALTO  264
#define SR_DESCE 600
static void sr_surto_quadro(void)
{
    int f = (int)(vbl_count - sr_vbl), g;
    if (f < SR_SOBE) {
        int x = f * 1000 / SR_SOBE, e = x;
        for (int i = 0; i < 4; i++) e = e * x / 1000;
        g = 255 * e / 1000;
    } else if (f < SR_SOBE + SR_ALTO) {
        g = 255;
    } else {
        int c = f - SR_SOBE - SR_ALTO;
        g = 255 - 255 * c / SR_DESCE;
        if (!sr_f) {
            // Go Berserk e o tranco de 2,6 graus (DORotate OutBounce)
            sr_f = 1;
            sr_acao(-20, 10, -35);
            sr_torto = 100;
            draw_desktop();
            memcpy(tr_buf, dt_buf, 256 * 192);
        }
    }
    if (f >= SR_SOBE + SR_ALTO + SR_DESCE) {   /* acabou de baixar */
        dr_fx = sr_dr_fx;
        dt_pal = pal_bottom;
        dmaCopy(kk(pal_bottom), BG_PALETTE_SUB, 256 * 2);
        dmaCopy(kk(pal_top), BG_PALETTE, 256 * 2);
        anim_forca(ANIM_CRAZY);
        state = ST_DESKTOP; t = 0;
        sr_fase = SRB_POSTOU; sr_f = 0; sr_vbl = vbl_count;
        dirty = 1;
        tw_out = tw_grupo(TWP_CRAZY, TWP_CRAZY_N);
        enter_tweet();
        return;
    }
    pend = 0;
    if (g > 0) fx_quadro(g);
}

static void io_agua_passo(void);
static void io_tick(void)
{
    if (io_pend && state != ST_TIMELINE) { io_pend = 0; io_comeca(); return; }
    if (!io_on) return;
    som_tick();                          /* o mixer anda ate durante o cartao */
    if (io_card_on) return;              /* o cartao de virada esta no ar */
    // A webcam escreve no mesmo buffer da tela de cima; com o retrato no ar,
    // deixa-la correr o apagaria no primeiro piscar dela.
    if (io_fase != IOF_DARK) {
        // Com a linha no ar a tela de cima precisa ser repintada mais vezes do
        // que a animacao dela pede - senao a onda anda a dois quadros por
        // segundo. Um repinte a cada 6 quadros (10 por segundo) da o
        // movimento sem refazer a tela inteira sessenta vezes.
        // o disparo unico acabou: a webcam volta para a base
        if (io_volta > 0 && --io_volta == 0) anim_forca(ANIM_CRAZY);
        // Quem nao e a webcam e dono da tela de cima nessas fases: a live
        // (dia 25) e o Poketter (os cinco posts). Deixar a webcam correr ali
        // fazia as duas brigarem pela tela - era a piscada nos posts.
        if (io_fase != IOF_H25 && io_fase != IOF_H26 &&
            io_fase != IOF_H27 && io_fase != IOF_H28 && io_fase != IOF_TW28 &&
            io_fase != IOF_TW25 && io_fase != IOF_TW26)
            anim_tick();              /* a webcam continua viva na tela de cima */
        io_agua_passo();
    }
#if IO_SONDA
    // SONDA: o humor corrente vira COMPRIMENTO DE BARRA, nao texto. Texto com
    // indice da arte some quando a inversao do dia 27 entra - foi o que me
    // cegou na primeira tentativa. O C_TEXT e o C_SEL sao da interface, postos
    // a mao pelo set_top_pal, e continuam distantes um do outro invertidos ou
    // nao. Barra = (anim_i + 1) * 8 pixels: da para medir por script.
    fill_b(main_gfx, 0, 0, 132, 4, C_TEXT);
    fill_b(main_gfx, 0, 0, (anim_i + 1) * 8, 4, C_SEL);
#endif
    int dt_v = (int)(vbl_count - io_vbl);

    switch (io_fase) {
    case IOF_D25J: {
        // A conversa do dia 25: mesma mecanica das dos dias 28 e 29, so que a
        // tabela e o io_d1 e o fim dela abre a busca.
        if (io_opc >= 0) break;
        // As tres primeiras falas, e MIDDLE depois a busca (a conversa volta
        // depois dos posts - io_d25_parte).
        if (io_d25_parte == 0 && io_fala == 3) {
            if ((int)(vbl_count - io_jvbl) < 132 && !jn_pula) break;
            io_fase = IOF_D25E; io_vbl = vbl_count; io_lista = 0;
            state = ST_IO; t = 0;
            io_pal();
            io_desenha();
            break;
        }
        if (io_fala >= N_IO_D1) {
            // eventContinue1: 2 s depois da ultima fala ela toma os outros
            // (SE_takepill_lv3); SLOW, o OD3 sobe em 1,2 s, MIDDLE, e so entao
            // a transmissao.
            int dv = (int)(vbl_count - io_jvbl);
            if (dv < 120) break;
            if (io_remedio < 2) { io_remedio = 2; sfx(SND_TAKEPILL3); }
            // SLOW depois do remedio o OD3 sobe a 0,2 em 1,2 s; MIDDLE parado
            // e entao o ResetShaderCalmly, que continua pela transformacao.
            if (dv == 120 + 264) som_efeito(SOM_OD, 0, 200, 72, 132);
            if (dv < 120 + 264 + 72 + 132) break;
            io_fase = IOF_H25; io_vbl = vbl_count;
            live_sel = scr_live = LIVE_H25;
            enter_bank();              /* Action_HaishinStart: a transformacao */
            break;
        }
        if ((int)(vbl_count - io_jvbl) < jn_espera(io_d1[io_fala]) && !jn_pula)
            break;
        io_jvbl = vbl_count;
        jn_add(0, JK_IOD1, io_fala, 0, 0);
        sfx(SND_JINE_RECEIVE);
        jn_scroll = 0;
        draw_jine();
        for (int i = 0; i < N_IO_D1_OP; i++)
            if (io_d1_op[i].depois == io_fala) {
                io_opc = i; jn_resv = jn_resv_opc(1); draw_jine(); break;
            }
        io_fala++;
        break;
    }

    case IOF_D25E:
        // Os primeiros resultados, um a um. No dia 25 ainda sao poucos.
        if (io_lista < 12 && (dt_v % 36) == 0) { io_lista++; io_desenha(); }
        // SLOW*2 + SLOW*2 com a busca aberta, e ai os posts.
        if (io_lista >= 12 && dt_v > 4 * 264) {
            io_fase = IOF_TW25; io_vbl = vbl_count;
            io_tw = 0; io_toque = 0;
            tl_rep_post = k25_post[N_K25_POST - 1]; tl_rep_vis = 0;
            tl_on = 0;
        }
        break;

    case IOF_TW25: {
        // Os cinco da Ame, um a cada FAST (mais a animacao da celula); fila
        // vazia, MIDDLE*2 e o remedio; MIDDLE e FAST depois, o da KAngel; as
        // respostas MIDDLE depois dele. E SLOW*8 de espera, que um toque pula.
        int quer = 0;
        for (int k = 0; k < 5; k++) if (dt_v >= 66 + k * 90) quer = k + 1;
        const int REMEDIO = 66 + 4 * 90 + 264, POST6 = REMEDIO + 132 + 66;
        if (dt_v >= REMEDIO && io_remedio == 0) { io_remedio = 1; sfx(SND_TAKEPILL1); }
        if (dt_v >= POST6) quer = 6;
        int rv = 0;
        for (int r = 0; r < 4; r++) if (dt_v >= POST6 + 132 + r * 30) rv = r + 1;
        if (quer != io_tw || rv != tl_rep_vis) {
            if (quer != io_tw && quer > 0) sfx(SND_JINE_RECEIVE);
            io_tw = quer; tl_rep_vis = rv;
            if (quer > 0) io_tl(k25_post, quer);
        }
        if (quer < 6) io_toque = 0;            /* o toque so pula a espera final */
        if ((dt_v > REMEDIO + 132 + 2112 || (io_toque && rv >= 4))) {
            io_toque = 0;
            io_fase = IOF_D25J; io_d25_parte = 1;
            io_jvbl = vbl_count; io_opc = -1;
            io_tl_jine();
        }
        break;
    }

    case IOF_TW26: {
        // 001 e 002 ja estao la quando a janela abre (AddTweet); o 003 sai da
        // fila um FAST depois, e as oito respostas MIDDLE depois dele. SLOW*6
        // (pulavel) e MIDDLE*2 ate a transmissao.
        int quer = dt_v >= 90 ? 3 : 2;
        int rv = 0;
        for (int r = 0; r < 8; r++) if (dt_v >= 90 + 132 + r * 30) rv = r + 1;
        if (quer != io_tw || rv != tl_rep_vis) {
            if (quer != io_tw) sfx(SND_JINE_RECEIVE);
            io_tw = quer; tl_rep_vis = rv;
            io_tl(k26_post, quer);
        }
        if (rv < 8) io_toque = 0;
        if (dt_v > 1584 + 264 || (io_toque && rv >= 8)) {
            // haishin_horror_day2: o dia 26 acaba no ar, como o 25
            io_toque = 0;
            tl_on = 0; tl_rep_post = -1;
            io_h26_feito = 1;
            io_fase = IOF_H26; io_vbl = vbl_count;
            live_sel = scr_live = LIVE_H26;
            enter_bank();
        }
        break;
    }

    case IOF_H25:
    case IOF_H26:
    case IOF_H27:
    case IOF_H28:
        // Quem toca a transmissao e o sistema de live; aqui so se espera. O
        // fim dela chega pelo live_fim, tratado no ST_LIVE.
        break;

    case IOF_D26E:
        // Dia 26: a mesma busca, e agora nao para de crescer.
        if (io_lista < N_IO_EGO && (dt_v % 15) == 0) { io_lista++;
                                                       io_desenha(); }
        if (io_lista >= N_IO_EGO && dt_v > 15 * (N_IO_EGO - 12) + 90) {
            io_fase = IOF_D26F; io_vbl = vbl_count; io_lista = 0;
            io_desenha();
        }
        break;

    case IOF_D26F: {
        // Antes da transmissao so sobe o fio de antes; o de depois vem na volta.
        int ate = io_h26_feito ? N_IO_FD26A + N_IO_FD26B : N_IO_FD26A;
        if (io_lista < ate && (dt_v % 26) == 0) {
            io_lista++; io_d26_ult = dt_v; sfx(SND_UI_CLICK); io_desenha();
        }
        if (io_lista >= ate && dt_v > io_d26_ult + 150) {
            if (!io_h26_feito) {
                // Antes da transmissao, os posts do dia.
                io_fase = IOF_TW26; io_vbl = vbl_count;
                io_tw = 0; io_toque = 0;
                tl_rep_post = k26_post[N_K26_POST - 1]; tl_rep_vis = 0;
                tl_on = 0;
            } else {
                io_fase = IOF_D27F; io_vbl = vbl_count; io_lista = 0;
                io_desenha();
                io_cartao(27, 0);
            }
        }
        break;
    }

    case IOF_D27F:
        // O dia 27 abre com estes tres fios; as janelas-olho vem logo atras.
        if (io_lista < N_IO_FD27A + N_IO_FD27B + N_IO_FD27C &&
            (dt_v % 34) == 0) {
            io_lista++; sfx(SND_UI_CLICK); io_desenha();
        }
        if (io_lista >= N_IO_FD27A + N_IO_FD27B + N_IO_FD27C &&
            dt_v > 34 * (N_IO_FD27A + N_IO_FD27B + N_IO_FD27C) + 120) {
            io_fase = IOF_ABRE; io_vbl = vbl_count;
            io_desenha();
        }
        break;

    case IOF_ABRE:
        if (dt_v > 90) { io_fase = IOF_OLHOS; io_vbl = vbl_count; io_n = 0; }
        break;

    case IOF_OLHOS: {
        // uma janela a cada 120 ms, e cada uma troca o olho pelo texto
        // IO_VIRA quadros depois de abrir
        int quer = dt_v / IO_PASSO;
        if (quer > N_IO_JAN) quer = N_IO_JAN;
        if (quer != io_n) {
            while (io_n < quer) { io_jq[io_n] = (int16_t)dt_v; io_n++; }
            sfx(SND_UI_CLICK);
            io_desenha();
        } else if ((dt_v % 8) == 0) {
            io_desenha();              /* para os olhos virarem texto */
        }
        if (io_n >= N_IO_JAN && dt_v > N_IO_JAN * IO_PASSO + IO_VIRA + 60) {
            io_fase = IOF_DIALOGO; io_vbl = vbl_count;
            sfx(SND_UI_ERROR);
            io_desenha();
        }
        break;
    }

    case IOF_DIALOGO:
        break;                         /* espera o toque - ver o ST_IO */

    case IOF_FRASCOS:
        // A passada de tras para frente: quatro doses em cada frasco, de 30 em
        // 30 ms, e a janela fecha. Comeca depois que os vinte abriram.
        if (io_n >= IO_NFRASCO) {
            int p = (dt_v - IO_NFRASCO * 2 - 2) / 2;    /* 30 ms por dose */
            if (p >= 0) {
                int alvo = IO_NFRASCO - 1 - p / 5;      /* 4 doses + o fechar */
                int passo = p % 5;
                if (alvo >= 0) {
                    if (passo < 4) {
                        if (io_fdose[alvo] != passo + 1) {
                            io_fdose[alvo] = passo + 1;
                            io_desenha();
                        }
                    } else if (io_ffecha > alvo) {
                        io_ffecha = alvo;               /* fecha a janela */
                        io_desenha();
                    }
                }
            }
        }
        // vinte frascos entram, e depois sao esvaziados na ordem inversa
        if (io_n < IO_NFRASCO) {
            if ((dt_v % 2) == 0) { io_n++; io_desenha(); }
        } else {
            int q = (dt_v - IO_NFRASCO * 2) / 4;
            if (q > IO_NFRASCO) q = IO_NFRASCO;
            if (q != io_prox) { io_prox = q; sfx(SND_PILL_SHAKE); io_desenha(); }
            if (io_prox >= IO_NFRASCO && dt_v > IO_NFRASCO * 6 + 60) {
                io_fase = IOF_PULSO; io_vbl = vbl_count; io_corte = 0;
                // ShaderAudioFader, ramo WristCut: Master_Pitch cai para 0,1 e
                // entra distorcao. O bgm_warp segura cada amostra (arrasta o
                // tom para baixo) e o bgm_band e o passa-faixa - as duas pecas
                // ja existiam no port.
                bgm_warp = 255;
                bgm_band = 1;
                io_desenha();
            }
        }
        break;

    case IOF_PULSO: {
        // cinco cortes, com o intervalo ENCURTANDO: 1000, 1000, 800, 400 ms
        static const int16_t QUANDO[5] = { 30, 90, 150, 198, 222 };
        // A barra faz 3 s para cada lado, linear, em laco - o DOTween do
        // original. 180 quadros de descida, 180 de subida.
        {
            int f = dt_v % 360;
            int nova = (f < 180) ? (f * 255) / 180 : ((360 - f) * 255) / 180;
            if (nova != io_barra) { io_barra = nova; io_desenha(); }
        }
        int quer = 0;
        for (int i = 0; i < 5; i++) if (dt_v >= QUANDO[i]) quer = i + 1;
        if (quer != io_corte) {
            // o corte cai ONDE a barra esta neste instante
            int topo = IO_WY + 20, base = IO_WY + IO_WH - 26;
            for (int c = io_corte; c < quer && c < IO_NCUT; c++)
                io_cut_y[c] = (uint8_t)(topo + ((base - topo) * io_barra) / 255);
            io_corte = quer; sfx(SND_UI_ERROR); io_desenha();
        }
        if (dt_v > QUANDO[4] + 90) {
            io_fase = IOF_INVERTE; io_vbl = vbl_count;
            sfx(SND_ZUGYAAN);
            anim_set(anim_i);
            io_desenha();
        }
        break;
    }

    case IOF_INVERTE:
        if (dt_v > 150) {
            // haishin_horror_day3: depois do corte ela entra no ar. A
            // transformacao ainda passa com o som do corte (arrastado e
            // filtrado); ele so acaba quando a live comeca - io_live_musica.
            io_fase = IOF_H27; io_vbl = vbl_count;
            live_sel = scr_live = LIVE_H27;
            enter_bank();
        }
        break;

    case IOF_D28:
        // A campainha: primeiro espacada, depois em rajada - no original sao
        // sete seguidas, a cada 14 ms, antes de virar BGM em laco.
        if (dt_v < 240) {
            if ((dt_v % 48) == 0) sfx(SND_CHIME);
        } else if (dt_v < 260) {
            if ((dt_v % 2) == 0) sfx(SND_CHIME);
        }
        if (dt_v > 320) {
            // e so entao ela fala - sobre a campainha que so ela ouve
            io_fase = IOF_D28J; io_vbl = vbl_count;
            io_fala = 0; io_opc = -1; io_jvbl = vbl_count;
            state = ST_JINE; t = 0;
            jn_add(0, JK_SEP, 0, 0, 0);
            jn_pal_load();
            dmaCopy(kk(pal_jn), BG_PALETTE_SUB, 256 * 2);
            jn_scroll = 0;
            draw_jine();
        }
        break;

    case IOF_D28J:
    case IOF_D29J: {
        if (io_opc >= 0) break;            /* parada: esperando a resposta */
        int d29 = (io_fase == IOF_D29J);
        int n = d29 ? N_IO_D5 : N_IO_D4;
        // As seis primeiras falas vem ANTES da coluna do surto; o resto so
        // depois de o jogador clicar nela.
        if (!d29 && !io_hakfeito) n = 6;
#if IO_CURTO
        // TESTE: conversas curtas, so para alcancar o fim da cadeia depressa e
        // bissectar o travamento. Fora da caca ao bug isto fica em ZERO.
        if (n > 4) n = 4;
#endif
        const char *const *tab = d29 ? io_d5 : io_d4;
        if (io_fala >= n) {
            // acabou a conversa do dia
            if (!d29 && !io_hakfeito) {
                // A cena PARA aqui. Os atalhos viram a coluna do surto e o
                // jogo espera - e o unico momento do final em que quem decide
                // quando seguir e o jogador.
                io_fase = IOF_D28H; io_vbl = vbl_count;
                io_hakkyo = 1;
                bgm_outra("bgm_chime.raw");    /* BGM_chime, em laco */
                rot_atalhos = (1 << N_APPS) - 1;
                state = ST_IO; t = 0;
                io_pal();
                io_desenha();
            } else if (!d29) {
                // Acabada a conversa ela abre o Poketter e dispara cinco posts.
                io_fase = IOF_TW28; io_vbl = vbl_count;
                io_tw = 0;
                tw_visto = 1; tw_drag = 0; tw_page = 0; tw_out = 0;
                state = ST_TWEET; t = 0;
                io_posta(0);
            } else {
                io_fase = IOF_D29; io_vbl = vbl_count;
                state = ST_IO; t = 0;
                io_preto = 1;
                io_desenha();
            }
            break;
        }
        // A tela virando, no dia 29: ela cai ENTRE as falas, e nao depois da
        // conversa. Duas falas por virada, e a virada dura poucos quadros.
        if (d29 && io_flip) {          /* so com IO_FLIP_OK ligado */
            if ((int)(vbl_count - io_jvbl) > 6) {
                io_flip = 0; draw_jine();
            }
            break;
        }
        if ((int)(vbl_count - io_jvbl) < jn_espera(tab[io_fala]) && !jn_pula)
            break;
        io_jvbl = vbl_count;
        // Scenario_horror_day4_day: PlayAnim("vomiting1") antes da primeira
        // fala e "vomiting2" antes da segunda. Depois ela volta ao rosto do
        // surto e fica nele o resto do final.
        if (!d29 && !io_hakfeito) {
            if (io_fala <= 1) {
                // PlayAnim: uma vez so, e volta para a base.
                anim_forca(ANIM_VOMIT);
                io_volta = ame_anims[ANIM_VOMIT].len;
            } else if (anim_i != ANIM_CRAZY) {
                anim_forca(ANIM_CRAZY);
            }
        }
        jn_add(0, JK_IO, d29 ? IO_D29 + io_fala : io_fala, 0, 0);
        sfx(SND_JINE_RECEIVE);
        jn_scroll = 0;
        draw_jine();
        // ha resposta a dar depois desta fala?
        {
            int nop = d29 ? N_IO_D5_OP : N_IO_D4_OP;
            const io_opc_t *op = d29 ? io_d5_op : io_d4_op;
            for (int i = 0; i < nop; i++)
                if (op[i].depois == io_fala) {
                    io_opc = i;
                    jn_resv = jn_resv_opc(1);
                    draw_jine();
                    break;
                }
        }
        io_fala++;
        // As viradas do dia 29 caem em falas DETERMINADAS, nao de tantas em
        // tantas: depois da LINE002, da LINE006 e da LINE008. A quarta - tres
        // seguidas - vem depois da resposta da LINE014 e mora no IOF_D29.
        if (IO_FLIP_OK && d29 && io_opc < 0) {
            static const uint8_t VIRA_EM[3] = { 2, 6, 8 };
            for (int i = 0; i < 3; i++)
                if (io_fala == VIRA_EM[i]) {
                    io_flip = 1;
                    draw_jine();
                    io_vira_tela();
                    break;
                }
        }
        break;
    }

    case IOF_D28H:
        // Nada acontece sozinho: a campainha fica em laco e o jogo espera.
        break;

    case IOF_D28G: {
        // A subida do GoCrazy (1,2 s) vem antes de tudo.
        int dq = dt_v - 72;
        if (dq < 0) break;
        if (dq == 0) {
            // SetBaseAnim("stream_ame_idle_happy_d"): ela volta a sentar QUIETA,
            // e e assim que ela fica pelo resto do final.
            anim_forca(ANIM_HAPPY_D);
            io_agua = 1;               /* EndingCover/water: SetActive(true) */
            bgm_outra("bgm_horror.raw");   /* BGM_horrornoise_A */
        }
        // DORotate(2.6 graus, 0.2 s, OutBounce): entra rapido e quica duas
        // vezes antes de assentar. 0,2 s sao 12 quadros; o quique se estende
        // um pouco mais para dar de ver.
        if (dq <= 30) {
            static const int8_t QUIQUE[31] = {
                 10, 30, 55, 80, 100, 112, 118, 116, 108,  98,
                 90,  86,  86,  90,  96, 102, 105, 104, 101,  98,
                 96,  96,  98, 100, 101, 101, 100, 100, 100, 100, 100
            };
            io_giro = QUIQUE[dq];
            io_desenha();
        } else if (dq == 31) {
            io_giro = 100;
            io_desenha();
        }
        // O original segura 3 s com a mesa ja torta antes de a conversa voltar
        // (`await DelaySkippable(3000)`). Sem essa pausa o quique passa tao
        // depressa que nem se ve que a mesa entortou.
        if (dq > 200) {
            // e a conversa volta, da fala 7 em diante
            io_hakfeito = 1;
            io_fase = IOF_D28J; io_vbl = vbl_count;
            io_jvbl = vbl_count;
            state = ST_JINE; t = 0;
            jn_pal_load();
            dmaCopy(kk(pal_jn), BG_PALETTE_SUB, 256 * 2);
            jn_scroll = 0;
            draw_jine();
        }
        break;
    }

    case IOF_TW28:
        // Constants.SLOW entre um post e outro; o tw_frame anda no ST_TWEET.
        if (dt_v > 0 && (dt_v % 180) == 0) {
            if (++io_tw < N_KOWAI_POST) {
                io_posta(io_tw);
            } else {
                tw_ov_k = tw_ov_a = -1;
                tl_on = 0;              /* a linha do tempo sai de cena */
                // haishin_horror_day4, "Diagram of the Body". A agua segue por
                // cima da transformacao, como no original; ela so sai da camada
                // da legenda quando a live comeca (io_pre_live).
                io_fase = IOF_H28; io_vbl = vbl_count;
                live_sel = scr_live = LIVE_H28;
                // SetShader(Psyche) + SetShaderWeight(1) + ResetShaderCalmly
                som_reset();
                som_efeito(SOM_PSY, 1000, 1000, 0, 0);
                bgm_band = 1;
                enter_bank();
            }
        }
        break;

    case IOF_POEMA: {
        int n = 0;
        while (io_poema[io_pnum][n]) n++;
        // Seis quadros por caractere. Medido no original: uma linha a cada
        // ~4 s e o poema inteiro em ~32 s. Com dois quadros saia em 10 s, e o
        // texto atropelava a cena.
        int quer = dt_v / 6;
        if (quer > n) quer = n;
        io_pch = quer;
        io_desenha();                  /* o fundo se mexe: redesenha sempre */
        if (io_pch >= n &&
            dt_v > n * 6 + 6 + (io_pnum ? IO_POEMA2_HOLD : IO_POEMA_HOLD)) {
            if (io_pnum == 0) {
                io_pnum = 1; io_pch = 0; io_vbl = vbl_count;
                io_desenha();
            } else {
                // Dia 29: a CONVERSA primeiro; as viradas de tela caem no meio
                // dela, e so depois vem o Yugami.
                io_fase = IOF_D29J; io_vbl = vbl_count;
                io_fala = 0; io_opc = -1; io_jvbl = vbl_count;
                bgm_outra("bgm_horror.raw");   /* day5: BGM_horrornoise_A */
                io_preto = 1;
                jn_add(0, JK_SEP, 0, 0, 0);
                io_cartao(29, 1);
            }
        }
        break;
    }

    case IOF_D29: {
        // As ultimas viradas, ja fora da conversa: 100/100/100 alternando.
        static const int16_t VIRA[5][2] = {
            {  60,  3 }, { 150, 1 }, { 240, 1 }, { 330, 6 }, { 360, 6 }
        };
        int quer = 0;
        for (int i = 0; i < 5; i++)
            if (dt_v >= VIRA[i][0] && dt_v < VIRA[i][0] + VIRA[i][1]) quer = 1;
        // Virar NAO e redesenhar: e espelhar o que ja esta no buffer. Virar
        // de novo devolve o original. Chamar o io_desenha aqui refazia a tela
        // inteira a cada troca, o que alem de caro era o que derrubava o ARM9.
        if (IO_FLIP_OK && quer != io_flip) { io_flip = quer; io_vira_tela(); }
        if (dt_v > 450) {
            io_fase = IOF_YUGAMI; io_vbl = vbl_count;
            io_flip = 0;
            // O Yugami nao tem ramo no ShaderAudioFader: e so imagem, e a
            // musica segue limpa (conferido no video). O port arrastava o tom
            // aqui - era invencao.
            io_desenha();
        }
        break;
    }

    case IOF_YUGAMI:
        // DOTween.To(weight -> 1f, 2.2f).SetEase(OutExpo): sobe rapido e
        // desacelera. 2,2 s = 132 quadros.
        if (dt_v < 132) {
            if (IO_FLIP_OK && (dt_v % 6) == 0) { io_flip ^= 1; io_vira_tela(); }
        } else {
            // Action_HaishinDark: a transmissao escura antes do cartao.
            io_fase = IOF_DARK; io_vbl = vbl_count;
            io_flip = 0;
            bgm_warp = 0; bgm_band = 0;
            bgm_outra("bgm_horrorb.raw");  /* haishin_horror_day5: horrornoise_B */
            sfx(SND_UI_CONFIRM);
            state = ST_IO; t = 0;
            io_chou_i = -1;
            io_agua = 0;               /* water: SetActive(false), no dia 29 */
            // Desligada AQUI, e nao pelo io_agua_passo: nesta fase ele nao roda
            // (o retrato e dono da tela de cima), e a linha ficava gravada na
            // camada de cima pelo resto do jogo - ate na tela de aviso.
            io_agua_liga(0);
            io_retrato();              /* a imagem que fecha o final */
            io_pal();
            io_desenha();
        }
        break;

    case IOF_DARK: {
        // As dez legendas do haishin_horror_day5, uma a cada 2,5 s, com um
        // respiro antes da primeira - o retrato tem de ser visto sozinho.
        int linha = (dt_v - 90) / 150;
        if (linha >= N_IO_CHOU) linha = N_IO_CHOU - 1;
        if (linha < 0) linha = -1;
        if (linha != io_chou_i) { io_chou_i = linha; io_desenha(); }
        else if ((dt_v % 30) == 0) io_desenha();      /* o ponto piscando */
        if (dt_v > 90 + 150 * N_IO_CHOU + 150) {
            io_fase = IOF_FIM;
            io_on = 0;
            io_sangue = 0;
            som_reset();
            if (agua_viva) io_agua_liga(0);   /* nada do final sobra na tela */
            enter_gameover(FIM_KOWAIINTERNET);
        }
        break;
    }
    }
}

static void enter_pill(void)
{
    state = ST_PILL; t = 0;
    pl_sel = 0; pl_dose = 0; pl_shake = 0;
    memcpy(pal_pill, pill_pal, 256 * 2);
    pal_pill[C_PANELBG] = ARGB16(1, 21, 26, 30);
    pal_pill[C_PANELED] = ARGB16(1, 13, 19, 26);
    pal_pill[C_DOWN]    = ARGB16(1, 30, 7, 9);
    pal_pill[C_UP]      = ARGB16(1, 6, 12, 30);
    pal_pill[C_SEL]     = ARGB16(1, 31, 14, 24);
    pal_pill[C_TEXT]    = ARGB16(1, 7, 5, 14);
    pal_pill[C_PANEL]   = ARGB16(1, 18, 14, 28);
    pal_pill[C_BAR]     = ARGB16(1, 31, 31, 31);
    sfx(SND_UI_CLICK);
    draw_pill();
}

// A paleta embaralhada: gira o bloco da arte e, no auge, troca vermelho por
// azul. E o que da para fazer no lugar de um shader.
static void glitch_pal(uint16_t *dst, const uint16_t *src, int g)
{
    int rot = g ? 1 + (g * (int)((vbl_count >> 1) & 31)) / 255 : 0;
    int swap = (g > 150) && (((vbl_count >> 2) & 3) == 0);
    for (int i = 0; i < 256; i++) {
        uint16_t c = (rot && i >= 1 && i < 235)
                   ? src[1 + ((i - 1 + rot) % 234)] : src[i];
        int r = c & 31, gg = (c >> 5) & 31, b = (c >> 10) & 31;
        if (swap) { int tmp = r; r = b; b = tmp; }
        dst[i] = (uint16_t)(0x8000 | (b << 10) | (gg << 5) | r);
    }
}

// Faixas horizontais deslizando: a imagem "rasga" como uma fita ruim.
static void glitch_copy(uint8_t *dst, const uint8_t *src, int g)
{
    int y = 0;
    while (y < 192) {
        int h = 4 + (rand() & 15);
        if (y + h > 192) h = 192 - y;
        int off = 0;
        if (g && (rand() % 100) < g / 3)
            off = (rand() % (2 + g / 5)) - (g / 10);
        int o = ((off % 256) + 256) % 256;
        for (int r = 0; r < h; r++) {
            const uint8_t *sp = src + (y + r) * 256;
            uint8_t *dp = dst + (y + r) * 256;
            if (!o) { memcpy(dp, sp, 256); continue; }
            memcpy(dp, sp + 256 - o, o);
            memcpy(dp + o, sp, 256 - o);
        }
        y += h;
    }
}

static void enter_drug(void)
{
    state = ST_DRUG; t = 0;
    dr_t = 0;
    dr_vbl0 = vbl_count;
    dr_fim = 0;
    dr_pill = pl_sel;
    dr_od = pill_is_od();
    dr_fx = DR_FX[dr_pill];
    // A filmagem real. O original carrega o clipe ANTES (eizo.Prepare()) e so
    // manda tocar quando o shader chega ao auge; aqui o clipe e aberto agora e
    // o quadro zero fica marcado para DR_ANIM + DR_RAMP a frente, que e o
    // instante exato do eizo.Play().
    pv_on = 0; pv_q = 0; pv_pix = 0;
    if (dr_od && dr_fx == FX_PSY) {
        // Random.Range(1,33): o original sorteia entre 32 videos. Aqui sao os
        // cinco que couberam - ver tools/mkpsyche.py.
#if PSY_DEMO
        pv_on = psy_vid_abre(n_psy % 5, pv_pal) > 0;
#else
        pv_on = psy_vid_abre(rand() % 5, pv_pal) > 0;
#endif
        pv_vbl = vbl_count + DR_ANIM + DR_RAMP;
    }
    live_open();
    live_set_clip(DR_CLIP[dr_pill], 0);
    draw_desktop();                    /* a area de trabalho por baixo */
    dt_pal = pal_bottom;
    memcpy(tr_buf, dt_buf, 256 * 192); /* retrato limpo, para entortar depois */
    if (DR_SE[dr_pill]) sfx(DR_SE[dr_pill]);
}

static void end_drug(void)
{
    if (dr_fim) return;
    dr_fim = 1;
    bgm_warp = 0;
    pill_fx_t e = dr_od ? pill_od[dr_pill][pill_tier()] : pill_mod[dr_pill];
    stress   += e.stress;
    darkness += e.yami;
    clamp_stats();
    {   // So a dose exagerada conta como "Impact"; a recomendada nao sobe nada.
        static const uint8_t PL_JK[PILL_N] = { JK_OD_PILL, JK_OD_PILL,
                                               JK_OD_HIPU, JK_HAPPA, JK_PSYCHE };
        acao_bonus(dr_od ? PL_JK[dr_pill] : 0, 0);
    }
#if PSY_DEMO
    time_pend += (dr_fx == FX_PSY) ? 0 : e.time;
#else
    time_pend += e.time;
#endif
    {
        int d2[N_STATS] = { 0, e.stress, 0, e.yami };
        tm_queue(d2);
    }
    jn_recv();
    anim_randomize();
    dirty = 1;
    dt_pal = bottom_pal;
    dmaCopy(kk(pal_bottom), BG_PALETTE_SUB, 256 * 2);
    tw_out = dr_od ? tw_grupo(DR_PAGE[dr_pill], DR_PAGE_N[dr_pill])
                   : tw_grupo(TWP_MED, TWP_MED_N);
    // Os aneis do Magic Paper acabam e pronto: nada dele fica tremendo por cima
    // do Poketter, e a paleta dele deixaria o Tweeter ilegivel. Os outros
    // seguem, que e o ResetShaderCalmly do jogo.
    gl_t = (dr_od && dr_fx != FX_PSY) ? GL_FADE : 0;
    // O Magic Paper e o unico que deixa marca na MUSICA. O ramo Psyche do
    // ShaderAudioFader nao volta ao neutro com o peso em zero: o passa-baixa
    // fica em 2 kHz e o passa-alta em 1 kHz, fixos. So o ResetShader - a virada
    // do periodo do dia, ou o fim da live de um final - devolve o som.
    // psycheCount++: cinco usos e o Rainbow Girl, ao anoitecer.
    // isTodayGangimari: toda overdose, o Magic Smoke e o Magic Paper. A dose
    // recomendada nao conta.
    if (dr_od) chapada = 1;
    if (dr_fx == FX_PSY) {
        bgm_band = 1; psy_glow = PSY_GLOW; n_psy++;
        psy_vid_fecha();          /* o cartao volta a ficar livre */
        pv_on = 0; pv_pix = 0;
    }
    enter_tweet();
}

static int pill_livre(int i)
{
#if PILL_TODOS
    (void)i; return 1;
#else
    return darkness >= pill_yami[i];
#endif
}

// Faixa de Mental Darkness, igual ao switch do CommandManager.
static int pill_tier(void)
{
    return darkness < 20 ? 0 : darkness < 40 ? 1 : darkness < 60 ? 2
         : darkness < 80 ? 3 : 4;
}

static pill_fx_t pill_efeito(void)
{
    if (!pill_is_od()) return pill_mod[pl_sel];
    return pill_od[pl_sel][pill_tier()];
}

static void draw_pill(void)
{
    char b[12];
    uint8_t *vram = sub_gfx;
    sub_gfx = dt_buf;
    fill_b(sub_gfx, 0, 0, 256, 192, C_PANELBG);

    fill_b(sub_gfx, 0, 0, 256, 12, C_PANEL);
    text_b(sub_gfx, 4, 2, "Medication", C_BAR);
    botao_x(sub_gfx, XB_X, XB_Y, C_BAR);

    // --- embalagem: o fundo vazio e as doses que ainda estao dentro ------
    int sx = PL_SPR_X + (pl_shake ? ((pl_shake / 2) % 3) - 1 : 0);
    pill_blit(pill_base[pl_sel], PILL_BW, PILL_BH, sx, PL_SPR_Y);
    int restam = pill_slots[pl_sel] - pl_dose;
    for (int i = 0; i < restam && i < PILL_MAX; i++) {
        const pill_layer_t *L = &pill_layer[pl_sel][i];
        if (!L->w) continue;
        pill_blit(L->px, L->w, L->h, sx + L->x, PL_SPR_Y + L->y);
    }

    // --- bula -----------------------------------------------------------
    int cols = (250 - PL_TXT_X) / FONT_W;
    int y = 16;
    text_b(sub_gfx, PL_TXT_X, y, pill_name[pl_sel], C_SEL);       y += 12;
    text_b(sub_gfx, PL_TXT_X, y, pill_dose_txt[pl_sel], C_PANELED); y += 11;
    y += text_wrap(PL_TXT_X, y, cols, pill_eff[pl_sel], C_TEXT) * 9 + 1;
    y += text_wrap(PL_TXT_X, y, cols, pill_side[pl_sel], C_TEXT) * 9 + 3;
    for (int x = PL_TXT_X; x < 250; x++) pxb(sub_gfx, x, y, C_PANELED);
    y += 7;

    // Sem dose escolhida a coluna mostra o bilhete dela; com dose, os efeitos.
    if (pl_dose == 0) {
        y += text_wrap(PL_TXT_X, y, cols, pill_memo[pl_sel], C_PANELED) * 9 + 6;
        text_b(sub_gfx, PL_TXT_X, y, "Tap the pack.", C_SEL);
    } else {
        pill_fx_t e = pill_efeito();
        if (e.stress) { draw_stat_delta(PL_TXT_X - 6, y, "Stress", stress, e.stress); y += 22; }
        if (e.yami)   { draw_stat_delta(PL_TXT_X - 6, y, "Darkness", darkness, e.yami); y += 24; }
        int ny = daypart + e.time;
        const char *dst = (ny >= 3) ? "Tomorrow" : DAYPART[ny];
        text_b(sub_gfx, PL_TXT_X, y, DAYPART[daypart], C_TEXT);
        for (int i = 0; i < e.time; i++) arrow_r(PL_TXT_X + 54 + i * 9, y, C_TEXT);
        text_b(sub_gfx, 250 - textw(dst), y, dst, C_TEXT);
        if (pill_is_od())
            text_b(sub_gfx, PL_TXT_X, y + 14, "OVER THE DOSE", C_DOWN);
        {   // O "!" vive aqui embaixo, junto do custo de tempo: colado no nome
            // do remedio ele nao tinha onde caber.
            static const uint8_t PL_JK2[PILL_N] = { JK_OD_PILL, JK_OD_PILL,
                                                    JK_OD_HIPU, JK_HAPPA,
                                                    JK_PSYCHE };
            if (chip_espera(PL_JK2[pl_sel])) {
                chip_marca(sub_gfx, PL_TXT_X, y + 26);
                text_b(sub_gfx, PL_TXT_X + 12, y + 27, "stream idea", C_SEL);
            }
        }
    }

    // --- rodape ----------------------------------------------------------
    fill_b(sub_gfx, 0, PL_BAR_Y, 256, 14, C_PANEL);
    text_b(sub_gfx, 4, PL_BAR_Y + 3, "DOSE", C_BAR);
    utoa_r((unsigned)pl_dose, b);
    text_b(sub_gfx, 4 + 5 * FONT_W, PL_BAR_Y + 3, b, C_BAR);
    if (pl_dose) text_b(sub_gfx, 60, PL_BAR_Y + 3, "A take", C_BAR);
    {   // quantos remedios estao destravados
        int n = 0;
        for (int i = 0; i < PILL_N; i++) if (pill_livre(i)) n++;
        if (n > 1) text_b(sub_gfx, 130, PL_BAR_Y + 3, "Y next", C_BAR);
        utoa_r((unsigned)(pl_sel + 1), b);
        text_b(sub_gfx, 210, PL_BAR_Y + 3, b, C_BAR);
        text_b(sub_gfx, 210 + FONT_W, PL_BAR_Y + 3, "/", C_BAR);
        utoa_r((unsigned)n, b);
        text_b(sub_gfx, 210 + 2 * FONT_W, PL_BAR_Y + 3, b, C_BAR);
    }

    sub_gfx = vram;
    dt_pend = 1;
    dt_pal = pal_pill;
}

static void pill_blit(const uint8_t *p, int w, int h, int x, int y)
{
    for (int r = 0; r < h; r++)
        for (int c = 0; c < w; c++) {
            uint8_t v = p[r * w + c];
            if (v) px(x + c, y + r, v);
        }
}

static void fx_pal(uint16_t *dst, const uint16_t *src, int g)
{
    if (dr_fx == FX_PSY) {
        // A arte quase some e os 15 ultimos indices viram a rampa do arco-iris
        // que desenha os aneis.
        for (int i = 0; i < 240; i++) {
            uint16_t c = src[i];
            int r = (c & 31) / 4, gg = ((c >> 5) & 31) / 4, b = ((c >> 10) & 31) / 4;
            dst[i] = (uint16_t)(0x8000 | (b << 10) | (gg << 5) | r);
        }
        // E a filmagem entra nos indices baixos, por cima do que sobrou da
        // arte escurecida.
        if (pv_on)
            for (int i = 0; i < PSY_VID_NCOR; i++) dst[i] = pv_pal[i];
        for (int i = 0; i < PSY_N; i++) {
            int h = i * 6 * 64 / PSY_N;         /* volta inteira em 64 passos */
            int r = 16 + (SN(h) * 15 >> 7);
            int gg = 16 + (SN(h + 21) * 15 >> 7);
            int b = 16 + (SN(h + 42) * 15 >> 7);
            dst[PSY0 + i] = (uint16_t)(0x8000 | (b << 10) | (gg << 5) | r);
        }
        return;
    }
    for (int i = 0; i < 256; i++) {
        uint16_t c = src[i];
        int r = c & 31, gg = (c >> 5) & 31, b = (c >> 10) & 31;
        switch (dr_fx) {
        case FX_OD:
            // franja de cor: vermelho e azul vem de indices vizinhos da arte,
            // que e o mais perto de aberracao cromatica que da para fazer com
            // uma paleta so
            if (i >= 1 && i < 235) {
                int k = 6 + (g >> 6);
                r  =  src[1 + ((i - 1 + 234 - k) % 234)] & 31;
                b  = (src[1 + ((i - 1 + k) % 234)] >> 10) & 31;
            }
            r  += (31 - r)  * g / 300;      /* estoura para o branco */
            gg += (31 - gg) * g / 300;
            b  += (31 - b)  * g / 300;
            break;
        case FX_OD2: {
            int y = (r * 77 + gg * 151 + b * 28) >> 8;
            r  += (y - r)  * g / 280;       /* desbota */
            gg += (y - gg) * g / 280;
            b  += (y - b)  * g / 280;
            r  += (31 - r)  * g / 900;
            gg += (31 - gg) * g / 900;
            b  += (31 - b)  * g / 900;
            break; }
        case FX_OD3:
            r  += (31 - r)  * g / 500;
            gg += (31 - gg) * g / 500;
            b  += (31 - b)  * g / 500;
            break;
        case FX_WEED:
            r  += (31 - r)  * g / 380;
            gg += (31 - gg) * g / 380;
            b  += (31 - b)  * g / 420;      /* o azul sobe menos: fica quente */
            break;
        }
        if (r > 31) r = 31; if (gg > 31) gg = 31; if (b > 31) b = 31;
        if (r < 0) r = 0; if (gg < 0) gg = 0; if (b < 0) b = 0;
        dst[i] = (uint16_t)(0x8000 | (b << 10) | (gg << 5) | r);
    }
}

// A geometria: cada linha da imagem sai de um lugar um pouco diferente.
static void fx_warp(uint8_t *dst, const uint8_t *src, int g, int t)
{
    for (int y = 0; y < 192; y++) {
        int off = 0, sy = y;
        switch (dr_fx) {
        case FX_OD:
            off = SN(t * 3 + y * 3) * g / (127 * 14);
            break;
        case FX_OD2:
            off = ((int)(rand() & 3) - 1) * (g > 120 ? 1 : 0);
            break;
        case FX_OD3:                        /* entorta de verdade */
            off = SN(t * 2 + y * 4) * g / (127 * 4);
            sy  = y + SN(t * 3 + y * 2) * g / (127 * 22);
            break;
        case FX_WEED:
            off = SN(t + y * 2) * g / (127 * 20);
            break;
        }
        if (sy < 0) sy = 0;
        if (sy > 191) sy = 191;
        const uint8_t *sp = src + sy * 256;
        uint8_t *dp = dst + y * 256;
        int o = ((off % 256) + 256) % 256;
        if (!o) { memcpy(dp, sp, 256); continue; }
        memcpy(dp, sp + 256 - o, o);
        memcpy(dp + o, sp, 256 - o);
    }
}

// Confete do Dylsem e os quadradoes do Magic Smoke.
static void fx_blocos(uint8_t *d, int g, int t)
{
    if (dr_fx == FX_OD2) {
        int n = g / 3;
        for (int i = 0; i < n; i++) {
            int x = rand() % 250, y = rand() % 187;
            int w = 3 + (rand() & 3), h = 2 + (rand() & 2);
            uint8_t c = (uint8_t)(1 + rand() % 200);
            for (int r = 0; r < h; r++) memset(d + (y + r) * 256 + x, c, w);
        }
    } else if (dr_fx == FX_WEED) {
        for (int i = 0; i < 12; i++) {
            int sz = 10 + ((i * 7) % 12);
            int x = (i * 53 + (SN(t + i * 9) >> 4)) % (256 - sz);
            int y = 190 - ((t * 2 + i * 61) % (190 + sz));
            if (y < 0 || y + sz > 192) continue;
            uint8_t c = (uint8_t)(1 + ((i * 37 + t / 40) % 200));
            for (int r = 0; r < sz; r++) memset(d + (y + r) * 256 + x, c, sz);
        }
    }
}

// Os aneis de interferencia do Magic Paper: dois focos andando pela tela e a
// soma das distancias ao quadrado colorida numa rampa que da a volta. Calculado
// em blocos de 2x2 - os aneis sao grandes e ninguem nota.
static void fx_psyche(uint8_t *d, int t)
{
    static int dxq[128];
    int cx1 = 64 + (SN(t / 3) * 40 >> 7), cy1 = 48 + (SN(t / 4 + 16) * 30 >> 7);
    int cx2 = 64 - (SN(t / 2 + 21) * 46 >> 7), cy2 = 48 - (SN(t / 5 + 40) * 34 >> 7);
    for (int y = 0; y < 96; y++) {
        int dy1 = y - cy1, dy2 = y - cy2;
        int q1 = dy1 * dy1, q2 = dy2 * dy2;
        for (int x = 0; x < 128; x++) {
            int a = x - cx1, b = x - cx2;
            dxq[x] = a * a + q1 + ((b * b + q2) >> 1);
        }
        uint8_t *r0 = d + (y * 2) * 256, *r1 = r0 + 256;
        for (int x = 0; x < 128; x++) {
            uint8_t c = (uint8_t)(PSY0 + (((dxq[x] >> 5) + t) % PSY_N));
            r0[x * 2] = r0[x * 2 + 1] = c;
            r1[x * 2] = r1[x * 2 + 1] = c;
        }
    }
}

/* Os mesmos aneis, mas so em METADE dos blocos: no original o Psyche e um
   pos-efeito e a filmagem aparece POR BAIXO dele. Escrevendo os aneis inteiros
   ela sumiria. */
static void fx_psyche_meio(uint8_t *d, int t, int g)
{
    /* ResetShaderCalmly: passados os 3 s de auge o peso cai ao longo de 16 s, e
       com ele a COBERTURA dos aneis - e assim que a filmagem vai aparecendo.
       A matriz ordenada decide quem sai primeiro, sem sorteio e sem memoria. */
    static const uint8_t BAYER[16] = {
         0,  8,  2, 10, 12,  4, 14,  6,
         3, 11,  1,  9, 15,  7, 13,  5
    };
    static int dxq[128];
    int cx1 = 64 + (SN(t / 3) * 40 >> 7), cy1 = 48 + (SN(t / 4 + 16) * 30 >> 7);
    int cx2 = 64 - (SN(t / 2 + 21) * 46 >> 7), cy2 = 48 - (SN(t / 5 + 40) * 34 >> 7);
    for (int y = 0; y < 96; y++) {
        int dy1 = y - cy1, dy2 = y - cy2;
        int q1 = dy1 * dy1, q2 = dy2 * dy2;
        for (int x = 0; x < 128; x++) {
            int a = x - cx1, b = x - cx2;
            dxq[x] = a * a + q1 + ((b * b + q2) >> 1);
        }
        uint8_t *r0 = d + (y * 2) * 256, *r1 = r0 + 256;
        const uint8_t *bl = BAYER + ((y & 3) << 2);
        for (int x = 0; x < 128; x++) {
            if (bl[x & 3] * 17 >= g) continue;
            uint8_t c = (uint8_t)(PSY0 + (((dxq[x] >> 5) + t) % PSY_N));
            r0[x * 2 + (y & 1)] = c;         /* xadrez: um de cada dois */
            r1[x * 2 + 1 - (y & 1)] = c;
        }
    }
}

/* A transformacao dos dias 27 e 28 do INTERNET OVERDOSE, debaixo dos efeitos
   que estao no ar (ver tools/patch_bank_fx.py). Devolve 1 se tratou o quadro:
   ai quem vai para a tela e o mt_buf, com a pal_bk. */
#define BK_VERMELHO 235
#define BK_ESCURO   237          /* o 236 e o IO_AGUA: a linha d'agua */
static uint16_t pal_bk[256];
static uint16_t pal_bk2[256];    /* a de baixo, com a rampa dos aneis */
static int bk_pal_pend = 0;

static void bk_rampa(uint16_t *pal)
{
    for (int i = 0; i < PSY_N; i++) {
        int h = i * 6 * 64 / PSY_N;
        int r = 16 + (SN(h) * 15 >> 7);
        int gg = 16 + (SN(h + 21) * 15 >> 7);
        int b = 16 + (SN(h + 42) * 15 >> 7);
        pal[PSY0 + i] = (uint16_t)(0x8000 | (b << 10) | (gg << 5) | r);
    }
}

/* A tela de baixo durante essas transformacoes. No original o efeito cobre a
   tela INTEIRA; a "foto" escurecida da mesa que as outras transformacoes usam
   apagava isso - no dia 27 a tela de baixo voltava a mesa normal no meio do
   vermelho.
     27 - a mesa vermelha do Self-Destruct (MainPanel.color = vermelho), com o
          glitch sacudindo a barra de tarefas;
     28 - a mesa preta do dia 28, cinza no comeco e com os mesmos aneis de cima
          depois, sumindo junto. */
static void io_bank_baixo(int f, int g)
{
    if (io_fase == IOF_H27) {
        draw_desktop();
        for (int y = 0; y < TASKBAR_Y; y++) memset(dt_buf + y * 256, IO_OLHO, 256);
        int y = TASKBAR_Y;
        while (y < 192) {
            int h = 2 + rand() % 6;
            int dx = (rand() % 3 == 0) ? 0 : (rand() % 17) - 8;
            for (int k = 0; k < h && y < 192; k++, y++) {
                uint8_t *d = dt_buf + y * 256;
                if (dx > 0) { memmove(d + dx, d, 256 - dx); memset(d, IO_OLHO, dx); }
                else if (dx < 0) { memmove(d, d - dx, 256 + dx);
                                   memset(d + 256 + dx, IO_OLHO, -dx); }
            }
        }
        io_pal();
        dt_pal = pal_bottom; dt_pend = 1;
        return;
    }
    io_desenha();                        /* a mesa preta, a chuva de DIE */
    memcpy(pal_bk2, pal_bottom, 256 * 2);
    if (f < 18) {
        for (int i = 1; i < 256; i++) {
            uint16_t c = pal_bk2[i];
            int r = c & 31, gg = (c >> 5) & 31, b = (c >> 10) & 31;
            int l = (r * 5 + gg * 9 + b * 2) >> 4;
            pal_bk2[i] = ARGB16(1, l, l, l);
        }
    } else {
        bk_rampa(pal_bk2);
        fx_psyche_meio(dt_buf, (int)vbl_count + 7, g);
    }
    dt_pal = pal_bk2; dt_pend = 1;
}

static int io_bank_fx(int f)
{
    if (!io_on || (io_fase != IOF_H27 && io_fase != IOF_H28)) return 0;
    const uint8_t *src = frame_ram();
    const uint16_t *p = bank_pal(f);
    if (!p) return 0;
    int n = bank_count();
    if (n < 2) n = 2;
    int bk_g = 0;                        /* cobertura dos aneis do dia 28 */
    if (f >= 18) {
        bk_g = 255 - (255 * (f - 18)) / (n - 18);
        if (bk_g < 0) bk_g = 0;
    }
    if (io_fase == IOF_H27) {
        // Invert: cada cor da arte vira o seu negativo.
        for (int i = 0; i < 256; i++)
            pal_bk[i] = (uint16_t)(0x8000 | ((~p[i]) & 0x7FFF));
        pal_bk[BK_VERMELHO] = ARGB16(1, 28, 2, 3);
        // WristCut: faixas de altura e deslocamento sorteados a cada quadro;
        // o que sobra na ponta da faixa e o vermelho da mesa.
        int y = 0;
        while (y < 192) {
            int h = 3 + rand() % 12;
            int dx = (rand() % 4 == 0) ? 0 : (rand() % 33) - 16;
            for (int k = 0; k < h && y < 192; k++, y++) {
                uint8_t *d = mt_buf + y * 256;
                const uint8_t *o = src + y * 256;
                if (dx >= 0) {
                    memset(d, BK_VERMELHO, dx);
                    memcpy(d + dx, o, 256 - dx);
                } else {
                    memcpy(d, o - dx, 256 + dx);
                    memset(d + 256 + dx, BK_VERMELHO, -dx);
                }
            }
        }
        // A janela da transformacao no meio da tela vermelha, com as bordas
        // rasgadas pelo mesmo glitch.
        for (int yy = 0; yy < 192; yy++) {
            uint8_t *d = mt_buf + yy * 256;
            if (yy < 16 || yy >= 176) { memset(d, BK_VERMELHO, 256); continue; }
            int e = 18 + (rand() % 7) - 3;
            memset(d, BK_VERMELHO, e);
            memset(d + 256 - e, BK_VERMELHO, e);
        }
    } else {
        memcpy(mt_buf, src, 256 * 192);
        for (int i = 0; i < 256; i++) pal_bk[i] = p[i];
        if (f < 18) {
            // O primeiro segundo e meio: cinza e chuviscado, antes dos aneis.
            for (int i = 1; i < 235; i++) {
                uint16_t c = p[i];
                int r = c & 31, gg = (c >> 5) & 31, b = (c >> 10) & 31;
                int l = (r * 5 + gg * 9 + b * 2) >> 4;
                pal_bk[i] = ARGB16(1, l, l, l);
            }
            pal_bk[BK_ESCURO] = ARGB16(1, 6, 6, 7);
            for (int yy = rand() % 3; yy < 192; yy += 3)
                for (int x = rand() % 4; x < 256; x += 2 + rand() % 3)
                    mt_buf[yy * 256 + x] = BK_ESCURO;
        } else {
            // Psyche: peso 1 caindo linear ate 0 (ResetShaderCalmly, 16 s) -
            // aqui ao longo do resto da transformacao.
            bk_rampa(pal_bk);
            fx_psyche_meio(mt_buf, (int)vbl_count, bk_g);
        }
    }
    // A linha d'agua (BG2) le a paleta de cima: sem isto ela saia preta.
    pal_bk[IO_AGUA] = ARGB16(1, 31, 31, 31);
    bk_pal_pend = 1;
    mt_pend = 1;
    io_bank_baixo(f, bk_g);
    return 1;
}

/* A filmagem, dobrada de 128x96 para os 256x192 da tela. */
static void fx_video(uint8_t *d, const uint8_t *v)
{
    // Cada pixel da fonte vira um quadrado de 2x2. Escrito em MEIAS-PALAVRAS: o
    // par horizontal e sempre a mesma cor, entao sao duas escritas por pixel em
    // vez de quatro - e o ARM9 tem de fazer isso 12288 vezes por quadro, duas
    // telas, sessenta vezes por segundo.
    for (int y = 0; y < 96; y++) {
        const uint8_t *l = v + y * 128;
        uint16_t *r0 = (uint16_t *)(d + (y * 2) * 256);
        uint16_t *r1 = (uint16_t *)(d + (y * 2 + 1) * 256);
        for (int x = 0; x < 128; x++) {
            uint16_t c = (uint16_t)(l[x] * 0x0101u);
            r0[x] = c; r1[x] = c;
        }
    }
}

// Monta um quadro do efeito nas duas telas.
static void fx_quadro(int g)
{
    int t = (int)vbl_count;
    if (dr_fx == FX_PSY) {
        int com_video = 0;
        // O `pv_vbl` e o instante do eizo.Play() do original: DR_ANIM + DR_RAMP
        // depois de ela tomar. Antes disso a diferenca e NEGATIVA, e por isso a
        // conta e feita com sinal - em unsigned ela daria um numero enorme e o
        // laco tentaria descomprimir o clipe inteiro de uma vez.
        int dt_v = (int)(vbl_count - pv_vbl);
        if (pv_on && dt_v >= 0) {
            // 8 quadros por segundo: 60/8 = 7,5 vblanks.
            int q = dt_v * 8 / 60;
            while (pv_q < q) { pv_pix = psy_vid_quadro(); pv_q++; }
            if (pv_pix) {
                fx_video(mt_buf, pv_pix);
                fx_video(dt_buf, pv_pix);
                fx_psyche_meio(mt_buf, t, g);
                fx_psyche_meio(dt_buf, t + 7, g);
                com_video = 1;
            }
        }
        if (!com_video) {
            fx_psyche(mt_buf, t);
            fx_psyche(dt_buf, t + 7);
        }
    } else {
        fx_warp(mt_buf, state == ST_SURTO ? mp_buf : frame_ram(), g, t);
        fx_blocos(mt_buf, g, t);
        fx_warp(dt_buf, tr_buf, g, t + 11);
        fx_blocos(dt_buf, g, t + 11);
    }
    mt_pend = 1;
    dt_pend = 1;
    fx_pal(pal_gl_a, pal_top, g);
    fx_pal(pal_gl_b, pal_bottom, g);
    dt_pal = pal_gl_b;
    dmaCopy(kk(pal_gl_a), BG_PALETTE, 256 * 2);
}

// A cortina: as duas telas descem juntas ate quase o preto e voltam.
static void sl_cortina(int g)
{
    for (int i = 0; i < 256; i++) {
        uint16_t c = pal_top[i];
        int r = c & 31, gg = (c >> 5) & 31, b = (c >> 10) & 31;
        r -= r * g / 288; gg -= gg * g / 288; b -= b * g / 288;
        pal_gl_a[i] = (uint16_t)(0x8000 | (b << 10) | (gg << 5) | r);
        c = pal_bottom[i];
        r = c & 31; gg = (c >> 5) & 31; b = (c >> 10) & 31;
        r -= r * g / 288; gg -= gg * g / 288; b -= b * g / 288;
        pal_gl_b[i] = (uint16_t)(0x8000 | (b << 10) | (gg << 5) | r);
    }
    dt_pal = pal_gl_b;
    dmaCopy(kk(pal_gl_a), BG_PALETTE, 256 * 2);
    dmaCopy(kk(pal_gl_b), BG_PALETTE_SUB, 256 * 2);
}

static void enter_sleep(void)
{
    ev2_ult_live = 0;
    state = ST_SLEEP; t = 0;
    sl_t = 0;
    sl_vbl0 = vbl_count;
    sl_fim = 0;
    sl_dest = sl_sel;
    sl_de = daypart % 3;
    live_open();
    live_set_clip(CAM_OUT(), 0);               /* WebCamManager.GoOut() */
    draw_desktop();
    dt_pal = pal_bottom;
    sfx(SND_UI_CONFIRM);
}

static void end_sleep(void)
{
    if (sl_fim) return;
    sl_fim = 1;
    // Action_SleepToTwilight/Night/Tomorrow: todas chamam ResetShader(). E
    // DORMIR que devolve o som, nao a virada do periodo - o Magic Paper custa
    // dois blocos de tempo e, no video, a banda atravessa essa virada inteira.
    //
    // E o ResetShader apaga TODOS os Volumes, nao so o audio: o Kakusei sai
    // junto. Sem isto, quem tomava Magic Paper, recebia a iluminacao e ia
    // dormir voltava com a tela lavada para sempre. O isGedatsu fica: o final
    // segue armado, so o shader e que caiu.
    bgm_band = 0;
    kakusei = 0;
    psy_glow = 0;
    dmaCopy(kk(pal_top), BG_PALETTE, 256 * 2);
    const int8_t *e = SL_EF[sl_dest][sl_de];
    stress   += e[1];
    darkness += e[2];
    clamp_stats();
    acao_bonus(sl_dest == 2 ? JK_SLEEP_TOM : JK_SLEEP_DAY, 0);
    time_pend += e[0];
    {
        int d2[N_STATS] = { 0, e[1], 0, e[2] };
        tm_queue(d2);
    }
    // Ela NAO volta aqui. Saiu do quarto para dormir e o quarto fica vazio
    // ate o jogador apertar "Go to ..." - e a passagem de tempo que traz ela de
    // volta e que faz ela falar, nao o fim da acao.
    dirty = 1;
    dt_pal = pal_bottom;
    dmaCopy(kk(pal_bottom), BG_PALETTE_SUB, 256 * 2);
    state = ST_DESKTOP; t = 0;
    sl_vazio = 1;
    preview = -1;                    /* a janela do Sleep fecha com a acao */
}

static void nt_icone(int i, int x, int y)
{
    const uint8_t *p = net_ico + i * HANG_SZ * HANG_SZ;
    for (int r = 0; r < HANG_SZ; r++)
        for (int c = 0; c < HANG_SZ; c++)
            if (p[r * HANG_SZ + c]) px(x + c, y + r, p[r * HANG_SZ + c]);
}

// Uma linha de efeito compacta: cabe em 256 px, coisa que o painel lateral nao
// precisava fazer.
static void net_linha(int y, const char *lab, int old, int d, int max)
{
    char b[12];
    uint8_t col = d > 0 ? C_UP : C_DOWN;
    text_b(sub_gfx, 10, y, lab, C_TEXT);
    utoa_r((unsigned)old, b);
    int w = textw(b);
    text_b(sub_gfx, 110, y, b, C_TEXT);
    arrow_r(114 + w, y, C_TEXT);
    int nv = old + d;
    if (nv < 0) nv = 0;
    if (max && nv > max) nv = max;
    utoa_r((unsigned)nv, b);
    text_b(sub_gfx, 124 + w, y, b, col);
    int n = (d > 0) ? (d / 2 + 1) : (-(d / 2) + 1);
    if (n > 6) n = 6;
    for (int i = 0; i < n; i++) arrow_v(178 + i * 7, y + 1, d > 0, col);
}

static void enter_net(void)
{
    state = ST_NET; t = 0;
    nt_sel = 0;
    memcpy(pal_net, bottom_pal, 256 * 2);
    for (int i = 240; i < 256; i++) pal_net[i] = pal_bottom[i];
    sfx(SND_UI_CLICK);
    draw_net();
}

static void nr_dim(int amt)
{
    for (int i = 0; i < 256; i++) {
        uint16_t c = pal_bottom[i];
        int r = c & 31, g = (c >> 5) & 31, b = (c >> 10) & 31;
        r -= r * amt * 2 / 768; g -= g * amt * 2 / 768; b -= b * amt * 2 / 768;
        pal_dim[i] = (uint16_t)(0x8000 | (b << 10) | (g << 5) | r);
    }
    dmaCopy(kk(pal_dim), BG_PALETTE_SUB, 256 * 2);
}

// Uma lista que sobe: desenha as ultimas entradas que couberem.
static void na_lista(int topo, int fim, int n, int rank)
{
    int y = fim;
    for (int i = n - 1; i >= 0 && y > topo; i--) {
        const char *corpo;
        char cab[24];
        if (na_modo == NA_ST) {
            if (i == ST_POSTS) {                 /* a resposta dela */
                utoa_r((unsigned)na_num, cab);
                corpo = st_jien;
            } else {
                utoa_r((unsigned)st_post[rank][i].num, cab);
                corpo = st_post[rank][i].body;
            }
            int c = 0; while (cab[c]) c++;
            cab[c++] = ':'; cab[c] = 0;
        } else {
            cab[0] = 0;
            corpo = egosa[i % N_EGOSA];
        }
        int linhas = tw_lines(corpo, 3);
        int alt = linhas * 9 + (na_modo == NA_ST ? 10 : 12);
        y -= alt + 3;
        if (y + alt < topo) break;
        if (na_modo == NA_ST) {
            text_b(sub_gfx, 8, y, cab, C_SEL);
            text_b(sub_gfx, 8 + 24, y, "Anonymous", C_GOOD_BLUE);
        } else {
            fill_b(sub_gfx, 8, y, 10, 10, C_SEL);      /* foto de perfil */
            text_b(sub_gfx, 24, y + 1, "anon", C_PANELED);
        }
        const char *m = corpo;
        for (int l = 0; l < linhas && *m; l++) {
            int w = wrap_one(m, 39);
            tw_str(sub_gfx, 10, y + (na_modo == NA_ST ? 10 : 12) + l * 9, m, w, C_TEXT);
            m += w; while (*m == ' ') m++;
        }
    }
}

static int st_rank(void)
{
    int r = 0;
    for (int i = 0; i < N_ST_RANK; i++)
        if (followers > st_rank_min[i]) r = i;
    return r;
}

static void draw_netapp(void)
{
    uint8_t *vram = sub_gfx;
    sub_gfx = dt_buf;
    fill_b(sub_gfx, 0, 0, 256, 192, C_PANELBG);
    fill_b(sub_gfx, 0, 0, 256, 12, C_PANEL);

    if (na_modo == NA_DIN) {
        text_b(sub_gfx, 4, 2, "Dinder", C_BAR);
        botao_x(sub_gfx, XB_X, XB_Y, C_BAR);
        const uint8_t *p = din_pic[na_match ? N_DIN : na_din];
        int x0 = (256 - DIN_W) / 2, y0 = 28;
        for (int r = 0; r < DIN_H; r++)
            for (int c = 0; c < DIN_W; c++) {
                uint8_t v = p[r * DIN_W + c];
                if (v) px(x0 + c, y0 + r, v);
            }
        for (int i = -1; i <= DIN_W; i++) {
            px(x0 + i, y0 - 1, C_PANELED);
            px(x0 + i, y0 + DIN_H, C_PANELED);
        }
        for (int i = -1; i <= DIN_H; i++) {
            px(x0 - 1, y0 + i, C_PANELED);
            px(x0 + DIN_W, y0 + i, C_PANELED);
        }
        if (na_match) {
            text_b(sub_gfx, (256 - 13 * FONT_W) / 2, 17, "It's a match!", C_SEL);
        } else {
            text_b(sub_gfx, (256 - 20 * FONT_W) / 2, 17,
                   "Anyone out there...?", C_PANELED);
            fill_b(sub_gfx, 22, 148, 84, 22, C_PANELED);
            text_b(sub_gfx, 22 + (84 - 4 * FONT_W) / 2, 155, "Nope", C_BAR);
            fill_b(sub_gfx, 150, 148, 84, 22, C_SEL);
            text_b(sub_gfx, 150 + (84 - 4 * FONT_W) / 2, 155, "Like", C_BAR);
        }
        sub_gfx = vram;
        dt_pend = 1;
        dt_pal = pal_din;
        return;
    }

    if (na_modo == NA_ST && st_duplo) {
        /* A janela maximizada: o mesmo desenho em duas passadas. Em cima o
           cabecalho e o comeco da lista; embaixo a continuacao, a barrinha de
           rolagem e a barra de baixo. */
        text_b(sub_gfx, 4, 2, "/st/", C_BAR);
        text_b(sub_gfx, 8, 16, st_titulo, C_SEL);
        for (int x = 8; x < 248; x++) pxb(sub_gfx, x, 26, C_PANELED);
        // Cada passada desenha DOZE pixels alem do seu recorte: assim a linha
        // que cai bem na emenda entre as telas sai nas duas, cada uma com a sua
        // metade, e o pxb corta o que sobra. Parando exatamente em 192 e em 0,
        // ela nao saia em nenhuma - abria um buraco no meio da prancha.
        st_y0 = ST_TOPO; st_y1 = 192 + 12; st_dy = 0;
        st_alt = st_desenha(0);
        dmaCopy(dt_buf, main_gfx, 256 * 192);

        fill_b(sub_gfx, 0, 0, 256, 192, C_PANELBG);
        st_y0 = -12; st_y1 = ST_FIM; st_dy = -192;
        st_desenha(0);
        st_y0 = ST_TOPO; st_y1 = ST_FIM; st_dy = 0;
        {   // o trilho conta o que cabe nas DUAS telas
            int vis = (192 - ST_TOPO) + ST_FIM;
            if (st_alt > vis) {
                int th = ST_FIM * vis / st_alt;
                int ty = (ST_FIM - th) * st_scroll / (st_alt - vis);
                for (int i = 0; i < th; i++) {
                    px(250, ty + i, C_SEL);
                    px(251, ty + i, C_SEL);
                }
            }
        }
        fill_b(sub_gfx, 0, 172, 256, 20, C_PANEL);
        text_b(sub_gfx, 8, 178, "A  close", C_BAR);
    } else if (na_modo == NA_ST) {
        text_b(sub_gfx, 4, 2, "/st/", C_BAR);
        botao_x(sub_gfx, XB_X, XB_Y, C_BAR);
        text_b(sub_gfx, 8, 16, st_titulo, C_SEL);
        for (int x = 8; x < 248; x++) pxb(sub_gfx, x, 26, C_PANELED);
        st_alt = st_desenha(0);
        /* barrinha de rolagem, para ficar claro que da para arrastar */
        if (st_alt > st_vis()) {
            int trilho = ST_FIM - ST_TOPO;
            int th = trilho * st_vis() / st_alt;
            int ty = ST_TOPO + (trilho - th) * st_scroll / (st_alt - trilho);
            for (int i = 0; i < th; i++) {
                px(250, ty + i, C_SEL);
                px(251, ty + i, C_SEL);
            }
        }
        fill_b(sub_gfx, 0, 172, 256, 20, C_PANEL);
        if (na_n > ST_POSTS)
            text_b(sub_gfx, 8, 178, "posted.   A close", C_BAR);
        else
            text_b(sub_gfx, 8, 178, "A  post as anon", C_BAR);
    } else {
        text_b(sub_gfx, 4, 2, "Search Results", C_BAR);
        botao_x(sub_gfx, XB_X, XB_Y, C_BAR);
        fill_b(sub_gfx, 8, 16, 240, 12, C_PANELED);
        text_b(sub_gfx, 12, 18, "KAngel", C_BAR);
        if (na_n == 0) {
            // a lupa do icone da propria busca, balancando enquanto procura
            int f = (int)(vbl_count - na_vbl0);
            int dx = SN(f * 4) / 40, dy = SN(f * 6 + 16) / 48;
            const uint8_t *p = net_ico + 2 * HANG_SZ * HANG_SZ;
            for (int r = 0; r < HANG_SZ; r++)
                for (int c = 0; c < HANG_SZ; c++) {
                    uint8_t v = p[r * HANG_SZ + c];
                    if (v) px(113 + dx + c, 74 + dy + r, v);
                }
            text_b(sub_gfx, (256 - 10 * FONT_W) / 2, 116, "searching.", C_PANELED);
        } else {
            int y = 34;
            for (int i = 0; i < na_n; i++) {
                const char *corpo = egosa[(na_ego0 + i) % N_EGOSA];
                int linhas = tw_lines(corpo, 3);
                // Cada anonimo tem a mesma fotinha de ovo que usa nos
                // comentarios do Tweeter; antes era so um quadrado rosa.
                {
                    const uint8_t *ov = anon_pix[(na_ego0 + i) % N_ANON];
                    for (int r = 0; r < ANON_SZ; r++)
                        for (int c = 0; c < ANON_SZ; c++) {
                            uint8_t v = ov[r * ANON_SZ + c];
                            if (v) px(8 + c, y + r, (uint8_t)(C_ANON0 + v - 1));
                        }
                }
                text_b(sub_gfx, 24, y + 1, "anon", C_PANELED);
                const char *m = corpo;
                for (int l = 0; l < linhas && *m; l++) {
                    int w = wrap_one(m, 39);
                    tw_str(sub_gfx, 10, y + 12 + l * 9, m, w, C_TEXT);
                    m += w; while (*m == ' ') m++;
                }
                y += 12 + linhas * 9 + 5;
            }
            if (na_n >= EGO_MOSTRA) {
                fill_b(sub_gfx, 0, 176, 256, 16, C_PANEL);
                text_b(sub_gfx, 8, 180, "A  close", C_BAR);
            }
        }
    }

    sub_gfx = vram;
    dt_pend = 1;
    dt_pal = pal_bottom;
}

static void enter_netapp(int modo)
{
    state = ST_NETAPP; t = 0;
    na_modo = modo;
    na_n = (modo == NA_ST) ? ST_POSTS : 0;   /* o /st/ ja abre cheio */
    na_din = 0;
    na_match = 0;
    na_ego0 = rand() % N_EGOSA;
    ev2_ult_live = 0;
    if (modo == NA_EGO) ev2_egosa = 2;   /* o Event_Egosastop olha as 3 ultimas acoes */
    st_scroll = 0;
    st_drag = -1;
    na_num = 11 + rand() % 900;      /* KitsuneView.Jien(): Random(0,900) + 11 */
    na_vbl0 = vbl_count;
    if (modo == NA_DIN) {
        memcpy(pal_din, din_pal, 256 * 2);
        for (int i = 240; i < 256; i++) pal_din[i] = pal_bottom[i];
    }
    live_open();
    live_set_clip(modo == NA_DIN ? CLIP_STREAM_AME_OUT_A
                                 : CLIP_STREAM_AME_EGOSEARCHING, 0);
    sfx(SND_UI_CLICK);
    draw_netapp();
}

// Desenha a thread a partir de `st_scroll` e devolve a altura total. Com
// `medir` a gente so soma as alturas, para saber ate onde da para rolar.
static int st_desenha(int medir)
{
    int rank = st_rank();
    const st_post_t *tab = st_tab ? st_tab : st_post[rank];
    int y = ST_TOPO - st_scroll + st_dy;
    int total = 0;
    for (int i = 0; i <= st_ntab; i++) {
        const char *corpo;
        char cab[24];
        if (i == st_ntab) {
            // Numa thread de fora a KAngel ja esta no meio dela (o post 12 do
            // Charisma), entao nao ha o que acrescentar no fim.
            if (st_tab || na_n <= st_ntab) break;
            st_jien_y = total;
            utoa_r((unsigned)na_num, cab);
            corpo = st_jien;
        } else {
            utoa_r((unsigned)tab[i].num, cab);
            corpo = tab[i].body;
        }
        int c = 0; while (cab[c]) c++;
        cab[c++] = ':'; cab[c] = 0;
        int linhas = tw_lines(corpo, 3);
        int alt = 10 + linhas * 9 + 4;
        if (!medir && y + alt > st_y0 && y < st_y1) {
            // O cabecalho tambem tem de respeitar o topo da janela: as
            // linhas do corpo ja respeitavam, mas ele nao, e um post rolado
            // para cima escrevia "Anonymous" por cima do titulo da thread.
            if (y >= st_y0) {
                text_b(sub_gfx, 8, y, cab, C_SEL);
                text_b(sub_gfx, 8 + 26, y, "Anonymous", C_GOOD_BLUE);
            }
            const char *m = corpo;
            for (int l = 0; l < linhas && *m; l++) {
                int w = wrap_one(m, 39);
                int ly = y + 10 + l * 9;
                if (ly >= st_y0 && ly + 8 < st_y1)
                    tw_str(sub_gfx, 12, ly, m, w, C_TEXT);
                m += w; while (*m == ' ') m++;
            }
        }
        y += alt; total += alt;
    }
    if (na_n > ST_POSTS) {                        /* a arte vem com o post dela */
        if (!medir) {
            for (int r = 0; r < AA_H; r++) {
                int yy = y + r;
                if (yy < ST_TOPO || yy >= ST_FIM) continue;
                const uint8_t *row = st_aa + r * AA_PITCH;
                for (int c2 = 0; c2 < AA_W; c2++)
                    if (row[c2 >> 3] & (0x80 >> (c2 & 7))) px(8 + c2, yy, C_TEXT);
            }
        }
        total += AA_H + 6;
    }
    return total;
}

     static void warp_block(uint8_t *p, unsigned n) { /* sample-and-hold + bloco invertido */ }

static void draw_map_top(void)
{
    const place_t *p = pl_de(mp_sel);
    // fundo: o mapa bem apagado num azul claro, como a janela do jogo por cima
    // do desktop
    memcpy(mt_buf, trip_panel, 256 * 192);

    text_b(mt_buf, 10, 10, p->nome, C_SEL);
    for (int x = 10; x < 246; x++) pxb(mt_buf, x, 22, C_PANEL);

    const char *m = p->desc;
    for (int l = 0; l < 3 && *m; l++) {
        int w = wrap_one(m, 40);
        for (int j = 0; j < w; j++)
            draw_char_b(mt_buf, 10 + j * FONT_W, 30 + l * 10, m[j], C_TEXT);
        m += w; while (*m == ' ') m++;
    }

    int y = 72;
    if (p->stress) { mt_linha(y, 1, "Stress",    stress,    p->stress, 0, 100);
                     y += 24; }
    if (p->favor)  { mt_linha(y, 2, "Affection", affection, p->favor,  0, amor_teto);
                     y += 24; }
    if (p->yami)   { mt_linha(y, 3, "Darkness",  darkness,  p->yami,   0, 100);
                     y += 24; }

    // a passagem do tempo, como o rodape da janela do jogo
    int de = daypart % 3, para = (daypart + p->tempo) % 3;
    text_b(mt_buf, 10, 152, MT_PARTE[de], C_SEL);
    text_b(mt_buf, 118, 152, ">>", C_PANEL);
    int n = 0; while (MT_PARTE[para][n]) n++;
    text_b(mt_buf, 246 - n * FONT_W, 152, MT_PARTE[para], C_SEL);
    // O aviso fala do DESTINO, nao de onde ela esta agora
    const char *aviso = (daypart + p->tempo >= 3)
                        ? "The time will change to tomorrow."
                        : (para == 1 ? "The time will change to dusk."
                                     : "The time will change to night.");
    text_b(mt_buf, 10, 168, aviso, C_PANELED);
    text_b(mt_buf, 214, 168, "A go", C_PANELED);
    mt_pend = 1;
}

static void enter_map(void)
{
    state = ST_MAP; t = 0;
    mp_sel = 0;
    trip_palette();
    dmaCopy(kk(pal_trip), BG_PALETTE_SUB, 256 * 2);
    sfx(SND_UI_CLICK);
    dmaCopy(kk(pal_trip), BG_PALETTE, 256 * 2);
    draw_map();
    draw_map_top();
}

static void mt_linha(int y, int ico, const char *rot, int atual, int d,
                     int lo, int hi)
{
    char b[12];
    trip_sprite(mt_buf, 8, y - 4, SP_ICO0_X + ico * SP_ICO_W,
                SP_ICO_W, SP_ICO_H);
    text_b(mt_buf, 38, y, rot, C_SEL);

    utoa_r((unsigned)atual, b);
    int n = 0; while (b[n]) n++;
    text_b(mt_buf, 150 - n * FONT_W, y + 4, b, C_PANELED);

    // As setas: uma a cada 2 pontos de delta, ate 6 (StatusDiffComponent). O
    // jogo usa os caracteres up/down da fonte; aqui elas sao desenhadas, que
    // fica bem mais perto do que um "^" da fonte ASCII.
    int nset = (d > 0 ? d : -d) / 2 + 1;
    if (nset > 6) nset = 6;
    for (int i = 0; i < nset; i++)
        mt_seta(152 + i * 6, y - 3, d > 0, C_GOOD_BLUE);

    text_b(mt_buf, 152 + nset * 6 + 2, y + 2, ">", C_PANELED);
    int nv = atual + d;
    if (nv < lo) nv = lo;
    if (nv > hi) nv = hi;
    utoa_r((unsigned)nv, b);
    text_b(mt_buf, 152 + nset * 6 + 12, y, b, C_SEL);
}

// A paleta das telas de trip (mapa, painel do Go Out e menu Hang Out). Estava
// so dentro do enter_map, entao abrir o Hang Out sem ter passado pelo mapa
// deixava a tela de cima preta.
static void trip_palette(void)
{
    memcpy(pal_trip, trip_pal, 256 * 2);
    pal_trip[C_PANEL]   = ARGB16(1, 18, 14, 28);
    pal_trip[C_PANELBG] = ARGB16(1, 30, 30, 31);
    pal_trip[C_PANELED] = ARGB16(1, 15, 14, 17);
    pal_trip[C_TEXT]    = ARGB16(1, 6, 6, 14);
    pal_trip[C_SEL]     = ARGB16(1, 16, 8, 26);
    pal_trip[C_DOWN]    = ARGB16(1, 28, 6, 10);
    pal_trip[C_GOOD_BLUE] = ARGB16(1, 2, 7, 29);   // azul do delta
    pal_trip[C_BAR]     = ARGB16(1, 31, 31, 31);
}

static void hg_icone(int i, int x, int y)
{
    const uint8_t *p = hang_ico + i * HANG_SZ * HANG_SZ;
    for (int r = 0; r < HANG_SZ; r++)
        for (int c = 0; c < HANG_SZ; c++)
            if (p[r * HANG_SZ + c]) px(x + c, y + r, p[r * HANG_SZ + c]);
}

// Centro da coluna de cada item, para desenhar e para o toque.
static int hg_cx(int i) { return PV_X + HG_COL / 2 + i * HG_COL; }

// Qual botao esta debaixo do dedo; -1 se nenhum.
static int hg_hit(int tx, int ty)
{
    if (ty < HG_IY - 8 || ty >= HG_IY + HANG_SZ + 6) return -1;
    int c = (tx - PV_X) / HG_COL;
    return (c >= 0 && c < N_HG) ? c : -1;
}

static int sl_livre(int i) { return SL_EF[i][daypart % 3][0] != 0; }

static void sl_icone(int i, int x, int y)
{
    const uint8_t *p = sleep_ico + i * HANG_SZ * HANG_SZ;
    for (int r = 0; r < HANG_SZ; r++)
        for (int c = 0; c < HANG_SZ; c++)
            if (p[r * HANG_SZ + c]) px(x + c, y + r, p[r * HANG_SZ + c]);
}

// Centro da coluna de cada destino; so os que existem agora entram na conta.
static int sl_n(void)
{
    int n = 0;
    for (int i = 0; i < N_SL; i++) if (sl_livre(i)) n++;
    return n;
}

// Qual destino esta debaixo do dedo na fila de icones; -1 se nenhum.
static int sl_hit(int tx, int ty)
{
    if (ty < HG_IY - 8 || ty >= HG_IY + HANG_SZ + 6) return -1;
    int n = sl_n();
    if (!n) return -1;
    int c = (tx - PV_X) / (PV_W / n);
    for (int i = 0; i < N_SL; i++)
        if (sl_livre(i) && sl_col(i) == c) return i;
    return -1;
}

static const char *tm_topic(int i, int v)
{
    if (i == 0) return 0;
    int f = v < 20 ? 0 : v < 40 ? 1 : v < 60 ? 2 : v < 80 ? 3 : 4;
    return TM_TOPIC[i][f];
}

static const char *go_texto(void)
{
    int fim = daypart + time_pend;
    if (fim >= 3) return "Go to Tomorrow";
    return fim == 1 ? "Go to Dusk" : "Go to Night";
}

static int go_icone(void)
{
    int fim = daypart + time_pend;
    if (fim >= 3) return SP_WATCH0_X;      /* amanha comeca de dia */
    return fim == 1 ? SP_WATCH1_X : SP_WATCH2_X;
}

/* A noite pode sortear? E a mesma porta do FetchScenarioEvent: as noites que
   ja tem roteiro nao chegam ao Random. */
static int ev2_noite_livre(void)
{
    if (fim_atual >= 0 || fim_pend >= 0 || rot_on || ev_on || ev2_on || id_on) return 0;
    if (day < 2 || day >= 29 || fim_a_vista()) return 0;
    if ((day == 8 && followers < 10000) || day == 10 || day == 14 || day == 17 || day == 22 ||
        (day == 23 && affection >= 80) || day == 27) return 0;
    if ((followers >= 1500000 && !id_150) || (followers >= 3000000 && !id_300) ||
        (followers >= 5000000 && !id_500) || followers >= 9999999) return 0;
    if (!gx_aberto && chip_used[T_KAIDAN] >= 5) return 0;
    return 1;
}

/* FetchScenarioEvent: qual conversa fixa esta noite tem; -1 = nenhuma. */
static int nc_juncho = -1;       /* EventManager.isJuncho; -1 = ainda nao decidido */
static int nc_dia = -1;          /* a noite que ja teve a conversa */
static int nc_escolhe(void)
{
    int f = followers, l = affection, y = darkness;
    int j = nc_juncho >= 0 ? nc_juncho : f >= 250000;   /* save de antes do dia 14 */
#define NC_TESTE 0                   /* teste: toda noite vale como a deste dia */
    switch (NC_TESTE ? NC_TESTE : day) {
    case 14:
        nc_juncho = f >= 100000;
        return nc_juncho ? EV2_SC_START_FOLLOWER_HIGH : EV2_SC_START_FOLLOWER_LOW;
    case 15:                                        /* sem o trauma: Event_Dialog */
        return (l >= 60 && y >= 60) ? -1 : EV2_EVENT_DIALOG;
    case 17:
        if (f > 250000) nc_juncho = j = 1;
        if (y >= 60) {                              /* isHappaOK */
            if (j) return l >= 60 ? EV2_SC_HAPPA_YAMITORAIKEIKE : EV2_SC_HAPPA_YAMIHATEIKEIKE;
            return l >= 60 ? EV2_SC_HAPPA_YAMITORA : EV2_SC_HAPPA_YAMIHATE;
        }
        if (j) return l >= 60 ? EV2_SC_HAPPA_KENTORAIKEIKE : EV2_SC_HAPPA_KENHATEIKEIKE;
        return l >= 60 ? EV2_SC_HAPPA_KENTORA : EV2_SC_HAPPA_KENHATE;
    case 22:
        if (f >= 250000) return EV2_SC_TOPSTREAMER_YADAKENJOIKEIKE;
        return y >= 60 ? EV2_SC_TOPSTREAMER_TRAHAPPA : EV2_SC_TOPSTREAMER_TRAKENJO;
    case 27:
        if (f >= 1000000) {
            if (l >= 80) {
                if (y >= 60) return j ? EV2_SC_TOPSTREAMER_TRAHAPPAIKEIKE
                                      : EV2_SC_TOPSTREAMER_TRAHAPPAIKEIKEATONOBI;
                return j ? EV2_SC_TOPSTREAMER_TRAKENJOIKEIKE
                         : EV2_SC_TOPSTREAMER_TRAKENJOIKEIKEATONOBI;
            }
            return j ? EV2_SC_TOPSTREAMER_YADAHAPPAKEIKE : EV2_SC_TOPSTREAMER_YADAHAPPAKEIKEATONOBI;
        }
        return f >= 500000 ? EV2_SC_TOPSTREAMER_YADAHAPPA : EV2_SC_TOPSTREAMER_YADAKENJO;
    }
    return -1;
}

static void go_avancar(void)
{
    if (time_pend <= 0) return;
    if (ev2_bonus) {
        // a acao extra da madrugada ja foi: agora a noite vira de verdade
        ev2_bonus = 0;
        rot_atalhos = 0x3F;
    } else if (daypart + time_pend >= 3 && ev2_noite_livre()) {
        int r = rand() % 100;
        if (EV2_RARO_TESTE == 1) r = 5;
        if (EV2_RARO_TESTE == 2) r = rand() % 5;
        if (r < 5) {
            ev2_jinsei = r + 1;              /* Event_jinsei0..4 */
        } else if (r == 5) {
            // Event_Nerarenai_Night: fica de noite, com mais uma acao. Ela
            // nao dormiu: volta ao quarto, acordada, no fim da noite.
            time_pend = 0;
            daypart = 2;
            sl_vazio = 0;
            anim_set(anim_i);
            ev2_bonus = 1;
            rot_atalhos = 0x3F & ~(0x01 | 0x04 | 0x20);   /* sem Live, Sleep, Go Out */
            ev2_comeca(EV2_NERARENAI);
            sfx(SND_UI_CONFIRM);
            dirty = 1;
            return;
        }
    }
    sl_vazio = 0;                    /* o tempo passou: ela volta */
    // Passado o dia, a webcam volta ao tamanho normal: a maximizacao valia so
    // para a volta do Blazing Hell.
    if (bz_zoom) { bz_zoom = 0; anim_k = -1; }
    sfx(SND_UI_CONFIRM);
    tl_from = day;
    daypart += time_pend;
    time_pend = 0;
    while (daypart >= 3) { daypart -= 3; day++; }
    if (day != tl_from) chapada = 0;   /* timePassingToNextMorning */
    if (day != tl_from) bgm_cena = 0;  /* a manha devolve a faixa do dia */
    // O JINE marca a passagem do tempo, como os Separator_* do jogo.
    if (day != tl_from && fim_atual < 0 && fim_pend < 0 && !rot_on && !id_on) {
        // FetchScenarioEvent: uma coisa por noite, nesta ordem - as mensagens
        // de 1,5, 3 e 5 milhoes e, com as tres ja mandadas, o 9.999.999.
        if (followers >= 1500000 && !id_150)      { id_150 = 1; id_msg = 0; }
        else if (followers >= 3000000 && !id_300) { id_300 = 1; id_msg = 1; }
        else if (followers >= 5000000 && !id_500) { id_500 = 1; id_msg = 2; }
        else if (followers >= 9999999) { id_pend = 1; fim_atual = FIM_IDEON; }
    }
    if (day != tl_from) {
        jn_add(0, JK_SEPDAY, day, 0, 0);
        // DEBUG: 5 mil seguidores por dia, so para percorrer a escada de BGM e
        // os limiares de ficha sem jogar trinta dias.
        followers += 5000;
        chip_angel();
        // FetchDayEvent, antes de tudo: o Internet Angel 6 ja transmitido e o
        // Ending_DarkAngel.
        if (chip_used[T_ANGEL] >= N_LEVEL + 1 && fim_atual < 0 && fim_pend < 0) {
            da_fim_pend = 1;
            fim_atual = FIM_DARKANGEL;    /* ja cala o JINE e as conversas */
        }
        // FetchDayEvent: o corte, o surto e o INTERNET OVERDOSE. Vem depois dos
        // eventos de dia fixo; o dia 30 e a escada dos finais.
        if (day < 30 && !rot_on && ev_forcado < 0 && !zk_pend && !io_on &&
            !da_fim_pend && !id_pend) {
            if (stress >= 80 && !sr_corte && sr_antes) {
                sr_corte = 1; sr_pend = 1;             /* Status_Stress1_Day */
            } else {
                sr_antes = !sr_corte && stress >= 80 && stress_teto == 100;
                if (sr_corte && !sr_surto && stress == 100) {
                    sr_surto = 1; sr_pend = 2;         /* Status_Stress2_Day */
                } else if (day == 25 && sr_surto && stress >= 80) {
                    io_pend = 1;                       /* Scenario_horror_day1 */
                }
            }
        }
        // Scenario_Yachin: o e-mail do aluguel abre o Dia 3.
        if (day == 3 && !rot_on) {
            rot_on = 1; rot_i = ROT_DIA3; rot_t = -1;
        }
        // FetchDayEvent, dia 15: com amor e escuridao ambos em 60 ou mais ela
        // conta um dos cinco traumas. E esse que a pergunta do Utopian Parody
        // cobra no dia 30 - sem ele o final sai na variacao curta.
        if (day == 15 && nm_trauma < 0 && !rot_on &&
            affection >= 60 && darkness >= 60)
            ll_pend = 1;
        // EventManager, dia 27: com meio milhao de seguidores ela grava a
        // musica. O isShurokued e o que libera o lancamento no dia 29.
        if (day == 27 && followers >= 500000 && !mv_gravou && !rot_on) {
            mv_gravou = 1;
            ev_forcado = EV_MVREC;
        }
        // E dois dias depois o videoclipe sai.
        if (day == 29 && mv_gravou && !rot_on) mvk_pend = 1;
        // A conversa da manha (FetchDialog), se o dia nao tem outro evento.
        ev2_manha = day >= 3 && day < 30 && day != 3 && day != 20 &&
                    !(day == 24 && affection >= 80) && !(day == 27 && mv_gravou) &&
                    !(day == 29 && mv_gravou) && !sr_pend && !io_pend &&
                    !da_fim_pend && !id_pend && !rot_on && ev_forcado < 0;
        if (ev2_egosa > 0) ev2_egosa--;
        // FetchDayEvent: os dias fixos que o jogo trata antes da conversa
        ev2_forcar = -1;
        if (day == 20) ev2_forcar = EV2_DAY20;
        else if (day == 6 && ev_wishlist) ev2_forcar = EV2_WISH2 + ev_wishlist - 1;
        else if (day == 16 && nm_trauma >= 0) ev2_forcar = EV2_TRAUMA16;
        if (ev2_forcar >= 0) ev2_manha = 0;
        // AwakePsycheDiary / setLoveDiaryId + AwakeLoveDiary
        dr_psy = n_psy > 4 ? 4 : n_psy;
        if (tl_from == 23)
            dr_amor = affection < 20 ? 4 : affection < 40 ? 3 : affection < 80 ? 2 : 1;
        // FetchDayEvent, dia 24: com amor 80+ ela sai para ver os pais - o
        // ExecuteActionConfirmed(OdekakeZikka), sem o jogador escolher.
        if (day == 24 && affection >= 80 && !rot_on) zk_pend = 1;
    }
    // FetchScenarioEvent: as conversas fixas das noites 14, 17, 22 e 27.
    if (daypart == 2 && day != nc_dia && !io_on && !rot_on && ev_forcado < 0 &&
        fim_atual < 0 && fim_pend < 0) {
        int sc = nc_escolhe();
        if (sc >= 0) { nc_dia = day; ev2_forcar = sc; }
    }
    // FetchScenarioEvent: a noite do dia 23 com amor 80+ e a conversa da
    // visita. O "Okay." dele e que sobe o teto (ver o ev_ das respostas).
    if (day == 23 && daypart == 2 && affection >= 80 && !zk_falou &&
        !rot_on && ev_forcado < 0) {
        zk_falou = 1;
        ev_forcado = EV_JIKKA;
    }
    // FetchScenarioEvent: o Event_OpenGinga, na primeira noite livre depois do
    // Netlore 5. Ela conta a historia do trem; o estresse cai 1.
    else if (daypart == 2 && !gx_aberto && chip_used[T_KAIDAN] >= 5 &&
             !rot_on && ev_forcado < 0 && fim_atual < 0 && fim_pend < 0) {
        gx_aberto = 1;
        gx_conta = 1;
        if (stress > 0) stress--;
    }
    // Ela volta ao quarto com o tempo passando: quem saiu (dormir, Go Out)
    // fica fora ate aqui.
    anim_randomize();
    anim_set(anim_i);
    anim_tick();
    jn_add(0, JK_SEP, 1 + (daypart % 3), 0, 0);
    // Event_OpenGinga: depois do NightKaiwaSeparator.
    if (gx_conta) {
        gx_conta = 0;
        for (int i = 0; i < N_GINGA_JINE; i++) jn_add(0, JK_GINGA, i, 0, 0);
        if (n_toast < 4) { toast_chip[n_toast] = 0;
                           toast_txt[n_toast++] = ginga_jine[0];
                           sfx(SND_NOTIFICATION); }
    }
    if (day != tl_from) {
        // StatusManager.timePassingToNextMorning: o streak so cai no dia que
        // ela nao transmite, e o aviso previo vale so para o dia em que foi
        // postado.
        if (!hoje_live) bn_streak = 0;
        ev2_sem_live = hoje_live ? 0 : ev2_sem_live + 1;
        hoje_live = 0;
        bn_sns = 0;
    }
    anim_randomize();
    jn_recv();                     // ela comenta a cada virada de periodo
                                   // (calada sozinha se o final esta a vista)
    ev_talvez();                   // e de vez em quando puxa um assunto
    dirty = 1;
    if (day != tl_from && !id_pend) {   // virou o dia: a regua aparece
        tl_to = day;
        state = ST_TIMELINE; t = 0;
        dmaCopy(kk(pal_tl), BG_PALETTE, 256 * 2);
    }
    // EventManager.FetchNightEvent: o final da overdose de amor e checado ao
    // ANOITECER, e a condicao e exata - amor no maximo, sem sorteio. Tem de
    // ficar aqui fora: dentro do ramo de virada de dia, anoitecer dentro do
    // mesmo dia nunca chegava a ser testado.
    // chooseMaturo: no dia 30 o jogo escolhe um final por uma escada de
    // condicoes. So dois ramos existem por enquanto - o Needy e o Catastrophe,
    // que e o "else" dela; os outros sete caem no Catastrophe junto.
    // FetchScenarioEvent, case 10: a noite do dia 10 com menos de dez mil
    // seguidores e o So Close Yet So Far. Tem de vir ANTES da escada do dia 30,
    // e do anoitecer, porque e um final de dia fixo.
    if (day == 10 && daypart == 2 && followers < 10000 &&
        fim_atual < 0 && fim_pend < 0) {
        fim_pend = FIM_JIKKA;
        return;
    }
    if (day >= 30 && fim_atual < 0 && fim_pend < 0) {
        // A ordem do chooseMaturo, nos ramos que existem: 500 mil seguidores
        // com o amor em 80 e o Utopian Parody; depois os dois status altos e o
        // Needy; so a escuridao, e o There Are No Angels; so o amor, e o Labor
        // is Evil; o resto cai no Catastrophe. Os ramos de 1 milhao de
        // seguidores ainda nao existem, e como vem ANTES deste, quem chegar la
        // em cima cai no Utopian Parody por enquanto.
        // chooseMaturo, ramo 2: 1 milhao, amor e escuridao 80 e o Internet
        // Angel 5 ja transmitido - o Do You Love Me?.
        if (followers >= 1000000 && darkness >= 80 && affection >= 80 &&
            chip_used[T_ANGEL] >= 5) fim_pend = FIM_GRAND;
        // Ramo 3: 1 milhao e amor 80 - o (Un)Happy End World.
        else if (followers >= 1000000 && affection >= 80) fim_pend = FIM_HAPPY;
        else if (followers >= 500000 && affection >= 80) fim_pend = FIM_NORMAL;
        // Meio milhao de seguidores e amor ABAIXO de 80: o Nerdy Girl Overload.
        // Sem este ramo quem chegava ao dia 30 assim caia no Needy ou no
        // Catastrophe - o ramo faltava de verdade, nao e so o final.
        else if (followers >= 500000)          fim_pend = FIM_YARISUTE;
        else if (darkness >= 60 && affection >= 60) fim_pend = FIM_NEEDY;
        else if (darkness >= 60)               fim_pend = FIM_SUCIDE;
        else if (affection >= 60)              fim_pend = FIM_WORK;
        else                                   fim_pend = FIM_BAD;
        return;
    }
    // EventManager checa os finais do anoitecer nesta ordem: stress no teto,
    // yami no chao, amor no teto. So os dois que existem estao aqui.
    if (daypart == 2 && fim_atual < 0 && fim_pend < 0) {
        // A ordem do FetchNightEvent: escuridao zerada, amor no teto e - o
        // Cucked - amor ZERADO. Nao e um final de dia 30: acontece em qualquer
        // noite em que a afeicao chegue a zero, como a wiki tambem diz.
        // A ordem do FetchNightEvent: primeiro ela estoura o teto do
        // estresse (que sobe de 100 para 120 e ainda nao e final nenhum), e so
        // a noite seguinte, com o estresse no teto novo, e o Bomber Girl.
        // FetchNightEvent: a live do corte, e a do surto - que e quando o teto
        // do estresse vai a 120. Sem o surto o teto fica em 100 e o Bomber Girl
        // nao acontece.
        if (!io_on && sr_corte && sr_antes) {
            sr_antes = 0; sr_pend = 3;                /* Status_Stress1_Night */
            return;
        }
        if (!io_on && sr_surto && stress_teto == 100) {
            stress_teto = 120; sr_pend = 4;           /* Status_Stress2_Night */
            return;
        }
        if (stress >= 120)              fim_pend = FIM_STRESSFUL;
        else if (darkness == 0)         fim_pend = FIM_HEALTHY;
        // O original compara com o TETO da afeicao, nao com 120: quem nao
        // visitou os pais no dia 23 tem teto 100, e para esse o final
        // dispara em 100. Aqui o teto e um so, mas a conta segue a dele.
        else if (affection >= amor_teto) fim_pend = FIM_SUKISUKI;
        // Ending_Megaten: escuridao no teto e 1 em 100 (1 em 20 com 16 finais)
        else if (darkness >= 100 &&
                 (rand() % 100 == 66 ||
                  (__builtin_popcount(endings) >= 16 && rand() % 20 == 6)))
            fim_pend = FIM_MEGATEN;
        else if (affection == 0)        fim_pend = FIM_NTR;
        // FetchNightEvent: `psycheCount >= 5 && !isGedatsu`. Vem DEPOIS dos
        // ramos de amor, como no original.
        else if (n_psy >= 5 && !gedatsu)  fim_pend = FIM_META;
    }
}

static int tw_parte(void) { return daypart % 3; }

/* App_Webcam.Nade no botao X: o SE, a pose feliz e - so do port - dois
   coracoes rosa saindo dos lados da cabeca. Eles moram na BG2 (a camada da
   legenda da live, escondida na area de trabalho), entao a webcam por baixo
   nao e tocada e o sumico e a mistura de hardware. */
#define CF_VIDA 36                   /* 0,6 s */
static int cf_t = -1;
static void cf_desenha(void)
{
    clear_b(band_gfx, 0);
    int g = cf_t < CF_VIDA / 4 ? cf_t * 256 / (CF_VIDA / 4) : 256;   /* brota */
    int d = cf_t * 256 / CF_VIDA;
    d = 256 - (256 - d) * (256 - d) / 256;                            /* e freia */
    int sz = 6 + 14 * g / 256;
    for (int lado = -1; lado <= 1; lado += 2) {
        int cx = 128 + lado * (30 + 18 * d / 256), cy = 58 - 14 * d / 256;
        int x0 = cx - sz / 2, y0 = cy - sz / 2;
        for (int r = 0; r < sz; r++)
            for (int c = 0; c < sz; c++) {
                if (!heart_ico[(r * HEART_SZ / sz) * HEART_SZ + c * HEART_SZ / sz]) continue;
                int brilho = (r == sz / 5 || r == sz / 5 + 1) && c == sz / 4;
                pxb(band_gfx, x0 + c, y0 + r, brilho ? IO_AGUA : C_HEART);
            }
    }
    // cheio na primeira metade, e some na segunda
    int a = cf_t < CF_VIDA / 2 ? 16 : 16 * (CF_VIDA - cf_t) / (CF_VIDA / 2);
    REG_BLDALPHA = ((16 - a) << 8) | a;
    BG_PALETTE[C_HEART] = ARGB16(1, 31, 10, 20);
}
static void cf_para(void)
{
    cf_t = -1;
    clear_b(band_gfx, 0);
    bgHide(2);
    REG_BLDALPHA = (4 << 8) | 12;    /* o normal da legenda */
}
static void cf_nade(void)
{
    // Nade: nada no horror, com o h_heart, com ela escondida ou saindo
    if (io_on || sr_rosto() || sl_vazio || state != ST_DESKTOP) return;
    sfx(SND_NADENADE);               /* SE_nadenade_1 */
    if (anim_i < 5 || anim_i > 8) { anim_set(1); dirty = 1; }   /* happy(); o penteado fica */
    cf_t = 0;
    bgShow(2);
    cf_desenha();
}
static void cf_tick(void)
{
    if (cf_t < 0) return;
    if (state != ST_DESKTOP || ++cf_t >= CF_VIDA) { cf_para(); return; }
    cf_desenha();
}

/* Action_PlayIchatukuTalk: SetBaseAnim("stream_ame_smile"), MIDDLE, o post. */
static int hg_conv_t = 0;
static void hg_conversa(void)
{
    run_action(1);                   /* os status e o relogio, como o carinho */
    anim_base_i = AM_SMILE;
    anim_forca(AM_SMILE);
    hg_conv_t = 132;                 /* Constants.MIDDLE */
    dirty = 1;
}

static void hang_go(void)
{
    sfx(SND_UI_CONFIRM);
    preview = -1;
    dirty = 1;
    if (hg_sel == 1) {
        // CommandManager: com amor abaixo de 40 e o PlayIchatukuTalk - sem
        // carinho, ela so conversa e sorri
#define TALK_TESTE 0                 /* teste: o carinho vira conversa sempre */
        if (affection < 40 || TALK_TESTE) { hg_conversa(); return; }
        enter_cuddle();                              /* o carinho de sempre */
        return;
    }
    if (hg_sel == 2) {
        // StatusManager.MadeLoveCounter: o final pergunta quantas vezes, e na
        // SETIMA o Action_PlayMakeLove cai no `default` do switch e chama o
        // Ending_Lust.
        if (vezes_amor >= 6) fim_pend = FIM_LUST;
        if (vezes_amor < 99) vezes_amor++;
        enter_love();
        return;
    }
    enter_game();                                   /* Play Game */
}

static void pg_dim(int amt)
{
    for (int i = 0; i < 256; i++) {
        uint16_t c = pal_bottom[i];
        int r = c & 31, g = (c >> 5) & 31, b = (c >> 10) & 31;
        // ate um terco do brilho: a area de trabalho e pastel demais e com
        // metade ainda parecia clicavel
        r -= r * amt * 2 / 768; g -= g * amt * 2 / 768; b -= b * amt * 2 / 768;
        pal_dim[i] = (uint16_t)(0x8000 | (b << 10) | (g << 5) | r);
    }
    dmaCopy(kk(pal_dim), BG_PALETTE_SUB, 256 * 2);
}

static void enter_game(void)
{
    state = ST_GAME; t = 0;
    pg_t = 0;
    pg_vbl0 = vbl_count;
    pg_fim = 0;
    live_open();
    live_set_clip(CAM_GAME(), 0);                /* WebCamManager.Gaming() */
    draw_desktop();              /* o "print" da area de trabalho */
    dt_pal = pal_dim;
    pg_dim(0);
    sfx(SND_GAMEPLAY);
}

static const net_t *net_cmd(int i)
{
    switch (i) {
    case 0: return &NET_YT;
    case 2: return &NET_EG;
    case 4: return &NET_DE;
    case 1:                                  /* Tweeter */
        if (followers >= 100000) return &NET_TW[4];
        if (followers >= 10000)
            return darkness >= 60 ? &NET_TW[3]
                 : darkness >= 40 ? &NET_TW[2] : &NET_TW[1];
        return darkness >= 20 ? &NET_TW[2] : &NET_TW[0];
    default:                                 /* forum anonimo */
        return darkness >= 60 ? &NET_2CH[2]
             : darkness <  40 ? &NET_2CH[0] : &NET_2CH[1];
    }
}

static void end_netrun(void)
{
    if (nr_fim) return;
    nr_fim = 1;
    const net_t *e = net_cmd(nr_i);
    followers += ganho_seg(e->fol, -1);
    stress    += e->stress;
    darkness  += e->yami;
    affection += e->love;
    clamp_stats();
    {   // O "Bash Others" e o unico post que nao serve de aviso previo.
        static const uint8_t NT_JK[N_NET] = { JK_YOUTUBE, JK_POKETTER,
                                              JK_EGOSA, JK_2CH, JK_DEAI };
        if (nr_i == 1 && e != &NET_TW[3]) bn_soma(&bn_sns, 1, 2);
        acao_bonus(NT_JK[nr_i], 0);
    }
    time_pend += e->time;
    {
        int d2[N_STATS] = { e->fol, e->stress, e->love, e->yami };
        tm_queue(d2);
    }
    jn_recv();
    anim_randomize();
    dirty = 1;
    dt_pal = pal_bottom;
    dmaCopy(kk(pal_bottom), BG_PALETTE_SUB, 256 * 2);
    // Action_InternetPoketterF?Y? / Internet2chY?: cada variante tem o seu
    if (nr_i == 1 && e != &NET_TW[0])
        tw_out = e == &NET_TW[1] ? tw_grupo(TWP_TW_EIGYOU, TWP_TW_EIGYOU_N)
               : e == &NET_TW[2] ? tw_grupo(TWP_TW_HERARU, TWP_TW_HERARU_N)
               : e == &NET_TW[3] ? tw_grupo(TWP_TW_URATATAKU, TWP_TW_URATATAKU_N)
               : tw_grupo(TWP_TW_POEM, TWP_TW_POEM_N);
    else if (nr_i == 3 && e != &NET_2CH[0])
        tw_out = e == &NET_2CH[1] ? tw_grupo(TWP_KT_JIEN, TWP_KT_JIEN_N)
                                  : tw_grupo(TWP_KT_TATAKU, TWP_KT_TATAKU_N);
    else
        tw_out = tw_grupo(NET_PAGE[nr_i], NET_PAGE_N[nr_i]);
    enter_tweet();
}

static void draw_net(void)
{
    char b[12];
    uint8_t *vram = sub_gfx;
    sub_gfx = dt_buf;
    fill_b(sub_gfx, 0, 0, 256, 192, C_PANELBG);
    fill_b(sub_gfx, 0, 0, 256, 12, C_PANEL);
    text_b(sub_gfx, 4, 2, "Internet", C_BAR);
    botao_x(sub_gfx, XB_X, XB_Y, C_BAR);

    for (int i = 0; i < N_NET; i++) {
        int cx = 8 + i * 48 + 24;
        if (i == nt_sel) {
            int bx = cx - 22, bw = 44;
            for (int j = 0; j < bw; j++) {
                px(bx + j, NT_ICO_Y - 5, C_SEL);
                px(bx + j, NT_ICO_Y + HANG_SZ + 4, C_SEL);
            }
            for (int j = -5; j <= HANG_SZ + 4; j++) {
                px(bx, NT_ICO_Y + j, C_SEL);
                px(bx + bw - 1, NT_ICO_Y + j, C_SEL);
            }
        }
        nt_icone(i, cx - HANG_SZ / 2, NT_ICO_Y);
        // o mesmo "!" dos atalhos: essa opcao ainda rende ficha
        static const uint8_t NT_JK2[N_NET] = { JK_YOUTUBE, JK_POKETTER,
                                               JK_EGOSA, JK_2CH, JK_DEAI };
        if (chip_espera(NT_JK2[i])) chip_marca(sub_gfx, cx + 10, NT_ICO_Y - 4);
    }

    const net_t *e = net_cmd(nt_sel);
    int y = NT_ICO_Y + HANG_SZ + 10;
    text_b(sub_gfx, (256 - textw(e->nome)) / 2, y, e->nome, C_SEL);
    y += 12;
    y += text_wrap(10, y, 39, e->desc, C_TEXT) * 9 + 4;
    for (int x = 8; x < 248; x++) pxb(sub_gfx, x, y, C_PANELED);
    y += 8;

    if (e->fol)    { net_linha(y, "Followers", followers, e->fol, 0);       y += 15; }
    if (e->stress) { net_linha(y, "Stress",    stress,    e->stress, 100);  y += 15; }
    if (e->yami)   { net_linha(y, "Darkness",  darkness,  e->yami, 100);    y += 15; }
    if (e->love)   { net_linha(y, "Affection", affection, e->love, 100);    y += 15; }

    y += 4;
    int ny = daypart + e->time;
    const char *dst = (ny >= 3) ? "Tomorrow" : DAYPART[ny];
    text_b(sub_gfx, 10, y, DAYPART[daypart], C_TEXT);
    for (int i = 0; i < e->time; i++) arrow_r(64 + i * 9, y, C_TEXT);
    text_b(sub_gfx, 246 - textw(dst), y, dst, C_TEXT);

    fill_b(sub_gfx, 0, 178, 256, 14, C_PANEL);
    text_b(sub_gfx, 8, 181, "A go", C_BAR);
    text_b(sub_gfx, 70, 181, "L R  pick", C_BAR);
    utoa_r((unsigned)(nt_sel + 1), b);
    text_b(sub_gfx, 218, 181, b, C_BAR);
    text_b(sub_gfx, 218 + FONT_W, 181, "/5", C_BAR);

    sub_gfx = vram;
    dt_pend = 1;
    dt_pal = pal_net;
}

// Quanto o "shader" esta pesando, 0..255: sobe em 1,2 s, fica no auge e depois
// desce sozinho nos 16 s do ResetShaderCalmly.
static int dr_peso(void)
{
    if (!dr_od) return 0;
    int pico = dr_pico();
    int f = dr_t - DR_ANIM;
    if (f <= 0) return 0;
    if (f < DR_RAMP) return pico * f * f / (DR_RAMP * DR_RAMP);
    int g = f - DR_RAMP, hold = (dr_fx == FX_PSY) ? DR_PSY_HOLD : DR_HOLD;
    if (g < hold) return pico;
    g -= hold;
    return g >= GL_FADE ? 0 : pico * (GL_FADE - g) / GL_FADE;
}

static void bn_soma(int *c, int d, int teto)
{
    *c += d;
    if (*c < 0) *c = 0;
    if (*c > teto) *c = teto;
}

// 25*log10(F), em 1/256. O jogo usa isso como escala de todo ganho de
// seguidor: Math.Min(Mathf.Log10(F) * 25, F / 100).
static int esc256(int f)
{
    if (f < 1) f = 1;
    int b = 0, v = f;
    while (v > 1) { v >>= 1; b++; }              /* parte inteira do log2 */
    /* fracao: normaliza f para 1.0..2.0 em 1/256 e interpola log2 */
    int m = b ? (f << 8) >> b : 256;             /* 256..511 */
    static const int16_t LG[17] = {              /* log2(1 + i/16) * 256 */
        0, 22, 43, 63, 82, 100, 118, 134, 150, 166, 181, 195, 209, 223, 236, 248, 256
    };
    int i = (m - 256) >> 4, r = (m - 256) & 15;
    int frac = LG[i] + (LG[i + 1] - LG[i]) * r / 16;
    int lg2 = (b << 8) + frac;                   /* log2(f) em 1/256 */
    int a = lg2 * 1926 / 256;                    /* 25*log10 = 7,5257*log2 */
    int lim = f / 100 * 256;
    return a < lim ? a : lim;
}

// ngov3.StatusManager.AddDiffToDelta, o ramo do Follower. `topico` e o assunto
// da live (-1 quando a acao nao e uma transmissao).
static int ganho_seg(int base, int topico)
{
    if (!base) return 0;
    long long num = (long long)base * esc256(followers), den = 256;
    if (topico >= 0) { num *= bn_streak + 1; }
    if (bn_sns)      { num *= 6;  den *= 5;  }
    if (topico == 1) { num *= bn_game   + 2; den *= 2; }   /* Letsplay */
    if (topico == 2) { num *= bn_cine   + 2; den *= 2; }   /* Nerd Talk */
    if (topico == 9) { num *= bn_impact + 2; den *= 2; }   /* Breakdown */
    if (topico == 5 || topico == 6)
                     { num *= bn_exp    + 2; den *= 2; }   /* ASMR, Sexy */
    if (topico >= 0) { num *= bn_comm + 10;  den *= 10; }
    if (topico >= 0) { num *= 100 - bn_haru; den *= 100; }
    return (int)((num + den - 1) / den);         /* Mathf.CeilToInt */
}

static void chip_init(void)
{
    for (int i = 0; i < N_TOPIC; i++) { chip_lv[i] = 0; chip_used[i] = 0; }
    chip_lv[0] = 1;             /* Chat & Chill 1, a unica que ela ja tem */
    chip_lv[10] = 1;            /* Sponsorships 1 nao vem de acao nenhuma */
}

// "HikarigaokaPark" contra "Hikarigaoka Park": os nomes vem de tabelas
// diferentes, uma sem espaco.
static int mesmo_lugar(const char *a, const char *b)
{
    while (*a && *b) {
        while (*a == ' ') a++;
        while (*b == ' ') b++;
        if (*a != *b) return 0;
        if (*a) a++;
        if (*b) b++;
    }
    while (*a == ' ') a++;
    while (*b == ' ') b++;
    return *a == *b;
}

static int chip_piso(int lv)
{
    return lv == 3 ? 10000 : lv == 4 ? 100000 : lv == 5 ? 250000 : 0;
}

// NetaManager.fetchNextActionHint: depois de cada acao, se ela abre a ficha do
// proximo nivel de algum assunto, a ficha entra. Uma por acao, como no jogo.
static void chip_hint(int jk, const char *lugar)
{
    for (int t = 0; t < N_TOPIC; t++) {
        int prox = chip_used[t] + 1;
        // A SEXTA ficha da conspiracao. No AlphaTypeToDataAsset ela existe sem
        // nome, sem titulo e sem roteiro, presa ao mesmo OkusuriPsyche das duas
        // anteriores: e ela que entrega a iluminacao, nao uma live.
        if (t == T_IMBOURON && prox == N_LEVEL + 1 && jk == JK_PSYCHE &&
            !gedatsu && !gd_on && chip_lv[t] >= N_LEVEL) {
            gd_pend = 1;
            return;
        }
        if (prox > N_LEVEL || chip_lv[t] >= prox) continue;
        if (followers < chip_piso(prox)) continue;
        int L = LIVE_OF(t, prox);
        if (live_jouken[L] != jk) continue;
        if (jk == JK_ODEKAKE &&
            (!lugar || !live_spot[L] || !mesmo_lugar(lugar, live_spot[L])))
            continue;
        chip_lv[t] = (uint8_t)prox;
        epi_pend = t;
        chip_avisa(t);
        return;
    }
}

// As fichas do Internet Angel nao vem de acao: chegam junto com os seguidores.
static void chip_angel(void)
{
    // Scenario_Angel6: com 1 milhao, no surto e sem o Angel 5 transmitido, a
    // ficha 6 no lugar da 5 - que no surto nao vem.
    if (sr_surto && chip_used[T_ANGEL] < 5) {
        if (!da_chip && followers >= 1000000) {
            da_chip = 1;
            chip_lv[T_ANGEL] = N_LEVEL + 1;
            da_msg = 0; da_vbl = 0;       /* ChipGet_Angel_6, na area de trabalho */
        }
        return;
    }
    int prox = chip_used[T_ANGEL] + 1;
    if (prox <= N_LEVEL && chip_lv[T_ANGEL] < prox &&
        followers >= ANGEL_F[prox - 1]) {
        chip_lv[T_ANGEL] = (uint8_t)prox;
        epi_pend = T_ANGEL;
        chip_avisa(T_ANGEL);
    }
}

// O que cada acao soma. Os numeros sao os campos do CmdMaster daquele comando.
static void acao_bonus(int jk, const char *lugar)
{
    switch (jk) {
    case JK_GAME:     bn_soma(&bn_game, 1, 60); break;
    case JK_ICHATUKU: bn_soma(&bn_exp, 1, 60); bn_soma(&bn_spot, 1, 99); break;
    case JK_MAKELOVE: bn_soma(&bn_exp, 1, 60); break;
    case JK_OD_PILL:
    case JK_OD_HIPU:
    case JK_HAPPA:
    case JK_PSYCHE:   bn_soma(&bn_impact, 1, 60); break;
    case JK_YOUTUBE:  bn_soma(&bn_cine, 1, 60); bn_soma(&bn_spot, 1, 99); break;
    case JK_POKETTER: bn_soma(&bn_spot, 1, 99); break;
    case JK_EGOSA:
    case JK_2CH:      bn_soma(&bn_spot, 1, 99); break;
    case JK_DEAI:     bn_soma(&bn_exp, 1, 60); bn_soma(&bn_comm, 1, 90);
                      bn_soma(&bn_spot, 1, 99); break;
    default: break;
    }
    chip_hint(jk, lugar);
    chip_angel();
}

static int dr_pico(void) { return DR_PICO[dr_pill][pill_tier()]; }

static void draw_pick_top(void)
{
    memcpy(mt_buf, trip_panel, 256 * 192);
    int L = pk_live(pk_sel);

    if (L < 0) {                       /* ficha que ela ainda nao tem */
        text_b(mt_buf, 10, 4, "???", C_SEL);
        for (int x = 10; x < 246; x++) pxb(mt_buf, x, 14, C_PANEL);
        text_b(mt_buf, 10, 22, "She hasn't found this topic yet.", C_TEXT);
        mt_pend = 1;
        return;
    }

    int t = pk_sel, usada = pk_usada(t);
    text_b(mt_buf, 10, 4, live_name[L], C_SEL);
    text_b(mt_buf, 246 - textw(usada ? "done" : "A start"), 4,
           usada ? "done" : "A start", C_PANELED);
    for (int x = 10; x < 246; x++) pxb(mt_buf, x, 14, C_PANEL);

    // a chamada da live e, embaixo, a descricao do comando
    text_b(mt_buf, 10, 18, live_title[L], C_TEXT);
    {
        const char *d = live_desc[L];
        for (int i = 0; i < 41 && d[i]; i++)
            draw_char_b(mt_buf, 10 + i * FONT_W, 30, d[i], C_PANELED);
    }

    int y = 46;
    if (live_fol[L]) {
        // FollowerDiffComponent: so setas, sem numero - o quanto rende depende
        // dos multiplicadores logo abaixo.
        trip_sprite(mt_buf, 8, y - 4, SP_ICO0_X, SP_ICO_W, SP_ICO_H);
        text_b(mt_buf, 38, y, "Followers", C_SEL);
        int ns = live_fol[L] / 4 + 1;
        if (ns > 6) ns = 6;
        for (int i = 0; i < ns; i++) mt_seta(150 + i * 8, y - 3, 1, C_GOOD_BLUE);
        y += 18;

        pk_mult(y, "Stream Streak Bonus", (bn_streak + 1) * 100); y += 9;
        if (bn_sns) { pk_mult(y, "Pre-Stream Alert Bonus", 120); y += 9; }
        if (t == 1) { pk_mult(y, "Gamer Girl Bonus", bn_game * 50 + 100); y += 9; }
        if (t == 2) { pk_mult(y, "Cinephile Bonus", bn_cine * 50 + 100); y += 9; }
        if (t == 9) { pk_mult(y, "Impact Bonus", bn_impact * 50 + 100); y += 9; }
        if (t == 5 || t == 6) { pk_mult(y, "Experience Bonus", bn_exp * 50 + 100); y += 9; }
        pk_mult(y, "Communication Bonus", bn_comm * 10 + 100); y += 9;
        if (bn_haru) { pk_mult(y, "Rabbit Hole Bonus", 100 - bn_haru); y += 9; }
        y += 6;
    }

    if (live_stress[L]) { mt_linha(y, 1, "Stress", stress, live_stress[L], 0, 100); y += 20; }
    if (live_favor[L])  { mt_linha(y, 2, "Affection", affection, live_favor[L], 0, amor_teto); y += 20; }
    if (live_yami[L])   { mt_linha(y, 3, "Darkness", darkness, live_yami[L], 0, 100); y += 20; }

    // TooltipManager.ShowAction: a secao so aparece quando a acao mexe em algum
    // contador. Toda live sobe o Communication.
    if (y <= 164) {
        int x = 10;
        text_b(mt_buf, x, y, "Streaming Bonus", C_SEL);
        x += textw("Streaming Bonus") + 10;
        x = pk_conta(x, y, "Comm.", bn_comm, 1);
        if (live_ok[L]) x = pk_conta(x, y, "Impact", bn_impact, live_ok[L]);
        if (live_haru[L]) pk_conta(x, y, "Rabbit", bn_haru, live_haru[L]);
        y += 12;
    }

    int de = daypart % 3, para = (daypart + 1) % 3;
    text_b(mt_buf, 10, 178, MT_PARTE[de], C_SEL);
    text_b(mt_buf, 118, 178, ">>", C_PANEL);
    int n = 0; while (MT_PARTE[para][n]) n++;
    text_b(mt_buf, 246 - n * FONT_W, 178, MT_PARTE[para], C_SEL);
    mt_pend = 1;
}

static void draw_pick(void)
{
    fill_b(dt_buf, 0, 0, 256, 192, C_PANELBG);
    fill_b(dt_buf, 0, 0, 256, 12, C_PANEL);
    text_b(dt_buf, 4, 2, "Stream", C_BAR);
    botao_x(dt_buf, XB_X, XB_Y, C_BAR);
    for (int t = 0; t < N_TOPIC; t++) pk_chip(t);
    dt_pend = 1;
    dt_pal = pal_pick;
}

static int pk_live(int t)
{
    if (t == T_ANGEL && chip_lv[t] == N_LEVEL + 1) return LIVE_ANGEL6;
    return chip_lv[t] ? LIVE_OF(t, chip_lv[t]) : -1;
}

static int pk_usada(int t) { return chip_lv[t] && chip_used[t] >= chip_lv[t]; }

static int pk_pode(int t) { return chip_lv[t] && !pk_usada(t); }

// Texto da ficha, cortado no que cabe: o nome inteiro fica no painel de cima.
static void pk_texto(int x, int y, const char *s, uint8_t cor)
{
    int max = (CHIP_W - 14) / FONT_W, n = 0;
    while (s[n]) n++;
    for (int i = 0; i < max && s[i]; i++) {
        char ch = (n > max && i >= max - 2) ? '.' : s[i];
        draw_char_b(dt_buf, x + i * FONT_W, y, ch, cor);
    }
}

static void pk_chip(int t)
{
    int col = t / PK_ROWS, row = t % PK_ROWS;
    int x0 = PK_X0 + col * PK_DX, y0 = PK_Y0 + row * PK_DY;
    int lv = chip_lv[t], apaga = pk_usada(t);
    const uint8_t *p = chip_pic[lv ? (t == T_ANGEL ? 4 : lv - 1) : CHIP_UNK];

    for (int r = 0; r < CHIP_H; r++)
        for (int c = 0; c < CHIP_W; c++) {
            uint8_t v = p[r * CHIP_W + c];
            // A ficha ja usada sai em meio-tom: um pixel sim, um nao. Por cima
            // do preto da janela da o mesmo cinza transparente do jogo.
            if (!v) continue;
            // A moldura tem duas paletas na mesma tabela: a de cima e a mesma
            // arte apagada, que e como o jogo mostra a ficha ja transmitida.
            // Em xadrez ela virava um bloco cinza sujo.
            pxb(dt_buf, x0 + c, y0 + r, (uint8_t)(apaga ? v + CHIP_DIM : v));
        }

    uint8_t cor = (lv && !apaga) ? C_CHIP_TXT : C_CHIP_GRAY;
    int L = pk_live(t);
    if (L < 0) {
        text_b(dt_buf, x0 + 12, y0 + 9, "???", cor);
    } else {
        pk_texto(x0 + 7, y0 + 4, live_name[L], cor);
        pk_texto(x0 + 7, y0 + 15, live_title[L], cor);
    }
    if (t == pk_sel) {
        for (int c = -1; c <= CHIP_W; c++) {
            pxb(dt_buf, x0 + c, y0 - 1, C_CHIP_SEL);
            pxb(dt_buf, x0 + c, y0 + CHIP_H, C_CHIP_SEL);
        }
        for (int r = -1; r <= CHIP_H; r++) {
            pxb(dt_buf, x0 - 1, y0 + r, C_CHIP_SEL);
            pxb(dt_buf, x0 + CHIP_W, y0 + r, C_CHIP_SEL);
        }
    }
}

// "x1", "x4.5", "x0.87": o multiplicador chega em centesimos, e o texto sai
// alinhado a direita como no BonusComponent.
static void pk_mult(int y, const char *rot, int cem)
{
    char b[16];
    int n = 0;
    b[n++] = 'x';
    utoa_r((unsigned)(cem / 100), b + n);
    while (b[n]) n++;
    int f = cem % 100;
    if (f) {
        b[n++] = '.';
        b[n++] = (char)('0' + f / 10);
        if (f % 10) b[n++] = (char)('0' + f % 10);
        b[n] = 0;
    }
    text_b(mt_buf, 18, y, rot, C_PANELED);
    text_b(mt_buf, 246 - textw(b), y, b, C_TEXT);
}

// Um contador da secao "Streaming Bonus": "Impact 3>4".
static int pk_conta(int x, int y, const char *rot, int atual, int d)
{
    char b[12];
    text_b(mt_buf, x, y, rot, C_PANELED);
    x += textw(rot) + 6;
    utoa_r((unsigned)atual, b);
    text_b(mt_buf, x, y, b, C_TEXT);
    x += textw(b);
    text_b(mt_buf, x, y, ">", C_PANELED);
    utoa_r((unsigned)(atual + d), b);
    text_b(mt_buf, x + FONT_W, y, b, C_SEL);
    return x + FONT_W + textw(b) + 10;
}

static void draw_live_bottom(void)
{
    char b[12];
    // Montado em RAM: desenhar o chat direto na VRAM fazia a tela piscar a cada
    // comentario novo.
    uint8_t *vram = sub_gfx;
    sub_gfx = dt_buf;
    // Uma janela como as outras do sistema: fundo claro, texto escuro. Antes o
    // fundo era o indice 1, que so era escuro por acaso e mudava de cor
    // conforme a paleta que estivesse no ar.
    fill_b(sub_gfx, 0, 0, 256, 192, C_PANELBG);
    fill_b(sub_gfx, 0, 0, 256, 12, C_PANEL);
    text_b(sub_gfx, 4, 2, "* live", C_TEXT);
    if (scr_live != LIVE_IDEON && !ad_live_on) text_b(sub_gfx, 220, 2, "SKIP", C_TEXT);

    text_b(sub_gfx, 4, 15, live_title[scr_live], C_TEXT);
    utoa_r((unsigned)live_watch, b);
    int w = textw(b);
    text_b(sub_gfx, 4, 25, b, C_TEXT);
    text_b(sub_gfx, 8 + w, 25, "watching now  -  DAY", C_TEXT);
    utoa_r((unsigned)dia_tela(), b);
    text_b(sub_gfx, 8 + w + 21 * FONT_W, 25, b, C_TEXT);

    // As duas vagas de comentario escolhido, que antes ficavam por cima da arte.
    // Na live travada (_Live.isUncontrollable) nao ha o que escolher: as caixas
    // so tomariam 30 px que rendem mais tres comentarios no feed.
    for (int i = 0; i < LIVE_SLOTS && !live_uncontrol[scr_live] && !live_sem_ler; i++) {
        int x = 2 + i * (BOX_W + 4);
        fill_b(sub_gfx, x, BOX_Y, BOX_W, BOX_H, C_PANEL);
        for (int k = 0; k < BOX_W; k++) {
            pxb(sub_gfx, x + k, BOX_Y, C_PANELED);
            pxb(sub_gfx, x + k, BOX_Y + BOX_H - 1, C_PANELED);
        }
        for (int k = 0; k < BOX_H; k++) {
            pxb(sub_gfx, x, BOX_Y + k, C_PANELED);
            pxb(sub_gfx, x + BOX_W - 1, BOX_Y + k, C_PANELED);
        }
        if (live_slot[i] >= 0) {
            const char *c = SCR(live_slot[i]).text;
            for (int r = 0; r < 2 && *c; r++) {
                int n = wrap_one(c, 19);
                for (int j = 0; j < n; j++)
                    draw_char_b(sub_gfx, x + 4 + j * FONT_W, BOX_Y + 4 + r * 9,
                                c[j], C_TEXT);
                c += n;
                while (*c == ' ') c++;
            }
        } else {
            text_b(sub_gfx, x + 5, BOX_Y + 9, "pick a comment", C_TRACK);
        }
    }

    // O chat cresce de baixo para cima e cada comentario ocupa as linhas que
    // precisar - antes ele era cortado no caractere 39 e o resto sumia.
    int fy = FEED_Y1;
    // As linhas que nao cabem nao tem lugar na tela: sem isso o toque achava
    // a posicao antiga delas.
    for (int r = 0; r < LIVE_ROWS; r++) live_rh[r] = 0;
    for (int r = LIVE_ROWS - 1; r >= 0; r--) {
        int idx = live_row[r];
        if (idx < 0) continue;
        const char *c = SCR(idx).text;
        int nl = 0, off = 0;
        if (live_hot[r] == 3) {                  /* uma barra do rainbow */
            if (fy - 13 < ((live_uncontrol[scr_live] || live_sem_ler) ? FEED_TRAVADO : FEED_Y0)) break;
            fy -= 13;
            live_ry[r] = fy;
            live_rh[r] = 13;
            fill_b(sub_gfx, 4, fy, 248, 11, (uint8_t)(C_SC0 + live_cor[r]));
            continue;
        }
        while (c[off] && nl < 5) {
            off += wrap_one(c + off, FEED_COLS);
            while (c[off] == ' ') off++;
            nl++;
        }
        int h = nl * 9 + 4;
        if (fy - h < ((live_uncontrol[scr_live] || live_sem_ler) ? FEED_TRAVADO : FEED_Y0)) break;
        fy -= h;
        live_ry[r] = fy;
        live_rh[r] = h;
        // Apagado: some so o texto. O quadradinho rosa e o vao dele continuam
        // la, como se a mensagem tivesse sido riscada.
        for (int k = 0; k < 3; k++)
            for (int j = 0; j < 3; j++) pxb(sub_gfx, 6 + k, fy + 4 + j, C_SEL);
        if (live_off[r]) continue;
        uint8_t bg = live_hot[r] == 1 ? (uint8_t)(C_SC0 + live_cor[r])
                                      : (live_hot[r] == 2 ? C_TRACK : 0);
        if (bg) fill_b(sub_gfx, 4, fy, 248, h - 2, bg);
        for (int k = 0; k < 3; k++)
            for (int j = 0; j < 3; j++) pxb(sub_gfx, 6 + k, fy + 4 + j, C_SEL);
        off = 0;
        for (int i = 0; i < nl; i++) {
            int w2 = wrap_one(c + off, FEED_COLS);
            for (int j = 0; j < w2; j++)
                draw_char_b(sub_gfx, 14 + j * FONT_W, fy + 2 + i * 9,
                            c[off + j], C_TEXT);
            off += w2;
            while (c[off] == ' ') off++;
        }
    }

    // _Live.isUncontrollable: nas lives que sao cena de final nao ha o que
    // escolher, entao prometer "pick / delete" so engana.
    if (!ad_live_on) text_b(sub_gfx, 4, 164,
           live_uncontrol[scr_live] ? "she's not taking comments"
           : live_sem_ler ? "we're not reading comments"
           : live_reading ? "reading the picked comments"
                          : "touch  pick / delete",
           C_TEXT);
    if (scr_live != LIVE_IDEON && !ad_live_on) text_b(sub_gfx, 196, 164, "A  skip", C_TEXT);
    fill_b(sub_gfx, 0, LB_BAR_Y, 256, 16, C_PANEL);
    // O nome curto da velocidade: "Stream Speed: Overexcited Rambler" nao cabe
    // junto com o estilo da legenda.
    static const char *const SPD_CURTO[3] = { "As Usual", "Rambler",
                                              "Blue Hedgehog" };
    if (scr_live != LIVE_IDEON && !ad_live_on) {   /* Ideon: a velocidade vem travada */
        text_b(sub_gfx, 4, LB_BAR_Y + 4, "Y", C_SEL);
        text_b(sub_gfx, 4 + 2 * FONT_W, LB_BAR_Y + 4, SPD_CURTO[live_speed], C_TEXT);
    }
    int sx = 250 - textw(SUB_NOME[sub_estilo]);
    if (!ad_live_on) {
        text_b(sub_gfx, sx - 14, LB_BAR_Y + 4, "X", C_SEL);
        text_b(sub_gfx, sx, LB_BAR_Y + 4, SUB_NOME[sub_estilo], C_TEXT);
    }
    sub_gfx = vram;
    dt_pend = 1;
    // A paleta da live, nao a de baixo: e ela que traz as cores de superchat.
    // Era este dt_pal que desfazia o do enter_live - o vblank recopiava a
    // pal_bottom e os destaques saiam com as cores da area de trabalho.
    dt_pal = pal_live;
}

static void enter_live(void)
{
    live_step = 0; live_t = 0; live_reading = 0; live_read_i = 0;
    live_read_fase = 0;
    live_say = 0; live_pg = 0; live_pglen = 0; live_more = 0;
    live_fim = 0; live_hold = LIVE_SPD_MS[live_speed] * 60 / 1000;
    for (int r = 0; r < LIVE_ROWS; r++) live_rh[r] = 0;
    live_clip = CLIP_KASHIKOMA; live_loop = 0; live_af = 0; live_ak = -1;
    live_watch = followers / 5;
    if (live_watch < 192) live_watch = 192;      // Live.Awake
    for (int r = 0; r < LIVE_ROWS; r++) {
        live_row[r] = -1; live_hot[r] = 0; live_off[r] = 0; live_cor[r] = 0;
    }
    for (int i = 0; i < LIVE_SLOTS; i++) live_slot[i] = -1;
    live_sem_ler = 0;
    if (live_oiwai[scr_live]) {
        live_sem_ler = 1;
        for (int i = 0; i < N_SCRIPT; i++)
            if (SCR(i).kind == SC_READ) { live_sem_ler = 0; break; }
    }
    band_desl = 0; band_h = 0;
    dmaFillHalfWords(0, band_gfx + 256 * 192, 256 * 64);
    bgSetScroll(2, 0, 0);
    bgUpdate();
    live_open();
    // a camada da faixa so aparece durante a live
    clear_b(band_gfx, 0);
    bgShow(2);
    for (int i = 0; i < SC_N; i++) pal_live[C_SC0 + i] = sc_rgb[i];
    dt_pal = pal_live;
    dmaCopy(kk(pal_live), BG_PALETTE_SUB, 256 * 2);
    live_advance();
    draw_live_bottom();
    // A musica da live, como o jogo: a do dia (o startCast repete a escada do
    // Event_CheckBGM), ou a que o StartScenario da Netatip poe - so as de nivel
    // 5 e as do Internet Angel tem uma. O instrumental de Internet Overdose que
    // tocava aqui nao e tocado por codigo nenhum do jogo. Quem quiser outra
    // (os finais) escolhe DEPOIS desta chamada.
    if (live_bgm[scr_live]) bgm_outra(live_bgm[scr_live]);
    else bgm_desktop();
    state = ST_LIVE;
    t = 0;
}

// Avanca uma entrada do roteiro de Haishin_Day0.
static void live_advance(void)
{
    if (live_step >= N_SCRIPT) return;
    const script_t *e = &SCR(live_step);
    if (e->kind == SC_TALK) {
        live_diz(e->text);
        live_set_clip(e->clip, e->loop);
        // Playing(SoundType.SE_zubasi), logo depois do corte do pescoco
        if (scr_live == LIVE_DARKANGEL && e->clip == CLIP_B_NECKCUT_ANGEL5)
            sfx(SND_ZUBASI);
    } else if (e->kind == SC_RAINBOW) {
        live_feed_push(live_step, 3);
        sfx(SND_SUPERCHAT);                       /* SuperChatEffect */
        live_cor[LIVE_ROWS - 1] = e->bad;         /* a cor vem do roteiro */
    } else if (e->kind == SC_COMMENT) {
        // comentario com resposta e o que vale a pena escolher; bad e o anti
        int h = e->bad ? 2 : (e->reply ? 1 : 0);
        // LiveComment: com o _Live.isOiwai ligado, dois de cada tres ganham cor
        // (Random.Range(0, 3) < 2). E o que enche de superchat as lives de
        // nivel 5 e as do Internet Angel - faltava inteiro.
        if (!h && live_oiwai[scr_live] && rand() % 3 < 2) h = 1;
        live_feed_push(live_step, h);
        if (h == 1) sfx(SND_SUPERCHAT);           /* SuperChatEffect */
    } else {
        // Live.ReadComment: ela avisa antes de comecar a ler os escolhidos, com
        // uma das nove falas do StartRead e a reacao daquele assunto - o macaco
        // do Letsplay 3, o suco do Sponsorships 1.
        live_reading = 1;
        live_diz(read_line[rand() % N_READLINE]);
        live_set_clip(live_read_clip[live_sel], 1);
    }
    live_watch += (rand() % 3) - 1;      // Live.UpdateDetail
    live_step++;
}

static void draw_live_overlay(void)
{
    // barra de progresso, como a de um video: vermelha no que ja passou
    int n = N_SCRIPT ? N_SCRIPT : 1;
    int p = live_step * 256 / n;
    if (p > 256) p = 256;
    for (int y = PROG_Y; y < PROG_Y + PROG_H; y++)
        for (int x = 0; x < 256; x++)
            pxb(main_gfx, x, y, x < p ? C_DOWN : C_TRACK);

    // A camada da faixa e limpa inteira: um pedaco mais curto que o anterior
    // deixava o resto do texto velho aparecendo por cima do novo. Vai de 0 e
    // nao do BAND_TOP porque no Angel Explains a faixa fica em cima.
    fill_b(band_gfx, 0, 0, 256, 192, 0);
    if (!live_pg || !live_pglen) return;
    const char *ini[SUB_PGL];
    int len[SUB_PGL];
    int nl = 0, off = 0;
    while (off < live_pglen && nl < SUB_PGL) {
        int w = wrap_one(live_pg + off, SUB_COLS);
        if (off + w > live_pglen) w = live_pglen - off;
        ini[nl] = live_pg + off;
        len[nl] = w;
        nl++;
        off += w;
        while (off < live_pglen && live_pg[off] == ' ') off++;
    }
    // O Angel Explains poe os dois yukkuri no rodape da arte; ali embaixo a
    // faixa taparia a cara dos dois, entao nessa live ela sobe.
    int h = nl * 9 + 7;
    int y0 = (live_topic[scr_live] == 7) ? 6 : SUB_BOT - h;
    band_y0 = y0; band_h = h;
    fill_b(band_gfx, 0, y0, 256, h, C_PANEL);
    for (int i = 0; i < nl; i++)
        for (int j = 0; j < len[i]; j++) {
            if ((ini[i] - live_pg) + j >= live_rev) return;   /* ainda digitando */
            int cx = 5 + j * FONT_W, cyy = y0 + 4 + i * 9;
            uint8_t ed = SUB_EDGE[sub_estilo];
            if (ed != 255)
                for (int dy = -1; dy <= 1; dy++)
                    for (int dx = -1; dx <= 1; dx++)
                        if (dx || dy)
                            draw_char_b(band_gfx, cx + dx, cyy + dy, ini[i][j], ed);
            draw_char_b(band_gfx, cx, cyy, ini[i][j], SUB_FILL[sub_estilo]);
        }
}

// LiveScenario.Play: a fala segura STARTSPEED inteiro; o comentario segura
// STARTSPEED/14 por caractere - la sao caracteres japoneses, e uma linha de
// catorze deles corresponde a umas trinta e cinco letras nossas, entao a conta
// aqui usa 35 para o texto em ingles nao ficar parado oito segundos na tela.
static int live_dur(const script_t *e)
{
    int base = LIVE_SPD_MS[live_speed] * 60 / 1000;
    if (e->kind != SC_COMMENT && e->kind != SC_RAINBOW) return base;
    int n = 0;
    while (e->text[n]) n++;
    int d = base * n / 35;
    if (d < base / 4) d = base / 4;
    // LiveScenario: em ingles o BASESPEED desta live e dividido por 2.
    if (scr_live == LIVE_GINGA) d = (d + 1) / 2;
    // Ending_Ideon: BASESPEED / 2,5, arredondado para cima.
    if (scr_live == LIVE_IDEON) d = (d * 2 + 4) / 5;
    return d;
}

// Uma linha de texto cortada na largura pedida, sem quebrar palavra.
static int wrap_one(const char *t, int cols)
{
    int n = 0;
    while (t[n] && n < cols) n++;
    if (t[n]) {
        int brk = n;
        while (brk > 0 && t[brk] != ' ') brk--;
        if (brk) n = brk;
    }
    return n;
}

static void draw_bank_bottom(void)
{
    // A mesma tela de quando ela sai de casa: o "print" da area de trabalho com
    // o brilho pela metade, sem nada para clicar enquanto a animacao roda em
    // cima. O botao de avancar o dia nem aparece, porque o tempo da live so e
    // cobrado quando ela acaba.
    // As transformacoes dos dias 27 e 28 do Internet Overdose desenham a
    // propria tela de baixo, quadro a quadro (io_bank_baixo).
    if (io_on && (io_fase == IOF_H27 || io_fase == IOF_H28)) return;
    escurecer_desktop();
    uint8_t *vram = sub_gfx;
    sub_gfx = dt_buf;
    text_b(sub_gfx, 96, TASKBAR_Y + 5, "SKIP", C_PANEL);
    sub_gfx = vram;
}

static int live_lines(const char *t, const char **ini, int *len)
{
    int n = 0;
    while (*t && n < SUB_MAXL) {
        int w = wrap_one(t, SUB_COLS);
        ini[n] = t;
        len[n] = w;
        n++;
        t += w;
        while (*t == ' ') t++;
    }
    return n;
}

static void live_page(const char *t)
{
    live_pg = t;
    int n = 0;
    for (int i = 0; i < SUB_PGL && t[n]; i++) {
        n += wrap_one(t + n, SUB_COLS);
        while (t[n] == ' ' && i < SUB_PGL - 1) n++;
    }
    live_pglen = n;
    live_more = t[n] != 0;
    live_rev = 0;
    live_revq = 0;
}

// Comeca uma fala nova pelo primeiro pedaco.
static void live_diz(const char *t)
{
    live_say = t;
    if (t && *t) live_page(t);
    else { live_pg = 0; live_pglen = 0; live_rev = 0; live_more = 0; }
}

// A VRAM do DS nao aceita escrita de 8 bits - "ptr[i] = c" e descartado em
// silencio. Cada pixel vira leitura-modificacao-escrita de 16 bits.
static void pxb(uint8_t *base, int x, int y, uint8_t c)
{
    if (x < 0 || x >= 256 || y < 0 || y >= 192) return;
    uint16_t *p = (uint16_t *)base + (y * 256 + x) / 2;
    if (x & 1) *p = (*p & 0x00FF) | ((uint16_t)c << 8);
    else       *p = (*p & 0xFF00) | c;
}

// Um emoji tem 12 px de largura - duas celulas da fonte - e sai colorido, da
// paleta reservada. O texto o escreve como dois caracteres: este desenha, e o
// seguinte (EMOJI_N) so ocupa o lugar. Devolve 1 quando ja tratou.
static int emoji_blit(uint8_t *b, int x, int y, int gi)
{
    if (gi == EMOJI_N) return 1;
    if (gi < EMOJI_1 || gi >= EMOJI_1 + N_EMOJI) return 0;
    const uint8_t *e = emoji_pix[gi - EMOJI_1];
    for (int r = 0; r < EMOJI_H; r++)
        for (int i = 0; i < EMOJI_W; i++) {
            uint8_t v = e[r * EMOJI_W + i];
            if (v) pxb(b, x + i, y + r, (uint8_t)(C_EMOJI0 + v - 1));
        }
    return 1;
}

static void draw_char_b(uint8_t *b, int x, int y, char ch, uint8_t c)
{
    int gi = (unsigned char)ch;   /* emoji sao 127+: com char
                                        assinado eles viriam negativos */
    if (emoji_blit(b, x, y, gi)) return;
    if (gi < FONT_FIRST || gi > FONT_LAST) return;
    const uint8_t *g = &font6x8[(gi - FONT_FIRST) * FONT_H];
    for (int r = 0; r < FONT_H; r++)
        for (int i = 0; i < FONT_W; i++)
            if (g[r] & (1 << i)) pxb(b, x + i, y + r, c);
}

static void text_b(uint8_t *b, int x, int y, const char *s, uint8_t c)
{
    for (; *s; s++, x += FONT_W) draw_char_b(b, x, y, *s, c);
}

static void text_n(uint8_t *b, int x, int y, const char *s, int n, uint8_t c)
{
    for (int i = 0; i < n && s[i]; i++) draw_char_b(b, x + i * FONT_W, y, s[i], c);
}

// Preenchimento de tela cheia via DMA: por pixel a 16 bits derruba o framerate
// (49.152 escritas por frame). Com dmaFillHalfWords volta a 60 fps.
static void clear_b(uint8_t *b, uint8_t c)
{
    dmaFillHalfWords((c << 8) | c, b, 256 * 192);
}

// Quantas linhas o texto ocupa, respeitando as quebras que o jogo escreveu.
static int tip_linhas(const char *t)
{
    int n = 0;
    while (*t) {
        if (*t == '\n') { t++; n++; continue; }
        int w = wrap_one(t, TIP_COLS);
        int q = 0;
        while (q < w && t[q] != '\n') q++;
        t += q;
        while (*t == ' ') t++;
        n++;
    }
    return n ? n : 1;
}

static void draw_tip(void)
{
    if (tip_qual < 0) return;
    const char *t = tip_body[tip_qual];
    int nl = tip_linhas(t);
    int h = nl * 9 + 9 + (tip_rosto ? 10 : 0);
    int x = 6, y = tip_y;
    // O gatinho mora ABAIXO do balao, entao o espaco dele entra na conta: sem
    // isso ele era empurrado para dentro da caixa e ficava por cima do texto.
    int reserva = tip_rosto ? 4 : CAT_SZ + 9;
    if (y + h + reserva > TASKBAR_Y - 2) y = TASKBAR_Y - 2 - h - reserva;
    if (y < 9) y = 9;                /* o rabinho fica acima do balao */

    // A forma do tooltip_balloon do jogo: cantos cortados, borda roxa de um
    // pixel e o rabinho apontando para baixo, no canto direito.
    fill_b(sub_gfx, x, y, TIP_W, h, C_BUB);
    for (int i = 0; i < 2; i++) {
        pxb(sub_gfx, x + i, y + 1 - i, C_BUB);
        pxb(sub_gfx, x + TIP_W - 1 - i, y + 1 - i, C_BUB);
        pxb(sub_gfx, x + i, y + h - 2 + i, C_BUB);
        pxb(sub_gfx, x + TIP_W - 1 - i, y + h - 2 + i, C_BUB);
    }
    for (int i = 2; i < TIP_W - 2; i++) {
        pxb(sub_gfx, x + i, y, C_BUBED);
        pxb(sub_gfx, x + i, y + h - 1, C_BUBED);
    }
    for (int i = 2; i < h - 2; i++) {
        pxb(sub_gfx, x, y + i, C_BUBED);
        pxb(sub_gfx, x + TIP_W - 1, y + i, C_BUBED);
    }
    for (int i = 0; i < 2; i++) {       /* os cantos cortados */
        pxb(sub_gfx, x + 1 - i, y + 1 + i, C_BUBED);
        pxb(sub_gfx, x + TIP_W - 2 + i, y + 1 + i, C_BUBED);
        pxb(sub_gfx, x + 1 - i, y + h - 2 - i, C_BUBED);
        pxb(sub_gfx, x + TIP_W - 2 + i, y + h - 2 - i, C_BUBED);
    }
    // O rabinho aponta para QUEM FALA. Quando e a Ame (o rosto dela vem dentro
    // do balao) ele sobe para o icone que ela esta explicando; quando e o
    // P-chan, ele desce para o gatinho, que fica logo abaixo.
    int rab = tip_x - 4;
    if (rab < x + 6) rab = x + 6;
    if (rab > x + TIP_W - 14) rab = x + TIP_W - 14;
    for (int i = 0; i < 7; i++) {
        int ry = tip_rosto ? (y - 1 - i) : (y + h + i);
        for (int j = 0; j <= 6 - i; j++) pxb(sub_gfx, rab + j, ry, C_BUB);
        pxb(sub_gfx, rab + 7 - i, ry, C_BUBED);
        pxb(sub_gfx, rab, ry, C_BUBED);
    }

    // O P-chan fica embaixo do balao, alinhado com o rabinho. Antes o limite da
    // taskbar o empurrava para dentro da caixa, em cima do texto.
    if (!tip_rosto) {
        int gx = rab - CAT_SZ / 2 + 4, gy = y + h + 7;
        if (gx < 0) gx = 0;
        if (gx > 256 - CAT_SZ) gx = 256 - CAT_SZ;
        for (int cy = 0; cy < CAT_SZ; cy++)
            for (int cx = 0; cx < CAT_SZ; cx++) {
                uint8_t v = cat_pix[cy * CAT_SZ + cx];
                if (v) pxb(sub_gfx, gx + cx, gy + cy, CAT_SLOT[v - 1]);
            }
    }
    int ty = y + 4;
    if (tip_rosto) {
        for (int fy = 0; fy < FACE_SZ; fy++)
            for (int fx = 0; fx < FACE_SZ; fx++) {
                uint8_t v = ame_face[fy * FACE_SZ + fx];
                if (v) pxb(sub_gfx, x + 5 + fx, ty - 2 + fy, v);
            }
        text_b(sub_gfx, x + 22, ty + 1, "Ame", C_BUBED);
        ty += 12;
    }
    while (*t) {
        if (*t == '\n') { t++; ty += 9; continue; }
        int w = wrap_one(t, TIP_COLS);
        int q = 0;
        while (q < w && t[q] != '\n') q++;
        for (int i = 0; i < q; i++)
            draw_char_b(sub_gfx, x + 6 + i * FONT_W, ty, t[i], C_BUBED);
        t += q;
        while (*t == ' ') t++;
        ty += 9;
    }
}


/* --- o menu Start (ngov3.StartMenuView) ------------------------------------ */
#define SM_W     104              /* a largura do menu */
#define SM_FAIXA 12               /* a faixa com o logo, na esquerda */
#define SM_ITEM  22
#define SM_N     6
#define SM_H     (SM_N * SM_ITEM + 8)
#define SM_Y     (TASKBAR_Y - SM_H)
#define SM_TWEEN 6                /* _tweenMillisecond 100 = 6 quadros */
static const char *const SM_TXT[SM_N] = { "New Game", "Load Game", "My Pictures",
                                          "Control Panel", "Restart", "Shut Down" };
static int cp_boot = 0;           /* o Control Panel veio da tela de saves */
static void om_mypics(void);
static int sm_estado = 0;         /* 0 fechado, 1 subindo, 2 aberto, 3 descendo */
static int sm_f = 0, sm_toque = -1;
static int sm_jan = 0;            /* 1 Control Panel, 2 Restart, 3 Shut Down */
static int cp_bgm = 100, cp_se = 100, cp_net = 1;     /* os valores no ar (e no cartao) */
static int cp_bgm0, cp_se0, cp_net0, cp_dica = 0;     /* para o Cancel */
static int boot_direto = 0;       /* 1 Load Game, 2 New Game: pula o boot */
static int cp_solta = 0;          /* espera o dedo sair antes de ler de novo */
static int novo_jogo = 0;         /* New Game: o dia 1 com os status do comeco */

// Quanto o menu ainda esta abaixo da posicao final: OutSine nos 6 quadros.
static int sm_desl(void)
{
    if (sm_estado == 2) return 0;
    if (sm_estado == 0) return SM_H;
    int f = sm_f > SM_TWEEN ? SM_TWEEN : sm_f;
    int s = sinLerp((int16_t)(f * 8192 / SM_TWEEN));          /* 0..4096 */
    int p = sm_estado == 1 ? s : 4096 - s;                    /* aberto */
    return SM_H - SM_H * p / 4096;
}

static void sm_px(int x, int y, uint8_t c)
{
    if (y < TASKBAR_Y) pxb(sub_gfx, x, y, c);              /* sai de tras da barra */
}

// Uma letra deitada (lida de baixo para cima), para o logo da faixa.
static void sm_letra_deitada(int x, int y, char ch, uint8_t c)
{
    int gi = (unsigned char)ch;
    if (gi < FONT_FIRST || gi > FONT_LAST) return;
    const uint8_t *g = &font6x8[(gi - FONT_FIRST) * FONT_H];
    for (int r = 0; r < FONT_H; r++)
        for (int i = 0; i < FONT_W; i++)
            if (g[r] & (1 << i)) sm_px(x + r, y - i, c);
}

// O botao START (button_start): em relevo, o logo e o texto; com o menu aberto,
// afundado (start_pressed) e o conteudo um pixel para baixo e para a direita.
static void sm_botao(void)
{
    int x0 = 2, y0 = TASKBAR_Y + 2, w = 48, h = 15;
    int baixo = sm_estado == 1 || sm_estado == 2;
    uint8_t claro = baixo ? C_PANELED : C_PANEL, escuro = baixo ? C_PANEL : C_PANELED;
    fill_b(sub_gfx, x0, y0, w, h, C_BUB);
    for (int i = 0; i < w; i++) { pxb(sub_gfx, x0 + i, y0, claro); pxb(sub_gfx, x0 + i, y0 + h - 1, escuro); }
    for (int i = 0; i < h; i++) { pxb(sub_gfx, x0, y0 + i, claro); pxb(sub_gfx, x0 + w - 1, y0 + i, escuro); }
    int d = baixo ? 1 : 0;
    for (int r = 0; r < SM_LOGO_H; r++)
        for (int c = 0; c < SM_LOGO_W; c++) {
            uint8_t v = sm_logo[r * SM_LOGO_W + c];
            if (v) pxb(sub_gfx, x0 + 2 + c + d, y0 + 2 + r + d, v);
        }
    // "START" com as letras juntas (5 px), para caber ao lado do logo
    static const char T[] = "START";
    for (int j = 0; T[j]; j++) draw_char_b(sub_gfx, x0 + 20 + j * 5 + d, y0 + 4 + d, T[j], C_TEXT);
}

static void sm_desenha(void)
{
    if (sm_estado == 0) return;
    int y0 = SM_Y + sm_desl();
    for (int y = y0; y < TASKBAR_Y; y++)
        for (int x = 0; x < SM_W; x++) {
            uint8_t c = C_BUB;
            if (x == 0 || x == SM_W - 1 || y == y0) c = C_PANELED;
            else if (x <= SM_FAIXA) {
                // a faixa: do lilas claro em cima ao anil embaixo, pontilhada
                int k = (y - y0) * 4 / SM_H;
                c = (k == 0) ? C_PANELED : (k == 1 ? (((x + y) & 1) ? C_PANELED : C_BUBED)
                                                    : C_BUBED);
            }
            sm_px(x, y, c);
        }
    // o logo, deitado
    {
        const char *lg = "Needy Streamer Overload";
        int yy = y0 + SM_H - 3;
        for (int j = 0; lg[j]; j++) sm_letra_deitada(3, yy - j * 5, lg[j], C_PANEL);
    }
    for (int i = 0; i < SM_N; i++) {
        int iy = y0 + 6 + i * SM_ITEM;
        if (sm_toque == i) {
            for (int y = iy; y < iy + SM_ITEM - 2; y++)
                for (int x = SM_FAIXA + 2; x < SM_W - 2; x++) sm_px(x, y, C_BUBED);
        }
        for (int x = SM_FAIXA + 2; x < SM_W - 2; x++) sm_px(x, iy + SM_ITEM - 1, C_PANELED);
        const char *t = SM_TXT[i];
        int tx = SM_FAIXA + 2 + (SM_W - SM_FAIXA - 4 - textw(t)) / 2;
        int ty = iy + (SM_ITEM - 8) / 2 - 1;
        if (ty + 8 <= TASKBAR_Y)
            text_b(sub_gfx, tx, ty, t, sm_toque == i ? C_PANEL : C_BUBED);
    }
}

/* --- as janelas do menu: a tela de baixo inteira ---------------------------- */
#define CP_BX 56                   /* a barra dos volumes */
#define CP_BW 184
#define CP_Y_BGM 34
#define CP_Y_SE  66
#define CP_Y_NET 132
#define CP_BOT_Y 170

static void cp_caixa(int x, int y, int marcada)
{
    if (marcada) {
        for (int r = 0; r < SM_ICO; r++)
            for (int c = 0; c < SM_ICO; c++)
                if (sm_kangel[r * SM_ICO + c]) pxb(sub_gfx, x + c, y + r, sm_kangel[r * SM_ICO + c]);
    } else {
        fill_b(sub_gfx, x, y, SM_ICO, SM_ICO, C_BAR);
    }
}

static void cp_barra(int y, int v)
{
    int cheio = CP_BW * v / 100;
    fill_b(sub_gfx, CP_BX, y, CP_BW, 8, C_TRACK);
    fill_b(sub_gfx, CP_BX, y, cheio, 8, C_SEL);
    // o puxador redondo
    int cx = CP_BX + cheio, cy = y + 4;
    for (int dy = -5; dy <= 5; dy++)
        for (int dx = -5; dx <= 5; dx++) {
            int d = dx * dx + dy * dy;
            if (d <= 16) pxb(sub_gfx, cx + dx, cy + dy, C_PANEL);
            else if (d <= 26) pxb(sub_gfx, cx + dx, cy + dy, C_PANELED);
        }
}

static void cp_botao(int x, int w, const char *t)
{
    fill_b(sub_gfx, x, CP_BOT_Y, w, 16, C_PANELBG);
    for (int i = 0; i < w; i++) { pxb(sub_gfx, x + i, CP_BOT_Y, C_PANELED);
                                  pxb(sub_gfx, x + i, CP_BOT_Y + 15, C_PANELED); }
    for (int i = 0; i < 16; i++) { pxb(sub_gfx, x, CP_BOT_Y + i, C_PANELED);
                                   pxb(sub_gfx, x + w - 1, CP_BOT_Y + i, C_PANELED); }
    text_b(sub_gfx, x + (w - textw(t)) / 2, CP_BOT_Y + 4, t, C_TEXT);
}

static void sm_janela_desenha(void)
{
    static const char *const TIT[4] = { "", "Control Panel", "Restart", "Shut Down" };
    uint8_t *vram = sub_gfx;
    sub_gfx = dt_buf;
    fill_b(sub_gfx, 0, 0, 256, 192, C_BUB);
    fill_b(sub_gfx, 0, 0, 256, 13, C_BUBED);
    fill_b(sub_gfx, 3, 3, 7, 7, C_PANEL);
    text_b(sub_gfx, 14, 3, TIT[sm_jan], C_PANEL);
    for (int y = 13; y < 192; y++) { pxb(sub_gfx, 0, y, C_PANELED); pxb(sub_gfx, 255, y, C_PANELED); }
    for (int x = 0; x < 256; x++) pxb(sub_gfx, x, 191, C_PANELED);
    char b[8];
    if (sm_jan == 1) {
        text_b(sub_gfx, 12, CP_Y_BGM - 14, "My Music", C_BUBED);
        utoa_r((unsigned)cp_bgm, b);
        text_esc(sub_gfx, 12, CP_Y_BGM - 4, b, C_BUBED, 2);
        cp_barra(CP_Y_BGM, cp_bgm);
        text_b(sub_gfx, 12, CP_Y_SE - 14, "Sound", C_BUBED);
        utoa_r((unsigned)cp_se, b);
        text_esc(sub_gfx, 12, CP_Y_SE - 4, b, C_BUBED, 2);
        cp_barra(CP_Y_SE, cp_se);
        text_b(sub_gfx, 12, 88, "Language", C_BUBED);
        cp_caixa(24, 100, 1);
        text_b(sub_gfx, 40, 102, "English", C_BUBED);
        text_b(sub_gfx, 12, CP_Y_NET - 14, "Internet", C_BUBED);
        cp_caixa(24, CP_Y_NET, cp_net);
        text_b(sub_gfx, 40, CP_Y_NET + 2, "Connected", C_BUBED);
        cp_caixa(122, CP_Y_NET, !cp_net);
        text_b(sub_gfx, 138, CP_Y_NET + 2, "Disconnected", C_BUBED);
        // o P-chan, que explica a opcao da internet
        for (int cy = 0; cy < CAT_SZ; cy++)
            for (int cx = 0; cx < CAT_SZ; cx++) {
                uint8_t v = cat_pix[cy * CAT_SZ + cx];
                if (v) pxb(sub_gfx, 224 + cx, CP_Y_NET - 30 + cy, CAT_SLOT[v - 1]);
            }
        cp_botao(20, 100, "Cancel");
        cp_botao(136, 100, "OK");
        if (cp_dica) {
            static const char *const DICA =
                "This one doesn't do much... unless you are heading for a very "
                "special ending. Only then will it matter whether she is still "
                "connected. I won't say which one, P-chan.";
            int x = 8, y = 36, h = 0;
            const char *t = DICA;
            while (*t) { int w = wrap_one(t, 36); t += w; while (*t == ' ') t++; h += 9; }
            h += 10;
            fill_b(sub_gfx, x, y, 240, h, C_BUB);
            for (int i = 0; i < 240; i++) { pxb(sub_gfx, x + i, y, C_BUBED); pxb(sub_gfx, x + i, y + h - 1, C_BUBED); }
            for (int i = 0; i < h; i++) { pxb(sub_gfx, x, y + i, C_BUBED); pxb(sub_gfx, x + 239, y + i, C_BUBED); }
            // o rabinho, descendo para o gatinho
            for (int i = 0; i < 7; i++) {
                for (int j = 0; j <= 6 - i; j++) pxb(sub_gfx, 230 + j, y + h + i, C_BUB);
                pxb(sub_gfx, 230, y + h + i, C_BUBED); pxb(sub_gfx, 237 - i, y + h + i, C_BUBED);
            }
            t = DICA;
            int ty = y + 5;
            while (*t) {
                int w = wrap_one(t, 36);
                for (int i = 0; i < w; i++) draw_char_b(sub_gfx, x + 8 + i * FONT_W, ty, t[i], C_BUBED);
                t += w; while (*t == ' ') t++;
                ty += 9;
            }
        }
    } else {
        // RebootDialog / ShutDownDialog
        const char *m = sm_jan == 2 ? "Return to Title Screen?" : "Goodbye!";
        text_b(sub_gfx, (256 - textw(m)) / 2, 80, m, C_BUBED);
        cp_botao(20, 100, "Cancel");
        cp_botao(136, 100, "OK");
    }
    sub_gfx = vram;
    dt_pal = pal_bottom;
    dt_pend = 1;
}

static void sm_janela_abre(int j)
{
    sm_jan = j;
    cp_bgm0 = cp_bgm; cp_se0 = cp_se; cp_net0 = cp_net; cp_dica = 0;
    cp_solta = 1;
    state = ST_SMJAN; t = 0;
    sm_janela_desenha();
}

static void sm_janela_fecha(void)
{
    sm_jan = 0;
    if (cp_boot) {
        // Boot.openControlPanel: de volta a escolha do save
        cp_boot = 0;
        dt_pend = 0;
        dmaCopy(kk(pal_login), BG_PALETTE_SUB, 256 * 2);
        state = ST_USER; t = 0;
        return;
    }
    state = ad_fim ? ST_ADIEU : ST_DESKTOP; t = 0;
    dt_pal = pal_bottom;
    dirty = 1;
}

// O toque e a animacao do menu na area de trabalho. 1 = consumiu o quadro.
static int sm_desk(int k)
{
    if (sm_estado == 1 || sm_estado == 3) {
        dirty = 1;
        if (++sm_f >= SM_TWEEN) { sm_estado = sm_estado == 1 ? 2 : 0; sm_f = 0; }
        return 0;
    }
    if (sm_toque >= 0) {
        // o item piscou marcado um quadro; agora a acao
        int i = sm_toque;
        sm_toque = -1;
        sm_estado = 3; sm_f = 0; dirty = 1;
        sfx(SND_UI_CLICK);
        if (i == 0 || i == 1) {
            // OnNewGame / OnStartGame: o boot zera a partida
            sfx(SND_UI_CONFIRM);
            sm_estado = 0;
            boot_direto = i == 0 ? 2 : 1;
            bgm_stop();
            state = ST_BIOS; t = 0;
        } else if (i == 2) {
            sm_estado = 0;
            om_mypics();                  /* My Pictures */
        } else {
            sm_estado = 0;
            sm_janela_abre(i - 2);
        }
        return 1;
    }
    if (!(k & KEY_TOUCH)) return 0;
    touchPosition tp;
    touchRead(&tp);
    int no_start = tp.py >= TASKBAR_Y && tp.px < 52;
    if (sm_estado == 2) {
        if (tp.px < SM_W && tp.py >= SM_Y + 6 && tp.py < TASKBAR_Y) {
            int i = (tp.py - SM_Y - 6) / SM_ITEM;
            if (i >= 0 && i < SM_N) { sm_toque = i; dirty = 1; }
            return 1;
        }
        // fora do menu (ou no START de novo): fecha
        sm_estado = 3; sm_f = 0; dirty = 1;
        return 1;
    }
    if (no_start && !rot_on && (fim_atual < 0 || ad_fim)) {
        sfx(SND_UI_CLICK);
        tip_qual = -1;
        sm_estado = 1; sm_f = 0; dirty = 1;
        return 1;
    }
    return 0;
}

static void sm_janela_input(int k)
{
    if (!cp_boot) anim_tick();                     /* a webcam segue viva */
    int held = keysHeld();
    touchPosition tp;
    if ((held & KEY_TOUCH) || (k & KEY_TOUCH)) touchRead(&tp);
    // o toque que fechou a dica (ou que abriu a janela) nao arrasta barra
    if (cp_solta) {
        if (!(held & KEY_TOUCH)) cp_solta = 0;
        return;
    }
    if (sm_jan == 1) {
        if (cp_dica) {
            if (k & (KEY_TOUCH | KEY_A | KEY_B)) { cp_dica = 0; cp_solta = 1; sm_janela_desenha(); }
            return;
        }
        // as barras: arrastar
        if (held & KEY_TOUCH) {
            int *alvo = 0;
            if (tp.py >= CP_Y_BGM - 6 && tp.py < CP_Y_BGM + 14) alvo = &cp_bgm;
            if (tp.py >= CP_Y_SE - 6 && tp.py < CP_Y_SE + 14) alvo = &cp_se;
            if (alvo && tp.px >= CP_BX - 6 && tp.px < CP_BX + CP_BW + 6) {
                int v = (tp.px - CP_BX) * 100 / CP_BW;
                if (v < 0) v = 0;
                if (v > 100) v = 100;
                if (v != *alvo) {
                    // o Sound toca um SE_per a cada mudanca (ThrottleFrame)
                    if (alvo == &cp_se && (v / 10) != (*alvo / 10)) sfx(SND_UI_SELECT);
                    *alvo = v;
                    audio_vol(cp_bgm, cp_se);
                    sm_janela_desenha();
                }
                return;
            }
        }
        if (k & KEY_TOUCH) {
            if (tp.py >= CP_Y_NET - 2 && tp.py < CP_Y_NET + 14) {
                int n = tp.px < 118 ? 1 : 0;
                if (n != cp_net) { cp_net = n; sfx(SND_UI_SELECT); sm_janela_desenha(); }
                return;
            }
            if (tp.px >= 222 && tp.py >= CP_Y_NET - 32 && tp.py < CP_Y_NET - 2) {
                cp_dica = 1; sfx(SND_UI_CLICK); sm_janela_desenha();
                return;
            }
        }
    }
    int ok = (k & KEY_A) || ((k & KEY_TOUCH) && tp.py >= CP_BOT_Y && tp.py < CP_BOT_Y + 16 &&
                             tp.px >= 136 && tp.px < 236);
    int cancela = (k & KEY_B) || ((k & KEY_TOUCH) && tp.py >= CP_BOT_Y && tp.py < CP_BOT_Y + 16 &&
                                  tp.px >= 20 && tp.px < 120);
    if (cancela) {
        sfx(SND_UI_CANCEL);
        if (sm_jan == 1) {                         /* ResetVolume */
            cp_bgm = cp_bgm0; cp_se = cp_se0; cp_net = cp_net0;
            audio_vol(cp_bgm, cp_se);
        }
        sm_janela_fecha();
        return;
    }
    if (ok) {
        sfx(SND_UI_CONFIRM);
        if (sm_jan == 2) {                         /* RebootDialog.OnSubmit */
            sm_jan = 0;
            bgm_stop();
            state = ST_BIOS; t = 0;
            return;
        }
        if (sm_jan == 3) {                         /* ShutDownDialog: Application.Quit */
            // no DS o jogo "fecha" voltando ao boot (desligar no emulador
            // so deixava a tela de cima quebrada)
            sm_jan = 0;
            bgm_stop();
            state = ST_BIOS; t = 0;
            return;
        }
        if (sm_jan == 1) sav_salva();
        sm_janela_fecha();
    }
}

// ngov3.Shortcut: o atalho da escolha de assunto so responde de noite; nos
// outros periodos ele fica apagado e o balao explica que e hora de juntar
// ideia.
static int pode_stream(void) { return daypart % 3 == 2; }

static int app_tem_ideia(int i)
{
    for (int j = 0; j < 5; j++)
        if (APP_JK[i][j] && chip_espera(APP_JK[i][j])) return 1;
    return 0;
}

// ngov3.NotificationManager.ChipNotifier: a ficha nova nao se anuncia sozinha.
// Ela chega como notificacao na barra, com o System_NewNeta, e e o clique nela
// que abre a janela de Epiphany. Antes a janela pulava na cara do jogador antes
// mesmo de a Ame comentar o que tinha acabado de acontecer.
static void chip_avisa(int t)
{
    // A ficha nasce de um papo dela: o LineMaster tem uma conversa por assunto
    // e nivel, e o Separator_neta marca onde ela comeca.
    int lv = chip_lv[t];
    if (t < N_NETA_TOPIC && lv >= 1 && lv <= N_NETA_LV) {
        int k = t * N_NETA_LV + lv - 1;
        if (neta_len[k]) {
            jn_add(0, JK_SEP, 0, 0, 0);
            for (int i = 0; i < neta_len[k]; i++)
                jn_add(0, JK_NETA, neta_first[k] + i, 0, 0);
        }
    }
    if (n_toast < 4) {
        toast_txt[n_toast] = tip_body[TIP_NEWNETA];
        toast_chip[n_toast] = 1;
        n_toast++;
    }
    sfx(SND_NOTIFICATION);
}

// O bolinha com "!" que marca o que ainda rende ficha. Antes cada tela tinha
// a sua copia do mesmo desenho.
static void chip_marca(uint8_t *d, int bx, int by)
{
    for (int r = 0; r < 9; r++)
        for (int c = 0; c < 9; c++)
            if ((r - 4) * (r - 4) + (c - 4) * (c - 4) <= 16)
                pxb(d, bx + c, by + r, C_SEL);
    for (int r = 2; r < 6; r++) pxb(d, bx + 4, by + r, C_PANEL);
    pxb(d, bx + 4, by + 7, C_PANEL);
}

// O mesmo teste, mas para um bairro: quais passeios ainda rendem ficha.
static int chip_espera_lugar(const char *lugar)
{
    for (int t = 0; t < N_TOPIC; t++) {
        int prox = chip_used[t] + 1;
        if (prox > N_LEVEL || chip_lv[t] >= prox) continue;
        if (followers < chip_piso(prox)) continue;
        int L = LIVE_OF(t, prox);
        if (live_jouken[L] == JK_ODEKAKE && live_spot[L] &&
            mesmo_lugar(lugar, live_spot[L])) return 1;
    }
    return 0;
}

// Vale a pena um "!" nesse atalho? E o mesmo teste do chip_hint, so que sem
// entregar nada - o jogo marca assim os comandos que ainda rendem ficha.
static int chip_espera(int jk)
{
    for (int t = 0; t < N_TOPIC; t++) {
        int prox = chip_used[t] + 1;
        if (prox > N_LEVEL || chip_lv[t] >= prox) continue;
        if (followers < chip_piso(prox)) continue;
        if (live_jouken[LIVE_OF(t, prox)] == jk) return 1;
    }
    return 0;
}

static void enter_netrun(void)
{
    state = ST_NETRUN; t = 0;
    nr_t = 0;
    nr_vbl0 = vbl_count;
    nr_fim = 0;
    nr_i = nt_sel;
    nr_escuro = (nt_sel == 0);        /* so o video apaga a tela de baixo */
    nr_cortina = (nt_sel == 4);       /* o Dinder fecha a cortina */
    live_open();
    live_set_clip(nt_sel == 0 ? CAM_MOVIE()     /* WebCamManager.Movie() */
                : nt_sel == 4 ? CLIP_STREAM_AME_OUT_A
                              : CLIP_STREAM_AME_EGOSEARCHING, 0);
    /* Constants: o video e o forum levam SLOW, o resto MIDDLE */
    nr_dur = (nt_sel == 0) ? 264 : 132;
    draw_desktop();
    dt_pal = pal_bottom;
    if (nt_sel == 0) sfx(SND_GOSOGOSO);
    else sfx(SND_UI_CONFIRM);
}

// Uma mensagem nova chega: entra no historico e vira notificacao no desktop.
// ngov3.Event_Uzagarami_Dokuhaku: sorteia uma LineWeekDay ainda nao usada.
/* O final que o tempo pendente vai disparar. O go_avancar decide isso depois
   de somar o time_pend; aqui a mesma conta e feita antes, para quem comenta uma
   acao saber que a cena esta a um passo. */
static int fim_a_vista(void)
{
    int d = day, dp = daypart + time_pend;
    while (dp >= 3) { dp -= 3; d++; }
    if (d >= 30) return 1;
    // So Close Yet So Far: a noite do dia 10 sem os dez mil seguidores. Sem
    // esta linha o sorteio de conversa avulsa entrava JUNTO com o final - as
    // opcoes dele ficavam por cima da cena e comiam o toque na cartela.
    if (d == 10 && dp == 2 && followers < 10000) return 1;
    // Rainbow Girl: cinco Magic Paper e o anoitecer.
    if (dp == 2 && n_psy >= 5 && !gedatsu) return 1;
    return dp == 2 && (affection >= 120 || darkness == 0);
}

static void jn_recv(void)
{
    // Durante o Dia 1 a conversa toda e roteirizada: sem isto, as mensagens
    // avulsas dela se intercalavam com as do roteiro e apareciam como
    // notificacao por cima da cena.
    if (rot_on) return;
    // O mesmo vale para os finais. Olhar so o fim_pend nao bastava: quem chama
    // aqui e o end_sleep e o run_action, que comentam a acao ANTES de o tempo
    // passar. Nessa hora ainda e dia 29 e o final ainda nao foi marcado, entao
    // a fala avulsa saia na frente da cena. Por isso o teste olha o tempo que
    // esta para passar, nao o que ja passou.
    if (fim_atual >= 0 || fim_pend >= 0 || fim_a_vista()) return;
    if (sr_ocupado()) return;      /* a cena do corte/surto fala sozinha */
    int i = rand() % N_JINE_MSG;
    jn_add(0, JK_TEXT, i, 0, 0);
    if (n_toast < 4) { toast_chip[n_toast] = 0;
                       toast_txt[n_toast++] = jine_msg[i];
                       sfx(SND_NOTIFICATION); }
}

// ngov3.Event_WebCamSumaho: enquanto ela le e responde no JINE, a webcam
// mostra ela no celular e so depois volta para o idle.
static void jn_sumaho(void)
{
    // No Ending_Needy a webcam nao volta para o celular: ela fica no rosto da
    // crise ate a conversa tomar as duas telas. No INTERNET OVERDOSE vale o
    // mesmo, e por mais tempo: sao cinco dias em que o sprite dela e o do
    // surto, e cada mensagem do JINE estava puxando ela de volta ao celular.
    if (ky_on || io_on) return;
    if (anim_i != ame_talk()) { anim_set(ame_talk()); dirty = 1; }
    sumaho = SUMAHO_T;
}

/* Ha cena com roteiro no ar? Antes isto era so o `rot_on`, o roteiro dos
   primeiros dias - e por isso em TODA outra cena (Rainbow Girl, Nerdy Girl,
   Internet Overdose...) ela continuava respondendo figurinha no meio do
   dialogo, um instante depois do "Read". */
static int cena_roteiro(void)
{
    return rot_on || ev_on || ev2_on || av_on || bd_on || bm_on || bz_on || gd_on ||
           hl_on || ig_on || io_on || jk_on || kg_on || ky_on || ll_on ||
           lu_on || mvk_on || nd_on || ng_on || nm_on || nt_on || ov_on ||
           rb_on || su_on || wk_on || ym_on || gx_on || sr_on || da_on ||
           fim_atual >= 0 || fim_pend >= 0;
}

static void jn_send(int i)
{
    jn_add(1, JK_STAMP, 0, i, i);
    jn_last = i;
    jn_sent++;
    // Durante uma conversa roteirizada ela nao para para responder figurinha:
    // a figurinha entra no historico e ela segue falando, como no original.
    jn_step = cena_roteiro() ? 0 : 1;
    jn_wait = 90;                 /* 1,5 s a 60 Hz */
    sfx(SND_JINE_SEND);
    jn_scroll = 0;
    jn_sumaho();
    draw_jine();
}

// Passo seguinte da resposta: primeiro o "Read", depois a mensagem dela.
static void jn_tick(void)
{
    if (!jn_step || --jn_wait > 0) return;
    if (jn_step == 1) {
        for (int r = JN_ROWS - 1; r >= 0; r--)
            if (jn_who[r] == 1) { jn_read[r] = 1; break; }
        jn_step = 2;
        jn_wait = 24;             /* os 400 ms do UniTask.Delay */
        if (jn_sent >= 4) jn_wait = 60;   /* o de anti-spam demora 1 s */
        if (state == ST_JINE) draw_jine();
        return;
    }
    jn_step = 0;
    if (jn_sent >= 4) {
        jn_add(0, JK_RENDA, rand() % N_RENDA, jn_last, 0);
    } else if (rand() % 100 < 20) {
        return;                   /* 20% das vezes ela simplesmente ignora */
    } else {
        // Ela sorteia entre as falas daquela figurinha e as figurinhas dela.
        const stamp_t *st = &jine_stamps[jn_last];
        int n = st->n + N_AME_SP;
        int p = rand() % n;
        if (p < st->n) jn_add(0, JK_TEXT, -1 - p, jn_last, 0);
        else           jn_add(0, JK_STAMP, 0, jn_last, N_STAMP + (p - st->n));
    }
    sfx(SND_NOTIFICATION);
    jn_scroll = 0;
    // Com a janela fechada a resposta vira notificacao na barra, como qualquer
    // mensagem dela. Redesenhar o JINE aqui pintava a conversa por cima de
    // qualquer tela em que o jogador estivesse, e o que respondia aos botoes
    // continuava sendo a tela de tras.
    if (state != ST_JINE) {
        int ult = -1;
        for (int r = JN_ROWS - 1; r >= 0; r--)
            if (jn_who[r] == 0) { ult = r; break; }
        if (ult >= 0 && n_toast < 4 && jn_kind[ult] != JK_STAMP) {
            toast_chip[n_toast] = 0;
            toast_txt[n_toast++] = jn_text(ult);
        }
        jn_sumaho();
        dirty = 1;
    } else {
        draw_jine();
    }
}

static int jn_height(int r)
{
    if (jn_kind[r] == JK_SEP || jn_kind[r] == JK_SEPDAY || jn_kind[r] == JK_EV2SEP) return 12;
    if (jn_kind[r] == JK_STAMP) return STAMP_SZ + 2;
    if (jn_kind[r] == JK_FOTO) return JF_H + 4;
    int h = jn_lines(jn_text(r)) * JN_LINE + 6;
    // A foto dela tem 22 px e um balao de uma linha so tem 15: duas falas
    // curtas seguidas deixavam as fotinhas encostadas - na verdade sobrepostas
    // em 3 px. O balao dela nunca fica menor que a foto.
    if (jn_who[r] == 0 && h < AV_SZ) h = AV_SZ;
    return h;
}

// Recorta na area de conversa: sem isso o balao vazava para dentro da barra de
// titulo e da bandeja quando o historico rolava.
static void jn_px(int x, int y, uint8_t c)
{
    if (x < 0 || x >= 256 || y < jn_clip || y >= jn_fundo()) return;
    if (jn_duplo && y >= 192) pxb(jn_buf2, x, y - 192, c);
    else                      pxb(jn_buf, x, y, c);
}

static void jn_fill(int x, int y, int w, int h, uint8_t c)
{
    for (int j = 0; j < h; j++)
        for (int i = 0; i < w; i++) jn_px(x + i, y + j, c);
}

static void kb_moldura(int x, int y, int w, int h, uint8_t fundo)
{
    jn_fill(x, y, w, h, fundo);
    for (int i = 0; i < w; i++) { jn_px(x + i, y, C_PANELED); jn_px(x + i, y + h - 1, C_PANELED); }
    for (int j = 0; j < h; j++) { jn_px(x, y + j, C_PANELED); jn_px(x + w - 1, y + j, C_PANELED); }
}

/* A faixa do teclado: fundo, campo com o fim do texto, as teclas. */
static void kb_desenha(void)
{
    jn_fill(0, KB_TOP - 4, 256, 384 - (KB_TOP - 4), JN_BG_CONV);
    kb_moldura(6, KB_TOP, 244, KB_FLD_H, C_PANELBG);
    // Quebra por coluna, sem esperar palavra: e um campo de digitacao, e o
    // que importa e ver o fim do que se escreveu.
    int nl = kb_n / KB_COLS + 1, l0 = nl > 4 ? nl - 4 : 0;
    for (int l = l0; l < nl; l++) {
        int a = l * KB_COLS, n = kb_n - a;
        if (n > KB_COLS) n = KB_COLS;
        if (n > 0) jn_text_at(10, KB_TOP + 4 + (l - l0) * 9, kb_buf + a, n, C_TEXT);
        if (l == nl - 1)                              /* o cursor */
            jn_text_at(10 + (n > 0 ? n : 0) * FONT_W, KB_TOP + 4 + (l - l0) * 9,
                       "_", 1, C_SEL);
    }
    for (int r = 0; r < 4; r++)
        for (int i = 0; kb_rows[r][i]; i++) {
            int x = 13 + i * LG_KW, y = KB_KY + r * (LG_KH + 2);
            kb_moldura(x, y, LG_KW - 2, LG_KH, C_PANELBG);
            char c = kb_rows[r][i];
            if (kb_sh && c >= 'a' && c <= 'z') c = (char)(c - 32);
            jn_text_at(x + (LG_KW - 2 - FONT_W) / 2, y + 3, &c, 1, C_TEXT);
        }
    {
        int x = 13, y = KB_KY + 4 * (LG_KH + 2);
        for (int b = 0; b < 4; b++) {
            int w = KB_CTL_W[b] * LG_KW - 2;
            int ativo = (b == 0 && kb_sh) || (b == 3 && kb_n > 0);
            kb_moldura(x, y, w, LG_KH, ativo ? C_SEL : C_PANELBG);
            int n = 0; while (KB_CTL_R[b][n]) n++;
            jn_text_at(x + (w - n * FONT_W) / 2, y + 3, KB_CTL_R[b], n,
                       ativo ? C_BAR : C_TEXT);
            x += KB_CTL_W[b] * LG_KW;
        }
    }
}

/* Um toque na tela de baixo. Devolve 1 se foi o Send. */
static int kb_toque(int tx, int ty)
{
    int y = ty + 192;                     /* para as coordenadas do duplo */
    // DEBUG (tirar no fim, com as outras teclas): tocar no CAMPO completa a
    // frase ate passar dos 100, ja com o "Ame".
    if (y >= KB_TOP && y < KB_TOP + KB_FLD_H) {
        const char *f = " i love you more than anything in this world and i "
                        "will always stay by your side no matter what Ame forever";
        while (*f && kb_n < KB_MAX) kb_buf[kb_n++] = *f++;
        kb_buf[kb_n] = 0;
        return 0;
    }
    int r = (y - KB_KY) / (LG_KH + 2);
    if (y < KB_KY || r < 0 || r > 4) return 0;
    if (r < 4) {
        int i = (tx - 13) / LG_KW;
        if (tx < 13 || i < 0 || i >= 10) return 0;
        if (kb_n >= KB_MAX) { sfx(SND_UI_ERROR); return 0; }
        char c = kb_rows[r][i];
        if (kb_sh && c >= 'a' && c <= 'z') { c = (char)(c - 32); kb_sh = 0; }
        kb_buf[kb_n++] = c; kb_buf[kb_n] = 0;
        sfx(SND_UI_CLICK);
        return 0;
    }
    int x = 13;
    for (int b = 0; b < 4; b++) {
        int w = KB_CTL_W[b] * LG_KW;
        if (tx >= x && tx < x + w) {
            if (b == 0) { kb_sh = !kb_sh; sfx(SND_UI_SELECT); }
            if (b == 1 && kb_n < KB_MAX && kb_n > 0 && kb_buf[kb_n - 1] != ' ') {
                kb_buf[kb_n++] = ' '; kb_buf[kb_n] = 0; sfx(SND_UI_CLICK);
            }
            if (b == 2 && kb_n) { kb_buf[--kb_n] = 0; sfx(SND_UI_CLICK); }
            if (b == 3) {
                if (!kb_n) { sfx(SND_UI_ERROR); return 0; }
                return 1;
            }
            return 0;
        }
        x += w;
    }
    return 0;
}

/* LongMessageAsync: 100 caracteres e "Ame". Os espacos do fim nao contam. */
static int kb_passou(void)
{
    int n = kb_n;
    while (n > 0 && kb_buf[n - 1] == ' ') n--;
    return n >= KB_MIN && strstr(kb_buf, "Ame") != NULL;
}

static void box(int x, int y, int w, int h, uint8_t c)
{
    for (int i = 0; i < w; i++) { px(x + i, y, c); px(x + i, y + h - 1, c); }
    for (int i = 0; i < h; i++) { px(x, y + i, c); px(x + w - 1, y + i, c); }
}

static void draw_caution(void)
{
    dmaCopy(login_setup, main_gfx, 256 * 192);

    // janela centralizada, com barra de titulo rosa
    fill_b(main_gfx, 12, 16, 232, 158, C_PANELBG);
    fill_b(main_gfx, 12, 16, 232, 10, C_PANEL);
    text_b(main_gfx, 16, 18, "Caution", C_PANELBG);

    text_b(main_gfx, 20, 30, CAUTION_TITLE, C_DOWN);
    // As linhas vem quebradas para a largura do jogo, bem maior que a nossa, e
    // sobrava coisa do lado de fora da janela. Aqui elas sao emendadas e
    // requebradas na largura que cabe - assim o aviso inteiro entra.
    {
        static char todo[900];
        int n = 0;
        for (int i = 0; i < N_CAUTION; i++) {
            const char *l = caution_text[i];
            if (!l[0]) continue;
            if (n && n < (int)sizeof(todo) - 2) todo[n++] = ' ';
            for (int j = 0; l[j] && n < (int)sizeof(todo) - 1; j++) todo[n++] = l[j];
        }
        todo[n] = 0;
        const char *m = todo;
        int y = 40;
        while (*m && y < 170) {
            int w = wrap_one(m, 37);
            text_n(main_gfx, 16, y, m, w, C_TEXT);
            m += w;
            while (*m == ' ') m++;
            y += 8;
        }
    }
}

// A logo Angel (bios_logo) e quase so duas cores: o script rosa e o
// "INTERNET YAMERO" ciano. Guardada como mascara de 2 bits, ela usa as cores
// da propria paleta do BIOS.
static void draw_logo(uint8_t *g, int x0, int y0)
{
    for (int y = 0; y < LOGO_H; y++)
        for (int x = 0; x < LOGO_W; x++) {
            uint8_t v = bios_logo_pix[y * LOGO_W + x];
            if (v) pxb(g, x0 + x, y0 + y, v == 1 ? C_SEL : C_TEXT);
        }
}

static void draw_epi(void)
{
    int L = pk_live(epi_pend);
    uint8_t *vram = sub_gfx;
    sub_gfx = dt_buf;

    // O fundo e a tela que estava no ar, com o brilho pela metade - o mesmo
    // recurso do Task Manager no fim de live. Antes a janela cobria tudo e o
    // jogador perdia de vista onde estava.
    memcpy(sub_gfx, tr_buf, 256 * 192);

    fill_b(sub_gfx, EPI_X, EPI_Y, EPI_W, EPI_H, C_EPIBG);
    for (int i = 0; i < EPI_W; i++) {
        pxb(sub_gfx, EPI_X + i, EPI_Y, C_EPIED);
        pxb(sub_gfx, EPI_X + i, EPI_Y + EPI_H - 1, C_EPIED);
    }
    for (int i = 0; i < EPI_H; i++) {
        pxb(sub_gfx, EPI_X, EPI_Y + i, C_EPIED);
        pxb(sub_gfx, EPI_X + EPI_W - 1, EPI_Y + i, C_EPIED);
    }
    fill_b(sub_gfx, EPI_X + 1, EPI_Y + 1, EPI_W - 2, 12, C_EPIBAR);
    text_b(sub_gfx, EPI_X + 5, EPI_Y + 3, tip_body[TIP_EPIPHANY], C_CHIP_TXT);

    // O icone do MeTube e o MESMO do atalho de transmitir, com paleta propria.
    int ix = EPI_X + 8, iy = EPI_Y + 18;
    for (int r = 0; r < EPI_ICO; r++)
        for (int c = 0; c < EPI_ICO; c++) {
            uint8_t v = epi_ico[r * EPI_ICO + c];
            if (v) pxb(sub_gfx, ix + c, iy + r, (uint8_t)(C_EPICAT + v - 1));
        }

    // O aviso quebra em linhas: numa linha so ele saia pela borda da janela.
    int tx = ix + EPI_ICO + 6;
    int cols = (EPI_X + EPI_W - 6 - tx) / FONT_W;
    text_wrap(tx, EPI_Y + 20, cols, tip_body[TIP_NETAGET], C_CHIP_TXT);

    int x0 = EPI_X + (EPI_W - CHIP_W) / 2, y0 = EPI_Y + 50;
    int lv = chip_lv[epi_pend];
    const uint8_t *p = chip_pic[lv ? (epi_pend == T_ANGEL ? 4 : lv - 1) : CHIP_UNK];
    for (int r = 0; r < CHIP_H; r++)
        for (int c = 0; c < CHIP_W; c++) {
            uint8_t v = p[r * CHIP_W + c];
            if (v) pxb(sub_gfx, x0 + c, y0 + r, v);
        }
    if (L >= 0) {
        pk_texto2(x0 + 7, y0 + 4, live_name[L], C_CHIP_TXT);
        pk_texto2(x0 + 7, y0 + 15, live_title[L], C_CHIP_TXT);
    }

    int bx = EPI_X + (EPI_W - 76) / 2, by = EPI_Y + EPI_H - 26;
    fill_b(sub_gfx, bx, by, 76, 18, C_EPIBAR);
    for (int i = 0; i < 76; i++) {
        pxb(sub_gfx, bx + i, by, C_EPIED);
        pxb(sub_gfx, bx + i, by + 17, C_EPIED);
    }
    for (int i = 0; i < 18; i++) {
        pxb(sub_gfx, bx, by + i, C_EPIED);
        pxb(sub_gfx, bx + 75, by + i, C_EPIED);
    }
    text_b(sub_gfx, bx + (76 - textw("OK")) / 2, by + 5, "OK", C_CHIP_TXT);

    sub_gfx = vram;
    dt_pend = 1;
    dt_pal = pal_pick;
}

static void enter_epi(void)
{
    // Guarda a tela que estava no ar e apaga: e sobre ela que a janela abre.
    // Dentro do JINE quem esta na tela e o jn_buf, com a paleta dele.
    const uint16_t *pl = (state == ST_JINE) ? pal_jn : pal_bottom;
    memcpy(tr_buf, (state == ST_JINE) ? jn_buf : dt_buf, 256 * 192);
    state = ST_EPI; t = 0;
    // Oito tons, nao dois: com um corte so, o degrade do papel de parede do
    // JINE caia bem em cima do limite e o fundo inteiro virava chuvisco.
    for (int i = 0; i < 256 * 192; i++) {
        uint16_t c = pl[tr_buf[i]];
        int lum = (c & 31) + ((c >> 5) & 31) + ((c >> 10) & 31);   /* 0..93 */
        tr_buf[i] = (uint8_t)(C_EPIDIM + lum * 8 / 94);
    }
    memcpy(pal_pick, chip_pal, 256 * 2);
    // 235/236 sao os dois tons do fundo apagado; 240+ e a interface
    for (int i = 234; i < 256; i++) pal_pick[i] = pal_bottom[i];
    for (int i = 0; i < EPI_NCOL; i++) pal_pick[C_EPICAT + i] = epi_rgb[i];
    // a rampa do fundo: do quase preto ate um azul acinzentado
    for (int i = 0; i < 8; i++)
        pal_pick[C_EPIDIM + i] = ARGB16(1, 1 + i * 2, 1 + i * 2, 4 + i * 2);
    pal_pick[C_PANELBG]   = ARGB16(1, 2, 2, 6);
    pal_pick[C_CHIP_TXT]  = ARGB16(1, 9, 4, 25);
    pal_pick[C_CHIP_GRAY] = ARGB16(1, 15, 15, 15);
    pal_pick[C_CHIP_SEL]  = ARGB16(1, 31, 28, 20);
    // as cores da janelinha, tiradas da janela do jogo
    pal_pick[C_EPIBAR]    = ARGB16(1, 22, 29, 30);   /* barra de titulo */
    pal_pick[C_EPIBG]     = ARGB16(1, 31, 31, 31);   /* corpo */
    pal_pick[C_EPIED]     = ARGB16(1, 8, 12, 24);    /* moldura */
    // ngov3.ChipGetCover: a janela de ideia nova toca o Tetehen.
    sfx(SND_TETEHEN);
    draw_epi();
}

static void enter_pick(void)
{
    // Shortcut: com o isGedatsu ligado o atalho nao abre mais a escolha de
    // ficha - ele chama o Action_HaishinStart direto, e a Live.SetScenario
    // devolve o Ending_kyouso_haishin.
    if (gedatsu && !kg_on) { kg_comeca(); return; }
    state = ST_PICK; t = 0;
    trip_palette();
    dmaCopy(kk(pal_trip), BG_PALETTE, 256 * 2);
    memcpy(pal_pick, chip_pal, 256 * 2);
    for (int i = 240; i < 256; i++) pal_pick[i] = pal_bottom[i];
    pal_pick[C_PANELBG]   = ARGB16(1, 2, 2, 6);      /* o miolo e quase preto */
    pal_pick[C_CHIP_TXT]  = ARGB16(1, 9, 4, 25);     /* NetaChipAlpha.BlueBlack */
    pal_pick[C_CHIP_GRAY] = ARGB16(1, 15, 15, 15);   /* NetaChipAlpha.Gray */
    pal_pick[C_CHIP_SEL]  = ARGB16(1, 31, 28, 20);
    sfx(SND_UI_CLICK);
    draw_pick();
    draw_pick_top();
}

static void draw_cuddle_side(void)
{
    draw_desktop();            /* o desktop, so que apagado */
    for (int i = 0; i < PET_GOAL; i++) {
        int x = 84 + i * 18;
        fill_b(sub_gfx, x, 176, 12, 8, i < pet_n ? C_SEL : C_TRACK);
    }
}

// --- a cena do *** --------------------------------------------------------
//
// ngov3.Action_PlayMakeLove, passo a passo:
//   PostEffectManager.SetShader(EffectType.Otona)  -> o peso do shader sobe de
//     0 a 1 em 1 s, entao a tela escurece devagar assim que se escolhe
//   WebCamManager.PlayAnim("stream_ame_out_e")     -> ela sai do quarto
//   await UniTask.Delay(3400)                      -> a espera antes da cena
//   App_Webcam.Yusayusa(): PlayAnim("stream_ame_h_heart"), a janela desce 10 px
//     em 0,2 s, toca SE_piyo, sobe 10 px em 0,2 s - oito voltas
//   PostEffectManager.ResetShaderCalmly()          -> a tela clareia sozinha
//   e so entao entram os dois posts no Poketter
#define LV_SAIDA  120            /* 2 s dela saindo do quarto */
#define LV_ESPERA  90            /* 1,5 s de tela escura antes dos coracoes */
#define LV_CENA   192            /* 8 balancos de 0,4 s, como o laco do jogo */
#define LV_CALMA   90            /* 1,5 s ate parar de tremer e clarear */
#define LV_FADE    60            /* 1 s do escurecimento (DOTween.To .. 1f, 1f) */
#define LV_SHAKE   24            /* um balanco inteiro: 0,2 s para cada lado */

#define LV_A2 (LV_SAIDA + LV_ESPERA)              /* comecam os coracoes */
#define LV_A3 (LV_A2 + lv_cena_n)                 /* acabam os coracoes */
#define LV_FIM (LV_A3 + LV_CALMA)

static unsigned lv_vbl0 = 0;
static int lv_t = 0, lv_fim = 0;
/* PlayKimeLove: dois Yusayusa seguidos, e o shader OD entra aos 3,4 s - que e
   quando ela ja saiu e o quarto esta vazio, o nosso LV_A2. */
static int lv_kime = 0;
static int lv_cena_n = LV_CENA;
#define LV_KRAMP 72              /* 1,2 s de InExpo ate o peso 1 */
/* O pico. O fx_pal da Depaz no 255 estoura tudo para o branco - em cima do
   quarto escurecido a cena virava neblina e os coracoes sumiam. A 110 fica a
   franja de cor e o quarto escorregando, com a cena ainda legivel. */
#define LV_KPICO 110
static uint16_t pal_love[256];   /* escurecido da tela de CIMA, separado do
                                    pal_dim - reusar o mesmo mandava a paleta
                                    errada para a tela de baixo */

// O peso do shader virou isto: `amt` vai de 0 (normal) a 256 (escuro de vez).
// A tela de baixo desce ate a metade do brilho e a de cima ate um quinto, que
// e o que sobrou parecido com o Otona depois de testar no emulador.
static void love_dim(int amt)
{
    for (int i = 0; i < 256; i++) {
        uint16_t c = pal_bottom[i];
        int r = c & 31, g = (c >> 5) & 31, b = (c >> 10) & 31;
        r -= r * amt / 512; g -= g * amt / 512; b -= b * amt / 512;
        pal_dim[i] = (uint16_t)(0x8000 | (b << 10) | (g << 5) | r);

        c = pal_top[i];
        r = c & 31; g = (c >> 5) & 31; b = (c >> 10) & 31;
        r -= r * amt * 4 / 1280; g -= g * amt * 4 / 1280; b -= b * amt * 4 / 1280;
        pal_love[i] = (uint16_t)(0x8000 | (b << 10) | (g << 5) | r);
    }
    pal_love[C_HEART] = ARGB16(1, 26, 6, 14);   /* os coracoes nao apagam */
    dmaCopy(kk(pal_dim), BG_PALETTE_SUB, 256 * 2);
    dmaCopy(kk(pal_love), BG_PALETTE, 256 * 2);
    pend_pal = pal_love;         /* os quadros do clipe seguem a mesma paleta */
}


/* --- a cena do ***, a mesma no Hang Out e no Ending_Lust ----------------
   Medido no video (1011-1019), quadro a quadro: os coracoes nascem na parede,
   SOBEM uns 9 px na escala do DS, encolhem e somem. Nao ficam parados
   piscando, que e o que eu tinha feito antes. */

/* O quarto deslocado para cima dentro do proprio buffer, repetindo a ultima
   linha no lugar que sobra. O tremor era feito no REG_BG3Y, que rola o fundo e
   deixava uma faixa preta embaixo. */
static void lv_quarto(int dy)
{
    for (int y = 0; y < 192; y++) {
        int sy = y + dy;
        if (sy > 191) sy = 191;
        memcpy(mt_buf + y * 256, tr_buf + sy * 256, 256);
    }
}

/* Os passos entre a parede e o rosa cheio. O DS nao mistura cor por pixel,
   entao o "fade" tem de estar na PALETA: em vez de desenhar meio coracao,
   desenha-se o coracao inteiro numa cor que ja e quase a da parede.

   Quantos passos dao e coisa que so se sabe olhando o quarto - por isso o
   lv_niv e contado na hora, e nao um numero fixo aqui. Com os 21 indices que o
   quarto deixa livres dao os oito; sem nenhum, a cena cai para um tom so. */
#define LV_NIV_MAX 8
static uint8_t  lv_cor[LV_NIV_MAX] = { C_HEART, C_HEART, C_HEART, C_HEART,
                                       C_HEART, C_HEART, C_HEART, C_HEART };
static uint16_t lv_rgb[LV_NIV_MAX];
static int lv_niv = 1;

static uint16_t lv_mistura(uint16_t a, uint16_t b, int k)   /* k em oitavos */
{
    int r = (( a        & 31) * (8 - k) + ( b        & 31) * k) / 8;
    int g = (((a >>  5) & 31) * (8 - k) + ((b >>  5) & 31) * k) / 8;
    int z = (((a >> 10) & 31) * (8 - k) + ((b >> 10) & 31) * k) / 8;
    return (uint16_t)(0x8000 | (z << 10) | (g << 5) | r);
}

/* Tem de rodar DEPOIS de o quarto estar no tr_buf: so entao da para saber quais
   indices ele deixou livres e qual e a cor da parede onde os coracoes nascem.
   Se nao sobrar indice nenhum, todos os niveis caem no C_HEART e a cena volta a
   ser o que era - feia, mas inteira. */
static void lv_paleta(void)
{
    uint8_t uso[256];
    int hist[256];
    memset(uso, 0, sizeof uso);
    memset(hist, 0, sizeof hist);
    for (int i = 0; i < 256 * 192; i++) uso[tr_buf[i]] = 1;
    // A amostra sai da faixa onde os coracoes nascem de verdade - a beirada
    // direita -, nao do meio do quarto: e nessa cor que eles tem de sumir.
    for (int y = 20; y < 120; y++)
        for (int x = 226; x < 256; x++) hist[tr_buf[y * 256 + x]]++;
    int parede = 0;
    for (int i = 1; i < 256; i++) if (hist[i] > hist[parede]) parede = i;

    // Do BG_PALETTE, nao do pal_love: no Ending_Lust a tela de cima NAO esta
    // escurecida, e misturar com a parede escura fazia o coracao fraco sair
    // marrom em cima de uma parede clara.
    uint16_t fundo = BG_PALETTE[parede], cheio = ARGB16(1, 31, 6, 15);
    int n = 0;
    // De cima para baixo: a faixa alta e a da interface, que a tela de CIMA nao
    // usa durante a cena - o quarto e a unica coisa no ar.
    for (int i = 255; i >= 1 && n < LV_NIV_MAX - 1; i--) {
        if (uso[i] || i == C_HEART) continue;
        lv_cor[n++] = (uint8_t)i;
    }
    // As cores so depois de saber QUANTOS degraus deram: eles tem de ir da
    // parede ao rosa cheio seja qual for o numero, senao os niveis fracos saem
    // pintados de rosa forte.
    lv_niv = n + 1;
    for (int k = 0; k < n; k++)
        lv_rgb[k] = lv_mistura(fundo, cheio, (k + 1) * 8 / lv_niv);
    lv_cor[n] = C_HEART;
    lv_rgb[n] = cheio;
}

/* Um coracao de tamanho qualquer, centrado em (x,y), por amostragem do desenho
   de 10x10. Dez tamanhos em vez dos quatro degraus de preenchimento de antes -
   e o que faz o crescimento parecer continuo. */
static void lv_coracao(int x, int y, int sz, int niv)
{
    if (sz <= 0) return;
    if (sz > HEART_SZ) sz = HEART_SZ;
    if (niv < 0) niv = 0;
    if (niv >= lv_niv) niv = lv_niv - 1;
    uint8_t cor = lv_cor[niv];
    int x0 = x - sz / 2, y0 = y - sz / 2;
    for (int r = 0; r < sz; r++) {
        const uint8_t *lin = heart_ico + (r * HEART_SZ / sz) * HEART_SZ;
        for (int c = 0; c < sz; c++)
            if (lin[c * HEART_SZ / sz]) pxb(mt_buf, x0 + c, y0 + r, cor);
    }
}

/* Os coracoes que saem da parede.

   Medido no video, seguindo cada um: eles NAO se espalham pelo quarto - ficam
   todos numa faixa estreita da beirada direita (fracoes 0,88 a 0,98 da largura
   do quarto) e sobem dali. E a subida e AMORTECIDA: um deles anda 78,5 -> 70,6
   -> 68,9 -> 68,0 -> 67,6, ou seja passos de 8,0 / 1,7 / 0,9 / 0,4. Ele sai
   depressa e vai parando, como se a parede o tivesse expulsado.

   O recorte 4:3 do mkanim.py e mais fechado que a webcam do jogo: as posicoes
   do original cairiam em x = 241..268, metade fora da tela. Por isso a faixa
   fica na beirada visivel e eles se descolam um pouco para a esquerda, coisa
   que no original quase nao acontece - nesta moldura, sem isso nao da para ver
   de onde saem. */
#define LV_NCOR   7              /* quantos ao mesmo tempo */
#define LV_VIDA  66              /* 1,1 s de vida por coracao */
#define LV_SOBE  16              /* quanto sobe, com a saida amortecida */
#define LV_SAI   14              /* quanto se descola da parede */
#define LV_PAREDE 250            /* a coluna de onde eles saem */
static void lv_coracoes(int f)
{
    for (int i = 0; i < LV_NCOR; i++) {
        int t = f + i * 19;                      /* cada um em seu tempo */
        // O `i` entra ANTES da multiplicacao. Somado depois ele so mexia nos
        // bits baixos, e como a altura e o tamanho saem dos bits altos os sete
        // coracoes sorteavam tudo igual e apareciam em cacho.
        unsigned h = (unsigned)(t / LV_VIDA + i * 977) * 2654435761u;
        int fase = t % LV_VIDA;
        int y = 26 + (int)((h >> 19) % 92);      /* em qualquer altura */
        int smax = 3 + (int)((h >> 27) % 7);     /* de 4 a 10 px, como no video */

        // Sobe depressa e desce devagar, sem parar no cheio: parando, 30% da
        // vida saia no mesmo tom e o coracao parecia piscar em vez de sumir.
        int e = fase < LV_VIDA / 4
              ? fase * 1024 / LV_VIDA
              : (LV_VIDA - fase) * 1024 / (3 * LV_VIDA);
        if (e < 16) continue;

        // O afastamento amortecido: rapido no comeco, quase parado no fim. Em
        // velocidade constante ele so flutuava; e a freada que faz a parede
        // parecer a origem.
        int p = fase * 256 / LV_VIDA;
        int d = 256 - (256 - p) * (256 - p) / 256;
        // Ele BROTA de um ponto: 1 px na parede e o tamanho cheio num quarto da
        // vida, e dali em diante nao cresce mais. Seguindo o `d` como eu tinha
        // feito, o coracao ficava maior justamente enquanto sumia - o `d` so
        // chega ao fim no fim da vida -, e isso e o contrario de emergir.
        int g = fase < LV_VIDA / 4 ? fase * 256 / (LV_VIDA / 4) : 256;
        int sz = 1 + smax * g / 256;
        lv_coracao(LV_PAREDE - (int)((h >> 9) % 7) - LV_SAI * d / 256,
                   y - LV_SOBE * d / 256, sz, e * lv_niv / 257);
    }
}

/* Um quadro inteiro da cena: o quarto tremendo e os coracoes da parede. E o que
   o Hang Out e o final tem em comum - o final so acrescenta os fogos por cima.
   O tremor e feito no proprio buffer, nao no registrador de rolagem: assim nao
   abre faixa preta embaixo. */
static void lv_cena(int f)
{
    int ph = f % LV_SHAKE;
    int sub = ph < LV_SHAKE / 2 ? ph : LV_SHAKE - ph;
    // O relogio da cena conta vblank, e o laco as vezes gasta mais de um
    // quadro: "f == 0" pode simplesmente nao acontecer, e ai a cena inteira
    // sairia com os coracoes de um tom so. Cena nova e quando o f anda para
    // TRAS - disso nao escapa.
    static int lv_ult = 1 << 30;
    if (f < lv_ult) lv_paleta();
    lv_ult = f;
    // Os indices do coracao sao emprestados da faixa da interface: sem repor a
    // cor a cada quadro eles somem assim que a paleta do quarto e empurrada de
    // novo. Vao nos dois lugares - no BG_PALETTE para valer agora, e no
    // pal_love para sobreviver ao pend_pal do caminho do Hang Out.
    for (int k = 0; k < lv_niv; k++) {
        BG_PALETTE[lv_cor[k]] = lv_rgb[k];
        pal_love[lv_cor[k]]   = lv_rgb[k];
    }
    if (f % LV_SHAKE == LV_SHAKE / 2) sfx(SND_PIYO);
    lv_quarto(sub * 4 / (LV_SHAKE / 2));
    lv_coracoes(f);
    mt_pend = 1;
}

/* Coracoes estourando espalhados pela tela - os "fogos". Sao SO do Ending_Lust:
   o *** de todo dia tem os da parede e nada mais. Desenham por cima do que o
   lv_cena acabou de montar, com o mesmo crescer e desvanecer, so que sem subir:
   eles estouram no lugar. */
#define LU_NFOG  7               /* quantos fogos ao mesmo tempo */
#define LU_VFOG  54              /* 0,9 s por fogo */
static void lu_fogo(int f)
{
    for (int k = 0; k < LU_NFOG; k++) {
        int t = f + k * 23;
        // O mesmo cuidado dos coracoes da parede: o `k` antes da multiplicacao,
        // senao os sete fogos sobem todos na mesma altura.
        unsigned h = (unsigned)(t / LU_VFOG + k * 977) * 1103515245u;
        int fase = t % LU_VFOG;
        int x = 8 + (int)((h >>  7) % (256 - 16));
        int y = 8 + (int)((h >> 18) % (192 - 16));
        int e = fase < LU_VFOG / 4
              ? fase * 1024 / LU_VFOG
              : (LU_VFOG - fase) * 1024 / (3 * LU_VFOG);
        if (e < 16) continue;
        // Metade do tamanho ja de saida: preso ao envelope como os da parede,
        // o fogo passava a vida em dois ou tres pixels.
        lv_coracao(x, y, HEART_SZ / 2 + HEART_SZ * e / (2 * 256),
                   e * lv_niv / 257);
    }
}


/* O shader OD do PlayKimeLove por cima da cena: a franja de cor e o estouro
   para o branco na paleta (o mesmo fx_pal da Depaz) e as linhas do quarto
   escorregando para os lados. Em cima do escurecido - o Otona continua. */
static uint8_t lv_lin[256];
static void lv_od(int g, int T)
{
    int dfx = dr_fx;
    dr_fx = FX_OD;
    fx_pal(pal_gl_a, pal_love, g);
    fx_pal(pal_gl_b, pal_dim, g);
    dr_fx = dfx;
    bgm_warp = g;                /* o ShaderAudioFader segue o peso do OD */
    dmaCopy(kk(pal_gl_a), BG_PALETTE, 256 * 2);
    dmaCopy(kk(pal_gl_b), BG_PALETTE_SUB, 256 * 2);
    for (int y = 0; y < 192; y++) {
        int o = SN(T * 3 + y * 3) * g / (127 * 14);
        o = ((o % 256) + 256) % 256;
        if (!o) continue;
        uint8_t *dp = mt_buf + y * 256;
        memcpy(lv_lin, dp, 256);
        memcpy(dp, lv_lin + 256 - o, o);
        memcpy(dp + o, lv_lin, 256 - o);
    }
    mt_pend = 1;
}

static void enter_love(void)
{
    state = ST_LOVE; t = 0;
    lv_t = 0;
    lv_vbl0 = vbl_count;
    lv_fim = 0;
    lv_kime = chapada && !lu_so_sexo;
    lv_cena_n = lv_kime ? 2 * LV_CENA : LV_CENA;
    live_open();
    // WebCamManager.PlayAnim("stream_ame_out_e"): o *** tem clipe proprio, nao
    // e o "a" que roda antes do trem.
    live_set_clip(CLIP_STREAM_AME_OUT_E, 0);
    draw_desktop();              /* o "print" da area de trabalho */
    dt_pal = pal_dim;
    love_dim(0);                 /* comeca no brilho normal e vai baixando */
    sfx(SND_ZAZAZA);
}

static void end_love(void)
{
    if (lv_fim) return;
    lv_fim = 1;
    const int8_t *ef = lv_kime ? HG_KIME : HG_EF[2];
    stress    += ef[0];
    darkness  += ef[1];
    affection += ef[2];
    clamp_stats();
    // PlayKimeLove: o OkusuriCount 1 do CmdMaster - conta como dose.
    if (lv_kime) bn_soma(&bn_impact, 1, 60);
    acao_bonus(JK_MAKELOVE, 0);
    time_pend += ef[3];
    {
        int d2[N_STATS] = { 0, ef[0], ef[2], ef[1] };
        tm_queue(d2);
    }
    tw_out = lv_kime ? tw_grupo(TWP_KIME, TWP_KIME_N)   // Yaru_kime
                     : tw_grupo(TWP_SEX, TWP_SEX_N);    // a dupla do ***
    // No jogo o ResetShaderCalmly ainda seguiria 16 s por cima do Tweeter.
    // Aqui ele acaba com o rabo da cena: tres dos seis posts Yaru_kime sao so
    // da conta privada, e nesses a tela de cima e a webcam - o caminho do
    // gl_t desenha o post por cima dela e a tela saia cinza.
    if (lv_kime) bgm_warp = 0;
    anim_randomize();
    dirty = 1;
    dt_pal = pal_bottom;
    bgm_desktop();
    enter_tweet();
}

// Paleta com metade do brilho: a tela de cima fica visivel mas obviamente
// inativa, sem precisar de aviso escrito.
static void dim_pal(void)
{
    for (int i = 0; i < 256; i++) {
        uint16_t c = pal_bottom[i];
        pal_dim[i] = (uint16_t)(0x8000 | (((c >> 10) & 31) / 2) << 10 |
                                (((c >> 5) & 31) / 2) << 5 | ((c & 31) / 2));
    }
    pal_dim[C_SEL] = pal_bottom[C_SEL];      /* os marcadores seguem vivos */
}

static void enter_cuddle(void)
{
    pet_n = 0;
    pet_flash = 0;
    lcdSwap();                 /* a Ame desce para a tela de toque */
    pet_swap = 1;
    anim_set(0);
    dim_pal();
    draw_cuddle_side();
    dmaCopy(kk(pal_dim), BG_PALETTE_SUB, 256 * 2);
    state = ST_CUDDLE;
    t = 0;
}

static void clamp_stats(void)
{
    if (stress    < 0)   stress    = 0;
    if (stress    > stress_teto) stress = stress_teto;
    if (affection < 0)   affection = 0;
    if (affection > amor_teto) affection = amor_teto;
    if (darkness  < 0)   darkness  = 0;
    if (darkness  > 100) darkness  = 100;
}

static void enter_bank(void)
{
    // Action_HaishinStart: Random(0,300)==0 numa live Darkness
    ev2_wig = (live_sel == LIVE_DARK1 || live_sel == LIVE_DARK2) && fim_atual < 0 &&
              (EV2_RARO_TESTE == 3 || rand() % 300 == 0);
    // App_BankView: "_B" no Internet Angel 6 e no DARK ANGEL
    bank_variante(!rb_on && (live_sel == LIVE_ANGEL6 || live_sel == LIVE_DARKANGEL));
    bank_f = 0;
    bank_armed = 1;               /* o relogio zera quando o quadro 0 aparecer */
    bank_prepare(0);
    pend_pal = sr_inverte(bank_pal(0));
    pend = 1;
    if (io_bank_fx(0)) { pend = 0; pend_pal = 0; }
    draw_bank_bottom();
    state = ST_BANK;
    t = 0;
}

static void run_action(int i)
{
    const action_t *a = &actions[i];
    ev2_ult_live = 0;
    followers += a->follower;
    stress    += a->stress;
    darkness  += a->yami;
    affection += a->favor;
    clamp_stats();
    // O relogio nao anda sozinho: o jogo poe um botao "Go to Dusk/Night/
    // Tomorrow" e so avanca quando o jogador clica.
    time_pend += a->time;
    // O carinho e a unica acao que ainda passa por aqui com contador proprio.
    if (i == 1) acao_bonus(JK_ICHATUKU, 0);
    anim_randomize();
    line_idx = (line_idx + 1) % N_LINES;
    flash = 20;
    flash_slot = i;
    dirty = 1;
    {   // o Task Manager revela os ganhos um por um, com som
        int dif[N_STATS] = { a->follower, a->stress, a->favor, a->yami };
        tm_queue(dif);
    }
    jn_recv();          // ela sempre comenta o que acabou de fazer
}

int main(void)
{
    chip_init();
    // O rand() nunca tinha semente: a sequencia era a MESMA a cada boot, e por
    // isso a Ame abria sempre com a mesma fala, o mesmo passeio, o mesmo post.
    // O relogio do DS da a primeira semente.
    srand((unsigned)time(NULL));
    videoSetMode(MODE_5_2D);
    vramSetBankA(VRAM_A_MAIN_BG);
    // A transformacao troca a tela inteira 12 vezes por segundo; com um buffer
    // so, a descompressao apareceria pela metade. VRAM_A tem 128 KB, o que da
    // exatamente dois bitmaps de 8bpp em 256x256.
    bg_cima = bgInit(3, BgType_Bmp8, BgSize_B8_256x256, 0, 0);
    main_gfx = (uint8_t *)BG_GFX;

    // A camada da legenda: os primeiros 64 KB da VRAM_A sao do bitmap da arte,
    // e esta usa os 64 seguintes. O indice 0 dela e transparente, entao so a
    // faixa e o texto entram na mistura; o resto da tela fica so com a arte.
    int bg2 = bgInit(2, BgType_Bmp8, BgSize_B8_256x256, 4, 0);
    band_gfx = (uint8_t *)bgGetGfxPtr(bg2);
    clear_b(band_gfx, 0);
    bgSetPriority(2, 0);
    bgSetPriority(3, 1);
    REG_BLDCNT = BLEND_ALPHA | BLEND_SRC_BG2 | BLEND_DST_BG3;
    // 12/16 da faixa: com 10 a letra ficava com cara de translucida demais.
    REG_BLDALPHA = (4 << 8) | 12;
    bgHide(bg2);

    videoSetModeSub(MODE_5_2D);
    vramSetBankC(VRAM_C_SUB_BG);
    bg_baixo = bgInitSub(3, BgType_Bmp8, BgSize_B8_256x256, 0, 0);
    sub_gfx = (uint8_t *)BG_GFX_SUB;

    // Camada de veu da tela de baixo, misturada pelo hardware: e assim que um
    // atalho indisponivel fica com cara de opacidade baixa. Pintar por cima com
    // meio-tom deixava o icone quadriculado.
    veu_bg = bgInitSub(2, BgType_Bmp8, BgSize_B8_256x256, 4, 0);
    veu_gfx = (uint8_t *)bgGetGfxPtr(veu_bg);
    clear_b(veu_gfx, 0);
    clear_b(sub_gfx, 0);           /* senao o lixo da VRAM pisca no boot */
    dmaFillHalfWords(0, BG_PALETTE_SUB, 256 * 2);
    bgSetPriority(veu_bg, 0);
    bgSetPriority(3, 1);
    REG_BLDCNT_SUB = BLEND_ALPHA | BLEND_SRC_BG2 | BLEND_DST_BG3;
    REG_BLDALPHA_SUB = (6 << 8) | 10;   /* 10/16 do veu + 6/16 do que esta atras */
    bgHide(veu_bg);

    // NAO pode ser local: o DMA do DS nao le a DTCM, onde ficam os locais.
    memcpy(pal_bottom, bottom_pal, sizeof(pal_bottom));
    // O verde do logo do START (button_start): o 26 e o unico indice de 1 a
    // 199 que a area de trabalho nao usa.
    pal_bottom[26] = ARGB16(1, 16, 24, 13);
    // Lavanda, nao o azul do JINE. Estas duas cores vinham do laco do gatinho,
    // que sobrescrevia o 240 e o 241 - o azul escrito aqui antes nunca chegou a
    // aparecer. Como o port foi desenhado e conferido com a lavanda nos atalhos,
    // no chat da live e no balao da dica, ela fica; agora de proposito.
    pal_bottom[C_PANELBG] = ARGB16(1, 26, 23, 27);   // lavanda clara do painel
    pal_bottom[C_PANELED] = ARGB16(1, 15, 13, 19);   // a moldura
    pal_bottom[C_DOWN]    = ARGB16(1, 30, 7, 9);
    pal_bottom[C_UP]      = ARGB16(1, 6, 12, 30);
    pal_bottom[C_BAR]   = ARGB16(1, 12, 26, 28);
    pal_bottom[C_TRACK] = ARGB16(1, 26, 24, 29);
    pal_bottom[C_SEL]   = ARGB16(1, 31, 14, 24);
    pal_bottom[C_TEXT]  = ARGB16(1, 7, 5, 14);
    pal_bottom[C_PANEL] = ARGB16(1, 31, 29, 31);
    pal_bottom[C_GOOD_BLUE] = ARGB16(1, 4, 12, 26);  /* balao do +N */
    pal_bottom[C_DIMBG] = ARGB16(1, 10, 13, 15);     /* C_PANELBG pela metade */
    pal_bottom[C_DIMTX] = ARGB16(1, 3, 2, 7);        /* C_TEXT pela metade */
    // tooltip_balloon e icon_pien_cat, as cores tiradas das proprias texturas
    pal_bottom[C_BUB]   = ARGB16(1, 30, 26, 30);
    pal_bottom[C_BUBED] = ARGB16(1, 9, 4, 25);
    // Medido: com (26,24,28) o atalho trancado ia de 216 para 213 de brilho,
    // ou seja, nada. Escuro de verdade, que e como o jogo marca o que nao da
    // para clicar.
    pal_bottom[C_VEU]   = ARGB16(1, 4, 3, 6);       /* veu do atalho apagado */
    pal_bottom[C_PRETO] = ARGB16(1, 0, 0, 0);
    for (int i = 0; i < CAT_NCOL; i++) pal_bottom[CAT_SLOT[i]] = cat_rgb[i];
    for (int i = 0; i < ANON_NCOL; i++) pal_bottom[C_ANON0 + i] = anon_rgb[i];
    for (int i = 0; i < EMOJI_NCOL; i++) pal_bottom[C_EMOJI0 + i] = emoji_rgb[i];
    memcpy(pal_live, pal_bottom, sizeof(pal_live));
    for (int i = 0; i < SC_N; i++) pal_live[C_SC0 + i] = sc_rgb[i];
    dmaCopy(kk(pal_bottom), BG_PALETTE_SUB, 256 * 2);


    memset(pal_boot, 0, sizeof(pal_boot));
    pal_boot[1]       = ARGB16(1, 0, 0, 0);
    pal_boot[C_TEXT]  = ARGB16(1, 16, 31, 29);
    pal_boot[C_PANEL] = ARGB16(1, 10, 24, 24);
    pal_boot[C_SEL]   = ARGB16(1, 31, 12, 22);   // rosa da logo Angel
    dmaCopy(kk(pal_boot), BG_PALETTE, 256 * 2);

    memset(pal_tl, 0, sizeof(pal_tl));
    pal_tl[1]       = ARGB16(1, 3, 2, 4);     // roxo quase preto do fundo
    pal_tl[C_TEXT]  = ARGB16(1, 30, 30, 30);
    pal_tl[C_HEART] = ARGB16(1, 30, 25, 28);
    pal_tl[C_TRACK] = ARGB16(1, 14, 11, 17);

    // paleta das telas de abertura: a arte usa 1..234, a interface 240+
    memcpy(pal_login, login_pal, 256 * 2);
    pal_login[C_PANELBG]   = ARGB16(1, 31, 29, 31);
    pal_login[C_PANELED]   = ARGB16(1, 22, 16, 24);
    pal_login[C_PANEL]     = ARGB16(1, 30, 17, 26);
    pal_login[C_TRACK]     = ARGB16(1, 27, 24, 29);
    pal_login[C_SEL]       = ARGB16(1, 30, 8, 20);
    pal_login[C_TEXT]      = ARGB16(1, 6, 4, 12);
    pal_login[C_DOWN]      = ARGB16(1, 30, 4, 6);
    pal_login[C_GOOD_BLUE] = ARGB16(1, 4, 6, 30);
    pal_login[C_BUB]       = ARGB16(1, 30, 26, 30);   /* o tooltip_balloon */
    pal_login[C_BUBED]     = ARGB16(1, 9, 4, 25);

    // O soundbank sao 1085 KB num pedaco so - se os pequenos vierem antes,
    // sobra espaco total mas nao um buraco desse tamanho.
    audio_init();
    // A linha de atraso do eco dos efeitos do final mora no buffer do mapa do
    // Go Out: o final nunca o abre, e a heap nao tem 10 KB de folga (ver audio.c).
    audio_fx_mem(mp_buf, (int)sizeof mp_buf);
    sav_carrega();                   /* finais vistos, volumes, internet */
    scanKeys();
    if ((keysHeld() & (KEY_L | KEY_R | KEY_SELECT)) == (KEY_L | KEY_R | KEY_SELECT) && adieu) {
        adieu = 0;                   /* so o port: desfaz o Save 0 */
        sav_salva();
    }
    bank_open();
    // depois do maxmod, para nao disputar o vetor de IRQ com ele
    irqSet(IRQ_VBLANK, on_vblank);
    irqEnable(IRQ_VBLANK);
    clear_b(sub_gfx, 1);

    while (1) {
        swiWaitForVBlank();
        audio_frame();
        if (jn_pend) {                    // JINE montado em RAM no quadro anterior
            if (jn_duplo) {               // Ending_Needy: a conversa e a tela toda
                dmaCopy(jn_buf, main_gfx, 256 * 192);
                dmaCopy(jn_buf2, sub_gfx, 256 * 192);
                dmaCopy(kk(pal_jn), BG_PALETTE, 256 * 2);
                dmaCopy(kk(pal_jn), BG_PALETTE_SUB, 256 * 2);
            } else if (jn_topo) {         // na fase de login ele mora em cima
                dmaCopy(jn_buf, main_gfx, 256 * 192);
                dmaCopy(kk(pal_jn), BG_PALETTE, 256 * 2);
            } else {
                dmaCopy(jn_buf, sub_gfx, 256 * 192);
                if (jn_pal_pend) dmaCopy(kk(pal_jn), BG_PALETTE_SUB, 256 * 2);
            }
            jn_pal_pend = 0;
            jn_pend = 0;
        }
        if (dt_pend) {
            dmaCopy(dt_buf, sub_gfx, 256 * 192);
            // a paleta viaja junto: senao a do Tweeter ficava no ar e o
            // desktop voltava com as cores trocadas
            if (dt_pal) dmaCopy(kk(dt_pal), BG_PALETTE_SUB, 256 * 2);
            dt_pend = 0;
        }
        if (mt_pend) {
            dmaCopy(mt_buf, main_gfx, 256 * 192);
            if (mt_pal) { dmaCopy(kk(mt_pal), BG_PALETTE, 256 * 2); mt_pal = 0; }
            mt_pend = 0;
        }
        if (bk_pal_pend) {                // a transformacao com efeito
            dmaCopy(kk(pal_bk), BG_PALETTE, 256 * 2);
            bk_pal_pend = 0;
        }
        if (mp_pend) {
            dmaCopy(mp_buf, sub_gfx, 256 * 192);
            mp_pend = 0;
        }
        if (tr_pend) {
            dmaCopy(tr_buf, main_gfx, 256 * 192);
            tr_pend = 0;
        }
        if (tw_pend) {
            dmaCopy(tw_buf, sub_gfx, 256 * 192);
            // a paleta vai junto: cada tela leva o bloco de cores da SUA foto
            dmaCopy(kk(pal_tw), BG_PALETTE_SUB, 256 * 2);
            tw_pend = 0;
        }
        if (tw_top_pend) {
            dmaCopy(tw_top, main_gfx, 256 * 192);
            dmaCopy(kk(pal_tw_top), BG_PALETTE, 256 * 2);
            tw_top_pend = 0;
        }
        if (pend && jn_duplo) {
            // No Ending_Needy a conversa E a tela de cima. Sem isto a webcam
            // continuava entregando o quadro dela por baixo e as duas se
            // revezavam - a tela piscava forte.
            pend = 0;
        }
        if (pend) {                       // cabe no vblank: ~0,8 ms de DMA
            // Na live do Ideon quem vai e o mt_buf: a arte encolhida no meio
            // e o espaco em volta.
            dmaCopy(id_espaco ? mt_buf : frame_ram(), main_gfx, 256 * 192);
            if (pend_pal) dmaCopy(kk(pend_pal), BG_PALETTE, 256 * 2);
            pend = 0;
            // O quadro da webcam acabou de cobrir a tela: os "love you" de cima
            // precisam voltar, como os de baixo ja fazem no draw_jine.
            if (ov_on)
                for (int i = 0; i < ov_n; i++)
                    if (ov_pos[i].tela == 0)
                        text_b(main_gfx, ov_pos[i].x, ov_pos[i].y, "love you",
                               C_SEL);
            if (live_redraw) { draw_live_overlay(); live_redraw = 0; }
        }
        // O veu do atalho apagado so vale na area de trabalho: deixado ligado,
        // ele reaparecia como um retangulo escuro por cima do JINE e de todas
        // as outras telas de baixo.
        if (state == ST_DESKTOP || ky_on || (nd_on && nd_do_jine))
            bgShow(veu_bg);
        else bgHide(veu_bg);
        if (tilt) { BG_PALETTE[0] = ARGB16(1, 0, 0, 0);
                    BG_PALETTE_SUB[0] = ARGB16(1, 0, 0, 0); }
#if IO_SOM_SONDA
        // SONDA DE TESTE: a faixa no ar, o arrasto e o filtro, no canto da tela
        // de baixo. Desenhada logo depois das copias do vblank, dura o quadro.
        if (io_on || state == ST_LIVE) {
            char sb[32];
            const char *a = bgm_atual ? bgm_atual : "-";
            if (a[0] == 'b' && a[1] == 'g' && a[2] == 'm' && a[3] == '_') a += 4;
            int n = 0;
            while (a[n] && a[n] != '.' && n < 10) { sb[n] = a[n]; n++; }
            sb[n++] = ' '; sb[n++] = 'w';
            char num[8]; utoa_r((unsigned)bgm_warp, num);
            for (int i = 0; num[i]; i++) sb[n++] = num[i];
            sb[n++] = ' '; sb[n++] = 'b'; sb[n++] = (char)('0' + (bgm_band ? 1 : 0));
            if (som_tipo) {                      /* o efeito do mixer e o peso */
                sb[n++] = ' '; sb[n++] = "-ocp"[som_tipo];
                utoa_r((unsigned)som_w, num);
                for (int i = 0; num[i] && n < 30; i++) sb[n++] = num[i];
            }
            sb[n] = 0;
            fill_b(sub_gfx, 0, 0, 6 + n * FONT_W, 10, C_TEXT);
            text_b(sub_gfx, 2, 1, sb, C_SEL);
        }
#endif
        // O balao de ajuda e da area de trabalho. Deixado ligado, ele ficava
        // por cima da transicao para a stream.
        if (state != ST_DESKTOP && tip_qual >= 0) tip_qual = -1;
        // A revelacao so comeca com o jogador de volta na area de trabalho.
        if (rev_pend && state == ST_DESKTOP) {
            rev_pend = 0; rev_on = 1; rev_t = 0;
        }
        // Um final anotado so comeca com a tela na area de trabalho: chamado na
        // hora, quem tinha pedido a passagem de tempo mexia no estado depois e
        // levava a cena embora - dava para escapar do dia 30 dormindo.
        if (fim_pend >= 0 && state == ST_DESKTOP && !dt_pend) {
            int q = fim_pend; fim_pend = -1;
            if      (q == FIM_NEEDY)    ky_comeca();
            else if (q == FIM_BAD)      bd_comeca();
            else if (q == FIM_HEALTHY)  hl_comeca();
            else if (q == FIM_SUKISUKI) ov_comeca();
            else if (q == FIM_NTR)      nt_comeca();
            else if (q == FIM_WORK)     wk_comeca();
            else if (q == FIM_JINE)     ig_comeca();
            else if (q == FIM_STRESSFUL) bm_comeca();
            else if (q == FIM_LUST)      lu_comeca();
            else if (q == FIM_SUCIDE)    su_comeca();
            else if (q == FIM_NORMAL)    nm_comeca();
            else if (q == FIM_YARISUTE)  ng_comeca();
            else if (q == FIM_JIKKA)     jk_comeca();
            else if (q == FIM_META)      rb_comeca();
            else if (q == FIM_HAPPY)     hp_comeca();
            else if (q == FIM_GRAND)     dy_comeca();
            else if (q == FIM_MEGATEN)   mg_comeca();
        }
        // DelaySkippable: o toque MANTIDO adianta a espera da fala, em qualquer
        // cena de fala corrida. Sem ele a conta do original - 7,2 quadros por
        // caractere - deixaria as falas longas quase dez segundos paradas. Nao
        // vale quando ha resposta a escolher, senao o mesmo toque escolheria
        // sem querer.
        jn_pula = state == ST_JINE && (keysHeld() & KEY_TOUCH) &&
                  !jn_resv && wk_qpend < 0 && ky_perg < 0;
        rev_tick();
        ov_tick();
        bd_tick();
        nd_tick();
        ky_tick();
        nt_tick();
        wk_tick();
        ev_tick();
        ev2_tick();
        mg_tick();
        ig_tick();
        bm_tick();
        lu_tick();
        su_tick();
        av_tick();
        nm_tick();
        ll_tick();
        mvk_tick();
        zk_tick();
        hp_tick();
        dy_tick();
        sr_tick();
        da_tick();
        id_tick();
        ns_tick();
        ad_tick();
        io_tick();
        ym_tick();
        gd_tick();
        kg_tick();
        ng_tick();
        jk_tick();
        bz_tick();
        rb_tick();
        if (psy_glow > 0) {
            psy_glow--;
            // A tela de baixo sempre sabe qual e a paleta dela; a de cima so
            // quando e a webcam - na janela de imagem e na live quem manda e
            // outro buffer.
            // So na area de trabalho: e a unica tela que nao recopia a paleta
            // sozinha a cada quadro. No Poketter o dt_pal nem sempre e o que
            // esta no ar - o tw_frame o troca conforme o post e a foto -, e
            // forcar a copia ali punha faixas pretas no post.
            if (state == ST_DESKTOP) {
                dmaCopy(kk(pal_bottom), BG_PALETTE_SUB, 256 * 2);
                dmaCopy(kk(pal_top), BG_PALETTE, 256 * 2);
            }
        }
        if (hl_on && !fim_dlg && state == ST_TWEET && ++hl_t >= HL_PASSO) {
            // um post a cada HL_PASSO; depois do terceiro, a janela
            hl_t = 0;
            if (hl_p < 2) hl_posta(++hl_p);
            else { fim_dlg = 1; draw_fim_dlg(sub_gfx); }
        }

        {   // As imagens de tela que moram no cartao (cenas.h) sao soltas
            // quando o jogo volta a area de trabalho: quem precisar de novo, as
            // le outra vez na primeira vez que usar. Todas as copias delas para
            // a VRAM sao imediatas, entao nada fica pendurado no vblank.
            static state_t cena_ant = ST_BIOS;
            if (state == ST_DESKTOP && cena_ant != ST_DESKTOP) cena_solta_todas();
            cena_ant = state;
        }

        scanKeys();
        int k = keysDown();
        t++;
        // A conversa do JINE nao para quando a janela fecha: ela le e responde
        // do mesmo jeito, e o jogador recebe a notificacao onde estiver.
        jn_tick();
        rot_tick();      // e o roteiro corre por cima de qualquer tela
        if (hg_conv_t > 0 && --hg_conv_t == 0) {  /* o post da conversa */
            tw_out = tw_grupo(TWP_AME_TALK, TWP_AME_TALK_N);
            if (tw_out && state == ST_DESKTOP) enter_tweet();
        }
        cf_tick();                                  /* os coracoes do carinho (X) */
        if (sumaho > 0 && --sumaho == 0 && state == ST_DESKTOP) {
            anim_set(anim_base_i);        /* Event_WebCamSumaho: PlayCurrentAnim */
            dirty = 1;
        }

        switch (state) {
        case ST_BIOS:
            if (boot_direto && t >= 2) {
                int b = boot_direto;
                boot_direto = 0;
                // o que o fim do ST_SPLASH faz ao entrar no aviso: a paleta, a
                // tela de cima e a musica da tela de saves
                dmaCopy(kk(pal_login), BG_PALETTE, 256 * 2);
                dmaCopy(kk(pal_login), BG_PALETTE_SUB, 256 * 2);
                slot_sel = 0; day_top = 0;
                draw_caution();
                bgm_outra("bgm_op.raw");
                state = ST_USER; t = 0; day_sel = 0; day_open = 0;
                if (b == 2) {
                    // New Game: o dia 1 da partida solta, direto
                    novo_jogo = 1;
                    slot_sel = 7;
                    day_sel = slot_days(slot_sel) - 1;
                    state = ST_WELCOME;
                }
                break;
            }
            if (t == 1) {
                // As duas: voltando de um GAME OVER, a de cima ficava com o
                // azul dele. No boot normal isso nao aparecia porque a paleta
                // de cima e posta uma unica vez na inicializacao.
                dmaCopy(kk(pal_boot), BG_PALETTE, 256 * 2);
                dmaCopy(kk(pal_boot), BG_PALETTE_SUB, 256 * 2);
                clear_b(main_gfx, 1);
                clear_b(sub_gfx, 1);
                bgHide(veu_bg);
                // A run seguinte comeca limpa. Faltava o rot_atalhos: os
                // finais o zeram, e sem repo-lo a area de trabalho nascia
                // travada - so JINE, Tweeter e tutoriais respondiam, porque
                // nao passam por essa mascara.
                fim_atual = -1; fim_pend = -1;
                ev_on = 0; ev_opc = -1; ev_i = -1; ev_pend = -1;
                memset(ev_visto, 0, sizeof ev_visto);
                ev2_para(); ev2_i = -1; ev2_mapa = 0; ev2_manha = 0;
                ev2_ult_live = ev2_sem_live = ev2_egosa = 0;
                ev2_bonus = ev2_jinsei = ev2_wig = ev2_depois = 0;
                ev2_post = 0; ev2_forcar = -1; ev_wishlist = 0;
                dr_psy = dr_amor = 0; sx_fase = 0;
                memset(ev2_visto, 0, sizeof ev2_visto);
                if (tilt) tilt_set(0);   /* a proxima run comeca reta */
                bd_on = ov_on = hl_on = nd_on = ig_n = nt_on = wk_on = 0;
                su_on = av_on = nm_on = ym_on = kg_on = ng_on = jk_on = 0;
                bz_on = 0; bz_zoom = 0; rb_on = 0; arco = 0; n_psy = 0;
                ng_opc = -1; bleed = 0; tl_on = tl_serra = 0;
                gedatsu = kakusei = gd_on = 0;
                ig_on = 0; bm_on = 0; stress_teto = 100;
                amor_teto = 100; chapada = 0; zk_pend = zk_on = zk_falou = 0;
                gx_on = gx_fase = gx_aberto = 0;
                sr_antes = sr_corte = sr_surto = sr_pend = sr_on = sr_live = 0;
                sr_vermelho = sr_torto = 0;
                da_chip = da_fim_pend = da_on = da_fase = 0; da_msg = -1; da_vbl = 0;
                hp_on = 0; hp_opc = -1; hp_caixa = 0;
                dy_on = 0; dy_opc = -1;
                id_150 = id_300 = id_500 = 0; id_msg = -1; id_pend = 0;
                if (ns_on) ns_fecha();
                if (id_on) id_fecha();
                if (ura_dat) { free(ura_dat); ura_dat = NULL; }
                lu_on = 0; lu_so_sexo = 0; vezes_amor = 0;
                // O que o quiz do Needy cobra e da PARTIDA: sem zerar, uma
                // run nova herdava o primeiro encontro e a carta da anterior.
                primeiro_lugar = -1; nm_trauma = -1;
                lu_vezes = 0; lu_saiu = 0; lu_vivo = 0;
                wk_opc = -1;
                fim_dlg = 0;
                tw_ov_k = tw_ov_a = -1;
                rot_on = 0; rot_logado = 0; rot_opc = -1;
                rot_atalhos = (1 << N_APPS) - 1;
                jn_topo = 0; mail_fase = 0; jn_duplo = 0; ky_on = 0;
                rev_on = 0; rev_pend = 0; rev_n = 0;
                memset(tw_dia, 0, sizeof tw_dia);   /* o historico do Poketter e da partida */
            }
            if (t == BIOS_SHOW) { draw_logo(sub_gfx, (256 - LOGO_W) / 2, 46);
                                  sfx(SND_BOOT_PIKO); }
            if (t == BIOS_DELAY) sfx(SND_BOOT_HDD);   // SE_BIOS_HDD
            draw_bios();
            if (t > BIOS_DELAY + BIOS_TYPE + 30 || (k & KEY_A)) {
                state = ST_SPLASH; t = 0;
                // paleta preta ANTES do bitmap: copiar a paleta cheia primeiro
                // mostrava a splash inteira por um quadro e so depois comecava
                // o fade - era a piscada.
                memset(pal_fade, 0, sizeof(pal_fade));
                dmaCopy(kk(pal_fade), BG_PALETTE, 256 * 2);
                dmaCopy(splash_pix, main_gfx, 256 * 192);
                clear_b(sub_gfx, 1);          // a logo Angel sai com a splash
                sfx(SND_BOOT_JINGLE);         // SE_Boot: musiquinha do Windose 20
            }
            break;

        case ST_SPLASH:
            // Splash.DOFade(1f, 2.2f): a paleta sobe do preto ate a cor cheia
            if (t <= SPLASH_IN) {
                int a = t * 31 / SPLASH_IN;
                for (int i = 0; i < 256; i++) {
                    uint16_t c = splash_pal[i];
                    int r = (c & 31) * a / 31;
                    int g = ((c >> 5) & 31) * a / 31;
                    int b = ((c >> 10) & 31) * a / 31;
                    pal_fade[i] = (uint16_t)(0x8000 | (b << 10) | (g << 5) | r);
                }
                dmaCopy(kk(pal_fade), BG_PALETTE, 256 * 2);
            }
            if (t > SPLASH_IN + SPLASH_HOLD || (k & KEY_A)) {
                state = ST_CAUTION; t = 0;
                dmaCopy(kk(pal_login), BG_PALETTE, 256 * 2);
                dmaCopy(kk(pal_login), BG_PALETTE_SUB, 256 * 2);
                slot_sel = 0; day_sel = 0; day_top = 0; day_open = 0;
                draw_caution();
                draw_caution_bottom();
                sfx(SND_BOOT_CAUTION);
                bgm_outra("bgm_op.raw");  // BGM_OP_PV: Approval desire
            }
            break;

        case ST_CAUTION:
            if (k & (KEY_LEFT | KEY_RIGHT)) {
                cau_sel ^= 1;
                draw_caution_bottom();
            }
            if (k & KEY_TOUCH) {
                touchPosition tp;
                touchRead(&tp);
                if (tp.py >= 80 && tp.py < 104) {
                    cau_sel = tp.px >= 128;
                    draw_caution_bottom();
                    if (cau_sel) { state = ST_USER; t = 0; day_sel = 0; }
                }
            }
            if ((k & KEY_A) && cau_sel) { state = ST_USER; t = 0; day_sel = 0; }
            break;

        case ST_WELCOME:
            draw_welcome();
            dmaCopy(login_bg, sub_gfx, 256 * 192);
            draw_endings(sub_gfx);
            text_b(sub_gfx, 92, 92, "logging in...", C_TEXT);
            if (t > 120 || (k & KEY_A)) {
                // E o quadro em que o jogador confirmou entra na conta: se o
                // relogio estiver parado (cartao sem RTC), o tempo que ele
                // levou para apertar ainda varia.
                srand((unsigned)time(NULL) ^ (vbl_count * 2654435761u));
                day = slot_days(slot_sel) - day_sel;
                // Um save por final. Cada um ja vem com os status que a
                // condicao pede e com o tempo pendente, entao basta entrar e
                // avancar uma vez - sem executar acao nenhuma, que toda acao
                // mexe nos status e desarma a condicao.
                switch (slot_sel) {
                case 0:      /* Ground Control: amor no teto, ao anoitecer */
                    affection = amor_teto; stress = 30; darkness = 40;
                    followers = 40000; daypart = 1; time_pend = 1;
                    break;
                case 1:      /* Needy: yami e amor altos, na virada do dia 30 */
                    // O que o quiz cobra: o primeiro encontro (o lugar 2), tres
                    // vezes, e a carta do dia 15.
                    primeiro_lugar = 2; vezes_amor = 3; nm_trauma = 2;
                    affection = 70; stress = 40; darkness = 70;
                    followers = 90000; daypart = 2; time_pend = 1;
                    break;
                case 2:      /* Catastrophe: nada se qualifica na escada */
                    affection = 20; stress = 30; darkness = 20;
                    followers = 30000; daypart = 2; time_pend = 1;
                    break;
                case 3:      /* Normie Life: escuridao zerada, ao anoitecer */
                    affection = 50; stress = 30; darkness = 0;
                    followers = 30000; daypart = 1; time_pend = 1;
                    break;
                case 4:      /* Cucked: amor zerado, ao anoitecer */
                    affection = 0; stress = 40; darkness = 40;
                    followers = 30000; daypart = 1; time_pend = 1;
                    break;
                case 5:      /* Flatline: falta um dos cinco turnos ignorados */
                    affection = 50; stress = 40; darkness = 40;
                    followers = 30000; daypart = 0;
                    ig_n = IG_LIMITE - 1;
                    break;
                case 6:      /* Labor is Evil: so o amor alto, no dia 30 */
                    affection = 70; stress = 40; darkness = 20;
                    followers = 90000; daypart = 2; time_pend = 1;
                    break;
                case 9:
                    // Nymphomania: a setima vez ja aconteceu. O final entra
                    // sozinho assim que a area de trabalho aparece.
                    affection = 80; stress = 40; darkness = 40;
                    followers = 60000; daypart = 0;
                    vezes_amor = 7; fim_pend = FIM_LUST;
                    break;
                case 8:
                    // Bomber Girl: ela ja estourou o teto do estresse numa
                    // noite anterior (por isso o teto e 120) e agora chega ao
                    // fim dele. Basta anoitecer.
                    affection = 50; darkness = 40;
                    stress_teto = 120; stress = 120;
                    followers = 60000; daypart = 1; time_pend = 1;
                    break;
                case 12:
                    // Utopian Parody: meio milhao de seguidores e o amor em 80,
                    // na virada do dia 30.
                    affection = 85; stress = 30; darkness = 40;
                    followers = 600000; daypart = 2; time_pend = 1;
                    // O save comeca no dia 29, entao o dia 15 - quando ela
                    // conta o trauma - ja passou. Aqui ele vem escrito a mao
                    // para o save cair na variacao COM pergunta; jogando de
                    // verdade quem escreve e o Event_LongLine.
                    nm_trauma = 2;            /* "When you were bullied at school" */
                    break;
                case 30:
                    // Save 0: comeca direto, sem pedir os 24 finais
                    ad_pend = 1;
                    break;
                case 29:
                    // Happy End World: o dia 29 a noite do "Happy End", com o
                    // (Un)Happy ja visto e o cabo "tirado" no Control Panel.
                    affection = 85; stress = 30; darkness = 30;
                    followers = 1050000; daypart = 2; time_pend = 1;
                    endings |= 1 << FIM_HAPPY;
                    cp_net = 0;
                    break;
                case 28:
                    // Be Invoked: dia 20 a noite, as tres mensagens de milhao
                    // ja mandadas e 9.999.999 seguidores. START vira o dia e
                    // o FetchScenarioEvent dispara o final.
                    affection = 60; stress = 40; darkness = 40;
                    followers = 9999999; daypart = 2; time_pend = 1;
                    id_150 = id_300 = id_500 = 1;
                    break;
                case 27:
                    // DARK ANGEL: dia 20 a noite, no surto (o corte e o surto ja
                    // aconteceram, o teto ja e 120), 1 milhao e o Internet
                    // Angel 4 transmitido. START vai direto a NOITE do dia 21
                    // (tres periodos): a virada traz a ficha 6, e a noite deixa
                    // transmitir. Transmitida, a manha seguinte e o final.
                    affection = 40; stress = 80; darkness = 80;
                    followers = 1060000; daypart = 2; time_pend = 3;
                    sr_corte = 1; sr_surto = 1; stress_teto = 120;
                    chip_lv[T_ANGEL] = 4; chip_used[T_ANGEL] = 4;
                    break;
                case 25:
                    // O corte: a manha de hoje ja foi de estresse 80+ com o teto
                    // em 100. A proxima manha, ainda em 80+, e o corte.
                    affection = 60; stress = 85; darkness = 60;
                    followers = 200000; daypart = 2; time_pend = 1;
                    sr_antes = 1;
                    break;
                case 26:
                    // O surto: o corte ja aconteceu e o estresse esta no teto.
                    affection = 50; stress = 100; darkness = 70;
                    followers = 200000; daypart = 2; time_pend = 1;
                    sr_corte = 1;
                    break;
                case 24:
                    // Galactic Express: dia 15 no fim da tarde, chapada,
                    // com o Netlore 5 ja transmitido. A estacao ja esta no
                    // mapa do Go Out; START anoitece e ela conta a historia
                    // do trem.
                    affection = 60; stress = 40; darkness = 50;
                    followers = 300000; daypart = 1; time_pend = 1;
                    chapada = 1; gx_aberto = 0;
                    chip_lv[T_KAIDAN] = 5; chip_used[T_KAIDAN] = 5;
                    break;
                case 23:
                    // Do You Love Me?: dia 29 a noite, 1 milhao, amor e
                    // escuridao 85 e a Internet Angel 5 ja transmitida.
                    affection = 85; stress = 30; darkness = 85;
                    followers = 1050000; daypart = 2; time_pend = 1;
                    chip_lv[T_ANGEL] = 5; chip_used[T_ANGEL] = 5;
                    break;
                case 22:
                    // (Un)Happy End World: dia 29 a noite com 1 milhao de
                    // seguidores e amor 85 - a virada do dia e a escada.
                    affection = 85; stress = 30; darkness = 30;
                    followers = 1050000; daypart = 2; time_pend = 1;
                    break;
                case 21:
                    // A visita aos pais: dia 23 de tarde, amor 85. Anoitecer
                    // traz o Scenario_jikka; dormir ate o dia 24, a saida.
                    affection = 85; stress = 30; darkness = 30;
                    followers = 150000; daypart = 1; time_pend = 1;
                    break;
                case 20:
                    // INTERNET OVERDOSE, dia 27. No jogo a corrente e longa -
                    // o corte no pulso, o surto, e o dia 25 com o estresse em
                    // 80. Aqui o save entra ja dentro do modo horror, no dia
                    // que interessa.
                    affection = 30; stress = 100; darkness = 90;
                    followers = 180000; daypart = 1;
                    stress_teto = 120;
                    io_pend = 1;
                    break;
                case 19:
                    // Videoclipe: dia 26 a noite, com os 500 mil seguidores.
                    // Avancar UMA vez vira o dia 27 e dispara a gravacao;
                    // avancar ate o dia 29 traz o lancamento e o post, e e a
                    // MINIATURA dele que toca o clipe - a cadeia inteira, como
                    // no jogo.
                    // A gravacao do dia 27 ja aconteceu (e o isShurokued do
                    // original), entao basta anoitecer para o dia 29 trazer o
                    // lancamento: tres falas no JINE, o post, e a MINIATURA
                    // dele e que toca o clipe.
                    affection = 70; stress = 30; darkness = 30;
                    followers = 520000; daypart = 2; time_pend = 1;
                    mv_gravou = 1;
                    break;
                case 18:
                    // Rainbow Girl: cinco Magic Paper ja tomados. O gatilho e o
                    // anoitecer, entao o save entra de tarde.
                    affection = 50; stress = 40; darkness = 90;
                    followers = 37361; daypart = 1; time_pend = 1;
                    n_psy = 5;
                    break;
                case 17:
                    // Blazing Hell: a escuridao alta poe o Event_Jisatumisui na
                    // roda, e o ev_forcado garante que seja ELE a sair - senao
                    // o teste dependeria do mesmo sorteio que o jogador enfrenta.
                    affection = 60; stress = 70; darkness = 100;
                    followers = 120000; daypart = 1; time_pend = 1;
                    ev_forcado = EV_JISATU;
                    break;
                case 16:
                    // So Close Yet So Far: o dia 10 sem ter chegado aos dez mil
                    // seguidores. O save entra no dia 10 de TARDE - quem dispara
                    // e o anoitecer, e por isso o time_pend fica valendo um.
                    affection = 45; stress = 30; darkness = 20;
                    followers = 4200; daypart = 1; time_pend = 1;
                    break;
                case 15:
                    // Nerdy Girl Overload: dia 30 com meio milhao de seguidores
                    // e o amor abaixo de 80. O save entra no dia 29 a noite - a
                    // virada do dia e que dispara a escada do chooseMaturo.
                    affection = 62; stress = 35; darkness = 30;
                    followers = 500166; daypart = 2; time_pend = 1;
                    break;
                case 14:
                    // Welcome To My Religion: a quinta live de conspiracao ja
                    // foi (chip_used = 5), e a escuridao esta no teto - que e o
                    // que libera o Magic Paper (pill_yami[4] = 80). Basta tomar
                    // um para a iluminacao chegar, e a transmissao seguinte ja
                    // e o final.
                    // De MANHA: o Magic Paper custa dois blocos de tempo, e
                    // sao eles que trazem a noite - que e quando o pode_stream
                    // libera a transmissao.
                    affection = 87; stress = 2; darkness = 100;
                    followers = 263903; daypart = 0;
                    chip_lv[T_IMBOURON] = 5; chip_used[T_IMBOURON] = 5;
                    break;
                case 13:
                    // Painful Future: basta transmitir a Breakdown Stream 5. As
                    // mesmas duas condicoes do Fallen Angel - a NOITE, porque o
                    // pode_stream exige daypart 2, e a ficha na mesa.
                    affection = 40; stress = 60; darkness = 80;
                    followers = 90000; daypart = 2;
                    chip_lv[9] = 5; chip_used[9] = 0;
                    break;
                case 11:
                    // Fallen Angel: basta transmitir o Sexy Stream 5. A ficha
                    // precisa estar NA MESA - quem manda nisso e o chip_lv do
                    // topico, que aqui ja vem no quinto nivel.
                    // A NOITE: o pode_stream so libera a transmissao com o
                    // daypart em 2, como no jogo.
                    affection = 60; stress = 30; darkness = 60;
                    followers = 120000; daypart = 2;
                    // A ficha tem de estar NA MESA, senao o topico nem aparece
                    // e o final nao teria como ser disparado. Escrito aqui e
                    // nao no chip_init porque aquele roda no main(), antes de
                    // qualquer save ser carregado.
                    chip_lv[6] = 5; chip_used[6] = 0;
                    break;
                case 10:
                    // There Are No Angels: escuridao alta, amor abaixo de 60 e
                    // longe dos 500 mil seguidores. Basta virar o dia 30.
                    affection = 30; stress = 40; darkness = 70;
                    followers = 90000; daypart = 2; time_pend = 1;
                    break;
                case 7:
                    // Partida normal, sem final armado. Manha do dia escolhido,
                    // nada pendente, e os status na faixa que nao qualifica
                    // nenhuma escada nem nenhum grupo de evento de extremo:
                    // da para jogar daqui ate qualquer final.
                    affection = 45; stress = 30; darkness = 30;
                    followers = 25000; daypart = 0;
                    break;
                }
                if (ad_pend) { ad_pend = 0; bgm_stop(); ad_comeca(); break; }
                // New Game (menu Start): os status com que toda partida nasce,
                // e nao os do save de teste.
                if (novo_jogo) {
                    novo_jogo = 0;
                    day = 1;
                    followers = 1; stress = 5; affection = 40; darkness = 15;
                    time_pend = 0;
                }
                // O Dia 1 do original e so a noite (Scenario_day0_night); o Dia
                // 2 e que abre de manha. Tem de valer aqui, antes de a conversa
                // escrever o separador de periodo, senao ele saia como "Noon".
                if (day == 1) daypart = 2;
                jn_boot = 1;           // so a regua de abertura limpa o JINE
                // a regua desliza do dia 1 ate o dia carregado, como no jogo
                tl_from = 1;
                tl_to = day;
                bgm_stop();            // Approval desire acaba na regua de dias
                anim_set(0);
                // NotificationManager.AddDayPassingNotifier toca SE_piyo;
                // o day_start nao entra aqui no jogo original.
                sfx(SND_PIYO);
                state = ST_TIMELINE; t = 0;
                dmaCopy(kk(pal_tl), BG_PALETTE, 256 * 2);
                dmaCopy(kk(pal_tl), BG_PALETTE_SUB, 256 * 2);
                clear_b(sub_gfx, 1);
            }
            break;

        case ST_USER: {
            draw_user();
            // DEBUG (so o port): L+R+START juntos na escolha do save devolvem
            // o secret.txt a area de trabalho (o Save 0 fica como esta)
            if ((keysHeld() & (KEY_L | KEY_R | KEY_START)) == (KEY_L | KEY_R | KEY_START) &&
                (k & (KEY_L | KEY_R | KEY_START)) && sx_escondido) {
                sx_escondido = 0;
                sav_salva();
                sfx(SND_UI_CANCEL);
                break;
            }
            int last = slot_days(slot_sel);
            if (day_open) {
                if (k & KEY_DOWN) { if (day_sel < last - 1) day_sel++; }
                if (k & KEY_UP)   { if (day_sel > 0) day_sel--; }
                if (day_sel < day_top) day_top = day_sel;
                if (day_sel >= day_top + DROP_ROWS) day_top = day_sel - DROP_ROWS + 1;
                if (k & (KEY_A | KEY_B)) day_open = 0;
            } else {
                if (k & (KEY_LEFT | KEY_RIGHT)) sfx(SND_UI_SELECT);
                if (k & KEY_RIGHT) { slot_sel = (slot_sel + 1) % N_SLOTS;
                                     day_sel = 0; day_top = 0; }
                if (k & KEY_LEFT)  { slot_sel = (slot_sel + N_SLOTS - 1) % N_SLOTS;
                                     day_sel = 0; day_top = 0; }
                if (k & KEY_A) { sfx(SND_UI_CONFIRM); state = ST_WELCOME; t = 0; }
            }
            if (k & KEY_TOUCH) {
                touchPosition tp;
                touchRead(&tp);
                // Boot.openControlPanel: o icone de configuracao no canto
                if (!d0_perg && tp.px < 24 && tp.py < 16) {
                    sfx(SND_UI_CLICK);
                    cp_boot = 1;
                    sm_janela_abre(1);
                    break;
                }
                // o Data0 e o adieuDialog
                if (d0_perg) {
                    if (tp.py >= 104 && tp.py < 118) {
                        if (tp.px >= 32 && tp.px < 112) { sfx(SND_UI_CANCEL); d0_perg = 0; }
                        else if (tp.px >= 144 && tp.px < 224) {
                            sfx(SND_UI_CONFIRM); d0_perg = 0;
                            bgm_stop();
                            ad_comeca();
                        }
                    }
                    break;
                }
                if (d0_livre() && tp.px >= D0_X && tp.px < D0_X + D0_L + 6 &&
                    tp.py >= D0_Y && tp.py < D0_Y + D0_L + 12) {
                    sfx(SND_UI_CLICK); grade_sel = -1;
                    if (adieu) {                  /* ela ja foi: so a area vazia */
                        bgm_stop();
                        dmaCopy(kk(pal_login), BG_PALETTE, 256 * 2);
                        ad_pos_fim();
                        break;
                    }
                    d0_perg = 1;
                    break;
                }
                // a grade de finais: o balao do quadradinho tocado
                {
                    int x0 = (256 - BAR_N * BAR_BLK) / 2;
                    if (tp.py >= BAR_Y - 2 && tp.py < BAR_Y + 9 && tp.px >= x0 &&
                        tp.px < x0 + BAR_N * BAR_BLK) {
                        int i = (tp.px - x0) / BAR_BLK;
                        // so o que ja foi visto conta a historia
                        if (endings & (1 << i)) {
                            grade_sel = grade_sel == i ? -1 : i;
                            sfx(SND_UI_CLICK);
                        } else {
                            grade_sel = -1;
                        }
                        break;
                    }
                    if (grade_sel >= 0) { grade_sel = -1; break; }
                }
                if (day_open && tp.py >= DAYBOX_Y + 18 &&
                    tp.py < DAYBOX_Y + 20 + DROP_ROWS * 12) {
                    int r = (tp.py - (DAYBOX_Y + 20)) / 12;
                    if (r >= 0 && day_top + r < last) day_sel = day_top + r;
                    day_open = 0;
                } else if (tp.py >= DAYBOX_Y && tp.py < DAYBOX_Y + 18) {
                    day_open = !day_open;      // a caixa abre a lista de dias
                    day_top = day_sel;
                } else if (tp.py >= LOAD_Y && tp.py < LOAD_Y + 16) {
                    sfx(SND_UI_CONFIRM);
                    state = ST_WELCOME; t = 0;
                } else if (tp.py >= OVER_Y && tp.py < OVER_Y + 10) {
                    day_sel = last - 1;        // Start Over volta para o dia 1
                    day_open = 0;
                } else if (tp.py >= SLOT_Y && tp.py < SLOT_Y + SLOT_SZ) {
                    slot_sel = (slot_sel + 1) % N_SLOTS;
                    day_sel = 0; day_top = 0;
                }
            }
            break;
        }

        case ST_TIMELINE:
            if (t == 1) {           /* a tela de baixo desliga de vez */
                dmaCopy(kk(pal_bottom), BG_PALETTE_SUB, 256 * 2);
                dt_pal = pal_bottom;
                clear_b(sub_gfx, C_PRETO);
            }
            draw_timeline();
            if (t > TL_SLIDE + TL_HOLD || (k & KEY_A)) {
                if (io_card_on) { io_cartao_fim(); break; }   /* o final segue */
                if (tw_out) { enter_tweet(); break; }   // o post da saida
                state = ST_DESKTOP; t = 0;
                anim_set(anim_i);
                bgm_desktop();
                dmaCopy(kk(pal_bottom), BG_PALETTE_SUB, 256 * 2);
                // A conversa e da run inteira: virar o dia nao apaga nada,
                // so a abertura do save comeca com o historico vazio.
                if (jn_boot) {
                    for (int r = 0; r < JN_ROWS; r++) jn_kind[r] = JK_EMPTY;
                    // A conversa abre marcada: sem isto a primeira mensagem do
                    // save era a unica sem pilula de tempo em cima.
                    jn_add(0, JK_SEPDAY, day, 0, 0);
                    jn_add(0, JK_SEP, 1 + (daypart % 3), 0, 0);
                    jn_boot = 0;
                    // O Dia 1 e encenado: a fila assume a partir daqui e so
                    // devolve o controle no comeco do Dia 2.
                    if (day == 1) {
                        rot_on = 1; rot_i = 0; rot_t = -1;
                        rot_atalhos = 0; rot_logado = 0;
                    }
                }
                jn_sent = 0; jn_step = 0; jn_scroll = 0;
                jn_recv();
                dirty = 1;
            }
            break;

        case ST_BANK:
            if (bank_armed) {         /* quadro 0 ja visivel: musica e relogio */
                bank_armed = 0;
                bank_vbl0 = vbl_count;
                bgm_outra("bgm_bank.raw");    /* SoundType.BANK_bank */
                break;
            }
            if (((k & KEY_A) || (k & KEY_TOUCH)) && bank_pulavel() && !ev2_wig) {
                // Rainbow Girl: a transformacao aqui nao leva a uma live, leva
                // a transmissao dele.
                if (rb_on) { rb_cast(); break; }
                // Action_HaishinStart.startCast repete a escada do
                // Event_CheckBGM: a live nao tem musica propria.
                bgm_desktop();
                io_pre_live();
                enter_live();
                io_live_musica();      /* as do fim do Internet Overdose tem */
                // Ending_kyouso_haishin.StartScenario: esta tem.
                if (kg_on) bgm_outra("bgm_emo.raw");   /* BGM_event_emo */
                break;
            }
            /* O relogio manda: se um quadro custou mais que 5 vblanks (leitura
               do cartao + RLE), pula direto para o quadro certo em vez de
               atrasar a animacao inteira e dessincronizar da musica. */
            {
                int want = (int)((vbl_count - bank_vbl0) / BANK_TICKS);
                if (ev2_wig && (int)(vbl_count - bank_vbl0) >= 9 * 60) {
                    // a peruca: 9 s de Bank, fecha, e o JINE antes da live
                    ev2_wig = 0;
                    bgm_stop();
                    state = ST_JINE; t = 0;
                    dmaCopy(kk(pal_top), BG_PALETTE, 256 * 2);
                    anim_set(anim_i);
                    jn_pal_load();
                    dmaCopy(kk(pal_jn), BG_PALETTE_SUB, 256 * 2);
                    ev2_depois = 1;
                    ev2_comeca(EV2_MISSINGWIG);
                    jn_scroll = 0;
                    draw_jine();
                    break;
                }
                if (want <= bank_f) break;
                bank_f = want;
                if (bank_f >= bank_count()) {
                    if (rb_on) { rb_cast(); break; }
                    bgm_desktop();   // a mesma faixa da area de trabalho
                    io_pre_live();
                    sr_pre_live();
                    enter_live();
                    // Live.Awake: no DARK ANGEL o contador e fixo
                    if (scr_live == LIVE_DARKANGEL) live_watch = 1000422;
                    io_live_musica();
                    if (kg_on) bgm_outra("bgm_emo.raw");   /* BGM_event_emo */
                } else {
                    bank_prepare(bank_f);          // pesado: fica no quadro
                    pend_pal = sr_inverte(bank_pal(bank_f));
                    pend = 1;                      // a copia vai no vblank
                    if (io_bank_fx(bank_f)) { pend = 0; pend_pal = 0; }
                }
            }
            break;

        case ST_LIVE: {
            if (ad_live_on) k = 0;        /* Save 0: ela joga sozinha */
            // There Are No Angels: acabada a live, a tela de cima fica parada
            // no ceu com a antena e quem manda e o su_tick. Deixando o resto do
            // caso correr, o draw_live_bottom repintava por cima da cartela -
            // mas sair antes do tratamento do toque deixava o OK dela morto.
            if (kg_on && kg_fase >= 1) {
                // DelaySkippable: o original deixa pular a espera da figura. Sao
                // 26,4 s (SLOW + SLOW*5) se ninguem tocar.
                if (!fim_dlg && kg_fase == 2 && (k & (KEY_A | KEY_TOUCH)))
                    kg_vbl = vbl_count - (KG_FIG + KG_LER);
                if (fim_dlg && (k & KEY_TOUCH)) {
                    touchPosition tp;
                    touchRead(&tp);
                    if (tp.px >= FDLG_BX && tp.px < FDLG_BX + FDLG_BW &&
                        tp.py >= FDLG_BY && tp.py < FDLG_BY + 16) {
                        sfx(SND_UI_CONFIRM);
                        kg_on = 0; fim_dlg = 0;
                        gedatsu = kakusei = 0;
                        enter_gameover(FIM_KYOUSO);
                    }
                }
                break;
            }
            if (su_on && su_fase >= 3) {
                if (fim_dlg && (k & KEY_TOUCH)) {
                    touchPosition tp;
                    touchRead(&tp);
                    if (tp.px >= FDLG_BX && tp.px < FDLG_BX + FDLG_BW &&
                        tp.py >= FDLG_BY && tp.py < FDLG_BY + 16) {
                        sfx(SND_UI_CONFIRM);
                        su_on = 0; fim_dlg = 0;
                        enter_gameover(FIM_SUCIDE);
                    }
                }
                break;
            }
            // clipe da KAngel: as chaves vem do live.dat
            int nk = live_clip_nkeys(live_clip);
            int want = -1, wf = 0;
            for (int i = 0; i < nk; i++) {
                int tk, fr;
                live_clip_key(live_clip, i, &tk, &fr);
                if (tk > live_af) break;
                want = i; wf = fr;
            }
            if (want >= 0 && want != live_ak) {
                live_ak = want;
                live_show_frame(wf);
                live_redraw = 1;          // a sobreposicao vem depois da copia
            }
            if (++live_af >= live_clip_len(live_clip)) {
                if (live_loop) { live_af = 0; live_ak = -1; }
                else live_af = live_clip_len(live_clip);   // segura o ultimo
            }

            // Cada linha segura o seu tempo: a fala, STARTSPEED inteiro; o
            // comentario, proporcional ao tamanho. Acabado o roteiro ela le os
            // comentarios escolhidos, um por vez, e so entao a live termina.
            if (live_pg && live_rev < live_pglen) {
                // digitando: 5/16 de letra por quadro no normal (0,053 s) e
                // 13/16 nas velocidades rapidas (0,020 s), como no jogo
                live_revq += live_speed ? 13 : 5;
                int nr = live_revq >> 4;
                if (nr > live_pglen) nr = live_pglen;
                if (nr != live_rev) { live_rev = nr; live_redraw = 1; }
                live_t = 0;
                // terminou de digitar: agora sim comeca a espera
                // Cada pedaco fica na tela o tempo de uma fala inteira: sao
                // pedacos de uma fala so, mas cada um precisa ser lido.
                live_hold = PG_GAP + LIVE_SPD_MS[live_speed] * 60 / 1000;
            } else if (++live_t >= live_hold) {
                live_t = 0;
                if (live_more) {
                    const char *n = live_pg + live_pglen;
                    while (*n == ' ') n++;
                    live_page(n);
                } else if (live_step < N_SCRIPT) {
                    live_hold = live_dur(&SCR(live_step));
                    live_advance();
                } else {
                    // Sem ponto de leitura (startRead) no roteiro ela NAO le os
                    // escolhidos - as Darkness e a do Happy, como no jogo.
                    if (!live_reading) live_read_i = LIVE_SLOTS;
                    while (live_read_i < LIVE_SLOTS && live_slot[live_read_i] < 0)
                        live_read_i++;      /* vaga vazia nao vira leitura */
                    if (live_read_i < LIVE_SLOTS) {
                        int sl = live_slot[live_read_i];
                        // Live.ReadComment: ela LE o comentario em voz alta e so
                        // depois responde. Antes so a resposta aparecia, e quem
                        // nao lembrava do comentario ficava sem entender.
                        if (!live_read_fase && SCR(sl).reply) {
                            live_diz(SCR(sl).text);
                            live_read_fase = 1;
                        } else {
                            live_diz(SCR(sl).reply ? SCR(sl).reply : SCR(sl).text);
                            live_set_clip(SCR(sl).reply_clip, 0);
                            live_read_fase = 0;
                            live_read_i++;
                        }
                    } else {
                        live_fim = 1;
                    }
                }
                live_redraw = 1;
                draw_live_bottom();
            }
            if (live_redraw && !pend) { draw_live_overlay(); live_redraw = 0; }
            if (k & KEY_X) {          // troca o estilo da legenda
                sub_estilo = (sub_estilo + 1) % N_SUBST;
                sfx(SND_UI_SELECT);
                draw_live_overlay();
                draw_live_bottom();
            }
            if ((k & KEY_Y) && scr_live != LIVE_IDEON) {   // Live.setSpeed
                live_speed = (live_speed + 1) % 3;
                sfx(SND_UI_SELECT);
                draw_live_bottom();
            }
            // _Live.isUncontrollable: nas lives que sao cena de final o jogador
            // nao escolhe nem apaga comentario. Sem isto um toque no feed do
            // Welcome To My Religion riscava as falas dos fieis.
            if ((k & KEY_TOUCH) && !live_uncontrol[scr_live]) {
                touchPosition tp;
                touchRead(&tp);
                int r = -1;
                for (int i = 0; i < LIVE_ROWS; i++)
                    if (live_rh[i] && !live_off[i] && tp.py >= live_ry[i] &&
                        tp.py < live_ry[i] + live_rh[i]) { r = i; break; }
                if (r >= 0 && live_row[r] >= 0 && live_hot[r] != 3) {
                    if (live_hot[r] && live_sem_ler) {
                        // Live.hirowareta: vai para as vagas escondidas - o
                        // som e so o que se percebe - e continua no chat.
                        sfx(SND_KIRARIN);
                        goto toque_feito;
                    }
                    if (live_hot[r]) {           // qualquer destacado pode ser lido
                        int put = -1;
                        for (int i = 0; i < LIVE_SLOTS; i++)
                            if (live_slot[i] < 0) { put = i; break; }
                        if (put < 0) {           /* cheias: sobrepoe, como no jogo */
                            put = live_next_slot;
                            live_next_slot = (live_next_slot + 1) % LIVE_SLOTS;
                        }
                        sfx(SND_SUPERCHAT);
                        live_slot[put] = live_row[r];
                        draw_live_overlay();
                    }
                    if (!live_hot[r]) sfx(SND_TRASH);   /* delete seco */
                    live_off[r] = 1;             // some o texto, fica o vao
                    live_hot[r] = 0;
                    draw_live_bottom();
                }
            }
            toque_feito:
            // DARK ANGEL: com o braco cortado na tela (b_wristcut1_*), a faixa
            // da legenda sobe para cima da cabeca dela, suave; depois desce.
            {
                int quer = scr_live == LIVE_DARKANGEL &&
                           (live_clip == CLIP_B_WRISTCUT1_1_ANGEL5 ||
                            live_clip == CLIP_B_WRISTCUT1_2_ANGEL5 ||
                            live_clip == CLIP_B_WRISTCUT1_3_ANGEL5);
                int alvo = (quer && band_h) ? band_y0 - 4 : 0;
                if (alvo != band_desl) {
                    int d = (alvo - band_desl) / 6;
                    if (!d) d = alvo > band_desl ? 1 : -1;
                    band_desl += d;
                    bgSetScroll(2, 0, band_desl);
                    bgUpdate();
                }
            }
            if (io_on && (io_fase == IOF_H25 || io_fase == IOF_H26 ||
                          io_fase == IOF_H27 || io_fase == IOF_H28)) {
                // INTERNET OVERDOSE, dia 25: incontrolavel como as outras dos
                // finais. Corre sozinha e devolve a cena para o dia 26.
                if (live_fim) { sfx(SND_STREAM_END); io_pos_live(); }
                break;
            }
            if (nt_on) {
                // Ending_Ntr: a live e incontrolavel e nao rende nada. Ela
                // corre sozinha ate o fim e entrega direto para o post.
                if (live_fim) { sfx(SND_STREAM_END); nt_pos_live(); }
                break;
            }
            if (su_on) {
                // There Are No Angels: idem, e nem post existe - depois da
                // queda vem a cartela. So na fase 2: sem essa guarda o
                // su_pos_live rodava a cada quadro e reiniciava o relogio dela.
                if (live_fim && su_fase == 2) {
                    sfx(SND_STREAM_END);
                    su_pos_live();
                }
                break;
            }
            if (da_on) {
                // Ending_DarkAngel_haishin: incontrolavel ate o fim; entao a
                // mancha e, MIDDLE depois, o CallEnding.
                if (live_fim && da_fase == 0) {
                    da_fase = 1; da_vbl = vbl_count;
                    da_mancha();
                }
                if (da_fase == 1) da_mancha_topo();
                if (da_fase == 1 && (int)(vbl_count - da_vbl) >= 132) {
                    da_on = 0; da_fase = 0; da_vbl = 0;
                    enter_gameover(FIM_DARKANGEL);
                    pend = 0;             /* o ultimo quadro nao cobre o fim */
                }
                break;
            }
            if (id_on && id_fase >= 4) {
                // Ending_Ideon_haishin: sem OnEndStream; acabada, o branco.
                if (live_fim && id_fase == 4) { id_fase = 5; id_sub = 0; id_vbl0 = vbl_count; }
                break;
            }
            if (gx_on && gx_fase >= 1) {
                // Ending_Ginga_haishin: HaishinClean, fecha a LiveDark e o
                // osimai. A janela vai no buffer do chat, como a do Grand.
                if (live_fim && !fim_dlg) {
                    sfx(SND_STREAM_END);
                    gx_fase = 2;
                    fim_dlg = 1;
                    state = ST_GRAND; t = 0;
                    dt_pal = pal_live;
                    draw_fim_dlg(dt_buf);
                    dt_pend = 1;
                }
                break;
            }
            if (dy_on && dy_fase >= 3) {
                // Ending_Grand_haishin: incontrolavel ate o fim; entao o
                // osimai por cima da live.
                // Sai do ST_LIVE: la o chat e redesenhado a cada quadro e
                // apagava a janela. O ultimo quadro dela fica em cima.
                if (live_fim && !fim_dlg) {
                    sfx(SND_STREAM_END);
                    dy_fase = 4;
                    fim_dlg = 1;
                    state = ST_GRAND; t = 0;
                    REG_MASTER_BRIGHT = 0;
                    dy_part_fecha();
                    dt_pal = pal_live;
                    // No buffer do chat, que o laco copia no vblank: desenhada
                    // direto na tela ela era coberta por essa copia.
                    draw_fim_dlg(dt_buf);
                    dt_pend = 1;
                }
                break;
            }
            if (hp_on && hp_fase == 2 && ((k & KEY_A) || live_fim)) {
                // Haishin_Happyend.StartScenario: HaishinClean e o
                // AfterHaishin - nem resultado nem o post de sempre.
                sfx(SND_STREAM_END);
                hp_pos_live();
                break;
            }
            if (kg_on && kg_fase == 0 && ((k & KEY_A) || live_fim)) {
                // A pregacao acabou (ou o jogador pulou): nao ha resultado nem
                // post - vem o EndScenario e a figura.
                sfx(SND_STREAM_END);
                kg_pos_live();
                break;
            }
            if (ym_on && ym_fase == 2 && ((k & KEY_A) || live_fim)) {
                // Painful Future: a live e jogavel como qualquer outra - o
                // jogador escolhe comentario -, mas no fim nao ha resultado nem
                // post: vem o epilogo.
                sfx(SND_STREAM_END);
                ym_pos_live();
                break;
            }
            if ((k & KEY_A) || live_fim) {
                sfx(SND_STREAM_END);
                live_set_clip(CLIP_END, 0);   /* stream_cho_end: o SEE YOU */
                // O FollowerDelta do CmdMaster e so um fator: o ganho de
                // verdade sai da conta do StatusManager, com a escala de
                // seguidor e os multiplicadores de bonus. Cada comentario que
                // ela leu vale um ponto a mais de base.
                {
                    int topico = live_topic[live_sel];
                    int base = live_fol[live_sel];
                    for (int i = 0; i < LIVE_SLOTS; i++)
                        if (live_slot[i] >= 0) base++;
                    // A escala de seguidor e zero enquanto ela tem 1 seguidor,
                    // entao o jogo bota a bola para rolar na mao: o
                    // Scenario_loop1_day0_night_AfterHaisin da +1000 depois da
                    // primeira transmissao da run.
                    gain_f = primeira_live ? 1000 : ganho_seg(base, topico);
                    gain_s = live_stress[live_sel];
                    int gain_y = live_yami[live_sel];
                    int gain_v = live_favor[live_sel];
                    followers += gain_f;
                    stress += gain_s;
                    darkness += gain_y;
                    affection += gain_v;

                    // os contadores que a propria live sobe
                    bn_soma(&bn_comm, 1, 90);
                    bn_soma(&bn_impact, live_ok[live_sel], 60);
                    bn_soma(&bn_haru, live_haru[live_sel], 100);
                    bn_soma(&bn_streak, 1, 30);
                    time_pend += 1;        /* PassingTime = 1 em toda live */
                    hoje_live = 1;
                    ev2_ult_live = 1;
                    live_dia0 = primeira_live;
                    primeira_live = 0;
                    if (topico < N_TOPIC && live_level[live_sel] > chip_used[topico]) {
                        chip_used[topico] = live_level[live_sel];
                    }
                    chip_angel();

                    int dif[N_STATS] = { gain_f, gain_s, gain_v, gain_y };
                    clamp_stats();
                    tm_queue(dif);
                }
                clamp_stats();
                enter_result();
            }
            break;
        }

        case ST_RESULT:
            tm_tick();
            draw_result();
            // So libera depois que o Task Manager falou tudo. Dai vai para o
            // Tweeter, como no jogo: e ali que saem os AfterTweet_* da stream.
            // Um toque enquanto ele ainda conta apressa a contagem; o toque
            // seguinte sai. Antes era so esperar.
            if (tm_t >= 0 && ((k & KEY_A) || (k & KEY_TOUCH))) { tm_rush(); break; }
            if (tm_t < 0 && t > res_livre && ((k & KEY_A) || (k & KEY_TOUCH))) {
                if (av_on) {
                    // Fallen Angel: o post da foto, nao o de fim de live - que
                    // nem existe, porque live nenhuma aconteceu.
                    tw_ov_k = TWP_AV_K;
                    tw_visto = 1; tw_drag = 0; tw_page = 0; tw_out = 0;
                    tw_t = 0; tw_spin = 0;
                    av_fase = 3; av_vbl = vbl_count;
                    enter_tweet();
                    break;
                }
                // AfterTweet_Darkness1/2 nas lives do corte e do surto
                // (o tw_out e a dupla MAIS UM: zero quer dizer nenhum)
                tw_out = live_sel == LIVE_DARK1 ? TWP_DARK1 + 1
                       : live_sel == LIVE_DARK2 ? TWP_DARK2 + 1
                       : live_sel == LIVE_ANGEL6 ? TWP_ANGEL6 + 1
                       : live_dia0 ? TWP_DAY0 + 1     /* Scenario_..._AfterHaisin */
                       : TWP_LIVE + live_sel + 1;
                sr_live = 0;
                enter_tweet();
            }
            break;

        case ST_JINE:
            if (ev2_on && ev2_kb == 2) {
                // StartMessage: a fala livre dele
                if (kb_qn) {
                    int qn = kb_qn, envia = 0;
                    for (int q = 0; q < qn && !envia; q++)
                        envia = kb_toque(kb_qx[q], kb_qy[q]);
                    kb_qn = 0;
                    if (envia) ev2_kb_fecha(1);
                    jn_scroll = 0;
                    draw_jine();
                }
                break;
            }
            if (ev_on && ev_kb == 2) {
                // Event_Instead: o que o jogador digita vira o post dela
                if (kb_qn) {
                    int qn = kb_qn, envia = 0;
                    for (int q = 0; q < qn && !envia; q++)
                        envia = kb_toque(kb_qx[q], kb_qy[q]);
                    kb_qn = 0;
                    if (envia) {
                        kb_on = 0; jn_resv = 0; jn_duplo = 0;
                        strncpy(tw_livre, kb_buf, TW_LIVRE_MAX);
                        tw_livre[TW_LIVRE_MAX] = 0;
                        jn_add(1, JK_LIVRE, 0, 0, 0);
                        sfx(SND_JINE_SEND);
                        // AddTweet, DelaySkippable(1600), JINE002, estresse -2
                        tw_out = TWP_LIVRE + 1;
                        stress -= 2; clamp_stats();
                        ev_kb = 0; ev_t = 0;
                        ev_pend = (ev_pos[eventos[ev_i].opc0] != 65535)
                                  ? (int)ev_pos[eventos[ev_i].opc0] : -1;
                        if (ev_pend < 0) ev_on = 0;
                        anim_set(anim_i);    /* a webcam volta para cima */
                        jn_pal_load();
                        dmaCopy(kk(pal_jn), BG_PALETTE_SUB, 256 * 2);
                    }
                    jn_scroll = 0;
                    draw_jine();
                }
                break;
            }
            // A Ame continua se mexendo na tela de cima: e o que faz a conversa
            // parecer conversa, em vez de uma janela solta. Menos durante o
            // e-mail do aluguel e durante a overdose de amor, que sao quem manda
            // na tela de cima entao.
            // O anim_tick nao passa pelo `pend`: ele escreve os retalhos do
            // quadro DIRETO na tela de cima, todo quadro. No Ending_Needy a
            // conversa e a tela de cima, e a webcam por cima dela era o
            // flicker - o draw_jine so repunha a conversa a cada 4 quadros.
            // O jk_on entra pelo mesmo motivo do bd_on: no So Close Yet So Far
            // quem manda na tela de cima e o clipe da saida dela, e o anim_tick
            // escrevia a webcam por cima - a cadeira nunca ficava vazia.
            // O bz_zoom pelo mesmo motivo: com a webcam ampliada os dois
            // desenhavam alternado e ela piscava entre os dois tamanhos assim
            // que o jogador abria o JINE.
            // O io_on entra na lista pelo mesmo motivo das outras cenas: quem
            // anda a webcam do INTERNET OVERDOSE e o io_tick. Sem isto o tique
            // rodava DUAS vezes por quadro em toda conversa do final, e a
            // animacao dela ia em velocidade dupla - o gesto de baixar a mao,
            // que no jogo vem a cada 0,93 s, vinha a cada 0,45 e parecia piscada.
            if (!mail_fase && !ov_on && !bd_on && !jk_on && !bz_zoom &&
                !jn_duplo && !io_on && !jf_aberta)
                anim_tick();
            {
                // O verde do jogador. Enquanto ha resposta a escolher ele
                // respira: mexe so na entrada da paleta, que o DS troca de
                // graca - redesenhar a pilula a cada quadro nao.
                // So o quadradinho das respostas respira - a fala dele ja
                // enviada fica parada. E o relogio e o VBLANK: com o `t`, que
                // zera a cada troca de estado, a cor dava um salto seco toda
                // vez. O seno tira o bico da serra.
                int f = 24;
                if (rot_opc >= 0 || wk_opc >= 0 || ky_perg >= 0 || ev_opc >= 0 || ev2_opc >= 0)
                    f = 24 + (sinLerp((int16_t)((vbl_count % 128) * 512)) * 22) / 4096;
                pal_jn[C_OPCB] = ARGB16(1, 4 + f / 8, 20 + f / 4, 8 + f / 8);
                dmaCopy(kk(pal_jn), BG_PALETTE_SUB, 256 * 2);
                // No modo duplo a conversa e as DUAS telas.
                if (jn_duplo) dmaCopy(kk(pal_jn), BG_PALETTE, 256 * 2);
            }
            // a foto ampliada: qualquer toque (ou A/B) fecha
            if (jf_aberta) {
                if (k & (KEY_TOUCH | KEY_A | KEY_B)) jf_fecha();
                break;
            }
            if ((k & KEY_TOUCH) && !jn_duplo) {
                touchPosition tp;
                touchRead(&tp);
                int qual = -1;
                for (int r = 0; r < JN_ROWS; r++)
                    if (jn_kind[r] == JK_FOTO && jf_y[r] > -1000 &&
                        tp.px >= JN_BUB_X && tp.px < JN_BUB_X + JF_W &&
                        tp.py >= jf_y[r] && tp.py < jf_y[r] + JF_H) qual = jn_txt[r];
                if (qual >= 0) { jf_abre(jf_foto[qual]); break; }
            }
            if (k & KEY_UP)   { jn_scroll += 12; draw_jine(); }
            if (k & KEY_DOWN) { jn_scroll -= 12; draw_jine(); }
            if (k & KEY_TOUCH) rot_pula();   /* DelaySkippable */
            if (ov_dlg && (k & KEY_TOUCH)) {
                touchPosition tp;
                touchRead(&tp);
                int bx = 20 + (216 - 60) / 2, by = 62 + 68 - 22;
                if (tp.px >= bx && tp.px < bx + 60 &&
                    tp.py >= by && tp.py < by + 16) {
                    sfx(SND_UI_CONFIRM);
                    ov_on = 0; ov_dlg = 0; fim_dlg = 0;
                    enter_gameover(FIM_SUKISUKI);
                }
                break;
            }
            if (io_opc >= 0 && (k & KEY_TOUCH)) {
                touchPosition tp;
                touchRead(&tp);
                int y0 = jn_opc_y0(1);
                if (tp.py >= y0 && tp.py < y0 + OPC_H &&
                    tp.px >= OPC_X && tp.px < OPC_X + OPC_W) {
                    int d29 = (io_fase == IOF_D29J);
                    if (io_fase == IOF_D25J)
                        jn_add(1, JK_IOD1OP, io_opc, 0, 0);
                    else
                        jn_add(1, JK_IOOP,
                               d29 ? IO_D29 + io_opc : io_opc, 0, 0);
                    sfx(SND_JINE_SEND);
                    io_opc = -1; jn_resv = 0;
                    io_jvbl = vbl_count;
                    jn_scroll = 0;
                    draw_jine();
                }
                break;
            }
            if (ev2_opc >= 0 && (k & KEY_TOUCH)) {
                const uint16_t *c = &ev2_code[ev2_ini[ev2_i] + ev2_opc];
                int nn = c[1] > KY_NOPC ? KY_NOPC : c[1];
                touchPosition tp;
                touchRead(&tp);
                int y0 = jn_opc_y0(nn);
                for (int b = 0; b < nn; b++) {
                    int y = y0 + b * (OPC_H + OPC_GAP);
                    if (tp.py < y || tp.py >= y + OPC_H) continue;
                    if (tp.px < OPC_X || tp.px >= OPC_X + OPC_W) continue;
                    jn_add(1, JK_EV2OP, c[2 + 2 * b], 0, 0);
                    sfx(SND_JINE_SEND);
                    ev2_pc = c[3 + 2 * b];
                    ev2_opc = -1; jn_resv = 0; ev2_t = 0;
                    jn_scroll = 0;
                    draw_jine();
                    break;
                }
                break;
            }
            if (ev_opc >= 0 && (k & KEY_TOUCH)) {
                const evento_t *e = &eventos[ev_i];
                int nn = e->n_opc > KY_NOPC ? KY_NOPC : e->n_opc;
                touchPosition tp;
                touchRead(&tp);
                int y0 = jn_opc_y0(nn);
                if (ev_kb) break;            /* o teclado responde no ev_teclado */
                for (int b = 0; b < nn; b++) {
                    int y = y0 + b * (OPC_H + OPC_GAP);
                    if (tp.py < y || tp.py >= y + OPC_H) continue;
                    if (tp.px < OPC_X || tp.px >= OPC_X + OPC_W) continue;
                    int esc = ev_opc + b;
                    jn_add(1, JK_EVOPC, esc, 0, 0);
                    sfx(SND_JINE_SEND);
                    // A escolha pode trocar o sprite da webcam - o esmalte e os
                    // penteados sao isso.
                    if (ev_anim[esc] != 255) {
                        // SetBaseAnim: o penteado fica ate o tempo passar; o
                        // esmalte, so ate ela olhar o celular (o Manicure
                        // sorteia de novo no fim)
                        if (ev_anim[esc] != AM_NAIL) anim_base_i = ev_anim[esc];
                        anim_set(ev_anim[esc]);
                        anim_tick();
                    }
                    ev_opc = -1; jn_resv = 0; ev_t = 0;
                    if (ev_i == EV2_VELHO_WISHLIST) ev_wishlist = b + 1;   /* wishlist = N */
                    ev_pend = (ev_pos[esc] != 65535) ? (int)ev_pos[esc] : -1;
                    if (ev_pend < 0) ev_on = 0;
                    // Event_Jisatumisui: a terceira resposta ("Okay.") e o
                    // Blazing Hell. As outras duas seguem como conversa
                    // qualquer - no original elas ate tiram estresse.
                    if (ev_i == EV_JISATU && b == EV_JISATU_OK) bz_comeca();
                    // Scenario_jikka: UpdateStatusMaxToNumber(Love, 120).
                    if (ev_i == EV_JIKKA) amor_teto = 120;
                    // Event_Sea ("sim") e Event_Manicure: o post (indices do
                    // eventos[] do mkeventos.py)
                    if (ev_i == 5 && b == 0) ev2_post = TWP_SEA + 1;
                    if (ev_i == 19 && b < 4) ev2_post = TWP_NAIL + b + 1;
                    jn_scroll = 0;
                    draw_jine();
                    break;
                }
                break;
            }
            if (jk_on) {
                // A cena inteira e automatica: a tela so responde ao OK.
                if (fim_dlg && (k & KEY_TOUCH)) {
                    touchPosition tp;
                    touchRead(&tp);
                    if (tp.px >= FDLG_BX && tp.px < FDLG_BX + FDLG_BW &&
                        tp.py >= FDLG_BY && tp.py < FDLG_BY + 16) {
                        sfx(SND_UI_CONFIRM);
                        jk_on = 0; fim_dlg = 0;
                        enter_gameover(FIM_JIKKA);
                    }
                }
                break;
            }
            if (ng_on) {
                if (fim_dlg && (k & KEY_TOUCH)) {
                    touchPosition tp;
                    touchRead(&tp);
                    if (tp.px >= FDLG_BX && tp.px < FDLG_BX + FDLG_BW &&
                        tp.py >= FDLG_BY && tp.py < FDLG_BY + 16) {
                        sfx(SND_UI_CONFIRM);
                        ng_on = 0; fim_dlg = 0; jn_duplo = 0;
                        bleed = 0; ng_cs = -1; ng_fever = 0;
                        enter_gameover(FIM_YARISUTE);
                    }
                    break;
                }
                if (ng_opc >= 0 && (k & KEY_TOUCH)) {
                    touchPosition tp;
                    touchRead(&tp);
                    int y0 = jn_opc_y0(1) - (jn_duplo ? 192 : 0);
                    if (tp.py >= y0 && tp.py < y0 + OPC_H &&
                        tp.px >= OPC_X && tp.px < OPC_X + OPC_W)
                        ng_escolhe();
                }
                break;
            }
            if (wk_on) {
                if (fim_dlg && (k & KEY_TOUCH)) {
                    touchPosition tp;
                    touchRead(&tp);
                    if (tp.px >= FDLG_BX && tp.px < FDLG_BX + FDLG_BW &&
                        tp.py >= FDLG_BY && tp.py < FDLG_BY + 16) {
                        sfx(SND_UI_CONFIRM);
                        wk_on = 0; fim_dlg = 0; jn_duplo = 0;
                        enter_gameover(FIM_WORK);
                    }
                    break;
                }
                if (wk_opc >= 0 && (k & KEY_TOUCH)) {
                    touchPosition tp;
                    touchRead(&tp);
                    int y0 = jn_opc_y0(3) - 192;
                    for (int b = 0; b < 3; b++) {
                        int y = y0 + b * (OPC_H + OPC_GAP);
                        if (tp.py < y || tp.py >= y + OPC_H) continue;
                        if (tp.px < OPC_X || tp.px >= OPC_X + OPC_W) continue;
                        jn_add(1, JK_WOPC, wk_opc + b, 0, 0);
                        sfx(SND_JINE_SEND);
                        wk_opc = -1; jn_resv = 0; wk_t = 0;
                        jn_scroll = 0;
                        // O toque so ANOTA. As quatro rodadas correm no
                        // wk_tick, com o silencio entre elas: responder no
                        // quadro seguinte tirava o peso da cena.
                        wk_pend = 1;
                        draw_jine();
                        break;
                    }
                }
                break;
            }
            if (nm_on && nm_fase == 3 && (k & KEY_TOUCH)) {
                touchPosition tp;
                touchRead(&tp);
                // Em duas telas o jn_opc_y0 devolve coordenada de tela
                // cheia, e o toque vem em coordenada da tela de baixo.
                int y0 = jn_opc_y0(N_NORM_OP) - (jn_duplo ? 192 : 0);
                for (int b = 0; b < N_NORM_OP; b++) {
                    int y = y0 + b * (OPC_H + OPC_GAP);
                    if (tp.py < y || tp.py >= y + OPC_H) continue;
                    if (tp.px < OPC_X || tp.px >= OPC_X + OPC_W) continue;
                    jn_add(1, JK_NOPC, b, 0, 0);
                    sfx(SND_JINE_SEND);
                    jn_resv = 0;
                    jn_scroll = 0;
                    nm_vbl = vbl_count;
                    // A resposta certa e a que casa com o trauma que ela contou.
                    // Sem trauma nenhum o original pula direto para o bloqueio.
                    if (nm_trauma >= 0 && b == nm_trauma) {
                        bgm_outra("bgm_emo.raw");   /* BGM_event_emo */
                        nm_fase = 4; nm_f = NORM_PERG + 1;
                    } else {
                        nm_bloqueia();
                    }
                    draw_jine();
                    break;
                }
                break;
            }
            if (dy_on && dy_opc >= 0 && (k & KEY_TOUCH)) {
                touchPosition tp;
                touchRead(&tp);
                int y0 = jn_opc_y0(1);
                if (tp.py >= y0 && tp.py < y0 + OPC_H &&
                    tp.px >= OPC_X && tp.px < OPC_X + OPC_W)
                    dy_noite();
                break;
            }
            if (hp_on && hp_opc >= 0 && (k & KEY_TOUCH)) {
                touchPosition tp;
                touchRead(&tp);
                int y0 = jn_opc_y0(1);
                if (tp.py >= y0 && tp.py < y0 + OPC_H &&
                    tp.px >= OPC_X && tp.px < OPC_X + OPC_W)
                    hp_noite();
                break;
            }
            if (ky_on) {
                // Um toque adianta a proxima fala, como no original - so quando
                // nao ha resposta a escolher, senao ele escolheria sem querer.
                // Adianta QUALQUER espera, nao so a KY_FALA: no surto ela vem
                // da tabela NDL e chega a 255 quadros. E vale o toque MANTIDO,
                // nao so o instante em que ele desce - sao vinte e tres falas
                // no surto, e uma por toque nao e pular coisa nenhuma.
                if (kb_on && kb_qn) {
                    // A fila inteira: numa volta lenta podem ter entrado
                    // varios toques.
                    int qn = kb_qn, envia = 0;
                    for (int q = 0; q < qn && !envia; q++)
                        envia = kb_toque(kb_qx[q], kb_qy[q]);
                    kb_qn = 0;
                    if (envia) {
                        // o Send: a mensagem entra como dele e o teclado sai
                        kb_on = 0; jn_resv = 0;
                        jn_add(1, JK_KBTXT, 0, 0, 0);
                        sfx(SND_JINE_SEND);
                        ky_fase = 7; ky_t = 0;
                    }
                    jn_scroll = 0;
                    draw_jine();
                    break;
                }
                if (kb_on) break;          /* segurar nao pula nada aqui */
                if (ky_perg < 0 && (keysHeld() & KEY_TOUCH)) ky_t = 9999;
                if (ky_perg >= 0 && (k & KEY_TOUCH)) {
                    touchPosition tp;
                    touchRead(&tp);
                    int y0 = jn_opc_y0(KY_NOPC) - 192;   /* na tela de baixo */
                    for (int b = 0; b < KY_NOPC; b++) {
                        int y = y0 + b * (OPC_H + OPC_GAP);
                        if (tp.py < y || tp.py >= y + OPC_H) continue;
                        if (tp.px < OPC_X || tp.px >= OPC_X + OPC_W) continue;
                        // a resposta dele entra na conversa como fala sua
                        jn_add(1, JK_QUIZ, ky_perg * 32 + ky_op[b], 0, 0);
                        sfx(SND_JINE_SEND);
                        int acertou = (b == ky_certo);
                        int pg = ky_perg;
                        ky_perg = -1;
                        jn_resv = 0;
                        ky_t = 0;
                        if (!acertou) {
                            ky_fase = 5; ky_dl = 0; ky_npre = ky_ipre = 0;
                            if (pg == 0 && primeiro_lugar == PRIM_ZIKKA) {
                                ky_pre[0][0] = 18; ky_pre[0][1] = 60;  /* JINE014 */
                                ky_npre = 1;
                            }
                            if (pg == 1 && vezes_amor <= 0) {
                                /* JINE009, MIDDLE, JINE013, SLOW e a lista
                                   focada: JINE010, SLOW, 011, SLOW, 012 */
                                static const uint8_t F[5][2] = {
                                    { 13, 60 }, { 17, 132 }, { 14, 255 },
                                    { 15, 255 }, { 16, 255 } };
                                memcpy(ky_pre, F, sizeof F);
                                ky_npre = 5; ky_foco = 1;
                            }
                        }
                        else if (++ky_q >= ky_nseq) ky_fase = 6;  /* o JINE006 */
                        jn_scroll = 0;
                        draw_jine();
                        break;
                    }
                }
                break;             /* a conversa e a cena inteira aqui */
            }
            if (bd_on) break;      /* durante a cena nada mais responde */
            if (ov_on) break;      /* durante a cena nada mais responde */
            if (keysHeld() & KEY_TOUCH) {
                touchPosition tp;
                touchRead(&tp);
                if (tp.py > JN_TOP && tp.py < jn_fundo()) {
                    // arrastar o dedo rola o historico, como no celular
                    if (jn_drag >= 0 && tp.py != jn_drag) {
                        jn_scroll += tp.py - jn_drag;
                        draw_jine();
                    }
                    jn_drag = tp.py;
                } else {
                    jn_drag = -1;
                }
            } else {
                jn_drag = -1;
            }
            if (k & KEY_TOUCH) {
                touchPosition tp;
                touchRead(&tp);
                if (tp.py < JN_TOP) {
                    jn_scroll = 0;                     // titulo: volta ao fim
                    draw_jine();
                } else if (tp.py > JN_TRAY_Y && rot_opc >= 0) {
                    int total = rot_opc_n * OPC_H + (rot_opc_n - 1) * OPC_GAP;
                    int y0 = JN_TRAY_Y + 2 + (192 - JN_TRAY_Y - 2 - total) / 2;
                    for (int b = 0; b < rot_opc_n; b++) {
                        int y = y0 + b * (OPC_H + OPC_GAP);
                        if (tp.py < y || tp.py >= y + OPC_H) continue;
                        if (tp.px < OPC_X || tp.px >= OPC_X + OPC_W) continue;
                        // A resposta entra na conversa como fala DELE. Nao passa
                        // pelo jn_send porque quem decide o que vem depois e o
                        // roteiro, nao a resposta automatica dela.
                        jn_add(1, JK_ROT, rot_opc + b, 0, 0);
                        sfx(SND_JINE_SEND);
                        jn_scroll = 0;
                        jn_sumaho();
                        rot_opc = -1;          /* a fila do roteiro segue */
                        draw_jine();
                        break;
                    }
                } else if (tp.py > JN_TRAY_Y && jn_bandeja()) {
                    // Sem bandeja na tela (qualquer cena com roteiro, e o
                    // Ending_Lust entre elas) o toque ali nao manda nada.
                    int c = (tp.px - 12) / JN_CELL_W;
                    int r = (tp.py - JN_TRAY_Y - 2) / JN_CELL_H;
                    int i = r * 4 + c;
                    if (c >= 0 && c < 4 && r >= 0 && r < 2 && i < N_STAMP)
                        jn_send(i);
                }
            }
            if ((k & KEY_B) || toque_fecha(k)) {
                // Durante o e-mail do aluguel a saida so vale depois que ela
                // termina de falar - e ai ela leva junto as janelas de cima.
                if (mail_fase) {
                    if (rot_on) break;
                    mail_fecha();
                    break;
                }
                // A ideia so e anunciada DEPOIS da conversa: e o ChipGetCover
                // do jogo, que vem no fim do papo e nao no lugar dele.
                if (epi_pend >= 0) { enter_epi(); break; }
                state = ST_DESKTOP; t = 0; dirty = 1;
                dmaCopy(kk(pal_bottom), BG_PALETTE_SUB, 256 * 2);
            }
            break;

        case ST_TWEET:
            if (hp_on && hp_fase == 3) {
                // Quem desenha e o hp_tick. So a notificacao responde.
                if (hp_caixa == 2 && ((k & KEY_A) || ((k & KEY_TOUCH) && hp_toca_caixa())))
                    hp_ura_abre();
                break;
            }
            if (lu_on && lu_vivo) {
                // Quem desenha aqui e o lu_tick; o Poketter nao responde.
                if (fim_dlg && (k & KEY_TOUCH)) {
                    touchPosition tp;
                    touchRead(&tp);
                    if (tp.px >= FDLG_BX && tp.px < FDLG_BX + FDLG_BW &&
                        tp.py >= FDLG_BY && tp.py < FDLG_BY + 16) {
                        sfx(SND_UI_CONFIRM);
                        lu_on = 0; lu_vivo = 0; fim_dlg = 0;
                        lu_so_sexo = 0;
                        tw_ov_k = tw_ov_a = -1;
                        enter_gameover(FIM_NEEDY);
                    }
                }
                break;
            }
            if (bd_on) {
                // Quem desenha aqui e o bd_tick. Deixar o caso normal correr
                // fazia o tw_frame repintar os posts por cima do bloqueio.
                if (fim_dlg && (k & KEY_TOUCH)) {
                    touchPosition tp;
                    touchRead(&tp);
                    if (tp.px >= FDLG_BX && tp.px < FDLG_BX + FDLG_BW &&
                        tp.py >= FDLG_BY && tp.py < FDLG_BY + 16) {
                        sfx(SND_UI_CONFIRM);
                        bd_on = 0; fim_dlg = 0;
                        tw_ov_k = tw_ov_a = -1;
                        enter_gameover(FIM_BAD);
                    }
                }
                break;
            }
            if (nm_on) {
                // Quem desenha aqui e o nm_tick: o Poketter do final abre
                // travado (o _close.interactable = false do original).
                if (fim_dlg && (k & KEY_TOUCH)) {
                    touchPosition tp;
                    touchRead(&tp);
                    if (tp.px >= FDLG_BX && tp.px < FDLG_BX + FDLG_BW &&
                        tp.py >= FDLG_BY && tp.py < FDLG_BY + 16) {
                        sfx(SND_UI_CONFIRM);
                        nm_on = 0; fim_dlg = 0;
                        jn_duplo = 0;
                        tw_ov_k = tw_ov_a = -1;
                        enter_gameover(FIM_NORMAL);
                    }
                }
                break;
            }
            if (av_on) {
                // Quem desenha aqui e o av_tick; o Tweeter nao responde.
                if (fim_dlg && (k & KEY_TOUCH)) {
                    touchPosition tp;
                    touchRead(&tp);
                    if (tp.px >= FDLG_BX && tp.px < FDLG_BX + FDLG_BW &&
                        tp.py >= FDLG_BY && tp.py < FDLG_BY + 16) {
                        sfx(SND_UI_CONFIRM);
                        av_on = 0; fim_dlg = 0;
                        tw_ov_k = tw_ov_a = -1;
                        enter_gameover(FIM_AV);
                    }
                }
                break;
            }
            if (nt_on) {
                // Quem desenha aqui e o nt_tick; o Tweeter nao responde.
                if (fim_dlg && (k & KEY_TOUCH)) {
                    touchPosition tp;
                    touchRead(&tp);
                    if (tp.px >= FDLG_BX && tp.px < FDLG_BX + FDLG_BW &&
                        tp.py >= FDLG_BY && tp.py < FDLG_BY + 16) {
                        sfx(SND_UI_CONFIRM);
                        nt_on = 0; fim_dlg = 0;
                        tw_ov_k = tw_ov_a = -1;
                        enter_gameover(FIM_NTR);
                    }
                }
                break;
            }
            if (bm_on) {
                // A janela do jogo e "Uncloseable": nada aqui responde.
                tw_spin++;
                tw_t++;
                if (bm_fase < 2) tw_frame(0);
                if (fim_dlg && (k & KEY_TOUCH)) {
                    touchPosition tp;
                    touchRead(&tp);
                    if (tp.px >= FDLG_BX && tp.px < FDLG_BX + FDLG_BW &&
                        tp.py >= FDLG_BY && tp.py < FDLG_BY + 16) {
                        sfx(SND_UI_CONFIRM);
                        bm_on = 0; fim_dlg = 0;
                        enter_gameover(FIM_STRESSFUL);
                    }
                }
                break;
            }
            if (io_on) {
                // Quem manda aqui e o io_tick: o Poketter do final so anima,
                // e fechar a janela no meio da cena nao e opcao. O tw_t e o
                // tw_spin tem de andar AQUI: sem eles a janela ficava parada
                // no "loading..." e nenhum dos cinco posts chegava a aparecer.
                tw_spin++; tw_t++; tw_frame(0);
                if (k & (KEY_TOUCH | KEY_A)) io_toque = 1;   /* DelaySkippable */
                break;
            }
            if (ig_on) {
                // O post de despedida no ar: nada responde. Quem conta o tempo
                // e o ig_tick, no laco principal.
                tw_spin++;
                tw_t++;
                tw_frame(0);
                break;
            }
            if (hl_on) {
                // Durante a despedida o Tweeter nao responde: so a janela.
                if (fim_dlg && (k & KEY_TOUCH)) {
                    touchPosition tp;
                    touchRead(&tp);
                    if (tp.px >= FDLG_BX && tp.px < FDLG_BX + FDLG_BW &&
                        tp.py >= FDLG_BY && tp.py < FDLG_BY + 16) {
                        sfx(SND_UI_CONFIRM);
                        hl_on = 0; fim_dlg = 0;
                        tw_ov_k = tw_ov_a = -1;
                        enter_gameover(FIM_HEALTHY);
                    }
                }
                tw_spin++;
                tw_t++;
                tw_frame(0);
                break;
            }
            tw_spin++;
            tw_t++;
            tw_frame(0);
            // Nas duplas so da conta privada a tela de cima e a webcam dela.
            if (tw_pairs[tw_page].k == TW_SO_URA) anim_tick();
            // O ResetShaderCalmly continua rodando por cima do Poketter, entao
            // o Tweeter herda o MESMO efeito da droga - se a tela ficou cinza,
            // ela continua cinza; se nada tremia, nada treme. Antes eu sacudia
            // a tela aqui, o que nao tem nada a ver com o que o jogo faz.
            if (gl_t > 0) {
                int g = gl_pico * gl_t / GL_FADE;
                int T = (int)vbl_count;
                bgm_warp = g;
                fx_pal(pal_gl_a, pal_tw_top, g);
                dmaCopy(kk(pal_gl_a), BG_PALETTE, 256 * 2);
                fx_pal(pal_gl_b, pal_tw, g);
                fx_warp(mt_buf, tw_top, g, T);
                fx_blocos(mt_buf, g, T);
                fx_warp(dt_buf, tw_buf, g, T + 11);
                fx_blocos(dt_buf, g, T + 11);
                mt_pend = 1;
                dt_pend = 1;
                dt_pal = pal_gl_b;
                tw_pend = tw_top_pend = 0;   /* os limpos nao vao para a tela */
                if (--gl_t == 0) {
                    bgm_warp = 0;
                    dmaCopy(kk(pal_tw_top), BG_PALETTE, 256 * 2);
                    dmaCopy(kk(pal_tw), BG_PALETTE_SUB, 256 * 2);
                    tw_frame(1);
                }
            }
            if (k & KEY_Y) {            // Y amplia a foto da tela de cima
                if (tw_pairs[tw_page].k != TW_SO_URA &&
                    tweets[tw_pairs[tw_page].k].img >= 0) {
                    tw_zoom_k = !tw_zoom_k;
                    sfx(SND_UI_SELECT);
                    tw_frame(1);
                }
            }
            if (k & KEY_TOUCH) {
                touchPosition tp;
                touchRead(&tp);
                const tweet_t *pb = &tweets[tw_pairs[tw_page].a];
                if (tw_zoom_b) {            // qualquer toque fecha a ampliada
                    tw_zoom_b = 0; sfx(SND_UI_CANCEL); tw_frame(1);
                    break;
                }
                // tocar na foto do post amplia - MENOS na do videoclipe, que
                // e o botao dele. E o unico caso especial do original tambem:
                // o FetchTweetImage troca o visualizador pelo PlayMV quando o
                // ImageId e "MV_thumbnail".
                if (pb->img >= 0 && tp.px >= TW_IMG_X &&
                    tp.px < TW_IMG_X + TW_IMG_W && tp.py >= tw_iy_b &&
                    tp.py < tw_iy_b + tw_ih_b) {
                    if (tw_page == TWP_MV) {
                        sfx(SND_UI_CONFIRM);
                        mv_comeca();
                        break;
                    }
                    tw_zoom_b = 1; sfx(SND_UI_SELECT); tw_frame(1);
                    break;
                }
            }
            if (k & (KEY_DOWN | KEY_RIGHT)) tw_go(1);
            if (k & (KEY_UP | KEY_LEFT))    tw_go(-1);
            // arrastar o dedo troca de pagina quando passa do limiar
            if (keysHeld() & KEY_TOUCH) {
                touchPosition tp;
                touchRead(&tp);
                // Os dois primeiros quadros de um toque sao descartados: a
                // leitura no instante do encosto pula, e um toque simples
                // acabava virando swipe e trocando de pagina sozinho.
                if (tw_drag < 2) { tw_drag++; tw_drag0 = tp.py; }
                else if (tw_drag0 - tp.py > TW_SWIPE) { tw_go(1); tw_drag0 = tp.py; }
                else if (tp.py - tw_drag0 > TW_SWIPE) { tw_go(-1); tw_drag0 = tp.py; }
            } else {
                tw_drag = 0;
            }
            if ((k & KEY_B) || toque_fecha(k)) {
                sfx(SND_UI_CANCEL);
                if (tw_zoom_b || tw_zoom_k) {    // fecha a foto ampliada antes
                    tw_zoom_b = tw_zoom_k = 0;
                    tw_frame(1);
                    break;
                }
                state = ST_DESKTOP; t = 0; dirty = 1;
                gl_t = 0; bgm_warp = 0;
                REG_BG3X = 0; REG_BG3X_SUB = 0;
                REG_BG3Y = 0; REG_BG3Y_SUB = 0;
                tw_pend = tw_top_pend = 0;   /* nada do Tweeter no vblank */
                dt_pal = pal_bottom;
                anim_set(anim_i);
                dmaCopy(kk(pal_bottom), BG_PALETTE_SUB, 256 * 2);
                // ChipGet_Imbouron_6: a iluminacao vem DEPOIS do post do
                // remedio, como o getHintedChip vem depois da acao.
                if (gd_pend) { gd_pend = 0; gd_comeca(); }
                else if (gedatsu) tw_ov_k = tw_ov_a = -1;
            }
            break;

        case ST_MAP:
            if (k & (KEY_LEFT | KEY_UP))    { if (mp_sel > 0) mp_sel--;
                                              sfx(SND_UI_SELECT);
                                              draw_map(); draw_map_top(); }
            if (k & (KEY_RIGHT | KEY_DOWN)) { if (mp_sel < pl_n() - 1) mp_sel++;
                                              sfx(SND_UI_SELECT);
                                              draw_map(); draw_map_top(); }
            if (k & KEY_TOUCH) {
                touchPosition tp;
                touchRead(&tp);
                // pega o alfinete mais proximo do dedo, com um raio generoso
                int melhor = -1, dmin = 18 * 18;
                for (int i = 0; i < pl_n(); i++) {
                    int dx = tp.px - pl_de(i)->x, dy = tp.py - (pl_de(i)->y - 6);
                    int d2 = dx * dx + dy * dy;
                    if (d2 < dmin) { dmin = d2; melhor = i; }
                }
                if (melhor >= 0) {
                    if (melhor == mp_sel) { enter_trip(); break; }
                    mp_sel = melhor;
                    sfx(SND_UI_SELECT);
                    draw_map(); draw_map_top();
                }
            }
            if (k & KEY_A) { sfx(SND_UI_CONFIRM); ev2_mapa = 0; enter_trip(); break; }
            if (!ev2_mapa && ((k & KEY_B) || toque_fecha(k))) {
                sfx(SND_UI_CANCEL);
                state = ST_DESKTOP; t = 0; dirty = 1;
                gl_t = 0; bgm_warp = 0;
                REG_BG3X = 0; REG_BG3X_SUB = 0;
                REG_BG3Y = 0; REG_BG3Y_SUB = 0;
                tw_pend = tw_top_pend = 0;   /* nada do Tweeter no vblank */
                dt_pal = pal_bottom;
                anim_set(anim_i);
                dmaCopy(kk(pal_bottom), BG_PALETTE_SUB, 256 * 2);
            }
            break;

        case ST_TRIP:
            // O relogio e o VBLANK, nao a volta do laco: desenhar a cena custa
            // mais que um quadro e, contando iteracoes, a viagem passava dos
            // 13 s da musica - que entao recomecava e parecia tocar duas vezes.
            tr_t = (int)(vbl_count - tr_vbl0);
            if (tr_t < TR_SAIDA) {
                // stream_ame_out_a: ela se levanta e sai do quarto
                int nk = live_clip_nkeys(live_clip), want = -1, wf = 0;
                for (int i = 0; i < nk; i++) {
                    int tk, fr;
                    live_clip_key(live_clip, i, &tk, &fr);
                    if (tk > live_af) break;
                    want = i; wf = fr;
                }
                if (want >= 0 && want != live_ak) {
                    live_ak = want;
                    live_show_frame(wf);
                }
                if (++live_af >= live_clip_len(live_clip))
                    live_af = live_clip_len(live_clip);
                break;
            }
            if (tr_t == TR_SAIDA) {
                bgm_outra("bgm_train.raw");               /* BGM_Train */
                // AppType Train / Train_twilight / Train_night: as texturas sao
                // as mesmas, o que muda e a cor. Cada periodo tem sua paleta.
                // Train_Ginga: o ceu e dela mesma, sem a cor do periodo.
                const uint16_t *pt = gx_on ? trip_pal
                                   : (daypart % 3) == 0 ? trip_pal
                                   : (daypart % 3) == 1 ? trip_pal_dusk
                                                        : trip_pal_night;
                memcpy(pal_trip, pt, 256 * 2);
                pal_trip[C_PANEL] = ARGB16(1, 18, 14, 28);
                pal_trip[C_BAR]   = ARGB16(1, 31, 31, 31);
                pal_trip[C_PANELED] = ARGB16(1, 8, 8, 10);
                dmaCopy(kk(pal_trip), BG_PALETTE, 256 * 2);
            }
            if (gx_on) {
                // Train_Ginga: 13 s cheios, sem o clique que pula. O ginga.dat
                // entra na VRAM no primeiro quadro da viagem - por flag, nao
                // pelo quadro exato, que um laco lento pode pular.
                if (!gx_ok) { gx_ok = 1; gx_carrega(); }
                draw_trip_ginga();
                if (tr_t >= TR_SAIDA + TR_VIAGEM) gx_live();
                break;
            }
            draw_trip();
            // clicar pula o resto da viagem, como o cover do jogo
            if (tr_t > TR_SAIDA + 30 && ((k & KEY_TOUCH) || (k & KEY_A)))
                tr_t = TR_SAIDA + TR_VIAGEM;
            if (tr_t >= TR_SAIDA + TR_VIAGEM) end_trip();
            break;

        case ST_LOVE:
            // Relogio pelo vblank, como a viagem: desenhar a cena custa mais
            // que um quadro.
            lv_t = (int)(vbl_count - lv_vbl0);
            if (lv_t <= LV_FADE) love_dim(lv_t * 256 / LV_FADE);
            if (lv_t < LV_SAIDA) {           // ela sai do quarto
                int nk = live_clip_nkeys(live_clip), want = -1, wf = 0;
                for (int i = 0; i < nk; i++) {
                    int tk, fr;
                    live_clip_key(live_clip, i, &tk, &fr);
                    if (tk > live_af) break;
                    want = i; wf = fr;
                }
                if (want >= 0 && want != live_ak) {
                    live_ak = want;
                    live_show_frame(wf);
                    pend_pal = pal_love;     /* o quadro novo ja entra escuro */
                }
                if (++live_af >= live_clip_len(live_clip))
                    live_af = live_clip_len(live_clip);
                break;
            }
            if (lv_t == LV_SAIDA)            // guarda o quarto vazio
                dmaCopy(main_gfx, tr_buf, 256 * 192);
            if (lv_t < LV_A2) break;         // 1,5 s parados, so o escuro

            if (lv_t < LV_A3) {              // os coracoes e o balanco
                int f = lv_t - LV_A2;
                // No Kime sao dois Yusayusa: cada um com o seu par de sons.
                int f1 = f % LV_CENA;
                if (f1 == 0) sfx(SND_SEX_ZUBA);
                if (f1 == LV_CENA / 2) sfx(SND_SEX_PERO);
                lv_cena(f);
                if (lv_kime) lv_od(f < LV_KRAMP ? LV_KPICO * f / LV_KRAMP * f / LV_KRAMP
                                                : LV_KPICO, f);
                break;
            }
            {                                // 1,5 s de rabo: para e clareia
                int g = lv_t - LV_A3;
                // Ela NAO volta aqui. No jogo a cadeira continua vazia ate o
                // post sair no Tweeter - era o anim_tick desta parte que a
                // fazia reaparecer com a tela ainda escura, antes do post. Quem
                // a traz de volta e o anim_randomize do end_love, quando a area
                // de trabalho reaparece atras do Tweeter.
                memcpy(mt_buf, tr_buf, 256 * 192);
                mt_pend = 1;
                // O balanco desta ultima parte tambem saia pelo REG_BG3Y, com a
                // mesma faixa preta. A tela ja esta clareando: nao faz falta.
                love_dim(256 - g * 256 / LV_CALMA);
                if (lv_kime) lv_od(LV_KPICO * (LV_CALMA - g) / LV_CALMA, lv_t);
                if (g >= LV_CALMA) end_love();
            }
            break;

        case ST_GAME: {
            pg_t = (int)(vbl_count - pg_vbl0);
            if (pg_t <= PG_FADE) pg_dim(pg_t * 256 / PG_FADE);

            int nk = live_clip_nkeys(live_clip), want = -1, wf = 0;
            for (int i = 0; i < nk; i++) {
                int tk, fr;
                live_clip_key(live_clip, i, &tk, &fr);
                if (tk > live_af) break;
                want = i; wf = fr;
            }
            if (want >= 0 && want != live_ak) {
                live_ak = want;
                live_show_frame(wf);
            }
            if (++live_af >= live_clip_len(live_clip)) live_af = 0;  /* em laco */

            if (pg_t >= PG_DUR) end_game();
            break;
        }

        case ST_IO:
            // Dia 28: clicar em qualquer atalho da coluna do surto abre a
            // caixa; qualquer um dos dois botoes dela segue - o original nao
            // da saida nenhuma.
            if (io_fase == IOF_D28H && (k & KEY_TOUCH)) {
                touchPosition tp;
                touchRead(&tp);
                if (io_hakdlg) {
                    if (tp.py >= IO_HY && tp.py < IO_HY + IO_HH &&
                        tp.px >= IO_HX && tp.px < IO_HX + IO_HW) {
                        sfx(SND_UI_CONFIRM);
                        // SetBaseAnim("stream_ame_idle_happy_d"): depois do
                        // clique ela volta a sentar QUIETA, e e assim que ela
                        // fica pelo resto do final.
                        // Primeiro o GoCrazy sobe em 1,2 s, ainda com a
                        // campainha; o resto (a mesa torta, o ruido, a agua e
                        // ela quieta) vem depois, no IOF_D28G.
                        som_reset();
                        som_efeito(SOM_CRAZY, 0, 1000, 72, 0);
                        io_hakdlg = 0; io_hakkyo = 0;
                        io_preto = 3;          /* a coluna, a meia-luz */
                        rot_atalhos = 0;
                        io_fase = IOF_D28G; io_vbl = vbl_count;
                        io_desenha();
                    }
                } else if (tp.px < COL_W && tp.py < TASKBAR_Y) {
                    sfx(SND_UI_CLICK);
                    io_hakdlg = 1;
                    io_desenha();
                }
                break;
            }
            // O unico toque que a cena pede: o "OK" do dialogo do dia 27. Os
            // dois botoes fazem a mesma coisa, que e o que o original faz.
            if (io_fase == IOF_DIALOGO && (k & KEY_TOUCH)) {
                sfx(SND_UI_CONFIRM);
                io_fase = IOF_FRASCOS; io_vbl = vbl_count;
                io_ffecha = IO_NFRASCO;
                for (int i = 0; i < IO_NFRASCO; i++) {
                    io_fx[i] = (uint8_t)(rand() % (256 - 34));
                    io_fy[i] = (uint8_t)(14 + rand() % (TASKBAR_Y - 14 - 26));
                    io_fdose[i] = 0;
                }
                io_n = 0; io_prox = 0;
                io_desenha();
                break;
            }
            // o io_tick ja roda na lista de ticks; chamar aqui tambem
            // fazia a cena inteira correr no dobro da velocidade
            break;

        case ST_MV:
            // DelaySkippable: segurar o toque pula, como em todo o resto do
            // jogo - mas so depois de o dedo ter saido da tela uma vez, senao
            // o toque na miniatura que abre o clipe o fecha no mesmo instante.
            if (!(keysHeld() & KEY_TOUCH)) mv_solto = 1;
            if (mv_solto && ((k & KEY_B) || (keysHeld() & KEY_TOUCH))) {
                mv_fim(); break;
            }
            mv_tick();
            break;

        case ST_PILL: {
            if (pl_shake > 0 && --pl_shake >= 0) draw_pill();
            int prox = 0;
            if (k & KEY_Y) prox = 1;
            if (k & KEY_TOUCH) {
                touchPosition tp;
                touchRead(&tp);
                if (tp.py >= PL_BAR_Y && tp.px >= 130 && tp.px < 190) {
                    prox = 1;
                } else if (tp.py >= PL_BAR_Y && tp.px >= 56 && tp.px < 110 && pl_dose) {
                    enter_drug(); break;
                } else if (tp.px < PILL_BW + 12 && tp.py >= PL_SPR_Y &&
                           tp.py < PL_SPR_Y + PILL_BH + 44) {
                    if (pl_dose < pill_slots[pl_sel]) {
                        pl_dose++;
                        pl_shake = 12;
                        sfx(SND_PILL_SHAKE);
                        draw_pill();
                    } else {
                        sfx(SND_UI_ERROR);
                    }
                }
            }
            if (prox) {                      // proximo remedio destravado
                int n = pl_sel;
                for (int i = 1; i <= PILL_N; i++)
                    if (pill_livre((pl_sel + i) % PILL_N)) {
                        n = (pl_sel + i) % PILL_N; break;
                    }
                if (n != pl_sel) {
                    pl_sel = n; pl_dose = 0; pl_shake = 0;
                    sfx(SND_UI_SELECT);
                    draw_pill();
                }
            }
            if ((k & KEY_A) && pl_dose) { enter_drug(); break; }
            if ((k & KEY_B) || toque_fecha(k)) {
                sfx(SND_UI_CANCEL);
                state = ST_DESKTOP; t = 0; dirty = 1;
                dt_pal = pal_bottom;
                anim_set(anim_i);
                dmaCopy(kk(pal_bottom), BG_PALETTE_SUB, 256 * 2);
            }
            break;
        }

        case ST_DRUG: {
            dr_t = (int)(vbl_count - dr_vbl0);
            int fim = dr_od ? DR_ANIM + DR_RAMP
                            + (dr_fx == FX_PSY ? DR_PSY : DR_HOLD) : DR_MOD;

            // troca para o laco de "chapada" quando o shader entra
            if (dr_od && dr_t == DR_ANIM + DR_RAMP) {
                live_set_clip(CLIP_STREAM_AME_DRAG, 1);
                sfx(SND_ZUGYAAN);
            }
            {
                int nk = live_clip_nkeys(live_clip), want = -1, wf = 0;
                for (int i = 0; i < nk; i++) {
                    int tk, fr;
                    live_clip_key(live_clip, i, &tk, &fr);
                    if (tk > live_af) break;
                    want = i; wf = fr;
                }
                if (want >= 0 && want != live_ak) {
                    live_ak = want;
                    live_show_frame(wf);
                }
                // A animacao de tomar o remedio segura o ultimo quadro; o
                // laco de "chapada" repete. Segurar os dois fazia ela parar no
                // quadro em que esta de pe, no meio do surto.
                if (++live_af >= live_clip_len(live_clip)) {
                    if (live_loop) { live_af = 0; live_ak = -1; }
                    else            live_af = live_clip_len(live_clip);
                }
            }

            int g = dr_peso();
            bgm_warp = g;
            if (g) { pend = 0; fx_quadro(g); }
            if (dr_t >= fim) end_drug();
            break;
        }

        case ST_SLEEP: {
            sl_t = (int)(vbl_count - sl_vbl0);
            if (sl_t < SL_SAIDA) {           // ela sai do quarto
                int nk = live_clip_nkeys(live_clip), want = -1, wf = 0;
                for (int i = 0; i < nk; i++) {
                    int tk, fr;
                    live_clip_key(live_clip, i, &tk, &fr);
                    if (tk > live_af) break;
                    want = i; wf = fr;
                }
                if (want >= 0 && want != live_ak) {
                    live_ak = want;
                    live_show_frame(wf);
                }
                if (++live_af >= live_clip_len(live_clip))
                    live_af = live_clip_len(live_clip);
                break;
            }
            {
                int f = sl_t - SL_SAIDA;
                int g = f < SL_CORT ? 255 * f / SL_CORT
                      : f < SL_CORT + SL_FUNDO ? 255
                      : 255 - 255 * (f - SL_CORT - SL_FUNDO) / SL_CORT;
                if (g < 0) g = 0;
                sl_cortina(g);
                if (f >= SL_CORT * 2 + SL_FUNDO) end_sleep();
            }
            break;
        }

        case ST_NET: {
            int ant = nt_sel;
            if (k & (KEY_LEFT | KEY_L))  { if (nt_sel > 0) nt_sel--; }
            if (k & (KEY_RIGHT | KEY_R)) { if (nt_sel < N_NET - 1) nt_sel++; }
            int vai = (k & KEY_A) != 0;
            if (k & KEY_TOUCH) {
                touchPosition tp;
                touchRead(&tp);
                if (tp.py >= 178) {
                    if (tp.px < 60) vai = 1;
                } else if (tp.py >= NT_ICO_Y - 5 &&
                           tp.py < NT_ICO_Y + HANG_SZ + 6) {
                    int c = (tp.px - 8) / 48;
                    if (c >= 0 && c < N_NET) {
                        if (c == nt_sel) vai = 1;
                        else nt_sel = c;
                    }
                }
            }
            if (vai) {
                // Tres opcoes abrem um app antes de rodar a acao; as outras
                // duas vao direto para a cena.
                if (nt_sel == 2)      enter_netapp(NA_EGO);
                else if (nt_sel == 3) enter_netapp(NA_ST);
                else if (nt_sel == 4) enter_netapp(NA_DIN);
                else                  enter_netrun();
                break;
            }
            if (nt_sel != ant) { sfx(SND_UI_SELECT); draw_net(); }
            if ((k & KEY_B) || toque_fecha(k)) {
                sfx(SND_UI_CANCEL);
                state = ST_DESKTOP; t = 0; dirty = 1;
                dt_pal = pal_bottom;
                anim_set(anim_i);
                dmaCopy(kk(pal_bottom), BG_PALETTE_SUB, 256 * 2);
            }
            break;
        }

        case ST_NETAPP: {
            if (ym_on && fim_dlg) {
                // Com a cartela no ar o forum para: so o OK responde.
                if (k & KEY_TOUCH) {
                    touchPosition tp;
                    touchRead(&tp);
                    if (tp.px >= FDLG_BX && tp.px < FDLG_BX + FDLG_BW &&
                        tp.py >= FDLG_BY && tp.py < FDLG_BY + 16) {
                        sfx(SND_UI_CONFIRM);
                        ym_on = 0; fim_dlg = 0;
                        st_duplo = 0; st_tab = 0; st_ntab = ST_POSTS;
                        st_titulo = "Let's talk about KAngel";
                        enter_gameover(FIM_YAMI);
                    }
                }
                break;
            }
            // Ela fica no computador enquanto a janela esta aberta.
            if (na_modo != NA_DIN && !ym_on) {
                int nk = live_clip_nkeys(live_clip), want = -1, wf = 0;
                for (int i = 0; i < nk; i++) {
                    int tk, fr;
                    live_clip_key(live_clip, i, &tk, &fr);
                    if (tk > live_af) break;
                    want = i; wf = fr;
                }
                if (want >= 0 && want != live_ak) { live_ak = want; live_show_frame(wf); }
                if (++live_af >= live_clip_len(live_clip)) live_af = 0;
            }
            if (na_desliza > 0) { na_desliza--; draw_netapp(); break; }
            // Depois de postar a lista desce sozinha ate a resposta dela, devagar
            // o bastante para dar para ler o que passa.
            if (st_alvo >= 0) {
                if (st_scroll < st_alvo) {
                    st_scroll += 1 + (st_alvo - st_scroll) / 40;
                    if (st_scroll >= st_alvo) { st_scroll = st_alvo; st_alvo = -1; }
                    draw_netapp();
                } else {
                    st_alvo = -1;
                }
                break;
            }
            // A busca demora um pouco na lupa e depois traz um resultado por vez.
            if (na_modo == NA_EGO) {
                int f = (int)(vbl_count - na_vbl0);
                if (na_n == 0) { draw_netapp(); }        /* a lupa balanca */
                if (f >= NA_LUPA) {
                    int quer = 1 + (f - NA_LUPA) / NA_PASSO;
                    if (quer > EGO_MOSTRA) quer = EGO_MOSTRA;
                    if (quer > na_n) {
                        na_n = quer;
                        sfx(SND_UI_SELECT);
                        draw_netapp();
                    }
                }
                if (na_n < EGO_MOSTRA) break;
            }
            // Arrastar o dedo rola a thread.
            if (na_modo == NA_ST && (keysHeld() & KEY_TOUCH)) {
                touchPosition tp;
                touchRead(&tp);
                if (tp.py > ST_TOPO && tp.py < ST_FIM) {
                    if (st_drag >= 0 && tp.py != st_drag) {
                        int lim = st_alt - st_vis();
                        if (lim < 0) lim = 0;
                        st_scroll += st_drag - tp.py;
                        if (st_scroll < 0) st_scroll = 0;
                        if (st_scroll > lim) st_scroll = lim;
                        draw_netapp();
                    }
                    st_drag = tp.py;
                } else {
                    st_drag = -1;
                }
            } else {
                st_drag = -1;
            }
            if (na_modo == NA_ST && (k & (KEY_UP | KEY_DOWN))) {
                int lim = st_alt - st_vis();
                if (lim < 0) lim = 0;
                st_scroll += (k & KEY_UP) ? -16 : 16;
                if (st_scroll < 0) st_scroll = 0;
                if (st_scroll > lim) st_scroll = lim;
                draw_netapp();
            }
            if (k & KEY_TOUCH) {
                touchPosition tp;
                touchRead(&tp);
                if (na_modo == NA_DIN && tp.py >= 148 && tp.py < 170 && !na_match) {
                    if (tp.px >= 22 && tp.px < 106) {          /* Nope */
                        na_ant = na_din;
                        na_din = (na_din + 1) % N_DIN;
                        na_desliza = NA_DESL;
                        sfx(SND_UI_CANCEL);
                        draw_netapp();
                        break;
                    }
                    if (tp.px >= 150 && tp.px < 234) {         /* Like */
                        na_match = 1;
                        na_vbl0 = vbl_count;
                        sfx(SND_STATUS_UP);
                        draw_netapp();
                        break;
                    }
                } else if (tp.py >= 172 && na_modo != NA_ST) {
                    // No /st/ o dedo e so para rolar: sem rodape, um toque
                    // embaixo publicaria ou fecharia sem querer no meio do
                    // arrasto. La quem posta e o A e quem sai e o B.
                    if (na_modo != NA_DIN) { enter_netrun(); break; }
                }
            }
            if (na_match && (int)(vbl_count - na_vbl0) > 90) { enter_netrun(); break; }
            if (ym_on) break;   /* nem postar nem sair: o A e o B ficam mudos */
            if (k & KEY_A) {
                if (na_modo == NA_ST && na_n == ST_POSTS) {
                    na_n = ST_POSTS + 1;
                    st_alt = st_desenha(1);
                    // Para no post dela: assim da para ler o "Hey, shitposters"
                    // e o comeco da arte, em vez de cair no fim, onde so ha risco.
                    st_alvo = st_jien_y;
                    int lim = st_alt - st_vis();
                    if (st_alvo > lim) st_alvo = lim;
                    if (st_alvo < 0) st_alvo = 0;
                    sfx(SND_STATUS_UP);
                    draw_netapp();
                    break;
                }
                if (na_modo == NA_DIN && !na_match) {
                    na_match = 1;
                    na_vbl0 = vbl_count;
                    sfx(SND_STATUS_UP);
                    draw_netapp();
                    break;
                }
                enter_netrun();
                break;
            }
            // Fechar a janela TERMINA a acao: no jogo o comando ja foi escolhido
            // quando a janela abre, nao ha como desistir no meio. Antes o B saia
            // sem aplicar nada, e por isso o /st/ nao passava tempo nem rendia
            // ficha.
            if ((k & KEY_B) || toque_fecha(k)) { enter_netrun(); break; }
            break;
        }

        case ST_NETRUN: {
            nr_t = (int)(vbl_count - nr_vbl0);
            if (nr_escuro && nr_t <= NR_DIM) nr_dim(nr_t * 256 / NR_DIM);
            {
                int nk = live_clip_nkeys(live_clip), want = -1, wf = 0;
                for (int i = 0; i < nk; i++) {
                    int tk, fr;
                    live_clip_key(live_clip, i, &tk, &fr);
                    if (tk > live_af) break;
                    want = i; wf = fr;
                }
                if (want >= 0 && want != live_ak) {
                    live_ak = want;
                    live_show_frame(wf);
                }
                // No Dinder o clipe e o dela SAINDO: em laco ela saia tres
                // vezes seguidas. Aqui ele para no ultimo quadro.
                if (++live_af >= live_clip_len(live_clip))
                    live_af = nr_cortina ? live_clip_len(live_clip) : 0;
            }
            if (nr_cortina && nr_t >= nr_dur) {
                // Dinder: ela sai e a cortina fecha, como no dormir
                int f = nr_t - nr_dur;
                if (f == 0) sfx(SND_ZUGYAAN);
                int g = f < NR_CORT ? 255 * f / NR_CORT
                      : f < NR_CORT + 66 ? 255
                      : 255 - 255 * (f - NR_CORT - 66) / NR_CORT;
                if (g < 0) g = 0;
                sl_cortina(g);
                if (f >= NR_CORT * 2 + 66) end_netrun();
                break;
            }
            if (nr_t >= nr_dur) end_netrun();
            break;
        }

        case ST_LOGINWIN: {
            if (k & KEY_B) {          // da para voltar e reler a senha no JINE
                sfx(SND_UI_CANCEL);
                state = ST_DESKTOP; t = 0; dirty = 1;
                dmaCopy(kk(pal_bottom), BG_PALETTE_SUB, 256 * 2);
                break;
            }
            if (k & KEY_TOUCH) {
                touchPosition tp;
                touchRead(&tp);
                int bx = (256 - LG_BTN_W) / 2;
                if (tp.py >= LG_BTN_Y && tp.py < LG_BTN_Y + LG_BTN_H &&
                    tp.px >= bx && tp.px < bx + LG_BTN_W) {
                    if (lg_certo()) {
                        sfx(SND_UI_CONFIRM);
                        rot_ok = 1;               // a fila do roteiro segue
                        rot_logado = 1;
                        jn_topo = 0;              // a conversa volta para baixo
                        anim_set(anim_i);         // e a webcam para cima
                        bgm_desktop();            // e so agora a musica entra
                        state = ST_DESKTOP; t = 0; dirty = 1;
                        dmaCopy(kk(pal_bottom), BG_PALETTE_SUB, 256 * 2);
                    } else {
                        sfx(SND_UI_CANCEL);       // sem "!", nao resolve nada
                    }
                    break;
                }
                char c = lg_tecla(tp.px, tp.py);
                if (c == '<') {
                    if (lg_n) { lg_buf[--lg_n] = 0; sfx(SND_UI_CLICK); }
                } else if (c && lg_n < LG_MAX) {
                    lg_buf[lg_n++] = c; lg_buf[lg_n] = 0;
                    sfx(SND_UI_CLICK);
                }
                dirty = 1;
            }
            if ((t % 20) == 0) dirty = 1;         // o cursor pisca
            if (dirty) { draw_loginwin(); dirty = 0; }
            break;
        }

        case ST_FIMJINE: {
            // stream_ame_out_a: ela se levanta e sai. Passada a animacao, a
            // janela de prosseguir aparece na tela de baixo.
            int nk = live_clip_nkeys(live_clip), want = -1, wf = 0;
            for (int i = 0; i < nk; i++) {
                int tk, fr;
                live_clip_key(live_clip, i, &tk, &fr);
                if (tk > live_af) break;
                want = i; wf = fr;
            }
            if (want >= 0 && want != live_ak) { live_ak = want; live_show_frame(wf); }
            if (++live_af >= live_clip_len(live_clip))
                live_af = live_clip_len(live_clip);
            if (t == IG_SAIDA) {
                // A tela escureceu quando ela saiu e CONTINUA escura. Quem
                // acende as cores da janela e o proprio draw_fim_dlg, nos
                // indices que so ela usa.
                dt_pal = pal_dim;
                fim_dlg = 1;
                draw_fim_dlg(sub_gfx);
            }
            if (fim_dlg && (k & KEY_TOUCH)) {
                touchPosition tp;
                touchRead(&tp);
                if (tp.px >= FDLG_BX && tp.px < FDLG_BX + FDLG_BW &&
                    tp.py >= FDLG_BY && tp.py < FDLG_BY + 16) {
                    sfx(SND_UI_CONFIRM);
                    fim_dlg = 0;
                    enter_gameover(FIM_JINE);
                }
            }
            break;
        }

        case ST_FIMNEEDY:
            break;              /* quem conduz e o nd_tick; nada responde */

        case ST_GAMEOVER:
            // Um toque em qualquer lugar e o jogo volta para a BIOS, como no
            // "Press Anywhere to Proceed" do original.
            if (om_espera > 0) {          /* o silencio antes das pastas */
                if (--om_espera == 0) om_comeca();
                break;
            }
            if (k & (KEY_A | KEY_TOUCH)) {
                // Blazing Hell: o unico que NAO termina. O EndingManager do
                // original abre a excecao aqui - nem chega a pre-carregar a
                // volta ao titulo - e o clique devolve o jogador a partida.
                if (bz_on) { sfx(SND_UI_CONFIRM); bz_volta(); break; }
                // OnAnykeyAsync: AudioManager.StopAll e UniTask.Delay(1400)
                bgm_stop();
                om_espera = 84;
            }
            break;

        case ST_URA:
            ura_toque(k);
            break;

        case ST_SURTO:
            sr_surto_quadro();
            break;

        case ST_IDEON:
            id_input(k);
            break;

        case ST_SMJAN:
            sm_janela_input(k);
            break;

        case ST_NETSHUT:
            ns_input(k);
            break;

        case ST_MEGATEN:
            break;                        /* o mg_tick desenha tudo */
        case ST_DIARIO:
            dr_input(k);
            break;
        case ST_OMAKE:
            om_input(k);
            if (state == ST_OMAKE) om_tick();
            break;
        case ST_ADIEU:
            ad_input(k);
            break;

        case ST_GRAND:
            // A janela e Uncloseable: so o OK do osimai responde.
            if (((dy_on && dy_fase == 4) || (gx_on && gx_fase == 2)) &&
                fim_dlg && (k & KEY_TOUCH)) {
                touchPosition tp;
                touchRead(&tp);
                if (tp.px >= FDLG_BX && tp.px < FDLG_BX + FDLG_BW &&
                    tp.py >= FDLG_BY && tp.py < FDLG_BY + 16) {
                    int qual = gx_on ? FIM_GINGA : FIM_GRAND;
                    sfx(SND_UI_CONFIRM);
                    // a faixa da legenda, que o end_live apagaria
                    clear_b(band_gfx, 0);
                    bgHide(2);
                    dy_on = gx_on = 0; fim_dlg = 0;
                    enter_gameover(qual);
                }
            }
            break;

        case ST_NGFIM:
            // Nerdy Girl Overload, do fim dos anos em diante: quem desenha e o
            // ng_tick, e a tela so responde ao OK da cartela.
            if (fim_dlg && (k & KEY_TOUCH)) {
                touchPosition tp;
                touchRead(&tp);
                if (tp.px >= FDLG_BX && tp.px < FDLG_BX + FDLG_BW &&
                    tp.py >= FDLG_BY && tp.py < FDLG_BY + 16) {
                    sfx(SND_UI_CONFIRM);
                    ng_on = 0; fim_dlg = 0; jn_duplo = 0;
                    bleed = 0; ng_cs = -1; ng_fever = 0;
                    enter_gameover(FIM_YARISUTE);
                }
            }
            break;

        case ST_EPI:
            if (k & (KEY_A | KEY_B | KEY_TOUCH)) {
                sfx(SND_UI_CONFIRM);
                epi_pend = -1;
                state = ST_DESKTOP; t = 0; dirty = 1;
                dt_pal = pal_bottom;
                anim_set(anim_i);
                dmaCopy(kk(pal_bottom), BG_PALETTE_SUB, 256 * 2);
            }
            break;

        case ST_PICK: {
            int ant = pk_sel;
            if (k & KEY_UP)    { if (pk_sel % PK_ROWS) pk_sel--; }
            if (k & KEY_DOWN)  { if (pk_sel % PK_ROWS < PK_ROWS - 1) pk_sel++; }
            if (k & KEY_LEFT)  { if (pk_sel >= PK_ROWS) pk_sel -= PK_ROWS; }
            if (k & KEY_RIGHT) { if (pk_sel < N_TOPIC - PK_ROWS) pk_sel += PK_ROWS; }
            // DEBUG: R BAIXA o nivel da ficha marcada e da a volta
            // (5 -> 4 -> 3 -> 2 -> 1 -> 5); L sobe. O chip_used vai junto,
            // senao o pk_usada marcaria a ficha como ja transmitida e ela nao
            // deixaria entrar. E o que permite testar a Conspiracy Theories 3
            // ou 4 sem jogar ate elas.
            if (k & KEY_R) {
                int lv = chip_lv[pk_sel];
                chip_lv[pk_sel] = (uint8_t)(lv <= 1 ? N_LEVEL : lv - 1);
                chip_used[pk_sel] = (uint8_t)(chip_lv[pk_sel] - 1);
            }
            if (k & KEY_L) {
                int lv = chip_lv[pk_sel];
                chip_lv[pk_sel] = (uint8_t)(lv >= N_LEVEL ? 1 : lv + 1);
                chip_used[pk_sel] = (uint8_t)(chip_lv[pk_sel] - 1);
            }
            int vai = (k & KEY_A) != 0;
            if (k & KEY_TOUCH) {
                touchPosition tp;
                touchRead(&tp);
                int col = tp.px >= PK_X0 + PK_DX, r = (tp.py - PK_Y0) / PK_DY;
                if (r >= 0 && r < PK_ROWS) {
                    int alvo = col * PK_ROWS + r;
                    if (alvo == pk_sel) vai = 1;
                    else pk_sel = alvo;
                }
            }
            if (vai) {
                if (!pk_pode(pk_sel)) {      /* ??? ou ja transmitida hoje */
                    sfx(SND_UI_CANCEL);
                    break;
                }
                live_sel = pk_live(pk_sel);
                // A partir daqui a tela de baixo volta a ser uma janela do
                // sistema: sem trocar a paleta ela herdava as cores das
                // molduras das fichas.
                dt_pal = pal_bottom;
                dmaCopy(kk(pal_bottom), BG_PALETTE_SUB, 256 * 2);
                // Live.SetScenario: o roteiro do Day 0 so entra no primeiro
                // dia da primeira volta, com a ficha que o jogador escolheu.
                // Nos outros dias vale o roteiro da propria ficha.
                scr_live = (day == 1 && primeira_live) ? 0 : live_sel;
                sfx(SND_UI_CONFIRM);
                preview = -1;
                // StartHaishin: com o Sexy Stream no nivel 5 o jogo enfileira o
                // Ending_Av e da um return - a live nem comeca.
                if (live_topic[live_sel] == 6 && live_level[live_sel] == 5) {
                    av_comeca();
                    break;
                }
                // E o gemeo: Yamihaishin nivel 5, a Breakdown Stream 5. Aqui a
                // live acontece - mas depois dos seis posts, e nao agora.
                if (live_topic[live_sel] == 9 && live_level[live_sel] == 5) {
                    ym_comeca();
                    break;
                }
                enter_bank();
                break;
            }
            if (pk_sel != ant || (k & (KEY_L | KEY_R))) {
                sfx(SND_UI_SELECT); draw_pick(); draw_pick_top();
            }
            if ((k & KEY_B) || toque_fecha(k)) {
                sfx(SND_UI_CANCEL);
                state = ST_DESKTOP; t = 0; dirty = 1;
                dt_pal = pal_bottom;
                anim_set(anim_i);
                dmaCopy(kk(pal_bottom), BG_PALETTE_SUB, 256 * 2);
            }
            break;
        }

        case ST_CUDDLE:
            anim_tick();
            if (pet_flash > 0 && --pet_flash == 0) draw_cuddle_side();
            if (k & KEY_TOUCH) {
                touchPosition tp;
                touchRead(&tp);
                if (tp.px >= HEAD_X0 && tp.px < HEAD_X1 &&
                    tp.py >= HEAD_Y0 && tp.py < HEAD_Y1) {
                    sfx(pet_n & 1 ? SND_NADENADE2 : SND_NADENADE);
                    if (pet_n == 0) anim_set(1);           /* o idle feliz */
                    pet_n++;
                    pet_flash = 6;
                    draw_cuddle_side();
                    if (pet_n >= (ev2_nade ? 3 : PET_GOAL)) {
                        lcdSwap();
                        pet_swap = 0;
                        // NadeNade: tres carinhos e a conversa segue
                        if (ev2_nade) { ev2_nade = 0; ev2_t = 0; sfx(SND_NADENADE2); }
                        else {
                            // CommandManager: o amor escolhe qual (antes da acao)
                            int l = affection;
                            run_action(1);
                            tw_out = l < 40  ? tw_grupo(TWP_AME_TALK, TWP_AME_TALK_N)
                                   : l >= 80 ? tw_grupo(TWP_AME_KIZU, TWP_AME_KIZU_N)
                                             : tw_grupo(TWP_AME_ICHA, TWP_AME_ICHA_N);
                        }
                        state = ST_DESKTOP; t = 0; dirty = 1;
                        dmaCopy(kk(pal_bottom), BG_PALETTE_SUB, 256 * 2);
                        if (tw_out) enter_tweet();   /* o post do carinho */
                    }
                }
            }
            if ((k & KEY_B) && !ev2_nade) {     /* o NadeNade nao deixa fechar */
                if (pet_swap) { lcdSwap(); pet_swap = 0; }
                state = ST_DESKTOP; t = 0; dirty = 1;
                dmaCopy(kk(pal_bottom), BG_PALETTE_SUB, 256 * 2);
            }
            break;

        case ST_DESKTOP:
            // Enquanto as janelas do e-mail estao subindo, a tela de baixo esta
            // escura e nao responde: a cena e para ser assistida.
            if (mail_fase) break;
            if (sx_tick()) {                /* o secret.txt caindo de uma tela na outra */
                if (dirty) { draw_desktop(); dirty = 0; }
                break;
            }
            if (sm_desk(k)) break;          /* o menu Start */
            if (dr_toque(k)) break;         /* o secret.txt e o Diary */
            if (k & KEY_X) { cf_nade(); break; }   /* App_Webcam.Nade */
            // DEBUG (tirar no fim): Y (fora do roteiro) puxa uma conversa ev2_ de teste.
            if (MG_TESTE && (k & KEY_Y)) { mg_comeca(); break; }
#define DR_TESTE 0   /* 1: o Y libera os diarios (so teste) */
            if (DR_TESTE && (k & KEY_Y)) { dr_psy = 4; dr_amor = 2; dirty = 1; break; }
#define POSE_TESTE 0   /* 1: o Y passa pelas poses 12..38 (so teste) */
            if (POSE_TESTE && (k & KEY_Y)) {
                static int pz = 0;
                anim_base_i = 12 + (pz++ % 27);
                anim_forca(anim_base_i);
                break;
            }
#define LL_TESTE 0   /* 1: o Y abre a carta do trauma (so teste) */
            if (LL_TESTE && (k & KEY_Y)) { ll_pend = 1; break; }
            if ((k & KEY_Y) && !rot_on && !ev2_on && !ev_on) {
                // 200+ = o evento velho (eventos[]) de indice -200: 201 e o
                // Event_Hairstyle
                static const uint8_t DBG_EV2[] = { 47, 201, 40, 36, 7, 2, 38, 31, 5, 45, 4 };
                static int dbg_ev2 = 0;
                int d = DBG_EV2[dbg_ev2++ % sizeof DBG_EV2];
                if (d >= 200) {
                    ev_i = d - 200;
                    ev_on = 1; ev_f = 0; ev_t = 0; ev_opc = -1; ev_pend = -1;
                } else ev2_comeca(d);
                break;
            }
            // As teclas de debug so valem com a partida solta. Elas sao testadas
            // antes de tudo aqui, e o painel do Ending_Lust pede as setas para
            // escolher - a ESQUERDA caia na cena do Needy e trocava de final no
            // meio do outro.
            if (fim_atual < 0 && fim_pend < 0 && !lu_on) {
            // DEBUG: ESQUERDA dispara a cena do Ending_Needy, com o quiz.
            if (k & KEY_LEFT) { ky_comeca(); break; }
            // DEBUG: DIREITA dispara o Ending_Ntr, o Cucked.
            if (k & KEY_RIGHT) { nt_comeca(); break; }
            // DEBUG: CIMA pula para o dia 30, que e onde o Catastrophe mora.
            if (k & KEY_UP) { day = 30; bd_comeca(); break; }
            // DEBUG: BAIXO zera a escuridao e anoitece, para o final Healthy.
            if (k & KEY_DOWN) {
                darkness = 0; daypart = 1; time_pend = 1;
                go_avancar();
                break;
            }
            // DEBUG: R poe o contador de ignoradas a um do limite e chama o
            // mesmo ig_conta do jogo, para o final Flatline.
            if (k & KEY_R) {
                ig_n = IG_LIMITE - 1;
                if (n_toast == 0) { toast_chip[0] = 0; toast_txt[0] = "..."; n_toast = 1; }
                ig_conta();
                break;
            }
            // DEBUG: L enche a afeicao e anoitece, que e o caminho real do
            // final da overdose de amor.
            if (k & KEY_L) {
                affection = 120; daypart = 1; time_pend = 1;
                go_avancar();
                break;
            }
            // DEBUG: X dispara o e-mail do aluguel sem ter de chegar ao Dia 3.
            if (k & KEY_X) {
                rot_on = 1; rot_i = ROT_DIA3; rot_t = -1;
            }
            // DEBUG: Y dispara a revelacao dos atalhos sem ter de jogar o
            // Dia 1 inteiro para chegar nela.
            if ((k & KEY_Y) && rot_on) {
                rot_atalhos = (1 << N_APPS) - 1;
                rev_pend = 1; rev_n = 0; rev_t = 0;
            }
            }   /* fim das teclas de debug */
            // Nada responde enquanto os icones entram - mas o desenho tem de
            // continuar, senao a tela congela e a animacao inteira aparece de
            // uma vez so no fim.
            if (rev_on) { draw_desktop(); break; }
            if (sr_on) {
                // SetShortcutState(false): so a janela do corte e, depois da
                // acao, o botao do tempo respondem.
                if (dirty) { draw_desktop(); dirty = 0; }
                anim_tick();              /* a webcam segue viva */
                if (!(k & KEY_TOUCH)) break;
                touchPosition tp;
                touchRead(&tp);
                if (sr_fase == SRA_PULSO && sr_n < SR_NCUT &&
                    tp.px >= SR_BOTAO_X - 4 && tp.px < SR_BOTAO_X + 44 &&
                    tp.py >= SR_BOTAO_Y - 4 && tp.py < SR_BOTAO_Y + 19) {
                    int topo = IO_WY + 20, base = IO_WY + IO_WH - 12;
                    sr_cut_y[sr_n++] = (uint8_t)(topo + ((base - topo) * sr_barra) / 255);
                    sfx(SND_ZUBASI);
                    if (sr_n >= SR_NCUT) { sr_fase = SRA_ACAO; sr_vbl = vbl_count; }
                    dirty = 1;
                } else if (sr_fase == SR_NOITE && tm_t >= 0) {
                    tm_rush();
                } else if (sr_fase == SR_NOITE && time_pend > 0 && tm_t < 0 &&
                           tp.px >= GO_X && tp.px < GO_X + GO_W &&
                           tp.py >= go_y() && tp.py < go_y() + GO_H) {
                    sr_on = 0;
                    go_avancar();
                }
                break;
            }
            if (lu_on) {
                // A janela e "Uncloseable": so a opcao unica e o OK respondem.
                if (dirty) { draw_desktop(); dirty = 0; }
                if (fim_dlg) {
                    if (k & KEY_TOUCH) {
                        touchPosition tp;
                        touchRead(&tp);
                        if (tp.px >= FDLG_BX && tp.px < FDLG_BX + FDLG_BW &&
                            tp.py >= FDLG_BY && tp.py < FDLG_BY + 16) {
                            sfx(SND_UI_CONFIRM);
                            lu_on = 0; fim_dlg = 0;
                            enter_gameover(FIM_LUST);
                        }
                    }
                    break;
                }
                if (lu_fase == LU_JANELA) {
                    if (k & KEY_A) { lu_escolhe(); break; }
                    if (k & KEY_TOUCH) {
                        touchPosition tp;
                        touchRead(&tp);
                        if (tp.px >= PV_X) { lu_escolhe(); break; }
                    }
                }
                break;
            }
            if (k & KEY_TOUCH) {
                touchPosition tp;
                touchRead(&tp);
                if (tip_qual >= 0) {          // balao aberto: o toque fecha
                    tip_qual = -1;
                    dirty = 1;
                    break;
                }
                if (tm_t >= 0) { tm_rush(); break; }   /* apressa a contagem */
                if (time_pend > 0 && tm_t < 0 && preview < 0 && !rot_on &&
                    tp.px >= GO_X && tp.px < GO_X + GO_W &&
                    tp.py >= go_y() && tp.py < go_y() + GO_H) {
                    go_avancar();
                    break;
                }
                // as barras do Task Manager explicam o que sao
                if (preview < 0 && tm_t < 0 && tp.px >= TM_X && tp.py < 112) {
                    static const uint8_t TIP_STAT[N_STATS] = {
                        TIP_FOLLOWER, TIP_STRESS, TIP_LOVE, TIP_YAMI };
                    for (int i = 0; i < N_STATS; i++)
                        if (tp.py >= stat_rows[i].y - 8 &&
                            tp.py < stat_rows[i].y + 14) {
                            tip_qual = TIP_STAT[i];
                            tip_rosto = 0;
                            tip_y = 118;
                            tip_x = TM_X + 20;
                            sfx(SND_UI_CLICK);
                            dirty = 1;
                            break;
                        }
                    if (tip_qual >= 0) break;
                }
                // icone de mensagem na taskbar, ou qualquer notificacao
                if (tp.py >= TASKBAR_Y && tp.px >= 76 && tp.px < 96) {
                    enter_tweet();         // o passarinho da taskbar
                    break;
                }
                if ((tp.py >= TASKBAR_Y && tp.px >= 62 && tp.px < 78) ||
                    (n_toast && tp.px >= 120 && tp.py >= TASKBAR_Y - 14 - n_toast * 14
                     && tp.py < TASKBAR_Y)) {
                    n_toast = 0;
                    // Ate logar, a conversa mora na tela de cima: a senha esta
                    // nela e o jogador precisa continuar lendo enquanto digita
                    // embaixo. Vale desde o primeiro recado - amarrar isso a
                    // fase de login deixava a primeira notificacao abrindo o
                    // JINE embaixo, porque o atalho ainda nem tinha aparecido.
                    if (rot_on && !rot_logado) {
                        jn_topo = 1;
                        jn_pal_load();
                        draw_jine();
                        dirty = 1;      /* embaixo segue a area de trabalho */
                        break;
                    }
                    state = ST_JINE; t = 0;
                    // Era uma copia a mao do jn_pal_load - e a copia esquecia o
                    // C_OPCV e o C_OPCB, que no jine_pal sao ZERO. Resultado: a
                    // resposta do jogador saia num balao PRETO toda vez que a
                    // conversa fosse aberta pelo atalho, e continuava preta ate
                    // alguma cena chamar o jn_pal_load de verdade.
                    jn_pal_load();
                    dmaCopy(kk(pal_jn), BG_PALETTE_SUB, 256 * 2);
                    draw_jine();
                    break;
                }
                if (preview == 2 && tp.px >= PV_X) {
                    int r = sl_hit(tp.px, tp.py);
                    if (r >= 0 && r != sl_sel) {
                        sl_sel = r; sfx(SND_UI_SELECT); dirty = 1;
                    } else {
                        enter_sleep();
                    }
                    break;
                }
                if (preview == 1 && tp.px >= PV_X) {
                    // No Hang Out o painel e um menu: o primeiro toque marca o
                    // botao, o segundo (nele ou no resto do painel) confirma.
                    int r = hg_hit(tp.px, tp.py);
                    if (r >= 0 && r != hg_sel) {
                        hg_sel = r; sfx(SND_UI_SELECT); dirty = 1;
                    } else {
                        hang_go();
                    }
                    break;
                }
                if (preview >= 0 && tp.px >= PV_X) {   // tocar no painel confirma
                    int p = preview;
                    preview = -1;
                    dirty = 1;
                    ig_conta();   // a acao comeca: havia recado dela sem ler?
                    if (p == 0) { enter_pick(); break; }      /* Stream */
                    if (p == 3) { enter_pill(); break; }     /* Medication */
                    if (p == 4) { enter_net(); break; }      /* Internet */
                    if (p == 5) { enter_map(); break; }      /* Go Out */
                    run_action(p);
                } else if (time_pend == 0) {   /* preso ate passar o tempo */
                    for (int i = 0; i < N_APPS; i++) {
                        const app_slot_t *sl = &app_slots[i];
                        // durante o roteiro so respondem os que ele liberou
                        if (!(rot_atalhos & (1 << i))) continue;
                        if (tp.px >= sl->x && tp.px < sl->x + sl->w &&
                            tp.py >= sl->y && tp.py < sl->y + sl->h) {
                            // Os atalhos que abrem uma tela propria nao tem
                            // painel de previa: ela so repetia, num espaco
                            // menor, o que a tela seguinte ja mostra.
                            if (i == 3) { ig_conta(); enter_pill(); break; }
                            if (i == 4) { ig_conta(); enter_net();  break; }
                            if (i == 5) { ig_conta(); enter_map();  break; }
                            if (i == 0) {
                                // na fase de login o atalho e outra coisa
                                if (rot_atalhos == 0x01) { enter_loginwin(); break; }
                                if (pode_stream()) { enter_pick(); }
                                else {
                                    tip_qual = TIP_COLLECT;
                                    tip_rosto = 1;
                                    tip_y = sl->y + sl->h + 2;
                                    tip_x = sl->x + sl->w / 2;
                                    sfx(SND_UI_CANCEL);
                                    dirty = 1;
                                }
                                break;
                            }
                            if (preview != i) { sfx(SND_UI_CLICK); preview = i;
                                                if (i == 1) hg_sel = 0;
                                                if (i == 2) sl_reset();
                                                slide = 0; dirty = 1; }
                            break;
                        }
                    }
                }
            }
            if (preview >= 0) {
                if (slide < PV_SLIDE) { slide++; dirty = 1; }
                if (preview == 2 && (k & (KEY_LEFT | KEY_RIGHT))) {
                    int ant = sl_sel, d = (k & KEY_LEFT) ? -1 : 1;
                    for (int i = sl_sel + d; i >= 0 && i < N_SL; i += d)
                        if (sl_livre(i)) { sl_sel = i; break; }
                    if (sl_sel != ant) { sfx(SND_UI_SELECT); dirty = 1; }
                }
                if (preview == 1 && (k & (KEY_LEFT | KEY_RIGHT))) {
                    int ant = hg_sel;
                    if ((k & KEY_LEFT)  && hg_sel > 0) hg_sel--;
                    if ((k & KEY_RIGHT) && hg_sel < N_HG - 1) hg_sel++;
                    if (hg_sel != ant) { sfx(SND_UI_SELECT); dirty = 1; }
                }
                if (k & KEY_A) {
                    int p = preview;
                    ig_conta();   // a acao comeca: havia recado dela sem ler?
                    if (p == 1) { hang_go(); break; }        /* Hang Out */
                    preview = -1; dirty = 1;
                    if (p == 2) { enter_sleep(); break; }    /* Sleep */
                    if (p == 3) { enter_pill(); break; }     /* Medication */
                    if (p == 4) { enter_net(); break; }      /* Internet */
                    if (p == 5) { enter_map(); break; }      /* Go Out */
                    if (p == 0) { enter_pick(); break; }      /* Stream */
                    run_action(p);
                }
                if (k & KEY_B) { sfx(SND_UI_CANCEL); preview = -1; dirty = 1; }
            }
            if ((k & KEY_B) && preview < 0) {   // afagar: App_Webcam.Nade -> happy()
                sfx(SND_NADENADE);
                anim_set(1);              /* o idle feliz */
                pet = 300;
            }
            if (pet > 0 && --pet == 0) anim_set(0);
            // O av_on tambem: o Fallen Angel roda a saida dela AQUI, na area
            // de trabalho, e o idle da webcam desenhava por cima dos quadros do
            // clipe todo quadro - as duas animacoes brigando pela mesma tela.
            // Os outros finais escapavam disso por fazerem a saida dentro do
            // JINE, que ja exclui o anim_tick.
            // Com a webcam maximizada quem desenha a tela de cima e o
            // bz_tela: o anim_tick escreve os retalhos DIRETO nela e o quadro
            // ampliado durava um frame.
            if (!jn_topo && !mail_fase && !ov_on && !av_on && !bz_zoom &&
                !rb_on)
                anim_tick();
            if (rb_on) {
                // Rainbow Girl: a mesa nao responde a mais nada; so os botoes
                // das tres paradas de escolha.
                if (rb_esc >= 0 && (k & KEY_TOUCH)) {
                    touchPosition tp;
                    touchRead(&tp);
                    int n = (rb_esc == 2) ? 2 : 1;
                    for (int b = 0; b < n; b++) {
                        int y = 156 + b * 18;
                        if (tp.py >= y && tp.py < y + 16 &&
                            tp.px >= OPC_X && tp.px < OPC_X + OPC_W) {
                            sfx(SND_UI_CONFIRM);
                            rb_escolhe(b);
                            break;
                        }
                    }
                }
                break;
            }
            if (k & KEY_START) { go_avancar(); break; }
            bgm_desktop();   // Event_CheckBGM: a faixa acompanha dia e seguidores
            tm_flush();      // chegou no desktop: pode revelar
            tm_tick();
            // A ficha nova e anunciada assim que a mesa esta livre: sem painel
            // aberto e com o Task Manager ja tendo contado tudo. As notificacoes
            // do JINE ficam empilhadas ate o jogador ler, entao esperar por elas
            // segurava o anuncio para sempre.
            if (0) {   /* a Epiphany agora vem pela notificacao */
                enter_epi();
                break;
            }
            if (flash > 0) { flash--; if (flash == 0) flash_slot = -1; dirty = 1; }
            if (rev_on) dirty = 1;   /* o icone que entra precisa estar desenhado */
            if (dirty) { draw_desktop(); dirty = 0; }
            break;
        }
    }
    return 0;
}

