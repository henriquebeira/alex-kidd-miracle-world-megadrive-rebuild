/* Inimigos da fase 1 — valores do original.
 * Pássaro: voa para a esquerda a -0,5 px/frame ($FF80), vira ao bater na
 * parede, anima a cada 16 frames. Peixes nadam para a esquerda.
 * Merman fica parado e balança na água. Tocar um inimigo mata o Alex;
 * o soco mata o inimigo (+200 pontos). */
#include "enemies.h"
#include "level.h"
#include "sprites_data.h"
#include "resources.h" /* SFX moeda (WAV PCM gerado pelo rescomp) */

extern const SpriteDefinition spr_enemies;
extern const SpriteDefinition spr_debris;
extern const SpriteDefinition spr_fumaca;

static u8 boxesOverlap(s16 ax, s16 ay, s16 aw, s16 ah,
                       s16 bx, s16 by, s16 bw, s16 bh);

typedef struct {
    pos_t x, y; /* canto superior esquerdo da célula 32x32, em 8.8 */
    pos_t baseY;
    s16 vel_x;
    s16 vel_y; /* sapo: velocidade vertical do pulo */
    u16 timer; /* sapo: frames parado/pulando */
    u16 tipo;
    u16 ativo;
    u16 virado;
    u16 frame;
    u16 _pad;
    u16 animTimer;
    u16 timerBolha; /* merman: frames desde a última leva de bolhas */
    u16 bolhaIdx; /* índice na tabela de velocidades das bolhas */
    Sprite *spr;
} Inimigo;

/* Bolhas do merman (original: src/entities/merman/spawnBubbles.asm e
 * mermanBubbles/updater.asm). A cada $C0 (192) frames o merman solta
 * até 5 bolhas (slots 17+); sobem (ySpeed −0,5 ou −1,0 px/frame) e
 * derivam em x (−1,0 a +1,0); tocar o Alex mata; não dá para quebrá-las
 * com o soco (o original não trata soco para elas). Morrem fora da tela. */
#define MAX_BOLHAS 10
#define MERMAN_BOLHA_INTERVALO 192

typedef struct {
    pos_t x, y; /* canto superior esquerdo da bolha 8x8, em 8.8 */
    s16 vel_x, vel_y;
    u16 ativo;
    u16 frame;
    u16 timer;
    Sprite *spr;
} Bolha;

static Bolha bolhas[MAX_BOLHAS];

/* Velocidades do original (mermanBubblesVelocities, 8 entradas):
 * ySpeed −0,5 (maioria) ou −1,0; xSpeed −1,0 a +1,0. */
static const s16 bolhaVel[8][2] = {
    {-0x80, -0x80}, {0x80, -0x80}, {-0x80, -0x100}, {0x80, -0x100},
    {0x100, -0x80}, {-0x100, -0x80}, {0x40, -0x80}, {-0x40, -0x80},
};

static void bolhaSpawn(s16 mx, s16 my, u8 idx)
{
    u16 i;
    for (i = 0; i < MAX_BOLHAS; i++)
    {
        Bolha *b = &bolhas[i];
        if (b->ativo) continue;
        b->x = ((pos_t)mx) << 8;
        b->y = ((pos_t)my) << 8;
        b->vel_x = bolhaVel[idx & 7][0];
        b->vel_y = bolhaVel[idx & 7][1];
        b->ativo = 1;
        b->frame = 0;
        b->timer = 0;
        if (!b->spr)
        {
            b->spr = SPR_addSprite(&spr_enemies, -32, -32,
                                   TILE_ATTR(PAL2, 0, 0, 0));
            if (b->spr)
                SPR_setAnimAndFrame(b->spr, ENEMY_BUBBLE_0 >> 2,
                                    ENEMY_BUBBLE_0 & 3);
        }
        return;
    }
}

static void bolhasUpdate(Jogador *jog, s16 camX, s16 camY)
{
    u16 i;
    s16 alexX = pos_px(jog->x);
    s16 alexY = pos_px(jog->y);
    for (i = 0; i < MAX_BOLHAS; i++)
    {
        Bolha *b = &bolhas[i];
        s16 bx, by, sx, sy;
        if (!b->ativo)
        {
            if (b->spr) SPR_setVisibility(b->spr, HIDDEN);
            continue;
        }
        b->timer++;
        b->x += b->vel_x;
        b->y += b->vel_y;
        bx = pos_px(b->x);
        by = pos_px(b->y);
        /* Morre fora da tela (ou muito acima). */
        if (bx < camX - 32 || bx > camX + 320 + 32 ||
            by < camY - 32 || by > camY + 224 + 32)
        {
            b->ativo = 0;
            if (b->spr) SPR_setVisibility(b->spr, HIDDEN);
            continue;
        }
        /* Animação (2 frames, 8 frames cada). */
        b->frame = (b->timer >> 3) & 1;
        if (b->spr)
        {
            s16 f = b->frame ? ENEMY_BUBBLE_1 : ENEMY_BUBBLE_0;
            SPR_setAnimAndFrame(b->spr, f >> 2, f & 3);
            /* A bolha 8x8 está centralizada na célula 32x32 (offset 12,12). */
            sx = bx - 12 - camX;
            sy = by - 12 - camY + WIN_OFF_Y;
            SPR_setPosition(b->spr, sx, sy);
            SPR_setVisibility(b->spr, VISIBLE);
        }
        /* Tocar o Alex mata (não é quebrável com o soco). */
        if (jog->estado != ALEX_MORTO && jog->timer_invencivel == 0 &&
            boxesOverlap(alexX, alexY, ALEX_W, ALEX_H, bx, by, 8, 8))
        {
            jog->estado = ALEX_MORTO;
            jog->timer_morte = 30;
            jog->vel_y = -0x300;
            b->ativo = 0;
            if (b->spr) SPR_setVisibility(b->spr, HIDDEN);
        }
    }
}

