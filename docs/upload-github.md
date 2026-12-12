# Upload e verificação do build — Pokédex 3DS Edition (som do banner)

Este roteiro é para o agente principal executar pela interface web do
GitHub, no Environment 1 já autenticado. Não usar o conector/MCP para
escrita (retorna 403). Repositório:
`https://github.com/DarknessMetal7/Pokedex-3DS-edition`, branch `main`.

Esta mudança (pedida e aprovada pelo Guigo em 2026-12-11) coloca o
**som do banner** na Pokédex: ao selecionar o ícone no menu do 3DS,
toca o "ten ten tem plain" refinado, som criado por nós (sem
problema de licença), aprovado por ele ouvindo o arquivo.

- Novo arquivo na raiz: **`banner.wav`** (~2,8 s, 22050 Hz, mono,
  16 bits — convertido de `~/workspace/sons/ten-ten-tem-plain-v2.wav`,
  que era 44100 Hz; mesmo formato do `silent.wav` que o workflow
  gerava antes, dentro do limite de ~3 s do banner).
- `.github/workflows/build.yml`: o passo "Build CIA" não gera mais o
  `silent.wav`; usa `bannertool makebanner -i "$BANNER" -a banner.wav`.
  Se o `banner.wav` faltar, o build falha de propósito (`test -f`),
  para o som não sumir em silêncio.
- `README.md`: menciona o `banner.wav` na tabela de arquivos e nas
  limitações.
- Nenhum código do app, dado, sprite, `banner.png`, `icon.png`,
  `Makefile` ou RSF mudou.

**Importante:** o som do banner só existe no **.cia instalado** (é o
banner que o menu do 3DS toca ao selecionar o ícone). O `.3dsx`
aberto pelo Homebrew Launcher não tem banner nem som de menu. O
artefato continua entregando `.3dsx`, `.smdh` e `.cia`; para ouvir o
som, o Guigo precisa instalar o `.cia` novo (substituindo o antigo).

## Ordem obrigatória

Enviar **uma pasta por submissão**, nesta ordem, conferindo a lista de
arquivos antes de cada commit e verificando cada commit na página do
repositório antes do passo seguinte. Se um passo falhar ou o
resultado ficar incerto, parar e conferir o repositório antes de
repetir qualquer upload.

O workflow vai **por último**: se ele subisse antes do `banner.wav`,
o build intermediário falharia no `test -f banner.wav`.

1. `docs/` — `upload-github.md` (este arquivo).
   Commit: `Pokedex 3DS: roteiro do som do banner`
2. Raiz — `README.md` (substituir) e `banner.wav` (**arquivo novo**).
   Commit: `Pokedex 3DS: som do banner ten ten tem plain`
3. `.github/workflows/` — `build.yml` (substituir o existente).
   Commit: `Pokedex 3DS: workflow usa banner.wav no banner do CIA`

## Não enviar

- `mockups/` (material de aprovação, não faz parte do app);
- `romfs/sprites/*.png` soltos — os 1.025 PNGs continuam somente
  dentro de `tools/sprites.zip`, que **não mudou**;
- variantes de arte (`banner-antes-*.png`, `banner-com-borrao.png`,
  `banner-corrigido.png`, `icon-opcoes/`, `icon-v1-antigo.png`) e os
  outros sons de teste de `~/workspace/sons/` (só o `banner.wav` da
  raiz do projeto entra);
- `source/` (nada mudou), `Makefile`, `PokedexReal.rsf`,
  `banner.png`, `icon.png`, `gfx/`, `tools/`;
- artefatos de build (`.3dsx`, `.cia`, `.smdh`, `.elf`, `build/`).

## Verificação depois do último commit

1. Confirmar na página do repositório que o commit HEAD é o do
   passo 3 e anotar o SHA curto exibido.
2. Abrir somente para leitura:
   `https://api.github.com/repos/DarknessMetal7/Pokedex-3DS-edition/actions/runs?per_page=3`
3. Conferir se o run mais recente pertence a este repositório e se
   `head_sha` começa com o SHA do commit do passo 3. Reportar `id`,
   `head_sha` (7 caracteres), `status` e `conclusion`.
4. Se `status` ainda for `queued`/`in_progress`, aguardar e repetir a
   leitura da API; não confiar apenas em relato visual da página.
5. Se `conclusion` for `success`, o link de download é
   `https://github.com/DarknessMetal7/Pokedex-3DS-edition/actions/runs/<id>`
   e o artefato esperado é `Pokedex3DSEdition` com `.3dsx`, `.smdh`
   e `.cia`. Avisar o Guigo que o som só toca com o **.cia novo
   instalado** (selecionar o ícone no menu do 3DS), não pelo `.3dsx`.
6. Se falhar, ler o log do passo que falhou antes de alterar qualquer
   arquivo; corrigir a causa no workspace, reenviar só o arquivo
   alterado pela web e verificar o novo HEAD pela API. Não repetir um
   upload cujo resultado seja desconhecido sem antes conferir o
   repositório.

## Estado desta versão

Mesma Pokédex aprovada (Opção A, grade 6×5 com barrinha lateral,
D-pad nas abas, L/R rolando a grade, sem contorno vermelho — build
verde run 48918800382), agora com som de banner no .cia.
Verificações locais desta mudança: `sh tools/check_sintaxe.sh` e
`python3 tools/check_sprites.py` passando; `banner.wav` conferido
(2,80 s, 22050 Hz, mono, PCM 16 bits). O som foi aprovado pelo
Guigo ouvindo o arquivo; a confirmação tocando no menu do 3DS real
vem no próximo teste dele, com o .cia novo instalado.
