#pragma GCC diagnostic ignored "-Wmisleading-indentation"
#pragma GCC diagnostic ignored "-Wformat"
#pragma GCC diagnostic ignored "-Wformat-extra-args"
#pragma GCC diagnostic ignored "-Wint-conversion"
#pragma GCC diagnostic ignored "-Wunused-parameter"
#pragma GCC diagnostic ignored "-Wunused-variable"
#include <3ds.h>
#include <citro2d.h>
#include "sprites_t3x.h" /* Gerada pelo bin2o no build (ver Tomodachi V4.3:
 * incluir a header gerada; NUNCA declarar extern sprites_t3x_size). */
#include "data.h"
#include "sprite.h" /* sprites embutidos no romfs (source/sprite.c) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>

/* Pokedex 3DS edition — Pokedex Nacional completa (1-1025) + formas,
 * com guia em pt-BR para cada Pokemon: tudo sobre ele e as melhores
 * combinacoes para competitivo (singles e duplas/VGC).
 * por DarknessMetal7.
 *
 * Interface em citro2d sobre os fundos top.png/bottom.png embutidos
 * (tex3ds + bin2o, como no Tomodachi V4.3). Texto em ASCII (sem
 * acentos): a fonte padrao do 3DS pode nao renderizar acentos.
 * Este app NAO edita saves: ele so consulta. Especies/formas de
 * Gen 8/9 aparecem SÓ PARA VER ("so vitrine").
 *
 * Controles: D-pad navega | A abre o guia | B volta/sair (2x)
 * Y/SELECT alterna lista/grade | L/R muda de geracao
 * X troca de forma (no guia) | START minimiza p/ o menu HOME. */

#define COL_RED     C2D_Color32(255, 90, 90, 255)
#define COL_GREEN   C2D_Color32(80, 255, 120, 255)
#define COL_YELLOW  C2D_Color32(255, 220, 0, 255)
#define COL_CYAN    C2D_Color32(80, 180, 255, 255)
#define COL_WHITE   C2D_Color32(255, 255, 255, 255)
#define COL_GRAY    C2D_Color32(190, 190, 190, 255)
#define COL_BLUE    COL_CYAN
#define COL_PANEL   C2D_Color32(0, 0, 0, 140)
#define COL_PANEL2  C2D_Color32(0, 0, 20, 170)

/* Cores oficiais dos tipos (RGB). C2D_Color32 NAO e expressao
 * constante (foi o erro do build #5 do Tomodachi): por isso as cores
 * ficam numa tabela de bytes e o helper monta a cor em runtime. */
static const u8 TIPO_RGB[NUM_TIPOS][3] = {
    {168, 167, 122}, /* Normal */
    {194, 46, 40},   /* Lutador */
    {169, 143, 243}, /* Voador */
    {163, 62, 161},  /* Veneno */
    {226, 191, 101}, /* Terra */
    {182, 161, 54},  /* Pedra */
    {166, 185, 26},  /* Inseto */
    {115, 87, 151},  /* Fantasma */
    {183, 183, 206}, /* Aco */
    {238, 129, 48},  /* Fogo */
    {99, 144, 240},  /* Agua */
    {122, 199, 76},  /* Grama */
    {247, 208, 44},  /* Eletrico */
    {249, 85, 135},  /* Psiquico */
    {150, 217, 214}, /* Gelo */
    {111, 53, 252},  /* Dragao */
    {112, 87, 70},   /* Sombrio */
    {214, 133, 173}, /* Fada */
};
static u32 tipoCor(u8 t) {
    const u8 *c = TIPO_RGB[t % NUM_TIPOS];
    return C2D_Color32(c[0], c[1], c[2], 255);
}

/* Inicios das geracoes na Dex Nacional. */
static const u16 GEN_START[9] = {1, 152, 252, 387, 494, 650, 722, 810, 899};
static const char *GEN_NOME[9] = {"Kanto", "Johto", "Hoenn", "Sinnoh", "Unova",
                                  "Kalos", "Alola", "Galar", "Paldea"};

enum { M_LISTA, M_GRADE, M_GUIA };

