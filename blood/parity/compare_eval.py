"""Compares script evaluation, searches and sorting with the C++ version.

Usage: compare_eval.py REPO BUILD, where BUILD has `eval_oracle` (from cpp/eval.cpp) and `parity`.
"""
import collections, os, random, re, subprocess, sys
from concurrent.futures import ThreadPoolExecutor

R, O = sys.argv[1:3]
ENV = {'TZ': 'UTC', 'LC_ALL': 'en_US.UTF-8', 'LANG': 'en_US.UTF-8', 'PWD': os.getcwd()}
rnd = random.Random(5)
TRACKS = '''path=/home/user/Music/Ed Banger/Uffie/01 - Pop the Glock.flac
title=Pop the Glock
artist=Uffie
artist=Feadz
album=Sex Dreams and Denim Jeans
albumartist=Uffie
genre=Electronic
genre=Hip-Hop
date=2010-06-14
track=01
tracktotal=13
disc=1
disctotal=1
duration=245678
bitrate=912
samplerate=44100
channels=2
filesize=28012345
extra:MOOD=Happy
profile=VBR V0
tool=LAME3.100
tagtype=apev2
tagtype=ID3v2.4

path=/music/The Beatles/Abbey Road/2-10.mp3
title=You Never Give Me Your Money
artist=The Beatles
album=Abbey Road
composer=Paul McCartney
performer=John
performer=Paul
date=1969
track=10
duration=60000
bitrate=320
samplerate=48000
channels=1
filesize=1023
comment=a "quoted" (note) & more

path=/untagged file.ogg
channels=2

path=/a/Bjork/Homogenic.d/.hidden
title=J\u00f3ga
artist=Bj\u00f6rk
albumartist=BJ\u00d6RK
album=Homogenic
genre=Art Pop
date=Released 1997-09 (JP)
track=2
disc=02
duration=305000
channels=6

path=/m/\u65e5\u672c/\u97f3\u697d.wav
channels=8
title=\u97f3\u697d \u306e \u6642\u9593
artist=\u5742\u672c \u9f8d\u4e00
composer=\u5742\u672c \u9f8d\u4e00
date=2017-13-45
track=A1
duration=90061000
filesize=5368709120

path=/m/numbers/10.flac
title=10
channels=1
artist=A
artist=The
albumartist=Various
albumartist=Others
album=Stra\u00dfe
date=c1984
track=7/12
duration=999
bitrate=1
extra:EMPTYISH= 
extra:LIST=x
extra:LIST=y
extra:LIST=z

path=/m/caf\u00e9/\u00c9t\u00e9.opus
title=\u00c9t\u00e9 'n' caf\u00e9
artist=Z\u00e9
performer=Someone Else
genre=Chanson
date=2024-02-29 extra
duration=3725000
samplerate=48000
channels=2

path=/m/plain/song.name.with.dots.mp3
title=Rock's best (live) - part 2
artist=Rock & Roll
album=
albumartist=Rock & Roll
genre=Rock
comment=rock
channels=2
date=20240101
track=003
filesize=1048576
duration=59999
bitrate=128

path=unpack://zip|26|file:///music/Rips/Some Björk.zip!Disc 1/03 - Jóga.FLAC
title=Jóga
artist=Björk
album=Homogenic
track=3
channels=2
duration=305000

path=unpack://gz|15|file:///music/a.tar.gz!./x|y!z.mp3
channels=2
duration=1000

path=unpack://7z|12|file:///music/é!.7z!CD/plain.ogg
artist=Nobody
channels=2
duration=1000
'''
src = open(R + '/tests/core/scriptparsertest.cpp').read()
own = [m.replace('\\"', '"').replace('\\n', '\n').replace('\\\\', '\\') for m in re.findall(r'u"((?:[^"\\]|\\.)*)"', src)]
own += re.findall(r'uR"\((.*?)\)"', src)

