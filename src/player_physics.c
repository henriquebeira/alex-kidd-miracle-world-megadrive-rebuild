#include "player_internal.h"
#include "game_state.h"
#include "level.h"
#include "enemies.h"
#include "resources.h"

extern u8 demoAtiva;

static s16 abs16(s16 v)
{
    return (v < 0) ? -v : v;
}

/* Lama (Vila 6, Bingoo 10, Swamp 13, Nibana 2 15): tiles
 * 69-71, attr $70 NAO-solido no original akmw -- nao sustenta,
 * nao deixa lento e nao quebra o Peticopter na superficie.
 * O Alex afunda e morre quando a sonda do interactWithTile
 * (x+8, y+12; moto x+12; Peticopter y+4) entra no tile $70
 * (interactWithShopDoor -> setAlexDeathBit): player.c. O chao
 * comum do Bingoo (tiles 65-68, attr $80) nao e lama. */
/* Bits 3/4 do unknown3 do original (updateAlexSwiming e
 * updateAlexFlyingPeticopter): bit3 = descendo, bit4 = em
 * movimento vertical. Os helpers _LABEL_3BE1_/_3BF7_/_3C12_/
 * _3C28_ mexem nesses bits ao cruzar o zero -- sem eles a
 * demo 2 (nado) e a demo 4 (Peticopter) dessincronizam. */
static u16 nadoDescendo = 0;
static u16 nadoMovendo = 0;
static u16 petiDescendo = 0;
static u16 petiMovendo = 0;
static u16 petiAtivado = 0; /* bit 6 do unknown8 */
static u16 estavaNaAgua = 0;

void playerFisicaReset(void)
{
    nadoDescendo = 0;
    nadoMovendo = 0;
    petiDescendo = 0;
    petiMovendo = 0;
    petiAtivado = 0;
    estavaNaAgua = 0;
}

static void destruirMoto(Jogador *jog)
{
    jog->montado = 0;
    jog->tem_moto = 0;
    jog->vel_x = -0x100;
    jog->vel_y = -0x280;
    jog->no_chao = 0;
    jog->timer_invencivel = 60;
    /* m445: sem som ao destruir a moto (o $8C era inventado;
     * o original _LABEL_43F2_ nao pede som). */
}

static void processarColisaoMoto(Jogador *jog, s16 ax, s16 ay)
{
    /* Sondas exatas do original (updateAlexRidingMotorcycle
     * _LABEL_2FD5_): de=$0214 (Y+2, X+20) e de=$1218 (Y+18,
     * X+24). Quebravel quebra (_LABEL_4578_), solido comum
     * destroi a moto (_LABEL_43F2_); nao ha colisao generica
     * de parede p/ moto no original. */
    static const s16 frente[2][2] = { {20, 2}, {24, 18} };
    u8 k;

    if (!jog->montado) return;

    if (jog->na_agua)
    {
        destruirMoto(jog);
        return;
    }

    for (k = 0; k < 2 && jog->montado; k++)
    {
        s16 fx = ax + frente[k][0];
        s16 fy = ay + frente[k][1];
        u8 attr = levelAttrAt(fx >> 3, fy >> 3);
        if ((attr & 0xC0) == 0xC0)
        {
            s16 mx = (fx >> 3) & ~1;
            s16 my = (fy >> 3) & ~1;
            u8 tile = levelTileAt(mx, my);
            levelBreakMetatile(mx, my);
            blocoQuebradoEfeito(mx, my, tile, jog, 0); /* som $8C/$A3 la */
        }
        else if (attr & 0x80)
        {
            destruirMoto(jog);
            return;
        }
    }
}

/* Barco (updateAlexRidingBoat _LABEL_30C5_): sondas de=$0212
 * (d=Y+2, e=X+18) e de=$1214 (Y+18, X+20); tile solido
 * (attr bit7) quebra o barco (_LABEL_389C_: perde o veiculo
 * e cai). As sondas antigas trocavam X/Y e ficavam embaixo
 * das bolas vermelhas: a lancha nao quebrava nelas. */
static void perderBarco(Jogador *jog)
{
    jog->barco = 0;
    jog->vel_x = 0;
    jog->vel_y = 0;
    jog->no_chao = 0;
    jog->timer_invencivel = 60;
    jog->caindo_veiculo = 1;
    /* Original _LABEL_389C_: SOUND_FALLING $9B, cai de frente */
    jog->timer_queda_som = 198; /* 3,30 s a 60 fps */
    XGM2_playPCM(sfx_queda, sizeof(sfx_queda), SOUND_PCM_CH3);
}

static void processarColisaoBarco(Jogador *jog, s16 ax, s16 ay)
{
    if (!jog->barco) return;
    if (levelSolidAtPx(ax + 18, ay + 2) || levelSolidAtPx(ax + 20, ay + 18))
        perderBarco(jog);
}