static int modo = M_LISTA;
static int listaOuGrade = M_LISTA; /* ultimo modo de navegacao */
static u16 selDex = 1;             /* especie selecionada (1-1025) */
static int listTop = 0;            /* primeira linha visivel na lista */
static int gridPage = 0;           /* pagina da grade (15 por pagina) */
static int formaIdx = 0;           /* 0 = base, 1..n = formas da especie */
static int guiaScroll = 0;         /* rolagem do painel de sets (tela baixo) */
static int needConfirmExit = 0;
static char msg[128] = "";
static u32 msgColor;
static int needRedraw = 1;

/* --- Interface grafica (citro2d) --- */
static C3D_RenderTarget *topTarget = NULL;
static C3D_RenderTarget *botTarget = NULL;
static C2D_SpriteSheet sheet = NULL;        /* fundos top/bottom embutidos */
static C2D_Image imgTop;
static C2D_Image imgBot;
static int bgOk = 0;
static C2D_TextBuf textBuf = NULL;

#define UI_MAX_LINES 96
#define UI_MAX_LEN 80
typedef struct { char text[UI_MAX_LEN]; u32 color; } UiLine;
static UiLine topLines[UI_MAX_LINES];
static int topLineCount = 0;
static UiLine botLines[UI_MAX_LINES];
static int botLineCount = 0;

static void setMsg(const char *m, u32 color) {
    snprintf(msg, sizeof(msg), "%s", m);
    msgColor = color;
    needRedraw = 1;
}
static void addLine(UiLine *lines, int *count, u32 color, const char *fmt, ...) {
    if (*count >= UI_MAX_LINES) { return; }
    va_list ap; va_start(ap, fmt);
    vsnprintf(lines[*count].text, UI_MAX_LEN, fmt, ap);
    va_end(ap);
    lines[*count].color = color;
    (*count)++;
}
static void truncLine(char *dst, const char *src, int max) {
    if ((int)strlen(src) <= max) { strcpy(dst, src); return; }
    strncpy(dst, src, max - 3); dst[max - 3] = '\0'; strcat(dst, "...");
}
static void drawTextLine(const char *text, float x, float y, u32 color) {
    C2D_Text t;
    if (textBuf == NULL) { return; }
    C2D_TextBufClear(textBuf);
    C2D_TextParse(&t, textBuf, text);
    C2D_TextOptimize(&t);
    C2D_DrawText(&t, C2D_WithColor, x, y, 0.5f, 0.5f, 0.5f, color);
}

/* --- Sprites EMBUTIDOS (romfs) ---
 * Os 1025 sprites vao EMBUTIDOS no .cia/.3dsx (romfs:/sprites/%04d.png,
 * 96x96, fonte PokeAPI — ver source/sprite.c e tools/sprites.zip) e o
 * app carrega sob demanda so os 15 da pagina da grade exibida: os
 * 1025 sprites NAO cabem na VRAM do 3DS (6 MB) de uma vez. O SD
 * continua como sobrescrita OPCIONAL (sdmc:/3ds/Pokedex3DS/sprites/
 * %04d.png ganha do embutido) — mas o app funciona com ZERO arquivos
 * no SD. Sem sprite em nenhum lugar, cada celula mostra o emblema do
 * tipo (bola colorida) + o numero. Ver README.md.
 * Cache da pagina: GRADE_MAX_SPRITES = GRID_PER_PAGE (5x3), definido
 * abaixo como (GRID_COLS * GRID_ROWS) — se um dia mudar, mude os dois. */
#define GRADE_MAX_SPRITES 15
static Sprite gradeSprites[GRADE_MAX_SPRITES];
static int gradeSpritesPagina = -1; /* pagina carregada no cache (-1 = nenhuma) */
static int romfsOk = 0;

/* Carrega (se preciso) os sprites da pagina atual da grade no cache.
 * Chamada por drawGrade() antes de desenhar as celulas. */
static void carregarPaginaGrade(void) {
    int base, i;
    if (gradeSpritesPagina == gridPage) { return; }
    for (i = 0; i < GRADE_MAX_SPRITES; i++) { sprite_liberar(&gradeSprites[i]); }
    base = gridPage * GRADE_MAX_SPRITES;
    for (i = 0; i < GRADE_MAX_SPRITES; i++) {
        int idx = base + i;
        if (idx >= (int)POKEDEX_COUNT) { break; }
        sprite_carregar(POKEDEX[idx].dex, &gradeSprites[i]);
    }
    gradeSpritesPagina = gridPage;
}

