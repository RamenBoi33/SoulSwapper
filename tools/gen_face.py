# Makes src/face.hpp from a picture with a see-through background: the menu's face, as runs of one colour in a small grid (the overlay can
# only draw boxes). Usage: gen_face.py picture.png out.hpp [cells across]
import sys
from PIL import Image
src, out = sys.argv[1:3]
N = int(sys.argv[3]) if len(sys.argv) > 3 else 44
im = Image.open(src).convert('RGBA')
box = im.getchannel('A').getbbox()                     # what is not see-through
side = max(box[2] - box[0], box[3] - box[1]); cx = (box[0] + box[2]) // 2; cy = (box[1] + box[3]) // 2
im = im.crop((cx - side // 2, cy - side // 2, cx - side // 2 + side, cy - side // 2 + side))
BLOB = (140, 255, 26)                                  # the lime it sits on: what its edges blend into
alpha = im.getchannel('A').resize((N, N), Image.LANCZOS).load()
px = Image.alpha_composite(Image.new('RGBA', im.size, BLOB + (255,)), im).convert('RGB').resize((N, N), Image.LANCZOS).load()
runs = []
for y in range(N):
    x = 0
    while x < N:
        if alpha[x, y] < 128:    # see-through: nothing is drawn
            x += 1; continue
        acc = [px[x, y]]; x0 = x; x += 1
        while x < N and alpha[x, y] >= 128 and sum(abs(a - b) for a, b in zip(px[x, y], acc[0])) < 40:
            acc.append(px[x, y]); x += 1
        r, g, b = (sum(v[i] for v in acc) // len(acc) for i in range(3))
        runs.append((x0, y, x - x0, r << 16 | g << 8 | b))
with open(out, 'w', newline='\n') as f:
    f.write('// MADE BY tools/gen_face.py from the picture the menu\'s face was asked to be. Do not edit by hand.\n// Runs of one colour in a grid of %d by %d cells: x, y, cells, colour.\n#pragma once\n#include <cstdint>\nnamespace face {\nconstexpr int CELLS = %d;\nstruct Run { uint8_t x, y, n; uint32_t rgb; };\ninline constexpr Run RUNS[%d] = {\n' % (N, N, N, len(runs)))
    for i in range(0, len(runs), 6):
        f.write('    ' + ' '.join('{%d, %d, %d, 0x%06x},' % r for r in runs[i:i + 6]) + '\n')
    f.write('};\n}  // namespace face\n')
print(len(runs), 'runs')