static void bolhasRelease(void)
{
    u16 i;
    for (i = 0; i < MAX_BOLHAS; i++)
    {
        if (bolhas[i].spr)
        {
            SPR_releaseSprite(bolhas[i].spr);
            bolhas[i].spr = NULL;
        }
        bolhas[i].ativo = 0;
    }
}

/* Sacos de dinheiro (original: ENTITY_MONEY_BAG $3C, entities/moneyBag).
 * Ao socar o bloco de saco (metatile 16, tiles 57-60) nasce um saco
 * (grande $200 ou pequeno $100, 50/50); flutua por $F0 (240) frames;
 * ao tocar o Alex soma o dinheiro (takeMoney, teto 999999) e toca
 * SOUND_COINS. O saco branco do cenário (metatile 10, tiles 37-38)
 * dá $100 ao toque (interactWithTile -> takeMoney) e some. */
#define MAX_DINHEIRO 4
#define DINHEIRO_TEMPO 240
#define DINHEIRO_PEQUENO 100
#define DINHEIRO_GRANDE 200

typedef struct {
    pos_t x, y; /* canto superior esquerdo do saco 16x16, em 8.8 */
    pos_t baseY;
    u16 ativo;
    u16 grande;
    u16 timer;
    Sprite *spr;
} SacoDinheiro;

static SacoDinheiro sacos[MAX_DINHEIRO];
static u8 sacoAlternar = 0;

void dinheiroSpawn(s16 mx, s16 my)
{
    u16 i;
    for (i = 0; i < MAX_DINHEIRO; i++)
    {
        SacoDinheiro *s = &sacos[i];
        if (s->ativo) continue;
        s->x = ((pos_t)mx) << 8;
        s->y = ((pos_t)my) << 8;
        s->baseY = s->y;
        s->ativo = 1;
        s->grande = sacoAlternar;
        sacoAlternar = !sacoAlternar;
        s->timer = 0;
        if (!s->spr)
        {
            s->spr = SPR_addSprite(&spr_enemies, -32, -32,
                                   TILE_ATTR(PAL2, 0, 0, 0));
        }
        if (s->spr)
        {
            s16 f = s->grande ? ENEMY_MONEYBAG_BIG : ENEMY_MONEYBAG_SMALL;
            SPR_setAnimAndFrame(s->spr, f >> 2, f & 3);
        }
        return;
    }
}

static void dinheiroUpdate(Jogador *jog, s16 camX, s16 camY)
{
    u16 i;
    s16 alexX = pos_px(jog->x);
    s16 alexY = pos_px(jog->y);
    for (i = 0; i < MAX_DINHEIRO; i++)
    {
        SacoDinheiro *s = &sacos[i];
        s16 bx, by, sx, sy;
        if (!s->ativo)
        {
            if (s->spr) SPR_setVisibility(s->spr, HIDDEN);
            continue;
        }
        s->timer++;
        if (s->timer >= DINHEIRO_TEMPO)
        {
            s->ativo = 0;
            if (s->spr) SPR_setVisibility(s->spr, HIDDEN);
            continue;
        }
        /* Flutua (sobe e desce +-2 px). */
        s->y = s->baseY + (((s->timer >> 4) & 1) ? (-2 << 8) : 0);
        bx = pos_px(s->x);
        by = pos_px(s->y);
        if (bx < camX - 32 || bx > camX + 320 + 32 ||
            by < camY - 32 || by > camY + 224 + 32)
        {
            if (s->spr) SPR_setVisibility(s->spr, HIDDEN);
            continue;
        }
        if (s->spr)
        {
            /* O saco 16x16 está na célula 32x32 com âncora (8,8). */
            sx = bx - 8 - camX;
            sy = by - 8 - camY + WIN_OFF_Y;
            SPR_setPosition(s->spr, sx, sy);
            SPR_setVisibility(s->spr, VISIBLE);
        }
        /* Coleta ao toque: soma o dinheiro (teto 999999, como o original). */
        if (jog->estado != ALEX_MORTO &&
            boxesOverlap(alexX, alexY, ALEX_W, ALEX_H, bx, by, 16, 16))
        {
            u32 v = s->grande ? DINHEIRO_GRANDE : DINHEIRO_PEQUENO;
            jog->dinheiro += v;
            if (jog->dinheiro > 999999) jog->dinheiro = 999999;
            XGM2_playPCM(sfx_moeda, sizeof(sfx_moeda), SOUND_PCM_CH3);
            s->ativo = 0;
            if (s->spr) SPR_setVisibility(s->spr, HIDDEN);
        }
    }
}

static void dinheiroRelease(void)
{
    u16 i;
    for (i = 0; i < MAX_DINHEIRO; i++)
    {
        if (sacos[i].spr)
        {
            SPR_releaseSprite(sacos[i].spr);
            sacos[i].spr = NULL;
        }
        sacos[i].ativo = 0;
    }
}

/* Itens da caixa "?" (original: ENTITY_POWER_BRACELET $4E e
 * ENTITY_LIFE $4D). Flutuam parados por $F0 (240) frames (o saco de
 * dinheiro usa o mesmo padrão); ao tocar o Alex, o bracelete marca
 * v_hasPowerBracelet e a vida dá +1 vida, ambos com SOUND_POWERUP.
 * Sprites: res/items.png, frames ITEM_BRACELETE / ITEM_VIDA (16x16,
 * âncora (8,8) na célula 32x32, como o saco de dinheiro). */
