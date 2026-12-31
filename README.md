# Alex Kidd in Miracle World — Mega Drive (rebuild)

Port fiel de **Alex Kidd in Miracle World** (Master System, 1986) para
**Mega Drive**, em C com SGDK, refeito do zero a partir do disassembly
original — não é emulação nem conversão automática.

- **Versão atual: 1.1** (build **m477**, 29/12/2026)
- ROM: `Alex Kidd in Miracle World (BR) [Mega Drive 1.1].bin` (2 MB,
  cabeçalho e checksum corrigidos por `tools/pack_rom.py`)
- Original de referência: https://github.com/lhsazevedo/akmw
  (cópia local somente-leitura em `akmw_orig/`, fora do GitHub)
- Título mantém o © SEGA 1986 original, com **HBEIRA 2026** embaixo.

> Regra do projeto: tudo o mais próximo do original — mecânicas, sprites,
> cores, sons, tempos, posições e hitboxes extraídos da fonte original.
> As exceções pedidas pelo Henrique estão listadas abaixo e sinalizadas.

## O que tem

- **As 17 fases jogáveis**, do Mt. Eternal ao Cragg Lake e ao final,
  incluindo lojas, moto Sukopako, Peticopter, barco, Castelo do Janken,
  segredos (Mt. Kave, telas 25/34 do castelo etc.) e os chefes de jokenpo
  Guusuka, Chokkinna, Papurin e Janken.
- **7 idiomas na mesma ROM**, no menu antes do título:
  ENGLISH / にほんご / BRASILEIRO / ESPAÑOL / FRANÇAIS / ITALIANO / DEUTSCH.
  Todos traduzidos a partir dos **textos japoneses originais**, sem censura
  (ex.: 「くそっ」 = "Merda!" / "SHIT!"); o inglês deixou de ser o ocidental
  oficial e foi retraduzido do japonês. Katakana extraído da ROM japonesa.
- **Itens fiéis ao original**: Cápsula A (cápsula arremessada/pousa e solta
  8 mini Alex de corpo inteiro, 1 golpe cada — boi e urso levam 8),
  Cápsula B, pó, bracelete, bengala de voo, bola da telepatia etc.
- **Sons extraídos do PSG original** (o jogo é só PSG, sem FM), incluindo
  efeitos que faltavam: armadilha de chão, queda ao perder
  Peticopter/barco, cápsula, orbe do Janken, bloco descendente etc.
- **Demos do título** (fases 2–5) com os comandos originais.
- **Stage select** de teste (esquerda/direita, entra com +1000 de dinheiro).

## Controles

- Direcional: andar / nadar / voar
- **B**: soco (e tiro no Peticopter/barco)
- **C**: pulo
- **A**: sem função
- **START**: mapa/inventário
- Continue no GAME OVER: segurar **cima + B 4×** com $400
  ⚠️ (no original são 8×; redução pedida pelo Henrique)

## ⚠️ Exceções em relação ao original (pedidas pelo Henrique)

- Continue com 4× cima+B (original: 8×), mantendo os $400.
- 7 idiomas e caixa de diálogo larga (até 32 letras/linha, adaptável).
- Nome dos chefes sobre eles também em inglês/português (como no japonês).
- Técnica do final como "Punho Quebra-Blocos" e equivalentes nos idiomas
  latinos (original: ブロッ拳 / Brokken, nome próprio sem tradução literal);
  "Rei Thunder" e equivalentes (original: サンダーおう).
- Caixa estrela com o som dos blocos normais (original tem som próprio $A3).
- Som de queda mais baixo e cortando no pouso.
- Morrer na superfície da Fathom 2 renasce equipado com o Peticopter.
- Peixinho pequeno com a caixa que mata 1px mais tolerante; hitboxes de
  inimigos 1px menores (a caixa de dano do Alex é a original, por estado).
- Pedras do Sol/Lua com som ao colocar (original é mudo).
- Mini da Cápsula A dando dano no boi durante o recuo (original atravessa
  sem dano); urso com a arma levantada golpeia após 3 socos seguidos do
  Alex (original: socar sem parar reinicia o levantado e o golpe nunca sai).
- Alex cai da altura máxima da tela na sala da porta Sol/Lua da fase 17
  (original nasce direto no chão).
- Saco de dinheiro grande vale 20 (original: 10); Alex anda até 320px na
  fase 1; topos de Blakwoods/Mt. Kave/Nibana preenchidos para a tela maior
  do Mega; Peticopter sai da loja no chão (original flutua 8px); pó cessa
  ao entrar no jokenpo; texto final mais lento e FIM DE JOGO por 5 s;
  Pedra da Lua 16px mais à esquerda; stage select, HBEIRA 2026 e easter
  egg da Patrine (Y×8 no título).

Fidelidade estimada em ~95% (estimativa, não medição): além das exceções
acima, as demos do título ainda dessincronizam em alguns trechos pela
física diferente da do Master.

## Estrutura

```
akmw-md-rebuild/
  src/        código C SGDK do port (main, player, level1..17, enemies,
              battle, shop, hud_map, jp_text, boot, ...)
  res/        resources.res/.h + PNGs/WAVs gerados pelo pipeline
  tools/      pipeline Python: original (asm/ROM) -> dados C / PNGs / WAVs
              (extract*, level3..17, capsule_a/b, psg_render, pack_rom, ...)
  testes/     ROMs e screenshots dos testes (fora do GitHub)
  akmw_orig/  disassembly SMS original, somente-leitura (fora do GitHub)
  PLANO.md    auditoria do original + marcos + lições do repo antigo
  Makefile    build SGDK
```

## Build

Toolchain: SGDK v2.00, GCC m68k 13. Workarounds do build local:

- Sem `-flto` e com `libmd.a` sem seções `.gnu.lto_*` (`libmd-nolto.a`):
  o `libmd.a` pré-compilado tem bytecode LTO de GCC < 10 e o GCC 13 recusa.
- `-Wl,--build-id=none`: o linker do Ubuntu injeta `.note.gnu.build-id`
  que colide com `.text` no `md.ld` do SGDK.
- Depois do build, `tools/pack_rom.py` preenche a ROM até 2 MB, confere o
  fim declarado no cabeçalho e recalcula o checksum, gerando o zip só com
  a ROM.
- Teste sempre no **BlastEm** antes de entregar (mais fiel: o Mednafen
  tolera leitura em endereço ímpar que o 68000 rejeita com Address Error);
  localmente, `SDL_AUDIODRIVER=dummy` evita o BlastEm fechar sozinho.

⚠️ **Estado do repo:** o código/texto está atualizado até a m477. Os
arquivos binários de `res/` (PNG/WAV/VGM) não sobem pelo conector do
GitHub e dependem de upload manual — sem eles, o build do GitHub Actions
pode falhar, porque o `resources.res` aponta para esses arquivos.

## Lições que continuam valendo

- Um dono por paleta (PAL0 tiles, PAL1 Alex, PAL2 inimigos, PAL3 moto):
  inimigos e moto nunca dividem a mesma PAL.
- O sprite do Alex pilotando existe no original como dados de tiles
  (`alexRidingMotorcycleAnimationDescriptor`); extrair da fonte, nunca
  redesenhar "parecido".
- Evitar divisão/módulo de 32 bits e cópias de texto que o GCC otimiza
  para leitura em endereço ímpar — o 68000 dá Address Error.
- Fila de DMA tem limite: limpar muitas células num frame só descarta
  transferências; tiles dinâmicos escrevem direto via CPU.
- Reset de heap exige reinicializar a fila de DMA, senão ela escreve sobre
  o pool de sprites.
