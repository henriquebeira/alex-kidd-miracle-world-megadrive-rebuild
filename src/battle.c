#include "battle.h"
#include "screens.h"
#include "resources.h"
#include "level.h"
#include "enemies.h"
#include "jp_text.h"

static Sprite *sprMao = NULL;
static Sprite *sprMaoBoss = NULL;
static u8 batalhaChefe = 2; /* fase do chefe: 2/11 Gooseka, 7/12 Chokkinna, 10/15 Parplin */
static u8 previewBoss = 0xFF;
static u16 proxDecisao = 21; /* frame da proxima decisao do chefe (sem % variavel: __modsi3 trava) */
static Sprite *sprFumacaBat = NULL;
static Sprite *sprBoss = NULL;
static Sprite *sprAlexBat = NULL;
static Sprite *sprAlexAndando = NULL; /* sprite do gameplay p/ andar apos o janken */
static u8 batalhaAlexEsq = 0;
static u8 batalhaAndarFrame = 0;
#define TILE_BATALHA_PRETO (TILE_USER_INDEX + 950)
static const u32 tilePreto[8] = {0x22222222,0x22222222,0x22222222,0x22222222,0x22222222,0x22222222,0x22222222,0x22222222};
static u8 batalhaFase = 0;
static u16 batalhaTimer = 0;
static u8 escolhaAlex = 0;
static u8 escolhaBoss = 0;
static u8 idxThrows = 0;
static u8 vitoriasAlex = 0;
static u8 vitoriasBoss = 0;
static char marcas[8] = {0};
static u8 numMarcas = 0;
static s16 batalhaAlexX = 72; /* original: Alex x=$28 no SMS, +32 do offset MD */
/* Segunda forma do Stone Head (fase 11, original
 * updateGoosekaSpawnHead + updateGoosekaHead): vencido o
 * janken, a cabeca solta do corpo (descritor $9387, corpo
 * $9395 sem cabeca), sobe 32px e voa quicando de um lado
 * p/ outro da arena; 3 socos matam (unknown1 cp $03),
 * encostar nela mata o Alex. */
static Sprite *sprCabeca = NULL;
static s32 cabecaX = 0, cabecaY = 0; /* 8.8, canto do sprite 48x40 */
static s16 cabecaVX = 0, cabecaVY = 0;
static u8 cabecaEstado = 0, cabecaHits = 0, cabecaDir = 0;
static u16 cabecaFreeze = 0;
/* Feitico do Chokkinna (fase 12, entidade $1A): o corpo sem
 * cabeca solta um de cada vez p/ esquerda a 1px/frame
 * (updateChokkinnaCastSpells + chokkinnaSpell). */
static Sprite *sprFeitico = NULL;
static s16 feiticoX = 0;
static u8 feiticoAtivo = 0;
static s16 alexBatY = 164;
static s32 alexBatXfp = 72 << 8, alexBatYfp = 164 << 8;
static s16 alexBatVX = 0, alexBatVY = 0; /* 8.8, igual ao gameplay */
static u16 alexBatPuloTimer = 0;
static u16 alexBatNoChao = 1;
static u8 alexBatAgachado = 0; /* baixo na arena, igual gameplay (ALEX_CROUCHED) */
static s16 batalhaChaoY = 164; /* castelo offset 0: chao 16px acima */
static u16 alexBatSoco = 0;
/* Luta final do Janken (original states $0B-$13): bloqueia a
 * entrada, atira projeteis $19 a cada $60 frames, so leva dano
 * socando o chifre (3x), petrifica, surge Pedra da Lua ($52
 * dado 4) + escada; subindo, Princesa Lora ($51 dado 0) fala e
 * surge o onigiri. */
static Sprite *sprProjetil[2] = { NULL, NULL }; /* entidades 7 e 8 do original */
static s32 projX[2] = {0,0}, projY[2] = {0,0};
static s16 projVY[2] = {0,0};
static u8 projAtivo[2] = {0,0}, projEstado[2] = {0,0};
static u8 projTimer[2] = {0,0}, projPausa[2] = {0,0};
static u8 jankenHits = 0, jankenFlash = 0;
static Sprite *sprLua = NULL, *sprLora = NULL;
/* Original _LABEL_746F_: Pedra da Lua em x=$A8 (visivel
 * x168..183). A pedido do Henrique, 16px p/ esquerda p/ o
 * Alex nao cair em cima dela apos o ultimo soco no chifre. */
#define LUA_X 144
static u8 luaPegou = 0, loraFase = 0; /* 3 = esperar Alex sair da escada */
static u8 alexPetrificado = 0; /* orbe/perder janken: estatua original + fantasma */
static s16 sobeEscada = -1; /* -1 nao; 0..192 = altura na escada final (livre, nao roteirizada) */
static u8 escadaAnim = 0, escadaAnimTimer = 0;
static u8 escadaCaindo = 0; /* saiu pro lado da escada, caindo p/ arena */
static s16 escadaCaiX = 0, escadaCaiDir = 0, escadaCaiVel = 0;

static const u8 goosekaThrows[32] = {
    0,1,2,0,0,1,0,2,2,0,2,1,0,1,0,2,
    2,0,2,1,0,0,1,0,1,2,1,2,0,1,0,0
};
/* chokkinnaThrows do original (baserom). */
static const u8 chokkinnaThrows[32] = {
    1,1,2,2,0,1,0,1,2,1,2,1,0,1,0,2,
    2,0,1,1,0,2,1,2,1,0,1,2,0,1,0,1
};
/* parplinThrows do original (baserom). */
static const u8 parplinThrows[32] = {
    2,2,1,2,0,1,0,2,2,1,2,2,0,1,0,0,
    2,0,2,1,0,2,1,2,1,2,1,2,0,1,0,2
};
/* JankenThrows do original (baserom). */
static const u8 jankenThrows[32] = {
    0,1,2,2,0,1,0,2,0,1,2,1,0,1,0,2,
    2,0,2,1,0,2,1,2,1,0,1,2,0,1,0,2
};
static const u8 *batalhaThrows(void)
{ return (batalhaChefe == 16) ? jankenThrows : (batalhaChefe == 7 || batalhaChefe == 12) ? chokkinnaThrows : (batalhaChefe == 10 || batalhaChefe == 15) ? parplinThrows : goosekaThrows; }

static void batalhaBossImg(u8 frame)
{
    if (frame > 9) frame = 9; /* quadro fora da folha lia sprite invalido (m385) */
    /* Chefe no mesmo chao do Alex: sprite 40px, pes na linha
     * 31; chaoY-4 poe os pes em chaoY+27, igual ao Alex. No
     * castelo (chao 148) o y fixo 160 enterrava o chefe. */
    /* Janken: sprite 48x48 com pes no fim do frame e corpo em
     * x+18..47; x176 poe o corpo em 194..223 (fora da parede,
     * que comeca em 240) e chaoY-20 poe os pes no mesmo chao
     * do Alex (chaoY+28). Antes x216/chaoY-12: dentro da
     * parede e 8px abaixo do chao. */
    {
        s16 bx = (batalhaChefe == 16) ? 176 : 216;
        s16 by = batalhaChaoY - ((batalhaChefe == 16) ? 20 : 4) + ((batalhaChefe == 16) ? (192 - camY) : 0);
        if (!sprBoss) sprBoss = SPR_addSprite((batalhaChefe == 16) ? &spr_janken : (batalhaChefe == 7 || batalhaChefe == 12) ? &spr_chokkinna : (batalhaChefe == 10 || batalhaChefe == 15) ? &spr_parplin : &spr_gooseka, bx, by, TILE_ATTR(PAL2, 0, 0, 0));
        if (sprBoss) { SPR_setAnimAndFrame(sprBoss, 0, frame); SPR_setPosition(sprBoss, bx, by); SPR_setVisibility(sprBoss, VISIBLE); }
    }
}

static void batalhaAlexImg(u8 frame)
{
    if (frame > 6) frame = 6; /* idem batalhaBossImg (m385) */
    if (!sprAlexBat) { sprAlexBat = SPR_addSprite(&spr_alex_batalha, batalhaAlexX, alexBatY, TILE_ATTR(PAL1, 0, 0, 0)); if (sprAlexBat) SPR_setAlwaysOnTop(sprAlexBat); } /* layer do Alex na frente do chefe */
    if (sprAlexAndando) SPR_setVisibility(sprAlexAndando, HIDDEN);
    if (sprAlexBat) { SPR_setAnimAndFrame(sprAlexBat, 0, frame); SPR_setPosition(sprAlexBat, batalhaAlexX, alexBatY); SPR_setVisibility(sprAlexBat, VISIBLE); }
}
/* Andar depois de vencer o janken (cabeca voando/onigiri):
 * igual ao gameplay -- quadros de andar 1-3/4-6 virando p/
 * esquerda, pulo e soco nos quadros proprios. Antes usava o
 * quadro 5 da danca alternando com o parado e nunca virava,
 * andando de costas p/ esquerda (m234). */
static void batalhaAlexAndando(u16 botoes, u8 socando)
{
    s16 frame;
    if (botoes & BUTTON_LEFT) batalhaAlexEsq = 1;
    else if (botoes & BUTTON_RIGHT) batalhaAlexEsq = 0;
    if (!sprAlexAndando)
    {
        sprAlexAndando = SPR_addSprite(&spr_alex, batalhaAlexX, alexBatY,
                                       TILE_ATTR(PAL1, 0, 0, 0));
        if (sprAlexAndando) SPR_setAlwaysOnTop(sprAlexAndando); /* punho/Alex na frente do Janken */
    }
    if (sprAlexBat) SPR_setVisibility(sprAlexBat, HIDDEN);
    if (!sprAlexAndando) return;
    if (alexBatAgachado && alexBatNoChao && !socando)
        frame = batalhaAlexEsq ? ALEX_CROUCH_L : ALEX_CROUCH_R;
    else if (socando && alexBatNoChao)
        frame = batalhaAlexEsq ? ALEX_PUNCH_L : ALEX_PUNCH_R;
    else if ((botoes & (BUTTON_LEFT | BUTTON_RIGHT)) && alexBatNoChao)
    {
        if ((batalhaTimer & 7) == 0)
        {
            batalhaAndarFrame++;
            if (batalhaAndarFrame >= 4) batalhaAndarFrame = 0;
        }
        /* Ciclo original 0,1,0,2 (m445) */
        frame = (batalhaAlexEsq ? ALEX_WALK_L0 : ALEX_WALK_R0) +
                ((batalhaAndarFrame == 3) ? 2 : (batalhaAndarFrame & 1));
    }
    else
    {
        batalhaAndarFrame = 0;
        frame = socando ? (batalhaAlexEsq ? ALEX_PUNCH_L : ALEX_PUNCH_R)
              : (!alexBatNoChao)
              ? (batalhaAlexEsq ? ALEX_AIR_L : ALEX_AIR_R)
              : ALEX_IDLE_R;
    }
    SPR_setAnimAndFrame(sprAlexAndando, frame >> 2, frame & 3);
    SPR_setHFlip(sprAlexAndando,
                 (frame == ALEX_IDLE_R) ? batalhaAlexEsq : FALSE);
    SPR_setPosition(sprAlexAndando, batalhaAlexX, alexBatY);
    SPR_setVisibility(sprAlexAndando, VISIBLE);
}
/* Arena da cabeca voando: mesma fisica do gameplay (player.h/
 * player_physics.c), nao um pulo proprio da batalha. O corpo sem
 * cabeca e solido: sprite do chefe em x216, corpo visivel em
 * x232..247 (Gooseka) ou x233..245 (Chokkinna) e
 * y chao+12..chao+27; Alex visivel em x+8..x+23 e y+4..y+27.
 * Da p/ encostar, pousar em cima e pular por cima, mas nao
 * entrar/atravessar o corpo. */

static void batalhaAlexSyncPos(void)
{
    batalhaAlexX = pos_px(alexBatXfp);
    alexBatY = pos_px(alexBatYfp);
}

static void batalhaAlexResetArena(void)
{
    alexBatXfp = (s32)batalhaAlexX << 8;
    alexBatYfp = (s32)batalhaChaoY << 8;
    alexBatVX = 0;
    alexBatVY = 0;
    alexBatPuloTimer = 0;
    alexBatNoChao = 1;
    alexBatAgachado = 0;
    batalhaAlexSyncPos();
}

