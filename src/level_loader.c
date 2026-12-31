#include "screens.h"
#include "level.h"
#include "enemies.h"
#include "palettes.h"
#include "resources.h"

extern const u16 pal_text[16];

/* Onigiri 16x16: sprite exato do original (riceBallSpriteDescriptor,
 * tiles _DATA_1F0A9_ $0D-$0F em (4,0),(2,8),(10,8), deslocado -2 em x
 * p/ caber em 16px). Mesmo sprite em todas as fases, incl. a ilha.
 * Ordem SGDK 2x2: TL, BL, TR, BR. Arroz (1), nori (6). */
static const u32 goalTiles[32] = {
    0x00000000, 0x00000000, 0x00000000, 0x00000110,
    0x00001111, 0x00011111, 0x00111111, 0x00111111,
    0x01666666, 0x01666666, 0x11666666, 0x11666666,
    0x11666666, 0x11666666, 0x01666666, 0x00066666,
    0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x10000000, 0x11000000, 0x11000000,
    0x66100000, 0x66100000, 0x66110000, 0x66110000,
    0x66110000, 0x66110000, 0x66100000, 0x60000000,
};

static u8 corpoLivre(s16 x, s16 y)
{
    return !levelSolidAtPx(x + 1, y + 1) && !levelSolidAtPx(x + 10, y + 1) &&
           !levelSolidAtPx(x + 1, y + 12) && !levelSolidAtPx(x + 10, y + 12) &&
           !levelSolidAtPx(x + 1, y + 22) && !levelSolidAtPx(x + 10, y + 22);
}

/* Checkpoint (temporaryAlexCopy do original): no castelo, que
 * rola p/ os 4 lados em telas de 256x192, o original salva a
 * copia do Alex ao fim de cada transicao de tela e o restaura
 * ao perder uma vida (lifeLost/update.asm, scroll vertical).
 * Sem isso, a busca pelo comeco da tela usava a posicao do
 * FANTASMA ja subido: morrer subindo a 1a escada renascia na
 * tela de cima, em outra parte do castelo (relato do Henrique).
 * Aqui a copia e o ponto de entrada da tela atual; nas outras
 * fases guardamos so a ultima posicao vivo, p/ a busca da tela
 * da morte nao usar o fantasma. */
static s16 cpX, cpY, cpTelaX, cpTelaY;
static s16 vivoX, vivoY;
static u8 cpValido = 0, vivoValido = 0;

static s16 telaDeY(s16 y)
{
    s16 t = 0;
    while (y >= 192) { y -= 192; t++; }
    return t;
}

static void respawnResetCheckpoint(void)
{
    vivoX = pos_px(jog.x); vivoY = pos_px(jog.y);
    vivoValido = 1;
    cpX = vivoX; cpY = vivoY;
    cpTelaX = (s16)(vivoX >> 8);
    cpTelaY = telaDeY(vivoY);
    cpValido = 1;
}

void respawnAtualizar(void)
{
    s16 x, y, telaX, telaY;
    if (jog.estado == ALEX_MORTO) return;
    x = pos_px(jog.x); y = pos_px(jog.y);
    vivoX = x; vivoY = y; vivoValido = 1;
    if ((lvl_atual != 11 && lvl_atual != 16) || jog.montado || jog.voando || jog.barco) return;
    telaX = (s16)(x >> 8);
    telaY = telaDeY(y);
    if (!cpValido)
    {
        cpX = x; cpY = y; cpTelaX = telaX; cpTelaY = telaY;
        cpValido = 1;
        return;
    }
    if (telaX == cpTelaX && telaY == cpTelaY) return;
    /* Entrou em tela nova: checkpoint no ponto de entrada, como
     * a copia salva ao fim da transicao no original. */
    cpX = x; cpY = y;
    if (telaX > cpTelaX) cpX = (s16)((telaX << 8) + 8);
    else if (telaX < cpTelaX) cpX = (s16)((telaX << 8) + 240);
    if (telaY < cpTelaY)
    {
        /* Subindo (escada): fim da transicao e em y=$A8 da tela
         * nova, ja no piso do topo da escada. So usa se estiver
         * livre e com chao/escada embaixo. */
        s16 topoY = (s16)(telaY * 192 + 168);
        if (corpoLivre(cpX, topoY) &&
            (levelSolidAtPx(cpX + 6, topoY + 25) ||
             levelTileAt((cpX + 6) >> 3, (topoY + 12) >> 3) == 63))
            cpY = topoY;
    }
    else if (telaY > cpTelaY) cpY = (s16)(telaY * 192 + 8);
    cpTelaX = telaX; cpTelaY = telaY;
}

