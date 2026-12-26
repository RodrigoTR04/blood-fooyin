"""Compares pictures inside music files, picture files next to them and decoded pixels with the C++ version.

Usage: compare_cover.py BUILD MUSIC, where BUILD has `cover_oracle` (from cpp/cover.cpp) and `parity`, and MUSIC is the
folder of test files. Needs `ffmpeg`, ImageMagick and libtag_c.
"""
import ctypes as C, os, random, shutil, subprocess, sys, tempfile
from concurrent.futures import ThreadPoolExecutor

O, MUSIC = map(os.path.abspath, sys.argv[1:3])
D = tempfile.mkdtemp(prefix='covers')
rnd = random.Random(5)

def run(*a): return subprocess.run(a, capture_output=True, timeout=60)
def both(*a): return [run(f'{O}/{x}', *a).stdout for x in ('cover_oracle', 'parity')]

# Pictures of every kind that's supported.
make = {'a.jpg': [], 'full.jpg': ['-sampling-factor', '4:4:4', '-quality', '95'], 'gray.jpg': ['-colorspace', 'Gray'], 'prog.jpg': ['-interlace', 'JPEG'],
        'cmyk.jpg': ['-colorspace', 'CMYK'], 'odd.jpg': ['-resize', '301x177!'], 'a.png': ['-define', 'png:color-type=2'], 'alpha.png': ['-alpha', 'set', '-channel', 'A', '-evaluate', 'set', '40%'],
        'pal.png': ['-colors', '64', '-define', 'png:color-type=3'], 'deep.png': ['-depth', '16', '-define', 'png:bit-depth=16'], 'gray.png': ['-colorspace', 'Gray'], 'a.gif': [], 'a.webp': ['-quality', '90'],
        'less.webp': ['-define', 'webp:lossless=true'], 'a.bmp': ['-type', 'TrueColor']}
for name, options in make.items():
    r = run('magick', '-size', '320x240', '-seed', '3', 'plasma:red-blue', '-blur', '0x3', *options, f'{D}/{name}')
    if r.returncode: sys.exit(r.stderr.decode())
def pixels(name):
    a, b = both('pixels', f'{D}/{name}')
    if a.split(b'\n')[0] != b.split(b'\n')[0]: return name, 'size', a[:20], b[:20]
    a, b = (x.split(b'\n', 1)[1] for x in (a, b))
    d = [abs(x - y) for x, y in zip(a, b)]
    return name, max(d), round(sum(d) / len(d), 3)
with ThreadPoolExecutor(4) as ex: results = list(ex.map(pixels, make))
bad = 0
for r in results:
    # Rounding can differ, and turning the inks of CMYK into light is only an estimate in either.
    wrong = r[1] == 'size' or r[1] > (25 if r[0] == 'cmyk.jpg' else 3)
    bad += wrong
    print('pixels', *r, 'DIFFERENT' if wrong else '')

# Music files with several pictures.
T = C.CDLL('libtag_c.so.2')
class Value(C.Union): _fields_ = [('s', C.c_char_p), ('p', C.c_void_p)]
class Variant(C.Structure): _fields_ = [('type', C.c_int), ('size', C.c_uint), ('value', Value)]
class Attribute(C.Structure): _fields_ = [('key', C.c_char_p), ('value', Variant)]
T.taglib_file_new.restype = C.c_void_p
for f in ('taglib_file_save', 'taglib_file_free', 'taglib_file_is_valid'): getattr(T, f).argtypes = [C.c_void_p]
T.taglib_complex_property_set_append.argtypes = T.taglib_complex_property_set.argtypes = [C.c_void_p, C.c_char_p, C.c_void_p]
T.taglib_property_set.argtypes = [C.c_void_p, C.c_char_p, C.c_char_p]
STRING, BYTES = 9, 11
def variant_types():
    names = [l.strip().rstrip(',').split(' ')[0] for l in open('/usr/include/taglib/tag_c.h') if l.strip().startswith('TagLib_Variant_')]
    order = list(dict.fromkeys(names)); return order.index('TagLib_Variant_String'), order.index('TagLib_Variant_ByteVector')
