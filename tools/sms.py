"""Parser genérico dos arquivos .asm do disassembly lhsazevedo/akmw.

Cada bloco de dados tem um comentário com o endereço ROM, ex.:
  ; Data from 18022 to 18076 (85 bytes)
  _DATA_18022_:
  .db $13 $00 $82 ...
  ; Pointer Table from 18000 to 18003 (2 entries)
  _DATA_18000_:
  .dw _DATA_18006_ _DATA_1800C_

parse_asm(path) -> (labels, mem)
  labels: nome -> endereço
  mem: endereço -> byte (int) ou ('lbl', nome) para referências .dw a labels
"""
import re


def parse_asm(path, consts=None):
    """consts: dict nome->valor para tokens simbólicos em .db (ex.: ENTITY_X)."""
    labels = {}
    mem = {}
    cur_addr = None
    with open(path) as f:
        for line in f:
            m = re.search(r'; (?:Data|Pointer Table) from ([0-9A-Fa-f]+) to ([0-9A-Fa-f]+)', line)
            if m:
                cur_addr = int(m.group(1), 16)
            m0 = re.search(r'; Data at ([0-9A-Fa-f]+) \(', line)
            if m0:
                cur_addr = int(m0.group(1), 16)
            m2 = re.match(r'^([A-Za-z_][\w]*):\s*$', line.strip())
            if m2 and cur_addr is not None:
                labels[m2.group(1)] = cur_addr
            m3 = re.match(r'^\s*\.db\s+(.+?)\s*$', line.split(';', 1)[0])
            if m3 and cur_addr is not None:
                for t in re.split(r'[,\s]+', m3.group(1)):
                    if not t:
                        continue
                    if t.startswith('$'):
                        mem[cur_addr] = int(t[1:], 16)
                        cur_addr += 1
                    elif t.startswith('-$'):
                        mem[cur_addr] = (-int(t[2:], 16)) & 0xFF
                        cur_addr += 1
                    elif t.startswith('"'):
                        for ch in t.strip('"'):
                            mem[cur_addr] = ord(ch)
                            cur_addr += 1
                    elif consts and t in consts:
                        mem[cur_addr] = consts[t]
                        cur_addr += 1
                    else:
                        raise ValueError('token .db nao suportado: %r (%s)' % (t, path))
            m4 = re.match(r'^\s*\.dw\s+(.+?)\s*$', line.split(';', 1)[0])
            if m4 and cur_addr is not None:
                for t in re.split(r'[,\s]+', m4.group(1)):
                    if not t:
                        continue
                    if t.startswith('$'):
                        v = int(t[1:], 16)
                        mem[cur_addr] = v & 0xFF
                        mem[cur_addr + 1] = (v >> 8) & 0xFF
                    else:
                        mem[cur_addr] = ('lbl_lo', t)
                        mem[cur_addr + 1] = ('lbl_hi', t)
                    cur_addr += 2
            m5 = re.match(r'^\s*\.dsb\s+(\d+)\s*,\s*\$([0-9A-Fa-f]+)', line.split(';', 1)[0])
            if m5 and cur_addr is not None:
                for _ in range(int(m5.group(1))):
                    mem[cur_addr] = int(m5.group(2), 16)
                    cur_addr += 1
    return labels, mem


def resolve_labels(labels, mem):
    """Resolve referências ('lbl_lo'/'lbl_hi', nome) em mem para o ponteiro
    Z80 de 16 bits que o ROM guardaria: banco = offset // 0x4000,
    ponteiro = 0x8000 + (offset % 0x4000)."""
    out = {}
    for addr, v in mem.items():
        if isinstance(v, tuple):
            off = labels[v[1]]
            z80 = 0x8000 + (off % 0x4000)
            out[addr] = (z80 & 0xFF) if v[0] == 'lbl_lo' else ((z80 >> 8) & 0xFF)
        else:
            out[addr] = v
    return out


def z80_to_file(ptr, bank):
    """Converte um ponteiro Z80 ($8000-$BFFF) no banco dado para offset de ROM."""
    return (bank & 0x1F) * 0x4000 + (ptr - 0x8000)


def rw(mem, addr):
    return mem[addr] | (mem[addr + 1] << 8)


def xrle(data):
    """RLE do original (tools/level-viewer/rle.js): byte 0 = fim;
    bit7=1 -> copia os próximos (byte&0x7F) bytes literais;
    bit7=0 -> repete o próximo byte (byte&0x7F) vezes."""
    ptr = 0
    dest = []
    while True:
        if data[ptr] == 0:
            return dest
        seqlen = data[ptr] & 0x7F
        if data[ptr] & 0x80:
            dest.extend(data[ptr + 1:ptr + 1 + seqlen])
            ptr += seqlen + 1
        else:
            dest.extend([data[ptr + 1]] * seqlen)
            ptr += 2