static void atualizarVelocidades(Jogador *jog, u16 botoes, u16 botoes_novos, s16 ax, s16 ay)
{
    s16 accel, atrito, vel_max;

    /* Deslize agachado (original updateAlexWalking -> crouch ->
     * updateAlexCrouched): correndo e apertando baixo, o Alex
     * agacha mantendo o impulso e desliza com atrito $20
     * (applyFrictionMovingRight/Left de=$FFE0/$0020), passando
     * por baixo de passagens de 16px. Sondando a parede em
     * y+9/y+22 (de=$0902/$090E, a=$0D), nao em y+2 como em pe:
     * com a sonda de pe o teto da passagem barrava o deslize.
     * Soltando o baixo embaixo do teto ele continua agachado
     * (original: sem espaco p/ levantar nao sai do crouch) e
     * engatinha a $20 apertando a direcao; com baixo+direcao
     * so vira p/ o lado, sem andar. */
    {
        u8 estavaAgachado = jog->agachado;
        u8 tetoBaixo = levelSolidAtPx(ax + 2, ay + 2) ||
                        levelSolidAtPx(ax + ALEX_W - 2, ay + 2) ||
                        levelSolidAtPx(ax + 2, ay + 7) ||
                        levelSolidAtPx(ax + ALEX_W - 2, ay + 7);
        jog->agachado = 0;
        if (jog->no_chao && !jog->na_agua && !jog->socando &&
            !jog->montado && !jog->barco && !jog->voando &&
            ((botoes & BUTTON_DOWN) || (estavaAgachado && tetoBaixo)))
            jog->agachado = 1;
    }

    if (jog->na_agua)
    {
        /* Segurar o pulo (C = botao 1 do SMS) nadando acelera:
         * original _LABEL_363E_/_LABEL_369A_ com JOY_BTN1 usa
         * accel $20 e teto $0180 (1,5px/frame) em vez de
         * $10/$0100, e a animacao vai 2x mais rapida
         * (animationTimerResetValue $0A em vez de $14). */
        u8 rapido = (botoes & BUTTON_C) != 0;
        accel = rapido ? 0x20 : ALEX_NADO_ACCEL;
        atrito = ALEX_ATRITO_AR;
        vel_max = rapido ? 0x180 : ALEX_NADO_MAX;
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

    if (jog->timer_bastao > 0)
    {
        /* Bastao de Voo (alexHandler_336F, actionState 1): setas
         * movem a $0100 (1px/frame) nos 4 sentidos, sem gravidade;
         * sem cima/baixo balanca +- $80 a cada 4 frames. */
        if (jog->socando) { jog->vel_x = 0; jog->vel_y = 0; jog->no_chao = 0; jog->agachado = 0; return; } /* tickPunch: nao se move socando */
        if (botoes & BUTTON_LEFT) { jog->vel_x = -0x100; jog->olhando_esquerda = 1; }
        else if (botoes & BUTTON_RIGHT) { jog->vel_x = 0x100; jog->olhando_esquerda = 0; }
        else jog->vel_x = 0;
        if (botoes & BUTTON_UP) jog->vel_y = -0x100;
        else if (botoes & BUTTON_DOWN) jog->vel_y = 0x100;
        else jog->vel_y += ((jog->timer_anim >> 2) & 1) ? -0x80 : 0x80;
        if (jog->vel_y > 0x100) jog->vel_y = 0x100;
        if (jog->vel_y < -0x100) jog->vel_y = -0x100;
        if (ay < 4) { jog->y = (pos_t)4 << 8; if (jog->vel_y < 0) jog->vel_y = 0; }
        jog->no_chao = 0;
        jog->agachado = 0;
        return;
    }
    if (jog->voando && !petiAtivado)
    {
        /* Original: o Peticopter nao se move ate o primeiro
         * toque no botao 1 (bit 6 do unknown8 em
         * updateAlexFlyingPeticopter). Sem isso ele afundava
         * desde o spawn, batia nas bolas vermelhas e subia no
         * passaro -- a demo 4 perdia o veiculo no comeco. */
        if (botoes_novos & BUTTON_C)
            petiAtivado = 1;
        else
        {
            jog->vel_x = 0;
            jog->vel_y = 0;
            jog->no_chao = 0;
            jog->agachado = 0;
            return;
        }
    }
    if (jog->voando)
    {
        /* Peticopter (updateAlexFlyingPeticopter): acel. $40, max $200 */
        if (botoes & BUTTON_LEFT)
        {
            jog->vel_x -= 0x40;
            if (jog->vel_x < -0x200) jog->vel_x = -0x200;
            jog->olhando_esquerda = 1;
        }
        else if (botoes & BUTTON_RIGHT)
        {
            jog->vel_x += 0x40;
            if (jog->vel_x > 0x200) jog->vel_x = 0x200;
            jog->olhando_esquerda = 0;
        }
        else if (jog->vel_x > 0)
        {
            jog->vel_x -= 0x20;
            if (jog->vel_x < 0) jog->vel_x = 0;
        }
        else if (jog->vel_x < 0)
        {
            jog->vel_x += 0x20;
            if (jog->vel_x > 0) jog->vel_x = 0;
        }
    }
    else if (jog->barco)
    {
        /* Barco: direita acelera $40 ate $280, esquerda freia
         * $40 ate o minimo $100 (nunca para nem da re). */
        jog->olhando_esquerda = 0;
        if (botoes & BUTTON_RIGHT)
        {
            jog->vel_x += 0x40;
            if (jog->vel_x > 0x280) jog->vel_x = 0x280;
        }
        else if (botoes & BUTTON_LEFT)
        {
            jog->vel_x -= 0x40;
            if (jog->vel_x < 0x100) jog->vel_x = 0x100;
        }
        else if (jog->vel_x < 0x100)
            jog->vel_x = 0x100;
    }
    else if (jog->montado)
    {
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
        else if (jog->vel_x < 0x100)
        {
            jog->vel_x = 0x100;
        }
    }
    else if (!jog->agachado && (!jog->socando || !jog->no_chao))
    {
        /* Soco no ar (original updateAlexInAir): mantem o impulso
         * e o controle horizontal -- tickPunch nao bloqueia a
         * aceleracao. So no chao o soco para o Alex (walking ->
         * idle + resetEntityUnknown3AndAlexSpeed). Antes o soco
         * aplicava atrito de chao tambem no ar e o Alex dava uma
         * paradinha no meio do pulo. */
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
    else if (jog->agachado && !(botoes & BUTTON_DOWN) &&
             (botoes & (BUTTON_LEFT | BUTTON_RIGHT)) &&
             jog->vel_x > -0x20 && jog->vel_x < 0x20)
    {
        /* Engatinhar sob o teto (updateAlexCrouched sem baixo:
         * xSpeed = $0020/$FFE0): so depois que o deslize para;
         * com impulso maior o atrito abaixo continua mandando. */
        jog->vel_x = (botoes & BUTTON_LEFT) ? -0x20 : 0x20;
        jog->olhando_esquerda = (botoes & BUTTON_LEFT) ? 1 : 0;
    }
    else
    {
        /* Deslize agachado / soco no chao: atrito $20 do original */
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

    if (jog->voando)
    {
        /* Peticopter (updateAlexFlyingPeticopter): toque no C
         * (botao 1) dispara stateTimer=7; segurar nao repete.
         * Subindo (bit3=0, _LABEL_37D5_): pedal acelera -$40
         * com teto -$200 (_LABEL_3BE1_); sem pedal a gravidade
         * +$20 para no zero e liga o bit3 (_LABEL_3BF7_).
         * Descendo (bit3=1, _LABEL_382B_): pedal freia a queda
         * de $40 em $40 e so cruza p/ cima depois de zerar
         * (_LABEL_3C28_) -- zerar a queda de uma vez fazia a
         * demo 4 subir demais e perder o veiculo; sem pedal,
         * gravidade +$20 ate $100 (_LABEL_3C12_). */
        if ((botoes_novos & BUTTON_C) && jog->timer_pedal == 0)
            jog->timer_pedal = 7;
        if (jog->timer_pedal > 0)
        {
            jog->peti_anim_reset = 2; /* pedalada rapida, ver player.c */
            jog->timer_pedal--;
            if (!petiDescendo)
            {
                jog->vel_y -= 0x40;
                if (jog->vel_y < -0x200) jog->vel_y = -0x200;
                petiMovendo = 1;
            }
            else if (!petiMovendo)
            {
                jog->vel_y = 0;
                petiDescendo = 0;
            }
            else if (jog->vel_y > 0x40)
                jog->vel_y -= 0x40;
            else if (jog->vel_y == 0x40)
                jog->vel_y = 0;
            else
            {
                jog->vel_y = 0;
                petiDescendo = 0;
                petiMovendo = 0;
            }
        }
        else if (!petiDescendo)
        {
            /* _LABEL_3BF7_ exato: so cruzar de subida p/ zero
             * liga o bit3; ja caindo (vel_y >= 0) a gravidade
             * continua somando sem ligar o bit3. */
            if (!petiMovendo || (jog->vel_y < 0 && jog->vel_y >= -0x20))
            {
                jog->vel_y = 0;
                petiDescendo = 1;
                petiMovendo = 0;
            }
            else if (jog->vel_y >= 0)
            {
                /* Ja descendo com bit3 limpo (ex.: encostou no
                 * topo da tela): vale a gravidade do descendo
                 * (_LABEL_3C12_, +$20 ate $100). Somar sem teto
                 * fazia o Peticopter despencar cada vez mais
                 * rapido ao soltar o pulo (Henrique). */
                petiDescendo = 1;
                petiMovendo = 1;
                jog->vel_y += 0x20;
                if (jog->vel_y > 0x100) jog->vel_y = 0x100;
            }
            else
                jog->vel_y += 0x20;
        }
        else
        {
            jog->vel_y += 0x20;
            if (jog->vel_y > 0x100) jog->vel_y = 0x100;
            petiMovendo = 1;
        }
        if (ay < 8)
        {
            /* Topo da tela (original _LABEL_37D5_ +++: yPos < $04
             * zera ySpeed, liga bit3 e limpa bit4). So zerar a
             * velocidade deixava bit3 limpo com bit4 ligado e a
             * gravidade somava sem teto na descida. */
            jog->y = (pos_t)8 << 8;
            if (jog->vel_y < 0)
            {
                jog->vel_y = 0;
                petiDescendo = 1;
                petiMovendo = 0;
            }
        }
        jog->no_chao = 0;
        jog->agachado = 0;
        jog->socando = 0;
    }
    else if (jog->na_agua)
    {
        /* Superficie da fase 3: nao sai da agua nem segurando cima
         * (antes a trava so valia sem apertar e o Alex subia p/ a
         * faixa azul do ceu). */
        if (lvl_atual == 3 && ay < 20)
        {
            jog->y = (pos_t)20 << 8;
            if (jog->vel_y < 0) jog->vel_y = 0;
        }
        /* Superficie da fase 5 (y=160): nadando nao sai da agua,
         * fica com a cabeca de fora (ay=140). Na parte submersa
         * (telas 17-20, y>=192) nao volta p/ a parte de voo:
         * original desliga o scroll p/ cima depois da descida. */
        /* ay>164: ja desceu p/ o submerso (na parte de voo a
         * descida dispara em ay>=140, antes de chegar aqui).
         * Sem o ay>164 a trava so valia com ay>=192 e nadando
         * p/ cima o Alex cruzava y=192, voltando p/ a parte de
         * voo e desmascarando peixe voador/passaro. */
        if ((lvl_atual == 5 || lvl_atual == 9) && ay > 164 && ay < 196)
        {
            jog->y = (pos_t)196 << 8;
            if (jog->vel_y < 0) jog->vel_y = 0;
        }
        else if ((lvl_atual == 5 || lvl_atual == 9) && ay < 140)
        {
            jog->y = (pos_t)140 << 8;
            if (jog->vel_y < 0) jog->vel_y = 0;
        }
        if ((lvl_atual == 1 || lvl_atual == 16 || lvl_atual == 17) &&
            !(botoes & BUTTON_DOWN) &&
            !levelSolidAtPx(ax + ALEX_W / 2, ay + 4) &&
            (!levelWaterAtPx(ax + ALEX_W / 2, ay + 4) ||
             (lvl_atual == 16 &&
              levelTileAt((ax + 12) >> 3, (ay + 1) >> 3) >= 87 &&
              levelTileAt((ax + 12) >> 3, (ay + 1) >> 3) <= 89)))
        /* Original updateAlexSwiming: so sobe (empuxo ou cima)
         * se o tile em (x+12,y+1) for agua (attr $20); espinho
         * acima cai em _LABEL_35BE_ e nao sobe p/ dentro dele.
         * Boiando abaixo dos espinhos nao morre encostando.
         * Solido na cabeca vem antes (_LABEL_35E3_: so zera a
         * velocidade), nao afunda: sem a guarda, encostar a
         * cabeca num bloco/alga puxava p/ baixo (Henrique). */
        {
            /* Superficie (original _LABEL_35BE_): cabeca fora
             * da agua afunda devagar (ySpeed $0080), sem o
             * empuxo puxar p/ fora e flipar o estado. Boia
             * com a cabeca de fora, sprite de nado. */
            jog->vel_y = 0x80;
            nadoDescendo = 1; /* _LABEL_35BE_: or $18 */
            nadoMovendo = 1;
        }
        else if (!nadoDescendo && (botoes & BUTTON_DOWN))
        {
            /* Original: apertar baixo subindo nao acelera p/
             * baixo na hora. Com bit4 ligado freia a subida de
             * $10 em $10 (_LABEL_3BF7_) e so ao cruzar o zero
             * liga o bit3; sem bit4 so liga o bit3 e retorna
             * com a velocidade intacta. Acelerar direto fazia a
             * demo 2 mergulhar fundo demais. */
            if (!nadoMovendo)
                nadoDescendo = 1;
            else if (jog->vel_y < 0 && jog->vel_y < -0x10)
                jog->vel_y += 0x10;
            else if (jog->vel_y < 0)
            {
                jog->vel_y = 0;
                nadoDescendo = 1;
                nadoMovendo = 0;
            }
            else
            {
                /* Ja descendo com bit3 limpo (ex.: caiu na agua
                 * segurando baixo): original entra no nado com
                 * bit3 pelo sinal do ySpeed e o _LABEL_3C12_
                 * limita a descida a $0100. Somar $10 sem teto
                 * acelerava o mergulho sem parar (Henrique). */
                nadoDescendo = 1;
                nadoMovendo = 1;
                jog->vel_y += ALEX_NADO_ACCEL;
                if (jog->vel_y > ALEX_NADO_MAX) jog->vel_y = ALEX_NADO_MAX;
            }
        }
        else if (nadoDescendo && (botoes & BUTTON_DOWN))
        {
            /* Original _LABEL_35F8_: descer e' bc=$0100/de=$0010
             * (max 1px/frame), nao os valores de subir. */
            jog->vel_y += ALEX_NADO_ACCEL;
            nadoMovendo = 1;
            if (jog->vel_y > ALEX_NADO_MAX) jog->vel_y = ALEX_NADO_MAX;
        }
        else if (nadoDescendo)
        {
            /* Soltou o baixo (_LABEL_35F8_ -> _LABEL_3C28_):
             * freia a descida de $10 (ou $20 com cima) em $10,
             * parando um frame no zero antes de o empuxo subir.
             * Zerar de uma vez fazia a demo 2 subir cedo demais. */
            s16 freio = (botoes & BUTTON_UP) ? 0x20 : 0x10;
            if (!nadoMovendo)
            {
                jog->vel_y = 0;
                nadoDescendo = 0;
            }
            else if (jog->vel_y > freio)
                jog->vel_y -= freio;
            else if (jog->vel_y == freio)
                jog->vel_y = 0;
            else
            {
                jog->vel_y = 0;
                nadoDescendo = 0;
                nadoMovendo = 0;
            }
        }
        else if ((botoes & BUTTON_UP) &&
            levelWaterAtPx(ax + ALEX_W / 2, ay + 12))
        {
            /* Subir com cima: bc=$FE80/de=$FFE0 (_LABEL_3BE1_) */
            jog->vel_y -= ALEX_NADO_SOBE_ACCEL;
            if (jog->vel_y < -ALEX_NADO_SOBE_MAX) jog->vel_y = -ALEX_NADO_SOBE_MAX;
            nadoMovendo = 1;
        }
        else
        {
            /* Empuxo sem direcao: bc=$FF00/de=$FFF0 */
            if (lvl_atual == 1 && ay < WATER_LINE_Y - 4 &&
                jog->vel_y < 0)
            {
                jog->vel_y = 0;
                jog->y = (pos_t)(WATER_LINE_Y - 4) << 8;
            }
            jog->vel_y -= ALEX_NADO_GRAVIDADE;
            if (jog->vel_y < -ALEX_NADO_QUEDA_MAX)
                jog->vel_y = -ALEX_NADO_QUEDA_MAX;
            nadoMovendo = 1;
        }
        jog->no_chao = 0;
    }
    else
    {
        if ((botoes_novos & BUTTON_C) && jog->no_chao && !jog->agachado)
        {
            jog->vel_y = jog->barco
                ? (s16)(-0x200 - (jog->vel_x >> 1))
                : jog->montado
                ? (s16)(-0x240 - (jog->vel_x >> 1))
                : -ALEX_PULO_FORCA;
            /* Na demo vale o pulo original inteiro: tempo 21
             * (stateTimer $16, decrementado no 1o frame) e forca
             * -(ALEX_JUMP_FORCE + |xSpeed|/4) do updateAlexInAir
             * -- correndo o pulo original e' MAIS forte, nao
             * mais fraco; com o sinal trocado a demo 3 nao
             * subia nas bolas. No jogo fica o pulo maior pedido
             * pelo Henrique (ALEX_PULO_TEMPO, formula atual). */
            jog->timer_pulo = jog->barco ? 16 : jog->montado ? 18 : demoAtiva ? 21 : ALEX_PULO_TEMPO;
            jog->no_chao = 0;
            XGM2_playPCM(sfx_pulo, sizeof(sfx_pulo), SOUND_PCM_CH1);
        }
        if ((botoes & BUTTON_C) && jog->timer_pulo > 0 && jog->vel_y < 0)
        {
            jog->vel_y = jog->barco
                ? (s16)(-0x200 - (jog->vel_x >> 1))
                : jog->montado
                ? (s16)(-0x240 - (jog->vel_x >> 1))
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
}

/* Peticopter x bola vermelha/parede (original
 * updateAlexFlyingPeticopter): lateral so para (_LABEL_39ED_),
 * embaixo pousa (_LABEL_382B_, sonda y+32) e so o topo da
 * helice encostando perde o veiculo (_LABEL_37D5_, sondas
 * y+2 -> _LABEL_388E_). Sem perda lateral nem por baixo. */

static void aplicarMovimentoEColisao(Jogador *jog, u16 botoes, s16 ax, s16 ay)
{
    s32 nx, ny;
    /* Barco: largura 18 (sonda da frente em x+$12); com 24 a
     * colisao generica parava antes da sonda encostar na bola
     * vermelha e o barco ficava travado sem quebrar. */
    s16 colW = jog->barco ? 18 : (jog->montado || jog->voando) ? 24 : ALEX_W;
    /* Pe direito na borda do corpo (x+11): com x+10, pousar na
     * beirada da plataforma central da telepatia (corpo ja sobre
     * ela, sonda ainda na lava) nao sustentava e ele afundava. */
    s16 peDir = (colW == ALEX_W) ? ALEX_W - 1 : colW - 2;

    nx = jog->x + jog->vel_x;
    {
        s16 nx_px = pos_px(nx);
        /* No ar (original updateAlexInAir, _LABEL_39ED_): sondas
         * laterais em y+$07+ySpeed.high e +$08 — bem mais baixas
         * que y+2/y+23. Com as sondas antigas, descendo a fenda
         * da bola de telepatia (Mt. Kave) segurando direita, o
         * teto da plataforma central bloqueava ate tarde demais
         * e o Alex caia na lava da esquerda sem tempo de sair. */
        u8 noAr = !jog->no_chao && !jog->na_agua && !jog->montado &&
                  !jog->voando && !jog->barco;
        s16 sondaAr = ay + 7 + (jog->vel_y >> 8);
        /* Moto: sem parede generica, igual ao original -- quem
         * manda sao as sondas de processarColisaoMoto (quebra
         * quebravel, destroi em solido). A parede generica
         * zerava vel_x ao encostar no bloco quebravel antes da
         * sonda quebra-lo no frame seguinte: a moto perdia toda
         * a velocidade a cada bloco e reacelerava do zero
         * (Henrique, 22/12: videos Mega x Master, scroll
         * ~4-5px/quadro a 30fps contra 8px do Master). */
        if (jog->montado)
        {
        }
        else if (jog->vel_x > 0)
        {
            /* Nado (original _LABEL_363E_): sondas laterais em
             * x+1/x+$17, y+3 e y+3+$0A. Sondas baixas (10/13)
             * deixavam passar pelo canto diagonal entre dois
             * blocos que se tocam num ponto. */
            s16 rx = jog->na_agua ? nx_px + 23 : nx_px + colW;
            /* Agachado (updateAlexCrouched): parede em y+9/y+22,
             * p/ deslizar por baixo de passagem de 16px. */
            s16 cy1 = jog->na_agua ? ay + 3 : noAr ? sondaAr
                      : jog->agachado ? ay + 9 : ay + 2;
            s16 cy2 = jog->na_agua ? ay + 13 : noAr ? sondaAr + 8
                      : jog->agachado ? ay + 22 : ay + ALEX_H - 1;
            u8 hit1 = levelSolidAtPx(rx, cy1);
            u8 hit2 = levelSolidAtPx(rx, cy2);

            if (jog->na_agua && (hit1 || hit2))
            {
                /* Original (_LABEL_363E_/_LABEL_369A_): sonda na
                 * parede zera a velocidade, sem reposicionar nem
                 * deslizar. A gambiarra da m396 (manter impulso,
                 * deslize de canto, diagonal) saiu: a causa do
                 * cantinho era o attr 0 do bloco quebrado na
                 * agua (level.c), nao a parede. */
                nx = jog->x;
                jog->vel_x = 0;
            }
            else if (!jog->na_agua && (hit1 || hit2))
            {
                /* Sem empurrar de volta: se ja passou da borda do
                 * tile (raspando a parede caindo), fica onde esta
                 * — o original so zera a velocidade, nao reposiciona. */
                s16 borda = ((rx >> 3) << 3) - colW;
                nx = (borda > ax) ? ((pos_t)borda << 8) : jog->x;
                jog->vel_x = 0;
            }
        }
        else if (jog->vel_x < 0)
        {
            s16 lx = jog->na_agua ? nx_px + 1 : nx_px;
            /* Agachado (updateAlexCrouched): parede em y+9/y+22,
             * p/ deslizar por baixo de passagem de 16px. */
            s16 cy1 = jog->na_agua ? ay + 3 : noAr ? sondaAr
                      : jog->agachado ? ay + 9 : ay + 2;
            s16 cy2 = jog->na_agua ? ay + 13 : noAr ? sondaAr + 8
                      : jog->agachado ? ay + 22 : ay + ALEX_H - 1;
            u8 hit1 = levelSolidAtPx(lx, cy1);
            u8 hit2 = levelSolidAtPx(lx, cy2);

            if (jog->na_agua && (hit1 || hit2))
            {
                /* Idem direita: original zera a velocidade. */
                nx = jog->x;
                jog->vel_x = 0;
            }
            else if (!jog->na_agua && (hit1 || hit2))
            {
                s16 borda = ((nx_px >> 3) + 1) << 3;
                nx = (borda < ax) ? ((pos_t)borda << 8) : jog->x;
                jog->vel_x = 0;
            }
        }
    }

    if (lvl_atual == 1 && jog->vel_x > 0 && (ay + ALEX_H) < WATER_LINE_Y &&
        (ax + colW) <= SHAFT_RIGHT_X)
    {
        /* Comparar em ponto fixo, nao so o pixel inteiro: na
         * borda ele avancava fracoes de pixel por alguns frames,
         * passava 1px e o clamp puxava de volta -- segurando
         * direita ficava tremendo (Henrique, 22/12). No limite
         * exato, para como na borda esquerda. */
        if (nx + ((pos_t)colW << 8) > ((pos_t)SHAFT_RIGHT_X << 8))
        {
            nx = ((SHAFT_RIGHT_X - colW) << 8);
            jog->vel_x = 0;
        }
    }
    jog->x = nx;

    ax = pos_px(jog->x);
    ny = jog->y + jog->vel_y;
    {
        s16 ny_px = pos_px(ny);
        if (jog->voando && !petiDescendo &&
            (levelSolidAtPx(ax + 4, ny_px + 2) ||
             levelSolidAtPx(ax + 20, ny_px + 2) ||
             levelSolidAtPx(ax + 4, ay + 2) ||
             levelSolidAtPx(ax + 20, ay + 2)))
        {
            /* Peticopter (original _LABEL_37D5_): sondas no topo
             * (y+2, x+4 e x+4+$10) encostando em solido perde o
             * veiculo (_LABEL_388E_) -- bater o topo da helice
             * no teto quebra. A sonda roda sempre que nao esta
             * caindo (bit 3 do unknown3); com vel_y<0 apenas, o
             * teto no topo do mapa nao quebrava: a trava ay<8
             * zera vel_y antes da colisao, e pairando encostado
             * no teto tambem nao quebrava. Caindo o original
             * pula a sonda e so checa o chao (_LABEL_382B_):
             * pousar EM CIMA da pedra nao perde, e de lado
             * tambem so para (_LABEL_39ED_). */
            jog->voando = 0;
            jog->tem_peticopter = 0;
            jog->vel_x = 0;
            jog->vel_y = -0x200;
            jog->no_chao = 0;
            jog->timer_invencivel = 60;
            jog->caindo_veiculo = 1;
            jog->timer_queda_som = 198; /* 3,30 s a 60 fps */
            XGM2_playPCM(sfx_queda, sizeof(sfx_queda), SOUND_PCM_CH3);
            if (lvl_atual != 5 && lvl_atual != 13) tocarMusica(2);
            ny = jog->y;
        }
        else if (jog->barco && jog->vel_y > 0 &&
                 (levelSolidAtPx(ax + 2, ny_px + 16) ||
                  levelSolidAtPx(ax + 15, ny_px + 16)))
        {
            /* Caindo de barco (original updateAlexRidingBoatInAir
             * -> _LABEL_3AE8_): sondas inferiores x+2/x+$0F em
             * y+$10+ySpeed.high; solido (bola vermelha) perde a
             * lancha (_LABEL_389C_), nao pousa nela. Agua
             * (attr $20) pousa -- ramo seguinte, y=144. */
            perderBarco(jog);
            ny = jog->y;
        }
        else if (jog->barco && jog->vel_y > 0 && ny_px >= 144 && ay <= 148)
        {
            /* Barco pousa na agua em y=144 (original spawnRidingBoat
             * y=$90; casco mergulha na superficie y=160), se nao
             * bateu numa pedra (processarColisaoBarco). */
            ny = ((pos_t)144) << 8;
            jog->vel_y = 0;
            jog->no_chao = 1;
        }
        else if (jog->vel_y > 0 && !jog->barco)
        {
            /* Barco fora do pouso generico: no original
             * (updateAlexRidingBoatInAir) nao ha chao -- caindo,
             * ou a sonda do casco (y+$10) bate em solido e perde
             * a lancha (_LABEL_389C_), ou pousa na agua. Com o
             * pouso generico (pes em y+24) ele sustentava a
             * lancha em cima da bola vermelha 8px antes de a
             * sonda do casco encostar, e dava p/ subir na bola
             * com a lancha (Henrique, 22/12). */
            /* Nado (original _LABEL_35F8_): chao em y+$0F, sondas
             * x+3 e x+$10, checadas na posicao ATUAL antes de
             * descer: sonda em solido zera a velocidade. A guarda
             * antiga ignorava a colisao se a sonda atual ja
             * estivesse em solido -- mas pousado ela fica exatamente
             * no topo do chao (solido), entao no frame seguinte
             * segurando baixo o Alex afundava entre os blocos e o
             * chao ate dentro da terra. */
            /* Peticopter: sonda do chao em y+32 (original
             * _LABEL_382B_ de=$2004), sprite de 32px -- com
             * ALEX_H ele afundava 8px no chao/lama antes de
             * parar, saindo da loja enterrado. */
            s16 alt = jog->voando ? 32 : jog->na_agua ? 15 : ALEX_H;
            s16 by = ny_px + alt;
            if (jog->na_agua &&
                (levelSolidAtPx(ax + 3, ay + alt) ||
                 levelSolidAtPx(ax + 16, ay + alt)))
            {
                ny = jog->y;
                jog->vel_y = 0;
                jog->no_chao = 1;
                nadoMovendo = 0;
                if (!(botoes & BUTTON_DOWN)) nadoDescendo = 0;
            }
            else if (levelSolidAtPx(ax + (jog->na_agua ? 3 : jog->voando ? 4 : 2), by) ||
                     levelSolidAtPx(ax + (jog->na_agua ? 16 : jog->voando ? 20 : peDir), by))
            {
                ny = (((by >> 3) << 3) - alt) << 8;
                jog->vel_y = 0;
                /* $B1 SOUND_FX_1 do original (updateAlexInAir):
                 * pousar corta o som do pulo (canal 1). m451:
                 * pousar tambem corta o $9B da queda de veiculo
                 * no mesmo frame em que a animacao de frente
                 * para (Henrique: som alto e seguindo apos o
                 * pouso; o $9B tem 3,30 s e a queda dura bem
                 * menos). So corta se o $9B ainda estaria
                 * tocando, p/ nao matar efeito posterior do
                 * canal 3 numa queda longa. */
                if (!jog->no_chao && !jog->voando)
                {
                    if (!jog->na_agua) XGM2_stopPCM(SOUND_PCM_CH1);
                    if (jog->caindo_veiculo && jog->timer_queda_som)
                        XGM2_stopPCM(SOUND_PCM_CH3);
                    jog->timer_queda_som = 0;
                }
                jog->no_chao = 1;
                if (jog->voando) petiMovendo = 0; /* _LABEL_3875_ */
                if (jog->na_agua)
                {
                    nadoMovendo = 0;
                    if (!(botoes & BUTTON_DOWN)) nadoDescendo = 0;
                }
            }
            else
            {
                jog->no_chao = 0;
            }
        }
        else if (jog->vel_y < 0 && !jog->voando)
        {
            /* Peticopter fora daqui: no original nao ha teto
             * generico -- quem manda e a sonda do topo acima
             * (_LABEL_37D5_, y+2 x+4/x+20 -> perde o veiculo).
             * O teto generico parava o Peticopter alinhado
             * embaixo da fileira de bolas vermelhas da Fathom 2
             * (y multiplo de 8) e a sonda y+2 nunca entrava na
             * bola: batendo o topo nela nao perdia (Henrique).
             * Nado (original): teto em y+1, sondas x+3/x+$0C */
            s16 topo = jog->na_agua ? ny_px + 1 : ny_px;
            if (levelSolidAtPx(ax + (jog->na_agua ? 3 : 2), topo) ||
                levelSolidAtPx(ax + (jog->na_agua ? 12 : colW - 2), topo))
            {
                /* Nado: original _LABEL_35E3_ so zera ySpeed, sem
                 * reposicionar. O snap p/ baixo do tile teleportava
                 * o Alex p/ baixo ao encostar a cabeca na alga/bloco
                 * solido subindo pelo empuxo, sem controlar
                 * (Henrique, 23/12). Fora da agua mantem o snap. */
                ny = jog->na_agua ? jog->y
                     : ((((topo >> 3) + 1) << 3)) << 8;
                jog->vel_y = 0;
                jog->timer_pulo = 0;
                if (jog->na_agua)
                {
                    nadoMovendo = 0;
                    if (botoes & BUTTON_DOWN) nadoDescendo = 1;
                }
            }
        }
    }
    jog->y = ny;

    if (jog->barco && pos_px(jog->y) == 144) jog->no_chao = 1;
    if (jog->vel_y == 0 && !jog->na_agua && !jog->barco)
    {
        ax = pos_px(jog->x);
        ay = pos_px(jog->y);
        if (!levelSolidAtPx(ax + 2, ay + ALEX_H + 1) &&
            !levelSolidAtPx(ax + peDir, ay + ALEX_H + 1))
            jog->no_chao = 0;
    }
}

void playerAtualizarFisica(Jogador *jog, u16 botoes, u16 botoes_novos)
{
    s16 ax = pos_px(jog->x);
    s16 ay = pos_px(jog->y);

    /* Entrar na agua (original, inicio do ALEX_SWIMING): bit3
     * pelo sinal do ySpeed -- caindo ja entra descendo, e o
     * _LABEL_3C12_ limita o mergulho a $0100. Sem sincronizar,
     * o bit velho fazia segurar baixo acelerar sem teto. */
    if (jog->na_agua && !estavaNaAgua)
        nadoDescendo = (jog->vel_y >= 0);
    estavaNaAgua = jog->na_agua;

    processarColisaoMoto(jog, ax, ay);
    processarColisaoBarco(jog, ax, ay);
    atualizarVelocidades(jog, botoes, botoes_novos, ax, ay);
    aplicarMovimentoEColisao(jog, botoes, ax, ay);
}
