#!/usr/bin/env python3
"""The configuration tests (update 341, docs/FINAL.md "Now, in order" A1, MODES.md's lock-down list 2): the engine
played headless in many configurations, each case checked from its log, so a crossover of options can't go wrong
unseen. The engine's possibility space, the base framework's every switch and range (docs/STATESPACE.md "The
possibility space"), walked a corner at a time.

  check_config.py <engine> <game folder> [--jobs n] [--only word] [--list]

Each case runs in a folder of its own (the game folder's files linked, its WoWRevived.ini copied with the case's
settings, an empty SaveGame), so cases run side by side and the game folder is never changed. The groups:

  skirmish   every skirmish setting across its range: each faction attacking and defending, the three sizes, the
             three bases, the weapons' generations, the hours, units to an object 1-12, a random campaign's four
             balances (the line's fixed values checked as taken, the battle or war map started, nothing faulted)
  modern     each Modern Gameplay and Modern Options switch turned from its default, the computer player's depths
  colours    the colours at their ends (0, 359), all alike, a battle drawn in them
  starts     a battle built from each start file: both campaigns, both civil wars, the custom campaigns found
  replays    the kept records (tests/records) and records made here played back with --verify, each agreeing
  forbidden  what a mode forbids, checked as forbidden: walk about off, F8 does nothing; on, it walks
  parity     known differences from the original, watched (PLAN A5: London's lorries): reported, not failed

Exit 0 when every case is right. Needs the game's files, so it runs where they are, not in CI.
"""
import os
import re
import shutil
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor

SEED = "4F2A-91C3-0000-2"
FAULT = re.compile(r"CRASH|STALL|Assertion|AddressSanitizer|runtime error|battle map: battle map:")


def battle(**fixed):
    return f"v1 seed={fixed.pop('seed', SEED)} kind=battle " + " ".join(f"{k}={v}" for k, v in fixed.items())


def case(group, name, line=None, ini=None, args=None, keys="wait:240", env=None, want=(), never=(), taken=True,
         replay=False, watch=None):
    return dict(group=group, name=name, line=line, ini=ini or {}, args=args or [], keys=keys, env=env or {},
                want=list(want), never=list(never), taken=taken, replay=replay, watch=watch)


BATTLE_STARTED = r"Battle map: sector \d+"
# the battle's menu (Escape), its last row Auto Resolve (at 1024 x 768), the debriefing, the result: a record written
RESOLVE = "wait:240,escape,wait:20,click:511:490,wait:90,enter,wait:90"


