"""Builds the 3D HOME Menu banner's sound from the user's disc.

It uses the "Super Mario Galaxy!" voice line from the Wii Menu banner (opening.bnr). There's no game
audio in this file, only the settings for it (start, volume, speed and encoder tables).

Uses only the standard library.
"""
import math
import struct


# ##############################################################################################
# # Recipe                                                                                     #
# #                                                                                            #
# # HOME Menu cuts banner sounds off at 3 seconds. The voice line is 3.18 seconds long, so it  #
# # is played 6% faster at the same pitch.                                                     #
# ##############################################################################################
START = 0.07843608  # start in the source, in seconds
SOURCE = 140357  # source length in samples at WORK_RATE
WORK_RATE = 44100
SHORT = 132300  # output length: 3 seconds at WORK_RATE
OUT_RATE = 32728
CUTOFF = 15200.0
FADE = 220  # fade-out in samples, prevents a click at the end
# Volume envelope as (seconds, level). The first word is slightly louder than on the disc.
LEVELS = (
    (0.0, 0.943), (0.025, 0.891), (0.05, 0.793), (0.075, 0.719), (0.1, 0.688), (0.125, 0.68),
    (0.15, 0.642), (0.175, 0.618), (0.2, 0.607), (0.225, 0.599), (0.25, 0.608), (0.275, 0.599),
    (0.3, 0.598), (0.325, 0.615), (0.35, 0.622), (0.375, 0.614), (0.4, 0.623), (0.5, 0.631),
    (0.6, 0.624), (0.7, 0.642), (0.8, 0.624), (0.9, 0.612), (1.0, 0.614), (1.1, 0.612),
    (1.2, 0.612), (1.3, 0.602), (1.4, 0.59), (1.5, 0.587), (1.6, 0.597), (1.7, 0.604),
    (1.8, 0.596), (1.9, 0.593), (2.0, 0.591), (2.1, 0.571), (2.2, 0.585), (2.3, 0.627),
    (2.4, 0.625), (2.5, 0.624), (2.6, 0.624), (2.7, 0.629), (2.8, 0.631), (2.9, 0.618),
    (3.0, 0.585), (3.1, 0.543),
)
# DSP-ADPCM predictors for the left and right channels.
PREDICTORS = (
    (185, -1262, 1597, 66, 2281, -452, 2756, -878,
     3102, -1194, 3396, -1486, 3652, -1737, 3938, -1961),
    (718, -1129, 1366, 210, 2075, -338, 2616, -733,
     3015, -1122, 3358, -1452, 3635, -1717, 3917, -1955),
)


class SoundError(Exception):
    """The disc's banner sound is missing or has an unexpected format."""


# ##############################################################################################
# # Disc sound (BNS in opening.bnr): stereo DSP-ADPCM at 32 kHz                                #
# ##############################################################################################
def read_disc_sound(data):
    """Decodes the sound. Returns (rate, [left, right])."""
    at = data.find(b"BNS ")
    if at < 0:
        raise SoundError("opening.bnr has no sound.")
    data = data[at:]
    info, _, body, _ = struct.unpack_from(">4I", data, 16)
    info += 8
    codec, _, channels, _, rate, _, _, count = struct.unpack_from(">4B2H2I", data, info)
    if codec != 0 or channels != 2:
        raise SoundError("opening.bnr's sound is not the expected kind.")
    table = info + struct.unpack_from(">I", data, info + 16)[0]
    sound = []
    for channel in range(channels):
        entry = info + struct.unpack_from(">I", data, table + 4 * channel)[0]
        start, tables = struct.unpack_from(">2I", data, entry)
        predictors = struct.unpack_from(">16h", data, info + tables)
        sound.append(decode_dsp(data[body + 8 + start :], predictors, count))
    return rate, sound


