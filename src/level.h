#ifndef LEVEL_H
#define LEVEL_H

#include <genesis.h>
#include "level1_data.h"

/* Mapa da fase 1: 96x240 tiles (768x1920 px).
 * Viewport do jogo: 40x26 tiles (HUD de 1 linha no topo, no plano B,
 * que não rola; o nível rola no plano A). A janela do nível fica nas
 * linhas 2..28 do nametable do plano A e tem 41x27 tiles (1 a mais em
 * cada eixo para cobrir o scroll sub-tile). */
#define WIN_W 41
#define WIN_H 27
#define WIN_VRAM_Y 2
#define LEVEL_W_PX (LEVEL1_W * 8)
#define LEVEL_H_PX (LEVEL1_H * 8)
#define CAM_MAX_X ((LEVEL1_W - 40) * 8)
#define CAM_MAX_Y ((LEVEL1_H - 26) * 8)

/* Objetivo (onigiri): tela S11 (224,48) -> mapa (736,1776). */
#define GOAL_X 736
#define GOAL_Y 1776
#define GOAL_TILE_BASE 250

/* Tiles de água (metatile 33): 120..123. */
#define WATER_TILE_MIN 120
#define WATER_TILE_MAX 123

u8 levelTileAt(s16 tx, s16 ty);
u8 levelAttrAt(s16 tx, s16 ty);
u8 levelSolidAtPx(s32 px, s32 py);
u8 levelWaterAtPx(s32 px, s32 py);
u8 levelBreakableAtPx(s32 px, s32 py);
void levelBreakTileAtPx(s32 px, s32 py);
void levelReset(void);
void levelDrawWindow(s16 camTx, s16 camTy, u8 goalVisible);
void levelGetCamTile(s16 *camTx, s16 *camTy);

#endif
