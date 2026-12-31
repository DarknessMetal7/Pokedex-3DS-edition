#pragma GCC diagnostic ignored "-Wformat"
#pragma GCC diagnostic ignored "-Wformat-extra-args"
#include <3ds.h>
#include <citro2d.h>
#include "sprites_t3x.h" /* Gerada pelo bin2o no build (ver Tomodachi V4.3:
 * incluir a header gerada; NUNCA declarar extern sprites_t3x_size). */
#include "data.h"
#include "sprite.h" /* sprites embutidos no romfs (source/sprite.c) */
#include "audio.h"  /* musica de fundo em loop via NDSP (source/audio.c) */
#include "logo_som.h"
#include "logo_efeito.h" /* fade/zoom/brilho da logo */ /* riff oficial da logo Team Darkness Metal */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>

/* Pokedex 3DS edition — Pokedex Nacional completa (1-1025) + formas,
 * com guia em pt-BR para cada Pokemon e as melhores combinacoes
 * para competitivo (singles e duplas/VGC). Por DarknessMetal7.
 *
 * RECONSTRUCAO OPCAO A (estilo PKSM, fiel aos mockups aprovados em
 * mockups/): a versao anterior funcionava no 3DS real, mas a lista
 * era apertada e os sprites saiam cinza (canais trocados no upload
 * da textura — correcao em source/sprite.c). Agora:
 *  - Tela de baixo: grade de toque 6x5 (30 Pokemon), celula limpa
 *    so com sprite grande (~40px) + numero; selecao com moldura
 *    ciano/amarela; botoes Buscar/Filtrar/Geracao/Ajuda.
 *  - Tela de cima: selecionado grande (sprite ~88px), nome/numero,
 *    tipos, habilidades, formas disponiveis, status do filtro.
 *  - Pagina do Pokemon: cima sprite grande (~92px), forma, tipos,
 *    habilidades, status base com barras + total; baixo abas de
 *    toque Formas/Golpes/Itens/Mais (caracteristicas, evolucao,
 *    sets sugestao/consagrado, Mega/Gigantamax/Dynamax da base).
 *  - Busca por nome/numero (teclado de toque), filtro por
 *    geracao/tipo e ordenacao Dex/nome/total de verdade: a grade
 *    mostra a lista filtrada/ordenada.
 * Cores preto+roxo (Umbreon). Texto em ASCII (sem acentos): a fonte
 * padrao do 3DS pode nao renderizar acentos. Este app NAO edita
 * saves: ele so consulta/estuda. Por isso NAO ha contorno
 * vermelho aqui (ele e so para editores de save, Editor/Cloner):
 * especies/formas de qualquer geracao aparecem iguais as demais.
 *
 * Botoes (convencoes do PKSM):
 *  D-pad/Circle Pad: cursor na grade | A: abrir pagina | B:
 *  voltar (na lista, B pede confirmacao para sair) | L/R: rolar
 *  a grade de pagina na lista (proximos/anteriores); na pagina,
 *  trocar de aba | D-pad esq/dir na pagina: trocar de aba (igual
 *  L/R) | X: trocar forma | Y: buscar | START: menu
 *  (buscar/filtrar/ordenar/ir para geracao) | SELECT segurado:
 *  ajuda da tela | Toque: grade/botoes/abas/barrinha lateral;
 *  primeiro toque seleciona, segundo toque no mesmo Pokemon abre
 *  a pagina; tocar/arrastar a barrinha rola a grade.
 *
 * Sprites EMBUTIDOS no romfs (tools/sprites.zip + build.yml):
 * cache por pagina da grade (30 pre-reduzidos a 48px, textura
 * 64x64 = 16 KB cada, ~480 KB) + sprite grande separado (96px,
 * 64 KB). Nada e decodificado a cada movimento: so quando a
 * pagina/filtro muda (grade) ou o selecionado muda (grande). */

/* Versao visivel (cabecalho da lista + tela da logo) e do .cia
 * (makerom -major/-minor/-micro no build.yml): manter iguais. */
#define APP_VERSAO "1.1.0"
#define LOGO_TEAM_QUADROS 144 /* 2,4 s a 60 fps, nao pulavel */

#define COL_RED     C2D_Color32(255, 82, 82, 255)
#define COL_GREEN   C2D_Color32(82, 230, 142, 255)
#define COL_YELLOW  C2D_Color32(255, 214, 64, 255)
#define COL_CYAN    C2D_Color32(72, 224, 255, 255)
#define COL_WHITE   C2D_Color32(248, 246, 255, 255)
#define COL_GRAY    C2D_Color32(190, 181, 220, 255)
#define COL_PURPLE  C2D_Color32(147, 82, 255, 255)
#define COL_VIOLET  C2D_Color32(196, 132, 255, 255)
#define COL_BG      C2D_Color32(7, 5, 18, 255)
#define COL_OVERLAY C2D_Color32(7, 5, 18, 205)
#define COL_PANEL   C2D_Color32(18, 13, 38, 242)
#define COL_PANEL2  C2D_Color32(27, 18, 54, 242)
#define COL_LINE    C2D_Color32(91, 55, 160, 255)
#define COL_DARKTXT C2D_Color32(8, 6, 18, 255)

/* Cores oficiais dos tipos (RGB). C2D_Color32 NAO e expressao
 * constante: por isso as cores ficam numa tabela de bytes e o
 * helper monta a cor em runtime. */
static const u8 TIPO_RGB[NUM_TIPOS][3] = {
    {168, 167, 122}, {194, 46, 40},   {169, 143, 243}, {163, 62, 161},
    {226, 191, 101}, {182, 161, 54},  {166, 185, 26},  {115, 87, 151},
    {183, 183, 206}, {238, 129, 48},  {99, 144, 240},  {122, 199, 76},
    {247, 208, 44},  {249, 85, 135},  {150, 217, 214}, {111, 53, 252},
    {112, 87, 70},   {214, 133, 173},
};
static u32 tipoCor(u8 t) {
    const u8 *c = TIPO_RGB[t % NUM_TIPOS];
    return C2D_Color32(c[0], c[1], c[2], 255);
}

static const u16 GEN_START[9] = {1, 152, 252, 387, 494, 650, 722, 810, 899};
static const char *GEN_NOME[9] = {"Kanto", "Johto", "Hoenn", "Sinnoh", "Unova",
                                  "Kalos", "Alola", "Galar", "Paldea"};
static const char *ORDEM_NOME[3] = {"Dex", "Nome", "Total"};

enum { M_LISTA, M_PAGINA, M_BUSCA, M_FILTRO, M_MENU, M_GERACAO };
enum { ABA_FORMAS, ABA_GOLPES, ABA_ITENS, ABA_MAIS, NUM_ABAS };
static const char *ABA_NOME[NUM_ABAS] = {"Formas", "Golpes", "Itens", "Mais"};

static int modo = M_LISTA;
static int retornoModo = M_LISTA; /* p/ onde B volta de busca/filtro/menu */
static int formaIdx = 0;          /* 0 = base, 1..n = formas da especie */
static int aba = ABA_FORMAS;
static int abaScroll = 0;
static int formaScroll = 0;
static int needConfirmExit = 0;
static int ajudaFixa = 0;   /* ajuda aberta pelo botao/menu */
static int ajudaSelect = 0; /* ajuda enquanto SELECT esta segurado */
static char msg[96] = "";
static u32 msgColor;
static int romfsOk = 0;

/* --- Lista filtrada/ordenada (a grade mostra ESTA lista) --- */
static u16 lista[1025];
static int listaCount = 0;
static int selPos = 0;       /* posicao do selecionado dentro da lista */
static int listaVersao = 0;  /* muda a cada reconstrucao (invalida cache) */
static char buscaTexto[24] = "";
static int filtroGen = 0;    /* 0 = todas, 1..9 */
static int filtroTipo = -1;  /* -1 = todos, 0..17 */
static int ordenacao = 0;    /* 0 Dex, 1 Nome, 2 Total (desc) */

static u16 selDex(void) {
    if (listaCount <= 0 || selPos < 0 || selPos >= listaCount) return 0;
    return lista[selPos];
}

static void setMsg(const char *m, u32 color) {
    snprintf(msg, sizeof(msg), "%s", m);
    msgColor = color;
}

/* Normaliza para busca: so letras/numeros, maiusculas. Assim
 * "mrmime" acha "Mr. Mime" e "farfetchd" acha "Farfetch'd". */