/* Sprite em cache para `dex` (NULL se fora da pagina atual ou sem
 * sprite). So vale dentro da grade — fora dela o cache nao e usado. */
static const Sprite *spriteDaGrade(u16 dex) {
    int idx;
    if (gradeSpritesPagina != gridPage) { return NULL; }
    idx = (int)dex - 1 - (gridPage * GRADE_MAX_SPRITES);
    if (idx < 0 || idx >= GRADE_MAX_SPRITES) { return NULL; }
    if (gradeSprites[idx].ok == 0) { return NULL; }
    return &gradeSprites[idx];
}

static void drawSpriteOuEmblema(u16 dex, u8 tipo, float cx, float cy, float raio) {
    const Sprite *sp = spriteDaGrade(dex);
    if (sp != NULL && sp->img.subtex != NULL) {
        C2D_Image img = sp->img;
        float w = (float)img.subtex->width;
        float h = (float)img.subtex->height;
        float s = (raio * 2.0f) / ((w > h) ? w : h);
        if (s < 0.05f) { s = 0.05f; }
        C2D_DrawImageAt(img, cx - (w * s) / 2.0f, cy - (h * s) / 2.0f, 0.6f, NULL, s, s);
        return;
    }
    /* Emblema: bola na cor do tipo + centro branco (lembra Poke Ball). */
    u32 cor = tipoCor(tipo);
    C2D_DrawCircleSolid(cx, cy, 0.6f, raio, cor);
    C2D_DrawCircleSolid(cx, cy, 0.7f, raio * 0.45f, C2D_Color32(255, 255, 255, 255));
    C2D_DrawCircleSolid(cx, cy, 0.8f, raio * 0.2f, C2D_Color32(30, 30, 30, 255));
}

/* --- Formas da especie selecionada --- */
#define MAX_FORMAS_DEX 24
static int formasDaEspecie(u16 dex, int *idx, int max) {
    int n = 0;
    for (int i = 0; i < (int)POKE_FORMAS_COUNT && n < max; i++) {
        if (POKE_FORMAS[i].dex == dex) { idx[n++] = i; }
    }
    return n;
}

/* --- Telas --- */
#define LIST_ROWS 10
#define GRID_COLS 5
#define GRID_ROWS 3
#define GRID_PER_PAGE (GRID_COLS * GRID_ROWS)

static void buildListaTop(void) {
    topLineCount = 0;
    addLine(topLines, &topLineCount, COL_BLUE, "Pokedex 3DS edition - Nacional 1-1025");
    addLine(topLines, &topLineCount, COL_GRAY, "Gen %d (%s) | A: guia | Y: grade | L/R: geracao",
            (int)dex_para_gen(selDex), GEN_NOME[dex_para_gen(selDex) - 1]);
    /* Janela de rolagem: o selecionado sempre visivel. */
    int selIdx = (int)selDex - 1;
    if (selIdx < listTop) { listTop = selIdx; }
    if (selIdx >= listTop + LIST_ROWS) { listTop = selIdx - LIST_ROWS + 1; }
    for (int r = 0; r < LIST_ROWS; r++) {
        int idx = listTop + r;
        if (idx >= (int)POKEDEX_COUNT) { break; }
        const PokeInfo *p = &POKEDEX[idx];
        char mark = (p->dex == selDex) ? '>' : ' ';
        char vit[16] = "";
        if (poke_eh_vitrine(p->dex)) { snprintf(vit, sizeof(vit), "%s", " [VITRINE]"); }
        addLine(topLines, &topLineCount, (p->dex == selDex) ? COL_YELLOW : COL_WHITE,
                "%c #%03d %-12s %-9s Total %d%s", (int)mark, (int)p->dex, p->nome,
                TIPO_NOMES[p->tipo1], (int)poke_total(p), vit);
    }
    addLine(topLines, &topLineCount, COL_GRAY, "%d/%d especies", (int)selDex, (int)POKEDEX_COUNT);
}

static void buildGradeTop(void) {
    topLineCount = 0;
    addLine(topLines, &topLineCount, COL_BLUE, "Pokedex 3DS edition - Grade (Y: lista)");
    addLine(topLines, &topLineCount, COL_GRAY, "Gen %d (%s) | Pagina %d/%d | L/R: geracao",
            (int)dex_para_gen(selDex), GEN_NOME[dex_para_gen(selDex) - 1],
            gridPage + 1, (int)((POKEDEX_COUNT + GRID_PER_PAGE - 1) / GRID_PER_PAGE));
    gridPage = ((int)selDex - 1) / GRID_PER_PAGE;
}

