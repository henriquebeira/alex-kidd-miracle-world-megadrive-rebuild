# res/resources.res - dados gerados por tools/extract.py a partir de lhsazevedo/akmw.
# TILESET com opt NONE: cada tile e unico, os indices do level1_data.h valem.
TILESET ts_mt1 "tiles_mt1.png" NONE NONE
SPRITE spr_alex "alex.png" 4 4 FAST 0
SPRITE spr_enemies "enemies.png" 4 4 FAST 0
# Tela de titulo original (tools/title.py): 320x224, 16 cores, PAL0.
IMAGE img_titulo "title_screen.png" FAST
# Musicas do original (VGM; o repo antigo ja as tinha como .vgm).
XGM2 musica_titulo "title_music.vgm"
XGM2 musica_fase1 "main_theme.vgm"
XGM2 musica_agua "underwater.vgm"
# SFX (PCM 8 bits 13300 Hz; pulo convertido de sfx_pulo_curto_orig.wav).
WAV sfx_pulo "sfx_pulo.wav" PCM
WAV sfx_soco "sfx_soco.wav" PCM
WAV sfx_quebrar "sfx_quebrar.wav" PCM
