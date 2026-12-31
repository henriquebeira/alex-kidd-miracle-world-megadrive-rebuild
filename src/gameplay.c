#include "screens.h"
#include "shop_door.h"
#include "level.h"
#include "enemies.h"
#include "resources.h"
#include "jp_text.h"

static u16 timer_agua = 0;
static u16 somAguaJanken = 0;

/* Saint Nurari (fim da ilha normal): ao chegar na caverna ele fala
 * (txtSaintNurari do original), depois surge UM Peticopter a
 * esquerda da caverna (entity $52 data 8 do original, tiles
 * $B7-$BA = loadPeticopterTiles; pegar seta o medalhao do sol).
 * Pegar o Peticopter e depois o onigiri a direita encerra a fase.
 * Nao ha medalhao separado: era ele, com sprite de helicoptero,
 * que duplicava o Peticopter na tela. */
static Sprite *sprNurari = NULL;
static Sprite *sprHeli = NULL; /* Peticopter estacionado a esquerda da caverna */
/* Esquerda da caverna, na mesma altura do onigiri (y=112). */
#define HELI_X 1096
#define HELI_Y 112
static u16 nurariEstado = 0; /* 0 nao falou, 1 falando, 2 peticopter, 3 pegou */
static u16 nurariTimer = 0;
static u16 anciaoEstado = 0;
static u16 reiEstado = 0; /* Nibana 1: 0 nao falou, 1 falando, 2 falou */
static Sprite *sprPlaca = NULL; /* $52 dado 3, surge c/ o dialogo */
#define PLACA_X 344 /* tela 2 x=$58 */
#define PLACA_Y 136 /* y=$88 */
static Sprite *sprMenina = NULL; /* Janken disfarcado de Lora na sala */
static u16 eggleEstado = 0; /* castelo: 0 preso, 1 falando, 2 livre */
static u16 eggleChangers = 0; /* mascara dos $4B socados */ /* fase 6: 0 aguardando touro, 1 falando, 2 onigiri */
#define TILE_NURARI_PRETO (TILE_USER_INDEX + 950)

void gameplayResetEgle(void) { eggleEstado = 0; eggleChangers = 0; }
void gameplayResetRei(void)
{
    reiEstado = 0;
    if (sprPlaca) { SPR_releaseSprite(sprPlaca); sprPlaca = NULL; }
}

/* Saint Nurari + Peticopter estacionado: sprites especiais fora
 * do pool de inimigos. Original (levelCompleted/update.asm)
 * destroi TODAS as entidades ao passar de fase, entao o velho
 * nao aparece na tela do mapa; no port ele vazava p/ o mapa de
 * transicao e p/ o mapa de pausa (relato do Henrique, 27/12). */
void gameplayResetNurari(void)
{
    nurariEstado = 0;
    if (sprNurari) { SPR_releaseSprite(sprNurari); sprNurari = NULL; }
    if (sprHeli) { SPR_releaseSprite(sprHeli); sprHeli = NULL; }
}

/* Sprites sob o quadro de dialogo vazam sobre as letras (m241):
 * esconde os que estao atras dele; quem fala e quem esta abaixo
 * do quadro (Alex/Egle no chao) continua visivel. */
static void dialogoEsconderSprites(void)
{
    s16 sx = pos_px(jog.x) - camX - 8;
    s16 sy = pos_px(jog.y) - camY - 4 + WIN_OFF_Y;
    inimigosEsconderSobDialogo(camX, camY);
    if (sx < 304 && sx + 32 > 16 && sy < 112 && sy + 32 > 16)
    {
        if (sprAlex) SPR_setVisibility(sprAlex, HIDDEN);
        if (sprAlexSoco) SPR_setVisibility(sprAlexSoco, HIDDEN);
        if (sprPeti) SPR_setVisibility(sprPeti, HIDDEN);
        if (sprBarreira) SPR_setVisibility(sprBarreira, HIDDEN);
    }
    if (sprGoal)
    {
        s16 gx = lvl_goal_x - camX;
        s16 gy = lvl_goal_y - camY + WIN_OFF_Y;
        if (gx < 304 && gx + 32 > 16 && gy < 112 && gy + 32 > 16)
            SPR_setVisibility(sprGoal, HIDDEN);
    }
}

static void dialogoRestaurarSprites(void)
{
    inimigosSetVisible(VISIBLE);
    alexSpriteUpdate();
    goalSpriteUpdate();
}

static void nurariDialogo(const char **linhasTxt)
{
    static const u32 tilePreto[8] = {0x22222222,0x22222222,0x22222222,0x22222222,
                                     0x22222222,0x22222222,0x22222222,0x22222222};
    static const char *linhasNurari[10] = {
        "ALEX, YOU'VE COME. YOU WERE",
        "KIDNAPPED BY VILLAINS AS A",
        "CHILD. YOU ARE THE PRINCE OF",
        "RADAXIAN. THE CAPITAL IS BEING",
        "RAVAGED BY THE GREAT KING",
        "JANKEN. SAVE US FROM THIS CRISIS",
        "AT ONCE. TAKE THIS WITH YOU.",
        "", "", ""
    };
    const char **linhas = linhasTxt ? linhasTxt : linhasNurari;
    u8 i, nl = 0, maior = 0, largura, altura, xCaixa;
    u16 totalCaracteres = 0;
    /* m393: quadro maleavel conforme o texto (largura pela
     * maior linha, altura pelas linhas), centrado; textos
     * EN/BR requebrados p/ ate 32 caracteres por linha. */
    for (i = 0; i < 10; i++)
    {
        u16 len = 0;
        if (!linhas[i] || !linhas[i][0]) continue;
        if (idiomaLatino) len = brComprimento(linhas[i]);
        else while (linhas[i][len]) len++;
        if (len > maior) maior = (u8)len;
        totalCaracteres += len;
        nl++;
    }
    largura = maior + 4;
    if (largura > 38) largura = 38;
    altura = nl + 2;
    xCaixa = (40 - largura) >> 1;
    VDP_loadTileData(tilePreto, TILE_NURARI_PRETO, 1, DMA);
    VDP_setTextPalette(PAL3);
    /* Fundo preto tambem no BG_A, alinhado com a caixa do BG_B:
     * a linha 2 da tela e a linha 2 do nametable (scroll vertical
     * camY), sem somar win_vram_y. Somando, o preto comecava 4
     * linhas abaixo e o ceu azul do BG_A cobria as 3 primeiras
     * linhas do texto. Restaurado ao fechar com levelDrawWindow. */
    {
        u8 col = (u8)(((camX >> 3) + xCaixa) & 63);
        u8 row = (u8)((2 + (camY >> 3)) & 31);
        u8 primeira = (col + largura <= 64) ? largura : (64 - col);
        VDP_fillTileMapRect(BG_A, TILE_ATTR_FULL(PAL3, FALSE, FALSE, FALSE, TILE_NURARI_PRETO),
                            col, row, primeira, altura);
        if (primeira < largura)
            VDP_fillTileMapRect(BG_A, TILE_ATTR_FULL(PAL3, FALSE, FALSE, FALSE, TILE_NURARI_PRETO),
                                0, row, largura - primeira, altura);
    }
    VDP_fillTileMapRect(BG_B, TILE_ATTR_FULL(PAL3, TRUE, FALSE, FALSE, TILE_NURARI_PRETO),
                        xCaixa, 2, largura, altura);
    if (idiomaJapones) jpCarregarFonte(2);
    else if (idiomaLatino) brCarregarFonte(2);
    nl = 0;
    for (i = 0; i < 10; i++)
    {
        if (!linhas[i] || !linhas[i][0]) continue;
        if (idiomaJapones) jpDesenharTexto(linhas[i], xCaixa + 2, 3 + nl);
        else if (idiomaLatino) brDesenharTexto(linhas[i], xCaixa + 2, 3 + nl);
        else VDP_drawTextBG(BG_B, linhas[i], xCaixa + 2, 3 + nl);
        nl++;
    }
    dialogoEsconderSprites();
    somTextoIniciar(totalCaracteres);
}


/* Cragg Lake, parte final (original: entity $4C dado 0 no buraco
 * do merman -> estado 8 carrega a sala azul; entity $60 na porta
 * poe os medalhoes do sol/lua nos encaixes e abre a porta
 * (nametable $89); $4C dado 1 -> sala do trono; coroa de ouro
 * (loadGoldCrownTiles) e texto do ending rolando com
 * SOUND_ENDING_SONG $B0, data_endingSequenceText). */
static Sprite *sprMedSol = NULL, *sprMedLua = NULL, *sprCoroa = NULL;
static u16 craggTimer = 0;
static u8 craggPortaAberta = 0;
/* Puzzle dos simbolos (placa de pedra, leitura cima->baixo,
 * direita->esquerda): Sol-Ondas-Lua-Estrela-Sol-Lua-Ondas-
 * Peixe-Estrela-Peixe. Chao do trono esq->dir: Lua(32),
 * Ondas(80), Sol(128), Estrela(176), Peixe(224). */
static const u8 craggSequenciaSimbolos[10] = {2,1,0,3,2,0,1,4,3,4};
static u8 craggSeq = 0, craggSimboloAtual = 255, craggCoroaPronta = 0;
static s16 craggLinhaFinal = -1;

void gameplayResetCragg(void)
{
    craggEtapa = 0; craggTimer = 0; craggPortaAberta = 0;
    craggSeq = 0; craggSimboloAtual = 255; craggCoroaPronta = 0; craggLinhaFinal = -1;
    VDP_setBackgroundColor(0);
    if (sprMedSol) { SPR_releaseSprite(sprMedSol); sprMedSol = NULL; }
    if (sprMedLua) { SPR_releaseSprite(sprMedLua); sprMedLua = NULL; }
    if (sprCoroa) { SPR_releaseSprite(sprCoroa); sprCoroa = NULL; }
}

/* Pedras do Sol/Lua na porta: igual ao original, nao sao
 * removidas do inventario (entity $60 nao limpa
 * v_hasSunstoneMedallion/v_hasMoonstoneMedallion). */

