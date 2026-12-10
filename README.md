# AKMW Mega Drive — rebuild do zero

Port de **Alex Kidd in Miracle World** (Master System, 1986) para Mega Drive,
em C com SGDK v2.00, refeito do zero a partir do disassembly original.

- Original (referência fiel): https://github.com/lhsazevedo/akmw
  (cópia local somente-leitura em `akmw_orig/`)
- Repo antigo do Henrique (só referência do que já foi tentado — NÃO editar):
  `henriquebeira/alex-kidd-miracle-world-megadrive`, main em `e7d1846`
- **Repositório de destino:** `henriquebeira/alex-kidd-miracle-world-megadrive-rebuild`
  (público), criado pelo Henrique em 10/12 depois que a criação pelo App
  falhou com 403. Este é o primeiro commit nele, branch `main`.

## Status

- **Auditoria do original:** concluída (ver `PLANO.md`).
- **Marco 1 (título + Parte 1 jogável):** esqueleto criado, NÃO implementado/testado.
- **Marco 2 (Parte 2 + shop + moto):** não iniciado.
- **Build/teste:** liberados pelo Henrique em 10/12 ("Sim, pode construir e
  testar"), após o bloqueio pela verificação de risco de execução do conteúdo
  de `akmw_orig/`.

## Estrutura

```
akmw-md-rebuild/
  akmw_orig/        cópia somente-leitura do disassembly SMS (referência)
  src/              código C SGDK do port (main, player, level, enemies, shop, ...)
  res/              resources.res + PNGs gerados pelo pipeline (não commitar PNG gerado)
  tools/            pipeline Python: SMS (asm/bin) -> dados C / PNGs MD
  testes/           ROMs e screenshots dos testes no Mednafen
  PLANO.md          auditoria do original + marcos + lições do repo antigo
  Makefile          build SGDK (ver notas de workaround abaixo)
```

## Build (quando liberado)

Toolchain: SGDK v2.00 em `~/workspace/rom-test/sgdk`, GCC m68k 13.
Workarounds conhecidos do build local anterior (rom-test):

- Sem `-flto` e com `libmd.a` sem seções `.gnu.lto_*` (`libmd-nolto.a`):
  o `libmd.a` pré-compilado tem bytecode LTO de GCC < 10 e o GCC 13 recusa.
- `-Wl,--build-id=none`: o linker do Ubuntu injeta `.note.gnu.build-id`
  que colide com `.text` no `md.ld` do SGDK.
- Os `.deb` da toolchain estão guardados em `~/workspace/rom-test/debs/`
  (a toolchain já sumiu do sistema uma vez e foi reinstalada de lá).
- Teste no Mednafen 1.29 sob Xvfb `:99`; screenshots em `testes/`.

## Lições do código antigo (repo do Henrique, commit e7d1846) — CORRIGIDAS

Diagnóstico final do agente do PAL2 (10/12), que refutou a conclusão inicial:

1. `PAL_setPalette(PAL2, spr_moto.palette->data, DMA)` NÃO é a causa do freeze
   da Parte 1. Provas: o build só-shop do commit `3b2caa13` (sem nenhum
   código de moto) também trava na entrada da Parte 1; o re-teste do
   `rom_nopal2.bin` também travou; builds com marcadores `VDP_drawText` de
   strings constantes rodam (Alex anda, câmera rola). É uma **corrida de
   timing pré-existente no port**, sem causa última isolada. VBlank continua
   rodando. Suspeitos: volume de DMA no primeiro frame, `XGM2_play` na
   entrada da fase, `Z80_requestBus(TRUE)` com interrupções desabilitadas
   (`sfx_fm.c`), `sprintf` no loop principal (correlacionou com um fault
   Line-A — evite `sprintf` no loop). **Testar a entrada da Parte 1 cedo e
   com frequência no emulador.**
2. Bug real e secundário do PAL2: os inimigos são donos do PAL2
   (`inimigos.c:44`) e sobrescrevem a paleta da moto a cada carga de subfase.
   Neste rebuild, aloque desde o início **um dono por PAL**: a moto
   compartilha PAL1 com o Alex ou usa PAL3 livre (verificado: rodas azuis
   corretas em PAL3) — nunca PAL2 junto com os inimigos.
3. O sprite do Alex pilotando a moto EXISTE no original, como dados de
   tiles: `alexRidingMotorcycleAnimationDescriptor` (2 frames + frame no ar,
   `src/data/spriteDescriptors.asm`). Extrair os tiles reais por esses
   descritores, em vez de compor um sprite novo.
4. O DEBUG STAGE SELECT não existe no original — é invenção do port; se
   quiser um, construir e testar isolado.
5. Formato de posição do original: 16 bits com 8 bits fracionários
   (pixels x256). Escolher UM formato e ser consistente; o de 8 bits é mais
   simples e casa com os números da física SMS (não copiar os FIX32 do port
   antigo às cegas).
6. Parte 2 do port antigo: Alex flutuava — validar spawn e colisão com o
   chão contra os dados de nível do original (`LevelDescriptor.startScreenX/
   startScreenY`, `src/engine/states/gameplay/init.asm`).