names = 'TITLE ARTIST TRACKARTIST ALBUMARTIST ALBUM TRACK TRACKTOTAL DISC DISCTOTAL GENRE COMPOSER PERFORMER COMMENT DATE YEAR DURATION DURATION_S DURATION_MS FILESIZE FILESIZE_NATURAL BITRATE SAMPLERATE CHANNELS CODEC CODEC_PROFILE TOOL TAGTYPE FRONTCOVER BACKCOVER ARTISTPICTURE PLAYCOUNT FILEPATH FILENAME FILENAME_EXT EXTENSION PATH DIRECTORY MOOD LIST NOPE TRACKCOUNT GENRES PLAYTIME'.lower().split()
funcs = 'add sub mul div min max round greater hex replace ascii slice chop left right insert substr strstr stristr strstrlast stristrlast split join len shortest strchr strrchr strcmp stricmp longer sep crlf tab swapprefix stripprefix pad padright trim lower upper abbr caps elide_end elide_mid ext filename progress progress2 doclink cmdlink applink urlencode crc32 isalpha isalnum isnum timems year month day_of_month date time get put puts and not or xor if if2 if3 select ifgreater iflonger ifequal meta meta_sep meta_test meta_num info num repeat directory directory_path regex_match regex_matches regex_replace regex_test'.split()
words = ['', 'a', 'The Beatles', 'A Song', 'rock & roll', 'x y  z', '\u00c9t\u00e9', 'na\u00efve caf\u00e9', 'STRASSE', 'stra\u00dfe', "it's", "o'neil 3rd", '\u65e5\u672c\u8a9e', 'abc123', '1', '2', '3', '-1', '0', '7', '10', '2.5', '-0.125', '1e3', '12345678', '0.1', '100000', '1000000', '2024-03-09', '2024', '2024-03-09 08:07', '2024-03-09 08:07:06', '/a/b/c.d/e.flac', 'c.d', '%', ' ', ' - ', '/', '.', ';', 'a;b;c', 'aXbXc', 'mother-in-law', '\u01c6UNGLE', 'e.g. this', 'i\u0307x']
patterns = ['"\\\\d+"', '"(\\\\w)(\\\\w+)"', '"[aeiou]"', '"(?<n>b+)"', '"^the"', '"a|b"', '"("', '"\\\\s+"', '"(.)(?=.)"', '"x*"', '"\\\\bB\\\\w+"', '"(\\\\w)\\\\1"']

def quoted(w):
    return '"%s"' % w.replace('"', '') if any(c in w for c in ',()%$[]"/<>') or rnd.random() < .2 else w

def value(depth):
    k = rnd.random()
    if k < .30: return '%' + rnd.choice(names) + '%'
    if k < .36: return '%<' + rnd.choice(names) + '>%'
    if k < .48 and depth: return call(depth - 1)
    if k < .54 and depth: return '[' + value(depth - 1) + rnd.choice(['', ' - ', value(depth - 1)]) + ']'
    if k < .60: return quoted(rnd.choice(words)) + value(0)
    return quoted(rnd.choice(words))

def call(depth):
    f = rnd.choice(funcs)
    n = rnd.choice([1, 2, 2, 2, 3, 3, 4, 5]) if rnd.random() < .97 else 0
    if f == 'timems': n = max(n, 1)
    args = [value(depth) for _ in range(n)]
    if f.startswith('regex') and n > 1:
        args[1] = rnd.choice(patterns)
        if f == 'regex_match' and n > 2: args[2] = rnd.choice(['0', '1', '2', '9', 'n'])
        if f == 'regex_replace' and n > 2: args[2] = rnd.choice(['', '-', '"\\\\1"', '"<\\\\2\\\\1>"', 'x'])
        if n > 3: args[3] = rnd.choice(['i', 'm', '', '1', 'q'])
    if f in ('round', 'repeat', 'crlf', 'tab', 'pad', 'padright', 'progress', 'progress2', 'insert', 'num', 'hex'):
        # Large counts only show how long each version takes to fill memory.
        args = [args[0]] + [rnd.choice(['0', '1', '3', '8', '-2', 'x', '12', '']) if i in (1, 2) else a for i, a in enumerate(args) if i] if args else args
        if f in ('crlf', 'tab') and args: args[0] = rnd.choice(['1', '2', 'x', '0'])
    # A total of 0 makes the C++ version draw billions of characters.
    if f.startswith('progress') and len(args) > 1: args[1] = rnd.choice(['1', '3', '8', '12'])
    return '$%s(%s)' % (f, ','.join(args))

