/* Pokedex 3DS edition — Sprites EMBUTIDOS no romfs (sob demanda)
 * por DarknessMetal7.
 *
 * Um sprite carregado (do SD, como sobrescrita opcional, ou do
 * romfs embutido — ou vazio = emblema do tipo). Mesmo padrao do
 * Pokemon Save Editor V2 (source/sprite.c): o lodepng decodifica
 * o PNG para RGBA8 e os pixels sao reescritos em blocos 8x8
 * (ordem de Morton), como a GPU do 3DS espera. */

#pragma once

#include <3ds.h>
#include <citro2d.h>

typedef struct {
    C2D_Image img; /* img.tex / img.subtex são NULL quando vazio */
    int ok;
} Sprite;

/* Carrega o sprite de `dex`, nesta ordem: (1) a sobrescrita
 * opcional no SD, sdmc:/3ds/Pokedex3DS/sprites/%04d.png, se
 * o arquivo existir; (2) o sprite embutido, romfs:/sprites/%04d.png.
 * Retorna 1 e preenche sp (sp->ok = 1) se carregou; retorna 0 se o
 * arquivo nao existe em nenhum dos dois lugares, nao e PNG valido
 * ou e grande demais — nesse caso o app desenha o emblema do tipo
 * e continua normalmente. Formas usam o sprite da especie base
 * (ex.: Rotom-Wash mostra o Rotom). */
int sprite_carregar(u16 dex, Sprite *sp);

/* Libera a textura (chamar antes de recarregar ou ao sair). */
void sprite_liberar(Sprite *sp);
