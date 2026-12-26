"""Writes app/icon_shapes.blood: the C++ version's icons as filled shapes, each a row of points for every outline.

Run it from `blood` after an icon in `data/icons` has changed. Lines are turned into shapes, so that filling is all that's left."""
import glob, math, os, re, xml.etree.ElementTree as ET

HERE = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
FINE = 0.3  # how far a line may be from the curve, of 48

def times(a, b):
    return (a[0]*b[0]+a[2]*b[1], a[1]*b[0]+a[3]*b[1], a[0]*b[2]+a[2]*b[3], a[1]*b[2]+a[3]*b[3], a[0]*b[4]+a[2]*b[5]+a[4], a[1]*b[4]+a[3]*b[5]+a[5])

def matrix(text):
    out = (1, 0, 0, 1, 0, 0)
    for name, args in re.findall(r'(\w+)\(([^)]*)\)', text or ''):
        n = [float(x) for x in re.split(r'[\s,]+', args.strip())]
        out = times(out, tuple(n) if name == 'matrix' else (1, 0, 0, 1, n[0], n[1] if len(n) > 1 else 0))
    return out

def curve(out, p, size):
    a = out[-1]
    n = max(2, min(40, int(math.sqrt(size / FINE)) + 1))
    for i in range(1, n + 1):
        t = i / n; u = 1 - t
        if len(p) == 2: out.append(tuple(u*u*a[k] + 2*u*t*p[0][k] + t*t*p[1][k] for k in (0, 1)))
        else: out.append(tuple(u**3*a[k] + 3*u*u*t*p[0][k] + 3*u*t*t*p[1][k] + t**3*p[2][k] for k in (0, 1)))

def arc(out, rx, ry, turn, large, sweep, x, y):
    x0, y0 = out[-1]
    if (x0, y0) == (x, y): return
    rx, ry = abs(rx), abs(ry); f = math.radians(turn); c, s = math.cos(f), math.sin(f)
    dx, dy = (x0-x)/2, (y0-y)/2; X = c*dx+s*dy; Y = -s*dx+c*dy
    m = X*X/rx**2 + Y*Y/ry**2
    if m > 1: rx *= math.sqrt(m); ry *= math.sqrt(m)
    q = max(0, (rx*rx*ry*ry - rx*rx*Y*Y - ry*ry*X*X) / (rx*rx*Y*Y + ry*ry*X*X))
    q = math.sqrt(q) * (-1 if large == sweep else 1); cx = q*rx*Y/ry; cy = -q*ry*X/rx
    mx = c*cx - s*cy + (x0+x)/2; my = s*cx + c*cy + (y0+y)/2
    a = math.atan2((Y-cy)/ry, (X-cx)/rx); b = math.atan2((-Y-cy)/ry, (-X-cx)/rx); d = b - a
    if sweep and d < 0: d += 2*math.pi
    if not sweep and d > 0: d -= 2*math.pi
    n = max(3, int(abs(d) * math.sqrt(max(rx, ry) / FINE) / 2) + 1)
    for i in range(1, n + 1):
        t = a + d*i/n; out.append((c*rx*math.cos(t) - s*ry*math.sin(t) + mx, s*rx*math.cos(t) + c*ry*math.sin(t) + my))
    out[-1] = (x, y)

