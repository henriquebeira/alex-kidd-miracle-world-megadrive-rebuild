#ifndef ENEMIES_H
#define ENEMIES_H

#include <genesis.h>
#include "player.h"

/* Tipos (ver level1_data.h/level2_data.h): 0=pássaro, 1=pássaro dir,
 * 2=peixe pequeno, 3=peixe assassino, 4=merman, 5=onigiri (objetivo),
 * 6=escorpião, 7=sapo, 8=Gooseka (objetivo). */
#define ENEMY_BIRD 0
#define ENEMY_BIRD_R 1
#define ENEMY_FISH 2
#define ENEMY_KILLER 3
#define ENEMY_MERMAN 4
#define ENEMY_SCORPION 6
#define ENEMY_FROG 7

#define MAX_ENEMIES 48

void inimigosInit(void);
void inimigosUpdate(Jogador *jog, s16 camX, s16 camY, u16 *score);
void inimigosRelease(void);
/* Esconde/mostra os sprites de inimigos/bolhas/sacos sem mudar o
 * estado deles (pausa). vis: VISIBLE ou HIDDEN. */
void inimigosSetVisible(u8 vis);
/* Saco de dinheiro: nasce ao socar o bloco de saco (metatile 16).
 * x, y = canto superior esquerdo do metatile (pixels do mapa). */
void dinheiroSpawn(s16 x, s16 y);

/* Itens da caixa "?" (original: questionMarkBoxItems.asm, ciclo
 * [VIDA, BRACELETE, FANTASMA]; a fase 1 começa no índice 1, por isso
 * a 1ª caixa dá o bracelete). */
#define ITEM_TIPO_VIDA 0
#define ITEM_TIPO_BRACELETE 1
#define ITEM_TIPO_FANTASMA 2
/* Efeito de quebrar um metatile: caixa "?" (tile do canto superior
 * esquerdo 1, 5 ou 9) nasce o próximo item do ciclo; bloco de saco
 * (57-60) nasce o saco de dinheiro. tile = tile do canto superior
 * esquerdo do metatile, lido ANTES de quebrar. Chamada depois de
 * levelBreakMetatile, pelo soco e pela onda de choque. */
void blocoQuebradoEfeito(s16 mx, s16 my, u8 tile, Jogador *jog, u8 viaOnda);
/* Onda de choque do bracelete (original: _LABEL_48C5_): nasce em
 * (x, y) = canto superior esquerdo da onda 8x8 (pixels do mapa),
 * voa a 4,0 px/frame para a esquerda ou direita. */
void shockwaveSpawn(s16 x, s16 y, u8 esquerda);

#endif

void fantasmaSpawnExterno(s16 mx, s16 my);
