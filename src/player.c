#include "player_internal.h"
#include "level.h"
#include "resources.h"


/* Sonda de tile em faixa com UMA leitura (antes cada sonda de
 * espinho/lava lia o tile 2x por frame -- slowdown no nado
 * do Janken, m280). */
static u8 tileEntre(s16 tx, s16 ty, u8 lo, u8 hi)
{
    u8 t = levelTileAt(tx, ty);
    return t >= lo && t <= hi;
}

/* Espinhos/lancas dos castelos e do trono (m321, pedido do
 * Henrique: encostar de qualquer lado mata): varre a caixa
 * toda do Alex (1px de folga nas bordas) atras de tile de
 * espinho com attr $60 (original: interactWithTile com attr
 * $60 cai em setAlexDeathBit; a sonda unica do centro
 * deixava passar pes/cabeca/cantos). Castelos tiles 64-68
 * (corrente/barra/pontas da lanca $10 e da barra $13,
 * espinhos 65-68); trono do Cragg tiles 98-101. Na agua do
 * Janken NAO usa esta varredura: vale a particularidade da
 * sonda original (boiar abaixo encostando nao mata). */
static u8 espinhoNaCaixa(Jogador *jog)
{
    s16 x = pos_px(jog->x), y = pos_px(jog->y), tx, ty;
    u8 lo = (lvl_atual == 17) ? 98 : 64;
    u8 hi = (lvl_atual == 17) ? 101 : 68;
    for (ty = (y + 1) >> 3; ty <= (y + 22) >> 3; ty++)
        for (tx = (x + 1) >> 3; tx <= (x + 10) >> 3; tx++)
            if (tileEntre(tx, ty, lo, hi) &&
                (levelAttrAt(tx, ty) & 0xE0) == 0x60) {
                /* Trono (m324/m329, pedido do Henrique): hitbox
                 * dos 3 espinhos 2px menor em cada borda --
                 * retangulo do tile encolhido 2px, teste em
                 * pixel contra a caixa do Alex (x+1..x+10,
                 * y+1..y+22). */
                if (lvl_atual == 17 &&
                    (x + 10 < (tx << 3) + 2 || x + 1 > (tx << 3) + 5 ||
                     y + 22 < (ty << 3) + 2 || y + 1 > (ty << 3) + 5))
                    continue;
                return 1;
            }
    return 0;
}

/* Lava da Eternal 2 (2, m462), lama (Vila 6, Bingoo 10,
 * Swamp 13, Nibana 2 15) e agua fervendo do Castelo do
 * Janken (16, m461): tiles 69-71 na lava/lama, 69-76 na
 * piscina, attr $70, nao-solidos. Original
 * akmw: interactWithTile (de=$0C08: x+8, y+12; moto
 * de=$0C0C: x+12; bengala idem a pe) e
 * updateAlexFlyingPeticopter (de=$040C/$140C/$1C0C: y+4,
 * x+12/x+20/x+28) caem em interactWithShopDoor ->
 * setAlexDeathBit (tile < $70, nao e escada $3F). Encostar
 * os pes/base na superficie nao mata nem quebra veiculo: o
 * Alex afunda (sem apoio) e morre ao afundar ate a sonda.
 * Faltava a fase 16: caia na piscina, sumia atras dos tiles
 * e voltava vivo (Henrique, 28/12). A lava da fase 2 matava
 * por regra nossa (y>=144), 4px antes da sonda: superficie
 * em y=160, sonda y+12 so encosta com o Alex em y=148
 * (Henrique mandou igualar, 28/12). */
static u8 lamaMata(Jogador *jog)
{
    s16 x, y;
    u8 hi;
    if (lvl_atual != 2 && lvl_atual != 6 && lvl_atual != 10 &&
        lvl_atual != 13 && lvl_atual != 15 && lvl_atual != 16)
        return 0;
    hi = (lvl_atual == 16) ? 76 : 71;
    x = pos_px(jog->x);
    y = pos_px(jog->y);
    if (jog->voando)
        return tileEntre((x + 12) >> 3, (y + 4) >> 3, 69, hi) ||
               tileEntre((x + 20) >> 3, (y + 4) >> 3, 69, hi) ||
               tileEntre((x + 28) >> 3, (y + 4) >> 3, 69, hi);
    return tileEntre((x + (jog->montado ? 12 : 8)) >> 3,
                     (y + 12) >> 3, 69, hi);
}

