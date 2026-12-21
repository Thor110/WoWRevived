#!/usr/bin/env python3
"""The arena (update 329, docs/ARENA.md): skirmish battles with both sides played by a computer player (the original's,
or since update 341 WoWEngine's own at a depth: tools/train_ai.py),
headless, many seeds at once across the processor's cores, each result a line, and the lines tabled.

  arena.py run <engine> <game folder> <out file> [--seeds N] [--first K] [--ticks T] [--jobs J] [--settings "..."]
  arena.py table <out file>

Each seed is `WoWEngine <game> --skirmish "v1 seed=<code> <settings>" --arena <T>`, its line appended to the out
file as it finishes. The seeds are seed_sweep.py's (the K-th to the K+N-th of one sequence), so two runs of the same
N and K play the same battles; the arena is deterministic, so they give the same lines. The game folder is only
read (the arena skips briefings itself), so the jobs share it.
"""
import concurrent.futures
import os
import re
import subprocess
import sys
from collections import defaultdict

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from seed_sweep import code, seeds  # noqa: E402


def one(engine, game, seed_code, settings, ticks, depth=(0, 0)):
    env = dict(os.environ, SDL_VIDEO_DRIVER="dummy", SDL_AUDIO_DRIVER="dummy")
    line = f"v1 seed={seed_code} {settings}"
    p = subprocess.run([engine, game, "--skirmish", line, "--arena", str(ticks), "--arena-depth", f"{depth[0]},{depth[1]}"],
                       env=env, capture_output=True, text=True, errors="replace", timeout=7200)
    # (round 651) the battle's own line: "arena last units" (a side down to three) comes after it, and was taken in its
    # place, so a battle ended that way went uncounted; it's kept on the same line, after the result
    out = [l for l in p.stdout.splitlines() if l.startswith("arena decided") or l.startswith("arena undecided")]
    last = [l for l in p.stdout.splitlines() if l.startswith("arena last units")]
    if not out:
        return f"arena failed seed={seed_code}"
    return out[-1] + ("  (" + last[-1] + ")" if last else "")


def run(engine, game, out, count, first, ticks, jobs, settings):
    codes = [code(s) for s in seeds(first, count)]
    with concurrent.futures.ThreadPoolExecutor(max_workers=jobs) as pool, open(out, "a") as f:
        for result in pool.map(lambda c: one(engine, game, c, settings, ticks), codes):
            f.write(result + "\n")
            f.flush()
            print(result)


def table(path):
    rows = [l for l in open(path).read().splitlines() if l.startswith("arena ")]
    by = defaultdict(lambda: defaultdict(int))
    total = defaultdict(int)
    for r in rows:
        stands = re.search(r"stands=(\S+)", r)
        stands = stands.group(1) if stands else "-"
        total[stands] += 1
        fields = dict(re.findall(r"(\w+)=([\w,\-]+)", r))
        for key in ("faction", "defends", "size", "base", "gen"):
            if key in fields:
                by[f"{key}={fields[key]}"][stands] += 1
    kinds = ["player-side", "computer-side", "both", "-"]
    print(f"{len(rows)} battles: " + ", ".join(f"{k} {total[k]}" for k in kinds if total[k]))
    print("(player-side / computer-side: the side still standing; both: neither wiped out within the ticks)")
    print(f"{'setting':<14}" + "".join(f"{k:>15}" for k in kinds[:3]))
    for key in sorted(by):
        print(f"{key:<14}" + "".join(f"{by[key][k]:>15}" for k in kinds[:3]))


def main(argv):
    if len(argv) >= 5 and argv[1] == "run":
        opts = {"--seeds": 12, "--first": 0, "--ticks": 6000, "--jobs": os.cpu_count() or 2, "--settings": "kind=battle"}
        rest = argv[5:]
        for i in range(0, len(rest) - 1, 2):
            if rest[i] in opts:
                opts[rest[i]] = rest[i + 1] if rest[i] == "--settings" else int(rest[i + 1])
        run(argv[2], argv[3], argv[4], opts["--seeds"], opts["--first"], opts["--ticks"], opts["--jobs"], opts["--settings"])
        return 0
    if len(argv) == 3 and argv[1] == "table":
        table(argv[2])
        return 0
    print(__doc__)
    return 2


if __name__ == "__main__":
    sys.exit(main(sys.argv))
