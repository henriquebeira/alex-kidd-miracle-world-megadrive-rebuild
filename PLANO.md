# Plano — rebuild do zero de AKMW para Mega Drive

## 1. Auditoria do original (lhsazevedo/akmw)

- **O que é:** disassembly do Alex Kidd in Miracle World (SMS, 1986), em
  assembly Z80 (WLA-DX v10.1). ~26 mil linhas. Compila as ROMs Rev0 e Rev1
  byte a byte idênticas às originais (SHA1 Rev1
  `6d052e0cca3f2712434efd856f733c03011be41c`).
- **Não é C nem código-fonte original da Sega:** é engenharia reversa com
  labels renomeados. O port é, portanto, uma **reimplementação em C** guiada
  pelo disassembly + dados — não uma tradução linha a linha.
- **Organização (`akmw_orig/src/`):**
  - `baserom.asm`, `header.asm`, `defines.asm`, `structs.asm`,
    `variables.asm`, `constants*.asm` — base, structs, variáveis, constantes.
  - `engine/` — `states/` (title, demo, map, levelStarting, gameplay,
    levelCompleted, lifeLost, bonus, shop, textbox, battle),
    `entity/` (spawn, colisão, pontos), `loadLevel*.asm`,
    `decompressNametable.asm`, `decompressTilesToVram.asm`,
    `updateLevelTiles.asm`, `updatePalette.asm`.
  - `entities/` — ~70 arquivos, um por entidade/comportamento (alex, arrow,
    bat, chokkinna, gooseka, janken, parplin, merman, octopus, seahorse,
    frog, ghost, plant, riceBall, moneyBag, etc.) + `updatersPointers.asm`.
  - `data/` — `levels/` (17 fases, cada uma com `descriptor.asm`,
    `screenDescriptors.asm`, `screenDescriptorsPointers.asm`),
    `palettes.asm`, `shop.asm`, `messages.asm`, `spriteDescriptors.asm`,
    `alexFrameDescriptors.asm`, `opponentSettings.asm`,
    `questionMarkBoxItems.asm`, `metatileNametable*.asm`, `entityPoints.asm`.
  - `graphics/` — tilesets `.bin` (mainTileset, mainSet2–5, level7/8/11/14/
    16/17MainSet), `map.png`, `score.asm`, `tiles.asm`.
  - `audio/` + `data/audio/` — handlers, notas, `soundData.bin`.
  - `text/` — textos das telas (shop, chefes, pedra do Hirota, etc.).
  - `tools/` — `level-parser`, `level-viewer`, `sound-parser`, `tile2png`.
- **Fases (17, em ordem, `data/levels/descriptors.asm`):**

  | # | Fase | Telas | Scroll | Música |
  |---|---|---|---|---|
  | 1 | Mt. Eternal, parte 1 (vertical) | 2×9 | $81 | base |
  | 2 | Mt. Eternal, parte 2 | 17×0 | $08 | base |
  | 3 | Lake Fathom (natação) | 5×1 | $28 | underwater |
  | 4 | Ilha de St. Nurari | 4×0 | $08 | base |
  | 5 | Lake Fathom, parte 2 | 15×1 | $48 | peticopter |
  | 6 | Vila de Namui | 8×0 | $08 | base |
  | 7 | Mt. Kave | 8×0 | $08 | base |
  | 8 | Blakwoods | 11×0 | $08 | base |
  | 9 | Rio | 15×1 | $48 | underwater |
  | 10 | Bingoo Lowland | 14×0 | $08 | base |
  | 11 | Castelo Radactian | 5×10 | $80 | castle |
  | 12 | Cidade de Radactian | 2×0 | $08 | base |
  | 13 | Pântano (reversa, anda p/ esquerda) | $FF×0 | $04 | peticopter |
  | 14 | Reino de Nibana, parte 1 | 1×0 | $08 | base |
  | 15 | Reino de Nibana, parte 2 | 10×0 | $08 | base |
  | 16 | Castelo de Janken | 7×7 | $80 | castle |
  | 17 | Cragg Lake | 1×1 | $01 | base |

  Scroll flags: bit 0 baixo, 1 cima, 2 esquerda, 3 direita, 7 vertical.
  `songs.asm` tem uma 18ª entrada (`SOUND_BASE_SONG`) sem fase.
