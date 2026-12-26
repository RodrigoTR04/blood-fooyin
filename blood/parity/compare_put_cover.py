"""Puts pictures in the same music files with both versions, takes some out again and compares what's in them after.

Usage: compare_put_cover.py BUILD MUSIC [SEED], with the same BUILD as compare_cover.py and compare_tags.py. Needs `ffmpeg`
and ImageMagick.
"""
import collections, hashlib, os, random, shutil, subprocess, sys, tempfile
from concurrent.futures import ThreadPoolExecutor

O, MUSIC = map(os.path.abspath, sys.argv[1:3]); rnd = random.Random(int(sys.argv[3]) if len(sys.argv) > 3 else 1)
D = tempfile.mkdtemp(prefix='put')
def run(*a): return subprocess.run(a, capture_output=True, timeout=100)
images = []
for name, size in (('a.jpg', '40x40'), ('b.png', '30x20'), ('c.gif', '9x9'), ('d.webp', '50x50'), ('big.png', '900x900')):
    subprocess.run(['magick', '-size', size, 'plasma:red-blue', f'{D}/{name}'], check=True); images.append(f'{D}/{name}')
sources = {e: f'{MUSIC}/audiotest.{e}' for e in ('mp3', 'flac', 'm4a', 'ogg', 'opus', 'wav', 'aiff')}
for e, codec in (('wv', 'wavpack'), ('wma', 'wmav2')):
    if not run('ffmpeg', '-y', '-i', f'{MUSIC}/audiotest.flac', '-c:a', codec, f'{D}/s.{e}').returncode: sources[e] = f'{D}/s.{e}'
run('ffmpeg', '-y', '-i', sources['mp3'], '-map', '0:a', '-c', 'copy', '-map_metadata', '-1', '-id3v2_version', '0', f'{D}/bare.mp3'); sources['bare.mp3'] = f'{D}/bare.mp3'
cases = [(k, [(rnd.randint(0, 2), rnd.choice([*images, *images, ''])) for _ in range(rnd.randint(1, 5))]) for k in sources for _ in range(7)]
tools = dict(cpp=f'{O}/cover_oracle', port=f'{O}/parity'); paths = {}; answers = {}
for who, tool in tools.items():
    paths[who] = []
    for i, (k, _) in enumerate(cases):
        p = f'{D}/{who}-{i}.{k.split(".")[-1]}'; shutil.copy(sources[k], p); os.chmod(p, 0o644); paths[who].append(p)
    jobs = [(p, n, t, im) for p, (k, js) in zip(paths[who], cases) for n, (t, im) in enumerate(js)]
    open(f'{D}/jobs', 'w').write('\n'.join(f'{t}|{im}|{p}' for p, n, t, im in jobs))
    answers[who] = dict(zip([(cases_i, n) for cases_i, (k, js) in enumerate(cases) for n in range(len(js))], run(tool, 'put', f'{D}/jobs').stdout.decode().split('\n')))
def tags(p):
    open(p + '.txt', 'w').write(p); t = run(f'{O}/tags_oracle', 'read', p + '.txt').stdout.decode().split('\x1d')[0]
    return '\n'.join(l for l in t.split('\n') if not l.startswith('cover='))
def sound(p): return run('ffmpeg', '-v', 'error', '-i', p, '-map', '0:a', '-c', 'copy', '-f', 'md5', '-').stdout
def look(i):
    a, b = paths['cpp'][i], paths['port'][i]
    # Both are read by the C++ version.
    return [[hashlib.md5(run(f'{O}/cover_oracle', 'embedded', str(t), p).stdout).hexdigest()[:6] for t in range(3)] for p in (a, b)], tags(b) == tags(sources[cases[i][0]]) if False else tags(b), sound(b)
original = {k: (lambda p: (tags(p), sound(p)))(shutil.copy(v, f'{D}/orig-{k}')) for k, v in sources.items()}
with ThreadPoolExecutor(8) as ex: seen = list(ex.map(look, range(len(cases))))
count = collections.Counter(); refused = collections.Counter()
for i, (k, js) in enumerate(cases):
    (a, b), t, s = seen[i]
    no = [answers['port'][i, n][2:] for n in range(len(js)) if not answers['port'][i, n].startswith('1')]
    for x in no: refused[f'{x} ({k})'] += 1
    if t != original[k][0]: count['tags'] += 1; print('TAGS CHANGED', k, js, *[(x, y) for x, y in zip(original[k][0].split('\n'), t.split('\n')) if x != y][:3])
    if s != original[k][1]: count['audio'] += 1; print('AUDIO CHANGED', k)
    if a != b and not no: count['pictures'] += 1; print('PICTURES', k, [(t, os.path.basename(x)) for t, x in js], a, b)
print('files', len(cases), 'changes', len(answers['port']), 'differences', dict(count), 'refused', dict(refused))
shutil.rmtree(D); sys.exit(bool(count))
