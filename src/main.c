#include "game_state.h"
#include "hud_map.h"
#include "shop_door.h"
#include "battle.h"
#include "screens.h"

#define CAM_X_DIR 144
#define CAM_X_ESQ 96
#define CAM_Y_DESCE 88
#define CAM_Y_AGUA 1520

static const u32 goalTiles[32] = {
    0x00000110, 0x00001111, 0x00011111, 0x00111111,
    0x00111111, 0x01666666, 0x01666666, 0x11666666,
    0x00000000, 0x00000000, 0x10000000, 0x11000000,
    0x11000000, 0x66100000, 0x66100000, 0x66110000,
    0x11666666, 0x11666666, 0x11666666, 0x01666666,
    0x00066666, 0x00000000, 0x00000000, 0x00000000,
    0x66110000, 0x66110000, 0x66110000, 0x66100000,
    0x60000000, 0x00000000, 0x00000000, 0x00000000,
};

static const u16 pal_text[16] = {
    0x0000, 0x0EEE, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
    0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0EEE,
};

EstadoJogo estado = ESTADO_TITULO;
Jogador jog;
Sprite *sprAlex = NULL;
Sprite *sprAlexSoco = NULL;
pos_t camX_fp = 0, camY_fp = 0;
s16 camX = 0, camY = 0;
u16 score = 0;
u8 goalVisible = 1;
u8 musicaAtual = 0;
u16 timer_fim = 0;
u8 lojaVendidos = 0;

static u16 botoesAtual = 0;
static u16 timer_agua = 0;

void tocarMusica(u8 m)
{
    if (m == musicaAtual) return;
    musicaAtual = m;
    XGM2_stop();
    VDP_waitVBlank(TRUE);
    if (m == 1) XGM2_play(musica_titulo);
    else if (m == 2) XGM2_play(musica_fase1);
    else if (m == 3) XGM2_play(musica_agua);
    else if (m == 4) XGM2_play(musica_moto);
    else if (m == 5) XGM2_play(musica_inicio);
    else if (m == 6) XGM2_play(musica_gameover);
    else if (m == 7) XGM2_play(musica_janken);
    XGM2_setPSGVolume(75);
    XGM2_setFMVolume(100);
}

void num6(u32 v, char *out)
{
    static const u32 pw[6] = {100000, 10000, 1000, 100, 10, 1};
    s16 i;
    u32 d;
    for (i = 0; i < 6; i++)
    {
        d = 0;
        while (v >= pw[i]) { v -= pw[i]; d++; }
        out[i] = (char)('0' + d);
    }
    out[6] = 0;
}

void numPad(u32 v, s16 n, char *out)
{
    static const u32 pw[6] = {100000, 10000, 1000, 100, 10, 1};
    s16 i;
    u32 d;
    u8 lider = 1;
    for (i = 0; i < n; i++)
    {
        d = 0;
        while (v >= pw[6 - n + i]) { v -= pw[6 - n + i]; d++; }
        if (d == 0 && lider && i < n - 1) out[i] = ' ';
        else { lider = 0; out[i] = (char)('0' + d); }
    }
    out[n] = 0;
}

void carregarTilesNivel(void)
{
    PAL_setPalette(PAL0, (lvl_atual == 2) ? pal_level2_bg : pal_level1_bg, DMA);
    PAL_setPalette(PAL1, pal_level1_spr, DMA);
    PAL_setPalette(PAL2, pal_level1_spr, DMA);
    PAL_setPalette(PAL3, pal_text, DMA);
    VDP_loadTileSet((lvl_atual == 2) ? &ts_mt2 : &ts_mt1, 0, DMA);
    VDP_loadTileData(goalTiles, GOAL_TILE_BASE, 4, DMA);
}

static void cameraSync(void)
{
    camX = pos_px(camX_fp);
    camY = pos_px(camY_fp);
}

void cameraReset(void)
{
    s16 tx = pos_px(jog.x) - 160;
    s16 ty = pos_px(jog.y) - 104;
    if (tx < 0) tx = 0;
    if (tx > CAM_MAX_X) tx = CAM_MAX_X;
    if (ty < 0) ty = 0;
    if (ty > CAM_MAX_Y) ty = CAM_MAX_Y;
    if (lvl_atual == 2) ty = 0;
    camX_fp = ((pos_t)tx << 8);
    camY_fp = ((pos_t)ty << 8);
    cameraSync();
}