- **Formato dos dados de fase:** `LevelDescriptor` (bank, 2 ponteiros de
  layout, startScreenX/Y, x/yScreenCount, scrollFlags, ponteiro da tabela de
  metatiles). Layouts em `layouts.asm` são fluxos RLE (bytes de repetição
  $81–$92); o papel do 2º ponteiro de layout não está documentado no
  original. Metatiles: 2 tabelas de 256 entradas (A e B), cada entrada =
  bloco de 8 bytes = 4 tiles de 2 bytes (índice + atributo). Screen
  descriptors: 1º byte = nº de entidades, depois `tipo, X, Y, $00` por
  entidade. Colisão por atributo de tile (`TILE_SOLID_BIT = 7`,
  `TILE_SHOP_DOOR_BIT = 5`).
- **Spawn do Alex:** posição fixa por tabela (`startingPositions.asm`,
  quase todas X=$20, Y=$88; fase 1 $20,$58; fase 3 $40,$20; fase 13
  $E8,$70; fase 17 $10,$88). Não há procura de chão no spawn. Estados de
  spawn: $00 a pé; $01 nasce no barco (fase 9); $09 voando de Peticopter
  (fases 5 e 13). A fase 5 (Lake Fathom 2, onde fica a loja da moto) nasce
  voando de Peticopter.
- **Entidades:** struct de 32 bytes, array de 30. 99 tipos
  (`updatersPointers.asm`). Chefes: Janken $1C, Gooseka $1D, Chokkinna $1E,
  Parplin $1F (+ cabeças $0D–$0F, feitiço $1A, Shockwave $1B). Inimigos com
  nome: morcego, merman, polvo, macaco, planta, pássaro, peixe assassino,
  sapo, peixinho, cavalo-marinho, chama/escorpião, fantasma. Itens: saco de
  dinheiro, onigiri, St. Nurari, vida, pulseira. ~35 tipos `entity0xXX` sem
  nome (provavelmente blocos "?", portas, plataformas). Pontuação: 200
  (maioria), 400/600/800, chefes 2000.
- **Estados do jogo:** TITLE $0, TITLE_FROM_DEMO $1, DEMO $2 (5 demos em
  rotação; na fase 2 o Alex já nasce de moto), LEVEL_STARTING $3 (mapa de
  pergaminho se abrindo, Alex comendo onigiri), LEVEL_COMPLETED $4, SHOP $5,
  LIFE_LOST $6 (game over com continuar pagando), TEXT_BOX $7 (texto
  caractere a caractere), BONUS_LEVEL $8, JANKEN_GAME $9 (só constante — a
  luta roda dentro do gameplay), GAMEPLAY $A, MAP $B (pausa: inventário,
  seta, retoma a BGM correta).
- **Chefes (pedra-papel-tesoura):** 4 oponentes, 16 bytes cada em
  `opponentSettings.asm` (sprite, nome, animações, tabela de jogadas).
  Fluxo: textbox → dança → throw → resolve → se Alex perde vira estátua;
  vencendo a luta, a cabeça do chefe se destaca e voa e o Alex precisa
  acertá-la com soco. Chokkinna lança feitiços. Não lido: tabelas de jogadas
  e lógica exata do round.
- **Áudio:** engine em `audio.asm`, 7 canais de software (32 bytes cada),
  PSG. 9 músicas: Intro, Base, Underwater, Castle, Bike, Level Starting,
  Janken, Peticopter, Dead. SFX nomeados: soco, fumaça, bloco, moedas,
  powerup, pulo, splash, derrota, textbox, chefe derrotado, bolhas, folha,
  queda, raio, estrela, shockwave, tiro, cápsula, cabeça do chefe, contagem
  e throw do janken, game over, final.
- **Gráficos:** tilesets `mainTileset.bin`, `mainSet2–5.bin`,
  `level7/8/11/14/16/17MainSet.bin` + adicionais; loaders por fase. Paletas:
  16 entradas de 32 bytes = 2 paletas de 16 cores SMS por fase (a 2ª é
  quase sempre a do Alex); falta a paleta do Swamp (16 p/ 17 fases).
