# Pokédex 3DS edition

Pokédex Nacional completa para Nintendo 3DS, por **DarknessMetal7**.
Quarto homebrew do projeto (os outros: Tomodachi Life Save Editor,
Pokémon Save Editor e Pokémon Comparator).

![Banner](banner.png)

## O que o app faz

- **Pokédex Nacional completa**: todos os Pokémon existentes
  (nº 1–1025) e todas as suas formas até então — regionais
  (Alola, Galar, Hisui, Paldea), Mega Evoluções, Gigantamax e
  outras formas alternativas.
- **Guia em português para cada Pokémon**: número, nome, tipos,
  habilidades (incluindo a oculta), stats base + total, evoluções,
  golpes principais e as **melhores combinações para competitivo**:
  item recomendado, habilidade ideal, nature ideal e os 4 golpes —
  para **singles** e para **duplas (VGC)**.
- **Lista ou grade**: aperte Y (ou SELECT) para alternar entre a
  visualização em lista (nome + número + tipos) e em grade
  (células com o sprite/emblema de cada Pokémon).
- **Só consulta**: este app **NÃO edita saves** nem injeta nada.
  Ele só mostra informações.

## Regra de vitrine

Pokémon e formas de **jogos posteriores aos de 3DS** (Gen 8 e Gen 9)
aparecem normalmente para consulta, marcados como
**"[SO VITRINE]"** — dá para ver tudo sobre eles, mas eles não
existem nos jogos de 3DS. A mesma regra vale para itens, natures,
formas e habilidades mostrados nas informações: o que é de jogo
posterior e não existe nos jogos de 3DS fica só de vitrine.

## Controles

| Tecla | Ação |
|---|---|
| D-pad Cima/Baixo | Navegar (na grade: pula uma linha) |
| D-pad Esquerda/Direita | Navegar (avança ou volta 1) |
| L / R | Pular para a geração anterior / seguinte |
| A | Abrir o guia do Pokémon selecionado |
| B | Voltar (na lista/grade: pergunta se quer sair; B de novo sai) |
| Y ou SELECT | Alternar lista / grade |
| X (no guia) | Trocar de forma do Pokémon |
| START | Minimizar para o menu HOME sem fechar o app |

No guia, Cima/Baixo rola o painel de combinações na tela de baixo.

## Sets competitivos: leia com atenção

Cada guia traz dois sets: **singles** e **duplas (VGC)**.

- Sets marcados **"(consagrado)"** são sets reconhecidos do
  competitivo (item, habilidade, nature e golpes usados em torneio).
- Sets marcados **"(SUGESTAO)"** foram gerados por modelo a partir
  dos dados oficiais (tipos, stats, habilidades e learnset) — são
  combinações sensatas, mas **não** são sets consagrados. Use como
  ponto de partida e ajuste ao seu gosto.

Nomes de espécies, habilidades, golpes, itens e natures estão em
inglês, como nos jogos de 3DS (que não têm pt-BR). Toda a
interface, os tipos, as evoluções e as descrições são em pt-BR.
O texto do app é sem acentos (a fonte padrão do 3DS pode não
renderizar acentos).

## Sprites dos Pokémon

Os 1025 sprites vão **embutidos no app** (`.cia`/`.3dsx`), em
`romfs:/sprites/%04d.png` (PNGs 96x96, fonte PokeAPI — os mesmos do
Pokémon Save Editor V2). **Não precisa de nenhum arquivo no SD**:
é só instalar e usar, offline.

Os 1025 sprites **não cabem** na memória do 3DS de uma vez (só
6 MB de VRAM) — por isso o app carrega **sob demanda só os 15 da
página da grade exibida** e libera ao trocar de página (ver
`source/sprite.c` e o cache em `source/main.c`).

