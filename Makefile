# SGDK v2.00 — build com os workarounds conhecidos (ver README.md):
# sem -flto (libmd.a pré-compilado tem bytecode LTO de GCC < 10 e o GCC 13
# recusa) e -Wl,--build-id=none (o linker do Ubuntu injeta .note.gnu.build-id
# que colide com .text no md.ld). Usa ~/workspace/rom-test/makefile.nolto.
GDK ?= /home/hatch/workspace/rom-test/sgdk
include /home/hatch/workspace/rom-test/makefile.nolto
