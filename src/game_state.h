#ifndef GAME_STATE_H
#define GAME_STATE_H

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
extern Sprite *sprPeti;
extern Sprite *sprBarreira;
extern pos_t camX_fp, camY_fp;
extern s16 camX, camY;
extern u16 botoesAtual;
extern u16 score;
extern u8 goalVisible;
extern u8 bonusIlha; /* saida da secreta: ilha comeca na piramide (bonus) */
extern u8 secretaAtiva;
extern u8 craggEtapa; /* 17: 0 lago, 1 sala azul, 2 trono, 3 porta, 5 texto final (sem coroacao, igual original) */ /* dentro da passagem secreta da fase 3: parte de cima escondida */
extern u16 timer_fim;
extern u8 musicaAtual;
extern u16 hudScore;
extern u8 hudLives;
extern u32 hudDinheiro;

void tocarMusica(u8 m);
void somTextoIniciar(u16 caracteres);
void somTextoAtualizar(void);
void num6(u32 v, char *out);
void hudDraw(void);

#endif
