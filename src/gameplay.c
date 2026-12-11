#include "screens.h"
#include "level.h"
#include "enemies.h"
#include "resources.h"

static u16 timer_agua = 0;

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
        respawnLevel();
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
