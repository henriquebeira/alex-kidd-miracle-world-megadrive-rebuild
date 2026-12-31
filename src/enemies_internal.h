#ifndef ENEMIES_INTERNAL_H
#define ENEMIES_INTERNAL_H

#include "enemies.h"
#include "level.h"
#include "sprites_data.h"
#include "resources.h"

extern const SpriteDefinition spr_enemies;
extern const SpriteDefinition spr_debris;
extern const SpriteDefinition spr_fumaca;
extern const SpriteDefinition spr_items;

typedef struct {
    pos_t x, y;
    pos_t baseX;
    pos_t baseY;
    s16 vel_x;
    s16 vel_y;
    u16 timer;
    u16 tipo;
    u16 ativo;
    u16 virado;
    u16 frame;
    u16 _pad;
    u16 animTimer;
    u16 timerBolha;
    u16 bolhaIdx;
    /* Cache p/ nao recalcular/chamar sprite todo frame (m284):
     * geometria da caixa, ultimo frame e visibilidade do spr. */
    s16 gax, gay, gbx, gby, gbw, gbh;
    s16 sprFrame;
    u16 sprVis;
    s16 sprX, sprY;   /* ultima posicao de tela do sprite */
    s16 telaX, telaY; /* tela do bloco do castelo (base) */
    Sprite *spr;
} Inimigo;

extern Inimigo inimigos[MAX_ENEMIES];
extern u16 inimigosCount;

/* Inline: chamada com 8 argumentos na pilha, varias por inimigo
 * por frame, pesava no castelo (m284). */
static inline u8 enemyBoxesOverlap(s16 ax, s16 ay, s16 aw, s16 ah,
                                   s16 bx, s16 by, s16 bw, s16 bh)
{
    return (ax < bx + bw) && (ax + aw > bx) &&
           (ay < by + bh) && (ay + ah > by);
}
void enemyGeom(u8 tipo, s16 *anchorX, s16 *anchorY,
               s16 *boxX, s16 *boxY, s16 *boxW, s16 *boxH);

void fumacaSpawn(s16 mx, s16 my);
void fumacaSpawnDuracao(s16 mx, s16 my, u16 duracao);
void debrisInit(void);
void debrisRelease(void);
void debrisUpdate(s16 camX, s16 camY);
void debrisSetVisible(u8 vis);

void bolhaSpawn(s16 mx, s16 my, u8 idx);
void bolhasInit(void);
void bolhasUpdate(Jogador *jog, s16 camX, s16 camY);
void bolhasRelease(void);
void bolhasSetVisible(u8 vis);

void dinheiroInit(void);
void dinheiroUpdate(Jogador *jog, s16 camX, s16 camY);
void dinheiroRelease(void);
void dinheiroSetVisible(u8 vis);

void itemSpawn(u8 tipo, s16 mx, s16 my);
void itemInit(void);
void itemUpdate(Jogador *jog, s16 camX, s16 camY);
void itemRelease(void);
void itemSetVisible(u8 vis);

void fantasmaInit(void);
void fantasmaUpdate(Jogador *jog, s16 camX, s16 camY);
void fantasmaRelease(void);
void fantasmaSetVisible(u8 vis);

void shockwaveInit(void);
void shockwaveUpdate(Jogador *jog, s16 camX, s16 camY, u16 *score);
void shockwaveRelease(void);
void shockwaveSetVisible(u8 vis);
void inimigosTouroSoco(Inimigo *e, u16 *score);
void inimigosUrsoSoco(Inimigo *e, u16 *score);
void inimigosMermanSoco(Inimigo *e, u16 *score);
void capsulaInit(void);
void capsulaUpdate(Jogador *jog, s16 camX, s16 camY, u16 *score);
void capsulaRelease(void);
void capsulaSetVisible(u8 vis);

#endif
