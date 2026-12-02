#!/usr/bin/env python3
"""The state space charted and written out (round 397, the owner: "plot out the state space small original engine and
large new engine possibilities as if it were a chart ... note the theoretical potential number").

Reads the exact factors of each dimension from `wowdump --statespace-factors` (core/StateSpace.h) and writes, in the
folder given (docs/statespace by default):

  chart.svg      a radar chart: one spoke a dimension, the distance out along it the number of digits in that
                 dimension's count (on a log scale, so 10 values and 10^218,189 both show), the original game's shape
                 inside WoW Engine's
  bars.svg       (round 401) the series' second: each dimension's two counts as a pair of bars, by subject
  original.txt   the number of possible earths and maps within the original's limits, every digit
  engine.txt     the same within WoW Engine's

Usage: statespace_chart.py [wowdump] [folder]   (no Python packages needed)
"""
import math
import os
import subprocess
import sys

sys.set_int_max_str_digits(0)


def read_rows(wowdump):
    out = subprocess.run([wowdump, "--statespace-factors"], check=True, capture_output=True, text=True).stdout
    rows = []
    for line in out.splitlines():
        name, original, engine, note = (line.split("\t") + [""] * 4)[:4]
        rows.append((name, original, engine, note))
    return rows


def factors(text):
    """'2^64*3^2' -> [(2, 64), (3, 2)]; '1' -> []"""
    if text == "1":
        return []
    return [tuple(int(v) for v in part.split("^")) for part in text.split("*")]


def exact(fs):
    n = 1
    for base, power in fs:
        n *= base ** power
    return n


def log10(fs):
    return sum(power * math.log10(base) for base, power in fs)


def grouped(n):
    return f"{n:,}"


def write_number(path, title, n, rows, column):
    digits = str(n)
    with open(path, "w", newline="\n") as f:
        f.write(f"{title}\n")
        f.write(f"{len(digits):,} digits, about 10^{len(digits) - 1:,}\n")
        f.write("Made by WoWEngine/tools/statespace_chart.py from core/StateSpace.h; the product of:\n")
        for row in rows:
            f.write(f"  {row[0]}: {row[column]}\n")
        f.write("\n")
        for i in range(0, len(digits), 100):
            f.write(digits[i:i + 100] + "\n")
    return len(digits)


def chart(path, rows, total_o, total_e):
    W, H = 960, 760
    cx, cy, R = 480, 360, 250
    n = len(rows)
    exps_o = [log10(factors(r[1])) for r in rows]
    exps_e = [log10(factors(r[2])) for r in rows]
    top = math.log10(1 + max(exps_e))

    def radius(e):
        return R * math.log10(1 + e) / top

    def point(i, r):
        a = -math.pi / 2 + 2 * math.pi * i / n
        return cx + r * math.cos(a), cy + r * math.sin(a)

    short = ["Earth's seed", "Sectors", "Earth's size", "Land, islands, rough, pull", "Fractal over it",
             "Hand edits, every sector", "Battle maps from a seed", "A battle map by hand", "A group's size",
             "A skirmish's settings"]
    out = []
    out.append(f'<svg xmlns="http://www.w3.org/2000/svg" width="{W}" height="{H}" viewBox="0 0 {W} {H}" '
               'font-family="Georgia, \'Times New Roman\', serif">')
    out.append(f'<rect width="{W}" height="{H}" fill="#14100c"/>')
    out.append('<text x="480" y="38" fill="#e8d8b8" font-size="24" text-anchor="middle">The state space: '
               'the original game inside WoW Engine</text>')
    # the rings: 10^1, 10^10, 10^100 ... (the distance out is the digits' count, on a log scale)
    ring = 1
    while ring <= max(exps_e) * 1.0001:
        r = radius(ring)
        out.append(f'<circle cx="{cx}" cy="{cy}" r="{r:.1f}" fill="none" stroke="#3a3128" stroke-width="1"/>')
        out.append(f'<text x="{cx + 4}" y="{cy - r - 3:.1f}" fill="#7d6f5c" font-size="11">10^{ring:,}</text>')
        ring *= 10
    for i in range(n):
        x, y = point(i, R)
        out.append(f'<line x1="{cx}" y1="{cy}" x2="{x:.1f}" y2="{y:.1f}" stroke="#3a3128" stroke-width="1"/>')
        lx, ly = point(i, R + 22)
        anchor = "middle" if abs(lx - cx) < 30 else ("start" if lx > cx else "end")
        out.append(f'<text x="{lx:.1f}" y="{ly + 4:.1f}" fill="#d0c0a0" font-size="13" text-anchor="{anchor}">{short[i] if i < len(short) else rows[i][0]}</text>')
    for exps, fill, stroke in ((exps_e, "#2f6f9f", "#7fc4ff"), (exps_o, "#9f4f1f", "#ffa060")):
        pts = " ".join(f"{x:.1f},{y:.1f}" for x, y in (point(i, radius(e)) for i, e in enumerate(exps)))
        out.append(f'<polygon points="{pts}" fill="{fill}" fill-opacity="0.45" stroke="{stroke}" stroke-width="2"/>')
        for i, e in enumerate(exps):
            x, y = point(i, radius(e))
            out.append(f'<circle cx="{x:.1f}" cy="{y:.1f}" r="3" fill="{stroke}"/>')
    out.append(f'<rect x="40" y="650" width="16" height="16" fill="#9f4f1f" stroke="#ffa060"/>'
               f'<text x="64" y="663" fill="#ffa060" font-size="16">The original game: about 10^{total_o:,} earths and maps</text>')
    out.append(f'<rect x="40" y="678" width="16" height="16" fill="#2f6f9f" stroke="#7fc4ff"/>'
               f'<text x="64" y="691" fill="#7fc4ff" font-size="16">WoW Engine: about 10^{total_e:,}</text>')
    out.append('<text x="40" y="726" fill="#8a7c66" font-size="12">Each spoke a dimension; the distance out, the '
               'number of digits in its count (log scale). Every digit: docs/statespace/original.txt and engine.txt.</text>')
    out.append("</svg>")
    with open(path, "w", newline="\n") as f:
        f.write("\n".join(out) + "\n")