static void normalizar(const char *src, char *dst, int dstSize) {
    int n = 0;
    for (int i = 0; src[i] != '\0' && n < dstSize - 1; i++) {
        char c = src[i];
        if (c >= 'a' && c <= 'z') c = (char)(c - 'a' + 'A');
        if ((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9')) dst[n++] = c;
    }
    dst[n] = '\0';
}

static int casaBusca(const PokeInfo *p) {
    char q[32], nome[32], num[8];
    if (buscaTexto[0] == '\0') return 1;
    normalizar(buscaTexto, q, (int)sizeof(q));
    if (q[0] == '\0') return 1;
    normalizar(p->nome, nome, (int)sizeof(nome));
    if (strstr(nome, q) != NULL) return 1;
    snprintf(num, sizeof(num), "%d", (int)p->dex);
    return strstr(num, q) != NULL;
}

static int cmpLista(const void *a, const void *b) {
    const PokeInfo *pa = pokedex_por_numero(*(const u16 *)a);
    const PokeInfo *pb = pokedex_por_numero(*(const u16 *)b);
    if (pa == NULL || pb == NULL) return 0;
    if (ordenacao == 1) {
        int c = strcmp(pa->nome, pb->nome);
        if (c != 0) return c;
    } else if (ordenacao == 2) {
        int d = (int)poke_total(pb) - (int)poke_total(pa);
        if (d != 0) return d;
    }
    return (int)pa->dex - (int)pb->dex;
}

/* Reconstroi a lista a partir de busca+filtros+ordenacao.
 * Se manterDex estiver na nova lista, o cursor vai para ele;
 * senao vai para o inicio. Invalida o cache da grade. */
static void reconstruirLista(u16 manterDex) {
    listaCount = 0;
    for (int i = 0; i < (int)POKEDEX_COUNT; i++) {
        const PokeInfo *p = &POKEDEX[i];
        if (filtroGen != 0 && (int)dex_para_gen(p->dex) != filtroGen) continue;
        if (filtroTipo >= 0 && p->tipo1 != filtroTipo && p->tipo2 != filtroTipo) continue;
        if (!casaBusca(p)) continue;
        lista[listaCount++] = p->dex;
    }
    if (ordenacao != 0 && listaCount > 1) {
        qsort(lista, (size_t)listaCount, sizeof(u16), cmpLista);
    }
    selPos = 0;
    if (manterDex != 0) {
        for (int i = 0; i < listaCount; i++) {
            if (lista[i] == manterDex) { selPos = i; break; }
        }
    }
    listaVersao++;
}

static void selecionarPos(int pos) {
    if (listaCount <= 0) { selPos = 0; return; }
    if (pos < 0) pos = 0;
    if (pos >= listaCount) pos = listaCount - 1;
    if (pos != selPos) {
        selPos = pos;
        formaIdx = 0;
        formaScroll = 0;
        abaScroll = 0;
        msg[0] = '\0';
    }
    needConfirmExit = 0;
}

/* --- Formas da especie (base = 0, depois as formas da base) --- */
#define MAX_FORMAS_DEX 24
static int contemTexto(const char *texto, const char *trecho) {
    return strstr(texto, trecho) != NULL;
}
/* Ordem de exibicao: outras formas, depois Mega, depois
 * Gigantamax (Charizard: Normal, Mega X, Mega Y, Gigantamax,
 * como no mockup; na tabela o Gigantamax vem primeiro). */
static int rankForma(const PokeForma *f) {
    if (contemTexto(f->nome, "Gigantamax")) return 2;
    if (contemTexto(f->nome, " Mega") || contemTexto(f->nome, "Mega ")) return 1;
    return 0;
}
static int formasDaEspecie(u16 dex, int *idx, int max) {
    int n = 0;
    for (int i = 0; i < (int)POKE_FORMAS_COUNT && n < max; i++) {
        if (POKE_FORMAS[i].dex == dex) idx[n++] = i;
    }
    for (int i = 1; i < n; i++) { /* insertion sort estavel por rank */
        int v = idx[i], j = i - 1;
        while (j >= 0 && rankForma(&POKE_FORMAS[idx[j]]) > rankForma(&POKE_FORMAS[v])) {
            idx[j + 1] = idx[j];
            j--;
        }
        idx[j + 1] = v;
    }
    return n;
}
static int numFormas(u16 dex) {
    int idx[MAX_FORMAS_DEX];
    return formasDaEspecie(dex, idx, MAX_FORMAS_DEX);
}

/* Visao unificada base/forma para desenhar resumo e pagina. */
typedef struct {
    const char *nome;
    u8 tipo1, tipo2;
    const char *hab1, *hab2, *habH;
    u8 stats[6];
    const char *golpes[4];
    int gen;
    const char *evol;
    const PokeSet *single, *duplas;
} Vista;

static int vistaAtual(Vista *v) {
    u16 dex = selDex();
    const PokeInfo *p = (dex != 0) ? pokedex_por_numero(dex) : NULL;
    if (p == NULL) return 0;
    if (formaIdx > 0) {
        int idx[MAX_FORMAS_DEX];
        int n = formasDaEspecie(dex, idx, MAX_FORMAS_DEX);
        if (formaIdx <= n) {
            const PokeForma *f = &POKE_FORMAS[idx[formaIdx - 1]];
            v->nome = f->nome; v->tipo1 = f->tipo1; v->tipo2 = f->tipo2;
            v->hab1 = f->hab1; v->hab2 = f->hab2; v->habH = f->habH;
            v->stats[0] = f->hp; v->stats[1] = f->atk; v->stats[2] = f->def;
            v->stats[3] = f->spa; v->stats[4] = f->spd; v->stats[5] = f->spe;
            for (int i = 0; i < 4; i++) v->golpes[i] = f->golpes[i];
            v->gen = f->gen;
            v->evol = f->evol;
            v->single = &f->single; v->duplas = &f->duplas;
            return 1;
        }
        formaIdx = 0;
    }
    {
        const PokeGuia *g = guia_por_numero(dex);
        v->nome = p->nome; v->tipo1 = p->tipo1; v->tipo2 = p->tipo2;
        v->hab1 = p->hab1; v->hab2 = p->hab2; v->habH = p->habH;
        v->stats[0] = p->hp; v->stats[1] = p->atk; v->stats[2] = p->def;
        v->stats[3] = p->spa; v->stats[4] = p->spd; v->stats[5] = p->spe;
        for (int i = 0; i < 4; i++) v->golpes[i] = p->golpes[i];
        v->gen = dex_para_gen(dex);
        v->evol = (g != NULL) ? g->evol : "";
        v->single = (g != NULL) ? &g->single : NULL;
        v->duplas = (g != NULL) ? &g->duplas : NULL;
    }
    return 1;
}
static int vistaTotal(const Vista *v) {
    int t = 0;
    for (int i = 0; i < 6; i++) t += v->stats[i];
    return t;
}
/* Rotulo curto da forma para os chips: "Charizard Mega X" -> "Mega X",
 * "Meowth de Alola" -> "Alola". */
static void rotuloFormaCurto(u16 dex, const PokeForma *f, char *dst, int dstSize) {
    const PokeInfo *p = pokedex_por_numero(dex);
    const char *s = f->nome;
    if (p != NULL && strncmp(s, p->nome, strlen(p->nome)) == 0) {
        s += strlen(p->nome);
        while (*s == ' ') s++;
    }
    if (strncmp(s, "de ", 3) == 0) s += 3;
    if (*s == '\0') s = f->nome;
    snprintf(dst, (size_t)dstSize, "%s", s);
}

/* --- Interface grafica (citro2d) --- */
static C3D_RenderTarget *topTarget = NULL;
static C3D_RenderTarget *botTarget = NULL;
static C2D_SpriteSheet sheet = NULL;
static C2D_Image imgTop;
static C2D_Image imgBot;
/* Logo Team Darkness Metal (2026-12-29): 3a imagem do atlas
 * gfx/sprites.t3s, AO FIM da lista para nao deslocar os indices
 * dos fundos (0 = top, 1 = bottom, 2 = logo 400x240). */
static C2D_Image imgLogoTeam;
static int bgOk = 0;
static int logoTeamOk = 0;
static C2D_TextBuf textBuf = NULL;
/* Profundidades da UI: no citro2d, z maior fica na frente e a ordem
 * das chamadas nao corrige. Texto normal (0.75) fica acima de sprite
 * (0.6), selos da grade (0.65) e molduras; dialogos sobem painel e
 * texto acima do overlay escuro (0.85) e restauram ao sair. */
static float uiPainelZ = 0.2f;
static float uiTextoZ = 0.75f;

static float larguraTexto(const char *texto, float escala) {
    C2D_Text t;
    float w = 0.0f, h = 0.0f;
    if (textBuf == NULL) return (float)strlen(texto) * 15.0f * escala;
    C2D_TextBufClear(textBuf);
    C2D_TextParse(&t, textBuf, texto);
    C2D_TextOptimize(&t);
    C2D_TextGetDimensions(&t, escala, escala, &w, &h);
    return w;
}
static void desenharTexto(const char *texto, float x, float y, float escala, u32 cor) {
    C2D_Text t;
    if (textBuf == NULL || texto[0] == '\0') return;
    C2D_TextBufClear(textBuf);
    C2D_TextParse(&t, textBuf, texto);
    C2D_TextOptimize(&t);
    C2D_DrawText(&t, C2D_WithColor, x, y, uiTextoZ, escala, escala, cor);
}
static void desenharTextoCentro(const char *texto, float cx, float y, float escala, u32 cor) {
    desenharTexto(texto, cx - larguraTexto(texto, escala) / 2.0f, y, escala, cor);
}
static void desenharTextoDireita(const char *texto, float xDir, float y, float escala, u32 cor) {
    desenharTexto(texto, xDir - larguraTexto(texto, escala), y, escala, cor);
}
/* Centralizado, encolhendo a fonte ate caber em maxW. */
static void desenharTextoCentroFit(const char *texto, float cx, float y,
                                   float maxW, float escala, u32 cor) {
    while (escala > 0.30f && larguraTexto(texto, escala) > maxW) escala -= 0.03f;
    desenharTextoCentro(texto, cx, y, escala, cor);
}
/* Alinhado a esquerda, encolhendo a fonte ate caber em maxW. */
static void desenharTextoFitEsq(const char *texto, float x, float y,
                                float maxW, float escala, u32 cor) {
    while (escala > 0.28f && larguraTexto(texto, escala) > maxW) escala -= 0.03f;
    desenharTexto(texto, x, y, escala, cor);
}
static void moldura(float x, float y, float w, float h, u32 cor, float esp) {
    float z = uiPainelZ + 0.48f;
    if (z > 0.93f) z = 0.93f;
    C2D_DrawRectSolid(x, y, z, w, esp, cor);
    C2D_DrawRectSolid(x, y + h - esp, z, w, esp, cor);
    C2D_DrawRectSolid(x, y, z, esp, h, cor);
    C2D_DrawRectSolid(x + w - esp, y, z, esp, h, cor);
}
static void painel(float x, float y, float w, float h, u32 fill, u32 borda) {
    C2D_DrawRectSolid(x, y, uiPainelZ, w, h, fill);
    moldura(x, y, w, h, borda, 1.0f);
}
static void botao(float x, float y, float w, float h, const char *rotulo, int ativo) {
    painel(x, y, w, h, ativo ? COL_PURPLE : COL_PANEL2, ativo ? COL_CYAN : COL_LINE);
    desenharTextoCentroFit(rotulo, x + w / 2.0f, y + h / 2.0f - 7.0f, w - 6.0f,
                           0.48f, COL_WHITE);
}
static float pilulaTipo(float x, float y, u8 tipo) {
    char rot[20];
    float w;
    snprintf(rot, sizeof(rot), "%s", TIPO_NOMES[tipo % NUM_TIPOS]);
    w = larguraTexto(rot, 0.42f) + 16.0f;
    C2D_DrawRectSolid(x, y, 0.4f, w, 17.0f, tipoCor(tipo));
    desenharTextoCentro(rot, x + w / 2.0f, y + 2.0f, 0.42f, COL_DARKTXT);
    return w;
}
static void pilulasTiposCentro(float cx, float y, u8 tipo1, u8 tipo2) {
    float w1 = larguraTexto(TIPO_NOMES[tipo1 % NUM_TIPOS], 0.42f) + 16.0f;
    float w2 = (tipo2 != T_NENHUM)
                   ? larguraTexto(TIPO_NOMES[tipo2 % NUM_TIPOS], 0.42f) + 16.0f + 5.0f
                   : 0.0f;
    float x = cx - (w1 + w2) / 2.0f;
    x += pilulaTipo(x, y, tipo1) + 5.0f;
    if (tipo2 != T_NENHUM) pilulaTipo(x, y, tipo2);
}
static void cabecalho(float largura, const char *titulo, const char *sub) {
    C2D_DrawRectSolid(0.0f, 0.0f, 0.15f, largura, 34.0f, C2D_Color32(13, 8, 31, 245));
    C2D_DrawRectSolid(0.0f, 34.0f, 0.15f, largura, 2.0f, COL_PURPLE);
    {
        float escala = 0.62f;
        float livre = largura - 20.0f -
                      ((sub != NULL && sub[0] != '\0') ? larguraTexto(sub, 0.45f) + 12.0f : 0.0f);
        while (escala > 0.34f && larguraTexto(titulo, escala) > livre) escala -= 0.03f;
        desenharTexto(titulo, 10.0f, 6.0f, escala, COL_WHITE);
    }
    if (sub != NULL && sub[0] != '\0') {
        desenharTextoDireita(sub, largura - 10.0f, 10.0f, 0.45f, COL_GRAY);
    }
}
static void rodape(float largura, const char *texto, u32 cor) {
    C2D_DrawRectSolid(0.0f, 218.0f, 0.15f, largura, 22.0f, C2D_Color32(11, 7, 27, 245));
    C2D_DrawRectSolid(0.0f, 218.0f, 0.15f, largura, 1.0f, COL_LINE);
    desenharTextoCentroFit(texto, largura / 2.0f, 221.0f, largura - 12.0f, 0.42f, cor);
}

/* --- Sprites: cache da pagina da grade + sprite grande ---
 * GRADE_MAX_SPRITES = GRID_PER_PAGE (6x5 = 30). Cada um pre-reduzido
 * a 48px (textura 64x64 = 16 KB; pagina = ~480 KB). O cache so e
 * recarregado quando a pagina OU a lista (busca/filtro/ordem)
 * muda — mover o cursor dentro da pagina nao decodifica nada. */
#define GRID_COLS 6
#define GRID_ROWS 5
#define GRID_PER_PAGE (GRID_COLS * GRID_ROWS)
#define GRADE_MAX_SPRITES 30
#define GRADE_SPRITE_MAX 48
static Sprite gradeSprites[GRADE_MAX_SPRITES];
static int gradeSpritesPagina = -1;
static int gradeSpritesVersao = -1;
static Sprite spriteGrande;
static u16 spriteGrandeDex = 0;
static int spriteGrandeForma = -1; /* -1 base, >=0 indice global da forma */
static int spriteGrandeEhBase = 1; /* 1 = mostrando sprite da base (avisar) */

static int paginaAtual(void) {
    if (listaCount <= 0) return 0;
    return selPos / GRID_PER_PAGE;
}
static int totalPaginas(void) {
    if (listaCount <= 0) return 1;
    return (listaCount + GRID_PER_PAGE - 1) / GRID_PER_PAGE;
}

static void carregarPaginaGrade(void) {
    int pagina = paginaAtual();
    int base, i;
    if (gradeSpritesPagina == pagina && gradeSpritesVersao == listaVersao) return;
    for (i = 0; i < GRADE_MAX_SPRITES; i++) sprite_liberar(&gradeSprites[i]);
    base = pagina * GRID_PER_PAGE;
    for (i = 0; i < GRADE_MAX_SPRITES; i++) {
        int pos = base + i;
        if (pos >= listaCount) break;
        sprite_carregar_reduzido(lista[pos], &gradeSprites[i], GRADE_SPRITE_MAX);
    }
    gradeSpritesPagina = pagina;
    gradeSpritesVersao = listaVersao;
}

/* Sprite em cache para a posicao `pos` da lista filtrada (NULL se
 * fora da pagina atual ou sem sprite). */
static const Sprite *spriteDaGrade(int pos) {
    int idx;
    if (gradeSpritesPagina != paginaAtual() || gradeSpritesVersao != listaVersao) return NULL;
    idx = pos - gradeSpritesPagina * GRID_PER_PAGE;
    if (idx < 0 || idx >= GRADE_MAX_SPRITES) return NULL;
    if (gradeSprites[idx].ok == 0) return NULL;
    return &gradeSprites[idx];
}

/* Garante o sprite grande (96px) do selecionado; so recarrega
 * quando o selecionado muda. */
static void garantirSpriteGrande(void) {
    u16 dex = selDex();
    int formaGlobal = -1;
    if (formaIdx > 0 && dex != 0) {
        int idx[MAX_FORMAS_DEX];
        int n = formasDaEspecie(dex, idx, MAX_FORMAS_DEX);
        if (formaIdx <= n) formaGlobal = idx[formaIdx - 1];
    }
    if (dex == spriteGrandeDex && formaGlobal == spriteGrandeForma) return;
    sprite_liberar(&spriteGrande);
    spriteGrandeDex = dex;
    spriteGrandeForma = formaGlobal;
    spriteGrandeEhBase = 1;
    if (dex == 0) return;
    if (formaGlobal >= 0 && sprite_carregar_forma(formaGlobal, &spriteGrande)) {
        spriteGrandeEhBase = 0;
        return;
    }
    sprite_carregar(dex, &spriteGrande);
}

static void desenharEmblema(u8 tipo, float cx, float cy, float raio) {
    C2D_DrawCircleSolid(cx, cy, 0.6f, raio, tipoCor(tipo));
    C2D_DrawCircleSolid(cx, cy, 0.7f, raio * 0.45f, COL_WHITE);
    C2D_DrawCircleSolid(cx, cy, 0.8f, raio * 0.2f, C2D_Color32(30, 30, 30, 255));
}
static void desenharSprite(const Sprite *sp, u8 tipo, float cx, float cy, float tamanho) {
    if (sp != NULL && sp->ok != 0 && sp->img.subtex != NULL) {
        C2D_Image img = sp->img;
        float w = (float)img.subtex->width;
        float h = (float)img.subtex->height;
        float maior = (w > h) ? w : h;
        float s = (maior > 0.0f) ? tamanho / maior : 1.0f;
        C2D_DrawImageAt(img, cx - (w * s) / 2.0f, cy - (h * s) / 2.0f, 0.6f, NULL, s, s);
        return;
    }
    desenharEmblema(tipo, cx, cy, tamanho / 2.0f);
}

/* Geometria da grade (tela de baixo) — uma fonte so para desenho
 * e toque. Celula 48x35, sprite de 40px centrado; a grade ocupa
 * x=3..301 e a barrinha lateral de rolagem fica em x=305..316,
 * sem apertar os sprites (pedido do Guigo, 2026-12-11). */
#define GRADE_X0 3.0f
#define GRADE_Y0 26.0f
#define GRADE_CW 50.0f
#define GRADE_CH 37.0f
#define GRADE_CELL_W 48.0f
#define GRADE_CELL_H 35.0f
#define GRADE_SPRITE_TAM 40.0f
/* Barrinha lateral: trilho na altura da grade (5 linhas). */
#define BARRA_X 305.0f
#define BARRA_Y GRADE_Y0
#define BARRA_W 11.0f
#define BARRA_H (GRID_ROWS * GRADE_CH - 2.0f)
static void retCelula(int i, float *x, float *y) {
    *x = GRADE_X0 + (float)(i % GRID_COLS) * GRADE_CW;
    *y = GRADE_Y0 + (float)(i / GRID_COLS) * GRADE_CH;
}
/* Botoes de acao da lista (Buscar/Filtrar/Geracao/Ajuda). */
static const char *BOTAO_LISTA[4] = {"Buscar", "Filtrar", "Geracao", "Ajuda"};
static void retBotaoLista(int i, float *x, float *y, float *w, float *h) {
    *x = 5.0f + (float)i * 78.0f; *y = 214.0f; *w = 74.0f; *h = 22.0f;
}
static void retAba(int i, float *x, float *y, float *w, float *h) {
    *x = 8.0f + (float)i * 78.0f; *y = 40.0f; *w = 72.0f; *h = 24.0f;
}
#define FORMA_ROW_Y0 76.0f
#define FORMA_ROW_H 22.0f
#define FORMA_VISIVEIS 6

static void textoStatusFiltro(char *dst, int dstSize) {
    char gen[16], tipo[20];
    if (filtroGen == 0) snprintf(gen, sizeof(gen), "todas");
    else snprintf(gen, sizeof(gen), "%d (%s)", filtroGen, GEN_NOME[filtroGen - 1]);
    if (filtroTipo < 0) snprintf(tipo, sizeof(tipo), "todos");
    else snprintf(tipo, sizeof(tipo), "%s", TIPO_NOMES[filtroTipo]);
    if (buscaTexto[0] != '\0') {
        snprintf(dst, (size_t)dstSize, "Busca \"%s\" | Gen: %s | Tipo: %s",
                 buscaTexto, gen, tipo);
    } else {
        snprintf(dst, (size_t)dstSize, "Gen: %s | Tipo: %s | Ordem: %s",
                 gen, tipo, ORDEM_NOME[ordenacao]);
    }
}

/* --- Tela de cima da lista: selecionado grande (Opcao A) --- */
static void desenharListaTopo(void) {
    Vista v;
    char sub[64], buf[128];
    if (filtroGen != 0) {
        snprintf(sub, sizeof(sub), "%s - Gen %d", GEN_NOME[filtroGen - 1], filtroGen);
    } else if (buscaTexto[0] != '\0') {
        snprintf(sub, sizeof(sub), "Busca: %s", buscaTexto);
    } else {
        snprintf(sub, sizeof(sub), "Nacional 1-1025");
    }
    cabecalho(400.0f, "Pokedex 3DS Edition v" APP_VERSAO, sub);
    if (!vistaAtual(&v)) {
        painel(10.0f, 44.0f, 380.0f, 164.0f, COL_PANEL, COL_PURPLE);
        desenharTextoCentro("Nenhum Pokemon encontrado.", 200.0f, 96.0f, 0.6f, COL_YELLOW);
        desenharTextoCentro("Ajuste a busca ou os filtros (Y / START).",
                            200.0f, 124.0f, 0.48f, COL_GRAY);
        rodape(400.0f, "Y: buscar   START: menu   B: sair", COL_GRAY);
        return;
    }
    /* Painel esquerdo: sprite grande + numero + nome + tipos. */
    painel(10.0f, 44.0f, 140.0f, 164.0f, COL_PANEL, COL_PURPLE);
    C2D_DrawCircleSolid(80.0f, 99.0f, 0.25f, 45.0f, C2D_Color32(42, 25, 82, 255));
    desenharSprite(&spriteGrande, v.tipo1, 80.0f, 99.0f, 88.0f);
    snprintf(buf, sizeof(buf), "#%04d", (int)selDex());
    desenharTextoCentro(buf, 80.0f, 148.0f, 0.48f, COL_CYAN);
    desenharTextoCentroFit(v.nome, 80.0f, 163.0f, 132.0f, 0.66f, COL_WHITE);
    pilulasTiposCentro(80.0f, 186.0f, v.tipo1, v.tipo2);
    if (formaIdx > 0 && spriteGrandeEhBase) {
        desenharTextoCentro("(sprite da especie base)", 80.0f, 203.0f, 0.34f, COL_GRAY);
    }
    /* Painel direito: dados + formas disponiveis + status. */
    painel(160.0f, 44.0f, 230.0f, 164.0f, COL_PANEL, COL_LINE);
    desenharTexto("Selecionado", 175.0f, 50.0f, 0.48f, COL_GRAY);
    snprintf(buf, sizeof(buf), "Geracao %d (%s)  |  Total %d",
             v.gen, (v.gen >= 1 && v.gen <= 9) ? GEN_NOME[v.gen - 1] : "?",
             vistaTotal(&v));
    desenharTextoFitEsq(buf, 175.0f, 68.0f, 204.0f, 0.5f, COL_WHITE);
    snprintf(buf, sizeof(buf), "Hab: %s%s%s%s%s", v.hab1,
             (v.hab2[0] != '\0') ? " / " : "", v.hab2,
             (v.habH[0] != '\0') ? " | Oculta: " : "", v.habH);
    desenharTextoFitEsq(buf, 175.0f, 86.0f, 204.0f, 0.46f, COL_GRAY);
    desenharTexto("Formas disponiveis", 175.0f, 106.0f, 0.52f, COL_WHITE);
    {
        int idx[MAX_FORMAS_DEX];
        int n = formasDaEspecie(selDex(), idx, MAX_FORMAS_DEX);
        int mostrar = n + 1;
        if (mostrar > 4) mostrar = 4;
        for (int i = 0; i < mostrar; i++) {
            float x = 175.0f + (float)(i % 2) * 104.0f;
            float y = 126.0f + (float)(i / 2) * 28.0f;
            char rot[40];
            if (i == 0) {
                snprintf(rot, sizeof(rot), "Normal");
            } else {
                rotuloFormaCurto(selDex(), &POKE_FORMAS[idx[i - 1]], rot, (int)sizeof(rot));
            }
            botao(x, y, 96.0f, 24.0f, rot, formaIdx == i);
        }
        if (n + 1 > 4) {
            snprintf(buf, sizeof(buf), "+%d formas na pagina (aba Formas)", n + 1 - 4);
            desenharTexto(buf, 175.0f, 182.0f, 0.42f, COL_CYAN);
        }
    }
    textoStatusFiltro(buf, (int)sizeof(buf));
    desenharTextoFitEsq(buf, 175.0f, 196.0f, 204.0f, 0.40f, COL_GRAY);
    if (msg[0] != '\0') rodape(400.0f, msg, msgColor);
    else rodape(400.0f, "D-pad: mover   A: pagina   L/R: rolar grade   B: voltar",
                COL_GRAY);
}

/* --- Tela de baixo da lista: grade de toque 6x5 --- */
static void desenharListaBaixo(void) {
    char buf[64];
    C2D_DrawRectSolid(0.0f, 0.0f, 0.15f, 320.0f, 24.0f, C2D_Color32(13, 8, 31, 245));
    C2D_DrawRectSolid(0.0f, 24.0f, 0.15f, 320.0f, 2.0f, COL_PURPLE);
    desenharTexto("Escolha um Pokemon", 8.0f, 3.0f, 0.55f, COL_WHITE);
    snprintf(buf, sizeof(buf), "Pagina %d/%d - %d", paginaAtual() + 1,
             totalPaginas(), listaCount);
    desenharTextoDireita(buf, 312.0f, 5.0f, 0.45f, COL_GRAY);
    /* Fundos das celulas primeiro (o sprite pode transbordar). */
    for (int i = 0; i < GRID_PER_PAGE; i++) {
        float x, y;
        retCelula(i, &x, &y);
        painel(x, y, GRADE_CELL_W, GRADE_CELL_H, COL_PANEL2, COL_LINE);
    }
    for (int i = 0; i < GRID_PER_PAGE; i++) {
        int pos = paginaAtual() * GRID_PER_PAGE + i;
        float x, y;
        if (pos >= listaCount) break;
        retCelula(i, &x, &y);
        {
            const PokeInfo *p = pokedex_por_numero(lista[pos]);
            float cx = x + GRADE_CELL_W / 2.0f;
            float cy = y + GRADE_CELL_H / 2.0f - 2.0f;
            if (p == NULL) continue;
            desenharSprite(spriteDaGrade(pos), p->tipo1, cx, cy, GRADE_SPRITE_TAM);
            /* Numero sobre selo escuro, canto inferior da celula. */
            C2D_DrawRectSolid(x + 2.0f, y + GRADE_CELL_H - 12.0f, 0.65f,
                              31.0f, 10.0f, C2D_Color32(7, 5, 18, 200));
            snprintf(buf, sizeof(buf), "%03d", (int)p->dex);
            desenharTextoCentro(buf, x + 17.5f, y + GRADE_CELL_H - 11.0f, 0.36f, COL_GRAY);
            if (pos == selPos) {
                moldura(x - 2.0f, y - 2.0f, GRADE_CELL_W + 4.0f,
                        GRADE_CELL_H + 4.0f, COL_CYAN, 3.0f);
                moldura(x, y, GRADE_CELL_W, GRADE_CELL_H, COL_YELLOW, 1.0f);
            }
        }
    }
    /* Barrinha lateral de rolagem: trilho + cursor proporcional
     * a pagina atual. Tocavel/arrastavel (ver tocarBarraRolagem). */
    painel(BARRA_X, BARRA_Y, BARRA_W, BARRA_H, COL_PANEL, COL_LINE);
    {
        int paginas = totalPaginas();
        float cursorH, cursorY;
        if (paginas <= 1 || listaCount <= 0) {
            cursorH = BARRA_H - 4.0f;
            cursorY = BARRA_Y + 2.0f;
        } else {
            cursorH = BARRA_H * (float)GRID_PER_PAGE / (float)listaCount;
            if (cursorH < 20.0f) cursorH = 20.0f;
            if (cursorH > BARRA_H - 4.0f) cursorH = BARRA_H - 4.0f;
            cursorY = BARRA_Y + (BARRA_H - cursorH) *
                      (float)paginaAtual() / (float)(paginas - 1);
        }
        C2D_DrawRectSolid(BARRA_X + 2.0f, cursorY, 0.5f,
                          BARRA_W - 4.0f, cursorH,
                          (paginas <= 1) ? COL_LINE : COL_PURPLE);
        moldura(BARRA_X + 2.0f, cursorY, BARRA_W - 4.0f, cursorH,
                COL_CYAN, 1.0f);
    }
    for (int i = 0; i < 4; i++) {
        float x, y, w, h;
        retBotaoLista(i, &x, &y, &w, &h);
        botao(x, y, w, h, BOTAO_LISTA[i], i == 0);
    }
}

/* --- Pagina do Pokemon --- */
static void desenharPaginaTopo(void) {
    Vista v;
    char titulo[64], buf[128];
    if (!vistaAtual(&v)) return;
    snprintf(titulo, sizeof(titulo), "#%04d  %s", (int)selDex(), v.nome);
    cabecalho(400.0f, titulo, "Pagina do Pokemon");
    /* Esquerda: sprite grande + forma atual. */
    painel(10.0f, 44.0f, 132.0f, 164.0f, COL_PANEL, COL_PURPLE);
    C2D_DrawCircleSolid(76.0f, 101.0f, 0.25f, 49.0f, C2D_Color32(43, 26, 84, 255));
    desenharSprite(&spriteGrande, v.tipo1, 76.0f, 101.0f, 92.0f);
    if (formaIdx == 0) snprintf(buf, sizeof(buf), "Forma: Normal");
    else {
        int idx[MAX_FORMAS_DEX];
        int n = formasDaEspecie(selDex(), idx, MAX_FORMAS_DEX);
        char rot[40] = "";
        if (formaIdx <= n) rotuloFormaCurto(selDex(), &POKE_FORMAS[idx[formaIdx - 1]],
                                            rot, (int)sizeof(rot));
        snprintf(buf, sizeof(buf), "Forma: %s", rot);
    }
    desenharTextoCentroFit(buf, 76.0f, 154.0f, 124.0f, 0.48f, COL_CYAN);
    if (formaIdx > 0 && spriteGrandeEhBase) {
        desenharTextoCentro("(sprite da especie base)", 76.0f, 170.0f, 0.36f, COL_GRAY);
    }
    desenharTextoCentro("X: trocar forma", 76.0f, 186.0f, 0.44f, COL_GRAY);
    /* Direita: tipos, habilidades, status com barras + total. */
    painel(152.0f, 44.0f, 238.0f, 164.0f, COL_PANEL, COL_LINE);
    {
        float x = 166.0f;
        x += pilulaTipo(x, 54.0f, v.tipo1) + 5.0f;
        if (v.tipo2 != T_NENHUM) pilulaTipo(x, 54.0f, v.tipo2);
    }
    desenharTexto("Habilidades", 166.0f, 78.0f, 0.48f, COL_GRAY);
    snprintf(buf, sizeof(buf), "%s%s%s", v.hab1,
             (v.hab2[0] != '\0') ? " / " : "", v.hab2);
    if (buf[0] == '\0') snprintf(buf, sizeof(buf), "(sem habilidade na base)");
    desenharTextoFitEsq(buf, 166.0f, 94.0f, 212.0f, 0.52f, COL_WHITE);
    if (v.habH[0] != '\0') {
        snprintf(buf, sizeof(buf), "Oculta: %s", v.habH);
        desenharTextoFitEsq(buf, 166.0f, 110.0f, 212.0f, 0.46f, COL_GRAY);
    }
    desenharTexto("Status base", 166.0f, 128.0f, 0.48f, COL_GRAY);
    snprintf(buf, sizeof(buf), "Total %d", vistaTotal(&v));
    desenharTextoDireita(buf, 378.0f, 128.0f, 0.52f, COL_YELLOW);
    {
        static const char *nomes[6] = {"HP", "Atq", "Def", "SpA", "SpD", "Vel"};
        static const u8 cores[6][3] = {{82, 230, 142}, {255, 112, 112}, {255, 190, 82},
                                       {112, 190, 255}, {112, 255, 205}, {255, 225, 92}};
        for (int i = 0; i < 6; i++) {
            float y = 146.0f + (float)i * 10.5f;
            float bw = 150.0f;
            float fw = bw * (float)v.stats[i] / 255.0f;
            if (fw < 4.0f) fw = 4.0f;
            desenharTexto(nomes[i], 166.0f, y - 2.0f, 0.44f, COL_GRAY);
            snprintf(buf, sizeof(buf), "%d", (int)v.stats[i]);
            desenharTextoDireita(buf, 224.0f, y - 2.0f, 0.44f, COL_WHITE);
            C2D_DrawRectSolid(228.0f, y, 0.3f, bw, 8.0f, C2D_Color32(45, 35, 76, 255));
            C2D_DrawRectSolid(228.0f, y, 0.35f, fw, 8.0f,
                              C2D_Color32(cores[i][0], cores[i][1], cores[i][2], 255));
        }
    }
    rodape(400.0f, "B: voltar   X: forma   D-pad esq/dir: aba   SELECT: ajuda", COL_GRAY);
}

/* Linhas de conteudo das abas Golpes/Itens/Mais. */
#define MAX_LINHAS_ABA 64
typedef struct { char texto[96]; u32 cor; } LinhaAba;
static LinhaAba linhasAba[MAX_LINHAS_ABA];
static int linhasAbaCount = 0;

static void addLinhaAba(u32 cor, const char *fmt, ...) {
    va_list ap;
    if (linhasAbaCount >= MAX_LINHAS_ABA) return;
    va_start(ap, fmt);
    vsnprintf(linhasAba[linhasAbaCount].texto, sizeof(linhasAba[0].texto), fmt, ap);
    va_end(ap);
    linhasAba[linhasAbaCount].cor = cor;
    linhasAbaCount++;
}
/* Quebra texto longo em linhas de ate maxChars (por palavra). */
static void addLinhaWrap(u32 cor, const char *texto, int maxChars) {
    char linha[96] = "";
    const char *p = texto;
    if (texto == NULL || texto[0] == '\0') return;
    while (*p != '\0') {
        const char *esp = strchr(p, ' ');
        int tamPalavra = esp ? (int)(esp - p) : (int)strlen(p);
        if (tamPalavra > maxChars) tamPalavra = maxChars;
        if (linha[0] != '\0' && (int)strlen(linha) + 1 + tamPalavra > maxChars) {
            addLinhaAba(cor, "%s", linha);
            linha[0] = '\0';
        }
        if (linha[0] != '\0') strcat(linha, " ");
        strncat(linha, p, (size_t)tamPalavra);
        p += tamPalavra;
        while (*p == ' ') p++;
    }
    if (linha[0] != '\0') addLinhaAba(cor, "%s", linha);
}
static void addSetLinhas(const char *titulo, const PokeSet *s) {
    char buf[160];
    if (s == NULL) {
        addLinhaAba(COL_RED, "%s: sem set na base.", titulo);
        return;
    }
    addLinhaAba(COL_YELLOW, "%s %s", titulo,
                (s->sugestao != 0) ? "(SUGESTAO)" : "(consagrado)");
    snprintf(buf, sizeof(buf), "Item: %s | Hab: %s",
             (s->item[0] != '\0') ? s->item : "nenhum", s->hab);
    addLinhaWrap(COL_WHITE, buf, 42);
    addLinhaAba(COL_WHITE, "Nature: %s", s->nature);
    snprintf(buf, sizeof(buf), "Golpes: %s, %s, %s, %s",
             s->golpes[0], s->golpes[1], s->golpes[2], s->golpes[3]);
    addLinhaWrap(COL_WHITE, buf, 42);
}

static void construirLinhasAba(void) {
    Vista v;
    char buf[192];
    linhasAbaCount = 0;
    if (!vistaAtual(&v)) return;
    if (aba == ABA_GOLPES) {
        addLinhaAba(COL_CYAN, "Golpes em destaque");
        for (int i = 0; i < 4; i++) {
            if (v.golpes[i][0] != '\0') addLinhaAba(COL_WHITE, "- %s", v.golpes[i]);
        }
        if (v.single != NULL) {
            snprintf(buf, sizeof(buf), "Set singles: %s, %s, %s, %s",
                     v.single->golpes[0], v.single->golpes[1],
                     v.single->golpes[2], v.single->golpes[3]);
            addLinhaWrap(COL_GRAY, buf, 42);
        }
        if (v.duplas != NULL) {
            snprintf(buf, sizeof(buf), "Set duplas: %s, %s, %s, %s",
                     v.duplas->golpes[0], v.duplas->golpes[1],
                     v.duplas->golpes[2], v.duplas->golpes[3]);
            addLinhaWrap(COL_GRAY, buf, 42);
        }
        addLinhaAba(COL_GRAY, "(nomes oficiais em ingles, como nos jogos)");
    } else if (aba == ABA_ITENS) {
        addLinhaAba(COL_CYAN, "Itens sugeridos (dos sets)");
        if (v.single != NULL) {
            addLinhaAba(COL_WHITE, "Singles: %s",
                        (v.single->item[0] != '\0') ? v.single->item : "nenhum");
            snprintf(buf, sizeof(buf), "Nature %s | Hab %s",
                     v.single->nature, v.single->hab);
            addLinhaWrap(COL_GRAY, buf, 42);
        }
        if (v.duplas != NULL) {
            addLinhaAba(COL_WHITE, "Duplas (VGC): %s",
                        (v.duplas->item[0] != '\0') ? v.duplas->item : "nenhum");
            snprintf(buf, sizeof(buf), "Nature %s | Hab %s",
                     v.duplas->nature, v.duplas->hab);
            addLinhaWrap(COL_GRAY, buf, 42);
        }
        if (formaIdx > 0 && v.evol[0] != '\0') {
            addLinhaAba(COL_YELLOW, "Origem da forma:");
            addLinhaWrap(COL_WHITE, v.evol, 42);
        }
        addLinhaAba(COL_GRAY, "(sets completos na aba Mais)");
    } else if (aba == ABA_MAIS) {
        int idx[MAX_FORMAS_DEX];
        int n = formasDaEspecie(selDex(), idx, MAX_FORMAS_DEX);
        int temMega = 0, temGiga = 0;
        for (int i = 0; i < n; i++) {
            if (rankForma(&POKE_FORMAS[idx[i]]) == 1) temMega = 1;
            if (rankForma(&POKE_FORMAS[idx[i]]) == 2) temGiga = 1;
        }
        addLinhaAba(COL_CYAN, "Caracteristicas");
        snprintf(buf, sizeof(buf), "Geracao %d (%s) | %s%s%s | Total %d",
                 v.gen, (v.gen >= 1 && v.gen <= 9) ? GEN_NOME[v.gen - 1] : "?",
                 TIPO_NOMES[v.tipo1],
                 (v.tipo2 != T_NENHUM) ? " / " : "",
                 (v.tipo2 != T_NENHUM) ? TIPO_NOMES[v.tipo2] : "",
                 vistaTotal(&v));
        addLinhaWrap(COL_WHITE, buf, 42);
        addLinhaAba(COL_CYAN, "Evolucao / origem");
        if (v.evol[0] != '\0') addLinhaWrap(COL_WHITE, v.evol, 42);
        else addLinhaAba(COL_GRAY, "(sem registro na base)");
        addLinhaAba(COL_CYAN, "Formas especiais");
        addLinhaAba(COL_WHITE, "Mega: %s",
                    temMega ? "sim (ver aba Formas)" : "nao registrado na base");
        addLinhaAba(COL_WHITE, "Gigantamax: %s",
                    temGiga ? "sim (ver aba Formas)" : "nao registrado na base");
        addLinhaAba(COL_WHITE, "Dynamax: %s",
                    temGiga ? "sim, na forma Gigantamax"
                            : "nao registrado na base");
        addSetLinhas("== Singles ==", v.single);
        addSetLinhas("== Duplas (VGC) ==", v.duplas);
    }
}

static void desenharPaginaBaixo(void) {
    Vista v;
    if (!vistaAtual(&v)) return;
    cabecalho(320.0f, v.nome, "Detalhes");
    for (int i = 0; i < NUM_ABAS; i++) {
        float x, y, w, h;
        retAba(i, &x, &y, &w, &h);
        botao(x, y, w, h, ABA_NOME[i], i == aba);
    }
    painel(10.0f, 70.0f, 300.0f, 140.0f, COL_PANEL, COL_LINE);
    if (aba == ABA_FORMAS) {
        int idx[MAX_FORMAS_DEX];
        int n = formasDaEspecie(selDex(), idx, MAX_FORMAS_DEX);
        int total = n + 1;
        if (formaIdx < formaScroll) formaScroll = formaIdx;
        if (formaIdx >= formaScroll + FORMA_VISIVEIS) {
            formaScroll = formaIdx - FORMA_VISIVEIS + 1;
        }
        if (formaScroll > total - FORMA_VISIVEIS) formaScroll = total - FORMA_VISIVEIS;
        if (formaScroll < 0) formaScroll = 0;
        for (int r = 0; r < FORMA_VISIVEIS; r++) {
            int i = formaScroll + r;
            float y = FORMA_ROW_Y0 + (float)r * FORMA_ROW_H;
            char rot[64];
            if (i >= total) break;
            if (i == 0) {
                snprintf(rot, sizeof(rot), "Normal");
            } else {
                const PokeForma *f = &POKE_FORMAS[idx[i - 1]];
                snprintf(rot, sizeof(rot), "%s (Gen %d)", f->nome, (int)f->gen);
            }
            if (i == formaIdx) {
                C2D_DrawRectSolid(16.0f, y, 0.3f, 288.0f, 20.0f, COL_PANEL2);
                moldura(16.0f, y, 288.0f, 20.0f, COL_CYAN, 1.0f);
            }
            desenharTextoFitEsq(rot, 24.0f, y + 3.0f, 272.0f, 0.48f,
                                (i == formaIdx) ? COL_YELLOW : COL_WHITE);
        }
        if (total > FORMA_VISIVEIS) {
            char buf[32];
            snprintf(buf, sizeof(buf), "%d/%d", formaIdx + 1, total);
            desenharTextoDireita(buf, 304.0f, 72.0f, 0.40f, COL_GRAY);
        }
        if (n == 0) {
            desenharTextoCentro("Sem Mega/Gigantamax/formas alternativas.",
                                160.0f, 150.0f, 0.44f, COL_GRAY);
        }
    } else {
        int visiveis = 8;
        int maxScroll;
        construirLinhasAba();
        maxScroll = linhasAbaCount - visiveis;
        if (maxScroll < 0) maxScroll = 0;
        if (abaScroll > maxScroll) abaScroll = maxScroll;
        if (abaScroll < 0) abaScroll = 0;
        for (int r = 0; r < visiveis; r++) {
            int i = abaScroll + r;
            if (i >= linhasAbaCount) break;
            desenharTextoFitEsq(linhasAba[i].texto, 22.0f, 78.0f + (float)r * 15.0f,
                                276.0f, 0.48f, linhasAba[i].cor);
        }
        if (maxScroll > 0) {
            desenharTextoDireita(abaScroll < maxScroll ? "v mais (D-pad)" : "^ fim",
                                 304.0f, 194.0f, 0.38f, COL_GRAY);
        }
    }
    rodape(320.0f, "Toque nas abas  |  D-pad esq/dir: aba  |  B: voltar", COL_GRAY);
}

/* --- Busca (teclado de toque + D-pad) --- */
static const char *TECLAS[4] = {"1234567890", "ABCDEFGHIJ", "KLMNOPQRST", "UVWXYZ-'.:"};
static const char *TECLA_ACAO[4] = {"Espaco", "Apagar", "Limpar", "OK"};
static int buscaLinha = 1, buscaCol = 0;
static char buscaAntes[24] = "";
static int buscaFormaAntes = 0;
static u16 buscaDexAntes = 0;
#define TECLA_Y0 78.0f
#define TECLA_H 30.0f
static void retTecla(int linha, int col, float *x, float *y, float *w, float *h) {
    if (linha < 4) {
        *x = 5.0f + (float)col * 31.0f; *y = TECLA_Y0 + (float)linha * 33.0f;
        *w = 29.0f; *h = TECLA_H;
    } else {
        *x = 5.0f + (float)col * 78.0f; *y = 212.0f; *w = 74.0f; *h = 24.0f;
    }
}
static void desenharBuscaTopo(void) {
    char buf[96];
    cabecalho(400.0f, "Buscar Pokemon", "nome ou numero");
    painel(10.0f, 44.0f, 380.0f, 164.0f, COL_PANEL, COL_PURPLE);
    snprintf(buf, sizeof(buf), "Busca: %s_", buscaTexto);
    desenharTextoFitEsq(buf, 24.0f, 54.0f, 352.0f, 0.66f, COL_YELLOW);
    snprintf(buf, sizeof(buf), "%d resultado(s)", listaCount);
    desenharTexto(buf, 24.0f, 86.0f, 0.5f, COL_CYAN);
    for (int i = 0; i < 6 && i < listaCount; i++) {
        const PokeInfo *p = pokedex_por_numero(lista[i]);
        if (p == NULL) continue;
        snprintf(buf, sizeof(buf), "#%04d  %s", (int)p->dex, p->nome);
        desenharTexto(buf, 24.0f, 110.0f + (float)i * 16.0f, 0.5f,
                      (i == 0) ? COL_WHITE : COL_GRAY);
    }
    if (listaCount == 0) {
        desenharTexto("Nada encontrado. Apague letras ou limpe.",
                      24.0f, 110.0f, 0.5f, COL_RED);
    }
    rodape(400.0f, "A: digitar   X: apagar   START: confirmar   B: cancelar", COL_GRAY);
}
static void desenharBuscaBaixo(void) {
    char buf[64];
    cabecalho(320.0f, "Buscar", "toque ou D-pad + A");
    painel(8.0f, 40.0f, 304.0f, 30.0f, COL_PANEL2, COL_CYAN);
    snprintf(buf, sizeof(buf), "%s_", buscaTexto);
    desenharTextoFitEsq(buf, 16.0f, 46.0f, 288.0f, 0.58f, COL_YELLOW);
    for (int linha = 0; linha < 4; linha++) {
        for (int col = 0; col < 10; col++) {
            float x, y, w, h;
            char rot[2] = {TECLAS[linha][col], '\0'};
            retTecla(linha, col, &x, &y, &w, &h);
            botao(x, y, w, h, rot, linha == buscaLinha && col == buscaCol);
        }
    }
    for (int col = 0; col < 4; col++) {
        float x, y, w, h;
        retTecla(4, col, &x, &y, &w, &h);
        botao(x, y, w, h, TECLA_ACAO[col], buscaLinha == 4 && col == buscaCol);
    }
}

/* --- Filtro (geracao / tipo / ordenacao) --- */
enum { FILTRO_GEN, FILTRO_TIPO, FILTRO_ORDEM, FILTRO_LIMPAR, FILTRO_OK };
typedef struct {
    float x, y, w, h;
    int tipo, valor;
    char rotulo[20];
} ItemFiltro;
#define MAX_ITENS_FILTRO 40
static int filtroFoco = 0;
static int filtroGenAntes = 0, filtroTipoAntes = -1, ordenacaoAntes = 0;
static u16 filtroDexAntes = 0;
static char filtroBuscaAntes[24] = "";
static int filtroFormaAntes = 0;

static int construirItensFiltro(ItemFiltro *itens) {
    int n = 0;
    for (int i = 0; i < 10; i++) { /* Todos + Gen 1..9 */
        ItemFiltro *it = &itens[n++];
        it->x = 5.0f + (float)(i % 5) * 63.0f;
        it->y = 40.0f + (float)(i / 5) * 23.0f;
        it->w = 60.0f; it->h = 20.0f;
        it->tipo = FILTRO_GEN; it->valor = i;
        if (i == 0) snprintf(it->rotulo, sizeof(it->rotulo), "Todas");
        else snprintf(it->rotulo, sizeof(it->rotulo), "Gen %d", i);
    }
    for (int i = 0; i < NUM_TIPOS + 1; i++) { /* Todos + 18 tipos */
        ItemFiltro *it = &itens[n++];
        it->x = 5.0f + (float)(i % 5) * 63.0f;
        it->y = 102.0f + (float)(i / 5) * 21.0f;
        it->w = 60.0f; it->h = 19.0f;
        it->tipo = FILTRO_TIPO; it->valor = i - 1;
        snprintf(it->rotulo, sizeof(it->rotulo), "%s",
                 (i == 0) ? "Todos" : TIPO_NOMES[i - 1]);
    }
    for (int i = 0; i < 3; i++) { /* ordenacao */
        ItemFiltro *it = &itens[n++];
        it->x = 5.0f + (float)i * 105.0f;
        it->y = 188.0f; it->w = 100.0f; it->h = 20.0f;
        it->tipo = FILTRO_ORDEM; it->valor = i;
        snprintf(it->rotulo, sizeof(it->rotulo), "Ordem: %s", ORDEM_NOME[i]);
    }
    {
        ItemFiltro *it = &itens[n++];
        it->x = 5.0f; it->y = 212.0f; it->w = 152.0f; it->h = 24.0f;
        it->tipo = FILTRO_LIMPAR; it->valor = 0;
        snprintf(it->rotulo, sizeof(it->rotulo), "Limpar tudo");
        it = &itens[n++];
        it->x = 163.0f; it->y = 212.0f; it->w = 152.0f; it->h = 24.0f;
        it->tipo = FILTRO_OK; it->valor = 0;
        snprintf(it->rotulo, sizeof(it->rotulo), "OK");
    }
    return n;
}
static int itemFiltroAtivo(const ItemFiltro *it) {
    if (it->tipo == FILTRO_GEN) return filtroGen == it->valor;
    if (it->tipo == FILTRO_TIPO) return filtroTipo == it->valor;
    if (it->tipo == FILTRO_ORDEM) return ordenacao == it->valor;
    return 0;
}
static void desenharFiltroTopo(void) {
    char buf[128];
    cabecalho(400.0f, "Filtrar e ordenar", "geracao / tipo");
    painel(10.0f, 44.0f, 380.0f, 164.0f, COL_PANEL, COL_PURPLE);
    textoStatusFiltro(buf, (int)sizeof(buf));
    desenharTextoFitEsq(buf, 24.0f, 56.0f, 352.0f, 0.56f, COL_YELLOW);
    snprintf(buf, sizeof(buf), "Ordem: %s  |  %d resultado(s)",
             ORDEM_NOME[ordenacao], listaCount);
    desenharTexto(buf, 24.0f, 86.0f, 0.52f, COL_CYAN);
    for (int i = 0; i < 5 && i < listaCount; i++) {
        const PokeInfo *p = pokedex_por_numero(lista[i]);
        if (p == NULL) continue;
        snprintf(buf, sizeof(buf), "#%04d  %s  (Total %d)", (int)p->dex, p->nome,
                 (int)poke_total(p));
        desenharTexto(buf, 24.0f, 116.0f + (float)i * 17.0f, 0.5f, COL_GRAY);
    }
    if (listaCount == 0) {
        desenharTexto("Nenhum Pokemon com esse filtro.", 24.0f, 116.0f, 0.52f, COL_RED);
    }
    rodape(400.0f, "D-pad + A ou toque   OK: aplicar   B: cancelar", COL_GRAY);
}
static void desenharFiltroBaixo(void) {
    ItemFiltro itens[MAX_ITENS_FILTRO];
    int n = construirItensFiltro(itens);
    char buf[48];
    C2D_DrawRectSolid(0.0f, 0.0f, 0.15f, 320.0f, 24.0f, C2D_Color32(13, 8, 31, 245));
    C2D_DrawRectSolid(0.0f, 24.0f, 0.15f, 320.0f, 2.0f, COL_PURPLE);
    desenharTexto("Filtrar", 8.0f, 3.0f, 0.55f, COL_WHITE);
    desenharTextoDireita("toque ou D-pad + A", 312.0f, 5.0f, 0.45f, COL_GRAY);
    desenharTexto("Geracao", 8.0f, 26.0f, 0.44f, COL_GRAY);
    desenharTexto("Tipo", 8.0f, 88.0f, 0.44f, COL_GRAY);
    for (int i = 0; i < n; i++) {
        const ItemFiltro *it = &itens[i];
        int ativo = itemFiltroAtivo(it);
        painel(it->x, it->y, it->w, it->h, ativo ? COL_PURPLE : COL_PANEL2,
               (i == filtroFoco) ? COL_CYAN : COL_LINE);
        if (i == filtroFoco) moldura(it->x, it->y, it->w, it->h, COL_YELLOW, 1.0f);
        desenharTextoCentroFit(it->rotulo, it->x + it->w / 2.0f, it->y + it->h / 2.0f - 6.0f,
                               it->w - 4.0f, 0.42f, COL_WHITE);
    }
    snprintf(buf, sizeof(buf), "%d resultado(s)", listaCount);
    desenharTextoDireita(buf, 312.0f, 26.0f, 0.44f, COL_CYAN);
}

/* --- Menu START e ir para geracao --- */
#define NUM_ITENS_MENU 7
static int menuFoco = 0;
static void rotuloMenu(int i, char *dst, int dstSize) {
    switch (i) {
    case 0: snprintf(dst, (size_t)dstSize, "Buscar"); break;
    case 1: snprintf(dst, (size_t)dstSize, "Filtrar"); break;
    case 2: snprintf(dst, (size_t)dstSize, "Ordenar: %s (A troca)", ORDEM_NOME[ordenacao]); break;
    case 3: snprintf(dst, (size_t)dstSize, "Ir para geracao"); break;
    case 4: snprintf(dst, (size_t)dstSize, "Limpar busca e filtros"); break;
    case 5: snprintf(dst, (size_t)dstSize, "Ajuda"); break;
    default: snprintf(dst, (size_t)dstSize, "Voltar"); break;
    }
}
static void retItemMenu(int i, float *x, float *y, float *w, float *h) {
    *x = 30.0f; *y = 44.0f + (float)i * 26.0f; *w = 260.0f; *h = 23.0f;
}
static void desenharMenuTopo(void) {
    char buf[128];
    cabecalho(400.0f, "Menu", "START");
    painel(10.0f, 44.0f, 380.0f, 164.0f, COL_PANEL, COL_PURPLE);
    textoStatusFiltro(buf, (int)sizeof(buf));
    desenharTextoFitEsq(buf, 24.0f, 56.0f, 352.0f, 0.52f, COL_YELLOW);
    snprintf(buf, sizeof(buf), "Ordem: %s  |  %d resultado(s)",
             ORDEM_NOME[ordenacao], listaCount);
    desenharTexto(buf, 24.0f, 84.0f, 0.5f, COL_CYAN);
    desenharTexto("Buscar, filtrar e ordenar mudam a grade.", 24.0f, 116.0f, 0.5f, COL_WHITE);
    desenharTexto("Ir para geracao filtra a geracao escolhida.", 24.0f, 138.0f, 0.5f, COL_WHITE);
    desenharTexto("L/R na lista rola a grade de pagina.", 24.0f, 160.0f, 0.5f, COL_GRAY);
    rodape(400.0f, "D-pad + A ou toque   B: voltar", COL_GRAY);
}
static void desenharMenuBaixo(void) {
    cabecalho(320.0f, "Menu", "START");
    for (int i = 0; i < NUM_ITENS_MENU; i++) {
        float x, y, w, h;
        char rot[48];
        retItemMenu(i, &x, &y, &w, &h);
        rotuloMenu(i, rot, (int)sizeof(rot));
        botao(x, y, w, h, rot, i == menuFoco);
    }
}
static int geracaoFoco = 0; /* 0..8 gens, 9 Todas, 10 Voltar */
static void retItemGeracao(int i, float *x, float *y, float *w, float *h) {
    if (i < 9) {
        *x = 8.0f + (float)(i % 3) * 104.0f;
        *y = 48.0f + (float)(i / 3) * 44.0f;
        *w = 100.0f; *h = 40.0f;
    } else {
        *x = 8.0f + (float)(i - 9) * 156.0f;
        *y = 188.0f; *w = 148.0f; *h = 28.0f;
    }
}
static void desenharGeracaoTopo(void) {
    cabecalho(400.0f, "Ir para geracao", "filtra a grade");
    painel(10.0f, 44.0f, 380.0f, 164.0f, COL_PANEL, COL_PURPLE);
    for (int g = 0; g < 9; g++) {
        char buf[64];
        int fim = (g < 8) ? (int)GEN_START[g + 1] - 1 : 1025;
        snprintf(buf, sizeof(buf), "Gen %d - %s (#%d-%d)", g + 1, GEN_NOME[g],
                 (int)GEN_START[g], fim);
        desenharTexto(buf, 24.0f + (float)(g / 5) * 190.0f,
                      60.0f + (float)(g % 5) * 24.0f, 0.5f,
                      (filtroGen == g + 1) ? COL_YELLOW : COL_WHITE);
    }
    desenharTexto("Gen 8/9 tambem da para estudar aqui.", 24.0f, 188.0f, 0.46f, COL_GRAY);
    rodape(400.0f, "D-pad + A ou toque   B: voltar", COL_GRAY);
}
static void desenharGeracaoBaixo(void) {
    cabecalho(320.0f, "Geracao", "toque ou D-pad + A");
    for (int i = 0; i < 11; i++) {
        float x, y, w, h;
        retItemGeracao(i, &x, &y, &w, &h);
        if (i < 9) {
            char buf[32];
            painel(x, y, w, h, (filtroGen == i + 1) ? COL_PURPLE : COL_PANEL2,
                   (i == geracaoFoco) ? COL_CYAN : COL_LINE);
            snprintf(buf, sizeof(buf), "Gen %d", i + 1);
            desenharTextoCentro(buf, x + w / 2.0f, y + 4.0f, 0.52f, COL_WHITE);
            desenharTextoCentro(GEN_NOME[i], x + w / 2.0f, y + 22.0f, 0.44f, COL_GRAY);
        } else {
            botao(x, y, w, h, (i == 9) ? "Todas" : "Voltar", i == geracaoFoco);
        }
    }
}

/* --- Ajuda (SELECT segurado ou botao Ajuda) --- */
static void desenharAjuda(int telaBaixo) {
    static const char *linhasLista[] = {
        "D-pad/Circle Pad: mover na grade",
        "A: abrir a pagina do Pokemon",
        "Toque: 1o seleciona, 2o abre",
        "L/R: rolar a grade de pagina",
        "Barrinha lateral: tocar/arrastar",
        "X: forma  |  Y: buscar",
        "START: menu  |  B: sair",
        "SELECT segurado: esta ajuda",
    };
    static const char *linhasPagina[] = {
        "D-pad esq/dir: trocar aba",
        "L/R ou toque: trocar aba",
        "Formas/Golpes/Itens/Mais",
        "X: trocar forma",
        "D-pad cima/baixo: rolar/forma",
        "Y: buscar  |  START: menu",
        "B: voltar para a mesma celula",
        "SELECT segurado: esta ajuda",
    };
    static const char *linhasGeral[] = {
        "D-pad/Circle Pad: mover",
        "A: confirmar / digitar",
        "Toque: botoes e teclas",
        "B: voltar / cancelar",
        "START: menu (na lista/pagina)",
        "SELECT segurado: esta ajuda",
        "Pokedex e so para estudar:",
        "nao edita save nenhum",
    };
    const char **linhas = (modo == M_LISTA) ? linhasLista
                          : (modo == M_PAGINA) ? linhasPagina : linhasGeral;
    float largura = telaBaixo ? 320.0f : 400.0f;
    float x = telaBaixo ? 16.0f : 56.0f;
    float w = largura - x * 2.0f;
    C2D_DrawRectSolid(0.0f, 0.0f, 0.85f, largura, 240.0f, C2D_Color32(0, 0, 0, 170));
    uiPainelZ = 0.90f; uiTextoZ = 0.95f;
    painel(x, 30.0f, w, 180.0f, COL_PANEL, COL_CYAN);
    desenharTextoCentro("Ajuda", largura / 2.0f, 40.0f, 0.66f, COL_YELLOW);
    for (int i = 0; i < 8; i++) {
        desenharTextoFitEsq(linhas[i], x + 18.0f, 72.0f + (float)i * 16.0f,
                            w - 36.0f, 0.5f, COL_WHITE);
    }
    uiPainelZ = 0.2f; uiTextoZ = 0.75f;
}
static void desenharConfirmarSaida(void) {
    C2D_DrawRectSolid(0.0f, 0.0f, 0.85f, 320.0f, 240.0f, C2D_Color32(0, 0, 0, 170));
    uiPainelZ = 0.90f; uiTextoZ = 0.95f;
    painel(40.0f, 78.0f, 240.0f, 84.0f, COL_PANEL, COL_RED);
    desenharTextoCentro("Sair da Pokedex?", 160.0f, 92.0f, 0.62f, COL_WHITE);
    desenharTextoCentro("B de novo: sair", 160.0f, 122.0f, 0.52f, COL_RED);
    desenharTextoCentro("A: continuar", 160.0f, 142.0f, 0.52f, COL_GREEN);
    uiPainelZ = 0.2f; uiTextoZ = 0.75f;
}

static void desenharFundo(C2D_Image img, float largura) {
    if (bgOk != 0) C2D_DrawImageAt(img, 0.0f, 0.0f, 0.0f, NULL, 1.0f, 1.0f);
    else C2D_DrawRectSolid(0.0f, 0.0f, 0.0f, largura, 240.0f, COL_BG);
    C2D_DrawRectSolid(0.0f, 0.0f, 0.05f, largura, 240.0f, COL_OVERLAY);
}

static void drawUI(void) {
    /* Sprites antes do frame: cache da grade (lista) e grande
     * (lista/pagina). Nao decodifica nada se nada mudou. */
    if (modo == M_LISTA) {
        carregarPaginaGrade();
        garantirSpriteGrande();
    } else if (modo == M_PAGINA) {
        garantirSpriteGrande();
    }
    C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
    C2D_TargetClear(topTarget, COL_BG);
    C2D_SceneBegin(topTarget);
    desenharFundo(imgTop, 400.0f);
    if (modo == M_LISTA) desenharListaTopo();
    else if (modo == M_PAGINA) desenharPaginaTopo();
    else if (modo == M_BUSCA) desenharBuscaTopo();
    else if (modo == M_FILTRO) desenharFiltroTopo();
    else if (modo == M_MENU) desenharMenuTopo();
    else desenharGeracaoTopo();
    if (ajudaFixa || ajudaSelect) desenharAjuda(0);

    C2D_TargetClear(botTarget, COL_BG);
    C2D_SceneBegin(botTarget);
    desenharFundo(imgBot, 320.0f);
    if (modo == M_LISTA) desenharListaBaixo();
    else if (modo == M_PAGINA) desenharPaginaBaixo();
    else if (modo == M_BUSCA) desenharBuscaBaixo();
    else if (modo == M_FILTRO) desenharFiltroBaixo();
    else if (modo == M_MENU) desenharMenuBaixo();
    else desenharGeracaoBaixo();
    if (needConfirmExit && modo == M_LISTA) desenharConfirmarSaida();
    if (ajudaFixa || ajudaSelect) desenharAjuda(1);
    C3D_FrameEnd(0);
}

/* --- Logo Team Darkness Metal (abertura, 2026-12-29) ---
 * Primeira tela do app, antes da UI e da BGM (igual aos outros
 * projetos): logo aprovada em tela cheia na tela de cima por
 * ~144 quadros (2,4 s), com fade de entrada/saida; botao/toque
 * nao pula (os primeiros quadros ignoram o botao que
 * abriu o app). Botao/toque e consumido aqui (hidScanInput
 * proprio), entao nao vaza para a UI. Se a logo nao carregou
 * (atlas sem a 3a imagem), retorna 1 na hora e o app abre
 * normal: falha da logo nunca impede o uso. Retorna 0 so se o
 * HOME fechou o app durante a logo (aptMainLoop falso): quem
 * chama vai direto para a limpeza de saida, sem iniciar BGM/UI
 * (bgm_exit e guardado por g_ativo, entao a limpeza e segura). */
static int mostrarLogoTeam(void) {
    int quadro;
    /* Etapa 1 da intro da desenvolvedora (2026-12-30): texto
     * "Team Darkness Metal Apresenta" por 90 quadros (1,5 s),
     * fade de entrada/saida, fundo preto (sem branco), ANTES
     * da logo com o riff (etapa 2, logo abaixo). NAO pulavel:
     * botao/toque e consumido e ignorado (nao vaza pra UI);
     * so o HOME do sistema fecha: aptMainLoop falso devolve o
     * retorno de saida e o main vai pra limpeza, sem UI/BGM. */
    if (topTarget != NULL && botTarget != NULL) {
        int qa;
        for (qa = 0; qa < LOGO_APRESENTA_QUADROS; qa++) {
            int alfa;
            if (!aptMainLoop()) return 0; /* HOME */
            hidScanInput();
            (void)hidKeysDown(); /* consome: nao pula */
            alfa = logo_apresenta_alfa(qa);
            C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
            C2D_TargetClear(topTarget, C2D_Color32(0, 0, 0, 255));
            C2D_SceneBegin(topTarget);
            desenharTextoCentroFit("Team Darkness Metal", 200.0f, 96.0f, 380.0f, 0.70f, COL_WHITE);
            desenharTextoCentro("Apresenta", 200.0f, 132.0f, 0.52f, COL_PURPLE);
            if (alfa > 0)
                C2D_DrawRectSolid(0.0f, 0.0f, 0.99f, 400.0f, 240.0f,
                                  C2D_Color32(0, 0, 0, (u8)alfa));
            C2D_TargetClear(botTarget, C2D_Color32(0, 0, 0, 255));
            C2D_SceneBegin(botTarget);
            C3D_FrameEnd(0);
        }
    }
    if (!logoTeamOk || imgLogoTeam.subtex == NULL ||
        imgLogoTeam.subtex->width <= 0.0f ||
        imgLogoTeam.subtex->height <= 0.0f) return 1;
    logo_som_tocar(); /* riff junto da logo, antes da UI/BGM */
    for (quadro = 0; quadro < LOGO_TEAM_QUADROS; quadro++) {
        int alfa = 0;
        if (!aptMainLoop()) { logo_som_parar(); return 0; } /* HOME */
        hidScanInput();
        (void)hidKeysDown(); /* nao pulavel: consome o botao */
        alfa = logo_efeito_alfa(quadro); /* fade-in/out suave */
        C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
        C2D_TargetClear(topTarget, C2D_Color32(0, 0, 0, 255));
        C2D_SceneBegin(topTarget);
        {
            float escala = logo_efeito_escala(quadro);
            int brilho = logo_efeito_brilho(quadro);
            C2D_DrawImageAt(imgLogoTeam, (400.0f - 400.0f * escala) / 2.0f,
                            (240.0f - 240.0f * escala) / 2.0f, 0.1f, NULL,
                            400.0f * escala / imgLogoTeam.subtex->width,
                            240.0f * escala / imgLogoTeam.subtex->height);
            if (brilho > 0)
                C2D_DrawRectSolid(0.0f, 0.0f, 0.85f, 400.0f, 240.0f,
                                  C2D_Color32(255, 255, 255, (u8)brilho));
        }
        if (alfa > 0)
            C2D_DrawRectSolid(0.0f, 0.0f, 0.9f, 400.0f, 240.0f,
                              C2D_Color32(0, 0, 0, (u8)alfa));
        C2D_TargetClear(botTarget, C2D_Color32(0, 0, 0, 255));
        C2D_SceneBegin(botTarget);
        desenharTextoCentro("Pokedex 3DS Edition v" APP_VERSAO,
                            160.0f, 104.0f, 0.55f, COL_WHITE);
        if (alfa > 0)
            C2D_DrawRectSolid(0.0f, 0.0f, 0.9f, 320.0f, 240.0f,
                              C2D_Color32(0, 0, 0, (u8)alfa));
        C3D_FrameEnd(0);
    }
    logo_som_parar(); /* fim/HOME corta o riff antes da BGM */
    return 1;
}

/* --- Acoes --- */
static int sair = 0;

static void abrirPagina(void) {
    if (listaCount <= 0) {
        setMsg("Nenhum Pokemon para abrir. Ajuste o filtro.", COL_RED);
        return;
    }
    modo = M_PAGINA;
    aba = ABA_FORMAS;
    abaScroll = 0;
    needConfirmExit = 0;
}
static void trocarForma(int dir) {
    int n = numFormas(selDex());
    if (n == 0) {
        setMsg("Sem formas para este Pokemon.", COL_GRAY);
        return;
    }
    formaIdx = (formaIdx + dir) % (n + 1);
    if (formaIdx < 0) formaIdx += n + 1;
    abaScroll = 0;
}
/* Rola a grade para a pagina pedida (L/R e barrinha lateral),
 * mantendo a mesma posicao dentro da pagina quando possivel.
 * Retorna 1 se a selecao/pagina mudou. */
static int rolarParaPagina(int pagina) {
    int pos;
    if (listaCount <= 0) return 0;
    if (pagina < 0) pagina = 0;
    if (pagina >= totalPaginas()) pagina = totalPaginas() - 1;
    if (pagina == paginaAtual()) return 0;
    pos = pagina * GRID_PER_PAGE + (selPos % GRID_PER_PAGE);
    if (pos >= listaCount) pos = listaCount - 1;
    selecionarPos(pos);
    return 1;
}
static void rolarGrade(int dir) {
    if (!rolarParaPagina(paginaAtual() + dir)) {
        setMsg(dir < 0 ? "Ja esta na primeira pagina."
                       : "Ja esta na ultima pagina.", COL_GRAY);
    }
    needConfirmExit = 0;
}
static void abrirBusca(void) {
    if (modo == M_LISTA || modo == M_PAGINA) retornoModo = modo;
    snprintf(buscaAntes, sizeof(buscaAntes), "%s", buscaTexto);
    buscaDexAntes = selDex();
    buscaFormaAntes = formaIdx;
    modo = M_BUSCA;
    needConfirmExit = 0;
}
static void abrirFiltro(void) {
    if (modo == M_LISTA || modo == M_PAGINA) retornoModo = modo;
    filtroGenAntes = filtroGen;
    filtroTipoAntes = filtroTipo;
    ordenacaoAntes = ordenacao;
    filtroDexAntes = selDex();
    snprintf(filtroBuscaAntes, sizeof(filtroBuscaAntes), "%s", buscaTexto);
    filtroFormaAntes = formaIdx;
    filtroFoco = filtroGen; /* foco inicial no item da geracao atual */
    modo = M_FILTRO;
    needConfirmExit = 0;
}
static void abrirMenu(void) {
    if (modo == M_LISTA || modo == M_PAGINA) retornoModo = modo;
    menuFoco = 0;
    modo = M_MENU;
    needConfirmExit = 0;
}
static void abrirGeracao(void) {
    if (modo == M_LISTA || modo == M_PAGINA) retornoModo = modo;
    geracaoFoco = (filtroGen > 0) ? filtroGen - 1 : 9;
    modo = M_GERACAO;
    needConfirmExit = 0;
}
static void limparBuscaEFiltros(void) {
    buscaTexto[0] = '\0';
    filtroGen = 0;
    filtroTipo = -1;
    ordenacao = 0;
    reconstruirLista(selDex());
    formaIdx = 0;
}

/* --- Toque --- */
static int toqueEm(int px, int py, float x, float y, float w, float h) {
    return px >= (int)x && px < (int)(x + w) && py >= (int)y && py < (int)(y + h);
}

static void aplicarItemFiltro(const ItemFiltro *it) {
    u16 dex = selDex();
    if (it->tipo == FILTRO_GEN) filtroGen = it->valor;
    else if (it->tipo == FILTRO_TIPO) filtroTipo = it->valor;
    else if (it->tipo == FILTRO_ORDEM) ordenacao = it->valor;
    else if (it->tipo == FILTRO_LIMPAR) {
        limparBuscaEFiltros();
        return;
    } else if (it->tipo == FILTRO_OK) {
        modo = M_LISTA;
        formaIdx = 0;
        setMsg("Filtro aplicado.", COL_GREEN);
        return;
    }
    reconstruirLista(dex);
    formaIdx = 0;
}

static void ativarItemMenu(int i) {
    if (i == 0) abrirBusca();
    else if (i == 1) abrirFiltro();
    else if (i == 2) {
        ordenacao = (ordenacao + 1) % 3;
        reconstruirLista(selDex());
        formaIdx = 0;
    } else if (i == 3) abrirGeracao();
    else if (i == 4) {
        limparBuscaEFiltros();
        modo = M_LISTA;
        setMsg("Busca e filtros limpos.", COL_GREEN);
    } else if (i == 5) ajudaFixa = 1;
    else modo = retornoModo;
}

static void ativarItemGeracao(int i) {
    if (i < 9) filtroGen = i + 1;
    else if (i == 9) filtroGen = 0;
    else { modo = retornoModo; return; }
    reconstruirLista(0);
    formaIdx = 0;
    modo = M_LISTA;
    setMsg(filtroGen ? "Geracao filtrada." : "Todas as geracoes.", COL_CYAN);
}

static void editarBusca(int acao, char c) {
    /* acao: 0 digitar c, 1 espaco, 2 apagar, 3 limpar */
    int tam = (int)strlen(buscaTexto);
    if (acao == 0 && tam < (int)sizeof(buscaTexto) - 1) {
        buscaTexto[tam] = c;
        buscaTexto[tam + 1] = '\0';
    } else if (acao == 1 && tam > 0 && tam < (int)sizeof(buscaTexto) - 1 &&
               buscaTexto[tam - 1] != ' ') {
        buscaTexto[tam] = ' ';
        buscaTexto[tam + 1] = '\0';
    } else if (acao == 2 && tam > 0) {
        buscaTexto[tam - 1] = '\0';
    } else if (acao == 3) {
        buscaTexto[0] = '\0';
    } else {
        return;
    }
    reconstruirLista(0); /* busca ao vivo: grade e previa acompanham */
    formaIdx = 0;
}

static void confirmarBusca(void) {
    modo = M_LISTA;
    formaIdx = 0;
    if (listaCount > 0) setMsg("Busca aplicada.", COL_GREEN);
    else setMsg("Nada encontrado. Y busca de novo.", COL_RED);
}
static void cancelarBusca(void) {
    snprintf(buscaTexto, sizeof(buscaTexto), "%s", buscaAntes);
    reconstruirLista(buscaDexAntes);
    formaIdx = buscaFormaAntes;
    modo = retornoModo;
}

/* Toque/arrasto na barrinha lateral: a altura do toque escolhe
 * a pagina da grade. Retorna 1 se o toque foi na barrinha. */
static int tocarBarraRolagem(int px, int py) {
    int pagina;
    if (listaCount <= GRID_PER_PAGE) return 0;
    if (px < (int)(BARRA_X - 2.0f)) return 0;
    if (py < (int)(BARRA_Y - 2.0f) ||
        py >= (int)(BARRA_Y + BARRA_H + 2.0f)) return 0;
    pagina = (int)((float)(py - (int)BARRA_Y) * (float)totalPaginas() /
                   BARRA_H);
    rolarParaPagina(pagina);
    needConfirmExit = 0;
    return 1;
}

/* Trata um toque na tela de baixo. Retorna 1 se redesenha. */
static int tratarToque(int px, int py) {
    if (modo == M_LISTA) {
        if (tocarBarraRolagem(px, py)) return 1;
        for (int i = 0; i < 4; i++) {
            float x, y, w, h;
            retBotaoLista(i, &x, &y, &w, &h);
            if (toqueEm(px, py, x, y, w, h)) {
                needConfirmExit = 0;
                if (i == 0) abrirBusca();
                else if (i == 1) abrirFiltro();
                else if (i == 2) abrirGeracao();
                else ajudaFixa = 1;
                return 1;
            }
        }
        for (int i = 0; i < GRID_PER_PAGE; i++) {
            float x, y;
            int pos = paginaAtual() * GRID_PER_PAGE + i;
            if (pos >= listaCount) break;
            retCelula(i, &x, &y);
            if (toqueEm(px, py, x - 2.0f, y - 2.0f,
                        GRADE_CELL_W + 4.0f, GRADE_CELL_H + 4.0f)) {
                if (pos == selPos && !needConfirmExit) abrirPagina();
                else selecionarPos(pos);
                return 1;
            }
        }
    } else if (modo == M_PAGINA) {
        for (int i = 0; i < NUM_ABAS; i++) {
            float x, y, w, h;
            retAba(i, &x, &y, &w, &h);
            if (toqueEm(px, py, x, y, w, h)) {
                aba = i;
                abaScroll = 0;
                return 1;
            }
        }
        if (aba == ABA_FORMAS) {
            int total = numFormas(selDex()) + 1;
            for (int r = 0; r < FORMA_VISIVEIS; r++) {
                int i = formaScroll + r;
                float y = FORMA_ROW_Y0 + (float)r * FORMA_ROW_H;
                if (i >= total) break;
                if (toqueEm(px, py, 16.0f, y, 288.0f, 20.0f)) {
                    formaIdx = i;
                    abaScroll = 0;
                    return 1;
                }
            }
        }
    } else if (modo == M_BUSCA) {
        for (int linha = 0; linha < 5; linha++) {
            int cols = (linha < 4) ? 10 : 4;
            for (int col = 0; col < cols; col++) {
                float x, y, w, h;
                retTecla(linha, col, &x, &y, &w, &h);
                if (!toqueEm(px, py, x, y, w, h)) continue;
                buscaLinha = linha;
                buscaCol = col;
                if (linha < 4) editarBusca(0, TECLAS[linha][col]);
                else if (col == 0) editarBusca(1, ' ');
                else if (col == 1) editarBusca(2, 0);
                else if (col == 2) editarBusca(3, 0);
                else confirmarBusca();
                return 1;
            }
        }
    } else if (modo == M_FILTRO) {
        ItemFiltro itens[MAX_ITENS_FILTRO];
        int n = construirItensFiltro(itens);
        for (int i = 0; i < n; i++) {
            if (toqueEm(px, py, itens[i].x, itens[i].y, itens[i].w, itens[i].h)) {
                filtroFoco = i;
                aplicarItemFiltro(&itens[i]);
                return 1;
            }
        }
    } else if (modo == M_MENU) {
        for (int i = 0; i < NUM_ITENS_MENU; i++) {
            float x, y, w, h;
            retItemMenu(i, &x, &y, &w, &h);
            if (toqueEm(px, py, x, y, w, h)) {
                menuFoco = i;
                ativarItemMenu(i);
                return 1;
            }
        }
    } else if (modo == M_GERACAO) {
        for (int i = 0; i < 11; i++) {
            float x, y, w, h;
            retItemGeracao(i, &x, &y, &w, &h);
            if (toqueEm(px, py, x, y, w, h)) {
                geracaoFoco = i;
                ativarItemGeracao(i);
                return 1;
            }
        }
    }
    return 0;
}

/* Move o foco do filtro para o vizinho mais proximo na direcao. */
static void moverFocoFiltro(int dx, int dy) {
    ItemFiltro itens[MAX_ITENS_FILTRO];
    int n = construirItensFiltro(itens);
    float cx = itens[filtroFoco].x + itens[filtroFoco].w / 2.0f;
    float cy = itens[filtroFoco].y + itens[filtroFoco].h / 2.0f;
    int melhor = -1;
    float melhorPontos = 0.0f;
    for (int i = 0; i < n; i++) {
        float ix = itens[i].x + itens[i].w / 2.0f;
        float iy = itens[i].y + itens[i].h / 2.0f;
        float primario = (dx != 0) ? (ix - cx) * (float)dx : (iy - cy) * (float)dy;
        float secundario = (dx != 0) ? (iy - cy) : (ix - cx);
        float pontos;
        if (primario <= 4.0f) continue;
        if (secundario < 0.0f) secundario = -secundario;
        pontos = primario * 3.0f + secundario;
        if (melhor < 0 || pontos < melhorPontos) {
            melhor = i;
            melhorPontos = pontos;
        }
    }
    if (melhor >= 0) filtroFoco = melhor;
}

int main(int argc, char **argv) {
    u32 lastHeld = 0;
    int holdFrames = 0;
    u32 circleDir = 0;
    int circleFrames = 0;
    (void)argc; (void)argv;
    gfxInitDefault();
    C3D_Init(C3D_DEFAULT_CMDBUF_SIZE);
    C2D_Init(C2D_DEFAULT_MAX_OBJECTS);
    C2D_Prepare();
    topTarget = C2D_CreateScreenTarget(GFX_TOP, GFX_LEFT);
    botTarget = C2D_CreateScreenTarget(GFX_BOTTOM, GFX_LEFT);
    textBuf = C2D_TextBufNew(4096);
    sheet = C2D_SpriteSheetLoadFromMem(sprites_t3x, sprites_t3x_size);
    if (sheet != NULL && C2D_SpriteSheetCount(sheet) >= 2) {
        imgTop = C2D_SpriteSheetGetImage(sheet, 0);
        imgBot = C2D_SpriteSheetGetImage(sheet, 1);
        bgOk = 1;
        /* Logo ao fim do atlas (indice 2): se faltar, so a logo
         * some; fundos e o resto do app seguem normais. */
        if (C2D_SpriteSheetCount(sheet) >= 3) {
            imgLogoTeam = C2D_SpriteSheetGetImage(sheet, 2);
            logoTeamOk = (imgLogoTeam.subtex != NULL);
        }
    }
    /* Romfs embutido (.3dsx/.cia): sprites em romfs:/sprites/.
     * Sem romfs, so a sobrescrita opcional do SD funciona e o
     * resto usa o emblema do tipo. */
    romfsOk = (romfsInit() == 0);
    /* Logo Team Darkness Metal antes da UI e da BGM. Se o HOME
     * fechar durante a logo, vai direto para a limpeza (a BGM
     * nem iniciou; bgm_exit guardado nao faz nada). */
    if (!mostrarLogoTeam()) goto saida;
    /* Musica de fundo em loop desde a tela principal (continua
     * nas outras telas). Se falhar, segue em silencio. */
    if (romfsOk) bgm_init();
    reconstruirLista(1);
    msgColor = COL_GREEN;
    if (romfsOk == 0) {
        setMsg("AVISO: romfs nao montado! Sprites vao usar o emblema.", COL_RED);
    } else {
        setMsg("Pokedex pronta. Escolha um Pokemon.", COL_GREEN);
    }
    drawUI();
    while (aptMainLoop() && !sair) {
        u32 kDown, kHeld, navHeld, dirCircle = 0;
        bgm_update(); /* reenche buffer do DSP terminado (1x/frame) */
        circlePosition cp;
        int acted = 0;
        hidScanInput();
        kDown = hidKeysDown();
        kHeld = hidKeysHeld();
        /* Repeticao ao segurar o D-pad (navegar a grade). */
        navHeld = kHeld & (KEY_DUP | KEY_DDOWN | KEY_DLEFT | KEY_DRIGHT);
        if (navHeld != 0 && navHeld == lastHeld) {
            holdFrames++;
            if (holdFrames >= 18 && (holdFrames % 5) == 0) kDown |= navHeld;
        } else {
            holdFrames = 0;
        }
        lastHeld = navHeld;
        /* Circle Pad: limiar + repeticao controlada (eixo dominante). */
        hidCircleRead(&cp);
        if (cp.dx > 45 || cp.dx < -45 || cp.dy > 45 || cp.dy < -45) {
            int adx = (cp.dx < 0) ? -cp.dx : cp.dx;
            int ady = (cp.dy < 0) ? -cp.dy : cp.dy;
            if (adx >= ady) dirCircle = (cp.dx > 0) ? KEY_DRIGHT : KEY_DLEFT;
            else dirCircle = (cp.dy > 0) ? KEY_DUP : KEY_DDOWN;
        }
        if (dirCircle != 0 && dirCircle == circleDir) {
            circleFrames++;
            if (circleFrames >= 18 && (circleFrames % 6) == 0) kDown |= dirCircle;
        } else {
            circleFrames = 0;
            if (dirCircle != 0) kDown |= dirCircle;
        }
        circleDir = dirCircle;
        /* SELECT segurado: ajuda enquanto segurar. */
        {
            int ajudaAgora = ((kHeld & KEY_SELECT) != 0);
            if (ajudaAgora != ajudaSelect) {
                ajudaSelect = ajudaAgora;
                acted = 1;
            }
        }
        if (ajudaFixa || ajudaSelect) {
            /* Ajuda e modal: com SELECT segurado, so a liberacao do
             * SELECT fecha; a ajuda fixa fecha com A/B/toque. Nada
             * acontece atras do overlay. */
            if (ajudaFixa && !ajudaSelect &&
                (kDown & (KEY_A | KEY_B | KEY_TOUCH)) != 0) {
                ajudaFixa = 0;
                acted = 1;
            }
            if (acted) drawUI();
            gspWaitForVBlank();
            svcSleepThread(2 * 1000 * 1000LL); /* cede CPU p/ NDSP/BGM */
            continue;
        }
        if (modo == M_LISTA && needConfirmExit) {
            /* Confirmacao de saida modal: so A (continuar) ou B
             * (sair); toque/navegacao nao agem atras do dialogo. */
            if ((kDown & KEY_A) != 0) {
                needConfirmExit = 0;
                setMsg("Continuando na Pokedex.", COL_GREEN);
                acted = 1;
            } else if ((kDown & KEY_B) != 0) {
                sair = 1;
                acted = 1;
            }
            if (acted) drawUI();
            gspWaitForVBlank();
            svcSleepThread(2 * 1000 * 1000LL); /* cede CPU p/ NDSP/BGM */
            continue;
        }
        if ((kDown & KEY_TOUCH) != 0) {
            touchPosition tp;
            hidTouchRead(&tp);
            if (tratarToque(tp.px, tp.py)) acted = 1;
        }
        /* Arrastar a barrinha lateral rola a grade junto do dedo. */
        if (modo == M_LISTA && (kHeld & KEY_TOUCH) != 0 &&
            (kDown & KEY_TOUCH) == 0) {
            touchPosition tp;
            hidTouchRead(&tp);
            if (tocarBarraRolagem(tp.px, tp.py)) acted = 1;
        }
        if (modo == M_LISTA) {
            if ((kDown & KEY_DLEFT) != 0) { selecionarPos(selPos - 1); acted = 1; }
            if ((kDown & KEY_DRIGHT) != 0) { selecionarPos(selPos + 1); acted = 1; }
            if ((kDown & KEY_DUP) != 0) { selecionarPos(selPos - GRID_COLS); acted = 1; }
            if ((kDown & KEY_DDOWN) != 0) { selecionarPos(selPos + GRID_COLS); acted = 1; }
            if ((kDown & KEY_L) != 0) { rolarGrade(-1); acted = 1; }
            if ((kDown & KEY_R) != 0) { rolarGrade(1); acted = 1; }
            if ((kDown & KEY_X) != 0) { trocarForma(1); needConfirmExit = 0; acted = 1; }
            if ((kDown & KEY_Y) != 0) { abrirBusca(); acted = 1; }
            if ((kDown & KEY_START) != 0) { abrirMenu(); acted = 1; }
            if ((kDown & KEY_A) != 0) {
                if (needConfirmExit) {
                    needConfirmExit = 0;
                    setMsg("Continuando na Pokedex.", COL_GREEN);
                } else abrirPagina();
                acted = 1;
            }
            if ((kDown & KEY_B) != 0) {
                if (!needConfirmExit) needConfirmExit = 1;
                else sair = 1;
                acted = 1;
            }
        } else if (modo == M_PAGINA) {
            if ((kDown & KEY_L) != 0) { aba = (aba + NUM_ABAS - 1) % NUM_ABAS; abaScroll = 0; acted = 1; }
            if ((kDown & KEY_R) != 0) { aba = (aba + 1) % NUM_ABAS; abaScroll = 0; acted = 1; }
            if ((kDown & KEY_A) != 0) { aba = (aba + 1) % NUM_ABAS; abaScroll = 0; acted = 1; }
            if ((kDown & KEY_X) != 0) { trocarForma(1); acted = 1; }
            if ((kDown & KEY_DLEFT) != 0) { aba = (aba + NUM_ABAS - 1) % NUM_ABAS; abaScroll = 0; acted = 1; }
            if ((kDown & KEY_DRIGHT) != 0) { aba = (aba + 1) % NUM_ABAS; abaScroll = 0; acted = 1; }
            if ((kDown & KEY_DUP) != 0) {
                if (aba == ABA_FORMAS) trocarForma(-1);
                else abaScroll--;
                acted = 1;
            }
            if ((kDown & KEY_DDOWN) != 0) {
                if (aba == ABA_FORMAS) trocarForma(1);
                else abaScroll++;
                acted = 1;
            }
            if ((kDown & KEY_Y) != 0) { abrirBusca(); acted = 1; }
            if ((kDown & KEY_START) != 0) { abrirMenu(); acted = 1; }
            if ((kDown & KEY_B) != 0) {
                modo = M_LISTA; /* mesma celula/pagina: selPos nao muda */
                acted = 1;
            }
        } else if (modo == M_BUSCA) {
            int cols = (buscaLinha < 4) ? 10 : 4;
            if ((kDown & KEY_DLEFT) != 0) { buscaCol = (buscaCol + cols - 1) % cols; acted = 1; }
            if ((kDown & KEY_DRIGHT) != 0) { buscaCol = (buscaCol + 1) % cols; acted = 1; }
            if ((kDown & KEY_DUP) != 0) {
                buscaLinha = (buscaLinha + 4) % 5;
                cols = (buscaLinha < 4) ? 10 : 4;
                if (buscaCol >= cols) buscaCol = cols - 1;
                acted = 1;
            }
            if ((kDown & KEY_DDOWN) != 0) {
                buscaLinha = (buscaLinha + 1) % 5;
                cols = (buscaLinha < 4) ? 10 : 4;
                if (buscaCol >= cols) buscaCol = cols - 1;
                acted = 1;
            }
            if ((kDown & KEY_A) != 0) {
                if (buscaLinha < 4) editarBusca(0, TECLAS[buscaLinha][buscaCol]);
                else if (buscaCol == 0) editarBusca(1, ' ');
                else if (buscaCol == 1) editarBusca(2, 0);
                else if (buscaCol == 2) editarBusca(3, 0);
                else confirmarBusca();
                acted = 1;
            }
            if ((kDown & KEY_X) != 0) { editarBusca(2, 0); acted = 1; }
            if ((kDown & KEY_Y) != 0) { editarBusca(3, 0); acted = 1; }
            if ((kDown & KEY_START) != 0) { confirmarBusca(); acted = 1; }
            if ((kDown & KEY_B) != 0) { cancelarBusca(); acted = 1; }
        } else if (modo == M_FILTRO) {
            if ((kDown & KEY_DLEFT) != 0) { moverFocoFiltro(-1, 0); acted = 1; }
            if ((kDown & KEY_DRIGHT) != 0) { moverFocoFiltro(1, 0); acted = 1; }
            if ((kDown & KEY_DUP) != 0) { moverFocoFiltro(0, -1); acted = 1; }
            if ((kDown & KEY_DDOWN) != 0) { moverFocoFiltro(0, 1); acted = 1; }
            if ((kDown & KEY_A) != 0) {
                ItemFiltro itens[MAX_ITENS_FILTRO];
                construirItensFiltro(itens);
                aplicarItemFiltro(&itens[filtroFoco]);
                acted = 1;
            }
            if ((kDown & KEY_B) != 0) {
                filtroGen = filtroGenAntes;
                filtroTipo = filtroTipoAntes;
                ordenacao = ordenacaoAntes;
                snprintf(buscaTexto, sizeof(buscaTexto), "%s", filtroBuscaAntes);
                reconstruirLista(filtroDexAntes);
                formaIdx = filtroFormaAntes;
                modo = retornoModo;
                acted = 1;
            }
        } else if (modo == M_MENU) {
            if ((kDown & KEY_DUP) != 0) {
                menuFoco = (menuFoco + NUM_ITENS_MENU - 1) % NUM_ITENS_MENU;
                acted = 1;
            }
            if ((kDown & KEY_DDOWN) != 0) {
                menuFoco = (menuFoco + 1) % NUM_ITENS_MENU;
                acted = 1;
            }
            if ((kDown & KEY_A) != 0) { ativarItemMenu(menuFoco); acted = 1; }
            if ((kDown & KEY_B) != 0 || (kDown & KEY_START) != 0) {
                modo = retornoModo;
                acted = 1;
            }
        } else if (modo == M_GERACAO) {
            if ((kDown & KEY_DLEFT) != 0) { geracaoFoco = (geracaoFoco + 10) % 11; acted = 1; }
            if ((kDown & KEY_DRIGHT) != 0) { geracaoFoco = (geracaoFoco + 1) % 11; acted = 1; }
            if ((kDown & KEY_DUP) != 0) {
                geracaoFoco -= 3;
                if (geracaoFoco < 0) geracaoFoco += 11;
                acted = 1;
            }
            if ((kDown & KEY_DDOWN) != 0) {
                geracaoFoco = (geracaoFoco + 3) % 11;
                acted = 1;
            }
            if ((kDown & KEY_A) != 0) { ativarItemGeracao(geracaoFoco); acted = 1; }
            if ((kDown & KEY_B) != 0) { modo = retornoModo; acted = 1; }
        }
        if (acted) drawUI();
        gspWaitForVBlank();
        /* Sem desenho novo o gspWaitForVBlank retorna na hora e o
         * laco giraria sem ceder CPU (prioridade 16), sufocando a
         * thread do NDSP: BGM so tocava ao apertar botao (teste
         * real 2026-12-12). 2 ms por volta nao atrasa o input. */
        svcSleepThread(2 * 1000 * 1000LL);
    }
saida:
    /* Saida sem crash (2026-12-22, mesmo defeito do Editor):
     * sincronizar a GPU antes de apagar textura/target. Vale
     * tambem para o HOME durante a logo (goto acima): sprites
     * vazios liberam sem efeito, sheet/textBuf existem, BGM nao
     * iniciada nao faz nada e romfs so desmonta se montou. */
    C3D_FrameSync();
    for (int i = 0; i < GRADE_MAX_SPRITES; i++) sprite_liberar(&gradeSprites[i]);
    sprite_liberar(&spriteGrande);
    if (sheet != NULL) C2D_SpriteSheetFree(sheet);
    if (textBuf != NULL) C2D_TextBufDelete(textBuf);
    bgm_exit(); /* antes do romfsExit: o BGM le romfs:/bgm.wav */
    if (romfsOk) romfsExit();
    C2D_Fini();
    if (topTarget != NULL) { C3D_RenderTargetDelete(topTarget); topTarget = NULL; }
    if (botTarget != NULL) { C3D_RenderTargetDelete(botTarget); botTarget = NULL; }
    C3D_Fini();
    gfxExit();
    return 0;
}