static void buildGuiaTop(void) {
    topLineCount = 0;
    int fidx[MAX_FORMAS_DEX];
    int nFormas = formasDaEspecie(selDex, fidx, MAX_FORMAS_DEX);
    const PokeInfo *p = pokedex_por_numero(selDex);
    if (p == NULL) { addLine(topLines, &topLineCount, COL_RED, "Pokemon nao achado."); return; }
    const PokeGuia *g = guia_por_numero(selDex);
    if (formaIdx == 0) {
        char vit[16] = "";
        if (poke_eh_vitrine(p->dex)) { snprintf(vit, sizeof(vit), "%s", " [SO VITRINE]"); }
        addLine(topLines, &topLineCount, COL_YELLOW, "#%03d %s%s", (int)p->dex, p->nome, vit);
        addLine(topLines, &topLineCount, COL_WHITE, "Geracao %d (%s) | %s%s%s",
                (int)dex_para_gen(p->dex), GEN_NOME[dex_para_gen(p->dex) - 1],
                TIPO_NOMES[p->tipo1],
                (p->tipo2 != T_NENHUM) ? " / " : "",
                (p->tipo2 != T_NENHUM) ? TIPO_NOMES[p->tipo2] : "");
        char hab[72];
        snprintf(hab, sizeof(hab), "Hab: %s%s%s%s%s", p->hab1,
                 (p->hab2[0] != '\0') ? " / " : "", p->hab2,
                 (p->habH[0] != '\0') ? " | Oculta: " : "", p->habH);
        addLine(topLines, &topLineCount, COL_WHITE, "%s", hab);
        /* Barras de stats (max 255 -> barra de ate 40 caracteres). */
        const char *nomes[6] = {"HP ", "Atq", "Def", "SpA", "SpD", "Vel"};
        u8 vals[6] = {p->hp, p->atk, p->def, p->spa, p->spd, p->spe};
        for (int i = 0; i < 6; i++) {
            int nb = (int)((vals[i] * 40) / 255);
            char barra[44]; int k = 0;
            for (; k < nb && k < 40; k++) { barra[k] = '#'; }
            barra[k] = '\0';
            addLine(topLines, &topLineCount, COL_WHITE, "%s %3d %-40s", nomes[i], (int)vals[i], barra);
        }
        addLine(topLines, &topLineCount, COL_YELLOW, "Total: %d", (int)poke_total(p));
        if (g != NULL && g->evol[0] != '\0') {
            addLine(topLines, &topLineCount, COL_CYAN, "Evolui: %s", g->evol);
        }
        char golpes[76];
        snprintf(golpes, sizeof(golpes), "%s, %s, %s, %s", p->golpes[0], p->golpes[1], p->golpes[2], p->golpes[3]);
        addLine(topLines, &topLineCount, COL_WHITE, "Golpes: %s", golpes);
        if (nFormas > 0) {
            addLine(topLines, &topLineCount, COL_CYAN, "Formas: %d (X: ver formas)", nFormas);
        }
    } else {
        const PokeForma *f = &POKE_FORMAS[fidx[formaIdx - 1]];
        char vit[16] = "";
        if (forma_eh_vitrine(f)) { snprintf(vit, sizeof(vit), "%s", " [SO VITRINE]"); }
        addLine(topLines, &topLineCount, COL_YELLOW, "#%03d %s%s", (int)f->dex, f->nome, vit);
        addLine(topLines, &topLineCount, COL_WHITE, "Forma | Geracao %d | %s%s%s",
                (int)f->gen, TIPO_NOMES[f->tipo1],
                (f->tipo2 != T_NENHUM) ? " / " : "",
                (f->tipo2 != T_NENHUM) ? TIPO_NOMES[f->tipo2] : "");
        char hab[72];
        snprintf(hab, sizeof(hab), "Hab: %s%s%s%s%s", f->hab1,
                 (f->hab2[0] != '\0') ? " / " : "", f->hab2,
                 (f->habH[0] != '\0') ? " | Oculta: " : "", f->habH);
        addLine(topLines, &topLineCount, COL_WHITE, "%s", hab);
        const char *nomes[6] = {"HP ", "Atq", "Def", "SpA", "SpD", "Vel"};
        u8 vals[6] = {f->hp, f->atk, f->def, f->spa, f->spd, f->spe};
        for (int i = 0; i < 6; i++) {
            int nb = (int)((vals[i] * 40) / 255);
            char barra[44]; int k = 0;
            for (; k < nb && k < 40; k++) { barra[k] = '#'; }
            barra[k] = '\0';
            addLine(topLines, &topLineCount, COL_WHITE, "%s %3d %-40s", nomes[i], (int)vals[i], barra);
        }
        addLine(topLines, &topLineCount, COL_YELLOW, "Total: %d", (int)forma_total(f));
        if (f->evol[0] != '\0') {
            addLine(topLines, &topLineCount, COL_CYAN, "Origem: %s", f->evol);
        }
        char golpes[76];
        snprintf(golpes, sizeof(golpes), "%s, %s, %s, %s", f->golpes[0], f->golpes[1], f->golpes[2], f->golpes[3]);
        addLine(topLines, &topLineCount, COL_WHITE, "Golpes: %s", golpes);
        addLine(topLines, &topLineCount, COL_CYAN, "Forma %d de %d (X: trocar, B: voltar)", formaIdx, nFormas);
    }
}