static void cameraUpdate(void)
{
    s16 ax = pos_px(jog.x);
    s16 ay = pos_px(jog.y);
    s16 sx = ax - camX;
    s16 sy = ay - camY + WIN_OFF_Y;
    s16 camMaxX = (lvl_atual == 2) ? CAM_MAX_X : ((camY >= CAM_Y_AGUA) ? CAM_MAX_X : 0);

    if (jog.vel_x > 0 && sx >= (jog.na_agua ? 128 : CAM_X_DIR) && camX < camMaxX)
    {
        camX_fp += jog.vel_x;
        if (camX_fp > ((pos_t)camMaxX << 8)) camX_fp = ((pos_t)camMaxX << 8);
    }
    else if (lvl_atual == 1 && jog.vel_x < 0 && sx < (jog.na_agua ? 128 : CAM_X_ESQ) && camX > 0)
    {
        camX_fp += jog.vel_x;
        if (camX_fp < 0) camX_fp = 0;
    }

    if (lvl_atual == 1 && jog.vel_y > 0 && sy > (jog.na_agua ? 104 : CAM_Y_DESCE) && camY < CAM_MAX_Y)
    {
        pos_t passo_y = jog.vel_y;
        if (!jog.na_agua && sy > 136)
            passo_y += 0x200;
        camY_fp += passo_y;
        if (camY_fp > ((pos_t)CAM_MAX_Y << 8)) camY_fp = ((pos_t)CAM_MAX_Y << 8);
    }

    if (lvl_atual == 1 && jog.na_agua && jog.vel_y < 0 && sy < 104 && camY > 0)
    {
        camY_fp += jog.vel_y;
        if (camY_fp < 0) camY_fp = 0;
    }

    cameraSync();
}

void alexSpriteUpdate(void)
{
    s16 sx, sy, frame;
    u8 hflip = 0;

    if (!sprAlex) return;
    if (jog.estado == ALEX_MORTO)
    {
        if (sprAlexSoco) SPR_setVisibility(sprAlexSoco, HIDDEN);
        if (jog.morte_sem_fantasma)
        {
            SPR_setVisibility(sprAlex, HIDDEN);
            return;
        }
        sx = pos_px(jog.x) - camX - 8;
        sy = pos_px(jog.y) - camY - 4 + WIN_OFF_Y;
        SPR_setPosition(sprAlex, sx, sy);
        if (jog.timer_morte == 0)
        {
            static u8 fantasma_frame = 0;
            static u8 fantasma_timer = 0;
            if (++fantasma_timer >= 5)
            {
                fantasma_timer = 0;
                if (++fantasma_frame >= 3) fantasma_frame = 0;
            }
            frame = ALEX_DEAD0 + fantasma_frame;
            SPR_setAnimAndFrame(sprAlex, frame >> 2, frame & 3);
            SPR_setHFlip(sprAlex, FALSE);
        }
        SPR_setVisibility(sprAlex, VISIBLE);
        return;
    }

    if (jog.montado)
        frame = jog.no_chao ? (ALEX_MOTO0 + (jog.frame_anim & 1)) : ALEX_MOTO_AIR;
    else if (jog.socando && jog.na_agua)
    {
        frame = 24;
        hflip = jog.olhando_esquerda;
    }
    else if (jog.na_agua)
    {
        u8 f = (botoesAtual & BUTTON_UP) ? ((jog.timer_anim >> 3) & 1) : ((jog.timer_anim >> 4) & 1);
        frame = jog.olhando_esquerda ? (f ? ALEX_SWIM_L1 : ALEX_SWIM_L0) : (f ? ALEX_SWIM_R1 : ALEX_SWIM_R0);
    }
    else if (jog.socando)
        frame = jog.olhando_esquerda ? ALEX_PUNCH_L : ALEX_PUNCH_R;
    else if (jog.agachado)
        frame = jog.olhando_esquerda ? ALEX_CROUCH_L : ALEX_CROUCH_R;
    else if (!jog.no_chao)
        frame = jog.olhando_esquerda ? ALEX_AIR_L : ALEX_AIR_R;
    else if (jog.vel_x != 0)
        frame = (jog.olhando_esquerda ? ALEX_WALK_L0 : ALEX_WALK_R0) + jog.frame_anim;
    else
    {
        frame = ALEX_IDLE_R;
        hflip = jog.olhando_esquerda;
    }

    if (jog.socando && jog.na_agua && jog.estado != ALEX_MORTO && sprAlexSoco)
    {
        SPR_setVisibility(sprAlex, HIDDEN);
        SPR_setAnimAndFrame(sprAlexSoco, 0, 0);
        SPR_setHFlip(sprAlexSoco, jog.olhando_esquerda);
        sx = pos_px(jog.x) - camX - 16;
        sy = pos_px(jog.y) - camY - 8 + WIN_OFF_Y;
        SPR_setPosition(sprAlexSoco, sx, sy);
        SPR_setVisibility(sprAlexSoco, VISIBLE);
        return;
    }

    if (sprAlexSoco) SPR_setVisibility(sprAlexSoco, HIDDEN);
    SPR_setAnimAndFrame(sprAlex, frame >> 2, frame & 3);
    SPR_setHFlip(sprAlex, hflip);
    sx = pos_px(jog.x) - camX - 8;
    if (jog.timer_tremendo > 0) sx += (jog.timer_tremendo & 1) ? 1 : -1;
    sy = pos_px(jog.y) - camY - 4 + WIN_OFF_Y;
    SPR_setPosition(sprAlex, sx, sy);
    SPR_setVisibility(sprAlex, VISIBLE);
}

