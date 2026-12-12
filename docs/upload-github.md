# Upload e verificação do build — Pokédex 3DS Edition (controles e barrinha)

Este roteiro é para o agente principal executar pela interface web do
GitHub, no Environment 1 já autenticado. Não usar o conector/MCP para
escrita (retorna 403). Repositório:
`https://github.com/DarknessMetal7/Pokedex-3DS-edition`, branch `main`.

Estes ajustes (pedidos do Guigo em 2026-12-11, depois de testar e
aprovar a Opção A no 3DS real — build verde run 48899704906) mudam
somente os arquivos listados abaixo:

- **Sem contorno vermelho na Pokédex** (é só estudo; contorno
  vermelho fica só em Editor/Cloner): removido da grade, do resumo,
  dos chips de forma e da aba Formas, sem nenhum texto de vitrine.
- **D-pad Esquerda/Direita troca as abas** na página do Pokémon,
  igual L/R (que continua trocando abas na página). Na grade, o
  D-pad continua movendo o cursor. Forma troca no X (e D-pad
  Cima/Baixo na aba Formas, como antes).
- **L/R rola a grade de página** na lista (próximos/anteriores
  depois do último mostrado na tela de baixo), mantendo a posição
  dentro da página. L/R não pula mais de geração — geração continua
  no botão Geração/menu START/filtro.
- **Barrinha lateral de rolagem** na grade (tela de baixo, à
  direita): trilho + cursor proporcional à página, tocável e
  arrastável para rolar pra cima e pra baixo. A grade encolheu só
  a largura da célula (50→48px, sprite continua 40px) para caber.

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
   Commit: `Pokedex 3DS: roteiro dos controles e da barrinha lateral`
2. Raiz — `README.md` (substituir o existente).
   Commit: `Pokedex 3DS: README dos controles e da barrinha lateral`
3. `source/` — `main.c` (substituir o existente). Este passo vai
   por último para o build final já enxergar código e documentação
   completos.
   Commit: `Pokedex 3DS: D-pad nas abas, L/R rola a grade, barrinha lateral e sem contorno`

## Não enviar

- `mockups/` (prancha, telas do resultado e gerador são material de
  aprovação, não fazem parte do app);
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
  (nada disso mudou nestes ajustes);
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
   e `.cia`. Antes de pedir o teste, enviar as imagens do resultado
   regeneradas em `mockups/resultado/` (grade com barrinha lateral
   e sem contorno; página do Charizard sem contorno).
6. Se falhar, ler o log do passo que falhou antes de alterar qualquer
   arquivo; corrigir a causa no workspace, reenviar só o arquivo
   alterado pela web e verificar o novo HEAD pela API. Não repetir um
   upload cujo resultado seja desconhecido sem antes conferir o
   repositório.

## Estado desta versão

Grade 6×5 estilo PKSM na tela de baixo com barrinha lateral de
rolagem tocável/arrastável, resumo do selecionado na tela de cima,
página do Pokémon com abas Formas/Golpes/Itens/Mais (D-pad
Esquerda/Direita e L/R trocam as abas), L/R rolando a grade de
página na lista, busca, filtros, ordenação, toque (primeiro
seleciona, segundo abre), correção dos canais de cor dos sprites
(`__builtin_bswap32` em `source/sprite.c`) e **nenhum contorno
vermelho** (Pokédex é só estudo). Verificações locais destes
ajustes: `sh tools/check_sintaxe.sh` e `python3
tools/check_sprites.py` passando. A Opção A foi testada e aprovada
no 3DS real em 2026-12-11; estes ajustes de controle/barrinha só se
confirmam no próximo teste dele (arrasto da barrinha, L/R de página
em página, D-pad nas abas). Imagens do resultado regeneradas em
`mockups/resultado/` (não enviar ao GitHub).
