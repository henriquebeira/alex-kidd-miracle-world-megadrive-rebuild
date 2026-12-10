/* AKMW Mega Drive — rebuild do zero. Marco 1: título + Parte 1 jogável.
 * Sem sprintf no loop, sem XGM2, sem stage select (não existe no original).
 * Posição 8.8 (32 bits). Um dono por paleta: PAL0 tiles, PAL1 Alex,
 * PAL2 inimigos, PAL3 texto do HUD. */
#include <genesis.h>
#include "level.h"
#include "player.h"
#include "enemies.h"
#include "palettes.h"
#include "sprites_data.h"

extern const SpriteDefinition spr_alex;
extern const TileSet ts_mt1;
extern const Image img_titulo;
extern const u8 musica_titulo[];
extern const u8 musica_fase1[];
extern const u8 musica_agua[];

/* Onigiri (objetivo): círculo branco 16x16, 4 tiles 8x8 (2x2).
 * Gerado por script: cada linha é um u32, pixel da esquerda no nibble alto. */
static const u32 goalTiles[32] = {
    0x00000000, 0x00000111, 0x00001111, 0x00011111,
    0x00111111, 0x01111111, 0x01111116, 0x01111166,
    0x00000000, 0x11100000, 0x11110000, 0x11111000,
    0x11111100, 0x11111110, 0x61111110, 0x66111110,
    0x01111166, 0x01111116, 0x01111111, 0x00111111,
    0x00011111, 0x00001111, 0x00000111, 0x00000000,
    0x66111110, 0x61111110, 0x11111110, 0x11111100,
    0x11111000, 0x11110000, 0x11100000, 0x00000000,
};

/* Paleta do texto (PAL3): branco nos índices 1 e 15. */
static const u16 pal_text[16] = {
    0x0000, 0x1CE7, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
    0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x1CE7,
};

typedef enum {
    ESTADO_TITULO,
    ESTADO_JOGANDO,
    ESTADO_FIM_FASE,
    ESTADO_FIM_JOGO
} EstadoJogo;

static EstadoJogo estado = ESTADO_TITULO;
static Jogador jog;
static Sprite *sprAlex = NULL;
static pos_t camX_fp = 0, camY_fp = 0; /* câmera em 8.8 (ponto fixo) */
static s16 camX = 0, camY = 0; /* câmera em pixels (p/ renderização) */
static u16 botoesAtual = 0; /* botões no frame atual (p/ animação) */

/* Música atual (XGM2): 0=nenhuma, 1=título, 2=fase, 3=água. Troca só
 * quando muda (XGM2_play reinicia a música do começo). */
static u8 musicaAtual = 0;
static u16 timer_agua = 0;

static void tocarMusica(u8 m)
{
    if (m == musicaAtual) return;
    musicaAtual = m;
    if (m == 1) XGM2_play(musica_titulo);
    else if (m == 2) XGM2_play(musica_fase1);
    else if (m == 3) XGM2_play(musica_agua);
    XGM2_setPSGVolume(75);
    XGM2_setFMVolume(100);
}
static u16 score = 0;
static u8 lives = 3;
static u8 goalVisible = 1;
static u16 hudScore = 0xFFFF;
static u8 hudLives = 0xFF;

/* Converte número em 6 dígitos decimais (sem sprintf, sem % ou /:
   a libgcc deste toolchain emite BSR.L 68020 em __divsi3/__modsi3,
   que trava o 68000). */
static void num6(u16 v, char *out)
{
    static const u16 pw[6] = {100000, 10000, 1000, 100, 10, 1};
    s16 i, d;
    for (i = 0; i < 6; i++)
    {
        d = 0;
        while (v >= pw[i])
        {
            v -= pw[i];
            d++;
        }
        out[i] = (char)('0' + d);
    }
    out[6] = 0;
}

static void hudDraw(void)
{
    char buf[24];
    char dig[8];
    u16 i;
    if (score == hudScore && lives == hudLives) return;
    hudScore = score;
    hudLives = lives;
    num6(score, dig);
    i = 0;
    buf[i++] = 'S'; buf[i++] = 'C'; buf[i++] = 'O'; buf[i++] = 'R'; buf[i++] = 'E';
    buf[i++] = ' ';
    buf[i++] = dig[0]; buf[i++] = dig[1]; buf[i++] = dig[2];
    buf[i++] = dig[3]; buf[i++] = dig[4]; buf[i++] = dig[5];
    buf[i++] = ' ';
    buf[i++] = ' ';
    buf[i++] = 'L'; buf[i++] = 'I'; buf[i++] = 'V'; buf[i++] = 'E'; buf[i++] = 'S';
    buf[i++] = ' ';
    buf[i++] = (char)('0' + lives);
    buf[i] = 0;
    VDP_drawTextBG(BG_B, buf, 1, 0);
}