/* Morte no subterraneo/trono: checkpoint na entrada da tela
 * (original: lifeLost com scroll vertical restaura a
 * temporaryAlexCopy), sem recarregar a fase nem fechar a porta.
 * So a sequencia dos simbolos recomeca. */
void gameplayResetCraggSequencia(void)
{
    craggTimer = 0;
    craggSeq = 0; craggSimboloAtual = 255; craggCoroaPronta = 0;
    if (sprMedSol) { SPR_releaseSprite(sprMedSol); sprMedSol = NULL; }
    if (sprMedLua) { SPR_releaseSprite(sprMedLua); sprMedLua = NULL; }
    if (sprCoroa) { SPR_releaseSprite(sprCoroa); sprCoroa = NULL; }
}

/* Sprites especiais do gameplay (fora do pool de inimigos):
 * mapa de pausa esconde todos e sair do mapa mostra de novo,
 * como o original, que redesenha a tabela de sprites no mapa.
 * Sem isto o Saint Nurari ficava visivel sobre o mapa. */
void gameplaySpritesEspeciaisVisible(u8 vis)
{
    Sprite *lista[] = { sprNurari, sprHeli, sprPlaca, sprMenina,
                        sprMedSol, sprMedLua, sprCoroa };
    u16 i;
    for (i = 0; i < sizeof(lista) / sizeof(lista[0]); i++)
        if (lista[i]) SPR_setVisibility(lista[i], vis);
}

static void craggTeleport(s16 x, s16 y)
{
    jog.x = ((pos_t)x) << 8;
    jog.y = ((pos_t)y) << 8;
    jog.vel_x = 0; jog.vel_y = 0;
    jog.na_agua = 0; jog.estado = ALEX_NORMAL;
    jog.no_chao = 1; jog.socando = 0;
    inimigosRelease(); /* sem inimigos no subterraneo */
    VDP_setBackgroundColor(10); /* marrom escuro do fundo */
    cameraReset();
    VDP_clearPlane(BG_A, TRUE);
    levelDrawWindow(camX >> 3, camY >> 3, goalVisible);
    VDP_setHorizontalScroll(BG_A, -camX);
    VDP_setVerticalScroll(BG_A, camY);
    /* Cancela scroll VSync pendente do frame (m352): sem isto o
     * flush do VBlank voltava p/ a camera de antes do teleporte. */
    VDP_setHorizontalScrollVSync(BG_A, -camX);
    VDP_setVerticalScrollVSync(BG_A, camY);
    alexSpriteUpdate();
}

static const char *linhasFinal[] = {
    "THANKS TO ALEX'S DEEDS,",
    "THE GREAT KING JANKEN",
    "WAS DEFEATED, AND PEACE",
    "RETURNED TO RADAXIAN.",
    "THE CORONATION CEREMONY",
    "WENT SMOOTHLY, AND EGLE",
    "BECAME KING OF RADAXIAN.",
    "THE PEOPLE TURNED TO",
    "STONE WERE RESTORED TO",
    "THEIR ORIGINAL FORMS BY",
    "THE CROWN'S POWER.",
    "ALEX WAS VERY HAPPY THAT",
    "HIS BLOCK-BREAKING FIST",
    "HAD BEEN USEFUL TO EVERYONE.",
    "BUT WERE THE VILLAINS",
    "REALLY DESTROYED BY THIS?",
    "ALEX COULD NOT HELP",
    "FEELING UNEASY, NOT",
    "KNOWING THE WHEREABOUTS",
    "OF HIS FATHER, KING THUNDER."
};