void startLevel(u8 fase, u8 novoJogo)
{
    s16 ctx, cty;
    u8 vidas_antes = jog.vidas;
    u32 dinheiro_antes = jog.dinheiro;
    u8 bracelete_antes = jog.tem_bracelete;
    u8 po_antes = jog.tem_po;

    levelSet(fase);
    jogadorInit(&jog);
    if (!novoJogo)
    {
        jog.vidas = vidas_antes;
        jog.dinheiro = dinheiro_antes;
        jog.tem_bracelete = bracelete_antes;
        jog.tem_po = po_antes;
    }
    else
    {
        score = 0;
        lojaVendidos = 0;
    }

    jog.indice_caixa = (fase == 2) ? 2 : 1;
    inimigosRelease();
    inimigosInit();
    goalVisible = 1;
    hudResetCache();

    VDP_clearPlane(BG_A, TRUE);
    VDP_clearPlane(BG_B, TRUE);
    carregarTilesNivel();
    cameraReset();

    ctx = camX >> 3;
    cty = camY >> 3;
    levelDrawWindow(ctx, cty, goalVisible);
    VDP_setHorizontalScroll(BG_A, -(camX & 7));
    VDP_setVerticalScroll(BG_A, camY & 7);
    hudDraw();

    if (sprAlex) SPR_releaseSprite(sprAlex);
    if (sprAlexSoco) SPR_releaseSprite(sprAlexSoco);
    sprAlex = SPR_addSprite(&spr_alex, 0, 0, TILE_ATTR(PAL1, 0, 0, 0));
    sprAlexSoco = SPR_addSprite(&spr_alex_nado_soco, 0, 0, TILE_ATTR(PAL1, 0, 0, 0));
    SPR_setVisibility(sprAlexSoco, HIDDEN);
    alexSpriteUpdate();

    tocarMusica(2);
    estado = ESTADO_JOGANDO;
}

static void jogandoUpdate(u16 botoes, u16 botoes_novos)
{
    s16 ctx, cty;

    if ((botoes_novos & BUTTON_START) && jog.estado != ALEX_MORTO)
    {
        showMap();
        return;
    }

    if (lvl_atual == 2 && !jog.montado && jog.no_chao &&
        pos_px(jog.y) >= 130 && pos_px(jog.x) >= 84 && pos_px(jog.x) <= 116 &&
        (botoes_novos & BUTTON_UP))
    {
        iniciarEntradaPorta();
        return;
    }

    jogadorUpdate(&jog, botoes, botoes_novos);
    if (jog.montado && musicaAtual != 4) tocarMusica(4);
    else if (!jog.montado && musicaAtual == 4) tocarMusica(2);

    /* Coleta saco de dinheiro */
    {
        s16 ax = pos_px(jog.x);
        s16 ay = pos_px(jog.y);
        s16 ctx2 = (ax + ALEX_W / 2) >> 3;
        s16 cty2 = (ay + ALEX_H / 2) >> 3;
        u8 t = levelTileAt(ctx2, cty2);
        if ((t == 37 || t == 38) && jog.estado != ALEX_MORTO)
        {
            jog.dinheiro += 100;
            if (jog.dinheiro > 999999) jog.dinheiro = 999999;
            XGM2_playPCM(sfx_moeda, sizeof(sfx_moeda), SOUND_PCM_CH3);
            levelBreakMetatile(ctx2, cty2);
            hudDraw();
        }
    }

    /* Troca música da água */
    if (jog.na_agua != (musicaAtual == 3))
    {
        if (timer_agua < 30) timer_agua++;
        else { tocarMusica(jog.na_agua ? 3 : 2); timer_agua = 0; }
    }
    else timer_agua = 0;

    /* Lógica de morte e respawn */
    {
        static u16 framesMorte = 0;
        if (jog.estado == ALEX_MORTO) framesMorte++;
        else framesMorte = 0;
        if (framesMorte > 360) jog.morte_sem_fantasma = 1;
    }

    if (jog.estado == ALEX_MORTO && jog.timer_morte == 29)
    {
        XGM2_stop();
