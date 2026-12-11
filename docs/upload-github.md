# Upload e verificação do build — Pokédex 3DS Edition (contorno vermelho)

Este roteiro é para o agente principal executar pela interface web do
GitHub, no Environment 1 já autenticado. Não usar o conector/MCP para
escrita (retorna 403). Repositório:
`https://github.com/DarknessMetal7/Pokedex-3DS-edition`, branch `main`.

Este ajuste pontual (pedido do Guigo em 2026-12-11, depois de ver
as telas do resultado da Opção A) muda somente os arquivos listados
abaixo: sai todo texto/marcador de "vitrine" da interface (selo,
marcador "V" da grade, "[VITRINE]" nas formas e legendas) e entra
**contorno vermelho no quadro** do Pokémon/forma de jogo posterior
aos de 3DS — na grade, no quadro do sprite (resumo e página), nos
chips de forma do resumo e na linha da forma na aba Formas,
combinando com a moldura de seleção ciano/amarela sem escondê-la.
O workflow `.github/workflows/build.yml` **não mudou**, então ele
não precisa ser reenviado. Como o workflow já existe e roda a cada
push na `main`, os commits intermediários também podem disparar
builds; a verificação que vale é a do commit HEAD final (passo 3).

## Ordem obrigatória

Enviar **uma pasta por submissão**, nesta ordem, conferindo a lista de
arquivos antes de cada commit e verificando cada commit na página do
repositório antes do passo seguinte. Se um passo falhar ou o
resultado ficar incerto, parar e conferir o repositório antes de
repetir qualquer upload.

1. `docs/` — `upload-github.md` (este arquivo).
   Commit: `Pokedex 3DS: roteiro do ajuste do contorno vermelho`
2. Raiz — `README.md` (substituir o existente).
   Commit: `Pokedex 3DS: README do contorno vermelho`
3. `source/` — `main.c` (substituir o existente). Este passo vai
   por último para o build final já enxergar código e documentação
   completos.
   Commit: `Pokedex 3DS: contorno vermelho sem selo de texto`

## Não enviar

- `mockups/` (prancha, telas e gerador são material de aprovação,
  não fazem parte do app);
- `romfs/sprites/*.png` soltos — os 1.025 PNGs continuam somente
  dentro de `tools/sprites.zip`, que **não mudou** e não precisa ser
  reenviado; o workflow extrai o zip para `romfs/sprites/` e exige
  exatamente 1.025 arquivos;
- variantes de arte (`banner-antes-*.png`, `banner-com-borrao.png`,
  `banner-corrigido.png`, `icon-opcoes/`, `icon-v1-antigo.png`);
- `source/pokedex.c`, `source/guias.c`, `source/formas.c`,
  `source/data.h`, `source/sprite.c`, `source/sprite.h`,
  `source/lodepng.c`, `source/lodepng.h`, `Makefile`,
  `PokedexReal.rsf`, `banner.png`, `icon.png`, `gfx/`, `tools/`
  (incl. `tools/sprites.zip`) e `.github/workflows/build.yml`
  (nada disso mudou neste ajuste);
- artefatos de build (`.3dsx`, `.cia`, `.smdh`, `.elf`, pasta
  `build/`).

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
   e `.cia`.
6. Se falhar, ler o log do passo que falhou antes de alterar qualquer
   arquivo; corrigir a causa no workspace, reenviar só o arquivo
   alterado pela web e verificar o novo HEAD pela API. Não repetir um
   upload cujo resultado seja desconhecido sem antes conferir o
   repositório.

## Estado desta versão

Grade 6×5 estilo PKSM na tela de baixo, resumo do selecionado na
tela de cima, página do Pokémon com abas Formas/Golpes/Itens/Mais,
busca, filtros, ordenação, toque (primeiro seleciona, segundo abre),
correção dos canais de cor dos sprites (`__builtin_bswap32` em
`source/sprite.c`) e, neste ajuste, contorno vermelho no quadro do
Pokémon/forma de jogo posterior aos de 3DS, sem nenhum texto de
"vitrine" na interface (a palavra só resta em comentários e nomes
internos do código). Verificações locais deste ajuste:
`sh tools/check_sintaxe.sh` e `python3 tools/check_sprites.py`
passando. A reconstrução Opção A ainda não foi testada no 3DS
real — cor/tamanho finais dos sprites, legibilidade do contorno
vermelho combinado com a seleção, toque, Circle Pad, métricas da
fonte e desempenho da grade no Old 3DS só se confirmam no teste
dele. Imagens do resultado regeneradas em `mockups/resultado/`
(não enviar ao GitHub).
