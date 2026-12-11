#!/usr/bin/env python3
"""Renderiza os SFX REAIS de Alex Kidd in Miracle World a partir dos
dados e da semantica do motor de som original (lhsazevedo/akmw:
src/audio.asm, src/audio/e0Handlers.asm, src/audio/soundHandlers.asm,
src/data/audio.asm).

Em vez de sintetizar sons parecidos, este script interpreta o motor:
7 canais de software, instrucoes de nota/duracao, comandos $E0-$F1,
envelopes de volume/pitch (nibbles), slide de pitch (flag 5), modo de
frequencia crua (flag 3) e canal de ruido (comando $E3). A saida e a
sequencia de escritas no PSG (SN76489) a 60 Hz, renderizada para WAV
PCM 8 bits mono 13300 Hz (formato do rescomp/XGM2).

Os volumes relativos entre os SFX sao os do original; o conjunto e
escalado para pico -6 dB (padrao do projeto).

Uso: python3 tools/psg_render.py [dir_saida]  (padrao: res/)
"""
import math
import os
import struct
import re
import sys
import wave

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from sms import parse_asm, resolve_labels

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ORIG = os.path.join(ROOT, 'akmw_orig', 'src')
SR = 13300
PSG_CLOCK = 3579545.0  # NTSC
FPS = 60.0

# Tabela "sounds" de src/audio.asm (indice = soundControl - $81).
SOUNDS = [
    'songIntro', 'songDefault', 'songUnderwater', 'songCastle_DATA_A57D_',
    'songBike_DATA_A57D_', 'songLevelStarting', 'songBattle',
    'songPeticopter', 'songDead',
    '_DATA_AC81_', '_DATA_AC9B_', '_DATA_ACB2_', '_DATA_ACC9_',
    '_DATA_ACE1_', '_DATA_AD02_', '_DATA_AD1E_', '_DATA_AD2C_',
    '_DATA_AD46_', '_DATA_AD8D_', '_DATA_ADA7_', '_DATA_ADCC_',
    '_DATA_AE59_', '_DATA_AE7F_', '_DATA_AEA3_', '_DATA_AEB3_',
    '_DATA_AECC_', '_DATA_AEE3_', '_DATA_AEFA_', '_DATA_AF14_',
    '_DATA_AF36_', '_DATA_AF6D_', '_DATA_AF84_', '_DATA_AFBD_',
    '_DATA_AFCA_', '_DATA_AFE9_', '_DATA_B034_', '_DATA_B04D_',
    '_DATA_B062_', '_DATA_B076_', '_DATA_B090_', '_DATA_B0AA_',
    '_DATA_B0BE_', '_DATA_B0DD_', '_DATA_B0F4_', '_DATA_B11D_',
    '_DATA_B16F_', '_DATA_B189_', '_DATA_B1D4_',
]

# Nomes de saida por soundControl (constants/audio.asm).
OUTPUTS = {
    0x89: 'sfx_morte',        # SOUND_DEAD (jingle)
    0x8A: 'sfx_soco',         # SOUND_PUNCH
    0x8B: 'sfx_fumaca',       # SOUND_SMOKE_PUFF
    0x8C: 'sfx_quebrar',      # SOUND_BLOCK
    0x8E: 'sfx_moeda',        # SOUND_COINS
    0x8F: 'sfx_powerup',      # SOUND_POWERUP
    0x91: 'sfx_pulo',         # SOUND_JUMP
    0x92: 'sfx_splash',       # SOUND_SPLASH
    0x97: 'sfx_bolhas',       # SOUND_MERMAN_BUBBLES
    0xA3: 'sfx_caixa_estrela',  # SOUND_STAR_BOX
    0xA4: 'sfx_onda',         # SOUND_SHOCK_WAVE
    0x94: 'sfx_texto',        # SOUND_TEXTBOX
    0x93: 'sfx_batalha_perdida',  # SOUND_BATTLE_LOST
    0xAD: 'sfx_janken_conta',     # SOUND_JANKEN_COUNT
    0xAE: 'sfx_janken_joga',      # SOUND_JANKEN_THROW
}


