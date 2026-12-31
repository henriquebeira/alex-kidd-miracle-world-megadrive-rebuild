#ifndef SCREENS_H
#define SCREENS_H

#include <genesis.h>
#include "game_state.h"
#include "resources.h"
#include "palettes.h"
#include "level.h"
#include "enemies.h"
#include "sprites_data.h"

extern Sprite *sprGoal;
extern u8 lojaVendidos;
extern u8 lojaVendidos6;
extern u8 lojaVendidos8;
extern u8 lojaVendidos10;
extern u8 lojaVendidos12;
extern u8 lojaVendidos15;
extern u8 demoAtiva;

void tocarMusica(u8 m);
void num6(u32 v, char *out);
void numPad(u32 v, u8 width, char *out);
void hudDraw(void);
void cameraReset(void);
void cameraUpdate(void);
void alexSpriteUpdate(void);
void goalSpriteUpdate(void);
void carregarTilesNivel(void);
void startLevel(u8 fase, u8 novoJogo);
void respawnAtualizar(void);
void gameplayResetEgle(void);
void gameplayResetRei(void);
void gameplayResetNurari(void);
void gameplaySpritesEspeciaisVisible(u8 vis);
void gameplayResetCragg(void);
void gameplayResetCraggSequencia(void);
void respawnLevel(void);
void atualizarJogando(u16 botoes, u16 botoes_novos);

void showTitle(void);
void demoInterceptarControles(u16 *botoes, u16 *botoes_novos, u16 *botoesAtual);
void titleUpdate(u16 botoes_novos);
void showTransicao(u8 fase, u8 novoJogo);
void transicaoUpdate(void);
void showMap(void);
void mapUpdate(u16 botoes, u16 botoes_novos);
void showGameOver(void);
void gameOverCentralizar(u16 linhaGame, u16 linhaContinue);
void scrollPlanoRestaurar(void);
void gameOverUpdate(u16 botoes, u16 botoes_novos);

void portaUpdate(void);
void lojaUpdate(u16 botoes, u16 botoes_novos);

void showBatalha(void);
void batalhaUpdate(u16 botoes, u16 botoes_novos);

#endif
