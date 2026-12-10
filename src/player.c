/* Jogador — física do original SMS (8.8), colisão por tiles.
 * Valores de constants/alex.asm: acel $0040, vel. máx. $0200,
 * atrito $0020, pulo $0200, gravidade $0040, queda máx. $0400,
 * pulo de altura variável (22 frames, ySpeed = -$0200 + |xSpeed|/4). */
#include "player.h"
#include "level.h"
#include "resources.h" /* SFX (WAV PCM gerados pelo rescomp) */

static s16 abs16(s16 v)
{
    return (v < 0) ? -v : v;
}

void jogadorInit(Jogador *jog)
{
    jog->x = ((pos_t)LEVEL1_SPAWN_X) << 8;
    jog->y = ((pos_t)LEVEL1_SPAWN_Y) << 8;
    jog->vel_x = 0;
    jog->vel_y = 0;
    jog->estado = ALEX_NORMAL;
    jog->dinheiro = 0;
    jog->tem_moto = 0;
    jog->no_chao = 0;
    jog->na_agua = 0;
    jog->olhando_esquerda = 0;
    jog->agachado = 0;
    jog->socando = 0;
    jog->timer_soco = 0;
    jog->timer_pulo = 0;
    jog->timer_invencivel = 0;
    jog->timer_morte = 0;
    jog->frame_anim = 0;
    jog->timer_anim = 0;
}

u8 jogadorCaixaSoco(Jogador *jog, s16 *x, s16 *y, s16 *w, s16 *h)
{
    if (!jog->socando) return 0;
    if (jog->olhando_esquerda)
        *x = pos_px(jog->x) - 16;
    else
        *x = pos_px(jog->x) + ALEX_W;
    *y = pos_px(jog->y) + 2;
    *w = 16;
    *h = 16;
    return 1;
}

/* Quebra blocos quebráveis dentro da caixa do soco. */
static void socoQuebrar(Jogador *jog)
{
    s16 x, y, w, h;
    s16 px, py;
    u8 quebrou = 0;
    if (!jog->socando) return;
    /* Quebra blocos em toda a altura do corpo (24 px), nao so na caixa
     * 16x16 do soco: os blocos na altura dos pes travam o Alex e nunca
     * seriam alcancados — o gol da fase 1 (onigiri atras de rocha
     * quebravel) ficaria inalcançavel. */
    if (jog->olhando_esquerda)
        x = pos_px(jog->x) - 16;
    else
        x = pos_px(jog->x) + ALEX_W;
    y = pos_px(jog->y);
    w = 16;
    h = ALEX_H;
    for (py = y; py < y + h; py += 8)
    {
        for (px = x; px < x + w; px += 8)
        {
            if (levelBreakableAtPx(px, py))
            {
                levelBreakTileAtPx(px, py);
                quebrou = 1;
            }
        }
    }
    if (quebrou)
        XGM2_playPCM(sfx_quebrar, sizeof(sfx_quebrar), SOUND_PCM_CH3);
}