void carregarTilesNivel(void)
{
    /* Paletas BG e sprites da fase, na ordem de
     * data/levels/palettePointers.asm do original. */
    {
        static const u16 *const palBg[17] = {
            pal_level1_bg, pal_level2_bg, pal_level3_bg, pal_level4_bg,
            pal_level5_bg, pal_level6_bg, pal_level7_bg, pal_level8_bg,
            pal_level9_bg, pal_level10_bg, pal_level11_bg, pal_level12_bg,
            pal_level13_bg, pal_level14_bg, pal_level15_bg, pal_level16_bg,
            pal_level17_bg
        };
        static const u16 *const palSpr[17] = {
            pal_level1_spr, pal_level2_spr, pal_level3_spr, pal_level4_spr,
            pal_level5_spr, pal_level6_spr, pal_level7_spr, pal_level8_spr,
            pal_level9_spr, pal_level10_spr, pal_level11_spr, pal_level12_spr,
            pal_level13_spr, pal_level14_spr, pal_level15_spr, pal_level16_spr,
            pal_level17_spr
        };
        u8 idx = (lvl_atual >= 1 && lvl_atual <= 17) ? (u8)(lvl_atual - 1) : 0;
        PAL_setPalette(PAL0, palBg[idx], DMA);
        PAL_setPalette(PAL1, palSpr[idx], DMA);
        PAL_setPalette(PAL2, palSpr[idx], DMA);
    }
    /* Fundo dos tiles do vaso do polvo (indice 15 remapeado): azul
     * da agua. O indice 12 fica o lilas original do vaso. */
    if (lvl_atual == 3) PAL_setColor(16 + 15, 0x0EA0);
    /* Fundo dos tiles da ondulacao da superficie (136-137, indice 15
     * remapeado): azul-escuro do ceu, senao a agua do BG_B achata
     * a onda. Nenhum tile PAL0 da fase usa o 15. */
    if (lvl_atual == 3 || lvl_atual == 5 || lvl_atual == 9) PAL_setColor(15, 0x0E00);
    PAL_setPalette(PAL3, pal_text, DMA);
    VDP_loadTileSet((lvl_atual == 17) ? &ts_mt17 : (lvl_atual == 16) ? &ts_mt16 : (lvl_atual == 15) ? &ts_mt15 : (lvl_atual == 14) ? &ts_mt14 : (lvl_atual == 12) ? &ts_mt12 : (lvl_atual == 11) ? &ts_mt11 : (lvl_atual == 10) ? &ts_mt10 : (lvl_atual == 9) ? &ts_mt9 : (lvl_atual == 8) ? &ts_mt8 : (lvl_atual == 7) ? &ts_mt7 : (lvl_atual == 6) ? &ts_mt6 : (lvl_atual == 5) ? &ts_mt5 : (lvl_atual == 4) ? &ts_mt4 : (lvl_atual == 3) ? &ts_mt3 : (lvl_atual == 2 || lvl_atual == 13) ? &ts_mt2 : &ts_mt1, 0, DMA);
    VDP_loadTileData(goalTiles, GOAL_TILE_BASE, 4, DMA);
    /* Lake Fathom: agua no BG_B em xadrez 120-123 igual ao mapa.
     * E ela que aparece atras da cabeca do polvo, cujo fundo e
     * transparente p/ o gomo do tentaculo passar atras dela.
     * O BG_B rola junto com a camera (gameplay.c), entao os pontos
     * brancos ficam parados no mundo, igual ao resto do mar; com
     * scroll fixo eles se mexiam atras do polvo ao descer/subir.
     * Todas as linhas sao agua; o ceu acima da superficie e o tile
     * solido SURFACE_TILE no BG_A (cellFor), que tapa o BG_B. */
    if (lvl_atual == 3)
    {
        static const u32 surfaceTile[8] = {
            0x77777777, 0x77777777, 0x77777777, 0x77777777,
            0x77777777, 0x77777777, 0x77777777, 0x77777777
        };
        u16 bx, by;
        VDP_loadTileData(surfaceTile, SURFACE_TILE, 1, DMA);
        for (by = 0; by < 32; by++)
            for (bx = 0; bx < 64; bx++)
                VDP_setTileMapXY(BG_B, TILE_ATTR_FULL(PAL0, 0, 0, 0,
                    (u8)(120 + (bx & 1) + 2 * (by & 1))), bx, by);
        /* Linhas do BG_A acima da janela (tela 0..15 na superficie):
         * ceu azul-escuro, senao a agua do BG_B aparece no topo.
         * Quem chama redesenha a janela em seguida. */
        VDP_fillTileMapRect(BG_A, TILE_ATTR_FULL(PAL1, 0, 0, 0, SURFACE_TILE),
                            0, 0, 64, 2);
    }
    if (lvl_atual == 5 || lvl_atual == 9)
    {
        /* Ceu azul-escuro no BG_B (aparece atras dos pixels
         * transparentes das bolas/caixas/nuvens) + tile solido
         * p/ as celulas de ceu do BG_A. */
        static const u32 surfaceTile[8] = {
            0x77777777, 0x77777777, 0x77777777, 0x77777777,
            0x77777777, 0x77777777, 0x77777777, 0x77777777
        };
        VDP_loadTileData(surfaceTile, SURFACE_TILE, 1, DMA);
        VDP_fillTileMapRect(BG_B, TILE_ATTR_FULL(PAL1, 0, 0, 0, SURFACE_TILE),
                            0, 0, 64, 32);
        VDP_fillTileMapRect(BG_A, TILE_ATTR_FULL(PAL1, 0, 0, 0, SURFACE_TILE),
                            0, 0, 64, 2);
    }
    VDP_setHorizontalScroll(BG_B, 0);
    VDP_setVerticalScroll(BG_B, 0);
}

