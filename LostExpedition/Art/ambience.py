"""Original seamless field recordings synthesized for the three environments."""
import math
import random
import struct
from pathlib import Path
import wave

RATE = 24000
SECONDS = 12
LENGTH = RATE * SECONDS

def create(name, seed):
    rng = random.Random(seed)
    noise = [rng.uniform(-1,1) for _ in range(LENGTH)]
    bass = breeze = previous = 0.
    sound = []
    for i in range(-RATE, LENGTH):
        # Warm the filters from the end of the same signal for a cyclic seam.
        t = i/RATE
        x = noise[i]
        bass += .026*(x-bass)
        breeze += .25*(x-breeze)
        cycle = math.tau*t/SECONDS
        swell = .5+.32*math.sin(2*cycle)+.16*math.cos(5*cycle)
        if name == 'Breakers':
            v = (1.35*bass+.14*breeze)*(.28+swell)+.11*(x-breeze)*swell**3
        elif name == 'Monsoon':
            v = .17*x+.34*breeze+.32*bass+.06*(x-previous)*swell
        else:
            chorus = math.sin(3600*math.tau*t+.51*math.sin(17*cycle))
            v = (.59*bass+.045*breeze)*(.38+swell)+.018*chorus*(1+math.sin(113*cycle))
        if i>=0:
            sound.append(v)
        previous=x
    if name == 'Canopy':
        for start,base in [(1.5,1250),(1.84,1490),(5.3,2030),(8.5,1160),(8.72,1000),(9.1,980)]:
            n=int(RATE*rng.uniform(.12,.21))
            for j in range(n):
                p=j/n
                sound[int(start*RATE)+j]+=.082*math.sin(math.pi*p)**2*math.sin(math.tau*(base+310*p-530*p*p)*j/RATE)
    if name == 'Monsoon':
        for _ in range(970):
            offset=rng.randrange(LENGTH)
            pitch=rng.uniform(710,3400)
            for j in range(380):
                sound[(offset+j)%LENGTH]+=.12*math.exp(-j/72)*math.sin(math.tau*pitch*j/RATE)
    with wave.open(str(Path(__file__).with_name(name+'.wav')),'wb') as stream:
        stream.setparams((1,2,RATE,0,'NONE','NONE'))
        stream.writeframes(struct.pack('<%dh'%LENGTH,*(round(30000*math.tanh(v)) for v in sound)))

if __name__=='__main__':
    for index, effect in enumerate(('Breakers','Canopy','Monsoon')):
        create(effect,87+index)
