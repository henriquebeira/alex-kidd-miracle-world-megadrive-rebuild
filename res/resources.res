# res/resources.res - dados gerados por tools/extract.py a partir de lhsazevedo/akmw.
# TILESET com opt NONE: cada tile e unico, os indices do level1_data.h valem.
TILESET ts_mt1 "tiles_mt1.png" NONE NONE
TILESET ts_mt2 "tiles_mt2.png" NONE NONE
SPRITE spr_alex "alex.png" 4 4 FAST 0
SPRITE spr_enemies "enemies.png" 4 4 FAST 0
# Tela de titulo original (tools/title.py): 320x224, 16 cores, PAL0.
IMAGE img_titulo "title_screen.png" FAST
# Tela de mapa/pausa original (tools/map.py): pergaminho do mundo
# (mapParchmentColumns + tiles_map), 320x224, 14 cores, PAL0.
IMAGE img_mapa "map_screen.png" FAST
# Seta do mapa (tiles_arrow): 16x16, indices da paleta de sprites
# (branco 1, contorno preto 6) p/ usar PAL2, como no original.
# Os numeros do SPRITE sao o tamanho do frame em tiles: 2 2 = 16x16
# (com "1 1" o rescomp gerava um sprite 8x8 e so o canto da seta
# aparecia).
SPRITE spr_seta "map_arrow.png" 2 2 FAST 0
# Icone de vidas do mapa: tiles do 1up (_DATA_17191_, os mesmos do
# item de vida extra), 16x16, PAL2.
SPRITE spr_cabeca "alex_head.png" 2 2 FAST 0
# Texto "Score" do rodape do mapa (tiles_pauseScoreText): 32x8,
# branco indice 1, PAL2.
SPRITE spr_score "score_text.png" 4 1 FAST 0
# Digitos do rodape do mapa (tiles_numbers 1bpp): 10 frames 8x8,
# branco indice 1, PAL2.
SPRITE spr_digitos "digits.png" 1 1 FAST 0
# Itens da caixa "?" (tools/items.py, tiles reais do original):
# grade 4x2 de frames 32x32 (ancora (8,8); shockwave 8x8 em (12,12)):
# linha 0: bracelete, vida extra, fantasma esq. 0, fantasma esq. 1
# linha 1: fantasma dir. 0, fantasma dir. 1, shockwave dir., shockwave esq.
# PAL2 (mesma paleta dos inimigos: no original, Alex, inimigos e itens
# compartilham os mesmos 16 cores de sprite).
SPRITE spr_items "items.png" 4 4 FAST 0
# Icone do bracelete no mapa (tools/items.py): tiles_alexStates
# [0,1,2,2 espelhado] com a paleta de SPRITES do menu de pausa,
# mapeada p/ a paleta do mapa (PAL0), identico ao bracelete em jogo.
SPRITE spr_icone_bracelete "bracelet_icon.png" 2 2 FAST 0
SPRITE spr_icone_po "po_icon.png" 2 2 FAST 0
# Musicas do original (VGM; o repo antigo ja as tinha como .vgm).
XGM2 musica_titulo "musica_titulo.vgm"
XGM2 musica_fase1 "musica_fase.vgm"
XGM2 musica_agua "underwater.vgm"
XGM2 musica_moto "musica_moto.vgm"
# SFX REAIS do original (PCM 8 bits 13300 Hz), renderizados por
# tools/psg_render.py a partir dos dados e do motor de som do
# disassembly (PSG SN76489): pulo $91, soco $8A, quebrar $8C,
# moeda $8E, powerup $8F, onda $A4, morte $89.
WAV sfx_pulo "sfx_pulo.wav" PCM
WAV sfx_soco "sfx_soco.wav" PCM
WAV sfx_quebrar "sfx_quebrar.wav" PCM
WAV sfx_moeda "sfx_moeda.wav" PCM
WAV sfx_powerup "sfx_powerup.wav" PCM
WAV sfx_onda "sfx_onda.wav" PCM
WAV sfx_morte "sfx_morte.wav" PCM
WAV sfx_splash "sfx_splash.wav" PCM
WAV sfx_bolhas "sfx_bolhas.wav" PCM
WAV sfx_fumaca "sfx_fumaca.wav" PCM
WAV sfx_texto "sfx_texto.wav" PCM
# Interior da loja (tools/shop.py): variantes conforme itens vendidos
# (0=Sukopako, 1=bracelete, 2=po de teleporte).
IMAGE img_loja0 "shop_0.png" FAST
IMAGE img_loja1 "shop_1.png" FAST
IMAGE img_loja2 "shop_2.png" FAST
IMAGE img_loja3 "shop_3.png" FAST
IMAGE img_loja4 "shop_4.png" FAST
IMAGE img_loja5 "shop_5.png" FAST
IMAGE img_loja6 "shop_6.png" FAST
IMAGE img_loja7 "shop_7.png" FAST
# Alex comendo onigiri (tela de inicio de fase, tools/map.py)
IMAGE img_comendo0 "alex_comendo0.png" FAST
IMAGE img_comendo1 "alex_comendo1.png" FAST
XGM2 musica_inicio "musica_inicio.vgm"
XGM2 musica_gameover "musica_gameover.vgm"
XGM2 musica_janken "musica_janken.vgm"
IMAGE img_gooseka_danca0 "gooseka_danca0.png" FAST
IMAGE img_gooseka_danca1 "gooseka_danca1.png" FAST
IMAGE img_gooseka_conta0 "gooseka_conta0.png" FAST
IMAGE img_gooseka_conta1 "gooseka_conta1.png" FAST
IMAGE img_gooseka_throw0 "gooseka_throw0.png" FAST
IMAGE img_gooseka_throw1 "gooseka_throw1.png" FAST
IMAGE img_gooseka_throw2 "gooseka_throw2.png" FAST
IMAGE img_alex_throw0 "alex_throw0.png" FAST
IMAGE img_alex_throw1 "alex_throw1.png" FAST
IMAGE img_alex_throw2 "alex_throw2.png" FAST
WAV sfx_batalha_perdida "sfx_batalha_perdida.wav" PCM
WAV sfx_janken_conta "sfx_janken_conta.wav" PCM
WAV sfx_janken_joga "sfx_janken_joga.wav" PCM
IMAGE img_nuvem "nuvem.png" FAST
SPRITE spr_mao0 "mao0.png" 3 3 FAST 0
SPRITE spr_mao1 "mao1.png" 3 3 FAST 0
SPRITE spr_mao2 "mao2.png" 3 3 FAST 0
IMAGE img_alex_idle "alex_idle.png" FAST
IMAGE img_titulo_logo "title_logo.png" FAST
IMAGE img_tampa "tampa.png" FAST
IMAGE img_titulo_stage0 "title_stage0.png" FAST
IMAGE img_titulo_stage1 "title_stage1.png" FAST
IMAGE img_titulo_stage2 "title_stage2.png" FAST
IMAGE img_titulo_stage3 "title_stage3.png" FAST
IMAGE img_titulo_stage4 "title_stage4.png" FAST
IMAGE img_titulo_stage5 "title_stage5.png" FAST
SPRITE spr_debris "debris.png" 1 1 FAST 0
SPRITE spr_fumaca "fumaca.png" 3 3 FAST 0
SPRITE spr_alex_nado_soco "alex_nado_soco.png" 5 4 FAST 0
SPRITE spr_icone_sunstone "sunstone_icon.png" 2 2 NONE 0