def load_data():
    labels, mem = {}, {}
    # Constantes de nota (noteB5 = 39 | $80) de constants/audio.asm.
    consts = {}
    with open(os.path.join(ORIG, 'constants', 'audio.asm')) as f:
        for line in f:
            m = re.match(r'(note\w+)\s*=\s*(\d+)\s*\|\s*\$80', line)
            if m:
                consts[m.group(1)] = int(m.group(2)) | 0x80
    # So data/audio.asm: os SFX e os jingles ficam la. songIntro e
    # songDefault (musicas, ja tocadas via VGM) usam labels anonimos
    # do WLA que o parser nao trata.
    for path in ['data/audio.asm']:
        l, m = parse_asm(os.path.join(ORIG, path), consts)
        labels.update(l)
        mem.update(m)
    # songIntro/songDefault (INCLUDE no topo de data/audio.asm, logo
    # antes de songUnderwater em $A3BD): parser proprio com enderecos
    # sequenciais terminando em $A3BD, labels anonimos do WLA (-, --)
    # e expressoes PSG_CONTROL_LATCH | PSG_CHANNEL_x.
    consts.update({'PSG_CONTROL_LATCH': 0x80, 'PSG_CHANNEL_0': 0,
                   'PSG_CHANNEL_1': 0x20, 'PSG_CHANNEL_2': 0x40,
                   'PSG_CHANNEL_3': 0x60})
    songs = []
    for name in ['songIntro', 'songDefault']:
        with open(os.path.join(ORIG, 'data', 'audio',
                               name + '.asm')) as f:
            songs.append(f.read())
    def song_size(txt):
        n = 0
        for line in txt.splitlines():
            code = line.split(';', 1)[0].strip()
            if code.startswith('.db '):
                n += len([t for t in re.split(r'[,\s]+', code[4:])
                          if t and t != '|'])
                # expressao A | B conta 1 byte, nao 3 tokens
                n -= code.count('|')
            elif code.startswith('.dw '):
                n += 2 * len([t for t in re.split(r'[,\s]+', code[4:])
                              if t])
        return n
    addr = 0xA3BD - sum(song_size(t) for t in songs)
    anon = []  # enderecos dos labels anonimos, em ordem
    for txt in songs:
        for line in txt.splitlines():
            code = line.split(';', 1)[0].strip()
            m = re.match(r'^([A-Za-z_]\w*):$', code)
            if m:
                labels[m.group(1)] = addr
                continue
            if code in ('-:', '--:'):
                anon.append(addr)
                continue
            if code.startswith('.db '):
                rest = code[4:]
                if '|' in rest:
                    v = 0
                    for t in rest.split('|'):
                        v |= consts[t.strip()]
                    mem[addr] = v
                    addr += 1
                    continue
                for t in re.split(r'[,\s]+', rest):
                    if not t:
                        continue
                    if t.startswith('$'):
                        mem[addr] = int(t[1:], 16)
                    elif t.startswith('-$'):
                        mem[addr] = (-int(t[2:], 16)) & 0xFF
                    else:
                        mem[addr] = consts[t]
                    addr += 1
            elif code.startswith('.dw '):
                for t in re.split(r'[,\s]+', code[4:]):
                    if not t:
                        continue
                    if t.startswith('$'):
                        v = int(t[1:], 16)
                        mem[addr] = v & 0xFF
                        mem[addr + 1] = (v >> 8) & 0xFF
                    elif t in ('-', '--'):
                        # WLA: - = label anonimo anterior,
                        # -- = o anterior a esse
                        v = anon[-len(t)]
                        mem[addr] = v & 0xFF
                        mem[addr + 1] = (v >> 8) & 0xFF
                    else:
                        mem[addr] = ('lbl_lo', t)
                        mem[addr + 1] = ('lbl_hi', t)
                    addr += 2
    assert addr == 0xA3BD, hex(addr)
    mem = resolve_labels(labels, mem)
    # noteFrequencies (src/audio/notes.asm): .dw em ordem.
    freqs = []
    with open(os.path.join(ORIG, 'audio', 'notes.asm')) as f:
        txt = f.read()
    for m in re.finditer(r'\.dw\s+\$([0-9A-Fa-f]+)', txt):
        freqs.append(int(m.group(1), 16))
    return labels, mem, freqs


