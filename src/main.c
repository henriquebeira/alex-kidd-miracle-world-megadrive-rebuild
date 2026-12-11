/* AKMW Mega Drive — rebuild do zero. Marco 1: título + Parte 1 jogável.
 * Sem sprintf no loop, sem XGM2, sem stage select (não existe no original).
 * Posição 8.8 (32 bits). Um dono por paleta: PAL0 tiles, PAL1 Alex,
 * PAL2 inimigos, PAL3 texto do HUD. */
#include <genesis.h>
#include "level.h"
#include "player.h"
#include "enemies.h"
#include "palettes.h"
#include "sprites_data.h"
#include "resources.h" /* SFX moeda (WAV PCM gerado pelo rescomp) */
#include "demo1_data.h"

extern const SpriteDefinition spr_alex;
extern const SpriteDefinition spr_alex_nado_soco;
extern const SpriteDefinition spr_seta;
extern const SpriteDefinition spr_cabeca;
extern const SpriteDefinition spr_score;
extern const SpriteDefinition spr_digitos;
extern const SpriteDefinition spr_icone_bracelete;
extern const SpriteDefinition spr_icone_po;
extern const TileSet ts_mt1;
extern const TileSet ts_mt2;
extern const Image img_titulo;
extern const Image img_titulo_logo;
extern const Image img_tampa;
extern const Image img_titulo_stage0;
extern const Image img_titulo_stage1;
extern const Image img_titulo_stage2;
extern const Image img_titulo_stage3;
extern const Image img_titulo_stage4;
extern const Image img_titulo_stage5;
static const Image *tituloEtapas[6] = {
    &img_titulo_stage0, &img_titulo_stage1, &img_titulo_stage2,
    &img_titulo_stage3, &img_titulo_stage4, &img_titulo_stage5
};
extern const Image img_mapa;
extern const Image img_comendo0;
extern const Image img_comendo1;
extern const Image img_gooseka_danca0;
extern const Image img_gooseka_danca1;
extern const Image img_gooseka_conta0;
extern const Image img_gooseka_conta1;
extern const Image img_gooseka_throw0;
extern const Image img_gooseka_throw1;
extern const Image img_gooseka_throw2;
extern const Image img_alex_throw0;
extern const Image img_alex_throw1;
extern const Image img_alex_throw2;
extern const Image img_nuvem;
extern const Image img_alex_idle;
extern const SpriteDefinition spr_mao0;
extern const SpriteDefinition spr_mao1;
extern const SpriteDefinition spr_mao2;
extern const Image img_loja0;
extern const Image img_loja1;
extern const Image img_loja2;
extern const Image img_loja3;
extern const Image img_loja4;
extern const Image img_loja5;
extern const Image img_loja6;
extern const Image img_loja7;
extern const u8 musica_titulo[];
extern const u8 musica_fase1[];
extern const u8 musica_agua[];
extern const u8 musica_moto[];
extern const u8 musica_inicio[];
extern const u8 musica_gameover[];
extern const u8 musica_janken[];

/* Onigiri (objetivo): tiles reais do original (akmw_orig,
 * riceBallSpriteDescriptor + _DATA_1F0A9_: 3 tiles, triangular,
 * ponta em cima e base larga embaixo, índices de cor 1 (branco) e
 * 6 (escuro) da paleta de sprites). Montado num bloco 16x16 (2x2
 * tiles) a partir das posições do descritor ((4,0), (2,8), (10,8)),
 * centralizado. */
static const u32 goalTiles[32] = {
    0x00000110, 0x00001111, 0x00011111, 0x00111111,
    0x00111111, 0x01666666, 0x01666666, 0x11666666,
    0x00000000, 0x00000000, 0x10000000, 0x11000000,
    0x11000000, 0x66100000, 0x66100000, 0x66110000,
    0x11666666, 0x11666666, 0x11666666, 0x01666666,
    0x00066666, 0x00000000, 0x00000000, 0x00000000,
    0x66110000, 0x66110000, 0x66110000, 0x66100000,
    0x60000000, 0x00000000, 0x00000000, 0x00000000,
};

/* Paleta do texto (PAL3): branco nos índices 1 e 15. Branco MD =
 * (7<<9)|(7<<5)|(7<<1) = 0x0EEE (o 0x1CE7 antigo era ciano claro). */
static const u16 pal_text[16] = {
    0x0000, 0x0EEE, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
    0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0EEE,
};

typedef enum {
    ESTADO_TITULO,
    ESTADO_JOGANDO,
    ESTADO_MAPA,
    ESTADO_LOJA,
    ESTADO_PORTA,
    ESTADO_BATALHA,
    ESTADO_FIM_FASE,
    ESTADO_TRANSICAO,
    ESTADO_FIM_JOGO
} EstadoJogo;

static EstadoJogo estado = ESTADO_TITULO;

/* Ciclo de cores do logo do título (original: handleInterrupt.asm,
 * titleLogoAnimationColors $03 $0F $08 $0F, troca a cada 3 VBlanks
 * depois que as 6 cenas aparecem; aqui o título já nasce montado,
 * então o ciclo roda desde o início). Cores no formato do VDP
 * (B<<9)|(G<<5)|(R<<1), canal SMS 2 bits -> MD 3 bits (0->0, senão
 * 2v+1): $03=vermelho 0x000E, $0F=amarelo 0x00EE, $08=verde 0x00A0.
 * (O md_color de tools/extract.py usa outro deslocamento e está
 * errado para R e B — ver nota no fim; aqui vai o formato certo,
 * igual ao do rescomp.) */
static const u16 tituloLogoCores[4] = { 0x000E, 0x00EE, 0x00A0, 0x00EE };
static u16 tituloLogoIdx = 2; /* índice do vermelho do logo em PAL0 */
static u16 tituloLogoTimer = 0;
static u16 tituloTimer = 0x01D0; /* v_introTimer do original */
static u8 demoAtiva = 0;
static u16 demoIdx = 0;
static u8 demoDuracao = 0;
static u16 demoBotoes = 0;
static u8 tituloLogoPasso = 0;
static u8 tituloCena = 0; /* cenas que ja apareceram (original: 6) */
static u8 tituloCenaTimer = 0;
/* Retangulos das cenas em tiles MD (SMS +32,+16): underwater,
 * barco, arvore, peticopter, janken, push start. */
static const u8 tituloCenas[6][4] = {
    { 23, 1, 14, 9 }, { 15, 15, 16, 8 }, { 3, 1, 9, 10 },
    { 26, 8, 11, 14 }, { 3, 9, 14, 18 }, { 16, 21, 19, 5 }
};
static Jogador jog;
static Sprite *sprAlex = NULL;
static Sprite *sprAlexSoco = NULL;
static pos_t camX_fp = 0, camY_fp = 0; /* câmera em 8.8 (ponto fixo) */
static s16 camX = 0, camY = 0; /* câmera em pixels (p/ renderização) */
static u16 botoesAtual = 0; /* botões no frame atual (p/ animação) */

/* Música atual (XGM2): 0=nenhuma, 1=título, 2=fase, 3=água. Troca só
 * quando muda (XGM2_play reinicia a música do começo). */
static u8 musicaAtual = 0;
static u16 timer_agua = 0;

static void tocarMusica(u8 m)
{
    if (m == musicaAtual) return;
    musicaAtual = m;
    XGM2_stop();
    VDP_waitVBlank(TRUE);
    if (m == 1) XGM2_play(musica_titulo);
    else if (m == 2) XGM2_play(musica_fase1);
    else if (m == 3) XGM2_play(musica_agua);
    else if (m == 4) XGM2_play(musica_moto);
    else if (m == 5) XGM2_play(musica_inicio);
    else if (m == 6) XGM2_play(musica_gameover);
    else if (m == 7) XGM2_play(musica_janken);
    XGM2_setPSGVolume(75);
    XGM2_setFMVolume(100);
}
static u16 score = 0;
static u8 goalVisible = 1;
static u16 hudScore = 0xFFFF;
static u8 hudLives = 0xFF;
static u32 hudDinheiro = 0xFFFFFFFF;

/* Converte número em 6 dígitos decimais (sem sprintf, sem % ou /:
   a libgcc deste toolchain emite BSR.L 68020 em __divsi3/__modsi3,
   que trava o 68000). Vale para u32 (dinheiro até 999999). */
static void num6(u32 v, char *out)
{
    static const u32 pw[6] = {100000, 10000, 1000, 100, 10, 1};
    s16 i;
    u32 d;
    for (i = 0; i < 6; i++)
    {
        d = 0;
        while (v >= pw[i])
        {
            v -= pw[i];
            d++;
        }
        out[i] = (char)('0' + d);
    }
    out[6] = 0;
}

static void hudDraw(void)
{
    /* Original nao tem HUD durante a fase (score/vidas/dinheiro so
     * no mapa de pausa); na loja o dinheiro aparece no chao. Aqui o
     * HUD so desenha dentro da loja. */
    char buf[40];
    if (estado != ESTADO_LOJA) return;
    char dig[8];
    u16 i;
    if (score == hudScore && jog.vidas == hudLives && jog.dinheiro == hudDinheiro) return;
    hudScore = score;
    hudLives = jog.vidas;
    hudDinheiro = jog.dinheiro;
    num6(score, dig);
    i = 0;
    buf[i++] = 'S'; buf[i++] = 'C'; buf[i++] = 'O'; buf[i++] = 'R'; buf[i++] = 'E';
    buf[i++] = ' ';
    buf[i++] = dig[0]; buf[i++] = dig[1]; buf[i++] = dig[2];
    buf[i++] = dig[3]; buf[i++] = dig[4]; buf[i++] = dig[5];
    buf[i++] = ' ';
    buf[i++] = ' ';
    buf[i++] = 'L'; buf[i++] = 'I'; buf[i++] = 'V'; buf[i++] = 'E'; buf[i++] = 'S';
    buf[i++] = ' ';
    buf[i++] = (char)('0' + jog.vidas);
    buf[i++] = ' ';
    buf[i++] = ' ';
    buf[i++] = '$';
    num6(jog.dinheiro, dig);
    buf[i++] = dig[0]; buf[i++] = dig[1]; buf[i++] = dig[2];
    buf[i++] = dig[3]; buf[i++] = dig[4]; buf[i++] = dig[5];
    buf[i] = 0;
    VDP_drawTextBG(BG_B, buf, 1, 0);
}

