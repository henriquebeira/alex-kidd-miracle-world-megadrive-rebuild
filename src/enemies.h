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
#define ENEMY_SEAHORSE 9
#define ENEMY_FLAME 10
#define ENEMY_OCTOPUS 11
#define ENEMY_SCORPION_JUMP 12 /* escorpiao da ilha: anda no chao (bonus) */
#define ENEMY_FLYFISH 13 /* peixe voador $42: pula da agua (fase 5) */
#define ENEMY_DARUMAN 14 /* $55: pula andando (Village of Namui) */
#define ENEMY_CIRCFLAME 15 /* $3D: chama em circulo */
#define ENEMY_OX 16 /* $46: touro chefe, 8 socos */
#define ENEMY_ELDER 17 /* $50: anciao da vila (nao mata) */
#define ENEMY_BAT 18 /* $20: morcego (Mt. Kave) */
#define ENEMY_ROCK 19 /* $54: pedra rolante */
#define ENEMY_TELEPATHY 20 /* $52 dado 1: bola de telepatia (item) */
#define ENEMY_MONKEY 21 /* $2A: macaco na arvore, joga folha */
#define ENEMY_BEAR 22 /* $25: urso chefe, 8 socos (Blakwoods) */
#define ENEMY_LEAF 23 /* $29: folha do macaco, persegue o Alex */
#define ENEMY_PLANT 24 /* $2C: planta sobe/desce */
#define ENEMY_CLOUD 25 /* $40/$41: nuvem escura + raio */
#define ENEMY_FLAME_STILL 26 /* $57: chama parada */
#define ENEMY_LIFE_ITEM 27 /* $52 dado 5: vida extra (castelo) */
#define ENEMY_LETTER 28 /* $52 dado 2: carta p/ Nibana */
#define ENEMY_PRINCE 29 /* $51 dado 1: principe Egle preso */
#define ENEMY_SPIKE_BLOCK 30 /* $10: bloco de espinhos que desce */
#define ENEMY_BIG_BLOCK 31 /* $11: bloco grande que desce */
#define ENEMY_SPIKE_TRAP 32 /* $16: armadilha de espinhos */
#define ENEMY_MOVING_COL 33 /* $12: coluna de tijolo que desce */
#define ENEMY_MOVING_BAR 34 /* $13: barra que desce */
#define ENEMY_POWDER_ITEM 35 /* $52 dado 7: po de teleporte */
u8 inimigosTouroMorto(void);
u8 inimigosUrsoMorto(void);
void inimigosUrsoPos(s16 *x, s16 *y);
u8 inimigosTemTelepatia(void);
void inimigosDarTelepatia(void);
void inimigosEgleLivre(u8 livre);
void inimigosEgleBoca(u16 timer);
void inimigosAnciaoBoca(u16 timer);
void inimigosResetCarta(void);
void inimigosLimparTelepatia(void);
void capsulaSpawn(s16 x, s16 y, u8 esquerda);
void capsulaCancelar(void); /* minis da Capsula A somem (original: clearEntities2to4) */
void shockwaveRelease(void);

/* Fase 16 tem 58 entidades; com 56 os 2 ultimos (chama e
 * escorpiao da tela 42 do Janken) eram descartados (m269). */
#define MAX_ENEMIES 80

void inimigosInit(void);
void inimigosUpdate(Jogador *jog, s16 camX, s16 camY, u16 *score);
void inimigosRelease(void);
void inimigosSetVisible(u8 vis);
void inimigosEsconderSobDialogo(s16 camX, s16 camY);
void dinheiroSpawn(s16 x, s16 y);
void fantasmaSpawnExterno(s16 mx, s16 my);

#define ITEM_TIPO_VIDA 0
#define ITEM_TIPO_BRACELETE 1
#define ITEM_TIPO_FANTASMA 2

void blocoQuebradoEfeito(s16 mx, s16 my, u8 tile, Jogador *jog, u8 viaOnda);
u16 inimigosPontos(u8 tipo); /* entityPoints do original; 0 na demo */
void shockwaveSpawn(s16 x, s16 y, u8 esquerda);
void balaSpawn(s16 x, s16 y, u8 esquerda);
u8 balaAtiva(void);
u8 inimigosPolvoRestante(u8 segundo);

#endif
