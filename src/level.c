/* Nível — acesso aos dados da fase atual e streaming do plano A.
 * O mapa (tiles/attrs em ROM); blocos quebrados são guardados
 * numa lista pequena em RAM (máx. 64). A janela visível (40x26 tiles) é
 * redesenhada no nametable do plano A (linhas 2..27) quando a câmera muda
 * de tile; o scroll sub-tile é feito pelos registradores de scroll. */
#include "level.h"
#include "game_state.h"

#define MAX_BROKEN 1024

/* Maior mapa: fase 16, 224x144 = 32256 tiles (fase 5: 512x48).
 * Com o tamanho antigo (512x48), a parte baixa do castelo do
 * Janken lia bits fora do array e tijolos sumiam (buracos azuis). */
static u8 brokenBits[224 * 144 / 8];
static u16 brokenCount = 0;
static s16 winCamTx = -1;
static s16 winCamTy = -1;
static u16 winBuf[WIN_W * WIN_H];
/* Tiles dinamicos (castelo: blocos moveis $10/$11 e armadilha
 * $16 do original, que redesenham o nametable). Lista pequena de
 * substituicoes sobre o mapa da ROM. */
static u16 cellFor(s16 tx, s16 ty);
#define MAX_DYN_TILES 1024 /* agua do Janken: 24x18=432 tiles */
static s16 dynTx[MAX_DYN_TILES];
static s16 dynTy[MAX_DYN_TILES];
static u8 dynTile[MAX_DYN_TILES];
static u8 dynAttr[MAX_DYN_TILES];
static u16 dynCount = 0;
static s16 probeTx = -999; /* cache de probe, ver levelTileAt */
/* Hash dos tiles dinamicos: a busca linear (centenas de entradas
 * no castelo) em cada cellFor/probe deixava o jogo lento. */
#define DYN_HASH 1024
static s16 dynHead[DYN_HASH];
static s16 dynNext[MAX_DYN_TILES];
static u16 dynHash(s16 tx, s16 ty)
{
    /* 31*tx + 17*ty por shift: multiplicacao 32 bits vira
     * __mulsi3 no 68000 e isto roda em cada probe (m284). */
    return (u16)((((u16)tx << 5) - (u16)tx + ((u16)ty << 4) + (u16)ty)
                 & (DYN_HASH - 1));
}
static s16 dynFind(s16 tx, s16 ty)
{
    s16 i = dynHead[dynHash(tx, ty)];
    while (i >= 0)
    {
        if (dynTx[i] == tx && dynTy[i] == ty) return i;
        i = dynNext[i];
    }
    return -1;
}
static void dynRehash(void)
{
    u16 i;
    for (i = 0; i < DYN_HASH; i++) dynHead[i] = -1;
    for (i = 0; i < dynCount; i++)
    {
        u16 h = dynHash(dynTx[i], dynTy[i]);
        dynNext[i] = dynHead[h];
        dynHead[h] = (s16)i;
    }
}
/* Geracao dos tiles dinamicos: sobe quando tudo e limpo
 * (respawn/reset). Quem reaplica padrao (changers do Janken)
 * so reaplica quando a geracao muda, nao todo frame (m273). */
u16 levelDynGeneration = 0;
static void dynUnlink(s16 idx)
{
    u16 h = dynHash(dynTx[idx], dynTy[idx]);
    s16 *p = &dynHead[h];
    while (*p >= 0 && *p != idx) p = &dynNext[*p];
    if (*p == idx) *p = dynNext[idx];
}
/* Remove um tile dinamico (lanca que subiu de volta ao sair da
 * tela) e redesenha a celula original do mapa se visivel. */
void levelClearDynTile(s16 tx, s16 ty)
{
    probeTx = -999;
    s16 i = dynFind(tx, ty);
    if (i < 0) return;
    /* Sem dynRehash (1024+dynCount) por tile: limpar a agua/
     * barra eram centenas de tiles x rehash = travada (m273).
     * Deslinka so os dois envolvidos no swap-remove. */
    dynUnlink(i);
    dynCount--;
    if (i != (s16)dynCount)
    {
        u16 h;
        dynUnlink((s16)dynCount);
        dynTx[i] = dynTx[dynCount]; dynTy[i] = dynTy[dynCount];
        dynTile[i] = dynTile[dynCount]; dynAttr[i] = dynAttr[dynCount];
        h = dynHash(dynTx[i], dynTy[i]);
        dynNext[i] = dynHead[h];
        dynHead[h] = i;
    }
    if (winCamTx >= 0 && tx >= winCamTx && tx < winCamTx + WIN_W &&
        ty >= winCamTy && ty < winCamTy + WIN_H)
    {
        u16 cell = cellFor(tx, ty);
        winBuf[(ty - winCamTy) * WIN_W + (tx - winCamTx)] = cell;
        /* m421: escrita direta na CPU, nao fila DMA. O reset da
         * barra de lancas do Janken limpa ~200 celulas num frame;
         * a fila (80 transferencias) descartava o resto e a barra
         * descida ficava desenhada como lixo ao voltar (foto do
         * Henrique). Idem levelSetDynTile: passo da barra = 48
         * celulas + colunas no mesmo frame. */
        VDP_setTileMapXY(BG_A, cell, (u16)(tx & 63),
                         (u16)((ty + win_vram_y) & 31));
    }
}
/* Limpa todos os tiles dinamicos (lancas/blocos do castelo)
 * sem mexer nos quebrados; quem chama redesenha a janela.
 * Usado no respawn: inimigosInit recria as lancas no topo,
 * mas os tiles ja descidos ficavam desenhados/matando e o
 * Alex renascido nao passava (m233). */
static u16 aguaJankenRows = 0, aguaJankenTimer = 0, aguaJankenAtiva = 0;
static s16 aguaJankenSala = -1;
void levelClearAllDynTiles(void)
{
    probeTx = -999;
    dynCount = 0;
    levelDynGeneration++;
    dynRehash();
    aguaJankenRows = 0; aguaJankenTimer = 0; aguaJankenAtiva = 0; aguaJankenSala = -1;
}
void levelSetDynTile(s16 tx, s16 ty, u8 tile, u8 attr)
{
    probeTx = -999;
    s16 i = dynFind(tx, ty);
    if (i >= 0 && dynTile[i] == tile && dynAttr[i] == attr)
        return; /* ja esta assim: sem escrita no VDP (m273) */
    if (i < 0)
    {
        if (dynCount >= MAX_DYN_TILES) return;
        i = (s16)dynCount++;
        dynTx[i] = tx; dynTy[i] = ty;
        dynNext[i] = dynHead[dynHash(tx, ty)];
        dynHead[dynHash(tx, ty)] = i;
    }
    dynTile[i] = tile; dynAttr[i] = attr;
    if (winCamTx >= 0 && tx >= winCamTx && tx < winCamTx + WIN_W &&
        ty >= winCamTy && ty < winCamTy + WIN_H)
    {
        u16 cell = TILE_ATTR_FULL((attr & 0x08) ? PAL1 : PAL0,
                                  (attr & 0x10) ? 1 : 0,
                                  (attr >> 2) & 1, (attr >> 1) & 1, tile);
        winBuf[(ty - winCamTy) * WIN_W + (tx - winCamTx)] = cell;
        /* m421: escrita direta na CPU, nao fila DMA. O reset da
         * barra de lancas do Janken limpa ~200 celulas num frame;
         * a fila (80 transferencias) descartava o resto e a barra
         * descida ficava desenhada como lixo ao voltar (foto do
         * Henrique). Idem levelSetDynTile: passo da barra = 48
         * celulas + colunas no mesmo frame. */
        VDP_setTileMapXY(BG_A, cell, (u16)(tx & 63),
                         (u16)((ty + win_vram_y) & 31));
    }
}
/* Agua descendo do teto (entity $15 do Janken): DUAS salas.
 * Tela 40: $15 y=$20 x=$20 dado=$18. Tela 10 (a das bicas com
 * caixa de peixe, print do Henrique): $15 y=$20 x=$14 dado=$16
 * (screenDescriptors.asm). Ao entrar na tela, som $9F e 18
 * linhas (unknown6=$12) de "dado" tiles ($43, attr $70 = mata
 * ao encostar), uma a cada 15 frames, so sobre tile vazio/$44
 * (handler $86 _LABEL_4BF3_). A m268 so tinha a tela 40.
 * Sair da tela redesenha a sala e para o som.
 * Retorna 1 = comecou (tocar $9F em loop), 2 = parou. */
