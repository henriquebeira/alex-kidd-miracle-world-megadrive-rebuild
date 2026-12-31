#include "hud_map.h"
#include "screens.h"
#include "resources.h"
#include "sprites_data.h"
#include "level.h"
#include "enemies.h"

#define MAPA_SETA_X (0x4D + 32 - 4)
#define MAPA_SETA_Y (0x74 - 0x18 + 16 - 4)
#define MAPA_SACO_X (8 + 32 - 8)
#define MAPA_SACO_Y (152 + 16 - 8)
#define MAPA_VIDAS_X (8 + 32)
#define MAPA_VIDAS_Y (168 + 16)
/* Original: copyPauseItemsToNametable percorre os itens com b=10..1 e
 * indexa pauseItemsDrawEntries invertido, entao o medalhao do sol (ultimo
 * item) usa a 1a entry (magicCapsuleAPauseDrawEntry -> _RAM_CCD4_ na
 * nametable, col 10, linha 19) = SMS (80,152), ao lado do dinheiro;
 * sempre desenhado no original (copyPauseItemsToNametable forca o
 * bit). Igual ao original: colocar as pedras do Sol/Lua na porta
 * do Cragg nao remove nenhuma do inventario (m320; a remocao do
 * Sol da m318 foi revertida a pedido do Henrique). */
#define MAPA_SUNSTONE_X (80 + 32)
#define MAPA_SUNSTONE_Y (152 + 16)
/* Lua (m445): entry invertida teleportPowder, SMS x96,y152 */
#define MAPA_MOONSTONE_X (96 + 32)
#define MAPA_MOONSTONE_Y (152 + 16)
#define MAPA_BRACELETE_X (112 + 32)
#define MAPA_BRACELETE_Y (152 + 16)
#define MAPA_PO_X (176 + 32)
#define MAPA_PO_Y (152 + 16)
#define MAPA_CAPSULA_X (208 + 32) /* original: _RAM_CCF4_, col 26 */
#define MAPA_TELEPATIA_X (128 + 32) /* original: _RAM_CCE0_, col 16 */
#define MAPA_TELEPATIA_Y (152 + 16)
#define MAPA_BASTAO_X (192 + 32) /* original: bengala cai na entry da carta _RAM_CCF0_ */
#define MAPA_CARTA_X (144 + 32) /* original: carta cai na entry da bengala _RAM_CCE4_ */
#define MAPA_CARTA_Y (152 + 16)
#define MAPA_PLACA_X (160 + 32) /* original: placa cai na entry da capsula B _RAM_CCE8_ */
#define MAPA_PLACA_Y (152 + 16)
#define MAPA_BASTAO_Y (152 + 16)
#define MAPA_CAPSULA_Y (152 + 16)
#define MAPA_CAPSULA_B_X (224 + 32) /* original: capsula B cai na entry da hirotta _RAM_CCF8_ */
#define MAPA_CAPSULA_B_Y (152 + 16)
#define MAPA_SETA_ITEM_X0 (0x74 + 32 - 4)
#define MAPA_SETA_ITEM_Y0 (0x8E + 16 - 4)
#define MAPA_SETA_ITEM_X_MIN (0x70 + 32 - 4)
#define MAPA_SETA_ITEM_X_MAX (0xE8 + 32 - 4)
/* m460: sem limite Y -- no original a seta so anda pros lados.
 * updateItemSelectArrow (akmw map.asm) chama
 * pauseStateOnUpOrDownPressed p/ cima/baixo, mas a rotina e so
 * "ret" (o _LABEL_24B7_ vertical, $88..$9C, e codigo morto nao
 * chamado); quem move e _LABEL_24CF_ (esquerda/direita, $0200,
 * x $70..$E8). O port tinha implementado o codigo morto. */
#define MAPA_SETA_ITEM_VEL 2
#define MAX_DIGITOS_MAPA 14

static Sprite *sprSeta = NULL;
static Sprite *sprCasteloMapa = NULL;
static Sprite *sprSacoIcone = NULL;
static Sprite *sprCabeca = NULL;
static Sprite *sprScoreTxt = NULL;
static Sprite *sprDigitos[MAX_DIGITOS_MAPA];
static u16 nDigitosMapa = 0;

