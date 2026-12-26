"""Changes the same files with the C++ version and with the port, and compares what each then reads from both.

Usage: compare_tags.py BUILD MUSIC, where BUILD has `tags_oracle` (from cpp/tags.cpp) and `parity`, and MUSIC is the
folder of test files. Needs `ffmpeg`.
"""
import collections, os, random, shutil, subprocess, sys, tempfile
from concurrent.futures import ThreadPoolExecutor

O, MUSIC = map(os.path.abspath, sys.argv[1:3])
D = tempfile.mkdtemp(prefix='tags'); rnd = random.Random(int(sys.argv[3]) if len(sys.argv) > 3 else 1)
def run(*a): return subprocess.run(a, capture_output=True, timeout=100)
subprocess.run(['magick', '-size', '30x30', 'xc:red', D + '/c.png'], check=True)

sources = {}
for e in ('mp3', 'flac', 'm4a', 'ogg', 'opus', 'wav', 'aiff'): sources[e] = f'{MUSIC}/audiotest.{e}'
for e, codec in (('wv', 'wavpack'), ('wma', 'wmav2')):
    if not run('ffmpeg', '-y', '-i', f'{MUSIC}/audiotest.flac', '-c:a', codec, f'{D}/s.{e}').returncode: sources[e] = f'{D}/s.{e}'
for e in ('mp3', 'flac', 'm4a'):
    # One with a cover, one without any tags and one whose tag is the older ID3 version.
    if not run('ffmpeg', '-y', '-i', sources[e], '-i', D + '/c.png', '-map', '0:a', '-map', '1', '-c', 'copy', '-disposition:v', 'attached_pic', f'{D}/cover.{e}').returncode: sources['cover.' + e] = f'{D}/cover.{e}'
    if not run('ffmpeg', '-y', '-i', sources[e], '-map', '0:a', '-c', 'copy', '-map_metadata', '-1', '-id3v2_version' if e == 'mp3' else '-bitexact', *(['0'] if e == 'mp3' else []), f'{D}/bare.{e}').returncode: sources['bare.' + e] = f'{D}/bare.{e}'
run('ffmpeg', '-y', '-i', sources['mp3'], '-c', 'copy', '-id3v2_version', '3', '-write_id3v1', '1', '-metadata', 'mood=Calm', f'{D}/old.mp3'); sources['old.mp3'] = f'{D}/old.mp3'

texts = ['Plain', 'Björk', '坂本龍一', 'emoji 🎵', 'a;b', 'x / y', ' "quoted" ', 'tab\there', 'long ' * 60 + 'end', '1', 'AC/DC'.strip()]
several = ['ARTIST', 'ALBUMARTIST', 'GENRE', 'COMPOSER', 'PERFORMER']
def edits():
    out = {}
    for name in rnd.sample(['TITLE', 'ALBUM', 'COMMENT', 'DATE', 'TRACKNUMBER', 'TRACKTOTAL', 'DISCNUMBER', 'DISCTOTAL', 'RATING', 'PLAYS', 'MOOD', 'MYTAG', 'BPM', 'LYRICS', *several], rnd.randint(1, 5)):
        if rnd.random() < .2: out[name] = []; continue
        out[name] = [rnd.choice(['1997', '2004-05-06'])] if name == 'DATE' else [str(rnd.randint(1, 30))] if name.startswith(('TRACK', 'DISC')) or name == 'BPM' else [rnd.choice(['0.1', '0.5', '0.7', '1'])] if name == 'RATING' else [str(rnd.randint(1, 400))] if name == 'PLAYS' else rnd.sample(texts, rnd.randint(1, 3) if name in several else 1)
    return out
cases = [(kind, edits(), edits()) for kind in sources for _ in range(14)]
paths = {}
for who in ('cpp', 'port'):
    paths[who] = []
    for i, (kind, *_ ) in enumerate(cases):
        p = f'{D}/{who}-{i}.{kind.split(".")[-1]}'; shutil.copy(sources[kind], p); os.chmod(p, 0o644); paths[who].append(p)
    open(f'{D}/{who}.paths', 'w').write('\n'.join(paths[who]))