#define MAX_ITENS 4
#define ITEM_TEMPO 240

typedef struct {
    pos_t x, y; /* canto superior esquerdo do item 16x16, em 8.8 */
    pos_t baseY;
    u16 ativo;
    u16 tipo; /* ITEM_TIPO_BRACELETE ou ITEM_TIPO_VIDA */
    u16 timer;
    Sprite *spr;
} ItemCaixa;

static ItemCaixa itens[MAX_ITENS];

extern const SpriteDefinition spr_items;

static void itemSpawn(u8 tipo, s16 mx, s16 my)
{
    u16 i;
    for (i = 0; i < MAX_ITENS; i++)
    {
        ItemCaixa *it = &itens[i];
        if (it->ativo) continue;
        it->x = ((pos_t)mx) << 8;
        it->y = ((pos_t)my) << 8;
        it->baseY = it->y;
        it->ativo = 1;
        it->tipo = tipo;
        it->timer = 0;
        if (!it->spr)
        {
            it->spr = SPR_addSprite(&spr_items, -32, -32,
                                    TILE_ATTR(PAL2, 0, 0, 0));
        }
        if (it->spr)
        {
            s16 f = (tipo == ITEM_TIPO_BRACELETE) ? ITEM_BRACELETE : ITEM_VIDA;
            SPR_setAnimAndFrame(it->spr, f >> 2, f & 3);
        }
        return;
    }
}

static void itemUpdate(Jogador *jog, s16 camX, s16 camY)
{
    u16 i;
    s16 alexX = pos_px(jog->x);
    s16 alexY = pos_px(jog->y);
    for (i = 0; i < MAX_ITENS; i++)
    {
        ItemCaixa *it = &itens[i];
        s16 bx, by, sx, sy;
        if (!it->ativo)
        {
            if (it->spr) SPR_setVisibility(it->spr, HIDDEN);
            continue;
        }
        it->timer++;
        if (it->timer >= ITEM_TEMPO)
        {
            it->ativo = 0;
            if (it->spr) SPR_setVisibility(it->spr, HIDDEN);
            continue;
        }
        /* Flutua (sobe e desce +-2 px), como o saco de dinheiro. */
        it->y = it->baseY + (((it->timer >> 4) & 1) ? (-2 << 8) : 0);
        bx = pos_px(it->x);
        by = pos_px(it->y);
        if (bx < camX - 32 || bx > camX + 320 + 32 ||
            by < camY - 32 || by > camY + 224 + 32)
        {
            if (it->spr) SPR_setVisibility(it->spr, HIDDEN);
            continue;
        }
        if (it->spr)
        {
            sx = bx - 8 - camX;
            sy = by - 8 - camY + WIN_OFF_Y;
            SPR_setPosition(it->spr, sx, sy);
            SPR_setVisibility(it->spr, VISIBLE);
        }
        /* Coleta ao toque. */
        if (jog->estado != ALEX_MORTO &&
            boxesOverlap(alexX, alexY, ALEX_W, ALEX_H, bx, by, 16, 16))
        {
            if (it->tipo == ITEM_TIPO_BRACELETE)
                jog->tem_bracelete = 1;
            else if (jog->vidas < 9)
                jog->vidas++;
            /* Vidas: teto 9 porque o HUD mostra 1 dígito; no original
             * o teto é 99 (BCD, 2 dígitos no mapa). */
            XGM2_playPCM(sfx_powerup, sizeof(sfx_powerup), SOUND_PCM_CH3);
            it->ativo = 0;
            if (it->spr) SPR_setVisibility(it->spr, HIDDEN);
        }
    }
}

static void itemRelease(void)
{
    u16 i;
    for (i = 0; i < MAX_ITENS; i++)
    {
        if (itens[i].spr)
        {
            SPR_releaseSprite(itens[i].spr);
            itens[i].spr = NULL;
        }
        itens[i].ativo = 0;
    }
}

/* Fantasma (original: ENTITY_GHOST $4F, entities/ghost/updater.asm).
 * Nasce da caixa "?" e fica parado $80 (128) frames; depois persegue
 * o Alex a 1,0 px/frame no eixo dominante e 0,25 no outro
 * (getVelocitiesToPursuitAlex, baserom.asm:3198). Tocar o Alex mata;
 * o fantasma NÃO morre com soco nem com a onda de choque (o updater
 * dele não chama isAlexAttackingEntity); some fora da tela. Animação
 * de 2 frames a cada 24 frames (animationTimerResetValue $18). */
#define MAX_FANTASMAS 2
#define FANTASMA_TEMPO_PARADO 128
#define FANTASMA_VEL_MAX 0x100
#define FANTASMA_VEL_MIN 0x40

typedef struct {
    pos_t x, y; /* canto superior esquerdo do fantasma 16x16, em 8.8 */
    u16 ativo;
    u16 virado; /* 1 = olhando p/ a esquerda */
    u16 frame;
    u16 timerParado;
    u16 timerAnim;
    Sprite *spr;
} Fantasma;

static Fantasma fantasmas[MAX_FANTASMAS];

