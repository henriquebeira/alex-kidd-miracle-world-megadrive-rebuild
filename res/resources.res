# res/resources.res - dados gerados por tools/extract.py a partir de lhsazevedo/akmw.
# TILESET com opt NONE: cada tile e unico, os indices do level1_data.h valem.
TILESET ts_mt1 "tiles_mt1.png" NONE NONE
TILESET ts_mt2 "tiles_mt2.png" NONE NONE
TILESET ts_mt3 "tiles_mt3.png" NONE NONE
TILESET ts_mt4 "tiles_mt4.png" NONE NONE
TILESET ts_mt5 "tiles_mt5.png" NONE NONE
TILESET ts_mt6 "tiles_mt6.png" NONE NONE
TILESET ts_mt7 "tiles_mt7.png" NONE NONE
TILESET ts_mt8 "tiles_mt8.png" NONE NONE
TILESET ts_mt9 "tiles_mt9.png" NONE NONE
TILESET ts_mt10 "tiles_mt10.png" NONE NONE
TILESET ts_mt11 "tiles_mt11.png" NONE NONE
TILESET ts_mt12 "tiles_mt12.png" NONE NONE
TILESET ts_mt14 "tiles_mt14.png" NONE NONE
TILESET ts_mt15 "tiles_mt15.png" NONE NONE
TILESET ts_mt16 "tiles_mt16.png" NONE NONE
TILESET ts_mt17 "tiles_mt17.png" NONE NONE
SPRITE spr_bear "bear40.png" 5 8 NONE 0
SPRITE spr_monkey "monkey.png" 4 4 NONE 0
SPRITE spr_ox "ox.png" 6 4 FAST 0
SPRITE spr_alex "alex.png" 4 4 FAST 0
SPRITE spr_enemies "enemies.png" 4 4 FAST 0
SPRITE spr_plant "plant.png" 4 6 NONE 0
SPRITE spr_cloud "cloud.png" 4 22 NONE 0
# Tela de titulo original (tools/title.py): 320x224, 16 cores, PAL0.
IMAGE img_titulo "title_screen.png" NONE
# Tela de mapa/pausa original (tools/map.py): pergaminho do mundo
# (mapParchmentColumns + tiles_map), 320x224, 14 cores, PAL0.
IMAGE img_mapa "map_screen.png" NONE
# Seta do mapa (tiles_arrow): 16x16, indices da paleta de sprites
# (branco 1, contorno preto 6) p/ usar PAL2, como no original.
# Os numeros do SPRITE sao o tamanho do frame em tiles: 2 2 = 16x16
# (com "1 1" o rescomp gerava um sprite 8x8 e so o canto da seta
# aparecia).
SPRITE spr_seta "map_arrow.png" 2 2 FAST 0
# Castelo vermelho do Janken no mapa (tools/map.py): entidade $58 do
# original, sprite 32x24 separado do pergaminho, so da fase 16 em
# diante (v_level >= $10), PAL2.
SPRITE spr_castelo_mapa "map_castle.png" 4 3 FAST 0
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
SPRITE spr_icone_capsula "icone_capsula.png" 2 2 FAST 0
SPRITE spr_icone_capsula_b "icone_capsula_b.png" 2 2 FAST 0
SPRITE spr_barreira_capsula_b "barreira_capsula_b.png" 4 4 FAST 0
# Capsula A arremessada + mini Alexes (tools/capsule_a.py): tiles
# reais _DATA_16FB1_/_DATA_1DCC9_ com indices da paleta de sprites
# do jogo (PAL1), nao os do icone do mapa. Mini: linha 0 direita,
# linha 1 esquerda, 2 quadros de corrida cada.
SPRITE spr_capsula_a "capsula_a.png" 2 2 FAST 0
SPRITE spr_mini_alex "mini_alex.png" 2 2 FAST 0
SPRITE spr_icone_telepatia "icone_telepatia.png" 2 2 FAST 0
SPRITE spr_icone_bastao "icone_bastao.png" 2 2 FAST 0
SPRITE spr_icone_placa "icone_placa.png" 2 2 FAST 0
IMAGE img_placa_closeup "placa_closeup.png" NONE
# Musicas do original (VGM; o repo antigo ja as tinha como .vgm).
XGM2 musica_titulo "musica_titulo.vgm"
XGM2 musica_fase1 "musica_fase.vgm"
XGM2 musica_agua "underwater.vgm"
XGM2 musica_moto "musica_moto.vgm"
XGM2 musica_peticopter "musica_peticopter.vgm"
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
WAV sfx_tiro "sfx_tiro.wav" PCM
WAV sfx_tiro_impacto "sfx_tiro_impacto.wav" PCM
WAV sfx_morte "sfx_morte.wav" PCM
WAV sfx_splash "sfx_splash.wav" PCM
WAV sfx_bolhas "sfx_bolhas.wav" PCM
WAV sfx_folha "sfx_folha.wav" PCM
WAV sfx_raio "sfx_raio.wav" PCM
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
XGM2 musica_castelo "musica_castelo.vgm"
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
WAV sfx_cabeca_chefe "sfx_cabeca_chefe.wav" PCM
WAV sfx_acerto_chefe "sfx_acerto_chefe.wav" PCM
WAV sfx_bengala "sfx_bengala.wav" PCM
WAV sfx_po_ativo "sfx_po_ativo.wav" PCM
WAV sfx_agua_descendo "sfx_agua_descendo.wav" PCM
WAV sfx_urso_golpe "sfx_urso_golpe.wav" PCM
WAV sfx_chefe_derrotado "sfx_chefe_derrotado.wav" PCM
WAV sfx_queda "sfx_queda.wav" PCM
WAV sfx_chao_abre "sfx_chao_abre.wav" PCM
WAV sfx_caixa_estrela "sfx_caixa_estrela.wav" PCM
WAV sfx_capsula_lanca "sfx_capsula_lanca.wav" PCM
WAV sfx_mini_nasce "sfx_mini_nasce.wav" PCM
WAV sfx_mini_mergulha "sfx_mini_mergulha.wav" PCM
WAV sfx_orbe_janken "sfx_orbe_janken.wav" PCM
WAV sfx_bloco_desce "sfx_bloco_desce.wav" PCM
IMAGE img_nuvem "nuvem.png" FAST
SPRITE spr_mao0 "mao0.png" 3 3 FAST 0
SPRITE spr_mao1 "mao1.png" 3 3 FAST 0
SPRITE spr_mao2 "mao2.png" 3 3 FAST 0
IMAGE img_alex_idle "alex_idle.png" FAST
IMAGE img_titulo_logo "title_logo.png" NONE
# Easter egg do titulo (Y 8x): imagem enviada pelo Henrique, 320x224, 16 cores.
# NONE: 701 tiles descompactados (22 KB) nao cabem no heap p/ unpack LZ4W.
IMAGE img_titulo_patrine "title_patrine.png" NONE
IMAGE img_tampa "tampa.png" NONE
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
SPRITE spr_icone_moonstone "moonstone_icon.png" 2 2 NONE 0

