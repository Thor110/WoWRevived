#!/usr/bin/env python3
"""Music in every mode, checked headless (update 329, docs/FINAL.md M2): each mode played for a while with the game's
own files, and the log's music read back: the right map's tracks start, and nothing stops them under the player.

  check_music.py <engine> <game folder>

The game folder's WoWRevived.ini is kept and put back; each case adds what it needs ([Modern] "Skip briefings").
The modes a script can reach without the menus: a skirmish's battle with its briefing and without, the battle's
menu and back (a resume), and a replay. (A campaign's battle, a civil war's, a custom campaign's, a random
campaign's war map (its slot and name menus) and a network match's need the menus or a second engine: the owner's
check in play, TESTING.md "Music".)
Exit 0 when every case is right.
"""
import os
import re
import shutil
import subprocess
import sys

SEED = "4F2A-91C3-0000-2"
BATTLE = f"v1 seed={SEED} kind=battle"
# (name, settings line or None, extra args, keys, ini lines, what must be heard, what must not)
CASES = [
    ("skirmish, briefing shown", BATTLE, [], "wait:300,enter,wait:30,enter,wait:900", [],
     [r"Playing track [45] "], [r"Playing track [23] "]),
    ("skirmish, briefings skipped", BATTLE, [], "wait:900", ["Skip briefings=1"],
     [r"Playing track [45] "], [r"Playing track [23] "]),
    ("the battle's menu and back", BATTLE, [], "wait:300,escape,wait:30,escape,wait:300", ["Skip briefings=1"],
     [r"Playing track [45] ", r"Music: track [45] plays on"], [r"Playing track [23] "]),
    ("a replay (tests/records)", None, ["--replay", os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "tests",
     "records", "4F2A-91C3-0000-2-auto-resolve.rec")], "wait:300,enter,wait:30,enter,wait:600", [],
     [r"Playing track [45] "], [r"Playing track [23] .*\n(?:.*\n)*?.*Battle map:"]),
]


def run(engine, game, line, extra, keys, ini_lines):
    ini = os.path.join(game, "WoWRevived.ini")
    kept = ini + ".music-kept"
    if os.path.exists(ini):
        shutil.copyfile(ini, kept)
    try:
        if ini_lines:
            with open(ini, "a", encoding="latin-1") as f:
                f.write("\n[Modern]\n" + "\n".join(ini_lines) + "\n")
        env = dict(os.environ, SDL_VIDEO_DRIVER="dummy", SDL_AUDIO_DRIVER="dummy")
        shot = os.path.join(game, "check_music.bmp")
        args = [engine, game] + (["--skirmish", line] if line else []) + extra + ["--screenshot", shot, keys]
        p = subprocess.run(args, env=env, capture_output=True, text=True, errors="replace", timeout=1800)
        if os.path.exists(shot):
            os.remove(shot)
        return p.stdout + p.stderr
    finally:
        if os.path.exists(kept):
            shutil.copyfile(kept, ini)
            os.remove(kept)
        elif os.path.exists(ini):
            os.remove(ini)      # (update 341: there was none before the run, so none after)


def main(argv):
    if len(argv) < 3:
        print(__doc__)
        return 2
    engine, game = argv[1], argv[2]
    bad = 0
    for name, line, extra, keys, ini_lines, want, never in CASES:
        log = run(engine, game, line, extra, keys, ini_lines)
        missing = [w for w in want if not re.search(w, log)]
        wrong = [n for n in never if re.search(n, log)]
        tracks = re.findall(r"Playing track (\d+)", log)
        ok = not missing and not wrong
        bad += 0 if ok else 1
        print(f"{'ok  ' if ok else 'FAIL'} {name}: tracks {', '.join(tracks) or 'none'}"
              + (f"; missing {missing}" if missing else "") + (f"; unwanted {wrong}" if wrong else ""))
    print(f"{len(CASES) - bad} of {len(CASES)} music cases right")
    return 0 if bad == 0 else 1


if __name__ == "__main__":
    sys.exit(main(sys.argv))