**Sobrescrita opcional no SD:** se você quiser um sprite
personalizado, coloque o PNG dele em
`sdmc:/3ds/Pokedex3DS/sprites/%04d.png` (ex.: `0001.png` =
Bulbasaur) — o arquivo do SD ganha do embutido. Sem o arquivo
no SD, o app usa o sprite embutido; sem sprite em nenhum lugar,
cada célula da grade mostra o emblema do tipo (bola colorida)
no lugar do sprite.

Os 1025 PNGs **não vão soltos no repo** (o upload web não aguenta
1025 arquivos): vão num zip em `tools/sprites.zip` e o workflow
do GitHub Actions extrai o zip para `romfs/sprites/` antes do
`make` (passo "Extrair sprites embutidos p/ romfs"). Para conferir
localmente: `python3 tools/check_sprites.py` (também roda no
`sh tools/check_sintaxe.sh`).

## Instalação

Precisa de um 3DS com CFW (Luma3DS).

- **.cia (recomendado)**: instale o `Pokedex3DSEdition.cia`
  com o FBI. O ícone aparece no menu HOME.
- **.3dsx**: copie `Pokedex3DSEdition.3dsx` e
  `Pokedex3DSEdition.smdh` para a pasta `3ds/` do cartão SD e
  abra pelo Homebrew Launcher.

UniqueId do .cia: **0xFF3FE** (diferente do Pokémon Save Editor,
0xFF400, e do Tomodachi Life Save Editor, 0xFF3FF — não conflita
com nenhum dos dois).

## Fontes dos dados

- Pokédex oficial (pokemon.com)
- Pokémon HOME
- Dados dos próprios jogos (stats base, tipos, habilidades e
  learnsets oficiais)
- Serebii e bases de dados dos jogos como apoio (marcado quando
  usado)

Uma amostra de 10 espécies (5 de jogos de 3DS + 5 de vitrine)
foi conferida contra as fontes oficiais antes da entrega. Se
você achar algum dado errado, avise: as tabelas são corrigíveis
numa próxima versão.

## Como compilar (GitHub Actions)

O build é automático: cada push na branch `main` roda o
workflow `.github/workflows/build.yml` (imagem
`devkitpro/devkitarm`), que gera `.cia`, `.3dsx` e `.smdh`
e publica o artefato `Pokedex3DSEdition`.

Para compilar localmente é preciso do devkitARM + libctru +
citro2d/citro3d instalados e rodar `make` na raiz do projeto.

## Arquivos

| Arquivo | O que é |
|---|---|
| `source/main.c` | O app (C, citro2d) |
| `source/data.h` | Structs e regras (tipos, vitrine, sets) |
| `source/pokedex.c` | Tabela das 1025 espécies + efetividade |
| `source/guias.c` | Evoluções + sets de cada espécie |
| `source/formas.c` | Tabela das formas + sets |
| `Makefile` | Build (baseado no do Tomodachi V4.3) |
| `PokedexReal.rsf` | Metadados do .cia (UniqueId 0xFF3FE) |
| `.github/workflows/build.yml` | Build automático |
| `icon.png` (48x48) | Ícone do app |
| `banner.png` (256x128) | Banner do app |
| `top.png` (400x240) | Fundo da tela de cima |
| `bottom.png` (320x240) | Fundo da tela de baixo |
| `gfx/sprites.t3s` | Lista dos fundos para o tex3ds |

## Limitações conhecidas

- Não testado em 3DS real nem em save real (o app não toca em
  saves, mas as telas, fontes e controles precisam do teste no
  hardware).
- Sprites individuais só aparecem com o pacote opcional do SD
  (ver "Sprites dos Pokémon" acima).
- Os sets marcados "(SUGESTAO)" são sugestões geradas por modelo,
  não sets de torneio.
- O primeiro build real é o do GitHub Actions (não há devkitARM
  nesta máquina).

## Licença e créditos

Projeto pessoal de DarknessMetal7. Dados dos Pokémon © Nintendo /
Creatures Inc. / GAME FREAK inc. — usados como referência, sem
fins comerciais. O app não é afiliado à Nintendo nem à The
Pokémon Company.