static void batalhaAlexArenaUpdate(u16 botoes, u16 botoes_novos)
{
    s16 accel = alexBatNoChao ? ALEX_ACCEL_CHAO : ALEX_ACCEL_AR;
    s16 atrito = alexBatNoChao ? ALEX_ATRITO_CHAO : ALEX_ATRITO_AR;
    s32 prevX = alexBatXfp;
    s32 prevY = alexBatYfp;
    s16 corpoX = (batalhaChefe == 16) ? 400 : (batalhaChefe == 12) ? 233 : 232; /* Janken: corpo nao e solido, encostar mata (original) */
    s16 corpoW = (batalhaChefe == 16) ? 30 : (batalhaChefe == 12) ? 13 : 16;
    s16 corpoTopo = (batalhaChefe == 16) ? batalhaChaoY - 20 : batalhaChaoY + 12;
    s16 corpoBaixo = batalhaChaoY + 28;

    if ((botoes_novos & BUTTON_B) && alexBatSoco == 0 && !alexBatAgachado)
    {
        alexBatSoco = 12;
        if (alexBatNoChao) alexBatVX = 0; /* corpo parado, so punho */
        XGM2_playPCM(sfx_soco, sizeof(sfx_soco), SOUND_PCM_CH1);
    }

    /* Agachar na batalha igual ao gameplay (original
     * updateAlexIdle/Walking -> ALEX_CROUCHED): baixo no chao
     * agacha e desliza com atrito, direcao so vira; soco
     * levanta. Serve p/ desviar do orbe do Janken. */
    alexBatAgachado = (alexBatNoChao && !alexBatSoco &&
                       (botoes & BUTTON_DOWN)) ? 1 : 0;

    /* Soco no chao para o Alex; no ar mantem o controle, como
     * no gameplay. Agachado tambem so desliza (atrito). */
    if ((!alexBatSoco || !alexBatNoChao) && !alexBatAgachado)
    {
        if (botoes & BUTTON_LEFT)
        {
            alexBatVX -= accel;
            if (alexBatVX < -ALEX_VEL_MAX) alexBatVX = -ALEX_VEL_MAX;
        }
        else if (botoes & BUTTON_RIGHT)
        {
            alexBatVX += accel;
            if (alexBatVX > ALEX_VEL_MAX) alexBatVX = ALEX_VEL_MAX;
        }
        else if (alexBatVX > 0)
        {
            alexBatVX -= atrito;
            if (alexBatVX < 0) alexBatVX = 0;
        }
        else if (alexBatVX < 0)
        {
            alexBatVX += atrito;
            if (alexBatVX > 0) alexBatVX = 0;
        }
    }
    else if (alexBatVX > 0)
    {
        alexBatVX -= ALEX_ATRITO_CHAO;
        if (alexBatVX < 0) alexBatVX = 0;
    }
    else if (alexBatVX < 0)
    {
        alexBatVX += ALEX_ATRITO_CHAO;
        if (alexBatVX > 0) alexBatVX = 0;
    }

    alexBatXfp += alexBatVX;
    /* Limites da arena sem parede invisivel: no castelo (11) a
     * parede de tijolos visivel termina em x96 e o Alex visivel
     * comeca em x+8, entao para em 88 encostando nela. Nas
     * outras arenas o chao vai ate as bordas da tela do Mega
     * (320px), entao o limite e a propria borda (sprite 32px:
     * 0..288), nao o x64 herdado da tela de 256px do SMS. */
    {
        /* Janken: entrada bloqueada com pedras em x0..31 na luta;
         * Alex visivel comeca em x+8, entao para em 24 encostando
         * na face da pedra (x32), sem entrar na parede. */
        s16 limiteEsq = (batalhaChefe == 11) ? 88 : (batalhaChefe == 16 && !(batalhaFase == 15 && loraFase == 3)) ? 24 : 0; /* topo: Alex ainda sobre a escada x8, precisa sair andando */
        if (alexBatXfp < ((s32)limiteEsq << 8))
        {
            alexBatXfp = (s32)limiteEsq << 8;
            if (alexBatVX < 0) alexBatVX = 0;
        }
    }
    /* Janken: a parede da arena (tela 14 do original) comeca
     * em x240 (colunas 30-31) e continua na extensao de tijolos
     * ate a borda dos 320px; Alex visivel termina em x+24, logo
     * para em 216 encostando nela, sem entrar na parede atras
     * do Janken (antes o limite era a borda da tela, 288). */
    {
        s16 limiteDir = (batalhaChefe == 16) ? 216 : 288;
        if (alexBatXfp > ((s32)limiteDir << 8))
        {
            alexBatXfp = (s32)limiteDir << 8;
            if (alexBatVX > 0) alexBatVX = 0;
        }
    }
    batalhaAlexSyncPos();

    /* Lateral do corpo. Se veio por cima, quem resolve e o
     * pouso no topo, logo abaixo. */
    if (batalhaAlexX + 24 > corpoX &&
        batalhaAlexX + 8 < corpoX + corpoW &&
        alexBatY + 28 > corpoTopo && alexBatY + 4 < corpoBaixo &&
        pos_px(prevY) + 28 > corpoTopo)
    {
        if (alexBatVX > 0 && pos_px(prevX) + 24 <= corpoX)
            alexBatXfp = (s32)(corpoX - 24) << 8;
        else if (alexBatVX < 0 &&
                 pos_px(prevX) + 8 >= corpoX + corpoW)
            alexBatXfp = (s32)(corpoX + corpoW - 8) << 8;
        else if (batalhaAlexX + 16 < corpoX + (corpoW >> 1))
            alexBatXfp = (s32)(corpoX - 24) << 8;
        else
            alexBatXfp = (s32)(corpoX + corpoW - 8) << 8;
        alexBatVX = 0;
        batalhaAlexSyncPos();
    }

    /* Saiu de cima do corpo andando: comeca a cair. */
    if (alexBatNoChao && alexBatY < batalhaChaoY &&
        !(batalhaAlexX + 24 > corpoX &&
          batalhaAlexX + 8 < corpoX + corpoW &&
          alexBatY + 28 == corpoTopo))
    {
        alexBatNoChao = 0;
        alexBatVY = 0;
    }

    /* Pulo normal de sempre: forca/tempo/gravidade do gameplay,
     * incluindo segurar C p/ subir mais e o desconto pela
     * velocidade horizontal. */
    if ((botoes_novos & BUTTON_C) && alexBatNoChao && !alexBatAgachado)
    {
        alexBatVY = -ALEX_PULO_FORCA;
        alexBatPuloTimer = ALEX_PULO_TEMPO;
        alexBatNoChao = 0;
        XGM2_playPCM(sfx_pulo, sizeof(sfx_pulo), SOUND_PCM_CH1);
    }
    if (!alexBatNoChao)
    {
        if ((botoes & BUTTON_C) && alexBatPuloTimer > 0 && alexBatVY < 0)
        {
            s16 velAbs = (alexBatVX < 0) ? -alexBatVX : alexBatVX;
            alexBatVY = (s16)(-ALEX_PULO_FORCA + (velAbs >> 2));
            alexBatPuloTimer--;
        }
        else
        {
            alexBatPuloTimer = 0;
            alexBatVY += ALEX_GRAVIDADE;
            if (alexBatVY > ALEX_QUEDA_MAX) alexBatVY = ALEX_QUEDA_MAX;
        }
        alexBatYfp += alexBatVY;
        batalhaAlexSyncPos();

        /* Pouso no topo do corpo. */
        if (alexBatVY >= 0 &&
            batalhaAlexX + 24 > corpoX &&
            batalhaAlexX + 8 < corpoX + corpoW &&
            pos_px(prevY) + 28 <= corpoTopo &&
            alexBatY + 28 >= corpoTopo)
        {
            alexBatYfp = (s32)(corpoTopo - 28) << 8;
            alexBatVY = 0;
            alexBatPuloTimer = 0;
            alexBatNoChao = 1;
            XGM2_stopPCM(SOUND_PCM_CH1); /* $B1: pouso corta pulo */
        }
        else if (alexBatY >= batalhaChaoY)
        {
            alexBatYfp = (s32)batalhaChaoY << 8;
            alexBatVY = 0;
            alexBatPuloTimer = 0;
            alexBatNoChao = 1;
            XGM2_stopPCM(SOUND_PCM_CH1); /* $B1: pouso corta pulo */
        }
        batalhaAlexSyncPos();
    }

    if (alexBatSoco > 0) alexBatSoco--;
    batalhaAlexAndando(botoes, alexBatSoco > 0);
}

/* Alex petrificado original (ALEX_BATTLE_STATUE $19,
 * alexHandler_39B4/descritor _DATA_90D1_, frame 4 da folha):
 * 60 frames de estatua, pausa da morte e fantasma subindo
 * (alexDeadAnimationDescriptor, ySpeed $FF38). Retorna 1
 * quando o fantasma saiu da tela. */
static u8 batalhaAlexMorteUpdate(u16 timer, u8 petrificado)
{
    if (petrificado && timer <= 90)
    {
        batalhaAlexImg(4);
        return 0;
    }
    if (!petrificado && timer <= 30)
        return 0;
    if (timer == (petrificado ? 91 : 31))
    {
        alexBatYfp = (s32)alexBatY << 8;
        alexBatVY = -200; /* $FF38 com sinal = -200 (0,78 px/frame),
                           * igual a morte normal (player.c y -= 200);
                           * -0x38 subia ~3,6x mais devagar (m310) */
        /* m391: para a musica (jokenpo/castelo) antes da vinheta,
         * igual ao $89 do original substituindo a musica. */
        tocarMusica(0);
        XGM2_playPCM(sfx_morte, sizeof(sfx_morte), SOUND_PCM_CH3);
    }
    alexBatYfp += alexBatVY;
    if (!sprAlexAndando)
    {
        sprAlexAndando = SPR_addSprite(&spr_alex, batalhaAlexX, pos_px(alexBatYfp),
                                       TILE_ATTR(PAL1, 0, 0, 0));
        if (sprAlexAndando) SPR_setAlwaysOnTop(sprAlexAndando);
    }
    if (sprAlexBat) SPR_setVisibility(sprAlexBat, HIDDEN);
    if (sprAlexAndando)
    {
        static const u8 ghostFrames[4] = { ALEX_DEAD0, ALEX_DEAD1, ALEX_DEAD2, ALEX_DEAD1 };
        s16 f = ghostFrames[(timer >> 2) & 3];
        SPR_setAnimAndFrame(sprAlexAndando, f >> 2, f & 3);
        SPR_setHFlip(sprAlexAndando, FALSE);
        SPR_setPosition(sprAlexAndando, batalhaAlexX, pos_px(alexBatYfp));
        SPR_setVisibility(sprAlexAndando, VISIBLE);
    }
    return pos_px(alexBatYfp) < -32;
}

static void batalhaSpritesRelease(void)
{
    if (sprBoss) { SPR_releaseSprite(sprBoss); sprBoss = NULL; }
    if (sprAlexBat) { SPR_releaseSprite(sprAlexBat); sprAlexBat = NULL; }
    if (sprAlexAndando) { SPR_releaseSprite(sprAlexAndando); sprAlexAndando = NULL; }
    if (sprMao) { SPR_releaseSprite(sprMao); sprMao = NULL; }
    if (sprMaoBoss) { SPR_releaseSprite(sprMaoBoss); sprMaoBoss = NULL; }
    if (sprFumacaBat) { SPR_releaseSprite(sprFumacaBat); sprFumacaBat = NULL; }
    if (sprCabeca) { SPR_releaseSprite(sprCabeca); sprCabeca = NULL; }
    if (sprFeitico) { SPR_releaseSprite(sprFeitico); sprFeitico = NULL; }
    feiticoAtivo = 0;
    { u8 i; for (i = 0; i < 2; i++) { if (sprProjetil[i]) { SPR_releaseSprite(sprProjetil[i]); sprProjetil[i] = NULL; } projAtivo[i] = 0; } }
    if (sprLua) { SPR_releaseSprite(sprLua); sprLua = NULL; }
    if (sprLora) { SPR_releaseSprite(sprLora); sprLora = NULL; }
    if (sprGoal) { SPR_setVisibility(sprGoal, HIDDEN); SPR_setPosition(sprGoal, -64, -64); }
    if (sprBarreira) { SPR_setVisibility(sprBarreira, HIDDEN); SPR_setPosition(sprBarreira, -64, -64); }
}

/* Coluna do nome/balao do Alex centrada no personagem: corpo
 * do sprite em x+8..x+24 (centro x+16); balao de 32px comecando
 * em x+0 centra nele. Alex x72 -> col 9; castelo x96 -> col 12
 * (antes col 8/11, balao 8px a esquerda do centro - m236). */
static s16 batalhaBalaoCol(void) { return (batalhaChefe == 11) ? 12 : 9; }

static void batalhaQuadroNome(s16 colTela, u8 largura)
{
    u8 col = (u8)(((camX >> 3) + colTela) & 63);
    u8 primeira = (col + largura <= 64) ? largura : (64 - col);
    VDP_fillTileMapRect(BG_A, TILE_ATTR_FULL(PAL3, FALSE, FALSE, FALSE, TILE_BATALHA_PRETO), col, (u8)((8 + (camY >> 3)) & 31), primeira, 1);
    if (primeira < largura)
        VDP_fillTileMapRect(BG_A, TILE_ATTR_FULL(PAL3, FALSE, FALSE, FALSE, TILE_BATALHA_PRETO), 0, (u8)((8 + (camY >> 3)) & 31), largura - primeira, 1);
}

