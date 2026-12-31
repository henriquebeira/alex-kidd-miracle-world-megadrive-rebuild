#!/usr/bin/env python3
"""Empacota a ROM final: preenche ate 2 MB, confere o fim declarado no
cabecalho (0x1FFFFF) e recalcula o checksum (soma 16 bits de 0x200 ao fim).

Sem isto o arquivo sai com o tamanho cru do linker (1,75 MB) e o
EverDrive/loader mostra tamanho errado (m454-m458); o checksum tambem
ja saiu divergente quando calculado numa ROM anterior ao rebuild final
(m451+). Rodar sempre depois do build, antes de zipar.
Uso: python3 tools/pack_rom.py [rom.bin] [saida.zip]
"""
import os
import stat
import struct
import sys
import zipfile

SIZE = 0x200000  # 2 MB
NAME = "Alex Kidd in Miracle World (BR) [Mega Drive 1.1].bin"

src = sys.argv[1] if len(sys.argv) > 1 else "out/rom.bin"
dst = sys.argv[2] if len(sys.argv) > 2 else None

data = bytearray(open(src, "rb").read())
assert len(data) <= SIZE, f"ROM maior que 2 MB: {len(data)}"
data.extend(b"\x00" * (SIZE - len(data)))

end, = struct.unpack(">I", data[0x1A4:0x1A8])
assert end == SIZE - 1, f"fim declarado no cabecalho: {end:#x}, esperado {SIZE-1:#x}"

chk = sum(struct.unpack(">%dH" % ((SIZE - 0x200) // 2),
                        data[0x200:])) & 0xFFFF
struct.pack_into(">H", data, 0x18E, chk)
# No CI o SGDK roda em container (root) e out/rom.bin nasce sem escrita
# p/ o usuario do runner (Actions #141: Permission denied). Tenta soltar
# a escrita; se o dono for outro usuario, o workflow precisa de
# `sudo chown -R` em out/ apos o docker (ver build.yml).
try:
    os.chmod(src, os.stat(src).st_mode | stat.S_IWUSR)
except OSError:
    pass
with open(src, "wb") as f:
    f.write(data)
print(f"{src}: {len(data)} bytes, fim {end:#x}, checksum {chk:04x}")

if dst:
    with zipfile.ZipFile(dst, "w", zipfile.ZIP_DEFLATED) as z:
        z.writestr(NAME, bytes(data))
    print(f"{dst}: so a ROM ({NAME})")
