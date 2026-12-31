#include "enemies_internal.h"

extern u8 demoAtiva;
#include "game_state.h"

Inimigo inimigos[MAX_ENEMIES];

/* Armadilha $16: passos = dado do descritor (castelo 11: 3;
 * Janken telas 9/12: 6, 17/24/25: 4, 38: 2). Descritor do
 * original e tipo,Y,X,dado: o chao que abre fica logo abaixo
 * da entidade (y+16), nas 6 armadilhas do Janken e na do
 * castelo 11. */
static u16 trapPassos(s16 bx)
{
    if (lvl_atual != 16) return 3;
    if (bx == 380 || bx == 1148) return 6;  /* telas 9/12 */
    if (bx == 696) return 2;                /* tela 38 */
    return 4;
}
static s16 trapChaoTy(s16 bx, s16 by)
{
    (void)bx;
    return (by >> 3) + 2;
}
u16 inimigosCount = 0;
static u8 touroMorto = 0;
static u16 touroMorteTimer = 0; /* fumaca $43 do boi: anciao so depois dela (m471) */
u8 inimigosTouroMorto(void) { return touroMorto; }
static u8 ursoMorto = 0;
static u16 ursoMorteTimer = 0;
static s16 ursoMortoX = 0, ursoMortoY = 0;
u8 inimigosUrsoMorto(void) { return ursoMorto; }
void inimigosUrsoPos(s16 *x, s16 *y) { *x = ursoMortoX; *y = ursoMortoY; }
/* Pontos por tipo (m445): tabela entityPoints do original
 * (earnEntityPoints le entityPoints-1+tipo; os comentarios da
 * tabela estao deslocados de 1 -- vale o indice real: chefe
 * $1D-$1F=2000, morcego $20=400, merman $23=600, polvo $24=600,
 * urso via $4A=800, touro $46/$48=600, peixe assassino
 * $2E/$35=400, cavalo-marinho $31/$32=400, macaco $2A=400,
 * daruman $55=400, resto matavel=200). Segmento de polvo nao
 * pontua: os 600 vao 1x ao derrotar o polvo (gameplay.c).
 * Na demo nao pontua (addScore retorna com v_inputFlags $20). */
u16 inimigosPontos(u8 tipo)
{
    if (demoAtiva) return 0;
    switch (tipo)
    {
        case ENEMY_MERMAN: return 600;
        case ENEMY_KILLER: case ENEMY_SEAHORSE: case ENEMY_BAT:
        case ENEMY_MONKEY: case ENEMY_DARUMAN: return 400;
        case ENEMY_OCTOPUS: return 0;
        default: return 200;
    }
}

/* Urso ($25-$28): 8 socos (unknown5, _LABEL_54DF_); morre virando
 * fumaca de chefe ($43: 4 quadros x 16 frames) e so entao onigiri
 * (killOpponent, 800 pontos do tipo $4A -- m445, era 600). */
void inimigosUrsoSoco(Inimigo *e, u16 *score)
{
    e->timer++;
    /* Excecao do Henrique (m475): com a arma levantada
     * (frame 2/3, animTimer < 32), 3 socos seguidos fazem o
     * urso golpeiar ao voltar do recuo (_pad = 2). No
     * original (entity0x27/0x28 -> $4A, flags zeradas) cada
     * soco reinicia o levantado e socando sem parar o golpe
     * nunca sai -- ele achou facil demais (8 socos de graca).
     * bolhaIdx conta os socos seguidos no levantado; zera
     * quando o golpe sai (animTimer 32) ou soco fora dele. */
    if (e->frame >= 2 && e->animTimer < 32) e->bolhaIdx++;
    else e->bolhaIdx = 0;
    /* $4A: recua 8f a +- $100 (inverte o sentido), sem matar
     * o Alex nem levar outro golpe nesse respiro. */
    e->vel_x = (e->vel_x < 0) ? 0x100 : -0x100;
    e->timerBolha = 8;
    e->_pad = 1; /* $4A: quadro congelado; ao voltar, anim reinicia */
    if (e->bolhaIdx >= 3) { e->bolhaIdx = 0; e->_pad = 2; }
    XGM2_playPCM(sfx_fumaca, sizeof(sfx_fumaca), SOUND_PCM_CH2);
    if (e->timer >= 8)
    {
        e->ativo = 0; ursoMorteTimer = 64; if (!demoAtiva) *score += 800;
        ursoMortoX = pos_px(e->x) + 16; ursoMortoY = pos_px(e->y) + 24;
        if (e->spr) SPR_setVisibility(e->spr, HIDDEN);
        fumacaSpawnDuracao(pos_px(e->x) + 16, pos_px(e->y) + 16, 64);
        XGM2_playPCM(sfx_chefe_derrotado, sizeof(sfx_chefe_derrotado),
                     SOUND_PCM_CH3);
    }
}
static u8 eggleLivre = 0;
/* Carta p/ Nibana ($52 dado 2): no original ela so existe
 * depois de salvar o Egle. A flag _RAM_D802_ nasce setada ao
 * completar a fase 10 (levelCompleted, v_level=$0A) e a
 * entidade da carta se destroi enquanto ela estiver setada
 * (entity0x52); salvar o Egle ($51 dado 1) limpa a flag
 * (res 0,(_RAM_D802_)) e so ai a carta aparece/pega. */
static u8 cartaLiberada = 0;
void inimigosEgleLivre(u8 livre)
{
    eggleLivre = livre;
    if (livre) cartaLiberada = 1;
}
void inimigosResetCarta(void) { eggleLivre = 0; cartaLiberada = 0; }
/* Boca do Egle so mexe durante o dialogo preto (m235): fora
 * dele fica o frame de boca fechada. O dialogo retorna antes
 * do inimigosUpdate, entao o frame e avancado daqui. */
void inimigosEgleBoca(u16 timer)
{
    u16 i;
    for (i = 0; i < inimigosCount; i++)
        if (inimigos[i].tipo == ENEMY_PRINCE && inimigos[i].spr)
        {
            s16 f = PRINCE_TALK0 + ((timer >> 4) & 1);
            SPR_setAnimAndFrame(inimigos[i].spr, f >> 2, f & 3);
            inimigos[i].sprFrame = -1; /* cache do loop (m284) */
        }
}
/* Boca do anciao ($50): updateEntity0x50 fixa o descritor
 * _DATA_802F_ (boca fechada) fora da caixa; so o estado de
 * textbox anima _DATA_802A_ (802F/8043), timer $0A. */
void inimigosAnciaoBoca(u16 timer)
{
    u16 i;
    for (i = 0; i < inimigosCount; i++)
        if (inimigos[i].tipo == ENEMY_ELDER && inimigos[i].spr)
        {
            s16 f = ENEMY_ELDER_0 + ((timer / 10) & 1);
            SPR_setAnimAndFrame(inimigos[i].spr, f >> 2, f & 3);
            inimigos[i].sprFrame = -1;
        }
}
static u8 temTelepatia = 0; /* v_hasTelepathyBall do original */
u8 inimigosTemTelepatia(void) { return temTelepatia; }
void inimigosLimparTelepatia(void) { temTelepatia = 0; }
void inimigosDarTelepatia(void) { temTelepatia = 1; }
/* Touro ($46-$49): 8 socos. A cada soco recua na velocidade
 * atual pelo tempo de _DATA_5D7E_ (64,56,51,46,42,39,36f),
 * depois retoma o sentido somando $10,$20,...$70 de forma
 * acumulada: $80->$90->$B0->$E0->$120->$170->$1D0->$240.
 * frame = recuo restante; _pad = incremento pendente. */
void inimigosTouroSoco(Inimigo *e, u16 *score)
{
    e->timer++;
    XGM2_playPCM(sfx_fumaca, sizeof(sfx_fumaca), SOUND_PCM_CH2);
    if (e->timer >= 8)
    {
        e->ativo = 0; touroMorteTimer = 64; if (!demoAtiva) *score += 600;
        if (e->spr) SPR_setVisibility(e->spr, HIDDEN);
        fumacaSpawnDuracao(pos_px(e->x) + 8, pos_px(e->y), 64);
        /* _LABEL_555C_: SOUND_BOSS_DEFEATED $95 (m445) */
        XGM2_playPCM(sfx_chefe_derrotado, sizeof(sfx_chefe_derrotado),
                     SOUND_PCM_CH3);
    }
    else
    {
        static const u8 recuo[7] = {64, 56, 51, 46, 42, 39, 36};
        e->frame = recuo[e->timer - 1];
        e->_pad = (u16)(e->timer << 4);
        e->timerBolha = e->frame;
        e->vel_x = -e->vel_x; /* recuo; sprite mantem o sentido */
    }
}

void enemyGeom(u8 tipo, s16 *anchorX, s16 *anchorY,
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
        case ENEMY_SCORPION_JUMP:
            *anchorX = 4; *anchorY = 8;
            *boxX = 4; *boxY = 10; *boxW = 15; *boxH = 13;
            break;
        case ENEMY_FROG:
            *anchorX = 8; *anchorY = 12;
            *boxX = 8; *boxY = 12; *boxW = 15; *boxH = 15;
            break;
        case ENEMY_SEAHORSE:
            *anchorX = 8; *anchorY = 8;
            *boxX = 10; *boxY = 8; *boxW = 12; *boxH = 16;
            break;
        case ENEMY_FLAME:
            *anchorX = 8; *anchorY = 8;
            *boxX = 9; *boxY = 8; *boxW = 14; *boxH = 16;
            break;
        case ENEMY_FLYFISH:
            *anchorX = 8; *anchorY = 8;
            *boxX = 8; *boxY = 8; *boxW = 16; *boxH = 16;
            break;
        case ENEMY_DARUMAN:
            *anchorX = 8; *anchorY = 8;
            *boxX = 8; *boxY = 6; *boxW = 16; *boxH = 16;
            break;
        case ENEMY_CIRCFLAME:
            *anchorX = 8; *anchorY = 8;
            *boxX = 9; *boxY = 8; *boxW = 14; *boxH = 16;
            break;
        case ENEMY_OX:
            *anchorX = 4; *anchorY = 4;
            *boxX = 4; *boxY = 6; *boxW = 32; *boxH = 22;
            break;
        case ENEMY_ELDER:
            *anchorX = 8; *anchorY = 8;
            *boxX = 8; *boxY = 0; *boxW = 16; *boxH = 24;
            break;
        case ENEMY_BAT:
            *anchorX = 8; *anchorY = 4;
            *boxX = 8; *boxY = 4; *boxW = 16; *boxH = 8;
            break;
        case ENEMY_ROCK:
            *anchorX = 8; *anchorY = 4;
            *boxX = 8; *boxY = 5; *boxW = 16; *boxH = 15;
            break;
        case ENEMY_TELEPATHY:
            *anchorX = 8; *anchorY = 4;
            *boxX = 8; *boxY = 4; *boxW = 16; *boxH = 16;
            break;
        case ENEMY_MONKEY:
            *anchorX = 8; *anchorY = 4;
            *boxX = 9; *boxY = 4; *boxW = 14; *boxH = 23;
            break;
        case ENEMY_BEAR:
            /* Caixa de ataque $A8 do original (isAlexAttackingEntity
             * troca unknown2 p/ $A8): corpo x+16..40, y..48.
             * A caixa que mata o Alex e outra, so a ponta do
             * facao (ver colisao abaixo). */
            *anchorX = 0; *anchorY = 0;
            *boxX = 16; *boxY = 0; *boxW = 24; *boxH = 48;
            break;
        case ENEMY_LEAF:
            *anchorX = 8; *anchorY = 4;
            *boxX = 8; *boxY = 5; *boxW = 8; *boxH = 6;
            break;
        case ENEMY_PLANT:
            /* _DATA_856E_ (32x48, folha propria): caixa do
             * original $9C em _DATA_91D0_: x+1,y+1,7x8. */
            *anchorX = 0; *anchorY = 0;
            *boxX = 1; *boxY = 1; *boxW = 7; *boxH = 8;
            break;
        case ENEMY_CLOUD:
            /* _DATA_85D5_ nuvem sem caixa ($00); raio $41 caixa
             * $BC/$C0/$C4: x+8,y,8x64/120/168 (ajustada na
             * colisao conforme o frame do raio). */
            *anchorX = 0; *anchorY = 0;
            *boxX = 8; *boxY = 0; *boxW = 8; *boxH = 168;
            break;
        case ENEMY_FLAME_STILL:
            *anchorX = 8; *anchorY = 4;
            *boxX = 9; *boxY = 4; *boxW = 14; *boxH = 16;
            break;
        case ENEMY_LIFE_ITEM:
        case ENEMY_POWDER_ITEM:
        case ENEMY_LETTER:
            *anchorX = 8; *anchorY = 4;
            *boxX = 8; *boxY = 4; *boxW = 16; *boxH = 16;
            break;
        case ENEMY_PRINCE:
            /* Descritores _DATA_830B_/_8331_: jaula y 0..31 e
             * pes y 24..31 a partir da entidade (spawn y=$90,
             * chao em $B0); ancora (8,4) deixava 4px flutuando
             * acima do chao (m235). */
            *anchorX = 8; *anchorY = 0;
            *boxX = 8; *boxY = 0; *boxW = 24; *boxH = 32;
            break;
        case ENEMY_SPIKE_BLOCK:
        case ENEMY_BIG_BLOCK:
        case ENEMY_SPIKE_TRAP:
        /* $12/$13 tambem: sem isto caiam na ancora padrao
         * (8,4), o padrao descia 2 tiles a esquerda e a
         * barra $13 bloqueava no pilar esquerdo sem descer
         * (m274; destino original = x/y do descritor). */
        case ENEMY_MOVING_COL:
        case ENEMY_MOVING_BAR:
            *anchorX = 0; *anchorY = 0;
            *boxX = 0; *boxY = 0; *boxW = 16; *boxH = 16;
            break;
        case ENEMY_OCTOPUS:
            *anchorX = 12; *anchorY = 12;
            *boxX = 12; *boxY = 12; *boxW = 8; *boxH = 8;
            break;
        default:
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
        case ENEMY_SCORPION:
        case ENEMY_SCORPION_JUMP: return ENEMY_SCORPION_L0;
        case ENEMY_FROG: return ENEMY_FROG_STILL;
        case ENEMY_SEAHORSE: return ENEMY_SEAHORSE_L0;
        case ENEMY_FLAME: return ENEMY_FLAME_L0;
        case ENEMY_OCTOPUS: return ENEMY_OCTOPUS_0;
        case ENEMY_FLYFISH: return ENEMY_FLYFISH_L0;
        case ENEMY_DARUMAN: return ENEMY_DARUMAN_L0;
        case ENEMY_CIRCFLAME: return ENEMY_FLAME_L0;
        case ENEMY_ELDER: return ENEMY_ELDER_0;
        case ENEMY_BAT: return ENEMY_BAT_L0;
        case ENEMY_ROCK: return ENEMY_ROCK_0;
        case ENEMY_TELEPATHY: return ITEM_TELEPATHY;
        case ENEMY_MONKEY: return 0;
        case ENEMY_LEAF: return FRAME_LEAF;
        case ENEMY_PLANT: return ENEMY_PLANT_0;
        case ENEMY_CLOUD: return ENEMY_CLOUD_0;
        case ENEMY_FLAME_STILL: return ENEMY_FLAME_STILL_L0;
        case ENEMY_LIFE_ITEM: return ITEM_LIFE_CASTLE;
        case ENEMY_POWDER_ITEM: return ITEM_POWDER;
        case ENEMY_LETTER: return ITEM_LETTER;
        case ENEMY_PRINCE: return PRINCE_CAGED;
        case ENEMY_BEAR: return 0;
        default: return ENEMY_BIRD_L0;
    }
}

