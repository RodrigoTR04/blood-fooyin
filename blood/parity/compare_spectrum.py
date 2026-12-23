"""Compares the bars of the spectrum with the C++ version's. Usage: compare_spectrum.py BUILD [SEED]"""
import array, math, random, subprocess, sys
O = sys.argv[1]; rnd = random.Random(int(sys.argv[2]) if len(sys.argv) > 2 else 1); bad = 0; worst = 0
for n in range(160):
    channels = rnd.choice([1, 2, 6]); rate = rnd.choice([8000, 22050, 44100, 48000, 96000, 192000]); f = O + '/spectrum.raw'
    ms = rnd.choice([100, 100, 100, 50, 23, 186]); frames = ms * rate // 1000 + 3000
    tones = [(rnd.uniform(20, rate / 2), 10 ** rnd.uniform(-3, 0)) for _ in range(rnd.randint(0, 6))]; noise = rnd.choice([0, 0.001, 0.1])
    array.array('f', [sum(math.sin(i * h * 2 * math.pi / rate + c) * a for h, a in tones) + rnd.uniform(-noise, noise) for i in range(frames) for c in range(channels)]).tofile(open(f, 'wb'))
    notes, smooth, low, note, quiet = rnd.randint(0, 1), rnd.randint(0, 1), rnd.randint(20, 2000), rnd.randint(0, 113), rnd.randint(-120, 0)
    c = [notes, smooth, rnd.choice([1, 2, 10, 80, 333, 2048]), low, rnd.randint(low + 1, 25000), note, rnd.randint(note + 12, 125), rnd.randint(220, 880), rnd.randint(-24, 24), quiet, rnd.randint(quiet + 1, 12), rnd.randint(0, 2)]
    if n < 20: c = [0, 1, 80, 50, 25000, 0, 125, 440, 0, -60, 0, 0]
    own = f'{c[0]} {c[1]} 0 1 0 1 0 0 {c[2]} {c[3]} {c[4]} {c[5]} {c[6]} {c[7]} {c[8] + 24} {c[9] + 120} {c[10] + 120} {c[11]} 100 0 100 500 50 1 1 1'
    a = subprocess.run([O + '/spectrum_oracle', f, str(channels), str(rate), str(ms), *map(str, c)], capture_output=True, text=True); b = subprocess.run([O + '/parity', 'spectrum', f, str(channels), str(rate), str(ms), own], capture_output=True, text=True)
    count = 1 + (c[6] - c[5] + 1 if notes and n >= 20 else c[2])
    x, y = [[float(v) for v in r.stdout.split()] for r in (a, b)]
    far = max((abs(p - q) for p, q in zip(x, y)), default=9) if len(x) == len(y) == count else 9
    worst = max(worst, far)
    if far > (0.002 if c[9] < -90 else 0.0005):  # So little is mostly rounding.
        bad += 1; print(channels, rate, ms, c, x[:1], y[:1], far, b.stderr[-200:], [(i, p, q) for i, (p, q) in enumerate(zip(x, y)) if abs(p - q) > 0.0005][:3])
print('spectra 160 different', bad, 'furthest apart', worst); sys.exit(bool(bad))