static void batalhaPlacar(void)
{
    /* Nome do chefe sobre ele: original JP mostra (drawAlexName +
     * SHOW_OPPONENT_NAME no akmw); ocidental removeu. EN/BR daqui
     * seguem a base japonesa, entao mostram tambem. */
    static const char *nomesEN[4] = { "GUUSUKA", "CHOKKINNA", "PAPURIN", "JANKEN" };
    static const char *nomesJP[4] = {
        "\x09\x31\x04\x0e\x07",             /* guusuka */
        "\x12\x2f\x2e\x08\x2d\x16",       /* chokkinna */
        "\x1b\x32\x02\x1d\x32\x33\x2d",   /* paapurin */
        "\x0d\x31\x30\x2d\x0a\x2d"        /* janken */
    };
    u8 idx = (batalhaChefe == 16) ? 3 : (batalhaChefe == 10 || batalhaChefe == 15) ? 2
           : (batalhaChefe == 7 || batalhaChefe == 12) ? 1 : 0;
    const char *nome = idiomaJapones ? nomesJP[idx] : nomesEN[idx];
    u8 len = 0;
    s16 centro = (batalhaChefe == 16) ? 26 : 29; /* Janken: nuvem col 24-27, nome 6 tiles col 23-28 centrado nela (m422) */
    s16 colBoss;
    while (nome[len]) len++;
    colBoss = centro - (len >> 1);
    VDP_setTextPalette(PAL3);
    /* quadro preto atras do nome, como no original: vai no BG_A, pois o
     * fundo transparente das letras no BG_B mostraria o ceu do BG_A */
    batalhaQuadroNome(batalhaBalaoCol(), 4);
    batalhaQuadroNome(colBoss, len);
    if (idiomaJapones)
    {
        jpCarregarFonte(2);
        jpDesenharTexto(JP_ALEX, batalhaBalaoCol(), 8);
        jpDesenharTexto(nome, colBoss, 8);
    }
    else
    {
        VDP_drawTextBG(BG_B, "ALEX", batalhaBalaoCol(), 8);
        VDP_drawTextBG(BG_B, nome, colBoss, 8);
    }
    if (numMarcas) VDP_drawTextBG(BG_B, marcas, batalhaBalaoCol(), 9);
}

static void batalhaBalao(void)
{
    static const SpriteDefinition *maos[3] = { &spr_mao0, &spr_mao1, &spr_mao2 };
    VDP_drawImageEx(BG_B, &img_nuvem, TILE_ATTR_FULL(PAL2, TRUE, FALSE, FALSE, TILE_USER_INDEX + 860), batalhaBalaoCol(), 11, FALSE, TRUE);
    batalhaPlacar();
    if (sprMao) SPR_releaseSprite(sprMao);
    /* glifo da mao fica em +8 dentro do sprite 24x24: 64 centra no balao */
    sprMao = SPR_addSprite(maos[escolhaAlex > 2 ? 0 : escolhaAlex], batalhaBalaoCol() << 3, 88, TILE_ATTR(PAL2, 1, 0, 0));
    /* Bola de telepatia: balao do chefe mostrando a jogada que
     * ele esta pensando (drawThoughtClouds + simulateOpponent-
     * Choosing: preview atualiza a cada decisao). */
    if (inimigosTemTelepatia())
    {
        VDP_drawImageEx(BG_B, &img_nuvem, TILE_ATTR_FULL(PAL2, TRUE, FALSE, FALSE, TILE_USER_INDEX + 860), (batalhaChefe == 16) ? 24 : 28, 11, FALSE, TRUE);
        if (sprMaoBoss) SPR_releaseSprite(sprMaoBoss);
        sprMaoBoss = SPR_addSprite(maos[escolhaBoss > 2 ? 0 : escolhaBoss], (batalhaChefe == 16) ? 192 : 224, 88, TILE_ATTR(PAL2, 1, 0, 0));
        previewBoss = escolhaBoss;
    }
}

static void batalhaPreviewBoss(void)
{
    static const SpriteDefinition *maos[3] = { &spr_mao0, &spr_mao1, &spr_mao2 };
    if (!inimigosTemTelepatia() || previewBoss == escolhaBoss) return;
    previewBoss = escolhaBoss;
    if (sprMaoBoss) SPR_releaseSprite(sprMaoBoss);
    sprMaoBoss = SPR_addSprite(maos[escolhaBoss > 2 ? 0 : escolhaBoss], (batalhaChefe == 16) ? 192 : 224, 88, TILE_ATTR(PAL2, 1, 0, 0));
}

/* Fundo preto da caixa no BG_A: as letras do BG_B tem fundo transparente,
 * entao sem isso o ceu azul do BG_A aparecia dentro do quadro preto. */
static void batalhaFundoCaixa(u16 tile, u8 altura, u8 xCaixa, u8 largura)
{
    /* Linha a linha com wrap de 32: no Janken (camY=192) a caixa
     * comeca na linha 28 do plano e altura 9 cruzava o fim do
     * plano -- o fill nao dava wrap e as linhas do meio ficavam
     * azuis (cenario aparecendo dentro do quadro preto). */
    u8 col = (u8)(((camX >> 3) + xCaixa) & 63);
    u8 primeira = (col + largura <= 64) ? largura : (64 - col);
    u8 r;
    for (r = 0; r < altura; r++)
    {
        u8 row = (u8)((4 + (camY >> 3) + r) & 31);
        VDP_fillTileMapRect(BG_A, tile, col, row, primeira, 1);
        if (primeira < largura)
            VDP_fillTileMapRect(BG_A, tile, 0, row, largura - primeira, 1);
    }
}

/* Arena do Janken (tela 14) acaba na borda do mapa (256px) e a
 * janela de 320px do MD mostrava uma caixa azul a direita da
 * parede. Completa teto/parede/chao com os tiles de tijolo da
 * arena (61/62) ate a borda da tela: colunas 32-39 do plano,
 * linhas 24-31 e 0-15 (tela y0-207; abaixo do chao volta o azul,
 * como no original). */
/* Uma linha da parede (cols 32-39): na subida da escada so a
 * linha nova que entra no topo e reescrita; redesenhar a
 * janela inteira + parede a cada 8px piscava os tijolos da
 * direita (m311). Paridade igual a da parede completa. */
static void batalhaJankenParedeLinha(u8 linhaPlano)
{
    u8 c;
    if (batalhaChefe != 16) return;
    for (c = 0; c < 8; c++)
        VDP_setTileMapXY(BG_A,
                         TILE_ATTR_FULL(PAL0, FALSE, FALSE, FALSE,
                                        ((linhaPlano + c) & 1) ? 62 : 61),
                         32 + c, linhaPlano);
}

static void batalhaJankenParede(void)
{
    u8 r, c;
    if (batalhaChefe != 16) return;
    /* Padrao de tijolo do original alterna 61/62 por coluna e
     * inverte a cada linha (parede cols 30-31: 61,62 / 62,61);
     * preencher a linha toda com um tile so virava listras. */
    for (r = 0; r < 32; r++) /* 32 linhas: na subida da escada camY muda e 24 deixava faixa azul */
        for (c = 0; c < 8; c++)
            VDP_setTileMapXY(BG_A,
                             TILE_ATTR_FULL(PAL0, FALSE, FALSE, FALSE,
                                            ((r + c) & 1) ? 62 : 61),
                             32 + c, (u8)((24 + r) & 31));
}

static void batalhaTexto7(const char *l1, const char *l2, const char *l3, const char *l4, const char *l5, const char *l6, const char *l7)
{
    /* Redesenho inteiro com interrupcoes travadas e sem DMA
     * imediato (m385): a m384 fazia flush da fila + 9 DMA
     * imediatos no meio do frame a cada texto/resultado e o
     * BlastEm do Henrique deu "Unmapped read from B60000" no
     * resultado do janken (BR, Eternal 2 de stage select com
     * itens, apos vencer e resetar; aqui nao reproduziu em
     * 3 ciclos com direcionais). Linhas do BG_B limpas na
     * CPU, igual as linhas fora da janela da m384. */
    SYS_disableInts();
    VDP_setTextPalette(PAL3);
    /* Flush antes do redesenho: a fila vinha cheia dos sprites
     * da rodada (danca/maos) e o flush ignorava o que passava
     * da capacidade -- topo da batalha ficava corrompido
     * (Henrique, 23/12). Linhas 0-3 do BG_B limpas na CPU:
     * nenhum texto da batalha mora ali. */
    DMA_flushQueue();
    VDP_fillTileMapRect(BG_B, 0, 0, 0, 40, 13);
    /* restaura o cenario (nuvem inteira) em vez de apagar com tile 0,
     * que cortava o topo da nuvem atras da caixa anterior */
    levelDrawWindow(camX >> 3, camY >> 3, 0);
    batalhaJankenParede();

    if (batalhaFase >= 2 && batalhaFase <= 5) batalhaBalao();
    /* A transicao p/ batalha enfileira clear/desenho/sprites em
     * DMA; sem flush, parte da fila executava depois da caixa e
     * apagava o fundo preto da esquerda do texto, deixando o
     * ceu azul atras das letras (Paper/Scissors Head, BlastEm,
     * relato do Henrique em 22/12). */
    DMA_flushQueue();
    /* m393 (pedido do Henrique): quadro maleavel conforme o
     * texto -- largura = maior linha + margens, centrada;
     * altura = linhas + margens. Textos EN/BR requebrados
     * p/ linhas de ate 32 caracteres, aproveitando a largura
     * (antes linhas de ~20-27 num quadro fixo de 36, com a
     * direita vazia). m394: japones idem (requebrado ate 32). */
    u16 totalCaracteres = 0;
    {
        const char *ls[7] = {l1, l2, l3, l4, l5, l6, l7};
        u8 i, nl = 0, maior = 0, largura, xCaixa;
        for (i = 0; i < 7; i++)
        {
            u16 len = 0;
            if (!ls[i] || !ls[i][0]) continue;
            if (idiomaLatino) len = brComprimento(ls[i]);
            else while (ls[i][len]) len++;
            if (len > maior) maior = (u8)len;
            totalCaracteres += len;
            nl++;
        }
        if (nl)
        {
            largura = maior + 4;
            if (largura > 38) largura = 38;
            xCaixa = (40 - largura) >> 1;
            VDP_fillTileMapRect(BG_B, TILE_ATTR_FULL(PAL3, TRUE, FALSE, FALSE, TILE_BATALHA_PRETO), xCaixa, 4, largura, nl + 2);
            batalhaFundoCaixa(TILE_ATTR_FULL(PAL3, FALSE, FALSE, FALSE, TILE_BATALHA_PRETO), nl + 2, xCaixa, largura);
            if (idiomaJapones) jpCarregarFonte(2);
            else if (idiomaLatino) brCarregarFonte(2);
            nl = 0;
            for (i = 0; i < 7; i++)
            {
                if (!ls[i] || !ls[i][0]) continue;
                if (idiomaJapones) jpDesenharTexto(ls[i], xCaixa + 2, 5 + nl);
                else if (idiomaLatino) brDesenharTexto(ls[i], xCaixa + 2, 5 + nl);
                else VDP_drawTextBG(BG_B, ls[i], xCaixa + 2, 5 + nl);
                nl++;
            }
        }
    }
    DMA_flushQueue();
    SYS_enableInts();
    if (l1) somTextoIniciar(totalCaracteres);
}

static void batalhaTexto5(const char *l1, const char *l2, const char *l3, const char *l4, const char *l5)
{ batalhaTexto7(l1, l2, l3, l4, l5, NULL, NULL); }
static void batalhaTexto(const char *l1, const char *l2, const char *l3, const char *l4)
{ batalhaTexto5(l1, l2, l3, l4, NULL); }

static void batalhaGoalShow(s16 x, s16 y)
{
    if (!sprGoal)
    {
        sprGoal = SPR_addSprite(&spr_icone_po, x, y,
                                TILE_ATTR_FULL(PAL1, 0, 0, 0, GOAL_TILE_BASE));
        if (sprGoal)
        {
            SPR_setAutoTileUpload(sprGoal, FALSE);
            SPR_setVRAMTileIndex(sprGoal, GOAL_TILE_BASE);
        }
    }
    if (sprGoal)
    {
        SPR_setPosition(sprGoal, x, y);
        SPR_setVisibility(sprGoal, VISIBLE);
    }
}

