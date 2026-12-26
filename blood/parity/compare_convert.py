"""Compares converted files with the C++ version's. Usage: compare_convert.py BUILD AUDIO [SEED], where BUILD has
`convert_oracle` (from cpp/convert.cpp) and `parity`, and AUDIO is tests/data/audio."""
import itertools, os, random, shutil, subprocess, sys
O, A = map(os.path.abspath, sys.argv[1:3])
rnd = random.Random(int(sys.argv[3]) if len(sys.argv) > 3 else 1)
D = O + '/convert'; shutil.rmtree(D, True)
for d in ('in', 'c', 'b'): os.makedirs(D + '/' + d)
def make(name, rate, channels, *how):
    f = '%s/in/%s' % (D, name)
    subprocess.run(['ffmpeg', '-v', 'error', '-f', 'lavfi', '-i', '|'.join(["aevalsrc='0.7*sin(2*PI*t*%d)+0.2*(random(%d)-0.5)" % (220 + 110 * c, c) if not c else '0.7*sin(2*PI*t*%d)+0.2*(random(%d)-0.5)' % (220 + 110 * c, c) for c in range(channels)]) + "':s=%d:d=1.3" % rate, *how, f], check=True)
    return f
S = [make('s16.flac', 44100, 2, '-sample_fmt', 's16', '-metadata', 'REPLAYGAIN_TRACK_GAIN=-6.5 dB', '-metadata', 'REPLAYGAIN_ALBUM_GAIN=+9.0 dB', '-metadata', 'REPLAYGAIN_ALBUM_PEAK=0.875'), make('s24.flac', 96000, 2, '-sample_fmt', 's32'),
     make('u8.wav', 22050, 1, '-c:a', 'pcm_u8'), make('s24.wav', 48000, 2, '-c:a', 'pcm_s24le'), make('s32.wav', 48000, 1, '-c:a', 'pcm_s32le'),
     make('f32.wav', 44100, 2, '-c:a', 'pcm_f32le'), make('f64.wav', 192000, 2, '-c:a', 'pcm_f64le'), make('six.wav', 48000, 6, '-c:a', 'pcm_s16le'), make('odd.wav', 37000, 2, '-c:a', 'pcm_s16le')]
S += [A + '/' + f for f in sorted(os.listdir(A)) if not f.endswith('.tak')]
B = lambda f, r, k=0, q=0, l=-1, b=0: (f, r, k, q, l, b)
F = [B('flac', 'lossless', l=l, b=b) for l, b in ((5, 0), (0, 16), (12, 24), (8, 32))] + [B('alac', 'lossless', b=b) for b in (0, 16, 24)] + [B('wavpack', 'lossless', l=l, b=b) for l, b in ((2, 0), (0, 8), (4, 24))]
F += [B('wav', 'plain', b=b) for b in (0, 8, 16, 24, 32)] + [B('mp3', 'quality', 192, 2, 2), B('mp3', 'quality', 192, 7, 5), B('mp3', 'average', 160, 2, 2), B('mp3', 'constant', 320, 2, 0)]
F += [B('aac', 'constant', 256, 2), B('aac', 'quality', 256, 1.3), B('vorbis', 'quality', 0, 5), B('vorbis', 'quality', 0, 9), B('opus', 'variable', 128, 0, 10), B('opus', 'constrained', 64, 0, 3), B('opus', 'constant', 96, 0, 10)]
E = {'aac': 'm4a', 'alac': 'm4a', 'wavpack': 'wv', 'vorbis': 'ogg'}
plain = ('fitting', 1300, 100)
jobs = [(s, f, 'none', plain) for s, f in itertools.product(S, F)] + [(s, f, rnd.choice(('track', 'album')), plain) for s, f in rnd.sample(list(itertools.product(S, F)), 80)] + [(S[0], f, g, plain) for f in F for g in ('track', 'album')]
# Dither and only a part of the track.
W = [f for f in F if f[0] in ('flac', 'alac', 'wavpack', 'wav')]
jobs += [(s, f, 'none', (d, 1300, 100)) for s, f in itertools.product(S, W) for d in ('never', 'lossy', 'always')]
jobs += [(s, f, rnd.choice(('none', 'track')), ('fitting', rnd.randint(1, 1300), rnd.choice((1, 10, 20, 50, 99)))) for s, f in rnd.sample(list(itertools.product(S, F)), 120)]
def run(kind):
    with open('%s/%s.list' % (D, kind), 'w') as l:
        for i, (s, f, g, m) in enumerate(jobs): l.write('|'.join([s, *map(str, f), g, '%s/%s/%d.%s' % (D, kind, i, E.get(f[0], f[0])), *map(str, m)]) + '\n')
    return subprocess.Popen([O + '/convert_oracle', '%s/c.list' % D] if kind == 'c' else [O + '/parity', 'convert', '%s/b.list' % D], stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, env=dict(os.environ, QT_QPA_PLATFORM='offscreen'))
p = [run('c'), run('b')]; said = [x.communicate()[0].decode().split('\n') for x in p]
def packets(f): return subprocess.run(['ffmpeg', '-v', 'error', '-i', f, '-map', '0', '-c', 'copy', '-f', 'framemd5', '-'], capture_output=True).stdout
bad = refused = 0
for i, (s, f, g, m) in enumerate(jobs):
    a, b = ['%s/%s/%d.%s' % (D, k, i, E.get(f[0], f[0])) for k in 'cb']
    x, y = said[0][i], said[1][i]
    # FFmpeg cuts 32 bits to 24 for these, in both versions, and the port's check notices.
    if 's32.wav' in s and f[0] in ('flac', 'alac') and 'same sound' in y: y = 'ok'
    if (x == 'ok') != (y == 'ok'): bad += 1; print(os.path.basename(s), f, g, m, '\n   c++  ', x, '\n   blood', y); continue
    if x != 'ok': refused += 1; continue
    # Ogg streams have a random number in every page.
    same = packets(a) == packets(b) and os.path.getsize(a) == os.path.getsize(b) if f[0] in ('opus', 'vorbis') else open(a, 'rb').read() == open(b, 'rb').read()
    if not same: bad += 1; print(os.path.basename(s), f, g, m, 'sizes', os.path.getsize(a), os.path.getsize(b))
print('files', len(jobs), 'refused by both', refused, 'different', bad); sys.exit(bool(bad))