def cases(game):
    out = []
    # ---- every skirmish setting across its range ----
    for faction in (0, 1):
        for defends in (0, 1):
            out.append(case("skirmish", f"faction {faction}, defends {defends}", battle(faction=faction, defends=defends),
                            want=[BATTLE_STARTED], replay=faction == defends))
    for size in (0, 1, 2):
        out.append(case("skirmish", f"size {size}", battle(size=size), want=[BATTLE_STARTED]))
    for base in (0, 1, 2):
        out.append(case("skirmish", f"base {base}", battle(base=base, defends=1), want=[BATTLE_STARTED]))
    for gen in ("1,1", "3,3", "1,3", "3,1"):
        out.append(case("skirmish", f"generations {gen}", battle(gen=gen), want=[BATTLE_STARTED]))
    for hour in (0, 12, 23):
        out.append(case("skirmish", f"hour {hour}", battle(hour=hour), want=[BATTLE_STARTED]))
    for per in (1, 6, 7, 12):
        out.append(case("skirmish", f"units to an object {per}", battle(per=per), want=[BATTLE_STARTED], replay=per == 7))
    for sector in (1, 3, 15, 30):
        out.append(case("skirmish", f"sector {sector}", battle(sector=sector), want=[BATTLE_STARTED]))
    for balance in (0, 1, 2, 3):
        out.append(case("skirmish", f"random campaign, balance {balance}",
                        f"v1 seed={SEED} kind=warmap balance={balance}", keys="wait:120",
                        want=[r"Skirmish: starting v1 .*kind=warmap", r"Screen 0x6E"], never=[BATTLE_STARTED]))
    # ---- each Modern switch turned from its default ----
    flips = {
        "Upgraded buildings in battle": "0", "Unlimited building": "1", "Bridges stay broken": "1", "Bridge control": "1",
        "Building from the war map": "1", "Enemy bases outlast their HQ": "1", "Skip briefings": "1",
        "Sticky popup menus": "1", "War map status strip": "1", "Selection keys": "0", "More save slots": "0",
        "Battle zoom": "0", "Music holds as the original": "1", "Walk about": "1", "Enhanced assets": "1",
        "Menu fade": "1", "Original Display Settings": "1",
    }
    for key, value in flips.items():
        out.append(case("modern", f"{key} = {value}", battle(), ini={"Modern": {key: value}}, want=[BATTLE_STARTED]))
    for depth in (1, 5, 10):
        out.append(case("modern", f"Computer player depth = {depth}", battle(), ini={"Modern": {"Computer player depth": str(depth)}},
                        keys="wait:600", want=[BATTLE_STARTED], replay=depth == 5))
    # (the briefing both ways: a replay case above has it shown; here skipped and resolved, its record replayed)
    out.append(case("modern", "Skip briefings = 1, its record replayed", battle(), ini={"Modern": {"Skip briefings": "1"}},
                    want=[BATTLE_STARTED], replay=True))
    for scale in ("50", "300"):
        out.append(case("modern", f"HUD scale = {scale}", battle(), ini={"Modern": {"HUD scale": scale}}, want=[BATTLE_STARTED]))
    # ---- the colours ----
    for h, m, c in ((0, 0, 150), (359, 359, 359), (180, 180, 180), (90, 270, 0)):
        out.append(case("colours", f"turned {h}, {m}, {c}", battle(),
                        ini={"Colours": {"Hue Humans": str(h), "Hue Martians": str(m), "Hue civil war other side": str(c)}},
                        want=[BATTLE_STARTED]))
    # ---- a battle from each start file ----
    starts = ["Human.000", "Martian.000", "HumanCW.000", "MartianCW.000"]
    starts += sorted(n for n in os.listdir(game) if n.lower().endswith(".wow"))
    for s in starts:
        if not os.path.exists(os.path.join(game, s)):
            continue
        for faction in (0, 1):
            out.append(case("starts", f"{s}, faction {faction}", battle(faction=faction), env={"WOWENGINE_SKIRMISH_START": s},
                            want=[BATTLE_STARTED, re.escape(f"War map from {s}")]))
    # ---- what a mode forbids ----
    out.append(case("forbidden", "walk about off: F8 does nothing", battle(), ini={"Modern": {"Walk about": "0"}},
                    keys="wait:120,f8,wait:30", want=[BATTLE_STARTED], never=[r"Walk about: at "]))
    out.append(case("forbidden", "walk about on: F8 walks", battle(), ini={"Modern": {"Walk about": "1"}},
                    keys="wait:120,f8,wait:30", want=[BATTLE_STARTED, r"Walk about: at "]))
    # ---- known differences from the original, watched ----
    out.append(case("parity", "London's lorries (PLAN A5)", None, args=["--human", "--open", "0x8A"],
                    keys="wait:60,click:600:400,wait:10,rdown:600:400,wait:15,move:600:442,rup:600:442,wait:120,enter,wait:30",
                    env={"WOWENGINE_DEPLOY_TRACE": "1"}, want=[r"Battle map: sector 30"], taken=False,
                    watch=(r"5 of type 1 \(the player's\)[^\n]*\n(?:.*\n)*?.*?ring (\d+), angle (\d+) \(\d+ of \d+\): (\d+),(\d+) taken",
                           "the original: ring 95, angle 288, 4331,2789 (north-east of Big Ben); the engine: ring {0}, angle {1}, {2},{3}")))
    return out


def set_ini(text, sections):
    lines = text.splitlines()
    for section, keys in sections.items():
        start = next((i for i, l in enumerate(lines) if l.strip().lower() == f"[{section.lower()}]"), None)
        if start is None:
            lines += ["", f"[{section}]"]
            start = len(lines) - 1
        end = next((i for i in range(start + 1, len(lines)) if lines[i].strip().startswith("[")), len(lines))
        for key, value in keys.items():
            at = next((i for i in range(start + 1, end) if lines[i].split("=", 1)[0].strip().lower() == key.lower()), None)
            if at is None:
                lines.insert(end, f"{key}={value}")
                end += 1
            else:
                lines[at] = f"{key}={value}"
    return "\r\n".join(lines) + "\r\n"


def folder_for(game, ini):
    d = tempfile.mkdtemp(prefix="wowcfg-")
    for n in os.listdir(game):
        if n.lower() in ("wowrevived.ini", "savegame") or n.endswith(".log"):
            continue
        os.symlink(os.path.abspath(os.path.join(game, n)), os.path.join(d, n))
    os.mkdir(os.path.join(d, "SaveGame"))
    src = os.path.join(game, "WoWRevived.ini")
    text = open(src, encoding="latin-1").read() if os.path.exists(src) else ""
    with open(os.path.join(d, "WoWRevived.ini"), "w", encoding="latin-1", newline="") as f:
        f.write(set_ini(text, ini))
    return d


