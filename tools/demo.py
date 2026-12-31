#!/usr/bin/env python3
"""Gera src/demo_data.h com as 4 demos do original
(demo1..4Input, fases 2..5): pares (duracao, botoes SMS),
0 = fim. Sequencia: engine/states/demo/update.asm."""
import os
import re

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ORIG = os.path.join(ROOT, 'akmw_orig', 'src')
JOY = {'JOY_UP': 1, 'JOY_DOWN': 2, 'JOY_LEFT': 4, 'JOY_RIGHT': 8,
       'JOY_FIREA': 16, 'JOY_FIREB': 32}


def valor(tok):
    v = 0
    for t in tok.strip('()').split('|'):
        t = t.strip()
        v |= int(t[1:], 16) if t.startswith('$') else JOY[t]
    return v


def main():
    with open(os.path.join(ORIG, 'data', 'demoInputEntries.asm')) as f:
        txt = f.read()
    demos = []
    for n in range(1, 5):
        sec = txt.split('demo%dInput:' % n)[1]
        if n < 4:
            sec = sec.split('demo%dInput:' % (n + 1))[0]
        data = []
        for line in sec.splitlines():
            line = line.strip()
            if line.startswith('.db'):
                resto = line[3:].strip()
                if 'JOY_' in resto:
                    dur, inp = resto.split(None, 1)
                    data += [valor(dur), valor(inp.replace(' ', ''))]
                else:
                    data += [valor(t) for t in resto.split()]
        assert data[-1] == 0, (n, len(data))
        demos.append(data)
    out = os.path.join(ROOT, 'src', 'demo_data.h')
    with open(out, 'w') as f:
        f.write('/* Gerado por tools/demo.py: demo1..4Input do original\n')
        f.write(' * (pares duracao/botoes SMS, 0 = fim; fases 2..5). */\n')
        for n, data in enumerate(demos, 1):
            f.write('static const u8 demo%dInput[%d] = {\n' % (n, len(data)))
            for j in range(0, len(data), 16):
                f.write('    ' + ', '.join('0x%02X' % b
                                           for b in data[j:j + 16]) + ',\n')
            f.write('};\n')
        f.write('static const u8 *const demoInputs[4] = {\n')
        f.write('    demo1Input, demo2Input, demo3Input, demo4Input\n};\n')
        f.write('static const u8 demoFases[4] = { 2, 3, 4, 5 };\n')
    for n, data in enumerate(demos, 1):
        print('  demo%d: %d bytes, %d frames' % (n, len(data), sum(data[0::2])))


if __name__ == '__main__':
    main()
