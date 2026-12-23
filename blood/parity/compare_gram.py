"""Compares the levels of spectrograms with the C++ version's. Usage: compare_gram.py BUILD [SEED]"""
import array, math, random, subprocess, sys
O = sys.argv[1]; rnd = random.Random(int(sys.argv[2]) if len(sys.argv) > 2 else 1); bad = 0; worst = 0
for n in range(120):
    channels = rnd.choice([1, 2, 6]); rate = rnd.choice([8000, 22050, 44100, 48000, 96000, 192000]); f = O + '/gram.raw'; size = 2 ** rnd.randint(8, 14)
    tones = [(rnd.uniform(20, rate / 2), 10 ** rnd.uniform(-3, 0)) for _ in range(rnd.randint(0, 6))]; noise = rnd.choice([0, 0.001, 0.1])
    array.array('f', [sum(math.sin(i * h * 2 * math.pi / rate + c) * a for h, a in tones) + rnd.uniform(-noise, noise) for i in range(size) for c in range(channels)]).tofile(open(f, 'wb'))
    octaves, low, window, rows = rnd.randint(0, 1), rnd.randint(-90, -1), rnd.randint(0, 2), rnd.choice([1, 7, 42, 84, 240, 700]); high = rnd.randint(low + 1, 0)
    if n < 20: octaves, low, high, window, size, rows = 1, -70, 0, 0, size, 240
    a = subprocess.run([O + '/gram_oracle', f, str(channels), str(rate), str(size), str(octaves), str(low), str(high), str(window), str(rows)], capture_output=True, text=True)
    b = subprocess.run([O + '/parity', 'gram', f, str(channels), str(rate), f'{octaves} 0 0 0 2 {size} 1024 {low + 120} {high + 120} {window}', str(rows)], capture_output=True, text=True)
    x = [float(v) for v in a.stdout.split()]; y = [int(v) for v in b.stdout.split()]
    # Here 0 is too weak, and the rest goes from 1 to 255. What's right at the edge can be either.
    far = max((0 if p < 0 and q <= 1 or q == 0 and p < 0.0005 else 9 if p < 0 or q == 0 else abs((q - 1) / 254 - p) for p, q in zip(x, y)), default=9) if len(x) == len(y) == rows else 9
    worst = max(worst, far)
    if far > 0.0025: bad += 1; print(channels, rate, size, octaves, low, high, window, rows, far, a.stderr[-200:], b.stderr[-200:])
print('spectrograms 120 different', bad, 'furthest apart', worst); sys.exit(bool(bad))