void jogadorInit(Jogador *jog)
{
    playerFisicaReset();
    jog->x = ((pos_t)lvl_spawn_x) << 8;
    jog->y = ((pos_t)lvl_spawn_y) << 8;
    jog->vel_x = 0;
    jog->vel_y = 0;
    jog->estado = ALEX_NORMAL;
    jog->dinheiro = 0;
    jog->vidas = 3;
    jog->tem_moto = 0;
    jog->montado = 0;
    jog->voando = 0;
    jog->barco = 0;
    jog->tem_po = 0;
    jog->tem_bracelete = 0;
    jog->tem_capsula = 0;
    jog->tem_capsula_b = 0;
    jog->timer_capsula_b = 0;
    jog->tem_peticopter = 0;
    jog->tem_bastao = 0;
    jog->tem_carta = 0;
    jog->tem_placa = 0;
    jog->tem_lua = 0;
    jog->bracelete_ativo = 0;
    jog->indice_caixa = QBOX_INICIO_FASE1;
    jog->no_chao = 0;
    jog->na_agua = 0;
    jog->olhando_esquerda = 0;
    jog->agachado = 0;
    jog->socando = 0;
    jog->timer_soco = 0;
    jog->timer_pulo = 0;
    jog->timer_pedal = 0;
    jog->peti_anim_reset = 0;
    jog->timer_invencivel = 0;
    jog->timer_po_ativo = 0;
    jog->timer_bastao = 0;
    jog->timer_tremendo = 0;
    jog->timer_morte = 0;
    jog->morte_sem_fantasma = 0;
    jog->subindo_escada = 0;
    jog->caindo_veiculo = 0;
    jog->timer_queda_som = 0;
    jog->frame_anim = 0;
    jog->timer_anim = 0;
}

/* Lake Fathom Part 2 (original _LABEL_6671_ + scrollFlagsUpdater
 * _LABEL_6539_): perder o Peticopter nao deixa o Alex nadando a
 * ceu aberto embaixo das telas de voo. A tela de voo atual
 * (1-based, startScreenX=1) e dividida por 4 (rrca/rrca) e vira
 * a tela submersa 17-20 correspondente: voo 1-3 -> 17, 4-7 -> 18,
 * 8-11 -> 19, 12-15 -> 20, mantendo o x dentro da tela. No port
 * as submersas ficam embaixo das 4 ultimas telas (x>=3072,
 * y>=192); entra nadando pelo topo da tela submersa, como o
 * scroll p/ baixo do original -- nascer no meio (y=272) podia
 * cair entre os blocos verdes (ou dentro deles) e ficar preso
 * sem conseguir sair nadando. */
static void descerParaSubmersoFase5(Jogador *jog)
{
    s16 px = pos_px(jog->x);
    s16 trecho = (s16)(((px >> 8) + 1) >> 2);
    if (trecho > 3) trecho = 3;
    jog->voando = 0;
    jog->barco = 0;
    {
        s16 nx = (s16)(3072 + trecho * 256 + (px & 255));
        if (nx < 3088) nx = 3088; /* fora da parede esquerda (cols 384-385) */
        jog->x = ((pos_t)nx) << 8;
    }
    jog->y = ((pos_t)208) << 8;
    jog->vel_x = 0;
    jog->vel_y = 0;
    jog->na_agua = 1;
    jog->estado = ALEX_NADANDO;
    jog->no_chao = 0;
    jog->socando = 0;
    XGM2_playPCM(sfx_splash, sizeof(sfx_splash), SOUND_PCM_CH2);
}