static void addSetLines(const char *titulo, const PokeSet *s) {
    addLine(botLines, &botLineCount, COL_YELLOW, "%s%s", titulo,
            (s->sugestao != 0) ? " (SUGESTAO)" : " (consagrado)");
    addLine(botLines, &botLineCount, COL_WHITE, "Item: %s", (s->item[0] != '\0') ? s->item : "nenhum");
    addLine(botLines, &botLineCount, COL_WHITE, "Hab: %s", s->hab);
    addLine(botLines, &botLineCount, COL_WHITE, "Nature: %s", s->nature);
    char golpes[76];
    snprintf(golpes, sizeof(golpes), "%s, %s, %s, %s", s->golpes[0], s->golpes[1], s->golpes[2], s->golpes[3]);
    addLine(botLines, &botLineCount, COL_WHITE, "Golpes: %s", golpes);
}

static void buildBotLines(void) {
    botLineCount = 0;
    const PokeInfo *p = pokedex_por_numero(selDex);
    if (modo == M_GUIA) {
        int fidx[MAX_FORMAS_DEX];
        int nFormas = formasDaEspecie(selDex, fidx, MAX_FORMAS_DEX);
        if (formaIdx == 0) {
            const PokeGuia *g = guia_por_numero(selDex);
            if (g != NULL) {
                addSetLines("== Singles ==", &g->single);
                addSetLines("== Duplas (VGC) ==", &g->duplas);
            } else {
                addLine(botLines, &botLineCount, COL_RED, "Sem guia pra este Pokemon.");
            }
        } else {
            const PokeForma *f = &POKE_FORMAS[fidx[formaIdx - 1]];
            addSetLines("== Singles (forma) ==", &f->single);
            addSetLines("== Duplas (forma) ==", &f->duplas);
        }
        if (nFormas > 0) {
            addLine(botLines, &botLineCount, COL_GRAY, "X: trocar forma | B: voltar a lista");
        } else {
            addLine(botLines, &botLineCount, COL_GRAY, "B: voltar a lista | START: menu HOME");
        }
        return;
    }
    /* Lista / grade: resumo do selecionado + controles. */
    if (p != NULL) {
        addLine(botLines, &botLineCount, COL_YELLOW, "#%03d %s%s", (int)p->dex, p->nome,
                poke_eh_vitrine(p->dex) ? " [SO VITRINE]" : "");
        addLine(botLines, &botLineCount, COL_WHITE, "Tipo: %s%s%s | Geracao %d (%s)",
                TIPO_NOMES[p->tipo1],
                (p->tipo2 != T_NENHUM) ? " / " : "",
                (p->tipo2 != T_NENHUM) ? TIPO_NOMES[p->tipo2] : "",
                (int)dex_para_gen(p->dex), GEN_NOME[dex_para_gen(p->dex) - 1]);
        addLine(botLines, &botLineCount, COL_WHITE, "Total %d | HP %d Atq %d Def %d SpA %d SpD %d Vel %d",
                (int)poke_total(p), (int)p->hp, (int)p->atk, (int)p->def,
                (int)p->spa, (int)p->spd, (int)p->spe);
        char hab[72];
        snprintf(hab, sizeof(hab), "Hab: %s%s%s%s%s", p->hab1,
                 (p->hab2[0] != '\0') ? " / " : "", p->hab2,
                 (p->habH[0] != '\0') ? " | Oculta: " : "", p->habH);
        addLine(botLines, &botLineCount, COL_WHITE, "%s", hab);
        if (poke_eh_vitrine(p->dex)) {
            addLine(botLines, &botLineCount, COL_CYAN, "De jogo posterior: so pra ver, sem injetar.");
        }
    }
    addLine(botLines, &botLineCount, COL_GRAY, "--------------------------------------");
    if (needConfirmExit != 0) {
        addLine(botLines, &botLineCount, COL_RED, "Aperte B de novo pra sair");
        addLine(botLines, &botLineCount, COL_RED, "ou A pra continuar na Pokedex.");
    } else {
        if (msg[0] != '\0') { addLine(botLines, &botLineCount, msgColor, "%s", msg); }
        addLine(botLines, &botLineCount, COL_GRAY, "A: guia | Y: %s | L/R: geracao",
                (modo == M_LISTA) ? "grade" : "lista");
        addLine(botLines, &botLineCount, COL_GRAY, "B: sair | START: menu HOME");
    }
}

