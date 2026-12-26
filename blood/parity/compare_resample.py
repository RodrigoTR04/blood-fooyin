"""Compares changing the sample rate with what FFmpeg does when it's set up as in the C++ version. Usage: compare_resample.py BUILD [SEED]"""
import array, os, random, subprocess, sys
O = sys.argv[1]; rnd = random.Random(int(sys.argv[2]) if len(sys.argv) > 2 else 1); bad = 0; worst = 0
for n in range(40):
    channels = rnd.choice([1, 2, 2, 6]); rate, new = rnd.sample([22050, 44100, 48000, 88200, 96000, 192000], 2); bits = rnd.choice([28, 20, 18, 16, 15, 0]); f, g = O + '/res.raw', O + '/res.out'
    array.array('f', [rnd.uniform(-.7, .7) for _ in range(rnd.choice([3000, 20000, 60001]) * channels)]).tofile(open(f, 'wb'))
    how = f'resampler=soxr:osr={new}:precision={bits}' if bits else f'osr={new}'
    layout = {1: 'mono', 2: 'stereo', 6: '5.1'}[channels]
    a = subprocess.run(['ffmpeg', '-v', 'error', '-f', 'f32le', '-ar', str(rate), '-ch_layout', layout, '-i', f, '-af', f'asetnsamples=1024:p=0,aresample={how}', '-f', 'f32le', '-'], capture_output=True)
    b = subprocess.run([O + '/parity', 'resample', f, str(channels), str(rate), str(new), str(bits), g], capture_output=True)
    x, y = array.array('f'), array.array('f'); x.frombytes(a.stdout); y.frombytes(open(g, 'rb').read())
    m = min(len(x), len(y)); far = max((abs(p - q) for p, q in zip(x, y)), default=9); worst = max(worst, far)
    if far > 1e-6 or abs(len(x) - len(y)) > 64 * channels: bad += 1; print(channels, rate, new, bits, len(x), len(y), far, a.stderr[-200:], b.stderr[-200:])
print('sounds 40 different', bad, 'furthest apart', worst); sys.exit(bool(bad))
