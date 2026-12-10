/* Nível — acesso aos dados da fase 1 e streaming do plano A.
 * O mapa (level1_tiles/attrs) fica em ROM; blocos quebrados são guardados
 * numa lista pequena em RAM (máx. 64). A janela visível (40x26 tiles) é
 * redesenhada no nametable do plano A (linhas 2..27) quando a câmera muda
 * de tile; o scroll sub-tile é feito pelos registradores de scroll. */
#include "level.h"

#define MAX_BROKEN 64

static s16 brokenX[MAX_BROKEN];
static s16 brokenY[MAX_BROKEN];
static u16 brokenCount = 0;
static s16 winCamTx = -1;
static s16 winCamTy = -1;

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

u8 levelTileAt(s16 tx, s16 ty)
{
    if (tx < 0 || tx >= LEVEL1_W || ty < 0 || ty >= LEVEL1_H) return 0;
    if (isBroken(tx, ty)) return 0;
    return level1_tiles[ty * LEVEL1_W + tx];
}

u8 levelAttrAt(s16 tx, s16 ty)
{
    if (tx < 0 || tx >= LEVEL1_W || ty < 0 || ty >= LEVEL1_H) return 0x80;
    if (isBroken(tx, ty)) return 0;
    return level1_attrs[ty * LEVEL1_W + tx];
}

u8 levelSolidAtPx(s32 px, s32 py)
{
    s16 tx = (s16)(px >> 3);
    s16 ty = (s16)(py >> 3);
    return (levelAttrAt(tx, ty) & 0x80) != 0;
}

u8 levelWaterAtPx(s32 px, s32 py)
{
    s16 tx = (s16)(px >> 3);
    s16 ty = (s16)(py >> 3);
    u8 t = levelTileAt(tx, ty);
    return (t >= WATER_TILE_MIN) && (t <= WATER_TILE_MAX);
}

u8 levelBreakableAtPx(s32 px, s32 py)
{
    s16 tx = (s16)(px >> 3);
    s16 ty = (s16)(py >> 3);
    return (levelAttrAt(tx, ty) & 0x40) != 0;
}

void levelBreakTileAtPx(s32 px, s32 py)
{
    s16 tx = (s16)(px >> 3);
    s16 ty = (s16)(py >> 3);
    if (tx < 0 || tx >= LEVEL1_W || ty < 0 || ty >= LEVEL1_H) return;
    if (isBroken(tx, ty)) return;
    if (brokenCount < MAX_BROKEN)
    {
        brokenX[brokenCount] = tx;
        brokenY[brokenCount] = ty;
        brokenCount++;
    }
    /* Atualiza a célula no nametable se ela estiver visível. */
    if (winCamTx >= 0 && tx >= winCamTx && tx < winCamTx + WIN_W &&
        ty >= winCamTy && ty < winCamTy + WIN_H)
    {
        VDP_setTileMapXY(BG_A, TILE_ATTR_FULL(PAL0, 0, 0, 0, 0),
                         (u16)(tx - winCamTx), (u16)(ty - winCamTy + WIN_VRAM_Y));
    }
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

void levelDrawWindow(s16 camTx, s16 camTy, u8 goalVisible)
{
    s16 dx, dy;
    s16 tx, ty;
    u8 tile, attr;
    u16 *p = winBuf;

    if (camTx < 0) camTx = 0;
    if (camTx > LEVEL1_W - 40) camTx = LEVEL1_W - 40;
    if (camTy < 0) camTy = 0;
    if (camTy > LEVEL1_H - 26) camTy = LEVEL1_H - 26;

    for (dy = 0; dy < WIN_H; dy++)
    {
        ty = camTy + dy;
        for (dx = 0; dx < WIN_W; dx++)
        {
            tx = camTx + dx;
            tile = levelTileAt(tx, ty);
            attr = levelAttrAt(tx, ty);
            *p++ = TILE_ATTR_FULL(PAL0, 0, (attr >> 2) & 1, (attr >> 1) & 1, tile);
        }
    }

    /* Objetivo (onigiri): 4 tiles 2x2 na posição (92,222)-(93,223), PAL1. */
    if (goalVisible)
    {
        s16 gx = GOAL_X / 8 - camTx;
        s16 gy = GOAL_Y / 8 - camTy;
        if (gx >= 0 && gx < WIN_W - 1 && gy >= 0 && gy < WIN_H - 1)
        {
            winBuf[gy * WIN_W + gx] = TILE_ATTR_FULL(PAL1, 0, 0, 0, GOAL_TILE_BASE + 0);
            winBuf[gy * WIN_W + gx + 1] = TILE_ATTR_FULL(PAL1, 0, 0, 0, GOAL_TILE_BASE + 1);
            winBuf[(gy + 1) * WIN_W + gx] = TILE_ATTR_FULL(PAL1, 0, 0, 0, GOAL_TILE_BASE + 2);
            winBuf[(gy + 1) * WIN_W + gx + 1] = TILE_ATTR_FULL(PAL1, 0, 0, 0, GOAL_TILE_BASE + 3);
        }
    }

    VDP_setTileMapDataRect(BG_A, winBuf, 0, WIN_VRAM_Y, WIN_W, WIN_H, WIN_W, DMA);
    winCamTx = camTx;
    winCamTy = camTy;
}
