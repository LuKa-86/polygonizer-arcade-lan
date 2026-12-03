r"""make_starblade_logo.py -- Starblade's title logo at high resolution, from the game itself.

The title logo is polygons, so the game draws it sharp at any size:
  cs21 <romdir> --frames 1600 --glshots <dir> 1600 4960x4800
  python launcher/tools/make_starblade_logo.py <dir>/f01600_gl.ppm launcher/pictures/starblad_logo.bmp

Keeps the one joined-up shape that is the logo (not the stars behind it, nor the text below), makes the rest transparent and
halves the size, which smooths the edges. Needs Pillow."""
import sys
from collections import deque

from PIL import Image, ImageChops, ImageFilter

from make_pictures import write_bmp32

im = Image.open(sys.argv[1]).convert('RGB')
r, g, b = im.split()
lit = ImageChops.lighter(ImageChops.lighter(r, g), b).point(lambda v: 255 if v > 24 else 0)

# the biggest joined-up shape, found on a small copy (a cell is lit when any of its pixels is)
K = 8
small = lit.filter(ImageFilter.MaxFilter(3)).reduce(K).point(lambda v: 255 if v else 0)
w, h = small.size
px = small.tobytes()
seen = bytearray(w * h)
best = []
for s in range(w * h):
    if not px[s] or seen[s]:
        continue
    seen[s] = 1
    todo, part = deque([s]), []
    while todo:
        p = todo.popleft()
        part.append(p)
        x, y = p % w, p // w
        for q, ok in ((p - 1, x > 0), (p + 1, x < w - 1), (p - w, y > 0), (p + w, y < h - 1)):
            if ok and px[q] and not seen[q]:
                seen[q] = 1
                todo.append(q)
    if len(part) > len(best):
        best = part
keep = bytearray(w * h)
for p in best:
    keep[p] = 255
area = Image.frombytes('L', (w, h), bytes(keep)).resize((w * K, h * K), Image.NEAREST)
mask = Image.new('L', im.size)
mask.paste(area)
mask = ImageChops.darker(lit, mask)

x0, y0, x1, y1 = mask.getbbox()
assert x0 > 0 and y0 > 0 and x1 < im.width and y1 < im.height, 'the logo touches the edge of the picture'
box = (x0 - 16, y0 - 16, x1 + 16, y1 + 16)
im, mask = im.crop(box), mask.crop(box)
size = (im.width // 2, im.height // 2)
# colours weighted by coverage, so no dark fringe from the background
col = Image.composite(im, Image.new('RGB', im.size), mask).resize(size, Image.BOX)
alpha = mask.resize(size, Image.BOX)
out = bytearray()
for (cr, cg, cb), a in zip(col.getdata(), alpha.getdata()):
    out += bytes((min(255, cr * 255 // a), min(255, cg * 255 // a), min(255, cb * 255 // a), a)) if a else b'\0\0\0\0'
logo = Image.frombytes('RGBA', size, bytes(out))
assert not any(logo.getchannel('A').crop(e).getbbox() for e in
               ((0, 0, size[0], 1), (0, size[1] - 1, size[0], size[1]), (0, 0, 1, size[1]), (size[0] - 1, 0, size[0], size[1])))
write_bmp32(logo, sys.argv[2])
print('logo', size)