static Sprite *sprIconeSunstone = NULL;
static Sprite *sprIconeMoonstone = NULL;
static Sprite *sprIconeBracelete = NULL;
static Sprite *sprIconePo = NULL;
static Sprite *sprIconeCapsula = NULL;
static Sprite *sprIconeCapsulaB = NULL;
static Sprite *sprIconeTelepatia = NULL;
static Sprite *sprIconeBastao = NULL;
static Sprite *sprIconeCarta = NULL;
static Sprite *sprIconePlaca = NULL;
static u8 placaCloseup = 0;
static u8 capsulaPendente = 0;
static u8 capsulaBPendente = 0; /* lancar $90 + loop $AB ao sair do mapa */
static Sprite *sprSetaItem = NULL;
static s16 setaItemX = MAPA_SETA_ITEM_X0;
static s16 setaItemY = MAPA_SETA_ITEM_Y0;
static u16 timer_mapa = 0;

void hudResetCache(void)
{
    hudScore = 0xFFFF;
    hudLives = 0xFF;
    hudDinheiro = 0xFFFFFFFF;
}

static void mapaNumero(u32 v, s16 rightX, s16 y)
{
    char dig[8];
    s16 i, n;
    numPad(v, 6, dig);
    n = 6;
    while (n > 1 && dig[6 - n] == ' ') n--;
    for (i = 0; i < n; i++)
    {
        Sprite *s;
        if (nDigitosMapa >= MAX_DIGITOS_MAPA) return;
        s = SPR_addSprite(&spr_digitos, rightX - (n - i) * 8, y, TILE_ATTR(PAL2, 0, 0, 0));
        if (s) SPR_setAnimAndFrame(s, 0, dig[6 - n + i] - '0');
        sprDigitos[nDigitosMapa++] = s;
    }
}