class Channel:
    def __init__(self):
        self.flags = 0
        self.hw = 0
        self.duration = 0
        self.ptr = 0
        self.transpose = 0
        self.pitch_env = 0
        self.vol_env = 0
        self.volume = 0
        self.note_duration = 1
        self.play_duration = 0
        self.vol_env_counter = 0
        self.pitch_env_counter = 0
        self.note_freq = 0
        self.freq_to_write = 0
        self.note_freq2 = 0
        self.volume_to_write = 0x0F
        self.counters = [0] * 9
        self.stack = []


class Engine:
    def __init__(self, labels, mem, freqs):
        self.labels = labels
        self.mem = mem
        self.freqs = freqs
        self.channels = [Channel() for _ in range(7)]
        self.psg_writes = []  # bytes escritos no frame atual
        # Tabelas de envelopes (ponteiros Z80; dados no banco 2,
        # offset de arquivo == endereco Z80).
        self.vol_envs = self._env_table('envelopes')
        self.pitch_envs = self._env_table('pitchEnvelopes')

    def _env_table(self, label):
        base = self.labels[label]
        out = []
        for i in range(18):
            ptr = self.mem[base + 2 * i] | (self.mem[base + 2 * i + 1] << 8)
            out.append(ptr)
        return out

    def byte(self, addr):
        return self.mem.get(addr, 0)

    def word(self, addr):
        return self.byte(addr) | (self.byte(addr + 1) << 8)

    def start_sound(self, sound_id):
        """Inicializa os canais do som (realHandleSong): [count]
        [9 bytes/canal]. Offline, sem musica tocando, o slot e a
        prioridade do handler nao importam."""
        data = self.labels[SOUNDS[sound_id - 0x81]]
        count = self.byte(data)
        data += 1
        for i in range(count):
            ch = self.channels[i]
            ch.flags = self.byte(data)
            ch.hw = self.byte(data + 1)
            ch.duration = self.byte(data + 2)
            ch.ptr = self.word(data + 3)
            ch.transpose = self.byte(data + 5)
            if ch.transpose >= 0x80:
                ch.transpose -= 256
            ch.pitch_env = self.byte(data + 6)
            ch.vol_env = self.byte(data + 7)
            ch.volume = self.byte(data + 8)
            ch.note_duration = 1
            ch.play_duration = 0
            ch.vol_env_counter = 0
            ch.pitch_env_counter = 0
            ch.note_freq = 0
            ch.freq_to_write = 0
            ch.note_freq2 = 0
            ch.counters = [0] * 9
            ch.stack = []
            data += 9

    def active(self):
        return any(ch.flags & 0x80 for ch in self.channels)

    # ---- envelopes (aritmetica literal do Z80) ----
    def apply_volume_envelope(self, ch):
        env = self.vol_envs[ch.vol_env - 1]
        while True:
            counter = ch.vol_env_counter
            byte = self.byte(env + (counter >> 1))
            if counter & 1:
                # jr c, ++ : usa o byte inteiro
                ch.vol_env_counter = (counter + 1) & 0xFF
                a = (byte | 0xF0)
                s = a + ch.volume + 1
                if s < 0x100:
                    ch.volume_to_write = 0x0F
                else:
                    ch.volume_to_write = (~(s & 0xFF)) & 0x0F
                return
            a = ((byte >> 4) | (byte << 4)) & 0xFF  # rrca x4
            if a == 0:
                ch.vol_env_counter = 0
                continue
            if a == 0x10:
                ch.vol_env_counter = (counter - 1) & 0xFF
                continue
            if a == 0x20:
                ch.volume_to_write = 0x0F
                return
            if a == 0x30:
                ch.vol_env_counter = self.byte(env + (counter >> 1) + 1)
                continue
            ch.vol_env_counter = (counter + 1) & 0xFF
            s = (a | 0xF0) + ch.volume + 1
            if s < 0x100:
                ch.volume_to_write = 0x0F
            else:
                ch.volume_to_write = (~(s & 0xFF)) & 0x0F
            return

    def apply_pitch_envelope(self, ch, base_freq):
        env = self.pitch_envs[ch.pitch_env - 1]
        while True:
            counter = ch.pitch_env_counter
            byte = self.byte(env + (counter >> 1))
            if counter & 1:
                ch.pitch_env_counter = (counter + 1) & 0xFF
                offset = (~byte) & 0x0F
                ch.freq_to_write = (base_freq + offset) & 0xFFFF
                return
            a = ((byte >> 4) | (byte << 4)) & 0xFF
            if a == 0:
                ch.pitch_env_counter = 0
                continue
            if a == 0x10:
                ch.pitch_env_counter = (counter - 1) & 0xFF
                continue
            if a == 0x20:
                return  # freq_to_write mantem o valor anterior
            if a == 0x30:
                ch.pitch_env_counter = self.byte(env + (counter >> 1) + 1)
                continue
            ch.pitch_env_counter = (counter + 1) & 0xFF
            offset = (~a) & 0x0F
            ch.freq_to_write = (base_freq + offset) & 0xFFFF
            return

    # ---- instrucoes do canal ----
    def read_instruction(self, ch):
        """Le comandos ate uma nota/duracao. Retorna False se o
        canal terminou (E2/EF/F0)."""
        while True:
            byte = self.byte(ch.ptr)
            ch.ptr += 1
            if byte >= 0xE0:
                if not self.command(ch, byte):
                    return False
                continue
            if ch.flags & 0x08:
                # Frequencia crua: high, low [, high2, low2], duracao
                ch.note_freq = (byte << 8) | self.byte(ch.ptr)
                ch.ptr += 1
                if ch.flags & 0x20:
                    ch.note_freq2 = (self.byte(ch.ptr) << 8) | \
                        self.byte(ch.ptr + 1)
                    ch.ptr += 2
                dur = self.byte(ch.ptr)
                ch.ptr += 1
                ch.note_duration = dur * ch.duration
            elif byte < 0x80:
                # So duracao (mantem a frequencia anterior)
                ch.note_duration = byte * ch.duration
            else:
                idx = byte - 0x80
                if idx != 0:
                    idx = (idx + ch.transpose) & 0xFF
                ch.note_freq = self.freqs[idx] if idx < len(self.freqs) else 0
                if ch.flags & 0x20:
                    b2 = self.byte(ch.ptr)
                    ch.ptr += 1
                    idx2 = (b2 - 0x80 + ch.transpose) & 0xFF
                    ch.note_freq2 = self.freqs[idx2] \
                        if idx2 < len(self.freqs) else 0
                    dur = self.byte(ch.ptr)
                    ch.ptr += 1
                    ch.note_duration = dur * ch.duration
                else:
                    nxt = self.byte(ch.ptr)
                    if nxt < 0x80:
                        ch.ptr += 1
                        ch.note_duration = nxt * ch.duration
                    # senao mantem a duracao anterior
            ch.vol_env_counter = 0
            ch.pitch_env_counter = 0
            ch.play_duration = 0
            return True

    def command(self, ch, byte):
        cmd = byte & 0x1F
        if cmd == 0x00:    # E0 duracao (multiplicador)
            ch.duration = self.byte(ch.ptr)
            ch.ptr += 1
        elif cmd == 0x01:  # E1 volume
            ch.volume = self.byte(ch.ptr)
            ch.ptr += 1
        elif cmd in (0x02, 0x0F, 0x10):  # E2/EF/F0 fim do canal
            if cmd == 0x10:
                ch.ptr += 1
            ch.flags = 0
            self.psg_writes.append((ch.hw + 0x10) | 0x0F)
            return False
        elif cmd == 0x03:  # E3 controle de ruido
            param = self.byte(ch.ptr)
            ch.ptr += 1
            self.psg_writes.append(param | 0xE0)
            if param & 0x03 == 0x03:
                ch.flags &= ~0x40
            else:
                ch.flags |= 0x40
        elif cmd == 0x04:  # E4 envelope de volume
            ch.vol_env = self.byte(ch.ptr)
            ch.ptr += 1
        elif cmd == 0x05:  # E5 salto
            ch.ptr = self.word(ch.ptr)
        elif cmd == 0x06:  # E6 slide ligado
            ch.flags |= 0x20
        elif cmd == 0x07:  # E7 slide desligado
            ch.flags &= ~0x20
        elif cmd == 0x08:  # E8 frequencia crua ligada
            ch.flags |= 0x08
        elif cmd == 0x09:  # E9 frequencia crua desligada
            ch.flags &= ~0x08
        elif cmd == 0x0A:  # EA chamada
            addr = self.word(ch.ptr)
            ch.stack.append(ch.ptr + 2)
            ch.ptr = addr
        elif cmd == 0x0B:  # EB retorno
            ch.ptr = ch.stack.pop()
        elif cmd == 0x0C:  # EC loop
            idx = self.byte(ch.ptr)
            count = self.byte(ch.ptr + 1)
            if ch.counters[idx] == 0:
                ch.counters[idx] = count
            ch.counters[idx] -= 1
            if ch.counters[idx] != 0:
                ch.ptr = self.word(ch.ptr + 2)
            else:
                ch.ptr += 4
        elif cmd == 0x0D:  # ED envelope de pitch
            ch.pitch_env = self.byte(ch.ptr)
            ch.ptr += 1
        elif cmd == 0x0E:  # EE transposicao
            ch.transpose += self.byte(ch.ptr)
            if ch.transpose >= 0x80:
                ch.transpose -= 256
            ch.ptr += 1
        elif cmd == 0x11:  # F1 troca p/ musica da agua (so em musicas)
            pass
        return True

    # ---- um frame do motor ----
    def run_frame(self):
        self.psg_writes = []
        for ch in self.channels:
            if ch.flags & 0x80:
                self.run_channel(ch)
        return self.psg_writes

    def run_channel(self, ch):
        ch.play_duration += 1
        if ch.play_duration == ch.note_duration:
            if not self.read_instruction(ch):
                return
        if ch.note_freq == 0:
            ch.volume_to_write = 0x0F
            self.write_volume(ch)
            return
        if ch.flags & 0x20:
            # Slide de note_freq para note_freq2 (_LABEL_9B21)
            diff = ch.note_freq2 - ch.note_freq
            low = diff & 0xFF
            a = low if low < 0x80 else (256 - low) & 0xFF
            hl = a * (ch.play_duration & 0xFF)
            e = (ch.note_duration - 1) & 0xFF
            q = self.div_9eba(hl, e) if e else 0
            offset = -q if diff < 0 else q
            ch.freq_to_write = (ch.note_freq + offset) & 0xFFFF
            if ch.pitch_env:
                self.apply_pitch_envelope(ch, ch.freq_to_write)
        elif ch.pitch_env:
            self.apply_pitch_envelope(ch, ch.note_freq)
        else:
            ch.freq_to_write = ch.note_freq
        # Volume
        if ch.vol_env:
            self.apply_volume_envelope(ch)
        else:
            ch.volume_to_write = (~ch.volume) & 0x0F
        if ch.flags & 0x40:
            self.write_volume(ch)
            return
        hw = ch.hw
        if hw == 0xE0:
            hw = 0xC0  # ruido com taxa do canal de tom 2
        self.psg_writes.append(hw | (ch.freq_to_write & 0x0F))
        x = ((ch.freq_to_write & 0xF0) | (ch.freq_to_write >> 8)) & 0xFF
        self.psg_writes.append(((x << 4) | (x >> 4)) & 0xFF)
        self.write_volume(ch)

    def write_volume(self, ch):
        self.psg_writes.append((ch.hw + 0x10) | ch.volume_to_write)

    @staticmethod
    def div_9eba(hl, e):
        """Divisao literal de _LABEL_9EBA_ (retorna A). O carry do
        cp e alimenta o proximo adc hl,hl."""
        carry = 0
        for _ in range(8):
            total = hl + hl + carry
            carry = 1 if total > 0xFFFF else 0
            hl = total & 0xFFFF
            a = (hl >> 8) & 0xFF
            if carry or a >= e:
                a = (a - e) & 0xFF
                hl = (hl & 0x00FF) | (a << 8)
                carry = 0
            else:
                carry = 1
        a = hl & 0xFF
        a = ((a << 1) | carry) & 0xFF  # rla
        return (~a) & 0xFF             # cpl