static void drawGrade(void) {
    /* Celulas 5x3 na tela de cima, abaixo das 2 linhas de cabecalho. */
    const float x0 = 8.0f, y0 = 92.0f, cw = 78.0f, ch = 48.0f;
    int base = gridPage * GRID_PER_PAGE;
    carregarPaginaGrade(); /* sprites da pagina atual no cache (romfs/SD) */
    for (int i = 0; i < GRID_PER_PAGE; i++) {
        int idx = base + i;
        if (idx >= (int)POKEDEX_COUNT) { break; }
        const PokeInfo *p = &POKEDEX[idx];
        int col = i % GRID_COLS, row = i / GRID_COLS;
        float x = x0 + col * cw, y = y0 + row * ch;
        float cx = x + cw / 2.0f;
        if (p->dex == selDex) {
            C2D_DrawRectSolid(x - 1.0f, y - 1.0f, 0.2f, cw - 2.0f, 2.0f, COL_YELLOW);
            C2D_DrawRectSolid(x - 1.0f, y + ch - 3.0f, 0.2f, cw - 2.0f, 2.0f, COL_YELLOW);
            C2D_DrawRectSolid(x - 1.0f, y - 1.0f, 0.2f, 2.0f, ch - 2.0f, COL_YELLOW);
            C2D_DrawRectSolid(x + cw - 3.0f, y - 1.0f, 0.2f, 2.0f, ch - 2.0f, COL_YELLOW);
        }
        drawSpriteOuEmblema(p->dex, p->tipo1, cx, y + 15.0f, 12.0f);
        char nome[12]; truncLine(nome, p->nome, 9);
        char rot[24];
        snprintf(rot, sizeof(rot), "#%03d %s", (int)p->dex, nome);
        drawTextLine(rot, cx - 26.0f, y + 33.0f + 13.0f,
                     (p->dex == selDex) ? COL_YELLOW : COL_WHITE);
    }
}

