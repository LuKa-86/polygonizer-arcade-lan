"""The README's header: the Polygonizer logo (make_icon.py's low-poly P) and name over a dimmed strip of the games.
   python launcher/tools/make_readme_header.py            (from the source folder; writes docs/images/header.png)"""
import os, sys
from PIL import Image, ImageDraw, ImageFont, ImageFilter
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from make_icon import draw as draw_icon

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
GAL = os.path.join(ROOT, "docs", "images", "gallery")
OUT = os.path.join(ROOT, "docs", "images", "header.png")
W, H = 1600, 440
STRIP = ["tokyowar", "ridgerac", "solvalou", "timecrs2", "raverace", "starblad", "alpinr2", "gunwars"]
AMBER, WHITE, GREY = (255, 176, 0), (240, 240, 245), (170, 172, 184)
FONT = r"C:\Windows\Fonts\seguisb.ttf"        # Segoe UI Semibold, the launcher's title font
FONT_REG = r"C:\Windows\Fonts\segoeui.ttf"

im = Image.new("RGB", (W, H), (18, 18, 24))
# the games: slanted tiles across the banner, dimmed and blurred so the logo reads
tw, th, x = 300, 169, -60
for i, g in enumerate(STRIP):
    t = Image.open(os.path.join(GAL, g + ".jpg")).convert("RGB").resize((tw, th), Image.LANCZOS)
    for row, y in enumerate((8, 8 + th + 10)):
        im.paste(t, (x + i * (tw + 10) - row * 150, y + 50))
im = im.filter(ImageFilter.GaussianBlur(2.2))
shade = Image.new("RGB", (W, H), (12, 12, 18))
mask = Image.new("L", (W, H))
md = ImageDraw.Draw(mask)
for xx in range(W):                                          # darker on the left, where the logo sits
    md.line([(xx, 0), (xx, H)], fill=int(235 - 60 * xx / W))
im = Image.composite(shade, im, mask)
d = ImageDraw.Draw(im)
d.rectangle([0, H - 6, W, H], fill=AMBER)                   # an amber rule along the bottom

logo = draw_icon(300)
im.paste(logo, (110, (H - 300) // 2 - 8), logo)
title = ImageFont.truetype(FONT, 150)
d.text((450, 92), "Polygonizer", font=title, fill=WHITE)
sub = ImageFont.truetype(FONT_REG, 40)
d.text((458, 272), "Namco's 1990s 3D arcade games, native on a PC", font=sub, fill=AMBER)
small = ImageFont.truetype(FONT_REG, 30)
d.text((458, 330), "System 21  ·  System 22  ·  Super 22  ·  Gorgon  ·  System 23", font=small, fill=GREY)
im.save(OUT, optimize=True)
print(OUT, os.path.getsize(OUT))
