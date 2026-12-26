"""Compares which tracks share statistics by a script, which scripts can be used for that, and what the tracks have together,
with the C++ version. Usage: compare_regroup.py REPO BUILD, where BUILD has `regroup_oracle` (from cpp/regroup.cpp) and `parity`."""
import ast, os, random, re, subprocess, sys, tempfile
R, O = map(os.path.abspath, sys.argv[1:3]); rnd = random.Random(3); HERE = os.path.dirname(os.path.abspath(__file__))
TRACKS = ast.literal_eval(re.search(r"TRACKS = ('''.*?''')", open(HERE + '/compare_eval.py').read(), re.S).group(1))
USUAL = '$meta_sep(artist,",")%album%%disc%%track%$if2($meta(title),%directory%%filename%)%subsong%'
names = re.findall(r'\("(%[^"]+%|\$[^"]+)", "([^"]+)"', open(HERE + '/../core/script/reference.blood').read())
scripts = ['', USUAL, '%title%', '%artist%%title%', '%mood%', '$rand()', '$meta(%title%)', '$meta(title)', '$meta(playcount)', "$meta('rat'ing)", '$meta_test(title,rating)', '$meta_test(title,album)', '$info(codec)', '$info(playcount)', '%title', '$upper(', '%title% IS a', 'ALL', '[%album%]', '$if(%lastplayed%,a,b)', '$year(%date%)', '%_nothing_%', '$lower(%playcount%)', 'a']
scripts += [n.replace('$$', '$') for n, _ in names] + ['x' + n.replace('$$', '$') for n, _ in names if n[0] == '%']
with tempfile.TemporaryDirectory() as d:
    open(d + '/s', 'w').write('\x1e'.join(scripts)); open(d + '/t', 'w').write(TRACKS)
    a = subprocess.run([O + '/regroup_oracle', 'key', d + '/s', d + '/t'], capture_output=True, text=True).stdout.rstrip('\n').split('\n')
    b = subprocess.run([O + '/parity', 'key', d + '/s', d + '/t'], capture_output=True, text=True); y = b.stdout.rstrip('\n').split('\n'); allowed = keys = 0
    if len(y) != len(scripts): print('only', len(y), 'of', len(scripts), b.stderr[:300])
    for s, p, q in zip(scripts, a, y):
        p, q = p.split(), q.split()
        if p[0] != q[0]: allowed += 1; print('allowed there' if p[0] == '1' else 'refused there', repr(s))
        elif p[0] == '1' and p != q: keys += 1; print('other keys', repr(s), [x == z for x, z in zip(p[1:], q[1:])])
    print(f'{len(scripts)} scripts: {allowed} allowed on one side only, {keys} give other keys')
    lines = []
    for _ in range(5000):
        n = [rnd.randint(0, 2), rnd.randint(0, 2), rnd.randint(0, 2), rnd.randint(0, 1), rnd.randint(0, 1)]
        for _ in range(rnd.randint(1, 5)): n += [rnd.choice([0, rnd.randint(1, 10**12)]), rnd.choice([0, rnd.randint(1, 10**12)]), rnd.randint(0, 50), rnd.randint(0, 10), rnd.randint(0, 1)]
        lines.append(' '.join(map(str, n)))
    open(d + '/c', 'w').write('\n'.join(lines) + '\n')
    a, b = [subprocess.run([O + p, 'combine', d + '/c'], capture_output=True, text=True).stdout.split('\n') for p in ('/regroup_oracle', '/parity')]
    print(*[x for x in zip(lines, a, b) if x[1] != x[2]][:3], sep='\n')
    print(f'{len(lines)} sets of tracks:', sum(p != q for p, q in zip(a, b)) + abs(len(a) - len(b)), 'have something else together')