static void cameraSync(void)
{
    camX = pos_px(camX_fp);
    camY = pos_px(camY_fp);
}

/* Reseta a câmera para o início da fase (spawn). Centraliza no Alex
 * (limitada aos limites do nível), para ele nascer visível mesmo que
 * o spawn seja longe da origem (ex.: teste de nado na água). No spawn
 * normal (32,88) dá (0,0), como antes. */
static void cameraReset(void)
{
    s16 tx = pos_px(jog.x) - 160;
    s16 ty = pos_px(jog.y) - 104;
    if (tx < 0) tx = 0;
    if (tx > CAM_MAX_X) tx = CAM_MAX_X;
    if (ty < 0) ty = 0;
    if (ty > CAM_MAX_Y) ty = CAM_MAX_Y;
    camX_fp = ((pos_t)tx << 8);
    camY_fp = ((pos_t)ty << 8);
    cameraSync();
}

/* Câmera — segue o original (baserom.asm _LABEL_40E7_/_LABEL_4124_):
 * a câmera não teleporta para o Alex: ela só rola quando ele passa de
 * um limiar na tela, e rola na velocidade dele (o que o mantém parado
 * na tela enquanto o mundo rola). Na fase 1 (scrollFlags $81) a câmera
 * nunca rola para cima: só desce, quando o Alex está caindo e abaixo
 * do limiar vertical. Limiares adaptados da tela SMS 256x192 para a
 * tela MD 320x224 (área de jogo y=16..224 por causa do HUD e da
 * janela do nível em WIN_VRAM_Y=2).
 * Horizontal: o original mantém o Alex entre ~96 e ~128 px (de 256);
 * aqui 144 p/ direita e 96 p/ esquerda (de 320). A rolagem horizontal
 * só vai até onde o nível é largo: no poço (só 32 tiles) a câmera não
 * rola p/ a direita; na área de água (96 tiles) vai até CAM_MAX_X. */
#define CAM_X_DIR 144
#define CAM_X_ESQ 96
#define CAM_Y_DESCE 104
#define CAM_Y_AGUA 1520

static void cameraUpdate(void)
{
    s16 ax = pos_px(jog.x);
    s16 ay = pos_px(jog.y);
    s16 sx = ax - camX;
    s16 sy = ay - camY + WIN_OFF_Y;
    s16 camMaxX = (camY >= CAM_Y_AGUA) ? CAM_MAX_X : 0;

    /* Horizontal: rola na velocidade do Alex quando ele passa do limiar. */
    if (jog.vel_x > 0 && sx >= CAM_X_DIR && camX < camMaxX)
    {
        camX_fp += jog.vel_x;
        if (camX_fp > ((pos_t)camMaxX << 8)) camX_fp = ((pos_t)camMaxX << 8);
    }
    else if (jog.vel_x < 0 && sx < CAM_X_ESQ && camX > 0)
    {
        camX_fp += jog.vel_x;
        if (camX_fp < 0) camX_fp = 0;
    }

    /* Vertical: só desce, na velocidade de queda do Alex, quando ele
     * está abaixo do limiar. Nunca sobe (fase 1: scrollFlags $81). */
    if (jog.vel_y > 0 && sy > CAM_Y_DESCE && camY < CAM_MAX_Y)
    {
        camY_fp += jog.vel_y;
        if (camY_fp > ((pos_t)CAM_MAX_Y << 8)) camY_fp = ((pos_t)CAM_MAX_Y << 8);
    }

    cameraSync();
}

