"""Compares which theme files are read, and what's in them, with the C++ version. Usage: compare_theme.py BUILD [SEED]"""
import json, os, random, subprocess, sys, tempfile
O = os.path.abspath(sys.argv[1]); rnd = random.Random(int(sys.argv[2]) if len(sys.argv) > 2 else 1); bad = 0
ROLES = 'WindowText Button Light Midlight Dark Mid Text BrightText ButtonText Base Window Shadow Highlight HighlightedText Link LinkVisited AlternateBase ToolTipBase ToolTipText PlaceholderText Accent'.split()
def colour(): return '#%08x' % (rnd.getrandbits(32) | (0xff000000 if rnd.random() < .8 else 0))
def font():
    f = {'families': [rnd.choice(['Noto Sans', 'Ä "x"', 'Serif'])], 'pointSize': rnd.choice([9, 10.5]), 'weight': 400, 'style': 'normal', 'underline': False, 'strikeOut': False, 'fixedPitch': False, 'kerning': True, 'stretch': 0, 'capitalisation': 'mixedCase', 'wordSpacing': 0, 'letterSpacing': {'type': 'absolute', 'value': 0}}
    if rnd.random() < .3:
        k = rnd.choice(list(f)); w = rnd.choice([None, 0, -1, 5000, 1.5, '', 'italic', 'smallCaps', [], ['A', 'B'], [''], [1], {}, True, {'type': 'percentage', 'value': 2}])
        if w is None: del f[k]
        else: f[k] = w
    if rnd.random() < .1: f['pixelSize'] = 12
    if rnd.random() < .1: f['pixelSize'] = 12; f.pop('pointSize', None)
    return f
def theme():
    t = {'format': 'fooyin-theme', 'version': rnd.choice([1, 2, 2, 2]), 'name': rnd.choice(['Mine', ' Ö b ']), 'colours': {}, 'fonts': {}}
    for r in rnd.sample(ROLES, rnd.randint(0, len(ROLES))): t['colours'][rnd.choice(['all', 'all', 'active', 'disabled', 'inactive']) + '.' + r] = colour()
    for k in rnd.sample(['default', 'Fooyin::Lyrics::LyricsArea', 'QHeaderView'], rnd.choice([0, 0, 1, 2])): t['fonts'][k] = font()
    if rnd.random() < .1: t['appearance'] = {}
    if rnd.random() < .25:
        k = rnd.choice(['format', 'version', 'name', 'colours', 'fonts', 'key', 'value', 'appearance']); w = rnd.choice([None, 0, 3, 1.5, '', '  ', 'x', [], {}, True])
        if k == 'key': t['colours'][rnd.choice(['Base', 'all.', '.Base', 'all.base', 'All.Base', 'all.Base.x', 'all.NColorRoles', 'all.NoRole'])] = colour()
        elif k == 'value': t['colours']['all.Base'] = rnd.choice(['#123456', '#1234567g', '12345678', 7, None, '#ABCDEF12'])
        elif w is None: t.pop(k, None)
        else: t[k] = w
    return t
with tempfile.TemporaryDirectory() as d:
    files = []; themes = []
    for i in range(1500):
        t = theme(); s = json.dumps(t, ensure_ascii=rnd.random() < .5, indent=rnd.choice([None, 2]))
        if rnd.random() < .02: s = s[:rnd.randrange(len(s))]
        files.append(f'{d}/{i}.fyt'); themes.append(t); open(files[-1], 'w').write(s)
    a = subprocess.run([O + '/theme_oracle', *files], capture_output=True, text=True).stdout.rstrip('\n').split('\n'); b = subprocess.run([O + '/parity', 'theme', *files], capture_output=True, text=True); y = b.stdout.rstrip('\n').split('\n'); bad += len(a) != len(files) or len(y) != len(files)
    refused = 0
    for i, (p, q) in enumerate(zip(a, y)):
        p, q = p.split('\t'), q.split('\t'); same = (p[0] == 'refused') == (q[0] == 'refused'); refused += p[0] == 'refused'
        if same and p[0] != 'refused':
            has = {k: v for k, v in (x.split('=') for x in p[1].split())}; get = lambda *r: next((has[g + '.' + x] for x in r for g in ('0', '5') if g + '.' + x in has), None)
            fonts = dict(x.split('=', 1) for x in p[2].split(';') if x); base, text = get('Base', 'Window'), get('Text', 'WindowText')
            same = p[0] == q[0] and fonts.get('', '') == q[2] and fonts.get('Fooyin::Lyrics::LyricsArea', '') == q[3] and (q[1] == 'none') == (not base or not text)
            if same and q[1] != 'none' and base[1:3] == 'ff': same = q[1].split()[0] == base[3:] and (text[1:3] != 'ff' or q[1].split()[3] == text[3:])
        if not same: bad += 1; print(p, q, json.dumps(themes[i])[:700]) if bad < 6 else None
    # And what's written here is read there.
    for i in range(60):
        c = ' '.join('%06x' % rnd.getrandbits(24) for _ in range(8)); f = f'{d}/out{i}.fyt'; fonts = [rnd.choice(['', 'Noto Sans', 'A "b" \\ c']) for _ in range(2)]
        subprocess.run([O + '/parity', 'theme-out', f'Näme {i}|{c}', f, *fonts], check=True)
        p = subprocess.run([O + '/theme_oracle', f], capture_output=True, text=True).stdout.rstrip('\n').split('\t'); q = subprocess.run([O + '/parity', 'theme', f], capture_output=True, text=True).stdout.rstrip('\n').split('\t')
        if p[0] != f'Näme {i}' or q[0] != p[0] or q[2:] != fonts or [x for k, x in enumerate(q[1].split()[:8]) if k != 5] != [x for k, x in enumerate(c.split()[:8]) if k != 5] or (fonts[0] and f'={fonts[0]};' not in p[2]): bad += 1; print('written', p, q, c, fonts)
print('theme files 1560 refused by the C++ version', refused, 'different', bad, b.stderr[-300:]); sys.exit(bool(bad))
