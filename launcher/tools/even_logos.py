r"""even_logos.py -- every launcher logo on ONE canvas size, so they all sit the same when scrolling through the games.

  python launcher/tools/even_logos.py <in_dir> <out_dir>      every *_logo.bmp in in_dir -> out_dir, same names

Each logo is trimmed to what it draws, then scaled to the same AREA (a long thin logo fills the width, a squarer one is
smaller, so none looks bigger than the rest) and centred on a 1500 x 1000 transparent canvas: the shape of the launcher's
logo space (about 464 x 313 on a 1080p screen). 3.8 = the logo shape that just fills the width. Needs Pillow.
"""
import glob
import os
import sys

from PIL import Image

from make_pictures import write_bmp32

CW, CH, FILL = 1500, 1000, 3.8
src, dst = sys.argv[1], sys.argv[2]
os.makedirs(dst, exist_ok=True)
for p in sorted(glob.glob(os.path.join(src, '*_logo.bmp'))):
    im = Image.open(p).convert('RGBA')
    bb = im.getchannel('A').point(lambda a: 255 if a > 16 else 0).getbbox()
    if bb:
        im = im.crop(bb)
    asp = im.width / im.height
    w = min(CW * 0.98, (CW * CW / FILL * asp) ** 0.5)
    h = w / asp
    if h > CH * 0.98:
        h = CH * 0.98; w = h * asp
    im = im.resize((round(w), round(h)), Image.LANCZOS)
    canvas = Image.new('RGBA', (CW, CH), (0, 0, 0, 0))
    canvas.alpha_composite(im, ((CW - im.width) // 2, (CH - im.height) // 2))
    write_bmp32(canvas, os.path.join(dst, os.path.basename(p)))
    print(os.path.basename(p), im.size)