def run(engine, game, c):
    if c["replay"]:
        c = dict(c, keys=RESOLVE)
    d = folder_for(game, c["ini"])
    try:
        env = dict(os.environ, SDL_VIDEO_DRIVER="dummy", SDL_AUDIO_DRIVER="dummy", **c["env"])
        args = [engine, d] + (["--skirmish", c["line"]] if c["line"] else []) + c["args"] + ["--screenshot", os.path.join(d, "shot.bmp"), c["keys"]]
        p = subprocess.run(args, env=env, capture_output=True, text=True, errors="replace", timeout=1800)
        log = p.stdout + p.stderr
        problems = []
        if p.returncode != 0:
            problems.append(f"exit {p.returncode}")
        if FAULT.search(log):
            problems.append("fault: " + FAULT.search(log).group(0))
        problems += [f"missing /{w}/" for w in c["want"] if not re.search(w, log)]
        problems += [f"unwanted /{n}/" for n in c["never"] if re.search(n, log)]
        # the line's fixed values taken (each word of the case's line in the started line)
        if c["line"] and c["taken"]:
            started = re.search(r"Skirmish: starting (v1 .*)", log)
            if not started:
                problems.append("no 'Skirmish: starting' line")
            else:
                for word in c["line"].split()[2:]:
                    k, v = word.split("=", 1)
                    if f" {k}={v}" not in " " + started.group(1):
                        problems.append(f"{k}={v} not taken")
        note = ""
        if c["watch"]:
            m = re.search(c["watch"][0], log)
            note = c["watch"][1].format(*m.groups()) if m else "not seen"
        # a record made here, played back: its checksums agree
        if c["replay"] and not problems:
            rec = os.path.join(d, "SaveGame", "Skirmish.rec")
            if not os.path.exists(rec):
                problems.append("no record made")
            else:
                v = subprocess.run([engine, d, "--replay", rec, "--verify"], env=env, capture_output=True, text=True,
                                   errors="replace", timeout=1800)
                last = (v.stdout.strip().splitlines() or ["(no answer)"])[-1]
                if v.returncode != 0:
                    problems.append(f"its replay: {last}")
                else:
                    note = "its replay agrees"
        return problems, note
    finally:
        shutil.rmtree(d, ignore_errors=True)


def kept_records(engine, game):
    tool = os.path.join(os.path.dirname(os.path.abspath(__file__)), "check_records.py")
    p = subprocess.run([sys.executable, tool, engine, game], capture_output=True, text=True, errors="replace")
    return ([] if p.returncode == 0 else [p.stdout.strip().splitlines()[-1] if p.stdout.strip() else "check_records failed"]), \
        (p.stdout.strip().splitlines() or [""])[-1]


def main(argv):
    if len(argv) < 3:
        print(__doc__)
        return 2
    engine, game = os.path.abspath(argv[1]), os.path.abspath(argv[2])
    jobs = int(argv[argv.index("--jobs") + 1]) if "--jobs" in argv else max(1, (os.cpu_count() or 2) // 2)
    only = argv[argv.index("--only") + 1] if "--only" in argv else None
    todo = [c for c in cases(game) if not only or only in c["group"] or only in c["name"]]
    if "--list" in argv:
        for c in todo:
            print(f"{c['group']:9} {c['name']}")
        print(f"{len(todo)} cases")
        return 0
    with ThreadPoolExecutor(jobs) as pool:
        results = list(pool.map(lambda c: run(engine, game, c), todo))
    bad = 0
    for c, (problems, note) in zip(todo, results):
        watched = c["group"] == "parity"
        ok = not problems
        bad += 0 if ok or watched else 1
        mark = "ok  " if ok else ("note" if watched else "FAIL")
        print(f"{mark} {c['group']:9} {c['name']}" + (f": {'; '.join(problems)}" if problems else "") + (f" ({note})" if note else ""))
    if not only or only in "replays":
        problems, line = kept_records(engine, game)
        bad += 1 if problems else 0
        print(f"{'ok  ' if not problems else 'FAIL'} replays   tests/records: {line}")
    total = len(todo) + (1 if not only or only in "replays" else 0)
    print(f"{total - bad} of {total} configuration cases right")
    return 0 if bad == 0 else 1


if __name__ == "__main__":
    sys.exit(main(sys.argv))
