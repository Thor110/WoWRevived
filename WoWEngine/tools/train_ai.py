#!/usr/bin/env python3
"""Training WoWEngine's own AI in the arena (update 341, docs/ARENA.md "WoWEngine's own AI").

  train_ai.py <engine> <game folder> <out file> [--depths 2,5,8] [--seeds N] [--first K] [--ticks T] [--jobs J]

Each depth plays the original's AI (depth 0) on the same seeds twice, once on each side (the settings' faction fixed
both ways), so neither side's luck decides it. A battle counts for the depth when its side is the one left standing,
against it when the original's is, and neither when both still stand at the end. The lines go to the out file (as
arena.py's, with the depths), and the table says how each depth did: the depth to keep is the one that wins most;
its number goes to [Modern] "Computer player depth". The engine's own, needing nothing else: the "training" here is a
measured search over the AI's settings, made again exactly from its seeds; a learned model is a later step (PLAN I31).
"""
import concurrent.futures
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from arena import one  # noqa: E402
from seed_sweep import code, seeds  # noqa: E402


def main(argv):
    if len(argv) < 4:
        print(__doc__)
        return 2
    engine, game, out = argv[1], argv[2], argv[3]
    opts = {"--depths": "2,5,8", "--seeds": "4", "--first": "0", "--ticks": "4500", "--jobs": str(os.cpu_count() or 2)}
    rest = argv[4:]
    for i in range(0, len(rest) - 1, 2):
        if rest[i] in opts:
            opts[rest[i]] = rest[i + 1]
    depths = [int(d) for d in opts["--depths"].split(",")]
    codes = [code(s) for s in seeds(int(opts["--first"]), int(opts["--seeds"]))]
    jobs = []
    for d in depths:
        for c in codes:
            for modern_side in (0, 1):
                depth = (d, 0) if modern_side == 0 else (0, d)
                jobs.append((d, c, modern_side, depth))
    results = {d: {"won": 0, "lost": 0, "open": 0} for d in depths}
    with concurrent.futures.ThreadPoolExecutor(max_workers=int(opts["--jobs"])) as pool, open(out, "a") as f:
        futures = {pool.submit(one, engine, game, c, "kind=battle", int(opts["--ticks"]), depth): (d, c, side, depth)
                   for d, c, side, depth in jobs}
        for fut in concurrent.futures.as_completed(futures):
            d, c, side, depth = futures[fut]
            line = fut.result()
            f.write(f"depth={depth[0]},{depth[1]} {line}\n")
            f.flush()
            m = re.search(r"stands=(\S+)", line)
            stands = m.group(1) if m else "-"
            mine = "player-side" if side == 0 else "computer-side"
            theirs = "computer-side" if side == 0 else "player-side"
            key = "won" if stands == mine else "lost" if stands == theirs else "open"
            results[d][key] += 1
            print(f"depth {d} on side {side}, seed {c}: {key} ({stands})", flush=True)
    print("\ndepth  won  lost  open   (against the original's AI, each seed on both sides)")
    for d in depths:
        r = results[d]
        print(f"{d:>5} {r['won']:>4} {r['lost']:>5} {r['open']:>5}")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
