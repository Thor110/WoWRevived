#!/usr/bin/env python3
"""Seed sweeps (docs/SKIRMISH.md "Sweeps", update 316): many skirmish seeds played headless, each battle's state
checksums kept, and two sweeps compared seed by seed, so a change to the engine shows exactly which battles it
changes and from which tick (the network game's checksums, WOWENGINE_BATTLE_CHECKSUMS).

  seed_sweep.py run <engine> <game folder> <out folder> [--seeds N] [--ticks T] [--first K] [--settings "..."]
  seed_sweep.py compare <sweep A> <sweep B>

Each seed is played with the settings line given (by default "kind=battle", everything else drawn from the seed)
for T ticks of its battle (the briefing skipped); its file in the out folder is the settings it resolved to and
the checksum lines. The game's WoWRevived.ini is kept and put back after each run. The seeds are fixed (the K-th to
the K+N-th of one sequence), so two sweeps of the same N and K play the same battles.
"""
import os
import shutil
import subprocess
import sys

DIGITS = "0123456789ABCDEFGHJKMNPQRSTVWXYZ"


def code(seed):
    """The seed's code, as core/Skirmish.cpp writes it."""
    d = "".join(DIGITS[(seed >> (5 * i)) & 31] for i in range(12, -1, -1))
    return f"{d[0:4]}-{d[4:8]}-{d[8:12]}-{d[12:]}"


def seeds(first, count):
    return [((k + 1) * 0x9E3779B97F4A7C15) & 0xFFFFFFFFFFFFFFFF for k in range(first, first + count)]


def run(engine, game, out, count=20, ticks=600, first=0, settings="kind=battle"):
    os.makedirs(out, exist_ok=True)
    ini = os.path.join(game, "WoWRevived.ini")
    kept = ini + ".sweep-kept"
    if os.path.exists(ini):
        shutil.copyfile(ini, kept)
    env = dict(os.environ, WOWENGINE_BATTLE_CHECKSUMS="1", SDL_VIDEO_DRIVER="dummy", SDL_AUDIO_DRIVER="dummy")
    try:
        for s in seeds(first, count):
            c = code(s)
            if os.path.exists(kept):
                shutil.copyfile(kept, ini)
            with open(ini, "a", encoding="latin-1") as f:
                f.write("\n[Modern]\nSkip briefings=1\n")
            line = f"v1 seed={c} {settings}"
            shot = os.path.join(out, "last.bmp")
            p = subprocess.run([engine, game, "--skirmish", line, "--ticks", str(ticks), "--screenshot", shot, "wait:5"],
                               env=env, capture_output=True, text=True, errors="replace", timeout=3600)
            log = p.stdout + p.stderr
            resolved = next((l.split("starting ", 1)[1] for l in log.splitlines() if "Skirmish: starting" in l), line)
            sums = [l.split("Battle checksum ", 1)[1] for l in log.splitlines() if "Battle checksum " in l]
            with open(os.path.join(out, c + ".txt"), "w") as f:
                f.write(resolved.strip() + "\n" + "\n".join(sums) + "\n")
            print(f"{c}: {len(sums)} checksums  ({resolved.strip()})")
    finally:
        if os.path.exists(kept):
            shutil.copyfile(kept, ini)
            os.remove(kept)
        shot = os.path.join(out, "last.bmp")
        if os.path.exists(shot):
            os.remove(shot)


def compare(a, b):
    names = sorted(n for n in os.listdir(a) if n.endswith(".txt") and os.path.exists(os.path.join(b, n)))
    same = 0
    for n in names:
        la = open(os.path.join(a, n)).read().splitlines()
        lb = open(os.path.join(b, n)).read().splitlines()
        if la[0] != lb[0]:
            print(f"{n[:-4]}: the settings resolved differently\n  {la[0]}\n  {lb[0]}")
            continue
        first = next((x for x, y in zip(la[1:], lb[1:]) if x != y), None)
        if first is None and len(la) == len(lb):
            same += 1
        else:
            tick = first.split()[0] if first else "the end (one sweep ran longer)"
            print(f"{n[:-4]}: differs from tick {tick}")
    print(f"{same} of {len(names)} seeds alike")
    return 0 if same == len(names) else 1


def main(argv):
    if len(argv) >= 5 and argv[1] == "run":
        opts = {"--seeds": 20, "--ticks": 600, "--first": 0, "--settings": "kind=battle"}
        rest = argv[5:]
        for i in range(0, len(rest) - 1, 2):
            if rest[i] in opts:
                opts[rest[i]] = rest[i + 1] if rest[i] == "--settings" else int(rest[i + 1])
        run(argv[2], argv[3], argv[4], opts["--seeds"], opts["--ticks"], opts["--first"], opts["--settings"])
        return 0
    if len(argv) == 4 and argv[1] == "compare":
        return compare(argv[2], argv[3])
    print(__doc__)
    return 2


if __name__ == "__main__":
    sys.exit(main(sys.argv))