void jogadorUpdate(Jogador *jog, u16 botoes, u16 botoes_novos)
{
    s16 accel, atrito, vel_max;
    s32 nx, ny;
    s16 ax = pos_px(jog->x);
    s16 ay = pos_px(jog->y);

    if (jog->estado == ALEX_MORTO)
    {
        if (jog->timer_morte > 0) jog->timer_morte--;
        return;
    }

    if (jog->timer_invencivel > 0) jog->timer_invencivel--;

    /* Água: o Alex está na água se o centro OU os pés estiverem num
     * tile de água (120..123). Só o centro não basta: em pé no fundo
     * da área de água o centro pode cair num tile de rocha e ele
     * ficaria em pose de terra embaixo da água. */
    jog->na_agua = levelWaterAtPx(ax + ALEX_W / 2, ay + ALEX_H / 2) ||
                   levelWaterAtPx(ax + ALEX_W / 2, ay + ALEX_H - 2);
    if (jog->na_agua) jog->estado = ALEX_NADANDO;
    else if (jog->estado == ALEX_NADANDO) jog->estado = ALEX_NORMAL;

    /* Soco: B inicia (10 frames). No original, o soco funciona também
     * nadando (updateAlexSwiming chama tickPunch) — é preciso para
     * quebrar os blocos quebráveis em volta do onigiri (gol da fase 1). */
    if ((botoes_novos & BUTTON_B) && !jog->socando && jog->timer_soco == 0)
    {
        jog->socando = 1;
        jog->timer_soco = ALEX_SOCO_TEMPO;
        XGM2_playPCM(sfx_soco, sizeof(sfx_soco), SOUND_PCM_CH2);
        socoQuebrar(jog);
    }
    if (jog->timer_soco > 0)
    {
        jog->timer_soco--;
        if (jog->timer_soco == 0) jog->socando = 0;
    }

    /* Agachar: DOWN no chão (não na água, não socando). */
    jog->agachado = 0;
    if ((botoes & BUTTON_DOWN) && jog->no_chao && !jog->na_agua && !jog->socando)
        jog->agachado = 1;

    if (jog->na_agua)
    {
        accel = ALEX_NADO_ACCEL;
        atrito = ALEX_ATRITO_AR;
        vel_max = ALEX_NADO_MAX;
    }
    else if (jog->no_chao)
    {
        accel = ALEX_ACCEL_CHAO;
        atrito = ALEX_ATRITO_CHAO;
        vel_max = ALEX_VEL_MAX;
    }
    else
    {
        accel = ALEX_ACCEL_AR;
        atrito = ALEX_ATRITO_AR;
        vel_max = ALEX_VEL_MAX;
    }

    /* Horizontal. */
    if (!jog->agachado && !jog->socando)
    {
        if (botoes & BUTTON_LEFT)
        {
            jog->vel_x -= accel;
            if (jog->vel_x < -vel_max) jog->vel_x = -vel_max;
            jog->olhando_esquerda = 1;
        }
        else if (botoes & BUTTON_RIGHT)
        {
            jog->vel_x += accel;
            if (jog->vel_x > vel_max) jog->vel_x = vel_max;
            jog->olhando_esquerda = 0;
        }
        else
        {
            if (jog->vel_x > 0)
            {
                jog->vel_x -= atrito;
                if (jog->vel_x < 0) jog->vel_x = 0;
            }
            else if (jog->vel_x < 0)
            {
                jog->vel_x += atrito;
                if (jog->vel_x > 0) jog->vel_x = 0;
            }
        }
    }
    else
    {
        /* Socando/agachado: atrito forte. */
        if (jog->vel_x > 0)
        {
            jog->vel_x -= ALEX_ATRITO_CHAO;
            if (jog->vel_x < 0) jog->vel_x = 0;
        }
        else if (jog->vel_x < 0)
        {
            jog->vel_x += ALEX_ATRITO_CHAO;
            if (jog->vel_x > 0) jog->vel_x = 0;
        }
    }

    /* Vertical: pulo (altura variável) / nado / gravidade. */
    if (jog->na_agua)
    {
        if (botoes & BUTTON_A)
        {
            jog->vel_y -= ALEX_NADO_SOBE_ACCEL;
            if (jog->vel_y < -ALEX_NADO_SOBE_MAX) jog->vel_y = -ALEX_NADO_SOBE_MAX;
        }
        else
        {
            jog->vel_y += ALEX_NADO_GRAVIDADE;
            if (jog->vel_y > ALEX_NADO_QUEDA_MAX) jog->vel_y = ALEX_NADO_QUEDA_MAX;
        }
        jog->no_chao = 0;
    }
    else
    {
        if ((botoes_novos & BUTTON_A) && jog->no_chao)
        {
            jog->vel_y = -ALEX_PULO_FORCA;
            jog->timer_pulo = ALEX_PULO_TEMPO;
            jog->no_chao = 0;
            XGM2_playPCM(sfx_pulo, sizeof(sfx_pulo), SOUND_PCM_CH1);
        }
        if ((botoes & BUTTON_A) && jog->timer_pulo > 0 && jog->vel_y < 0)
        {
            /* Pulo de altura variável (original). */
            jog->vel_y = -ALEX_PULO_FORCA + (abs16(jog->vel_x) >> 2);
            jog->timer_pulo--;
        }
        else
        {
            jog->timer_pulo = 0;
            jog->vel_y += ALEX_GRAVIDADE;
            if (jog->vel_y > ALEX_QUEDA_MAX) jog->vel_y = ALEX_QUEDA_MAX;
        }
    }

    /* Movimento X com colisão (coordenadas em pixels aqui). */
    nx = jog->x + jog->vel_x;
    {
        s16 nx_px = pos_px(nx);
        if (jog->vel_x > 0)
        {
            s16 rx = nx_px + ALEX_W;
            if (levelSolidAtPx(rx, ay + 2) || levelSolidAtPx(rx, ay + ALEX_H - 1))
            {
                nx = (((rx >> 3) << 3) - ALEX_W) << 8;
                jog->vel_x = 0;
            }
        }
        else if (jog->vel_x < 0)
        {
            if (levelSolidAtPx(nx_px, ay + 2) || levelSolidAtPx(nx_px, ay + ALEX_H - 1))
            {
                nx = (((nx_px >> 3) + 1) << 3) << 8;
                jog->vel_x = 0;
            }
        }
    }

    /* Limite lateral do poço (ver level.h): acima da área de água o
     * nível só tem 32 tiles de largura; à direita é vazio. O original
     * trava o Alex na borda da tela quando não pode rolar para a
     * direita (scrollFlags $81); aqui o limite é o mundo. Só trava ao
     * cruzar (não reposiciona quem já está além), para não teleportar
     * quem pulou da água para cima. */
    if (jog->vel_x > 0 && (ay + ALEX_H) < WATER_LINE_Y &&
        (ax + ALEX_W) <= SHAFT_RIGHT_X)
    {
        if (pos_px(nx) + ALEX_W > SHAFT_RIGHT_X)
        {
            nx = ((SHAFT_RIGHT_X - ALEX_W) << 8);
            jog->vel_x = 0;
        }
    }
    jog->x = nx;

    /* Movimento Y com colisão. */
    ax = pos_px(jog->x);
    ny = jog->y + jog->vel_y;
    {
        s16 ny_px = pos_px(ny);
        if (jog->vel_y > 0)
        {
            s16 by = ny_px + ALEX_H;
            if (levelSolidAtPx(ax + 2, by) || levelSolidAtPx(ax + ALEX_W - 2, by))
            {
                ny = (((by >> 3) << 3) - ALEX_H) << 8;
                jog->vel_y = 0;
                jog->no_chao = 1;
            }
            else
            {
                jog->no_chao = 0;
            }
        }
        else if (jog->vel_y < 0)
        {
            if (levelSolidAtPx(ax + 2, ny_px) || levelSolidAtPx(ax + ALEX_W - 2, ny_px))
            {
                ny = (((ny_px >> 3) + 1) << 3) << 8;
                jog->vel_y = 0;
                jog->timer_pulo = 0;
            }
        }
    }
    jog->y = ny;

    /* Chão sob os pés (sair da borda). */
    if (jog->vel_y == 0 && !jog->na_agua)
    {
        ax = pos_px(jog->x);
        ay = pos_px(jog->y);
        if (!levelSolidAtPx(ax + 2, ay + ALEX_H + 1) &&
            !levelSolidAtPx(ax + ALEX_W - 2, ay + ALEX_H + 1))
            jog->no_chao = 0;
    }

    /* Animação: anda (3 frames, 8 frames cada). */
    jog->timer_anim++;
    if (jog->vel_x != 0 && jog->no_chao)
    {
        if ((jog->timer_anim & 7) == 0)
        {
            /* Sem % (o __modsi3 do libgcc usa BSR.L de 68020). */
            jog->frame_anim++;
            if (jog->frame_anim >= 3) jog->frame_anim = 0;
        }
    }
    else
    {
        jog->frame_anim = 0;
    }
}
