#include "enemies_internal.h"
#include "game_state.h"

typedef struct {
    pos_t x, y;
    s16 vx, vy;
    u16 ativo;
    u16 fumaca;
    u16 variante; /* linha da folha spr_debris (cor do estilhaco) */
    Sprite *spr;
} Debris;

static Debris debris[16];
/* Camera do ultimo debrisUpdate: o spawn acontece depois dele
 * (inimigosUpdate/shockwave/capsula), entao e a camera do
 * frame atual. */
static s16 debrisCamX = 0, debrisCamY = 0;

/* Sem isto, spr velho era reaproveitado apos SPR_init (soft reset) */
void debrisInit(void)
{
    u16 i;
    for (i = 0; i < 16; i++)
    {
        /* Liberar antes de anular: sem isto o sprite velho ficava
         * visivel na transicao/proxima fase (fragmentos da tela
         * anterior), pois debrisUpdate nao roda fora do gameplay. */
        if (debris[i].spr) SPR_releaseSprite(debris[i].spr);
        debris[i].ativo = 0;
        debris[i].spr = NULL;
    }
}

/* Liberar ANTES de SPR_reset (batalha): sem isto o ponteiro
 * velho sobrevivia ao reset do pool e o debrisInit da fase
 * seguinte liberava um objeto ja reaproveitado por outro
 * sprite, corrompendo a lista (m386). */
void debrisRelease(void) { debrisInit(); }

void debrisSetVisible(u8 vis)
{
    u16 i;
    for (i = 0; i < 16; i++)
        if (debris[i].spr)
            SPR_setVisibility(debris[i].spr,
                              (vis == VISIBLE && debris[i].ativo) ? VISIBLE : HIDDEN);
}

static void debrisSpawn(s16 mx, s16 my, u8 variante)
{
    static const s16 v[4][2] = {{-128, -128}, {-128, 128}, {128, -128}, {128, 128}};
    u16 i, n = 0;

    for (i = 0; i < 16 && n < 4; i++)
    {
        Debris *d = &debris[i];
        if (d->ativo) continue;
        d->x = ((pos_t)(mx + (n & 1) * 8)) << 8;
        d->y = ((pos_t)(my + (n >> 1) * 8)) << 8;
        d->vx = v[n][0];
        d->vy = v[n][1];
        if (!d->spr || d->fumaca != 0) { if (d->spr) SPR_releaseSprite(d->spr); d->spr = SPR_addSprite(&spr_debris, -32, -32, TILE_ATTR(PAL2, 0, 0, 0)); }
        d->fumaca = 0;
        d->variante = variante;
        if (d->spr) { SPR_setAnim(d->spr, variante); SPR_setFrame(d->spr, 0); }
        d->ativo = 40;
        /* Escondido ate o proximo debrisUpdate posicionar: sprite
         * reaproveitado guarda a posicao de tela do uso anterior
         * e piscava la por 1 quadro (nuvem em dois lugares). */
        if (d->spr) SPR_setVisibility(d->spr, HIDDEN);
        if (0) { if (d->spr) SPR_releaseSprite(d->spr); d->spr = SPR_addSprite(&spr_debris, -32, -32, TILE_ATTR(PAL2, 0, 0, 0)); }
        n++;
    }
}

void fumacaSpawn(s16 mx, s16 my) { fumacaSpawnDuracao(mx, my, 32); }

/* Fumaca comum $2B: 2 quadros x 16 frames = 32. Fumaca de
 * chefe $43 (boi/urso): 4 quadros x 16 = 64, e so no fim
 * dela o original libera o anciao/onigiri (entity0x43 limpa
 * _RAM_C07F_ no ultimo quadro). */
void fumacaSpawnDuracao(s16 mx, s16 my, u16 duracao)
{
    u16 i;
    for (i = 0; i < 16; i++)
    {
        Debris *d = &debris[i];
        if (d->ativo) continue;
        d->x = ((pos_t)(mx - 4)) << 8;
        d->y = ((pos_t)(my - 4)) << 8;
        d->vx = 0;
        d->vy = 0;
        if (!d->spr || d->fumaca != 1) { if (d->spr) SPR_releaseSprite(d->spr); d->spr = SPR_addSprite(&spr_fumaca, -32, -32, TILE_ATTR(PAL2, 0, 0, 0)); }
        d->fumaca = 1;
        d->ativo = duracao;
        if (d->spr)
        {
            /* Posicionar JA no spawn, na mesma conta do
             * debrisUpdate: sem isto o sprite reaproveitado
             * aparecia 1 quadro na posicao da nuvem anterior
             * (outro lugar da tela) e so no quadro seguinte
             * pulava pro inimigo morto -- a nuvem duplicada
             * que o Henrique viu matando inimigo em movimento. */
            SPR_setPosition(d->spr, mx - 4 - debrisCamX,
                            my - 8 - debrisCamY + WIN_OFF_Y);
            SPR_setVisibility(d->spr, VISIBLE);
        }
        return;
    }
}

