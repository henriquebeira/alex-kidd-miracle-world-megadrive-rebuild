# SGDK v2.00 — caminho ajustado na hora do build.
# Workarounds conhecidos (ver README.md): sem -flto (libmd-nolto.a) e
# -Wl,--build-id=none. Ver ~/workspace/rom-test/makefile.nolto como referência.
GDK ?= /home/hatch/workspace/rom-test/sgdk
include $(GDK)/makefile.gen