def decode_dsp(data, predictors, count):
    out, last, before = [], 0, 0
    for frame in range((count + 13) // 14):
        head = data[8 * frame]
        scale, first, second = 1 << (head & 15), predictors[2 * (head >> 4)], predictors[2 * (head >> 4) + 1]
        for byte in data[8 * frame + 1 : 8 * frame + 8]:
            for nibble in (byte >> 4, byte & 15):
                step = nibble - 16 if nibble > 7 else nibble
                value = (step * scale * 2048 + 1024 + first * last + second * before) >> 11
                before, last = last, max(-32768, min(32767, value))
                out.append(last)
    return out[:count]


# ##############################################################################################
# # Resampling                                                                                 #
# #                                                                                            #
# # Windowed sinc filter. The coefficients are cached, because only a few fractional positions #
# # occur.                                                                                     #
# ##############################################################################################
def resample(sound, rate, new_rate, start, count, cutoff):
    wing, steps = 24, 512
    width = min(1.0, 2 * cutoff / rate)
    table = []
    for step in range(steps + 1):
        row = []
        for k in range(-wing + 1, wing + 1):
            x = step / steps - k
            turn = math.pi * x * width
            row.append(width * (math.sin(turn) / turn if x else 1.0) * math.cos(math.pi * x / (2 * wing + 2)) ** 2)
        table.append(row)
    padded = [[0.0] * wing + list(channel) + [0.0] * (2 * wing) for channel in sound]
    out = [[], []]
    ratio, length = rate / new_rate, len(sound[0])
    for n in range(count):
        at = start * rate + n * ratio
        whole = int(at)
        if whole >= length:
            out[0].append(0.0)
            out[1].append(0.0)
            continue
        part = (at - whole) * steps
        low = int(part)
        part -= low
        near, far = table[low], table[min(low + 1, steps)]
        for channel, into in zip(padded, out):
            piece = channel[whole + 1 : whole + 1 + 2 * wing]
            into.append(sum(map(float.__mul__, near, map(float, piece))) * (1 - part)
                        + sum(map(float.__mul__, far, map(float, piece))) * part)
    return out


# ##############################################################################################
# # Time stretching                                                                            #
# #                                                                                            #
# # Phase vocoder: overlapping frames are placed closer together, and the phase around each    #
# # spectral peak is adjusted to stay continuous. Both channels use the same adjustment to     #
# # keep the stereo image. They also share one FFT, with left as the real part and right as    #
# # the imaginary part.                                                                        #
# ##############################################################################################
SIZE = 2048
HOP = SIZE // 8


def twiddles(size):
    # Without cmath: the builders up to 0.26.0 on Linux do not carry it, and they run this file.
    table = {}
    while size > 1:
        table[size] = [complex(math.cos(2 * math.pi * k / size), -math.sin(2 * math.pi * k / size)) for k in range(size // 2)]
        size //= 2
    return table


def fourier(values, table):
    size = len(values)
    if size == 1:
        return values
    if size == 2:
        return [values[0] + values[1], values[0] - values[1]]
    even, odd = fourier(values[0::2], table), fourier(values[1::2], table)
    odd = [a * b for a, b in zip(odd, table[size])]
    return [a + b for a, b in zip(even, odd)] + [a - b for a, b in zip(even, odd)]


def faster(sound, count, tick=None):
    speed = len(sound[0]) / count
    window = [0.5 - 0.5 * math.cos(2 * math.pi * k / SIZE) for k in range(SIZE)]
    table = twiddles(SIZE)
    pad = 2 * SIZE
    both = [0j] * pad + [complex(a, b) for a, b in zip(*sound)] + [0j] * pad
    half = SIZE // 2

    def spectrum(at):
        mixed = fourier([v * w for v, w in zip(both[at : at + SIZE], window)], table)
        turned = [mixed[-k].conjugate() for k in range(half + 1)]
        return ([(a + b) / 2 for a, b in zip(mixed, turned)], [(a - b) / 2j for a, b in zip(mixed, turned)])

    out, weight, last = [0j] * (count + 4 * SIZE), [0.0] * (count + 4 * SIZE), None
    for number, place in enumerate(range(-SIZE, count + SIZE, HOP)):
        at = int(round((place + half) * speed)) - half + pad
        if at < HOP or at + SIZE > len(both):
            continue
        left, right = spectrum(at)
        if last is not None:
            before = spectrum(at - HOP)
            level = [math.sqrt(abs(a) ** 2 + abs(b) ** 2) + 1e-9 for a, b in zip(left, right)]
            turn = []
            for a, b, c, d in zip(last[0], before[0], last[1], before[1]):
                z = a * b.conjugate() + c * d.conjugate()
                size = abs(z)
                turn.append(z / (size + 1e-12) if size >= 1e-9 else 1 + 0j)
            tones = [k for k in range(2, half - 1) if level[k] > level[k - 1] and level[k] >= level[k + 1]
                     and level[k] > level[k - 2] and level[k] >= level[k + 2]]
            if tones:
                edges = [0]
                for a, b in zip(tones, tones[1:]):
                    edges.append(min(range(a, b + 1), key=level.__getitem__))
                edges.append(half + 1)
                turn = [turn[k] for k, a, b in zip(tones, edges, edges[1:]) for _ in range(b - a)]
            left = [a * b for a, b in zip(left, turn)]
            right = [a * b for a, b in zip(right, turn)]
        last = (left, right)
        # Inverse FFT of both channels in one transform.
        for side in last:  # the DC and Nyquist bins of a real signal are real
            side[0], side[half] = side[0] if side is None else complex(side[0].real, 0), complex(side[half].real, 0)
        full = [a + 1j * b for a, b in zip(left, right)]
        full += [(left[k].conjugate() + 1j * right[k].conjugate()) for k in range(half - 1, 0, -1)]
        back = fourier(full, table)
        back = [back[0]] + back[:0:-1]
        first = place + SIZE
        out[first : first + SIZE] = [o + v * w / SIZE for o, v, w in zip(out[first : first + SIZE], back, window)]
        weight[first : first + SIZE] = [o + w * w for o, w in zip(weight[first : first + SIZE], window)]
        if tick and number % 32 == 0:
            tick(min(1.0, max(0.0, place / count)))
    made = [v / max(w, 1e-3) for v, w in zip(out[SIZE : SIZE + count], weight[SIZE : SIZE + count])]
    return [[v.real for v in made], [v.imag for v in made]]


# ##############################################################################################
# # Encoding: DSP-ADPCM in a CWAV                                                              #
# ##############################################################################################
def encode_dsp(sound, predictors):
    out, last, before = bytearray(), 0, 0
    sound = sound + [0] * (-len(sound) % 14)
    pairs = [(predictors[2 * k], predictors[2 * k + 1]) for k in range(8)]
    for start in range(0, len(sound), 14):
        piece, best = sound[start : start + 14], None
        for number, (first, second) in enumerate(pairs):
            # The largest residual of this predictor on the original samples.
            a, b, need = last, before, 0
            for value in piece:
                need = max(need, abs(value - ((first * a + second * b) >> 11)))
                a, b = value, a
            guess = max(0, (need // 7).bit_length() - 1)
            for scale in {guess, min(12, guess + 1)}:
                a, b, error, codes, unit = last, before, 0, [], 1 << scale
                for value in piece:
                    guessed = first * a + second * b
                    code = max(-8, min(7, round((value * 2048 - guessed) / (unit * 2048))))
                    made = max(-32768, min(32767, (code * unit * 2048 + 1024 + guessed) >> 11))
                    error += (made - value) ** 2
                    if best is not None and error >= best[0]:
                        break
                    codes.append(code & 15)
                    a, b = made, a
                else:
                    best = (error, number << 4 | scale, codes, a, b)
        _, head, codes, last, before = best
        out.append(head)
        out += bytes(codes[k] << 4 | codes[k + 1] for k in range(0, 14, 2))
    return bytes(out)


def make_cwav(channels, predictors, rate, count):
    """Returns a CWAV file with two DSP-ADPCM channels and no loop."""
    coded = [encode_dsp(channel, table) for channel, table in zip(channels, predictors)]
    padded = [c + bytes(-len(c) % 32) for c in coded]
    info = struct.pack("<6I", 2, rate, 0, count, 0, 2) + struct.pack("<4I", 0x7100, 0x14, 0x7100, 0x28)
    for start, table in ((0x18, 0x28), (0x18 + len(padded[0]), 0x42)):
        info += struct.pack("<5I", 0x1F00, start, 0x300, table, 0)
    for c, table in zip(coded, predictors):
        info += struct.pack("<16h", *table) + struct.pack("<7H", c[0], 0, 0, c[0], 0, 0, 0)
    info = (b"INFO" + struct.pack("<I", 0xC0) + info).ljust(0xC0, b"\0")
    data = bytes(24) + b"".join(padded)
    data = b"DATA" + struct.pack("<I", len(data) + 8) + data
    head = b"CWAV" + struct.pack("<2H2I2H", 0xFEFF, 0x40, 0x2010000, 0x40 + len(info) + len(data), 2, 0)
    head += struct.pack("<6I", 0x7000, 0x40, 0xC0, 0x7001, 0x100, len(data))
    return head.ljust(0x40, b"\0") + info + data


def level_at(seconds):
    for (t0, a), (t1, b) in zip(LEVELS, LEVELS[1:]):
        if seconds < t1:
            return a + (b - a) * max(0.0, seconds - t0) / (t1 - t0)
    return LEVELS[-1][1]


def make_sound(opening, tick=None):
    """Builds the banner's sound (CWAV) from the contents of opening.bnr."""
    rate, sound = read_disc_sound(opening)
    sound = resample(sound, rate, WORK_RATE, START, SOURCE, CUTOFF)
    levels = [level_at(n / WORK_RATE) for n in range(SOURCE)]
    sound = faster([[v * l for v, l in zip(channel, levels)] for channel in sound], SHORT, tick)
    for channel in sound:
        for n in range(FADE):
            channel[SHORT - FADE + n] *= 1 - n / (FADE - 1)
    count = SHORT * OUT_RATE // WORK_RATE
    sound = resample(sound, WORK_RATE, OUT_RATE, 0.0, count, OUT_RATE / 2 * 0.97)
    sound = [[max(-32768, min(32767, round(v))) for v in channel] for channel in sound]
    return make_cwav(sound, PREDICTORS, OUT_RATE, count)