/* Mapa de pausa (original: src/engine/states/map/map.asm, STATE_MAP
 * $B; o PAUSE do SMS dispara a NMI handlePauseInterrupt em
 * baserom.asm, que marca v_shouldOpenMap; o mapa e o pergaminho do
 * MUNDO (mapParchmentColumns + tiles_map), nao um minimapa da fase:
 * a seta marca a fase atual (mapArrowPositions, nivel 1 = ($4D,$74),
 * y -= $18 no estado de mapa) e embaixo vao vidas, dinheiro e score.
 * A musica nao para: o original reseta o audio e re-dispara a musica
 * da fase ao entrar e ao sair do mapa. A seta pisca (frames $40/$41,
 * timer $08). A selecao de itens do original (seta de itens + uso,
 * map.asm:610/720) esta implementada para o bracelete: o icone
 * aparece no slot dele (linha 19, colunas 14-15) quando o Alex tem
 * o bracelete, a seta de itens move com o direcional e A/B sobre o
 * icone usa o bracelete (usePowerBracelet). Outros itens (capsulas,
 * bengala, po) ainda nao existem no rebuild. */
static void alexSpriteUpdate(void); /* definida abaixo */
static Sprite *sprSeta = NULL;
static Sprite *sprSacoIcone = NULL;
static Sprite *sprCabeca = NULL;
static u16 timer_mapa = 0;
/* Posicao da seta no mapa (MD): SMS ($4D, $74-$18) + centro (32,16),
 * menos o offset (4,4) da seta 8x8 dentro do sprite 16x16. */
#define MAPA_SETA_X (0x4D + 32 - 4)
#define MAPA_SETA_Y (0x74 - 0x18 + 16 - 4)
/* Icones do rodape (MD = SMS + (32,16)): saco em SMS (8,152), vidas
 * em SMS (8,168). O saco e 16x16 centrado na celula 32x32 (offset 8). */
#define MAPA_SACO_X (8 + 32 - 8)
#define MAPA_SACO_Y (152 + 16 - 8)
#define MAPA_VIDAS_X (8 + 32)
#define MAPA_VIDAS_Y (168 + 16)
/* Itens no mapa (original: copyPauseItemsToNametable, map.asm:720;
 * o bracelete fica no slot _RAM_CCDC_, linha 19, colunas 14-15 ->
 * SMS (112,152) -> MD (144,168), icone 16x16). A seta de selecao de
 * itens comeca em SMS ($74,$8E), move a 2,0 px/frame com o direcional
 * e e limitada a x $70-$E8, y $88-$9C (map.asm:610, _LABEL_24B7_ /
 * _LABEL_24CF_); a arte 8x8 fica em (4,4) dentro do sprite 16x16,
 * por isso as posicoes MD abaixo ja descontam 4 px. O ponto de
 * selecao e o centro da arte 8x8 (no original a ponta e +20,+4 da
 * origem da entidade; o centro e o equivalente pratico no sprite
 * 16x16 do rebuild). */
#define MAPA_BRACELETE_X (112 + 32)
#define MAPA_PO_X (176 + 32)
#define MAPA_PO_Y (152 + 16)
#define MAPA_BRACELETE_Y (152 + 16)
#define MAPA_SETA_ITEM_X0 (0x74 + 32 - 4)
#define MAPA_SETA_ITEM_Y0 (0x8E + 16 - 4)
#define MAPA_SETA_ITEM_X_MIN (0x70 + 32 - 4)
#define MAPA_SETA_ITEM_X_MAX (0xE8 + 32 - 4)
#define MAPA_SETA_ITEM_Y_MIN (0x88 + 16 - 4)
#define MAPA_SETA_ITEM_Y_MAX (0x9C + 16 - 4)
#define MAPA_SETA_ITEM_VEL 2

static Sprite *sprIconeBracelete = NULL;
static Sprite *sprIconePo = NULL;
static Sprite *sprSetaItem = NULL;
static s16 setaItemX = MAPA_SETA_ITEM_X0;
static s16 setaItemY = MAPA_SETA_ITEM_Y0;

/* n digitos decimais com zeros a esquerda em branco, como o
 * drawThreeBcdBytes/drawBCDDigits do original (o primeiro zero
 * vira espaco; depois do primeiro algarismo nao-zero, zeros valem). */
static void numPad(u32 v, s16 n, char *out)
{
    static const u32 pw[6] = {100000, 10000, 1000, 100, 10, 1};
    s16 i;
    u32 d;
    u8 lider = 1;
    for (i = 0; i < n; i++)
    {
        d = 0;
        while (v >= pw[6 - n + i])
        {
            v -= pw[6 - n + i];
            d++;
        }
        if (d == 0 && lider && i < n - 1) out[i] = ' ';
        else
        {
            lider = 0;
            out[i] = (char)('0' + d);
        }
    }
    out[n] = 0;
}

/* Rodape do mapa: texto "Score" e digitos como sprites (tiles do
 * original, PAL2). Ate 6+2+6 digitos. */
#define MAX_DIGITOS_MAPA 14
static Sprite *sprDigitos[MAX_DIGITOS_MAPA];
static Sprite *sprScoreTxt = NULL;
static u16 nDigitosMapa = 0;

/* Numero alinhado a direita terminando em rightX (exclusivo), sem
 * zeros a esquerda — como o drawThreeBcdBytes do original. */
static void mapaNumero(u32 v, s16 rightX, s16 y)
{
    char dig[8];
    s16 i, n;
    numPad(v, 6, dig);
    n = 6;
    while (n > 1 && dig[6 - n] == ' ') n--;
    for (i = 0; i < n; i++)
    {
        Sprite *s;
        if (nDigitosMapa >= MAX_DIGITOS_MAPA) return;
        s = SPR_addSprite(&spr_digitos, rightX - (n - i) * 8, y,
                          TILE_ATTR(PAL2, 0, 0, 0));
        if (s) SPR_setAnimAndFrame(s, 0, dig[6 - n + i] - '0');
        sprDigitos[nDigitosMapa++] = s;
    }
}

static void showMap(void)
{
    u16 i;

    /* Congela o jogo: esconde o Alex e os inimigos (o estado deles
     * fica intacto; jogadorUpdate/inimigosUpdate nao rodam no mapa). */
    if (sprAlex) SPR_setVisibility(sprAlex, HIDDEN);
    inimigosSetVisible(HIDDEN);
    VDP_clearPlane(BG_A, TRUE);
    VDP_clearPlane(BG_B, TRUE);
    VDP_setHorizontalScroll(BG_A, 0);
    VDP_setVerticalScroll(BG_A, 0);
    PAL_setPalette(PAL0, img_mapa.palette->data, DMA);
    VDP_drawImageEx(BG_A, &img_mapa,
                    TILE_ATTR_FULL(PAL0, FALSE, FALSE, FALSE, TILE_USER_INDEX),
                    0, 0, FALSE, TRUE);
    if (sprSeta) SPR_releaseSprite(sprSeta);
    sprSeta = SPR_addSprite(&spr_seta,
                            (lvl_atual == 2) ? (0x44 + 32 - 4) : MAPA_SETA_X,
                            (lvl_atual == 2) ? (0x64 - 0x18 + 16 - 4)
                                             : MAPA_SETA_Y,
                            TILE_ATTR(PAL2, 0, 0, 0));
    /* Icone do saco de dinheiro (frame 10 de spr_enemies, PAL2) e
     * icone de vidas (tiles do 1up, PAL2). */
    if (sprSacoIcone) SPR_releaseSprite(sprSacoIcone);
    sprSacoIcone = SPR_addSprite(&spr_enemies, MAPA_SACO_X, MAPA_SACO_Y,
                                 TILE_ATTR(PAL2, 0, 0, 0));
    if (sprSacoIcone)
        SPR_setAnimAndFrame(sprSacoIcone, ENEMY_MONEYBAG_BIG >> 2,
                            ENEMY_MONEYBAG_BIG & 3);
    if (sprCabeca) SPR_releaseSprite(sprCabeca);
    sprCabeca = SPR_addSprite(&spr_cabeca, MAPA_VIDAS_X, MAPA_VIDAS_Y,
                              TILE_ATTR(PAL2, 0, 0, 0));
    /* Rodape como no original (map.asm): dinheiro alinhado a direita
     * terminando na coluna 10 (SMS x=80), sem "$"; vidas terminando
     * na coluna 6 (SMS x=48); texto "Score" (tiles_pauseScoreText)
     * em SMS (80,176); score terminando na coluna 21 (SMS x=168).
     * MD = SMS + (32,16). */
    if (sprScoreTxt) SPR_releaseSprite(sprScoreTxt);
    sprScoreTxt = SPR_addSprite(&spr_score, 80 + 32, 176 + 16,
                                TILE_ATTR(PAL2, 0, 0, 0));
    for (i = 0; i < nDigitosMapa; i++)
        if (sprDigitos[i]) SPR_releaseSprite(sprDigitos[i]);
    nDigitosMapa = 0;
    mapaNumero(jog.dinheiro, 80 + 32, 160 + 16);
    mapaNumero(jog.vidas, 48 + 32, 176 + 16);
    mapaNumero(score, 168 + 32, 176 + 16);
    /* Itens do inventario (original: copyPauseItemsToNametable):
     * o bracelete aparece no slot dele (linha 19, colunas 14-15) e
     * a seta de selecao de itens comeca na posicao inicial. Sem o
     * bracelete nao ha icone nem seta (nada para usar). */
    if (sprIconeBracelete) SPR_releaseSprite(sprIconeBracelete);
    sprIconeBracelete = NULL;
    if (sprIconePo) SPR_releaseSprite(sprIconePo);
    sprIconePo = NULL;
    if (sprSetaItem) SPR_releaseSprite(sprSetaItem);
    sprSetaItem = NULL;
    if (jog.tem_bracelete)
        sprIconeBracelete = SPR_addSprite(&spr_icone_bracelete,
                                          MAPA_BRACELETE_X, MAPA_BRACELETE_Y,
                                          TILE_ATTR(PAL0, 0, 0, 0));
    if (jog.tem_po)
        sprIconePo = SPR_addSprite(&spr_icone_po,
                                   MAPA_PO_X, MAPA_PO_Y,
                                   TILE_ATTR(PAL0, 0, 0, 0));
    if (jog.tem_bracelete || jog.tem_po)
    {
        setaItemX = MAPA_SETA_ITEM_X0;
        setaItemY = MAPA_SETA_ITEM_Y0;
        sprSetaItem = SPR_addSprite(&spr_seta, setaItemX, setaItemY,
                                    TILE_ATTR(PAL2, 0, 0, 0));
    }
    /* A musica da fase continua tocando no mapa. */
    timer_mapa = 0;
    estado = ESTADO_MAPA;
}

