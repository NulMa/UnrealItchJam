# 2D set cards for Lvl_Madang (stage 2, talchum in a village courtyard): jangseung totems, thatched house, obangsaek bunting, cheongsachorong lantern.
from PIL import Image, ImageDraw, ImageFont
import random, math
random.seed(9)
OUT = 'C:/Dev/UnrealItchJam/RawAssets/Props2D/'
INK = (26, 22, 18, 255); WOOD = (120, 92, 62, 255); STRAW = (176, 150, 96, 255); WALL = (214, 200, 168, 255)
OBANG = [(40, 70, 150, 255), (170, 48, 32, 255), (215, 180, 60, 255), (236, 230, 214, 255), (30, 30, 30, 255)]
def jit(pts, a=1.6): return [(x + random.uniform(-a, a), y + random.uniform(-a, a)) for x, y in pts]
def wline(d, pts, w=5, c=INK): d.line(jit(pts), fill=c, width=w, joint='curve')

# jangseung pair 512x1024
im = Image.new('RGBA', (512, 1024), (0, 0, 0, 0)); d = ImageDraw.Draw(im)
for cx, txt, hat in ((140, 'cheonha', True), (372, 'jiha', False)):
    d.rounded_rectangle([cx - 70, 140, cx + 70, 1000], 40, fill=WOOD, outline=INK, width=6)
    if hat: d.rectangle([cx - 95, 110, cx + 95, 150], fill=INK); d.rectangle([cx - 50, 40, cx + 50, 115], fill=INK)
    else: d.ellipse([cx - 75, 90, cx + 75, 190], fill=WOOD, outline=INK, width=6)
    for s in (-1, 1):
        d.ellipse([cx + s * 35 - 22, 230, cx + s * 35 + 22, 280], fill=WALL, outline=INK, width=5); d.ellipse([cx + s * 35 - 8, 245, cx + s * 35 + 8, 265], fill=INK)
        wline(d, [(cx + s * 12, 205), (cx + s * 60, 195)], 7)
    d.polygon(jit([(cx, 270), (cx - 22, 340), (cx + 22, 340)]), fill=WOOD, outline=INK)
    d.chord([cx - 50, 345, cx + 50, 420], 0, 180, fill=WALL, outline=INK, width=5)
    for t in range(-40, 45, 16): d.line([(cx + t, 350), (cx + t, 372)], fill=INK, width=3)
    for y in range(470, 960, 70): wline(d, [(cx - 40, y), (cx + 40, y + random.uniform(-6, 6))], 4)
im.save(OUT + 'T_Jangseung.png')

# thatched house 1024x512
im = Image.new('RGBA', (1024, 512), (0, 0, 0, 0)); d = ImageDraw.Draw(im)
d.rectangle([150, 250, 874, 500], fill=WALL, outline=INK, width=6)
for x in (150, 330, 512, 694, 874): d.rectangle([x - 12, 250, x + 12, 500], fill=WOOD, outline=INK, width=4)
d.rectangle([380, 310, 470, 440], fill=(200, 186, 150, 255), outline=INK, width=5)
for y in range(320, 440, 24): d.line([(380, y), (470, y)], fill=INK, width=2)
d.rectangle([560, 300, 660, 500], fill=(90, 70, 50, 255), outline=INK, width=5)
roof = [(60, 270)] + [(60 + i * 30, 270 - 150 * math.sin(math.pi * i / 30) - random.uniform(0, 8)) for i in range(1, 30)] + [(964, 270)]
d.polygon(roof, fill=STRAW, outline=INK); d.line(roof, fill=INK, width=6)
for i in range(40): x = random.uniform(90, 930); d.line([(x, 260), (x + random.uniform(-14, 14), 200)], fill=(140, 116, 70, 255), width=2)
d.line([(40, 500), (984, 500)], fill=INK, width=8)
im.save(OUT + 'T_ThatchHouse.png')

# obangsaek bunting 1024x256 (string of pennants)
im = Image.new('RGBA', (1024, 256), (0, 0, 0, 0)); d = ImageDraw.Draw(im)
pts = [(i * 8, 40 + 60 * math.sin(math.pi * i * 8 / 1024)) for i in range(129)]
d.line(pts, fill=INK, width=4)
for k, x in enumerate(range(30, 1000, 70)):
    y = 40 + 60 * math.sin(math.pi * x / 1024)
    d.polygon(jit([(x - 24, y), (x + 24, y), (x + random.uniform(-6, 6), y + 90)]), fill=OBANG[k % 5], outline=INK)
im.save(OUT + 'T_Bunting.png')

# cheongsachorong (blue/red silk lantern) 256x512
im = Image.new('RGBA', (256, 512), (0, 0, 0, 0)); d = ImageDraw.Draw(im)
d.line([(128, 0), (128, 80)], fill=INK, width=5)
d.rectangle([70, 80, 186, 110], fill=INK)
d.rectangle([60, 110, 196, 250], fill=(40, 70, 150, 255), outline=INK, width=5)
d.rectangle([60, 250, 196, 380], fill=(170, 48, 32, 255), outline=INK, width=5)
d.rectangle([70, 380, 186, 405], fill=INK)
for x in range(80, 180, 14): d.line([(x, 405), (x + random.uniform(-3, 3), 470)], fill=(170, 48, 32, 255), width=3)
im.save(OUT + 'T_Cheongsachorong.png')
print('ok')