void inimigosInit(void)
{
    const EntidadeSpawn *ents = (lvl_atual == 17) ? level17_entidades
        : (lvl_atual == 16) ? level16_entidades
        : (lvl_atual == 15) ? level15_entidades
        : (lvl_atual == 14) ? level1_entidades /* nEnts=0 abaixo, nunca lido (m445) */
        : (lvl_atual == 13) ? level13_entidades
        : (lvl_atual == 12) ? level12_entidades
        : (lvl_atual == 11) ? level11_entidades
        : (lvl_atual == 10) ? level10_entidades
        : (lvl_atual == 9) ? level9_entidades
        : (lvl_atual == 8) ? level8_entidades
        : (lvl_atual == 7) ? level7_entidades
        : (lvl_atual == 6) ? level6_entidades
        : (lvl_atual == 5) ? level5_entidades
        : (lvl_atual == 4) ? level4_entidades
        : (lvl_atual == 3) ? level3_entidades
        : (lvl_atual == 2) ? level2_entidades : level1_entidades;
    u16 nEnts = (lvl_atual == 17)
        ? (u16)(sizeof(level17_entidades) / sizeof(level17_entidades[0]))
        : (lvl_atual == 16)
        ? (u16)(sizeof(level16_entidades) / sizeof(level16_entidades[0]))
        : (lvl_atual == 15)
        ? (u16)(sizeof(level15_entidades) / sizeof(level15_entidades[0]))
        : (lvl_atual == 14) ? 0
        : (lvl_atual == 13)
        ? (u16)(sizeof(level13_entidades) / sizeof(level13_entidades[0]))
        : (lvl_atual == 12)
        ? (u16)(sizeof(level12_entidades) / sizeof(level12_entidades[0]))
        : (lvl_atual == 11)
        ? (u16)(sizeof(level11_entidades) / sizeof(level11_entidades[0]))
        : (lvl_atual == 10)
        ? (u16)(sizeof(level10_entidades) / sizeof(level10_entidades[0]))
        : (lvl_atual == 9)
        ? (u16)(sizeof(level9_entidades) / sizeof(level9_entidades[0]))
        : (lvl_atual == 8)
        ? (u16)(sizeof(level8_entidades) / sizeof(level8_entidades[0]))
        : (lvl_atual == 7)
        ? (u16)(sizeof(level7_entidades) / sizeof(level7_entidades[0]))
        : (lvl_atual == 6)
        ? (u16)(sizeof(level6_entidades) / sizeof(level6_entidades[0]))
        : (lvl_atual == 5)
        ? (u16)(sizeof(level5_entidades) / sizeof(level5_entidades[0]))
        : (lvl_atual == 4)
        ? (u16)(sizeof(level4_entidades) / sizeof(level4_entidades[0]))
        : (lvl_atual == 3)
        ? (u16)(sizeof(level3_entidades) / sizeof(level3_entidades[0]))
        : (lvl_atual == 2)
        ? (u16)(sizeof(level2_entidades) / sizeof(level2_entidades[0]))
        : (u16)(sizeof(level1_entidades) / sizeof(level1_entidades[0]));
    u16 i;
    u16 polvoSeg = 0;

    inimigosCount = 0;
    eggleLivre = cartaLiberada; /* Egle ja salvo continua livre apos respawn */
    touroMorto = 0;
    touroMorteTimer = 0;
    ursoMorto = 0;
    ursoMorteTimer = 0;
    bolhasInit();
    dinheiroInit();
    itemInit();
    fantasmaInit();
    shockwaveInit();
    capsulaInit();
    debrisInit();

    for (i = 0; i < nEnts; i++)
    {
        u8 tipo = ents[i].tipo;
        s16 ax, ay, bx, by, bw, bh;
        Inimigo *e;
        if (tipo == 5 || tipo == 8) continue;
        if (inimigosCount >= MAX_ENEMIES) break;
        e = &inimigos[inimigosCount++];
        enemyGeom(tipo, &ax, &ay, &bx, &by, &bw, &bh);
        e->gax = ax; e->gay = ay; e->gbx = bx; e->gby = by;
        e->gbw = bw; e->gbh = bh; e->sprFrame = -1; e->sprVis = 0xFFFF;
        e->sprX = -999; e->sprY = -999;
        { s16 by0 = ents[i].y - ay;
          s16 chaoY = (tipo == ENEMY_SPIKE_TRAP)
                      ? (trapChaoTy(ents[i].x - ax, by0) << 3) : by0;
          e->telaX = (ents[i].x - ax) >> 8;
          e->telaY = (chaoY >= 960) ? 5 : (chaoY >= 768) ? 4 :
                     (chaoY >= 576) ? 3 : (chaoY >= 384) ? 2 :
                     (chaoY >= 192) ? 1 : 0; }
        e->x = ((pos_t)(ents[i].x - ax)) << 8;
        e->y = ((pos_t)(ents[i].y - ay)) << 8;
        e->baseX = e->x;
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
            case ENEMY_MERMAN:
                e->vel_x = 0; e->vel_y = -0x40; /* updateMerman: ySpeed $FFC0, sobe primeiro */
                e->timer = 0; e->frame = 0; e->_pad = 0;
                break;
            case ENEMY_FROG:
            case ENEMY_OCTOPUS: e->vel_x = 0; break;
            case ENEMY_SEAHORSE:
            case ENEMY_FLAME: e->vel_x = -0x80; break;
            case ENEMY_DARUMAN: e->vel_x = -0x80; e->vel_y = -0x100; break;
            case ENEMY_OX: e->vel_x = -0x80; e->timer = 0; e->frame = 0; e->_pad = 0; break; /* timer = socos */
            /* Urso $25: anda p/ esquerda a -$A0; timer = socos,
             * frame = estado (0 anda esq, 1 anda dir, 2 empina
             * esq, 3 empina dir). Macaco $2A: parado, timer =
             * contagem p/ jogar a folha (anim $40 x2 frames). */
            case ENEMY_BEAR: e->vel_x = -0xA0; e->timer = 0; e->_pad = 0; break;
            case ENEMY_MONKEY: e->vel_x = 0; e->timer = 64; break;
            case ENEMY_CIRCFLAME:
            case ENEMY_ELDER:
            case ENEMY_TELEPATHY:
            case ENEMY_LIFE_ITEM:
            case ENEMY_POWDER_ITEM:
            case ENEMY_LETTER:
            case ENEMY_PRINCE:
            case ENEMY_FLAME_STILL: e->vel_x = 0; break;
            /* $12/$13 -> $14: dado = atraso inicial, periodo
             * unknown7 = 10/30 frames por linha descida. */
            case ENEMY_MOVING_COL:
                e->vel_x = 0; e->frame = 10;
                e->timer = (ents[i].x == 804) ? 0xB6 : (ents[i].x == 948) ? 0x79 :
                           (ents[i].x == 1348) ? 0x3C : 0x79;
                break;
            case ENEMY_MOVING_BAR:
                e->vel_x = 0; e->frame = 30;
                e->timer = (ents[i].x == 820) ? 0xF0 : 0xF2;
                break;
            /* Blocos moveis do castelo: timer = atraso inicial
             * (dado do descritor), frame = periodo de descida. */
            case ENEMY_SPIKE_BLOCK:
                e->vel_x = 0; e->frame = 15;
                e->timer = (ents[i].x == 288) ? 1 : (ents[i].x == 320) ? 32 :
                           (ents[i].x == 352) ? 63 : (ents[i].x == 384) ? 34 : 5;
                break;
            case ENEMY_BIG_BLOCK:
                e->vel_x = 0; e->frame = 25;
                e->timer = (ents[i].x < 900) ? 60 : 121;
                break;
            case ENEMY_SPIKE_TRAP:
                e->vel_x = 0; e->vel_y = 0;
                e->timer = trapPassos(ents[i].x); e->frame = 0;
                break;
            /* Planta $2C: ySpeed -$80, inverte a cada $40 frames.
             * Nuvem $40: xSpeed -$100 (deriva p/ esquerda), timer
             * = contagem p/ virar raio ($41) e ciclo do raio. */
            case ENEMY_PLANT: e->vel_x = 0; e->vel_y = -0x80; e->timer = 64; break;
            case ENEMY_CLOUD: e->vel_x = -0x100; e->timer = 16; e->frame = 0; break;
            /* $54: rola p/ o lado do Alex a $60 (0,375px/frame);
             * o Alex vem da esquerda nas telas 2/3/6. */
            case ENEMY_ROCK: e->vel_x = -0x60; break;
            /* Original (entity0x42): xSpeed -$80, ySpeed -$100,
             * gravidade unknown6 = 2 ou 4 (aleatorio no original;
             * aqui alterna por entidade). */
            case ENEMY_FLYFISH:
                e->vel_x = -0x80; e->vel_y = -0x100;
                e->timer = ((ents[i].x >> 4) & 1) ? 4 : 2;
                break;
            default: e->vel_x = (tipo == ENEMY_BIRD_R) ? 0x80 : -0x80; break;
        }
        if (tipo == ENEMY_OCTOPUS)
        {
            /* Original (_DATA_7106_/7128_): atraso de 8 frames por
             * segmento; fase inicial $C0, direcao em _pad e contador
             * de inversao (96 frames) em frame. */
            e->timer = (u16)(8 * (polvoSeg & 7));
            polvoSeg++;
            e->animTimer = 0xC0;
            e->frame = 0;
            e->_pad = 0;
        }
        e->spr = NULL;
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
    capsulaRelease();
    debrisRelease();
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

void inimigosSetVisible(u8 vis)
{
    u16 i;
    bolhasSetVisible(vis);
    dinheiroSetVisible(vis);
    itemSetVisible(vis);
    fantasmaSetVisible(vis);
    shockwaveSetVisible(vis);
    capsulaSetVisible(vis);
    debrisSetVisible(vis);
    for (i = 0; i < inimigosCount; i++)
        if (inimigos[i].spr)
        { SPR_setVisibility(inimigos[i].spr, vis); inimigos[i].sprVis = vis; }
}

/* Quadro de dialogo (x16..304, y16..112): o pixel transparente
 * da fonte nao bloqueia sprite, entao vida/Alex atras do quadro
 * vazavam sobre as letras (m241). Esconde quem esta sob o quadro
 * (menos quem fala: Egle/anciao) e os sprites auxiliares; ao
 * fechar, inimigosSetVisible(VISIBLE) restaura. */
void inimigosEsconderSobDialogo(s16 camX, s16 camY)
{
    u16 i;
    bolhasSetVisible(HIDDEN);
    dinheiroSetVisible(HIDDEN);
    itemSetVisible(HIDDEN);
    fantasmaSetVisible(HIDDEN);
    shockwaveSetVisible(HIDDEN);
    capsulaSetVisible(HIDDEN);
    debrisSetVisible(HIDDEN);
    for (i = 0; i < inimigosCount; i++)
    {
        Inimigo *e = &inimigos[i];
        s16 sx, sy;
        if (!e->spr || e->tipo == ENEMY_PRINCE || e->tipo == ENEMY_ELDER)
            continue;
        sx = pos_px(e->x) - camX;
        sy = pos_px(e->y) - camY + WIN_OFF_Y;
        if (sx < 304 && sx + 32 > 16 && sy < 112 && sy + 32 > 16)
        { SPR_setVisibility(e->spr, HIDDEN); e->sprVis = HIDDEN; }
    }
}

/* Tabela octopus_DATA_6CA_ do original (unknownAnimate): pares que
 * descrevem um arco de raio 8; o deslocamento e (valor * 8) >> 8. */
static const u8 octopusTable[130] = {
    0x00, 0xFF, 0x03, 0xFF, 0x06, 0xFF, 0x09, 0xFF, 0x0D, 0xFF, 0x10, 0xFF, 0x13, 0xFE, 0x16, 0xFE,
    0x19, 0xFE, 0x1C, 0xFD, 0x1F, 0xFD, 0x22, 0xFD, 0x25, 0xFC, 0x29, 0xFC, 0x2C, 0xFB, 0x2F, 0xFB,
    0x32, 0xFA, 0x35, 0xF9, 0x38, 0xF9, 0x3B, 0xF8, 0x3E, 0xF7, 0x41, 0xF7, 0x44, 0xF6, 0x47, 0xF5,
    0x4A, 0xF4, 0x4D, 0xF3, 0x50, 0xF2, 0x53, 0xF1, 0x56, 0xF0, 0x59, 0xEF, 0x5C, 0xEE, 0x5F, 0xED,
    0x62, 0xEC, 0x64, 0xEA, 0x67, 0xE9, 0x6A, 0xE8, 0x6D, 0xE7, 0x70, 0xE5, 0x73, 0xE4, 0x75, 0xE2,
    0x78, 0xE1, 0x7B, 0xDF, 0x7E, 0xDE, 0x80, 0xDC, 0x83, 0xDB, 0x86, 0xD9, 0x88, 0xD7, 0x8B, 0xD6,
    0x8E, 0xD4, 0x90, 0xD2, 0x93, 0xD0, 0x95, 0xCF, 0x98, 0xCD, 0x9A, 0xCB, 0x9D, 0xC9, 0x9F, 0xC7,
    0xA2, 0xC5, 0xA4, 0xC3, 0xA7, 0xC1, 0xA9, 0xBF, 0xAB, 0xBD, 0xAE, 0xBB, 0xB0, 0xB9, 0xB2, 0xB7,
    0xB4, 0xB4
};

static void octopusOffsetR(u16 phase, u8 shift, s16 *ox, s16 *oy)
{
    /* unknownAnimate: estado = fase >> 6 (8 estados de 64) e o indice
     * na tabela e c = ((fase & $3F) << 1), 0..126 de 2 em 2 — nao
     * fase & $7E, que andava metade do arco e pulava no estado
     * seguinte. */
    u16 state = (phase >> 6) & 7;
    u16 c = (phase & 0x3F) << 1;
    u16 r = 126 - c;
    s16 a, b;
    switch (state)
    {
        case 0: a = octopusTable[c] >> shift;     b = octopusTable[c + 1] >> shift; *oy = a;  *ox = b;  break;
        case 1: a = octopusTable[r + 2] >> shift; b = octopusTable[r + 3] >> shift; *ox = a;  *oy = b;  break;
        case 2: a = octopusTable[c + 2] >> shift; b = octopusTable[c + 3] >> shift; *ox = -a; *oy = b;  break;
        case 3: a = octopusTable[r] >> shift;     b = octopusTable[r + 1] >> shift; *oy = a;  *ox = -b; break;
        case 4: a = octopusTable[c] >> shift;     b = octopusTable[c + 1] >> shift; *oy = -a; *ox = -b; break;
        case 5: a = octopusTable[r + 2] >> shift; b = octopusTable[r + 3] >> shift; *ox = -a; *oy = -b; break;
        case 6: a = octopusTable[c + 2] >> shift; b = octopusTable[c + 3] >> shift; *ox = a;  *oy = -b; break;
        default:a = octopusTable[r] >> shift;     b = octopusTable[r + 1] >> shift; *oy = -a; *ox = b;  break;
    }
}

/* updateOctopusArm: o 1o segmento (unknown4=0) gira em volta da base
 * fixa do pote; os outros 7 (unknown4=1) leem a base de _RAM_C0F4_,
 * onde o segmento anterior acabou de gravar a propria posicao — ou
 * seja, cada nodulo gira em volta do nodulo anterior (cadeia), com
 * atraso de 8 frames por segmento (unknown5) e inversao de direcao
 * a cada 96 frames (battleDecision/unknown6). E essa cadeia que da
 * a ondulacao de braco de polvo; girar cada um em volta da propria
 * base fixa deixava o movimento estranho. */
/* Merman ($23, updateMerman): sobe/desce a $40 (0,25px/frame),
 * invertendo a cada $C0 frames (48px de curso); 3 socos p/
 * matar (data cp $03), nao 1. _pad = respiro entre socos,
 * timer = socos, frame = contador do curso. */
void inimigosMermanSoco(Inimigo *e, u16 *score)
{
    if (e->_pad) return;
    e->_pad = 30;
    e->timer++;
    XGM2_playPCM(sfx_fumaca, sizeof(sfx_fumaca), SOUND_PCM_CH2);
    if (e->timer >= 3)
    {
        e->ativo = 0; *score += inimigosPontos(e->tipo); /* merman $23 = 600 */
        if (e->spr) SPR_setVisibility(e->spr, HIDDEN);
        fumacaSpawn(pos_px(e->x), pos_px(e->y));
    }
}
static void octopusMove(Inimigo *e, Inimigo *prev, u16 segIdx)
{
    s16 ox, oy;
    pos_t baseX, baseY;
    if (e->timer > 0) e->timer--;
    else
    {
        e->animTimer = (u16)((e->animTimer + (e->_pad ? -2 : 2)) & 0x1FF);
        if (++e->frame >= 96) { e->frame = 0; e->_pad = !e->_pad; }
    }
    octopusOffsetR(e->animTimer, 5, &ox, &oy);
    if ((segIdx & 7) && prev) { baseX = prev->x; baseY = prev->y; }
    else { baseX = e->baseX; baseY = e->baseY; }
    e->x = baseX + (ox << 8);
    e->y = baseY + (oy << 8);
}

/* Lista ativa (m284): varrer as 40-67 entidades da fase todo
 * frame custava ~400 subticks mesmo sem inimigo na tela
 * (Janken parado). So processa quem esta perto da camera;
 * rebuild ao mudar o tile da camera, a cada 30 frames ou ao
 * mudar a contagem (folha do macaco). Margem da lista (128)
 * maior que a janela ativa (64): quem esta fora da lista nao
 * se move, igual a antes (movimento so roda naTela), e entra
 * na lista antes de entrar na janela. Polvo sempre (cadeia);
 * bloco do castelo das telas vizinhas (reset ao sair). */
static u16 ativos[MAX_ENEMIES];
static u16 ativosN = 0;
static s16 ativosCamTx = -999, ativosCamTy = -999;
static u16 ativosTimer = 0, ativosCount = 0xFFFF;
static u8 ativosLvl = 0xFF;
static s16 ativosTelaAlexX = -999, ativosTelaAlexY = -999;

static void ativosRebuild(s16 camX, s16 camY, s16 alexX, s16 alexY)
{
    u16 i;
    s16 ay12 = alexY + 12;
    s16 telaAlexY = (ay12 >= 960) ? 5 : (ay12 >= 768) ? 4 :
                    (ay12 >= 576) ? 3 : (ay12 >= 384) ? 2 :
                    (ay12 >= 192) ? 1 : 0;
    s16 telaAlexX = (alexX + 6) >> 8;
    /* Reset de castelo (m299) so ao trocar de tela, como o
     * original recarrega as entidades ao entrar. Rodando a
     * cada rebuild (tile da camera/30 frames), bicho da tela
     * vizinha visivel na janela de 320px teleportava p/ base
     * e virava p/ esquerda sem parar: movimento estranho. */
    u8 mudouTela = (ativosLvl != lvl_atual ||
                    telaAlexX != ativosTelaAlexX ||
                    telaAlexY != ativosTelaAlexY);
    ativosN = 0;
    for (i = 0; i < inimigosCount; i++)
    {
        Inimigo *e = &inimigos[i];
        s16 ex = pos_px(e->x), ey = pos_px(e->y);
        if (e->tipo == ENEMY_OCTOPUS)
        { ativos[ativosN++] = i; continue; }
        if ((lvl_atual == 11 || lvl_atual == 16) &&
            (e->tipo >= ENEMY_SPIKE_BLOCK && e->tipo <= ENEMY_MOVING_BAR))
        {
            s16 dx = e->telaX - telaAlexX;
            s16 dy = e->telaY - telaAlexY;
            if (dx >= -1 && dx <= 1 && dy >= -1 && dy <= 1)
                ativos[ativosN++] = i;
            continue;
        }
        /* Castelos: no original as entidades recarregam ao
         * entrar na tela. Sem isto, bicho morto/que andou p/
         * longe sumia p/ sempre (tela 13 do Janken: escorpiao
         * + 2 chamas embaixo nao apareciam). Fora da tela do
         * Alex, volta p/ posicao/estado inicial.
         * MAS a janela do Mega (320x224) mostra pedaco da tela
         * vizinha que o SMS (256x192) nao mostrava: bicho vivo
         * visivel NAO reseta ao Alex cruzar p/ outra tela --
         * era o foguinho voltando bruscamente p/ posicao
         * inicial quando a agua do teto comecava a cair (Alex
         * entrando na sala da tela 40, foguinho da tela vizinha
         * visivel embaixo a esquerda). Na m298 nao acontecia.
         * Bicho morto revive ao Alex entrar na tela dele, como
         * o recarregamento do original. */
        if (mudouTela && (lvl_atual == 11 || lvl_atual == 16) &&
            (e->tipo == ENEMY_SCORPION || e->tipo == ENEMY_FROG ||
             e->tipo == ENEMY_FLAME || e->tipo == ENEMY_FLAME_STILL) &&
            ((e->telaX != telaAlexX || e->telaY != telaAlexY)
                ? !(e->ativo &&
                    ((ex > camX - 32 && ex < camX + 320 &&
                      ey > camY - 32 && ey < camY + 224) ||
                     (pos_px(e->baseX) > camX - 32 &&
                      pos_px(e->baseX) < camX + 320 &&
                      pos_px(e->baseY) > camY - 32 &&
                      pos_px(e->baseY) < camY + 224)))
                : !e->ativo))
        {
            e->x = e->baseX; e->y = e->baseY;
            e->ativo = 1; e->virado = 0; e->vel_y = 0;
            e->frame = 0; e->animTimer = 0;
            e->vel_x = (e->tipo == ENEMY_FROG || e->tipo == ENEMY_FLAME_STILL) ? 0 : -0x80;
            e->timer = 16;
            /* sprVis guarda o enum do SGDK: VISIBLE=0, HIDDEN=1.
             * Gravar 0 aqui fazia o loop achar que ja estava
             * visivel e nunca reexibir: inimigo ativo, matando,
             * mas invisivel (comeco do castelo do Janken). */
            if (e->spr) { SPR_setVisibility(e->spr, HIDDEN); e->sprFrame = -1; e->sprVis = HIDDEN; }
            ex = pos_px(e->x); ey = pos_px(e->y);
        }
        if (ex > camX - 128 && ex < camX + 448 &&
            ey > camY - 128 && ey < camY + 352)
            ativos[ativosN++] = i;
        else if (e->spr)
        { SPR_releaseSprite(e->spr); e->spr = NULL; e->sprFrame = -1; }
    }
    ativosCamTx = camX >> 3;
    ativosCamTy = camY >> 3;
    ativosTimer = 15;
    ativosCount = inimigosCount;
    ativosLvl = lvl_atual;
    ativosTelaAlexX = telaAlexX;
    ativosTelaAlexY = telaAlexY;
}

void inimigosUpdate(Jogador *jog, s16 camX, s16 camY, u16 *score)
{
    u16 i, ai;
    Inimigo *polvoPrev = NULL;
    u16 polvoIdx = 0;
    s16 alexX = pos_px(jog->x), alexY = pos_px(jog->y);
    s16 alexW = (jog->montado || jog->barco) ? 24 : ALEX_W;
    s16 danoX, danoY, danoW, danoH;
    jogadorCaixaDano(jog, &danoX, &danoY, &danoW, &danoH);
    s16 px, py, pw, ph;
    u8 socoAtivo = jogadorCaixaSoco(jog, &px, &py, &pw, &ph);
    debrisUpdate(camX, camY);
    if (ursoMorteTimer && --ursoMorteTimer == 0) ursoMorto = 1;
    if (touroMorteTimer && --touroMorteTimer == 0) touroMorto = 1;

    /* Rebuild da lista de ativos a cada 15 frames (m377): a
     * cada tile da camera era a cada 2 frames na moto a
     * 4px/frame, varrendo todos os inimigos da fase -- parte
     * do slowdown do jogo todo (~40fps medidos no BlastEm,
     * scroll da moto ~5px/quadro a 30fps contra 8 do Master).
     * A janela de ativos tem margem de 128px; em 15 frames a
     * camera anda no maximo 60px (moto), sem pop-in. Troca de
     * tela/fase continua imediata pelo timer curto e pelas
     * condicoes abaixo. */
    if (ativosCount != inimigosCount || ativosLvl != lvl_atual ||
        --ativosTimer == 0)
        ativosRebuild(camX, camY, alexX, alexY);

    for (ai = 0; ai < ativosN; ai++)
    {
        Inimigo *e = &inimigos[ativos[ai]];
        s16 ax, ay, bx, by, bw, bh, ex, ey;
        u16 naTela;

        if (e->tipo == ENEMY_OCTOPUS)
        {
            /* Move sempre (mesmo fora da tela/morto): a posicao deste
             * segmento e a base do proximo na cadeia. */
            octopusMove(e, polvoPrev, polvoIdx);
            polvoPrev = e;
            polvoIdx++;
        }

        /* Bloco do castelo totalmente caido fica ativo=0
         * (destroyCurrentEntity do original), mas precisa
         * continuar passando pelo reset abaixo ao sair da
         * tela -- senao a lanca nunca volta p/ cima (m233). */
        if (!e->ativo && !((lvl_atual == 11 || lvl_atual == 16) && (e->tipo >= ENEMY_SPIKE_BLOCK && e->tipo <= ENEMY_MOVING_BAR)))
        {
            if (e->spr) { SPR_releaseSprite(e->spr); e->spr = NULL; }
            continue;
        }

        ex = pos_px(e->x);
        ey = pos_px(e->y);
        /* Blocos moveis do castelo ($10/$11/$16): no original a
         * entidade so existe na tela dela (carrega ao entrar,
         * some ao sair e a tela e redesenhada do mapa). Sem
         * isto elas desciam antes do Alex chegar (margem da
         * camera) e ficavam no chao p/ sempre. Agora: so
         * descem com o Alex na mesma tela; ao sair, sobem de
         * volta (tiles dinamicos limpos, entidade reiniciada)
         * e descem de novo ao voltar. */
        if ((lvl_atual == 11 || lvl_atual == 16) && (e->tipo >= ENEMY_SPIKE_BLOCK && e->tipo <= ENEMY_MOVING_BAR))
        {
            s16 bx0 = pos_px(e->baseX), by0 = pos_px(e->baseY);
            /* Tela vertical (192px) sem dividir: /192 em 32 bits
             * chama __divsi3, cujo bsr.l da Address Error no
             * 68000 (crash ao entrar no castelo, m230). */
            s16 ay12 = alexY + 12;
            u8 telaAlex = (ay12 >= 960) ? 5 : (ay12 >= 768) ? 4 :
                          (ay12 >= 576) ? 3 : (ay12 >= 384) ? 2 :
                          (ay12 >= 192) ? 1 : 0;
            u8 mesmaTela = ((alexX + 6) >> 8) == e->telaX &&
                           telaAlex == e->telaY;
            if (!mesmaTela)
            {
                /* Reset completo ao sair da tela, inclusive
                 * subindo/descendo escada: frame/timer tambem
                 * voltam ao inicio, nao so a posicao. Sem isto
                 * sair pela escada antes de descer mantinha o
                 * timer ja gasto e o espinho descia adiantado
                 * ao voltar. Limpar tiles so se ja desceu. */
                {
                    s16 tx, ty, tx0, tx1, ty0, ty1;
                    u8 limpar = (e->y != e->baseY || !e->ativo ||
                                 (e->tipo == ENEMY_SPIKE_TRAP && e->frame > 0));
                    if (e->tipo == ENEMY_SPIKE_TRAP)
                    { tx0 = (bx0 >> 3) - 6; tx1 = (bx0 >> 3) + 11; ty0 = trapChaoTy(bx0, by0); ty1 = ty0 + 1; }
                    else if (e->tipo == ENEMY_BIG_BLOCK)
                    { tx0 = (bx0 >> 3) & ~1; tx1 = tx0 + 3; ty0 = by0 >> 3; ty1 = ty0 + 16; }
                    else if (e->tipo == ENEMY_MOVING_BAR)
                    { tx0 = (bx0 >> 3) & ~1; tx1 = tx0 + 15; ty0 = by0 >> 3; ty1 = ty0 + 16; }
                    else if (e->tipo == ENEMY_MOVING_COL)
                    { tx0 = (bx0 >> 3) & ~1; tx1 = tx0 + 1; ty0 = by0 >> 3; ty1 = ty0 + 16; }
                    else
                    { tx0 = (bx0 >> 3) & ~1; tx1 = tx0 + 1; ty0 = by0 >> 3; ty1 = ty0 + 16; }
                    if (limpar)
                        for (ty = ty0; ty <= ty1; ty++)
                            for (tx = tx0; tx <= tx1; tx++)
                                levelClearDynTile(tx, ty);
                    e->x = e->baseX; e->y = e->baseY;
                    e->ativo = 1;
                    if (e->tipo == ENEMY_SPIKE_BLOCK)
                    {
                        e->frame = 15;
                        e->timer = (bx0 == 288) ? 1 : (bx0 == 320) ? 32 :
                                   (bx0 == 352) ? 63 : (bx0 == 384) ? 34 : 5;
                    }
                    else if (e->tipo == ENEMY_BIG_BLOCK)
                    { e->frame = 25; e->timer = (bx0 < 900) ? 60 : 121; }
                    else if (e->tipo == ENEMY_MOVING_COL)
                    { e->frame = 10; e->timer = (bx0 == 804) ? 0xB6 : (bx0 == 948) ? 0x79 : (bx0 == 1348) ? 0x3C : 0x79; }
                    else if (e->tipo == ENEMY_MOVING_BAR)
                    { e->frame = 30; e->timer = (bx0 == 820) ? 0xF0 : 0xF2; }
                    else { e->frame = 0; e->timer = trapPassos(bx0); e->vel_y = 0; }
                    /* Sem levelDrawWindow: levelClearDynTile ja
                     * redesenha cada celula visivel; o redesenho
                     * total (1120 celulas) por bloco resetado,
                     * varios no mesmo frame ao cruzar de tela,
                     * era slowdown no castelo (m273). */
                }
                continue;
            }
        }
        naTela = (ex > camX - 64) && (ex < camX + 384) &&
                 (ey > camY - 64) && (ey < camY + 288);
        if (!naTela && !(e->tipo >= ENEMY_SPIKE_BLOCK && e->tipo <= ENEMY_MOVING_BAR))
        {
            if (e->spr) { SPR_releaseSprite(e->spr); e->spr = NULL; e->sprFrame = -1; }
            continue;
        }
        /* Fase 3: parte de cima e area de baixo/secreta sao telas
         * separadas (o cenario da outra parte ja e mascarado em
         * cellFor); sem isto, inimigo da parte de baixo (passaro)
         * vazava embaixo do 2o polvo com Alex ainda em cima. */
        if (lvl_atual == 3 && (secretaAtiva != (ey >= 192))) naTela = 0;
        /* Fase 5: peixe submerso (telas 17-20) nao nada durante o
         * voo; so ativa quando o Alex desce. A ativacao e pela
         * janela da camera (naTela acima, margem de 64px fora da
         * tela de 320), igual ao original, que carrega as
         * entidades da tela nova ja fora da tela
         * (v_addedEntitiesShouldBeOffscreenHorizontally): o peixe
         * entra nadando pela borda. Mascarar pela tela de 256 do
         * Alex fazia o peixe da tela seguinte surgir do nada no
         * meio da tela ao cruzar a fronteira. */
        if ((lvl_atual == 5 || lvl_atual == 9) && pos_px(e->baseY) >= 192 &&
            (jog->voando || jog->barco || alexY < 192))
            naTela = 0;
        /* E o contrario: peixe voador (redondo) e passaro sao das
         * telas de voo 1-16; na tela submersa 17-20 o original so
         * tem peixe pequeno ($30) e o killer ($2E) da tela 20.
         * Mascara por tipo + camera submersa (camY travada em
         * CAM_MAX_Y=176), nao so pelo y do Alex: nadando p/ cima
         * ele cruzava y=192 e o redondo voltava a pular fora da
         * agua no topo da tela submersa, mais pra frente. */
        if ((lvl_atual == 5 || lvl_atual == 9) && pos_px(e->baseY) < 192 &&
            (alexY >= 192 || camY >= 160))
            naTela = 0;
        /* Anciao ($50) so aparece depois que o ox morre: no
         * original updateEntity0x50 retorna enquanto _RAM_C07F_
         * (setado pelo ox $46, limpo na morte $43) estiver ativo. */
        if (e->tipo == ENEMY_ELDER && !touroMorto) naTela = 0;
        /* Carta so apos salvar o Egle (flag _RAM_D802_ acima);
         * ja coletada tambem nao volta. */
        if (e->tipo == ENEMY_LETTER && (!cartaLiberada || jog->tem_carta)) naTela = 0;

        if (naTela && !e->spr && (e->tipo < ENEMY_SPIKE_BLOCK || e->tipo == ENEMY_POWDER_ITEM))
        {
            s16 f = enemyBaseFrame(e->tipo);
            e->spr = SPR_addSprite((e->tipo == ENEMY_OX) ? &spr_ox : (e->tipo == ENEMY_BEAR) ? &spr_bear : (e->tipo == ENEMY_MONKEY) ? &spr_monkey : (e->tipo == ENEMY_PLANT) ? &spr_plant : (e->tipo == ENEMY_CLOUD) ? &spr_cloud : &spr_enemies,
                                   -32, -32, TILE_ATTR(PAL2, 0, 0, 0));
            if (e->spr)
            {
                SPR_setAnimAndFrame(e->spr, (e->tipo == ENEMY_PLANT || e->tipo == ENEMY_CLOUD) ? 0 : (f >> 2), (e->tipo == ENEMY_PLANT || e->tipo == ENEMY_CLOUD) ? f : (f & 3));
                SPR_setHFlip(e->spr, e->virado);
                /* Planta atras do piso de tijolo (prioridade do
                 * tile): sem isto o caule atravessava a parede
                 * do castelo do Janken (relato 22/12). */
                if (e->tipo == ENEMY_PLANT) SPR_setPriority(e->spr, FALSE);
            }
        }
        else if (!naTela && e->spr)
        {
            SPR_releaseSprite(e->spr);
            e->spr = NULL;
        }

        if (naTela)
        {
            /* Polvo: animTimer e a fase do arco (octopusMove acima). */
            if (e->tipo != ENEMY_OCTOPUS) e->animTimer++;
            ax = e->gax; ay = e->gay; bx = e->gbx; by = e->gby;
            bw = e->gbw; bh = e->gbh;

            if (e->tipo == ENEMY_SEAHORSE)
            {
                static const s16 bobS[16] = {0,-2,-4,-6,-7,-8,-7,-6,-4,-2,0,2,4,6,7,8};
                e->y = e->baseY + (bobS[(e->animTimer >> 3) & 15] << 8);
                e->x += e->vel_x;
                if (levelSolidAtPx(pos_px(e->x) + bx + ((e->vel_x > 0) ? bw : 0), pos_px(e->y) + by + 8))
                {
                    e->vel_x = -e->vel_x;
                    e->virado = !e->virado;
                    if (e->spr) SPR_setHFlip(e->spr, e->virado);
                }
            }
            else if (e->tipo == ENEMY_KILLER)
            {
                static const s16 ondaY[16] = {0,-3,-6,-8,-9,-8,-6,-3,0,3,6,8,9,8,6,3};
                e->y = e->baseY + (ondaY[(e->animTimer >> 2) & 15] << 8);
            }
            else if (e->tipo == ENEMY_BAT)
            {
                /* $20: voa a -$80 com seno de periodo 64
                 * (unknown6 0..63, lowSine); vira na parede pelo
                 * movimento generico abaixo. */
                static const s16 ondaY[16] = {0,-3,-6,-8,-9,-8,-6,-3,0,3,6,8,9,8,6,3};
                e->y = e->baseY + (ondaY[(e->animTimer >> 2) & 15] << 8);
            }
            if (e->tipo == ENEMY_MERMAN)
            {
                /* Original updateMerman: ySpeed -$40, inverte a
                 * cada $C0 frames -- sobe 48px e desce 48px. O
                 * balanco de +-8px daqui deixava o merman do
                 * Cragg Lake preso no fundo, sem subir p/ o Alex
                 * socar a cabeca (relato do Henrique, 21/12). */
                e->y += e->vel_y;
                if (++e->frame >= 192) { e->frame = 0; e->vel_y = -e->vel_y; }
                if (e->_pad) e->_pad--;
                if (++e->timerBolha >= 192)
                {
                    u16 k;
                    e->timerBolha = 0;
                    XGM2_playPCM(sfx_bolhas, sizeof(sfx_bolhas), SOUND_PCM_CH2);
                    for (k = 0; k < 5; k++) bolhaSpawn(ex + 12, ey + 8, e->bolhaIdx++);
                }
            }
            else if (e->tipo == ENEMY_SCORPION_JUMP)
            {
                /* Escorpiao dentro das bolas do fim da ilha (lugar
                 * do passaro): anda sobre as bolas a 0,5px/frame,
                 * igual ao das outras fases, sem pular, virando
                 * nas paredes da cavidade (caixa ?/coluna direita). */
                e->y = e->baseY;
                e->x += e->vel_x;
                if (pos_px(e->x) < 1872) { e->vel_x = 0x80; e->virado = 1; if (e->spr) SPR_setHFlip(e->spr, 1); }
                if (pos_px(e->x) > 1916) { e->vel_x = -0x80; e->virado = 0; if (e->spr) SPR_setHFlip(e->spr, 0); }
            }
            else if (e->tipo == ENEMY_FLYFISH)
            {
                e->vel_y += e->timer;
                e->x += e->vel_x;
                e->y += e->vel_y;
                if (e->vel_y > 0 && pos_px(e->y) > pos_px(e->baseY))
                {
                    e->x = e->baseX; e->y = e->baseY;
                    e->vel_y = -0x100;
                    e->timer = (e->timer == 2) ? 4 : 2; /* novo sorteio */
                }
            }
            else if (e->tipo == ENEMY_DARUMAN)
            {
                /* $55: xSpeed -$80, ySpeed -$100, gravidade $10;
                 * quica no chao e vira na parede. */
                e->vel_y += 0x10;
                e->x += e->vel_x;
                e->y += e->vel_y;
                if (e->vel_y > 0 && levelSolidAtPx(pos_px(e->x) + bx + 8, pos_px(e->y) + by + bh + 1))
                    e->vel_y = -0x100;
                if (levelSolidAtPx(pos_px(e->x) + bx + ((e->vel_x > 0) ? bw : 0), pos_px(e->y) + by + 8))
                {
                    e->vel_x = -e->vel_x; e->virado = !e->virado;
                    if (e->spr) SPR_setHFlip(e->spr, e->virado);
                }
            }
            else if (e->tipo == ENEMY_CIRCFLAME)
            {
                /* $3D (updateCircularFlame): angulo += 2/frame,
                 * unknownAnimate com raio unknown9=$20 em volta do
                 * spawn: volta completa em 256 frames, deslocamento
                 * (tabela * 32) >> 8 = tabela >> 3, ~1px/frame.
                 * Antes: 16 posicoes pulando a cada 4 frames. */
                s16 ox, oy;
                octopusOffsetR((u16)((e->animTimer << 1) & 0x1FF), 3, &ox, &oy);
                e->x = e->baseX + (ox << 8);
                e->y = e->baseY + (oy << 8);
            }
            else if (e->tipo == ENEMY_OX)
            {
                /* $46/$48: investe e vira nas bordas da tela 9
                 * (xPos.high $18..$D8). */
                e->x += e->vel_x;
                if (e->frame > 0)
                {
                    if (--e->frame == 0)
                    {
                        e->vel_x = -e->vel_x;
                        e->vel_x += (e->vel_x < 0) ? -(s16)e->_pad : (s16)e->_pad;
                        e->animTimer = 0;
                    }
                }
                else if (pos_px(e->x) < 2048 + 24 && e->vel_x < 0)
                { e->vel_x = -e->vel_x; e->virado = 1; if (e->spr) SPR_setHFlip(e->spr, 1); }
                else if (pos_px(e->x) > 2048 + 200 && e->vel_x > 0)
                { e->vel_x = -e->vel_x; e->virado = 0; if (e->spr) SPR_setHFlip(e->spr, 0); }
            }
            else if (e->tipo == ENEMY_MONKEY)
            {
                /* $2A: parado na arvore; a cada ciclo da animacao
                 * (2 frames x $40) joga uma folha ($29) que persegue
                 * o Alex (getVelocitiesToPursuitAlex). */
                e->x = e->baseX; e->y = e->baseY;
                if (e->timer > 0) e->timer--;
                else
                {
                    u16 k;
                    e->timer = 128;
                    for (k = 0; k < inimigosCount; k++)
                        if (!inimigos[k].ativo && inimigos[k].tipo == ENEMY_LEAF)
                            break;
                    if (k == inimigosCount && inimigosCount < MAX_ENEMIES)
                    {
                        k = inimigosCount++;
                        inimigos[k].tipo = ENEMY_LEAF;
                        inimigos[k].spr = NULL;
                        { s16 lax, lay, lbx, lby, lbw, lbh;
                          enemyGeom(ENEMY_LEAF, &lax, &lay, &lbx, &lby, &lbw, &lbh);
                          inimigos[k].gax = lax; inimigos[k].gay = lay;
                          inimigos[k].gbx = lbx; inimigos[k].gby = lby;
                          inimigos[k].gbw = lbw; inimigos[k].gbh = lbh;
                          inimigos[k].sprFrame = -1; inimigos[k].sprVis = 0xFFFF;
                          inimigos[k].sprX = -999; inimigos[k].sprY = -999; }
                    }
                    if (k < inimigosCount)
                    {
                        Inimigo *f = &inimigos[k];
                        s16 dx = alexX - ex, dy = alexY - ey;
                        s16 m = (dx < 0 ? -dx : dx);
                        if ((dy < 0 ? -dy : dy) > m) m = (dy < 0 ? -dy : dy);
                        if (m < 1) m = 1;
                        f->x = e->x; f->y = e->y;
                        f->baseX = e->x; f->baseY = e->y;
                        /* getVelocitiesToPursuitAlex $29: eixo
                         * dominante $0100, outro proporcional.
                         * Sem divisao variavel (trava o __divsi3
                         * neste build): subtracao repetida. */
                        {
                            s16 adx = dx < 0 ? -dx : dx;
                            s16 ady = dy < 0 ? -dy : dy;
                            s16 menor = adx < ady ? adx : ady;
                            s32 acc = (s32)menor << 8;
                            s16 v = 0;
                            while (acc >= m) { acc -= m; v++; }
                            if (adx >= ady)
                            {
                                f->vel_x = dx < 0 ? -0x100 : 0x100;
                                f->vel_y = dy < 0 ? -v : v;
                            }
                            else
                            {
                                f->vel_y = dy < 0 ? -0x100 : 0x100;
                                f->vel_x = dx < 0 ? -v : v;
                            }
                        }
                        f->ativo = 1; f->virado = 0; f->frame = 0;
                        XGM2_playPCM(sfx_folha, sizeof(sfx_folha), SOUND_PCM_CH2); /* SOUND_MONKEY_LEAF $98 */
                        f->animTimer = 0; f->timer = 0; f->timerBolha = 0;
                    }
                }
            }
            else if (e->tipo == ENEMY_LEAF)
            {
                e->x += e->vel_x;
                e->y += e->vel_y;
                if (levelSolidAtPx(pos_px(e->x) + bx + 4, pos_px(e->y) + by + 3))
                {
                    e->ativo = 0;
                    if (e->spr) SPR_setVisibility(e->spr, HIDDEN);
                }
            }
            else if (e->tipo == ENEMY_BEAR)
            {
                /* Original $25-$28: anda esq (-$A0) / dir (+$60),
                 * anim $12=18f/frame; perto do Alex (<$20) empina
                 * p/ o lado dele ($27 -$C0 / $28 +$40) com anim
                 * $20=32f/frame: levanta a arma 32f, golpeia 32f,
                 * e so reavalia a direcao no inicio do ciclo
                 * (animationFrame 0, timer $20) -- e essa demora
                 * que da tempo de dar 2 socos e fugir. Soco vira
                 * $4A por 8f recuando a +- $100 sem matar o Alex
                 * (_LABEL_54DF_; timerBolha aqui). */
                static const s16 ursoVel[4] = {-0xA0, 0x60, -0xC0, 0x40};
                s16 rel = alexX - (ex + ax);
                /* Area de movimentacao = tela da arena (a do
                 * spawn, 2816..3072): no original a entidade e
                 * daquela tela e recarrega ao Alex sair dela.
                 * Na borda, para e fica no quadro parado (pedido
                 * do Henrique, m353) em vez de andar no lugar. */
                pos_t ursoMinX = ((pos_t)(e->telaX << 8)) << 8;
                pos_t ursoMaxX = ((pos_t)((e->telaX << 8) + 216)) << 8;
                u8 ursoNaBorda = 0;
                e->x += e->vel_x;
                if (e->x <= ursoMinX && e->vel_x < 0)
                { e->x = ursoMinX; ursoNaBorda = 1; }
                else if (e->x >= ursoMaxX && e->vel_x > 0)
                { e->x = ursoMaxX; ursoNaBorda = 1; }
                if (e->timerBolha > 0)
                {
                    /* $4A nao chama handleEntityAnimation: o
                     * quadro fica congelado nos 8 frames. */
                    if (e->animTimer > 0) e->animTimer--;
                    if (e->timerBolha == 1) e->vel_x = ursoVel[e->frame];
                }
                else if (e->frame < 2)
                {
                    if (e->_pad) { e->_pad = 0; e->animTimer = 0; }
                    if (e->animTimer >= 36) e->animTimer -= 36;
                    /* Limiares exatos: $25 vira $26 com rel>=0 e
                     * empina ($27) com -32<rel<0; $26 vira $25
                     * com rel<56 e empina ($28) com 56<=rel<88.
                     * Na sobreposicao o original alterna $25/$26
                     * a cada frame, derivando p/ esquerda. */
                    if (e->frame == 0)
                    {
                        if (rel < 0 && rel > -0x20) { e->frame = 2; e->vel_x = -0xC0; e->animTimer = 0; }
                        else if (rel >= 0) { e->frame = 1; e->vel_x = 0x60; e->animTimer = 0; }
                    }
                    else
                    {
                        if (rel >= 0x38 && rel < 0x38 + 0x20) { e->frame = 3; e->vel_x = 0x40; e->animTimer = 0; }
                        else if (rel < 0x38) { e->frame = 0; e->vel_x = -0xA0; e->animTimer = 0; }
                    }
                }
                else
                {
                    /* _pad 2 (m475): 3o soco seguido no levantado,
                     * volta do recuo direto p/ o golpe (32f de
                     * facao embaixo, som $99), sem reiniciar o
                     * levantado como no original. */
                    if (e->_pad)
                    {
                        u8 golpe = (e->_pad == 2);
                        e->_pad = 0;
                        e->animTimer = golpe ? 32 : 0;
                    }
                    /* Som $99 no inicio do golpe (quadro 2 do
                     * ciclo); no $28 tambem na reavaliacao. */
                    if (e->animTimer == 32)
                    {
                        e->bolhaIdx = 0; /* golpe saiu: contagem zera */
                        XGM2_playPCM(sfx_urso_golpe, sizeof(sfx_urso_golpe),
                                     SOUND_PCM_CH2);
                    }
                    if (e->animTimer >= 64)
                    {
                        e->animTimer = 0;
                        if (e->frame == 3)
                            XGM2_playPCM(sfx_urso_golpe, sizeof(sfx_urso_golpe),
                                         SOUND_PCM_CH2);
                        if (e->frame == 2)
                        {
                            if (rel >= 0) { e->frame = 1; e->vel_x = 0x60; }
                            else if (rel <= -0x20) { e->frame = 0; e->vel_x = -0xA0; }
                        }
                        else
                        {
                            if (rel < 0x38) { e->frame = 0; e->vel_x = -0xA0; }
                            else if (rel >= 0x38 + 0x20) { e->frame = 1; e->vel_x = 0x60; }
                        }
                    }
                }
                /* Na borda andando: quadro parado (animTimer 0
                 * = 1o quadro do sentido), sem ciclo de andar.
                 * Empinando/golpeando ou recuando, animacao
                 * normal do original. Volta a andar sozinho
                 * quando o limiar manda p/ dentro da area. */
                if (ursoNaBorda && e->frame < 2 && !e->timerBolha)
                    e->animTimer = 0;
            }
            else if (e->tipo == ENEMY_ELDER || e->tipo == ENEMY_TELEPATHY ||
                     e->tipo == ENEMY_LIFE_ITEM || e->tipo == ENEMY_POWDER_ITEM || e->tipo == ENEMY_LETTER ||
                     e->tipo == ENEMY_PRINCE || e->tipo == ENEMY_FLAME_STILL)
            {
                e->x = e->baseX; e->y = e->baseY;
            }
            else if (e->tipo == ENEMY_SPIKE_BLOCK || e->tipo == ENEMY_BIG_BLOCK)
            {
                /* $10/$11 -> $14 (entity0x14): a cada unknown7
                 * frames (15/25) redesenha o bloco uma linha
                 * abaixo (destino += $40), som $A2, ate bater
                 * em tile ocupado. Corrente alonga p/ cima. */
                if (e->timer > 0) e->timer--;
                else
                {
                    /* Original (entity0x10/11): destino alinhado
                     * em coluna par (unknown8 = addr & $FC). O
                     * bloco grande nasce em x=$58 (coluna 11) mas
                     * desenha nas colunas 10-13 do mapa; sem
                     * alinhar, descia 1 tile a direita e a
                     * corrente/corpo fragmentavam (m234). */
                    s16 tx = (pos_px(e->baseX) >> 3) & ~1;
                    s16 ty = (pos_px(e->y) >> 3) + 1;
                    s16 w = (e->tipo == ENEMY_BIG_BLOCK) ? 4 : 2;
                    s16 h = (e->tipo == ENEMY_BIG_BLOCK) ? 9 : 3;
                    s16 dx, dy;
                    u8 blocked = 0;
                    e->timer = e->frame;
                    for (dx = 0; dx < w; dx++)
                        if (levelSolidAtPx((tx + dx) << 3, (ty + h) << 3))
                            blocked = 1;
                    if (blocked) e->ativo = 0;
                    else
                    {
                        for (dy = 0; dy < h; dy++)
                            for (dx = 0; dx < w; dx++)
                            {
                                u8 tile, attr;
                                /* Padrao original $BE9E/$BEAA (ROM UE,
                                 * banco 7): lanca corrente/barra/
                                 * pontas; bloco grande corrente, 6
                                 * linhas de tijolo, barra e pontas
                                 * -- os espinhos descem junto com a
                                 * pedra (m423; antes 2 correntes +
                                 * tijolo ate o fim apagavam barra/
                                 * pontas no 1o passo). */
                                if (dy == 0)
                                { tile = 64; attr = (dx & 1) ? 2 : 0; }
                                else if ((e->tipo == ENEMY_SPIKE_BLOCK && dy == 1) ||
                                         (e->tipo == ENEMY_BIG_BLOCK && dy == 7))
                                { tile = (dx & 1) ? 66 : 65; attr = 96; }
                                else if ((e->tipo == ENEMY_SPIKE_BLOCK && dy == 2) ||
                                         (e->tipo == ENEMY_BIG_BLOCK && dy == 8))
                                { tile = 67; attr = 96; }
                                else
                                { tile = ((dx + dy) & 1) ? 61 : 62; attr = 128; }
                                levelSetDynTile(tx + dx, ty + dy, tile, attr);
                            }
                        e->y += 8 << 8;
                        /* entity0x14: som $A2 a cada passo (m445) */
                        XGM2_playPCM(sfx_bloco_desce, sizeof(sfx_bloco_desce), SOUND_PCM_CH2);
                    }
                }
            }
            else if (e->tipo == ENEMY_MOVING_COL || e->tipo == ENEMY_MOVING_BAR)
            {
                /* $12/$13 (entity0x14, pedido $85): apos o atraso
                 * (dado), a cada 10/30 frames redesenha o padrao
                 * uma linha abaixo, som $A2, ate a linha abaixo
                 * do padrao estar ocupada. Coluna $BEF2: 2x11
                 * tijolos $3D/$3E. Barra $BF26: 16x3, pontas
                 * $4D e barra $40/$41 (attr $60 = espinho). */
                if (e->timer > 0) e->timer--;
                else
                {
                    s16 tx = (pos_px(e->baseX) >> 3) & ~1;
                    s16 ty = (pos_px(e->y) >> 3) + 1;
                    s16 w = (e->tipo == ENEMY_MOVING_BAR) ? 16 : 2;
                    s16 h = (e->tipo == ENEMY_MOVING_BAR) ? 3 : 11;
                    s16 dx, dy; u8 blocked = 0;
                    /* Padrao original $BF26 (banco 7): linha0
                     * correntes $4D nas colunas 4-5 e 10-11,
                     * linha1 barra $40/$41, linha2 pontas $42.
                     * Coluna $BEF2: linha0 $4D, resto tijolo. */
                    e->timer = e->frame;
                    for (dx = 0; dx < w; dx++)
                        if (levelTileAt(tx + dx, ty + h) != 0)
                            blocked = 1;
                    if (blocked) e->ativo = 0;
                    else
                    {
                        for (dy = 0; dy < h; dy++)
                            for (dx = 0; dx < w; dx++)
                            {
                                if (e->tipo == ENEMY_MOVING_BAR)
                                {
                                    u8 tile, attr;
                                    if (dy == 0)
                                    { tile = (dx == 4 || dx == 10) ? 0x4D : (dx == 5 || dx == 11) ? 0x4D : 0;
                                      attr = (dx == 5 || dx == 11) ? 2 : 0; }
                                    else if (dy == 1)
                                    { tile = (dx & 1) ? 0x41 : 0x40; attr = 0x60; }
                                    else { tile = 0x42; attr = 0x60; }
                                    levelSetDynTile(tx + dx, ty + dy, tile, attr);
                                }
                                else if (dy == 0)
                                    levelSetDynTile(tx + dx, ty + dy, 0x4D, (dx & 1) ? 2 : 0);
                                else
                                    levelSetDynTile(tx + dx, ty + dy, ((dx + dy) & 1) ? 0x3D : 0x3E, 0x80);
                            }
                        e->y += 8 << 8;
                        XGM2_playPCM(sfx_bloco_desce, sizeof(sfx_bloco_desce), SOUND_PCM_CH2); /* $A2, era quebrar */
                    }
                }
            }
            else if (e->tipo == ENEMY_SPIKE_TRAP)
            {
                /* $16 (entity0x16): Alex a ate $10 px a direita
                 * dispara (sem checar Y); a cada 3 frames o pedido
                 * $87 (_LABEL_4BCD_) ZERA o nametable: o chao da
                 * plataforma do saco some (tile/attr 0, 2 linhas)
                 * e o Alex cai. Destino anda 1 tile p/ esquerda e
                 * a largura cresce 4/8/12 BYTES = 2/4/6 tiles
                 * (dado=3 passos). Nao sao espinhos (m241). */
                if (e->frame == 0)
                {
                    if (alexX >= ex && alexX - ex < 16)
                    {
                        e->frame = 1;
                        e->vel_y = 1;
                        /* Original entity0x16 _LABEL_4A79_: som
                         * $A0 ao disparar, chao abrindo. */
                        XGM2_playPCM(sfx_chao_abre, sizeof(sfx_chao_abre), SOUND_PCM_CH2);
                    }
                }
                else if (e->timer > 0)
                {
                    if (--e->vel_y == 0)
                    {
                        s16 tx = (pos_px(e->baseX) >> 3) - (e->frame - 1);
                        s16 ty = trapChaoTy(pos_px(e->baseX), pos_px(e->baseY));
                        s16 largura = 2 * e->frame, dx;
                        for (dx = 0; dx < largura; dx++)
                        {
                            levelSetDynTile(tx + dx, ty, 0, 0);
                            levelSetDynTile(tx + dx, ty + 1, 0, 0);
                        }
                        e->frame++;
                        e->timer--;
                        e->vel_y = 3;
                    }
                }
            }
            else if (e->tipo == ENEMY_PLANT)
            {
                /* updatePlant: sobe/desce a 0,5px/frame, inverte
                 * o ySpeed a cada 64 frames (battleDecision). */
                e->y += e->vel_y;
                if (e->timer > 0) e->timer--;
                else { e->timer = 64; e->vel_y = -e->vel_y; }
            }
            else if (e->tipo == ENEMY_CLOUD)
            {
                /* Original $40/$41: nuvem deriva a -$100 por
                 * 16 frames; vira raio e xSpeed += 8/frame --
                 * som e animacao (20 frames, raio crescendo
                 * 8px/frame ate 168) so comecam quando xSpeed
                 * sai de $FFxx (32 frames depois); no fim volta
                 * a nuvem com xSpeed -$100. frame: 0 nuvem,
                 * 1 raio (timer 52..1, raio visivel timer<=20). */
                e->x += e->vel_x;
                if (e->frame == 1) e->vel_x += 8;
                if (e->timer > 0)
                {
                    e->timer--;
                    if (e->frame == 1 && e->timer == 20)
                        XGM2_playPCM(sfx_raio, sizeof(sfx_raio), SOUND_PCM_CH2);
                    /* Fim do raio: volta a nuvem ja neste frame.
                     * Sem isto timer=0 pedia o frame 21 do
                     * spr_cloud (so existem 0..20) e o SGDK lia
                     * fora do array -- Address Error no Bingoo
                     * quando o ciclo do raio terminava na tela
                     * (relato do Henrique, 22/12). No original
                     * entity0x41 volta a $40 ao fim da animacao. */
                    if (e->frame == 1 && e->timer == 0)
                    { e->frame = 0; e->timer = 16; e->vel_x = -0x100; }
                }
                else if (e->frame == 0)
                {
                    e->frame = 1; e->timer = 52; e->animTimer = 0;
                }
                else { e->frame = 0; e->timer = 16; e->vel_x = -0x100; }
            }
            else if (e->tipo == ENEMY_ROCK)
            {
                /* $54: gravidade $10/frame, pousa e rola; vira
                 * ao bater na parede (xSpeed inverte). */
                e->vel_y += 0x10;
                e->x += e->vel_x;
                e->y += e->vel_y;
                if (e->vel_y > 0 && levelSolidAtPx(pos_px(e->x) + bx + 8, pos_px(e->y) + by + bh + 1))
                {
                    e->y = (pos_t)(((pos_px(e->y) + by + bh + 1) & ~7) - by - bh - 1) << 8;
                    e->vel_y = 0;
                }
                if (levelSolidAtPx(pos_px(e->x) + bx + ((e->vel_x > 0) ? bw : 0), pos_px(e->y) + by + 8))
                {
                    e->vel_x = -e->vel_x; e->virado = !e->virado;
                    if (e->spr) SPR_setHFlip(e->spr, e->virado);
                }
            }
            else if (e->tipo == ENEMY_FROG)
            {
                /* Original (jumpingUpdater): só pousa se houver tile
                 * sólido logo abaixo; se a pedra for quebrada, o sapo
                 * continua caindo até o próximo chão. */
                s16 feetX = ex + bx + (bw >> 1);
                s16 feetY = ey + by + bh;
                if (e->vel_y == 0 && levelSolidAtPx(feetX, feetY + 1))
                {
                    if (e->timer > 0) e->timer--;
                    else { e->vel_y = -0x180; e->timer = 16; }
                }
                else
                {
                    e->vel_y += 8;
                    e->y += e->vel_y;
                    ey = pos_px(e->y);
                    feetY = ey + by + bh;
                    if (e->vel_y > 0 && levelSolidAtPx(feetX, feetY + 1))
                    {
                        e->y = (pos_t)(((feetY + 1) & ~7) - by - bh - 1) << 8;
                        e->baseY = e->y;
                        e->vel_y = 0;
                    }
                }
            }
            else if (e->tipo == ENEMY_BIRD || e->tipo == ENEMY_BIRD_R)
            {
                /* Original (updateMonsterbirdLeft/Right): voa livre a
                 * 0,5px/frame e so vira ao encostar no terreno, num
                 * ponto so. A regra generica (nao move + vira) prendia
                 * o passaro entre as bolas da ilha, virando todo frame
                 * sem sair do lugar. Aqui ele sempre move e tem um
                 * respiro entre viradas p/ atravessar o aglomerado. */
                s16 frente = pos_px(e->x) + bx + ((e->vel_x > 0) ? bw : 0);
                s16 meioY = pos_px(e->y) + by + (bh >> 1);
                e->x += e->vel_x;
                if (e->timer > 0) e->timer--;
                else if (levelSolidAtPx(frente, meioY))
                {
                    e->vel_x = -e->vel_x;
                    e->virado = !e->virado;
                    e->timer = 32;
                    if (e->spr) SPR_setHFlip(e->spr, e->virado);
                }
            }
            else if (e->tipo == ENEMY_SCORPION || e->tipo == ENEMY_FLAME)
            {
                /* Original (flameOrScorpionLeft/Right): sem gravidade.
                 * Sonda a parede em (x ou x+16, y+9) e o chao logo
                 * abaixo da frente em y+17, usando a origem da
                 * entidade do SMS (spawn = e + ancora). Se bater ou
                 * faltar chao, vira e ja anda 0,5px no novo sentido
                 * neste frame (updater antes da integracao). Quebrar
                 * os blocos sob o corpo nao derruba: ele vira na
                 * beirada e pode ficar flutuando, igual ao original
                 * (Nibana 2, relato do Henrique em 22/12).
                 * 1o frame (timer=16 do init/reset): o updater
                 * esquerdo original so inicializa e anda 0,5px
                 * p/ esquerda SEM sondar. Sem isto o escorpiao
                 * da Radactian 2 (spawn x=320, na borda da caixa
                 * estrela, caveiras a direita) sondava caixa e
                 * caveira alternando e ficava preso dentro da
                 * caixa (relato do Henrique em 23/12). */
                s16 ox = pos_px(e->x) + ax, oy = pos_px(e->y) + ay;
                s16 frente = ox + ((e->vel_x > 0) ? 16 : 0);
                if (e->timer == 16) e->timer = 0;
                else if (levelSolidAtPx(frente, oy + 9) ||
                    !levelSolidAtPx(frente, oy + 17))
                {
                    e->vel_x = -e->vel_x;
                    e->virado = !e->virado;
                    if (e->spr) SPR_setHFlip(e->spr, e->virado);
                }
                e->x += e->vel_x;
            }
            else if (e->tipo != ENEMY_OCTOPUS && e->tipo != ENEMY_SEAHORSE &&
                     e->tipo != ENEMY_MONKEY && e->tipo != ENEMY_BEAR &&
                     e->tipo != ENEMY_LEAF && e->tipo != ENEMY_PLANT &&
                     e->tipo != ENEMY_CLOUD && e->tipo != ENEMY_FLAME_STILL &&
                     e->tipo < ENEMY_LIFE_ITEM)
            {
                pos_t nx = e->x + e->vel_x;
                s16 cx = pos_px(nx) + bx, cy = pos_px(e->y) + by;
                s16 frente = (e->vel_x > 0) ? (cx + bw) : cx;
                if (levelSolidAtPx(frente, cy + 2) ||
                    levelSolidAtPx(frente, cy + bh - 2))
                {
                    e->vel_x = -e->vel_x;
                    e->virado = !e->virado;
                    if (e->spr) SPR_setHFlip(e->spr, e->virado);
                }
                else e->x = nx;
            }

            if (e->spr && ((e->animTimer & 7) == 0 ||
                           e->tipo == ENEMY_BEAR || e->tipo == ENEMY_CLOUD ||
                           e->tipo == ENEMY_FROG || e->tipo == ENEMY_FLYFISH ||
                           e->sprFrame < 0))
            {
                s16 f = (e->tipo == ENEMY_BEAR)
                    ? ((e->frame == 0) ? (e->animTimer >= 18)
                       : (e->frame == 1) ? (3 + (e->animTimer >= 18))
                       : (e->frame == 2) ? (2 - (e->animTimer >= 32))
                       : (5 - (e->animTimer >= 32)))
                    : (e->tipo == ENEMY_MONKEY)
                    ? ((e->animTimer >> 6) & 1)
                    : (e->tipo == ENEMY_LEAF)
                    ? FRAME_LEAF
                    : (e->tipo == ENEMY_OX)
                    ? (e->frame > 0 ? 0 : ((e->animTimer >> 4) & 1))
                    : (e->tipo == ENEMY_FLYFISH)
                    ? (ENEMY_FLYFISH_L0 + (e->vel_y >= 0 ? 1 : 0))
                    : (e->tipo == ENEMY_FROG)
                    ? ((e->y != e->baseY) ? ENEMY_FROG_JUMP : ENEMY_FROG_STILL)
                    : (e->tipo == ENEMY_OCTOPUS)
                    ? ENEMY_OCTOPUS_0
                    : (e->tipo == ENEMY_TELEPATHY)
                    ? ITEM_TELEPATHY
                    : (e->tipo == ENEMY_LIFE_ITEM)
                    ? ITEM_LIFE_CASTLE
                    : (e->tipo == ENEMY_POWDER_ITEM)
                    ? ITEM_POWDER
                    : (e->tipo == ENEMY_LETTER)
                    ? ITEM_LETTER
                    : (e->tipo == ENEMY_ELDER)
                    ? ENEMY_ELDER_0
                    : (e->tipo == ENEMY_PRINCE)
                    ? (eggleLivre ? PRINCE_TALK0 : PRINCE_CAGED)
                    : (e->tipo == ENEMY_PLANT)
                    ? /* caule recortado por frame (48/38/28/18px):
                       * a base fica fixa e a planta afunda atras
                       * do piso/agua, como a prioridade do SMS;
                       * sem isto o caule atravessava o tijolo do
                       * castelo do Janken (relato 22/12) */
                      (s16)((pos_px(e->y) - pos_px(e->baseY) + 32) >> 3) > 3 ? 3
                      : (s16)((pos_px(e->y) - pos_px(e->baseY) + 32) >> 3) < 0 ? 0
                      : (s16)((pos_px(e->y) - pos_px(e->baseY) + 32) >> 3)
                    : (e->tipo == ENEMY_CLOUD)
                    ? ((e->frame && e->timer >= 1 && e->timer <= 20) ? (21 - e->timer) : 0)
                    : (e->tipo == ENEMY_FLAME_STILL)
                    ? (ENEMY_FLAME_STILL_L0 + ((e->animTimer >> 4) & 1))
                    : (enemyBaseFrame(e->tipo) + (((e->tipo == ENEMY_BAT || e->tipo == ENEMY_ROCK) ? (e->animTimer >> 3) : (e->animTimer >> 4)) & 1));
                if (f != e->sprFrame)
                {
                    e->sprFrame = f;
                    SPR_setAnimAndFrame(e->spr, (e->tipo == ENEMY_PLANT || e->tipo == ENEMY_CLOUD) ? 0 : (f >> 2), (e->tipo == ENEMY_PLANT || e->tipo == ENEMY_CLOUD) ? f : (f & 3));
                }
            }

            ex = pos_px(e->x);
            ey = pos_px(e->y);
            /* Respiro entre socos (touro/urso) decrementa sempre
             * que a entidade esta carregada, como o battleDecision
             * do $4A/$47 no original. Ficava dentro do portao de
             * +-80px do Alex abaixo: urso recuado ate a parede
             * direita da arena (ex 3032, Alex na entrada a 2840)
             * congelava em recuo p/ sempre, sem voltar a andar nem
             * levar dano dos minis da Capsula A, que atravessavam
             * ele sem contar golpe (relato do Henrique, m472). */
            if ((e->tipo == ENEMY_OX || e->tipo == ENEMY_BEAR) && e->timerBolha > 0)
                e->timerBolha--;
            if (e->tipo == ENEMY_CLOUD ||
                (ex > alexX - 80 && ex < alexX + 80 &&
                 ey > alexY - 80 && ey < alexY + 96))
            {
            if (e->tipo == ENEMY_TELEPATHY && jog->estado != ALEX_MORTO &&
                enemyBoxesOverlap(alexX, alexY, alexW, ALEX_H, ex + bx, ey + by, bw, bh))
            {
                /* $52 dado 1: bola de telepatia (v_hasTelepathyBall),
                 * SOUND_POWERUP; some ao encostar. */
                e->ativo = 0; temTelepatia = 1;
                if (e->spr) SPR_setVisibility(e->spr, HIDDEN);
                if (!demoAtiva) *score += 200; /* $52 = 200; demo nao pontua */
                XGM2_playPCM(sfx_powerup, sizeof(sfx_powerup), SOUND_PCM_CH3);
            }
            if ((e->tipo == ENEMY_LIFE_ITEM || e->tipo == ENEMY_POWDER_ITEM || e->tipo == ENEMY_LETTER) &&
                jog->estado != ALEX_MORTO &&
                enemyBoxesOverlap(alexX, alexY, alexW, ALEX_H, ex + bx, ey + by, bw, bh))
            {
                /* $52: dado 5 = vida extra, dado 2 = carta p/
                 * Nibana (v_hasLetterToNibana), SOUND_POWERUP. */
                e->ativo = 0;
                if (e->tipo == ENEMY_LIFE_ITEM) jog->vidas++;
                else if (e->tipo == ENEMY_POWDER_ITEM) jog->tem_po = 1;
                else jog->tem_carta = 1;
                if (e->spr) SPR_setVisibility(e->spr, HIDDEN);
                if (!demoAtiva) *score += 200; /* $52 = 200; demo nao pontua */
                XGM2_playPCM(sfx_powerup, sizeof(sfx_powerup), SOUND_PCM_CH3);
            }
            /* Urso: quem mata e so a ponta do facao (unknown2 do
             * descritor, _DATA_91D0_): andando/ golpeando p/
             * esquerda $AC (x+4,y+26,12x8), p/ direita $B4
             * (x+40,y+26,16x8); arma levantada $B0/$B8 fica no
             * alto (y..16, acima do Alex em pe) -- e o tempo de
             * aproximar, dar 2 socos no corpo e fugir. */
            {
            s16 kbx = bx, kby = by, kbw = bw, kbh = bh;
            /* Lanca/bloco grande descendo: no original o metatile
             * e solido e interactWithTile mata se o centro do
             * Alex (x+8,y+12) estiver dentro dele -- encostar/
             * ficar embaixo mata, mesmo com po/capsula. */
            if ((e->tipo == ENEMY_SPIKE_BLOCK || e->tipo == ENEMY_BIG_BLOCK) &&
                jog->estado != ALEX_MORTO && !jog->timer_bastao && !jog->voando)
            {
                s16 rw = (e->tipo == ENEMY_BIG_BLOCK) ? 32 : 16;
                s16 ry0 = (e->tipo == ENEMY_BIG_BLOCK) ? ey : ey + 8;
                s16 ry1 = (e->tipo == ENEMY_BIG_BLOCK) ? ey + 72 : ey + 24;
                if (alexX + 6 >= ex && alexX + 6 < ex + rw &&
                    alexY + 12 >= ry0 && alexY + 12 < ry1)
                {
                    jog->estado = ALEX_MORTO;
                    jog->timer_morte = 30;
                    jog->vel_y = -0x300;
                }
            }
            if (e->tipo >= ENEMY_LIFE_ITEM || (e->tipo == ENEMY_OX && e->frame > 0)) kbh = 0; /* itens/principe/blocos nao matam */
            /* Foguinho: caixa que mata menor que o sprite
             * (14x16 -> 7x11 apos o ajuste geral abaixo), p/ o
             * Alex passar encostando na beirada sem morrer. */
            if (e->tipo == ENEMY_FLAME || e->tipo == ENEMY_FLAME_STILL ||
                e->tipo == ENEMY_CIRCFLAME)
            { kbx += 3; kbw -= 6; kby += 2; kbh -= 4; }
            if (e->tipo == ENEMY_CLOUD)
            {
                /* Sem raio visivel a nuvem nao mata (caixa $00);
                 * com raio, altura $BC/$C0/$C4 por frame. */
                if (!e->frame || e->timer > 20) kbh = 0;
                else kbh = (e->timer > 12) ? 64 : (e->timer > 8) ? 120 : 168;
            }
            if (e->tipo == ENEMY_BEAR)
            {
                if (e->frame == 0 || (e->frame == 2 && e->animTimer >= 32))
                { kbx = 4; kby = 26; kbw = 12; kbh = 8; }
                else if (e->frame == 1 || e->frame == 3 && e->animTimer >= 32)
                { kbx = 40; kby = 26; kbw = 16; kbh = 8; }
                else if (e->frame == 2)
                { kbx = 16; kby = 0; kbw = 16; kbh = 16; }
                else
                { kbx = 8; kby = 0; kbw = 16; kbh = 16; }
            }
            /* Mais 1px de folga na caixa que mata, como um todo
             * (m292, pedido do Henrique). So dano: a caixa de
             * soco/coleta (bx/by/bw/bh) nao muda. */
            if (kbw > 1) { kbx++; kbw--; }
            if (kbh > 1) { kby++; kbh--; }
            /* Peixe pequeno ($30/$34): mais 1px de altura a
             * menos na caixa que mata (m454, pedido do
             * Henrique -- morria sem parecer encostar) e a
             * caixa 1px p/ baixo (m456: peixe passando por
             * baixo matava c/ distancia visivel -- o corte da
             * m454 era embaixo, nao ajudava nesse caso).
             * Sprite ocupa y+9..22; kill box fica y+11..22
             * (15x12), topo 2px dentro do sprite e fundo no
             * ultimo pixel dele, sem borda invisivel.
             * Original 16x14 em y+9. Soco/coleta intactos. */
            if (e->tipo == ENEMY_FISH && kbh > 1) { kbh--; kby++; }
            if (jog->timer_capsula_b > 0 && e->tipo != ENEMY_ELDER && e->tipo != ENEMY_TELEPATHY && e->tipo < ENEMY_LIFE_ITEM && e->tipo != ENEMY_PLANT && e->tipo != ENEMY_CLOUD &&
                e->tipo != ENEMY_FLAME && e->tipo != ENEMY_CIRCFLAME && e->tipo != ENEMY_FLAME_STILL &&
                jog->estado != ALEX_MORTO &&
                enemyBoxesOverlap(alexX - 8, alexY - 8, alexW + 16, ALEX_H + 16, ex + bx, ey + by, bw, bh))
            {
                /* Barreira da Capsula B: mata quem encosta. */
                if (e->tipo == ENEMY_OX) { if (!e->timerBolha) { e->timerBolha = 30; inimigosTouroSoco(e, score); } }
                else if (e->tipo == ENEMY_BEAR) { if (!e->timerBolha) { e->timerBolha = 30; inimigosUrsoSoco(e, score); } }
                else
                {
                    e->ativo = 0;
                    if (e->spr) SPR_setVisibility(e->spr, HIDDEN);
                    *score += inimigosPontos(e->tipo);
                    fumacaSpawn(ex, ey);
                    XGM2_playPCM(sfx_fumaca, sizeof(sfx_fumaca), SOUND_PCM_CH2);
                }
            }
            else if (e->tipo == ENEMY_BEAR && jog->montado &&
                     jog->estado != ALEX_MORTO &&
                     enemyBoxesOverlap(alexX, alexY, alexW, ALEX_H,
                                       ex + bx, ey + by, bw, bh))
            {
                /* Sukopako (actionState 7): nao e ferido e a
                 * colisao com o corpo $A8 conta como ataque --
                 * atropelar o urso acerta/recua ele, sem perder
                 * a moto. Antes so contava na ponta do facao. */
                if (!e->timerBolha) { e->timerBolha = 30; inimigosUrsoSoco(e, score); }
            }
            else if (e->tipo != ENEMY_ELDER && e->tipo != ENEMY_TELEPATHY && e->tipo < ENEMY_LIFE_ITEM && jog->estado != ALEX_MORTO && jog->timer_invencivel == 0 &&
                /* Na demo vale a caixa de colisao do descritor
                 * original (_DATA_91D0_): a pe/nadando x+6,y+4,
                 * 5x18 ($04); Peticopter x+2,y+1, 28x23 ($50).
                 * A caixa antiga do jogo (10x22) encostava no passaro da
                 * demo 4 e no tentaculo da demo 2 onde o original
                 * passa raspando. No jogo fica a caixa do descritor original por estado (jogadorCaixaDano, m457). */
                enemyBoxesOverlap(demoAtiva ? alexX + (jog->voando ? 2 : 6) : danoX,
                                  demoAtiva ? alexY + (jog->voando ? 1 : 4) : danoY,
                                  demoAtiva ? (jog->voando ? 28 : 5) : danoW,
                                  demoAtiva ? (jog->voando ? 23 : 18) : danoH,
                                  ex + kbx, ey + kby, kbw, kbh))
            {
                if (jog->voando)
                {
                    /* Original: hit no veiculo perde o Peticopter
                     * e o Alex cai (na agua, nada). */
                    jog->voando = 0;
                    jog->tem_peticopter = 0;
                    jog->timer_invencivel = 90;
                    jog->vel_y = 0;
                    jog->caindo_veiculo = 1;
                    /* Original _LABEL_389C_: SOUND_FALLING $9B */
                    jog->timer_queda_som = 198; /* 3,30 s a 60 fps */
                    XGM2_playPCM(sfx_queda, sizeof(sfx_queda), SOUND_PCM_CH3);
                }
                else if (jog->barco)
                {
                    /* Original: hit no barco perde o barco e cai
                     * (na agua, desce p/ a tela submersa). */
                    jog->barco = 0;
                    jog->timer_invencivel = 90;
                    jog->vel_y = 0;
                    jog->caindo_veiculo = 1;
                    jog->timer_queda_som = 198; /* 3,30 s a 60 fps */
                    XGM2_playPCM(sfx_queda, sizeof(sfx_queda), SOUND_PCM_CH3);
                }
                else if (jog->montado)
                {
                    /* Original: pilotando (actionState 7), Alex não é
                     * ferido e a colisão conta como ataque dele —
                     * atropelar mata o inimigo, sem perder a moto. */
                    if (e->tipo == ENEMY_OX) { if (!e->timerBolha) { e->timerBolha = 30; inimigosTouroSoco(e, score); } }
                    else if (e->tipo == ENEMY_BEAR) { if (!e->timerBolha) { e->timerBolha = 30; inimigosUrsoSoco(e, score); } }
                    else
                    {
                        e->ativo = 0;
                        if (e->spr) SPR_setVisibility(e->spr, HIDDEN);
                        *score += inimigosPontos(e->tipo);
                        fumacaSpawn(ex, ey);
                        XGM2_playPCM(sfx_fumaca, sizeof(sfx_fumaca), SOUND_PCM_CH2);
                    }
                }
                /* Fogo/planta/nuvem nao morrem no soco (original:
                 * circularFlame, updatePlant e entity0x40/41 nao
                 * chamam isAlexAttackingEntity; flameOrScorpion so
                 * chama se for escorpiao, data==0); encostar mata
                 * mesmo socando. */
                else if (socoAtivo && e->tipo != ENEMY_FLAME && e->tipo != ENEMY_CIRCFLAME && e->tipo != ENEMY_FLAME_STILL && e->tipo != ENEMY_LEAF && e->tipo != ENEMY_PLANT && e->tipo != ENEMY_CLOUD && e->tipo != ENEMY_TELEPATHY && e->tipo < ENEMY_LIFE_ITEM && e->tipo != ENEMY_PLANT && e->tipo != ENEMY_CLOUD &&
                         enemyBoxesOverlap(px, py, pw, ph, ex + bx, ey + by, bw, bh))
                {
                    if (e->tipo == ENEMY_OX) { if (!e->timerBolha) { e->timerBolha = 30; inimigosTouroSoco(e, score); } }
                    else if (e->tipo == ENEMY_BEAR) { if (!e->timerBolha) { e->timerBolha = 30; inimigosUrsoSoco(e, score); } }
                    else if (e->tipo == ENEMY_MERMAN) inimigosMermanSoco(e, score);
                    else if (e->tipo != ENEMY_ELDER)
                    {
                        e->ativo = 0;
                        if (e->spr) SPR_setVisibility(e->spr, HIDDEN);
                        *score += inimigosPontos(e->tipo);
                        fumacaSpawn(ex, ey);
                        XGM2_playPCM(sfx_fumaca, sizeof(sfx_fumaca), SOUND_PCM_CH2);
                    }
                }
                else if (e->tipo == ENEMY_BEAR && e->timerBolha > 0)
                {
                    /* urso recuando ($4A): nao mata */
                }
                else
                {
                    jog->estado = ALEX_MORTO;
                    jog->timer_morte = 30;
                    jog->vel_y = -0x300;
                }
            }
            else if (socoAtivo && e->tipo != ENEMY_FLAME && e->tipo != ENEMY_CIRCFLAME && e->tipo != ENEMY_FLAME_STILL && e->tipo != ENEMY_LEAF && e->tipo != ENEMY_PLANT && e->tipo != ENEMY_CLOUD && e->tipo < ENEMY_LIFE_ITEM &&
                     enemyBoxesOverlap(px, py, pw, ph, ex + bx, ey + by, bw, bh))
            {
                if (e->tipo == ENEMY_OX) { if (!e->timerBolha) { e->timerBolha = 30; inimigosTouroSoco(e, score); } }
                    else if (e->tipo == ENEMY_BEAR) { if (!e->timerBolha) { e->timerBolha = 30; inimigosUrsoSoco(e, score); } }
                else if (e->tipo == ENEMY_MERMAN) inimigosMermanSoco(e, score);
                else if (e->tipo != ENEMY_ELDER)
                {
                    e->ativo = 0;
                    if (e->spr) SPR_setVisibility(e->spr, HIDDEN);
                    *score += inimigosPontos(e->tipo);
                    fumacaSpawn(ex, ey);
                    XGM2_playPCM(sfx_fumaca, sizeof(sfx_fumaca), SOUND_PCM_CH2);
                }
            }
            }
            }
        }

        if (e->spr)
        {
            if (naTela && e->ativo)
            {
                /* Urso: frame 40x64 c/ facao inteiro (empinando a
                 * ponta sobe 16px acima da cabeca, _DATA_8ACB_/
                 * _8B85_); offset = recorte x de cada frame em
                 * tools/level8.py, p/ sprite e caixas ($AC/$B0/
                 * $B4/$B8) ficarem na mesma origem do original.
                 * Offset antigo punha o urso p/ direita 32px a
                 * esquerda da caixa: matava sem encostar. */
                {
                    static const s16 ursoOffX[6] = {0, 0, 8, 16, 16, 0};
                    s16 bf = 0;
                    if (e->tipo == ENEMY_BEAR)
                        bf = (e->frame == 0) ? (e->animTimer >= 18)
                           : (e->frame == 1) ? (3 + (e->animTimer >= 18))
                           : (e->frame == 2) ? (2 - (e->animTimer >= 32))
                           : (5 - (e->animTimer >= 32));
                    { s16 sxp = ex - camX + ((e->tipo == ENEMY_BEAR) ? ursoOffX[bf] : 0);
                      s16 syp = ey - camY + WIN_OFF_Y + ((e->tipo == ENEMY_BEAR) ? -16 : 0);
                      if (sxp != e->sprX || syp != e->sprY)
                      { e->sprX = sxp; e->sprY = syp; SPR_setPosition(e->spr, sxp, syp); }
                      if (e->tipo == ENEMY_PLANT) SPR_setPriority(e->spr, FALSE); }
                }
                if (e->sprVis != VISIBLE)
                { e->sprVis = VISIBLE; SPR_setVisibility(e->spr, VISIBLE); }
            }
            else if (e->sprVis != HIDDEN)
            { e->sprVis = HIDDEN; SPR_setVisibility(e->spr, HIDDEN); }
        }
    }

    bolhasUpdate(jog, camX, camY);
    dinheiroUpdate(jog, camX, camY);
itemUpdate(jog, camX, camY);
fantasmaUpdate(jog, camX, camY);
shockwaveUpdate(jog, camX, camY, score);
    capsulaUpdate(jog, camX, camY, score);
}

u8 inimigosPolvoRestante(u8 segundo)
{
    u16 i;
    u8 n = 0;
    for (i = 0; i < inimigosCount; i++)
        if (inimigos[i].ativo && inimigos[i].tipo == ENEMY_OCTOPUS &&
            ((pos_px(inimigos[i].x) >= 768) == (segundo != 0)))
            n++;
    return n;
}
