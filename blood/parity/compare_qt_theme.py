"""Compares themes in layout files with the C++ version, both ways. Usage: compare_qt_theme.py BUILD, where BUILD has
`qt_theme_oracle` (from cpp/qt_theme.cpp) and `parity`."""
import os, subprocess, sys
O = os.path.abspath(sys.argv[1]); run = lambda *a: subprocess.run(a, capture_output=True, text=True).stdout.split('\n'); bad = [0, 0]
for seed in range(150):
    text, name, colours, *_ = run(O + '/qt_theme_oracle', 'write', str(seed)); ours = run(O + '/parity', 'qt-theme', text)
    bad[0] += ours[:2] != [name, colours]
    bad[1] += run(O + '/qt_theme_oracle', 'read', ours[2])[1:3] != [name, colours]
print('150 themes:', bad[0], 'read in another way,', bad[1], 'written in another way')
