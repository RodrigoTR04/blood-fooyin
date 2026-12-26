"""Compares songs with what libopenmpt and Game_Music_Emu give when they're used as in the C++ version. Usage: compare_songs.py BUILD FILE..."""
import array, ctypes as C, os, subprocess, sys
O, files = sys.argv[1], sys.argv[2:]; M = C.CDLL('libopenmpt.so.0'); G = C.CDLL('libgme.so.0'); P = C.c_void_p; bad = 0; count = 0
M.openmpt_module_create_from_memory2.restype = P; M.openmpt_module_create_from_memory2.argtypes = [C.c_char_p, C.c_size_t] + [P] * 7
M.openmpt_module_get_duration_seconds.restype = C.c_double; M.openmpt_module_read_interleaved_float_stereo.restype = C.c_size_t
M.openmpt_module_read_interleaved_float_stereo.argtypes = [P, C.c_int32, C.c_size_t, P]; M.openmpt_module_set_position_seconds.argtypes = [P, C.c_double]; M.openmpt_module_set_position_seconds.restype = C.c_double
for f in ('gme_track_info', 'gme_open_data', 'gme_start_track', 'gme_play', 'gme_seek_samples'): getattr(G, f).restype = P
# As SongStyle.text: gain, width, ramping, smoothing, amiga, again, usual length, loops, fade, fade all.
USUAL = '1200 100 0 0 1 0 180000 2 4000 0'; STYLES = [USUAL, '900 40 4 1 0 0 60000 1 1000 1', '1800 200 1 8 1 0 90000 5 0 1', '1200 0 11 2 0 0 60000 3 10000 0']
def module(data, song):
    m = P(M.openmpt_module_create_from_memory2(data, len(data), *[None] * 7)); M.openmpt_module_ctl_set_boolean(m, b'seek.sync_samples', 1); M.openmpt_module_ctl_set_boolean(m, b'render.resampler.emulate_amiga', S[4])
    M.openmpt_module_select_subsong(m, song); [M.openmpt_module_set_render_param(m, C.c_int(i), C.c_int32(v)) for i, v in ((1, S[0] - 1200), (2, S[1]), (3, S[3]), (4, S[2] - 1))]; return m
def sound(f, song, seconds, at, style):
    global S; S = [int(x) for x in style.split()]
    data = open(f, 'rb').read(); n = seconds * 44100
    if f.endswith(('.nsf', '.vgm', '.spc', '.gbs', '.nsfe', '.vgz', '.ay', '.hes', '.kss', '.sap')):
        g = P(); G.gme_open_data(data, C.c_long(len(data)), C.byref(g), 44100); info = C.POINTER(C.c_int)(); G.gme_track_info(g, C.byref(info), song); length, intro, loop, _, fade = info[:5]
        ms = length if length > 0 else max(intro, 0) + loop * S[7] if loop > 0 else S[6]; fade = 0 if loop <= 0 and not S[9] else fade if fade >= 0 else S[8]
        G.gme_enable_accuracy(g, 1); G.gme_start_track(g, song)
        if fade: G.gme_set_fade_msecs(g, ms, fade)
        if at: G.gme_seek_samples(g, at * 2)
        out = array.array('f')
        while n and not G.gme_track_ended(g) and (fade or G.gme_tell_samples(g) // 2 < ms * 441 // 10):
            k = min(n, 1024); k = k if fade else min(k, ms * 441 // 10 - G.gme_tell_samples(g) // 2); b = (C.c_int16 * (k * 2))(); G.gme_play(g, k * 2, b); out.extend(x / 32768 for x in b); n -= k
        return out, ms + fade
    m = module(data, song); ms = int(M.openmpt_module_get_duration_seconds(m) * 1000); out = array.array('f'); skip = at
    while n + skip:
        k = min(n + skip, 1024); b = (C.c_float * (k * 2))(); r = M.openmpt_module_read_interleaved_float_stereo(m, 44100, k, b)
        if not r: break
        out.extend(b[:r * 2]); done = min(skip, r); skip -= done; n -= r - done
    return out[at * 2:], ms
for f in files:
  for style in STYLES:
    rows = [r.split('\t') for r in subprocess.run([O + '/parity', 'songs', f, style], capture_output=True, text=True).stdout.strip().split('\n')]
    for song, row in enumerate(rows):
        # The third is near the end of the shorter ones.
        for at in (0, 50000, 2500000):
            count += 1; want, ms = sound(f, song, 20, at, style); t = O + '/song.f32'
            subprocess.run([O + '/parity', 'listen', f, '20', t, str(song), str(at), style], capture_output=True)
            have = array.array('f'); have.frombytes(open(t, 'rb').read()); far = max((abs(a - b) for a, b in zip(want, have)), default=0)
            if len(want) != len(have) or far > (0 if not at else 0.02) or (not at and abs(int(row[4]) - ms) > 1) or (not at and not any(have)): bad += 1; print('different', f, song, at, style, len(want), len(have), far, row[4], ms)
        print(style, row[:5])
print('songs', count, 'different', bad); sys.exit(bool(bad))