static void alexSpriteUpdate(void)
{
    s16 sx, sy;
    s16 frame;
    u8 hflip = 0;

    if (!sprAlex) return;
    if (jog.estado == ALEX_MORTO)
    {
        SPR_setVisibility(sprAlex, HIDDEN);
        return;
    }

    /* Nado: 2 frames por direção (originais _DATA_8E25_/_DATA_8E37_
     * direita, _DATA_8E01_/_DATA_8E13_ esquerda), alternando a cada
     * 16 frames (8 com o botão A segurado — no original o timer de
     * animação é $14, $0A com o botão). Vale também em pé no fundo:
     * embaixo da água o Alex nada, não fica em pose de terra. */
    if (jog.na_agua)
    {
        u8 f = (botoesAtual & BUTTON_A) ? ((jog.timer_anim >> 3) & 1)
                                        : ((jog.timer_anim >> 4) & 1);
        if (jog.olhando_esquerda)
            frame = f ? ALEX_SWIM_L1 : ALEX_SWIM_L0;
        else
            frame = f ? ALEX_SWIM_R1 : ALEX_SWIM_R0;
    }
    else if (jog.socando)
    {
        frame = jog.olhando_esquerda ? ALEX_PUNCH_L : ALEX_PUNCH_R;
    }
    else if (jog.agachado)
    {
        frame = jog.olhando_esquerda ? ALEX_CROUCH_L : ALEX_CROUCH_R;
    }
    else if (!jog.no_chao)
    {
        frame = jog.olhando_esquerda ? ALEX_AIR_L : ALEX_AIR_R;
    }
    else if (jog.vel_x != 0)
    {
        if (jog.olhando_esquerda)
            frame = ALEX_WALK_L0 + jog.frame_anim;
        else
            frame = ALEX_WALK_R0 + jog.frame_anim;
    }
    else
    {
        frame = ALEX_IDLE_R;
        hflip = jog.olhando_esquerda;
    }

    /* O rescomp gera 4 animacoes de 4 frames (grade 4x4); o indice
     * plano vira anim = flat>>2, frame = flat&3 (sem divisao: o
     * __divsi3/__modsi3 do libgcc usa BSR.L de 68020 e crasha no 68000). */
    SPR_setAnimAndFrame(sprAlex, frame >> 2, frame & 3);
    SPR_setHFlip(sprAlex, hflip);
    sx = pos_px(jog.x) - camX - 8;
    /* +WIN_OFF_Y: a janela do nível começa na linha 2 do nametable
     * (ver level.h); sem ele o Alex flutua 16 px acima do chão. */
    sy = pos_px(jog.y) - camY - 4 + WIN_OFF_Y;
    SPR_setPosition(sprAlex, sx, sy);
    SPR_setVisibility(sprAlex, VISIBLE);
}

static void startLevel(void)
{
    s16 ctx, cty;
    levelReset();
    jogadorInit(&jog);
    inimigosInit();
    score = 0;
    lives = 3;
    goalVisible = 1;
    hudScore = 0xFFFF;
    hudLives = 0xFF;
    /* A tela de título (IMAGE) sobrescreveu os tiles do nível em VRAM
     * e a PAL0; recarrega tudo antes de desenhar a fase. */
    VDP_clearPlane(BG_A, TRUE);
    VDP_clearPlane(BG_B, TRUE);
    PAL_setPalette(PAL0, pal_level1_bg, DMA);
    PAL_setPalette(PAL1, pal_level1_spr, DMA);
    PAL_setPalette(PAL2, pal_level1_spr, DMA);
    PAL_setPalette(PAL3, pal_text, DMA);
    VDP_loadTileSet(&ts_mt1, 0, DMA);
    VDP_loadTileData(goalTiles, GOAL_TILE_BASE, 4, DMA);
    cameraReset();
    ctx = camX >> 3;
    cty = camY >> 3;
    levelDrawWindow(ctx, cty, goalVisible);
    VDP_setHorizontalScroll(BG_A, camX & 7);
    VDP_setVerticalScroll(BG_A, camY & 7);
    hudDraw();
    if (sprAlex) SPR_releaseSprite(sprAlex);
    sprAlex = SPR_addSprite(&spr_alex, 0, 0, TILE_ATTR(PAL1, 0, 0, 0));
    alexSpriteUpdate();
    tocarMusica(2);
    estado = ESTADO_JOGANDO;
}

static void showTitle(void)
{
    VDP_clearPlane(BG_A, TRUE);
    VDP_clearPlane(BG_B, TRUE);
    VDP_setHorizontalScroll(BG_A, 0);
    VDP_setVerticalScroll(BG_A, 0);
    if (sprAlex)
    {
        SPR_releaseSprite(sprAlex);
        sprAlex = NULL;
    }
    inimigosRelease();
    /* Arte da tela de título original (tools/title.py: tiles/nametables
     * de akmw_orig + as 5 sprites, 320x224, 16 cores, PAL0). */
    PAL_setPalette(PAL0, img_titulo.palette->data, DMA);
    VDP_drawImageEx(BG_A, &img_titulo,
                    TILE_ATTR_FULL(PAL0, FALSE, FALSE, FALSE, TILE_USER_INDEX),
                    0, 0, FALSE, TRUE);
    tocarMusica(1);
    estado = ESTADO_TITULO;
}