static const struct { s16 sx, sy, tx, ty, w; } aguaSalas[2] = {
    { 512, 192, 66, 28, 22 },   /* tela 10 */
    { 1024, 960, 132, 124, 24 } /* tela 40 */
};
u8 levelUpdateJankenWater(s16 alexX, s16 alexY)
{
    s16 tx, ty, sala = -1, i;
    if (lvl_atual != 16) return 0;
    for (i = 0; i < 2; i++)
        if ((alexX + 6) >= aguaSalas[i].sx && (alexX + 6) < aguaSalas[i].sx + 256 &&
            (alexY + 12) >= aguaSalas[i].sy && (alexY + 12) < aguaSalas[i].sy + 192)
            sala = i;
    if (sala < 0 || (aguaJankenSala >= 0 && sala != aguaJankenSala))
    {
        if (aguaJankenSala < 0) return 0;
        for (ty = aguaSalas[aguaJankenSala].ty; ty < aguaSalas[aguaJankenSala].ty + 18; ty++)
            for (tx = aguaSalas[aguaJankenSala].tx; tx < aguaSalas[aguaJankenSala].tx + aguaSalas[aguaJankenSala].w; tx++)
                levelClearDynTile(tx, ty);
        aguaJankenRows = 0; aguaJankenAtiva = 0; aguaJankenSala = -1;
        return 2;
    }
    if (!aguaJankenAtiva && !aguaJankenRows)
    {
        aguaJankenSala = sala;
        aguaJankenAtiva = 1;
        aguaJankenTimer = 1; /* animationTimer do slot limpo */
        return 1;
    }
    if (!aguaJankenAtiva) return 0;
    if (--aguaJankenTimer) return 0;
    ty = aguaSalas[aguaJankenSala].ty + (s16)aguaJankenRows;
    for (tx = aguaSalas[aguaJankenSala].tx; tx < aguaSalas[aguaJankenSala].tx + aguaSalas[aguaJankenSala].w; tx++)
    {
        u8 t = levelTileAt(tx, ty);
        if (t == 0 || t == 68)
            levelSetDynTile(tx, ty, 67, 0x70);
    }
    aguaJankenRows++;
    aguaJankenTimer = 15;
    if (aguaJankenRows >= 18) { aguaJankenAtiva = 0; return 2; }
    return 0;
}
static s16 cellCamTy = 0; /* camTy da janela sendo desenhada */
static u16 polvoVazio[2] = {0, 0}; /* pote vazio apos derrotar o polvo */

/* Fase atual (ver level.h). */
u8 lvl_atual = 1;
s16 lvl_w = LEVEL1_W, lvl_h = LEVEL1_H;
s16 lvl_spawn_x = LEVEL1_SPAWN_X, lvl_spawn_y = LEVEL1_SPAWN_Y;
s16 lvl_goal_x = 736, lvl_goal_y = 1776;
s16 win_vram_y = 2;
s16 win_off_y = 16;
static const u8 *lvl_tiles = level1_tiles;
static const u8 *lvl_attrs = level1_attrs;

