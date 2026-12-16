#include "battle.h"
#include "screens.h"
#include "resources.h"
#include "level.h"
#include "enemies.h"

static Sprite *sprMao = NULL;
static u8 batalhaFase = 0;
static u16 batalhaTimer = 0;
static u8 escolhaAlex = 0;
static u8 escolhaBoss = 0;
static u8 idxThrows = 0;
static u8 vitoriasAlex = 0;
static u8 vitoriasBoss = 0;

static const u8 goosekaThrows[32] = {
    0,1,2,0,0,1,0,2,2,0,2,1,0,1,0,2,
    2,0,2,1,0,0,1,0,1,2,1,2,0,1,0,0
};

static void batalhaBossImg(const Image *img)
{
    u16 vx = (u16)(((camX >> 3) + 27) & 63);
    VDP_drawImageEx(BG_A, img, TILE_ATTR_FULL(PAL2, TRUE, FALSE, FALSE, TILE_USER_INDEX + 512), vx, 20, FALSE, TRUE);
}

static void batalhaAlexIdleImg(void)
{
    u16 vx = (u16)(((camX >> 3) + 8) & 63);
    VDP_drawImageEx(BG_A, &img_alex_idle, TILE_ATTR_FULL(PAL1, TRUE, FALSE, FALSE, TILE_USER_INDEX + 800), vx, 21, FALSE, TRUE);
}

static void batalhaPlacar(void)
{
    VDP_setTextPalette(PAL3);
    VDP_drawTextBG(BG_B, "ALEX", 8, 3);
    VDP_drawTextBG(BG_B, "HEAD", 27, 3);
    VDP_drawTextBG(BG_B, (vitoriasAlex == 0) ? "o o" : ((vitoriasAlex == 1) ? "* o" : "* *"), 8, 4);
    VDP_drawTextBG(BG_B, (vitoriasBoss == 0) ? "o o" : ((vitoriasBoss == 1) ? "* o" : "* *"), 27, 4);
}

static void batalhaBalao(void)
{
    static const SpriteDefinition *maos[3] = { &spr_mao0, &spr_mao1, &spr_mao2 };
    VDP_drawImageEx(BG_B, &img_nuvem, TILE_ATTR_FULL(PAL2, TRUE, FALSE, FALSE, TILE_USER_INDEX + 860), 8, 9, FALSE, TRUE);
    batalhaPlacar();
    if (sprMao) SPR_releaseSprite(sprMao);
    sprMao = SPR_addSprite(maos[escolhaAlex], 72, 72, TILE_ATTR(PAL2, 0, 0, 0));
}

static void batalhaTexto(const char *l1, const char *l2, const char *l3, const char *l4)
{
    static const u16 zeros[40] = { 0 };
    u8 r;
    VDP_setTextPalette(PAL3);
    for (r = 24; r < 28; r++)
        VDP_setTileMapDataRect(BG_B, zeros, 0, r, 40, 1, 40, DMA);

    batalhaBossImg(&img_gooseka_danca0);
    batalhaAlexIdleImg();
    if (batalhaFase >= 2) batalhaBalao();
    else batalhaPlacar();

    if (l1) VDP_drawTextBG(BG_B, l1, 4, 24);
    if (l2) VDP_drawTextBG(BG_B, l2, 4, 25);
    if (l3) VDP_drawTextBG(BG_B, l3, 4, 26);
    if (l4) VDP_drawTextBG(BG_B, l4, 4, 27);
    if (l1) XGM2_playPCM(sfx_texto, sizeof(sfx_texto), SOUND_PCM_CH2);
}