static void exitMap(void)
{
    s16 ctx, cty;

    if (sprSeta) { SPR_releaseSprite(sprSeta); sprSeta = NULL; }
    if (sprSacoIcone) { SPR_releaseSprite(sprSacoIcone); sprSacoIcone = NULL; }
    if (sprCabeca) { SPR_releaseSprite(sprCabeca); sprCabeca = NULL; }
    if (sprScoreTxt) { SPR_releaseSprite(sprScoreTxt); sprScoreTxt = NULL; }
    {
        u16 i;
        for (i = 0; i < nDigitosMapa; i++)
            if (sprDigitos[i]) SPR_releaseSprite(sprDigitos[i]);
        nDigitosMapa = 0;
    }
    if (sprIconeBracelete) { SPR_releaseSprite(sprIconeBracelete); sprIconeBracelete = NULL; }
    if (sprIconePo) { SPR_releaseSprite(sprIconePo); sprIconePo = NULL; }
    if (sprSetaItem) { SPR_releaseSprite(sprSetaItem); sprSetaItem = NULL; }
    /* Recarrega a fase como startLevel (a imagem do mapa sobrescreveu
     * os tiles do nivel em VRAM e a PAL0). O HUD e forcado a redesenhar
     * (o clear de BG_B apagou o texto e o cache do hudDraw seguraria). */
    VDP_clearPlane(BG_A, TRUE);
    VDP_clearPlane(BG_B, TRUE);
    PAL_setPalette(PAL0, (lvl_atual == 2) ? pal_level2_bg
                                             : pal_level1_bg, DMA);
    PAL_setPalette(PAL1, pal_level1_spr, DMA);
    PAL_setPalette(PAL2, pal_level1_spr, DMA);
    PAL_setPalette(PAL3, pal_text, DMA);
    VDP_loadTileSet((lvl_atual == 2) ? &ts_mt2 : &ts_mt1, 0, DMA);
    VDP_loadTileData(goalTiles, GOAL_TILE_BASE, 4, DMA);
    ctx = camX >> 3;
    cty = camY >> 3;
    levelDrawWindow(ctx, cty, goalVisible);
    VDP_setHorizontalScroll(BG_A, -(camX & 7));
    VDP_setVerticalScroll(BG_A, camY & 7);
    hudScore = 0xFFFF;
    hudLives = 0xFF;
    hudDinheiro = 0xFFFFFFFF;
    hudDraw();
    if (sprAlex) SPR_setVisibility(sprAlex, VISIBLE);
    inimigosSetVisible(VISIBLE);
    alexSpriteUpdate();
    estado = ESTADO_JOGANDO;
}

static void cameraSync(void)
{
    camX = pos_px(camX_fp);
    camY = pos_px(camY_fp);
}

/* Reseta a câmera para o início da fase (spawn). Centraliza no Alex
 * (limitada aos limites do nível), para ele nascer visível mesmo que
 * o spawn seja longe da origem (ex.: teste de nado na água). No spawn
 * normal (32,88) dá (0,0), como antes. */
static void cameraReset(void)
{
    s16 tx = pos_px(jog.x) - 160;
    s16 ty = pos_px(jog.y) - 104;
    if (tx < 0) tx = 0;
    if (tx > CAM_MAX_X) tx = CAM_MAX_X;
    if (ty < 0) ty = 0;
    if (ty > CAM_MAX_Y) ty = CAM_MAX_Y;
    if (lvl_atual == 2) ty = 0;
    camX_fp = ((pos_t)tx << 8);
    camY_fp = ((pos_t)ty << 8);
    cameraSync();
}

/* Câmera — segue o original (baserom.asm _LABEL_40E7_/_LABEL_4124_):
 * a câmera não teleporta para o Alex: ela só rola quando ele passa de
 * um limiar na tela, e rola na velocidade dele (o que o mantém parado
 * na tela enquanto o mundo rola). Na fase 1 (scrollFlags $81) a câmera
 * nunca rola para cima: só desce, quando o Alex está caindo e abaixo
 * do limiar vertical. Limiares adaptados da tela SMS 256x192 para a
 * tela MD 320x224 (área de jogo y=16..224 por causa do HUD e da
 * janela do nível em WIN_VRAM_Y=2).
 * Horizontal: o original mantém o Alex entre ~96 e ~128 px (de 256);
 * aqui 144 p/ direita e 96 p/ esquerda (de 320). A rolagem horizontal
 * só vai até onde o nível é largo: no poço (só 32 tiles) a câmera não
 * rola p/ a direita; na área de água (96 tiles) vai até CAM_MAX_X. */
#define CAM_X_DIR 144
#define CAM_X_ESQ 96
#define CAM_Y_DESCE 104
#define CAM_Y_AGUA 1520

static void cameraUpdate(void)
{
    s16 ax = pos_px(jog.x);
    s16 ay = pos_px(jog.y);
    s16 sx = ax - camX;
    s16 sy = ay - camY + WIN_OFF_Y;
    s16 camMaxX = (lvl_atual == 2) ? CAM_MAX_X
                                   : ((camY >= CAM_Y_AGUA) ? CAM_MAX_X : 0);

    /* Horizontal: rola na velocidade do Alex quando ele passa do limiar.
     * Fase 2 (scrollFlags $08): so rola p/ direita, nunca volta. */
    if (jog.vel_x > 0 && sx >= (jog.na_agua ? 128 : CAM_X_DIR) && camX < camMaxX)
    {
        camX_fp += jog.vel_x;
        if (camX_fp > ((pos_t)camMaxX << 8)) camX_fp = ((pos_t)camMaxX << 8);
    }
    else if (lvl_atual == 1 && jog.vel_x < 0 &&
             sx < (jog.na_agua ? 128 : CAM_X_ESQ) && camX > 0)
    {
        camX_fp += jog.vel_x;
        if (camX_fp < 0) camX_fp = 0;
    }

    /* Vertical: só desce, na velocidade de queda do Alex, quando ele
     * está abaixo do limiar. Nunca sobe (fase 1: scrollFlags $81). */
    if (lvl_atual == 1 && jog.vel_y > 0 &&
        sy > (jog.na_agua ? 104 : CAM_Y_DESCE) && camY < CAM_MAX_Y)
    {
        camY_fp += jog.vel_y;
        if (camY_fp > ((pos_t)CAM_MAX_Y << 8)) camY_fp = ((pos_t)CAM_MAX_Y << 8);
    }
    /* Na agua: mesma logica da descida, nos dois sentidos - camera
     * anda na velocidade do Alex quando ele passa do limiar. */
    if (lvl_atual == 1 && jog.na_agua && jog.vel_y < 0 &&
        sy < 104 && camY > 0)
    {
        camY_fp += jog.vel_y;
        if (camY_fp < 0) camY_fp = 0;
    }

    cameraSync();
}

static void alexSpriteUpdate(void)
{
    s16 sx, sy;
    s16 frame;
    u8 hflip = 0;

    if (!sprAlex) return;
    if (jog.estado == ALEX_MORTO)
    {
        if (sprAlexSoco) SPR_setVisibility(sprAlexSoco, HIDDEN);
        if (jog.morte_sem_fantasma)
        {
            SPR_setVisibility(sprAlex, HIDDEN);
            return;
        }
        sx = pos_px(jog.x) - camX - 8;
        sy = pos_px(jog.y) - camY - 4 + WIN_OFF_Y;
        SPR_setPosition(sprAlex, sx, sy);
        if (jog.timer_morte == 0)
        {
            /* Fantasma subindo: 3 frames, troca a cada 5 frames
             * (original: animationTimerResetValue $05). Sem divisao
             * nem modulo: __divsi3/__modsi3 crasham no 68000. */
            static u8 fantasma_frame = 0;
            static u8 fantasma_timer = 0;
            if (++fantasma_timer >= 5)
            {
                fantasma_timer = 0;
                if (++fantasma_frame >= 3) fantasma_frame = 0;
            }
            frame = ALEX_DEAD0 + fantasma_frame;
            SPR_setAnimAndFrame(sprAlex, frame >> 2, frame & 3);
            SPR_setHFlip(sprAlex, FALSE);
        }
        /* Durante o congelamento mantem o ultimo frame de jogo. */
        SPR_setVisibility(sprAlex, VISIBLE);
        return;
    }

    /* Soco tem prioridade sobre o nado (original: updateAlexSwiming
     * chama tickPunch e, socando, não carrega o descritor de nado —
     * a pose de soco aparece também embaixo da água). */
    if (jog.montado)
    {
        frame = jog.no_chao ? (ALEX_MOTO0 + (jog.frame_anim & 1))
                            : ALEX_MOTO_AIR;
    }
    else if (jog.socando && jog.na_agua)
    {
        frame = 24;
        hflip = jog.olhando_esquerda;
    }
    else if (jog.na_agua)
    {
        u8 f = (botoesAtual & BUTTON_UP) ? ((jog.timer_anim >> 3) & 1)
                                        : ((jog.timer_anim >> 4) & 1);
        if (jog.olhando_esquerda)
            frame = f ? ALEX_SWIM_L1 : ALEX_SWIM_L0;
        else
            frame = f ? ALEX_SWIM_R1 : ALEX_SWIM_R0;
    }
    else if (jog.socando)
    {
        frame = jog.olhando_esquerda ? ALEX_PUNCH_L : ALEX_PUNCH_R;
    }
    else if (jog.agachado)
    {
        frame = jog.olhando_esquerda ? ALEX_CROUCH_L : ALEX_CROUCH_R;
    }
    else if (!jog.no_chao)
    {
        frame = jog.olhando_esquerda ? ALEX_AIR_L : ALEX_AIR_R;
    }
    else if (jog.vel_x != 0)
    {
        if (jog.olhando_esquerda)
            frame = ALEX_WALK_L0 + jog.frame_anim;
        else
            frame = ALEX_WALK_R0 + jog.frame_anim;
    }
    else
    {
        frame = ALEX_IDLE_R;
        hflip = jog.olhando_esquerda;
    }

    /* O rescomp gera 4 animacoes de 4 frames (grade 4x4); o indice
     * plano vira anim = flat>>2, frame = flat&3 (sem divisao: o
     * __divsi3/__modsi3 do libgcc usa BSR.L de 68020 e crasha no 68000). */
    if (jog.socando && jog.na_agua && jog.estado != ALEX_MORTO && sprAlexSoco)
    {
        SPR_setVisibility(sprAlex, HIDDEN);
        SPR_setAnimAndFrame(sprAlexSoco, 0, 0);
        SPR_setHFlip(sprAlexSoco, jog.olhando_esquerda);
        sx = pos_px(jog.x) - camX - 16;
        sy = pos_px(jog.y) - camY - 8 + WIN_OFF_Y;
        SPR_setPosition(sprAlexSoco, sx, sy);
        SPR_setVisibility(sprAlexSoco, VISIBLE);
        return;
    }
    if (sprAlexSoco) SPR_setVisibility(sprAlexSoco, HIDDEN);
    SPR_setAnimAndFrame(sprAlex, frame >> 2, frame & 3);
    SPR_setHFlip(sprAlex, hflip);
    sx = pos_px(jog.x) - camX - 8;
    if (jog.timer_tremendo > 0)
        sx += (jog.timer_tremendo & 1) ? 1 : -1;
    /* +WIN_OFF_Y: a janela do nível começa na linha 2 do nametable
     * (ver level.h); sem ele o Alex flutua 16 px acima do chão. */
    sy = pos_px(jog.y) - camY - 4 + WIN_OFF_Y;
    SPR_setPosition(sprAlex, sx, sy);
    SPR_setVisibility(sprAlex, VISIBLE);
}


