# SGDK v2.00 — build com os workarounds conhecidos (ver README.md):
# sem -flto (libmd.a pré-compilado tem bytecode LTO de GCC < 10 e o GCC 13
# recusa) e -Wl,--build-id=none (o linker do Ubuntu injeta .note.gnu.build-id
# que colide com .text no md.ld). Usa ~/workspace/rom-test/makefile.nolto.
GDK ?= /home/hatch/workspace/rom-test/sgdk
include /home/hatch/workspace/rom-test/makefile.nolto

# O makefile.nolto nao inclui os .d (#-include $(DEPS) comentado):
# mudar um header (ex.: campo novo em Jogador, m451) nao recompilava
# quem inclui o header, misturando offsets de struct entre objetos
# -- Unmapped 80DAB8 ao voar na Fathom 2 (m452). Header mudou,
# recompila tudo.
$(OBJS): $(wildcard src/*.h) $(wildcard res/*.h)
