"""The Polygonizer icon (a low-poly P, our own drawing): python make_icon.py <out.ico> [preview.png]"""
import sys
from PIL import Image, ImageDraw

BG = '#121218'
# the P on a 160 x 160 grid: the stem and the bowl, with a notch for the counter
FACETS = [
    ('#FFD166', [(44, 26), (92, 26), (70, 52), (44, 58)]),
    ('#FFB000', [(92, 26), (126, 60), (98, 60), (70, 52)]),
    ('#D97F00', [(126, 60), (110, 96), (92, 78), (98, 60)]),
    ('#F09A00', [(110, 96), (72, 102), (72, 78), (92, 78)]),
    ('#FFB000', [(44, 58), (70, 52), (72, 78), (44, 98)]),
    ('#E08A00', [(44, 98), (72, 78), (72, 102)]),
    ('#D97F00', [(44, 98), (72, 102), (72, 136)]),
    ('#A85C00', [(44, 98), (72, 136), (44, 136)]),
]


def draw(size):
    k = 8                                     # drawn large, then scaled down
    n = size * k
    s = n / 160
    im = Image.new('RGBA', (n, n), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    m = 0 if size <= 24 else 4                # small sizes: no margin, a bigger P
    d.rounded_rectangle([m * s, m * s, (160 - m) * s - 1, (160 - m) * s - 1], radius=(22 if size <= 24 else 30) * s, fill=BG)
    z = 1.16 if size <= 24 else 1.0
    for colour, pts in FACETS:
        d.polygon([((80 + (x - 84) * z) * s, (80 + (y - 81) * z) * s) for x, y in pts], fill=colour)
    return im.resize((size, size), Image.LANCZOS)


if __name__ == '__main__':
    sizes = [16, 20, 24, 32, 40, 48, 64, 128, 256]
    ims = {n: draw(n) for n in sizes}
    ims[256].save(sys.argv[1], format='ICO', sizes=[(n, n) for n in sizes], append_images=[ims[n] for n in sizes[:-1]])
    got = sorted(n for n, _ in Image.open(sys.argv[1]).info['sizes'])
    assert got == sizes, got
    print('icon sizes:', got)
    if len(sys.argv) > 2:
        p = Image.new('RGB', (560, 280), '#d8d8d8')
        p.paste('#202020', (420, 0, 560, 280))
        p.paste(ims[256], (12, 12), ims[256])
        for x in (300, 440):
            y = 12
            for n in (64, 48, 32, 24, 16):
                p.paste(ims[n], (x, y), ims[n])
                y += n + 12
        p.save(sys.argv[2])
