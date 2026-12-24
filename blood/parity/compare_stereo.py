"""Compares mixing surround sound down to stereo with the C++ version. Usage: compare_stereo.py BUILD, where BUILD has
`sound_oracle` (from cpp/sound.cpp) and `parity`. Needs `ffmpeg`."""
import array, os, random, subprocess, sys, tempfile
O = os.path.abspath(sys.argv[1]); rnd = random.Random(1); bad = 0; furthest = 0
LAYOUTS = {1: 'mono', 2: 'stereo', 3: '3.0', 4: 'quad', 5: '5.0', 6: '5.1', 8: '7.1'}
with tempfile.TemporaryDirectory() as d:
    for i, (n, name) in enumerate(LAYOUTS.items()):
        x = array.array('f', [rnd.uniform(-1, 1) for _ in range(n * 30000)]); x.tofile(open(f'{d}/{i}', 'wb'))
        subprocess.run(['ffmpeg', '-v', 'error', '-f', 'f32le', '-ar', '48000', '-channel_layout', name, '-i', f'{d}/{i}', '-c', 'pcm_f32le', f'{d}/{i}.wav'], check=True)
        a, b = array.array('f'), array.array('f')
        b.frombytes(subprocess.run([O + '/parity', 'stereo', f'{d}/{i}.wav'], capture_output=True, check=True).stdout)
        # The C++ version leaves mono as it is only if this isn't chosen, and there it stays one channel here.
        if n == 1: a = x
        else: a.frombytes(subprocess.run([O + '/sound_oracle', 'stereo', f'{d}/{i}', '48000', str(n)], capture_output=True, check=True).stdout)
        far = max((abs(p - q) for p, q in zip(a, b)), default=9); furthest = max(furthest, far); same = len(a) == len(b) and far < 1e-6; bad += not same
        if not same: print(name, len(a), len(b), far)
print(len(LAYOUTS), 'kinds of sound:', bad, 'different, furthest apart', f'{furthest:.1e}')