/* ---- Loja (Marco 2) ----
 * Interior original (tools/shop.py): prateleira com 3 itens nas
 * colunas SMS 10/14/18, linha 10. Estoque das fases 1-2
 * (_DATA_1BE45_): Sukopako $200, Power Bracelet $100, Teleport
 * Powder $100 (precos BCD em $1F6E x10). Compra encostando no item
 * (original: tile >= $90 na tabela _DATA_3CA3_); sem dinheiro,
 * mensagem de falta; vendido some da prateleira. Porta a esquerda:
 * CIMA sai. Comprar a moto: sai pilotando (v_alexActionState=7). */
static u8 lojaVendidos; /* bit0 moto, bit1 bracelete, bit2 po */
static s16 lojaX, lojaY; /* caixa do Alex em coords SMS da loja */
static s16 lojaVelX, lojaVelY;
static u8 lojaNoChao, lojaEsquerda;
static u16 lojaTimerAnim;
static u8 lojaFrameAnim;
static u16 lojaMsgTimer;
static u16 lojaCooldown;

static const Image *lojaImagem(void)
{
    switch (lojaVendidos)
    {
        case 1: return &img_loja1;
        case 2: return &img_loja2;
        case 3: return &img_loja3;
        case 4: return &img_loja4;
        case 5: return &img_loja5;
        case 6: return &img_loja6;
        case 7: return &img_loja7;
        default: return &img_loja0;
    }
}

static void lojaDesenhar(void)
{
    const Image *img = lojaImagem();
    VDP_clearPlane(BG_A, TRUE);
    VDP_clearPlane(BG_B, TRUE);
    PAL_setPalette(PAL0, img->palette->data, DMA);
    VDP_drawImageEx(BG_A, img, TILE_ATTR_FULL(PAL0, 0, 0, 0, 1), 0, 0,
                    FALSE, TRUE);
    hudScore = 0xFFFF;
    hudLives = 0xFF;
    hudDinheiro = 0xFFFFFFFF;
    hudDraw();
}

static void lojaMensagem(const char *linha1, const char *linha2)
{
    VDP_setTextPalette(PAL3);
    VDP_drawText("                                        ", 0, 2);
    VDP_drawText("                                        ", 0, 3);
    if (linha1) VDP_drawText(linha1, (40 - (s16)strlen(linha1)) / 2, 2);
    if (linha2) VDP_drawText(linha2, (40 - (s16)strlen(linha2)) / 2, 3);
    lojaMsgTimer = 240;
    if (linha1) XGM2_playPCM(sfx_texto, sizeof(sfx_texto), SOUND_PCM_CH2);
}

static void lojaSpriteUpdate(void)
{
    s16 frame;
    if (!lojaNoChao)
        frame = lojaEsquerda ? ALEX_AIR_L : ALEX_AIR_R;
    else if (lojaVelX != 0)
        frame = (lojaEsquerda ? ALEX_WALK_L0 : ALEX_WALK_R0) + lojaFrameAnim;
    else
        frame = ALEX_IDLE_R;
    SPR_setAnimAndFrame(sprAlex, frame >> 2, frame & 3);
    SPR_setHFlip(sprAlex, (lojaVelX == 0 && lojaNoChao && lojaEsquerda)
                             ? TRUE : FALSE);
    SPR_setPosition(sprAlex, 32 + lojaX - 8, 16 + lojaY - 4);
    SPR_setVisibility(sprAlex, VISIBLE);
}


/* Animacao da porta da loja (original: ALEX_REACHING_DOOR caminha
 * ate o centro da porta a $0080, ALEX_CROSSING_DOOR atravessa por
 * $21 = 33 frames atras da porta). Na saida, o inverso. */
static void enterShop(void);
static void showTransicao(u8 fase, u8 novoJogo);
static void showTitle(void);
static void showGameOver(void);
static u16 timer_fim = 0;

/* Batalha de janken (original: engine/battle/updateBattle.asm).
 * Gooseka no fim da fase 2: textos de apresentacao, danca com a
 * musica SOUND_JANKEN_MUSIC ($87) enquanto o jogador escolhe com
 * CIMA/BAIXO (0 pedra, 1 tesoura, 2 papel), contagem
 * (SOUND_JANKEN_COUNT), jogada (SOUND_JANKEN_THROW) e resultado.
 * A decisao do chefe vem da tabela goosekaThrows, avancando a cada
 * $46 frames durante a danca/contagem (simulateOpponentChoosing).
 * Vence quem ganhar 2 rodadas seguidas ou a rodada a partir da 3a
 * (morte subita); perder vira estatua e perde uma vida. */
static Sprite *sprMao = NULL;
static u8 batalhaFase = 0;
static u16 batalhaTimer = 0;
static u8 escolhaAlex = 0;
static u8 escolhaBoss = 0;
static u8 idxThrows = 0;
static u8 batalhaResultados[16];
static u8 batalhaN = 0;
static const u8 goosekaThrows[32] = {
    0,1,2,0,0,1,0,2,2,0,2,1,0,1,0,2,
    2,0,2,1,0,0,1,0,1,2,1,2,0,1,0,0
};
static const char *nomesEscolha[3] = { "STONE", "SCISSORS", "PAPER" };

static void batalhaBossImg(const Image *img);
static void batalhaBalao(void);
static void batalhaTexto(const char *l1, const char *l2,
                         const char *l3, const char *l4)
{
    VDP_setTextPalette(PAL3);
    {
        static const u16 zeros[40] = { 0 };
        u8 r;
        for (r = 24; r < 28; r++)
            VDP_setTileMapDataRect(BG_B, zeros, 0, r, 40, 1, 40, DMA);
    }
    batalhaBossImg(&img_gooseka_danca0);
    VDP_drawImageEx(BG_A, &img_alex_idle,
                    TILE_ATTR_FULL(PAL1, TRUE, FALSE, FALSE,
                                   TILE_USER_INDEX + 800),
                    8, 23, FALSE, TRUE);
    if (batalhaFase >= 2) batalhaBalao();
    if (l1) VDP_drawText(l1, 2, 24);
    if (l2) VDP_drawText(l2, 2, 25);
    if (l3) VDP_drawText(l3, 2, 26);
    if (l4) VDP_drawText(l4, 2, 27);
    XGM2_playPCM(sfx_texto, sizeof(sfx_texto), SOUND_PCM_CH2);
}

static void batalhaBossImg(const Image *img)
{
    VDP_drawImageEx(BG_A, img,
                    TILE_ATTR_FULL(PAL2, TRUE, FALSE, FALSE,
                                   TILE_USER_INDEX + 512),
                    27, 22, FALSE, TRUE);
}

static void showBatalha(void)
{
    batalhaFase = 0;
    batalhaTimer = 0;
    escolhaAlex = 0;
    idxThrows = 0;
    batalhaN = 0;
    inimigosRelease();
    VDP_clearPlane(BG_B, TRUE);
    VDP_setHorizontalScroll(BG_B, 0);
    VDP_setVerticalScroll(BG_B, 0);
    jog.vel_x = 0;
    jog.vel_y = 0;
    /* Camera como no original (SMS: Alex em $28, chefe em $B8). */
    camX = 4352;
    levelDrawWindow(camX >> 3, camY >> 3, 0);
    VDP_setHorizontalScroll(BG_A, -(camX & 7));
    VDP_setVerticalScroll(BG_A, 40);
    jog.x = ((pos_t)(camX + 72)) << 8;
    jog.y = ((pos_t)140) << 8;
    jog.olhando_esquerda = 0;
    if (sprAlex) SPR_setVisibility(sprAlex, HIDDEN);
    VDP_drawImageEx(BG_A, &img_alex_idle,
                    TILE_ATTR_FULL(PAL1, TRUE, FALSE, FALSE,
                                   TILE_USER_INDEX + 800),
                    8, 23, FALSE, TRUE);
    batalhaBossImg(&img_gooseka_danca0);
    batalhaTexto("I'M \"STONE HEAD,\" THE THIRD",
                 "HENCHMAN OF THE KING. I'LL LET",
                 "YOU PASS IF YOU WIN THREE",
                 "\"JANKEN\" MATCHES.  (B)");
    estado = ESTADO_BATALHA;
}

static void batalhaBalao(void)
{
    /* Balao de pensamento do Alex (drawThoughtClouds): nametable
     * em SMS (32,64) -> MD (64,80); icone da escolha (entidade
     * $0B) dentro. O balao do chefe so aparece com a bola de
     * telepatia, que ainda nao existe no rebuild. */
    static const SpriteDefinition *maos[3] = {
        &spr_mao0, &spr_mao1, &spr_mao2
    };
    VDP_drawImageEx(BG_B, &img_nuvem,
                    TILE_ATTR_FULL(PAL2, TRUE, FALSE, FALSE,
                                   TILE_USER_INDEX + 860),
                    8, 10, FALSE, TRUE);
    VDP_setTextPalette(PAL3);
    VDP_drawText("ALEX", 8, 4);
    if (sprMao) SPR_releaseSprite(sprMao);
    sprMao = SPR_addSprite(maos[escolhaAlex], 72, 80,
                           TILE_ATTR(PAL2, 0, 0, 0));
}

static void batalhaEscolhaUpdate(u16 botoes_novos)
{
    u8 antes = escolhaAlex;
    if (botoes_novos & BUTTON_UP)
        escolhaAlex = (escolhaAlex == 0) ? 2 : escolhaAlex - 1;
    if (botoes_novos & BUTTON_DOWN)
        escolhaAlex = (escolhaAlex == 2) ? 0 : escolhaAlex + 1;
    if (escolhaAlex != antes)
        batalhaBalao();
}

