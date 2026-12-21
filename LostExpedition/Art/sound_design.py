"""Generate original mono placeholder effects using only Python's standard library."""
import math
import random
import struct
import wave
from pathlib import Path

rate = 24000
rng = random.Random(418)
for name, length in [('Carbine', .82), ('Impact', 1.8), ('Receiver', 1.3), ('Blade', .36), ('Step', .21), ('LeafStep', .34)]:
    frames = bytearray()
    bass = mid = 0
    for n in range(int(length * rate)):
        t = n / rate
        hiss = rng.uniform(-1, 1)
        bass += .034 * (hiss - bass)
        mid += .27 * (hiss - mid)
        def tone(hz):
            return math.sin(2 * math.pi * hz * t)
        def decay(k):
            return math.exp(-k * t)
        if name == 'Carbine':
            v = (.48*hiss+.45*tone(121-155*t))*decay(28) + mid*.65*decay(6)
            for echo in (.11,.21,.32):
                if t > echo:
                    v += mid*.17*math.exp(-18*(t-echo))
        elif name == 'Impact':
            v = .65*hiss*decay(25)+2.3*bass*decay(2.6)+.42*tone(67-17*t)*decay(6)
        elif name == 'Receiver':
            v = .13*(mid-hiss) + (.13*tone(845) if .3<t<.42 or .56<t<.73 else 0)
        elif name == 'Blade':
            v = .38*mid*math.sin(math.pi*t/length)**2 + .19*tone(1610)*decay(19)
        elif name == 'LeafStep':
            v = (.78*bass+.12*tone(74))*decay(18)
            for crack in (.013,.029,.073,.101,.164,.208):
                if t >= crack:
                    v += (hiss-mid)*.23*math.exp(-86*(t-crack))*decay(4)
        else:
            v = (.56*mid+.24*tone(92))*decay(32)
        v *= min(1, n/12, (length-t)*50)
        frames.extend(struct.pack('<h', round(30000*math.tanh(v))))
    with wave.open(str(Path(__file__).with_name(name+'.wav')), 'wb') as sound:
        sound.setparams((1,2,rate,0,'NONE','NONE'))
        sound.writeframes(frames)
