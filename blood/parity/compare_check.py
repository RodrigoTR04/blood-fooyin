"""Checks files as they are and damaged, and compares with ffmpeg. Usage: compare_check.py BUILD FOLDER"""
import os, random, subprocess, sys, zlib
O, folder = sys.argv[1:3]; rnd = random.Random(1); bad = 0; count = 0; found = {}
kinds = ('.flac', '.mp3', '.ogg', '.opus', '.m4a', '.wav', '.wv', '.ape', '.tta', '.tak', '.aiff', '.wma', '.mpc')
files = [os.path.join(d, f) for d, _, fs in os.walk(folder) for f in fs if f.endswith(kinds)]
def ours(f): return dict(zip(('path', 'problem', 'frames', 'md5', 'crc', 'proven'), subprocess.run([O + '/parity', 'check', f], capture_output=True, text=True).stdout.strip().rsplit('|', 5)))
def raw(f):
    kind, bits = (subprocess.run(['ffprobe', '-v', 'error', '-select_streams', 'a:0', '-show_entries', 'stream=sample_fmt,bits_per_raw_sample', '-of', 'csv=p=0', f], capture_output=True, text=True).stdout.strip().split('\n')[0].split(',') + [''])[:2]
    codec = {'u8': 'pcm_u8', 's16': 'pcm_s16le', 'flt': 'pcm_f32le', 'dbl': 'pcm_f64le', 's32': 'pcm_s24le' if bits == '24' else 'pcm_s32le'}[kind.rstrip('p')]
    r = subprocess.run(['ffmpeg', '-v', 'error', '-err_detect', '+crccheck+explode', '-xerror', '-i', 'file:' + f, '-map', '0:a:0', '-c:a', codec, '-f', codec[4:], '-'], capture_output=True)
    return r.returncode, r.stdout
import hashlib
for f in files:
    count += 1; a = ours(f); code, sound = raw(f)
    if bool(a['problem']) != bool(code) or (not code and (a['md5'] != hashlib.md5(sound).hexdigest() or int(a['crc']) != zlib.crc32(sound))): bad += 1; print('different', f, a, code)
    data = bytearray(open(f, 'rb').read()); n = len(data); at = n // 2
    for i in range(at, min(at + 40, n)): data[i] ^= rnd.randrange(1, 256)
    g = O + '/damaged' + os.path.splitext(f)[1]; open(g, 'wb').write(data); a = ours(g); code, _ = raw(g)
    e = os.path.splitext(f)[1]; x = found.setdefault(e, [0, 0, 0]); x[0] += 1; x[1] += bool(a['problem']); x[2] += bool(code)
    if code and not a['problem']: bad += 1; print('missed', f, a, code)
print('files', count, 'different', bad); print('damaged files, those we noticed and those ffmpeg noticed:', found); sys.exit(bool(bad))
