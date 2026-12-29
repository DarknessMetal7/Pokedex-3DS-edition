# Pokédex 3DS edition

Pokédex Nacional completa para Nintendo 3DS, por **DarknessMetal7**.

> **Som da logo (2026-12-29):** a logo Team Darkness Metal entra com fade-in suave, zoom sutil centrado sem cortar, leve pulso de brilho e fade-out; junto dela toca o riff de guitarra metal oficial aprovado pelo Guigo, embutido em 22050 Hz e volume seguro; pular a logo corta o som, a BGM só começa depois e falha de áudio nunca impede o app de abrir. No teste em aparelho, confira efeito e som na logo, corte ao pular/HOME e BGM sem sobreposição.
Quarto homebrew do projeto (os outros: Tomodachi Life Save Editor,
Pokémon Save Editor e Pokémon Comparator).

![Banner](banner.png)

## Versão 1.1.0 (2026-12-29) — logo Team Darkness Metal

- **Logo da desenvolvedora na abertura**: a logo aprovada da
  **Team Darkness Metal** (`gfx/logo_team.png`, 400×240) aparece em
  tela cheia na tela de cima por ~2,4 s (144 quadros), **antes da
  interface e da música de fundo**, igual aos outros projetos.
  **Qualquer botão ou toque pula.** Se a logo não carregar, o app
  abre normal — ela nunca impede o uso. Fechar pelo **HOME**
  durante a logo sai limpo, sem iniciar a música.
- A logo é a **3ª imagem do atlas** `gfx/sprites.t3s` (ao fim da
  lista, sem deslocar os fundos: 0 = cima, 1 = baixo, 2 = logo).
- **Correção do crash ao sair** (2026-12-22, mesmo defeito do
  Pokémon Save Editor): GPU sincronizada antes de apagar
  texturas/targets, `textBuf` apagado antes do `romfsExit`, BGM
  desligada antes de desmontar o romfs (e só desmonta se montou) e
  targets apagados entre `C2D_Fini` e `C3D_Fini`. A correção já
  estava no código local; esta versão é a que a leva para teste.
  **Ainda falta o teste no 3DS real** — não é "pronto" antes disso.
- Versão visível no cabeçalho da lista e na tela da logo
  (**v1.1.0**), na descrição do `.smdh` e no `.cia`
  (makerom 1.1.0).

### Como testar esta versão

1. **Desinstale a versão antiga e instale a nova** (`.cia` pelo
   FBI) — **nunca instale por cima**. Para o `.3dsx`, substitua o
   `.3dsx` + `.smdh` na pasta `3ds/` do SD.
2. Abra e confira a **logo Team Darkness Metal**; aperte um botão
   para pular e confira que a tecla não vaza para a interface
   (ex.: pular com START não abre o menu).
3. Teste a saída nos dois formatos (`.cia` e `.3dsx`): **B de novo**
   na lista (confirmação de saída), o **START** (menu) depois da
   logo e **fechar pelo HOME** — inclusive durante a logo. Não
   pode crashar em nenhum deles.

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
- **Grade estilo PKSM (Opção A)**: na tela de baixo, grade de
  toque 6×5 (30 Pokémon por página) só com sprite grande + número
  e **barrinha lateral de rolagem** (tocar/arrastar rola a grade);
  na tela de cima, o selecionado em destaque (sprite grande, nome,
  tipos, habilidades e formas disponíveis). Primeiro toque
  seleciona, segundo toque no mesmo Pokémon abre a página.
  **L/R rola a grade de página** (próximos/anteriores).
- **Página do Pokémon**: sprite grande, forma atual, tipos,
  habilidades e status base com barras + total na tela de cima;
  abas de toque **Formas / Golpes / Itens / Mais** na tela de
  baixo ("Mais" traz características, evolução, os sets e
  Mega/Gigantamax/Dynamax registrados na base). **D-pad
  Esquerda/Direita troca as abas** (igual L/R). Formas são
  trocáveis (X, D-pad Cima/Baixo na aba Formas ou toque); como só há sprite da espécie
  base, a tela avisa "(sprite da especie base)".
