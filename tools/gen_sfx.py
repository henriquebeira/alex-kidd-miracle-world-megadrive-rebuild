#!/usr/bin/env python3
"""Gera os SFX do bracelete (Power Bracelet) como WAV PCM 8 bits mono
13300 Hz — o formato que o rescomp/XGM2 espera.

AVISO: estes dois sons sao GERADOS (sintetizados), nao conversoes do
PSG do original — como o sfx_moeda.wav (dois tons, m15). A conversao
real de SOUND_POWERUP e SOUND_SHOCK_WAVE do original e trabalho do
Marco 5 (audio completo). O volume segue o padrao do projeto: pico
-6 dB (amplitude 0,5), 1 unidade = 2 dB (passo do PSG do SMS).

  sfx_powerup.wav: arpejo ascendente de 4 notas (C5 E5 G5 C6),
    0,09 s cada — o jingle de pegar/usar um item no original
    (SOUND_POWERUP, $A3), que toca ao coletar o bracelete/vida e ao
    usa-lo no mapa.
  sfx_onda.wav: tom descendente 1200 -> 250 Hz com ruido, 0,25 s —
    a onda de choque do bracelete (SOUND_SHOCK_WAVE, $A4), que o
    original dispara junto com a onda (baserom _LABEL_48C5_).

Uso: python3 tools/gen_sfx.py [dir_saida]  (padrao: res/)
"""
import math
import os
import random
import struct
import sys
import wave

SR = 13300
AMP = 0.5  # pico -6 dB


def write_wav(path, samples):
    with wave.open(path, 'wb') as w:
        w.setnchannels(1)
        w.setsampwidth(1)  # 8 bits, unsigned
        w.setframerate(SR)
        w.writeframes(bytes(int(max(0, min(255, 128 + 127 * s)))
                            for s in samples))
    print('  %s (%d amostras, %.2f s)' % (path, len(samples),
                                          len(samples) / SR))


def square(freq, n, decay=True):
    out = []
    phase = 0.0
    for i in range(n):
        phase += freq / SR
        if phase >= 1.0:
            phase -= 1.0
        v = AMP if phase < 0.5 else -AMP
        if decay:
            v *= (1.0 - i / n) ** 0.5
        out.append(v)
    return out


def powerup():
    notes = [523.25, 659.25, 783.99, 1046.50]  # C5 E5 G5 C6
    out = []
    for f in notes:
        out.extend(square(f, int(0.09 * SR)))
    return out


def onda():
    n = int(0.25 * SR)
    out = []
    phase = 0.0
    rnd = random.Random(42)
    for i in range(n):
        t = i / n
        freq = 1200.0 * (250.0 / 1200.0) ** t  # 1200 -> 250 Hz
        phase += freq / SR
        if phase >= 1.0:
            phase -= 1.0
        v = (AMP * 0.7 if phase < 0.5 else -AMP * 0.7)
        v += (rnd.random() * 2 - 1) * AMP * 0.3
        v *= (1.0 - t) ** 1.5
        out.append(v)
    return out


def morte():
    # Jingle descendente (SOUND_DEAD, $89): 4 notas caindo.
    notes = [659.25, 523.25, 392.00, 261.63]  # E5 C5 G4 C4
    out = []
    for f in notes:
        out.extend(square(f, int(0.14 * SR)))
    return out


def main():
    outdir = sys.argv[1] if len(sys.argv) > 1 else os.path.join(
        os.path.dirname(os.path.dirname(os.path.abspath(__file__))), 'res')
    os.makedirs(outdir, exist_ok=True)
    write_wav(os.path.join(outdir, 'sfx_powerup.wav'), powerup())
    write_wav(os.path.join(outdir, 'sfx_onda.wav'), onda())
    write_wav(os.path.join(outdir, 'sfx_morte.wav'), morte())


if __name__ == '__main__':
    main()