static void drawUI(void) {
    if (modo == M_LISTA) { buildListaTop(); }
    else if (modo == M_GRADE) { buildGradeTop(); }
    else { buildGuiaTop(); }
    buildBotLines();
    C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
    /* Tela de cima: fundo top.png + painel + conteudo. */
    C2D_TargetClear(topTarget, C2D_Color32(0, 0, 0, 255));
    C2D_SceneBegin(topTarget);
    if (bgOk != 0) { C2D_DrawImageAt(imgTop, 0.0f, 0.0f, 0.0f, NULL, 1.0f, 1.0f); }
    else { C2D_DrawRectSolid(0.0f, 0.0f, 0.0f, 400.0f, 240.0f, C2D_Color32(0, 10, 30, 255)); }
    C2D_DrawRectSolid(0.0f, 56.0f, 0.1f, 400.0f, 184.0f, COL_PANEL);
    if (modo == M_GRADE) {
        for (int i = 0; i < topLineCount && i < 2; i++) {
            drawTextLine(topLines[i].text, 8.0f, (float)(64 + 13 + i * 15), topLines[i].color);
        }
        drawGrade();
    } else {
        for (int i = 0; i < topLineCount; i++) {
            drawTextLine(topLines[i].text, 8.0f, (float)(64 + 13 + i * 15), topLines[i].color);
        }
    }
    /* Tela de baixo: fundo bottom.png + painel + conteudo. */
    C2D_TargetClear(botTarget, C2D_Color32(0, 0, 0, 255));
    C2D_SceneBegin(botTarget);
    if (bgOk != 0) { C2D_DrawImageAt(imgBot, 0.0f, 0.0f, 0.0f, NULL, 1.0f, 1.0f); }
    else { C2D_DrawRectSolid(0.0f, 0.0f, 0.0f, 320.0f, 240.0f, C2D_Color32(0, 10, 30, 255)); }
    C2D_DrawRectSolid(0.0f, 0.0f, 0.1f, 320.0f, 240.0f, COL_PANEL);
    int start = 0;
    if (modo == M_GUIA) {
        /* Rolagem do painel de sets (ate 14 linhas visiveis). */
        int maxScroll = botLineCount - 14;
        if (maxScroll < 0) { maxScroll = 0; }
        if (guiaScroll > maxScroll) { guiaScroll = maxScroll; }
        if (guiaScroll < 0) { guiaScroll = 0; }
        start = guiaScroll;
    }
    int shown = 0;
    for (int i = start; i < botLineCount && shown < 14; i++, shown++) {
        drawTextLine(botLines[i].text, 8.0f, (float)(10 + 13 + shown * 16), botLines[i].color);
    }
    C3D_FrameEnd(0);
}

static void irParaGeracao(int dir) {
    int g = (int)dex_para_gen(selDex);
    int ng = g + dir;
    if (ng < 1) { ng = 1; }
    if (ng > 9) { ng = 9; }
    selDex = GEN_START[ng - 1];
    needRedraw = 1;
}

static void abrirGuia(void) {
    modo = M_GUIA;
    formaIdx = 0;
    guiaScroll = 0;
    needConfirmExit = 0;
    needRedraw = 1;
}

static void alternarListaGrade(void) {
    if (modo == M_LISTA) { modo = M_GRADE; listaOuGrade = M_GRADE; }
    else if (modo == M_GRADE) { modo = M_LISTA; listaOuGrade = M_LISTA; }
    needConfirmExit = 0;
    needRedraw = 1;
}

static void trocarForma(void) {
    int fidx[MAX_FORMAS_DEX];
    int n = formasDaEspecie(selDex, fidx, MAX_FORMAS_DEX);
    if (n == 0) { setMsg("Sem formas pra este Pokemon.", COL_GRAY); return; }
    formaIdx = (formaIdx + 1) % (n + 1);
    guiaScroll = 0;
    needRedraw = 1;
}