SPRITE spr_icone_moto "moto_icon.png" 4 4 FAST 0
SPRITE spr_gooseka "gooseka_sheet.png" 6 5 FAST 0
SPRITE spr_chokkinna "chokkinna_sheet.png" 6 5 FAST 0
SPRITE spr_parplin "parplin_sheet.png" 6 5 FAST 0
SPRITE spr_janken "janken_sheet.png" 6 6 NONE 0
SPRITE spr_alex_batalha "alex_batalha_sheet.png" 6 4 FAST 0
SPRITE spr_saint_nurari "saint_nurari.png" 4 4 NONE 0
SPRITE spr_sunstone_item "sunstone_item.png" 4 4 NONE 0
SPRITE spr_lora "lora.png" 4 4 NONE 0
SPRITE spr_orbe_janken "orbe_janken.png" 4 4 NONE 0
SPRITE spr_moonstone_item "moonstone_item.png" 4 4 NONE 0
SPRITE spr_coroa "coroa.png" 4 4 NONE 0
XGM2 musica_final "musica_final.vgm"
SPRITE spr_peticopter "peticopter.png" 4 4 NONE 0
IMAGE img_shop6_0 "shop6_0.png" FAST
IMAGE img_shop6_1 "shop6_1.png" FAST
IMAGE img_shop6_2 "shop6_2.png" FAST
IMAGE img_shop6_3 "shop6_3.png" FAST
IMAGE img_shop6_4 "shop6_4.png" FAST
IMAGE img_shop6_5 "shop6_5.png" FAST
IMAGE img_shop6_6 "shop6_6.png" FAST
IMAGE img_shop6_7 "shop6_7.png" FAST
IMAGE img_shop8_0 "shop8_0.png" FAST
IMAGE img_shop8_1 "shop8_1.png" FAST
IMAGE img_shop8_2 "shop8_2.png" FAST
IMAGE img_shop8_3 "shop8_3.png" FAST
IMAGE img_shop8_4 "shop8_4.png" FAST
IMAGE img_shop8_5 "shop8_5.png" FAST
IMAGE img_shop8_6 "shop8_6.png" FAST
IMAGE img_shop8_7 "shop8_7.png" FAST
IMAGE img_shop10_0 "shop10_0.png" FAST
IMAGE img_shop10_1 "shop10_1.png" FAST
IMAGE img_shop10_2 "shop10_2.png" FAST
IMAGE img_shop10_3 "shop10_3.png" FAST
IMAGE img_shop10_4 "shop10_4.png" FAST
IMAGE img_shop10_5 "shop10_5.png" FAST
IMAGE img_shop10_6 "shop10_6.png" FAST
IMAGE img_shop10_7 "shop10_7.png" FAST
IMAGE img_shop12_0 "shop12_0.png" FAST
IMAGE img_shop12_1 "shop12_1.png" FAST
IMAGE img_shop12_2 "shop12_2.png" FAST
IMAGE img_shop12_3 "shop12_3.png" FAST
IMAGE img_shop12_4 "shop12_4.png" FAST
IMAGE img_shop12_5 "shop12_5.png" FAST
IMAGE img_shop12_6 "shop12_6.png" FAST
IMAGE img_shop12_7 "shop12_7.png" FAST
IMAGE img_shop15_0 "shop15_0.png" FAST
IMAGE img_shop15_1 "shop15_1.png" FAST
IMAGE img_shop15_2 "shop15_2.png" FAST
IMAGE img_shop15_3 "shop15_3.png" FAST
IMAGE img_shop15_4 "shop15_4.png" FAST
IMAGE img_shop15_5 "shop15_5.png" FAST
IMAGE img_shop15_6 "shop15_6.png" FAST
IMAGE img_shop15_7 "shop15_7.png" FAST
