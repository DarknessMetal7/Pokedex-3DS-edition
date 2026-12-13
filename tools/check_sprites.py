#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Verifica os sprites EMBUTIDOS da Pokedex 3DS edition.

1. romfs/sprites/ tem exatamente os 1.025 PNGs 96x96 (0001.png-1025.png,
   fonte PokeAPI — os mesmos do Pokemon Save Editor V2) e a subpasta
   formas/ com os sprites das formas (NNN.png pelo indice global em
   source/formas.c, 000-296; mesma fonte PokeAPI/sprites). Formas sem
   sprite na fonte ficam sem arquivo e o app usa o sprite base + aviso
   (ver docs/sprites-formas-faltantes.md).
2. tools/sprites.zip (o que sobe para o repo — o upload web nao aguenta
   1.025 arquivos soltos) contem os mesmos arquivos (base + formas),
   com os mesmos tamanhos; o workflow extrai o zip para romfs/ antes
   do make.
3. O carregador (source/sprite.c) usa o padrao %04d.png e a ordem de
   busca SD (sobrescrita opcional) -> romfs (embutido).
4. O main.c monta o romfs (romfsInit/romfsExit), carrega so a pagina
   atual da grade 6x5 no cache (gradeSprites/carregarPaginaGrade,
   30 sprites pre-reduzidos) e nao tem resto do .t3x/.count do SD.
5. O sprite.c corrige os canais de cor (__builtin_bswap32: lodepng
   R,G,B,A -> GPU_RGBA8 A,B,G,R) e usa GPU_LINEAR.

