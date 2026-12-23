"""Saves gains in Opus files with the C++ version and the port, with a part of them in the header, and compares the header, the tags and the sound. Usage: compare_opus.py BUILD FILE [SEED]"""
import json, os, random, shutil, struct, subprocess, sys, tempfile
O, F = map(os.path.abspath, sys.argv[1:3]); rnd = random.Random(int(sys.argv[3]) if len(sys.argv) > 3 else 1); bad = 0; moved = 0
def header(p):
    b = open(p, 'rb').read(400); at = 27 + b[26]; return struct.unpack('<h', b[at + 16:at + 18])[0]
def tags(p):
    s = json.loads(subprocess.run(['ffprobe', '-v', 'error', '-show_streams', '-of', 'json', p], capture_output=True).stdout)['streams'][0].get('tags', {})
    return {k.upper(): v for k, v in s.items()}
def sound(p): return subprocess.run(['ffmpeg', '-v', 'error', '-i', p, '-f', 'md5', '-'], capture_output=True, text=True).stdout
with tempfile.TemporaryDirectory() as d:
    for n in range(60):
        a, b = f'{d}/a.opus', f'{d}/b.opus'; shutil.copy(F, a); shutil.copy(F, b); steps = []
        # Gains that are too much for the format are left alone here, where the C++ version still empties the header.
        # Several times over, so that there's something in the header already.
        for _ in range(rnd.randint(1, 3)):
            step = [str(rnd.randint(0, 2)), rnd.choice(['-', str(rnd.randint(-3000, 3000)), '0', '-9000', '9000']), rnd.choice(['-', str(rnd.randint(-3000, 3000))])]; steps.append(step)
            subprocess.run([O + '/tags_oracle', 'opus', a, *step], check=False); r = subprocess.run([O + '/parity', 'opus', b, *step], capture_output=True, text=True)
        x, y = [(header(p), {k: v for k, v in tags(p).items() if k != 'ENCODER'}, sound(p)) for p in (a, b)]; moved += x[0] != 0
        if x != y: bad += 1; print(steps, x[0], y[0], {k: (x[1].get(k), y[1].get(k)) for k in set(x[1]) | set(y[1]) if x[1].get(k) != y[1].get(k)}, r.stdout, r.stderr[-200:])
print('opus files 60, with a gain in the header', moved, 'different', bad); sys.exit(bool(bad))
