/* Nível — acesso aos dados da fase atual e streaming do plano A.
 * O mapa (tiles/attrs em ROM); blocos quebrados são guardados
 * numa lista pequena em RAM (máx. 64). A janela visível (40x26 tiles) é
 * redesenhada no nametable do plano A (linhas 2..27) quando a câmera muda
 * de tile; o scroll sub-tile é feito pelos registradores de scroll. */
#include "level.h"

#define MAX_BROKEN 256

static s16 brokenX[MAX_BROKEN];
static s16 brokenY[MAX_BROKEN];
static u16 brokenCount = 0;
static s16 winCamTx = -1;
static s16 winCamTy = -1;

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
    lvl_atual = fase;
    if (fase == 2)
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

static u16 winBuf[WIN_W * WIN_H];

static u8 isBroken(s16 tx, s16 ty)
{
    u16 i;
    for (i = 0; i < brokenCount; i++)
    {
        if (brokenX[i] == tx && brokenY[i] == ty) return 1;
    }
    return 0;
}

/* Tile de fundo que substitui um bloco quebrado (original:
 * requestNametableChangeBackground troca o metatile pelo de fundo —
 * backgroundMetatile 32 = tiles [53,54,55,56] no céu, waterMetatile 33
 * = tiles [120,121,122,123] na água). O tile dentro do metatile é
 * (tx&1) + 2*(ty&1). */
static u8 levelBackgroundTile(s16 tx, s16 ty)
{
    if (lvl_atual == 2)
        return 0; /* céu (tile 0 = cor de fundo) */
    if (ty >= 216) /* área de água da fase 1 */
        return (u8)(120 + (tx & 1) + 2 * (ty & 1));
    return (u8)(53 + (tx & 1) + 2 * (ty & 1));
}

u8 levelTileAt(s16 tx, s16 ty)
{
    if (tx < 0 || tx >= lvl_w || ty < 0 || ty >= lvl_h) return 0;
    if (isBroken(tx, ty)) return levelBackgroundTile(tx, ty);
    return lvl_tiles[ty * lvl_w + tx];
}

u8 levelAttrAt(s16 tx, s16 ty)
{
    if (tx < 0 || tx >= lvl_w || ty < 0 || ty >= lvl_h) return 0x80;
    if (isBroken(tx, ty)) return 0;
    return lvl_attrs[ty * lvl_w + tx];
}

u8 levelSolidAtPx(s32 px, s32 py)
{
    s16 tx = (s16)(px >> 3);
    s16 ty = (s16)(py >> 3);
    return (levelAttrAt(tx, ty) & 0x80) != 0;
}

u8 levelWaterAtPx(s32 px, s32 py)
{
    s16 tx;
    if (lvl_atual != 1) return 0; /* fase 2 nao tem natacao */
    tx = (s16)(px >> 3);
    s16 ty = (s16)(py >> 3);
    u8 t = levelTileAt(tx, ty);
    return (t >= WATER_TILE_MIN) && (t <= WATER_TILE_MAX);
}

u8 levelBreakableAtPx(s32 px, s32 py)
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

void levelBreakTileAtPx(s32 px, s32 py)
{
    s16 tx = (s16)(px >> 3);
    s16 ty = (s16)(py >> 3);
    levelBreakTile(tx, ty);
}