/* Retorna 1 quando a sequencia (porta/coroa/texto) segura o frame. */
static u8 craggSequencia(u16 botoes_novos)
{
    s16 ax, ay;
    if (lvl_atual != 17) return 0;
    ax = pos_px(jog.x); ay = pos_px(jog.y);

    if (craggEtapa == 1 && !craggPortaAberta && ax >= 172 && jog.no_chao)
    {
        /* Entity $60 em x=$C0: Alex para diante da porta. */
        craggEtapa = 3; craggTimer = 0;
        jog.vel_x = 0; jog.olhando_esquerda = 0;
    }
    if (craggEtapa == 3)
    {
        craggTimer++;
        /* Tempos do original entity $60 (m321): Sol na hora
         * (_LABEL_3E50_), Lua +30 frames (_LABEL_3E90_, timer
         * $1E), porta abre +60 (_LABEL_3EA6_, timer $3C,
         * nametable $89) e o jogador volta a controlar o Alex
         * p/ andar pra dentro (sem transicao automatica). */
        if (craggTimer == 1)
        {
            /* Sol (tiles_sunStoneMedallion, descritor _DATA_8000_
             * tiles $8C-$8F) EXATAMENTE no original (m321):
             * entity $60 em x=$C0,y=$98 (bonus/handleInterrupt) e
             * _LABEL_3E50_ poe a pedra em x=$C0+$18=216, y=$77=119
             * na tela da sala azul; no nosso mapa empilhado a sala
             * comeca em y=384, entao conteudo em (216,503). Sprite
             * 32x32 com conteudo em +1,+0 => posicao (215,503).
             * Deslocamentos pedidos na m319/m320 revertidos. */
            sprMedSol = SPR_addSprite(&spr_sunstone_item, 215, 503 - camY + WIN_OFF_Y,
                                      TILE_ATTR(PAL2, 0, 0, 0));
            /* ⚠️ Excecao do Henrique (m458): som de powerup ao
             * colocar cada pedra. No original entity $60 nao
             * pede som nenhum p/ as pedras/porta (m445 tirou,
             * ele mandou recolocar). */
            XGM2_playPCM(sfx_powerup, sizeof(sfx_powerup), SOUND_PCM_CH3);
        }
        if (craggTimer == 31)
        {
            /* Lua (tiles_moonlightStoneMedalion, descritor
             * _DATA_8A27_ tiles $6E-$71) EXATAMENTE no original
             * (m321): _LABEL_3E90_ poe em x=216, y=$87=135 na
             * tela; no mapa empilhado conteudo em (216,519).
             * Sprite 32x32 com conteudo em +8,+8 => posicao
             * (208,511). Revertidos os deslocamentos da
             * m319/m320 (estava 1px a direita e 4px abaixo). */
            sprMedLua = SPR_addSprite(&spr_moonstone_item, 208, 511 - camY + WIN_OFF_Y,
                                      TILE_ATTR(PAL2, 0, 0, 0));
            XGM2_playPCM(sfx_powerup, sizeof(sfx_powerup), SOUND_PCM_CH3); /* excecao, ver Sol */
        }
        if (craggTimer == 91)
        {
            s16 tx, ty;
            /* Porta aberta original (nametable $89, _DATA_14420_):
             * moldura dourada fica e o vao vira AZUL. No SMS o
             * tile 0 mostra o fundo azul da paleta; no MD ele e
             * transparente e vazava o fundo marrom da sala
             * (relato do Henrique na m322, BlastEm). Tile 47
             * (livre no mapa) virou azul opaco indice 7 e o
             * attr $08 usa a PAL1, onde o indice 7 e o azul
             * saturado original. Moldura sem solido p/ o jogador
             * entrar andando manualmente ate o gatilho do
             * trono. Efeito de entrada do original: a ombreira
             * direita tem prioridade (attr $10/$12 em
             * _DATA_14420_), entao o Alex cruza ATRAS dela e
             * vai sumindo pela moldura ao entrar; a esquerda e
             * o vao azul ficam atras dele. */
            static const u8 portaTiles[6][4] = {
                {102,103,103,102},{104,47,47,107},{108,47,47,113},
                {110,47,47,110},{115,47,47,115},{117,47,47,117}};
            static const u8 portaAttrs[6][4] = {
                {0,0,2,2},{0,8,8,0x10},{0,8,8,0x10},
                {0,8,8,0x12},{0,8,8,0x12},{0,8,8,0x12}};
            for (ty = 0; ty < 6; ty++)
                for (tx = 0; tx < 4; tx++)
                    levelSetDynTile(26 + tx, 62 + ty,
                                    portaTiles[ty][tx], portaAttrs[ty][tx]);
            levelDrawWindow(camX >> 3, camY >> 3, goalVisible);
        }
        if (craggTimer >= 91)
        {
            if (sprMedSol) { SPR_releaseSprite(sprMedSol); sprMedSol = NULL; }
            if (sprMedLua) { SPR_releaseSprite(sprMedLua); sprMedLua = NULL; }
            craggPortaAberta = 1;
            craggEtapa = 1;
            return 0;
        }
        alexSpriteUpdate();
        return 1;
    }
    if (craggEtapa == 1 && craggPortaAberta && ax >= 228)
    {
        /* $4C dado 1: sala do trono, Alex entra pela esquerda. */
        craggEtapa = 2;
        craggTeleport(16, 712);
        return 1;
    }
    if (craggEtapa == 2 && !craggCoroaPronta)
    {
        /* Pisar nos simbolos na sequencia da placa (original
         * interactWithFloor/_DATA_3DF0_: 5,1,2,3,5,2,1,4,3,4 =
         * Sol-Ondas-Lua-Estrela-Sol-Lua-Ondas-Peixe-Estrela-
         * Peixe). Registra ao entrar num simbolo com os pes no
         * chao; errar zera a contagem e surge o fantasma. */
        u8 simbolo = 255;
        if (jog.no_chao && ay >= 700)
        {
            s16 cx = ax + 8;
            if (cx >= 32 && cx < 48) simbolo = 0;
            else if (cx >= 80 && cx < 96) simbolo = 1;
            else if (cx >= 128 && cx < 144) simbolo = 2;
            else if (cx >= 176 && cx < 192) simbolo = 3;
            else if (cx >= 224 && cx < 240) simbolo = 4;
        }
        if (simbolo != 255 && simbolo != craggSimboloAtual)
        {
            if (simbolo == craggSequenciaSimbolos[craggSeq])
            {
                craggSeq++;
                /* Original: SOUND_COINS a cada simbolo certo. */
                XGM2_playPCM(sfx_moeda, sizeof(sfx_moeda), SOUND_PCM_CH3);
                if (craggSeq >= 10)
                {
                    /* Coroa EXATAMENTE no original (m321): entity
                     * $52 dado 0 em x=$20,y=$1F da tela do trono
                     * (baserom _LABEL_3D70_), descritor _DATA_80D3_
                     * tiles $88-$8B de loadGoldCrownTiles
                     * (_DATA_1C449_ em $7100). No mapa empilhado o
                     * trono comeca em y=576: conteudo em (32,607);
                     * sprite 32x32 com conteudo em +8,+8. Estava no
                     * meio da plataforma de espinhos (120,624). */
                    craggCoroaPronta = 1;
                    sprCoroa = SPR_addSprite(&spr_coroa, 24, 599 - camY + WIN_OFF_Y,
                                             TILE_ATTR(PAL2, 0, 0, 0));
                    /* Coroa NA FRENTE da cabeca do Alex ao descer/
                     * pousar no ending (m321): sprite criado depois
                     * do Alex ficava atras dele na ordem do SGDK. */
                    if (sprCoroa)
                    {
                        SPR_setAlwaysOnTop(sprCoroa);
                        SPR_setPriority(sprCoroa, TRUE);
                    }
                }
            }
            else
            {
                /* Errar a sequencia: original zera a contagem
                 * (_RAM_C229_=0, sem contar o simbolo errado) e
                 * spawna o fantasma ENTITY_GHOST $4F em
                 * (scroll+$30,$30) da tela = (48,48); no mapa
                 * empilhado (48,624). Estava surgindo no chao,
                 * sobre o simbolo pisado. updateGhost: parado
                 * $80 frames, depois persegue e mata ao encostar. */
                fantasmaSpawnExterno(48, 624);
                craggSeq = 0;
            }
        }
        craggSimboloAtual = simbolo;
    }
    if (craggEtapa == 2 && craggCoroaPronta &&
        ax + 12 > 32 && ax < 48 && ay < 623 && ay + 24 > 607)
    {
        /* Igual ao original (entity0x52 dado 0): encostar na
         * coroa troca direto p/ o estado do ending
         * (v_gameState=8), sem coroacao/descida na cabeca.
         * _LABEL_189A_ limpa a tela, aponta
         * data_endingSequenceText, poe a rolagem $0039 e toca
         * SOUND_ENDING_SONG $B0. */
        if (sprCoroa) { SPR_releaseSprite(sprCoroa); sprCoroa = NULL; }
        if (sprAlex) SPR_setVisibility(sprAlex, HIDDEN);
        if (sprAlexSoco) SPR_setVisibility(sprAlexSoco, HIDDEN);
        inimigosSetVisible(HIDDEN);
        /* NAO mudar o plano p/ 64x64 (m376): setupVram remapeia
         * tilemaps/tabelas e a regiao de tiles dos sprites nao
         * volta ao lugar ao retornar p/ 64x32 -- apos terminar o
         * jogo, a demo no titulo vinha com tiles/sprites
         * trocados (relato do Henrique). O texto rola no plano
         * normal 64x32, com as linhas dando a volta (& 31). */
        VDP_clearPlane(BG_A, TRUE);
        VDP_clearPlane(BG_B, TRUE);
        VDP_setHorizontalScroll(BG_A, 0);
        VDP_setVerticalScroll(BG_A, 0);
        VDP_setHorizontalScroll(BG_B, 0);
        VDP_setVerticalScroll(BG_B, 0);
        PAL_setColor(0, 0x0000);
        VDP_setBackgroundColor(0);
        VDP_setTextPalette(PAL3);
        if (idiomaJapones) jpCarregarFonte(0);
        else if (idiomaLatino) brCarregarFonte(0);
        tocarMusica(10); /* SOUND_ENDING_SONG $B0 */
        /* Texto igual ao original data_endingSequenceText,
         * alimentado linha a linha por baixo (etapa 5):
         * linha de texto, linha em branco, ... 11 linhas em
         * branco e THE END. */
        craggEtapa = 5; craggTimer = 0;
        return 1;
    }
    if (craggEtapa == 5)
    {
        /* Rolagem mais lenta a pedido do Henrique (m328):
         * original v_verticalScrollSpeed=$0039 = 57/256
         * px/frame; aqui 43/256 (~25% mais lento). Ultima
         * linha do texto na linha 78, 11 linhas em branco
         * (79..89, os 11 $FE do original) e THE END na 90
         * (m330: faltava uma linha de respiro, estava na 88);
         * rolagem de 640px em 3811 frames (~63,5s) p/ o
         * THE END parar no mesmo ponto da tela. */
        s16 scrollPx, linha;
        /* Japones: texto do final da ROM JP (19 linhas) e
         * おわり。 no lugar do THE END; rolagem encurta p/
         * parar no mesmo ponto da tela. */
        s16 nLinhas = idiomaJapones ? JP_FINAL_LINHAS : idiomaBrasileiro ? BR_FINAL_LINHAS : idiomaEspanol ? ES_FINAL_LINHAS : idiomaFrances ? FR_FINAL_LINHAS : idiomaItaliano ? IT_FINAL_LINHAS : idiomaDeutsch ? DE_FINAL_LINHAS : 20;
        s16 linhaFim = 28 + (nLinhas - 1) * 2 + 12;
        u16 timerFim = (u16)((((u32)(640 + (linhaFim - 90) * 8) << 8) + 42) / 43);
        craggTimer++;
        scrollPx = (s16)(((u32)craggTimer * 43) >> 8);
        VDP_setVerticalScrollVSync(BG_B, scrollPx); /* m352: sem tearing */
        /* Linha que entra por baixo da tela (conteudo 28..106):
         * desenha texto/THE END ou apaga (sem repetir o texto
         * ao dar a volta no plano de 32 linhas, m376). */
        linha = 28 + (scrollPx >> 3);
        if (linha != craggLinhaFinal)
        {
            craggLinhaFinal = linha;
            VDP_drawTextBG(BG_B, "                                        ", 0, linha & 31);
            /* Bloco centralizado na tela de 40 colunas (m325):
             * maior linha tem 29 caracteres, x=6 da margens 6/5
             * (x=8 deixava o bloco torto p/ a direita). Linhas
             * alinhadas a esquerda dentro do bloco, como no
             * original (coluna 2 fixa em data_endingSequenceText).
             * linha<=78: a ultima linha (SANDER...) cai na linha
             * 78 e nao era desenhada (faltava o final do texto). */
            if (linha >= 28 && linha < 28 + nLinhas * 2 && ((linha - 28) & 1) == 0)
            {
                if (idiomaJapones)
                {
                    const char *txt = JP_FINAL[(linha - 28) >> 1];
                    u16 len = 0;
                    while (txt[len]) len++;
                    jpDesenharTexto(txt, (40 - len) >> 1, linha & 31);
                }
                else if (idiomaLatino)
                {
                    const char *txt = idiomaEspanol ? ES_FINAL[(linha - 28) >> 1] : idiomaFrances ? FR_FINAL[(linha - 28) >> 1] : idiomaItaliano ? IT_FINAL[(linha - 28) >> 1] : idiomaDeutsch ? DE_FINAL[(linha - 28) >> 1] : BR_FINAL[(linha - 28) >> 1];
                    brDesenharTexto(txt, (40 - brComprimento(txt)) >> 1, linha & 31);
                }
                else
                    VDP_drawTextBG(BG_B, linhasFinal[(linha - 28) >> 1], 6, linha & 31);
            }
            else if (linha == linhaFim)
            {
                if (idiomaJapones) jpDesenharTexto(JP_OWARI, 18, linha & 31);
                else if (idiomaBrasileiro) brDesenharTexto("Fim.", 18, linha & 31);
                else if (idiomaEspanol) brDesenharTexto("Fin.", 18, linha & 31);
                else if (idiomaFrances) brDesenharTexto("Fin.", 18, linha & 31);
                else if (idiomaItaliano) brDesenharTexto("Fine.", 17, linha & 31);
                else if (idiomaDeutsch) brDesenharTexto("Ende.", 17, linha & 31);
                else VDP_drawTextBG(BG_B, "THE END", 17, linha & 31);
            }
        }
        if (craggTimer >= timerFim) { craggEtapa = 6; craggTimer = 0; }
        return 1;
    }
    if (craggEtapa == 6)
    {
        /* Pausa com THE END na tela: original updateBonusLevelState
         * espera _RAM_C014_=$BD=189 frames apos o fim do texto. */
        if (++craggTimer >= 189)
        {
            char dig[8], buf[16];
            s16 i;
            VDP_clearPlane(BG_A, TRUE);
            VDP_clearPlane(BG_B, TRUE);
            VDP_setVerticalScroll(BG_B, 0);
            /* So agora o THE END some: original chama
             * audioEngine.reset apos a pausa de 189 frames,
             * antes do estado GAME OVER tocar o jingle. */
            tocarMusica(0);
            /* GAME OVER + SCORE (original gameOver_LABEL_6DC9_:
             * _DATA_6E8B_/_DATA_6E94_ + drawThreeBcdBytes). */
            if (idiomaLatino)
            {
                const char *tituloGO = idiomaEspanol ? "FIN DEL JUEGO" : idiomaFrances ? "FIN DE PARTIE" :
                    idiomaItaliano ? "FINE DEL GIOCO" : idiomaDeutsch ? "SPIEL VORBEI" : "FIM DE JOGO";
                const char *rotuloGO = idiomaEspanol ? "PUNTOS: " : idiomaFrances ? "POINTS : " :
                    idiomaItaliano ? "PUNTI: " : idiomaDeutsch ? "PUNKTE: " : "PONTOS: ";
                u16 lenT = 0, lenR = 0;
                while (tituloGO[lenT]) lenT++;
                while (rotuloGO[lenR]) lenR++;
                VDP_drawText(tituloGO, (40 - lenT) >> 1, 12);
                num6(score, dig);
                /* Idem m439 (screens.c): sem copiar rotuloGO,
                 * que pode estar em endereco impar (movew ->
                 * Address Error). Rotulo + numero lado a lado. */
                VDP_drawText(rotuloGO, (40 - (lenR + 6)) >> 1, 14);
                VDP_drawText(dig, ((40 - (lenR + 6)) >> 1) + lenR, 14);
            }
            else
            {
                VDP_drawText("GAME OVER", 15, 12);
                num6(score, dig);
                buf[0] = 'S'; buf[1] = 'C'; buf[2] = 'O'; buf[3] = 'R';
                buf[4] = 'E'; buf[5] = ' ';
                for (i = 0; i < 6; i++) buf[6 + i] = dig[i];
                buf[12] = 0;
                VDP_drawText(buf, 14, 14);
            }
            gameOverCentralizar(12, 28);
            tocarMusica(6); /* jingle SOUND_GAME_OVER_SONG $AF */
            craggEtapa = 7; craggTimer = 0;
        }
        return 1;
    }
    if (craggEtapa == 7)
    {
        /* GAME OVER + SCORE por 5s (300 frames, pedido do
         * Henrique; original _RAM_C07F_=$C0=192 frames) ou ate
         * apertar botao, depois volta ao titulo. */
        craggTimer++;
        if (craggTimer >= 300 ||
            (botoes_novos & (BUTTON_A | BUTTON_B | BUTTON_C | BUTTON_START)))
        {
            gameplayResetCragg();
            showTitle();
        }
        return 1;
    }
    (void)ay;
    return 0;
}

