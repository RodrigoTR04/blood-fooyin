"""Compares which format files are in, with how many bits and whether sound was lost, with the C++ version. Usage:
compare_kinds.py BUILD AUDIO, with the same BUILD as compare_tags.py. Needs `ffmpeg`. Files that the C++ version's tag reader
leaves to others aren't compared."""
import os, subprocess, sys, tempfile
O, AUDIO = map(os.path.abspath, sys.argv[1:3]); D = tempfile.mkdtemp(prefix='kinds')
made = {'a16.wv': ['wavpack', 's16p', 16], 'a24.wv': ['wavpack', 's32p', 24], 'a.wma': ['wmav2'], 'b.wma': ['wmav1'], 'a16.m4a': ['alac', 's16p', 16], 'a24.m4a': ['alac', 's32p', 24], 'b.m4a': ['aac'],
        'a24.flac': ['flac', 's32', 24], 'a16.flac': ['flac', 's16', 16], 'a16.wav': ['pcm_s16le'], 'a24.wav': ['pcm_s24le'], 'af.wav': ['pcm_f32le'], 'a8.wav': ['pcm_u8'], 'a16.aiff': ['pcm_s16be'], 'a24.aiff': ['pcm_s24be'],
        'a.tta': ['tta'], 'a.opus': ['libopus'], 'a.ogg': ['libvorbis'], 'a.mp3': ['libmp3lame'], 'a.mp2': ['mp2']}
files = [os.path.join(AUDIO, f) for f in sorted(os.listdir(AUDIO))]
for name, (codec, *more) in made.items():
    extra = ['-sample_fmt', more[0], '-bits_per_raw_sample', str(more[1])] if more else []
    if not subprocess.run(['ffmpeg', '-v', 'error', '-y', '-f', 'lavfi', '-i', 'sine=440:d=1', '-c:a', codec, *extra, f'{D}/{name}'], stderr=subprocess.DEVNULL).returncode: files.append(f'{D}/{name}')
cpp, port = (subprocess.run([f'{O}/{tool}', 'kinds', *files], capture_output=True, text=True).stdout.split('\n')[:len(files)] for tool in ('tags_oracle', 'parity'))
bad = 0
assert len(cpp) == len(port) == len(files), 'a tool failed'
for f, a, b in zip(files, cpp, port):
    if a == 'none': print('not compared', os.path.basename(f), b); continue
    if a != b: bad += 1; print(os.path.basename(f), 'C++', a, 'port', b)
print('files', len(files), 'different', bad); sys.exit(bad > 0)