static void batalhaUpdate(u16 botoes, u16 botoes_novos)
{
    batalhaTimer++;

    switch (batalhaFase)
    {
        case 0: /* apresentacao */
            if (botoes_novos & (BUTTON_B | BUTTON_START))
            {
                batalhaFase = 1;
                batalhaTexto("YOU MUST CHOOSE EITHER THE",
                             "\"PAPER,\" \"SCISSORS,\" OR \"STONE\"",
                             "BEFORE THE MUSIC STOPS.",
                             "CIMA/BAIXO ESCOLHE.  (B)");
            }
            break;

        case 1: /* guia */
            if (botoes_novos & (BUTTON_B | BUTTON_START))
            {
                batalhaFase = 2;
                batalhaTimer = 0;
                batalhaTexto(NULL, NULL, NULL, NULL);
                batalhaBalao();
                tocarMusica(7);
            }
            break;

        case 2: /* danca: musica do janken (480 frames) */
            batalhaEscolhaUpdate(botoes_novos);
            if ((batalhaTimer % 70) == 0)
                idxThrows = (idxThrows + 1) & 31;
            escolhaBoss = goosekaThrows[idxThrows];
            if ((batalhaTimer & 15) == 0)
                batalhaBossImg(((batalhaTimer >> 4) & 1)
                                   ? &img_gooseka_danca1
                                   : &img_gooseka_danca0);
            if (batalhaTimer >= 480)
            {
                batalhaFase = 3;
                batalhaTimer = 0;
                XGM2_playPCM(sfx_janken_conta,
                             sizeof(sfx_janken_conta), SOUND_PCM_CH2);
            }
            break;

        case 3: /* contagem (84 frames) */
            batalhaEscolhaUpdate(botoes_novos);
            if ((batalhaTimer % 70) == 0)
                idxThrows = (idxThrows + 1) & 31;
            escolhaBoss = goosekaThrows[idxThrows];
            if ((batalhaTimer & 15) == 0)
                batalhaBossImg(((batalhaTimer >> 4) & 1)
                                   ? &img_gooseka_conta1
                                   : &img_gooseka_conta0);
            if (batalhaTimer >= 84)
            {
                static const Image *bossThrow[3] = {
                    &img_gooseka_throw0, &img_gooseka_throw1,
                    &img_gooseka_throw2
                };
                static const Image *alexThrow[3] = {
                    &img_alex_throw0, &img_alex_throw1,
                    &img_alex_throw2
                };
                batalhaFase = 4;
                batalhaTimer = 0;
                XGM2_playPCM(sfx_janken_joga,
                             sizeof(sfx_janken_joga), SOUND_PCM_CH2);
                batalhaBossImg(bossThrow[escolhaBoss]);
                VDP_drawImageEx(BG_B, alexThrow[escolhaAlex],
                                TILE_ATTR_FULL(PAL1, TRUE, FALSE,
                                               FALSE,
                                               TILE_USER_INDEX + 640),
                                8, 23, FALSE, TRUE);
                if (sprAlex) SPR_setVisibility(sprAlex, HIDDEN);
            }
            break;

        case 4: /* jogada revelada; resultado apos 90 frames */
            if (batalhaTimer == 90)
            {
                /* 0 empate, 1 Alex vence, 2 chefe vence */
                u8 r;
                if (escolhaAlex == escolhaBoss) r = 0;
                else if ((escolhaAlex == 0 && escolhaBoss == 1) ||
                         (escolhaAlex == 1 && escolhaBoss == 2) ||
                         (escolhaAlex == 2 && escolhaBoss == 0))
                    r = 1;
                else r = 2;
                if (r != 0 && batalhaN < 16)
                    batalhaResultados[batalhaN++] = r;
                if (r == 0)
                    batalhaTexto("IT'S A DRAW.", NULL, NULL, "(B)");
                else if (r == 1)
                    batalhaTexto("DARN IT. I LOSE.", NULL, NULL, "(B)");
                else
                    batalhaTexto("I WIN. YOU GOT IT.", NULL,
                                 NULL, "(B)");
                batalhaFase = 5;
            }
            break;

        case 5: /* fim da rodada */
            if (botoes_novos & (BUTTON_B | BUTTON_START))
            {
                u8 ultimo = batalhaN ? batalhaResultados[batalhaN - 1]
                                     : 0;
                u8 penultimo = (batalhaN >= 2)
                                   ? batalhaResultados[batalhaN - 2]
                                   : 0;
                u8 fim = 0;
                if (ultimo != 0 &&
                    (ultimo == penultimo || batalhaN >= 3))
                    fim = ultimo;
                VDP_clearPlane(BG_B, TRUE);
                if (sprMao) { SPR_releaseSprite(sprMao); sprMao = NULL; }
                if (sprAlex) SPR_setVisibility(sprAlex, VISIBLE);
                if (fim == 1)
                {
                    score += 1000;
                    batalhaTexto("YOU SURE LUCKED OUT.", NULL,
                                 NULL, "(B)");
                    batalhaFase = 6;
                }
                else if (fim == 2)
                {
                    batalhaTexto("YOU BETTER ACCEPT",
                                 "THE INEVITABLE!", NULL, "(B)");
                    batalhaFase = 7;
                }
                else
                {
                    batalhaBossImg(&img_gooseka_danca0);
                    batalhaTexto(NULL, NULL, NULL, NULL);
                    batalhaBalao();
                    batalhaFase = 2;
                    batalhaTimer = 0;
                    tocarMusica(7);
                }
            }
            break;

        case 6: /* venceu: fim da fase 2 */
            if (botoes_novos & (BUTTON_B | BUTTON_START))
            {
                timer_fim = 30;
                estado = ESTADO_FIM_FASE;
            }
            break;

        case 7: /* perdeu: estatua, perde uma vida */
            if (botoes_novos & (BUTTON_B | BUTTON_START))
            {
                XGM2_playPCM(sfx_batalha_perdida,
                             sizeof(sfx_batalha_perdida),
                             SOUND_PCM_CH3);
                if (jog.vidas > 0) jog.vidas--;
                if (jog.vidas == 0)
                    showGameOver();
                else
                    showTransicao(2, 0);
            }
            break;
    }
}

static u8 portaSaindo = 0;
static u8 portaFase = 0;
static u16 portaTimer = 0;

static void portaUpdate(void)
{
    s16 ax = pos_px(jog.x);
    if (!portaSaindo)
    {
        if (portaFase == 0)
        {
            if (ax < 96)
            {
                jog.x += 0x80;
                jog.olhando_esquerda = 0;
                jog.vel_x = 0x80;
            }
            else if (ax > 96)
            {
                jog.x -= 0x80;
                jog.olhando_esquerda = 1;
                jog.vel_x = -0x80;
            }
            else
            {
                portaFase = 1;
                portaTimer = 33;
                jog.olhando_esquerda = 1;
            }
        }
        else
        {
            jog.x -= 0x80;
            jog.vel_x = -0x80;
            if (portaTimer < 17 && sprAlex)
                SPR_setVisibility(sprAlex, HIDDEN);
            if (portaTimer > 0) portaTimer--;
            else
            {
                jog.vel_x = 0;
                enterShop();
                return;
            }
        }
    }
    else
    {
        jog.x += 0x80;
        jog.vel_x = 0x80;
        jog.olhando_esquerda = 0;
        if (portaTimer < 17 && sprAlex)
            SPR_setVisibility(sprAlex, VISIBLE);
        if (portaTimer > 0) portaTimer--;
        else
        {
            jog.vel_x = 0;
            estado = ESTADO_JOGANDO;
        }
    }
    alexSpriteUpdate();
}

static void enterShop(void)
{
    inimigosSetVisible(HIDDEN);
    lojaX = 32;
    lojaY = 136;
    lojaVelX = 0;
    lojaVelY = 0;
    lojaNoChao = 1;
    lojaEsquerda = 0;
    lojaCooldown = 0;
    lojaDesenhar();
    lojaMensagem("WELCOME! PLEASE BUY", "THE THINGS THAT YOU LIKE.");
    lojaSpriteUpdate();
    estado = ESTADO_LOJA;
}

static void exitShop(void)
{
    s16 ctx, cty;
    /* Volta p/ a fase na porta da loja; com a moto comprada, sai
     * pilotando a velocidade minima. */
    jog.x = ((pos_t)96) << 8;
    jog.y = ((pos_t)156) << 8;
    jog.vel_x = 0;
    jog.vel_y = 0;
    jog.no_chao = 1;
    jog.olhando_esquerda = 0;
    if (jog.tem_moto && !jog.montado)
    {
        jog.montado = 1;
        jog.vel_x = 0x100;
    }
    VDP_clearPlane(BG_A, TRUE);
    VDP_clearPlane(BG_B, TRUE);
    PAL_setPalette(PAL0, (lvl_atual == 2) ? pal_level2_bg
                                             : pal_level1_bg, DMA);
    PAL_setPalette(PAL1, pal_level1_spr, DMA);
    PAL_setPalette(PAL2, pal_level1_spr, DMA);
    PAL_setPalette(PAL3, pal_text, DMA);
    VDP_loadTileSet((lvl_atual == 2) ? &ts_mt2 : &ts_mt1, 0, DMA);
    VDP_loadTileData(goalTiles, GOAL_TILE_BASE, 4, DMA);
    cameraReset();
    ctx = camX >> 3;
    cty = camY >> 3;
    levelDrawWindow(ctx, cty, goalVisible);
    VDP_setHorizontalScroll(BG_A, -(camX & 7));
    VDP_setVerticalScroll(BG_A, camY & 7);
    hudScore = 0xFFFF;
    hudLives = 0xFF;
    hudDinheiro = 0xFFFFFFFF;
    hudDraw();
    inimigosSetVisible(VISIBLE);
    alexSpriteUpdate();
    if (jog.montado)
        estado = ESTADO_JOGANDO;
    else
    {
        portaSaindo = 1;
        portaFase = 1;
        portaTimer = 33;
        if (sprAlex) SPR_setVisibility(sprAlex, HIDDEN);
        estado = ESTADO_PORTA;
    }
}

static void lojaComprar(u8 item)
{
    static const u16 precos[3] = { 200, 100, 100 };
    if (jog.dinheiro < precos[item])
    {
        lojaMensagem("YOU ARE SHORT OF MONEY,", "AREN'T YOU?");
        lojaCooldown = 90;
        return;
    }
    jog.dinheiro -= precos[item];
    lojaVendidos |= (u8)(1 << item);
    if (item == 0) jog.tem_moto = 1;
    else if (item == 1) jog.tem_bracelete = 1;
    else jog.tem_po = 1;
    XGM2_playPCM(sfx_powerup, sizeof(sfx_powerup), SOUND_PCM_CH2);
    lojaDesenhar();
    lojaMensagem("THANK YOU.", NULL);
    lojaCooldown = 90;
}

