# Plano — rebuild de AKMW para Mega Drive

> **Estado em 30/12/2026: versão 1.1, build m477.** As 17 fases estão
> jogáveis, com 7 idiomas na mesma ROM. Este documento registra a
> auditoria do original, os marcos concluídos, o que ainda falta conferir
> e as lições do caminho. O resumo para quem chega está no `README.md`.

## 1. Auditoria do original (lhsazevedo/akmw)

- **O que é:** disassembly do Alex Kidd in Miracle World (SMS, 1986), em
  assembly Z80 (WLA-DX v10.1). ~26 mil linhas. Compila as ROMs Rev0 e Rev1
  byte a byte idênticas às originais.
- **Não é C nem código-fonte original da Sega:** é engenharia reversa com
  labels renomeados. O port é uma **reimplementação em C (SGDK)** guiada
  pelo disassembly + dados — não uma tradução linha a linha.
- **Regra do projeto (Henrique, reforçada várias vezes):** tudo o mais
  próximo do original — mecânicas, sprites, cores, sons, tempos, posições
  e hitboxes extraídos da fonte original (akmw, ROMs JP/UE, prints e
  vídeos), nunca redesenhar "parecido". As exceções pedidas pelo Henrique
  são sinalizadas com ⚠️ (seção 6).
- **Fases (17, em ordem):** Mt. Eternal 1–2, Lake Fathom 1, Namui 1,
  Lake Fathom 2, Namui 2, Mt. Kave, Blakwoods, River, Bingoo Lowland,
  Castelo Radactian, Cidade de Radactian, Swamp (reversa), Nibana 1–2,
  Castelo do Janken, Cragg Lake + final.
- **Dados de fase:** `LevelDescriptor`, layouts RLE, metatiles (2 tabelas
  de 256 entradas, bloco de 8 bytes = 4 tiles com atributo), screen
  descriptors (`tipo, Y, X, data` por entidade — atenção à ordem) e
  colisão por atributo de tile (sólido, porta de loja, água `$20`, mata
  `$70` etc.).
- **Spawn do Alex:** posição fixa por tabela (`startingPositions.asm`,
  quase todas X=$20, Y=$88), sem procura de chão. Nasce a pé, de barco
  (fase 9) ou voando de Peticopter (fases 5 e 13).
- **Entidades:** ~99 tipos. Chefes de jokenpo Guusuka, Chokkinna, Papurin
  e Janken; chefes de soco boi (fase 6) e urso (fase 8), 8 golpes cada;
  polvo, merman, macaco, planta, chama/escorpião, fantasma etc. Pontuação
  pela tabela original (chefes 2000, urso 800, boi/polvo/merman 600,
  onigiri +1000).
- **Áudio:** só PSG (SN76489), sem FM — mesmo no Master japonês com módulo
  FM, o Alex não usa FM. 9 músicas e SFX nomeados (`$81`–`$B1`); os sons
  do port são renderizados dos dados PSG originais (`tools/psg_render.py`).
- **Moto Sukopako:** sprite real são dados de tiles do original
  (`alexRidingMotorcycleAnimationDescriptor`), não PNG composto. Esquerda
  freia mas nunca para (mín. 1,0 px/frame, sem ré), máx. 4,0 px/frame;
  dano de inimigo na moto = morte; parede sólida não-quebrável perde a
  moto; bloco quebrável não tira velocidade.
- **Loja:** 9 itens (bengala $120, pó $100, Cápsula A $100, Cápsula B
  $120, telepatia $100, bracelete $100, Sukopako $200, vida $500,
  Peticopter $200), paleta própria, mensagem de esgotado ao reentrar.
- **Caixas:** só a caixa amarela "?" dá bracelete/fantasma/vida; a caixa
  com estrela dá dinheiro; pedra quebrável não dá dinheiro. Fantasma só
  mata depois que começa a se movimentar.
- **Não há stage select/debug no original** — o do port é recurso de
  teste (esquerda/direita, entra com +1000 de dinheiro).

## 2. Arquitetura do port (SGDK, C)

- Um dono por paleta: PAL0 = tiles do nível, PAL1 = Alex, PAL2 =
  inimigos, PAL3 = moto/chefes. Nunca dois donos na mesma PAL (o SMS
  compartilha 16 cores de sprite; o Mega separa).
- Posição em ponto fixo 8.8, como o original. Controles: **B soco,
  C pulo, A sem função**, START mapa/inventário.
- Câmera travada com streaming em anel: só a faixa nova é desenhada,
  linhas/colunas velhas são limpas, bitmap de blocos quebrados dimensionado
  para a maior fase. Tela do Mega (320×224) maior que a do SMS (256×192):
  preencher só as partes vazias (topos/laterais), sem mudar a jogabilidade
  — salvo exceções ⚠️.