class Psg:
    """SN76489: 3 tons + ruido."""
    def __init__(self):
        self.period = [0, 0, 0]
        self.attn = [0x0F, 0x0F, 0x0F, 0x0F]
        self.noise_ctrl = 0
        self.latched = (0, 0)
        self.phase = [0.0, 0.0, 0.0]
        self.noise_phase = 0.0
        self.lfsr = 0x4000

    def write(self, byte):
        if byte & 0x80:
            ch = (byte >> 5) & 0x03
            typ = (byte >> 4) & 0x01
            data = byte & 0x0F
            self.latched = (ch, typ)
            if typ:
                self.attn[ch] = data
            elif ch < 3:
                self.period[ch] = (self.period[ch] & 0x3F0) | data
            else:
                self.noise_ctrl = data & 0x07
                self.lfsr = 0x4000
        else:
            ch, typ = self.latched
            if typ:
                self.attn[ch] = byte & 0x0F
            elif ch < 3:
                self.period[ch] = (self.period[ch] & 0x00F) | \
                    ((byte & 0x3F) << 4)
            else:
                self.noise_ctrl = byte & 0x07
                self.lfsr = 0x4000

    def sample(self):
        out = 0.0
        for ch in range(3):
            if self.attn[ch] >= 0x0F:
                continue
            period = self.period[ch] or 0x400
            freq = PSG_CLOCK / (32.0 * period)
            self.phase[ch] += freq / SR
            if self.phase[ch] >= 1.0:
                self.phase[ch] -= 1.0
            amp = 10.0 ** (-self.attn[ch] / 10.0)
            out += amp if self.phase[ch] < 0.5 else -amp
        if self.attn[3] < 0x0F:
            rate = self.noise_ctrl & 0x03
            if rate == 3:
                period = self.period[2] or 0x400
                freq = PSG_CLOCK / (32.0 * period)
            else:
                freq = PSG_CLOCK / (512 << rate)
            self.noise_phase += freq / SR
            while self.noise_phase >= 1.0:
                self.noise_phase -= 1.0
                if self.noise_ctrl & 0x04:
                    feedback = (self.lfsr & 1) ^ ((self.lfsr >> 3) & 1)
                else:
                    feedback = self.lfsr & 1
                self.lfsr = (self.lfsr >> 1) | (feedback << 14)
            amp = 10.0 ** (-self.attn[3] / 10.0)
            out += amp if (self.lfsr & 1) else -amp
        return out


