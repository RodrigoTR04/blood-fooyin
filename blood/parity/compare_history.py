"""Compares track hashes, history statistics, imports, exports and phone path matching with the C++ version.

Usage: compare_history.py BUILD [tracks|imports|reports], where BUILD has `history_oracle` (from cpp/history.cpp) and `parity`.
"""
import json, os, random, subprocess, sys
from concurrent.futures import ThreadPoolExecutor

O = sys.argv[1]
PARTS = sys.argv[2:] or ['tracks', 'imports', 'reports']
DAY = 86400000

def both(args, tz='UTC'):
    out = [subprocess.run([f'{O}/{x}', *args], capture_output=True, timeout=60, env={'TZ': tz}) for x in ('history_oracle', 'parity')]
    for x, r in zip(('C++', 'port'), out):
        if r.returncode: print(x, 'failed', args[0], r.returncode, r.stderr[-400:])
    return [r.stdout.decode(errors='replace') for r in out]

def history(rnd, n, zone_span):
    names = ['Björk', 'The Beatles', 'A "quoted" \\ one', '坂本', 'Zé', 'Ed', 'emoji 🎵', '\uffee last', 'tab\there', 'AC/DC']
    tracks = []
    for i in range(rnd.randint(3, 60)):
        album = rnd.choice(['', 'Greatest Hits', 'One', 'Two', 'Homogenic'])
        tracks.append(dict(hash='%032x' % rnd.getrandbits(128), title=f'Song {i}', artists=rnd.sample(names, rnd.randint(0, 3)), album=album,
                           albumArtists=rnd.sample(names[:5], rnd.randint(0, 2)), genres=rnd.sample(['Rock', 'Pop', 'Jazz', ''], rnd.randint(0, 3)),
                           composers=rnd.sample(names, rnd.randint(0, 1)), year=rnd.choice([0, -1, 1969, 1997, 2010, 2024]),
                           duration=rnd.choice([0, 999, 180000, 245678, 3600000]), bitrate=rnd.choice([0, 96, 128, 255, 256, 320, 912]), lossless=rnd.choice([-1, 0, 1])))
    start = 1700000000000 - rnd.randint(0, 400) * DAY
    at, listens = start, []
    for _ in range(n):
        at += rnd.choice([1, 60000, 200000, 245678, 900000, 1500000, 4000000, DAY // 2, DAY, 3 * DAY, 200 * DAY if rnd.random() < .05 else 5000])
        if at > 1797000000000: break
        t = dict(rnd.choice(tracks[:8] if rnd.random() < .5 else tracks))
        after = rnd.choice([-1, 0, t['duration'] // 2, 240000])
        listens.append(dict(t, timestamp=at, source=0, origin='', countedAfter=after, countedAt=rnd.choice([-1, after, t['duration']])))
    return dict(format='fooyin-listening-history', version=1, exported=start, device=dict(id='dev-1', name='Desk "1" / é'),
                sources=[dict(id=0, kind='fooyin', device='dev-1', name='Desk "1" / é')], listens=listens), start // DAY, at // DAY

def one(seed):
    rnd = random.Random(seed)
    f = f'{O}/hist{seed}.json'
    data, first, last = history(rnd, rnd.choice([0, 1, 5, 60, 400, 1500]), 0)
    if seed % 6 == 5:
        # Files that have been damaged, or merged from several devices.
        data['sources'] += [dict(id=1, kind='fooyin', device='dev-2', name='B', aliases=[dict(device='dev-3', name='C')]), dict(id=2, kind='namida', device='ph', name='Phone')]
        for l in data['listens']: l.update(rnd.choice([dict(source=0, origin=''), dict(source=1, origin='fooyin:dev-3'), dict(source=1, origin='fooyin:dev-2'), dict(source=2, origin='namida')]))
        if rnd.random() < .5: data.update(rnd.choice([dict(version=3), dict(format='x'), dict(device={}), dict(sources=[dict(id=0, kind='fooyin', device='other', name='')]), dict(sources=[])]))
        for l in data['listens'][:5]: l.update(rnd.choice([dict(timestamp=5), dict(duration=-4), dict(hash=''), dict(countedAt=10 ** 12), dict(year='x'), dict(duration=1.5)]))
    open(f, 'w').write(json.dumps(data, ensure_ascii=rnd.random() < .5))
    bad = []
    tz = rnd.choice(['UTC', 'Europe/Madrid', 'America/New_York', 'Asia/Kolkata', 'Australia/Lord_Howe'])
    a, b = both(['rewrite', f], tz)
    if a != b: bad.append(('rewrite', seed, tz, next(((a[max(i - 60, 0):i + 60], b[max(i - 60, 0):i + 60]) for i, (x, y) in enumerate(zip(a, b)) if x != y), (len(a), len(b)))))
    for lo, hi in [(first - 3, last + 1), (last - 30, last), (first + 100, first + 130), (last + 5, last + 9)]:
        a, b = both(['stats', f, str(lo), str(hi)], tz)
        if a != b: bad.append(('stats', seed, tz, [(x[:200], y[:200]) for x, y in zip(a.split('\n'), b.split('\n')) if x != y][:2] or (len(a), len(b))))
    # Two tracks can tie for the longest streak, and the C++ version picks either.
    return [b for b in bad if not (b[0] == 'stats' and isinstance(b[3], list) and len(b[3]) == 1 and b[3][0][0].startswith('streak ') and b[3][0][0].rsplit('|', 3)[1] == b[3][0][1].rsplit('|', 3)[1])]

rnd = random.Random(1)
folders = ['Björk', 'Bjo\u0308rk', 'CD1', 'Disc 2', 'disk-10', 'Homogenic', 'Royal: Original', 'Royal_ Original', 'Music', 'Live.', 'Live', 'Vol. 3', 'side b', 'What?', 'STRASSE', 'Straße', 'bonus tracks']
files = ['01 - Intro.mp3', '01 - Intro.flac', 'Jóga.mp3', 'Jo\u0301ga.flac', 'Who_.mp3', 'Who?.mp3', 'a.b.c.ogg', '.hidden', 'x', 'X.MP3', 'x .mp3', 'Two  .flac']
def path(root): return root + '/'.join([rnd.choice(folders) for _ in range(rnd.randint(0, 3))] + [rnd.choice(files)])
library = [f'path={path("/home/me/Music/")}\ntitle={rnd.choice(["", "T%d" % i, "Same"])}\nartist=A\nartist=Bé\nalbum={rnd.choice(["", "One"])}\ntrack={rnd.choice(["", "3", "3/12"])}\ndisc={rnd.choice(["", "1"])}' for i in range(120)]
open(O + '/lib.txt', 'w').write('\n\n'.join(library))
open(O + '/paths.txt', 'w').write('\n'.join(rnd.choice([path('/storage/emulated/0/Music/'), path('C:\\Music\\').replace('/', '\\'), l.split('\n')[0][5:]]) for l in library * 40))
total = 0
for what, args in (('hash', [O + '/lib.txt']), ('match', [O + '/lib.txt', O + '/paths.txt'])) if 'tracks' in PARTS else ():
    a, b = [x.split('\n') for x in both([what, *args])]
    source = open(args[-1]).read().split('\n\n' if what == 'hash' else '\n')
    d = [(s, x, y) for s, x, y in zip(source, a, b) if x != y]
    total += len(d) + (len(a) != len(b))
    print(what, 'compared', len(a) - 1, 'differences', len(d), 'found', sum(x not in ('-1', '') for x in a), *d[:4], sep='\n   ' if d else ' ')

def merges(seed):
    """Several devices import from each other in every order, with some listens in more than one file."""
    rnd = random.Random(seed)
    devices, times = ['dev-1', 'dev-2', 'dev-3', 'dev-4', 'dev-5'], [1700000000000 + i * 1000 for i in range(rnd.choice([3, 30, 200]))]
    def entry(at, h): return dict(timestamp=at, hash=h, title='T' + h, artists=['A'], album='', albumArtists=[], genres=[], composers=[], year=2000, duration=1000, bitrate=1, lossless=1, countedAfter=5, countedAt=6)
    # Two phones never have a listen at the same millisecond, as nothing could tell those apart.
    heard = {d: [(t + 500 * (d == 'p2'), rnd.choice('abc')) for t in times for _ in range(rnd.choice([0, 0, 1, 1, 2]))] for d in devices + ['p1', 'p2']}
    phones = {d: [(t, rnd.choice(library).split('\n')[0][5:].replace('/home/me/Music', '/storage/emulated/0/Music')) for t, _ in heard[d]] for d in ('p1', 'p2')}
    files = []
    for n in range(rnd.randint(1, 6)):
        f = f'{O}/merge{seed}-{n}.json'
        if rnd.random() < .3:
            data = [dict(dateAdded=t, track=p) for t, p in phones[rnd.choice(['p1', 'p2'])] if rnd.random() < .8]
        else:
            me = rnd.choice(devices); rest = [d for d in devices if d != me]; rnd.shuffle(rest)
            groups, left = [(me, [me])], rest[:rnd.randint(0, 4)]
            while left: k = rnd.randint(1, min(3, len(left))); groups.append((left[0], left[:k])); left = left[k:]
            sources, listens = [], []
            for i, (d, parts) in enumerate(groups):
                src = dict(id=i, kind='fooyin', device=d, name='N' + d)
                if len(parts) > 1: src['aliases'] = [dict(device=p, name='alias ' + p) for p in parts[1:]]
                sources.append(src)
                for p in parts: listens += [dict(entry(t, h), source=i, origin='fooyin:' + p) for t, h in heard[p] if rnd.random() < .7]
            for p in ('p1', 'p2'):
                if rnd.random() < .4:
                    sources.append(dict(id=len(sources), kind='namida', device=f'{p}-{me}', name=rnd.choice(['Phone', 'Tablet'])))
                    listens += [dict(entry(t, h), source=len(sources) - 1, origin='namida') for t, h in heard[p] if rnd.random() < .7]
            data = dict(format='fooyin-listening-history', version=2, exported=1, device=dict(id=me, name='N' + me), sources=sources, listens=listens)
        open(f, 'w').write(json.dumps(data)); files.append(f)
    out = []
    for x in ('history_oracle', 'parity'):
        db = f'{O}/merge{seed}.db'
        for name in (db, db + '-wal', db + '-shm', db + '.json'):
            if os.path.exists(name): os.remove(name)
        r = subprocess.run([f'{O}/{x}', 'merge', db, O + '/lib.txt', *files], capture_output=True, timeout=60)
        *steps, last = r.stdout.decode().strip().split('\n') if r.stdout else ['', '{}']
        try: e = json.loads(last)
        except ValueError: out.append((steps, last, r.stderr[-300:])); continue
        e.pop('exported', None)
        # New phones get a random id, and listens at the same time can be in either order.
        for s in e.get('sources', []):
            s.get('aliases', []).sort(key=str)
            if s['kind'] == 'namida' and not s['device'].startswith(('p1-', 'p2-')): s['device'] = 'new'
        # The port goes by the file's extension for this, and the C++ version by its codec, which these tracks don't have.
        for l in e.get('listens', []):
            if l['origin'] == 'namida': l.pop('lossless')
        e.get('listens', []).sort(key=lambda l: json.dumps(l, sort_keys=True))
        out.append((steps, e))
    return [] if out[0] == out[1] else [(seed, [(a, b) for a, b in zip(*[o[0] for o in out]) if a != b][:2] or [[(k, str(v)[:300]) for k, v in o[1].items() if v != out[1 - i][1].get(k)] for i, o in enumerate(out)] if all(len(o) == 2 for o in out) else out)]

with ThreadPoolExecutor(8) as ex: merged = [x for r in ex.map(merges, range(200 if 'imports' in PARTS else 0)) for x in r]
total += len(merged)
if 'imports' in PARTS: print('import orders compared 200, differences', len(merged))
for b in merged[:5]: print('  ', b)
with ThreadPoolExecutor(8) as ex: bad = [x for r in ex.map(one, range(100 if 'reports' in PARTS else 0)) for x in r]
if 'reports' in PARTS: print('histories compared 100, with 400 reports, differences', len(bad))
for b in bad[:8]: print('  ', b)
sys.exit(total + len(bad) > 0)
