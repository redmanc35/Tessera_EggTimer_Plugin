"""Makes components/egg_timer/sounds/chime.wav: two soft bell notes, calculated here, so the sound is this plugin's own
work under its MIT licence. Run it again after a change: python3 tools/make_chime.py"""
import math
import struct
import wave
from pathlib import Path

RATE = 16000
# (start in seconds, pitch in Hz): B5, then E6.
NOTES = [(0.0, 987.77), (0.18, 1318.51)]
# A bell's overtones: (times the pitch, how loud, how fast it dies).
TONES = [(1.0, 1.0, 5.0), (2.0, 0.3, 8.0), (2.76, 0.18, 12.0), (5.4, 0.05, 20.0)]
LENGTH, PEAK = 1.2, 0.6


def at(t):
    out = 0.0
    for start, pitch in NOTES:
        u = t - start
        if u >= 0:
            out += min(1, u / 0.004) * sum(loud * math.exp(-dies * u) * math.sin(2 * math.pi * pitch * times * u) for times, loud, dies in TONES)
    return out * min(1, (LENGTH - t) / 0.1)  # to silence at the end, without a click


samples = [at(i / RATE) for i in range(int(LENGTH * RATE))]
top = max(map(abs, samples))
file = Path(__file__).parent.parent / 'components' / 'egg_timer' / 'sounds' / 'chime.wav'
with wave.open(str(file), 'wb') as out:
    out.setparams((1, 2, RATE, 0, 'NONE', ''))
    out.writeframes(b''.join(struct.pack('<h', round(s / top * PEAK * 32767)) for s in samples))
print(f'{file.name}: {len(samples) / RATE:.1f} s, {file.stat().st_size // 1024} KB')
