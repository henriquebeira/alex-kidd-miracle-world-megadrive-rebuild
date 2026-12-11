#ifndef SCREENS_H
#define SCREENS_H

#include "game_state.h"

extern u8 demoAtiva;

void showTitle(void);
void titleUpdate(u16 botoes_novos);
void demoInterceptarControles(u16 *botoes, u16 *botoes_novos, u16 *botoesAtual);
void showTransicao(u8 fase, u8 novoJogo);
void transicaoUpdate(void);
void showGameOver(void);
void gameOverUpdate(u16 botoes, u16 botoes_novos);

#endif