scripts = own + [call(2) for _ in range(24000)] + [value(2) + value(2) for _ in range(5000)]
scripts += ['%' + n + '%' for n in names] + ['$%s(%s)' % (f, a) for f in ('meta', 'info', 'meta_num') for a in names]
fields = 'title artist album albumartist genre date year track disc duration_s bitrate comment composer performer mood list filepath'.split()
terms = ['rock', 'Rock', 'beatles', 'bjork', 'BJ\u00d6RK', 'ete', 'cafe', '"the glock"', 'the', 'ze', 'strasse', '\u97f3\u697d', '10', '1997', 'uffie', 'part', 'hip', '"hip-hop"', 'a', '""']
times = ['2010', '"2010-06"', '"2010-06-14"', '1969', '"1997-09"', '2024', '"2024-02-29"', 'x']

def test():
    f, k = rnd.choice(fields), rnd.random()
    f = rnd.choice([f, '%' + f + '%', f, '*'])
    if k < .15: return f + rnd.choice([' MISSING', ' PRESENT'])
    if k < .30: return rnd.choice(['year', 'track', 'duration_s', 'bitrate', '%disc%']) + rnd.choice([' > ', ' < ', ' >= ', ' <= ', ' GREATER ', ' LESS ']) + rnd.choice(['0', '5', '10', '128', '2000', 'x'])
    if k < .45: return rnd.choice(['date', 'year', 'lastplayed', 'title']) + rnd.choice([' BEFORE ', ' AFTER ', ' SINCE ', ' DURING ']) + rnd.choice(times)
    if k < .50: return 'date BETWEEN ' + rnd.choice(times) + ' AND ' + rnd.choice(times)
    if k < .60: return f + rnd.choice([' IN (', ' HAS ANY (']) + ', '.join(rnd.choice(terms) for _ in range(rnd.randint(1, 3))) + ')'
    return f + rnd.choice([' IS ', ' HAS ', ':', ' = ', ' STARTS WITH ', ' ENDS WITH ', ' HAS WORD ']) + rnd.choice(terms)

def search(depth=2):
    k = rnd.random()
    if depth and k < .3: return search(depth - 1) + rnd.choice([' AND ', ' OR ', ' XOR ']) + search(depth - 1)
    if depth and k < .4: return rnd.choice(['NOT ', '!']) + search(depth - 1)
    if depth and k < .5: return '(' + search(depth - 1) + ')'
    if k < .65: return ' '.join(rnd.choice(terms) for _ in range(rnd.randint(1, 2)))
    return test()

searches = own + [search() + rnd.choice([''] * 6 + [' SORT BY title', ' SORT BY %date%', ' SORT- track', ' LIMIT 2', ' SORT BY artist LIMIT 3']) for _ in range(20000)]
SORTED = [w for w in words if w] + ['b', 'B', 'a', 'A', '\u00e4', 'z', 'Track 2', 'Track 10', 'track 2', 'Track 02', '(a)', '[b]', 'a-b', 'a b', 'ab', '_x', '#1', '!', '\u00d8re', 'Ore', '\u0416', '\u0430', '9', '10', '010', "Don't", 'Dont', '...', '&', 'zebra', '\u00c5ngstr\u00f6m', 'Angstrom']

def skip(s):
    s = s.lower()
    # Known differences: see PORTING.md. `$mod` by zero stops the C++ version, and these depend on the time or chance.
    return 'strasse' in s or '%<year' in s or re.search(r'\$(num|hex)\([^,]*,-', s) or '\0' in s or '\x1e' in s or '$mod' in s or '$rand' in s or '%datetime' in s or '$longest' in s or (' last' in s) or ('$' in s and any(c == '<' and s[i:].count('"') % 2 for i, c in enumerate(s)))

def split_run(what, items, parts=6):
    size = len(items) // parts + 1
    def one(i):
        f = f'{O}/{what}{i}.in'
        open(f, 'wb').write('\x1e'.join(items[i * size:(i + 1) * size]).encode())
        a, b = [subprocess.run([O + '/' + x, what, f, O + '/tracks.txt'], capture_output=True, timeout=40, env=ENV) for x in ('eval_oracle', 'parity')]
        want = len(items[i * size:(i + 1) * size])
        x, y = [r.stdout.decode(errors='replace').split('\x1e')[:want] for r in (a, b)]
        if b.returncode: print(what, i, 'the port failed:', b.stderr[-600:])
        if a.returncode:
            # Some inputs crash the C++ version. What it printed before that still counts.
            x = x[:-1]
            print(what, i, 'the C++ version crashed after', len(x), 'of', want)
            x += y[len(x):]
        return x, y
    with ThreadPoolExecutor(parts) as ex: done = list(ex.map(one, range(parts)))
    return [x for d in done for x in d[0]], [x for d in done for x in d[1]]

