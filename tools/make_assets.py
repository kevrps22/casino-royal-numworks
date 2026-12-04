"""Génère src/assets.c (polices anti-aliasées, symboles de cartes, sinus) et output/icon.png.
Usage : python3 tools/make_assets.py   (nécessite Pillow ; le résultat est versionné dans src/)"""
import math, os
from PIL import Image, ImageDraw, ImageFont

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
MONO = os.path.join(ROOT, "tools", "JetBrainsMono[wght].ttf")
SYM = "/usr/share/fonts/TTF/DejaVuSans.ttf"
CHARS = [chr(c) for c in range(32, 127)] + list("éèêàâçîôûùÉÈÀ")

def nibbles(img):
    px = [(p + 8) // 17 for p in img.tobytes()]
    w, h = img.size
    out = []
    for y in range(h):
        row = px[y * w:(y + 1) * w] + [0]
        for x in range(0, w, 2):
            out.append(row[x] | (row[x + 1] << 4))
    return out

def arr(name, data):
    lines = [",".join(str(v) for v in data[i:i + 24]) for i in range(0, len(data), 24)]
    return "static const uint8_t %s[] = {\n%s};\n" % (name, ",\n".join(lines))

out = ['#include "gfx.h"\n']
for name, size, w, h, base in (("small", 11, 7, 13, 10), ("big", 17, 10, 20, 16), ("huge", 33, 20, 38, 31)):
    f = ImageFont.truetype(MONO, size)
    f.set_variation_by_name("ExtraBold")
    data = []
    for ch in CHARS:
        im = Image.new("L", (w, h), 0)
        ImageDraw.Draw(im).text((w / 2, base), ch, font=f, fill=255, anchor="ms")
        data += nibbles(im)
    out.append(arr("d_" + name, data))
    out.append("const font_t font_%s = {%d, %d, d_%s};\n" % (name, w, h, name))

for name, s in (("suit_s", 11), ("suit_b", 24)):
    f = ImageFont.truetype(SYM, int(s * 1.25))
    data = []
    for ch in "♠♥♦♣":
        im = Image.new("L", (s, s), 0)
        ImageDraw.Draw(im).text((s / 2, s / 2), ch, font=f, fill=255, anchor="mm")
        data += nibbles(im)
    out.append(arr("d_" + name, data))
    out.append("const font_t font_%s = {%d, %d, d_%s};\n" % (name, s, s, name))

sin = [round(1024 * math.sin(i * 2 * math.pi / 1024)) for i in range(1024)]
out.append("const int16_t sin_table[1024] = {\n%s};\n" % ",\n".join(
    ",".join(map(str, sin[i:i + 16])) for i in range(0, 1024, 16)))
open(os.path.join(ROOT, "src", "assets.c"), "w").write("".join(out))

# Icône 55x56 : jeton de casino
S = 8
im = Image.new("RGBA", (55 * S, 56 * S), (0, 0, 0, 0))
d = ImageDraw.Draw(im)
d.rounded_rectangle((0, 0, 55 * S - 1, 56 * S - 1), 11 * S, fill=(14, 92, 60, 255))
cx, cy = 55 * S / 2, 28 * S
def disc(r, c): d.ellipse((cx - r * S, cy - r * S, cx + r * S, cy + r * S), fill=c)
disc(23, (255, 205, 60, 255)); disc(21, (210, 30, 60, 255))
for k in range(6):
    d.pieslice((cx - 21 * S, cy - 21 * S, cx + 21 * S, cy + 21 * S), k * 60 - 10, k * 60 + 10, fill=(250, 250, 250, 255))
disc(15, (255, 205, 60, 255)); disc(13, (150, 15, 45, 255))
d.text((cx, cy), "7", font=ImageFont.truetype(SYM.replace(".ttf", "-Bold.ttf"), 21 * S), fill=(255, 225, 90, 255), anchor="mm")
os.makedirs(os.path.join(ROOT, "output"), exist_ok=True)
im.resize((55, 56), Image.LANCZOS).save(os.path.join(ROOT, "output", "icon.png"))
