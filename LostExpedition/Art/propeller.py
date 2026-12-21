"""Original seamless trainer motor loop. Runtime pitch follows power."""
from pathlib import Path
import math
import struct
import wave

def sample(t):
    phase = math.tau * (32*t + .18*math.sin(math.tau*t))
    exhaust = sum(math.sin(phase*h+.2*h*h)/h for h in (1,2,3,5,7,9,13))
    blades = math.sin(phase*2) * (.7+.2*math.sin(math.tau*3*t))
    return int(6800*(exhaust+blades))

if __name__ == '__main__':
    with wave.open(str(Path(__file__).with_name('Propeller.wav')), 'wb') as output:
        output.setparams((1,2,24000,0,'NONE','not compressed'))
        output.writeframes(b''.join(struct.pack('<h',sample(i/24000)) for i in range(12*24000)))
