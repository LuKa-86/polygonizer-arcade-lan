r"""make_keyed_logo.py -- a launcher logo cut out of a backdrop that is baked into the same picture (no layer to hide):
the logo is what is BRIGHT or COLOURFUL, the backdrop dull and darker (Ridge Racer 2's title: white letters, red, green, on brown smoke).

  python launcher/tools/make_keyed_logo.py <grab.ppm/png> <out.bmp> x0 y0 x1 y1 [bright_lo bright_hi sat_lo sat_hi close neutral_lo]

  alpha = the larger of: brightness (the brightest channel) ramped bright_lo..bright_hi, and colourfulness (max - min) ramped
  sat_lo..sat_hi, and NEUTRAL grey at least neutral_lo bright (|red - blue| < 10: a warm backdrop is not neutral); then gaps up to `close` pixels tall are filled (the streaks across a texture's white letters), specks dropped,
  edges softened, trimmed, scaled to 1600 wide at most. Defaults 170 210 60 110 9 0 (no neutral term).
Ridge Racer 2: frame 300 at 2560x1920, RR_NO_TEXT=1, box 120 400 2400 1230, 168 188 70 110 11 118. Needs Pillow and numpy.
"""
import sys

import numpy as np
from PIL import Image, ImageFilter

from make_pictures import write_bmp32, trim

a = sys.argv[1:]
src, out = a[0], a[1]
x0, y0, x1, y1 = map(int, a[2:6])
blo, bhi, slo, shi, close, nlo = (list(map(int, a[6:12])) + [170, 210, 60, 110, 9, 0][len(a[6:12]):])
img = Image.open(src).convert('RGB').crop((x0, y0, x1, y1))
p = np.asarray(img).astype(np.float32)
mx, mn = p.max(axis=2), p.min(axis=2)
ramp = lambda v, lo, hi: np.clip((v - lo) / max(1, hi - lo), 0, 1)
if blo < 0:                                      # negative bright_lo: brightness ABOVE the local backdrop (a big blur), -bright_lo .. bright_hi
    loc = np.asarray(Image.fromarray(mx.astype(np.uint8)).filter(ImageFilter.GaussianBlur(80))).astype(np.float32)
    alo, ahi = map(int, (__import__('os').environ.get('KEY_ABS', '178,200')).split(','))   # KEY_ABS=lo,hi: the plain-bright term beside it
    bright = np.maximum(ramp(mx - loc, -blo, bhi), ramp(mx, alo, ahi))   # (plain bright: the blur under a big letter misses it)
else:
    bright = ramp(mx, blo, bhi)
alpha = np.maximum(bright, ramp(mx - mn, slo, shi))
if nlo:
    alpha = np.maximum(alpha, ((mx >= nlo) & (np.abs(p[..., 0] - p[..., 2]) < 10)).astype(np.float32))
m = Image.fromarray((alpha * 255).astype(np.uint8))
if close > 1:                                    # vertical closing: fill short gaps between rows of a letter
    k = close | 1
    arr = np.asarray(m).astype(np.uint8)
    pad = k // 2
    P = np.pad(arr, ((pad, pad), (0, 0)))
    dil = np.max(np.stack([P[i:i + arr.shape[0]] for i in range(k)]), axis=0)
    P = np.pad(dil, ((pad, pad), (0, 0)))
    arr = np.min(np.stack([P[i:i + arr.shape[0]] for i in range(k)]), axis=0)
    m = Image.fromarray(arr)
m = m.filter(ImageFilter.MedianFilter(5)).filter(ImageFilter.GaussianBlur(1.0))
rgba = img.convert('RGBA'); rgba.putalpha(m)
rgba = trim(rgba)
if rgba.width > 1600:
    rgba = rgba.resize((1600, round(rgba.height * 1600 / rgba.width)), Image.LANCZOS)
write_bmp32(rgba, out)
print(out, rgba.size)
