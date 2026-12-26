"""Compares waveforms with the C++ version's. Usage: compare_wave.py BUILD [SEED]"""
import array, os, random, subprocess, sys
O = sys.argv[1]; rnd = random.Random(int(sys.argv[2]) if len(sys.argv) > 2 else 1); bad = 0
for n in range(120):
    channels = rnd.choice([1, 2, 6]); frames = rnd.choice([1, 7, 2047, 2048, 2049, 10000, rnd.randint(3000, 60000)])
    loud = rnd.choice([0.01, 1.0, 1.3]); f = O + '/wave.raw'
    array.array('f', [rnd.uniform(-loud, loud) if rnd.random() > .05 else 0.0 for _ in range(frames * channels)]).tofile(open(f, 'wb'))
    args = [f, str(channels), str(max(1, frames + rnd.choice([0, 0, 0, -3, 500]))), str(rnd.choice([2048, 100, 1])), str(rnd.choice([1, 13, 500, 960, 3000])), str(rnd.randint(0, 2)), str(rnd.randint(0, 1))]
    a, b = [subprocess.run([O + '/' + x, *(['wave'] if x == 'parity' else []), *args], capture_output=True, text=True) for x in ('wave_oracle', 'parity')]
    if a.stdout != b.stdout or not a.stdout:
        bad += 1; x, y = a.stdout.split('\n'), b.stdout.split('\n')
        print(args[1:], a.returncode, b.returncode, len(x), len(y), b.stderr[-200:], [(i, p[:60], q[:60]) for i, (p, q) in enumerate(zip(x, y)) if p != q][:2])
print('waveforms 120 different', bad); sys.exit(bool(bad))