void fantasmaSpawnExterno(s16 mx, s16 my)
{
    u16 i;
    for (i = 0; i < MAX_FANTASMAS; i++)
    {
        Fantasma *f = &fantasmas[i];
        if (f->ativo) continue;
        f->x = ((pos_t)mx) << 8;
        f->y = ((pos_t)my) << 8;
        f->ativo = 1;
        f->virado = 1;
        f->frame = 0;
        f->timerParado = FANTASMA_TEMPO_PARADO;
        f->timerAnim = 0;
        if (!f->spr)
        {
            f->spr = SPR_addSprite(&spr_items, -32, -32,
                                   TILE_ATTR(PAL2, 0, 0, 0));
        }
        if (f->spr)
            SPR_setAnimAndFrame(f->spr, ITEM_FANTASMA_ESQ0 >> 2,
                                ITEM_FANTASMA_ESQ0 & 3);
        return;
    }
}

static void fantasmaUpdate(Jogador *jog, s16 camX, s16 camY)
{
    u16 i;
    s16 alexX = pos_px(jog->x);
    s16 alexY = pos_px(jog->y);
    for (i = 0; i < MAX_FANTASMAS; i++)
    {
        Fantasma *f = &fantasmas[i];
        s16 bx, by, sx, sy;
        if (!f->ativo)
        {
            if (f->spr) SPR_setVisibility(f->spr, HIDDEN);
            continue;
        }
        bx = pos_px(f->x);
        by = pos_px(f->y);
        /* Some fora da tela. */
        if (bx < camX - 32 || bx > camX + 320 + 32 ||
            by < camY - 32 || by > camY + 224 + 32)
        {
            f->ativo = 0;
            if (f->spr) SPR_setVisibility(f->spr, HIDDEN);
            continue;
        }
        if (f->timerParado > 0)
        {
            f->timerParado--;
        }
        else if (jog->estado != ALEX_MORTO)
        {
            /* Persegue o Alex: 1,0 px/frame no eixo dominante,
             * 0,25 no outro (getVelocitiesToPursuitAlex). */
            s16 dx = (alexX + ALEX_W / 2) - (bx + 8);
            s16 dy = (alexY + ALEX_H / 2) - (by + 8);
            s16 vx, vy;
            if (dx < 0) dx = -dx;
            if (dy < 0) dy = -dy;
            if (dx >= dy)
            {
                vx = FANTASMA_VEL_MAX;
                vy = FANTASMA_VEL_MIN;
            }
            else
            {
                vx = FANTASMA_VEL_MIN;
                vy = FANTASMA_VEL_MAX;
            }
            if (alexX + ALEX_W / 2 < bx + 8) vx = -vx;
            if (alexY + ALEX_H / 2 < by + 8) vy = -vy;
            f->x += vx;
            f->y += vy;
            bx = pos_px(f->x);
            by = pos_px(f->y);
        }
        /* Vira para o lado do Alex. */
        f->virado = (alexX < bx) ? 1 : 0;
        /* Animação (2 frames, 24 frames cada). */
        f->timerAnim++;
        if (f->timerAnim >= 24)
        {
            f->timerAnim = 0;
            f->frame = !f->frame;
        }
        if (f->spr)
        {
            s16 fr = f->virado
                ? (f->frame ? ITEM_FANTASMA_ESQ1 : ITEM_FANTASMA_ESQ0)
                : (f->frame ? ITEM_FANTASMA_DIR1 : ITEM_FANTASMA_DIR0);
            SPR_setAnimAndFrame(f->spr, fr >> 2, fr & 3);
            sx = bx - 8 - camX;
            sy = by - 8 - camY + WIN_OFF_Y;
            SPR_setPosition(f->spr, sx, sy);
            SPR_setVisibility(f->spr, VISIBLE);
        }
        /* Tocar o Alex mata (o fantasma não morre com o soco). */
        if (jog->estado != ALEX_MORTO && jog->timer_invencivel == 0 &&
            f->timerParado == 0 &&
            boxesOverlap(alexX, alexY, ALEX_W, ALEX_H, bx, by, 16, 16))
        {
            jog->estado = ALEX_MORTO;
            jog->timer_morte = 30;
            jog->vel_y = -0x300;
        }
    }
}

static void fantasmaRelease(void)
{
    u16 i;
    for (i = 0; i < MAX_FANTASMAS; i++)
    {
        if (fantasmas[i].spr)
        {
            SPR_releaseSprite(fantasmas[i].spr);
            fantasmas[i].spr = NULL;
        }
        fantasmas[i].ativo = 0;
    }
}

/* Efeito de quebrar um metatile: caixa "?" nasce o próximo item do
 * ciclo; bloco de saco nasce o saco de dinheiro. */

/* Destruicao: 4 pedacos voando (original: ENTITY_DEBRIS_*, vel.
 * $FF80 = -0,5 px/frame nos dois eixos, gravidade $0030). */