static void atualizarAnimacaoJogador(Jogador *jog)
{
    jog->timer_anim++;
    if (!jog->voando) jog->peti_anim_reset = 0;
    if (jog->voando)
    {
        /* Original updateAlexFlyingPeticopter: pedalando
         * (stateTimer de 7 frames apos o toque no botao 1)
         * animationTimerResetValue=2 -- quadro a cada 2 frames,
         * loop rapido; sem pedalar o reset sobe 1/frame ate 19
         * (inc/cp $14) e a pedalada desacelera. Spawn voando
         * comeca em 4 (updateSpawning). Era fixo em 4 aqui. */
        if (jog->peti_anim_reset == 0)
            jog->peti_anim_reset = 4;
        else if (jog->timer_pedal == 0 && jog->peti_anim_reset < 19)
            jog->peti_anim_reset++;
        if (jog->timer_anim >= jog->peti_anim_reset)
        {
            jog->timer_anim = 0;
            jog->frame_anim++;
            if (jog->frame_anim >= 4) jog->frame_anim = 0;
        }
    }
    else if ((jog->montado || jog->barco) && jog->no_chao)
    {
        u16 periodo = (u16)((jog->barco ? 7 : 8) - (jog->vel_x >> 8));
        if (jog->timer_anim >= periodo)
        {
            jog->timer_anim = 0;
            jog->frame_anim ^= 1;
        }
    }
    else if (jog->vel_x != 0 && jog->no_chao)
    {
        /* Ciclo original 0,1,0,2 (m445; mapeado em
         * camera_render.c): frame_anim conta 0..3. */
        if ((jog->timer_anim & 7) == 0)
        {
            jog->frame_anim++;
            if (jog->frame_anim >= 4) jog->frame_anim = 0;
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

    /* Po de teleporte ativo: no original nao e o sprite que some;
     * a cor da roupa (sprite palette indice 4, CRAM $C014) alterna
     * $33/$3F a cada 5 frames (paletteUpdaters.asm _LABEL_10B0_:
     * timer recarrega $04 e dispara ao passar de 0) e volta p/ $03
     * ao acabar (baserom.asm updateInvincibility). Conversao SMS->MD
     * (B<<9)|(G<<5)|(R<<1), nivel 3 = $E: $33 -> $0E0E (magenta),
     * $3F -> $0EEE (branco), $03 -> $000E (vermelho). No port a
     * roupa e o indice 4 da PAL1 (pal_level1_spr[4] = $000E);
     * o sprite principal extraido usa o indice 14 p/ o mesmo
     * vermelho (alex.png), entao os dois ciclam juntos. */
    if (jog->timer_po_ativo > 0)
    {
        if (jog->estado == ALEX_MORTO || jog->timer_po_ativo == 1)
        {
            jog->timer_po_ativo = 0;
            XGM2_stopPCM(SOUND_PCM_CH3); /* SOUND_FX_CUT: fim do loop $AB/$AA */
            PAL_setColor(16 + 4, 0x000E);
            PAL_setColor(16 + 14, 0x000E);
        }
        else
        {
            jog->timer_po_ativo--;
            {
                u16 cor = ((jog->timer_po_ativo % 10) < 5) ? 0x0E0E : 0x0EEE;
                PAL_setColor(16 + 4, cor);
                PAL_setColor(16 + 14, cor);
            }
        }
    }

    if (jog->estado == ALEX_MORTO)
    {
        jog->subindo_escada = 0;
        if (jog->timer_morte > 0) jog->timer_morte--;
        else if (!jog->morte_sem_fantasma) jog->y -= 200;
        return;
    }

    if (jog->timer_invencivel > 0) jog->timer_invencivel--;
    if (jog->timer_queda_som > 0) jog->timer_queda_som--;
    if (jog->timer_bastao > 0)
    {
        jog->timer_bastao--;
        if (jog->timer_bastao == 0)
            XGM2_stopPCM(SOUND_PCM_CH3); /* SOUND_FX_CUT do original */
    }
    if (jog->timer_capsula_b > 0)
    {
        jog->timer_capsula_b--;
        if (jog->timer_capsula_b == 0)
            XGM2_stopPCM(SOUND_PCM_CH3); /* fim do loop $AB da barreira (entity0x08) */
    }
    if (jog->timer_tremendo > 0)
    {
        jog->timer_tremendo--;
        botoes = 0;
        botoes_novos = 0;
        jog->vel_x = 0;
    }

    {
        u8 estava = jog->na_agua;
        jog->na_agua = !jog->voando && !jog->barco && !jog->timer_bastao && ((lvl_atual == 3) || ((lvl_atual == 5 || lvl_atual == 9) && ay >= 140) || (lvl_atual == 1 && ay > WATER_LINE_Y - 16) ||
                       levelWaterAtPx(ax + ALEX_W / 2, ay + ALEX_H / 2) ||
                       /* Boiando na superficie (Janken): o centro sai
                        * da agua e o estado flipava NADANDO/NORMAL,
                        * com o Alex em pe sobre a agua em quadros
                        * alternados. Original mantem ALEX_SWIMING
                        * enquanto o corpo esta na agua. */
                       (jog->estado == ALEX_NADANDO &&
                        (lvl_atual == 1 || lvl_atual == 16 || lvl_atual == 17) &&
                        levelWaterAtPx(ax + ALEX_W / 2, ay + 20)));
        if (jog->na_agua && !estava && jog->vel_y > 0)
            XGM2_playPCM(sfx_splash, sizeof(sfx_splash), SOUND_PCM_CH2);
    }

    /* m451: fim da queda de veiculo (chao ou agua) corta o
     * $9B junto com a animacao; no chao a fisica ja cortou
     * no frame do pouso, aqui cobre cair na agua (splash
     * no canal 2, queda no 3). */
    if ((jog->no_chao || jog->na_agua) && jog->caindo_veiculo)
    {
        jog->caindo_veiculo = 0;
        if (jog->timer_queda_som) XGM2_stopPCM(SOUND_PCM_CH3);
        jog->timer_queda_som = 0;
    }
    if (jog->na_agua) jog->estado = ALEX_NADANDO;
    else if (jog->estado == ALEX_NADANDO) jog->estado = ALEX_NORMAL;

    /* Escada do castelo (original: interactWithTile, tile $3F com
     * attr bit6+bit5 e cima apertado -> estado $0A _LABEL_3230_;
     * alexHandler_3256: sobe/desce 1px/frame, esquerda/direita
     * sai caindo com vel_x -/+ $0100, animacao _DATA_9188_ de
     * costas). Sem isso as escadas do video nao davam p/ subir. */
    if ((lvl_atual == 11 || lvl_atual == 16) && !jog->montado && !jog->voando && !jog->barco &&
        !jog->timer_bastao)
    {
        s16 cx = ax + 6;
        /* Sonda larga na entrada: andando ate a parede ao lado da
         * escada o centro passa da coluna dela e nao entrava.
         * Entrar descendo: sonda nos pes (ay+24); o topo da
         * escada e tile $3F SOLIDO (attr $A0, nivel do chao) --
         * exigir nao-solido impedia descer. */
        u8 escMeio = (botoes & BUTTON_UP) && !jog->subindo_escada && (levelTileAt((ax - 14) >> 3, (ay + 12) >> 3) == 63 ||
                     levelTileAt((ax - 6) >> 3, (ay + 12) >> 3) == 63 ||
                     levelTileAt((ax + 2) >> 3, (ay + 12) >> 3) == 63 ||
                     levelTileAt(cx >> 3, (ay + 12) >> 3) == 63 ||
                     levelTileAt((ax + 10) >> 3, (ay + 12) >> 3) == 63 ||
                     levelTileAt((ax + 18) >> 3, (ay + 12) >> 3) == 63);
        /* Da agua (escada final do Janken termina logo acima da
         * superficie): boiando, o meio nao alcanca a escada --
         * sonda no topo (ay-4), como o original updateAlexSwiming
         * (y-8 attr $60, tile-1 = $3F, cima -> escada). */
        u8 escTopo = (botoes & BUTTON_UP) && !jog->subindo_escada && (levelTileAt((ax - 14) >> 3, (ay - 4) >> 3) == 63 ||
                     levelTileAt((ax - 6) >> 3, (ay - 4) >> 3) == 63 ||
                     levelTileAt((ax + 2) >> 3, (ay - 4) >> 3) == 63 ||
                     levelTileAt(cx >> 3, (ay - 4) >> 3) == 63 ||
                     levelTileAt((ax + 10) >> 3, (ay - 4) >> 3) == 63 ||
                     levelTileAt((ax + 18) >> 3, (ay - 4) >> 3) == 63);
        /* Pe da escada logo acima da cabeca, Alex em pe no chao
         * ao lado dela: meio/topo nao alcancavam o ultimo tile
         * e cima nao subia. */
        u8 escCabeca = (botoes & BUTTON_UP) && !jog->subindo_escada && (levelTileAt((ax - 14) >> 3, (ay + 4) >> 3) == 63 ||
                     levelTileAt((ax - 6) >> 3, (ay + 4) >> 3) == 63 ||
                     levelTileAt((ax + 2) >> 3, (ay + 4) >> 3) == 63 ||
                     levelTileAt(cx >> 3, (ay + 4) >> 3) == 63 ||
                     levelTileAt((ax + 10) >> 3, (ay + 4) >> 3) == 63 ||
                     levelTileAt((ax + 18) >> 3, (ay + 4) >> 3) == 63);
        u8 escPe = (botoes & BUTTON_DOWN) && !jog->subindo_escada && (levelTileAt((ax - 14) >> 3, (ay + 24) >> 3) == 63 ||
                   levelTileAt((ax - 6) >> 3, (ay + 24) >> 3) == 63 ||
                   levelTileAt((ax + 2) >> 3, (ay + 24) >> 3) == 63 ||
                   levelTileAt(cx >> 3, (ay + 24) >> 3) == 63 ||
                   levelTileAt((ax + 10) >> 3, (ay + 24) >> 3) == 63 ||
                   levelTileAt((ax + 18) >> 3, (ay + 24) >> 3) == 63);
        if (!jog->subindo_escada &&
            (((botoes & BUTTON_UP) && (escMeio || escCabeca || escTopo)) ||
             ((botoes & BUTTON_DOWN) && escPe)))
        {
            s16 py = (botoes & BUTTON_UP) && escMeio ? ay + 12 :
                     (botoes & BUTTON_UP) && escCabeca ? ay + 4 :
                     (botoes & BUTTON_UP) && escTopo ? ay - 4 : ay + 24;
            s16 tx = (ax - 14) >> 3;
            if (levelTileAt(tx, py >> 3) != 63) tx = (ax - 6) >> 3;
            if (levelTileAt(tx, py >> 3) != 63) tx = (ax + 2) >> 3;
            if (levelTileAt(tx, py >> 3) != 63) tx = cx >> 3;
            if (levelTileAt(tx, py >> 3) != 63) tx = (ax + 10) >> 3;
            if (levelTileAt(tx, py >> 3) != 63) tx = (ax + 18) >> 3;
            if (levelTileAt(tx - 1, py >> 3) == 63 &&
                levelTileAt(tx, py >> 3) == 63) tx--;
            /* Original _LABEL_3230_: xPos.high &= $F0 (encaixa
             * na grade de 16px); sprite visivel x..x+15 fica
             * exatamente sobre os 2 tiles da escada. O +2
             * anterior deixava o Alex 2px a direita do meio
             * (relato do Henrique, 21/12). */
            jog->x = ((pos_t)(tx * 8)) << 8;
            ax = tx * 8;
            cx = ax + 6;
            if (jog->na_agua)
            {
                /* Sobe p/ escada: sem o empurrao o meio (ay+12)
                 * fica na agua e a subida nao comeca. */
                jog->y -= 12 << 8;
                jog->na_agua = 0;
                jog->estado = ALEX_NORMAL;
                jog->vel_x = 0;
                jog->vel_y = 0;
            }
            jog->subindo_escada = 1;
            jog->frame_anim = 0;
            jog->timer_anim = 0;
            jog->socando = 0;
            jog->agachado = 0;
        }
        if (jog->subindo_escada)
        {
            jog->vel_x = 0;
            jog->vel_y = 0;
            jog->no_chao = 0;
            /* Prioridade do original (alexHandler_3256): cima,
             * depois baixo, so entao esquerda/direita sai. Pular
             * p/ escada segurando diagonal cima+direita entrava
             * e saia no mesmo frame, sem subir. */
            if (botoes_novos & BUTTON_C)
            {
                /* Pulo direto da escada (m296): no original nao
                 * existe -- sai pro lado e pula na queda. Sem
                 * isto o topo da escada do peixinho (entre dois
                 * pilares) prendia o Alex. Diferente do
                 * original, alertado ao Henrique. */
                jog->subindo_escada = 0;
                jog->vel_x = (botoes & BUTTON_LEFT) ? -0x100 :
                             (botoes & BUTTON_RIGHT) ? 0x100 : 0;
                if (botoes & (BUTTON_LEFT | BUTTON_RIGHT))
                    jog->olhando_esquerda = (botoes & BUTTON_LEFT) ? 1 : 0;
                jog->vel_y = -ALEX_PULO_FORCA;
                jog->timer_pulo = ALEX_PULO_TEMPO;
                XGM2_playPCM(sfx_pulo, sizeof(sfx_pulo), SOUND_PCM_CH1);
            }
            else if ((botoes & (BUTTON_LEFT | BUTTON_RIGHT)) &&
                !(botoes & (BUTTON_UP | BUTTON_DOWN)))
            {
                jog->subindo_escada = 0;
                jog->vel_x = (botoes & BUTTON_LEFT) ? -0x100 : 0x100;
                jog->olhando_esquerda = (botoes & BUTTON_LEFT) ? 1 : 0;
            }
            else
            {
                /* Sondas do original (alexHandler_3256), coluna
                 * do centro: subir olha y, y+12 e y+25; o topo
                 * solido da escada (y+25 = $3F) deixa terminar de
                 * subir ate sair no chao -- so y+12 travava dentro
                 * do chao. Descer olha y+12 e y+24; chao solido
                 * que nao e escada = chegou embaixo, sai idle. */
                u8 mexeu = 0;
                if (botoes & BUTTON_UP)
                {
                    /* Sondas do original (alexHandler_3256, cima):
                     * cabeca y solida que nao e escada = teto, nao
                     * sobe; meio y+12 na escada = sobe; senao pes
                     * y+25: solido que nao e escada = chegou no
                     * chao, sai idle; escada solida = continua
                     * subindo; nao-solido = topo da escada: para
                     * NA escada, como no original (alexHandler_3256
                     * ret sem mudar de estado) -- sai andando pro
                     * lado (cai c/ vel_x -/+ $0100) ou descendo.
                     * Sem a particularidade m293/m294 de sair em
                     * pe acima da escada (Henrique pediu voltar ao
                     * original, 21/12). */
                    u8 escMeioSobe = levelTileAt(cx >> 3, (ay + 12) >> 3) == 63;
                    if (levelSolidAtPx(cx, ay) &&
                        levelTileAt(cx >> 3, ay >> 3) != 63)
                        ; /* teto solido: nao sobe */
                    else if (escMeioSobe)
                    { jog->y -= 256; mexeu = 1; }
                    else if (levelSolidAtPx(cx, ay + 25))
                    {
                        if (levelTileAt(cx >> 3, (ay + 25) >> 3) == 63)
                        { jog->y -= 256; mexeu = 1; }
                        else
                        {
                            jog->subindo_escada = 0;
                            jog->no_chao = 1;
                        }
                    }
                    /* else: topo da escada -- para na escada,
                     * estado mantido, como no original. */
                }
                else if (botoes & BUTTON_DOWN)
                {
                    if (levelTileAt(cx >> 3, (ay + 12) >> 3) == 63)
                    {
                        if (!levelSolidAtPx(cx, ay + 24) ||
                            levelTileAt(cx >> 3, (ay + 24) >> 3) == 63)
                        { jog->y += 256; mexeu = 1; }
                        else
                        {
                            jog->subindo_escada = 0;
                            jog->no_chao = 1;
                        }
                    }
                    else if (levelTileAt(cx >> 3, (ay + 24) >> 3) == 63)
                    { jog->y += 256; mexeu = 1; }
                    else jog->subindo_escada = 0; /* saiu da escada: cai */
                }
                /* Original _DATA_9188_: 4 quadros, timer $05;
                 * so as pernas mudam (centro/esq/centro/dir). */
                if (mexeu && ++jog->timer_anim >= 5)
                {
                    jog->timer_anim = 0;
                    jog->frame_anim = (jog->frame_anim + 1) & 3;
                }
                if (jog->subindo_escada) return;
                /* Saiu da escada: segue p/ fisica normal (cai ou
                 * fica no chao). */
            }
        }
    }
    else
        jog->subindo_escada = 0;

    playerProcessarCombate(jog, botoes_novos);
    playerAtualizarFisica(jog, botoes, botoes_novos);

    /* Espinhos da Blakwoods (tiles 69-73, metatile 223 attr $60 nao-solido: cai dentro e morre) matam tambem de moto: no original updateAlexRidingMotorcycle chama interactWithTileAtOffset e o espinho cai em setAlexDeathBit, sem excecao p/ veiculo. Cair na lava mata: fase 2 (buracos) e ilha (pocos, tiles
     * 79-85). Na Mt. Kave (fase 7, tiles 90-96) so mata afundando
     * na poca (pes na 2a linha de lava): encostar na superficie
     * matando na hora impedia aterrissar na plataforma central
     * da bola de telepatia descendo a fenda segurando direita,
     * como no original. Lama: lamaMata() acima, sondas do
     * original -- vale a pe, de moto, de bengala e Peticopter. */
    if (lamaMata(jog) ||
        (!jog->voando && !jog->timer_bastao && ((lvl_atual == 7 &&
         levelTileAt((pos_px(jog->x) + 6) >> 3, (pos_px(jog->y) + 23) >> 3) >= 90 &&
         levelTileAt((pos_px(jog->x) + 6) >> 3, (pos_px(jog->y) + 23) >> 3) <= 96 &&
         levelTileAt((pos_px(jog->x) + 6) >> 3, ((pos_px(jog->y) + 23) >> 3) - 1) >= 90 &&
         levelTileAt((pos_px(jog->x) + 6) >> 3, ((pos_px(jog->y) + 23) >> 3) - 1) <= 96) ||
        (lvl_atual == 8 &&
         levelTileAt((pos_px(jog->x) + 6) >> 3, (pos_px(jog->y) + 16) >> 3) >= 69 &&
         levelTileAt((pos_px(jog->x) + 6) >> 3, (pos_px(jog->y) + 16) >> 3) <= 73) ||
        (((lvl_atual == 11 || lvl_atual == 17) ||
          (lvl_atual == 16 && !jog->na_agua)) && espinhoNaCaixa(jog)) ||
        (lvl_atual == 16 && /* espinhos dentro da agua (tiles
         * 87-89): original updateAlexSwiming chama
         * interactWithTileAtOffset de=$080C, sonda (x+12,y+8)
         * nadando; a pe, interactWithTile de=$0C08 (x+8,y+12).
         * Boiando abaixo dos espinhos a sonda fica na agua
         * abaixo deles e nao morre encostando. */
         (jog->na_agua
          ? tileEntre((pos_px(jog->x) + 12) >> 3, (pos_px(jog->y) + 8) >> 3, 87, 89)
          : tileEntre((pos_px(jog->x) + 8) >> 3, (pos_px(jog->y) + 12) >> 3, 87, 89))) ||
        (lvl_atual == 4 && pos_px(jog->y) >= 138 &&
         levelTileAt((pos_px(jog->x) + 6) >> 3, (pos_px(jog->y) + 23) >> 3) >= 79 &&
         levelTileAt((pos_px(jog->x) + 6) >> 3, (pos_px(jog->y) + 23) >> 3) <= 85))))
    {
        jog->montado = 0;
        jog->tem_moto = 0;
        jog->voando = 0;
        jog->tem_peticopter = 0;
        jog->estado = ALEX_MORTO;
        jog->timer_morte = 30;
        jog->vel_y = -0x300;
        return;
    }

    /* Fase 5: SO encostar na agua desce p/ a tela submersa do
     * trecho. Bola vermelha/bloco apenas bloqueia o voo (original
     * updateAlexFlyingPeticopter: colisao horizontal _LABEL_39ED_
     * zera a velocidade; embaixo, _LABEL_382B_ so perde o veiculo
     * se o tile abaixo for agua, solido apenas para a descida). */
    if (jog->voando && lvl_atual == 5 && jog->estado != ALEX_MORTO)
    {
        s16 py = pos_px(jog->y);
        if (py + ALEX_H >= 164)
        {
            jog->timer_invencivel = 60;
            /* m445: sem som na descida (quebrar era inventado) */
            descerParaSubmersoFase5(jog);
        }
    }
    /* Hit de inimigo no veiculo (enemies.c): perde o Peticopter e
     * cai; so desce p/ o submerso ao encostar na agua. */
    else if ((lvl_atual == 5 || lvl_atual == 9) && !jog->voando && !jog->barco && jog->estado != ALEX_MORTO &&
             pos_px(jog->y) < 192 && pos_px(jog->y) + ALEX_H >= 164)
    {
        descerParaSubmersoFase5(jog);
    }
    /* Submerso nao volta p/ esquerda das telas 17-20 (original:
     * scroll so p/ direita depois da descida). */
    /* 3087: sonda esquerda do nado (x+1) fora da parede de 16px
     * da borda submersa; o clamp antigo (3076) enterrava o Alex
     * na parede, entre ela e os blocos, sem saida nadando. */
    if ((lvl_atual == 5 || lvl_atual == 9) && pos_px(jog->y) >= 192 && pos_px(jog->x) < 3087)
        jog->x = ((pos_t)3087) << 8;

    atualizarAnimacaoJogador(jog);
}