- **Busca, filtro e ordenação de verdade**: busca por nome ou
  número (teclado de toque), filtro por geração e por tipo e
  ordenação por Dex, nome ou total — a grade mostra a lista
  filtrada/ordenada.
- **Só consulta**: este app **NÃO edita saves** nem injeta nada.
  Ele só mostra informações.
- **Música de fundo em loop**: toca desde a tela principal (e
  continua nas outras telas, sem reiniciar), via NDSP, do arquivo
  embutido `romfs:/bgm.wav` (22050 Hz, mono, 16 bits, ~19,9 s —
  leve para o Old 3DS). Vale no `.cia` e no `.3dsx`. É diferente
  do som do banner (`banner.wav`, só no menu do 3DS com o `.cia`
  instalado), que continua igual. Se o áudio falhar por algum
  motivo, o app segue normal, em silêncio.

## Sem contorno vermelho (só estudo)

A Pokédex é **só para consultar/estudar** — não edita save nenhum.
Por isso ela **não mostra contorno vermelho**: Pokémon e formas de
qualquer geração (inclusive Gen 8 e Gen 9, de jogos posteriores
aos de 3DS) aparecem iguais aos demais, sem marca nenhuma. O
contorno vermelho é só para os **editores de save** (Pokémon Save
Editor e Pokémon Cloner), onde ele indica o que não pode ser
injetado naquele jogo.

## Controles

Convenções do PKSM:

| Tecla | Ação |
|---|---|
| D-pad / Circle Pad | Grade: mover o cursor (segurar repete) · Página: Esquerda/Direita troca a aba |
| A | Abrir a página do Pokémon (na página: próxima aba) |
| B | Voltar para a mesma célula (na lista: pergunta se quer sair; B de novo sai) |
| L / R | Lista: rolar a grade de página (próximos/anteriores) · Página: trocar de aba |
| X | Trocar de forma (resumo e página) |
| Y | Buscar (teclado de toque; X apaga, START confirma, B cancela) |
| START | Menu: buscar, filtrar, ordenar, ir para geração, limpar, ajuda |
| SELECT (segurado) | Ajuda de botões da tela atual |
| Toque | Grade (1º seleciona, 2º abre), barrinha lateral (tocar/arrastar rola), botões Buscar/Filtrar/Geração/Ajuda, abas e formas |

Na página, D-pad Esquerda/Direita troca a aba (igual L/R) e
Cima/Baixo rola o conteúdo da aba (na aba Formas, troca a forma);
X também troca a forma. Filtrar/ordenar:
botão **Filtrar** ou menu START (geração, tipo, ordem Dex/nome/
total); **Geração** filtra a geração escolhida.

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

Os 1025 sprites **não cabem** na memória do 3DS de uma vez — por
isso o app carrega **sob demanda só a página atual da grade 6×5
(30 sprites) + o sprite grande do selecionado**, e libera ao
trocar de página/filtro (ver `source/sprite.c` e o cache em
`source/main.c`). Os sprites da grade são **pré-reduzidos para
48×48** (média de área) antes de subir para a GPU: textura 64×64
(16 KB) por célula, ~480 KB a página inteira, em vez de ~1,9 MB
se fossem 30 texturas 128×128 — seguro no Old 3DS. O sprite
grande continua 96×96 (textura 128×128, 64 KB, um só por vez).
A minificação final usa `GPU_LINEAR` (sem serrilhado).

> **Correção das cores:** na versão anterior os sprites saíam
> cinza/desbotados no 3DS real. Causa: o lodepng entrega os pixels
> em R,G,B,A, mas o formato `GPU_RGBA8` do 3DS espera A,B,G,R —
> copiar direto trocava os canais. A correção inverte os bytes de
> cada pixel (`__builtin_bswap32`) no upload, em `source/sprite.c`.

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