void showMap(void)
{
    u16 i;

    if (sprAlex) SPR_setVisibility(sprAlex, HIDDEN);
    if (sprAlexSoco) SPR_setVisibility(sprAlexSoco, HIDDEN);
    if (sprPeti) SPR_setVisibility(sprPeti, HIDDEN);
    if (sprBarreira) SPR_setVisibility(sprBarreira, HIDDEN);
    if (sprGoal) SPR_setVisibility(sprGoal, HIDDEN);
    inimigosSetVisible(HIDDEN);
    gameplaySpritesEspeciaisVisible(HIDDEN); /* velho do Peticopter nao fica no mapa */

    VDP_clearPlane(BG_A, TRUE);
    VDP_clearPlane(BG_B, TRUE);
    VDP_setHorizontalScroll(BG_A, 0);
    VDP_setVerticalScroll(BG_A, 0);
    PAL_setPalette(PAL0, img_mapa.palette->data, DMA);
    /* Fundo do mapa preto, como no original. Sem isto, o indice
     * de fundo herdado da fase (10 no subterraneo do Cragg)
     * cai numa cor clara da paleta do mapa (ciano). */
    VDP_setBackgroundColor(0);
    VDP_drawImageEx(BG_A, &img_mapa, TILE_ATTR_FULL(PAL0, FALSE, FALSE, FALSE, TILE_USER_INDEX), 0, 0, FALSE, TRUE);

    if (sprSeta) SPR_releaseSprite(sprSeta);
    sprSeta = SPR_addSprite(&spr_seta,
                            (lvl_atual == 17) ? (0xB4 + 32 - 4) : (lvl_atual == 16) ? (0xA4 + 32 - 4) : (lvl_atual == 15) ? (0x90 + 32 - 4) : (lvl_atual == 14) ? (0x70 + 32 - 4) : (lvl_atual == 13) ? (0xB8 + 32 - 4) : (lvl_atual == 12) ? (0xC0 + 32 - 4) : (lvl_atual == 11) ? (0xAD + 32 - 4) : (lvl_atual == 10) ? (0x9B + 32 - 4) : (lvl_atual == 9) ? (0x8D + 32 - 4) : (lvl_atual == 8) ? (0x7D + 32 - 4) : (lvl_atual == 7) ? (0x68 + 32 - 4) : (lvl_atual == 6) ? (0x70 + 32 - 4) : (lvl_atual == 5) ? (0x62 + 32 - 4) : (lvl_atual == 4) ? (0x5A + 32 - 4) : (lvl_atual == 3) ? (0x53 + 32 - 4) : (lvl_atual == 2) ? (0x44 + 32 - 4) : MAPA_SETA_X,
                            (lvl_atual == 17) ? (0x70 - 0x18 + 16 - 4) : (lvl_atual == 16) ? (0x44 - 0x18 + 16 - 4) : (lvl_atual == 15) ? (0x6E - 0x18 + 16 - 4) : (lvl_atual == 14) ? (0x80 - 0x18 + 16 - 4) : (lvl_atual == 13) ? (0x45 - 0x18 + 16 - 4) : (lvl_atual == 12) ? (0x30 - 0x18 + 16 - 4) : (lvl_atual == 11) ? (0x2A - 0x18 + 16 - 4) : (lvl_atual == 10) ? (0x32 - 0x18 + 16 - 4) : (lvl_atual == 9) ? (0x25 - 0x18 + 16 - 4) : (lvl_atual == 8) ? (0x2A - 0x18 + 16 - 4) : (lvl_atual == 7) ? (0x30 - 0x18 + 16 - 4) : (lvl_atual == 6) ? (0x45 - 0x18 + 16 - 4) : (lvl_atual == 5) ? (0x4E - 0x18 + 16 - 4) : (lvl_atual == 4) ? (0x4E - 0x18 + 16 - 4) : (lvl_atual == 3) ? (0x5C - 0x18 + 16 - 4) : (lvl_atual == 2) ? (0x64 - 0x18 + 16 - 4) : MAPA_SETA_Y,
                            TILE_ATTR(PAL2, 0, 0, 0));

    /* Castelo vermelho do Janken (entidade $58): original spawna no
     * mapa de pausa so com v_level >= $10 (fase 16+) em ($98,$38),
     * com o pergaminho 24px acima do da transicao; aqui o pergaminho
     * fica na mesma posicao, entao mesma posicao MD da transicao. */
    if (sprCasteloMapa) { SPR_releaseSprite(sprCasteloMapa); sprCasteloMapa = NULL; }
    if (lvl_atual >= 16)
        sprCasteloMapa = SPR_addSprite(&spr_castelo_mapa, 0x98 + 32, 0x50 - 8,
                                       TILE_ATTR(PAL2, 0, 0, 0));

    if (sprSacoIcone) SPR_releaseSprite(sprSacoIcone);
    sprSacoIcone = SPR_addSprite(&spr_enemies, MAPA_SACO_X, MAPA_SACO_Y, TILE_ATTR(PAL2, 0, 0, 0));
    if (sprSacoIcone)
        SPR_setAnimAndFrame(sprSacoIcone, ENEMY_MONEYBAG_BIG >> 2, ENEMY_MONEYBAG_BIG & 3);

    if (sprCabeca) SPR_releaseSprite(sprCabeca);
    sprCabeca = SPR_addSprite(&spr_cabeca, MAPA_VIDAS_X, MAPA_VIDAS_Y, TILE_ATTR(PAL2, 0, 0, 0));

    if (sprScoreTxt) SPR_releaseSprite(sprScoreTxt);
    sprScoreTxt = SPR_addSprite(&spr_score, 80 + 32, 176 + 16, TILE_ATTR(PAL2, 0, 0, 0));

    for (i = 0; i < nDigitosMapa; i++)
        if (sprDigitos[i]) { SPR_releaseSprite(sprDigitos[i]); sprDigitos[i] = NULL; }
    nDigitosMapa = 0;
    mapaNumero(jog.dinheiro, 80 + 32, 160 + 16);
    mapaNumero(jog.vidas, 48 + 32, 176 + 16);
    mapaNumero(score, 168 + 32, 176 + 16);

    if (sprIconeSunstone) { SPR_releaseSprite(sprIconeSunstone); sprIconeSunstone = NULL; }
    if (sprIconeMoonstone) { SPR_releaseSprite(sprIconeMoonstone); sprIconeMoonstone = NULL; }
    if (sprIconeBracelete) { SPR_releaseSprite(sprIconeBracelete); sprIconeBracelete = NULL; }
    if (sprIconePo) { SPR_releaseSprite(sprIconePo); sprIconePo = NULL; }
    if (sprIconeCapsula) { SPR_releaseSprite(sprIconeCapsula); sprIconeCapsula = NULL; }
    if (sprIconeCapsulaB) { SPR_releaseSprite(sprIconeCapsulaB); sprIconeCapsulaB = NULL; }
    if (sprIconeTelepatia) { SPR_releaseSprite(sprIconeTelepatia); sprIconeTelepatia = NULL; }
    if (sprIconeBastao) { SPR_releaseSprite(sprIconeBastao); sprIconeBastao = NULL; }
    if (sprIconeCarta) { SPR_releaseSprite(sprIconeCarta); sprIconeCarta = NULL; }
    if (sprIconePlaca) { SPR_releaseSprite(sprIconePlaca); sprIconePlaca = NULL; }
    if (sprSetaItem) { SPR_releaseSprite(sprSetaItem); sprSetaItem = NULL; }

    sprIconeSunstone = SPR_addSprite(&spr_icone_sunstone, MAPA_SUNSTONE_X, MAPA_SUNSTONE_Y, TILE_ATTR(PAL0, 0, 0, 0));
    if (jog.tem_lua)
        sprIconeMoonstone = SPR_addSprite(&spr_icone_moonstone, MAPA_MOONSTONE_X, MAPA_MOONSTONE_Y, TILE_ATTR(PAL0, 0, 0, 0));
    /* m446: sem icone de moto no mapa -- nao existe no original
     * (pauseItemsDrawEntries nao tem Sukopako; a moto e veiculo
     * equipado na compra, nao item de inventario). */
    if (jog.tem_bracelete)
        sprIconeBracelete = SPR_addSprite(&spr_icone_bracelete, MAPA_BRACELETE_X, MAPA_BRACELETE_Y, TILE_ATTR(PAL0, 0, 0, 0));
    if (jog.tem_po)
        sprIconePo = SPR_addSprite(&spr_icone_po, MAPA_PO_X, MAPA_PO_Y, TILE_ATTR(PAL0, 0, 0, 0));
    if (jog.tem_capsula)
        sprIconeCapsula = SPR_addSprite(&spr_icone_capsula, MAPA_CAPSULA_X, MAPA_CAPSULA_Y, TILE_ATTR(PAL0, 0, 0, 0));
    if (jog.tem_capsula_b)
        sprIconeCapsulaB = SPR_addSprite(&spr_icone_capsula_b, MAPA_CAPSULA_B_X, MAPA_CAPSULA_B_Y, TILE_ATTR(PAL0, 0, 0, 0));
    if (inimigosTemTelepatia())
        sprIconeTelepatia = SPR_addSprite(&spr_icone_telepatia, MAPA_TELEPATIA_X, MAPA_TELEPATIA_Y, TILE_ATTR(PAL0, 0, 0, 0));
    if (jog.tem_bastao)
        sprIconeBastao = SPR_addSprite(&spr_icone_bastao, MAPA_BASTAO_X, MAPA_BASTAO_Y, TILE_ATTR(PAL0, 0, 0, 0));
    if (jog.tem_carta)
    {
        /* Frame ITEM_LETTER 32x32 c/ pixels em (8,4): compensa
         * p/ a carta cair em (144,152) do SMS. */
        sprIconeCarta = SPR_addSprite(&spr_enemies, MAPA_CARTA_X - 8, MAPA_CARTA_Y - 4, TILE_ATTR(PAL2, 0, 0, 0));
        if (sprIconeCarta)
            SPR_setAnimAndFrame(sprIconeCarta, ITEM_LETTER >> 2, ITEM_LETTER & 3);
    }
    if (jog.tem_placa)
        sprIconePlaca = SPR_addSprite(&spr_icone_placa, MAPA_PLACA_X, MAPA_PLACA_Y, TILE_ATTR(PAL0, 0, 0, 0));
    placaCloseup = 0;
    /* Original: seta de selecao de item sempre no mapa, SMS ($74,$8E). */
    {
        setaItemX = MAPA_SETA_ITEM_X0;
        setaItemY = MAPA_SETA_ITEM_Y0;
        sprSetaItem = SPR_addSprite(&spr_seta, setaItemX, setaItemY, TILE_ATTR(PAL2, 0, 0, 0));
    }

    timer_mapa = 0;
    estado = ESTADO_MAPA;
}

