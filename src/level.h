#ifndef LEVEL_H
#define LEVEL_H

#include <genesis.h>
#include "level1_data.h"

/* Mapa da fase 1: 96x240 tiles (768x1920 px).
 * Viewport do jogo: 40x26 tiles (HUD de 1 linha no topo, no plano B,
 * que não rola; o nível rola no plano A). A janela do nível fica nas
 * linhas 2..28 do nametable do plano A e tem 41x27 tiles (1 a mais em
 * cada eixo para cobrir o scroll sub-tile).
 * ATENÇÃO: a janela começa 2 linhas abaixo do topo do nametable, então
 * os tiles do nível aparecem 16 px mais abaixo na tela do que
 * (mundo - câmera). Todo sprite do mundo (Alex, inimigos, etc.) tem que
 * somar WIN_OFF_Y (= WIN_VRAM_Y * 8 = 16) na coordenada Y de tela, ou
 * ele fica flutuando 16 px acima do chão. A física/colisão usa
 * coordenadas de mundo e não precisa do offset. */
#define WIN_W 41
#define WIN_H 27
#define WIN_VRAM_Y 2
#define WIN_OFF_Y (WIN_VRAM_Y * 8)
#define LEVEL_W_PX (LEVEL1_W * 8)
#define LEVEL_H_PX (LEVEL1_H * 8)
#define CAM_MAX_X ((LEVEL1_W - 40) * 8)
#define CAM_MAX_Y ((LEVEL1_H - 26) * 8)

/* Limite lateral do poço (anti-vazio): acima da área de água o nível
 * só tem 32 tiles de largura (coluna 0, 0..255 px); à direita (col 32+,
 * linhas 0..215) é vazio — não há conteúdo de fase ali no original
 * (as telas S10/S11 de água ficam na linha 9, embaixo). O Alex não
 * passa de x=244 com os pés acima da linha da água. Abaixo da linha
 * (na água, linhas 216..239) o nível tem 96 tiles e ele nada livre. */
#define SHAFT_RIGHT_X 256
#define WATER_LINE_Y (216 * 8)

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
