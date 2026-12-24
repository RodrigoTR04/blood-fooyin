"""Compares pictures drawn as a CD or a record with the C++ version. Usage: compare_disc.py BUILD, where BUILD has `disc_oracle`
(from cpp/disc.cpp) and `parity`. Edges are drawn in another way, so this looks at how far apart they are."""
import os, subprocess, sys, tempfile
O = os.path.abspath(sys.argv[1])
with tempfile.TemporaryDirectory() as d:
    for side in (120, 301, 640):
        open(d + '/i', 'wb').write(bytes(v for y in range(side) for x in range(side) for v in (x * 255 // side, y * 255 // side, (x // 20 + y // 20) % 2 * 200, 255)))
        for style in '12':
            a, b = [subprocess.run([O + p, *x, d + '/i', str(side), style], capture_output=True, check=True).stdout for p, x in (('/disc_oracle', []), ('/parity', ['disc']))]
            # What can't be seen has any colour.
            far = [max(abs(a[i + k] - b[i + k]) for k in range(4)) if a[i + 3] or b[i + 3] else 0 for i in range(0, len(a), 4)]
            print(f'{side:4} {"CD    " if style == "1" else "record"} average {sum(far) / len(far):.3f} of 255, more than 8 apart: {sum(x > 8 for x in far) / len(far) * 100:.2f}%', '' if len(a) == len(b) else 'other sizes')
