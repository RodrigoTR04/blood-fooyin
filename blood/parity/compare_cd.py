"""Compares the logic for audio CDs with the C++ version's on made-up CDs. Usage: compare_cd.py BUILD, where BUILD has
`cd_oracle` (from cpp/cd.cpp) and `parity`."""
import binascii, os, random, subprocess, sys, tempfile
O = os.path.abspath(sys.argv[1]); R = random.Random(5); lines = []
def cd(valid=True, longest=30000):
    n = R.choice([1, 2, 3, 12, R.randint(1, 99)]); first = R.choice([1, 1, 1, R.randint(1, 5)]); first = min(first, 100 - n); at = R.choice([0, 0, 0, 0, 32, R.randint(0, 300)]); t = []
    for i in range(n):
        end = at + R.randint(300, longest); t.append([first + i, at, end, int(R.random() > .06)]); at = end
    c = [first, first + n - 1, at, t]
    if not valid:
        k = R.randint(0, 8)
        if k == 0: c[0] = 0
        elif k == 1: c[1] += R.choice([-1, 1, 99])
        elif k == 2: c[2] += R.choice([-1, 1, -at, 2 ** 31 - 100])
        elif k == 3: R.choice(t)[1] += R.choice([-1, 1])
        elif k == 4: R.choice(t)[0] += 1
        elif k == 5: R.choice(t)[2] = 0
        elif k == 6:
            for x in t: x[3] = 0
        elif k == 7: t.pop()
        else: t[0][1] = -5
    return c
def show(c): return '%d %d %d %s' % (c[0], c[1], c[2], ','.join('%d:%d:%d:%d' % tuple(x) for x in c[3]))
def crc(b):
    x = 0
    for v in b:
        x ^= v << 8
        for _ in range(8): x = (x << 1 ^ 0x1021 if x & 0x8000 else x << 1) & 0xffff
    return (x ^ 0xffff).to_bytes(2, 'big')
bcd = lambda n: n // 10 << 4 | n % 10
for i in range(4000): lines.append('T' + show(cd(i % 4 > 0)))
for i in range(20000):
    at = R.randint(0, 400000); a = at + 150; b = [R.choice([1, 1, 1, 0x41, 0x21, 2, 3, 4]), bcd(R.randint(0, 99)), bcd(R.randint(0, 3)), bcd(R.randint(0, 70)), bcd(R.randint(0, 59)), bcd(R.randint(0, 74)), 0, bcd(a // 4500 % 100), bcd(a // 75 % 60), bcd(a % 75)]
    if R.random() < .3: b[R.randrange(10)] = R.randrange(256)
    b = bytes(b) + crc(bytes(b)) + bytes(4)
    if R.random() < .1: b = bytes([b[0] ^ 1]) + b[1:]
    if R.random() < .02: b = b[:R.randint(0, 15)]
    lines.append('Q%s|%d' % (binascii.hexlify(b).decode(), at + R.choice([0, 0, 0, 0, 1])))
for i in range(4000):
    c = cd(); g = [R.choice([0, 0, 1, 2, 150, R.randint(0, 299)]) for _ in c[3]]; lines.append('G%s|%s|%d|%d' % (show(c), ','.join(map(str, g)), R.choice(c[3])[0], R.randint(0, 40)))
for i in range(8000):
    c = cd(longest=900); t = R.choice(c[3]); n = (t[2] - t[1]) * 588; at = R.choice([0, R.randint(0, n), max(0, n - R.randint(0, 9000))]); k = min(n - at, R.randint(1, 9408))
    if t[3] and k: lines.append('W%s|%d|%d|%d|%d' % (show(c), t[0], at, k, R.choice([0, 6, -6, 667, -1164, R.randint(-44100, 44100)])))
names = ['ASUS - DRW-24B1ST', 'HL-DT-ST - DVDRAM GH24NSC0', 'LG Electronics - DVDRAM GH24NSC0', 'MATSHITA - DVD-R UJ-857', 'Panasonic - DVD-R UJ857', 'PIONEER - BD-RW BDR-XD05', '&amp;Co - A&nbsp;1', 'LITE-ON - LTR', 'JLMS - LTR', '']
for i in range(1500):
    rows = ''.join('<TR%s>%s</tr>\n' % (R.choice(['', ' bgcolor="#eee"']), ''.join('<%s>%s</%s>' % (h, R.choice(['%s', '<font size="2">%s</font>', ' %s\n ']) % v, h.split()[0]) for h, v in zip([R.choice(['td', 'td align="center"', 'TH'])] * 4, [R.choice(names), R.choice(['+667', '-6', '0', '102', '[Purged]', 'x', '+']), R.choice(['12', '4821', '', 'n']), R.choice(['100%', '54 %', '101%', '9'])][:R.choice([4, 4, 4, 4, 1, 2])]))) for _ in range(R.randint(0, 9)))
    v, m = R.choice([('HL-DT-ST', 'DVDRAM GH24NSC0'), ('MATSHITA', 'DVD-R   UJ-857'), ('ASUS', 'DRW-24B1ST'), ('Lite-On', 'LTR'), ('no', 'one')]); lines.append('D<table>%s</table>|%s|%s' % (rows, v, m))
word = lambda: R.choice(['', '', 'Made up', 'Älter', 'x']); words = lambda: '~'.join(word() for _ in range(6))
for i in range(3000): c = cd(i % 9 > 0); lines.append('L%s|%s' % (show(c), '|'.join(words() for _ in range(1 + R.choice([0, len(c[3])])))))
f = tempfile.NamedTemporaryFile('w', suffix='.txt', delete=False); f.write('\x1e'.join(lines)); f.close()
a, b = ([(x.split(' ')[0] if i < len(lines) and lines[i][0] == 'G' else x) for i, x in enumerate(z)] for z in (subprocess.run(x, capture_output=True).stdout.decode().split('\n') for x in ([O + '/cd_oracle', f.name], [O + '/parity', 'cd', f.name]))); os.unlink(f.name)
for k, what in dict(T='contents', Q='places on the CD', G='gaps', W='reads with an offset', D='lists of drives', L='lists of tracks').items():
    at = [i for i, l in enumerate(lines) if l[0] == k]; bad = [i for i in at if i >= len(b) or a[i] != b[i]]
    print(what, len(at), 'kinds of answer', len({a[i] for i in at}), 'differences', len(bad))
    for i in bad[:3]: print('  ', lines[i][:150], '\n    C++ ', a[i][:200], '\n    here', b[i][:200] if i < len(b) else None)
