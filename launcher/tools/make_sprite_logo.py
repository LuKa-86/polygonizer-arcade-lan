r"""make_sprite_logo.py -- a clean, large launcher logo from a title logo that the game draws as SPRITES (pixel art).

  cs21 <romdir> --frames F --shots <dir> F            (the software picture: the board's own pixels, 496 x 480)
  python launcher/tools/make_sprite_logo.py <dir>/fNNNNN.ppm <out.bmp> x0 y0 x1 y1 [black|flood]

The box (board pixels, x1 / y1 inclusive) is scaled 4x with Scale2x twice -- it keeps the art's hard edges and rounds its staircase
diagonals instead of making blocks -- then softened a touch for anti-aliased edges; the black backdrop becomes transparent:
black (default, make_pictures.key_black: every dark pixel fades) or flood (only the backdrop joined to the box's edges, so a dark
panel inside a frame stays solid). Used for Solvalou (frame 2550: 39 153 436 353 flood) and Air Combat (frame 1950: 49 138 424 267;
its TM starts at x 425).
Needs Pillow and numpy.
"""
import sys

import numpy as np
from PIL import Image, ImageFilter

from make_pictures import key_black, key_flood, write_bmp32


def scale2x(a):
    """Scale2x (EPX): each pixel becomes 2 x 2, a corner taking a neighbour's colour where two neighbours agree"""
    p = np.pad(a, ((1, 1), (1, 1), (0, 0)), mode='edge')
    B, D, E, F, H = p[:-2, 1:-1], p[1:-1, :-2], p[1:-1, 1:-1], p[1:-1, 2:], p[2:, 1:-1]
    eq = lambda u, v: np.all(u == v, axis=2)[..., None]
    ok = ~eq(B, H) & ~eq(D, F)
    e0 = np.where(ok & eq(D, B), D, E)
    e1 = np.where(ok & eq(B, F), F, E)
    e2 = np.where(ok & eq(D, H), D, E)
    e3 = np.where(ok & eq(H, F), F, E)
    h, w, c = a.shape
    out = np.empty((h * 2, w * 2, c), a.dtype)
    out[0::2, 0::2], out[0::2, 1::2], out[1::2, 0::2], out[1::2, 1::2] = e0, e1, e2, e3
    return out


src, dst = sys.argv[1], sys.argv[2]
x0, y0, x1, y1 = map(int, sys.argv[3:7])
a = np.pad(np.asarray(Image.open(src).convert('RGB').crop((x0, y0, x1 + 1, y1 + 1))), ((2, 2), (2, 2), (0, 0)))   # a black margin to scale into

# specks dropped: a lit patch of under 40 board pixels that touches nothing else (a corner of a TM next to the box)
lit = a.max(axis=2) > 40
h, w = lit.shape
seen = np.zeros_like(lit)
for sy, sx in zip(*np.nonzero(lit)):
    if seen[sy, sx]:
        continue
    part, todo = [], [(sy, sx)]
    seen[sy, sx] = True
    while todo:
        y, x = todo.pop()
        part.append((y, x))
        for ny, nx in ((y - 1, x), (y + 1, x), (y, x - 1), (y, x + 1)):
            if 0 <= ny < h and 0 <= nx < w and lit[ny, nx] and not seen[ny, nx]:
                seen[ny, nx] = True
                todo.append((ny, nx))
    if len(part) < 40:
        for y, x in part:
            a[y, x] = 0
a = scale2x(scale2x(a))
img = Image.fromarray(a).filter(ImageFilter.GaussianBlur(0.8))
img = key_flood(img) if len(sys.argv) > 7 and sys.argv[7] == 'flood' else key_black(img)
img = img.crop(img.getchannel('A').getbbox())
write_bmp32(img, dst)
print(dst, img.size)
