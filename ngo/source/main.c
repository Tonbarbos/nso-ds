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
#include <string.h>
#include <stdlib.h>
#include "anim.h"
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
#include "needy.h"
#include "clips.h"
#include "login.h"
#include "jine.h"
#include "tweet.h"
#include "trip.h"
#include "pills.h"
#include "net.h"
#include "aa.h"
#include "audio.h"

// Valores iniciais do ngov3.StatusManager.NewStatus(): a escuridao comeca em
// 15, nao em 0 - e ela que destrava os remedios a partir de 20.
static int followers = 1, stress = 5, affection = 40, darkness = 15;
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
               ST_CUDDLE, ST_LOGINWIN, ST_GAMEOVER, ST_FIMJINE,
               ST_FIMBAD, ST_FIMNEEDY } state_t;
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
static void on_vblank(void) { vbl_count++; }
static int live_ry[7], live_rh[7];   /* onde cada linha do chat caiu */

/* Hang Out: stress, yami, amor, tempo (CmdMaster) */
static const int8_t HG_EF[3][4] = { { -4, 0, 2, 1 },
                                    { -3, 0, 2, 1 },
                                    { -12, -6, 15, 2 } };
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
#define LIVE_ROWS   7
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
#define CLIP_NONE  255
#define LIVE_TITLE "Here Comes KAngel!"
#define PL_SPR_X   5
#define PL_SPR_Y  38
#define PL_TXT_X  96
#define PL_BAR_Y 178
#define PILL_TODOS 1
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
/* O shader e um estado a PARTE do isGedatsu: o EndScenario da live tira o
   Kakusei - e com ele a lavagem - enquanto o final segue rodando. */
static int kakusei = 0;
static uint16_t kk_buf[256];

/* O Kakusei: tudo desbota para o branco guardando o rosa.

   As proporcoes vem de MEDIR a coluna de atalhos do video, que aparece igual
   antes e depois: (199,198,227) vira (238,228,249) - 69% do caminho ate o branco
   no vermelho, 52% no verde e 79% no azul. Com a mesma fracao nos tres a tela
   ficaria cinza; e o verde ficar para tras que deixa o rosa.

   A INTENSIDADE, porem, esta em dois tercos disso. O do jogo e um bloom, nao uma
   lavagem: ele estoura o papel de parede e os icones, que sao claros, e quase
   nao mexe no rosa saturado das janelas. Uma lavagem de paleta nao distingue os
   dois - com os 69% medidos, a janela do JINE sumia junto com o fundo. */