def paths(d):
    """The outlines of a path, and whether each is closed."""
    out = []; now = [(0, 0)]; cmd = ''; i = 0; last = None
    tokens = []
    for m in re.finditer(r'([a-zA-Z])([^a-zA-Z]*(?:[eE][-+]?\d+[^a-zA-Z]*)*)', d):
        n = []; text = m[2]
        if m[1] in 'aA':
            at = 0; k = 0
            while True:
                g = re.compile(r'[\s,]*([01])' if k % 7 in (3, 4) else r'[\s,]*([-+]?(?:\d+\.?\d*|\.\d+)(?:[eE][-+]?\d+)?)').match(text, at)
                if not g: break
                n.append(float(g[1])); at = g.end(); k += 1
        else: n = [float(x) for x in re.findall(r'[-+]?(?:\d+\.?\d*|\.\d+)(?:[eE][-+]?\d+)?', text)]
        tokens.append((m[1], n))
    for c, n in tokens:
        rel = c.islower(); C = c.upper(); take = {'M': 2, 'L': 2, 'H': 1, 'V': 1, 'C': 6, 'S': 4, 'Q': 4, 'T': 2, 'A': 7, 'Z': 0}[C]
        if C == 'Z':
            start = now[0]
            if len(now) > 1: out.append((now, True))
            now = [start]; last = None; continue
        for k in range(0, len(n), take):
            v = n[k:k+take]; x0, y0 = now[-1]; ox, oy = (x0, y0) if rel else (0, 0)
            if C == 'M' and k == 0:
                if len(now) > 1: out.append((now, False))
                now = [(v[0]+ox, v[1]+oy)]; last = None
            elif C in 'ML': now.append((v[0]+ox, v[1]+oy)); last = None
            elif C == 'H': now.append((v[0]+ox, y0)); last = None
            elif C == 'V': now.append((x0, v[0]+oy)); last = None
            elif C == 'A': arc(now, v[0], v[1], v[2], v[3], v[4], v[5]+ox, v[6]+oy); last = None
            else:
                p = [(v[j]+ox, v[j+1]+oy) for j in range(0, len(v), 2)]
                if C in 'ST': p.insert(0, (2*x0-last[1][0], 2*y0-last[1][1]) if last and last[0] == ('C' if C == 'S' else 'Q') else (x0, y0))
                last = ('C' if C in 'CS' else 'Q', p[-2]); curve(now, p, max(abs(a-b) for q in p for a, b in zip(q, (x0, y0))) or .1)
    if len(now) > 1: out.append((now, False))
    return out

def circle(x, y, rx, ry, back=False):
    n = max(10, int(math.pi * math.sqrt(max(rx, ry) / FINE)))
    p = [(x + rx*math.cos(2*math.pi*i/n), y + ry*math.sin(2*math.pi*i/n)) for i in range(n)]
    return p[::-1] if back else p

def stroke(pts, closed, w, round_ends, round_joins):
    out = []; r = w/2
    p = [q for i, q in enumerate(pts) if i == 0 or q != pts[i-1]]
    if closed and p[0] != p[-1]: p.append(p[0])
    for a, b in zip(p, p[1:]):
        l = math.dist(a, b)
        if l == 0: continue
        nx, ny = (b[1]-a[1])/l*r, -(b[0]-a[0])/l*r
        q = [(a[0]+nx, a[1]+ny), (b[0]+nx, b[1]+ny), (b[0]-nx, b[1]-ny), (a[0]-nx, a[1]-ny)]
        area = sum(q[i][0]*q[(i+1) % 4][1] - q[(i+1) % 4][0]*q[i][1] for i in range(4)); out.append(q if area > 0 else q[::-1])
    ends = len(p) - 1
    for i, q in enumerate(p):
        end = not closed and i in (0, ends)
        if (round_ends if end else round_joins or len(p) > 6): out.append(circle(*q, r, r))
        elif not end:
            # A sharp corner.
            a, c = p[i-1] if i else p[-2], p[(i+1) % len(p)] if i < ends else p[1]
            u = [(q[k]-a[k]) / (math.dist(q, a) or 1) for k in (0, 1)]; v = [(c[k]-q[k]) / (math.dist(q, c) or 1) for k in (0, 1)]
            t = u[0]*v[1] - u[1]*v[0]
            if abs(t) < 1e-3: continue
            s = -1 if t > 0 else 1
            A = (q[0]-s*u[1]*r, q[1]+s*u[0]*r); E = (q[0]-s*v[1]*r, q[1]+s*v[0]*r); half = math.sqrt(max(0, (1+u[0]*v[0]+u[1]*v[1])/2))
            m = (-s*(u[1]+v[1]), s*(u[0]+v[0])); ln = math.hypot(*m) or 1
            tip = (q[0]+m[0]/ln*r/half, q[1]+m[1]/ln*r/half) if half > .25 else ((A[0]+E[0])/2, (A[1]+E[1])/2)
            z = [q, A, tip, E]; area = sum(z[k][0]*z[(k+1) % 4][1] - z[(k+1) % 4][0]*z[k][1] for k in range(4)); out.append(z if area > 0 else z[::-1])
    return out

