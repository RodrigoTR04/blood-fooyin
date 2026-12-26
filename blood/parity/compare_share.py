"""Compares how a splitter shares out its room, and what's read from layout files, with the C++ version. Usage: compare_share.py BUILD [SEED]"""
import base64, glob, json, os, random, struct, subprocess, sys, tempfile
O = os.path.abspath(sys.argv[1]); rnd = random.Random(int(sys.argv[2]) if len(sys.argv) > 2 else 1); MOST = 16777215
def line():
    count = rnd.choice([1, 2, 2, 3, 3, 4, 5, 7]); gap = rnd.choice([0, 1, 4, 8]); room = rnd.choice([300, 640, 977, 1920]); locks = [rnd.random() < .3 for _ in range(count)]
    if all(locks): locks[rnd.randrange(count)] = False
    out = [gap, rnd.randint(room // 2, room * 2), room, rnd.randrange(count) if rnd.random() < .8 else 0, rnd.randint(-50, room + 100)]
    for i in range(count):
        low = rnd.choice([0, 0, 24, 100, rnd.randint(1, 400)]); high = rnd.choice([MOST, MOST, MOST, low, low + rnd.randint(1, 300)])
        # Something without any size isn't shown in the C++ version, and here it has its smallest one.
        out += [rnd.choice([rnd.randint(1, 2000), rnd.randint(1, 200)]), int(locks[i]), low, max(high, 1)]
    return out
def tidy(v):
    """One of the files still has the size and lock of something that was removed."""
    if isinstance(v, list): return [tidy(x) for x in v]
    if not isinstance(v, dict): return v
    v = {k: tidy(x) for k, x in v.items()}
    if 'Locked' in v and len(v['Locked']) > len(v['Widgets']):
        n = len(v['Widgets']); b = base64.b64decode(v['State']); count = struct.unpack('>i', b[8:12])[0]
        v['Locked'] = v['Locked'][:n]; v['State'] = base64.b64encode(b[:8] + struct.pack('>i', n) + b[12:12 + 4 * n] + b[12 + 4 * count:]).decode()
    return v
with tempfile.TemporaryDirectory() as d:
    rows = [line() for _ in range(20000)]; text = ''.join(' '.join(map(str, r)) + '\n' for r in rows); open(d + '/in', 'w').write(text)
    a = subprocess.run([O + '/share_oracle'], input=text, capture_output=True, text=True).stdout.split('\n')
    b = subprocess.run([O + '/parity', 'share', d + '/in'], capture_output=True, text=True); y = b.stdout.split('\n'); bad = [0, 0, 0]; shown = 0
    for r, p, q in zip(rows, a, y):
        p, q = p.split('\t'), q.split('\t'); p = [x.split() for x in p]; q = [x.split() for x in q]
        # With less room than everything needs, nothing is dragged here. In the C++ version things end up over each other.
        full = sum(max(low, int(x.split(',')[1]) if lock else 0) for low, lock, x in zip(r[7::4], r[6::4], p[0])) + r[0] * (len(p[0]) - 1) > r[2]
        same = [p[0] == q[0], p[1] == q[1] or r[1] == r[2], r[3] == 0 or full or [x.split(',')[1] for x in p[2]] == q[2]]
        for i in range(3): bad[i] += not same[i]
        if not all(same) and shown < 5: shown += 1; print(r, '\n  C++ ', p, '\n  here', q)
    print(f'{len(rows)} splitters: {bad[0]} differ at first, {bad[1]} in a window of another size and {bad[2]} after dragging', b.stderr[:300])
    # The files say the same once they're written again.
    files = sorted(glob.glob(os.path.join(os.path.dirname(__file__), '../../data/layouts/*.fyl')))
    out = subprocess.run([O + '/parity', 'layout', *files], capture_output=True, text=True).stdout.rstrip('\n').split('\n')
    print(f'{len(files)} layouts:', sum(tidy(json.load(open(f))) != json.loads(o) for f, o in zip(files, out)), 'differ after writing them')
