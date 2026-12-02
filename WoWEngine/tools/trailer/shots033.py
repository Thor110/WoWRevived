#!/usr/bin/env python3
"""The v0.3.3 trailer's engine shots (docs/TRAILER-033.md). Usage: shots033.py name [name...] (or 'all').
Each runs cap.sh with the same environment as shots.py (WOW_GAME, WOW_ENGINE, TRAILER_DIR). The menus are filmed
at 640 x 480 and scaled up with whole pixels (cap.sh), so their text reads at 1080p; the war maps, battles and the
editors at 1920 x 1080."""
import os, subprocess, sys



def glide(x0, y0, x1, y1, n):
    """the mouse moved from one point to another over n updates, eased (as shots.py's)"""
    out = []
    for i in range(1, n + 1):
        t = i / n
        t = t * t * (3 - 2 * t)
        out += [f"move:{round(x0 + (x1 - x0) * t)}:{round(y0 + (y1 - y0) * t)}", "wait:1"]
    return out


def path(points, n):
    out = []
    for (a, b), (c, d) in zip(points, points[1:]):
        out += glide(a, b, c, d, n)
    return out


def s(*parts):
    flat = []
    for p in parts:
        flat += p if isinstance(p, list) else [p]
    return ",".join(flat)


HD, SD = "1920x1080", "640x480"
# as shots.py: the London battle from a new Human campaign; a new Martian campaign's first pod, Enter for Attack
LONDON = ["wait:10", "click:300:250", "wait:5", "rdown:300:250", "wait:20", "click:300:292"]
POD = ["wait:30", "8", "wait:450", "enter", "wait:200", "click:320:240"]

# a random campaign or Multiverse earth started past its prompts: the slot, Proceed over the one there, Start
# campaign; then the clock at speed 9 and the messages answered as they come (ARENA.md, round 440)
START = ["wait:60", "enter", "wait:30", "up", "enter", "wait:30", "down", "enter", "wait:60", "9"]
SEED = "4F2A-91C3-0000-2"


def languages():
    """the Modern Gameplay menu (all of it WoW Engine's own words) in each of the five languages"""
    out = {}
    for lang in ("English", "French", "German", "Italian", "Spanish"):
        out[f"lang-{lang.lower()}"] = (SD, f"[WoW Engine]\\nLanguage={lang}", "--open 0x9004",
                                       s("wait:20", glide(320, 460, 320, 300, 25), "wait:45"))
    return out


SHOTS = {
    # the first start: the original game only, then everything turned on with one button
    "first-start": (SD, "[Modern]\\nModern options=0", "--open 0x90",
                    s("wait:20", path([(320, 420), (320, 200), (320, 300)], 40), "wait:30")),
    "modern-on": (SD, "[Modern]\\nModern options=1", "--open 0x90",
                  s("wait:20", path([(320, 420), (320, 200), (320, 300)], 40), "wait:30")),
    # Modern Gameplay: the pods' rows stepped (round 437)
    "gameplay": (SD, "", "--open 0x9004",
                 s("wait:20", glide(320, 460, 320, 362, 30), "wait:15", "click:320:362", "wait:25", "click:320:362",
                   "wait:25", glide(320, 362, 320, 394, 15), "click:320:394", "wait:25", "click:320:394", "wait:40")),
    "presets": (SD, "", "--open 0x9052", s("wait:20", path([(320, 440), (320, 150), (320, 260)], 40), "wait:30")),
    "colours": (SD, "", "--open 0x9030", s("wait:20", path([(320, 440), (320, 120), (320, 300)], 50), "wait:40")),
    # the state space viewer, its five charts in turn (round 402-403)
    "statespace": (SD, "", "--open 0x9073", s("wait:45", ["g", "wait:60"] * 5)),
    "skirmish": (SD, "", "--open 0x9020", s("wait:20", path([(320, 440), (320, 100), (320, 330)], 50), "wait:30")),
    # the computer against itself: the original's land, then the same battle on land made from the seed
    "arena": (HD, "", f"--skirmish \"seed=3RVQ-KEBZ-99Y1-A kind=battle faction=0 defends=1 sector=24 hour=13\" --arena 1500", "wait:1500"),
    "arena-made": (HD, "", f"--skirmish \"seed=3RVQ-KEBZ-99Y1-A kind=battle faction=0 defends=1 sector=24 hour=13 lands=1\" --arena 1500", "wait:1500"),
    # Multiverse: a made earth of 12 sectors, played; the British Isles made again (round 441)
    "multiverse": (HD, "", f"--skirmish \"seed={SEED} kind=multiverse sectors=12 faction=0\"",
                   s(START, "wait:90", "enter", "9", "wait:60", "enter", "9",
                     path([(960, 540), (500, 400), (1400, 700), (960, 540)], 60), "wait:60")),
    "isles-made": (HD, "", f"--skirmish \"seed={SEED} kind=multiverse sectors=30 shape=original faction=0\"",
                   s(START, "wait:90", "enter", "9", "wait:60", "enter", "9",
                     path([(960, 540), (600, 300), (1300, 800)], 70), "wait:60")),
    # the earth editor: seeds stepped, each a new earth
    # (at 640 x 480, scaled up: at 1920 x 1080 the editor is drawn its own size in the middle; an earth takes about
    # a second and a half to make, so each is held long enough to be seen)
    "earth-editor": (SD, "", "--earth-editor", s("wait:70", ["right", "wait:80"] * 7, "wait:30")),
    "save-editor": (SD, "", "--save-editor", s("wait:30", path([(320, 440), (320, 150), (320, 300)], 40), "wait:30")),
    # walk about: F8 in a battle (round 326)
    "walkabout": (HD, "[Modern]\\nWalk about=1", "--human --open 0x8A",
                  s(LONDON, "wait:120", "f8", "wait:150", "escape", "wait:30")),
    # a pod landing on the Martian war map, and its battle
    "pod": (HD, "", "--martian --open 0x8A", s(POD, "wait:500")),
    "credits": (HD, "", "--open 0x80CA", "wait:600"),
}
SHOTS.update(languages())

if __name__ == "__main__":
    names = sys.argv[1:]
    if names == ["all"]:
        names = list(SHOTS)
    cap = os.path.join(os.path.dirname(os.path.abspath(__file__)), "cap.sh")
    for n in names:
        size, extra, args, script = SHOTS[n]
        subprocess.run(["bash", cap, n, size, extra, args, script])   # (bash: the flag that makes it a program can be lost on upload)