static void lojaUpdate(u16 botoes, u16 botoes_novos)
{
    static const s16 itemX[3] = { 80, 112, 144 };
    u8 k;

    if (lojaMsgTimer > 0)
    {
        lojaMsgTimer--;
        if (lojaMsgTimer == 0) lojaMensagem(NULL, NULL);
    }
    if (lojaCooldown > 0) lojaCooldown--;

    /* Sair: CIMA na porta (esquerda). */
    if ((botoes_novos & BUTTON_UP) && lojaX < 52 && lojaNoChao)
    {
        exitShop();
        return;
    }

    if (botoes & BUTTON_LEFT)
    {
        lojaVelX -= 0x40;
        if (lojaVelX < -0x200) lojaVelX = -0x200;
        lojaEsquerda = 1;
    }
    else if (botoes & BUTTON_RIGHT)
    {
        lojaVelX += 0x40;
        if (lojaVelX > 0x200) lojaVelX = 0x200;
        lojaEsquerda = 0;
    }
    else
    {
        if (lojaVelX > 0) { lojaVelX -= 0x20; if (lojaVelX < 0) lojaVelX = 0; }
        else if (lojaVelX < 0) { lojaVelX += 0x20; if (lojaVelX > 0) lojaVelX = 0; }
    }

    if ((botoes_novos & BUTTON_C) && lojaNoChao)
    {
        lojaVelY = -0x200;
        lojaNoChao = 0;
        XGM2_playPCM(sfx_pulo, sizeof(sfx_pulo), SOUND_PCM_CH1);
    }
    if (!lojaNoChao)
    {
        if (!((botoes & BUTTON_C) && lojaVelY < 0))
            lojaVelY += 0x40;
        if (lojaVelY > 0x400) lojaVelY = 0x400;
    }

    lojaX += lojaVelX >> 8;
    if (lojaX < 24) { lojaX = 24; lojaVelX = 0; }
    if (lojaX > 216) { lojaX = 216; lojaVelX = 0; }
    lojaY += lojaVelY >> 8;
    if (lojaY >= 136)
    {
        lojaY = 136;
        lojaVelY = 0;
        lojaNoChao = 1;
    }

    lojaTimerAnim++;
    if (lojaVelX != 0 && lojaNoChao && (lojaTimerAnim & 7) == 0)
    {
        lojaFrameAnim++;
        if (lojaFrameAnim >= 3) lojaFrameAnim = 0;
    }

    /* Encostar no item compra (prateleira linha 10: y 80..104). */
    if (lojaCooldown == 0)
    {
        for (k = 0; k < 3; k++)
        {
            if (lojaVendidos & (1 << k)) continue;
            if (lojaX + ALEX_W > itemX[k] && lojaX < itemX[k] + 24 &&
                lojaY < 104 && lojaY + ALEX_H > 80)
            {
                lojaComprar(k);
                break;
            }
        }
    }

    lojaSpriteUpdate();
}

/* Comeca uma fase. novoJogo=1 zera score/vidas/dinheiro (vindo do
 * titulo); novoJogo=0 mantem o progresso (transicao de fase). */

/* Tela de transicao / inicio de fase (original: STATE_LEVEL_STARTING
 * $3, engine/states/levelStarting/): o pergaminho do mapa desenrola
 * coluna a coluna (uma a cada 3 frames, v_mapLoadingState 1..$15),
 * a seta aparece apontando a fase (mapArrowPositions, sem o -$18 do
 * mapa de pausa), o Alex come o onigiri no canto (entidade $62,
 * posicao SMS ($D8,$80), frame a cada $19 frames) e toca
 * SOUND_LEVEL_STARTING ($86). Depois LEVEL_STARTING_DURATION ($50)
 * frames com o mapa aberto, entra na fase. Tambem e a primeira tela
 * do jogo (INITIAL_GAME_STATE). O pergaminho fica nas colunas
 * 8..31, linhas 2..19 da tela MD (mapa 256x192 centrado em 32,16). */
static u8 transFase = 1;
static u8 transNovoJogo = 1;
static u16 transTimer = 0;
static u8 transCol = 12;
static u8 transComendo = 0;

static void startLevel(u8 fase, u8 novoJogo);

/* Game over (original: lifeLost/update.asm gameOver_LABEL_6DC9_):
 * tela preta com GAME OVER e SCORE, musica SOUND_GAME_OVER_SONG
 * ($AF) e o continue secreto: segurar CIMA e apertar o botao 2
 * (B no MD) 8 vezes em $C0 = 192 frames custa $400 e volta com
 * 3 vidas na mesma fase ("CONTINUE MODE", SOUND_POWERUP). */
static u8 continueContagem = 0;
static u8 continueFeito = 0;

static void showGameOver(void)
{
    char dig[8];
    char buf[16];
    s16 i;
    if (sprAlex) SPR_setVisibility(sprAlex, HIDDEN);
    inimigosSetVisible(HIDDEN);
    VDP_clearPlane(BG_A, TRUE);
    VDP_clearPlane(BG_B, TRUE);
    VDP_setHorizontalScroll(BG_A, 0);
    VDP_setVerticalScroll(BG_A, 0);
    PAL_setPalette(PAL3, pal_text, DMA);
    VDP_setTextPalette(PAL3);
    VDP_drawText("GAME OVER", 15, 10);
    num6(score, dig);
    buf[0] = 'S'; buf[1] = 'C'; buf[2] = 'O'; buf[3] = 'R';
    buf[4] = 'E'; buf[5] = ' ';
    for (i = 0; i < 6; i++) buf[6 + i] = dig[i];
    buf[12] = 0;
    VDP_drawText(buf, 14, 12);
    tocarMusica(6);
    timer_fim = 192;
    continueContagem = 0;
    continueFeito = 0;
    estado = ESTADO_FIM_JOGO;
}

static void gameOverUpdate(u16 botoes, u16 botoes_novos)
{
    if (continueFeito)
    {
        if (timer_fim > 0) timer_fim--;
        else
        {
            jog.vidas = 3;
            showTransicao(lvl_atual, 0);
        }
        return;
    }
    if ((botoes & BUTTON_UP) && (botoes_novos & BUTTON_B))
    {
        continueContagem++;
        if (continueContagem >= 8 && jog.dinheiro >= 400)
        {
            jog.dinheiro -= 400;
            continueFeito = 1;
            timer_fim = 180;
            VDP_drawText("CONTINUE MODE", 13, 14);
            XGM2_playPCM(sfx_powerup, sizeof(sfx_powerup),
                         SOUND_PCM_CH3);
            return;
        }
    }
    else if (!(botoes & BUTTON_UP))
        continueContagem = 0;
    if (timer_fim > 0) timer_fim--;
    else showTitle();
}


static void showTransicao(u8 fase, u8 novoJogo)
{
    transFase = fase;
    transNovoJogo = novoJogo;
    transTimer = 0;
    transCol = 12; /* pergaminho fechado: 4 colunas visiveis */
    transComendo = 0;
    if (sprAlex) SPR_setVisibility(sprAlex, HIDDEN);
    inimigosSetVisible(HIDDEN);
    VDP_clearPlane(BG_A, TRUE);
    VDP_clearPlane(BG_B, TRUE);
    VDP_setHorizontalScroll(BG_A, 0);
    VDP_setVerticalScroll(BG_A, 0);
    VDP_setHorizontalScroll(BG_B, 0);
    VDP_setVerticalScroll(BG_B, 0);
    PAL_setPalette(PAL0, img_mapa.palette->data, DMA);
    PAL_setPalette(PAL1, img_comendo0.palette->data, DMA);
    PAL_setPalette(PAL2, pal_level1_spr, DMA);
    VDP_drawImageEx(BG_A, &img_mapa,
                    TILE_ATTR_FULL(PAL0, FALSE, FALSE, FALSE,
                                   TILE_USER_INDEX),
                    0, 0, FALSE, TRUE);
    /* Cobre o pergaminho ainda enrolado com o tile de fundo. */
    VDP_fillTileMapRect(BG_A,
                        TILE_ATTR_FULL(PAL0, FALSE, FALSE, FALSE,
                                       TILE_USER_INDEX),
                        transCol, 2, 32 - transCol, 18);
    VDP_drawImageEx(BG_B, &img_comendo0,
                    TILE_ATTR_FULL(PAL1, FALSE, FALSE, FALSE,
                                   TILE_USER_INDEX + 512),
                    31, 18, FALSE, TRUE);
    if (sprSeta) SPR_releaseSprite(sprSeta);
    sprSeta = SPR_addSprite(&spr_seta,
                            (fase == 2) ? (0x44 + 32 - 4) : (0x4D + 32 - 4),
                            (fase == 2) ? (0x64 + 16 - 28) : (0x74 + 16 - 28),
                            TILE_ATTR(PAL2, 0, 0, 0));
    if (sprSeta) SPR_setVisibility(sprSeta, HIDDEN);
    tocarMusica(5);
    estado = ESTADO_TRANSICAO;
}

static void transicaoUpdate(void)
{
    u8 comendo;
    transTimer++;
    /* Desenrola: 1 coluna a cada 3 frames. */
    if (transCol < 32 && (transTimer % 3) == 0)
    {
        VDP_setTileMapEx(BG_A, img_mapa.tilemap,
                         TILE_ATTR_FULL(PAL0, FALSE, FALSE, FALSE,
                                        TILE_USER_INDEX),
                         transCol, 2, transCol, 2, 1, 18, CPU);
        transCol++;
    }
    /* Alex comendo: troca de frame a cada $19 = 25 frames. */
    comendo = (transTimer / 25) & 1;
    if (comendo != transComendo)
    {
        transComendo = comendo;
        VDP_drawImageEx(BG_B, comendo ? &img_comendo1 : &img_comendo0,
                        TILE_ATTR_FULL(PAL1, FALSE, FALSE, FALSE,
                                       TILE_USER_INDEX + 512),
                        31, 18, FALSE, TRUE);
    }
    /* Seta aparece com o mapa aberto e pisca (timer $08). */
    if (sprSeta && transCol >= 32)
        SPR_setVisibility(sprSeta,
                          ((transTimer >> 3) & 1) ? HIDDEN : VISIBLE);
    /* 60 frames desenrolando + LEVEL_STARTING_DURATION ($50 = 80). */
    if (transTimer >= 140)
    {
        if (sprSeta)
        {
            SPR_releaseSprite(sprSeta);
            sprSeta = NULL;
        }
        startLevel(transFase, transNovoJogo);
    }
}