typedef struct { pos_t x, y; s16 vx, vy; u16 ativo; u16 fumaca; Sprite *spr; } Debris;
static Debris debris[16];
static void debrisSpawn(s16 mx, s16 my)
{
    static const s16 v[4][2] = {{-128,-128},{-128,128},{128,-128},{128,128}};
    u16 i, n = 0;
    for (i = 0; i < 16 && n < 4; i++)
    {
        Debris *d = &debris[i];
        if (d->ativo) continue;
        d->x = ((pos_t)(mx + (n & 1) * 8)) << 8;
        d->y = ((pos_t)(my + (n >> 1) * 8)) << 8;
        d->vx = v[n][0]; d->vy = v[n][1]; d->fumaca = 0;
        d->ativo = 40;
        if (d->spr) { SPR_releaseSprite(d->spr); d->spr = NULL; }
        if (!d->spr)
        {
            d->spr = SPR_addSprite(&spr_debris, -32, -32,
                                   TILE_ATTR(PAL2, 0, 0, 0));
        }
        n++;
    }
}
static void fumacaSpawn(s16 mx, s16 my)
{
    u16 i;
    for (i = 0; i < 16; i++)
    {
        Debris *d = &debris[i];
        if (d->ativo) continue;
        d->x = ((pos_t)(mx - 4)) << 8;
        d->y = ((pos_t)(my - 4)) << 8;
        d->vx = 0; d->vy = 0; d->fumaca = 1;
        d->ativo = 32;
        if (d->spr) { SPR_releaseSprite(d->spr); d->spr = NULL; }
        d->spr = SPR_addSprite(&spr_fumaca, -32, -32,
                               TILE_ATTR(PAL2, 0, 0, 0));
        if (d->spr) SPR_setVisibility(d->spr, VISIBLE);
        return;
    }
}
static void debrisUpdate(s16 camX, s16 camY)
{
    u16 i;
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
            if (d->ativo == 0) SPR_setVisibility(d->spr, HIDDEN);
            else
            {
                SPR_setVisibility(d->spr, VISIBLE);
                SPR_setPosition(d->spr, pos_px(d->x) - camX,
                                pos_px(d->y) - camY - 4 + WIN_OFF_Y);
            }
        }
    }
}

void blocoQuebradoEfeito(s16 mx, s16 my, u8 tile, Jogador *jog, u8 viaOnda)
{
    static const u8 ciclo[3] = {ITEM_TIPO_VIDA, ITEM_TIPO_BRACELETE,
                                ITEM_TIPO_FANTASMA};
    debrisSpawn(mx * 8, my * 8);
    if (tile == QBOX_TILE_TOP3)
    {
        /* Caixa amarela com estrela: dinheiro. */
        dinheiroSpawn(mx * 8, my * 8);
    }
    else if (tile == QBOX_TILE_TOP1)
    {
        /* Caixa amarela com caveira: Alex treme de medo. */
        if (!viaOnda) jog->timer_tremendo = 128;
    }
    else if (tile == QBOX_TILE_TOP2)
    {
        u8 tipo = ciclo[jog->indice_caixa % 3];
        jog->indice_caixa++;
        if (tipo == ITEM_TIPO_FANTASMA)
        {
            fantasmaSpawnExterno(mx * 8, my * 8);
        }
        else
            itemSpawn(tipo, mx * 8, my * 8);
    }
    else if (tile == 53)
    {
        dinheiroSpawn(mx * 8, my * 8);
    }
}

/* Onda de choque do bracelete (original: baserom _LABEL_48C5_ e
 * src/entities/shockwave.asm). Voa a $0400 (4,0 px/frame, 8.8);
 * quebra bloco quebrável ao tocar e CONTINUA voando (uma onda pode
 * quebrar uma fileira); some em parede sólida, em x < 12 ou x >= 244
 * (na tela) ou fora da tela. Inimigos morrem ao tocar a onda
 * (_LABEL_7D92_) e ela continua; o fantasma é imune (não está na
 * lista de inimigos, como no original). */
#define SHOCK_VEL 0x400

typedef struct {
    pos_t x, y; /* canto superior esquerdo da onda 8x8, em 8.8 */
    s16 vel_x;
    u16 ativo;
    u16 esquerda;
    Sprite *spr;
} Shockwave;

static Shockwave onda;

void shockwaveSpawn(s16 x, s16 y, u8 esquerda)
{
    onda.x = ((pos_t)x) << 8;
    onda.y = ((pos_t)y) << 8;
    onda.vel_x = esquerda ? -SHOCK_VEL : SHOCK_VEL;
    onda.ativo = 1;
    onda.esquerda = esquerda;
    if (!onda.spr)
    {
        onda.spr = SPR_addSprite(&spr_items, -32, -32,
                                 TILE_ATTR(PAL2, 0, 0, 0));
    }
    if (onda.spr)
    {
        s16 f = esquerda ? ITEM_SHOCK_ESQ : ITEM_SHOCK_DIR;
        SPR_setAnimAndFrame(onda.spr, f >> 2, f & 3);
    }
}

/* Definida no fim do arquivo (depois de inimigos[]/enemyGeom). */
static void shockwaveUpdate(Jogador *jog, s16 camX, s16 camY, u16 *score);

static void shockwaveRelease(void)
{
    if (onda.spr)
    {
        SPR_releaseSprite(onda.spr);
        onda.spr = NULL;
    }
    onda.ativo = 0;
}

static Inimigo inimigos[MAX_ENEMIES];
static u16 inimigosCount = 0;

/* Âncora da célula e caixa de colisão (relativas à célula 32x32). */
static void enemyGeom(u8 tipo, s16 *anchorX, s16 *anchorY,
                      s16 *boxX, s16 *boxY, s16 *boxW, s16 *boxH)
{
    switch (tipo)
    {
        case ENEMY_FISH:
            *anchorX = 8; *anchorY = 8;
            *boxX = 8; *boxY = 9; *boxW = 16; *boxH = 14;
            break;
        case ENEMY_KILLER:
            *anchorX = 6; *anchorY = 4;
            *boxX = 6; *boxY = 4; *boxW = 24; *boxH = 16;
            break;
        case ENEMY_MERMAN:
            *anchorX = 4; *anchorY = 0;
            *boxX = 5; *boxY = 0; *boxW = 21; *boxH = 32;
            break;
        case ENEMY_SCORPION:
            *anchorX = 4; *anchorY = 8;
            *boxX = 4; *boxY = 10; *boxW = 15; *boxH = 13;
            break;
        case ENEMY_FROG:
            *anchorX = 8; *anchorY = 8;
            *boxX = 8; *boxY = 8; *boxW = 15; *boxH = 15;
            break;
        default: /* pássaro */
            *anchorX = 8; *anchorY = 4;
            *boxX = 12; *boxY = 6; *boxW = 16; *boxH = 12;
            break;
    }
}