Uma amostra de 10 espécies (5 de jogos de 3DS + 5 de jogos posteriores)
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
| `source/main.c` | O app (C, citro2d): grade 6×5, página com abas, busca/filtro/menu |
| `source/sprite.c` / `source/sprite.h` | Sprites do romfs sob demanda (correção de canais + pré-redução da grade) |
| `source/audio.c` / `source/audio.h` | Música de fundo em loop via NDSP (2 buffers, sem thread; falha = silêncio) |
| `romfs/bgm.wav` (~19,9 s) | Música de fundo embutida (22050 Hz, mono, 16 bits) |
| `tools/check_sintaxe.sh` / `tools/check_sprites.py` | Checagens locais (sintaxe com stubs + sprites embutidos) |
| `tools/stubs/` | Stubs mínimos de libctru/citro2d só para a checagem de sintaxe no PC |
| `mockups/` | Mockups aprovados da reconstrução (Opção A estilo PKSM) |
| `source/data.h` | Structs e regras (tipos, sets) |
| `source/pokedex.c` | Tabela das 1025 espécies + efetividade |
| `source/guias.c` | Evoluções + sets de cada espécie |
| `source/formas.c` | Tabela das formas + sets |
| `Makefile` | Build (baseado no do Tomodachi V4.3) |
| `PokedexReal.rsf` | Metadados do .cia (UniqueId 0xFF3FE) |
| `.github/workflows/build.yml` | Build automático |
| `icon.png` (48x48) | Ícone do app |
| `banner.png` (256x128) | Banner do app |
| `banner.wav` (~2,8 s) | Som do banner no menu do 3DS ("ten ten tem plain", criado por nós e aprovado pelo Guigo em 2026-12-11; 22050 Hz, mono, 16 bits) |
| `top.png` (400x240) | Fundo da tela de cima |
| `bottom.png` (320x240) | Fundo da tela de baixo |
| `gfx/sprites.t3s` | Lista do atlas para o tex3ds (fundos + logo ao fim) |
| `gfx/logo_team.png` (400x240) | Logo Team Darkness Metal da abertura (índice 2 do atlas) |

## Limitações conhecidas

- A **versão anterior** (lista/grade 5×3) foi testada em 3DS
  real: funcionava, mas a lista era apertada e os sprites saíam
  cinza (canais trocados — ver "Sprites dos Pokémon").
- A **reconstrução Opção A** foi **testada e aprovada no 3DS
  real** em 2026-12-11 (grade, toque, página com abas e cores).
  Os ajustes seguintes (sem contorno vermelho, D-pad nas abas,
  L/R rolando a grade e barrinha lateral) aguardam o próximo
  teste no hardware. O app não toca em saves.
- O **som do banner** ("ten ten tem plain", `banner.wav`) só
  existe no **.cia instalado**: é o banner que o menu do 3DS
  mostra/toca ao selecionar o ícone. O `.3dsx` aberto pelo Homebrew
  Launcher não tem banner nem som de menu. O som foi aprovado pelo
  Guigo ouvindo o arquivo; a confirmação no menu do 3DS real vem
  no próximo teste.
- A **música de fundo** (`romfs/bgm.wav`) ainda não tem botão de
  mudo/volume no app — o volume é fixo (mix 0.6 no NDSP); o volume
  do console continua valendo. A confirmação no 3DS real vem no
  próximo teste.
- Formas usam o sprite da espécie base (a tela avisa); não há
  sprites individuais de Mega/Gigantamax/regionais no pacote.
- "Dynamax" na aba Mais só aparece quando há forma Gigantamax
  registrada; a base não tem campo próprio de Dynamax.
- Os sets marcados "(SUGESTAO)" são sugestões geradas por modelo,
  não sets de torneio.
- O primeiro build real é o do GitHub Actions (não há devkitARM
  nesta máquina).

## Licença e créditos

Projeto pessoal de DarknessMetal7. Dados dos Pokémon © Nintendo /
Creatures Inc. / GAME FREAK inc. — usados como referência, sem
fins comerciais. O app não é afiliado à Nintendo nem à The
Pokémon Company.
