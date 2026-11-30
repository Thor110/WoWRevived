#!/usr/bin/env python3
"""Limits played and timed (update 344, MODES.md's lock-down list 4): one skirmish's battle in the arena (both sides
the computer's, headless) at each count of units to an object, 1 up to 256, each timed, so the slow ones are known.

  check_limits.py <engine> <game folder> [--ticks T] [--per 1,6,12,...] [--seed CODE] [--limit SECONDS]

For each count: the units on the field at the end, the seconds the run took (start-up included) and the updates a
second it managed (30 is the game's own speed: under it the battle runs slower than real time). A run that passes
--limit seconds (default 600) is stopped and reported as such. One run at a time, so the timings aren't shared.
Exit 0 when every run finished, 1 when one was stopped or failed.
"""
import re
import subprocess
import sys
import time
import os


def main(argv):
    if len(argv) < 3:
        print(__doc__)
        return 2
    engine, game = argv[1], argv[2]
    opt = lambda name, default: argv[argv.index(name) + 1] if name in argv else default
    ticks = int(opt("--ticks", "150"))
    counts = [int(x) for x in opt("--per", "1,6,12,24,32,64,128,256").split(",")]
    seed = opt("--seed", "4F2A-91C3-0000-2")
    limit = float(opt("--limit", "600"))
    env = dict(os.environ, SDL_VIDEO_DRIVER="dummy", SDL_AUDIO_DRIVER="dummy")
    print(f"{'per':>4} {'units':>12} {'seconds':>8} {'updates/s':>10}  ({ticks} ticks, seed {seed})")
    worst = 0
    for per in counts:
        line = f"v1 seed={seed} kind=battle per={per}"
        start = time.monotonic()
        try:
            p = subprocess.run([engine, game, "--skirmish", line, "--arena", str(ticks)], env=env, capture_output=True,
                               text=True, errors="replace", timeout=limit)
            took = time.monotonic() - start
            m = re.search(r"arena \w+ tick=(\d+) .* units=(\d+),(\d+)", p.stdout + p.stderr)
            if not m:
                print(f"{per:>4} {'(no result)':>12} {took:8.1f}")
                worst = 1
                continue
            done = int(m.group(1))
            print(f"{per:>4} {m.group(2) + ',' + m.group(3):>12} {took:8.1f} {done / took:10.1f}")
        except subprocess.TimeoutExpired:
            print(f"{per:>4} {'(stopped)':>12} {limit:8.0f} {'< ' + format(ticks / limit, '.2f'):>10}")
            worst = 1
    return worst


if __name__ == "__main__":
    sys.exit(main(sys.argv))