static s16 enemyBaseFrame(u8 tipo)
{
    switch (tipo)
    {
        case ENEMY_FISH: return ENEMY_FISH_L0;
        case ENEMY_KILLER: return ENEMY_KILLER_L0;
        case ENEMY_MERMAN: return ENEMY_MERMAN_L0;
        case ENEMY_SCORPION: return ENEMY_SCORPION_L0;
        case ENEMY_FROG: return ENEMY_FROG_STILL;
        default: return ENEMY_BIRD_L0;
    }
}

static u8 boxesOverlap(s16 ax, s16 ay, s16 aw, s16 ah,
                       s16 bx, s16 by, s16 bw, s16 bh)
{
    return (ax < bx + bw) && (ax + aw > bx) &&
           (ay < by + bh) && (ay + ah > by);
}

void inimigosInit(void)
{
    u16 i;
    inimigosCount = 0;
    for (i = 0; i < MAX_BOLHAS; i++)
    {
        bolhas[i].ativo = 0;
        bolhas[i].spr = NULL;
    }
    for (i = 0; i < MAX_DINHEIRO; i++)
    {
        sacos[i].ativo = 0;
        sacos[i].spr = NULL;
    }
    for (i = 0; i < MAX_ITENS; i++)
    {
        itens[i].ativo = 0;
        itens[i].spr = NULL;
    }
    for (i = 0; i < MAX_FANTASMAS; i++)
    {
        fantasmas[i].ativo = 0;
        fantasmas[i].spr = NULL;
    }
    onda.ativo = 0;
    onda.spr = NULL;
    {
        const EntidadeSpawn *ents = (lvl_atual == 2)
            ? level2_entidades : level1_entidades;
        u16 nEnts = (lvl_atual == 2)
            ? (u16)(sizeof(level2_entidades) / sizeof(level2_entidades[0]))
            : (u16)(sizeof(level1_entidades) / sizeof(level1_entidades[0]));
        for (i = 0; i < nEnts; i++)
        {
            u8 tipo = ents[i].tipo;
            s16 ax, ay, bx, by, bw, bh;
            Inimigo *e;
            if (tipo == 5 || tipo == 8) continue; /* objetivo */
            if (inimigosCount >= MAX_ENEMIES) break;
            e = &inimigos[inimigosCount];
            enemyGeom(tipo, &ax, &ay, &bx, &by, &bw, &bh);
            e->x = ((pos_t)(ents[i].x - ax)) << 8;
            e->y = ((pos_t)(ents[i].y - ay)) << 8;
            e->baseY = e->y;
            e->tipo = tipo;
            e->ativo = 1;
            e->virado = (tipo == ENEMY_BIRD_R) ? 1 : 0;
            e->frame = 0;
            e->animTimer = 0;
            e->timerBolha = 0;
            e->bolhaIdx = 0;
            e->vel_y = 0;
            e->timer = 16;
            switch (tipo)
            {
                case ENEMY_FISH: e->vel_x = -0x60; break;
                case ENEMY_KILLER: e->vel_x = -0xA0; break;
                case ENEMY_MERMAN: e->vel_x = 0; break;
                case ENEMY_FROG: e->vel_x = 0; break;
                default: e->vel_x = (tipo == ENEMY_BIRD_R) ? 0x80 : -0x80; break;
            }
            /* Sprite so e alocado quando o inimigo entra na tela
             * (a fase 2 tem 35 inimigos; 32x32 = 16 tiles cada). */
            e->spr = NULL;
            inimigosCount++;
        }
    }
}

void inimigosRelease(void)
{
    u16 i;
    bolhasRelease();
    dinheiroRelease();
    itemRelease();
    fantasmaRelease();
    shockwaveRelease();
    for (i = 0; i < inimigosCount; i++)
    {
        if (inimigos[i].spr)
        {
            SPR_releaseSprite(inimigos[i].spr);
            inimigos[i].spr = NULL;
        }
    }
    inimigosCount = 0;
}

/* Esconde/mostra todos os sprites de inimigos, bolhas e sacos sem
 * tocar no estado deles (p/ a tela de mapa de pausa: o jogo congela
 * mas os inimigos voltam exatamente como estavam ao sair do mapa). */
void inimigosSetVisible(u8 vis)
{
    u16 i;
    for (i = 0; i < MAX_BOLHAS; i++)
        if (bolhas[i].spr) SPR_setVisibility(bolhas[i].spr, vis);
    for (i = 0; i < MAX_DINHEIRO; i++)
        if (sacos[i].spr) SPR_setVisibility(sacos[i].spr, vis);
    for (i = 0; i < MAX_ITENS; i++)
        if (itens[i].spr) SPR_setVisibility(itens[i].spr, vis);
    for (i = 0; i < MAX_FANTASMAS; i++)
        if (fantasmas[i].spr) SPR_setVisibility(fantasmas[i].spr, vis);
    if (onda.spr) SPR_setVisibility(onda.spr, vis);
    for (i = 0; i < inimigosCount; i++)
        if (inimigos[i].spr) SPR_setVisibility(inimigos[i].spr, vis);
}

