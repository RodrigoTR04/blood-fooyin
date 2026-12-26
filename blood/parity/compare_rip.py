"""Compares AccurateRip's numbers with the C++ version's for made-up CDs. Usage: compare_rip.py BUILD [SEED]"""
import os, random, struct, subprocess, sys, tempfile
O = os.path.abspath(sys.argv[1]); rnd = random.Random(int(sys.argv[2]) if len(sys.argv) > 2 else 1); bad = 0; found = 0; offsets = set()
def digits(n): return sum(map(int, str(n)))
def disc(sectors):
    at = one = two = cddb = 0
    for i, s in enumerate(sectors): one += at; two += max(at, 1) * (i + 1); cddb += digits((at + 150) // 75); at += s
    return struct.pack('<BIII', len(sectors), (one + at) & 0xffffffff, (two + at * (len(sectors) + 1)) & 0xffffffff, ((cddb % 255) << 24 | (at // 75) << 8 | len(sectors)) & 0xffffffff)
with tempfile.TemporaryDirectory() as d:
    for n in range(40):
        sectors = [rnd.choice([460, 470, 500, 30, 6, 455]) for _ in range(rnd.choice([1, 1, 2, 3, 4]))]; files = []; whole = b''
        for i, s in enumerate(sectors):
            b = rnd.randbytes(s * 2352); 
            if rnd.random() < .05: b = b[:-4 * rnd.randint(1, 587)]
            files.append(f'{d}/{i}'); open(files[-1], 'wb').write(b); whole += b
        # Another pressing of the same CD, which starts somewhere else.
        shift = rnd.choice([0, 0, rnd.randint(-2939, 2939), rnd.randint(-2939, 2939), 2939, -2939]); starts = [588 * sum(sectors[:i]) for i in range(len(sectors) + 1)]; answer = b''
        x = struct.unpack(f'<{len(whole) // 4}I', whole)
        for p in range(rnd.randint(1, 3)):
            record = disc(sectors) if rnd.random() < .85 else bytes([len(sectors)]) + rnd.randbytes(12); move = shift if p == 0 else rnd.choice([shift, 7, -300])
            for i in range(len(sectors)):
                total = v2 = part = 0; a, b = starts[i], starts[i + 1]
                for k in range(a, b):
                    q = k - a + 1; at = k + move
                    if not 0 <= at < len(x): continue
                    if 450 * 588 <= q - 1 < 451 * 588: part += x[at] * (q - 1 - 450 * 588 + 1)
                    if i == 0 and q < 2940 or i == len(sectors) - 1 and q > b - a - 2940: continue
                    total += x[at] * q; v2 += (x[at] * q & 0xffffffff) + (x[at] * q >> 32)
                record += struct.pack('<BII', rnd.randint(1, 200), rnd.choice([total, v2, v2 + (rnd.random() < .2)]) & 0xffffffff, part & 0xffffffff)
            answer += record
        if rnd.random() < .05: answer = answer[:-3]
        open(d + '/answer', 'wb').write(answer)
        a, b = [subprocess.run([O + '/' + w, *(['rip'] if w == 'parity' else []), d + '/answer', *files], capture_output=True, text=True) for w in ('rip_oracle', 'parity')]
        l = a.stdout.split('\n')
        if len(l) > 4: found += any(int(c) for c in l[4].split()); offsets.add(l[2])
        if a.stdout != b.stdout or not a.stdout: bad += 1; print(sectors, shift, a.stdout, b.stdout, b.stderr[-300:])
print('CDs 40 confirmed', found, 'offsets', len(offsets), 'different', bad); sys.exit(bool(bad))