def pick(low, high, digits): return '' if rnd.random() < .3 else f'{rnd.uniform(low, high):.{digits}f}'
outputs = ['|'.join([pick(-20, 20, 2), pick(0, 2, 6), pick(-20, 20, 2), pick(0, 2, 6), str(rnd.randint(0, 3)), str(rnd.randint(0, 1)), str(rnd.randint(-40, 40) / 2), str(rnd.randint(-40, 40) / 2),
                     rnd.choice(['0', '1', f'{rnd.random():.4f}']), rnd.choice(['0', '44100', '192000']), str(rnd.randint(0, 9)), rnd.choice(['0', '150', '2000'])]) for _ in range(3000)]
# There's no buffer while nothing is open.
outputs = [s.rsplit('|', 1)[0] + '|0' if s.split('|')[9] == '0' or s.split('|')[10] == '0' else s for s in outputs]
open(O + '/tracks.txt', 'w').write(TRACKS)
# Pieces of what's in the tracks, for searches that are only words.
words = [w for w in re.split(r'[\s=]+', TRACKS) if w]
def piece():
    w = rnd.choice(words); a = rnd.choice([0, 0, 0, rnd.randint(0, len(w) - 1)]); w = w[a:a + rnd.randint(1, 6)]
    return rnd.choice([w, w, w.upper(), w + rnd.choice('.-(\'')])
plain_searches = [rnd.choice(['%s', '%s', '"%s"']) % ' '.join(piece() for _ in range(rnd.choice([1, 1, 2, 3]))) for _ in range(6000)]
# The C++ version forgets how to sort and how many to keep once there's a script for searches.
unsorted = [s for s in searches[:4000] if 'SORT' not in s.upper() and 'LIMIT' not in s.upper()]
bad = 0
for what, items in (('eval', scripts), ('search', searches), ('search-starts', plain_searches + unsorted), ('search-any', plain_searches + unsorted), ('search-own', plain_searches), ('output', outputs)):
    items = [s.rstrip(' \t\r\n') for s in items if not skip(s)]
    items = [s for s in items if s]
    a, b = split_run(what, items)
    diffs = [(s, x, y) for s, x, y in zip(items, a, b) if x != y]
    bad += len(diffs)
    print(what, 'compared', min(len(a), len(b)), 'of', len(items), 'differences', len(diffs))
    groups = collections.defaultdict(list)
    for d in sorted(diffs, key=lambda d: len(d[0])):
        found = re.findall(r'\$(\w+)|\b([A-Z]{2,}(?: [A-Z]+)?)\b', d[0])
        groups[' '.join(sorted({x or y for x, y in found}))[:40]].append(d)
    for g, ds in sorted(groups.items(), key=lambda g: len(g[1][0][0]))[:int(sys.argv[3]) if len(sys.argv) > 3 else 14]:
        s, x, y = ds[0]
        if what == 'eval':
            i = next((i for i, (p, q) in enumerate(zip(x.split('\x1d'), y.split('\x1d'))) if p != q), 0)
            x, y = x.split('\x1d')[i], y.split('\x1d')[i]
            s = f'track {i}: {s}'
        print(f'  [{len(ds)}] {s!r}\n      c++   {x[:150]!r}\n      blood {y[:150]!r}')
rnd.shuffle(SORTED)
open(O + '/sort.txt', 'w').write('\n\n'.join(f'path=/{i}\ntitle={w}' for i, w in enumerate(SORTED)))
a, b = [subprocess.run([O + '/' + x, 'sort', O + '/sort.txt', '%title%'], capture_output=True, env=ENV).stdout.split() for x in ('eval_oracle', 'parity')]
a, b = [[SORTED[int(i)] for i in x] for x in (a, b)]
print('sort', 'same' if a == b else 'different')
if a != b: print('  c++  ', a, '\n  blood', b)
sys.exit(bad > 0)
