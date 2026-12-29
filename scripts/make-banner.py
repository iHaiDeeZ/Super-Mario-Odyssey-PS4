#!/usr/bin/env python3
"""The README's banner (docs/images/banner.png, 1600x480): a globe with a journey around it, over a city at night.

Original art, drawn here: no game artwork or logo. The lettering is Lato (SIL OFL), from the repository.

    python3 scripts/make-banner.py
"""
import math
import random
from pathlib import Path

from PIL import Image, ImageDraw, ImageFilter, ImageFont

ROOT = Path(__file__).resolve().parent.parent
FONTS = ROOT / "runtime/gfx/fonts"
W, H = 1600, 480
K = 2                       # drawn larger, then scaled down for smooth edges
CX, CY, R = 372, 226, 150   # the globe
RED, GOLD, BLUE = (0xFF, 0x54, 0x48), (0xFF, 0xC9, 0x5C), (0x5B, 0xA9, 0xFF)
TEXT, MUTED = (0xF4, 0xF1, 0xEA), (0xB4, 0xB9, 0xD2)
TILT, TURN = math.radians(-20), math.radians(24)


def clear(scale=K):
    return Image.new("RGBA", (W * scale, H * scale), (0, 0, 0, 0))


def smooth(layer, glow=0):
    layer = layer.resize((W, H), Image.LANCZOS)
    return Image.alpha_composite(layer.filter(ImageFilter.GaussianBlur(glow)), layer) if glow else layer


def sky():
    img = Image.new("RGBA", (W, H))
    d = ImageDraw.Draw(img)
    for y in range(H):
        t = y / H
        d.line(((0, y), (W, y)), fill=tuple(round(a + (b - a) * t) for a, b in zip((0x0B, 0x0D, 0x26), (0x3A, 0x1D, 0x44))) + (255,))
    warm = clear(1)
    d = ImageDraw.Draw(warm)
    d.ellipse((-200, 330, 1000, 720), fill=(0xC8, 0x4A, 0x3A, 150))
    d.ellipse((900, 380, 1800, 700), fill=(0xD8, 0x86, 0x38, 105))
    img = Image.alpha_composite(img, warm.filter(ImageFilter.GaussianBlur(110)))
    stars, rnd = clear(), random.Random(12)
    d = ImageDraw.Draw(stars)
    for _ in range(170):
        x, y, r = rnd.uniform(0, W), rnd.uniform(0, H * 0.72), rnd.choice((0.7, 0.9, 1.2, 1.7))
        d.ellipse(((x - r) * K, (y - r) * K, (x + r) * K, (y + r) * K), fill=(255, 250, 235, rnd.randrange(70, 220)))
    return Image.alpha_composite(img, smooth(stars))


def city():
    """Two rows of buildings along the lower edge, some windows lit"""
    layer, rnd = clear(), random.Random(41)
    d = ImageDraw.Draw(layer)
    for colour, low, high, light in (((0x2C, 0x1B, 0x40), 60, 150, 0.10), ((0x14, 0x10, 0x26), 26, 96, 0.20)):
        x = -10
        while x < W:
            wide, tall = rnd.randrange(34, 78), rnd.randrange(low, high)
            top = H - tall
            d.rectangle((x * K, top * K, (x + wide) * K, H * K), fill=colour + (255,))
            if rnd.random() < 0.3:              # a mast or a step on the roof
                mid = x + wide / 2
                d.rectangle(((mid - 9) * K, (top - 12) * K, (mid + 9) * K, top * K), fill=colour + (255,))
                d.line((mid * K, (top - 34) * K, mid * K, top * K), fill=colour + (255,), width=2 * K)
            for wy in range(top + 9, H - 4, 12):
                for wx in range(x + 7, x + wide - 8, 11):
                    if rnd.random() < light:
                        d.rectangle((wx * K, wy * K, (wx + 4) * K, (wy + 5) * K), fill=GOLD + (rnd.randrange(120, 230),))
            x += wide + rnd.choice((0, 0, 3, 8))
    return smooth(layer)


def place(lat, lon, r=R):
    """(x, y, depth) of a point of the globe; depth > 0 faces us"""
    lat, lon = math.radians(lat), math.radians(lon) + TURN
    x, y, z = math.cos(lat) * math.sin(lon), math.sin(lat), math.cos(lat) * math.cos(lon)
    x, y = x * math.cos(TILT) - y * math.sin(TILT), x * math.sin(TILT) + y * math.cos(TILT)
    return CX + r * x, CY - r * y, z


def globe():
    layer = clear()
    d = ImageDraw.Draw(layer)
    for i in range(R * K, 0, -1):               # a ball lit from the upper left
        t = i / (R * K)
        shade = tuple(round(a + (b - a) * (1 - t) ** 0.8) for a, b in zip((0x12, 0x2C, 0x66), (0x4F, 0x9C, 0xEE)))
        ox, oy = (1 - t) * -46 * K, (1 - t) * -50 * K
        d.ellipse((CX * K + ox - i, CY * K + oy - i, CX * K + ox + i, CY * K + oy + i), fill=shade + (255,))

    def line(points, colour, width):
        run = []
        for x, y, z in points + [(0, 0, -1)]:
            if z > 0:
                run.append((x * K, y * K))
            else:
                if len(run) > 1:
                    d.line(run, fill=colour, width=round(width * K), joint="curve")
                run = []
    for lat in range(-60, 61, 30):
        line([place(lat, lon) for lon in range(-180, 181, 4)], (255, 255, 255, 62), 1.6)
    for lon in range(0, 360, 30):
        line([place(lat, lon) for lat in range(-88, 89, 4)], (255, 255, 255, 62), 1.6)
    d.ellipse(((CX - R) * K, (CY - R) * K, (CX + R) * K, (CY + R) * K), outline=(0xBF, 0xDF, 0xFF, 150), width=2 * K)
    layer = smooth(layer)
    halo = Image.new("RGBA", (W, H), BLUE + (0,))
    halo.putalpha(layer.getchannel("A").filter(ImageFilter.GaussianBlur(34)).point(lambda a: round(a * 0.6)))
    return Image.alpha_composite(halo, layer)


