#include "screens.h"
#include "level.h"
#include "enemies.h"
#include "palettes.h"
#include "resources.h"

extern const SpriteDefinition spr_alex;
extern const SpriteDefinition spr_alex_nado_soco;
extern const TileSet ts_mt1;
extern const TileSet ts_mt2;
extern const u16 pal_text[16];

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

static u16 timer_agua = 0;

void startLevel(u8 fase, u8 novoJogo)
{
    u8 vidas_antes = jog.vidas, bracelete_antes = jog.tem_bracelete, po_antes = jog.tem_po;
    u32 dinheiro_antes = jog.dinheiro;

    levelSet(fase);
    jogadorInit(&jog);
    if (!novoJogo)
    {
        jog.vidas = vidas_antes; jog.dinheiro = dinheiro_antes;
        jog.tem_bracelete = bracelete_antes; jog.tem_po = po_antes;
    }
    else { score = 0; lojaVendidos = 0; }

    jog.indice_caixa = (fase == 2) ? 2 : 1;
    inimigosRelease();
    inimigosInit();
    goalVisible = 1;
    hudScore = 0xFFFF; hudLives = 0xFF; hudDinheiro = 0xFFFFFFFF;

    VDP_clearPlane(BG_A, TRUE);
    VDP_clearPlane(BG_B, TRUE);
    PAL_setPalette(PAL0, (lvl_atual == 2) ? pal_level2_bg : pal_level1_bg, DMA);
    PAL_setPalette(PAL1, pal_level1_spr, DMA);
    PAL_setPalette(PAL2, pal_level1_spr, DMA);
    PAL_setPalette(PAL3, pal_text, DMA);
    VDP_loadTileSet((lvl_atual == 2) ? &ts_mt2 : &ts_mt1, 0, DMA);
    VDP_loadTileData(goalTiles, GOAL_TILE_BASE, 4, DMA);

    cameraReset();
    levelDrawWindow(camX >> 3, camY >> 3, goalVisible);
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

void atualizarJogando(u16 botoes, u16 botoes_novos)
{
    s16 ctx, cty;
    static u16 framesMorte = 0, timerCaveira = 0;

    if ((botoes_novos & BUTTON_START) && jog.estado != ALEX_MORTO) { showMap(); return; }
    if (lvl_atual == 2 && !jog.montado && jog.no_chao && pos_px(jog.y) >= 130 &&
        pos_px(jog.x) >= 84 && pos_px(jog.x) <= 116 && (botoes_novos & BUTTON_UP))
    {
        portaSaindo = 0; portaFase = 0; portaTimer = 0;
        estado = ESTADO_PORTA;
        return;
    }

    jogadorUpdate(&jog, botoes, botoes_novos);
    if (jog.montado && musicaAtual != 4) tocarMusica(4);
    else if (!jog.montado && musicaAtual == 4) tocarMusica(2);

    /* Coleta saco de dinheiro */
    {
        s16 ctx2 = (pos_px(jog.x) + ALEX_W / 2) >> 3;
        s16 cty2 = (pos_px(jog.y) + ALEX_H / 2) >> 3;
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

    /* Música na água */
    if (jog.na_agua != (musicaAtual == 3))
    {
        if (++timer_agua >= 30) { tocarMusica(jog.na_agua ? 3 : 2); timer_agua = 0; }
    }
    else timer_agua = 0;

    /* Lógica de morte e respawn */
    framesMorte = (jog.estado == ALEX_MORTO) ? (framesMorte + 1) : 0;
    if (framesMorte > 360) jog.morte_sem_fantasma = 1;
    if (jog.estado == ALEX_MORTO && jog.timer_morte == 29) { XGM2_stop(); musicaAtual = 0; }
    if (jog.estado == ALEX_MORTO && jog.timer_morte == 1 && !jog.morte_sem_fantasma)
        XGM2_playPCM(sfx_morte, sizeof(sfx_morte), SOUND_PCM_CH3);

    if (jog.estado == ALEX_MORTO && jog.timer_morte == 0 &&
        (jog.morte_sem_fantasma || pos_px(jog.y) < camY - 44 || pos_px(jog.y) < 0))
    {
        if (jog.vidas > 0) { jog.vidas--; hudDraw(); }
        if (jog.vidas == 0) { showGameOver(); return; }

        u8 br = jog.tem_bracelete, po = jog.tem_po, vd = jog.vidas;
        u32 dn = jog.dinheiro;
        jogadorInit(&jog);
        jog.tem_bracelete = br; jog.tem_po = po; jog.dinheiro = dn; jog.vidas = vd;
        jog.indice_caixa = (lvl_atual == 2) ? 2 : 1;
        jog.timer_invencivel = 120;
        levelReset(); inimigosRelease(); inimigosInit(); cameraReset();
        levelDrawWindow(camX >> 3, camY >> 3, goalVisible);
        tocarMusica(2);
    }

    if (pos_px(jog.y) > LEVEL_H_PX && jog.estado != ALEX_MORTO)
    {
        jog.estado = ALEX_MORTO; jog.timer_morte = 60; jog.morte_sem_fantasma = 1;
    }

    /* Bloco caveira */
    {
        u8 t = levelTileAt((pos_px(jog.x) + 6) >> 3, (pos_px(jog.y) + 24) >> 3);
        if (t >= 29 && t <= 32)
        {
            if (timerCaveira > 0) timerCaveira--;
            else { timerCaveira = 128; fantasmaSpawnExterno(pos_px(jog.x), pos_px(jog.y) + 24); }
        }
        else timerCaveira = 0;
    }

    cameraUpdate();
    if (lvl_atual == 2 && pos_px(jog.x) < camX) jog.x = ((pos_t)camX) << 8;
    ctx = camX >> 3; cty = camY >> 3;
    levelScrollWindow(ctx, cty, goalVisible);
    VDP_setHorizontalScroll(BG_A, -(camX & 7));
    VDP_setVerticalScroll(BG_A, camY & 7);

    inimigosUpdate(&jog, camX, camY, &score);
    alexSpriteUpdate();
    hudDraw();

    if (goalVisible && pos_px(jog.x) < lvl_goal_x + 20 && pos_px(jog.x) + ALEX_W > lvl_goal_x - 4 &&
        pos_px(jog.y) < lvl_goal_y + 20 && pos_px(jog.y) + ALEX_H > lvl_goal_y - 4)
    {
        if (lvl_atual == 2) showBatalha();
        else
        {
            score += 1000; goalVisible = 0; hudDraw();
            levelDrawWindow(ctx, cty, goalVisible);
            timer_fim = 30; estado = ESTADO_FIM_FASE;
        }
    }
}
