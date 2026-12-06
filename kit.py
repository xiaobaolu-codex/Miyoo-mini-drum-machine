"""Generate Breakdeck's eight mono PCM one-shots at 32 kHz."""
import math
import random
from pathlib import Path

rng = random.Random(37)
rate = 32000
samples = []
offsets = [0]
for voice, duration in enumerate((.42, .32, .09, .40, .12, .31, .48, .85)):
    last = 0
    for i in range(int(rate * duration)):
        t = i / rate
        noise = rng.uniform(-1, 1)
        high = (noise - last) * .5
        last = noise
        def tone(hz):
            return math.sin(math.tau * hz * t)
        def decay(speed):
            return math.exp(-speed * t)
        if voice == 0:
            s = math.sin(math.tau * (47*t + 1.9*(1-decay(65)))) * decay(13)
        elif voice == 1:
            s = .48*tone(184)*decay(29) + .75*noise*decay(16)
        elif voice in (2, 3):
            s = high * decay(68 if voice == 2 else 13) * .68
        elif voice == 4:
            s = (.55*tone(817)+.35*tone(1244))*decay(55)
        elif voice == 5:
            s = high * (.9 if t < .035 and t % .012 < .005 else .48) * decay(12)
        elif voice == 6:
            s = math.sin(math.tau*(84*t+.9*(1-decay(24)))) * decay(10)
        else:
            s = (.36*high+.18*tone(2813)+.12*tone(4193)+.09*tone(5441))*decay(7)
        samples.append(round(15000*s*min(1,i/12,(int(rate*duration)-i)/32)))
    offsets.append(len(samples))
with Path(__file__).with_name('kit.h').open('w') as f:
    print('static const unsigned offsets[] = {' + ','.join(map(str,offsets)) + '};',file=f)
    print('static const short pcm[] = {',file=f)
    for i in range(0,len(samples),32):
        print(','.join(map(str,samples[i:i+32]))+',',file=f)
    print('};',file=f)
