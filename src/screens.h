#ifndef SCREENS_H
#define SCREENS_H

#include <genesis.h>
#include "player.h"

typedef enum {
    ESTADO_TITULO,
    ESTADO_JOGANDO,
    ESTADO_MAPA,
    ESTADO_LOJA,
    ESTADO_PORTA,
    ESTADO_BATALHA,
    ESTADO_FIM_FASE,
    ESTADO_TRANSICAO,
    ESTADO_FIM_JOGO
} EstadoJogo;

extern EstadoJogo estado;
extern Jogador jog;
extern Sprite *sprAlex;
extern Sprite *sprAlexSoco;
extern pos_t camX_fp, camY_fp;
extern s16 camX, camY;
extern u16 botoesAtual;
extern u8 musicaAtual;
extern u16 score;
extern u8 goalVisible;
extern u16 hudScore;
extern u8 hudLives;
extern u32 hudDinheiro;
extern u8 lojaVendidos;
extern u8 portaSaindo, portaFase;
extern u16 portaTimer;
extern u16 timer_fim;
extern u8 demoAtiva;
extern u16 demoIdx;
extern u8 demoDuracao;
extern u16 demoBotoes;

void tocarMusica(u8 m);
void num6(u32 v, char *out);
void hudDraw(void);
void cameraReset(void);
void cameraUpdate(void);
void alexSpriteUpdate(void);
void startLevel(u8 fase, u8 novoJogo);
void atualizarJogando(u16 botoes, u16 botoes_novos);

void showTitle(void);
void titleUpdate(u16 botoes_novos);
void showTransicao(u8 fase, u8 novoJogo);
void transicaoUpdate(void);
void showMap(void);
void mapUpdate(u16 botoes, u16 botoes_novos);
void showGameOver(void);
void gameOverUpdate(u16 botoes, u16 botoes_novos);

void portaUpdate(void);
void enterShop(void);
void lojaUpdate(u16 botoes, u16 botoes_novos);

void showBatalha(void);
void batalhaUpdate(u16 botoes, u16 botoes_novos);

void startLevel(u8 fase, u8 novoJogo);
void respawnLevel(void);
void atualizarJogando(u16 botoes, u16 botoes_novos);

#endif