void showBatalha(void)
{
    batalhaChefe = lvl_atual;
    /* Original (prepareForBattle): reseta o audio antes da fala
     * do chefe; a musica do jokenpo (SOUND_JANKEN_MUSIC $87)
     * so entra ao fechar o segundo texto (updateBattleStartRound). */
    tocarMusica(0);
    previewBoss = 0xFF;
    batalhaFase = 0;
    batalhaTimer = 0;
    escolhaAlex = 0;
    idxThrows = 0;
    vitoriasAlex = 0;
    vitoriasBoss = 0;
    numMarcas = 0; marcas[0] = 0;
    batalhaAlexX = (batalhaChefe == 11) ? 96 : 72;
    batalhaAlexEsq = 0; batalhaAndarFrame = 0; /* castelo: +24 da parede (pedido do Henrique) */
    batalhaChaoY = (batalhaChefe == 11 || batalhaChefe == 16) ? 148 : 164;
    alexBatSoco = 0; cabecaHits = 0; feiticoAtivo = 0; projAtivo[0] = projAtivo[1] = 0; jankenHits = 0; jankenFlash = 0; luaPegou = 0; loraFase = 0; sobeEscada = -1; escadaCaindo = 0; alexPetrificado = 0;
    batalhaAlexResetArena();
    PAL_setColor(17, 0x0EEE); PAL_setColor(18, 0x0044); PAL_setColor(49, 0x0EEE); PAL_setColor(63, 0x0EEE);
    /* m383 (pedido do Henrique): ao entrar na batalha jokenpo o
     * bracelete CESSA e a onda de choque voando e DESTRUIDA
     * (sprite liberado e ativo=0), p/ a batalha comecar limpa.
     * Feito ANTES de inimigosRelease/SPR_reset, com o sprite da
     * onda ainda valido. Igual ao original
     * (clearEntities2to4AndMaybeReset0xC054 limpa a entidade da
     * onda e o actionState do bracelete); so o po cessando
     * (abaixo) e excecao dele. */
    jog.bracelete_ativo = 0;
    shockwaveRelease();
    inimigosRelease();
    /* Sprite orfao de gameplay vazava flutuando no meio da
     * arena (Alex extra, m299): reseta o pool e anula os
     * ponteiros; startLevel recria os de gameplay e os da
     * batalha sao realocados abaixo. */
    SPR_reset();
    sprBoss = NULL; sprAlexBat = NULL; sprAlexAndando = NULL;
    sprMao = NULL; sprMaoBoss = NULL; sprFumacaBat = NULL;
    sprCabeca = NULL; sprFeitico = NULL; sprProjetil[0] = sprProjetil[1] = NULL;
    sprLua = NULL; sprLora = NULL;
    sprAlex = NULL; sprAlexSoco = NULL; sprPeti = NULL;
    sprBarreira = NULL; sprGoal = NULL;

    VDP_clearPlane(BG_B, TRUE);
    VDP_setHorizontalScroll(BG_B, 0);
    VDP_setVerticalScroll(BG_B, 0);

    jog.vel_x = 0;
    jog.vel_y = 0;
    camX = (batalhaChefe == 16) ? 1536 : (batalhaChefe == 15) ? 2560 : (batalhaChefe == 12) ? 512 : (batalhaChefe == 11) ? 960 : (batalhaChefe == 7) ? 2008 : (batalhaChefe == 10) ? 3520 : 4352;
    camY = (batalhaChefe == 16) ? 192 : (batalhaChefe == 11) ? 384 : 0; /* arena tela 15 do castelo */
    levelDrawWindow(camX >> 3, camY >> 3, 0);
    /* apaga nuvens do cenario atras da caixa de texto */
    VDP_fillTileMapRect(BG_A, TILE_ATTR_FULL(PAL0, FALSE, FALSE, FALSE, 0), 0, (u8)((4 + (camY >> 3)) & 31), 64, 8); /* linha da tela c/ camY do castelo */
    VDP_setHorizontalScroll(BG_A, -camX);
    VDP_setVerticalScroll(BG_A, camY);
    /* Cancela scroll VSync pendente do frame de gameplay
     * (m352/m353): entrando andando na arena (Nibana 2,
     * Paper Head), o flush do VBlank reaplicava a camera
     * antiga e deslocava o fundo preto da caixa (BG_A)
     * em relacao ao texto (BG_B) -- azul atras das letras
     * da esquerda. Mesmo cuidado do craggTeleport. */
    VDP_setHorizontalScrollVSync(BG_A, -camX);
    VDP_setVerticalScrollVSync(BG_A, camY);
    VDP_setHorizontalScrollVSync(BG_B, 0);
    VDP_setVerticalScrollVSync(BG_B, 0);

    jog.x = ((pos_t)(camX + batalhaAlexX)) << 8;
    jog.y = ((pos_t)(camY + 136)) << 8;
    respawnAtualizar(); /* checkpoint = tela da arena do chefe */
    jog.olhando_esquerda = 0;
    if (sprAlex) { SPR_setVisibility(sprAlex, HIDDEN); SPR_setPosition(sprAlex, -64, -64); }
    if (sprAlexSoco) { SPR_setVisibility(sprAlexSoco, HIDDEN); SPR_setPosition(sprAlexSoco, -64, -64); }
    /* Limpar a batalha: a barreira da Capsula B (e veiculo/
     * onigiri) e sprite de gameplay; sem esconder, o arco branco
     * ficava sobre o chefe (alexSpriteUpdate nao roda aqui).
     * O timer zera p/ nao voltar depois da batalha. */
    if (sprBarreira) SPR_setVisibility(sprBarreira, HIDDEN);
    if (sprPeti) { SPR_setVisibility(sprPeti, HIDDEN); SPR_setPosition(sprPeti, -64, -64); }
    if (sprGoal) SPR_setVisibility(sprGoal, HIDDEN);
    jog.timer_capsula_b = 0;
    /* Original (clearEntities2to4AndMaybeReset0xC054): entrar na
     * batalha limpa as entidades 2-4 (onda/minis/barreira) e o
     * actionState, EXCETO o po de invencibilidade (state 2), que
     * la continua durante a batalha. ⚠️ Diferente do original, a
     * pedido do Henrique (23/12): o efeito do po CESSA ao entrar
     * na batalha jokenpo -- timer, invencibilidade, roupa
     * piscando e loop $AB cortados antes da fala. Bengala/
     * capsula ativos limpam, como la; bracelete/onda ja
     * cessaram no inicio de showBatalha (m383). */
    capsulaCancelar();
    jog.timer_bastao = 0;
    jog.timer_po_ativo = 0;
    jog.timer_invencivel = 0;
    XGM2_stopPCM(SOUND_PCM_CH3); /* fim do loop $AA/$AB */
    PAL_setColor(16 + 4, 0x000E);  /* roupa vermelha normal */
    PAL_setColor(16 + 14, 0x000E);

    VDP_loadTileData(tilePreto, TILE_BATALHA_PRETO, 1, DMA);
    { u8 i; for (i = 48; i < 51; i++) PAL_setColor(i, 0x0000); for (i = 51; i < 64; i++) PAL_setColor(i, 0x0EEE); }
    batalhaAlexImg(0);
    batalhaBossImg(0);
    if (idiomaJapones && batalhaChefe == 16)
        batalhaTexto(JP_JANKEN[0], JP_JANKEN[1], JP_JANKEN[2], NULL);
    else if (idiomaJapones && (batalhaChefe == 10 || batalhaChefe == 15))
        batalhaTexto(JP_GOSEKA[0], JP_GOSEKA[1], JP_GOSEKA[2], NULL); /* conteudo Papurin */
    else if (idiomaJapones && (batalhaChefe == 7 || batalhaChefe == 12))
        batalhaTexto(JP_CHOKKINNA[0], JP_CHOKKINNA[1], JP_CHOKKINNA[2], NULL);
    else if (idiomaJapones)
        batalhaTexto(JP_PARPLIN[0], JP_PARPLIN[1], JP_PARPLIN[2], NULL); /* conteudo Guusuka */
    else if (idiomaBrasileiro && batalhaChefe == 16)
        batalhaTexto5(BR_JANKEN[0], BR_JANKEN[1], BR_JANKEN[2], BR_JANKEN[3], BR_JANKEN[4]);
    else if (idiomaBrasileiro && (batalhaChefe == 10 || batalhaChefe == 15))
        batalhaTexto(BR_PAPURIN[0], BR_PAPURIN[1], BR_PAPURIN[2], BR_PAPURIN[3]);
    else if (idiomaBrasileiro && (batalhaChefe == 7 || batalhaChefe == 12))
        batalhaTexto(BR_CHOKKINNA[0], BR_CHOKKINNA[1], BR_CHOKKINNA[2], BR_CHOKKINNA[3]);
    else if (idiomaBrasileiro)
        batalhaTexto(BR_GUUSUKA[0], BR_GUUSUKA[1], BR_GUUSUKA[2], BR_GUUSUKA[3]);
    else if (idiomaEspanol && batalhaChefe == 16)
        batalhaTexto5(ES_JANKEN[0], ES_JANKEN[1], ES_JANKEN[2], ES_JANKEN[3], ES_JANKEN[4]);
    else if (idiomaEspanol && (batalhaChefe == 10 || batalhaChefe == 15))
        batalhaTexto(ES_PAPURIN[0], ES_PAPURIN[1], ES_PAPURIN[2], ES_PAPURIN[3]);
    else if (idiomaEspanol && (batalhaChefe == 7 || batalhaChefe == 12))
        batalhaTexto(ES_CHOKKINNA[0], ES_CHOKKINNA[1], ES_CHOKKINNA[2], ES_CHOKKINNA[3]);
    else if (idiomaEspanol)
        batalhaTexto(ES_GUUSUKA[0], ES_GUUSUKA[1], ES_GUUSUKA[2], ES_GUUSUKA[3]);
    else if (idiomaFrances && batalhaChefe == 16)
        batalhaTexto5(FR_JANKEN[0], FR_JANKEN[1], FR_JANKEN[2], FR_JANKEN[3], FR_JANKEN[4]);
    else if (idiomaFrances && (batalhaChefe == 10 || batalhaChefe == 15))
        batalhaTexto5(FR_PAPURIN[0], FR_PAPURIN[1], FR_PAPURIN[2], FR_PAPURIN[3], FR_PAPURIN[4]);
    else if (idiomaFrances && (batalhaChefe == 7 || batalhaChefe == 12))
        batalhaTexto5(FR_CHOKKINNA[0], FR_CHOKKINNA[1], FR_CHOKKINNA[2], FR_CHOKKINNA[3], FR_CHOKKINNA[4]);
    else if (idiomaFrances)
        batalhaTexto5(FR_GUUSUKA[0], FR_GUUSUKA[1], FR_GUUSUKA[2], FR_GUUSUKA[3], FR_GUUSUKA[4]);
    else if (idiomaItaliano && batalhaChefe == 16)
        batalhaTexto5(IT_JANKEN[0], IT_JANKEN[1], IT_JANKEN[2], IT_JANKEN[3], IT_JANKEN[4]);
    else if (idiomaItaliano && (batalhaChefe == 10 || batalhaChefe == 15))
        batalhaTexto5(IT_PAPURIN[0], IT_PAPURIN[1], IT_PAPURIN[2], IT_PAPURIN[3], IT_PAPURIN[4]);
    else if (idiomaItaliano && (batalhaChefe == 7 || batalhaChefe == 12))
        batalhaTexto5(IT_CHOKKINNA[0], IT_CHOKKINNA[1], IT_CHOKKINNA[2], IT_CHOKKINNA[3], IT_CHOKKINNA[4]);
    else if (idiomaItaliano)
        batalhaTexto5(IT_GUUSUKA[0], IT_GUUSUKA[1], IT_GUUSUKA[2], IT_GUUSUKA[3], IT_GUUSUKA[4]);
    else if (idiomaDeutsch && batalhaChefe == 16)
        batalhaTexto5(DE_JANKEN[0], DE_JANKEN[1], DE_JANKEN[2], DE_JANKEN[3], DE_JANKEN[4]);
    else if (idiomaDeutsch && (batalhaChefe == 10 || batalhaChefe == 15))
        batalhaTexto5(DE_PAPURIN[0], DE_PAPURIN[1], DE_PAPURIN[2], DE_PAPURIN[3], DE_PAPURIN[4]);
    else if (idiomaDeutsch && (batalhaChefe == 7 || batalhaChefe == 12))
        batalhaTexto5(DE_CHOKKINNA[0], DE_CHOKKINNA[1], DE_CHOKKINNA[2], DE_CHOKKINNA[3], DE_CHOKKINNA[4]);
    else if (idiomaDeutsch)
        batalhaTexto5(DE_GUUSUKA[0], DE_GUUSUKA[1], DE_GUUSUKA[2], DE_GUUSUKA[3], DE_GUUSUKA[4]);
    else if (batalhaChefe == 16)
        batalhaTexto7("SO YOU'VE MADE IT THIS FAR. BUT",
                      "THIS IS THE END. PLAY ME IN A",
                      "BEST-OF-THREE JANKEN MATCH. IF",
                      "YOU LOSE, I'LL TURN YOU INTO",
                      "STONE.", NULL, NULL);
    else if (batalhaChefe == 10 || batalhaChefe == 15)
        batalhaTexto7("I AM PAPURIN, FIRST HENCHMAN OF",
                     "THE GREAT KING. BEAT ME IN A",
                     "BEST-OF-THREE JANKEN MATCH, AND",
                     "I'LL LET YOU PASS.", NULL, NULL, NULL);
    else if (batalhaChefe == 7 || batalhaChefe == 12)
        batalhaTexto7("I AM CHOKKINNA, SECOND",
                     "HENCHMAN OF THE GREAT KING. BEAT",
                     "ME IN A BEST-OF-THREE JANKEN",
                     "MATCH, AND I'LL LET YOU PASS.", NULL, NULL, NULL);
    else
        batalhaTexto7("I AM GUUSUKA, THIRD HENCHMAN OF",
                     "THE GREAT KING. BEAT ME IN A",
                     "BEST-OF-THREE JANKEN MATCH, AND",
                     "I'LL LET YOU PASS.", NULL, NULL, NULL);
    estado = ESTADO_BATALHA;
}