Uso: python3 tools/check_sprites.py
"""
import os
import struct
import sys
import zipfile

RAIZ = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def falhar(msg):
    print("FALHOU: %s" % msg)
    sys.exit(1)


def ler(rel):
    with open(os.path.join(RAIZ, rel), "r", encoding="utf-8") as fh:
        return fh.read()


def dimensoes_png(path):
    """Le as dimensoes do IHDR de um PNG (sem depender de PIL)."""
    with open(path, "rb") as fh:
        cab = fh.read(33)
    if len(cab) < 33 or cab[:8] != b"\x89PNG\r\n\x1a\n":
        return None
    if cab[12:16] != b"IHDR":
        return None
    w, h = struct.unpack(">II", cab[16:24])
    return (w, h)


def main():
    pasta = os.path.join(RAIZ, "romfs", "sprites")
    if not os.path.isdir(pasta):
        falhar("romfs/sprites/ nao existe (extraia tools/sprites.zip para romfs/)")
    arquivos = sorted(f for f in os.listdir(pasta)
                      if os.path.isfile(os.path.join(pasta, f)))
    esperados = ["%04d.png" % i for i in range(1, 1026)]
    if arquivos != esperados:
        faltando = [f for f in esperados if f not in arquivos]
        sobrando = [f for f in arquivos if f not in esperados]
        falhar("romfs/sprites/ != 0001.png-1025.png "
               "(faltando %d, sobrando %d)" % (len(faltando), len(sobrando)))
    total = 0
    for nome in arquivos:
        caminho = os.path.join(pasta, nome)
        dim = dimensoes_png(caminho)
        if dim != (96, 96):
            falhar("%s nao e PNG 96x96 (dimensoes: %s)" % (nome, dim))
        total += os.path.getsize(caminho)
    print("OK: 1.025 PNGs 96x96 em romfs/sprites/ (%d bytes, %.2f MiB)"
          % (total, total / 1048576.0))

    # 1b. Sprites das formas: romfs/sprites/formas/NNN.png (indice global
    # 000-296 de source/formas.c), 96x96. Nem toda forma tem sprite na
    # fonte; as ausentes usam o sprite base + aviso no app.
    pasta_formas = os.path.join(pasta, "formas")
    formas = []
    if os.path.isdir(pasta_formas):
        formas = sorted(os.listdir(pasta_formas))
    for nome in formas:
        if len(nome) != 7 or not nome.endswith(".png") \
                or not nome[:3].isdigit() or int(nome[:3]) > 296:
            falhar("romfs/sprites/formas/%s fora do padrao NNN.png "
                   "(000-296)" % nome)
        dim = dimensoes_png(os.path.join(pasta_formas, nome))
        if dim != (96, 96):
            falhar("formas/%s nao e PNG 96x96 (dimensoes: %s)" % (nome, dim))
    print("OK: %d sprites de formas 96x96 em romfs/sprites/formas/ "
          "(%d de 297 formas sem sprite na fonte)"
          % (len(formas), 297 - len(formas)))

    # 2. O zip do repo (fonte do upload) tem os mesmos arquivos.
    zippath = os.path.join(RAIZ, "tools", "sprites.zip")
    if not os.path.isfile(zippath):
        falhar("tools/sprites.zip nao existe")
    esperados_zip = ["sprites/" + f for f in esperados] + \
        ["sprites/formas/" + f for f in formas]
    with zipfile.ZipFile(zippath) as zf:
        nomes_zip = sorted(zf.namelist())
        if nomes_zip != sorted(esperados_zip):
            falhar("tools/sprites.zip nao espelha romfs/sprites/ "
                   "(base + formas)")
        for nome in esperados:
            info = zf.getinfo("sprites/" + nome)
            tamanho = os.path.getsize(os.path.join(pasta, nome))
            if info.file_size != tamanho:
                falhar("sprites.zip: %s tem %d bytes, romfs tem %d"
                       % (nome, info.file_size, tamanho))
        for nome in formas:
            info = zf.getinfo("sprites/formas/" + nome)
            tamanho = os.path.getsize(os.path.join(pasta_formas, nome))
            if info.file_size != tamanho:
                falhar("sprites.zip: formas/%s tem %d bytes, romfs tem %d"
                       % (nome, info.file_size, tamanho))
    print("OK: tools/sprites.zip com %d sprites (%d base + %d formas, "
          "%d bytes, %.2f MiB)"
          % (len(esperados_zip), len(esperados), len(formas),
             os.path.getsize(zippath),
             os.path.getsize(zippath) / 1048576.0))

    # 3. Carregador: padrao %04d.png, SD (opcional) -> romfs (embutido).
    sprite_c = ler("source/sprite.c")
    if 'SPRITE_DIR "sdmc:/3ds/Pokedex3DS/sprites"' not in sprite_c:
        falhar("sprite.c nao usa sdmc:/3ds/Pokedex3DS/sprites (sobrescrita SD)")
    if 'SPRITE_ROMFS_DIR "romfs:/sprites"' not in sprite_c:
        falhar("sprite.c nao usa romfs:/sprites (embutido)")
    if "%04d.png" not in sprite_c:
        falhar("sprite.c nao usa o padrao %04d.png")
    print("OK: sprite.c usa %04d.png; SD (opcional) -> romfs (embutido)")
    if "__builtin_bswap32" not in sprite_c:
        falhar("sprite.c sem __builtin_bswap32 (correcao R,G,B,A -> A,B,G,R)")
    if "GPU_LINEAR" not in sprite_c:
        falhar("sprite.c sem GPU_LINEAR (minificacao suave)")
    if "sprite_carregar_reduzido" not in sprite_c:
        falhar("sprite.c sem sprite_carregar_reduzido (grade 6x5)")
    print("OK: sprite.c corrige canais (bswap32), GPU_LINEAR, pre-reducao")

    # 4. main.c: romfs montado, cache so da pagina atual, sem .t3x.
    main_c = ler("source/main.c")
    for trecho in ("romfsInit()", "romfsExit()", "carregarPaginaGrade()",
                   "spriteDaGrade(", "gradeSprites[", "sprite_carregar_reduzido("):
        if trecho not in main_c:
            falhar("main.c sem %s" % trecho)
    for resto in ("pokeSheet", "sprites.t3x", "sprites.count",
                  "C2D_SpriteSheetLoad("):
        if resto in main_c:
            falhar("main.c ainda tem resto do SD .t3x: %s" % resto)
    if "GRADE_MAX_SPRITES 30" not in main_c:
        falhar("main.c sem GRADE_MAX_SPRITES 30 (= GRID_PER_PAGE 6x5)")
    print("OK: main.c monta o romfs, cache so da pagina atual (30 sprites), "
          "sem resto do .t3x/.count")

    print("Tudo certo.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
