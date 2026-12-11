#!/usr/bin/env python3
"""Gera src/demo1_data.h a partir de demo1Input (demo da fase 2,
Alex de moto): pares (duracao, botoes SMS), 0 = fim."""
import os
import re

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ORIG = os.path.join(ROOT, 'akmw_orig', 'src')
JOY = {'JOY_UP': 1, 'JOY_DOWN': 2, 'JOY_LEFT': 4, 'JOY_RIGHT': 8,
       'JOY_FIREA': 16, 'JOY_FIREB': 32}


def main():
    with open(os.path.join(ORIG, 'data', 'demoInputEntries.asm')) as f:
        txt = f.read()
    sec = txt.split('demo1Input:')[1].split('demo2Input:')[0]
    data = []
    for line in sec.splitlines():
        m = re.match(r'\.db\s+\$([0-9A-Fa-f]+)\s+(.+)$', line.strip())
        if not m:
            continue
        data.append(int(m.group(1), 16))
        expr = m.group(2).strip().strip('()')
        v = 0
        for t in expr.split('|'):
            t = t.strip()
            v |= int(t[1:], 16) if t.startswith('$') else JOY[t]
        data.append(v)
    out = os.path.join(ROOT, 'src', 'demo1_data.h')
    with open(out, 'w') as f:
        f.write('/* Gerado por tools/demo.py: demo1Input do original\n')
        f.write(' * (pares duracao/botoes SMS, 0 = fim). */\n')
        f.write('static const u8 demo1Input[%d] = {\n' % len(data))
        for j in range(0, len(data), 16):
            f.write('    ' + ', '.join('0x%02X' % b
                                       for b in data[j:j + 16]) + ',\n')
        f.write('};\n')
    print('  src/demo1_data.h: %d bytes, %d frames'
          % (len(data), sum(data[0::2])))


if __name__ == '__main__':
    main()