static void exitMap(void)
{
    s16 ctx, cty;
    u16 i;

    if (sprSeta) { SPR_releaseSprite(sprSeta); sprSeta = NULL; }
    if (sprCasteloMapa) { SPR_releaseSprite(sprCasteloMapa); sprCasteloMapa = NULL; }
    if (sprSacoIcone) { SPR_releaseSprite(sprSacoIcone); sprSacoIcone = NULL; }
    if (sprCabeca) { SPR_releaseSprite(sprCabeca); sprCabeca = NULL; }
    if (sprScoreTxt) { SPR_releaseSprite(sprScoreTxt); sprScoreTxt = NULL; }
    for (i = 0; i < nDigitosMapa; i++)
        if (sprDigitos[i]) SPR_releaseSprite(sprDigitos[i]);
    nDigitosMapa = 0;
    if (sprIconeSunstone) { SPR_releaseSprite(sprIconeSunstone); sprIconeSunstone = NULL; }
    if (sprIconeMoonstone) { SPR_releaseSprite(sprIconeMoonstone); sprIconeMoonstone = NULL; }
    if (sprIconeBracelete) { SPR_releaseSprite(sprIconeBracelete); sprIconeBracelete = NULL; }
    if (sprIconePo) { SPR_releaseSprite(sprIconePo); sprIconePo = NULL; }
    if (sprIconeCapsula) { SPR_releaseSprite(sprIconeCapsula); sprIconeCapsula = NULL; }
    if (sprIconeCapsulaB) { SPR_releaseSprite(sprIconeCapsulaB); sprIconeCapsulaB = NULL; }
    if (sprIconeTelepatia) { SPR_releaseSprite(sprIconeTelepatia); sprIconeTelepatia = NULL; }
    if (sprIconeBastao) { SPR_releaseSprite(sprIconeBastao); sprIconeBastao = NULL; }
    if (sprIconeCarta) { SPR_releaseSprite(sprIconeCarta); sprIconeCarta = NULL; }
    if (sprIconePlaca) { SPR_releaseSprite(sprIconePlaca); sprIconePlaca = NULL; }
    if (sprSetaItem) { SPR_releaseSprite(sprSetaItem); sprSetaItem = NULL; }

    VDP_clearPlane(BG_A, TRUE);
    VDP_clearPlane(BG_B, TRUE);
    carregarTilesNivel();
    /* Restaura o fundo da fase (marrom no subterraneo do Cragg). */
    VDP_setBackgroundColor((lvl_atual == 17 && craggEtapa != 0 && craggEtapa != 5) ? 10 : 0);

    ctx = camX >> 3;
    cty = camY >> 3;
    levelDrawWindow(ctx, cty, goalVisible);
    VDP_setHorizontalScroll(BG_A, -camX);
    VDP_setVerticalScroll(BG_A, camY);

    hudResetCache();
    hudDraw();
    if (sprAlex) SPR_setVisibility(sprAlex, VISIBLE);
    inimigosSetVisible(VISIBLE);
    gameplaySpritesEspeciaisVisible(VISIBLE);
    alexSpriteUpdate();
    goalSpriteUpdate();
    estado = ESTADO_JOGANDO;
    /* Ao sair do mapa o original toca em loop, cortado com
     * SOUND_FX_CUT quando o timer acaba: bengala (actionState 1)
     * $AA SOUND_MAGIC_CAPSULE_A; po de invencibilidade ativo
     * (actionState 2) $AB SOUND_MAGIC_CAPSULE_B. A selecao do
     * item no mapa ja tocou o SOUND_POWERUP $8F, como la. */
    /* Canal 3, como na m342: Henrique confirmou que tocava;
     * a troca p/ canal 4 na m343 fez o loop nao tocar. */
    if (jog.timer_bastao)
        XGM2_playPCMEx(sfx_bengala, sizeof(sfx_bengala),
                       SOUND_PCM_CH3, 15, FALSE, TRUE);
    else if (jog.timer_po_ativo)
        XGM2_playPCMEx(sfx_po_ativo, sizeof(sfx_po_ativo),
                       SOUND_PCM_CH3, 15, FALSE, TRUE);
    if (capsulaPendente)
    {
        capsulaPendente = 0;
        capsulaSpawn(pos_px(jog.x), pos_px(jog.y), jog.olhando_esquerda);
    }
    if (capsulaBPendente)
    {
        capsulaBPendente = 0;
        /* Lancar a Capsula B: $90 (entity $07) e a barreira
         * entra com o loop $AB (entity0x08), cortado no fim
         * do timer em player.c (m445; antes so powerup). */
        XGM2_playPCM(sfx_capsula_lanca, sizeof(sfx_capsula_lanca), SOUND_PCM_CH2);
        XGM2_playPCMEx(sfx_po_ativo, sizeof(sfx_po_ativo),
                       SOUND_PCM_CH3, 15, FALSE, TRUE);
    }
}

