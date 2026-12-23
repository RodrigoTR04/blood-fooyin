"""Compares the bars of the spectrum with the C++ version's. Usage: compare_spectrum.py BUILD [SEED]"""
import array, math, random, subprocess, sys
O = sys.argv[1]; rnd = random.Random(int(sys.argv[2]) if len(sys.argv) > 2 else 1); bad = 0; worst = 0
for n in range(60):
    channels = rnd.choice([1, 2, 6]); rate = rnd.choice([8000, 22050, 44100, 48000, 96000, 192000]); f = O + '/spectrum.raw'
    ms = rnd.choice([100, 100, 100, 50, 23, 186]); frames = ms * rate // 1000 + 3000
    tones = [(rnd.uniform(20, rate / 2), 10 ** rnd.uniform(-3, 0)) for _ in range(rnd.randint(0, 6))]; noise = rnd.choice([0, 0.001, 0.1])
    array.array('f', [sum(math.sin(i * h * 2 * math.pi / rate + c) * a for h, a in tones) + rnd.uniform(-noise, noise) for i in range(frames) for c in range(channels)]).tofile(open(f, 'wb'))
    a, b = [subprocess.run([O + '/' + x, *(['spectrum'] if x == 'parity' else []), f, str(channels), str(rate), str(ms)], capture_output=True, text=True) for x in ('spectrum_oracle', 'parity')]
    x, y = [[float(v) for v in r.stdout.split()] for r in (a, b)]
    far = max((abs(p - q) for p, q in zip(x, y)), default=9) if len(x) == len(y) == 81 else 9
    worst = max(worst, far)
    if far > 0.0005:
        bad += 1; print(channels, rate, ms, x[:1], y[:1], far, b.stderr[-200:], [(i, p, q) for i, (p, q) in enumerate(zip(x, y)) if abs(p - q) > 0.0005][:3])
print('spectra 60 different', bad, 'furthest apart', worst); sys.exit(bool(bad))
