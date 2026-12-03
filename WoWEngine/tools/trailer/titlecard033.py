#!/usr/bin/env python3
"""The v0.3.3 videos' title cards (thumbnails, docs/TRAILER-033.md): the trailer's at 1920 x 1080 (and 1280 x 720,
YouTube's own size) and the Short's at 1080 x 1920, from the clips' own frames, in the trailer's typeface and cream.
python3 titlecard033.py   (TRAILER_DIR as for the rest; writes $TRAILER_DIR/titlecards/)"""
import os, subprocess
from PIL import Image, ImageDraw, ImageFilter, ImageEnhance
from compose import T, font, CREAM

OUT = f"{T}/titlecards"
RED = (140, 34, 22)


def frame(clip, at):
    """a 1920 x 1080 frame of a clip at a time"""
    path = f"{OUT}/_{clip}_{at}.png"
    subprocess.run(["ffmpeg", "-y", "-v", "error", "-ss", str(at), "-i", f"{T}/clips/{clip}.mp4", "-frames:v", "1", path],
                   check=True)
    return Image.open(path).convert("RGB")


def shaded(im, side):
    """the picture darkened towards the side the text sits on, so the text reads over anything"""
    w, h = im.size
    mask = Image.new("L", (w, h))
    d = ImageDraw.Draw(mask)
    for i in range(w if side in ("left", "right") else h):
        k = i / (w if side in ("left", "right") else h)
        a = int(235 * max(0.0, 1.0 - k * 1.6)) if side in ("left", "top") else int(235 * max(0.0, (k - 0.4) * 1.6))
        if side in ("left", "right"):
            d.line([(i, 0), (i, h)], fill=a)
        else:
            d.line([(0, i), (w, i)], fill=a)
    dark = Image.new("RGB", (w, h), (8, 4, 3))
    return Image.composite(dark, ImageEnhance.Contrast(im).enhance(1.08), mask)


def text(d, xy, s, size, sc=False, fill=CREAM, anchor="la", shadow=6):
    f = font(size, sc)
    x, y = xy
    for dx, dy in ((shadow, shadow), (0, shadow), (shadow, 0)):
        d.text((x + dx, y + dy), s, font=f, fill=(0, 0, 0), anchor=anchor)
    d.text((x, y), s, font=f, fill=fill, anchor=anchor)


def trailer_card(version=True):
    im = frame("arena", 33)
    im = shaded(im, "left")
    d = ImageDraw.Draw(im)
    text(d, (110, 250), "WoW Engine", 190, sc=True)
    if version:
        text(d, (118, 470), "v0.3.3", 110, fill=(230, 120, 70))
    text(d, (118, 640), "The War Of The Worlds, rebuilt", 70)
    text(d, (118, 740), "Windows · macOS · Linux", 54, fill=(215, 200, 170))
    d.rectangle([118, 830, 118 + 520, 836], fill=RED)
    return im


def short_card(version=True):
    base = frame("arena", 33)
    # the battle cut upright round the fighting, the whole frame blurred behind it for the top and bottom
    bg = base.resize((round(1080 * 1920 / 1080 * 1920 / 1080), 1920)).filter(ImageFilter.GaussianBlur(28))
    bg = bg.crop(((bg.width - 1080) // 2, 0, (bg.width - 1080) // 2 + 1080, 1920))
    bg = ImageEnhance.Brightness(bg).enhance(0.4)
    mid = base.crop((360, 0, 1440, 1080))
    bg.paste(mid, (0, 560))
    im = shaded(bg, "top")
    d = ImageDraw.Draw(im)
    text(d, (540, 210), "WoW Engine", 170, sc=True, anchor="ma")
    if version:
        text(d, (540, 410), "v0.3.3", 110, fill=(230, 120, 70), anchor="ma")
    text(d, (540, 1690), "The War Of The Worlds, rebuilt", 62, anchor="ma")
    text(d, (540, 1790), "Windows · macOS · Linux", 50, fill=(215, 200, 170), anchor="ma")
    return im


if __name__ == "__main__":
    os.makedirs(OUT, exist_ok=True)
    for name, im in (("trailer", trailer_card()), ("trailer-no-version", trailer_card(False)),
                     ("short", short_card()), ("short-no-version", short_card(False))):
        im.save(f"{OUT}/{name}.png")
        if name.startswith("trailer"):
            im.resize((1280, 720), Image.LANCZOS).save(f"{OUT}/{name}-1280x720.jpg", quality=92)
        print("wrote", f"{OUT}/{name}.png")
    for f in os.listdir(OUT):
        if f.startswith("_"):
            os.remove(os.path.join(OUT, f))