int main(void)
{
    u16 botoes = 0, botoes_ant = 0, botoes_novos = 0;
    u16 timer_fim = 0;
    s16 ctx, cty, ltx, lty;

    VDP_setScreenWidth320();
    VDP_setScreenHeight224();
    SPR_init();

    PAL_setPalette(PAL0, pal_level1_bg, DMA);
    PAL_setPalette(PAL1, pal_level1_spr, DMA);
    PAL_setPalette(PAL2, pal_level1_spr, DMA);
    PAL_setPalette(PAL3, pal_text, DMA);
    VDP_setTextPalette(PAL3);

    VDP_loadTileSet(&ts_mt1, 0, DMA);
    VDP_loadTileData(goalTiles, GOAL_TILE_BASE, 4, DMA);

    showTitle();

    while (TRUE)
    {
        botoes = JOY_readJoypad(JOY_1);
        botoes_novos = botoes & (u16)~botoes_ant;
        botoes_ant = botoes;
        botoesAtual = botoes;

        switch (estado)
        {
            case ESTADO_TITULO:
                if (botoes_novos & BUTTON_START)
                    startLevel();
                break;

            case ESTADO_JOGANDO:
                jogadorUpdate(&jog, botoes, botoes_novos);

                /* Música da água: troca quando o estado de nado muda e
                 * se mantém por 30 frames (evita trocar a música a cada
                 * mergulho na borda da água). */
                if (jog.na_agua != (musicaAtual == 3))
                {
                    if (timer_agua < 30) timer_agua++;
                    else
                    {
                        tocarMusica(jog.na_agua ? 3 : 2);
                        timer_agua = 0;
                    }
                }
                else
                {
                    timer_agua = 0;
                }

                /* Morte: espera a animação, tira 1 vida, renasce ou fim. */
                if (jog.estado == ALEX_MORTO && jog.timer_morte == 0)
                {
                    if (lives > 0)
                    {
                        lives--;
                        hudDraw();
                    }
                    if (lives == 0)
                    {
                        VDP_drawText("GAME OVER", 15, 12);
                        timer_fim = 180;
                        estado = ESTADO_FIM_JOGO;
                    }
                    else
                    {
                        jogadorInit(&jog);
                        jog.timer_invencivel = 120;
                        cameraReset();
                        ctx = camX >> 3;
                        cty = camY >> 3;
                        levelDrawWindow(ctx, cty, goalVisible);
                    }
                }

                /* Caiu do mapa = morte. */
                if (pos_px(jog.y) > LEVEL_H_PX && jog.estado != ALEX_MORTO)
                {
                    jog.estado = ALEX_MORTO;
                    jog.timer_morte = 60;
                }

                cameraUpdate();
                ctx = camX >> 3;
                cty = camY >> 3;
                levelGetCamTile(&ltx, &lty);
                if (ctx != ltx || cty != lty)
                    levelDrawWindow(ctx, cty, goalVisible);
                VDP_setHorizontalScroll(BG_A, camX & 7);
                VDP_setVerticalScroll(BG_A, camY & 7);

                inimigosUpdate(&jog, camX, camY, &score);
                alexSpriteUpdate();
                hudDraw();

                /* Objetivo: onigiri. */
                if (goalVisible &&
                    pos_px(jog.x) < GOAL_X + 20 &&
                    pos_px(jog.x) + ALEX_W > GOAL_X - 4 &&
                    pos_px(jog.y) < GOAL_Y + 20 &&
                    pos_px(jog.y) + ALEX_H > GOAL_Y - 4)
                {
                    score += 1000;
                    goalVisible = 0;
                    hudDraw();
                    levelDrawWindow(ctx, cty, goalVisible);
                    VDP_drawText("STAGE CLEAR!", 14, 12);
                    timer_fim = 180;
                    estado = ESTADO_FIM_FASE;
                }
                break;

            case ESTADO_FIM_FASE:
                if (timer_fim > 0) timer_fim--;
                else showTitle();
                break;

            case ESTADO_FIM_JOGO:
                if (timer_fim > 0) timer_fim--;
                else showTitle();
                break;
        }

        SPR_update();
        SYS_doVBlankProcess();
    }

    return 0;
}
