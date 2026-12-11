/* Jogador — física do original SMS (8.8), colisão por tiles.
 * Valores de constants/alex.asm: acel $0040, vel. máx. $0200,
 * atrito $0020, pulo $0200, gravidade $0040, queda máx. $0400,
 * pulo de altura variável (22 frames, ySpeed = -$0200 + |xSpeed|/4). */
#include "player.h"
#include "level.h"
#include "enemies.h" /* dinheiroSpawn (saco nasce ao socar o bloco) */
#include "resources.h" /* SFX (WAV PCM gerados pelo rescomp) */

static s16 abs16(s16 v)
{
    return (v < 0) ? -v : v;
}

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

u8 jogadorCaixaSoco(Jogador *jog, s16 *x, s16 *y, s16 *w, s16 *h)
{
    if (!jog->socando) return 0;
    /* Com o bracelete ativo em terra, o soco não mata por contato:
     * só a onda de choque mata (original: isAlexAttackingEntity,
     * estado 5 -> _LABEL_7D92_, colisão com v_entities.2). Nadando,
     * o soco é sempre corpo a corpo (updateAlexSwiming chama o soco
     * direto, sem passar pelo dispatch do estado de ação). */
    if (jog->bracelete_ativo && !jog->na_agua) return 0;
    if (jog->olhando_esquerda)
        *x = pos_px(jog->x) - 16;
    else
        *x = pos_px(jog->x) + ALEX_W;
    *y = pos_px(jog->y) + 2;
    *w = 16;
    *h = 16;
    return 1;
}

/* Quebra o bloco quebrável atingido pelo soco: um soco, um bloco,
 * igual ao original. */