void startLevel(u8 fase, u8 novoJogo)
{
    /* Idem showTransicao: nenhum loop de item ($AB po / $AA
     * bengala) atravessa p/ a fase nova -- cobre tambem a
     * entrada direta na area bonus (startLevel sem transicao)
     * e a demo. jogadorInit ja zera os timers. */
    XGM2_stopPCM(SOUND_PCM_CH3);
    u8 vidas_antes = jog.vidas, bracelete_antes = jog.tem_bracelete, po_antes = jog.tem_po, capsula_antes = jog.tem_capsula, capsula_b_antes = jog.tem_capsula_b, bastao_antes = jog.tem_bastao, carta_antes = jog.tem_carta, placa_antes = jog.tem_placa, lua_antes = jog.tem_lua;
    u32 dinheiro_antes = jog.dinheiro;

    if (novoJogo || fase != 4) bonusIlha = 0;
    secretaAtiva = 0;
    levelSet(fase);
    jogadorInit(&jog);
    if (fase == 4 && bonusIlha)
    {
        /* Area bonus (original handleInterruptBonusLevelState):
         * tela 6 da ilha, Alex em ($10,$88) = piramide de caixas. */
        jog.x = ((pos_t)1296) << 8;
        jog.y = ((pos_t)136) << 8;
        lvl_goal_x = 2016; lvl_goal_y = 48; /* onigiri bonus: $44 desc11 x$E0 y$30 (m446; era 2000,88) */
    }
    if (!novoJogo)
    {
        jog.vidas = vidas_antes; jog.dinheiro = dinheiro_antes;
        jog.tem_bracelete = bracelete_antes; jog.tem_po = po_antes; jog.tem_capsula = capsula_antes; jog.tem_capsula_b = capsula_b_antes; jog.tem_bastao = bastao_antes; jog.tem_carta = carta_antes; jog.tem_placa = placa_antes; jog.tem_lua = lua_antes;
    }
    else { score = 0; lojaVendidos = 0; lojaVendidos6 = 0; lojaVendidos8 = 0; lojaVendidos10 = 0; lojaVendidos12 = 0; lojaVendidos15 = 0; inimigosLimparTelepatia(); inimigosResetCarta(); gameplayResetEgle(); }

    /* levelQuestionMarkBoxIndexes do original (m445):
     * 1,2,3,4,5,6,7,8,2,10..17 (fase 9 volta p/ 2; 16/17
     * eram 1). Fase 4 volta p/ 4: o 3 era nosso p/ a ? do
     * bonus dar vida via stage select -- sem pedido do
     * Henrique no historico/comentario, fica o original
     * (1a ? da fase 4 = bracelete). */
    {
        static const u8 indiceCaixaFase[17] = {
            1, 2, 3, 4, 5, 6, 7, 8, 2, 10, 11, 12, 13, 14, 15, 16, 17
        };
        jog.indice_caixa = (fase >= 1 && fase <= 17) ? indiceCaixaFase[fase - 1] : 1;
    }
    /* Fase 5 comeca voando de Peticopter (original: spawnState
     * da fase, Alex ja no veiculo em $20,$70). */
    if (fase == 5 || fase == 13) { jog.voando = 1; jog.tem_peticopter = 1; }
    if (fase == 13) jog.olhando_esquerda = 1; /* Swamp reversa: nasce virado p/ esquerda, sentido da fase */
    if (fase == 9) { jog.barco = 1; jog.vel_x = 0x100; jog.no_chao = 1; } /* spawnState $01: ja no barco */
    respawnResetCheckpoint();
    gameplayResetRei();
    gameplayResetNurari();
    gameplayResetCragg();
    inimigosRelease();
    inimigosInit();
    goalVisible = (fase == 6 || fase == 8) ? 0 : 1; /* 17: gatilho $4C invisivel, sprite escondido na camera */ /* onigiri so apos touro+anciao / urso */
    hudScore = 0xFFFF; hudLives = 0xFF; hudDinheiro = 0xFFFFFFFF;

    VDP_clearPlane(BG_A, TRUE);
    VDP_clearPlane(BG_B, TRUE);
    carregarTilesNivel();

    cameraReset();
    levelDrawWindow(camX >> 3, camY >> 3, goalVisible);
    VDP_setHorizontalScroll(BG_A, -camX);
    VDP_setVerticalScroll(BG_A, camY);
    hudDraw();

    if (sprAlex) SPR_releaseSprite(sprAlex);
    if (sprAlexSoco) SPR_releaseSprite(sprAlexSoco);
    if (sprPeti) SPR_releaseSprite(sprPeti);
    if (sprBarreira) SPR_releaseSprite(sprBarreira);
    if (sprGoal) SPR_releaseSprite(sprGoal);
    sprAlex = SPR_addSprite(&spr_alex, 0, 0, TILE_ATTR(PAL1, 0, 0, 0));
    sprAlexSoco = SPR_addSprite(&spr_alex_nado_soco, 0, 0, TILE_ATTR(PAL1, 0, 0, 0));
    sprPeti = SPR_addSprite(&spr_peticopter, 0, 0, TILE_ATTR(PAL1, 0, 0, 0));
    if (sprPeti) SPR_setVisibility(sprPeti, HIDDEN);
    sprBarreira = SPR_addSprite(&spr_barreira_capsula_b, 0, 0, TILE_ATTR(PAL1, 0, 0, 0));
    if (sprBarreira) SPR_setVisibility(sprBarreira, HIDDEN);
    sprGoal = SPR_addSprite(&spr_icone_po, 0, 0, TILE_ATTR_FULL(PAL1, 0, 0, 0, GOAL_TILE_BASE));
    if (sprGoal)
    {
        SPR_setAutoTileUpload(sprGoal, FALSE);
        SPR_setVRAMTileIndex(sprGoal, GOAL_TILE_BASE);
    }
    SPR_setVisibility(sprAlexSoco, HIDDEN);
    alexSpriteUpdate();
    goalSpriteUpdate();
    /* Demo 1 nasce de moto: original updateDemoState poe
     * ALEX_C054_RIDING_MOTORCYCLE antes do initGameplayState,
     * que escolhe SOUND_BIKE_SONG ($85) direto. Tocar a musica
     * da fase aqui e trocar p/ moto no frame seguinte fazia a
     * musica da moto nao entrar na demo (relato do Henrique). */
    tocarMusica((demoAtiva && lvl_atual == 2) ? 4 :
                (lvl_atual == 11 || lvl_atual == 16) ? 9 :
                (lvl_atual == 5 || lvl_atual == 13) ? 8 :
                (lvl_atual == 3 || lvl_atual == 9) ? 3 : 2);
    estado = ESTADO_JOGANDO;
}