void atualizarJogando(u16 botoes, u16 botoes_novos)
{
    s16 ctx, cty;
    static u16 framesMorte = 0, timerCaveira = 0;

    if (craggSequencia(botoes_novos)) return;

    /* Voltar p/ a esquerda antes de pegar reinicia o encontro;
     * depois de pegar (estado 3, voando) nao: senao o dialogo
     * disparava de novo e surgia um segundo Peticopter. */
    if (lvl_atual != 4 || bonusIlha || (pos_px(jog.x) < 900 && nurariEstado < 3))
    {
        if (sprNurari) { SPR_releaseSprite(sprNurari); sprNurari = NULL; }
        if (sprHeli) { SPR_releaseSprite(sprHeli); sprHeli = NULL; }
        nurariEstado = 0;
    }
    if (lvl_atual == 4 && !bonusIlha && nurariEstado == 1)
    {
        nurariTimer++;
        /* Boca so com o quadro aberto: original textbox/update.asm
         * chama handleEntityAnimation com _DATA_82D9_ (2 frames) e
         * timer/reset $0A, ou seja, troca a cada 10 frames. */
        if (sprNurari) SPR_setAnimAndFrame(sprNurari, 0, (nurariTimer / 10) & 1);
        if (nurariTimer > 30 && (botoes_novos & (BUTTON_A | BUTTON_B | BUTTON_C)))
        {
            static const u16 zeros[40] = { 0 };
            u8 r;
            for (r = 2; r < 14; r++)
                VDP_setTileMapDataRect(BG_B, zeros, 0, r, 40, 1, 40, DMA);
            /* Linhas do fundo preto acima da janela do cenario
             * (rows 2..3): levelDrawWindow nao as restaura, entao
             * voltam p/ o tile transparente do ceu, senao sobra
             * uma faixa preta no topo ao fechar o dialogo. */
            {
                u8 col = (u8)(((camX >> 3) + 2) & 63);
                u8 primeira = (col + 36 <= 64) ? 36 : (64 - col);
                VDP_fillTileMapRect(BG_A, TILE_ATTR_FULL(PAL0, FALSE, FALSE, FALSE, 0),
                                    col, (u8)(2 + (camY >> 3)), primeira, 2);
                if (primeira < 36)
                    VDP_fillTileMapRect(BG_A, TILE_ATTR_FULL(PAL0, FALSE, FALSE, FALSE, 0),
                                        0, (u8)(2 + (camY >> 3)), 36 - primeira, 2);
            }
            levelDrawWindow(camX >> 3, camY >> 3, goalVisible);
            /* Original (updateSaintNurari): a entidade nao e removida
             * ao fechar o dialogo; ela spawna o Peticopter (bit 1) e
             * continua na caverna, com o descritor parado _DATA_82DE_
             * (boca fechada). So a animacao da fala (_DATA_82D9_) para. */
            if (sprNurari) SPR_setAnimAndFrame(sprNurari, 0, 0);
            /* Um Peticopter so, pegavel a esquerda da caverna, na altura
             * do onigiri: encostar monta e voa (C pedala). */
            sprHeli = SPR_addSprite(&spr_peticopter, HELI_X - 9 - camX,
                                    HELI_Y - 8 - camY + WIN_OFF_Y,
                                    TILE_ATTR(PAL1, 0, 0, 0));
            if (sprHeli) SPR_setAnimAndFrame(sprHeli, 0, 0);
            dialogoRestaurarSprites();
            nurariEstado = 2;
        }
        return;
    }
    if (lvl_atual == 4 && !bonusIlha && nurariEstado == 0 &&
        pos_px(jog.x) > 1120 && pos_px(jog.y) > 100 && jog.estado != ALEX_MORTO)
    {
        jog.vel_x = 0; jog.vel_y = 0;
        sprNurari = SPR_addSprite(&spr_saint_nurari, 1176 - camX,
                                  136 - camY + WIN_OFF_Y,
                                  TILE_ATTR(PAL2, 0, 0, 0));
        nurariDialogo(idiomaJapones ? JP_NURARI : idiomaBrasileiro ? BR_NURARI : idiomaEspanol ? ES_NURARI : idiomaFrances ? FR_NURARI : idiomaItaliano ? IT_NURARI : idiomaDeutsch ? DE_NURARI : NULL);
        nurariEstado = 1;
        nurariTimer = 0;
        return;
    }
    if (lvl_atual == 4 && !bonusIlha && nurariEstado >= 2)
    {
        if (sprNurari) SPR_setPosition(sprNurari, 1176 - camX,
                                       136 - camY + WIN_OFF_Y);
        if (sprHeli) SPR_setPosition(sprHeli, HELI_X - 9 - camX,
                                     HELI_Y - 8 - camY + WIN_OFF_Y);
        if (sprHeli && !jog.voando &&
            pos_px(jog.x) < HELI_X + 16 && pos_px(jog.x) + ALEX_W > HELI_X &&
            pos_px(jog.y) < HELI_Y + 16 && pos_px(jog.y) + ALEX_H > HELI_Y)
        {
            SPR_releaseSprite(sprHeli); sprHeli = NULL;
            jog.voando = 1;
            jog.montado = 0;
            jog.x = ((pos_t)HELI_X) << 8;
            jog.y = ((pos_t)(HELI_Y - 16)) << 8;
            jog.vel_x = 0; jog.vel_y = 0;
            jog.no_chao = 0; jog.socando = 0;
            if (!demoAtiva) score += 200; /* entity $52: SCORE_200, medalhao do sol; demo nao pontua */
            nurariEstado = 3;
            XGM2_playPCM(sfx_powerup, sizeof(sfx_powerup), SOUND_PCM_CH3);
        }
    }

    /* Anciao da Village of Namui ($50): depois que o touro morre
     * ($43 limpa _RAM_C07F_) ele fala e surge o onigiri ($44 em
     * x=$98,y=$60 da tela 9). Texto do script original. */
    if (lvl_atual != 6) anciaoEstado = 0;
    if (lvl_atual == 6 && anciaoEstado == 1)
    {
        nurariTimer++;
        inimigosAnciaoBoca(nurariTimer);
        if (nurariTimer > 30 && (botoes_novos & (BUTTON_A | BUTTON_B | BUTTON_C)))
        {
            static const u16 zeros[40] = { 0 };
            u8 r;
            for (r = 2; r < 14; r++)
                VDP_setTileMapDataRect(BG_B, zeros, 0, r, 40, 1, 40, DMA);
            {
                u8 col = (u8)(((camX >> 3) + 2) & 63);
                u8 primeira = (col + 36 <= 64) ? 36 : (64 - col);
                VDP_fillTileMapRect(BG_A, TILE_ATTR_FULL(PAL0, FALSE, FALSE, FALSE, 0),
                                    col, (u8)(2 + (camY >> 3)), primeira, 2);
                if (primeira < 36)
                    VDP_fillTileMapRect(BG_A, TILE_ATTR_FULL(PAL0, FALSE, FALSE, FALSE, 0),
                                        0, (u8)(2 + (camY >> 3)), 36 - primeira, 2);
            }
            goalVisible = 1;
            /* Original entity0x50: onigiri surge com
             * SOUND_STAR_BOX $A3 (m445). */
            XGM2_playPCM(sfx_caixa_estrela, sizeof(sfx_caixa_estrela), SOUND_PCM_CH3);
            levelDrawWindow(camX >> 3, camY >> 3, goalVisible);
            goalSpriteUpdate();
            dialogoRestaurarSprites();
            anciaoEstado = 2;
        }
        return;
    }
    if (lvl_atual == 6 && anciaoEstado == 0 && inimigosTouroMorto() &&
        pos_px(jog.x) > 2080 && jog.estado != ALEX_MORTO)
    {
        static const char *linhasAnciao[10] = {
            "OH, ALEX, PRINCE OF RADAXIAN!",
            "I'M GLAD YOU ARE SAFE. I HEAR",
            "YOUR ELDER BROTHER IS HELD",
            "PRISONER IN RADAXIAN CASTLE.",
            "ONLY YOU CAN SAVE HIM.",
            "", "", "", "", ""
        };
        jog.vel_x = 0; jog.vel_y = 0;
        nurariDialogo(idiomaJapones ? JP_ANCIAO : idiomaBrasileiro ? BR_ANCIAO : idiomaEspanol ? ES_ANCIAO : idiomaFrances ? FR_ANCIAO : idiomaItaliano ? IT_ANCIAO : idiomaDeutsch ? DE_ANCIAO : linhasAnciao);
        anciaoEstado = 1;
        nurariTimer = 0;
        return;
    }

    /* Principe Egle ($51 dado 1, tela 5): socar os dois
     * changers $4B dado 1 (x=$1D,y=$20 e x=$3C,y=$30 da tela)
     * incrementa _RAM_C07F_; com 2, apos $40 frames ele fala
     * (txtEgle), +1000 pontos. */
    if (lvl_atual != 11) { eggleEstado = 0; eggleChangers = 0; }
    if (lvl_atual == 11 && eggleEstado == 1)
    {
        nurariTimer++;
        inimigosEgleBoca(nurariTimer);
        if (nurariTimer > 30 && (botoes_novos & (BUTTON_A | BUTTON_B | BUTTON_C)))
        {
            static const u16 zeros[40] = { 0 };
            u8 r;
            for (r = 2; r < 14; r++)
                VDP_setTileMapDataRect(BG_B, zeros, 0, r, 40, 1, 40, DMA);
            levelDrawWindow(camX >> 3, camY >> 3, goalVisible);
            dialogoRestaurarSprites();
            eggleEstado = 2;
        }
        return;
    }
    if (lvl_atual == 11 && eggleEstado == 0 && jog.estado != ALEX_MORTO)
    {
        s16 ax11 = pos_px(jog.x), ay11 = pos_px(jog.y);
        if (botoes_novos & BUTTON_B)
        {
            if (ax11 > 1000 && ax11 < 1060 && ay11 < 130) eggleChangers |= 1;
            if (ax11 >= 1060 && ax11 < 1150 && ay11 < 130) eggleChangers |= 2;
        }
        if (eggleChangers == 3)
        {
            static const char *linhasEgle[10] = {
                "THANK YOU, ALEX. THE MOONLIGHT",
                "STONE, NIBANA, IS IN THE NIBANA",
                "KINGDOM. GO QUICKLY, BEFORE THE",
                "GREAT KING JANKEN'S EVIL HAND",
                "REACHES IT. THE ROYAL LETTER IS",
                "INSIDE THIS CASTLE, SO TAKE IT",
                "WITH YOU. AND SAVE EVERYONE.",
                "", "", ""
            };
            if (++nurariTimer >= 64)
            {
                jog.vel_x = 0; jog.vel_y = 0;
                score += 1000;
                inimigosEgleLivre(1);
                nurariDialogo(idiomaJapones ? JP_EGLE : idiomaBrasileiro ? BR_EGLE : idiomaEspanol ? ES_EGLE : idiomaFrances ? FR_EGLE : idiomaItaliano ? IT_EGLE : idiomaDeutsch ? DE_EGLE : linhasEgle);
                eggleEstado = 1;
                nurariTimer = 0;
                return;
            }
        }
        else nurariTimer = 0;
    }

    /* Rei High Stone ($53, tela 2 x=$C0,y=$90): fala
     * kingHighStone/kingHighStoneNoLetter. Na 1a atualizacao do
     * textbox o original ja roda updateEntities e o $53 spawna
     * (entity27): sem carta, fantasma $4F em ($D8,$30) da tela 2
     * -- visivel durante o dialogo, parado (GHOST_IDLE_TIME
     * $80) e perseguindo/mantando depois de fechar; com carta,
     * placa de pedra $52 dado 3 em ($58,$88), pegavel. */
    if (lvl_atual != 14) gameplayResetRei();
    if (lvl_atual == 14 && reiEstado == 1)
    {
        nurariTimer++;
        if (nurariTimer > 30 && (botoes_novos & (BUTTON_A | BUTTON_B | BUTTON_C)))
        {
            static const u16 zeros[40] = { 0 };
            u8 r;
            for (r = 2; r < 14; r++)
                VDP_setTileMapDataRect(BG_B, zeros, 0, r, 40, 1, 40, DMA);
            levelDrawWindow(camX >> 3, camY >> 3, goalVisible);
            dialogoRestaurarSprites();
            reiEstado = 2;
        }
        return;
    }
    if (lvl_atual == 14 && reiEstado == 0 && jog.estado != ALEX_MORTO &&
        pos_px(jog.x) >= 384)
    {
        static const char *linhasRei[10] = {
            "OH, ALEX, FORGIVE ME. THE",
            "MOONLIGHT STONE, NIBANA, HAS",
            "BEEN STOLEN. THE CROWN IS IN",
            "LAKE DEEP. TAKE THIS STONE WITH",
            "YOU.", "", "", "", "", ""
        };
        static const char *linhasReiSemCarta[10] = {
            "I HAVE NO BUSINESS WITH YOU.",
            "LEAVE.",
            "", "", "", "", "", "", "", ""
        };
        jog.vel_x = 0; jog.vel_y = 0;
        nurariDialogo(idiomaJapones ? (jog.tem_carta ? JP_REI : JP_REI_SEM_CARTA) : idiomaBrasileiro ? (jog.tem_carta ? BR_REI : BR_REI_SEM_CARTA) : idiomaEspanol ? (jog.tem_carta ? ES_REI : ES_REI_SEM_CARTA) : idiomaFrances ? (jog.tem_carta ? FR_REI : FR_REI_SEM_CARTA) : idiomaItaliano ? (jog.tem_carta ? IT_REI : IT_REI_SEM_CARTA) : idiomaDeutsch ? (jog.tem_carta ? DE_REI : DE_REI_SEM_CARTA) : (jog.tem_carta ? linhasRei : linhasReiSemCarta));
        /* Depois do quadro: dialogoEsconderSprites esconderia o
         * fantasma, que no original fica visivel ao lado dele. */
        if (!jog.tem_carta)
            fantasmaSpawnExterno(256 + 0xD8, 0x30);
        else if (!jog.tem_placa && !sprPlaca)
        {
            sprPlaca = SPR_addSprite(&spr_enemies, PLACA_X - 8 - camX,
                                     PLACA_Y - 4 - camY + WIN_OFF_Y,
                                     TILE_ATTR(PAL2, 0, 0, 0));
            if (sprPlaca)
                SPR_setAnimAndFrame(sprPlaca, ITEM_PLACA >> 2, ITEM_PLACA & 3);
        }
        reiEstado = 1;
        nurariTimer = 0;
        return;
    }

    if (lvl_atual == 14 && reiEstado == 2 && sprPlaca)
    {
        SPR_setPosition(sprPlaca, PLACA_X - 8 - camX,
                        PLACA_Y - 4 - camY + WIN_OFF_Y);
        SPR_setVisibility(sprPlaca, VISIBLE);
        if (jog.estado != ALEX_MORTO &&
            pos_px(jog.x) < PLACA_X + 16 && pos_px(jog.x) + ALEX_W > PLACA_X &&
            pos_px(jog.y) < PLACA_Y + 16 && pos_px(jog.y) + ALEX_H > PLACA_Y)
        {
            SPR_releaseSprite(sprPlaca); sprPlaca = NULL;
            jog.tem_placa = 1;
            score += 200;
            XGM2_playPCM(sfx_powerup, sizeof(sfx_powerup), SOUND_PCM_CH3);
        }
    }

    if ((botoes_novos & BUTTON_START) && jog.estado != ALEX_MORTO) { showMap(); return; }
    if (((lvl_atual == 2 && pos_px(jog.x) >= 84 && pos_px(jog.x) <= 116) ||
         (lvl_atual == 8 && pos_px(jog.x) >= 28 && pos_px(jog.x) <= 76) ||
         (lvl_atual == 10 && pos_px(jog.x) >= 92 && pos_px(jog.x) <= 140) ||
         (lvl_atual == 6 && pos_px(jog.x) >= 132 && pos_px(jog.x) <= 164) ||
         (lvl_atual == 12 && pos_px(jog.x) >= 316 && pos_px(jog.x) <= 348) ||
         (lvl_atual == 15 && pos_px(jog.x) >= 328 && pos_px(jog.x) <= 343)) &&
        !jog.montado && !jog.voando && jog.no_chao &&
        ((lvl_atual == 12) ? (pos_px(jog.y) >= 46 && pos_px(jog.y) <= 58)
                           : (pos_px(jog.y) >= 130)) &&
        (botoes & BUTTON_UP))
    {
        iniciarEntradaPorta();
        return;
    }

    jogadorUpdate(&jog, botoes, botoes_novos);
    respawnAtualizar(); /* checkpoint/posicao da morte (antes do fantasma subir) */
    /* m391: morto nao reinicia musica da moto (morte por inimigo
     * mantem montado=1; sem a guarda a musica da fase voltava
     * por cima da vinheta de morte). */
    if (jog.estado != ALEX_MORTO)
    {
        if (jog.montado && musicaAtual != 4) tocarMusica(4);
        else if (!jog.montado && musicaAtual == 4) tocarMusica(2);
        /* m398: perder o Peticopter (raio/inimigo/teto/agua) volta
         * p/ a musica da fase; o hit em enemies.c so desligava
         * voando e a do helicoptero seguia tocando a pe. */
        if (!jog.voando && musicaAtual == 8)
            tocarMusica((lvl_atual == 11 || lvl_atual == 16) ? 9 :
                        (jog.na_agua || lvl_atual == 3 || lvl_atual == 5 || lvl_atual == 9) ? 3 : 2);
    }

    /* Coleta saco de dinheiro: varre TODOS os tiles encostados na
     * caixa do Alex/veiculo. So sondar o centro (x+6) fazia o saco
     * encostar na borda/rotor/embaixo do Peticopter e nao pegar
     * (relato do Henrique). Veiculo: sprite em x-8, 32px de largura;
     * caixa x-4..x+20, y..y+32. A pe: 12x24. */
    if (jog.estado != ALEX_MORTO)
    {
        s16 bx0 = pos_px(jog.x) + ((jog.voando || jog.montado || jog.barco) ? -8 : 0);
        s16 bx1 = pos_px(jog.x) + ((jog.voando || jog.montado || jog.barco) ? 23 : ALEX_W - 1);
        s16 by0 = pos_px(jog.y);
        s16 by1 = pos_px(jog.y) + ((jog.voando || jog.montado || jog.barco) ? 32 : ALEX_H - 1);
        s16 tx, ty;
        for (ty = by0 >> 3; ty <= (by1 >> 3); ty++)
            for (tx = bx0 >> 3; tx <= (bx1 >> 3); tx++)
            {
                u8 t = levelTileAt(tx, ty);
                /* Saco de dinheiro: tiles 37/38 (bagOfGold $44A0)
                 * com attr bit6, como o interactWithTileAtOffset
                 * do original (bit6 + tile<$90 = takeMoney indice 0
                 * = 10). O sprite de cenario e o saco grande em
                 * todas as fases: Henrique pediu sprite grande
                 * dando 20 (antes so no Janken). Restringir a
                 * fase 4 (m211)
                 * quebrou os sacos do ceu do Peticopter (fase 5)
                 * e da lancha (River): encostava e nao pegava.
                 * O attr bit6 separa o saco de tile de cenario
                 * com mesmo indice. */
                if ((t == 37 || t == 38) && (levelAttrAt(tx, ty) & 0x40))
                {
                    if (!demoAtiva) jog.dinheiro += 20; /* sprite grande = 20 (pedido do Henrique); demo nao coleta (takeMoney retorna com v_inputFlags $20) */
                    if (jog.dinheiro > 999999) jog.dinheiro = 999999;
                    XGM2_playPCM(sfx_moeda, sizeof(sfx_moeda), SOUND_PCM_CH3);
                    levelBreakMetatile(tx, ty);
                    hudDraw();
                }
            }
    }

    /* Música na água (fase 3: sempre a da água; fase 16: original
     * mantem a do castelo mesmo nadando -- map.asm/lifeLost:
     * ALEX_SWIMING + v_level == $10 -> SOUND_CASTLE_SONG) */
    if (jog.estado != ALEX_MORTO && lvl_atual != 3 && lvl_atual != 16 && jog.na_agua != (musicaAtual == 3))
    {
        if (++timer_agua >= 30) { tocarMusica(jog.na_agua ? 3 : 2); timer_agua = 0; }
    }
    else timer_agua = 0;

    /* Lógica de morte e respawn */
    framesMorte = (jog.estado == ALEX_MORTO) ? (framesMorte + 1) : 0;
    if (framesMorte > 360) jog.morte_sem_fantasma = 1;
    /* m391, original _LABEL_2F41_: espera 30 frames e pede
     * SOUND_DEAD $89, que e musica (handleSong/audioEngine.reset)
     * e substitui a da fase. Aqui a fase para logo antes da
     * vinheta, sem silencio no meio nem musica por cima. */
    if (jog.estado == ALEX_MORTO && jog.timer_morte == 1 && !jog.morte_sem_fantasma)
    {
        XGM2_stop(); XGM2_stopPCM(SOUND_PCM_CH3); musicaAtual = 0;
        XGM2_playPCM(sfx_morte, sizeof(sfx_morte), SOUND_PCM_CH3);
    }
    if (jog.estado == ALEX_MORTO && jog.timer_morte == 29 && jog.morte_sem_fantasma)
    { XGM2_stop(); XGM2_stopPCM(SOUND_PCM_CH3); musicaAtual = 0; }

    if (jog.estado == ALEX_MORTO && jog.timer_morte == 0 &&
        (jog.morte_sem_fantasma || pos_px(jog.y) < camY - 44 || pos_px(jog.y) < 0))
    {
        /* Original lifeLost: morrer na demo volta ao titulo. */
        if (demoAtiva) { showTitle(); return; }
        if (jog.vidas > 0) { jog.vidas--; hudDraw(); }
        if (jog.vidas == 0) { showGameOver(); return; }
        respawnLevel();
    }

    if (pos_px(jog.y) > LEVEL_H_PX && jog.estado != ALEX_MORTO)
    {
        jog.estado = ALEX_MORTO; jog.timer_morte = 60; jog.morte_sem_fantasma = 1;
    }

    /* Mt. Kave: nametable changers ($4B dado 2, colisao) e o
     * bloco invisivel $63. Listas $88 do original decodificadas
     * (destino $C800+linha*64+coluna*2, metatile de fundo):
     * tela 4 (x=$60,y=$A0): remove (112,18),(114,18),(112,20),
     * (114,20) — destinos $CCA0/$CCA4/$CD20/$CD24 da lista $88,
     * abrindo a parede falsa acima do chao (linha 22 fica); tela 6,
     * sobre o quadrado rosa com estrela
     * (x=$B4,y=$58): remove (188,8), o degrau p/ a caixa ? de
     * vida do topo. $63 (tela 3, x=$F0,y=$30, junto da caixa
     * caveira): socar remove (100,16) (_RAM_CC08_ = linha 16,
     * coluna 4 da nametable; tile global 100, teto esquerdo da
     * camara da esfera -- abre a passagem a esquerda dela).
     * Ate a m464 removia (68,16), a bola azul da esquerda:
     * mesma coluna modulo 32, tela errada. */
    if (lvl_atual == 7 && jog.estado != ALEX_MORTO)
    {
        static u8 changerFeito[3] = {0, 0, 0};
        s16 ax7 = pos_px(jog.x), ay7 = pos_px(jog.y);
        if (ax7 < 512) changerFeito[0] = changerFeito[1] = changerFeito[2] = 0;
        /* m464: ativacao igual ao original (video do Henrique
         * t=282): o $4B dado 2 e colisao (nametableChanger.asm
         * @updateCollisionKind -> checkEntityCollision), caixa
         * invisivel 16x16 do descritor null ($6C -> _DATA_91D0_
         * 0,16,0,16) em (864,160), dentro da camara, sobre a
         * lava do canto direito. A parede so abre quando a
         * caixa do Alex (descritor por estado, jogadorCaixaDano)
         * encosta nela -- andando p/ direita no chao da camara
         * depois de pegar a esfera. A m463 alargou p/ queda/
         * topo da parede e abria antes da hora; revertido. */
        s16 cx7, cy7, cw7, ch7;
        jogadorCaixaDano(&jog, &cx7, &cy7, &cw7, &ch7);
        if (!changerFeito[0] && cx7 + cw7 >= 864 && cx7 <= 880 &&
            cy7 + ch7 >= 160 && cy7 <= 176)
        {
            changerFeito[0] = 1;
            levelBreakMetatile(112, 18); levelBreakMetatile(114, 18);
            levelBreakMetatile(112, 20); levelBreakMetatile(114, 20);
            levelDrawWindow(camX >> 3, camY >> 3, goalVisible);
        }
        if (!changerFeito[1] && ax7 + ALEX_W > 1456 && ax7 < 1472 &&
            ay7 + ALEX_H > 80 && ay7 < 112)
        {
            changerFeito[1] = 1;
            levelBreakMetatile(188, 8);
            levelDrawWindow(camX >> 3, camY >> 3, goalVisible);
        }
        /* m464: $63 igual ao original (fotos/video do
         * Henrique): socar a caveira da tela 3 -- o punho
         * (caixa do descritor+4: dir x+15, esq x-7, y+8, 8x8;
         * checkAlexPunchHit) encosta na entidade invisivel
         * 16x16 em (752,48) e o pedaco do teto da camara
         * (100,16) some, abrindo a passagem a esquerda da
         * esfera (foto do Henrique, m465). Antes qualquer soco
         * numa area generosa disparava, e ate a m464 o destino
         * era a bola azul (68,16). */
        if (!changerFeito[2] && jog.socando &&
            ax7 + (jog.olhando_esquerda ? -7 : 15) + 8 >= 752 &&
            ax7 + (jog.olhando_esquerda ? -7 : 15) <= 768 &&
            ay7 + 16 >= 48 && ay7 + 8 <= 64)
        {
            changerFeito[2] = 1;
            levelBreakMetatile(100, 16);
            levelDrawWindow(camX >> 3, camY >> 3, goalVisible);
        }
    }


    /* Janken: nametable changers $4B + listas $88 das telas
     * 4,5,10,11,12,18,25,34 (auditoria m270: faltavam, as
     * paredes/portas dessas areas nunca abriam). Dado 0 = soco
     * no gatilho, dado 2 (tela 12) = encostar. Destinos do
     * original ($C800+linha*64+coluna*2) convertidos p/ tile
     * global; metatile novo da tabela B. m435: tela 37 tem
     * lista $88 mas nenhum $4B no original
     * (jankensCastleScreen37Descriptor) -- a abertura
     * automatica ao entrar (m270) era nossa; removida a
     * pedido do Henrique, parede fechada como no original. Aplica 1x por geracao de dyn
     * tiles (respawn limpa e sobe a geracao); reafirmar todo
     * frame eram ate 56 escritas no VDP/frame = slowdown.
     * m430: changer da tela 34 restaurado (auditoria de
     * segredos): gatilho $4B x=$F4,y=$64 na parede direita,
     * destino bloco quebravel $10 abaixo das caixas ? e
     * acima dos espinhos. Na m278 saiu porque a proximidade
     * generosa fazia o bloco surgir sem socar; agora so o
     * punho exato no gatilho dispara, como o bloco
     * invisivel $17. m431: destino era (170,102) pela
     * conversao direta do $C994 e o bloco surgia no topo;
     * o print do original mostra em (170,114).
     * m432: segredo da tela 25 (sala do dinheiro): gatilho
     * $4B x=$A4,y=$90 no bloquinho baixo estava trocado
     * (912,740) e o destino $C890 convertido direto
     * (104,74) caia em tile vazio no topo -- socar nao
     * abria nada. m434: destino nao e a parede lateral
     * (106,86 da m432, Henrique corrigiu pelo print): o
     * $C890 e endereco de nametable circular (linha 2,
     * coluna 8) e com a camera da tela cai no teto da
     * sala dos sacos em (104,82) -- abre o chao acima
     * dos sacos p/ descer coletando, parede intacta.
     * So o punho exato no bloquinho dispara. */
    if (lvl_atual == 16 && jog.estado != ALEX_MORTO)
    {
        static const s16 trig[8][2] = {
            {772,144},{1268,20},{524,308},{868,352},{1044,228},
            {1012,408},{932,720},{1524,868}};
        static const u8 nchg[8] = {3,1,2,2,1,1,1,1};
        /* Destinos conferidos na lista $88 do original
         * ($C800+linha*64+coluna*2): tela 4 $CB84=(98,14)
         * escada $51 logo a direita do peixinho (estava
         * (96,6), escada flutuando longe -- descendo bugada),
         * tela 5 $CE88: peixe-interruptor faz sumir o
         * bloquinho no chao em (132,22), abrindo a passagem
         * p/ a tela de baixo (Henrique, m291: em (132,26)
         * ja era vazio e nada abria). Tela 11
         * $CC38/$CCB8=
         * (124,40)/(124,42). */
        static const s16 chg[8][3][3] = {
            {{98,14,0x51},{98,16,0x52},{98,18,0x52}},
            {{132,22,0},{0,0,0},{0,0,0}},
            {{88,42,0},{88,44,0},{0,0,0}},
            {{124,40,0},{124,42,0},{0,0,0}},
            {{132,24,0x50},{0,0,0},{0,0,0}},
            {{112,58,0x10},{0,0,0},{0,0,0}},
            {{104,82,0},{0,0,0},{0,0,0}},
            {{170,114,0x10},{0,0,0},{0,0,0}}};
        static const u8 mtTile[5][4] = {
            {0,0,0,0},{0x39,0x3A,0x3B,0x3C},{0x3D,0x3E,0x3E,0x3D},
            {0x3F,0x3F,0x3F,0x3F},{0x3F,0x3F,0x3F,0x3F}};
        static const u8 mtAttr[5][4] = {
            {0,0,0,0},{0xC0,0xC0,0xC0,0xC0},{0x80,0x80,0x80,0x80},
            {0xA0,0xA2,0xA0,0xA2},{0x60,0x62,0x60,0x62}};
        static u16 changerFeito16 = 0, changerAplicado16 = 0;
        static u16 changerGen16 = 0;
        s16 ax16 = pos_px(jog.x), ay16 = pos_px(jog.y);
        u8 ci, cj, ck;
        if (changerGen16 != levelDynGeneration)
        { changerGen16 = levelDynGeneration; changerAplicado16 = 0; }
        if (ax16 < 256 && ay16 > 192 && ay16 < 384)
        { changerFeito16 = 0; changerAplicado16 = 0; }
        for (ci = 0; ci < 8; ci++)
        {
            /* Reset ao sair da tela do gatilho (256x192 do
             * original), no mesmo limite em que as lancas/
             * blocos resetam (enemies.c: centro do Alex).
             * A tela recarrega do mapa e o $4B nasce de novo:
             * a escada do peixinho desativa junto com as
             * lancas e so volta socando o peixe (m296; antes
             * o reset era por distancia 288/224 e a escada
             * ficava ativa ao voltar). */
            if ((changerFeito16 & (1 << ci)) &&
                (((ax16 + 6) >> 8) != (trig[ci][0] >> 8) ||
                 ((ay16 + 12 >= 960) ? 5 : (ay16 + 12 >= 768) ? 4 :
                  (ay16 + 12 >= 576) ? 3 : (ay16 + 12 >= 384) ? 2 :
                  (ay16 + 12 >= 192) ? 1 : 0) !=
                 ((trig[ci][1] >= 960) ? 5 : (trig[ci][1] >= 768) ? 4 :
                  (trig[ci][1] >= 576) ? 3 : (trig[ci][1] >= 384) ? 2 :
                  (trig[ci][1] >= 192) ? 1 : 0)))
            {
                for (cj = 0; cj < nchg[ci]; cj++)
                    for (ck = 0; ck < 4; ck++)
                        levelClearDynTile(chg[ci][cj][0] + (ck & 1),
                                          chg[ci][cj][1] + (ck >> 1));
                changerFeito16 &= ~(1 << ci);
                changerAplicado16 &= ~(1 << ci);
                continue;
            }
            if (!(changerFeito16 & (1 << ci)))
            {
                u8 perto = (ax16 + ALEX_W > trig[ci][0] - 32 /* alcance do soco: encostado na parede ao lado do peixinho o corpo nao chega a -16 */ && ax16 < trig[ci][0] + 32 &&
                            ay16 + ALEX_H > trig[ci][1] - 16 && ay16 < trig[ci][1] + 32);
                s16 punhoX16 = jog.olhando_esquerda ? ax16 - 12 : ax16 + 24;
                u8 punho34 = (botoes_novos & BUTTON_B) &&
                    punhoX16 + 12 > trig[ci][0] - 32 && punhoX16 < trig[ci][0] + 16 && /* alcance do punho original */
                    ay16 + 20 > trig[ci][1] && ay16 + 8 <= trig[ci][1] + 16;
                if ((ci == 4 && perto) ||
                    ((ci == 6 || ci == 7) && punho34) ||
                    (ci != 4 && ci != 6 && ci != 7 && perto && (botoes_novos & BUTTON_B)))
                    changerFeito16 |= (1 << ci);
                else
                    continue;
            }
            /* Longe: nao reaplica. Perto: reaplica (barato, tile
             * igual nao escreve no VDP) p/ caso um reset de bloco
             * tenha limpo o tile do changer. */
            /* Perto do destino tambem reaplica: reset da lanca/
             * bloco ao sair pela escada limpa tiles dinamicos e
             * desativava o peixe (passagem fechava e so reabria
             * voltando ao gatilho). */
            if ((changerAplicado16 & (1 << ci)) &&
                !(ax16 + ALEX_W > trig[ci][0] - 64 && ax16 < trig[ci][0] + 80 &&
                  ay16 + ALEX_H > trig[ci][1] - 64 && ay16 < trig[ci][1] + 80) &&
                !(ax16 + ALEX_W > chg[ci][0][0] * 8 - 64 && ax16 < chg[ci][0][0] * 8 + 80 &&
                  ay16 + ALEX_H > chg[ci][0][1] * 8 - 64 && ay16 < chg[ci][0][1] * 8 + 80))
                continue;
            changerAplicado16 |= (1 << ci);
            for (cj = 0; cj < nchg[ci]; cj++)
            {
                u8 mi = (chg[ci][cj][2] == 0x10) ? 1 : (chg[ci][cj][2] == 0x50) ? 2 :
                        (chg[ci][cj][2] == 0x51) ? 3 : (chg[ci][cj][2] == 0x52) ? 4 : 0;
                for (ck = 0; ck < 4; ck++)
                    levelSetDynTile(chg[ci][cj][0] + (ck & 1),
                                    chg[ci][cj][1] + (ck >> 1),
                                    mtTile[mi][ck], mtAttr[mi][ck]);
            }
        }
    }

    /* m446: changer $4B do bonus da ilha (desc10 do Lake):
     * socar o gatilho em (1728,120) troca as 7 caixas estrela
     * da linha 8 (cols 200,202,204,206,212,214,216) por
     * blocos quebraveis (metatile 3 da tabela A, destinos
     * $CA10..$CA30 da lista $88). Sair da tela gx6 reseta,
     * como os changers do castelo. */
    if (lvl_atual == 4 && bonusIlha && jog.estado != ALEX_MORTO)
    {
        static const s16 colsBonus[7] = {200,202,204,206,212,214,216};
        static u8 changerBonusFeito = 0;
        s16 axB = pos_px(jog.x), ayB = pos_px(jog.y);
        u8 cj, ck;
        if (axB < 1536 || axB >= 1792)
        {
            if (changerBonusFeito)
            {
                for (cj = 0; cj < 7; cj++)
                    for (ck = 0; ck < 4; ck++)
                        levelClearDynTile(colsBonus[cj] + (ck & 1), 8 + (ck >> 1));
                changerBonusFeito = 0;
            }
        }
        else if (!changerBonusFeito)
        {
            s16 punhoXB = jog.olhando_esquerda ? axB - 12 : axB + 24;
            if ((botoes_novos & BUTTON_B) &&
                punhoXB + 12 > 1728 && punhoXB < 1744 &&
                ayB + 20 > 120 && ayB + 8 < 136)
            {
                static const u8 tilesBonus[4] = {9, 10, 11, 12};
                for (cj = 0; cj < 7; cj++)
                    for (ck = 0; ck < 4; ck++)
                        levelSetDynTile(colsBonus[cj] + (ck & 1), 8 + (ck >> 1),
                                        tilesBonus[ck], 224);
                changerBonusFeito = 1;
            }
        }
    }

    /* Bloco invisivel $17 (tela 4 do Janken, entity0x17):
     * invisivel em (808,144); socar nele dispara a armadilha
     * $16 com dado 3 -- o chao cruzado embaixo (tx108-113,
     * ty20-21) abre em 2/4/6 tiles a cada 3 frames, som $A0.
     * Destino do original: de=$A074 (x=$74,y=$A0 da tela).
     * Sair da tela (col3,linha0) reseta, igual as outras. */
    if (lvl_atual == 16 && jog.estado != ALEX_MORTO)
    {
        static u8 inv17Fase = 0; /* 0 parado, 1-3 abrindo, 4 aberto */
        static u8 inv17Timer = 0;
        s16 ax17 = pos_px(jog.x), ay17 = pos_px(jog.y);
        if (((ax17 + 6) >> 8) != 3 || ay17 + 12 >= 192)
        {
            if (inv17Fase)
            {
                s16 tx, ty;
                for (ty = 20; ty <= 21; ty++)
                    for (tx = 108; tx <= 113; tx++)
                        levelClearDynTile(tx, ty);
                inv17Fase = 0;
            }
        }
        else if (inv17Fase == 0)
        {
            s16 punhoX = jog.olhando_esquerda ? ax17 - 12 : ax17 + 24;
            if ((botoes_novos & BUTTON_B) &&
                punhoX + 12 > 808 && punhoX < 824 &&
                ay17 + 20 > 144 && ay17 + 8 < 160)
            {
                inv17Fase = 1;
                inv17Timer = 1;
                /* m445: sem som (quebrar era inventado). */
            }
        }
        else if (inv17Fase <= 3 && --inv17Timer == 0)
        {
            s16 tx = 111 - inv17Fase, dx;
            for (dx = 0; dx < 2 * inv17Fase; dx++)
            {
                levelSetDynTile(tx + dx, 20, 0, 0);
                levelSetDynTile(tx + dx, 21, 0, 0);
            }
            inv17Fase++;
            inv17Timer = 3;
        }
    }

    /* Bloco caveira */
    {
        u8 t = levelTileAt((pos_px(jog.x) + 6) >> 3, (pos_px(jog.y) + 24) >> 3);
        if (t >= 29 && t <= 32)
        {
            if (timerCaveira > 0) timerCaveira--;
            else { timerCaveira = 128; fantasmaSpawnExterno(pos_px(jog.x), pos_px(jog.y) + 24); }
        }
        else timerCaveira = 0;
    }

    /* Polvo (original): matar os segmentos do tentaculo derrota o
     * polvo; no 1o, segurar baixo na boca do vaso desce pela
     * passagem secreta (area de baixo, saida no onigiri de la). */
    if (lvl_atual == 3)
    {
        static u8 polvoLimpo[2] = {0, 0};
        static u8 baixoCount = 0;
        u8 k;
        for (k = 0; k < 2; k++)
        {
            if (inimigosPolvoRestante(k) > 0) polvoLimpo[k] = 0;
            else if (!polvoLimpo[k])
            {
                /* Cabeca em tx 46..49 (1o) / 140..143 (2o), ty 17..21:
                 * 17..19 viram agua, 20..21 ficam o pote vazio. */
                s16 bx = k ? 140 : 46;
                s16 tx, ty;
                polvoLimpo[k] = 1;
                for (ty = 17; ty <= 19; ty++)
                    for (tx = bx; tx < bx + 4; tx++)
                        levelBreakTile(tx, ty);
                levelOctopusEmptyPot(k);
                /* Original octopusArm: SOUND_BOSS_DEFEATED $95 e
                 * entityPoints do $24 = 600 (m445; era 1000 sem
                 * som). Segmentos nao pontuam (ver inimigosPontos). */
                if (!demoAtiva) score += 600;
                XGM2_playPCM(sfx_chefe_derrotado, sizeof(sfx_chefe_derrotado), SOUND_PCM_CH3);
                levelDrawWindow(camX >> 3, camY >> 3, goalVisible);
            }
        }
        if (polvoLimpo[0] && pos_px(jog.x) > 340 && pos_px(jog.x) < 400 &&
            pos_px(jog.y) > 100 && pos_px(jog.y) < 176)
        {
            /* Segurar baixo na boca do vaso (nao so apertar 2x):
             * ~15 frames descendo sobre o vaso entra na secreta. */
            if (botoes & BUTTON_DOWN)
            {
                if (++baixoCount >= 15)
                {
                    baixoCount = 0;
                    /* Entrada da secreta: desce pelo vaso e aparece
                     * no topo do labirinto (video 0:49), peixes
                     * pequenos na tela. x relativo ao vaso (~128). */
                    jog.x = ((pos_t)1144) << 8;
                    jog.y = ((pos_t)196) << 8;
                    jog.vel_x = 0; jog.vel_y = 0;
                    secretaAtiva = 1;
                    cameraReset();
                    /* Limpa o plano: sem isto sobravam blocos/
                     * tentaculo da parte de cima nas linhas fora
                     * da janela, no topo da secreta. */
                    VDP_clearPlane(BG_A, TRUE);
                    levelDrawWindow(camX >> 3, camY >> 3, goalVisible);
                }
            }
            else baixoCount = 0;
        }
        else baixoCount = 0;
        if (pos_px(jog.x) + ALEX_W > 1504 && pos_px(jog.y) > 180 &&
            pos_px(jog.y) < 240)
        {
            /* Saida da secreta (original entity $4C invisivel no
             * topo direito da tela da rampa, desc8 x$F0 y$00; sem
             * onigiri ali): abre a area bonus da ilha, comecando
             * na piramide de caixas (video 1:04). */
            bonusIlha = 1;
            /* Direto p/ a ilha do ceu, sem tela de transicao. */
            startLevel(4, 0);
            return;
        }
    }

    /* Na secreta o Alex nao volta nadando p/ a parte de cima. */
    if (lvl_atual == 3 && secretaAtiva && pos_px(jog.y) < 190)
        jog.y = ((pos_t)190) << 8;
    cameraUpdate();
    if (lvl_atual == 2 && pos_px(jog.x) < camX) jog.x = ((pos_t)camX) << 8;
    /* Bonus da ilha: nao volta p/ as telas normais da ilha. */
    if (lvl_atual == 4 && bonusIlha && pos_px(jog.x) < 1288)
        jog.x = ((pos_t)1288) << 8;
    /* Ilha normal termina na caverna/onigiri: nao entra nas telas
     * do bonus andando p/ a direita. */
    if (lvl_atual == 4 && !bonusIlha && pos_px(jog.x) > 1240)
        jog.x = ((pos_t)1240) << 8;
    ctx = camX >> 3; cty = camY >> 3;
    levelScrollWindow(ctx, cty, goalVisible);
    /* Scroll so no VBlank (m352/m353): escrito no main, no
     * inicio do VBlank, antes do flush de DMA. As variantes
     * VSync daqui enfileiravam o mesmo valor p/ o
     * SYS_doVBlankProcess reescrever depois -- fila/DMA a toa
     * todo frame (m377, slowdown do jogo todo); removidas, o
     * main escreve BG_A e BG_B (fase 3) direto. */

    levelAnimateTiles();
    {
        u8 evAgua = levelUpdateJankenWater(pos_px(jog.x), pos_px(jog.y));
        if (evAgua == 1)
        {
            XGM2_playPCMEx(sfx_agua_descendo, sizeof(sfx_agua_descendo),
                           SOUND_PCM_CH2, 0, FALSE, TRUE);
            somAguaJanken = 1;
        }
        else if ((evAgua == 2 || jog.estado == ALEX_MORTO) && somAguaJanken)
        {
            XGM2_stopPCM(SOUND_PCM_CH2);
            somAguaJanken = 0;
        }
    }
    inimigosUpdate(&jog, camX, camY, &score);
    /* Urso derrotado: onigiri surge onde ele morreu. */
    if (lvl_atual == 8 && !goalVisible && inimigosUrsoMorto())
    {
        inimigosUrsoPos(&lvl_goal_x, &lvl_goal_y);
        goalVisible = 1;
    }
    alexSpriteUpdate();
    goalSpriteUpdate();
    /* Sala do Janken: antes da batalha quem esta ali e a menina
     * (original updateBattleInit: data 0/1 usa
     * characterSpriteDescriptor; so troca p/ jankenSpriteDescriptor
     * em updateBattleLoadOpponentTilesAndShowTextbox1, quando ele
     * comeca a falar). Aqui o gatilho da batalha e chegar perto:
     * menina visivel ao entrar na sala, vira Janken e fala. */
    if (lvl_atual == 16 && goalVisible)
    {
        s16 mx = lvl_goal_x - camX;
        s16 my = lvl_goal_y - 4 - camY + WIN_OFF_Y; /* pes (sprite y+28) no chao da arena y368, mesmo nivel do Alex; -8 flutuava 4px */
        if (!sprMenina)
        {
            sprMenina = SPR_addSprite(&spr_lora, mx, my, TILE_ATTR(PAL2, 0, 0, 0));
            if (sprMenina) SPR_setAnimAndFrame(sprMenina, 0, 1); /* normal */
        }
        if (sprMenina)
        {
            SPR_setPosition(sprMenina, mx, my);
            SPR_setVisibility(sprMenina,
                (mx > -32 && mx < 320 && my > -32 && my < 224) ? VISIBLE : HIDDEN);
        }
    }
    else if (sprMenina) { SPR_releaseSprite(sprMenina); sprMenina = NULL; }
    hudDraw();

    if (goalVisible && ((pos_px(jog.x) < lvl_goal_x + 20 && pos_px(jog.x) + ALEX_W > lvl_goal_x - 4 &&
        pos_px(jog.y) < lvl_goal_y + 20 && pos_px(jog.y) + ALEX_H > lvl_goal_y - 4) ||
        (lvl_atual == 5 && pos_px(jog.x) < 4052 && pos_px(jog.x) + ALEX_W > 4028 &&
         pos_px(jog.y) < 244 && pos_px(jog.y) + ALEX_H > 220) ||
        (lvl_atual == 9 && pos_px(jog.x) < 4020 && pos_px(jog.x) + ALEX_W > 3996 &&
         pos_px(jog.y) < 292 && pos_px(jog.y) + ALEX_H > 268)))
    {
        if (lvl_atual == 2 || lvl_atual == 7 || lvl_atual == 10 || lvl_atual == 11 || lvl_atual == 12 || lvl_atual == 15 || lvl_atual == 16)
        {
            if (sprMenina) { SPR_releaseSprite(sprMenina); sprMenina = NULL; }
            showBatalha(); /* menina vira Janken e comeca a falar */
        }
        else if (lvl_atual == 17 && craggEtapa == 0)
        {
            /* Buraco do merman ($4C dado 0): desce p/ a sala
             * azul da porta. ⚠️ Excecao do Henrique (m476/m477):
             * Alex surge na altura maxima da tela (x=$70,
             * y=367: desenho no topo, camY=384, WIN_OFF_Y=16)
             * e cai ate o chao (y=520), pois veio de cima.
             * No original (bonus/handleInterrupt.asm) ele nasce
             * direto no chao em x=$70, y=$A0. Respawn/checkpoint
             * da sala continua no chao, como o original. */
            craggEtapa = 1;
            goalVisible = 0;
            craggTeleport(112, 367);
            jog.no_chao = 0; /* cai ate o chao da sala */
        }
        else
        {
            if (!demoAtiva) score += 1000; /* riceBall SCORE_1000; demo nao pontua */
            goalVisible = 0;
            goalSpriteUpdate();
            hudDraw();
            timer_fim = 30;
            estado = ESTADO_FIM_FASE;
        }
    }
}