void levelSet(u8 fase)
{
    probeTx = -999;
    lvl_atual = fase;
    if (fase == 17)
    {
        /* Cragg Lake: 1 coluna x 2 telas de gameplay, spawn
         * ($10,$88), scroll so p/ baixo; coroa/gatilho $4C na
         * tela 2 em x=$8C,y=$B8 (goal invisivel, como o $4C). */
        lvl_w = LEVEL17_W; lvl_h = LEVEL17_H;
        lvl_spawn_x = LEVEL17_SPAWN_X; lvl_spawn_y = LEVEL17_SPAWN_Y;
        lvl_goal_x = 140; lvl_goal_y = 192 + 184;
        win_vram_y = 2; win_off_y = 16;
        lvl_tiles = level17_tiles; lvl_attrs = level17_attrs;
    }
    else if (fase == 16)
    {
        /* Janken's Castle: grade 7x6 telas, spawn tela 8
         * (linha 1, coluna 0) em ($20,$88); Janken ($1C dado 1)
         * na tela 14 em y=$98,x=$C0 (descritor tipo,Y,X,dado;
         * goal = gatilho da batalha). */
        lvl_w = LEVEL16_W; lvl_h = LEVEL16_H;
        lvl_spawn_x = LEVEL16_SPAWN_X; lvl_spawn_y = LEVEL16_SPAWN_Y;
        lvl_goal_x = 6 * 256 + 192; lvl_goal_y = 192 + 152;
        win_vram_y = 0; win_off_y = 0; /* tela toda, igual castelo 11 */
        lvl_tiles = level16_tiles; lvl_attrs = level16_attrs;
    }
    else if (fase == 15)
    {
        /* The Kingdom of Nibana Part 2: 11 telas, loja na tela 2
         * (porta x=$50 da tela), Parplin ($1F dado 7) na tela 11
         * em x=$B0,y=$80 (goal = gatilho da batalha). */
        lvl_w = LEVEL15_W; lvl_h = LEVEL15_H;
        lvl_spawn_x = LEVEL15_SPAWN_X; lvl_spawn_y = LEVEL15_SPAWN_Y;
        lvl_goal_x = 10 * 256 + 176; lvl_goal_y = 128;
        win_vram_y = 4; win_off_y = 32;
        lvl_tiles = level15_tiles; lvl_attrs = level15_attrs;
    }
    else if (fase == 14)
    {
        /* The Kingdom of Nibana Part 1: 2 telas, spawn ($20,$88),
         * rei High Stone + onigiri na tela 2 em x=$C0,y=$90
         * (goal = onigiri; dialogo tratado no gameplay). */
        lvl_w = LEVEL14_W; lvl_h = LEVEL14_H;
        lvl_spawn_x = LEVEL14_SPAWN_X; lvl_spawn_y = LEVEL14_SPAWN_Y;
        lvl_goal_x = 256 + 192; lvl_goal_y = 144;
        win_vram_y = 4; win_off_y = 32;
        lvl_tiles = level14_tiles; lvl_attrs = level14_attrs;
    }
    else if (fase == 13)
    {
        /* Swamp: 8 telas, fase reversa -- spawn na tela 7 em
         * ($E8,$70) ja no Peticopter, voa p/ a esquerda ate o
         * onigiri da tela 0 em ($10,$70). Tileset/paleta da
         * fase 2 (original reusa). */
        lvl_w = LEVEL13_W; lvl_h = LEVEL13_H;
        lvl_spawn_x = LEVEL13_SPAWN_X; lvl_spawn_y = LEVEL13_SPAWN_Y;
        lvl_goal_x = 16; lvl_goal_y = 112;
        win_vram_y = 4; win_off_y = 32;
        lvl_tiles = level13_tiles; lvl_attrs = level13_attrs;
    }
    else if (fase == 12)
    {
        /* The City of Radactian: 3 telas, loja na tela 2
         * (porta x=$50 da tela), Chokkinna dado 5 na tela 3
         * em x=$C0,y=$80 (goal = gatilho da batalha). */
        lvl_w = LEVEL12_W; lvl_h = LEVEL12_H;
        lvl_spawn_x = LEVEL12_SPAWN_X; lvl_spawn_y = LEVEL12_SPAWN_Y;
        lvl_goal_x = 2 * 256 + 192; lvl_goal_y = 128;
        win_vram_y = 4; win_off_y = 32;
        lvl_tiles = level12_tiles; lvl_attrs = level12_attrs;
    }
    else if (fase == 11)
    {
        /* The Radactian Castle: grade 5x4 telas, spawn tela 11
         * (linha 2, coluna 0) em ($20,$88); Gooseka ($1D dado 3)
         * na tela 15 em x=$C0,y=$90 (goal = gatilho da batalha). */
        lvl_w = LEVEL11_W; lvl_h = LEVEL11_H;
        lvl_spawn_x = LEVEL11_SPAWN_X; lvl_spawn_y = LEVEL11_SPAWN_Y;
        lvl_goal_x = 4 * 256 + 192; lvl_goal_y = 2 * 192 + 144;
        win_vram_y = 0; win_off_y = 0; /* tela toda: 28 linhas x 8 = 224px, sem faixa vazia topo/rodape */
        lvl_tiles = level11_tiles; lvl_attrs = level11_attrs;
    }
    else if (fase == 10)
    {
        /* Bingoo Lowland: 15 telas, loja na 1a (porta x=$70),
         * Parplin (Paper Head, $1F) na tela 15 x=$B0,y=$80;
         * encostar nele abre a batalha (goal = gatilho). */
        lvl_w = LEVEL10_W; lvl_h = LEVEL10_H;
        lvl_spawn_x = LEVEL10_SPAWN_X; lvl_spawn_y = LEVEL10_SPAWN_Y;
        lvl_goal_x = 14 * 256 + 176; lvl_goal_y = 128;
        win_vram_y = 4; win_off_y = 32;
        lvl_tiles = level10_tiles; lvl_attrs = level10_attrs;
    }
    else if (fase == 9)
    {
        /* River: 16 telas de barco + 4 submersas embaixo das
         * ultimas; onigiri da tela 16 ($44 y=$70 x=$A0) e o
         * submerso da tela 20 (y=$50 x=$A0, tratado no gameplay). */
        lvl_w = LEVEL9_W; lvl_h = LEVEL9_H;
        lvl_spawn_x = LEVEL9_SPAWN_X; lvl_spawn_y = LEVEL9_SPAWN_Y;
        lvl_goal_x = 15 * 256 + 160; lvl_goal_y = 112;
        win_vram_y = 2; win_off_y = 16;
        lvl_tiles = level9_tiles; lvl_attrs = level9_attrs;
    }
    else if (fase == 8)
    {
        /* The Blakwoods: 12 telas de floresta, loja na 1a (porta
         * x=$30), urso chefe ($25) na ultima; onigiri surge onde
         * o urso morre (killOpponent $43). */
        lvl_w = LEVEL8_W; lvl_h = LEVEL8_H;
        lvl_spawn_x = LEVEL8_SPAWN_X; lvl_spawn_y = LEVEL8_SPAWN_Y;
        lvl_goal_x = 11 * 256 + 0xD0; lvl_goal_y = 128;
        win_vram_y = 4; win_off_y = 32;
        lvl_tiles = level8_tiles; lvl_attrs = level8_attrs;
    }
    else if (fase == 7)
    {
        /* Mt. Kave: 9 telas de caverna, Chokkinna (Scissors
         * Head, $1E) na tela 9 em x=$B0,y=$80; encostar nele
         * abre a batalha de janken (goal = gatilho, sem sprite). */
        lvl_w = LEVEL7_W; lvl_h = LEVEL7_H;
        lvl_spawn_x = LEVEL7_SPAWN_X; lvl_spawn_y = LEVEL7_SPAWN_Y;
        lvl_goal_x = 2144; lvl_goal_y = 128;
        win_vram_y = 4; win_off_y = 32;
        lvl_tiles = level7_tiles; lvl_attrs = level7_attrs;
    }
    else if (fase == 6)
    {
        /* Village of Namui: 9 telas, loja na 1a (porta x=$90),
         * touro + anciao na ultima; onigiri surge apos o dialogo
         * (entity $50 spawna $44 em x=$98,y=$60 da tela 9). */
        lvl_w = LEVEL6_W; lvl_h = LEVEL6_H;
        lvl_spawn_x = LEVEL6_SPAWN_X; lvl_spawn_y = LEVEL6_SPAWN_Y;
        lvl_goal_x = 2200; lvl_goal_y = 96;
        win_vram_y = 4; win_off_y = 32;
        lvl_tiles = level6_tiles; lvl_attrs = level6_attrs;
    }
    else if (fase == 5)
    {
        /* Lake Fathom Part 2: voo de Peticopter sobre a agua
         * (16 telas) + parte submersa embaixo das 4 ultimas.
         * Onigiri do voo na tela 16 ($70,$20); o submerso
         * (tela 20, $C0,$20) e tratado no gameplay. */
        lvl_w = LEVEL5_W; lvl_h = LEVEL5_H;
        lvl_spawn_x = LEVEL5_SPAWN_X; lvl_spawn_y = LEVEL5_SPAWN_Y;
        lvl_goal_x = 3952; lvl_goal_y = 32;
        win_vram_y = 2; win_off_y = 16;
        lvl_tiles = level5_tiles; lvl_attrs = level5_attrs;
    }
    else if (fase == 4)
    {
        /* Ilha de St. Nurari (ilha secreta do ceu): 8 telas de
         * bolas azuis/vermelhas, piramide de caixas, sacos de
         * dinheiro e onigiri no fim (area bonus do original). */
        lvl_w = LEVEL4_W; lvl_h = LEVEL4_H;
        lvl_spawn_x = LEVEL4_SPAWN_X; lvl_spawn_y = LEVEL4_SPAWN_Y;
        lvl_goal_x = 1216; lvl_goal_y = 112; /* caverna fim ilha normal: rice ball $44 tela5 x$C0 y$70; bonus troca p/ 2000,88 */
        win_vram_y = 4; win_off_y = 32;
        lvl_tiles = level4_tiles; lvl_attrs = level4_attrs;
    }
    else if (fase == 3)
    {
        lvl_w = LEVEL3_W; lvl_h = LEVEL3_H;
        lvl_spawn_x = LEVEL3_SPAWN_X; lvl_spawn_y = LEVEL3_SPAWN_Y;
        lvl_goal_x = 1488; lvl_goal_y = 48; /* onigiri Lake Fathom (topo) */
        win_vram_y = 2; win_off_y = 16;
        lvl_tiles = level3_tiles; lvl_attrs = level3_attrs;
    }
    else if (fase == 2)
    {
        lvl_w = LEVEL2_W; lvl_h = LEVEL2_H;
        lvl_spawn_x = LEVEL2_SPAWN_X; lvl_spawn_y = LEVEL2_SPAWN_Y;
        lvl_goal_x = 4528; lvl_goal_y = 128; /* Gooseka */
        win_vram_y = 4; win_off_y = 32;
        lvl_tiles = level2_tiles; lvl_attrs = level2_attrs;
    }
    else
    {
        lvl_w = LEVEL1_W; lvl_h = LEVEL1_H;
        lvl_spawn_x = LEVEL1_SPAWN_X; lvl_spawn_y = LEVEL1_SPAWN_Y;
        lvl_goal_x = 736; lvl_goal_y = 1776; /* onigiri */
        win_vram_y = 2; win_off_y = 16;
        lvl_tiles = level1_tiles; lvl_attrs = level1_attrs;
    }
    levelReset();
}


static u8 isBroken(s16 tx, s16 ty)
{
    u16 idx = (u16)((u16)ty * (u16)lvl_w + (u16)tx); /* mapa max 224x144: cabe em 16 bits, mulu.w (m284) */
    return (brokenBits[idx >> 3] >> (idx & 7)) & 1;
}

/* Tile de fundo que substitui um bloco quebrado (original:
 * requestNametableChangeBackground troca o metatile pelo de fundo —
 * backgroundMetatile 32 = tiles [53,54,55,56] no céu, waterMetatile 33
 * = tiles [120,121,122,123] na água). O tile dentro do metatile é
 * (tx&1) + 2*(ty&1). */
static u8 levelBackgroundTile(s16 tx, s16 ty)
{
    if (lvl_atual == 5 || lvl_atual == 9)
    {
        if (ty < 20) return SURFACE_TILE; /* ceu */
        return (u8)(120 + (tx & 1) + 2 * (ty & 1)); /* agua */
    }
    if (lvl_atual == 8)
        return (u8)(53 + (tx & 1) + 2 * (ty & 1)); /* fundo verde da floresta: backgroundMetatile original ($35-$38); tile 0 aqui e azul */
    if (lvl_atual == 14)
        return 69; /* ceu original (tile solido azul); tile 0 mostrava a cor de fundo, faixa clara no topo (Henrique, 24/12) */
    if (lvl_atual == 2 || lvl_atual == 4 || lvl_atual == 6 || lvl_atual == 7 || lvl_atual == 10 || lvl_atual == 11 || lvl_atual == 12 || lvl_atual == 13 || lvl_atual == 15 || lvl_atual == 16)
        return 0; /* céu/caverna (tile 0 = cor de fundo) */
    if (lvl_atual == 17)
    {
        if (ty >= 48 || craggEtapa > 0) return 95; /* fundo marrom do subterraneo */
        if (ty < 20) return 0; /* ceu */
        return (u8)(120 + (tx & 1) + 2 * (ty & 1)); /* agua */
    }
    if (lvl_atual == 3)
    {
        if (ty < 2) return SURFACE_TILE; /* ceu acima da superficie */
        return (u8)(120 + (tx & 1) + 2 * (ty & 1)); /* água */
    }
    if (ty >= 216) /* área de água da fase 1 */
        return (u8)(120 + (tx & 1) + 2 * (ty & 1));
    return (u8)(53 + (tx & 1) + 2 * (ty & 1));
}

/* Celula de fundo com a paleta certa: o tile da superficie da
 * fase 3 e solido no indice 7, azul-escuro so na PAL1. */
static u16 levelBackgroundCell(s16 tx, s16 ty)
{
    u8 tile = levelBackgroundTile(tx, ty);
    return TILE_ATTR_FULL(tile == SURFACE_TILE ? PAL1 : PAL0, 0, 0, 0, tile);
}

