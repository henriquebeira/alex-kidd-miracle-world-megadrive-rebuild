#ifndef LEVEL_H
#define LEVEL_H

#include <genesis.h>
#include "level1_data.h"
#include "level2_data.h"
#include "level3_data.h"
#include "level4_data.h"
#include "level5_data.h"
#include "level6_data.h"
#include "level7_data.h"
#include "level8_data.h"
#include "level9_data.h"
#include "level10_data.h"
#include "level11_data.h"
#include "level12_data.h"
#include "level13_data.h"
#include "level14_data.h"
#include "level15_data.h"
#include "level16_data.h"
#include "level17_data.h"

/* Nível atual (fase 1 ou 2). A janela do nível fica nas linhas
 * win_vram_y..win_vram_y+26 do nametable do plano A e tem 41x27 tiles
 * (1 a mais em cada eixo para cobrir o scroll sub-tile). O HUD ocupa
 * as linhas 0-1 (plano B, não rola).
 * ATENÇÃO: a janela começa abaixo do topo do nametable, então os tiles
 * do nível aparecem win_off_y px mais abaixo na tela do que
 * (mundo - câmera). Todo sprite do mundo (Alex, inimigos, etc.) tem
 * que somar WIN_OFF_Y na coordenada Y de tela, ou ele fica flutuando
 * acima do chão. A física/colisão usa coordenadas de mundo e não
 * precisa do offset.
 * Fase 1 (96x240 tiles): janela na linha 2, offset 16.
 * Fase 2 (576x24 tiles): janela na linha 4, offset 32 — o nível tem
 * só 192 px de altura e assim o chão encosta na base da tela. */
#define WIN_W 41
#define WIN_H 28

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
#define CAM_MAX_Y ((lvl_atual == 11 || lvl_atual == 16) ? (lvl_h - 28) * 8 : (lvl_h > 26) ? (lvl_h - 26) * 8 : 0) /* castelo: janela 28 linhas preenche os 224px */

/* Limite lateral do poço da fase 1 (anti-vazio): acima da área de
 * água o nível só tem 32 tiles de largura (coluna 0, 0..255 px); à
 * direita (col 32+, linhas 0..215) é vazio — não há conteúdo de fase
 * ali no original (as telas S10/S11 de água ficam na linha 9,
 * embaixo). O preenchimento lateral desenhado (colunas 32+) e
 * solido de verdade (levelAttrAt espelha o penhasco), entao o
 * limite e a borda da tela do MD (320px), nao mais x=256 no meio
 * do chao desenhado. Abaixo da linha (na água, linhas 216..239)
 * o nível tem 96 tiles e ele nada livre. Só vale na fase 1. */
#define SHAFT_RIGHT_X 320
#define WATER_LINE_Y (216 * 8)

/* Tiles de água (metatile 33): 120..123. */
#define WATER_TILE_MIN 120
#define WATER_TILE_MAX 123

/* Objetivo (onigiri da fase 1, 4 tiles 2x2 no plano A). */
#define GOAL_TILE_BASE 1000 /* fora do tileset da ilha (256 tiles): em 250 o onigiri saia deformado */

/* Lake Fathom: tile solido azul-escuro (ceu acima da superficie),
 * carregado em level_loader.c; usado com PAL1 (indice 7 = $0E00). */
#define SURFACE_TILE 249

void levelSet(u8 fase);
u8 levelTileAt(s16 tx, s16 ty);
u8 levelAttrAt(s16 tx, s16 ty);
u8 levelSolidAtPx(s16 px, s16 py);
u8 levelWaterAtPx(s16 px, s16 py);
u8 levelBreakableAtPx(s16 px, s16 py);
u8 levelBreakableAt(s16 tx, s16 ty);
void levelBreakTileAtPx(s16 px, s16 py);
void levelBreakTile(s16 tx, s16 ty);
u8 levelUpdateJankenWater(s16 alexX, s16 alexY);
void levelBreakMetatile(s16 tx, s16 ty);
void levelSetDynTile(s16 tx, s16 ty, u8 tile, u8 attr);
void levelClearDynTile(s16 tx, s16 ty);
void levelClearAllDynTiles(void);
extern u16 levelDynGeneration; /* sobe ao limpar todos os dyn tiles */
void levelOctopusEmptyPot(u8 k);
void levelReset(void);
void levelAnimateTiles(void);
void levelDrawWindow(s16 camTx, s16 camTy, u8 goalVisible);
void levelScrollWindow(s16 camTx, s16 camTy, u8 goalVisible);
void levelGetCamTile(s16 *camTx, s16 *camTy);

#endif