static void startLevel(u8 fase, u8 novoJogo)
{
    s16 ctx, cty;
    u8 vidas_antes = jog.vidas;
    u32 dinheiro_antes = jog.dinheiro;
    u8 bracelete_antes = jog.tem_bracelete;
    u8 po_antes = jog.tem_po;
    levelSet(fase);
    jogadorInit(&jog);
    if (!novoJogo)
    {
        jog.vidas = vidas_antes;
        jog.dinheiro = dinheiro_antes;
        jog.tem_bracelete = bracelete_antes;
        jog.tem_po = po_antes;
    }
    else
    {
        score = 0;
        lojaVendidos = 0;
    }
    /* Indice inicial das caixas "?" (questionMarkBoxIndexes.asm). */
    jog.indice_caixa = (fase == 2) ? 2 : 1;
    inimigosRelease();
    inimigosInit();
    goalVisible = 1;
    hudScore = 0xFFFF;
    hudLives = 0xFF;
    hudDinheiro = 0xFFFFFFFF;
    /* A tela de título (IMAGE) sobrescreveu os tiles do nível em VRAM
     * e a PAL0; recarrega tudo antes de desenhar a fase. */
    VDP_clearPlane(BG_A, TRUE);
    VDP_clearPlane(BG_B, TRUE);
    PAL_setPalette(PAL0, (lvl_atual == 2) ? pal_level2_bg
                                             : pal_level1_bg, DMA);
    PAL_setPalette(PAL1, pal_level1_spr, DMA);
    PAL_setPalette(PAL2, pal_level1_spr, DMA);
    PAL_setPalette(PAL3, pal_text, DMA);
    VDP_loadTileSet((lvl_atual == 2) ? &ts_mt2 : &ts_mt1, 0, DMA);
    VDP_loadTileData(goalTiles, GOAL_TILE_BASE, 4, DMA);
    cameraReset();
    ctx = camX >> 3;
    cty = camY >> 3;
    levelDrawWindow(ctx, cty, goalVisible);
    VDP_setHorizontalScroll(BG_A, -(camX & 7));
    VDP_setVerticalScroll(BG_A, camY & 7);
    hudDraw();
    if (sprAlex) SPR_releaseSprite(sprAlex);
    sprAlex = SPR_addSprite(&spr_alex, 0, 0, TILE_ATTR(PAL1, 0, 0, 0));
    sprAlexSoco = SPR_addSprite(&spr_alex_nado_soco, 0, 0,
                                TILE_ATTR(PAL1, 0, 0, 0));
    SPR_setVisibility(sprAlexSoco, HIDDEN);
    alexSpriteUpdate();
    tocarMusica(2);
    estado = ESTADO_JOGANDO;
}

static void showTitle(void)
{
    demoAtiva = 0;
    musicaAtual = 0;
    XGM2_stop();
    tituloTimer = 0x01D0;
    VDP_clearPlane(BG_A, TRUE);
    VDP_clearPlane(BG_B, TRUE);
    VDP_setHorizontalScroll(BG_A, 0);
    VDP_setVerticalScroll(BG_A, 0);
    if (sprAlex)
    {
        SPR_releaseSprite(sprAlex);
        sprAlex = NULL;
    }
    inimigosRelease();
    /* Arte da tela de título original (tools/title.py: tiles/nametables
     * de akmw_orig + as 5 sprites, 320x224, 16 cores, PAL0). */
    PAL_setPalette(PAL0, img_titulo.palette->data, DMA);
    /* Acha o índice do vermelho do logo ($03 -> MD 0x000E) na paleta
     * gerada da imagem (a ordem do rescomp não é a do SMS); se não
     * achar, fica o 2 do original. */
    /* Overlay das letras do logo em PAL1: so elas piscam. */
    tituloLogoIdx = 16 + 1;
    PAL_setColor(tituloLogoIdx, tituloLogoCores[0]);
    tituloLogoTimer = 0;
    tituloLogoPasso = 0;
    VDP_drawImageEx(BG_A, &img_titulo,
                    TILE_ATTR_FULL(PAL0, FALSE, FALSE, FALSE, TILE_USER_INDEX),
                    0, 0, FALSE, TRUE);
    VDP_clearPlane(BG_B, TRUE);
    VDP_setHorizontalScroll(BG_B, 0);
    VDP_setVerticalScroll(BG_B, 0);
    PAL_setColor(32 + 1, img_titulo.palette->data[0]);
    VDP_loadTileData(img_tampa.tileset->tiles, TILE_USER_INDEX + 850,
                     1, DMA);
    tituloCena = 0;
    tituloCenaTimer = 32;
    {
        u8 i;
        for (i = 0; i < 6; i++)
            VDP_fillTileMapRect(BG_B,
                TILE_ATTR_FULL(PAL2, TRUE, FALSE, FALSE,
                               TILE_USER_INDEX + 850),
                tituloCenas[i][0], tituloCenas[i][1],
                tituloCenas[i][2], tituloCenas[i][3]);
    }
    VDP_drawImageEx(BG_B, &img_titulo_logo,
                    TILE_ATTR_FULL(PAL1, TRUE, FALSE, FALSE,
                                   TILE_USER_INDEX + 860),
                    10, 3, FALSE, TRUE);
    tocarMusica(1);
    estado = ESTADO_TITULO;
}

