"""Compares what marks in text do to how it looks with the C++ version. Usage: compare_formatting.py BUILD [SEED], where BUILD
has `formatting_oracle` (from cpp/formatting.cpp) and `parity`."""
import os, random, subprocess, sys, tempfile
O = os.path.abspath(sys.argv[1]); rnd = random.Random(int(sys.argv[2]) if len(sys.argv) > 2 else 1)
NAMES = 'b i u s font weight size sized alpha rgb rgba color a left right B Size x hr/ HR/ br'.split()
OPTIONS = ['', '12', '-3', ' 5 ', '0', 'red', 'Dark Blue', '#abc', '#12345678', '#AABBCC', '#abcd', '1,2,3', '1, 2 ,3', '1,2,3,4', '300,1,1', 'x', '"q"', 'Noto Sans', '1000', '1001', 'transparent', '#111222333', '#111122223333']
def mark():
    n = rnd.choice(NAMES); k = rnd.random()
    if k < .3: return f'<{n}>'
    if k < .75: return f'<{n}{rnd.choice(["=", " = ", "="])}{rnd.choice(OPTIONS)}>'
    if k < .85: return rnd.choice(['<a href="http://a/b?c=d">', "<a href='x y'>", '<a href=abc>', '<a title="t" href="z">', '<a xhref="z">', '<a href="">', '<a HREF="q">', '<a  href = "s">'])
    return rnd.choice([f'< {n}>', f'<{n} >', '<>', '<', '>', f'<{n}', '<<b>'])
def text():
    out = ''
    for _ in range(rnd.randint(1, 9)): out += rnd.choice([mark, mark, lambda: f'</{rnd.choice(NAMES)}>', lambda: f'</ {rnd.choice(NAMES)} >', lambda: rnd.choice(['a', 'Ünï', ' b ', '\\<', '\\\\', '\\x', '\\', '\n', '3 < 4', '日本'])])()
    return out
with tempfile.TemporaryDirectory() as d:
    all = [text() for _ in range(20000)]; open(d + '/t', 'w').write('\x1e'.join(all))
    a, b = [subprocess.run(c + [d + '/t'], capture_output=True, text=True).stdout.split('\x1e') for c in ([O + '/formatting_oracle'], [O + '/parity', 'formatting'])]
    bad = [(t, p, q) for t, p, q in zip(all, a, b) if p != q]
    for t, p, q in sorted(bad, key=lambda x: len(x[0]))[:8]: print(repr(t), '\n  C++ ', repr(p), '\n  here', repr(q))
    print(f'{len(all)} texts: {len(bad)} look different', '' if len(a) == len(b) else f'{len(a)} {len(b)}')