- Pipeline Python em `tools/`: lê `.asm`/`.bin`/ROMs do original e gera
  dados C + PNGs/WAVs para o rescomp (`extract*`, `level3..17`,
  `capsule_a/b`, `psg_render`, `pack_rom` etc.). Não copiar arquivos do
  original para o projeto; gerar a partir deles. `akmw_orig/` é somente
  leitura e fica fora do GitHub.
- `tools/pack_rom.py` fecha a entrega: preenche a ROM até 2 MB, confere o
  fim declarado no cabeçalho (`0x1FFFFF`) e recalcula o checksum.

## 3. Marcos — concluídos

1. ✅ **Título + Mt. Eternal 1 jogável** — título (© SEGA 1986 intacta,
   HBEIRA 2026 embaixo), HUD, andar/pular/socar, inimigos, morte/continue.
2. ✅ **Mt. Eternal 2 + loja + moto** — tenda, compra, Sukopako com sprite
   real, acelerar/frear/pular, quebra de blocos sem perder velocidade.
3. ✅ **Lake Fathom / água** — natação com as sondas originais, alga e
   bloco quebrado submerso como água (atributo `$20`), polvo, segredo da
   ilha do céu.
4. ✅ **Demais fases, inimigos e chefes** — fases 4–17, Peticopter, barco,
   bengala, pó, cápsulas A/B, bracelete, jokenpo completo (dança, nuvem,
   nome dos chefes, telepatia), boi e urso, Castelo do Janken com
   segredos auditados entidade a entidade (80 entidades), Cragg Lake,
   pedras Sol/Lua, sequência de símbolos, coroa e final.
5. ✅ **Telas, sons e fim de jogo** — demos do título (fases 2–5), mapa/
   inventário, textos, músicas e SFX do PSG, GAME OVER/continue.
6. ✅ **7 idiomas na mesma ROM** (1.1) — ENGLISH / にほんご / BRASILEIRO /
   ESPAÑOL / FRANÇAIS / ITALIANO / DEUTSCH, todos traduzidos dos textos
   japoneses originais, sem censura; katakana extraído da ROM japonesa.
7. ✅ **Auditoria original × port** (m445/m446) — sons que faltavam
   (armadilha de chão `$A0`, queda `$9B`, cápsula `$90/$A5/$A7`, orbe do
   Janken `$96`, bloco descendente `$A2` etc.), sons inventados removidos,
   pontuação pela tabela original, loja esgotada, segredos conferidos.
8. ✅ **Cápsula A fiel** (m466–m472) — cápsula arremessada/pousa, solta 8
   mini Alex de corpo inteiro (tiles originais, de frente), 1 golpe cada,
   some após os 8; boi e urso levam 8 golpes.

## 4. Estado atual (30/12/2026, m477 / 1.1)

- ROM: `Alex Kidd in Miracle World (BR) [Mega Drive 1.1].bin`, 2 MB,
  cabeçalho e checksum corrigidos. Fidelidade estimada em **~95%**
  (estimativa, não medição).
- Código/texto atualizado no GitHub até a m477 (commit `9c539e1`) e
  README atualizado (`cba42ad`), em cima da refatoração do Henrique de
  16/12, sem apagar histórico.
- ⚠️ **Binários de `res/` fora do GitHub:** o conector só envia texto;
  155 arquivos PNG/WAV/VGM dependem de upload manual pela web. Sem eles,
  o build do GitHub Actions pode falhar, porque o `resources.res` aponta
  para esses arquivos.
- Teste de cada build no **BlastEm** antes de entregar (mais fiel; o
  Mednafen tolera leitura em endereço ímpar que o 68000 rejeita). Print de
  título/personagem parado não basta: entrar após o START, andar nos dois
  sentidos, socar/pular/agachar, cena corrigida na foto.

## 5. O que ainda falta / conferir

- **Demos do título dessincronizam** em alguns trechos (física diferente
  da do Master): demo 1 perde a moto no meio, demo 2 morre no primeiro
  polvo, demo 4 perde o Peticopter no primeiro pássaro. É o principal
  item para chegar mais perto de 100%.
- **Confirmação do Henrique pendente** em vários ajustes recentes
  (m466–m477 e anteriores): cápsula A no boi/urso jogando normal, urso
  golpeando após 3 socos, queda do topo na fase 17, batalha/diálogo/final
  em ES/FR/IT/DE, som no Mega Drive 2017 (hipótese do cabeçalho de 2 MB
  ainda não provada no aparelho) e console real/EverDrive nos pontos
  novos. Nada disso é dado como resolvido antes do teste dele.
- **Upload manual dos 155 binários de `res/`** para o repo ficar completo
  e o Actions compilar.
- Sala das lanças do Castelo Radactian já caiu frame no pico (m284, FPS
  mín. 47 medido) — não afirmar 60 FPS firme ali sem nova medição.

## 6. ⚠️ Exceções em relação ao original (pedidas pelo Henrique)

