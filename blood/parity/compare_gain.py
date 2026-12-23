"""Compares what ReplayGain does to the volume, and the loudness that's measured, with the C++ version.

Usage: compare_gain.py BUILD MUSIC, where BUILD has `gain_oracle` (from cpp/gain.cpp), `tags_oracle` (from cpp/tags.cpp)
and `parity`, and MUSIC is the folder of test files. Needs `ffmpeg`.
"""
import os, random, shutil, subprocess, sys, tempfile
from concurrent.futures import ThreadPoolExecutor

O = os.path.abspath(sys.argv[1]); D = tempfile.mkdtemp(prefix='gain'); rnd = random.Random(4)
def run(*a): return subprocess.run(a, capture_output=True, timeout=100)
def pick(low, high, digits): return '' if rnd.random() < .3 else f'{rnd.uniform(low, high):.{digits}f}'
open(D + '/lines', 'w').write('\n'.join('|'.join([pick(-20, 20, 2), pick(0, 2, 6), pick(-20, 20, 2), pick(0, 2, 6), str(rnd.randint(0, 3)), str(rnd.randint(0, 1)), str(rnd.randint(-40, 40) / 2), str(rnd.randint(-40, 40) / 2), '']) for _ in range(20000)))
a, b = [run(f'{O}/{x}', 'factor', D + '/lines').stdout.decode().split() for x in ('gain_oracle', 'parity')]
# The C++ version keeps peaks and gains in single precision.
bad = sum(abs(float(x) - float(y)) > 2e-5 * max(1, float(x)) for x, y in zip(a, b)) + abs(len(a) - len(b))
print('factors compared', len(a), 'differences', bad)

def sound(i):
    """An invented recording, with loud and quiet parts."""
    rate, channels = rnd.choice([(44100, 2), (48000, 2), (44100, 1), (96000, 2), (48000, 6), (22050, 1)])
    parts = '+'.join(f'{rnd.uniform(.01, .4):.3f}*sin(2*PI*{rnd.randint(60, 6000)}*t)*between(mod(t,{rnd.randint(2, 7)}),0,{rnd.uniform(.5, 5):.2f})' for _ in range(3))
    if i % 9 == 8: parts = '0'
    codec, ext = rnd.choice([('flac', 'flac'), ('pcm_s16le', 'wav'), ('pcm_s24le', 'wav'), ('alac', 'm4a'), ('libmp3lame', 'mp3'), ('libopus', 'opus')])
    if ext == 'opus': rate = 48000
    if ext == 'mp3' and (channels > 2 or rate > 48000): rate, channels = 44100, 2
    return (i, rate, channels, parts, rnd.uniform(1, 15), codec, ext)
def make(s):
    i, rate, channels, parts, length, codec, ext = s
    f, raw = f'{D}/{i}.{ext}', f'{D}/{i}.{rate}.{channels}'
    r = run('ffmpeg', '-v', 'error', '-y', '-f', 'lavfi', '-i', f'aevalsrc=\'{"|".join([parts] * channels)}\':s={rate}:d={length:.2f}', '-c:a', codec, f)
    r2 = run('ffmpeg', '-v', 'error', '-y', '-i', f, '-f', 'f64le', '-c:a', 'pcm_f64le', raw)
    return (f, raw) if not r.returncode and not r2.returncode else None
with ThreadPoolExecutor(8) as ex: files = [x for x in ex.map(make, [sound(i) for i in range(45)]) if x]
a = run(f'{O}/gain_oracle', 'measure', *[r for _, r in files]).stdout.decode().split('\n')
b = run(f'{O}/parity', 'measure', *[f for f, _ in files]).stdout.decode().split('\n')
wrong = 0
for (f, _), x, y in zip([*files, ('all together', '')], a, b):
    same = len(x.split()) == len(y.split()) and all(p == q or 'none' not in (p, q) and abs(float(p) - float(q)) < .0001 for p, q in zip(x.split(), y.split()))
    if not same: wrong += 1; print('  ', os.path.basename(f), x, '|', y)
print('files measured', len(files), 'differences', wrong)

# What the port saves in each kind of file, as both versions read it.
paths = []
for ext in ('mp3', 'flac', 'm4a', 'ogg', 'opus', 'wav', 'aiff', 'wv'):
    p = f'{D}/save.{ext}'; paths.append(p)
    if ext == 'wv': run('ffmpeg', '-v', 'error', '-y', '-i', f'{sys.argv[2]}/audiotest.flac', '-c:a', 'wavpack', p)
    else: shutil.copy(f'{sys.argv[2]}/audiotest.{ext}', p)
    os.chmod(p, 0o644)
def job(p):
    if p.endswith('opus'): return f'file={p}\nR128_TRACK_GAIN=-2816\nR128_ALBUM_GAIN=-1024'
    return f'file={p}\nREPLAYGAIN_TRACK_GAIN=-6.00 dB\nREPLAYGAIN_TRACK_PEAK=0.987654\nREPLAYGAIN_ALBUM_GAIN=1.00 dB\nREPLAYGAIN_ALBUM_PEAK=1'
open(D + '/jobs', 'w').write('\n\n'.join(map(job, paths))); open(D + '/paths', 'w').write('\n'.join(paths))
said = run(f'{O}/parity', 'write', D + '/jobs').stdout.decode().split('\n')
lost = 0
for tool in ('tags_oracle', 'parity'):
    for p, answer, text in zip(paths, said, run(f'{O}/{tool}', 'read', D + '/paths').stdout.decode().split('\x1e')):
        gains = [l[6:] for l in text.split('\n') if l.startswith('GAINS=')]
        want = '-6.00||1.00|' if p.endswith('opus') else '-6.00|0.99|1.00|1.00'
        if gains != [want]: lost += 1; print('  ', tool, os.path.basename(p), answer, gains)
print('kinds of file', len(paths), 'differences', lost)
shutil.rmtree(D); sys.exit(bool(bad + wrong + lost))
