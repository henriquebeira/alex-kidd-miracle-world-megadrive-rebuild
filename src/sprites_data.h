/* Gerado por tools/extract.py. Frames 32x32, âncora (8,4).
 * Ordem dos frames no PNG = índice do frame no sprite SGDK.
 * Os defines ITEM_* (res/items.png) são escritos por
 * tools/items.py — rode-o depois do extract.py.
 */
#ifndef SPRITES_DATA_H
#define SPRITES_DATA_H

/* Alex (res/alex.png) */
#define ALEX_IDLE_R 0  /* colisão 12 */
#define ALEX_WALK_R0 1  /* colisão 12 */
#define ALEX_WALK_R1 2  /* colisão 12 */
#define ALEX_WALK_R2 3  /* colisão 12 */
#define ALEX_WALK_L0 4  /* colisão 4 */
#define ALEX_WALK_L1 5  /* colisão 4 */
#define ALEX_WALK_L2 6  /* colisão 4 */
#define ALEX_AIR_R 7  /* colisão 52 */
#define ALEX_AIR_L 8  /* colisão 44 */
#define ALEX_PUNCH_R 9  /* colisão 12 */
#define ALEX_PUNCH_L 10  /* colisão 4 */
#define ALEX_CROUCH_R 11  /* colisão 24 */
#define ALEX_CROUCH_L 12  /* colisão 20 */
#define ALEX_SWIM_R0 13  /* colisão 36 */
#define ALEX_SWIM_R1 14  /* colisão 36 */
#define ALEX_SWIM_L0 15  /* colisão 28 */
#define ALEX_SWIM_L1 16  /* colisão 28 */
#define ALEX_DEAD0 17  /* colisão 0 */
#define ALEX_DEAD1 18  /* colisão 0 */
#define ALEX_DEAD2 19  /* colisão 0 */
#define ALEX_MOTO0 20  /* colisão 60 */
#define ALEX_MOTO1 21  /* colisão 60 */
#define ALEX_MOTO_AIR 22  /* colisão 64 */
#define ALEX_BOAT0 23  /* barco River, tools/level9.py */
#define ALEX_BOAT1 24
#define ALEX_BOAT_AIR 25
#define ALEX_CLIMB0 26 /* escada, tools/climb.py (_DATA_9191_) */
#define ALEX_CLIMB1 27 /* escada, tools/climb.py (_DATA_91A6_) */
#define ALEX_CLIMB2 28
#define ALEX_FALL 29 /* queda de frente, tools/fall.py (_DATA_9122_) */ /* escada, tools/climb.py (_DATA_91BB_) */

/* Inimigos (res/enemies.png) */
#define ENEMY_BIRD_L0 0  /* colisão 84 */
#define ENEMY_BIRD_L1 1  /* colisão 84 */
#define ENEMY_FISH_L0 2  /* colisão 148 */
#define ENEMY_FISH_L1 3  /* colisão 148 */
#define ENEMY_KILLER_L0 4  /* colisão 120 */
#define ENEMY_KILLER_L1 5  /* colisão 120 */
#define ENEMY_MERMAN_L0 6  /* colisão 92 */
#define ENEMY_MERMAN_L1 7  /* colisão 92 */
#define ENEMY_BUBBLE_0 8  /* colisão 136 */
#define ENEMY_BUBBLE_1 9  /* colisão 136 */
#define ENEMY_MONEYBAG_BIG 10  /* colisão 108 */
#define ENEMY_MONEYBAG_SMALL 11  /* colisão 108 */
#define ENEMY_SCORPION_L0 12  /* colisão 100 */
#define ENEMY_SCORPION_L1 13  /* colisão 100 */
#define ENEMY_FROG_STILL 14  /* colisão 152 */
#define ENEMY_FROG_JUMP 15  /* colisão 152 */
#define ENEMY_SEAHORSE_L0 16
#define ENEMY_SEAHORSE_L1 17
#define ENEMY_FLAME_L0 18
#define ENEMY_FLAME_L1 19
#define ENEMY_OCTOPUS_0 20
#define ENEMY_FLYFISH_L0 24
#define ENEMY_DARUMAN_L0 26
#define ENEMY_DARUMAN_L1 27
#define ENEMY_ELDER_0 28
#define ENEMY_ELDER_1 29
#define ENEMY_BAT_L0 30
#define ENEMY_BAT_L1 31
#define ENEMY_ROCK_0 32
#define ENEMY_ROCK_1 33
#define ITEM_TELEPATHY 34
#define ENEMY_MONKEY_L0 35
#define ENEMY_MONKEY_L1 36
#define FRAME_LEAF 37
#define ENEMY_PLANT_0 38
#define ENEMY_FLAME_STILL_L0 39
#define ENEMY_FLAME_STILL_L1 40
#define ENEMY_CLOUD_0 41
#define ENEMY_CLOUD_RAIO0 42
#define ITEM_LIFE_CASTLE 46 /* tools/level11.py */
#define ITEM_LETTER 47
#define PRINCE_CAGED 48
#define PRINCE_TALK0 49
#define PRINCE_TALK1 50
#define ITEM_PLACA 51 /* tools/placa.py, $52 dado 3 */
#define ITEM_POWDER 52 /* $52 dado 7, _DATA_801C_ */


/* Itens (res/items.png, gerado por tools/items.py) */
#define ITEM_BRACELETE 0
#define ITEM_VIDA 1
#define ITEM_FANTASMA_ESQ0 2
#define ITEM_FANTASMA_ESQ1 3
#define ITEM_FANTASMA_DIR0 4
#define ITEM_FANTASMA_DIR1 5
#define ITEM_SHOCK_DIR 6
#define ITEM_SHOCK_ESQ 7
#define ITEM_BALA 8

#endif