- Continue com 4× cima+B (original: 8×), mantendo os $400.
- 7 idiomas; inglês retraduzido do japonês (deixou de ser o ocidental
  oficial — ex.: "SHIT!" / "YOU LUCKY BASTARD!", mantidos por decisão do
  Henrique em 29/12 após conferir que o japonês é
  「くそっ。おれさまのまけだ。」/「うんのいいやつめ。」 e o ocidental
  oficial suavizou para "DARN IT. I LOSE." / "YOU BETTER ACCEPT THE
  INEVITABLE!").
- Caixa de diálogo larga (até 32 letras/linha, adaptável ao texto).
- Nome dos chefes sobre eles também em inglês/português (como no japonês).
- Técnica do final como "Punho Quebra-Blocos" e equivalentes latinos
  (original: ブロッ拳 / Brokken, nome próprio); "Rei Thunder" e
  equivalentes (original: サンダーおう).
- Caixa estrela com o som dos blocos normais (original tem som próprio
  `$A3`); som de queda mais baixo e cortando no pouso; tom de 12,4 kHz da
  moeda filtrado (não cabe no PCM do Mega).
- Morrer na superfície da Fathom 2 renasce equipado com o Peticopter.
- Peixinho pequeno com a caixa que mata 1px mais tolerante; hitboxes de
  inimigos 1px menores (a caixa de dano do Alex é a original, por estado).
- Pedras do Sol/Lua com som ao colocar (original é mudo).
- Mini da Cápsula A dando dano no boi durante o recuo (original atravessa
  sem dano e se perde); urso com a arma levantada golpeia após 3 socos
  seguidos (original: socar sem parar reinicia o levantado e o golpe
  nunca sai).
- Alex cai da altura máxima da tela na sala da porta Sol/Lua da fase 17
  (original nasce direto no chão; respawn continua no chão).
- Saco de dinheiro grande vale 20 (original: 10); Alex anda até 320px na
  fase 1; topos de Blakwoods/Mt. Kave/Nibana preenchidos para a tela maior;
  Peticopter sai da loja no chão (original flutua 8px); pó cessa ao entrar
  no jokenpo; texto final mais lento e FIM DE JOGO por 5 s; Pedra da Lua
  16px mais à esquerda; espaço entre レ e ク; stage select com +1000,
  HBEIRA 2026 e easter egg da Patrine (Y×8 no título).

## 7. Lições que continuam valendo

- Extrair da fonte, nunca redesenhar "parecido": sprite, som, valor e
  comportamento vêm do akmw/ROM. Ausência num atlas não prova que o
  sprite não existe (foi assim com o Alex pilotando e os minis).
- **Address Error (68000):** evitar divisão/módulo de 32 bits e cópias de
  texto que o GCC otimiza para leitura em endereço ímpar (`movew`); já
  quebrou loja, GAME OVER em BR/ES/IT e o som de texto. Auditar o código
  gerado quando mexer em texto/conta.
- **Fila de DMA tem limite** (~80 transferências): limpar muitas células
  num frame só descarta o resto e deixa lixo gráfico; tiles dinâmicos
  escrevem direto via CPU. DMA imediato no meio do frame também é
  perigoso (resultado do janken).
- **Reset de heap exige reinicializar a fila de DMA** como no boot do
  SGDK, senão ela escreve sobre o pool de sprites (crash em
  `SPR_defragVRAM`).
- **Make incremental já entregou ROM errada:** header/struct e WAV novo
  sem recompilar (m451/m452) e preenchimento/checksum divergentes
  (m454–m459). Build limpo ao mexer em header/recurso e conferir tamanho,
  cabeçalho e checksum da ROM final com `tools/pack_rom.py`.
- Imagem comprimida descomprimindo em heap pequeno corrompeu
  abertura/mapa; título e mapa ficam sem compressão.
- Gatilho de segredo se confere no akmw (entidade, caixa, destino):
  coordenada trocada ou coluna módulo 32 já abriram parede no lugar
  errado (telas 25/34 do castelo, Mt. Kave). Auditar a máquina de estados
  inteira antes de entregar — ativação, recuo, morte, fumaça, checkpoint.
- Áudio se mede na ROM final (presença, duração, velocidade, momento);
  só o ouvido do Henrique confirma se é o original. Renomear faixa não é
  trocar melodia; som de bloco/estrela/moeda já enganou por aliasing do
  PCM.

## 8. Ferramentas

SGDK v2.00, GCC m68k 13 (sem `-flto`, `libmd-nolto.a`,
`-Wl,--build-id=none` — ver README), BlastEm (`SDL_AUDIODRIVER=dummy`
para não fechar sozinho) e Mednafen sob Xvfb para prints. ROMs SMS de
referência (JP e UE) fornecidas pelo Henrique; disassembly em
`akmw_orig/` somente leitura.