/* Checkpoint do original (engine/states/lifeLost/update.asm):
 * nao volta pro inicio da fase. A pe ou nadando, renasce no
 * comeco da TELA atual (256x192): a busca comeca em x=$10 da
 * tela e anda de 8 em 8 ate $60, varrendo y=$10..$90 a procura
 * de chao solido sob os pes (tiles em y+$19, x e x+8) com o
 * corpo livre; nadando, procura espaco livre na agua. Blocos
 * quebrados/coletados continuam como estavam (o nametable nao
 * e recarregado). De veiculo (moto/barco/Peticopter,
 * v_alexActionState >= 7) ai sim recarrega a fase do inicio
 * (_LABEL_6D26_). Graca de invencibilidade: $FF frames.
 * Swamp (fase 13) e excecao no original: lifeLost compara
 * v_level com $0D e recarrega a fase SEMPRE (_LABEL_6D26_),
 * mesmo morrendo a pe depois de perder o Peticopter -- o
 * spawnState $09 ja nasce equipado em ($E8,$70) da tela 7.
 * Sem isso ele renascia a pe em cima de uma bola vermelha,
 * sem como prosseguir na fase. */
void respawnLevel(void)
{
    u8 br = jog.tem_bracelete, po = jog.tem_po, vd = jog.vidas, cap = jog.tem_capsula, capb = jog.tem_capsula_b, bas = jog.tem_bastao, carta = jog.tem_carta, placa = jog.tem_placa, lua = jog.tem_lua;
    u8 caixa = jog.indice_caixa;
    /* Cragg subterraneo/trono: checkpoint na entrada da tela
     * (original temporaryAlexCopy), nao recarrega a fase. */
    u8 craggCheckpoint = (lvl_atual == 17 && craggEtapa >= 1 &&
                          craggEtapa <= 3) ? 1 : 0;
    /* Posicao da MORTE, nao a do fantasma (que ja subiu p/ a
     * tela de cima quando o respawn roda). */
    s16 morteX = vivoValido ? vivoX : pos_px(jog.x);
    s16 morteY = vivoValido ? vivoY : pos_px(jog.y);
    /* Fathom 2 na superficie (morteY < 192, trecho de voo):
     * recarrega a fase ja equipado de Peticopter, como no
     * inicio (spawnState $09) e como o original faz ao morrer
     * voando (lifeLost: actionState >= 7 / ALEX_FLYING_PETICOPTER
     * -> _LABEL_6D26_). Sem isso, morrer caindo/a pe nas bolas
     * renascia a pe na superficie, sem Peticopter (relato do
     * Henrique). Submerso (morteY >= 192) continua o checkpoint
     * nadando do original (ALEX_SWIMING). */
    u8 veiculo = (jog.montado || jog.voando || jog.barco ||
                  lvl_atual == 13 ||
                  (lvl_atual == 5 && morteY < 192) ||
                  (lvl_atual == 17 && craggEtapa > 3)) ? 1 : 0;
    u8 nadando = (!craggCheckpoint && !veiculo &&
                  (jog.na_agua || jog.estado == ALEX_NADANDO)) ? 1 : 0;
    u32 dn = jog.dinheiro;
    s16 telaX, telaY, dx, dy, achouX = -1, achouY = -1;

    if (craggCheckpoint)
    {
        /* Entrada da sala azul (112,520) ou do trono (16,712),
         * os mesmos pontos dos teleportes $4C. */
        achouX = (craggEtapa == 2) ? 16 : 112;
        achouY = (craggEtapa == 2) ? 712 : 520;
    }
    /* Castelo: restaura a copia da entrada da tela atual
     * (temporaryAlexCopy), sem busca. */
    if (!veiculo && (lvl_atual == 11 || lvl_atual == 16) && cpValido)
    {
        /* Ponto de entrada pode ter sido gravado ja dentro do
         * piso (arena do Janken: chao baixo na tela); sobe ate
         * o corpo ficar livre, mantendo o x da entrada. */
        s16 y = cpY;
        while (!corpoLivre(cpX, y) && y > cpY - 64) y -= 8;
        if (corpoLivre(cpX, y)) { achouX = cpX; achouY = y; }
    }
    if (achouX < 0 && !veiculo)
    {
        if (morteX < 0) morteX = 0;
        if (morteY < 0) morteY = 0;
        if (morteY >= LEVEL_H_PX) morteY = LEVEL_H_PX - 1;
        telaX = (s16)((morteX >> 8) << 8);
        telaY = (s16)((morteY / 192) * 192);
        for (dx = 16; dx <= 96 && achouX < 0; dx += 8)
            for (dy = 16; dy < ((lvl_atual == 11 || lvl_atual == 16) ? 176 : 144); dy += 8) /* castelo: chao da arena fica abaixo de 144 na tela */
            {
                s16 x = telaX + dx, y = telaY + dy;
                if (!corpoLivre(x, y)) continue;
                if (nadando)
                {
                    if (!levelWaterAtPx(x + 6, y + 12)) continue;
                }
                else if (!levelSolidAtPx(x, y + 25) ||
                         !levelSolidAtPx(x + 8, y + 25))
                    continue;
                achouX = x; achouY = y;
                break;
            }
        /* Sem ponto na tela (ex.: morreu caindo fora do mapa):
         * volta pro inicio da fase, como o recarregamento. */
        if (achouX < 0) veiculo = 1;
    }

    jogadorInit(&jog);
    if (veiculo)
    {
        secretaAtiva = 0;
        gameplayResetCragg();
        if (lvl_atual == 4 && bonusIlha)
        {
            jog.x = ((pos_t)1296) << 8;
            jog.y = ((pos_t)136) << 8;
        }
        {
            static const u8 indiceCaixaFase[17] = {
                1, 2, 3, 4, 5, 6, 7, 8, 2, 10, 11, 12, 13, 14, 15, 16, 17
            };
            jog.indice_caixa = (lvl_atual >= 1 && lvl_atual <= 17)
                ? indiceCaixaFase[lvl_atual - 1] : 1;
        }
        if (lvl_atual == 5 || lvl_atual == 13) { jog.voando = 1; jog.tem_peticopter = 1; } /* renasce no Peticopter equipado */
        if (lvl_atual == 13) jog.olhando_esquerda = 1; /* renasce virado p/ esquerda */
        if (lvl_atual == 9) { jog.barco = 1; jog.vel_x = 0x100; jog.no_chao = 1; }
    }
    else
    {
        jog.x = ((pos_t)achouX) << 8;
        jog.y = ((pos_t)achouY) << 8;
        jog.indice_caixa = caixa;
        if (nadando) { jog.estado = ALEX_NADANDO; jog.na_agua = 1; }
        if (craggCheckpoint)
        {
            /* Porta continua como estava (aberta = pedras usadas,
             * Sol fora do inventario); sequencia recomeca. */
            craggEtapa = (craggEtapa == 2) ? 2 : 1;
            goalVisible = 0;
            gameplayResetCraggSequencia();
        }
    }
    jog.tem_bracelete = br; jog.tem_po = po; jog.tem_capsula = cap; jog.tem_capsula_b = capb; jog.tem_bastao = bas; jog.tem_carta = carta; jog.tem_placa = placa; jog.tem_lua = lua; jog.dinheiro = dn; jog.vidas = vd;
    jog.timer_invencivel = 255; /* ALEX_RESPAWN_GRADE $FF */
    respawnResetCheckpoint(); /* checkpoint passa a ser o ponto de renascimento */
    /* Derrota no janken vira pedra: PAL1[1..2] cinza (battle.c).
     * Sem restaurar, o Alex renascia cinza (relato do Henrique). */
    PAL_setPalette(PAL1, (lvl_atual == 3) ? pal_level3_spr : pal_level1_spr, DMA);
    if (lvl_atual == 3) PAL_setColor(16 + 15, 0x0EA0);

    VDP_clearPlane(BG_A, TRUE);
    if (lvl_atual == 3 || lvl_atual == 5 || lvl_atual == 9)
        VDP_fillTileMapRect(BG_A, TILE_ATTR_FULL(PAL1, 0, 0, 0, SURFACE_TILE),
                            0, 0, 64, 2);
    if (veiculo) levelReset();
    else if (lvl_atual == 11 || lvl_atual == 16) levelClearAllDynTiles(); /* lancas voltam p/ cima */
    gameplayResetRei();
    inimigosRelease();
    inimigosInit();
    /* Morrer depois do urso (fase 8) ou do touro/anciao (fase 6)
     * e antes do onigiri: no original a tela recarrega as
     * entidades do descritor -- o chefe volta e o onigiri $44
     * (que era a propria entidade do chefe, $43 -> $44) some
     * junto. Sem isto o onigiri continuava visivel/pegavel com
     * o chefe vivo de novo no checkpoint (m472). */
    if (lvl_atual == 6 || lvl_atual == 8) goalVisible = 0;
    cameraReset();
    levelDrawWindow(camX >> 3, camY >> 3, goalVisible);
    VDP_setHorizontalScroll(BG_A, -camX);
    VDP_setVerticalScroll(BG_A, camY);
    /* A batalha faz SPR_reset() e anula os sprites de gameplay;
     * sem recriar aqui, o Alex renascia invisivel no checkpoint
     * (relato do Henrique). Recria igual ao startLevel. */
    if (!sprAlex) sprAlex = SPR_addSprite(&spr_alex, 0, 0, TILE_ATTR(PAL1, 0, 0, 0));
    if (!sprAlexSoco) sprAlexSoco = SPR_addSprite(&spr_alex_nado_soco, 0, 0, TILE_ATTR(PAL1, 0, 0, 0));
    if (!sprPeti) sprPeti = SPR_addSprite(&spr_peticopter, 0, 0, TILE_ATTR(PAL1, 0, 0, 0));
    if (sprPeti) SPR_setVisibility(sprPeti, HIDDEN);
    if (!sprBarreira) sprBarreira = SPR_addSprite(&spr_barreira_capsula_b, 0, 0, TILE_ATTR(PAL1, 0, 0, 0));
    if (sprBarreira) SPR_setVisibility(sprBarreira, HIDDEN);
    if (!sprGoal)
    {
        sprGoal = SPR_addSprite(&spr_icone_po, 0, 0, TILE_ATTR_FULL(PAL1, 0, 0, 0, GOAL_TILE_BASE));
        if (sprGoal)
        {
            SPR_setAutoTileUpload(sprGoal, FALSE);
            SPR_setVRAMTileIndex(sprGoal, GOAL_TILE_BASE);
        }
    }
    if (sprAlexSoco) SPR_setVisibility(sprAlexSoco, HIDDEN);
    alexSpriteUpdate();
    goalSpriteUpdate();
    tocarMusica((lvl_atual == 11 || lvl_atual == 16) ? 9 : (lvl_atual == 5 || lvl_atual == 13) ? 8 : (lvl_atual == 3 || lvl_atual == 9) ? 3 : 2);
}