def render(sound_id, labels, mem, freqs, max_frames=60 * 8):
    eng = Engine(labels, mem, freqs)
    eng.start_sound(sound_id)
    psg = Psg()
    samples = []
    acc = 0.0
    frames = 0
    # Roda ate os canais terminarem + cauda de 6 frames.
    tail = 6
    while frames < max_frames:
        writes = eng.run_frame()
        for w in writes:
            psg.write(w)
        acc += SR / FPS
        n = int(acc)
        acc -= n
        for _ in range(n):
            samples.append(psg.sample())
        frames += 1
        if not eng.active():
            tail -= 1
            if tail <= 0:
                break
    return samples, frames


def main():
    outdir = sys.argv[1] if len(sys.argv) > 1 else os.path.join(ROOT, 'res')
    os.makedirs(outdir, exist_ok=True)
    labels, mem, freqs = load_data()
    # Pico por SFX (dB): o XGM2 nao tem volume PCM, o nivel vai nas
    # amostras. Pulo/soco/quebrar mantem o ajuste que o Henrique
    # pediu na m13 (pulo -4, soco -8, quebrar -6); os demais -6.
    # Os volumes relativos DENTRO de cada som sao os do original.
    peak_db = {'sfx_pulo': -10.0, 'sfx_soco': -8.0}
    for sound_id, name in sorted(OUTPUTS.items()):
        samples, frames = render(sound_id, labels, mem, freqs)
        if name == 'sfx_texto':
            # SOUND_TEXTBOX repete o blip por caractere; aqui vai
            # so o primeiro blip (6 frames).
            samples = samples[:SR // 10]
        peak = max((abs(s) for s in samples), default=0.0)
        target = 10.0 ** (peak_db.get(name, -6.0) / 20.0)
        scale = target / peak if peak > 0 else 1.0
        path = os.path.join(outdir, name + '.wav')
        with wave.open(path, 'wb') as w:
            w.setnchannels(1)
            w.setsampwidth(1)
            w.setframerate(SR)
            w.writeframes(bytes(
                int(max(0, min(255, 128 + 127 * s * scale)))
                for s in samples))
        print('  %s ($%02X): %d frames, %.2f s, pico %.0f dB' %
              (name, sound_id, frames, len(samples) / SR,
               peak_db.get(name, -6.0)))
    # Loops medidos nas escritas PSG de cada musica.
    write_song_vgm(outdir, labels, mem, freqs, 0x85, 'musica_moto',
                   1, 1024)      # SOUND_BIKE_SONG
    write_jingle_vgm(outdir, labels, mem, freqs, 0x81,
                     'musica_titulo')  # SOUND_INTRO_SONG: toca 1 vez
    write_song_vgm(outdir, labels, mem, freqs, 0x82, 'musica_fase',
                   280, 1536)    # SOUND_BASE_SONG
    write_jingle_vgm(outdir, labels, mem, freqs, 0x86,
                     'musica_inicio')
    write_jingle_vgm(outdir, labels, mem, freqs, 0xAF,
                     'musica_gameover')
    write_jingle_vgm(outdir, labels, mem, freqs, 0x87,
                     'musica_janken')


def write_song_vgm(outdir, labels, mem, freqs, sid, name,
                   intro_frames, loop_frames):
    """Musica como VGM p/ o XGM2: escritas PSG do motor original
    a 60 Hz, com intro + loop medidos nas escritas."""
    eng = Engine(labels, mem, freqs)
    eng.start_sound(sid)
    data = bytearray()
    loop_pos = None
    for f in range(intro_frames + loop_frames):
        if f == intro_frames:
            loop_pos = len(data)
        for w in eng.run_frame():
            data += bytes([0x50, w])
        data.append(0x62)  # espera 735 amostras (1/60 s)
    data.append(0x66)
    header = bytearray(0x40)
    header[0:4] = b'Vgm '
    struct.pack_into('<I', header, 0x04, 0x40 + len(data) - 4)
    struct.pack_into('<I', header, 0x08, 0x151)          # versao
    struct.pack_into('<I', header, 0x0C, 3579545)        # clock SN76489
    struct.pack_into('<I', header, 0x18,
                     (intro_frames + loop_frames) * 735)
    struct.pack_into('<I', header, 0x1C, 0x40 + loop_pos - 0x1C)
    struct.pack_into('<I', header, 0x20, loop_frames * 735)
    struct.pack_into('<I', header, 0x24, 60)             # taxa
    struct.pack_into('<H', header, 0x28, 0x0009)         # feedback SMS
    header[0x2A] = 16                                    # shift width
    struct.pack_into('<I', header, 0x34, 0x40 - 0x34)    # dados em $40
    path = os.path.join(outdir, name + '.vgm')
    with open(path, 'wb') as fh:
        fh.write(header)
        fh.write(data)
    print('  %s.vgm ($%02X): intro %d + loop %d frames, %d bytes'
          % (name, sid, intro_frames, loop_frames, 0x40 + len(data)))


def write_jingle_vgm(outdir, labels, mem, freqs, sid, name):
    """Jingle sem loop como VGM (inicio de fase $86, game over
    $AF, janken $87): toca uma vez, o motor para sozinho."""
    eng = Engine(labels, mem, freqs)
    eng.start_sound(sid)
    data = bytearray()
    frames = 0
    while frames < 60 * 8:
        for w in eng.run_frame():
            data += bytes([0x50, w])
        data.append(0x62)
        frames += 1
        if not eng.active():
            break
    data.append(0x66)
    header = bytearray(0x40)
    header[0:4] = b'Vgm '
    struct.pack_into('<I', header, 0x04, 0x40 + len(data) - 4)
    struct.pack_into('<I', header, 0x08, 0x151)
    struct.pack_into('<I', header, 0x0C, 3579545)
    struct.pack_into('<I', header, 0x18, frames * 735)
    struct.pack_into('<I', header, 0x24, 60)
    struct.pack_into('<H', header, 0x28, 0x0009)
    header[0x2A] = 16
    struct.pack_into('<I', header, 0x34, 0x40 - 0x34)
    path = os.path.join(outdir, name + '.vgm')
    with open(path, 'wb') as fh:
        fh.write(header)
        fh.write(data)
    print('  %s.vgm ($%02X): %d frames, %d bytes'
          % (name, sid, frames, 0x40 + len(data)))


if __name__ == '__main__':
    main()