/* Original (request $83/$84, _DATA_14400_/_DATA_14410_): ao derrotar
 * o polvo, as 3 linhas da cabeca viram agua e as 2 de baixo viram o
 * pote/vaso vazio, que fica no cenario. */
static u8 octopusPotTile(s16 tx, s16 ty, u8 *tile, u8 *attr)
{
    static const u8 pot[2][4] = {
        {0x73, 0xA4, 0x74, 0x75},
        {0xA5, 0xA6, 0x76, 0x77}
    };
    s16 bx;
    u8 k;
    if (lvl_atual != 3 || ty < 20 || ty > 21) return 0;
    for (k = 0; k < 2; k++)
    {
        bx = k ? 140 : 46;
        if (polvoVazio[k] && tx >= bx && tx < bx + 4)
        {
            *tile = pot[ty - 20][tx - bx];
            *attr = k ? 0x88 : 0xA8;
            return 1;
        }
    }
    return 0;
}

void levelOctopusEmptyPot(u8 k)
{
    if (k < 2) polvoVazio[k] = 1;
    probeTx = -999;
}

/* Cache do ultimo probe (m284): player/inimigos consultam o
 * mesmo tile varias vezes seguidas (espinhos, escada, frente).
 * Invalidado onde o mapa muda (dyn/quebra/reset/set/pote). */
static s16 probeTy = -999;
static u8 probeTile, probeAttr;
static void probeInvalida(void) { probeTx = -999; }

static void probeFill(s16 tx, s16 ty)
{
    u8 tile, attr;
    probeTx = tx; probeTy = ty;
    if (octopusPotTile(tx, ty, &tile, &attr))
    { probeTile = tile; probeAttr = attr; return; }
    if (dynCount)
    {
        s16 di = dynFind(tx, ty);
        if (di >= 0) { probeTile = dynTile[di]; probeAttr = dynAttr[di]; return; }
    }
    if (brokenCount && isBroken(tx, ty))
    {
        /* Original waterMetatile: tiles 120-123 com attr $20.
         * Attr 0 aqui fazia o lugar do bloco quebrado na agua
         * ler "fora da agua": a sonda da cabeca forcava afundar
         * (vel_y $0080) e cima nao subia (Henrique, 23/12). */
        probeTile = levelBackgroundTile(tx, ty);
        probeAttr = (probeTile >= 120 && probeTile <= 123) ? 0x20 : 0;
        return;
    }
    { u16 idx = (u16)((u16)ty * (u16)lvl_w + (u16)tx);
      probeTile = lvl_tiles[idx]; probeAttr = lvl_attrs[idx]; }
}

u8 levelTileAt(s16 tx, s16 ty)
{
    if (tx < 0 || tx >= lvl_w || ty < 0 || ty >= lvl_h) return 0;
    if (tx != probeTx || ty != probeTy) probeFill(tx, ty);
    return probeTile;
}

u8 levelAttrAt(s16 tx, s16 ty)
{
    /* Acima do mapa e ceu aberto: solido aqui virava teto invisivel
     * no topo das bolas da ilha (cabeca passava de y=0 no pulo). */
    if (ty < 0) return 0;
    /* Fase 1, descida: o preenchimento lateral (cellFor, colunas
     * 32+ repetindo o penhasco 30-31) tambem e solido de verdade.
     * So desenho + clamp em x=256 virava parede invisivel no meio
     * do chao desenhado (Henrique, 22/12). Colisao espelha o
     * desenho; o limite passa a ser a borda da tela (320px). */
    if (lvl_atual == 1 && tx >= 32 && ty < 216)
        tx = 30 + ((tx - 32) & 1);
    if (tx < 0 || tx >= lvl_w || ty >= lvl_h) return 0x80;
    if (tx != probeTx || ty != probeTy) probeFill(tx, ty);
    return probeAttr;
}

u8 levelSolidAtPx(s16 px, s16 py)
{
    s16 tx = (s16)(px >> 3);
    s16 ty = (s16)(py >> 3);
    return (levelAttrAt(tx, ty) & 0x80) != 0;
}

u8 levelWaterAtPx(s16 px, s16 py)
{
    s16 tx;
    if (lvl_atual == 3) return 1; /* Lake Fathom: tudo água */
    if (lvl_atual == 5 || lvl_atual == 9) return py >= 160; /* superficie em y=160 */
    if (lvl_atual != 1 && lvl_atual != 16 && lvl_atual != 17) return 0;
    /* Janken (16): a agua das plantas (tiles 120-123, attr $20)
     * tambem e nadavel no original (interactWithTile: attr & $E0
     * == $20 -> splash/ALEX_SWIMING). Faltava: caia como no ar. */
    tx = (s16)(px >> 3);
    s16 ty = (s16)(py >> 3);
    /* Original: agua e' attr & $E0 == $20 (interactWithTile),
     * nao faixa de tiles. A alga marinha (tiles 138-149, attr
     * $20) e a superficie (136-137) sao agua decorativa; pela
     * faixa 120-123 a sonda da cabeca na alga lia "fora da
     * agua" e forcava afundar, sem subir nem com cima
     * (Henrique, 23/12, Eternal 1). */
    return (levelAttrAt(tx, ty) & 0xE0) == 0x20;
}

u8 levelBreakableAtPx(s16 px, s16 py)
{
    s16 tx = (s16)(px >> 3);
    s16 ty = (s16)(py >> 3);
    return levelBreakableAt(tx, ty);
}

u8 levelBreakableAt(s16 tx, s16 ty)
{
    if (tx < 0 || tx >= lvl_w || ty < 0 || ty >= lvl_h) return 0;
    /* Quebravel = solido + bit6 (caixa "?", bloco de dinheiro/rocha).
     * Bit6 sozinho aparece em decoracao nao-solida (montes de grama
     * da fase 2, attr $70) e no saco branco ($40, pega ao tocar). */
    return (levelAttrAt(tx, ty) & 0xC0) == 0xC0;
}

void levelBreakTileAtPx(s16 px, s16 py)
{
    s16 tx = (s16)(px >> 3);
    s16 ty = (s16)(py >> 3);
    levelBreakTile(tx, ty);
}

void levelBreakTile(s16 tx, s16 ty)
{
    probeTx = -999;
    if (tx < 0 || tx >= lvl_w || ty < 0 || ty >= lvl_h) return;
    if (isBroken(tx, ty)) return;
    {
        u16 idx = (u16)((u16)ty * (u16)lvl_w + (u16)tx); /* mapa max 224x144: cabe em 16 bits, mulu.w (m284) */
        brokenBits[idx >> 3] |= 1 << (idx & 7);
        brokenCount++;
    }
    /* Atualiza a célula no nametable se ela estiver visível: escreve o
     * tile de fundo do cenário (céu ou água), não o tile 0 — o tile 0 é
     * azul escuro e deixava um retângulo azul onde o bloco foi quebrado. */
    if (winCamTx >= 0 && tx >= winCamTx && tx < winCamTx + WIN_W &&
        ty >= winCamTy && ty < winCamTy + WIN_H)
    {
        u16 cell = levelBackgroundCell(tx, ty);
        winBuf[(ty - winCamTy) * WIN_W + (tx - winCamTx)] = cell;
        VDP_setTileMapDataRect(BG_A, &cell, (u16)(tx & 63),
                               (u16)((ty + win_vram_y) & 31), 1, 1, 1, DMA_QUEUE_COPY); /* m352 */
    }
}

/* Quebra o metatile 2x2 inteiro que contém (tx,ty). O original faz
 * exatamente isso ao quebrar um bloco (baserom _LABEL_4578_: mascara $BC
 * alinha o endereço do nametable ao metatile e troca o metatile inteiro
 * pelo de fundo); quebrar só alguns tiles deixava um pedaço sobrando. */
void levelBreakMetatile(s16 tx, s16 ty)
{
    s16 bx = tx & ~1;
    s16 by = ty & ~1;
    levelBreakTile(bx, by);
    levelBreakTile(bx + 1, by);
    levelBreakTile(bx, by + 1);
    levelBreakTile(bx + 1, by + 1);
}

/* Lava/pântano da fase 2: original updateSwampTiles troca os tiles
 * 70/71 a cada $12 frames, sequência de 6 quadros (0,1,2,3,2,1),
 * dados _DATA_17953_.._DATA_17A13_ convertidos p/ formato MD. */