int main(void)
{
    u16 botoes = 0, botoes_ant = 0, botoes_novos = 0;
    s16 ctx, cty;

    VDP_setScreenWidth320();
    VDP_setScreenHeight224();
    SPR_init();

    PAL_setPalette(PAL0, (lvl_atual == 2) ? pal_level2_bg
                                             : pal_level1_bg, DMA);
    PAL_setPalette(PAL1, pal_level1_spr, DMA);
    PAL_setPalette(PAL2, pal_level1_spr, DMA);
    PAL_setPalette(PAL3, pal_text, DMA);
    VDP_setTextPalette(PAL3);

    VDP_loadTileSet((lvl_atual == 2) ? &ts_mt2 : &ts_mt1, 0, DMA);
    VDP_loadTileData(goalTiles, GOAL_TILE_BASE, 4, DMA);

    showTitle();

    while (TRUE)
    {
        botoes = JOY_readJoypad(JOY_1);
        botoes_novos = botoes & (u16)~botoes_ant;
        botoes_ant = botoes;
        botoesAtual = botoes;

        /* Demo (original: STATE_DEMO): entradas gravadas substituem
         * o controle; apertar botao volta ao titulo. So a demo da
         * fase 2 existe por enquanto (as outras sao das fases 3-5). */
        if (demoAtiva)
        {
            if (botoes_novos & (BUTTON_A | BUTTON_B | BUTTON_START))
            {
                showTitle();
            }
            else
            {
                u16 ant = demoBotoes;
                if (demoDuracao > 0) demoDuracao--;
                if (demoDuracao == 0)
                {
                    if (demo1Input[demoIdx] == 0)
                    {
                        showTitle();
                    }
                    else
                    {
                        u8 sms = demo1Input[demoIdx + 1];
                        demoDuracao = demo1Input[demoIdx];
                        demoIdx += 2;
                        demoBotoes = 0;
                        if (sms & 0x01) demoBotoes |= BUTTON_UP;
                        if (sms & 0x02) demoBotoes |= BUTTON_DOWN;
                        if (sms & 0x04) demoBotoes |= BUTTON_LEFT;
                        if (sms & 0x08) demoBotoes |= BUTTON_RIGHT;
                        if (sms & 0x10) demoBotoes |= BUTTON_C;
                        if (sms & 0x20) demoBotoes |= BUTTON_B;
                    }
                }
                if (demoAtiva)
                {
                    botoes = demoBotoes;
                    botoes_novos = botoes & (u16)~ant;
                    botoesAtual = botoes;
                }
            }
        }

        switch (estado)
        {
            case ESTADO_TITULO:
                /* Cenas aos poucos: uma a cada 32 frames. */
                if (tituloCena < 6 && --tituloCenaTimer == 0)
                {
                    static const u16 zeros[19] = { 0 };
                    u8 r;
                    tituloCenaTimer = 32;
                    for (r = 0; r < tituloCenas[tituloCena][3]; r++)
                        VDP_setTileMapDataRect(BG_B, zeros,
                            tituloCenas[tituloCena][0],
                            tituloCenas[tituloCena][1] + r,
                            tituloCenas[tituloCena][2], 1, 19, DMA);
                    tituloCena++;
                    VDP_drawImageEx(BG_B, &img_titulo_logo,
                        TILE_ATTR_FULL(PAL1, TRUE, FALSE, FALSE,
                                       TILE_USER_INDEX + 860),
                        10, 3, FALSE, TRUE);
                }
                /* Ciclo de cores do logo: so depois das 6 cenas,
                 * troca a cada 3 frames (original). */
                if (tituloCena >= 6 && ++tituloLogoTimer >= 3)
                {
                    tituloLogoTimer = 0;
                    tituloLogoPasso = (tituloLogoPasso + 1) & 3;
                    PAL_setColor(tituloLogoIdx, tituloLogoCores[tituloLogoPasso]);
                }
                if (botoes_novos & (BUTTON_START | BUTTON_A | BUTTON_B))
                    showTransicao(1, 1);
                else if (tituloTimer > 0)
                {
                    tituloTimer--;
                    if (tituloTimer == 0)
                    {
                        /* Demo da fase 2 de moto (demo1Input). */
                        demoAtiva = 1;
                        demoIdx = 0;
                        demoDuracao = 1;
                        demoBotoes = 0;
                        startLevel(2, 1);
                        jog.tem_moto = 1;
                        jog.montado = 1;
                        jog.vel_x = 0x100;
                    }
                }
                break;

            case ESTADO_JOGANDO:
                /* START abre o mapa de pausa (original: PAUSE do SMS
                 * -> NMI -> v_shouldOpenMap; nao abre com o Alex morto). */
                if ((botoes_novos & BUTTON_START) && jog.estado != ALEX_MORTO)
                {
                    showMap();
                    break;
                }
                if (lvl_atual == 2 && !jog.montado && jog.no_chao &&
                    pos_px(jog.y) >= 130 &&
                    pos_px(jog.x) >= 84 && pos_px(jog.x) <= 116 &&
                    (botoes_novos & BUTTON_UP))
                {
                    portaSaindo = 0;
                    portaFase = 0;
                    portaTimer = 0;
                    estado = ESTADO_PORTA;
                    break;
                }
                jogadorUpdate(&jog, botoes, botoes_novos);
                if (jog.montado && musicaAtual != 4)
                    tocarMusica(4); /* SOUND_BIKE_SONG */
                else if (!jog.montado && musicaAtual == 4)
                    tocarMusica(2); /* SOUND_BASE_SONG */

                /* Saco branco de dinheiro (metatile 10, tiles 37-38):
                 * ao tocar, dá $100 (original: interactWithTile ->
                 * takeMoney) e o metatile some. Não é sólido. */
                {
                    s16 ax = pos_px(jog.x);
                    s16 ay = pos_px(jog.y);
                    s16 ctx2 = (ax + ALEX_W / 2) >> 3;
                    s16 cty2 = (ay + ALEX_H / 2) >> 3;
                    u8 t = levelTileAt(ctx2, cty2);
                    if ((t == 37 || t == 38) && jog.estado != ALEX_MORTO)
                    {
                        jog.dinheiro += 100;
                        if (jog.dinheiro > 999999) jog.dinheiro = 999999;
                        XGM2_playPCM(sfx_moeda, sizeof(sfx_moeda), SOUND_PCM_CH3);
                        levelBreakMetatile(ctx2, cty2);
                        hudDraw();
                    }
                }

                /* Música da água: troca quando o estado de nado muda e
                 * se mantém por 30 frames (evita trocar a música a cada
                 * mergulho na borda da água). */
                if (jog.na_agua != (musicaAtual == 3))
                {
                    if (timer_agua < 30) timer_agua++;
                    else
                    {
                        tocarMusica(jog.na_agua ? 3 : 2);
                        timer_agua = 0;
                    }
                }
                else
                {
                    timer_agua = 0;
                }

                /* Morte: congela 30 frames, fantasma sobe ate sair
                 * da tela (original: updateAlexDead), tira 1 vida,
                 * renasce ou fim. O bracelete (ainda não usado)
                 * sobrevive à morte (original: só o estado de ação é
                 * resetado ao perder uma vida); o efeito ativo (onda
                 * de choque) acaba. */
                {
                    static u16 framesMorte = 0;
                    if (jog.estado == ALEX_MORTO) framesMorte++;
                    else framesMorte = 0;
                    if (framesMorte > 360) jog.morte_sem_fantasma = 1;
                }
                if (jog.estado == ALEX_MORTO && jog.timer_morte == 29)
                {
                    XGM2_stop();
                    musicaAtual = 0;
                }
                if (jog.estado == ALEX_MORTO && jog.timer_morte == 1 &&
                    !jog.morte_sem_fantasma)
                    XGM2_playPCM(sfx_morte, sizeof(sfx_morte),
                                 SOUND_PCM_CH3);
                if (jog.estado == ALEX_MORTO && jog.timer_morte == 0 &&
                    (jog.morte_sem_fantasma ||
                     pos_px(jog.y) < camY - 44 ||
                     pos_px(jog.y) < 0))
                {
                    if (jog.vidas > 0)
                    {
                        jog.vidas--;
                        hudDraw();
                    }
                    if (jog.vidas == 0)
                        showGameOver();
                    else
                    {
                        u8 tinha_bracelete = jog.tem_bracelete;
                        u8 tinha_po = jog.tem_po;
                        u8 vidas_antes = jog.vidas;
                        u32 dinheiro_antes = jog.dinheiro;
                        jogadorInit(&jog);
                        jog.tem_bracelete = tinha_bracelete;
                        jog.tem_po = tinha_po;
                        jog.dinheiro = dinheiro_antes;
                        jog.indice_caixa = (lvl_atual == 2) ? 2 : 1;
                        /* jogadorInit zera as vidas; restaura o valor já
                         * decrementado acima, senão o jogo nunca chega ao
                         * game over (vidas voltava sempre a 3). */
                        jog.vidas = vidas_antes;
                        jog.timer_invencivel = 120;
                        /* Original recarrega a fase ao perder vida:
                         * inimigos e blocos quebrados voltam. */
                        levelReset();
                        inimigosRelease();
                        inimigosInit();
                        cameraReset();
                        ctx = camX >> 3;
                        cty = camY >> 3;
                        levelDrawWindow(ctx, cty, goalVisible);
                        tocarMusica(2);
                    }
                }

                /* Caiu do mapa = morte (sem fantasma: ele ja esta
                 * fora da tela, embaixo). */
                if (pos_px(jog.y) > LEVEL_H_PX && jog.estado != ALEX_MORTO)
                {
                    jog.estado = ALEX_MORTO;
                    jog.timer_morte = 60;
                    jog.morte_sem_fantasma = 1;
                }

                /* Caixa metalica com caveira (tiles 29-32): fantasma
                 * a cada 128 frames com o Alex acima dela (original:
                 * _LABEL_3DBF_, v_nextGhostSpawnTimer $7F). */
                {
                    static u16 timerCaveira = 0;
                    u8 t = levelTileAt((pos_px(jog.x) + 6) >> 3,
                                       (pos_px(jog.y) + 24) >> 3);
                    if (t >= 29 && t <= 32)
                    {
                        if (timerCaveira > 0) timerCaveira--;
                        else
                        {
                            timerCaveira = 128;
                            fantasmaSpawnExterno(pos_px(jog.x),
                                                 pos_px(jog.y) + 24);
                        }
                    }
                    else timerCaveira = 0;
                }
                cameraUpdate();
                if (lvl_atual == 2 && pos_px(jog.x) < camX)
                    jog.x = ((pos_t)camX) << 8;
                ctx = camX >> 3;
                cty = camY >> 3;
                levelScrollWindow(ctx, cty, goalVisible);
                VDP_setHorizontalScroll(BG_A, -(camX & 7));
                VDP_setVerticalScroll(BG_A, camY & 7);

                inimigosUpdate(&jog, camX, camY, &score);
                alexSpriteUpdate();
                hudDraw();

                /* Objetivo: onigiri. */
                if (goalVisible &&
                    pos_px(jog.x) < lvl_goal_x + 20 &&
                    pos_px(jog.x) + ALEX_W > lvl_goal_x - 4 &&
                    pos_px(jog.y) < lvl_goal_y + 20 &&
                    pos_px(jog.y) + ALEX_H > lvl_goal_y - 4)
                {
                    if (lvl_atual == 2)
                    {
                        showBatalha();
                    }
                    else
                    {
                        score += 1000;
                        goalVisible = 0;
                        hudDraw();
                        levelDrawWindow(ctx, cty, goalVisible);
                        timer_fim = 30; /* sleepTenthsOfSecond(5) */
                        estado = ESTADO_FIM_FASE;
                    }
                }
                break;

            case ESTADO_LOJA:
                lojaUpdate(botoes, botoes_novos);
                break;

            case ESTADO_PORTA:
                portaUpdate();
                break;

            case ESTADO_BATALHA:
                batalhaUpdate(botoes, botoes_novos);
                break;

            case ESTADO_MAPA:
                /* Jogo congelado: so a seta pisca (original: frames
                 * $40/$41, timer $08) e START volta ao jogo.
                 * A seta de selecao de itens move com o direcional a
                 * 2 px/frame (original: $0200); A ou B sobre o icone
                 * do bracelete usa o bracelete (original: usePowerBracelet
                 * — limpa v_hasPowerBracelet, ativa a acao $05 e toca
                 * SOUND_POWERUP; ao sair do mapa o original carrega os
                 * tiles da onda — aqui o sprite ja esta disponivel). */
                timer_mapa++;
                if (sprSeta)
                    SPR_setVisibility(sprSeta,
                        ((timer_mapa >> 3) & 1) ? HIDDEN : VISIBLE);
                if (sprSetaItem)
                {
                    if (botoes & BUTTON_LEFT) setaItemX -= MAPA_SETA_ITEM_VEL;
                    if (botoes & BUTTON_RIGHT) setaItemX += MAPA_SETA_ITEM_VEL;
                    if (botoes & BUTTON_UP) setaItemY -= MAPA_SETA_ITEM_VEL;
                    if (botoes & BUTTON_DOWN) setaItemY += MAPA_SETA_ITEM_VEL;
                    if (setaItemX < MAPA_SETA_ITEM_X_MIN) setaItemX = MAPA_SETA_ITEM_X_MIN;
                    if (setaItemX > MAPA_SETA_ITEM_X_MAX) setaItemX = MAPA_SETA_ITEM_X_MAX;
                    if (setaItemY < MAPA_SETA_ITEM_Y_MIN) setaItemY = MAPA_SETA_ITEM_Y_MIN;
                    if (setaItemY > MAPA_SETA_ITEM_Y_MAX) setaItemY = MAPA_SETA_ITEM_Y_MAX;
                    SPR_setPosition(sprSetaItem, setaItemX, setaItemY);
                    if ((botoes_novos & (BUTTON_A | BUTTON_B)) &&
                        (jog.tem_bracelete || jog.tem_po))
                    {
                        /* Ponto de selecao = centro da arte 8x8
                         * (sprite 16x16 + (8,8)); o icone e 16x16 em
                         * (MAPA_BRACELETE_X, MAPA_BRACELETE_Y). */
                        s16 px = setaItemX + 8;
                        s16 py = setaItemY + 8;
                        if (jog.tem_bracelete && px >= MAPA_BRACELETE_X - 12 && px < MAPA_BRACELETE_X + 28 &&
                            py >= MAPA_BRACELETE_Y - 12 && py < MAPA_BRACELETE_Y + 28)
                        {
                            jog.tem_bracelete = 0;
                            jog.bracelete_ativo = 1;
                            if (sprIconeBracelete)
                            {
                                SPR_releaseSprite(sprIconeBracelete);
                                sprIconeBracelete = NULL;
                            }
                            XGM2_playPCM(sfx_powerup, sizeof(sfx_powerup), SOUND_PCM_CH3);
                        }
                        else if (jog.tem_po &&
                                 px >= MAPA_PO_X - 12 && px < MAPA_PO_X + 28 &&
                                 py >= MAPA_PO_Y - 12 && py < MAPA_PO_Y + 28)
                        {
                            /* useTeleportPowder: invencibilidade
                             * $05FF frames. */
                            jog.tem_po = 0;
                            jog.timer_invencivel = 0x05FF;
                            if (sprIconePo)
                            {
                                SPR_releaseSprite(sprIconePo);
                                sprIconePo = NULL;
                            }
                            XGM2_playPCM(sfx_powerup, sizeof(sfx_powerup), SOUND_PCM_CH3);
                        }
                    }
                }
                if (botoes_novos & BUTTON_START)
                    exitMap();
                break;

            case ESTADO_FIM_FASE:
                if (timer_fim > 0) timer_fim--;
                else if (lvl_atual == 1) showTransicao(2, 0);
                else showTitle(); /* Gooseka: Marco 4 */
                break;

            case ESTADO_TRANSICAO:
                transicaoUpdate();
                break;

            case ESTADO_FIM_JOGO:
                gameOverUpdate(botoes, botoes_novos);
                break;
        }

        SPR_update();
        SYS_doVBlankProcess();
    }

    return 0;
}
