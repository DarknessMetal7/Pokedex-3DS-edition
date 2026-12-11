# Upload e verificação do build — Pokédex 3DS Edition (Opção A)

Este roteiro é para o agente principal executar pela interface web do
GitHub, no Environment 1 já autenticado. Não usar o conector/MCP para
escrita (retorna 403). Repositório:
`https://github.com/DarknessMetal7/Pokedex-3DS-edition`, branch `main`.

Esta reconstrução muda somente os arquivos listados abaixo. O
workflow `.github/workflows/build.yml` **não mudou**, então ele não
precisa ser reenviado. Como o workflow já existe e roda a cada push
na `main`, os commits intermediários também podem disparar builds;
a verificação que vale é a do commit HEAD final (passo 5).

## Ordem obrigatória

Enviar **uma pasta por submissão**, nesta ordem, conferindo a lista de
arquivos antes de cada commit e verificando cada commit na página do
repositório antes do passo seguinte. Se um passo falhar ou o
resultado ficar incerto, parar e conferir o repositório antes de
repetir qualquer upload.

1. `tools/stubs/` — `3ds.h`, `citro2d.h`.
   Commit: `Pokedex 3DS: stubs de toque, Circle Pad e texto`
2. `tools/` — `check_sprites.py`.
   Commit: `Pokedex 3DS: checagem da grade 6x5 e das cores`
3. `docs/` — `upload-github.md` (este arquivo).
   Commit: `Pokedex 3DS: roteiro de upload da Opcao A`
4. Raiz — `README.md` (substituir o existente).
   Commit: `Pokedex 3DS: README da grade estilo PKSM`
5. `source/` — `main.c`, `sprite.c`, `sprite.h` (substituir os
   existentes). Este passo vai por último para o build final já
   enxergar código, checagens e documentação completos.
   Commit: `Pokedex 3DS: grade Opcao A estilo PKSM e cores corrigidas`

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
  `source/data.h`, `source/lodepng.c`, `source/lodepng.h`,
  `Makefile`, `PokedexReal.rsf`, `banner.png`, `icon.png`,
  `gfx/`, `tools/sprites.zip` e `.github/workflows/build.yml`
  (nada disso mudou nesta reconstrução);
- artefatos de build (`.3dsx`, `.cia`, `.smdh`, `.elf`, pasta
  `build/`).

## Verificação depois do último commit

1. Confirmar na página do repositório que o commit HEAD é o do
   passo 5 e anotar o SHA curto exibido.
2. Abrir somente para leitura:
   `https://api.github.com/repos/DarknessMetal7/Pokedex-3DS-edition/actions/runs?per_page=3`
3. Conferir se o run mais recente pertence a este repositório e se
   `head_sha` começa com o SHA do commit do passo 5. Reportar `id`,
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
busca, filtros, ordenação, toque (primeiro seleciona, segundo abre)
e correção dos canais de cor dos sprites (`__builtin_bswap32` em
`source/sprite.c`). A versão anterior foi testada no 3DS real; esta
reconstrução ainda não — cor/tamanho finais dos sprites, toque,
Circle Pad, métricas da fonte e desempenho da grade no Old 3DS só
se confirmam no teste dele.
