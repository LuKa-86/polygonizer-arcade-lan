"""Ridge Racer 2's launcher logo: the RR1 logo with RR2's red "2" lifted from its title screen and set behind it, as on the RR2 title."""
import sys
from collections import deque
import numpy as np
from PIL import Image, ImageFilter

sys.path.insert(0, r'D:/Games/Emulation/Namco System 22 Decomp/polygonizer-source/launcher/tools')
from make_pictures import write_bmp32, trim

TITLE = r'C:/Users/luke_/AppData/Local/Temp/r2_b/f00300.ppm'          # RR2 title, 2560x1920, text layer off
RR1 = r'D:/Games/Emulation/Namco System 22 Decomp/polygonizer-source/launcher/pictures/ridgerac_logo.bmp'
OUT = sys.argv[1]

t = np.asarray(Image.open(TITLE).convert('RGB')).astype(int)
X0, Y0, X1, Y1 = 1500, 300, 2560, 1300                                   # the 2's area (right of the lettering)
a = t[Y0:Y1, X0:X1]
r, g, b = a[..., 0], a[..., 1], a[..., 2]
red = (r > 140) & (r > g + 35) & (r > b + 70)                            # the 2's red-orange body
h, w = red.shape

# the biggest joined-up red shape is the 2 (not the R's red edge)
seen = np.zeros_like(red); parts = []
for sy, sx in zip(*np.nonzero(red)):
    if seen[sy, sx]: continue
    part, q = [], deque([(sy, sx)]); seen[sy, sx] = True
    while q:
        y, x = q.popleft(); part.append((y, x))
        for ny, nx in ((y - 1, x), (y + 1, x), (y, x - 1), (y, x + 1)):
            if 0 <= ny < h and 0 <= nx < w and red[ny, nx] and not seen[ny, nx]:
                seen[ny, nx] = True; q.append((ny, nx))
    parts.append(part)
big = max(len(p) for p in parts)
body = np.zeros_like(red)
for part in parts:                                     # the 2's pieces (the R and the script cut across it), not the R's thin red edge
    if len(part) >= big * 0.04:
        for y, x in part: body[y, x] = True

# fill what the body encloses (the black stripes in its foot): everything the outside cannot reach
outside = np.zeros_like(red); q = deque()
for x in range(w):
    for y in (0, h - 1):
        if not body[y, x]: outside[y, x] = True; q.append((y, x))
for y in range(h):
    for x in (0, w - 1):
        if not body[y, x] and not outside[y, x]: outside[y, x] = True; q.append((y, x))
while q:
    y, x = q.popleft()
    for ny, nx in ((y - 1, x), (y + 1, x), (y, x - 1), (y, x + 1)):
        if 0 <= ny < h and 0 <= nx < w and not body[ny, nx] and not outside[ny, nx]:
            outside[ny, nx] = True; q.append((ny, nx))
filled = ~outside

# the holes the RR2 script and R left in it: the 2's outline is the body closed with a big brush; a hole is painted from the
# body either side along its row (the 2 is a top-to-bottom red-to-orange blend, so a row is nearly one colour)
sil = np.asarray(Image.fromarray((filled * 255).astype(np.uint8)).filter(ImageFilter.MaxFilter(61)).filter(ImageFilter.MinFilter(61))) > 0
mx0, mn0 = a.max(axis=2), a.min(axis=2)
cover = (a[..., 1] > a[..., 0] + 20) | ((mx0 > 150) & (mx0 - mn0 < 60))   # what lay over the 2: green script, the white R -- never its dark stripes
cover = np.asarray(Image.fromarray((cover * 255).astype(np.uint8)).filter(ImageFilter.MaxFilter(5))) > 0   # (and their edges)
ys_b = np.nonzero(body.any(axis=1))[0]; foot = ys_b.max() - int(0.24 * (ys_b.max() - ys_b.min()))
above = np.zeros_like(sil); above[:foot] = True                      # above the foot (its black stripes) the 2 has no dark parts
gap = sil & ~filled & (cover | above)
a = a.copy()
for y in range(h):
    xs = np.nonzero(gap[y])[0]
    if not len(xs): continue
    solid = np.nonzero(body[y])[0]
    if len(solid) < 2: continue
    for x in xs:
        i = np.searchsorted(solid, x)
        if i == 0 or i == len(solid): continue          # past the 2's ends on this row: leave it out
        l, rr = solid[i - 1], solid[i]; t2 = (x - l) / max(1, rr - l)
        a[y, x] = (a[y, l] * (1 - t2) + a[y, rr] * t2).astype(int)
        filled[y, x] = True
# a thin dark outline round it (the art's black edge), not the drop shadow
m = Image.fromarray((filled * 255).astype(np.uint8))
ring = np.asarray(m.filter(ImageFilter.MaxFilter(9))) > 0
dark = a.max(axis=2) < 60
mask = (filled | (ring & dark)) & ~(a[..., 1] > a[..., 0])   # (no green left from the RR2 script)
alpha = Image.fromarray((mask * 255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(1.2))
two = Image.fromarray(a.astype(np.uint8)).convert('RGBA'); two.putalpha(alpha)

# place it: RR2's lettering ends at x 1745, top 774, 178 tall; RR1's ends at 1228, top 114, 135 tall
s = 135 / 178
r1 = Image.open(RR1).convert('RGBA')
tw, th = round(two.width * s), round(two.height * s)
two = two.resize((tw, th), Image.LANCZOS)
ox, oy = round((X0 - 1745) * s + 1228) - 50, round((Y0 - 774) * s + 114)   # (50 left: the bite the RR2 script left in the neck goes behind RR1's R)
pad_l, pad_t = max(0, -ox), max(0, -oy)
W = max(r1.width, ox + tw) + pad_l; H = max(r1.height, oy + th) + pad_t
canvas = Image.new('RGBA', (W, H), (0, 0, 0, 0))
canvas.alpha_composite(two, (ox + pad_l, oy + pad_t))                    # the 2 behind ...
canvas.alpha_composite(r1, (pad_l, pad_t))                               # ... the RR1 logo in front
canvas = trim(canvas)
write_bmp32(canvas, OUT)
print(OUT, canvas.size)
