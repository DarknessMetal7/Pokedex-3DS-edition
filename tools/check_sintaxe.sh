#!/bin/sh
# Checagem de sintaxe no PC (stubs em tools/stubs/).
# Uso: sh tools/check_sintaxe.sh
# Os stubs NAO sao as headers reais do devkitARM e NAO servem
# para compilar o app de verdade - o build real e o GitHub
# Actions (ver .github/workflows/build.yml).
set -e
cd "$(dirname "$0")/.."
echo "== sintaxe (gcc -fsyntax-only, stubs) =="
for f in source/main.c source/pokedex.c source/guias.c source/formas.c source/sprite.c source/lodepng.c; do
    echo "--- $f"
    gcc -fsyntax-only -std=gnu11 -Wall -Wextra -I tools/stubs -I source "$f"
done
echo "== sprites embutidos (romfs) =="
python3 tools/check_sprites.py
echo "OK"