static const u32 lavaFrames[4][16] = {
    {0x00000000,0x00000000,0x00000000,0x00000000,0x00000000,0x70000A77,0x77EE77EA,0x7AA7E777,0x00000000,0x00000000,0x00000000,0x0007D000,0xD7EE7A70,0x7AA77EED,0xAE77E7A7,0x77EE777E},
    {0x00000000,0x00000000,0x00000000,0x00000000,0x0000000D,0x0007DDA7,0x7A7EEA7E,0x7EAA7EE7,0x00000000,0x00000000,0x00000000,0x0D700000,0xEE77E000,0x77EE77D0,0xE7AAEEEA,0x7A7E7777},
    {0x00000000,0x00000000,0x00000000,0x000007D0,0x000E77EE,0x0D77EE77,0xAEEEAA7E,0x7777E7A7,0x00000000,0x00000000,0x00000000,0x00000000,0xD0000000,0x7ADD7000,0xE7AEE7A7,0x7EE7AAE7},
    {0x00000000,0x00000000,0x00000000,0x000D7000,0x07A7EE7D,0xDEE77AA7,0x7A7E77EA,0xE777EE77,0x00000000,0x00000000,0x00000000,0x00000000,0x00000000,0x77A00007,0xAE77EE77,0x777E7AA7},
};
/* Superficie da agua (original updateWaterTilesA): tiles 136/137,
 * 6 quadros ping-pong a cada $12 frames, dados _DATA_17853_.. */
static const u32 waterFrames[4][16] = {
    {0x00000000,0x00000000,0xC0000BCB,0xCCCCCCCC,0xCCBCCCBC,0xCCCCCCCC,0xCCCCCCCC,0xCCCCCCCC,0x000B1000,0xC1BCCCB0,0xCCCCBCCC,0xCCCCCCCC,0xCCCCCCCC,0xCCCCCCCC,0xCCCBCCCC,0xCCCCCCCC},
    {0x00000000,0x0000000C,0x000BCBCC,0xCCCCCCCC,0xCCCCCBCC,0xCCCCCCCC,0xCCCCCCCC,0xCCCCCCCC,0x0C100000,0xBCCB1000,0xCCBCCCB0,0xCCCCBCCC,0xCCCCCCCC,0xCCBCCCCC,0xCCCCCCCC,0xCCCCCCCC},
    {0x000001C0,0x0001BCCB,0x0BCCCBCC,0xCCCBCCCC,0xCCCCCCCC,0xCCCCCCCC,0xCCCCCCBC,0xCCCCCCCC,0x00000000,0xCCC00000,0xCCBCB000,0xCCCCCCCC,0xCCBCCCCC,0xCCCCCCCC,0xCCCCCCCC,0xCCCCCCCC},
    {0x0001B000,0x0BCCCB1C,0xCCCBCCCC,0xCCCCCCCC,0xCCCCCCCC,0xCCCCCCCC,0xCCCCCBCC,0xCCCCCCCC,0x00000000,0x00000000,0xBCB0000C,0xCCCCCCCC,0xCBCCCBCC,0xCCCCCCCC,0xCCCCCCCC,0xCCCCCCCC},
};
/* Lake Fathom: mesmos quadros, fundo indice 0 -> 15 (azul-escuro
 * do ceu no loader). Sem isso o BG_B de agua aparecia pelo
 * transparente da animacao e achatava a crista da onda. */
static const u32 waterFramesFathom[4][16] = {
    {0xFFFFFFFF,0xFFFFFFFF,0xCFFFFBCB,0xCCCCCCCC,0xCCBCCCBC,0xCCCCCCCC,0xCCCCCCCC,0xCCCCCCCC,0xFFFB1FFF,0xC1BCCCBF,0xCCCCBCCC,0xCCCCCCCC,0xCCCCCCCC,0xCCCCCCCC,0xCCCBCCCC,0xCCCCCCCC},
    {0xFFFFFFFF,0xFFFFFFFC,0xFFFBCBCC,0xCCCCCCCC,0xCCCCCBCC,0xCCCCCCCC,0xCCCCCCCC,0xCCCCCCCC,0xFC1FFFFF,0xBCCB1FFF,0xCCBCCCBF,0xCCCCBCCC,0xCCCCCCCC,0xCCBCCCCC,0xCCCCCCCC,0xCCCCCCCC},
    {0xFFFFF1CF,0xFFF1BCCB,0xFBCCCBCC,0xCCCBCCCC,0xCCCCCCCC,0xCCCCCCCC,0xCCCCCCBC,0xCCCCCCCC,0xFFFFFFFF,0xCCCFFFFF,0xCCBCBFFF,0xCCCCCCCC,0xCCBCCCCC,0xCCCCCCCC,0xCCCCCCCC,0xCCCCCCCC},
    {0xFFF1BFFF,0xFBCCCB1C,0xCCCBCCCC,0xCCCCCCCC,0xCCCCCCCC,0xCCCCCCCC,0xCCCCCBCC,0xCCCCCCCC,0xFFFFFFFF,0xFFFFFFFF,0xBCBFFFFC,0xCCCCCCCC,0xCBCCCBCC,0xCCCCCCCC,0xCCCCCCCC,0xCCCCCCCC},
};
/* Lava da ilha (fase 4): original updateLavaTilesA troca os tiles
 * 79-81 a cada $12 frames, 4 quadros em ciclo, dados
 * _DATA_17A53_.._DATA_17B73_ convertidos p/ formato MD. */
static const u32 ilhaLavaFrames[4][24] = {
    {0x00000000,0x00000000,0x00000000,0x00000000,0x00000000,0x00000000,0x00000ABB,0x0000ABB5,0x0000AB55,0x000ABB54,0xBBBBBBBB,0xBBBBABBB,0xBBBBBBBB,0xABABBBAB,0xBBBABABA,0xABABABAB,0x45BA0000,0x55BBA000,0xBBBBBBBB,0xBABBBBBB,0xBBBABBBB,0xABABABAB,0xBABBBABA,0xBBABABAB},
    {0x00000000,0x00000000,0x000000AB,0x0000AB55,0x0000B555,0x000AB554,0x000A5544,0x000A5544,0x00ABB554,0xBBBBBB55,0xBBBBBBBB,0xBBBBABBB,0xBBBBBBBB,0xABABBBAB,0xBBBABABA,0xABABABAB,0x455BBA00,0x55BBBBBB,0xBBBBBBBB,0xBABBBBBB,0xBBBABBBB,0xABABABAB,0xBABBBABA,0xBBABABAB},
    {0x000000AB,0x0000ABB5,0x0000B555,0x000A5554,0x000B5544,0x000B5544,0x00AB5554,0x00BBB555,0xBBBBBB55,0xBBBBBBBB,0xBBBBBBBB,0xBBBBABBB,0xBBBBBBBB,0xABABBBAB,0xBBBABABA,0xABABABAB,0x55BBBBBB,0xBBBBBBBB,0xBBBBBBBB,0xBABBBBBB,0xBBBABBBB,0xABABABAB,0xBABBBABA,0xBBABABAB},
    {0x00000000,0x00000000,0x0B40B400,0x00B50B40,0x000B0BB0,0x000000B0,0x00000000,0x0005B050,0x000ABB55,0x0000ABB5,0xBBBBBBBB,0xBBBBABBB,0xBBBBBBBB,0xABABBBAB,0xBBBABABA,0xABABABAB,0x55BBA000,0x5BBA0000,0xBBBBBBBB,0xBABBBBBB,0xBBBABBBB,0xABABABAB,0xBABBBABA,0xBBABABAB},
};
/* Lava da Mt. Kave (fase 7): original updateLavaTilesB troca os
 * tiles 90-92 a cada $12 frames, 4 quadros, dados
 * _DATA_17D53_.._DATA_17E73_ convertidos p/ formato MD. */
