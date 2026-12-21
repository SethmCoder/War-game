"""Original synthetic receiver capture for the Open Water archive."""
from pathlib import Path
from math import sin, pi
import random
import wave
import struct

noise = random.Random(14)
rate = 24000
with wave.open(str(Path(__file__).with_name('Pattern.wav')), 'wb') as out:
    out.setparams((1, 2, rate, 0, 'NONE', ''))
    for i in range(6 * rate):
        t = i / rate % 2
        value = noise.uniform(-240, 240)
        for start, length, hz in ((.2,.11,724),(.43,.11,724),(.94,.49,483)):
            x = t - start
            if 0 < x < length:
                value += 5600 * sin(pi*x/length)**.5 * sin(2*pi*hz*x)
        out.writeframesraw(struct.pack('<h', int(value)))