static void socoQuebrar(Jogador *jog)
{
    s16 px, py, tx, ty, mx, my;
    u8 tile;
    if (!jog->socando) return;
    /* Com o bracelete ativo em terra, o soco NÃO quebra blocos: a
     * onda de choque é que quebra (original: a ação 5 não chama o
     * soco corpo a corpo). Nadando, o soco é sempre corpo a corpo. */
    if (jog->bracelete_ativo && !jog->na_agua) return;
    /* Original (rotina "punch" do disassembly): o soco testa UM ponto
     * à frente do Alex — x+23 olhando para a direita, x-7 para a
     * esquerda, y+12 (meio do corpo) — e quebra só o metatile que
     * contém esse ponto, se for quebrável. Antes o rebuild varria um
     * retângulo de 16x24 e quebrava todos os metatiles tocados (2 de
     * uma vez, ex.: bloco de dinheiro + caixa "?" lado a lado). */
    px = pos_px(jog->x) + (jog->olhando_esquerda ? -7 : 23);
    py = pos_px(jog->y) + 12;
    tx = px >> 3;
    ty = py >> 3;
    if (!levelBreakableAt(tx, ty)) return;
    mx = tx & ~1;
    my = ty & ~1;
    /* Tile do canto do metatile lido ANTES de quebrar: o efeito
     * depende dele (caixa "?" ou saco de dinheiro). */
    tile = levelTileAt(mx, my);
    levelBreakMetatile(mx, my);
    blocoQuebradoEfeito(mx, my, tile, jog, 0);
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
        /* Original (_LABEL_2F41_ + updateAlexDead): congela 30
         * frames, toca SOUND_DEAD e o fantasma sobe a $FF38
         * (-0,78125 px/frame em 8.8 = -200) ate sair da tela. */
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

    /* Água: o Alex está na água se o centro OU os pés estiverem num
     * tile de água (120..123). Só o centro não basta: em pé no fundo
     * da área de água o centro pode cair num tile de rocha e ele
     * ficaria em pose de terra embaixo da água. */
    {
        u8 estava = jog->na_agua;
        /* Na area de agua da fase 1, continua nadando mesmo encostado
         * na terra/fundo; so sai acima da linha da agua. */
        jog->na_agua = (lvl_atual == 1 && ay > WATER_LINE_Y - 16) ||
                       levelWaterAtPx(ax + ALEX_W / 2, ay + ALEX_H / 2);
        if (jog->na_agua && !estava && jog->vel_y > 0)
            XGM2_playPCM(sfx_splash, sizeof(sfx_splash), SOUND_PCM_CH2);
    }
    if (jog->na_agua) jog->estado = ALEX_NADANDO;
    else if (jog->estado == ALEX_NADANDO) jog->estado = ALEX_NORMAL;

    /* Soco: B inicia (10 frames). No original, o soco funciona também
     * nadando (updateAlexSwiming chama tickPunch) — é preciso para
     * quebrar os blocos quebráveis em volta do onigiri (gol da fase 1).
     * Com o bracelete ativo em terra, o soco dispara a onda de choque
     * (original: _LABEL_48C5_, SOUND_SHOCK_WAVE) em vez do soco corpo
     * a corpo; a pose de soco continua aparecendo. */
    if ((botoes_novos & BUTTON_B) && !jog->socando && jog->timer_soco == 0 &&
        !jog->montado)
    {
        jog->socando = 1;
        jog->timer_soco = ALEX_SOCO_TEMPO;
        if (jog->bracelete_ativo && !jog->na_agua)
        {
            shockwaveSpawn(jog->olhando_esquerda
                               ? pos_px(jog->x) - 8 : pos_px(jog->x) + 16,
                           pos_px(jog->y) + 8, jog->olhando_esquerda);
            XGM2_playPCM(sfx_onda, sizeof(sfx_onda), SOUND_PCM_CH2);
        }
        else
        {
            XGM2_playPCM(sfx_soco, sizeof(sfx_soco), SOUND_PCM_CH2);
            socoQuebrar(jog);
        }
    }
    if (jog->timer_soco > 0)
    {
        jog->timer_soco--;
        if (jog->timer_soco == 0) jog->socando = 0;
    }

    /* Agachar: DOWN no chão (não na água, não socando). */
    jog->agachado = 0;
    if ((botoes & BUTTON_DOWN) && jog->no_chao && !jog->na_agua && !jog->socando &&
        !jog->montado)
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

    /* Moto: a frente (pontos x+20,y+2 e x+24,y+18 do original) quebra
     * bloco quebravel ao encostar; parede solida nao-quebravel faz
     * perder a moto (Alex e lancado p/ cima, _LABEL_43F2_). */
    if (jog->montado)
    {
        static const s16 frente[2][2] = { {20, 2}, {24, 18} };
        u8 k;
        for (k = 0; k < 2 && jog->montado; k++)
        {
            s16 fx = ax + frente[k][0];
            s16 fy = ay + frente[k][1];
            u8 attr = levelAttrAt(fx >> 3, fy >> 3);
            if (attr & 0x80)
            {
                if (attr & 0x40)
                {
                    s16 mx = (fx >> 3) & ~1;
                    s16 my = (fy >> 3) & ~1;
                    u8 tile = levelTileAt(mx, my);
                    levelBreakMetatile(mx, my);
                    blocoQuebradoEfeito(mx, my, tile, jog, 0);
                    XGM2_playPCM(sfx_quebrar, sizeof(sfx_quebrar),
                                 SOUND_PCM_CH3);
                }
                else
                {
                    jog->montado = 0;
                    jog->tem_moto = 0;
                    jog->vel_x = 0;
                    jog->vel_y = -0x200;
                    jog->no_chao = 0;
                    jog->timer_invencivel = 24;
                }
            }
        }
    }

    /* Horizontal. */
    if (jog->montado)
    {
        /* Moto: direita acelera ate $0400, esquerda freia ate $0100
         * (nunca para, sem re), sem atrito. */
        jog->olhando_esquerda = 0;
        if (botoes & BUTTON_RIGHT)
        {
            jog->vel_x += 0x40;
            if (jog->vel_x > 0x400) jog->vel_x = 0x400;
        }
        else if (botoes & BUTTON_LEFT)
        {
            jog->vel_x -= 0x40;
            if (jog->vel_x < 0x100) jog->vel_x = 0x100;
        }
    }
    else if (!jog->agachado && !jog->socando)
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
        if ((botoes & BUTTON_UP) &&
            levelWaterAtPx(ax + ALEX_W / 2, ay + 12))
        {
            jog->vel_y -= ALEX_NADO_SOBE_ACCEL;
            if (jog->vel_y < -ALEX_NADO_SOBE_MAX) jog->vel_y = -ALEX_NADO_SOBE_MAX;
        }
        else if (botoes & BUTTON_DOWN)
        {
            jog->vel_y += ALEX_NADO_SOBE_ACCEL;
            if (jog->vel_y > ALEX_NADO_SOBE_MAX) jog->vel_y = ALEX_NADO_SOBE_MAX;
        }
        else
        {
            /* Na superficie para de subir. */
            if (lvl_atual == 1 && ay < WATER_LINE_Y - 4 &&
                jog->vel_y < 0)
            {
                jog->vel_y = 0;
                jog->y = (pos_t)(WATER_LINE_Y - 4) << 8;
            }
            /* Original: sem direcional, boia subindo devagar. */
            if (jog->vel_y > -ALEX_NADO_QUEDA_MAX)
            {
                jog->vel_y -= ALEX_NADO_GRAVIDADE;
                if (jog->vel_y < -ALEX_NADO_QUEDA_MAX)
                    jog->vel_y = -ALEX_NADO_QUEDA_MAX;
            }
        }
        jog->no_chao = 0;
    }
    else
    {
        if ((botoes_novos & BUTTON_C) && jog->no_chao)
        {
            /* Moto: ySpeed = $FE00 - xSpeed/2, timer $10. */
            jog->vel_y = jog->montado
                ? (s16)(-0x200 - (jog->vel_x >> 1)) : -ALEX_PULO_FORCA;
            jog->timer_pulo = jog->montado ? 16 : ALEX_PULO_TEMPO;
            jog->no_chao = 0;
            XGM2_playPCM(sfx_pulo, sizeof(sfx_pulo), SOUND_PCM_CH1);
        }
        if ((botoes & BUTTON_C) && jog->timer_pulo > 0 && jog->vel_y < 0)
        {
            /* Pulo de altura variável (original). */
            jog->vel_y = jog->montado
                ? (s16)(-0x200 - (jog->vel_x >> 1))
                : (s16)(-ALEX_PULO_FORCA + (abs16(jog->vel_x) >> 2));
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
            s16 rx = nx_px + ALEX_W + (jog->na_agua ? 6 : 0);
            s16 cy1 = jog->na_agua ? ay + 8 : ay + 2;
            s16 cy2 = jog->na_agua ? ay + 15 : ay + ALEX_H - 1;
            if (levelSolidAtPx(rx, cy1) || levelSolidAtPx(rx, cy2))
            {
                nx = (((rx >> 3) << 3) - ALEX_W -
                      (jog->na_agua ? 6 : 0)) << 8;
                jog->vel_x = 0;
            }
        }
        else if (jog->vel_x < 0)
        {
            s16 cy1 = jog->na_agua ? ay + 8 : ay + 2;
            s16 cy2 = jog->na_agua ? ay + 15 : ay + ALEX_H - 1;
            if (levelSolidAtPx(nx_px, cy1) || levelSolidAtPx(nx_px, cy2))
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
    if (lvl_atual == 1 && jog->vel_x > 0 && (ay + ALEX_H) < WATER_LINE_Y &&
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
            s16 alt = jog->na_agua ? 19 : ALEX_H;
            s16 by = ny_px + alt;
            if (levelSolidAtPx(ax + 2, by) || levelSolidAtPx(ax + ALEX_W - 2, by))
            {
                ny = (((by >> 3) << 3) - alt) << 8;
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
            s16 topo = jog->na_agua ? ny_px + 4 : ny_px;
            if (levelSolidAtPx(ax + 2, topo) || levelSolidAtPx(ax + ALEX_W - 2, topo))
            {
                ny = ((((topo >> 3) + 1) << 3) - (jog->na_agua ? 4 : 0)) << 8;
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

    /* Animação: anda (3 frames, 8 frames cada). Moto: 2 frames,
     * timer = 7 - vel (original: animationTimerResetValue). */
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