void debrisUpdate(s16 camX, s16 camY)
{
    u16 i;
    debrisCamX = camX;
    debrisCamY = camY;
    for (i = 0; i < 16; i++)
    {
        Debris *d = &debris[i];
        if (!d->ativo) continue;
        d->ativo--;
        if (!d->fumaca) d->vy += 0x30;
        d->x += d->vx;
        d->y += d->vy;
        if (d->spr)
        {
            if (d->ativo == 0)
            {
                SPR_setVisibility(d->spr, HIDDEN);
                SPR_setPosition(d->spr, -32, -32);
            }
            else
            {
                SPR_setVisibility(d->spr, VISIBLE);
                /* Original: 2 quadros, timer/reset 8 frames. */
                if (!d->fumaca)
                    SPR_setFrame(d->spr, (u16)(((40 - d->ativo) >> 3) & 1));
                SPR_setPosition(d->spr, pos_px(d->x) - camX,
                                pos_px(d->y) - camY - 4 + WIN_OFF_Y);
            }
        }
    }
}

void blocoQuebradoEfeito(s16 mx, s16 my, u8 tile, Jogador *jog, u8 viaOnda)
{
    static const u8 ciclo[3] = {ITEM_TIPO_VIDA, ITEM_TIPO_BRACELETE, ITEM_TIPO_FANTASMA};

    /* Cor do estilhaco (original _LABEL_4578_ + requestBlockSound
     * + tabela _DATA_5D8C_): tile do canto < $0D (caixas 1/5/9)
     * = DebrisA (tiles $40/$41, indices 2/3/10); $0D..$7B =
     * variante da fase nos tiles $3E/$3F (DebrisB = mesmo desenho
     * do A; Blue 7/8/12 nas fases 3/4/7/11; Woods 2/3/9/10 na 8,
     * spriteTileLoaders.asm); >= $7C = Green ($42/$43, 9/10/11).
     * Era um sprite so laranja/vermelho (3/14) p/ tudo. Linhas
     * da folha: 0=A/B, 1=Blue, 2=Green, 3=Woods. */
    debrisSpawn(mx * 8, my * 8,
                (tile < 13) ? 0 :
                (tile >= 124) ? 2 :
                (lvl_atual == 8) ? 3 :
                (lvl_atual == 3 || lvl_atual == 4 ||
                 lvl_atual == 7 || lvl_atual == 11) ? 1 : 0);
    /* Original requestBlockSound: SOUND_BLOCK $8C, substituido
     * por SOUND_STAR_BOX $A3 se a caixa e a de estrela. O $A3
     * entrou na m445 e ficou agudo/esquisito no Mega (m447-m449);
     * Henrique pediu voltar ao de antes (m450): caixa estrela
     * toca o mesmo sfx dos blocos normais. Excecao dele, diferente
     * do original. O $A3 segue no onigiri do anciao (gameplay.c). */
    XGM2_playPCM(sfx_quebrar, sizeof(sfx_quebrar), SOUND_PCM_CH3);
    if (tile == QBOX_TILE_TOP3)
    {
        /* Caixas estrela dao dinheiro. */
        dinheiroSpawn(mx * 8, my * 8);
    }
    else if (tile == QBOX_TILE_TOP1)
    {
        /* Bloco caveira: treme/paralisa 128 frames so a pe. No
         * original (_LABEL_45F1_ + tabela _DATA_4607_ indexada por
         * v_alexActionState), moto (7), barco (8), Peticopter (9),
         * capsulas e bracelete (3-5) retornam sem tremer: atropelar
         * o bloco de moto quebra mas nao afeta o Alex. */
        if (!viaOnda && !jog->montado && !jog->voando && !jog->barco)
            jog->timer_tremendo = 128;
    }
    else if (tile == QBOX_TILE_TOP2)
    {
        u8 tipo = ciclo[jog->indice_caixa % 3];
        jog->indice_caixa++;
        if (tipo == ITEM_TIPO_FANTASMA)
            fantasmaSpawnExterno(mx * 8, my * 8);
        else
            itemSpawn(tipo, mx * 8, my * 8);
    }
    else if (tile == 53)
    {
        dinheiroSpawn(mx * 8, my * 8);
    }
}