void levelBreakTile(s16 tx, s16 ty)
{
    if (tx < 0 || tx >= lvl_w || ty < 0 || ty >= lvl_h) return;
    if (isBroken(tx, ty)) return;
    if (brokenCount < MAX_BROKEN)
    {
        brokenX[brokenCount] = tx;
        brokenY[brokenCount] = ty;
        brokenCount++;
    }
    /* Atualiza a célula no nametable se ela estiver visível: escreve o
     * tile de fundo do cenário (céu ou água), não o tile 0 — o tile 0 é
     * azul escuro e deixava um retângulo azul onde o bloco foi quebrado. */
    if (winCamTx >= 0 && tx >= winCamTx && tx < winCamTx + WIN_W &&
        ty >= winCamTy && ty < winCamTy + WIN_H)
    {
        u16 cell = TILE_ATTR_FULL(PAL0, 0, 0, 0, levelBackgroundTile(tx, ty));
        winBuf[(ty - winCamTy) * WIN_W + (tx - winCamTx)] = cell;
        VDP_setTileMapXY(BG_A, cell,
                         (u16)(tx - winCamTx), (u16)(ty - winCamTy + win_vram_y));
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

void levelReset(void)
{
    brokenCount = 0;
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
    u8 tile = levelTileAt(tx, ty);
    u8 attr = levelAttrAt(tx, ty);
    return TILE_ATTR_FULL(PAL0, 0, (attr >> 2) & 1, (attr >> 1) & 1, tile);
}

/* Desenha o objetivo (onigiri, 4 tiles 2x2) no winBuf, se visível na janela. */
static void stampGoal(s16 camTx, s16 camTy, u8 goalVisible)
{
    if (goalVisible && lvl_atual == 1)
    {
        s16 gx = lvl_goal_x / 8 - camTx;
        s16 gy = lvl_goal_y / 8 - camTy;
        if (gx >= 0 && gx < WIN_W - 1 && gy >= 0 && gy < WIN_H - 1)
        {
            winBuf[gy * WIN_W + gx] = TILE_ATTR_FULL(PAL1, 0, 0, 0, GOAL_TILE_BASE + 0);
            winBuf[gy * WIN_W + gx + 1] = TILE_ATTR_FULL(PAL1, 0, 0, 0, GOAL_TILE_BASE + 1);
            winBuf[(gy + 1) * WIN_W + gx] = TILE_ATTR_FULL(PAL1, 0, 0, 0, GOAL_TILE_BASE + 2);
            winBuf[(gy + 1) * WIN_W + gx + 1] = TILE_ATTR_FULL(PAL1, 0, 0, 0, GOAL_TILE_BASE + 3);
        }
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
    if (camTy > lvl_h - 26) camTy = (lvl_h > 26) ? lvl_h - 26 : 0;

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

    VDP_setTileMapDataRect(BG_A, winBuf, 0, win_vram_y, WIN_W, WIN_H, WIN_W, CPU);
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
    if (camTy > lvl_h - 26) camTy = (lvl_h > 26) ? lvl_h - 26 : 0;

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

    /* Deslocamento vertical: o conteúdo sobe/desce 1 linha em RAM. */
    if (dy == 1)
    {
        for (i = 0; i < (WIN_H - 1) * WIN_W; i++)
            winBuf[i] = winBuf[i + WIN_W];
        for (c = 0; c < WIN_W; c++)
            winBuf[(WIN_H - 1) * WIN_W + c] = cellFor(winCamTx + c, camTy + WIN_H - 1);
    }
    else if (dy == -1)
    {
        for (i = WIN_H * WIN_W - 1; i >= WIN_W; i--)
            winBuf[i] = winBuf[i - WIN_W];
        for (c = 0; c < WIN_W; c++)
            winBuf[c] = cellFor(winCamTx + c, camTy);
    }

    /* Deslocamento horizontal: o conteúdo vai 1 coluna para o lado. */
    if (dx == 1)
    {
        for (r = 0; r < WIN_H; r++)
        {
            for (c = 0; c < WIN_W - 1; c++)
                winBuf[r * WIN_W + c] = winBuf[r * WIN_W + c + 1];
            winBuf[r * WIN_W + WIN_W - 1] = cellFor(camTx + WIN_W - 1, camTy + r);
        }
    }
    else if (dx == -1)
    {
        for (r = 0; r < WIN_H; r++)
        {
            for (c = WIN_W - 1; c >= 1; c--)
                winBuf[r * WIN_W + c] = winBuf[r * WIN_W + c - 1];
            winBuf[r * WIN_W] = cellFor(camTx, camTy + r);
        }
    }

    /* O objetivo pode entrar na janela pela faixa nova. */
    stampGoal(camTx, camTy, goalVisible);

    VDP_setTileMapDataRect(BG_A, winBuf, 0, win_vram_y, WIN_W, WIN_H, WIN_W, CPU);
    winCamTx = camTx;
    winCamTy = camTy;
}
