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
static u8 batalhaResultados[16];
static u8 batalhaN = 0;

static const u8 goosekaThrows[32] = {
    0,1,2,0,0,1,0,2,2,0,2,1,0,1,0,2,
    2,0,2,1,0,0,1,0,1,2,1,2,0,1,0,0
};

static void batalhaBossImg(const Image *img)
{
    u16 vx = (u16)(((camX >> 3) + 27) & 63);
    VDP_drawImageEx(BG_A, img, TILE_ATTR_FULL(PAL2, TRUE, FALSE, FALSE, TILE_USER_INDEX + 512), vx, 22, FALSE, TRUE);
}

static void batalhaAlexIdleImg(void)
{
    u16 vx = (u16)(((camX >> 3) + 8) & 63);
    VDP_drawImageEx(BG_A, &img_alex_idle, TILE_ATTR_FULL(PAL1, TRUE, FALSE, FALSE, TILE_USER_INDEX + 800), vx, 23, FALSE, TRUE);
}

static void batalhaBalao(void)
{
    static const SpriteDefinition *maos[3] = { &spr_mao0, &spr_mao1, &spr_mao2 };
    VDP_drawImageEx(BG_B, &img_nuvem, TILE_ATTR_FULL(PAL2, TRUE, FALSE, FALSE, TILE_USER_INDEX + 860), 8, 10, FALSE, TRUE);
    VDP_setTextPalette(PAL3);
    VDP_drawText("ALEX", 8, 4);
    if (sprMao) SPR_releaseSprite(sprMao);
    sprMao = SPR_addSprite(maos[escolhaAlex], 72, 80, TILE_ATTR(PAL2, 0, 0, 0));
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

    if (l1) VDP_drawText(l1, 2, 24);
    if (l2) VDP_drawText(l2, 2, 25);
    if (l3) VDP_drawText(l3, 2, 26);
    if (l4) VDP_drawText(l4, 2, 27);
    XGM2_playPCM(sfx_texto, sizeof(sfx_texto), SOUND_PCM_CH2);
}

void showBatalha(void)
{
    batalhaFase = 0;
    batalhaTimer = 0;
    escolhaAlex = 0;
    idxThrows = 0;
    batalhaN = 0;
    inimigosRelease();

    VDP_clearPlane(BG_B, TRUE);
    VDP_setHorizontalScroll(BG_B, 0);
    VDP_setVerticalScroll(BG_B, 0);

    jog.vel_x = 0;
    jog.vel_y = 0;
    camX = 4352;
    levelDrawWindow(camX >> 3, camY >> 3, 0);
    VDP_setHorizontalScroll(BG_A, -camX);
    VDP_setVerticalScroll(BG_A, 40);

    jog.x = ((pos_t)(camX + 72)) << 8;
    jog.y = ((pos_t)140) << 8;
    jog.olhando_esquerda = 0;
    if (sprAlex) SPR_setVisibility(sprAlex, HIDDEN);

    batalhaAlexIdleImg();
    batalhaBossImg(&img_gooseka_danca0);
    batalhaTexto("I'M \"STONE HEAD,\" THE THIRD",
                 "HENCHMAN OF THE KING. I'LL LET",
                 "YOU PASS IF YOU WIN THREE",
                 "\"JANKEN\" MATCHES.  (B)");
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
                             "CIMA/BAIXO ESCOLHE.  (B)");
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
            if (batalhaTimer >= 480)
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
                VDP_drawImageEx(BG_B, alexThrow[escolhaAlex], TILE_ATTR_FULL(PAL1, TRUE, FALSE, FALSE, TILE_USER_INDEX + 640), 8, 23, FALSE, TRUE);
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

                if (r != 0 && batalhaN < 16) batalhaResultados[batalhaN++] = r;
                if (r == 0) batalhaTexto("IT'S A DRAW.", NULL, NULL, "(B)");
                else if (r == 1) batalhaTexto("DARN IT. I LOSE.", NULL, NULL, "(B)");
                else batalhaTexto("I WIN. YOU GOT IT.", NULL, NULL, "(B)");
                batalhaFase = 5;
            }
            break;

        case 5:
            if (botoes_novos & (BUTTON_B | BUTTON_START))
            {
                u8 ultimo = batalhaN ? batalhaResultados[batalhaN - 1] : 0;
                u8 penultimo = (batalhaN >= 2) ? batalhaResultados[batalhaN - 2] : 0;
                u8 fim = 0;
                if (ultimo != 0 && (ultimo == penultimo || batalhaN >= 3)) fim = ultimo;

                VDP_clearPlane(BG_B, TRUE);
                if (sprMao) { SPR_releaseSprite(sprMao); sprMao = NULL; }
                if (sprAlex) SPR_setVisibility(sprAlex, VISIBLE);

                if (fim == 1)
                {
                    score += 1000;
                    batalhaTexto("YOU SURE LUCKED OUT.", NULL, NULL, "(B)");
                    batalhaFase = 6;
                }
                else if (fim == 2)
                {
                    batalhaTexto("YOU BETTER ACCEPT", "THE INEVITABLE!", NULL, "(B)");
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