void inimigosUpdate(Jogador *jog, s16 camX, s16 camY, u16 *score)
{
    u16 i;
    s16 alexX = pos_px(jog->x);
    s16 alexY = pos_px(jog->y);
    s16 px, py, pw, ph;
    u8 socoAtivo = jogadorCaixaSoco(jog, &px, &py, &pw, &ph);
    debrisUpdate(camX, camY);

    for (i = 0; i < inimigosCount; i++)
    {
        Inimigo *e = &inimigos[i];
        s16 ax, ay, bx, by, bw, bh;
        s16 ex, ey;
        s16 sx, sy;
        u16 naTela;

        if (!e->ativo)
        {
            if (e->spr)
            {
                SPR_releaseSprite(e->spr);
                e->spr = NULL;
            }
            continue;
        }

        ex = pos_px(e->x);
        ey = pos_px(e->y);
        naTela = (ex > camX - 64) && (ex < camX + 320 + 64) &&
                 (ey > camY - 64) && (ey < camY + 224 + 64);

        if (naTela && !e->spr)
        {
            s16 f = enemyBaseFrame(e->tipo);
            e->spr = SPR_addSprite(&spr_enemies, -32, -32,
                                   TILE_ATTR(PAL2, 0, 0, 0));
            if (e->spr)
            {
                SPR_setAnimAndFrame(e->spr, f >> 2, f & 3);
                SPR_setHFlip(e->spr, e->virado);
            }
        }
        else if (!naTela && e->spr)
        {
            SPR_releaseSprite(e->spr);
            e->spr = NULL;
        }

        if (naTela)
        {
            e->animTimer++;
            enemyGeom(e->tipo, &ax, &ay, &bx, &by, &bw, &bh);

            if (e->tipo == ENEMY_KILLER)
            {
                /* Original: nada em onda senoidal (highSine). */
                static const s16 onda[16] = {0,-3,-6,-8,-9,-8,-6,-3,
                                             0,3,6,8,9,8,6,3};
                e->y = e->baseY + (onda[(e->animTimer >> 2) & 15] << 8);
            }
            if (e->tipo == ENEMY_MERMAN)
            {
                /* Balança na água (+-3 px). */
                {
                    static const s16 bob[16] = {0,-2,-4,-6,-7,-8,-7,-6,
                                                -4,-2,0,2,4,6,7,8};
                    e->y = e->baseY + (bob[(e->animTimer >> 3) & 15] << 8);
                }
                /* Solta bolhas a cada 192 frames (original: battleDecision
                 * $C0). Até 5 bolhas por leva, com velocidades da tabela. */
                e->timerBolha++;
                if (e->timerBolha >= MERMAN_BOLHA_INTERVALO)
                {
                    u16 k;
                    e->timerBolha = 0;
                    XGM2_playPCM(sfx_bolhas, sizeof(sfx_bolhas),
                                 SOUND_PCM_CH2);
                    for (k = 0; k < 5; k++)
                    {
                        bolhaSpawn(ex + 12, ey + 8, e->bolhaIdx);
                        e->bolhaIdx++;
                    }
                }
            }
            else if (e->tipo == ENEMY_FROG)
            {
                /* Sapo (entity0x2F + jumpingUpdater): parado 16
                 * frames, pula reto (ySpeed $FE80, gravidade +$0008),
                 * pousa e repete. Nao anda na horizontal. */
                if (e->vel_y == 0 && e->y == e->baseY)
                {
                    if (e->timer > 0) e->timer--;
                    else
                    {
                        e->vel_y = -0x180;
                        e->timer = 16;
                    }
                }
                else
                {
                    e->vel_y += 8;
                    e->y += e->vel_y;
                    if (e->vel_y > 0 && e->y >= e->baseY)
                    {
                        e->y = e->baseY;
                        e->vel_y = 0;
                    }
                }
            }
            else
            {
                /* Anda/voa; vira ao bater na parede. O escorpiao
                 * tambem vira na beirada (sem chao na frente). */
                pos_t nx = e->x + e->vel_x;
                s16 cx = pos_px(nx) + bx;
                s16 cy = pos_px(e->y) + by;
                s16 frente = (e->vel_x > 0) ? (cx + bw) : cx;
                if (levelSolidAtPx(frente, cy + 2) ||
                    levelSolidAtPx(frente, cy + bh - 2) ||
                    (e->tipo == ENEMY_SCORPION &&
                     !levelSolidAtPx(frente, cy + bh + 2)))
                {
                    e->vel_x = -e->vel_x;
                    e->virado = !e->virado;
                    if (e->spr) SPR_setHFlip(e->spr, e->virado);
                }
                else
                {
                    e->x = nx;
                }
            }

            /* Animação (2 frames, 16 frames cada; sapo: parado/pulo). */
            if (e->spr)
            {
                s16 f;
                if (e->tipo == ENEMY_FROG)
                    f = (e->y != e->baseY) ? ENEMY_FROG_JUMP
                                           : ENEMY_FROG_STILL;
                else
                {
                    e->frame = (e->animTimer >> 4) & 1;
                    f = enemyBaseFrame(e->tipo) + e->frame;
                }
                SPR_setAnimAndFrame(e->spr, f >> 2, f & 3);
            }

            /* Colisão com o Alex. */
            ex = pos_px(e->x);
            ey = pos_px(e->y);
            if (jog->estado != ALEX_MORTO && jog->timer_invencivel == 0 &&
                boxesOverlap(alexX, alexY, ALEX_W, ALEX_H,
                             ex + bx, ey + by, bw, bh))
            {
                if (socoAtivo && boxesOverlap(px, py, pw, ph,
                                              ex + bx, ey + by, bw, bh))
                {
                    /* Soco mata o inimigo. */
                    e->ativo = 0;
                    if (e->spr) SPR_setVisibility(e->spr, HIDDEN);
                    *score += 200;
                    fumacaSpawn(ex, ey);
                XGM2_playPCM(sfx_fumaca, sizeof(sfx_fumaca),
                             SOUND_PCM_CH2);
                    XGM2_playPCM(sfx_fumaca, sizeof(sfx_fumaca),
                                 SOUND_PCM_CH2);
                }
                else
                {
                    /* Tocar o inimigo mata o Alex. */
                    jog->estado = ALEX_MORTO;
                    jog->timer_morte = 30;
                    jog->vel_y = -0x300;
                }
            }
            else if (socoAtivo && boxesOverlap(px, py, pw, ph,
                                               ex + bx, ey + by, bw, bh))
            {
                e->ativo = 0;
                if (e->spr) SPR_setVisibility(e->spr, HIDDEN);
                *score += 200;
                fumacaSpawn(ex, ey);
                XGM2_playPCM(sfx_fumaca, sizeof(sfx_fumaca),
                             SOUND_PCM_CH2);
            }
        }

        /* Posiciona o sprite (ou esconde fora da tela). */
        if (e->spr)
        {
            if (naTela && e->ativo)
            {
                sx = ex - camX;
                /* +WIN_OFF_Y: a janela do nível começa na linha 2 do
                 * nametable (ver level.h); sem ele o sprite flutua
                 * 16 px acima do chão. */
                sy = ey - camY + WIN_OFF_Y;
                SPR_setPosition(e->spr, sx, sy);
                SPR_setVisibility(e->spr, VISIBLE);
            }
            else
            {
                SPR_setVisibility(e->spr, HIDDEN);
            }
        }
    }

    bolhasUpdate(jog, camX, camY);
    dinheiroUpdate(jog, camX, camY);
    itemUpdate(jog, camX, camY);
    fantasmaUpdate(jog, camX, camY);
    shockwaveUpdate(jog, camX, camY, score);
}