- **Moto — confirmado pela auditoria:** `updateAlexRidingMotorcycle` usa
  `alexRidingMotorcycleAnimationDescriptor`; acel. $0040/frame, vel. máx.
  $0400 (4,0 px/frame, ponto fixo 8.8), freio $FFC0/$0100; direita acelera,
  esquerda freia (sem ré), botão 1 pula.
- **Não encontrado / não lido:** tabelas de jogadas do janken, identidade
  dos ~35 `entity0xXX`, formato byte a byte do RLE de layout, papel do 2º
  ponteiro de layout, bit 5 ($20) dos scrollFlags de água, por que o Swamp
  tem `xScreenCount=$FF`, `palettePointers`/`tileUpdatersPointers`/
  `shopDoorsConfigs`/`data/shop.asm` (listados, não lidos), `e0Handlers`,
  e não há stage select/debug no original.

## 2. Arquitetura do port (SGDK, C)

- Um dono por paleta, desde o início: PAL0 = tiles do nível, PAL1 = Alex
  (+ moto, se compartilhar), PAL2 = inimigos, PAL3 = moto (se própria) /
  chefes. Nunca dois donos na mesma PAL.
- Posição em 16 bits, 8 fracionários (igual ao original).
- Sem `sprintf` no loop principal; sem `XGM2_play` / DMA pesado no primeiro
  frame da fase sem teste; `Z80_requestBus` com cuidado (suspeitos do freeze
  do port antigo — ver README).
- Pipeline Python em `tools/`: lê os `.asm`/`.bin` do original e gera dados
  C + PNGs para o rescomp. Não copiar arquivos do original para o projeto;
  gerar a partir deles.
- Teste da entrada da Parte 1 cedo e com frequência no Mednafen.

## 3. Marcos

1. **Título + Parte 1 jogável** — título, HUD, Alex anda/pula/soca, colisão
   com o mapa de Mt. Eternal 1, inimigos básicos, morte/game over, fim da
   fase. Critério: entrar na Parte 1 sem travar e atravessá-la.
2. **Parte 2 + shop + moto** — Mt. Eternal 2, tenda SHOP, menu de compra,
   Sukopako $200 com sprite real do original, acelerar/frear/pular, quebra
   de rochas, perda na água/dano.
3. **Lake Fathom / água** — natação, mergulho, cavalo-marinho, polvo.
4. **Demais fases, inimigos e chefes** — resto das 17 fases, Janken (pedra-
   papel-tesoura), Gooseka, Parplin, Chokkinna, mapa-múndi, textos.
5. **Telas, HUD, sons e fim de jogo** — demo, bônus, telas de texto, músicas
   e SFX, castelo do Janken, final.

## 4. Estado atual (10/12)

- Auditoria por leitura concluída (duas frentes: física/moto/shop e
  fases/inimigos/chefes/áudio/telas).
- Esqueleto do projeto criado (`src/`, `res/`, `tools/`, `testes/`).
- Marco 1 NÃO implementado; nenhum build do rebuild foi feito.
- **Build/teste:** liberados pelo Henrique em 10/12 ("Sim, pode construir e
  testar").
- **Repo de destino:** `henriquebeira/alex-kidd-miracle-world-megadrive-rebuild`
  (novo, público) — criado pelo Henrique em 10/12. Este é o primeiro commit
  nele, branch `main`.

## 5. Ferramentas reutilizáveis (~/workspace/rom-test/)

SGDK v2.00, `makefile.nolto`, `libmd-nolto.a`, Mednafen 1.29 sob Xvfb `:99`,
parser de PC de save state (`/tmp/pc.py`), leitura de RAM por âncora do mapa
+ `symbol.txt`, marcadores `VDP_drawText` de strings constantes.
ROMs de referência do port antigo: `rom_moto_mark.bin`
(sha256 começando em `6fd73250…`, com moto + marcadores, roda),
screenshots `mm_p1_right.png` / `sdbg2_p1_right.png`.