STRING, BYTES = variant_types()
def add_picture(f, data, kind):
    a = [Attribute(b'data', Variant(BYTES, len(data), Value(p=C.cast(C.c_char_p(data), C.c_void_p).value))), Attribute(b'mimeType', Variant(STRING, 0, Value(s=b'image/png'))),
         Attribute(b'description', Variant(STRING, 0, Value(s=b''))), Attribute(b'pictureType', Variant(STRING, 0, Value(s=kind)))]
    T.taglib_complex_property_set_append(f, b'PICTURE', (C.POINTER(Attribute) * 5)(*[C.pointer(x) for x in a], None))
sources = [f'{MUSIC}/audiotest.{e}' for e in ('mp3', 'flac', 'm4a', 'ogg', 'opus', 'wav', 'aiff')]
for ext, codec in (('wv', 'wavpack'), ('wma', 'wmav2')):
    if not run('ffmpeg', '-y', '-i', f'{MUSIC}/audiotest.flac', '-c:a', codec, f'{D}/audiotest.{ext}').returncode: sources.append(f'{D}/audiotest.{ext}')
files = []
for i in range(54):
    src = sources[i % len(sources)]
    folder = f'{D}/Artist {i}/' + rnd.choice(['Album', 'Album (x) & co', 'Ál*bum', 'Al bum 100%', 'Album [2001]'])
    os.makedirs(folder)
    path = f'{folder}/{os.path.basename(src)}'; shutil.copy(src, path); os.chmod(path, 0o644)
    f = T.taglib_file_new(os.fsencode(path))
    T.taglib_property_set(f, b'ALBUMARTIST', rnd.choice(['Fooyin', 'Björk', 'AC/DC', 'A.B', 'What?']).encode())
    kinds = [rnd.choice([b'Front Cover', b'Other', b'Back Cover', b'Artist', b'Media']) for _ in range(rnd.randint(0, 5))]
    for n, k in enumerate(kinds): add_picture(f, open(f'{D}/a.png', 'rb').read() + bytes([n]), k)
    T.taglib_file_save(f); T.taglib_file_free(f)
    os.makedirs(f'{D}/Artist {i}/Artwork')
    for _ in range(rnd.randint(0, 6)):
        name = rnd.choice(['folder', 'Folder', 'FOLDER', 'cover', 'Cover', 'front', 'back', 'Back', 'artist', 'Fooyin', 'björk', 'BJÖRK', 'A.B', 'What!', 'folder.old', '.folder', 'xfolder', 'folderx']) + rnd.choice(['.jpg', '.JPG', '.png', '.txt', '', '.webp'])
        to = f'{rnd.choice([folder, folder, D + f"/Artist {i}/Artwork"])}/{name}'
        if rnd.random() < .8: shutil.copy(f'{D}/{rnd.choice(["a.jpg", "a.png", "a.webp", "a.gif"])}', to)
        else: open(to, 'wb').write(rnd.choice([b'', b'not a picture at all']))
    files.append(path)
def one(job):
    a, b = both(*job); return job, a, b
jobs = [(what, str(t), f) for f in files for what in ('embedded', 'nearby') for t in range(3)]
with ThreadPoolExecutor(6) as ex: results = list(ex.map(one, jobs))
for what in ('embedded', 'nearby'):
    some = [r for r in results if r[0][0] == what]; wrong = [r for r in some if r[1] != r[2]]
    bad += len(wrong)
    print(what, 'compared', len(some), 'found', sum(bool(r[1]) for r in some), 'differences', len(wrong))
    for j, a, b in wrong[:8]: print('  ', j[1], j[2].replace(D, ''), (a[-60:], b[-60:]) if what == 'nearby' else (len(a), a[-1:], len(b), b[-1:]))
shutil.rmtree(D)
sys.exit(bad > 0)