def bars(path, rows):
    """(round 401) the series' second chart: each dimension a pair of bars, the original's over WoW Engine's, their
    length the digits in the count (log scale), grouped by subject (Earth, Battle maps, Saves, Skirmish)"""
    W = 960
    groups = []
    for r in rows:
        subject = r[0].split(":")[0]
        if not groups or groups[-1][0] != subject:
            groups.append((subject, []))
        groups[-1][1].append(r)
    top = math.log10(1 + max(log10(factors(r[2])) for r in rows))
    y, out = 70, []
    left, room = 330, 560

    def length(e):
        return room * math.log10(1 + e) / top

    for subject, members in groups:
        out.append(f'<text x="24" y="{y + 14}" fill="#e8d8b8" font-size="16">{subject}</text>')
        y += 24
        for r in members:
            name = r[0].split(":", 1)[1].strip() if ":" in r[0] else r[0]
            o, e = log10(factors(r[1])), log10(factors(r[2]))
            out.append(f'<text x="{left - 10}" y="{y + 15}" fill="#d0c0a0" font-size="13" text-anchor="end">{name}</text>')
            for k, (v, fill, stroke) in enumerate(((o, "#9f4f1f", "#ffa060"), (e, "#2f6f9f", "#7fc4ff"))):
                w = max(2.0, length(v))
                out.append(f'<rect x="{left}" y="{y + k * 11}" width="{w:.1f}" height="9" fill="{fill}" stroke="{stroke}"/>')
                label = "1" if v <= 0 else f"10^{round(v):,}"
                out.append(f'<text x="{left + w + 6:.1f}" y="{y + k * 11 + 8}" fill="{stroke}" font-size="10">{label}</text>')
            y += 30
        y += 8
    H = y + 50
    head = [f'<svg xmlns="http://www.w3.org/2000/svg" width="{W}" height="{H}" viewBox="0 0 {W} {H}" '
            'font-family="Georgia, \'Times New Roman\', serif">',
            f'<rect width="{W}" height="{H}" fill="#14100c"/>',
            '<text x="480" y="38" fill="#e8d8b8" font-size="24" text-anchor="middle">The state space, dimension by dimension</text>']
    foot = [f'<text x="24" y="{H - 20}" fill="#8a7c66" font-size="12">Orange the original game, blue WoW Engine; each bar the '
            'number of digits in its count, on a log scale.</text>', "</svg>"]
    with open(path, "w", newline="\n") as f:
        f.write("\n".join(head + out + foot) + "\n")


def main():
    wowdump = sys.argv[1] if len(sys.argv) > 1 else "wowdump"
    folder = sys.argv[2] if len(sys.argv) > 2 else os.path.join(os.path.dirname(__file__), "..", "docs", "statespace")
    os.makedirs(folder, exist_ok=True)
    rows = read_rows(wowdump)
    total_o = exact([f for r in rows for f in factors(r[1])])
    total_e = exact([f for r in rows for f in factors(r[2])])
    do = write_number(os.path.join(folder, "original.txt"),
                      "The possible earths and maps within the original game's limits (WoW Engine's state space)", total_o, rows, 1)
    de = write_number(os.path.join(folder, "engine.txt"),
                      "The possible earths and maps within WoW Engine's limits (WoW Engine's state space)", total_e, rows, 2)
    chart(os.path.join(folder, "chart.svg"), rows, do - 1, de - 1)
    bars(os.path.join(folder, "bars.svg"), rows)
    print(f"original: {do:,} digits; WoW Engine: {de:,} digits; written to {os.path.normpath(folder)}")


if __name__ == "__main__":
    main()