static const u32 kaveLavaFrames[4][24] = {
    {0x00000000,0x00000000,0x00000000,0x00000000,0x00000000,0x00000000,0x00000EDD,0x0000EDD5,0x0000ED55,0x000EDD54,0xDDDDDDDD,0xDDDDEDDD,0xDDDDDDDD,0xEDEDDDED,0xDDDEDEDE,0xEDEDEDED,0x45DE0000,0x55DDE000,0xDDDDDDDD,0xDEDDDDDD,0xDDDEDDDD,0xEDEDEDED,0xDEDDDEDE,0xDDEDEDED},
    {0x00000000,0x00000000,0x000000ED,0x0000ED55,0x0000D555,0x000ED554,0x000E5544,0x000E5544,0x00EDD554,0xDDDDDD55,0xDDDDDDDD,0xDDDDEDDD,0xDDDDDDDD,0xEDEDDDED,0xDDDEDEDE,0xEDEDEDED,0x455DDE00,0x55DDDDDD,0xDDDDDDDD,0xDEDDDDDD,0xDDDEDDDD,0xEDEDEDED,0xDEDDDEDE,0xDDEDEDED},
    {0x000000ED,0x0000EDD5,0x0000D555,0x000E5554,0x000D5544,0x000D5544,0x00ED5554,0x00DDD555,0xDDDDDD55,0xDDDDDDDD,0xDDDDDDDD,0xDDDDEDDD,0xDDDDDDDD,0xEDEDDDED,0xDDDEDEDE,0xEDEDEDED,0x55DDDDDD,0xDDDDDDDD,0xDDDDDDDD,0xDEDDDDDD,0xDDDEDDDD,0xEDEDEDED,0xDEDDDEDE,0xDDEDEDED},
    {0x00000000,0x00000000,0x0D40D400,0x00D50D40,0x000D0DD0,0x000000D0,0x00000000,0x0005D050,0x000EDD55,0x0000EDD5,0xDDDDDDDD,0xDDDDEDDD,0xDDDDDDDD,0xEDEDDDED,0xDDDEDEDE,0xEDEDEDED,0x55DDE000,0x5DDE0000,0xDDDDDDDD,0xDEDDDDDD,0xDDDEDDDD,0xEDEDEDED,0xDEDDDEDE,0xDDEDEDED},
};
/* Agua fervendo do Janken (updateWaterTilesB): tiles 69-71,
 * 4 quadros _DATA_17BD3_.. a cada $12 frames + superficie
 * 136/137 igual as fases de agua. Faltava: agua parada (m270). */
static const u32 boilingFrames[4][24] = {
    {0x00000000,0x00000000,0x00000000,0x00000000,0x00000000,0x00000000,0x00000CAA,0x0000CAA9,0x0000CA99,0x000CAA91,0xAAAAAAAA,0xAAAACAAA,0xAAAAAAAA,0xCACAAACA,0xAAACACAC,0xCACACACA,0x19AC0000,0x99AAC000,0xAAAAAAAA,0xACAAAAAA,0xAAACAAAA,0xCACACACA,0xACAAACAC,0xAACACACA},
    {0x00000000,0x00000000,0x000000CA,0x0000CA99,0x0000A999,0x000CA991,0x000C9911,0x000C9911,0x00CAA991,0xAAAAAA99,0xAAAAAAAA,0xAAAACAAA,0xAAAAAAAA,0xCACAAACA,0xAAACACAC,0xCACACACA,0x199AAC00,0x99AAAAAA,0xAAAAAAAA,0xACAAAAAA,0xAAACAAAA,0xCACACACA,0xACAAACAC,0xAACACACA},
    {0x000000CA,0x0000CAA9,0x0000A999,0x000C9991,0x000A9911,0x000A9911,0x00CA9991,0x00AAA999,0xAAAAAA99,0xAAAAAAAA,0xAAAAAAAA,0xAAAACAAA,0xAAAAAAAA,0xCACAAACA,0xAAACACAC,0xCACACACA,0x99AAAAAA,0xAAAAAAAA,0xAAAAAAAA,0xACAAAAAA,0xAAACAAAA,0xCACACACA,0xACAAACAC,0xAACACACA},
    {0x00000000,0x00A10A10,0x00A00A90,0x000000AA,0x00A100AA,0x000A9000,0x00000000,0x00009A09,0x0000CAA9,0x00000CAA,0xAAAAAAAA,0xAAAACAAA,0xAAAAAAAA,0xCACAAACA,0xAAACACAC,0xCACACACA,0x99AAC000,0x9AAC0000,0xAAAAAAAA,0xACAAAAAA,0xAAACAAAA,0xCACACACA,0xACAAACAC,0xAACACACA},
};
static u16 lavaTimer = 0, lavaIdx = 0, ilhaLavaIdx = 0; /* u16: u8 adjacentes = acesso ímpar */
static u16 aguaCorTimer = 0, aguaCorIdx = 0;

void levelAnimateTiles(void)
{
    static const u8 seq[6] = {0, 1, 2, 3, 2, 1};
    /* Pontinhos brancos da agua cintilando, ritmo LENTO do
     * original (m321, conferido no akmw): os tiles da
     * superficie (updateWaterTilesA/B) trocam a cada $12=18
     * frames, 6 quadros ping-pong 0,1,2,3,2,1 (timer abaixo,
     * v_levelTileUpdateTimer); e a cor 11 da paleta de fundo
     * (paletteUpdater_LABEL_1089_, fases 1/3/5/9/16/17) cicla
     * $FF $FD $FB $FD a cada 9 frames (timer $08). Faltava a
     * paleta: pontinhos parados na cor inicial. Convertido
     * p/ MD igual ao resto da paleta (extract.py). */
    if (lvl_atual == 1 || lvl_atual == 3 || lvl_atual == 5 ||
        lvl_atual == 9 || lvl_atual == 16 || lvl_atual == 17)
    {
        static const u16 aguaCores[4] = {0x0EEE, 0x0EE4, 0x0EAE, 0x0EE4};
        if (++aguaCorTimer >= 9)
        {
            aguaCorTimer = 0;
            /* m352: cor via fila DMA (VBlank); direto no meio do
             * frame dividia a cor dos pontinhos na tela. */
            { static u16 corAgua; corAgua = aguaCores[aguaCorIdx];
              PAL_setColors(11, &corAgua, 1, DMA_QUEUE); }
            if (++aguaCorIdx >= 4) aguaCorIdx = 0;
        }
    }
    if (lvl_atual != 1 && lvl_atual != 2 && lvl_atual != 3 && lvl_atual != 4 && lvl_atual != 5 && lvl_atual != 6 && lvl_atual != 7 && lvl_atual != 9 && lvl_atual != 10 && lvl_atual != 13 && lvl_atual != 15 && lvl_atual != 16 && lvl_atual != 17) return;
    if (++lavaTimer < 0x12) return;
    lavaTimer = 0;
    if (++lavaIdx >= 6) lavaIdx = 0; /* sem %: __modsi3 trava */
    if (lvl_atual == 4)
    {
        if (++ilhaLavaIdx >= 4) ilhaLavaIdx = 0;
        VDP_loadTileData(ilhaLavaFrames[ilhaLavaIdx], 79, 3, DMA_QUEUE);
    }
    else if (lvl_atual == 7)
    {
        if (++ilhaLavaIdx >= 4) ilhaLavaIdx = 0;
        VDP_loadTileData(kaveLavaFrames[ilhaLavaIdx], 90, 3, DMA_QUEUE);
    }
    else if (lvl_atual == 16)
    {
        if (++ilhaLavaIdx >= 4) ilhaLavaIdx = 0;
        VDP_loadTileData(boilingFrames[ilhaLavaIdx], 69, 3, DMA_QUEUE);
        VDP_loadTileData(waterFrames[seq[lavaIdx]], 136, 2, DMA_QUEUE);
    }
    else if (lvl_atual == 2 || lvl_atual == 6 || lvl_atual == 10 || lvl_atual == 13 || lvl_atual == 15)
        /* Fases 6, 10 e 13 (Swamp) tambem sao updateSwampTiles no original
         * (tileUpdatersPointers): areia movediaca/lava dos
         * buracos, tiles 70/71, mesmos quadros da fase 2. */
        VDP_loadTileData(lavaFrames[seq[lavaIdx]], 70, 2, DMA_QUEUE);
    else if (lvl_atual == 3)
        VDP_loadTileData(waterFramesFathom[seq[lavaIdx]], 136, 2, DMA_QUEUE);
    else
        VDP_loadTileData(waterFrames[seq[lavaIdx]], 136, 2, DMA_QUEUE);
}

void levelReset(void)
{
    probeTx = -999;
    brokenCount = 0;
    aguaJankenRows = 0; aguaJankenTimer = 0; aguaJankenAtiva = 0; aguaJankenSala = -1;
    dynCount = 0;
    levelDynGeneration++;
    dynRehash();
    memset(brokenBits, 0, sizeof(brokenBits));
    polvoVazio[0] = 0;
    polvoVazio[1] = 0;
    winCamTx = -1;
    winCamTy = -1;
}

void levelGetCamTile(s16 *camTx, s16 *camTy)
{
    *camTx = winCamTx;
    *camTy = winCamTy;
}