static const uint16_t *kk(const uint16_t *p)
{
    if ((!kakusei && !psy_glow && !bleed) || !p) return p;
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
// WebCamManager.GetStatusFace: com Yami e Amor em 80+ o rosto dela e o da
// crise. O Ending_Needy exige justamente esse estado, entao e o que ele usa.
#define ANIM_CRISE  3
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
static int tw_grupo(int base, int n)
{
    return base + (n > 1 ? rand() % n : 0) + 1;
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
static const char *hg_nome(int i) { return HG_NOME[lu_so_sexo ? 2 : i]; }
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
static int8_t trauma         = NEEDY_DEBUG ?  2 : -1;  /* Event_LongLINE003 */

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
/* Qual conversa avulsa sai na proxima virada de periodo, sem passar pelo
   sorteio. E o que arma o save de teste do Blazing Hell: o evento dele depende
   de sorte, e a wiki o chama de um dos dois feitos que dependem disso. */
static int ev_forcado = -1;
static int ky_perg = -1;         /* qual pergunta esta no ar: 0, 1, 2 */
static int ky_q = 0;             /* quantas ja foram feitas */
static int ky_certo = 0;         /* qual das opcoes e a correta */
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
    if (ev_opc >= 0) {
        int n = eventos[ev_i].n_opc;
        if (n > KY_NOPC) n = KY_NOPC;
        for (int i = 0; i < n; i++) out[i] = ev_opc_txt(i);
        return n;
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
    return jn_topo ? 192 : JN_TRAY_Y;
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

static void bgm_desktop(void)
{
    // Scenario_..._AfterLogin: no Dia 1 a musica so entra DEPOIS do login. Ate
    // la a cena e muda, e e o silencio que faz a conversa pesar.
    // Sem zerar o bgm_dt aqui, na volta q == bgm_dt e o bgm_start nunca
    // acontecia: a musica simplesmente nao entrava depois do login.
    if (rot_on && !rot_logado) { bgm_stop(); bgm_dt = -1; return; }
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
    bgm_start(arq);
}
static int st_alvo = -1;
static int sumaho = 0;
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

static const int TM_MAX[N_STATS] = { 0, 100, 120, 100 };
/* O teto do estresse e 100 ate ela estourar; ai o jogo o sobe para 120
   (UpdateStatusMaxToNumber) e a noite seguinte com o estresse la em cima e o
   Ending_Stressful. E por isso que o teto e variavel e nao esta no TM_MAX. */
static int stress_teto = 100;
static int tm_teto(int i) { return i == 1 ? stress_teto : TM_MAX[i]; }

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
        if ((i == 1 && v >= 80) || (i == 2 && (v == 0 || v >= TM_MAX[2]))) {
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
        const int8_t *e = HG_EF[hg_sel];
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
                  HG_DESC[lu_so_sexo ? 2 : hg_sel], C_TEXT);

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
        text_b(b, FDLG_X + 8, FDLG_Y + 22, fim_razao[fim_atual][0], fd_tx);
        text_b(b, FDLG_X + 8, FDLG_Y + 32, fim_razao[fim_atual][1], fd_tx);
    }
    fill_b(b, FDLG_BX, FDLG_BY, FDLG_BW, 16, fd_sel);
    for (int i = 0; i < FDLG_BW; i++) {
        pxb(b, FDLG_BX + i, FDLG_BY, fd_ed);
        pxb(b, FDLG_BX + i, FDLG_BY + 15, fd_ed);
    }
    // O "OK" sai na cor de fundo da propria janela, que ja esta escolhida.
    text_b(b, FDLG_BX + (FDLG_BW - 2 * FONT_W) / 2, FDLG_BY + 4, "OK", fd_bg);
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
    bgm_outra("bgm_kenjo.raw");   /* BGM_ending_kenjo */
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
        if (bd_f == BD_ANTES) bgm_outra("bgm_yami.raw");   /* BGM_event_yami */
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
        if (nd_t >= ND_MUDO) { nd_fase = 1; nd_t = 0; sfx(SND_ZUGOZUGO); }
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

    case 3:                                    /* trocando de canal */
        // O glitch_copy rasga a imagem em faixas; o glitch_pal embaralha a cor.
        // Sao os mesmos das pilulas, agora nas duas telas ao mesmo tempo.
        glitch_copy(main_gfx, jn_buf, 200);
        glitch_copy(sub_gfx, jn_buf2, 200);
        glitch_pal(nd_pa, nd_pal0, 220);
        glitch_pal(nd_pb, nd_pal1, 220);
        dmaCopy(nd_pa, BG_PALETTE, 256 * 2);
        dmaCopy(kk(nd_pb), BG_PALETTE_SUB, 256 * 2);
        if (nd_t >= ND_GLITCH) { nd_fase = 4; nd_t = 0; nd_mostra(); }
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
        if (ky_t < ky_espera(fim_needy[7 + ky_q])) return;
        ky_t = 0;
        jn_add(0, JK_NEEDY, 7 + ky_q, 0, 0);
        sfx(SND_JINE_RECEIVE);
        sfx(SND_HEARTBEAT);
        jn_scroll = 0;
        if (ky_q == 0)      ky_monta(0, primeiro_lugar, N_PLACE);
        else if (ky_q == 1) ky_monta(1, vezes_amor - 1, 5);
        else                ky_monta(2, trauma, 5);
        draw_jine();
        return;

    case 5:                                   /* GetNeedieList: o surto */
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

    default:                                  /* acabou: vive ou morre */
        if (ky_t < KY_FIM) return;
        // AliveRoute: o original nao vai para o GAME OVER aqui - a cena so
        // devolve o jogo. O AsobuNeedy ainda nao existe no port.
        ky_on = 0;
        jn_duplo = 0;
        jn_resv = 0;
        ky_limpa();
        fim_atual = -1;
        rot_atalhos = (1 << N_APPS) - 1;
        anim_randomize();           /* o rosto dela volta ao normal */
        memcpy(pal_jn, jine_pal, 256 * 2);
        jn_pal_load();
        state = ST_DESKTOP; t = 0; dirty = 1;
        dmaCopy(kk(pal_bottom), BG_PALETTE_SUB, 256 * 2);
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
        bgm_outra("bgm_kenjo.raw");           /* BGM_ending_kenjo */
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
    bgm_outra("bgm_kenjo.raw");  /* BGM_ending_kenjo, depois do enter_live */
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

static void ll_tick(void)
{
    // A abertura espera um quadro: o go_avancar ainda escreve o separador de
    // periodo e chama o jn_recv depois do gancho, e abrir a conversa no meio
    // disso embaralhava a ordem das falas.
    if (ll_pend) { ll_pend = 0; ll_comeca(); return; }
    if (!ll_on || fim_atual >= 0) return;
    if ((int)(vbl_count - ll_vbl) < jn_espera(fim_carta[ll_f]) && !jn_pula)
        return;
    ll_vbl = vbl_count;
    jn_add(0, JK_CARTA, ll_f, 0, 0);
    sfx(SND_JINE_RECEIVE);
    jn_scroll = 0;
    draw_jine();
    if (++ll_f >= ll_fim) ll_on = 0;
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
    if (p != ANIM_BASE && p < a->n_patches) {
        const patch_t *q = &a->patches[p];
        for (int r = 0; r < q->h; r++)
            memcpy(tw_top + (q->y + r) * 256 + q->x, q->pix + r * q->w, q->w);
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
    bgm_outra("bgm_kenjo.raw");  /* BGM_ending_kenjo */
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
        bgm_outra("bgm_kenjo.raw");           /* BGM_ending_kenjo */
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
                          bgm_outra("bgm_yami.raw"); }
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
            bgm_outra("bgm_kenjo.raw");       /* BGM_ending_kenjo */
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
    live_set_clip(CLIP_STREAM_AME_OUT_A, 0);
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
        bgm_outra("bgm_kenjo.raw");       /* BGM_ending_kenjo */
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
    default:        return 0;   /* META: o Pinojien pede campo de texto */
    }
}

// Comeca uma conversa avulsa, se houver alguma que caiba e ainda nao tenha
// saido nesta partida.
static void ev_talvez(void)
{
    // O fim_a_vista pelo mesmo motivo do jn_recv: quando o go_avancar chama
    // aqui, o final do dia 30 ainda nao foi marcado - a escada dele roda
    // depois. Sem isto a conversa avulsa caia dentro do final.
    if (ev_on || rot_on || fim_atual >= 0 || fim_pend >= 0 || fim_a_vista())
        return;
    if (ev_forcado >= 0) {
        ev_i = ev_forcado; ev_forcado = -1;
        ev_visto[ev_i >> 3] |= (uint8_t)(1 << (ev_i & 7));
        ev_on = 1; ev_f = 0; ev_t = 0; ev_opc = -1; ev_pend = -1;
        return;
    }
    if (rand() % EV_CHANCE) return;
    int cand[N_EVENTO], n = 0;
    for (int i = 0; i < N_EVENTO; i++)
        if (!(ev_visto[i >> 3] & (1 << (i & 7))) && ev_pool_ok(eventos[i].pool))
            cand[n++] = i;
    if (!n) return;
    ev_i = cand[rand() % n];
    ev_visto[ev_i >> 3] |= (uint8_t)(1 << (ev_i & 7));
    ev_on = 1; ev_f = 0; ev_t = 0; ev_opc = -1; ev_pend = -1;
}

static void ev_tick(void)
{
    if (!ev_on || ev_opc >= 0) return;
    const evento_t *e = &eventos[ev_i];
    ev_t++;
    // A resposta dela a escolha do jogador. Sem ela a conversa terminava no
    // silencio, que e o que se via jogando.
    if (ev_pend >= 0) {
        if (ev_t < EV_FALA) return;
        ev_t = 0;
        jn_add(0, JK_EVENT, ev_pend, 0, 0);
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
    if (ev_t < espera && !jn_pula) return;
    ev_t = 0;
    jn_add(0, JK_EVENT, e->fala0 + ev_f, 0, 0);
    sfx(SND_JINE_RECEIVE);
    jn_scroll = 0;
    if (++ev_f >= e->n_fala) {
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

static void lu_tick(void)
{
    if (!lu_on) return;
    int dt = (int)(vbl_count - lu_vbl);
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
        if (dt < LU_SAIDA) return;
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
        if (f == LU_CENA / 2) sfx(SND_SEX_PERO);
        lv_cena(f);               /* a mesma cena do Hang Out */
        lu_fogo(f);               /* e os fogos, que so este final tem */
        if (f < LU_CENA) return;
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
        if (dt < LU_ABRE) return;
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
    nome_2x(main_gfx, 50, fim_nome[fim_atual]);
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
    tl_on = tl_serra = 0;
    bleed = 0;
    bgm_band = 0;
    gedatsu = kakusei = 0;
    endings |= (1 << qual);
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
    if (!rot_on) return 1;
    if (rev_on) return i <= rev_n;
    if (rot_atalhos == (1 << N_APPS) - 1) return 1;
    return (rot_atalhos >> i) & 1;
}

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
        const char *rot = (i == 0 && rot_atalhos == 0x01) ? "Login" : a->label;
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
        if (!app_tem_ideia(i)) continue;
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
    text_b(sub_gfx, 8, TASKBAR_Y + 5, "START", C_TEXT);
    text_b(sub_gfx, 212, TASKBAR_Y + 5, "DAY", C_PANEL);
    utoa_r((unsigned)day, buf);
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
    sub_gfx = vram;
    dt_pend = 1;
    if (!dt_pal) dt_pal = pal_bottom;
}

// Chegou de volta: aplica os efeitos, o Task Manager conta e sai um post.
static void end_trip(void)
{
    if (tr_fim) return;
    tr_fim = 1;
    const place_t *p = &places[mp_sel];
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
    tw_out = tw_grupo(TWP_ODEKAKE, TWP_ODEKAKE_N);   // o post de saida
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
    if (p_a >= N_TWEET) ia = -1;
    if (p_k >= N_TWEET) ik = -1;

    int vive_a = (ia >= 0 && ia <= TW_D_COM) || forca;
    int vive_k = (ik >= 0 && ik <= TW_D_COM) || forca;
    if (ia < 0 && (tw_t % 7) == 0) vive_a = 1;    /* rodinha girando */
    if (ik < 0 && (tw_t % 7) == 0) vive_k = 1;

    if (vive_a) {
        if (tw_zoom_b && tweets[p_a].img >= 0)
            tw_draw_zoom(tw_buf, tweets[p_a].img);
        else
            tw_draw_post(tw_buf, p_a, 1, ia);
        tw_palette(pal_tw, tweets[p_a].img);
        tw_pend = 1;
    }
    if (vive_k) {
        // A dupla em que so a conta privada tem post mostra em cima o aviso de
        // que nada foi para a timeline.
        if (p_k == TW_SO_URA) {
            // So a conta privada postou: nao ha o que mostrar em cima, entao a
            // tela fica na webcam dela - no celular enquanto o post nao sai.
            if (ik < 0) {
                if (anim_i != ANIM_SUMAHO) anim_set(ANIM_SUMAHO);
            } else if (anim_i == ANIM_SUMAHO) {
                anim_randomize();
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

static void draw_timeline(void)
{
    char buf[4];
    clear_b(main_gfx, 1);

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
        itoa_n(d, buf);
        int n = (int)strlen(buf);
        text_s(main_gfx, cx - n * FONT_W, TL_NUM_Y, buf, C_TEXT, 2);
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

static void anim_apply(int key)
{
    const anim_t *a = &ame_anims[anim_i];
    dmaCopy(anim_base(anim_i), main_gfx, 256 * 192);
    uint8_t p = a->keys[key].patch;
    if (p != ANIM_BASE && p < a->n_patches) {
        const patch_t *q = &a->patches[p];
        for (int r = 0; r < q->h; r++)
            dmaCopyHalfWords(3, q->pix + r * q->w,
                             main_gfx + ((q->y + r) * 256 + q->x), q->w);
    }
    anim_k = key;
}

static void anim_tick(void)
{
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
static void anim_randomize(void)
{
    // So os dois idles entram no sorteio: o terceiro e ela no celular, que so
    // aparece quando o JINE pede. Quem decide se o sorteio vale e o anim_set -
    // com a escuridao no teto ele entrega o rosto de crise no lugar.
    anim_set(rand() % 2);
}

static void utoa_r(unsigned v, char *out)
{
    char tmp[8];
    int n = 0;
    do { tmp[n++] = (char)('0' + v % 10); v /= 10; } while (v && n < 7);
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
static int anim_humor(int i)
{
    if (i != 0 && i != 1) return i;
    if (darkness >= 80 && (affection >= 80 || affection < darkness)) return 3;
    return i;
}

static void anim_set(int i)
{
    i = anim_humor(i);
    if (i < 0 || i >= N_ANIM) i = 0;
    anim_i = i;
    anim_f = 0;
    anim_k = -1;
    set_top_pal(ame_anims[i].pal);
}

// interface desenhada em tempo de execucao (legenda, caixas de superchat).
static void set_top_pal(const uint16_t *art)
{
    memcpy(pal_top, art, 256 * 2);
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
        text_b(sub_gfx, 4, 4, audio_ok() ? "SND OK" : "SND FALHOU", C_SEL);
        text_b(sub_gfx, 76, 4, b, C_SEL);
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

static void draw_jine(void)
{
    memcpy(jn_buf, jine_bg, 256 * 192);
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

        if (jn_kind[r] == JK_SEP || jn_kind[r] == JK_SEPDAY) {
            // A pilula que marca a passagem do tempo e a conversa de ideia
            // nova, como os Separator_* do jogo.
            char b[12];
            const char *t;
            if (jn_kind[r] == JK_SEPDAY) {
                b[0] = 'D'; b[1] = 'A'; b[2] = 'Y'; b[3] = ' ';
                utoa_r((unsigned)jn_txt[r], b + 4);
                t = b;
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
    } else if (!jn_topo && !jn_duplo) {
        for (int x = 0; x < 256; x++) pxb(jn_buf, x, JN_TRAY_Y, C_SEL);
        for (int i = 0; i < N_STAMP; i++)
            draw_sprite(12 + (i % 4) * JN_CELL_W,
                        JN_TRAY_Y + 2 + (i / 4) * JN_CELL_H, i, STAMP_SZ, 0);
    }

    // Os "love you" rosa da tela de baixo sao repintados aqui: o jn_buf e
    // remontado a cada desenho, entao eles nao sobreviveriam sozinhos.
    if (ov_on)
        for (int i = 0; i < ov_n; i++)
            if (ov_pos[i].tela == 1)
                text_b(jn_buf, ov_pos[i].x, ov_pos[i].y, "love you", C_SEL);

    if (fim_dlg) draw_fim_dlg(jn_buf);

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

    if (idade < 0) {                       // rodinha do icon_loading_poketter
        tw_sprite(d, 119, 88, TWO_LOAD((tw_spin / 7) % 8), TW_LOAD, TW_LOAD);
        tw_str(d, 96, 112, "loading...", 10, C_PANELED);
        return;
    }

    const tweet_t *p = &tweets[i];

    // faixa da conta: avatar, nome e arroba na mesma linha
    fill_b(d, 3, 3 + TW_TITLE, 250, TW_HEAD, C_PANEL);
    tw_sprite(d, 6, 3 + TW_TITLE, TWO_AV(p->who), TW_AV, TW_AV);
    int n = 0; while (TW_NAME[p->who][n]) n++;
    tw_str(d, 22, 5 + TW_TITLE, TW_NAME[p->who], n, C_BAR);
    tw_str(d, 22 + (n + 1) * FONT_W, 5 + TW_TITLE, TW_HANDLE[p->who], 20,
           C_PANELBG);

    // texto
    const char *m = p->body;
    int lines = tw_lines(m, (p->img >= 0) ? TW_MAXL : TW_MAXL2);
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
    int cy = (p->img >= 0) ? TW_IMG_Y + TW_IMG_H / 2
                           : TW_BODY + lines * TW_LINE + 24;
    if (p->img >= 0) {
        const uint8_t *src = tw_img(p->img);
        for (int y = 0; y < TW_IMG_H; y++)
            memcpy(d + (TW_IMG_Y + y) * 256 + TW_IMG_X, src + y * TW_IMG_W,
                   TW_IMG_W);
        for (int x = -1; x <= TW_IMG_W; x++) {
            pxb(d, TW_IMG_X + x, TW_IMG_Y - 1, C_PANELED);
            pxb(d, TW_IMG_X + x, TW_IMG_Y + TW_IMG_H, C_PANELED);
        }
        for (int y = -1; y <= TW_IMG_H; y++) {
            pxb(d, TW_IMG_X - 1, TW_IMG_Y + y, C_PANELED);
            pxb(d, TW_IMG_X + TW_IMG_W, TW_IMG_Y + y, C_PANELED);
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
    utoa_r((unsigned)(tw_dia[tw_page] ? tw_dia[tw_page] : day), b);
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

    for (int i = 0; i < N_PLACE; i++) {
        const place_t *p = &places[i];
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

static void enter_trip(void)
{
    // EventManager.FirstDate: so o PRIMEIRO conta, e o final pergunta por ele
    if (primeiro_lugar < 0) primeiro_lugar = (int8_t)mp_sel;
    state = ST_TRIP; t = 0;
    tr_t = 0;
    // O laco conta pelo VBLANK: sem zerar tr_vbl0 aqui, tr_t ja nascia com
    // dezenas de milhares e a viagem nunca saia do lugar.
    tr_vbl0 = vbl_count;
    tr_fim = 0;
    live_open();               /* pode nao ter havido live ainda hoje */
    live_set_clip(CLIP_STREAM_AME_OUT_A, 0);   /* WebCamManager.GoOut */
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
    const int8_t *e = HG_EF[hg_sel];
    memcpy(mt_buf, trip_panel, 256 * 192);
    text_b(mt_buf, 10, 10, hg_nome(hg_sel), C_SEL);
    for (int x = 10; x < 246; x++) pxb(mt_buf, x, 22, C_PANEL);
    static const char *const DESC[N_HG] = {
        "Let's play a game together!",
        "Have a chat with Ame.",
        "Love is in the air.",
    };
    text_b(mt_buf, 10, 30, DESC[hg_sel], C_TEXT);

    int y = 72;
    if (e[0]) { mt_linha(y, 1, "Stress",    stress,    e[0], 0, 100); y += 24; }
    if (e[2]) { mt_linha(y, 2, "Affection", affection, e[2], 0, 120); y += 24; }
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
    if (tm_t < 0) {
        fill_b(sub_gfx, RES_X, RES_Y + TM_PH + 4, TM_PW, 12, C_PANEL);
        text_b(sub_gfx, RES_X + 6, RES_Y + TM_PH + 6,
               "A / touch    back to the desktop", C_BAR);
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
    time_pend += e.time;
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
    if (dr_fx == FX_PSY) { bgm_band = 1; psy_glow = PSY_GLOW; }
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

// Monta um quadro do efeito nas duas telas.
static void fx_quadro(int g)
{
    int t = (int)vbl_count;
    if (dr_fx == FX_PSY) {
        fx_psyche(mt_buf, t);
        fx_psyche(dt_buf, t + 7);
    } else {
        fx_warp(mt_buf, frame_ram(), g, t);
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
    state = ST_SLEEP; t = 0;
    sl_t = 0;
    sl_vbl0 = vbl_count;
    sl_fim = 0;
    sl_dest = sl_sel;
    sl_de = daypart % 3;
    live_open();
    live_set_clip(CLIP_STREAM_AME_OUT_A, 0);   /* WebCamManager.GoOut() */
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
    const place_t *p = &places[mp_sel];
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
    if (p->favor)  { mt_linha(y, 2, "Affection", affection, p->favor,  0, 120);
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

static void go_avancar(void)
{
    if (time_pend <= 0) return;
    // Passado o dia, a webcam volta ao tamanho normal: a maximizacao valia so
    // para a volta do Blazing Hell.
    if (bz_zoom) { bz_zoom = 0; anim_k = -1; }
    sfx(SND_UI_CONFIRM);
    tl_from = day;
    daypart += time_pend;
    time_pend = 0;
    while (daypart >= 3) { daypart -= 3; day++; }
    // O JINE marca a passagem do tempo, como os Separator_* do jogo.
    if (day != tl_from) {
        jn_add(0, JK_SEPDAY, day, 0, 0);
        // DEBUG: 5 mil seguidores por dia, so para percorrer a escada de BGM e
        // os limiares de ficha sem jogar trinta dias.
        followers += 5000;
        chip_angel();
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
    }
    // Ela volta ao quarto com o tempo passando: quem saiu (dormir, Go Out)
    // fica fora ate aqui.
    anim_randomize();
    anim_set(anim_i);
    anim_tick();
    jn_add(0, JK_SEP, 1 + (daypart % 3), 0, 0);
    if (day != tl_from) {
        // StatusManager.timePassingToNextMorning: o streak so cai no dia que
        // ela nao transmite, e o aviso previo vale so para o dia em que foi
        // postado.
        if (!hoje_live) bn_streak = 0;
        hoje_live = 0;
        bn_sns = 0;
    }
    anim_randomize();
    jn_recv();                     // ela comenta a cada virada de periodo
                                   // (calada sozinha se o final esta a vista)
    ev_talvez();                   // e de vez em quando puxa um assunto
    dirty = 1;
    if (day != tl_from) {          // virou o dia: a regua aparece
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
        if (followers >= 500000 && affection >= 80) fim_pend = FIM_NORMAL;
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
        if (stress >= stress_teto && stress_teto == 100) {
            // Ela estoura o teto e a barra passa a ir ate 120. Nao ha final
            // nenhum nesta noite - so na seguinte, com o estresse la em cima.
            stress_teto = 120;
            return;
        }
        if (stress >= 120)              fim_pend = FIM_STRESSFUL;
        else if (darkness == 0)         fim_pend = FIM_HEALTHY;
        // O original compara com o TETO da afeicao, nao com 120: quem nao
        // visitou os pais no dia 23 tem teto 100, e para esse o final
        // dispara em 100. Aqui o teto e um so, mas a conta segue a dele.
        else if (affection >= TM_MAX[2]) fim_pend = FIM_SUKISUKI;
        else if (affection == 0)        fim_pend = FIM_NTR;
    }
}

static void hang_go(void)
{
    sfx(SND_UI_CONFIRM);
    preview = -1;
    dirty = 1;
    if (hg_sel == 1) { enter_cuddle(); return; }    /* o carinho de sempre */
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
    live_set_clip(CLIP_STREAM_AME_GAME_A, 0);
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
    if (live_favor[L])  { mt_linha(y, 2, "Affection", affection, live_favor[L], 0, 120); y += 20; }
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

static int pk_live(int t) { return chip_lv[t] ? LIVE_OF(t, chip_lv[t]) : -1; }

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
    text_b(sub_gfx, 220, 2, "SKIP", C_TEXT);

    text_b(sub_gfx, 4, 15, live_title[scr_live], C_TEXT);
    utoa_r((unsigned)live_watch, b);
    int w = textw(b);
    text_b(sub_gfx, 4, 25, b, C_TEXT);
    text_b(sub_gfx, 8 + w, 25, "watching now  -  DAY", C_TEXT);
    utoa_r((unsigned)day, b);
    text_b(sub_gfx, 8 + w + 21 * FONT_W, 25, b, C_TEXT);

    // As duas vagas de comentario escolhido, que antes ficavam por cima da arte.
    // Na live travada (_Live.isUncontrollable) nao ha o que escolher: as caixas
    // so tomariam 30 px que rendem mais tres comentarios no feed.
    for (int i = 0; i < LIVE_SLOTS && !live_uncontrol[scr_live]; i++) {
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
    for (int r = LIVE_ROWS - 1; r >= 0; r--) {
        live_rh[r] = 0;
        int idx = live_row[r];
        if (idx < 0) continue;
        const char *c = SCR(idx).text;
        int nl = 0, off = 0;
        while (c[off] && nl < 5) {
            off += wrap_one(c + off, FEED_COLS);
            while (c[off] == ' ') off++;
            nl++;
        }
        int h = nl * 9 + 4;
        if (fy - h < (live_uncontrol[scr_live] ? FEED_TRAVADO : FEED_Y0)) break;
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
    text_b(sub_gfx, 4, 164,
           live_uncontrol[scr_live] ? "she's not taking comments"
           : live_reading ? "reading the picked comments"
                          : "touch  pick / delete",
           C_TEXT);
    text_b(sub_gfx, 196, 164, "A  skip", C_TEXT);
    fill_b(sub_gfx, 0, LB_BAR_Y, 256, 16, C_PANEL);
    // O nome curto da velocidade: "Stream Speed: Overexcited Rambler" nao cabe
    // junto com o estilo da legenda.
    static const char *const SPD_CURTO[3] = { "As Usual", "Rambler",
                                              "Blue Hedgehog" };
    text_b(sub_gfx, 4, LB_BAR_Y + 4, "Y", C_SEL);
    text_b(sub_gfx, 4 + 2 * FONT_W, LB_BAR_Y + 4, SPD_CURTO[live_speed], C_TEXT);
    int sx = 250 - textw(SUB_NOME[sub_estilo]);
    text_b(sub_gfx, sx - 14, LB_BAR_Y + 4, "X", C_SEL);
    text_b(sub_gfx, sx, LB_BAR_Y + 4, SUB_NOME[sub_estilo], C_TEXT);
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
    live_open();
    // a camada da faixa so aparece durante a live
    clear_b(band_gfx, 0);
    bgShow(2);
    for (int i = 0; i < SC_N; i++) pal_live[C_SC0 + i] = sc_rgb[i];
    dt_pal = pal_live;
    dmaCopy(kk(pal_live), BG_PALETTE_SUB, 256 * 2);
    live_advance();
    draw_live_bottom();
    // O instrumental de Internet Overdose. Ele estava na ROM desde o comeco e
    // NINGUEM o tocava - a live herdava a faixa da area de trabalho, ou a da
    // transformacao. Quem quiser outra escolhe DEPOIS desta chamada.
    bgm_outra("bgm_live.raw");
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
    } else if (e->kind == SC_COMMENT) {
        // comentario com resposta e o que vale a pena escolher; bad e o anti
        int h = e->bad ? 2 : (e->reply ? 1 : 0);
        // LiveComment: com o _Live.isOiwai ligado, dois de cada tres ganham cor
        // (Random.Range(0, 3) < 2). E o que enche de superchat as lives de
        // nivel 5 e as do Internet Angel - faltava inteiro.
        if (!h && live_oiwai[scr_live] && rand() % 3 < 2) h = 1;
        live_feed_push(live_step, h);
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
    if (e->kind != SC_COMMENT) return base;
    int n = 0;
    while (e->text[n]) n++;
    int d = base * n / 35;
    return d < base / 4 ? base / 4 : d;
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
    live_set_clip(nt_sel == 0 ? CLIP_STREAM_AME_MOVIE_A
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
    // crise ate a conversa tomar as duas telas.
    if (ky_on) return;
    if (anim_i != ANIM_SUMAHO) { anim_set(ANIM_SUMAHO); dirty = 1; }
    sumaho = SUMAHO_T;
}

static void jn_send(int i)
{
    jn_add(1, JK_STAMP, 0, i, i);
    jn_last = i;
    jn_sent++;
    // Durante uma conversa roteirizada ela nao para para responder figurinha:
    // a figurinha entra no historico e ela segue falando, como no original.
    jn_step = rot_on ? 0 : 1;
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
    if (jn_kind[r] == JK_SEP || jn_kind[r] == JK_SEPDAY) return 12;
    if (jn_kind[r] == JK_STAMP) return STAMP_SZ + 2;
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
#define LV_A3 (LV_A2 + LV_CENA)                   /* acabam os coracoes */
#define LV_FIM (LV_A3 + LV_CALMA)

static unsigned lv_vbl0 = 0;
static int lv_t = 0, lv_fim = 0;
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


static void enter_love(void)
{
    state = ST_LOVE; t = 0;
    lv_t = 0;
    lv_vbl0 = vbl_count;
    lv_fim = 0;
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
    stress    += HG_EF[2][0];
    darkness  += HG_EF[2][1];
    affection += HG_EF[2][2];
    clamp_stats();
    // PlayKimeLove: se ela ja esta chapada hoje, o *** tambem conta como dose.
    if (bn_impact && dr_od) bn_soma(&bn_impact, 1, 60);
    acao_bonus(JK_MAKELOVE, 0);
    time_pend += HG_EF[2][3];
    {
        int d2[N_STATS] = { 0, HG_EF[2][0], HG_EF[2][2], HG_EF[2][1] };
        tm_queue(d2);
    }
    tw_out = tw_grupo(TWP_SEX, TWP_SEX_N);       // a dupla do ***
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
    if (affection > 120) affection = 120;
    if (darkness  < 0)   darkness  = 0;
    if (darkness  > 100) darkness  = 100;
}

static void enter_bank(void)
{
    bank_f = 0;
    bank_armed = 1;               /* o relogio zera quando o quadro 0 aparecer */
    bank_prepare(0);
    pend_pal = bank_pal(0);
    pend = 1;
    draw_bank_bottom();
    state = ST_BANK;
    t = 0;
}

static void run_action(int i)
{
    const action_t *a = &actions[i];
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

    // O soundbank sao 1085 KB num pedaco so - se os pequenos vierem antes,
    // sobra espaco total mas nao um buraco desse tamanho.
    audio_init();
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
            }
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
            mt_pend = 0;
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
            dmaCopy(frame_ram(), main_gfx, 256 * 192);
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
        ig_tick();
        bm_tick();
        lu_tick();
        su_tick();
        av_tick();
        nm_tick();
        ll_tick();
        ym_tick();
        gd_tick();
        kg_tick();
        ng_tick();
        jk_tick();
        bz_tick();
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


        scanKeys();
        int k = keysDown();
        t++;
        // A conversa do JINE nao para quando a janela fecha: ela le e responde
        // do mesmo jeito, e o jogador recebe a notificacao onde estiver.
        jn_tick();
        rot_tick();      // e o roteiro corre por cima de qualquer tela
        if (sumaho > 0 && --sumaho == 0 && state == ST_DESKTOP) {
            anim_randomize();
            dirty = 1;
        }

        switch (state) {
        case ST_BIOS:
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
                if (tilt) tilt_set(0);   /* a proxima run comeca reta */
                bd_on = ov_on = hl_on = nd_on = ig_n = nt_on = wk_on = 0;
                su_on = av_on = nm_on = ym_on = kg_on = ng_on = jk_on = 0;
                bz_on = 0; bz_zoom = 0;
                ng_opc = -1; bleed = 0; tl_on = tl_serra = 0;
                gedatsu = kakusei = gd_on = 0;
                ig_on = 0; bm_on = 0; stress_teto = 100;
                lu_on = 0; lu_so_sexo = 0; vezes_amor = 0;
                lu_vezes = 0; lu_saiu = 0;
                wk_opc = -1;
                fim_dlg = 0;
                tw_ov_k = tw_ov_a = -1;
                rot_on = 0; rot_logado = 0; rot_opc = -1;
                rot_atalhos = (1 << N_APPS) - 1;
                jn_topo = 0; mail_fase = 0; jn_duplo = 0; ky_on = 0;
                rev_on = 0; rev_pend = 0; rev_n = 0;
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
                    affection = TM_MAX[2]; stress = 30; darkness = 40;
                    followers = 40000; daypart = 1; time_pend = 1;
                    break;
                case 1:      /* Needy: yami e amor altos, na virada do dia 30 */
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
            if ((k & KEY_A) || (k & KEY_TOUCH)) {
                // Action_HaishinStart.startCast repete a escada do
                // Event_CheckBGM: a live nao tem musica propria.
                bgm_desktop();
                enter_live();
                // Ending_kyouso_haishin.StartScenario: esta tem.
                if (kg_on) bgm_outra("bgm_emo.raw");   /* BGM_event_emo */
                break;
            }
            /* O relogio manda: se um quadro custou mais que 5 vblanks (leitura
               do cartao + RLE), pula direto para o quadro certo em vez de
               atrasar a animacao inteira e dessincronizar da musica. */
            {
                int want = (int)((vbl_count - bank_vbl0) / BANK_TICKS);
                if (want <= bank_f) break;
                bank_f = want;
                if (bank_f >= bank_count()) {
                    bgm_desktop();   // a mesma faixa da area de trabalho
                    enter_live();
                    if (kg_on) bgm_outra("bgm_emo.raw");   /* BGM_event_emo */
                } else {
                    bank_prepare(bank_f);          // pesado: fica no quadro
                    pend_pal = bank_pal(bank_f);
                    pend = 1;                      // a copia vai no vblank
                }
            }
            break;

        case ST_LIVE: {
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
            if (k & KEY_Y) {          // Live.setSpeed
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
                if (r >= 0 && live_row[r] >= 0) {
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
                tw_out = TWP_LIVE + live_sel + 1;
                enter_tweet();
            }
            break;

        case ST_JINE:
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
            if (!mail_fase && !ov_on && !bd_on && !jk_on && !bz_zoom &&
                !jn_duplo)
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
                if (rot_opc >= 0 || wk_opc >= 0 || ky_perg >= 0 || ev_opc >= 0)
                    f = 24 + (sinLerp((int16_t)((vbl_count % 128) * 512)) * 22) / 4096;
                pal_jn[C_OPCB] = ARGB16(1, 4 + f / 8, 20 + f / 4, 8 + f / 8);
                dmaCopy(kk(pal_jn), BG_PALETTE_SUB, 256 * 2);
                // No modo duplo a conversa e as DUAS telas.
                if (jn_duplo) dmaCopy(kk(pal_jn), BG_PALETTE, 256 * 2);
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
            if (ev_opc >= 0 && (k & KEY_TOUCH)) {
                const evento_t *e = &eventos[ev_i];
                int nn = e->n_opc > KY_NOPC ? KY_NOPC : e->n_opc;
                touchPosition tp;
                touchRead(&tp);
                int y0 = jn_opc_y0(nn);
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
                        anim_set(ev_anim[esc]);
                        anim_tick();
                    }
                    ev_opc = -1; jn_resv = 0; ev_t = 0;
                    ev_pend = (ev_pos[esc] != 65535) ? (int)ev_pos[esc] : -1;
                    if (ev_pend < 0) ev_on = 0;
                    // Event_Jisatumisui: a terceira resposta ("Okay.") e o
                    // Blazing Hell. As outras duas seguem como conversa
                    // qualquer - no original elas ate tiram estresse.
                    if (ev_i == EV_JISATU && b == EV_JISATU_OK) bz_comeca();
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
            if (ky_on) {
                // Um toque adianta a proxima fala, como no original - so quando
                // nao ha resposta a escolher, senao ele escolheria sem querer.
                // Adianta QUALQUER espera, nao so a KY_FALA: no surto ela vem
                // da tabela NDL e chega a 255 quadros. E vale o toque MANTIDO,
                // nao so o instante em que ele desce - sao vinte e tres falas
                // no surto, e uma por toque nao e pular coisa nenhuma.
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
                        ky_perg = -1;
                        jn_resv = 0;
                        ky_t = 0;
                        if (!acertou) { ky_fase = 5; ky_dl = 0; }
                        else if (++ky_q >= 3) ky_fase = 4;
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
                } else if (tp.py > JN_TRAY_Y && !lu_on) {
                    // No Ending_Lust ela fala e nao ha o que responder: a
                    // bandeja nao aceita toque no meio da cena.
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
                // tocar na foto do post amplia
                if (pb->img >= 0 && tp.px >= TW_IMG_X &&
                    tp.px < TW_IMG_X + TW_IMG_W && tp.py >= TW_IMG_Y &&
                    tp.py < TW_IMG_Y + TW_IMG_H) {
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
            if (k & (KEY_RIGHT | KEY_DOWN)) { if (mp_sel < N_PLACE - 1) mp_sel++;
                                              sfx(SND_UI_SELECT);
                                              draw_map(); draw_map_top(); }
            if (k & KEY_TOUCH) {
                touchPosition tp;
                touchRead(&tp);
                // pega o alfinete mais proximo do dedo, com um raio generoso
                int melhor = -1, dmin = 18 * 18;
                for (int i = 0; i < N_PLACE; i++) {
                    int dx = tp.px - places[i].x, dy = tp.py - (places[i].y - 6);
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
            if (k & KEY_A) { sfx(SND_UI_CONFIRM); enter_trip(); break; }
            if ((k & KEY_B) || toque_fecha(k)) {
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
                const uint16_t *pt = (daypart % 3) == 0 ? trip_pal
                                   : (daypart % 3) == 1 ? trip_pal_dusk
                                                        : trip_pal_night;
                memcpy(pal_trip, pt, 256 * 2);
                pal_trip[C_PANEL] = ARGB16(1, 18, 14, 28);
                pal_trip[C_BAR]   = ARGB16(1, 31, 31, 31);
                pal_trip[C_PANELED] = ARGB16(1, 8, 8, 10);
                dmaCopy(kk(pal_trip), BG_PALETTE, 256 * 2);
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
                if (f == 0) sfx(SND_SEX_ZUBA);
                if (f == LV_CENA / 2) sfx(SND_SEX_PERO);
                lv_cena(f);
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
            if (k & (KEY_A | KEY_TOUCH)) {
                sfx(SND_UI_CONFIRM);
                // Blazing Hell: o unico que NAO termina. O EndingManager do
                // original abre a excecao aqui - nem chega a pre-carregar a
                // volta ao titulo - e o clique devolve o jogador a partida.
                if (bz_on) { bz_volta(); break; }
                state = ST_BIOS; t = 0;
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
                    if (pet_n >= PET_GOAL) {
                        lcdSwap();
                        pet_swap = 0;
                        run_action(1);          /* PlayIchatukuIchatuku */
                        state = ST_DESKTOP; t = 0; dirty = 1;
                        dmaCopy(kk(pal_bottom), BG_PALETTE_SUB, 256 * 2);
                    }
                }
            }
            if (k & KEY_B) {
                if (pet_swap) { lcdSwap(); pet_swap = 0; }
                state = ST_DESKTOP; t = 0; dirty = 1;
                dmaCopy(kk(pal_bottom), BG_PALETTE_SUB, 256 * 2);
            }
            break;

        case ST_DESKTOP:
            // Enquanto as janelas do e-mail estao subindo, a tela de baixo esta
            // escura e nao responde: a cena e para ser assistida.
            if (mail_fase) break;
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
            if (!jn_topo && !mail_fase && !ov_on && !av_on && !bz_zoom)
                anim_tick();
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

