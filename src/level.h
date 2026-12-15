#ifndef LEVEL_H
#define LEVEL_H

#include <genesis.h>
#include "level1_data.h"
#include "level2_data.h"

#define WIN_W 41
#define WIN_H 29

extern u8 lvl_atual;            /* 1 ou 2 */
extern s16 lvl_w, lvl_h;        /* dimensões em tiles */
extern s16 lvl_spawn_x, lvl_spawn_y;
extern s16 lvl_goal_x, lvl_goal_y;
extern s16 win_vram_y;          /* linha da janela no nametable */
extern s16 win_off_y;           /* win_vram_y * 8 */
#define WIN_OFF_Y win_off_y
#define LEVEL_W_PX (lvl_w * 8)
#define LEVEL_H_PX (lvl_h * 8)
#define CAM_MAX_X ((lvl_w - 40) * 8)
#define CAM_MAX_Y ((lvl_h > 28) ? (lvl_h - 28) * 8 : 0)

#define SHAFT_RIGHT_X 256
#define WATER_LINE_Y (216 * 8)

/* Tiles de água (metatile 33): 120..123. */
#define WATER_TILE_MIN 120
#define WATER_TILE_MAX 123

/* Objetivo (onigiri da fase 1, 4 tiles 2x2 no plano A). */
#define GOAL_TILE_BASE 250

void levelSet(u8 fase);
u8 levelTileAt(s16 tx, s16 ty);
u8 levelAttrAt(s16 tx, s16 ty);
u8 levelSolidAtPx(s32 px, s32 py);
u8 levelWaterAtPx(s32 px, s32 py);
u8 levelBreakableAtPx(s32 px, s32 py);
u8 levelBreakableAt(s16 tx, s16 ty);
void levelBreakTileAtPx(s32 px, s32 py);
void levelBreakTile(s16 tx, s16 ty);
void levelBreakMetatile(s16 tx, s16 ty);
void levelReset(void);
void levelDrawWindow(s16 camTx, s16 camTy, u8 goalVisible);
void levelScrollWindow(s16 camTx, s16 camTy, u8 goalVisible);
void levelGetCamTile(s16 *camTx, s16 *camTy);

#endif
