#include "player_internal.h"
#include "level.h"
#include "resources.h"

void jogadorInit(Jogador *jog)
{
    jog->x = ((pos_t)lvl_spawn_x) << 8;
    jog->y = ((pos_t)lvl_spawn_y) << 8;
    jog->vel_x = 0;
    jog->vel_y = 0;
    jog->estado = ALEX_NORMAL;
    jog->dinheiro = 0;
    jog->vidas = 3;
    jog->tem_moto = 0;
    jog->montado = 0;
    jog->tem_po = 0;
    jog->tem_bracelete = 0;
    jog->bracelete_ativo = 0;
    jog->indice_caixa = QBOX_INICIO_FASE1;
    jog->no_chao = 0;
    jog->na_agua = 0;
    jog->olhando_esquerda = 0;
    jog->agachado = 0;
    jog->socando = 0;
    jog->timer_soco = 0;
    jog->timer_pulo = 0;
    jog->timer_invencivel = 0;
    jog->timer_tremendo = 0;
    jog->timer_morte = 0;
    jog->morte_sem_fantasma = 0;
    jog->frame_anim = 0;
    jog->timer_anim = 0;
}

static void atualizarAnimacaoJogador(Jogador *jog)
{
    jog->timer_anim++;
    if (jog->montado && jog->no_chao)
    {
        u16 periodo = (u16)(8 - (jog->vel_x >> 8));
        if (jog->timer_anim >= periodo)
        {
            jog->timer_anim = 0;
            jog->frame_anim ^= 1;
        }
    }
    else if (jog->vel_x != 0 && jog->no_chao)
    {
        if ((jog->timer_anim & 7) == 0)
        {
            jog->frame_anim++;
            if (jog->frame_anim >= 3) jog->frame_anim = 0;
        }
    }
    else
    {
        jog->frame_anim = 0;
    }
}

void jogadorUpdate(Jogador *jog, u16 botoes, u16 botoes_novos)
{
    s16 ax = pos_px(jog->x);
    s16 ay = pos_px(jog->y);

    if (jog->estado == ALEX_MORTO)
    {
        if (jog->timer_morte > 0) jog->timer_morte--;
        else if (!jog->morte_sem_fantasma) jog->y -= 200;
        return;
    }

    if (jog->timer_invencivel > 0) jog->timer_invencivel--;
    if (jog->timer_tremendo > 0)
    {
        jog->timer_tremendo--;
        botoes = 0;
        botoes_novos = 0;
        jog->vel_x = 0;
    }

    {
        u8 estava = jog->na_agua;
        jog->na_agua = (lvl_atual == 1 && ay > WATER_LINE_Y - 16) ||
                       levelWaterAtPx(ax + ALEX_W / 2, ay + ALEX_H / 2);
        if (jog->na_agua && !estava && jog->vel_y > 0)
            XGM2_playPCM(sfx_splash, sizeof(sfx_splash), SOUND_PCM_CH2);
    }

    if (jog->na_agua) jog->estado = ALEX_NADANDO;
    else if (jog->estado == ALEX_NADANDO) jog->estado = ALEX_NORMAL;

    playerProcessarCombate(jog, botoes_novos);
    playerAtualizarFisica(jog, botoes, botoes_novos);

    /* Na Fase 2, cair dentro dos buracos de lava mata o Alex instantaneamente */
    if (lvl_atual == 2 && pos_px(jog->y) >= 144)
    {
        jog->montado = 0;
        jog->tem_moto = 0;
        jog->estado = ALEX_MORTO;
        jog->timer_morte = 30;
        jog->vel_y = -0x300;
        return;
    }

    atualizarAnimacaoJogador(jog);
}