static void batalhaEscolhaUpdate(u16 botoes_novos)
{
    u8 antes = escolhaAlex;
    if (botoes_novos & BUTTON_UP)
        escolhaAlex = (escolhaAlex == 0) ? 2 : escolhaAlex - 1;
    if (botoes_novos & BUTTON_DOWN)
        escolhaAlex = (escolhaAlex == 2) ? 0 : escolhaAlex + 1;
    if (escolhaAlex != antes)
        batalhaBalao();
}

void batalhaUpdate(u16 botoes, u16 botoes_novos)
{
    (void)botoes;
    batalhaTimer++;

    /* Po ja cessou ao entrar na batalha (ver showBatalha):
     * nada de timer/piscada aqui. */

    switch (batalhaFase)
    {
        case 0:
            if (botoes_novos & (BUTTON_B | BUTTON_START))
            {
                batalhaFase = 1;
                if (idiomaJapones) batalhaTexto(JP_BATALHA_GUIA1, JP_BATALHA_GUIA2, NULL, NULL);
                else if (idiomaBrasileiro) batalhaTexto(BR_BATALHA_GUIA1, BR_BATALHA_GUIA2, NULL, NULL);
                else if (idiomaEspanol) batalhaTexto(ES_BATALHA_GUIA1, ES_BATALHA_GUIA2, NULL, NULL);
                else if (idiomaFrances) batalhaTexto(FR_BATALHA_GUIA1, FR_BATALHA_GUIA2, NULL, NULL);
                else if (idiomaItaliano) batalhaTexto(IT_BATALHA_GUIA1, IT_BATALHA_GUIA2, NULL, NULL);
                else if (idiomaDeutsch) batalhaTexto(DE_BATALHA_GUIA1, DE_BATALHA_GUIA2, NULL, NULL);                else batalhaTexto("CHOOSE ROCK, SCISSORS, OR PAPER",
                             "BEFORE THE MUSIC STOPS.", NULL, NULL);
            }
            break;

        case 1:
            if (botoes_novos & (BUTTON_B | BUTTON_START))
            {
                batalhaFase = 2;
                batalhaTimer = 0;
                proxDecisao = 21;
                batalhaTexto(NULL, NULL, NULL, NULL);
                batalhaBalao();
                batalhaAlexImg(5);
                tocarMusica(7);
            }
            break;

        case 2:
            batalhaEscolhaUpdate(botoes_novos);
            /* simulateOpponentChoosing original: so nos 255 frames
             * iniciais, 1a decisao no frame 21 e depois a cada
             * intervalo do chefe/fase (m445; dado da entidade:
             * Guusuka fase2=71, fase11=51; Chokkinna fase7=61,
             * fase12=46; Papurin fase10=56, fase15=41; Janken
             * fase16=31). Antes Papurin/Janken usavam 71. */
            if (batalhaTimer <= 255 && batalhaTimer == proxDecisao)
            {
                idxThrows = (idxThrows + 1) & 31;
                proxDecisao += (batalhaChefe == 16) ? 31 :
                               (batalhaChefe == 15) ? 41 :
                               (batalhaChefe == 12) ? 46 :
                               (batalhaChefe == 11) ? 51 :
                               (batalhaChefe == 10) ? 56 :
                               (batalhaChefe == 7) ? 61 : 71;
            }
            escolhaBoss = batalhaThrows()[idxThrows];
            batalhaPreviewBoss();
            /* danca dos dois enquanto a musiquinha toca (original:
             * chefe a cada 16 frames, Alex a cada 20, ate a musica
             * acabar aos 513 frames) */
            if ((batalhaTimer & 15) == 0)
                batalhaBossImg((batalhaTimer >> 4) & 1);
            if ((batalhaTimer % 20) == 0)
                batalhaAlexImg(((batalhaTimer / 20) & 1) ? 0 : 5);
            if (batalhaTimer >= 513)
            {
                batalhaFase = 3;
                batalhaTimer = 0;
                XGM2_playPCM(sfx_janken_conta, sizeof(sfx_janken_conta), SOUND_PCM_CH2);
            }
            break;

        case 3:
            batalhaEscolhaUpdate(botoes_novos);
            if (batalhaTimer == ((batalhaChefe == 7 || batalhaChefe == 12) ? 10 : 50))
                idxThrows = (idxThrows + 1) & 31;
            escolhaBoss = batalhaThrows()[idxThrows];
            batalhaPreviewBoss();
            if ((batalhaTimer % 20) == 0)
            {
                batalhaBossImg(2 + ((batalhaTimer / 20) & 1));
                batalhaAlexImg(((batalhaTimer / 20) & 1) ? 5 : 6);
            }
            if (batalhaTimer >= 84)
            {
                batalhaFase = 4;
                batalhaTimer = 0;
                XGM2_playPCM(sfx_janken_joga, sizeof(sfx_janken_joga), SOUND_PCM_CH2);
                batalhaBossImg(4 + escolhaBoss);
                batalhaAlexImg(1 + escolhaAlex);
            }
            break;

        case 4:
            if (batalhaTimer == 90)
            {
                u8 r;
                if (escolhaAlex == escolhaBoss) r = 0;
                else if ((escolhaAlex == 0 && escolhaBoss == 1) ||
                         (escolhaAlex == 1 && escolhaBoss == 2) ||
                         (escolhaAlex == 2 && escolhaBoss == 0))
                    r = 1;
                else r = 2;

                if (r == 1) vitoriasAlex++;
                else if (r == 2) vitoriasBoss++;
                if (r && numMarcas < 6) { marcas[numMarcas++] = (r == 1) ? 'O' : 'X'; marcas[numMarcas] = 0; }

                if (r == 0) batalhaTexto(idiomaJapones ? JP_RODADA_EMPATE : idiomaBrasileiro ? BR_RODADA_EMPATE : idiomaEspanol ? ES_RODADA_EMPATE : idiomaFrances ? FR_RODADA_EMPATE : idiomaItaliano ? IT_RODADA_EMPATE : idiomaDeutsch ? DE_RODADA_EMPATE : "IT'S A DRAW.", NULL, NULL, NULL);
                else if (r == 1 && idiomaFrances) batalhaTexto(FR_RODADA_CHEFE_PERDE1, FR_RODADA_CHEFE_PERDE2, NULL, NULL);
                else if (r == 1 && idiomaItaliano) batalhaTexto(IT_RODADA_CHEFE_PERDE1, IT_RODADA_CHEFE_PERDE2, NULL, NULL);
                else if (r == 1 && idiomaDeutsch) batalhaTexto(DE_RODADA_CHEFE_PERDE1, DE_RODADA_CHEFE_PERDE2, NULL, NULL);
                else if (r == 1) batalhaTexto(idiomaJapones ? JP_RODADA_CHEFE_PERDE : idiomaBrasileiro ? BR_RODADA_CHEFE_PERDE : idiomaEspanol ? ES_RODADA_CHEFE_PERDE : "SHIT! I, THE GREAT ONE, LOST.", NULL, NULL, NULL);
                else if (idiomaBrasileiro) batalhaTexto(BR_RODADA_CHEFE_GANHA1, BR_RODADA_CHEFE_GANHA2, NULL, NULL);
                else if (idiomaEspanol) batalhaTexto(ES_RODADA_CHEFE_GANHA1, ES_RODADA_CHEFE_GANHA2, NULL, NULL);
                else if (idiomaFrances) batalhaTexto(FR_RODADA_CHEFE_GANHA1, FR_RODADA_CHEFE_GANHA2, NULL, NULL);
                else if (idiomaItaliano) batalhaTexto(IT_RODADA_CHEFE_GANHA1, IT_RODADA_CHEFE_GANHA2, NULL, NULL);
                else if (idiomaDeutsch) batalhaTexto(DE_RODADA_CHEFE_GANHA1, DE_RODADA_CHEFE_GANHA2, NULL, NULL);                else batalhaTexto(idiomaJapones ? JP_RODADA_CHEFE_GANHA : "I, THE GREAT ONE, WON.", idiomaJapones ? NULL : "LEARNED YOUR LESSON?", NULL, NULL);
                batalhaFase = 5;
            }
            break;

        case 5:
            if (botoes_novos & (BUTTON_B | BUTTON_START))
            {
                VDP_clearPlane(BG_B, TRUE);
                if (sprMao) { SPR_releaseSprite(sprMao); sprMao = NULL; }
                if (sprMaoBoss) { SPR_releaseSprite(sprMaoBoss); sprMaoBoss = NULL; }
                previewBoss = 0xFF;
                /* sprAlex (gameplay) fica escondido: ele estava na
                 * posicao de entrada, perto do chefe, e aparecia como
                 * um Alex a mais apos vencer a rodada */

                /* melhor de tres: 2 vitorias derrotam o chefe (onigiri depois) */
                if (vitoriasAlex >= 2)
                {
                    /* killOpponent: chefe $1D-$1F = 2000 (m445;
                     * onigiri +1000 ao pegar). Janken nao: apos o
                     * jokenpo ele luta, pontos so no fim (200). */
                    if (batalhaChefe != 16) score += 2000;
                    batalhaFase = 6;
                    batalhaTexto(idiomaJapones ? JP_RODADA_SORTE : idiomaBrasileiro ? BR_RODADA_SORTE : idiomaEspanol ? ES_RODADA_SORTE : idiomaFrances ? FR_RODADA_SORTE : idiomaItaliano ? IT_RODADA_SORTE : idiomaDeutsch ? DE_RODADA_SORTE : "YOU LUCKY BASTARD!", NULL, NULL, NULL);
                }
                else if (vitoriasBoss >= 2)
                {
                    batalhaFase = 7;
                    batalhaTimer = 0;
                    if (idiomaJapones) batalhaTexto(JP_BATALHA_PERDIDA, NULL, NULL, NULL);
                    else if (idiomaBrasileiro) batalhaTexto(BR_BATALHA_PERDIDA, NULL, NULL, NULL);
                    else if (idiomaEspanol) batalhaTexto(ES_BATALHA_PERDIDA, NULL, NULL, NULL);
                    else if (idiomaFrances) batalhaTexto(FR_BATALHA_PERDIDA, NULL, NULL, NULL);
                    else if (idiomaItaliano) batalhaTexto(IT_BATALHA_PERDIDA, NULL, NULL, NULL);
                    else if (idiomaDeutsch) batalhaTexto(DE_BATALHA_PERDIDA1, DE_BATALHA_PERDIDA2, NULL, NULL);                    else batalhaTexto("PREPARE YOURSELF FOR THE WORST!", NULL, NULL, NULL);
                }
                else
                {
                    batalhaBossImg(0);
                    batalhaAlexImg(5);
                    batalhaTexto(NULL, NULL, NULL, NULL);
                    batalhaBalao();
                    batalhaFase = 2;
                    batalhaTimer = 0;
                    proxDecisao = 21;
                    tocarMusica(7);
                }
            }
            break;

        case 6:
            if (botoes_novos & (BUTTON_B | BUTTON_START))
            {
                VDP_clearPlane(BG_B, TRUE);
                levelDrawWindow(camX >> 3, camY >> 3, 0);
                batalhaJankenParede();
                if (batalhaChefe == 16)
                {
                    /* Original: vencido o janken ele ataca
                     * (texto $0B), nao vira fumaca/onigiri. */
                    batalhaBossImg(0);
                    batalhaAlexImg(0);
                    if (idiomaJapones) batalhaTexto(JP_CHEFE_LUTA1, JP_CHEFE_LUTA2, NULL, NULL);
                    else if (idiomaBrasileiro) batalhaTexto(BR_CHEFE_LUTA1, BR_CHEFE_LUTA2, NULL, NULL);
                    else if (idiomaEspanol) batalhaTexto(ES_CHEFE_LUTA1, ES_CHEFE_LUTA2, NULL, NULL);
                    else if (idiomaFrances) batalhaTexto(FR_CHEFE_LUTA1, FR_CHEFE_LUTA2, NULL, NULL);
                    else if (idiomaItaliano) batalhaTexto(IT_CHEFE_LUTA1, IT_CHEFE_LUTA2, NULL, NULL);
                    else if (idiomaDeutsch) batalhaTexto(DE_CHEFE_LUTA1, DE_CHEFE_LUTA2, NULL, NULL);                    else batalhaTexto5("IF IT'S COME TO THIS, THERE'S",
                                  "NO HELPING IT. TAKE THIS!",
                                  NULL, NULL, NULL);
                    batalhaFase = 11;
                    batalhaTimer = 0;
                    break;
                }
                if (batalhaChefe == 11 || batalhaChefe == 12 || batalhaChefe == 15)
                {
                    /* 2a forma (dado impar: Stone Head fase 11 e
                     * Chokkinna fase 12; na fase 7 o dado 4 pula
                     * a luta): a cabeca solta e voa
                     * (updateBattleStartFight: musica do castelo) */
                    batalhaBossImg(0);
                    batalhaAlexResetArena();
                    batalhaAlexImg(0);
                    tocarMusica(9);
                    batalhaFase = 9;
                    batalhaTimer = 0;
                    cabecaEstado = 0;
                    cabecaHits = 0;
                    cabecaFreeze = 0;
                    feiticoAtivo = 0;
                    break;
                }
                /* original: chefe derrotado vira fumaca (entidade
                 * $43) e depois onigiri ($44) no mesmo lugar */
                if (sprBoss) { SPR_releaseSprite(sprBoss); sprBoss = NULL; }
                batalhaAlexImg(0);
                sprFumacaBat = SPR_addSprite(&spr_fumaca, 228, batalhaChaoY,
                                             TILE_ATTR(PAL2, 0, 0, 0));
                XGM2_playPCM(sfx_fumaca, sizeof(sfx_fumaca), SOUND_PCM_CH2);
                /* killOpponent: SOUND_BOSS_DEFEATED $95 (m445) */
                XGM2_playPCM(sfx_chefe_derrotado, sizeof(sfx_chefe_derrotado), SOUND_PCM_CH3);
                batalhaFase = 8;
                batalhaTimer = 0;
            }
            break;

        case 8:
            /* spr_fumaca so tem o quadro 0 util: pedir quadros 1..3
             * fazia o motor de sprites ler fora da animacao e o
             * BlastEm travava (read C4001A). Fica no quadro 0. */
            if (batalhaTimer == 64)
            {
                if (sprFumacaBat) { SPR_releaseSprite(sprFumacaBat); sprFumacaBat = NULL; }
                batalhaGoalShow(232, batalhaChaoY + 12);
            }
            else if (batalhaTimer > 64)
            {
                /* onigiri no chao: Alex anda e encostar passa de fase */
                if (botoes & BUTTON_LEFT) batalhaAlexX -= 2;
                if (botoes & BUTTON_RIGHT) batalhaAlexX += 2;
                if (batalhaAlexX < ((batalhaChefe == 11) ? 88 : 0))
                    batalhaAlexX = (batalhaChefe == 11) ? 88 : 0;
                if (batalhaAlexX > 216) batalhaAlexX = 216;
                batalhaAlexAndando(botoes, 0);
                if (batalhaAlexX + 24 >= 232)
                {
                    score += 1000; /* riceBall SCORE_1000 (m445) */
                    batalhaSpritesRelease();
                    VDP_clearPlane(BG_B, TRUE);
                    timer_fim = 30;
                    estado = ESTADO_FIM_FASE;
                }
            }
            break;

        case 9:
        {
            /* Luta com a cabeca voando (updateGoosekaHead) */
            s16 hx, hy;
            if (batalhaTimer == 60)
            {
                /* cabeca solta: corpo sem cabeca (quadro 7) +
                 * cabeca (quadro 8) + SOUND_BOSS_HEAD $AC */
                batalhaBossImg(7);
                cabecaX = (s32)216 << 8;
                cabecaY = (s32)(batalhaChaoY - 4) << 8;
                cabecaVX = 0;
                cabecaVY = -0x100;
                cabecaDir = (batalhaChefe == 12 || batalhaChefe == 15) ? 1 : 0;
                if (!sprCabeca)
                    sprCabeca = SPR_addSprite((batalhaChefe == 15) ? &spr_parplin : (batalhaChefe == 12) ? &spr_chokkinna : &spr_gooseka, 216, batalhaChaoY - 4,
                                              TILE_ATTR(PAL2, 0, 0, 0));
                if (sprCabeca)
                {
                    SPR_setAnimAndFrame(sprCabeca, 0, 8);
                    SPR_setVisibility(sprCabeca, VISIBLE);
                }
                XGM2_playPCM(sfx_cabeca_chefe, sizeof(sfx_cabeca_chefe),
                             SOUND_PCM_CH2);
            }
            /* Alex na arena: fisica normal do gameplay + corpo
             * do chefe solido (batalhaAlexArenaUpdate). */
            batalhaAlexArenaUpdate(botoes, botoes_novos);
            if (batalhaTimer < 60) break;

            hx = pos_px(cabecaX) + 16; /* cabeca 16x16 no sprite */
            hy = pos_px(cabecaY);
            /* Feitico do corpo: so Chokkinna (fase 12) dispara
             * projeteis no original (updateChokkinnaCastSpells,
             * entidade $1A). Parplin (10/15) nao tem esse estado:
             * apos soltar a cabeca vai direto p/ destroyWhenDefeated,
             * sem lancar nada. Um de cada vez, sai do corpo p/
             * esquerda a 1px/frame; encostar mata. */
            if (batalhaChefe == 12)
            {
                if (!feiticoAtivo)
                {
                    feiticoAtivo = 1;
                    feiticoX = 216;
                    if (!sprFeitico)
                        sprFeitico = SPR_addSprite(&spr_chokkinna, feiticoX,
                                                   batalhaChaoY + 12,
                                                   TILE_ATTR(PAL2, 0, 0, 0));
                    if (sprFeitico)
                    {
                        SPR_setAnimAndFrame(sprFeitico, 0, 9);
                        SPR_setVisibility(sprFeitico, VISIBLE);
                    }
                }
                else
                {
                    feiticoX--;
                    if (feiticoX < -32)
                    {
                        feiticoAtivo = 0;
                        if (sprFeitico) SPR_setVisibility(sprFeitico, HIDDEN);
                    }
                    else if (sprFeitico)
                        SPR_setPosition(sprFeitico, feiticoX,
                                        batalhaChaoY + 12);
                }
                if (feiticoAtivo &&
                    batalhaAlexX + 24 > feiticoX + 16 &&
                    batalhaAlexX + 8 < feiticoX + 24 &&
                    alexBatY + 28 > batalhaChaoY + 12 &&
                    alexBatY + 4 < batalhaChaoY + 20)
                {
                    batalhaFase = 10; /* m391: vinheta so apos 30f, sem musica */
                    batalhaTimer = 0;
                    break;
                }
            }
            if (cabecaFreeze > 0)
            {
                /* acerto: congela 60 frames (state 3 do original) */
                if (--cabecaFreeze == 0 && sprCabeca)
                    SPR_setVisibility(sprCabeca, VISIBLE);
                else if (sprCabeca)
                    SPR_setVisibility(sprCabeca,
                                      (cabecaFreeze & 4) ? HIDDEN : VISIBLE);
                break;
            }
            /* soco acertando a cabeca */
            if (alexBatSoco > 0 &&
                batalhaAlexX + 44 > hx + 2 && batalhaAlexX - 12 < hx + 14 &&
                alexBatY + 26 > hy && alexBatY + 2 < hy + 16)
            {
                cabecaHits++;
                alexBatSoco = 0;
                if (cabecaHits >= 3)
                {
                    /* cabeca morta: fumaca + onigiri (fase 8) */
                    score += 200;
                    if (sprCabeca) { SPR_releaseSprite(sprCabeca); sprCabeca = NULL; }
                    if (sprFeitico) { SPR_releaseSprite(sprFeitico); sprFeitico = NULL; }
                    feiticoAtivo = 0;
                    if (sprBoss) { SPR_releaseSprite(sprBoss); sprBoss = NULL; }
                    if (batalhaAlexX > 216) batalhaAlexX = 216;
                    batalhaAlexResetArena();
                    batalhaAlexImg(0);
                    sprFumacaBat = SPR_addSprite(&spr_fumaca, 228, batalhaChaoY,
                                                 TILE_ATTR(PAL2, 0, 0, 0));
                    XGM2_playPCM(sfx_fumaca, sizeof(sfx_fumaca),
                                 SOUND_PCM_CH2);
                    /* killOpponent da cabeca: $95 (m445) */
                    XGM2_playPCM(sfx_chefe_derrotado, sizeof(sfx_chefe_derrotado),
                                 SOUND_PCM_CH3);
                    batalhaFase = 8;
                    batalhaTimer = 0;
                }
                else
                {
                    cabecaFreeze = 60;
                    XGM2_playPCM(sfx_acerto_chefe,
                                 sizeof(sfx_acerto_chefe), SOUND_PCM_CH2);
                }
                break;
            }
            /* encostar na cabeca mata (tryToKillAlexIfColliding) */
            /* caixa da cabeca no original e pequena (3x12 em
             * _DATA_91D0_+$84): com 16x16 ela matava antes do
             * soco alcancar */
            if (batalhaAlexX + 24 > hx + 6 && batalhaAlexX + 12 < hx + 10 &&
                alexBatY + 28 > hy + 6 && alexBatY + 8 < hy + 18)
            {
                batalhaFase = 10; /* m391: vinheta so apos 30f, sem musica */
                batalhaTimer = 0;
                break;
            }
            if (batalhaChefe == 10 || batalhaChefe == 15)
            {
                /* updateParplinHead do original: padrao de 10
                 * estados (nao o quique do Gooseka). Sobe a
                 * $FE00 ate y<$70, curvas de $20/frame trocando
                 * vx/vy (estados 1-3), voa p/ esquerda ate
                 * x<$48, mergulha em curva (5-7), desce ate
                 * y>=$88 e volta p/ direita a $0400 rente ao
                 * chao ate x>=$B0, recomecando. Limiares SMS
                 * +32 do offset MD. */
                switch (cabecaEstado)
                {
                case 0:
                    cabecaVY = -0x200;
                    if (pos_px(cabecaY) < 0x70 + 32) cabecaEstado = 1;
                    break;
                case 1:
                case 3:
                    cabecaVX -= 0x20;
                    cabecaVY += 0x20;
                    if (cabecaVY == 0) { cabecaVX = -0x200; cabecaEstado++; }
                    break;
                case 2:
                    cabecaVY -= 0x20;
                    cabecaVX += 0x20;
                    if (cabecaVX == 0) { cabecaVY = -0x200; cabecaEstado = 3; }
                    break;
                case 4:
                    if (pos_px(cabecaX) < 0x48 + 32) cabecaEstado = 5;
                    break;
                case 5:
                case 7:
                    cabecaVY += 0x20;
                    cabecaVX += 0x20;
                    if (cabecaVX == 0) { cabecaVY = 0x200; cabecaEstado++; }
                    break;
                case 6:
                    cabecaVX -= 0x20;
                    cabecaVY -= 0x20;
                    if (cabecaVY == 0) { cabecaVY = 0x200; cabecaEstado = 7; }
                    break;
                case 8:
                    if (pos_px(cabecaY) >= 0x88 + 32)
                    {
                        cabecaVY = 0;
                        cabecaVX = 0x400;
                        cabecaEstado = 9;
                    }
                    break;
                default: /* 9 */
                    if (pos_px(cabecaX) >= 0xB0 + 32)
                    {
                        cabecaVX = 0;
                        cabecaVY = -0x200;
                        cabecaEstado = 0;
                    }
                    break;
                }
                cabecaX += cabecaVX;
                cabecaY += cabecaVY;
                if (sprCabeca)
                    SPR_setPosition(sprCabeca, pos_px(cabecaX),
                                    pos_px(cabecaY));
                break;
            }
            if (batalhaChefe == 12)
            {
                /* updateChokkinnaHead: sobe ate y<$28 do SMS
                 * (72 aqui), arco com gravidade $5E e acel. x
                 * $28, mergulha com vy $4CC desacelerando $1E,
                 * some embaixo e volta pelo topo (wrap da tela
                 * de 192px), alternando o lado do mergulho. */
                if (cabecaEstado == 0)
                {
                    cabecaY += cabecaVY;
                    if (pos_px(cabecaY) < 72)
                    {
                        cabecaEstado = 1;
                        cabecaVX = 0x200;
                        cabecaVY = -0x4CC;
                        cabecaDir = 1;
                    }
                }
                else if (cabecaEstado == 1)
                {
                    cabecaVX += cabecaDir ? -0x28 : 0x28;
                    cabecaVY += 0x5E;
                    cabecaX += cabecaVX;
                    cabecaY += cabecaVY;
                    if (pos_px(cabecaY) >= 72)
                    {
                        cabecaEstado = 2;
                        cabecaVY = 0x4CC;
                        cabecaDir ^= 1;
                        cabecaVX = cabecaDir ? 0x200 : -0x200;
                    }
                }
                else
                {
                    cabecaVY -= 0x1E;
                    cabecaX += cabecaVX;
                    cabecaY += cabecaVY;
                    if (pos_px(cabecaY) >= 224)
                        cabecaY -= (s32)192 << 8;
                    if (pos_px(cabecaX) < -48)
                        cabecaX += (s32)320 << 8;
                    else if (pos_px(cabecaX) > 272)
                        cabecaX -= (s32)320 << 8;
                    if (pos_px(cabecaY) < 72)
                    {
                        cabecaEstado = 1;
                        cabecaVY = -0x4CC;
                    }
                }
                if (sprCabeca)
                    SPR_setPosition(sprCabeca, pos_px(cabecaX),
                                    pos_px(cabecaY));
                break;
            }
            /* voo: sobe 32px, depois quica em y=128 com gravidade
             * $10 e anda 1px/frame, virando nas bordas $11/$E0 */
            if (cabecaEstado == 0)
            {
                cabecaY += cabecaVY;
                if (pos_px(cabecaY) < 128)
                {
                    cabecaEstado = 1;
                    cabecaVX = -0x100;
                    cabecaVY = -0x200;
                }
            }
            else
            {
                cabecaX += cabecaVX;
                cabecaY += cabecaVY;
                if (cabecaEstado == 1)
                {
                    cabecaVY += 0x10;
                    if (pos_px(cabecaY) >= 128)
                    {
                        cabecaEstado = 2;
                        cabecaVY = 0x200;
                    }
                }
                else
                {
                    cabecaVY -= 0x10;
                    if (pos_px(cabecaY) < 128)
                    {
                        cabecaEstado = 1;
                        cabecaVY = -0x200;
                    }
                }
                hx = pos_px(cabecaX) + 16;
                if (!cabecaDir && hx < 0x11)
                {
                    cabecaDir = 1;
                    cabecaVX = 0x100;
                }
                else if (cabecaDir && hx > 0xE0)
                {
                    cabecaDir = 0;
                    cabecaVX = -0x100;
                }
            }
            if (sprCabeca)
                SPR_setPosition(sprCabeca, pos_px(cabecaX),
                                pos_px(cabecaY));
            break;
        }

        case 11:
            /* Texto "Take this!": fecha e comeca a luta. Entrada
             * bloqueada (jankenBlockEntranceNametableChanges). */
            if (botoes_novos & (BUTTON_B | BUTTON_START))
            {
                s16 tx, ty;
                VDP_clearPlane(BG_B, TRUE);
                for (ty = 42; ty <= 45; ty++)
                    for (tx = 192; tx <= 195; tx++)
                        levelSetDynTile(tx, ty, ((tx + ty) & 1) ? 62 : 61, 0);
                levelDrawWindow(camX >> 3, camY >> 3, 0);
                batalhaJankenParede();
                batalhaBossImg(0);
                batalhaAlexResetArena();
                batalhaAlexAndando(0, 0);
                tocarMusica(9); /* SOUND_CASTLE_SONG */
                jankenHits = 0; jankenFlash = 0; projAtivo[0] = projAtivo[1] = 0;
                batalhaFase = 12;
                batalhaTimer = 0;
            }
            break;

        case 12:
        {
            /* Luta final (_LABEL_73D8_): parado, projetil $19 a
             * cada $60 frames, encostar mata, so soco no chifre
             * conta (3x). */
            batalhaAlexArenaUpdate(botoes, botoes_novos);
            if (jankenFlash > 0)
            {
                jankenFlash--;
                if (sprBoss) SPR_setVisibility(sprBoss, (jankenFlash & 4) ? HIDDEN : VISIBLE);
            }
            /* Projetil $19 do original (entity0x19): nasce no
             * chefe x+$08,y+$10, xSpeed -1.0, e o Y OSCILA em
             * seno -- nao quica no chao. Maquina de estados:
             * 8 frames reto, ySpeed -2.0, rampa +$40/frame ate
             * +2.0, pausa (3,5,7... frames, crescendo) em +2.0,
             * rampa -$40 ate -2.0, pausa em -2.0, repete do
             * estado 2. Ate 2 orbes (entidades 7 e 8), um a
             * cada $60 frames. Sprite: tile unico $A6 no
             * original; aqui o orbe fica em +12,+12 do frame
             * 32x32: spawn x180 poe o orbe em x192 (chefe
             * x184+$08) e y chaoY-16 poe o orbe em y144
             * (chefe y128+$10, altura da cabeca/chifre, sobe
             * em seno dali). Antes y chaoY punha o orbe em
             * y160, 16px abaixo do original. */
            if (batalhaTimer >= 96)
            {
                u8 i;
                for (i = 0; i < 2; i++) if (!projAtivo[i]) break;
                if (i < 2)
                {
                    projAtivo[i] = 1;
                    projEstado[i] = 0;
                    projTimer[i] = 8;
                    projPausa[i] = 1;
                    projX[i] = (s32)180 << 8;
                    projY[i] = (s32)(batalhaChaoY - 16) << 8;
                    projVY[i] = 0;
                    if (!sprProjetil[i])
                        sprProjetil[i] = SPR_addSprite(&spr_orbe_janken, 180, batalhaChaoY - 16,
                                                       TILE_ATTR(PAL2, 0, 0, 0));
                    if (sprProjetil[i])
                    {
                        SPR_setAnimAndFrame(sprProjetil[i], 0, 0); /* orbe azul $A6 */
                        SPR_setPosition(sprProjetil[i], 180, batalhaChaoY - 16);
                        SPR_setVisibility(sprProjetil[i], VISIBLE);
                    }
                    XGM2_playPCM(sfx_orbe_janken, sizeof(sfx_orbe_janken), SOUND_PCM_CH2); /* $96, era tiro $A8 */
                    batalhaTimer = 0;
                }
            }
            {
                u8 i;
                for (i = 0; i < 2; i++)
                {
                    if (!projAtivo[i]) continue;
                    projX[i] -= 0x100; /* xSpeed -1.0 */
                    projY[i] += projVY[i];
                    switch (projEstado[i])
                    {
                    case 0: /* reto por 8 frames */
                        if (--projTimer[i] == 0) { projVY[i] = -0x200; projEstado[i] = 1; }
                        break;
                    case 1: /* rampa -2.0 -> +2.0 */
                        projVY[i] += 0x40;
                        if (projVY[i] >= 0x200)
                        {
                            projVY[i] = 0x200;
                            projPausa[i] += 2;
                            projTimer[i] = projPausa[i];
                            projEstado[i] = 2;
                        }
                        break;
                    case 2: /* pausa descendo a +2.0 */
                        if (--projTimer[i] == 0) projEstado[i] = 3;
                        break;
                    case 3: /* rampa +2.0 -> -2.0 */
                        projVY[i] -= 0x40;
                        if (projVY[i] <= -0x200)
                        {
                            projVY[i] = -0x200;
                            projPausa[i] += 2;
                            projTimer[i] = projPausa[i];
                            projEstado[i] = 4;
                        }
                        break;
                    default: /* pausa subindo a -2.0, repete */
                        if (--projTimer[i] == 0) projEstado[i] = 1;
                        break;
                    }
                    /* Some ao acertar a pedra da entrada (face
                     * x32); no original sai da tela de 256px. */
                    if (pos_px(projX[i]) + 12 <= 32)
                    {
                        projAtivo[i] = 0;
                        if (sprProjetil[i]) SPR_setVisibility(sprProjetil[i], HIDDEN);
                        continue;
                    }
                    if (sprProjetil[i])
                        SPR_setPosition(sprProjetil[i], pos_px(projX[i]), pos_px(projY[i]));
                    if (batalhaAlexX + 24 > pos_px(projX[i]) + 12 &&
                        batalhaAlexX + 8 < pos_px(projX[i]) + 20 &&
                        alexBatY + 28 > pos_px(projY[i]) + 12 &&
                        alexBatY + (alexBatAgachado ? 13 : 4) < pos_px(projY[i]) + 20)
                    {
                        /* Original entity0x19: orbe poe Alex em
                         * ALEX_BATTLE_STATUE por 60 frames, limpa
                         * os orbes e toca SOUND_BATTLE_LOST. */
                        u8 j;
                        for (j = 0; j < 2; j++) { projAtivo[j] = 0; if (sprProjetil[j]) SPR_setVisibility(sprProjetil[j], HIDDEN); }
                        alexPetrificado = 1;
                        alexBatVX = 0; alexBatVY = 0;
                        batalhaAlexImg(4);
                        XGM2_playPCM(sfx_batalha_perdida, sizeof(sfx_batalha_perdida), SOUND_PCM_CH3);
                        batalhaFase = 10;
                        batalhaTimer = 0;
                        break;
                    }
                }
                if (batalhaFase != 12) break;
            }
            /* Dano na cabeca/chifre com o punho de frente:
             * original usa caixa 8x8 no chifre (unknown2 $D0:
             * offset 8,0, tamanho 8x8) e a caixa do soco do
             * Alex; no chao o punho fica abaixo e nao alcanca,
             * tem que pular e socar de frente. Aqui o chifre
             * fica em x202..210, y chaoY-20..chaoY-12, e o
             * punho em x+24..36, y+8..20. */
            if (alexBatSoco > 0 && !batalhaAlexEsq &&
                batalhaAlexX + 36 > 202 && batalhaAlexX + 24 < 210 &&
                alexBatY + 20 > batalhaChaoY - 20 &&
                alexBatY + 8 < batalhaChaoY - 12)
            {
                alexBatSoco = 0;
                jankenHits++;
                jankenFlash = 30;
                XGM2_playPCM(sfx_acerto_chefe, sizeof(sfx_acerto_chefe), SOUND_PCM_CH2);
                if (jankenHits >= 3)
                {
                    score += 200;
                    { u8 i; for (i = 0; i < 2; i++) { if (sprProjetil[i]) { SPR_releaseSprite(sprProjetil[i]); sprProjetil[i] = NULL; } projAtivo[i] = 0; } }
                    batalhaBossImg(9); /* petrificando: grupo 1 */
                    /* _LABEL_7447_: SOUND_BOSS_DEFEATED $95 (m445;
                     * era batalha_perdida $93, que e do Alex
                     * petrificado/perdendo) */
                    XGM2_playPCM(sfx_chefe_derrotado, sizeof(sfx_chefe_derrotado), SOUND_PCM_CH3);
                    batalhaFase = 13;
                    batalhaTimer = 0;
                }
                break;
            }
            /* Encostar fundo no corpo mata; a frente fica livre
             * pro punho alcancar a cabeca sem morrer antes. */
            if (batalhaAlexX + 24 > 210 && batalhaAlexX + 8 < 222 &&
                alexBatY + 28 > batalhaChaoY - 12 &&
                alexBatY + (alexBatAgachado ? 13 : 4) < batalhaChaoY + 28)
            {
                alexPetrificado = 0;
                batalhaFase = 10; /* m391: vinheta so apos 30f, sem musica */
                batalhaTimer = 0;
            }
            break;
        }

        case 13:
            /* Petrificacao (_LABEL_7447_/_7453_/_746F_): som de
             * chefe derrotado, escada aparece, Pedra da Lua
             * surge ao lado da estatua, +10000. */
            batalhaAlexAndando(0, 0);
            /* Petrificacao tile a tile (jankenPetrificationTable:
             * 6 grupos x 8 linhas = 48 frames, _LABEL_437D_ copia
             * 4 bytes/tile/frame). Frames 9-13 = grupos 1-5
             * prontos, 8 = estatua completa no frame 48. */
            if (batalhaTimer < 48 && (batalhaTimer & 7) == 0)
                batalhaBossImg((batalhaTimer >= 40) ? 8
                               : (u8)(9 + (batalhaTimer >> 3)));
            if (batalhaTimer == 90)
            {
                s16 ty;
                for (ty = 28; ty <= 45; ty++)
                {
                    /* Metatile de escada do original ($51/$E3):
                     * tile $3F attr $A0 a esquerda e $A2 a
                     * direita (espelhado). Attr 0 nos dois
                     * deixava a coluna direita sem espelhar,
                     * escada estranha/invertida. */
                    levelSetDynTile(194, ty, 63, 0xA0);
                    levelSetDynTile(195, ty, 63, 0xA2);
                }
                levelDrawWindow(camX >> 3, camY >> 3, 0);
                batalhaJankenParede();
                batalhaBossImg(8);
                if (!sprLua)
                    sprLua = SPR_addSprite(&spr_moonstone_item, LUA_X, batalhaChaoY + 4,
                                           TILE_ATTR(PAL2, 0, 0, 0));
                if (sprLua) SPR_setVisibility(sprLua, VISIBLE);
                jog.tem_lua = 1;
                score += 10000;
                /* m445: sem som no surgimento da Pedra da Lua
                 * (powerup era inventado; o pickup mantem). */
                batalhaFase = 14;
                batalhaTimer = 0;
            }
            break;

        case 14:
        {
            /* Livre na arena: pega a Pedra da Lua e sobe a
             * escada p/ a tela da Princesa Lora. */
            if (sobeEscada >= 0)
            {
                /* Escada final LIVRE, igual ao original e as
                 * outras escadas do castelo (alexHandler_3256):
                 * cima sobe 1px/frame, baixo desce 1px/frame,
                 * soltar para na escada, esquerda/direita sai
                 * caindo. Nao e roteirizada (Henrique, 21/12:
                 * "a subida da escada nao e roteirizada no
                 * original? entao nao precisa ser aqui tbm"). */
                u8 mexeu = 0;
                if (escadaCaindo)
                {
                    escadaCaiVel += 16; /* gravidade */
                    if (escadaCaiVel > 1024) escadaCaiVel = 1024;
                    sobeEscada -= (escadaCaiVel >> 8);
                    escadaCaiX += escadaCaiDir;
                    if (sobeEscada <= 0)
                    {
                        sobeEscada = -1;
                        escadaCaindo = 0;
                        camY = 192;
                        VDP_setVerticalScroll(BG_A, camY);
                        levelDrawWindow(camX >> 3, camY >> 3, 0);
                        batalhaJankenParede();
                        batalhaAlexX = 8 + escadaCaiX;
                        if (batalhaAlexX < 24) batalhaAlexX = 24;
                        if (batalhaAlexX > 216) batalhaAlexX = 216;
                        batalhaAlexResetArena();
                        batalhaBossImg(8);
                        if (sprLua && !luaPegou)
                            SPR_setPosition(sprLua, LUA_X, batalhaChaoY + 4);
                        batalhaAlexAndando(0, 0);
                        break;
                    }
                }
                else if (botoes & BUTTON_UP)
                {
                    if (sobeEscada < 192) { sobeEscada++; mexeu = 1; }
                }
                else if (botoes & BUTTON_DOWN)
                {
                    if (sobeEscada > 0) { sobeEscada--; mexeu = 1; }
                    else
                    {
                        /* Desceu ate o pe: sai idle na arena. */
                        sobeEscada = -1;
                        camY = 192;
                        VDP_setVerticalScroll(BG_A, camY);
                        batalhaAlexX = 24;
                        batalhaAlexResetArena();
                        batalhaAlexAndando(0, 0);
                        break;
                    }
                }
                else if (botoes & (BUTTON_LEFT | BUTTON_RIGHT))
                {
                    escadaCaindo = 1;
                    escadaCaiDir = (botoes & BUTTON_LEFT) ? -1 : 1;
                    escadaCaiX = 0;
                    escadaCaiVel = 0;
                    batalhaAlexEsq = (botoes & BUTTON_LEFT) ? 1 : 0;
                }
                if (mexeu && ++escadaAnimTimer >= 5)
                {
                    escadaAnimTimer = 0;
                    escadaAnim = (escadaAnim + 1) & 3;
                }
                camY = 192 - sobeEscada;
                VDP_setVerticalScrollVSync(BG_A, camY); /* m352: sem tearing */
                if ((sobeEscada & 7) == 0)
                {
                    /* Incremental nos dois sentidos: faixa nova
                     * do topo (subindo) e de baixo (descendo);
                     * repinta a parede nessas linhas. */
                    levelScrollWindow(camX >> 3, camY >> 3, 0);
                    batalhaJankenParedeLinha((u8)((camY >> 3) & 31));
                    batalhaJankenParedeLinha((u8)(((camY >> 3) + 27) & 31));
                }
                batalhaBossImg(8);
                if (sprLua && !luaPegou)
                    SPR_setPosition(sprLua, LUA_X, batalhaChaoY + 4 + sobeEscada);
                batalhaAlexX = 8 + (escadaCaindo ? escadaCaiX : 0);
                alexBatY = batalhaChaoY;
                if (!sprAlexAndando)
                    sprAlexAndando = SPR_addSprite(&spr_alex, batalhaAlexX, batalhaChaoY,
                                                   TILE_ATTR(PAL1, 0, 0, 0));
                if (sprAlexBat) SPR_setVisibility(sprAlexBat, HIDDEN);
                if (sprAlexAndando)
                {
                    static const u8 escadaFrames[4] = { ALEX_CLIMB0, ALEX_CLIMB1, ALEX_CLIMB0, ALEX_CLIMB2 };
                    s16 f = escadaCaindo
                          ? (batalhaAlexEsq ? ALEX_AIR_L : ALEX_AIR_R)
                          : escadaFrames[escadaAnim];
                    SPR_setAnimAndFrame(sprAlexAndando, f >> 2, f & 3);
                    SPR_setHFlip(sprAlexAndando, FALSE);
                    SPR_setPosition(sprAlexAndando, batalhaAlexX, batalhaChaoY);
                    SPR_setVisibility(sprAlexAndando, VISIBLE);
                }
                if (!escadaCaindo && sobeEscada >= 192 && (botoes & BUTTON_UP))
                {
                    sobeEscada = -1;
                    camY = 0;
                    batalhaAlexX = 8; /* chega acima ainda sobre a escada; Lora so aciona depois que sair dela */
                    batalhaAlexResetArena();
                    batalhaAlexAndando(0, 0);
                    if (!sprLora)
                        sprLora = SPR_addSprite(&spr_lora, 160, batalhaChaoY,
                                                TILE_ATTR(PAL2, 0, 0, 0));
                    if (sprLora)
                    {
                        SPR_setAnimAndFrame(sprLora, 0, loraFase ? 1 : 0);
                        SPR_setPosition(sprLora, 160, batalhaChaoY);
                        SPR_setVisibility(sprLora, VISIBLE);
                    }
                    batalhaAlexEsq = 0; /* olhando p/ a Lora */
                    if (!loraFase) loraFase = 3; /* esperar sair de cima da escada */
                    if (loraFase == 2) batalhaGoalShow(128, 128);
                    batalhaFase = 15;
                    batalhaTimer = 0;
                }
                break;
            }
            batalhaAlexArenaUpdate(botoes, botoes_novos);
            if (!luaPegou && batalhaAlexX + 24 > LUA_X + 8 && batalhaAlexX + 8 < LUA_X + 24 &&
                alexBatY + 28 > batalhaChaoY + 12)
            {
                luaPegou = 1;
                if (sprLua) SPR_setVisibility(sprLua, HIDDEN);
                XGM2_playPCM(sfx_powerup, sizeof(sfx_powerup), SOUND_PCM_CH2);
            }
            if ((botoes & BUTTON_UP) && alexBatNoChao &&
                batalhaAlexX >= 8 && batalhaAlexX <= 48)
            {
                sobeEscada = 0;
                escadaCaindo = 0;
                escadaAnim = 0;
                escadaAnimTimer = 0;
            }
            break;
        }

        case 15:
            /* Princesa Lora ($51 dado 0): petrificada, fala,
             * volta ao normal e surge o onigiri acima ($44 em
             * x=$80,y=$80 da tela dela). Pegar = transicao. */
            if ((loraFase == 3 || loraFase == 2) &&
                (botoes & BUTTON_DOWN) && batalhaAlexX < 24 && alexBatNoChao)
            {
                /* Desce de volta pela escada, livre como no
                 * original; Lora/onigiri somem da tela e voltam
                 * ao subir de novo. */
                if (sprLora) SPR_setVisibility(sprLora, HIDDEN);
                if (sprGoal) SPR_setVisibility(sprGoal, HIDDEN);
                sobeEscada = 191;
                escadaCaindo = 0;
                batalhaFase = 14;
                batalhaTimer = 0;
                break;
            }
            if (loraFase == 3)
            {
                /* Original entity0x51: so aciona com Alex andando
                 * e sem scroll vertical. Aqui: controle livre no
                 * topo e Lora continua pedra ate os pes sairem
                 * totalmente da escada (visivel x+8 >= 32). */
                batalhaAlexArenaUpdate(botoes, botoes_novos);
                if (alexBatNoChao && batalhaAlexX >= 24)
                {
                    alexBatVX = 0;
                    batalhaAlexEsq = 0;
                    batalhaAlexAndando(0, 0);
                    if (sprLora) SPR_setAnimAndFrame(sprLora, 0, 1); /* normal antes de falar */
                    if (idiomaJapones) batalhaTexto(JP_LORA[0], JP_LORA[1], JP_LORA[2], JP_LORA[3]);
                    else if (idiomaBrasileiro) batalhaTexto(BR_LORA[0], BR_LORA[1], BR_LORA[2], BR_LORA[3]);
                    else if (idiomaEspanol) batalhaTexto(ES_LORA[0], ES_LORA[1], ES_LORA[2], ES_LORA[3]);
                    else if (idiomaFrances) batalhaTexto(FR_LORA[0], FR_LORA[1], FR_LORA[2], FR_LORA[3]);
                    else if (idiomaItaliano) batalhaTexto(IT_LORA[0], IT_LORA[1], IT_LORA[2], IT_LORA[3]);
                    else if (idiomaDeutsch) batalhaTexto(DE_LORA[0], DE_LORA[1], DE_LORA[2], DE_LORA[3]);
                    else batalhaTexto5("THANK YOU, ALEX. MOTHER IS SAFE",
                                  "TOO. PLEASE USE THE CROWN'S",
                                  "POWER TO SAVE THE PEOPLE OF",
                                  "RADAXIAN.", NULL);
                    loraFase = 1;
                    batalhaTimer = 0;
                }
            }
            else if (loraFase == 0)
            {
                batalhaAlexAndando(0, 0);
                if (batalhaTimer >= 60)
                {
                    /* Janken derrotado: a pedra volta a ser a
                     * Lora ANTES de falar (video/original $51:
                     * descritor normal apos a libertacao). */
                    if (sprLora) SPR_setAnimAndFrame(sprLora, 0, 1); /* normal */
                    if (idiomaJapones) batalhaTexto(JP_LORA[0], JP_LORA[1], JP_LORA[2], JP_LORA[3]);
                    else if (idiomaBrasileiro) batalhaTexto(BR_LORA[0], BR_LORA[1], BR_LORA[2], BR_LORA[3]);
                    else if (idiomaEspanol) batalhaTexto(ES_LORA[0], ES_LORA[1], ES_LORA[2], ES_LORA[3]);
                    else if (idiomaFrances) batalhaTexto(FR_LORA[0], FR_LORA[1], FR_LORA[2], FR_LORA[3]);
                    else if (idiomaItaliano) batalhaTexto(IT_LORA[0], IT_LORA[1], IT_LORA[2], IT_LORA[3]);
                    else if (idiomaDeutsch) batalhaTexto(DE_LORA[0], DE_LORA[1], DE_LORA[2], DE_LORA[3]);
                    else batalhaTexto5("THANK YOU, ALEX. MOTHER IS SAFE",
                                  "TOO. PLEASE USE THE CROWN'S",
                                  "POWER TO SAVE THE PEOPLE OF",
                                  "RADAXIAN.", NULL);
                    loraFase = 1;
                    batalhaTimer = 0;
                }
            }
            else if (loraFase == 1)
            {
                /* Boca mexendo com o quadro aberto: quadros 1/2
                 * do characterSpriteDescriptor original
                 * ($72-$77 / $72,$73,$78,$79,$76,$77), a cada
                 * 16 frames, igual a boca do Egle. */
                if (sprLora)
                    SPR_setAnimAndFrame(sprLora, 0,
                                        1 + ((batalhaTimer >> 4) & 1));
                if (batalhaTimer > 30 && (botoes_novos & (BUTTON_B | BUTTON_START)))
                {
                    VDP_clearPlane(BG_B, TRUE);
                    levelDrawWindow(camX >> 3, camY >> 3, 0);
                    if (sprLora) SPR_setAnimAndFrame(sprLora, 0, 1); /* continua normal */
                    batalhaGoalShow(128, 128);
                    score += 1000;
                    loraFase = 2;
                    batalhaTimer = 0;
                }
            }
            else
            {
                batalhaAlexArenaUpdate(botoes, botoes_novos);
                if (batalhaAlexX + 24 >= 128 && batalhaAlexX + 8 < 160 &&
                    alexBatY < 160 && alexBatY + 28 > 128)
                {
                    batalhaSpritesRelease();
                    VDP_clearPlane(BG_B, TRUE);
                    timer_fim = 30;
                    estado = ESTADO_FIM_FASE; /* transicao p/ Cragg Lake */
                }
            }
            break;

        case 10:
            /* Morte: petrificado vira fantasma subindo; perde
             * vida e volta ao checkpoint da arena. */
            if (batalhaAlexMorteUpdate(batalhaTimer, alexPetrificado))
            {
                batalhaSpritesRelease();
                VDP_clearPlane(BG_B, TRUE);
                if (jog.vidas > 0) jog.vidas--;
                if (jog.vidas == 0) showGameOver();
                else { estado = ESTADO_JOGANDO; respawnLevel(); } /* original lifeLost: checkpoint da tela do chefe, nao inicio da fase */
            }
            break;

        case 7:
            if (batalhaTimer == 90)
            {
                alexPetrificado = 1;
                batalhaAlexImg(4); /* estatua original _DATA_90D1_ */
                XGM2_playPCM(sfx_batalha_perdida, sizeof(sfx_batalha_perdida), SOUND_PCM_CH3);
            }
            if (batalhaTimer > 90 && batalhaAlexMorteUpdate(batalhaTimer - 90, 1))
            {
                batalhaSpritesRelease();
                VDP_clearPlane(BG_B, TRUE);
                if (jog.vidas > 0) jog.vidas--;
                if (jog.vidas == 0) showGameOver();
                else { estado = ESTADO_JOGANDO; respawnLevel(); } /* original lifeLost: checkpoint da tela do chefe, nao inicio da fase */
            }
            break;
    }
}
