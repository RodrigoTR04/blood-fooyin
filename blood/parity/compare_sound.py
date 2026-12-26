"""Compares fades, the order of effects, SoXR's finer settings and what the sound server gets with the C++ version.

Usage: compare_sound.py BUILD [SEED], where BUILD has `sound_oracle` (from cpp/sound.cpp) and `parity`.
"""
import array, atexit, os, random, shutil, subprocess, sys, tempfile
from concurrent.futures import ThreadPoolExecutor
O = os.path.abspath(sys.argv[1]); D = tempfile.mkdtemp(prefix='sound'); atexit.register(shutil.rmtree, D, True); rnd = random.Random(int(sys.argv[2]) if len(sys.argv) > 2 else 1)
def raw(name, samples): array.array('f', samples).tofile(open(f'{D}/{name}', 'wb')); return f'{D}/{name}'
def run(tool, *a): return subprocess.run([f'{O}/{tool}', *map(str, a)], capture_output=True, timeout=50, check=True).stdout
def floats(b): x = array.array('f'); x.frombytes(b); return x
def noise(n): return [rnd.uniform(-.7, .7) for _ in range(n)]
def fade(n):
    what = ['fade', 'stream'][n % 2]; rate, ch = rnd.choice([8000, 44100, 48000, 96000]), rnd.choice([1, 2, 6])
    steps = [f'go:{rnd.randint(1, 900)}']; left = 0; silent = False
    for _ in range(rnd.randint(1, 5)):
        # When it's silent already, the C++ version's first one starts from full volume to fade out.
        way = 'in' if silent and not left else rnd.choice(['in', 'out']); ms = rnd.choice([0, 1, 7, 50, 120, 300]); left = ms * rate // 1000; silent = way == 'out'
        steps.append(f'{way}:{ms}:{rnd.randrange(6)}')
        # The second one goes on from the next frame's volume when it's interrupted, and not the last one's.
        going = [rnd.randint(1, 3000) for _ in range(rnd.randint(1, 5))] + [left + 1] * (what == 'stream')
        for go in going: steps.append(f'go:{go}'); left = max(left - go, 0)
    a = [what, raw(f'fade{n}', noise(150000 * ch)), rate, ch] + steps
    return what, a, a, 1
def chain(n):
    rate, new = rnd.sample([22050, 44100, 48000, 96000], 2); ch = rnd.choice([1, 2, 2]); order = rnd.sample('qsmre', rnd.randint(1, 5)); parts = []
    for _ in range(4): parts += noise(rnd.randint(2000, 20000) * ch) + [0.0] * (rnd.choice([1000, 9000, 60000]) * ch)
    a = ['chain', raw(f'chain{n}', parts), rate, ch, new, ''.join(order), round(rnd.uniform(-9, 3), 1)] + [round(rnd.uniform(-12, 12), 1) for _ in range(18)]
    return 'chain', a, a, ch if 'm' in order else 1
def soxr(n):
    rate, new = rnd.choice([(44100, 48000), (48000, 44100), (44100, 96000), (44100, 192000), (22050, 192000), (96000, 44100), (192000, 48000), (8000, 48000)]); ch = rnd.choice([1, 2, 6])
    q, band, phase, images = rnd.randrange(5), rnd.randint(850, 999), rnd.randrange(3), rnd.randrange(2)
    f = raw(f'soxr{n}', noise(rnd.choice([500, 9000, 40001]) * ch))
    return 'soxr', ['soxr', f, rate, ch, new, q, band / 10, phase, images], ['soxr', f, rate, ch, new, [28, 20, 18, 16, 15][q], band, phase, images], 1
def compare(job):
    kind, a, b, times = job; x, y = floats(run('sound_oracle', *a)), floats(run('parity', *b))
    # Mono is one channel in the C++ version, and here all of them play it.
    if times > 1: x = [s for s in x for _ in range(times)]
    return kind, a, len(x), len(y), max((abs(p - q) for p, q in zip(x, y)), default=0)
jobs = [fade(n) for n in range(80)] + [chain(n) for n in range(60)] + [soxr(n) for n in range(60)]
with ThreadPoolExecutor(6) as ex: all_ = list(ex.map(compare, jobs))
bad = [x for x in all_ if x[2] != x[3] or x[4] > 2e-6]
for kind in ('fade', 'stream', 'chain', 'soxr'):
    some = [x for x in all_ if x[0] == kind]
    print(kind, 'compared', len(some), 'different', sum(x[0] == kind for x in bad), 'furthest apart %.1e' % max(x[4] for x in some), 'samples', sum(x[2] for x in some))
for x in bad[:8]: print('  ', ' '.join(map(str, x[1][2:]))[:150], 'C++', x[2], 'port', x[3], '%.1e' % x[4])
f = raw('pack', noise(200000) + [rnd.uniform(-1.2, 1.2) for _ in range(20000)] + [-1.0, 1.0, 0.0, -0.0, 2.0, -2.0] + [(i + .5) / 32768 for i in range(-3000, 3000)])
for bits in (16, 24, 32):
    x, y = run('sound_oracle', 'pack', bits, f), run('parity', 'pack', bits, f)
    # The C++ version sends all 32 bits for 24.
    if bits == 24: x, y = [[int.from_bytes(z[i:i + 4], 'little', signed=True) for i in range(0, len(z), 4)] for z in (x, y)]; wrong = sum(abs(p - q * 256) > 128 and q < 8388607 for p, q in zip(x, y)) + abs(len(x) - len(y))
    else: wrong = sum(p != q for p, q in zip(x, y)) + abs(len(x) - len(y))
    print('pack', bits, 'different', wrong); bad += [bits] * bool(wrong)
d = array.array('h'); d.frombytes(run('parity', 'pack', 'dithered', raw('still', [100.25 / 32768] * 100000)))
print('dither: average %.3f of 100.25,' % (sum(d) / len(d)), 'values', sorted(set(d)))
sys.exit(bool(bad))
