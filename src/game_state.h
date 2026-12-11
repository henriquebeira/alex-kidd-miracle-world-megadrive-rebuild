#ifndef GAME_STATE_H
#define GAME_STATE_H

#include <genesis.h>
#include "level.h"
#include "player.h"
#include "enemies.h"
#include "palettes.h"
#include "sprites_data.h"
#include "resources.h"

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

/* Assets externos */
extern const SpriteDefinition spr_alex;
extern const SpriteDefinition spr_alex_nado_soco;
extern const SpriteDefinition spr_seta;
extern const SpriteDefinition spr_cabeca;
extern const SpriteDefinition spr_score;
extern const SpriteDefinition spr_digitos;
extern const SpriteDefinition spr_icone_bracelete;
extern const SpriteDefinition spr_icone_po;
extern const TileSet ts_mt1;
extern const TileSet ts_mt2;
extern const Image img_titulo;
extern const Image img_titulo_logo;
extern const Image img_tampa;
extern const Image img_titulo_stage0;
extern const Image img_titulo_stage1;
extern const Image img_titulo_stage2;
extern const Image img_titulo_stage3;
extern const Image img_titulo_stage4;
extern const Image img_titulo_stage5;
extern const Image img_mapa;
extern const Image img_comendo0;
extern const Image img_comendo1;
extern const Image img_gooseka_danca0;
extern const Image img_gooseka_danca1;
extern const Image img_gooseka_conta0;
extern const Image img_gooseka_conta1;
extern const Image img_gooseka_throw0;
extern const Image img_gooseka_throw1;
extern const Image img_gooseka_throw2;
extern const Image img_alex_throw0;
extern const Image img_alex_throw1;
extern const Image img_alex_throw2;
extern const Image img_nuvem;
extern const Image img_alex_idle;
extern const SpriteDefinition spr_mao0;
extern const SpriteDefinition spr_mao1;
extern const SpriteDefinition spr_mao2;
extern const Image img_loja0;
extern const Image img_loja1;
extern const Image img_loja2;
extern const Image img_loja3;
extern const Image img_loja4;
extern const Image img_loja5;
extern const Image img_loja6;
extern const Image img_loja7;
extern const u8 musica_titulo[];
extern const u8 musica_fase1[];
extern const u8 musica_agua[];
extern const u8 musica_moto[];
extern const u8 musica_inicio[];
extern const u8 musica_gameover[];
extern const u8 musica_janken[];

/* Estado global compartilhado */
extern EstadoJogo estado;
extern Jogador jog;
extern Sprite *sprAlex;
extern Sprite *sprAlexSoco;
extern pos_t camX_fp;
extern pos_t camY_fp;
extern s16 camX;
extern s16 camY;
extern u16 score;
extern u8 goalVisible;
extern u8 musicaAtual;
extern u16 timer_fim;
extern u8 lojaVendidos;

/* Funções globais do núcleo */
void tocarMusica(u8 m);
void num6(u32 v, char *out);
void numPad(u32 v, s16 n, char *out);
void carregarTilesNivel(void);
void cameraReset(void);
void alexSpriteUpdate(void);
void startLevel(u8 fase, u8 novoJogo);

#endif