void showBatalha(void)
{
    batalhaFase = 0;
    batalhaTimer = 0;
    escolhaAlex = 0;
    idxThrows = 0;
    vitoriasAlex = 0;
    vitoriasBoss = 0;
    inimigosRelease();

    VDP_clearPlane(BG_B, TRUE);
    VDP_setHorizontalScroll(BG_B, 0);
    VDP_setVerticalScroll(BG_B, 0);

    jog.vel_x = 0;
    jog.vel_y = 0;
    camX = 4352;
    camY = 0;
    levelDrawWindow(camX >> 3, camY >> 3, 0);
    VDP_setHorizontalScroll(BG_A, -camX);
    VDP_setVerticalScroll(BG_A, 0);

    jog.x = ((pos_t)(camX + 72)) << 8;
    jog.y = ((pos_t)136) << 8;
    jog.olhando_esquerda = 0;
    if (sprAlex) SPR_setVisibility(sprAlex, HIDDEN);
    if (sprAlexSoco) SPR_setVisibility(sprAlexSoco, HIDDEN);

    batalhaAlexIdleImg();
    batalhaBossImg(&img_gooseka_danca0);
    batalhaTexto("I'M \"STONE HEAD,\" THE THIRD",
                 "HENCHMAN OF THE KING. I'LL LET",
                 "YOU PASS IF YOU WIN THREE",
                 "\"JANKEN\" MATCHES.");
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

    switch (batalhaFase)
    {
        case 0:
            if (botoes_novos & (BUTTON_B | BUTTON_START))
            {
                batalhaFase = 1;
                batalhaTexto("YOU MUST CHOOSE EITHER THE",
                             "\"PAPER,\" \"SCISSORS,\" OR \"STONE\"",
                             "BEFORE THE MUSIC STOPS.",
                             NULL);
            }
            break;

        case 1:
            if (botoes_novos & (BUTTON_B | BUTTON_START))
            {
                batalhaFase = 2;
                batalhaTimer = 0;
                batalhaTexto(NULL, NULL, NULL, NULL);
                batalhaBalao();
                tocarMusica(7);
            }
            break;

        case 2:
            batalhaEscolhaUpdate(botoes_novos);
            if ((batalhaTimer % 70) == 0) idxThrows = (idxThrows + 1) & 31;
            escolhaBoss = goosekaThrows[idxThrows];
            if ((batalhaTimer & 15) == 0)
                batalhaBossImg(((batalhaTimer >> 4) & 1) ? &img_gooseka_danca1 : &img_gooseka_danca0);
            if (batalhaTimer >= 300)
            {
                batalhaFase = 3;
                batalhaTimer = 0;
                XGM2_playPCM(sfx_janken_conta, sizeof(sfx_janken_conta), SOUND_PCM_CH2);
            }
            break;

        case 3:
            batalhaEscolhaUpdate(botoes_novos);
            if ((batalhaTimer % 70) == 0) idxThrows = (idxThrows + 1) & 31;
            escolhaBoss = goosekaThrows[idxThrows];
            if ((batalhaTimer & 15) == 0)
                batalhaBossImg(((batalhaTimer >> 4) & 1) ? &img_gooseka_conta1 : &img_gooseka_conta0);
            if (batalhaTimer >= 84)
            {
                static const Image *bossThrow[3] = { &img_gooseka_throw0, &img_gooseka_throw1, &img_gooseka_throw2 };
                static const Image *alexThrow[3] = { &img_alex_throw0, &img_alex_throw1, &img_alex_throw2 };
                batalhaFase = 4;
                batalhaTimer = 0;
                XGM2_playPCM(sfx_janken_joga, sizeof(sfx_janken_joga), SOUND_PCM_CH2);
                batalhaBossImg(bossThrow[escolhaBoss]);
                VDP_drawImageEx(BG_B, alexThrow[escolhaAlex], TILE_ATTR_FULL(PAL1, TRUE, FALSE, FALSE, TILE_USER_INDEX + 640), 8, 21, FALSE, TRUE);
                if (sprAlex) SPR_setVisibility(sprAlex, HIDDEN);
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
                batalhaPlacar();

                if (r == 0) batalhaTexto("IT'S A DRAW.", NULL, NULL, NULL);
                else if (r == 1) batalhaTexto("DARN IT. I LOSE.", NULL, NULL, NULL);
                else batalhaTexto("I WIN. YOU GOT IT.", NULL, NULL, NULL);
                batalhaFase = 5;
            }
            break;

        case 5:
            if (botoes_novos & (BUTTON_B | BUTTON_START))
            {
                VDP_clearPlane(BG_B, TRUE);
                if (sprMao) { SPR_releaseSprite(sprMao); sprMao = NULL; }
                if (sprAlex) SPR_setVisibility(sprAlex, VISIBLE);

                if (vitoriasAlex >= 2)
                {
                    score += 1000;
                    batalhaTexto("YOU SURE LUCKED OUT.", NULL, NULL, NULL);
                    batalhaFase = 6;
                }
                else if (vitoriasBoss >= 2)
                {
                    batalhaTexto("YOU BETTER ACCEPT", "THE INEVITABLE!", NULL, NULL);
                    batalhaFase = 7;
                }
                else
                {
                    batalhaBossImg(&img_gooseka_danca0);
                    batalhaTexto(NULL, NULL, NULL, NULL);
                    batalhaBalao();
                    batalhaFase = 2;
                    batalhaTimer = 0;
                    tocarMusica(7);
                }
            }
            break;

        case 6:
            if (botoes_novos & (BUTTON_B | BUTTON_START))
            {
                timer_fim = 30;
                estado = ESTADO_FIM_FASE;
            }
            break;

        case 7:
            if (botoes_novos & (BUTTON_B | BUTTON_START))
            {
                XGM2_playPCM(sfx_batalha_perdida, sizeof(sfx_batalha_perdida), SOUND_PCM_CH3);
                if (jog.vidas > 0) jog.vidas--;
                if (jog.vidas == 0) showGameOver();
                else showTransicao(2, 0);
            }
            break;
    }
}