static void mapaSpritesVisible(u8 vis)
{
    u16 i;
    Sprite *lista[] = { sprSeta, sprCasteloMapa, sprSacoIcone, sprCabeca, sprScoreTxt,
        sprIconeSunstone, sprIconeMoonstone, sprIconeBracelete, sprIconePo,
        sprIconeCapsula, sprIconeCapsulaB, sprIconeTelepatia,
        sprIconeBastao, sprIconeCarta, sprIconePlaca, sprSetaItem };
    for (i = 0; i < sizeof(lista) / sizeof(lista[0]); i++)
        if (lista[i]) SPR_setVisibility(lista[i], vis);
    for (i = 0; i < nDigitosMapa; i++)
        if (sprDigitos[i]) SPR_setVisibility(sprDigitos[i], vis);
}

/* Original (akmw map.asm): um unico v_alexActionState -- usar um
 * item no inventario sobrescreve o estado e cancela o efeito do
 * anterior (useMagicCapsuleA/B, useCaneOfFlight, useTeleportPowder,
 * usePowerBracelet -> _LABEL_25B4_, que ainda limpa as entidades
 * 2-4: onda do bracelete, minis da Capsula A e barreira da B).
 * A selecao zera v_invincibilityTimer (updateItemSelectArrow).
 * No port os efeitos eram flags separadas e empilhavam (m380:
 * po + bracelete/bengala/capsula ao mesmo tempo); aqui zera tudo
 * antes de ativar o novo. Placa e so close-up: nao cancela. */