/* Entrada do nametable (tile + flips do atributo) de um tile do mapa. */
static u16 cellFor(s16 tx, s16 ty)
{
    u8 tile, attr;
    u16 idx;
    /* Caminho rapido (m377): fase comum, dentro do mapa, sem
     * tile dinamico/quebrado -- a coluna nova do scroll chama
     * cellFor 28x a cada 2 frames na moto e a cadeia de
     * checks por fase pesava no slowdown do jogo todo. */
    if (!dynCount && !brokenCount && tx >= 0 && tx < lvl_w &&
        ty >= 0 && ty < lvl_h &&
        lvl_atual != 1 && lvl_atual != 3 && lvl_atual != 5 &&
        lvl_atual != 9 && lvl_atual != 17)
    {
        idx = (u16)((u16)ty * (u16)lvl_w + (u16)tx);
        tile = lvl_tiles[idx];
        attr = lvl_attrs[idx];
        return TILE_ATTR_FULL((attr & 0x08) ? PAL1 : PAL0,
                              (attr & 0x10) ? 1 : 0,
                              (attr >> 2) & 1, (attr >> 1) & 1, tile);
    }
    /* Janela de 320px do MD x tela de 256px do SMS: onde a
     * camera mostra alem da borda direita do mapa (Cragg Lake
     * inteiro, fim das fases horizontais) ficava faixa azul
     * vazia. Completa repetindo as 2 ultimas colunas do mapa
     * original (penhasco/parede/ceu, conforme a linha) ate a
     * borda da tela; so desenho -- limite de gameplay continua
     * o do mapa, como no original (Henrique, 21/12: preencher
     * as partes vazias laterais no jogo todo). */
    /* Cragg Lake: lago/sala azul/trono sao telas separadas no
     * original (transicao pelo gatilho $4C e pela porta); aqui
     * empilhadas no mapa, mas uma nao vaza na janela da outra. */
    if (lvl_atual == 17)
    {
        if (craggEtapa == 0 && ty >= 48)
            return TILE_ATTR_FULL(PAL0, 0, 0, 0, (u8)(69 + (tx & 1) + 2 * (ty & 1)));
        if ((craggEtapa == 1 || craggEtapa == 3) && (ty < 48 || ty >= 72))
            return TILE_ATTR_FULL(PAL0, 0, 0, 0, 95);
        if (craggEtapa >= 2 && craggEtapa != 3 && ty < 72)
            return TILE_ATTR_FULL(PAL0, 0, 0, 0, 95);
    }
    if (tx >= lvl_w && ty >= 0 && ty < lvl_h)
    {
        u16 si = (u16)((u16)ty * (u16)lvl_w + (lvl_w - 2) + ((tx - lvl_w) & 1));
        u8 st = lvl_tiles[si], sa = lvl_attrs[si];
        return TILE_ATTR_FULL((sa & 0x08) ? PAL1 : PAL0,
                              (sa & 0x10) ? 1 : 0,
                              (sa >> 2) & 1, (sa >> 1) & 1, st);
    }
    /* Fase 1, descida (ty<216): gameplay so na 1a coluna de
     * telas (256px); as colunas ao lado no mapa sao vazias e a
     * janela de 320px mostrava faixa azul a direita. Completa
     * repetindo o penhasco da borda (colunas 30-31), igual ao
     * Cragg; a colisao espelha (levelAttrAt). Na agua (ty>=216)
     * o mapa continua de
     * verdade p/ a direita, sem completar. */
    if (lvl_atual == 1 && tx >= 32 && ty >= 0 && ty < 216)
    {
        u16 si = (u16)((u16)ty * (u16)lvl_w + 30 + ((tx - 32) & 1));
        u8 st = lvl_tiles[si], sa = lvl_attrs[si];
        return TILE_ATTR_FULL((sa & 0x08) ? PAL1 : PAL0,
                              (sa & 0x10) ? 1 : 0,
                              (sa >> 2) & 1, (sa >> 1) & 1, st);
    }
    if (tx < 0 || tx >= lvl_w || ty < 0 || ty >= lvl_h)
        return TILE_ATTR_FULL(PAL0, 0, 0, 0, 0);
    /* Fase 3: parte de cima (ty<24) e area secreta de baixo (ty>=24)
     * sao telas separadas no original; a secreta so aparece depois
     * de entrar pela boca do vaso. Na tela maior do MD, embaixo do
     * chao da parte de cima mostra terra/pedra (tiles 69-72, continuacao
     * do chao), nunca a area de baixo; acima da secreta, agua. */
    if (lvl_atual == 3 && !secretaAtiva && ty >= 24)
        return TILE_ATTR_FULL(PAL0, 0, 0, 0, (u8)(69 + (tx & 1) + 2 * (ty & 1)));
    if (lvl_atual == 3 && secretaAtiva && ty < 24)
        return TILE_ATTR_FULL(PAL0, 0, 0, 0,
                              (u8)(120 + (tx & 1) + 2 * (ty & 1)));
    /* Ceu acima da superficie: tile solido azul-escuro. O mapa tem
     * tile 0 (transparente) aqui e a agua do BG_B, que agora rola
     * com a camera p/ os pontos ficarem parados, vazava p/ cima
     * da superficie (faixa pontilhada no topo, m163). */
    if (lvl_atual == 3 && ty < 2)
        return TILE_ATTR_FULL(PAL1, 0, 0, 0, SURFACE_TILE);
    /* Fase 5: ceu azul-escuro acima da superficie (tile 0 do mapa
     * e transparente; sem isto o BG_B vazava). Tiles com pixels
     * transparentes (bolas/caixas) mostram o BG_B, pintado de
     * azul-escuro pelo loader. */
    if ((lvl_atual == 5 || lvl_atual == 9) && ty < 20 &&
        lvl_tiles[(u16)((u16)ty * (u16)lvl_w + (u16)tx)] == 0 && !isBroken(tx, ty))
        return TILE_ATTR_FULL(PAL1, 0, 0, 0, SURFACE_TILE);
    if (octopusPotTile(tx, ty, &tile, &attr))
        return TILE_ATTR_FULL((attr & 0x08) ? PAL1 : PAL0, 0,
                              (attr >> 2) & 1, (attr >> 1) & 1, tile);
    if (dynCount)
    {
        s16 di = dynFind(tx, ty);
        if (di >= 0)
        {
            u8 da = dynAttr[di];
            return TILE_ATTR_FULL((da & 0x08) ? PAL1 : PAL0,
                                  (da & 0x10) ? 1 : 0,
                                  (da >> 2) & 1, (da >> 1) & 1, dynTile[di]);
        }
    }
    if (brokenCount && isBroken(tx, ty))
        return levelBackgroundCell(tx, ty);
    idx = (u16)((u16)ty * (u16)lvl_w + (u16)tx);
    tile = lvl_tiles[idx];
    attr = lvl_attrs[idx];
    /* Bit 3 do atributo SMS escolhe a paleta de sprites (tiles do
     * polvo na fase 3); sem ele o polvo saia verde/azul escuro.
     * Bit 4 e a prioridade do SMS sobre sprites: a cabeca do polvo
     * (attr $98) fica na frente dos nodulos do tentaculo; sem ele o
     * gomo junto a cabeca desenhava por cima dela. */
    return TILE_ATTR_FULL((attr & 0x08) ? PAL1 : PAL0,
                          /* prioridade SMS (attr bit 4): grama e
                           * pisos $90 na frente; tijolo $80 do
                           * castelo NAO, senao o punho do Alex
                           * socando a parede fica atras dele
                           * (Henrique, 23/12; original $80). */
                          (attr & 0x10) ? 1 : 0,
                          (attr >> 2) & 1, (attr >> 1) & 1, tile);
}

/* Onigiri e sprite (goalSpriteUpdate), nao BG: no BG ele cortava
 * na borda da janela e sobrava quadrado preto. */
static void stampGoal(s16 camTx, s16 camTy, u8 goalVisible)
{
    (void)camTx; (void)camTy; (void)goalVisible;
}

/* Limpa as linhas do plano fora da janela (acima dela na tela):
 * sem isto, ao andar na horizontal com camTy parado, as colunas
 * novas herdavam cenario velho do anel (caixas/grama vazando no
 * ceu no topo direito da fase da agua). A limpeza antiga so
 * rodava quando a camera mudava de linha (dy). */
