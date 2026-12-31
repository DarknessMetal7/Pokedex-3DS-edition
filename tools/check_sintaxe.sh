#!/bin/sh
# Checagem de sintaxe no PC (stubs em tools/stubs/).
# Uso: sh tools/check_sintaxe.sh
# Os stubs NAO sao as headers reais do devkitARM e NAO servem
# para compilar o app de verdade - o build real e o GitHub
# Actions (ver .github/workflows/build.yml).
set -e
cd "$(dirname "$0")/.."
echo "== sintaxe (gcc -fsyntax-only, stubs) =="
# audio.c usa NDSP (stubs em tools/stubs/3ds/ndsp/).
for f in source/main.c source/pokedex.c source/guias.c source/formas.c source/sprite.c source/lodepng.c source/audio.c source/logo_som.c; do
    echo "--- $f"
    gcc -fsyntax-only -std=gnu11 -Wall -Wextra -I tools/stubs -I source "$f"
done
echo "== regressoes (logo Team Darkness Metal / saida / versao) =="
python3 - <<'PYEOF'
import struct
main = open("source/main.c").read()
t3s = [l.strip() for l in open("gfx/sprites.t3s") if l.strip() and not l.startswith("--")]
assert t3s == ["top.png", "bottom.png", "logo_team.png"], t3s
cab = open("gfx/logo_team.png", "rb").read(24)
assert cab[:8] == b"\x89PNG\r\n\x1a\n" and struct.unpack(">II", cab[16:24]) == (400, 240)
assert "C2D_SpriteSheetGetImage(sheet, 2)" in main
assert "LOGO_TEAM_QUADROS 144" in main
splash = main[main.index("static int mostrarLogoTeam"):main.index("/* --- Acoes --- */")]
assert "aptMainLoop()" in splash and "hidKeysDown()" in splash
corpo = main[main.index("int main("):]
assert corpo.index("romfsInit()") < corpo.index("mostrarLogoTeam()") < corpo.index("bgm_init()")
assert "if (!mostrarLogoTeam()) goto saida;" in corpo
saida = main[main.rindex("C3D_FrameSync();"):]
assert saida.index("C3D_FrameSync();") < saida.index("C2D_SpriteSheetFree(sheet)")
assert saida.index("C2D_TextBufDelete(textBuf)") < saida.index("romfsExit();")
assert saida.index("bgm_exit();") < saida.index("romfsExit();")
assert "if (romfsOk) romfsExit();" in saida
assert saida.index("C3D_RenderTargetDelete(topTarget)") < saida.index("C3D_Fini();")
assert '#define APP_VERSAO "1.1.0"' in main
assert "v1.1.0" in open("Makefile").read()
assert "-major 1 -minor 1 -micro 0" in open(".github/workflows/build.yml").read()
assert "Versão 1.1.0" in open("README.md").read()
print("OK: logo indice 2/144 quadros/nao pulavel/HOME, saida ordenada, versao 1.1.0")
PYEOF
echo "== sprites embutidos (romfs) =="
python3 tools/check_sprites.py
# Som oficial da logo (riff aprovado 2026-12-29): embutido
# 22050 Hz, toca na logo, para antes da BGM, falha silenciosa.
python3 -c "
main=open('source/main.c').read(); som=open('source/logo_som.c').read(); dados=open('source/logo_som_data.h').read()
assert 'logo_som_tocar();' in main and 'logo_som_parar();' in main
assert main.index('logo_som_tocar();') < main.index('logo_som_parar();')
assert 'LOGO_SOM_VOLUME 0.55f' in som and 'ndspExit();' in som
assert 'dspfirm.cdc' in som and '22050 Hz' in dados
efeito=open('source/logo_efeito.h').read()
assert 'logo_efeito_escala' in main and 'logo_efeito_alfa' in main and 'logo_efeito_brilho' in main
assert '0.958f' in efeito and 'escala > 1.0f ? 1.0f' in efeito
print('  ok som/efeito da logo: riff, fade/zoom/brilho, parar antes da BGM')
"
echo "OK"

# Intro desenvolvedora (2026-12-30): etapa "Team Darkness Metal
# Apresenta" (90 quadros) antes da logo com riff; intro inteira
# NAO pulavel (botao/toque consumido), HOME via aptMainLoop.
python3 -c "
main=open('source/main.c').read(); efeito=open('source/logo_efeito.h').read()
assert 'LOGO_APRESENTA_QUADROS 90' in efeito and 'logo_apresenta_alfa' in main
assert main.index('\"Apresenta\"') < main.index('logo_som_tocar();')
assert 'hidKeysDown() != 0) break' not in main and 'para pular' not in main
print('  ok intro: Apresenta 90q + logo 144q nao pulavel, riff depois do texto')
"