static void cancelarItemAtivo(void)
{
    jog.bracelete_ativo = 0;
    jog.timer_capsula_b = 0;
    jog.timer_bastao = 0;
    jog.timer_po_ativo = 0;
    jog.timer_invencivel = 0;
    capsulaPendente = 0;
    capsulaBPendente = 0;
    capsulaCancelar();
    shockwaveRelease();
    XGM2_stopPCM(SOUND_PCM_CH3); /* fim do loop $AA/$AB do item anterior */
    PAL_setColor(16 + 4, 0x000E);  /* roupa vermelha normal */
    PAL_setColor(16 + 14, 0x000E);
}

void mapUpdate(u16 botoes, u16 botoes_novos)
{
    /* Close-up da placa (original _LABEL_25D3_): simbolos do
     * puzzle; START (pause) sai do mapa p/ o jogo, como la. */
    if (placaCloseup)
    {
        if (botoes_novos & BUTTON_START)
        {
            placaCloseup = 0;
            exitMap();
        }
        return;
    }
    timer_mapa++;
    if (sprSeta)
        SPR_setVisibility(sprSeta, ((timer_mapa >> 3) & 1) ? HIDDEN : VISIBLE);

    if (sprSetaItem)
    {
        /* So lados, como o original (m460): cima/baixo nao mexem. */
        if (botoes & BUTTON_LEFT) setaItemX -= MAPA_SETA_ITEM_VEL;
        if (botoes & BUTTON_RIGHT) setaItemX += MAPA_SETA_ITEM_VEL;
        if (setaItemX < MAPA_SETA_ITEM_X_MIN) setaItemX = MAPA_SETA_ITEM_X_MIN;
        if (setaItemX > MAPA_SETA_ITEM_X_MAX) setaItemX = MAPA_SETA_ITEM_X_MAX;
        SPR_setPosition(sprSetaItem, setaItemX, setaItemY);

        if ((botoes_novos & (BUTTON_A | BUTTON_B | BUTTON_C)) && (jog.tem_bracelete || jog.tem_po || jog.tem_capsula || jog.tem_capsula_b || jog.tem_bastao || jog.tem_placa))
        {
            s16 px = setaItemX + 8;
            s16 py = setaItemY + 8;
            if (jog.tem_bracelete && px >= MAPA_BRACELETE_X && px < MAPA_BRACELETE_X + 16 &&
                py >= MAPA_BRACELETE_Y - 12 && py < MAPA_BRACELETE_Y + 28)
            {
                cancelarItemAtivo();
                jog.tem_bracelete = 0;
                jog.bracelete_ativo = 1;
                if (sprIconeBracelete) { SPR_releaseSprite(sprIconeBracelete); sprIconeBracelete = NULL; }
                XGM2_playPCM(sfx_powerup, sizeof(sfx_powerup), SOUND_PCM_CH3);
            }
            else if (jog.tem_capsula && px >= MAPA_CAPSULA_X && px < MAPA_CAPSULA_X + 16 &&
                     py >= MAPA_CAPSULA_Y - 12 && py < MAPA_CAPSULA_Y + 28)
            {
                cancelarItemAtivo();
                jog.tem_capsula = 0;
                capsulaPendente = 1;
                if (sprIconeCapsula) { SPR_releaseSprite(sprIconeCapsula); sprIconeCapsula = NULL; }
                XGM2_playPCM(sfx_powerup, sizeof(sfx_powerup), SOUND_PCM_CH3); /* selecao no mapa */
            }
            else if (jog.tem_capsula_b && px >= MAPA_CAPSULA_B_X && px < MAPA_CAPSULA_B_X + 16 &&
                     py >= MAPA_CAPSULA_B_Y - 12 && py < MAPA_CAPSULA_B_Y + 28)
            {
                /* useMagicCapsuleB: barreira ao redor do Alex. */
                cancelarItemAtivo();
                jog.tem_capsula_b = 0;
                capsulaBPendente = 1;
                jog.timer_capsula_b = 0x04B0; /* entity0x08 stateTimer */
                jog.timer_invencivel = 0x04B0;
                if (sprIconeCapsulaB) { SPR_releaseSprite(sprIconeCapsulaB); sprIconeCapsulaB = NULL; }
                XGM2_playPCM(sfx_powerup, sizeof(sfx_powerup), SOUND_PCM_CH3);
            }
            else if (jog.tem_bastao && px >= MAPA_BASTAO_X && px < MAPA_BASTAO_X + 16 &&
                     py >= MAPA_BASTAO_Y - 12 && py < MAPA_BASTAO_Y + 28)
            {
                /* useCaneOfFlight: actionState 1, invencivel $05FF,
                 * voa com as setas ate o timer acabar. */
                cancelarItemAtivo();
                jog.tem_bastao = 0;
                jog.timer_bastao = 0x05FF;
                jog.timer_invencivel = 0x05FF;
                jog.timer_po_ativo = 0x05FF;
                jog.montado = 0;
                jog.no_chao = 0;
                jog.socando = 0;
                jog.timer_soco = 0;
                if (sprIconeBastao) { SPR_releaseSprite(sprIconeBastao); sprIconeBastao = NULL; }
                XGM2_playPCM(sfx_powerup, sizeof(sfx_powerup), SOUND_PCM_CH3);
            }
            else if (jog.tem_placa && px >= MAPA_PLACA_X && px < MAPA_PLACA_X + 16 &&
                     py >= MAPA_PLACA_Y - 12 && py < MAPA_PLACA_Y + 28)
            {
                placaCloseup = 1;
                mapaSpritesVisible(HIDDEN);
                VDP_clearPlane(BG_A, TRUE);
                VDP_clearPlane(BG_B, TRUE);
                PAL_setPalette(PAL0, img_placa_closeup.palette->data, DMA);
                VDP_drawImageEx(BG_A, &img_placa_closeup,
                                TILE_ATTR_FULL(PAL0, FALSE, FALSE, FALSE, TILE_USER_INDEX),
                                0, 0, FALSE, TRUE);
                XGM2_playPCM(sfx_powerup, sizeof(sfx_powerup), SOUND_PCM_CH3);
                return;
            }
            else if (jog.tem_po && px >= MAPA_PO_X && px < MAPA_PO_X + 16 &&
                     py >= MAPA_PO_Y - 12 && py < MAPA_PO_Y + 28)
            {
                cancelarItemAtivo();
                jog.tem_po = 0;
                jog.timer_invencivel = 0x05FF;
                jog.timer_po_ativo = 0x05FF;
                if (sprIconePo) { SPR_releaseSprite(sprIconePo); sprIconePo = NULL; }
                /* Original: SOUND_POWERUP $8F na selecao. Canal 2
                 * com prioridade maxima p/ nao ser cortado pelo
                 * loop da bengala/morte no canal 3 (Henrique nao
                 * ouvia o efeito ao usar o po). */
                XGM2_playPCMEx(sfx_powerup, sizeof(sfx_powerup),
                               SOUND_PCM_CH2, 15, FALSE, FALSE);
            }
        }
    }

    if (botoes_novos & BUTTON_START)
        exitMap();
}
