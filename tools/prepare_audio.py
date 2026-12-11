#!/usr/bin/env python3
"""Prepara os SFX do rebuild de Alex Kidd para Mega Drive.

Os SFX do XGM2 sao PCM 8 bits mono 13300 Hz sem controle de volume no
driver (nao existe API de volume PCM no XGM2) — o volume tem que ser
gravado nas amostras. Este script normaliza cada SFX original para um
pico de referencia e aplica o ajuste pedido, em duas passadas com ffmpeg:

  1. mede o pico do original reamostrado para 13300 Hz mono;
  2. aplica o ganho necessario e grava o .wav final com `-c:a pcm_u8`
     (nunca `-sample_fmt u8`: o ffmpeg do runner da Action rejeita,
     "Specified sample format u8 is not supported by the pcm_s16le
     encoder", exit 234).

Unidade de volume: 1 unidade = 2 dB, o passo de volume do PSG do SMS,
o hardware original. Referencia comum: pico -6 dB.
  pulo:    -6 dB + 1 unidade = -4 dB (subir uma unidade)
  soco:    -6 dB - 1 unidade = -8 dB (diminuir uma unidade)
  quebrar: -6 dB (referencia, sem ajuste)

Uso:
  python3 tools/prepare_audio.py <pulo_orig.wav> <soco_orig.wav> \
      <quebrar_orig.wav> [dir_saida]
O diretorio de saida padrao e res/.

Motivo do ajuste: a conversao antiga nao aplicava ganho nenhum, e os
originais tem picos muito diferentes (pulo -28,4 dB, soco -25,3 dB,
quebrar -19,3 dB). Depois da conversao sem ganho o pulo ficou ~26 dB
mais baixo que o soco — era essa a diferenca que o Henrique ouviu.
"""
import os
import re
import subprocess
import sys

# (nome, pico alvo em dB)
SFX = [
    ("pulo", -4.0),
    ("soco", -8.0),
    ("quebrar", -6.0),
]

OUT_NAMES = {
    "pulo": "sfx_pulo.wav",
    "soco": "sfx_soco.wav",
    "quebrar": "sfx_quebrar.wav",
}


def ffmpeg(args):
    r = subprocess.run(["ffmpeg", "-v", "error"] + args,
                       capture_output=True, text=True)
    if r.returncode != 0:
        raise RuntimeError("ffmpeg falhou (%s): %s" % (args, r.stderr.strip()))
    return r


def peak_db(path):
    """Pico (max_volume) do arquivo reamostrado para 13300 Hz mono."""
    r = subprocess.run(
        ["ffmpeg", "-v", "info", "-i", path, "-ar", "13300", "-ac", "1",
         "-af", "volumedetect", "-f", "null", "-"],
        capture_output=True, text=True)
    m = re.search(r"max_volume:\s*(-?[0-9.]+|-\s*inf)\s*dB", r.stderr)
    if not m:
        raise RuntimeError("nao consegui medir o pico de %s:\n%s"
                           % (path, r.stderr))
    v = m.group(1).replace(" ", "")
    if v == "-inf":
        raise RuntimeError("%s esta em silencio" % path)
    return float(v)


def main():
    if len(sys.argv) < 4:
        print(__doc__)
        print("uso: %s <pulo_orig.wav> <soco_orig.wav> <quebrar_orig.wav> "
              "[dir_saida]" % sys.argv[0], file=sys.stderr)
        return 2
    inputs = dict(zip(["pulo", "soco", "quebrar"], sys.argv[1:4]))
    outdir = sys.argv[4] if len(sys.argv) > 4 else "res"
    os.makedirs(outdir, exist_ok=True)

    for name, target in SFX:
        src = inputs[name]
        dst = os.path.join(outdir, OUT_NAMES[name])
        pico_orig = peak_db(src)
        ganho = target - pico_orig
        ffmpeg(["-y", "-i", src, "-ar", "13300", "-ac", "1",
                "-af", "volume=%.2fdB" % ganho, "-c:a", "pcm_u8", dst])
        pico_final = peak_db(dst)
        print("%-8s pico orig %6.1f dB -> ganho %+6.2f dB -> pico final %6.1f dB "
              "(alvo %5.1f dB)  %s" % (name, pico_orig, ganho, pico_final,
                                       target, dst))
        if abs(pico_final - target) > 0.7:
            print("AVISO: pico final de %s fora da tolerancia de 0,7 dB"
                  % name, file=sys.stderr)
            return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
