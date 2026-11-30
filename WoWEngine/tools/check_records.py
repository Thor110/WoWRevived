#!/usr/bin/env python3
"""Kept records replayed as tests (update 324, docs/FINAL.md item 5): every `.rec` in a folder (by default
tests/records/) played back headless with `--replay <record> --verify`; a record whose checksums no longer agree is a
change to play, and the first tick it differs at is printed.

  check_records.py <engine> <game folder> [records folder]

Needs the game's files (the records are of battles on its maps), so it runs where they are installed, not in CI.
The game folder's WoWRevived.ini is used as it is (--verify skips the briefings itself). Exit 0 when every record
agrees, 1 when one differs, 2 when one can't be played.
"""
import os
import subprocess
import sys


def main(argv):
    if len(argv) < 3:
        print(__doc__)
        return 2
    engine, game = argv[1], argv[2]
    folder = argv[3] if len(argv) > 3 else os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "tests", "records")
    env = dict(os.environ, SDL_VIDEO_DRIVER="dummy", SDL_AUDIO_DRIVER="dummy")
    worst = 0
    names = sorted(n for n in os.listdir(folder) if n.endswith(".rec"))
    for n in names:
        p = subprocess.run([engine, game, "--replay", os.path.join(folder, n), "--verify"], env=env,
                           capture_output=True, text=True, errors="replace", timeout=3600)
        line = (p.stdout.strip().splitlines() or ["(no answer)"])[-1]
        print(f"{n}: {line.split(': ', 1)[-1]}")
        worst = max(worst, p.returncode if p.returncode in (0, 1, 2) else 2)
    print(f"{len(names)} records, {'all agree' if worst == 0 else 'not all agree'}")
    return worst


if __name__ == "__main__":
    sys.exit(main(sys.argv))