/* Onda de choque do bracelete (original: baserom _LABEL_48C5_ e
 * src/entities/shockwave.asm). Voa a $0400 (4,0 px/frame, 8.8);
 * quebra bloco quebrável ao tocar e CONTINUA voando (uma onda pode
 * quebrar uma fileira); some em parede sólida, em x < 12 ou x >= 244
 * (na tela) ou fora da tela. Inimigos morrem ao tocar a onda
 * (_LABEL_7D92_) e ela continua; o fantasma é imune (não está na
 * lista de inimigos, como no original). */
static void shockwaveUpdate(Jogador *jog, s16 camX, s16 camY, u16 *score)
{
    s16 bx, by, sx, sy;
    if (!onda.ativo)
    {
        if (onda.spr) SPR_setVisibility(onda.spr, HIDDEN);
        return;
    }
    onda.x += onda.vel_x;
    bx = pos_px(onda.x);
    by = pos_px(onda.y);
    /* Some em x < 12 ou x >= 244 (na tela, original) ou fora da tela. */
    if (bx - camX < 12 || bx - camX >= 244 ||
        by < camY - 32 || by > camY + 224 + 32)
    {
        onda.ativo = 0;
        if (onda.spr) SPR_setVisibility(onda.spr, HIDDEN);
        return;
    }
    /* Bloco no centro da onda (8x8): quebrável quebra e a onda
     * continua; sólido não-quebrável destrói a onda. */
    if (levelBreakableAtPx(bx + 4, by + 4))
    {
        s16 tx = (bx + 4) >> 3, ty = (by + 4) >> 3;
        s16 mx = tx & ~1, my = ty & ~1;
        u8 tile = levelTileAt(mx, my);
        levelBreakMetatile(tx, ty);
        blocoQuebradoEfeito(mx, my, tile, jog, 1);
    }
    else if (levelSolidAtPx(bx + 4, by + 4))
    {
        onda.ativo = 0;
        if (onda.spr) SPR_setVisibility(onda.spr, HIDDEN);
        return;
    }
    /* Inimigos morrem ao tocar a onda (+200, como o soco). */
    {
        u16 i;
        for (i = 0; i < inimigosCount; i++)
        {
            Inimigo *e = &inimigos[i];
            s16 ax, ay, ex, ey, bw, bh;
            if (!e->ativo) continue;
            enemyGeom(e->tipo, &ax, &ay, &ex, &ey, &bw, &bh);
            ex = pos_px(e->x) + ex;
            ey = pos_px(e->y) + ey;
            if (boxesOverlap(bx, by, 8, 8, ex, ey, bw, bh))
            {
                e->ativo = 0;
                if (e->spr) SPR_setVisibility(e->spr, HIDDEN);
                *score += 200;
                fumacaSpawn(ex, ey);
                XGM2_playPCM(sfx_fumaca, sizeof(sfx_fumaca),
                             SOUND_PCM_CH2);
            }
        }
    }
    if (onda.spr)
    {
        /* A onda 8x8 está centralizada na célula 32x32 (offset 12,12). */
        sx = bx - 12 - camX;
        sy = by - 12 - camY + WIN_OFF_Y;
        SPR_setPosition(onda.spr, sx, sy);
        SPR_setVisibility(onda.spr, VISIBLE);
    }
}