STOPS = ((-34, -92), (12, -62), (38, -28), (4, 4), (-24, 30), (30, 48))


def journey():
    """A dashed way over the globe from stop to stop, and on to the moon"""
    layer = clear()
    d = ImageDraw.Draw(layer)
    way = []
    for (a, b), (c, e) in zip(STOPS, STOPS[1:]):
        for i in range(40):
            t = i / 40
            way.append(place(a + (c - a) * t, b + (e - b) * t, R * (1 + 0.13 * math.sin(math.pi * t)))[:2])
    x, y, _ = place(*STOPS[-1])
    for i in range(61):                         # an arc through the sky
        t = i / 60
        way.append(((1 - t) ** 2 * x + 2 * t * (1 - t) * 566 + t * t * 648, (1 - t) ** 2 * y + 2 * t * (1 - t) * 44 + t * t * 92))
    gone = 0
    for (ax, ay), (bx, by) in zip(way, way[1:]):
        step = math.hypot(bx - ax, by - ay)
        if gone % 17 < 10:
            d.line((ax * K, ay * K, bx * K, by * K), fill=GOLD + (255,), width=round(3.6 * K))
        gone += step
    for i, (lat, lon) in enumerate(STOPS):
        px, py, z = place(lat, lon)
        if z > 0:                               # a pin
            d.polygon([((px - 9) * K, (py - 21) * K), ((px + 9) * K, (py - 21) * K), (px * K, py * K)], fill=RED + (255,))
            d.ellipse(((px - 11) * K, (py - 36) * K, (px + 11) * K, (py - 14) * K), fill=RED + (255,))
            d.ellipse(((px - 4.4) * K, (py - 29.4) * K, (px + 4.4) * K, (py - 20.6) * K), fill=(255, 255, 255, 255))
    return smooth(layer, 5)


def moon():
    layer, cut = Image.new("L", (W * K, H * K), 0), (690, 96, 44)
    d = ImageDraw.Draw(layer)
    x, y, r = cut
    d.ellipse(((x - r) * K, (y - r) * K, (x + r) * K, (y + r) * K), fill=255)
    d.ellipse(((x - r + 26) * K, (y - r - 12) * K, (x + r + 22) * K, (y + r - 16) * K), fill=0)
    mask = layer.resize((W, H), Image.LANCZOS)
    img = Image.new("RGBA", (W, H), (0xFF, 0xE9, 0xB4, 0))
    img.putalpha(mask.filter(ImageFilter.GaussianBlur(14)))
    body = Image.new("RGBA", (W, H), (0xFF, 0xF0, 0xC8, 0))
    body.putalpha(mask)
    return Image.alpha_composite(img, body)


def gradient_text(img, right, y, text, font, a, b):
    box = ImageDraw.Draw(img).textbbox((0, 0), text, font=font)
    width = box[2] - box[0]
    x = right - width
    mask = Image.new("L", (W, H), 0)
    ImageDraw.Draw(mask).text((x - box[0], y - box[1]), text, font=font, fill=255)
    fill = Image.new("RGBA", (W, H))
    d = ImageDraw.Draw(fill)
    for i in range(width + 1):
        t = i / max(width, 1)
        d.line(((x + i, 0), (x + i, H)), fill=tuple(round(a[c] + (b[c] - a[c]) * t) for c in range(3)) + (255,))
    fill.putalpha(mask)
    shadow = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    shadow.putalpha(mask.filter(ImageFilter.GaussianBlur(9)).point(lambda v: round(v * 0.7)))
    img.alpha_composite(shadow)
    img.alpha_composite(fill)


def right_text(img, right, y, text, font, fill):
    d = ImageDraw.Draw(img)
    d.text((right - d.textlength(text, font=font), y), text, font=font, fill=fill)


def main():
    img = sky()
    for layer in (city(), globe(), journey(), moon()):
        img.alpha_composite(layer)
    black, regular = str(FONTS / "Lato-Black.ttf"), str(FONTS / "Lato-Regular.ttf")
    gradient_text(img, 1520, 122, "Super Mario Odyssey", ImageFont.truetype(black, 78), (0xFF, 0x7A, 0x5C), GOLD)
    right_text(img, 1520, 212, "RECOMPILED FOR THE PS4", ImageFont.truetype(regular, 38), TEXT)
    right_text(img, 1520, 264, "Unofficial fan port. Bring your own game.", ImageFont.truetype(regular, 28), MUTED)
    out = ROOT / "docs/images"
    out.mkdir(parents=True, exist_ok=True)
    img.convert("RGB").save(out / "banner.png", optimize=True)
    print("wrote docs/images/banner.png")


if __name__ == "__main__":
    main()
