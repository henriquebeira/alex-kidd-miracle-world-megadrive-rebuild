#include "level.h"

#define MAX_BROKEN 256

static s16 brokenX[MAX_BROKEN];
static s16 brokenY[MAX_BROKEN];
static u16 brokenCount = 0;
static s16 winCamTx = -1;
static s16 winCamTy = -1;

u8 lvl_atual = 1;
s16 lvl_w = LEVEL1_W, lvl_h = LEVEL1_H;
s16 lvl_spawn_x = LEVEL1_SPAWN_X, lvl_spawn_y = LEVEL1_SPAWN_Y;
s16 lvl_goal_x = 736, lvl_goal_y = 1776;
s16 win_vram_y = 0;
s16 win_off_y = 0;
static const u8 *lvl_tiles = level1_tiles;
static const u8 *lvl_attrs = level1_attrs;

static u16 lineBuf[WIN_W];
static u16 colBuf[WIN_H];

static inline s16 currentWinH(void)
{
    return (lvl_h < WIN_H) ? lvl_h : WIN_H;
}

void levelSet(u8 fase)
{
    lvl_atual = fase;
    if (fase == 2)
    {
        lvl_w = LEVEL2_W; lvl_h = LEVEL2_H;
        lvl_spawn_x = LEVEL2_SPAWN_X; lvl_spawn_y = LEVEL2_SPAWN_Y;
        lvl_goal_x = 4528; lvl_goal_y = 128;
        win_vram_y = 4; win_off_y = 32;
        lvl_tiles = level2_tiles; lvl_attrs = level2_attrs;
    }
    else
    {
        lvl_w = LEVEL1_W; lvl_h = LEVEL1_H;
        lvl_spawn_x = LEVEL1_SPAWN_X; lvl_spawn_y = LEVEL1_SPAWN_Y;
        lvl_goal_x = 736; lvl_goal_y = 1776;
        win_vram_y = 0; win_off_y = 0;
        lvl_tiles = level1_tiles; lvl_attrs = level1_attrs;
    }
    levelReset();
}

static u8 isBroken(s16 tx, s16 ty)
{
    u16 i;
    for (i = 0; i < brokenCount; i++)
    {
        if (brokenX[i] == tx && brokenY[i] == ty) return 1;
    }
    return 0;
}

static u8 levelBackgroundTile(s16 tx, s16 ty)
{
    if (lvl_atual == 2)
        return 0;
    if (ty >= 216)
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
    if (lvl_atual != 1) return 0;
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
    s16 winH = currentWinH();
    if (tx < 0 || tx >= lvl_w || ty < 0 || ty >= lvl_h) return;
    if (isBroken(tx, ty)) return;
    if (brokenCount < MAX_BROKEN)
    {
        brokenX[brokenCount] = tx;
        brokenY[brokenCount] = ty;
        brokenCount++;
    }
    if (winCamTx >= 0 && tx >= winCamTx && tx < winCamTx + WIN_W &&
        ty >= winCamTy && ty < winCamTy + winH)
    {
        u16 cell = TILE_ATTR_FULL(PAL0, 0, 0, 0, levelBackgroundTile(tx, ty));
        VDP_setTileMapXY(BG_A, cell, (u16)(tx & 63), (u16)((ty + win_vram_y) & 31));
    }
}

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

static inline u16 cellForGoalAware(s16 tx, s16 ty, u8 goalVisible)
{
    if (goalVisible && lvl_atual == 1)
    {
        s16 gx = lvl_goal_x >> 3;
        s16 gy = lvl_goal_y >> 3;
        if ((tx == gx || tx == gx + 1) && (ty == gy || ty == gy + 1))
        {
            u16 off = (u16)(((ty - gy) << 1) + (tx - gx));
            return TILE_ATTR_FULL(PAL1, 0, 0, 0, GOAL_TILE_BASE + off);
        }
    }
    u8 tile = levelTileAt(tx, ty);
    u8 attr = levelAttrAt(tx, ty);
    return TILE_ATTR_FULL(PAL0, 0, (attr >> 2) & 1, (attr >> 1) & 1, tile);
}

static void drawRowRing(s16 camTx, s16 ty, u8 goalVisible)
{
    s16 dx;
    u16 vy = (u16)((ty + win_vram_y) & 31);
    u16 vx0 = (u16)(camTx & 63);

    for (dx = 0; dx < WIN_W; dx++)
        lineBuf[dx] = cellForGoalAware(camTx + dx, ty, goalVisible);

    if (vx0 + WIN_W <= 64)
    {
        VDP_setTileMapDataRect(BG_A, lineBuf, vx0, vy, WIN_W, 1, WIN_W, CPU);
    }
    else
    {
        u16 part1 = 64 - vx0;
        u16 part2 = WIN_W - part1;
        VDP_setTileMapDataRect(BG_A, lineBuf, vx0, vy, part1, 1, WIN_W, CPU);
        VDP_setTileMapDataRect(BG_A, &lineBuf[part1], 0, vy, part2, 1, WIN_W, CPU);
    }
}

static void drawColRing(s16 tx, s16 camTy, u8 goalVisible)
{
    s16 dy;
    s16 winH = currentWinH();
    u16 vx = (u16)(tx & 63);
    u16 vy0 = (u16)((camTy + win_vram_y) & 31);

    for (dy = 0; dy < winH; dy++)
        colBuf[dy] = cellForGoalAware(tx, camTy + dy, goalVisible);

    if (vy0 + winH <= 32)
    {
        VDP_setTileMapDataRect(BG_A, colBuf, vx, vy0, 1, (u16)winH, 1, CPU);
    }
    else
    {
        u16 part1 = 32 - vy0;
        u16 part2 = (u16)winH - part1;
        VDP_setTileMapDataRect(BG_A, colBuf, vx, vy0, 1, part1, 1, CPU);
        VDP_setTileMapDataRect(BG_A, &colBuf[part1], vx, 0, 1, part2, 1, CPU);
    }
}

void levelDrawWindow(s16 camTx, s16 camTy, u8 goalVisible)
{
    s16 dy;
    s16 winH = currentWinH();

    if (camTx < 0) camTx = 0;
    if (camTx > lvl_w - 40) camTx = lvl_w - 40;
    if (camTy < 0) camTy = 0;
    if (camTy > lvl_h - 28) camTy = (lvl_h > 28) ? lvl_h - 28 : 0;

    for (dy = 0; dy < winH; dy++)
        drawRowRing(camTx, camTy + dy, goalVisible);

    winCamTx = camTx;
    winCamTy = camTy;
}

void levelScrollWindow(s16 camTx, s16 camTy, u8 goalVisible)
{
    s16 dx, dy;
    s16 winH = currentWinH();

    if (camTx < 0) camTx = 0;
    if (camTx > lvl_w - 40) camTx = lvl_w - 40;
    if (camTy < 0) camTy = 0;
    if (camTy > lvl_h - 28) camTy = (lvl_h > 28) ? lvl_h - 28 : 0;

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

    if (dy == 1)
        drawRowRing(camTx, camTy + winH - 1, goalVisible);
    else if (dy == -1)
        drawRowRing(camTx, camTy, goalVisible);

    if (dx == 1)
        drawColRing(camTx + WIN_W - 1, camTy, goalVisible);
    else if (dx == -1)
        drawColRing(camTx, camTy, goalVisible);

    winCamTx = camTx;
    winCamTy = camTy;
}