tools = dict(cpp=f'{O}/tags_oracle', port=f'{O}/parity')
def dump(tool, who): return [x.split('\x1d')[0] for x in run(tools[tool], 'read', f'{D}/{who}.paths').stdout.decode().split('\x1e')][:len(cases)]
def audio(path): return run('ffmpeg', '-v', 'error', '-i', path, '-map', '0:a', '-c', 'copy', '-f', 'md5', '-').stdout
before = dump('cpp', 'cpp')
with ThreadPoolExecutor(8) as ex: sound = list(ex.map(audio, paths['port']))
answers = {}
for step in (1, 2):
    for who in ('cpp', 'port'):
        open(f'{D}/{who}.jobs', 'w').write('\n\n'.join(f'file={p}\n' + '\n'.join(f'{n}={v}' for n, vs in c[step].items() for v in (vs or [''])) for p, c in zip(paths[who], cases)))
        answers[who, step] = run(tools[who], 'write', f'{D}/{who}.jobs').stdout.decode().split('\n')[:len(cases)]
views = {(t, w): dump(t, w) for t in tools for w in tools}
with ThreadPoolExecutor(8) as ex: after = list(ex.map(audio, paths['port']))
different, refused, shown, only_port = (collections.Counter() for _ in range(4))
def lines(t): return {l.split('=', 1)[0]: l.split('=', 1)[1] for l in t.split('\n') if '=' in l}
for i, (kind, a, b) in enumerate(cases):
    bad = []
    for step in (1, 2):
        if not answers['port', step][i].startswith('1'): refused[answers['port', step][i][2:] + ' (' + kind + ')'] += 1; bad.append('refused')
        if not answers['cpp', step][i].startswith('1'): refused['C++ (' + kind + ')'] += 1
    if sound[i] != after[i]: print('AUDIO CHANGED', kind); different['audio'] += 1
    if 'refused' in bad:
        # A refusal has to leave the file alone.
        if all(not answers['port', st][i].startswith('1') for st in (1, 2)) and lines(views['cpp', 'port'][i]) != lines(before[i]): print('REFUSED BUT CHANGED', kind); different['refused'] += 1
        continue
    # What each version reads from its own file, and what the C++ version reads from the port's.
    for name, x, y in (('C++ reading both', views['cpp', 'cpp'][i], views['cpp', 'port'][i]), ('port reading both', views['port', 'cpp'][i], views['port', 'port'][i])):
        x, y = lines(x), lines(y)
        for k in sorted(set(x) | set(y)):
            if x.get(k) != y.get(k):
                # The C++ version shows its own rating tag as an extra one if its capitals are different, and joins the
                # performers in MP4 files with a character that nothing else splits them by. It keeps a lone number in an
                # MP4 file outside its usual place, where the port and other players don't look, and can't take a rating out of one.
                if k == '+FMPS_RATING' or (kind.endswith('m4a') and (k == 'PERFORMER' and '\x1f' in (x.get(k) or '') or k in ('TRACK', 'DISC', '+TRACK', '+DISC') or k == 'RATING' and y.get(k) == '0' and b.get('RATING') == [])): continue
                # It also changes the order of several values in a WMA file each time it saves one.
                if kind == 'wma' and sorted((x.get(k) or '').split('|')) == sorted((y.get(k) or '').split('|')): continue
                # Tags of their own, performers and totals never get into WMA files in the C++ version, and it says nothing. So
                # what the port reads from its own file has to be what was asked for.
                asked = {'TRACK': 'TRACKTOTAL', 'DISC': 'DISCTOTAL'}.get(k, k.lstrip('+'))
                if kind == 'wma' and name.startswith('port') and (k.startswith('+') or k in ('PERFORMER', 'TRACK', 'DISC')) and (asked in a or asked in b):
                    want = '|'.join(b.get(asked, a.get(asked, [])))
                    if (y.get(k) or '').split('/' if k in ('TRACK', 'DISC') else '\0')[-1] == want: only_port[asked] += 1; continue
                key = (name, kind, k); different[name] += 1; shown[key] += 1
                if shown[key] == 1: print(name, kind, k, 'edits', a.get(k), b.get(k), 'before', lines(before[i]).get(k), '\n     C++ wrote', repr(x.get(k))[:90], '\n     port wrote', repr(y.get(k))[:90])
print('only the port keeps these in WMA files:', dict(only_port))
print('files', len(cases), 'each changed twice; differences', dict(different), 'refused', dict(refused))
shutil.rmtree(D); sys.exit(bool(different))