def draw(node, m, style, out):
    tag = node.tag.split('}')[-1]
    if tag in ('defs', 'linearGradient'): return
    style = {**style, **{k: node.get(k) for k in ('fill', 'stroke', 'stroke-width', 'stroke-linecap', 'stroke-linejoin', 'fill-rule') if node.get(k)}}
    for x in (node.get('style') or '').split(';'):
        if ':' in x: style[x.split(':')[0].strip()] = x.split(':')[1].strip()
    if node.get('transform'): m = times(m, matrix(node.get('transform')))
    g = lambda k: float(node.get(k) or 0); shapes = []
    if tag == 'path': shapes = paths(node.get('d'))
    elif tag == 'circle': shapes = [(circle(g('cx'), g('cy'), g('r'), g('r')), True)]
    elif tag == 'ellipse': shapes = [(circle(g('cx'), g('cy'), g('rx'), g('ry')), True)]
    elif tag == 'rect':
        x, y, w, h = g('x'), g('y'), g('width'), g('height'); r = min(g('rx') or g('ry'), w/2, h/2)
        shapes = paths(f'M{x+r} {y}H{x+w-r}A{r} {r} 0 0 1 {x+w} {y+r}V{y+h-r}A{r} {r} 0 0 1 {x+w-r} {y+h}H{x+r}A{r} {r} 0 0 1 {x} {y+h-r}V{y+r}A{r} {r} 0 0 1 {x+r} {y}Z') if r else [([(x, y), (x+w, y), (x+w, y+h), (x, y+h)], True)]
    fills = []
    if shapes and style.get('fill', 'black') != 'none': fills.append((style.get('fill-rule') == 'evenodd', [p for p, _ in shapes]))
    if shapes and style.get('stroke', 'none') != 'none':
        w = float(style.get('stroke-width', 1)); fills.append((False, [q for p, c in shapes for q in stroke(p, c, w, style.get('stroke-linecap') == 'round', style.get('stroke-linejoin') == 'round')]))
    for rule, ps in fills: out.append((rule, [[(m[0]*x+m[2]*y+m[4], m[1]*x+m[3]*y+m[5]) for x, y in p] for p in ps]))
    for n in node: draw(n, m, style, out)

lines = []
for f in sorted(glob.glob(HERE + '/data/icons/dark/scalable/actions/*.svg')):
    name = os.path.basename(f)[:-4]; root = ET.parse(f).getroot(); out = []
    size = [float(x) for x in (root.get('viewBox') or '0 0 48 48').split()]
    FINE = 0.03 if name == 'nocover' else 0.3  # The one that's shown large.
    draw(root, (48/size[2], 0, 0, 48/size[3], -size[0]*48/size[2], -size[1]*48/size[3]), {}, out)
    text = '/'.join(('e' if rule else 'n') + ';'.join(' '.join('%d,%d' % (round(x*20), round(y*20)) for x, y in p) for p in ps) for rule, ps in out)
    lines.append('    ("%s", "%s")' % (name, text))
open(HERE + '/blood/app/icon_shapes.blood', 'w').write('/// The C++ version\'s icons as shapes to fill, written by `tools/icons.py`. Points are twentieths of 1/48 of the size.\nnamespace fooyin\n\npub const ICON_SHAPES: [(str, str); %d] = [\n%s\n]\n' % (len(lines), '\n'.join(lines)))
print(len(lines), 'icons,', sum(map(len, lines)), 'bytes')

import base64
pictures = []
for name, file in (('DRAGON', '256-fooyin.png'), ('TYPOGRAPHIC', '256-fooyin-typographic.png')):
    pictures.append('pub const %s: str = "%s"\n' % (name, base64.b64encode(open(HERE + '/data/icons/' + file, 'rb').read()).decode()))
open(HERE + '/blood/app/program_icons.blood', 'w').write('/// The program\'s two icons as PNG files in base64, written by `tools/icons.py`.\nnamespace fooyin\n\n' + ''.join(pictures))