static void levelClearOutsideRows(s16 camTx, s16 camTy, s16 firstCol, s16 count)
{
    s16 k, fora;
    /* Castelo (11/16): janela de 28 linhas preenche a tela,
     * linhas fora dela nao aparecem e a faixa nova as
     * sobrescreve ao rolar; limpar era DMA a toa (m273). */
    if (win_off_y == 0) return;
    static u16 limpa[WIN_W];
    /* Coluna nova do scroll (count==1, m377): as 4 linhas fora
     * da janela vao num DMA so (1x4), nao 4 DMAs de 1 palavra
     * -- a fila de DMA no VBlank pesava no slowdown. */
    if (count == 1 && lvl_atual != 8 && lvl_atual != 7)
    {
        static u16 col4[4];
        s16 fy0 = (camTy - 4 + win_vram_y) & 31;
        s16 fx = (camTx + firstCol) & 63;
        u16 cell = levelBackgroundCell(camTx + firstCol, camTy - 1);
        col4[0] = col4[1] = col4[2] = col4[3] = cell;
        if (fy0 <= 28)
            VDP_setTileMapDataRect(BG_A, col4, fx, fy0, 1, 4, 1, DMA_QUEUE_COPY);
        else
        {
            VDP_setTileMapDataRect(BG_A, col4, fx, fy0, 1, 32 - fy0, 1, DMA_QUEUE_COPY);
            VDP_setTileMapDataRect(BG_A, col4 + (32 - fy0), fx, 0, 1, fy0 - 28, 1, DMA_QUEUE_COPY);
        }
        return;
    }
    for (k = 0; k < count; k++)
        limpa[k] = levelBackgroundCell(camTx + firstCol + k, camTy - 1);
    for (fora = 1; fora <= 32 - WIN_H; fora++)
    {
        /* Blakwoods/Mt. Kave: faixa superior (32px acima do
         * mapa de 192px) nao fica vazia: continua a copa/
         * folhas (na Blakwoods, a esquerda, o ceu azul da
         * loja). So desenho da janela 320x224 do Mega,
         * pedido do Henrique (Mt. Kave, 24/12).
         * Mt. Kave: repetir as linhas 0-3 deslocava a
         * diagonal das folhas sobre o ceu azul do inicio/
         * final da fase (cuidado pedido pelo Henrique);
         * alternar so as linhas 0/1 mantem cada coluna:
         * ceu continua azul, folha continua folha. */
        if (lvl_atual == 7 && fora <= 4)
            for (k = 0; k < count; k++)
                limpa[k] = cellFor(camTx + firstCol + k, (fora & 1) ? 1 : 0);
        else if (lvl_atual == 8 && fora <= 4)
            for (k = 0; k < count; k++)
                limpa[k] = cellFor(camTx + firstCol + k, 4 - fora);
        s16 fy = (camTy - fora + win_vram_y) & 31;
        /* Redesenho completo (batalha/mapa/loja): escrita direta
         * na CPU, nao DMA enfileirado. Com a fila cheia (sprites
         * da danca do janken + onda/po ativos), o flush ignorava
         * as transferencias acima da capacidade e as linhas fora
         * da janela ficavam com cenario velho do anel -- topo da
         * batalha corrompido com pedra/terra em vermelho (relato
         * do Henrique, 23/12, Eternal 2 de moto+bracelete+po).
         * A faixa nova do scroll (count==1, acima) continua na
         * fila por desempenho. */
        for (k = 0; k < count; k++)
            VDP_setTileMapXY(BG_A, limpa[k],
                             (u16)((camTx + firstCol + k) & 63), (u16)fy);
    }
}

void levelDrawWindow(s16 camTx, s16 camTy, u8 goalVisible)
{
    s16 dx, dy;
    s16 tx, ty;
    u16 *p = winBuf;

    if (camTx < 0) camTx = 0;
    if (camTx > lvl_w - 32) camTx = lvl_w - 32;
    if (camTy < 0) camTy = 0;
    if (camTy > lvl_h - 26) camTy = (lvl_atual == 11) ? lvl_h - 28 : (lvl_h > 26) ? lvl_h - 26 : 0;
    cellCamTy = camTy;

    for (dy = 0; dy < WIN_H; dy++)
    {
        ty = camTy + dy;
        for (dx = 0; dx < WIN_W; dx++)
        {
            tx = camTx + dx;
            *p++ = cellFor(tx, ty);
        }
    }

    stampGoal(camTx, camTy, goalVisible);

    for (dy = 0; dy < WIN_H; dy++)
        for (dx = 0; dx < WIN_W; dx++)
            VDP_setTileMapXY(BG_A, winBuf[dy * WIN_W + dx],
                             (u16)((camTx + dx) & 63),
                             (u16)((camTy + dy + win_vram_y) & 31));
    levelClearOutsideRows(camTx, camTy, 0, WIN_W);
    winCamTx = camTx;
    winCamTy = camTy;
}

/* Atualização incremental da janela quando a câmera anda 1 tile.
 * O redesenho completo custa ~50 ms (~3 frames: medido 14,9 fps com
 * redesenho forçado a cada frame) e fazia o jogo rodar a ~24 fps na
 * descida, com travadas. Aqui o winBuf é deslocado em RAM e só a faixa
 * nova (1 coluna e/ou 1 linha) é lida do mapa: ~3 ms. Saltos maiores
 * (teleporte/respawn) caem no redesenho completo. */
void levelScrollWindow(s16 camTx, s16 camTy, u8 goalVisible)
{
    s16 dx, dy, i, r, c;

    if (camTx < 0) camTx = 0;
    if (camTx > lvl_w - 32) camTx = lvl_w - 32;
    if (camTy < 0) camTy = 0;
    if (camTy > lvl_h - 26) camTy = (lvl_atual == 11) ? lvl_h - 28 : (lvl_h > 26) ? lvl_h - 26 : 0;
    cellCamTy = camTy;

    if (winCamTx < 0)
    {
        levelDrawWindow(camTx, camTy, goalVisible);
        return;
    }

    dx = camTx - winCamTx;
    dy = camTy - winCamTy;
    if (dx == 0 && dy == 0) return;
    if (dx < -1 || dx > 1 || dy < -1 || dy > 1)
    {
        levelDrawWindow(camTx, camTy, goalVisible);
        return;
    }

    /* Sem deslocar a janela em RAM: so a faixa nova e lida do mapa. */
    if (dy == 1)
        for (c = 0; c < WIN_W; c++)
            winBuf[(WIN_H - 1) * WIN_W + c] = cellFor(camTx + c, camTy + WIN_H - 1);
    else if (dy == -1)
        for (c = 0; c < WIN_W; c++)
            winBuf[c] = cellFor(camTx + c, camTy);
    if (dx == 1)
        for (r = 0; r < WIN_H; r++)
            winBuf[r * WIN_W + WIN_W - 1] = cellFor(camTx + WIN_W - 1, camTy + r);
    else if (dx == -1)
        for (r = 0; r < WIN_H; r++)
            winBuf[r * WIN_W] = cellFor(camTx, camTy + r);

    /* O objetivo pode entrar na janela pela faixa nova. */
    stampGoal(camTx, camTy, goalVisible);

    /* Anel: faixa nova em um DMA so (coluna ou linha), com quebra no giro. */
    if (dx == 1 || dx == -1)
    {
        static u16 col[WIN_H];
        s16 cc = (dx == 1) ? WIN_W - 1 : 0;
        s16 vx = (camTx + cc) & 63;
        s16 vy = (camTy + win_vram_y) & 31;
        s16 n1 = 32 - vy;
        if (n1 > WIN_H) n1 = WIN_H;
        for (r = 0; r < WIN_H; r++) col[r] = winBuf[r * WIN_W + cc];
        VDP_setTileMapDataRect(BG_A, col, vx, vy, 1, n1, 1, DMA_QUEUE_COPY);
        if (n1 < WIN_H)
            VDP_setTileMapDataRect(BG_A, col + n1, vx, 0, 1, WIN_H - n1, 1, DMA_QUEUE_COPY);
        /* Coluna nova tambem nas linhas fora da janela (topo). */
        levelClearOutsideRows(camTx, camTy, cc, 1);
    }
    if (dy == 1 || dy == -1)
    {
        s16 rr = (dy == 1) ? WIN_H - 1 : 0;
        s16 vx = camTx & 63;
        s16 vy = (camTy + rr + win_vram_y) & 31;
        s16 n1 = 64 - vx;
        if (n1 > WIN_W) n1 = WIN_W;
        VDP_setTileMapDataRect(BG_A, winBuf + rr * WIN_W, vx, vy, n1, 1, WIN_W, DMA_QUEUE_COPY);
        if (n1 < WIN_W)
            VDP_setTileMapDataRect(BG_A, winBuf + rr * WIN_W + n1, 0, vy, WIN_W - n1, 1, WIN_W, DMA_QUEUE_COPY);
        /* limpa as linhas fora da janela (ceu) p/ nao sobrar cenario velho */
        levelClearOutsideRows(camTx, camTy, 0, WIN_W);
    }
    /* Linha nova ja foi por DMA acima; redesenhar celula a
     * celula de novo (41 escritas) deixava o jogo lento. */
    winCamTx = camTx;
    winCamTy = camTy;
}