int main(int argc, char **argv) {
    (void)argc; (void)argv;
    gfxInitDefault();
    C3D_Init(C3D_DEFAULT_CMDBUF_SIZE);
    C2D_Init(C2D_DEFAULT_MAX_OBJECTS);
    C2D_Prepare();
    topTarget = C2D_CreateScreenTarget(GFX_TOP, GFX_LEFT);
    botTarget = C2D_CreateScreenTarget(GFX_BOTTOM, GFX_LEFT);
    textBuf = C2D_TextBufNew(UI_MAX_LINES * 80);
    sheet = C2D_SpriteSheetLoadFromMem(sprites_t3x, sprites_t3x_size);
    if (sheet != NULL) {
        imgTop = C2D_SpriteSheetGetImage(sheet, 0);
        imgBot = C2D_SpriteSheetGetImage(sheet, 1);
        bgOk = 1;
    }
    /* Monta o romfs embutido (.3dsx/.cia): os sprites vao em
     * romfs:/sprites/ (ver source/sprite.c). Sem romfs, so a
     * sobrescrita opcional do SD funciona — o resto usa o emblema
     * do tipo. */
    romfsOk = (romfsInit() == 0);
    msgColor = COL_GREEN;
    if (romfsOk == 0) {
        setMsg("AVISO: romfs nao montado! Sprites vao usar o emblema.", COL_RED);
    } else {
        setMsg("Pokedex pronta. Escolha um Pokemon.", COL_GREEN);
    }
    drawUI();
    u32 lastHeld = 0;
    int holdFrames = 0;
    while (aptMainLoop()) {
        hidScanInput();
        u32 kDown = hidKeysDown();
        u32 kHeld = hidKeysHeld();
        int acted = 0;
        /* Repeticao ao segurar o D-pad (navegar 1025 especies). */
        u32 navHeld = kHeld & (KEY_DUP | KEY_DDOWN | KEY_DLEFT | KEY_DRIGHT);
        if (navHeld != 0 && navHeld == lastHeld) {
            holdFrames++;
            if (holdFrames >= 18 && (holdFrames % 5) == 0) { kDown |= navHeld; }
        } else {
            holdFrames = 0;
        }
        lastHeld = navHeld;
        if (modo == M_GUIA) {
            if ((kDown & KEY_DUP) != 0) { guiaScroll--; acted = 1; }
            if ((kDown & KEY_DDOWN) != 0) { guiaScroll++; acted = 1; }
            if ((kDown & KEY_X) != 0) { trocarForma(); acted = 1; }
            if ((kDown & KEY_B) != 0) {
                modo = listaOuGrade; formaIdx = 0; guiaScroll = 0;
                needConfirmExit = 0; acted = 1;
            }
        } else {
            int passo = (modo == M_GRADE) ? GRID_COLS : 1;
            if ((kDown & KEY_DUP) != 0) {
                int v = (int)selDex - passo;
                if (v < 1) { v = 1; }
                selDex = (u16)v; needConfirmExit = 0; acted = 1;
            }
            if ((kDown & KEY_DDOWN) != 0) {
                int v = (int)selDex + passo;
                if (v > (int)POKEDEX_COUNT) { v = (int)POKEDEX_COUNT; }
                selDex = (u16)v; needConfirmExit = 0; acted = 1;
            }
            if ((kDown & KEY_DLEFT) != 0) {
                int v = (int)selDex - 1;
                if (v < 1) { v = 1; }
                selDex = (u16)v; needConfirmExit = 0; acted = 1;
            }
            if ((kDown & KEY_DRIGHT) != 0) {
                int v = (int)selDex + 1;
                if (v > (int)POKEDEX_COUNT) { v = (int)POKEDEX_COUNT; }
                selDex = (u16)v; needConfirmExit = 0; acted = 1;
            }
            if ((kDown & KEY_L) != 0) { irParaGeracao(-1); needConfirmExit = 0; acted = 1; }
            if ((kDown & KEY_R) != 0) { irParaGeracao(1); needConfirmExit = 0; acted = 1; }
            if ((kDown & KEY_Y) != 0 || (kDown & KEY_SELECT) != 0) { alternarListaGrade(); acted = 1; }
            if ((kDown & KEY_A) != 0) {
                if (needConfirmExit != 0) {
                    needConfirmExit = 0;
                    setMsg("Continuando na Pokedex.", COL_GREEN);
                } else { abrirGuia(); }
                acted = 1;
            }
            if ((kDown & KEY_B) != 0) {
                if (needConfirmExit == 0) {
                    needConfirmExit = 1;
                    setMsg("Aperte B de novo pra sair", COL_RED);
                } else { break; }
                acted = 1;
            }
        }
        if ((kDown & KEY_START) != 0) {
            /* START minimiza: aptJumpToHomeMenu() volta ao menu HOME e
             * so retorna quando o app e reaberto (mesmo mecanismo do
             * botao HOME). Depois de voltar, redesenha a tela. */
            needConfirmExit = 0;
            setMsg("Voltando ao menu HOME...", COL_BLUE); drawUI();
            aptJumpToHomeMenu();
            needRedraw = 1;
            setMsg("De volta! Escolha um Pokemon.", COL_GREEN);
            acted = 1;
        }
        if ((acted != 0) || (needRedraw != 0)) { drawUI(); needRedraw = 0; }
        gspWaitForVBlank();
    }
    for (int i = 0; i < GRADE_MAX_SPRITES; i++) { sprite_liberar(&gradeSprites[i]); }
    if (sheet != NULL) { C2D_SpriteSheetFree(sheet); }
    if (textBuf != NULL) { C2D_TextBufDelete(textBuf); }
    romfsExit();
    C2D_Fini();
    C3D_Fini();
    gfxExit(); return 0;
}
