#include "player_internal.h"
#include "level.h"
#include "enemies.h"
#include "resources.h"

u8 jogadorCaixaSoco(Jogador *jog, s16 *x, s16 *y, s16 *w, s16 *h)
{
    if (!jog->socando) return 0;
    if (jog->bracelete_ativo && !jog->na_agua && !jog->timer_bastao) return 0;
    if (jog->olhando_esquerda)
        *x = pos_px(jog->x) - 16;
    else
        *x = pos_px(jog->x) + ALEX_W;
    *y = pos_px(jog->y) + 2;
    /* Nadando o soco p/ direita alcanca mais longe (original
     * _LABEL_44E2_: sonda x+$1F, contra x+$17 em terra). */
    *w = (!jog->olhando_esquerda && jog->na_agua) ? 20 : 16;
    *h = 16;
    return 1;
}

/* Caixa de dano do descritor original (akmw _DATA_91D0_,
 * indexada pelo byte de colisao de cada descritor de frame;
 * offsets relativos a origem da entidade = jog.x/jog.y, a
 * mesma ancora dos tiles do sprite). Conferido contra os
 * sprites: nadando o desenho tem 16px de altura (y..15) e a
 * caixa 12x10 em y+4 fica dentro dele; a antiga 10x22 em y
 * descia 6px alem do desenho e o peixinho passando por
 * baixo matava com distancia visivel (m454-m456 mexeram so
 * no peixe; a causa era esta caixa). Em pe o original e
 * ainda menor que o sprite (5x18 em x+5/6,y+4). */
void jogadorCaixaDano(Jogador *jog, s16 *x, s16 *y, s16 *w, s16 *h)
{
    s16 ox, oy;
    if (jog->voando)            /* $4C esq / $50 dir */
    { ox = jog->olhando_esquerda ? 3 : 6; oy = 4; *w = 15; *h = 18; }
    else if (jog->barco)        /* $44 */
    { ox = 3; oy = 4; *w = 10; *h = 14; }
    else if (jog->montado && !jog->no_chao) /* colisao 64 */
    { ox = 2; oy = 3; *w = 13; *h = 18; }
    else if (jog->montado)      /* colisao 60 */
    { ox = 4; oy = 2; *w = 12; *h = 20; }
    else if (jog->na_agua)      /* colisao 28 esq / 36 dir */
    { ox = jog->olhando_esquerda ? 3 : 9; oy = 4; *w = 12; *h = 10; }
    else if (jog->agachado)     /* colisao 20 esq / 24 dir */
    { ox = jog->olhando_esquerda ? 6 : 5; oy = 8; *w = 5; *h = 14; }
    else if (!jog->no_chao && !jog->socando && !jog->timer_bastao &&
             !jog->subindo_escada) /* colisao 44 esq / 52 dir */
    { ox = jog->olhando_esquerda ? 6 : 5; oy = 4; *w = 5; *h = 16; }
    else                        /* colisao 4 esq / 12 dir */
    { ox = (jog->olhando_esquerda || jog->subindo_escada) ? 6 : 5;
      oy = 4; *w = 5; *h = 18; }
    *x = pos_px(jog->x) + ox;
    *y = pos_px(jog->y) + oy;
}

static u8 socoQuebrar(Jogador *jog)
{
    s16 px, py, tx, ty, mx, my;
    u8 tile;
    if (!jog->socando) return 0;
    if (jog->bracelete_ativo && !jog->na_agua) return 0;

    /* Original: terra (punch) de=$0C17/$0CF9 = x+23/x-7, y+12;
     * nadando (_LABEL_44E2_) de=$0A1F/$0AF9 = x+31/x-7, y+10.
     * Usar o de terra na agua deixava o soco p/ direita curto. */
    px = pos_px(jog->x) + (jog->olhando_esquerda ? -7 : (jog->na_agua ? 31 : 23));
    py = pos_px(jog->y) + (jog->na_agua ? 10 : 12);
    tx = px >> 3;
    ty = py >> 3;
    if (!levelBreakableAt(tx, ty)) return 0;

    mx = tx & ~1;
    my = ty & ~1;
    tile = levelTileAt(mx, my);
    levelBreakMetatile(mx, my);
    blocoQuebradoEfeito(mx, my, tile, jog, 0); /* som $8C/$A3 la */
    return 1;
}

void playerProcessarCombate(Jogador *jog, u16 botoes_novos)
{
    if ((botoes_novos & BUTTON_B) && !balaAtiva() && (jog->voando || jog->barco))
    {
        /* Peticopter e lancha (original _LABEL_4453_, chamado de
         * updateAlexFlyingPeticopter e updateAlexRidingBoat/InAir):
         * botao 2 (B) atira a bala propria do veiculo (entity 2,
         * sprite _DATA_1DB29_, vel. $0400, nasce x+16/y+16 p/
         * direita, x/y+16 p/ esquerda, som SOUND_BULLET $A8, vida
         * $14 frames). Nao reusa a onda do bracelete: a bala morre
         * no bloco/inimigo virando fumaca e so atira de novo depois
         * dela (unknown8 bit0). */
        balaSpawn(jog->olhando_esquerda
                      ? pos_px(jog->x) : pos_px(jog->x) + 16,
                  pos_px(jog->y) + 16, jog->olhando_esquerda);
        XGM2_playPCM(sfx_tiro, sizeof(sfx_tiro), SOUND_PCM_CH2);
    }
    else if ((botoes_novos & BUTTON_B) && !jog->socando && jog->timer_soco == 0 &&
        !jog->agachado &&
        !jog->montado && !jog->voando && !jog->barco && !jog->timer_capsula_b)
        /* Agachado (updateAlexCrouched) nao chama handleAction:
         * nao soca, inclusive deslizando sob passagem baixa. */
        /* Bengala (useCaneOfFlight, actionState 1): alexHandler_336F
         * chama handleAction no botao 2 e a tabela actionHandlers[1]
         * e punch -- soca voando, inclusive quebrando bloco. */
    {
        jog->socando = 1;
        jog->timer_soco = ALEX_SOCO_TEMPO;
        /* Soco no chao: corpo para na hora, so o punho sai
         * (original updateAlexWalking: idle + reset speed). */
        if (jog->no_chao && !jog->na_agua) jog->vel_x = 0;
        if (jog->bracelete_ativo && !jog->na_agua)
        {
            shockwaveSpawn(jog->olhando_esquerda
                               ? pos_px(jog->x) - 8 : pos_px(jog->x) + 16,
                           pos_px(jog->y) + 8, jog->olhando_esquerda);
            XGM2_playPCM(sfx_onda, sizeof(sfx_onda), SOUND_PCM_CH2);
        }
        else if (!socoQuebrar(jog))
        {
            /* Original (punch + requestBlockSound): um so
             * v_soundControl -- o som do bloco ($8C/$A3)
             * sobrescreve o do soco ($8A) no mesmo frame.
             * Tocar os dois em canais PCM separados somava o
             * soco por cima da caixa estrela (m447). */
            XGM2_playPCM(sfx_soco, sizeof(sfx_soco), SOUND_PCM_CH2);
        }
    }

    if (jog->timer_soco > 0)
    {
        jog->timer_soco--;
        if (jog->timer_soco == 0) jog->socando = 0;
    }
}
