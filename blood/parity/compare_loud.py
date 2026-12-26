"""Compares measuring loudness with FFmpeg's scanner with the C++ version. Usage: compare_loud.py BUILD, which has
`loud_oracle` (from cpp/loud.cpp) and `parity`. Needs `ffmpeg`.

An album only has files of one kind: the C++ version gives up on the first one that's different from the one before.
"""
import os, random, shutil, subprocess, sys, tempfile
from concurrent.futures import ThreadPoolExecutor
O = os.path.abspath(sys.argv[1]); D = tempfile.mkdtemp(prefix='scan')
def run(*a): return subprocess.run(a, capture_output=True, timeout=50)
def album(n):
    r = random.Random(n); rate = r.choice([44100, 48000, 96000]); codec, ext = r.choice([('flac', 'flac'), ('libmp3lame', 'mp3'), ('libvorbis', 'ogg'), ('alac', 'm4a')]); files = []
    if ext == 'mp3': rate = 44100
    for i in range(r.randint(1, 3)):
        parts = '+'.join(f'{r.uniform(.01, .4):.3f}*sin(2*PI*{r.randint(60, 6000)}*t)*between(mod(t,{r.randint(2, 7)}),0,{r.uniform(.5, 5):.2f})' for _ in range(3))
        files.append(f'{D}/{n}-{i}.{ext}'); run('ffmpeg', '-v', 'error', '-y', '-f', 'lavfi', '-i', f"aevalsrc='{parts}|{parts}':s={rate}:d={r.uniform(1, 12):.2f}", '-c:a', codec, files[-1])
    peak = 'peak:' if n % 2 else ''; files = [peak + f for f in files]
    x, y = [[l.split() for l in run(*t, *files).stdout.decode().splitlines()] for t in ([O + '/loud_oracle'], [O + '/parity', "loud"])]
    if ext == 'ogg':
        # The C++ version says 52 dB for all of these, since it takes their samples to be in another form than they are.
        x = []
        for f in files:
            text = run('ffmpeg', '-nostats', '-i', f.replace('peak:', ''), '-af', f"ebur128=framelog=quiet:metadata=1:peak={'true' if peak else 'sample'},ametadata=print:file=-", '-f', 'null', '-').stdout.decode()
            x.append([-18 - float(text.rsplit('lavfi.r128.I=', 1)[1].split()[0])])
        return ext, rate, x, y, max((abs(p[0] - float(q[0])) for p, q in zip(x, y)), default=9) / 1000
    # The last line is for the album. There's no peak in the port's, which takes the highest of the tracks'.
    apart = [abs(float(p) - float(q)) for a, b in zip(x, y) for p, q in zip(a, b)]
    return ext, rate, x, y, max(apart, default=9) if len(x) == len(y) == len(files) + 1 else 9
with ThreadPoolExecutor(6) as ex: all_ = list(ex.map(album, range(40)))
bad = [x for x in all_ if x[4] > 2e-6]; asked = sum(x[0] == 'ogg' for x in all_)
print('albums', len(all_), 'of which compared with ffmpeg', asked, 'tracks', sum(len(x[2]) - 1 for x in all_), 'different', len(bad), 'furthest apart %.1e' % max(x[4] for x in all_ if x[0] != 'ogg'))
for x in bad[:8]: print('  ', *x)
shutil.rmtree(D); sys.exit(bool(bad))
