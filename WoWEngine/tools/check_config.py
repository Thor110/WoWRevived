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
  forbidden  what a mode forbids, checked as forbidden: walk about off, F8 does nothing; on, it walks; a cheat
             typed in a skirmish taken
  match      (update 343) a network match of two engines on this machine (a Martian host, a Human joining, sector 10's
             battle): the two in step tick by tick (their --checksums alike) with each player's own Modern Gameplay
             and colours, so the rules are the host's; F8 and a typed cheat doing nothing in a match
  modes      (update 344) modes started from modes, each starting clean: a skirmish after a campaign, a skirmish
             after a skirmish, a replay played twice (each one's battle checksums those of the same started fresh),
             and a campaign after a skirmish (its own start file and name, the skirmish's left behind)
  parity     known differences from the original, watched (PLAN A5: London's lorries): reported, not failed

Exit 0 when every case is right. Needs the game's files, so it runs where they are, not in CI.
"""
import os
import re
import struct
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
         replay=False, watch=None, match=None, fresh=None, files=None, differ=False):
    return dict(group=group, name=name, line=line, ini=ini or {}, args=args or [], keys=keys, env=env or {},
                want=list(want), never=list(never), taken=taken, replay=replay, watch=watch, match=match, fresh=fresh,
                files=files or {}, differ=differ)


def battle_sums(engine, d, line, args, keys, env):
    """the last battle's checksums in a run (WOWENGINE_BATTLE_CHECKSUMS), from its last tick-30 line on"""
    env = dict(env, WOWENGINE_BATTLE_CHECKSUMS="1")
    p = subprocess.run([engine, d] + (["--skirmish", line] if line else []) + args + ["--screenshot", os.path.join(d, "shot.bmp"), keys],
                       env=env, capture_output=True, text=True, errors="replace", timeout=1800)
    sums = re.findall(r"Battle checksum (\d+ \w+)", p.stdout + p.stderr)
    starts = [i for i, x in enumerate(sums) if x.startswith("30 ")]
    return sums[starts[-1]:] if starts else [], len(starts)


# a match: the host's keys take both into sector 10's battle (docs/TESTING.md, the network recipe); 640 x 480, the
# briefings skipped and speed control off, as a script can't agree to a speed
MATCH_INI = {"Screen": {"Size": "640,480"}, "Multiplayer": {"Skip briefings": "1", "Speed control": "1"}}
HOST_KEYS = "netwait,nett:30,8,nett:200,click:320:445,nett:250,click:320:445,nett:1400"
JOIN_KEYS = "netwait,nett:1400"
_port = [47300]


def merged(*inis):
    out = {}
    for ini in inis:
        for sec, keys in (ini or {}).items():
            out.setdefault(sec, {}).update(keys)
    return out


def run_match(engine, game, c):
    m = c["match"]
    _port[0] += 1
    port = _port[0]
    host, join = folder_for(game, merged(MATCH_INI, m.get("host"))), folder_for(game, merged(MATCH_INI, m.get("join")))
    try:
        env = dict(os.environ, SDL_VIDEO_DRIVER="dummy", SDL_AUDIO_DRIVER="dummy", WOWENGINE_MATCH_SEED="12345")
        hp = subprocess.Popen([engine, host, "--martian", "--host-match", str(port), "--checksums", os.path.join(host, "sums.txt"),
                               "--screenshot", os.path.join(host, "shot.bmp"), m.get("host_keys", HOST_KEYS)],
                              env=env, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, errors="replace")
        import time
        time.sleep(3)
        jp = subprocess.Popen([engine, join, "--human", "--join-match", f"127.0.0.1:{port}", "--checksums", os.path.join(join, "sums.txt"),
                               "--screenshot", os.path.join(join, "shot.bmp"), m.get("join_keys", JOIN_KEYS)],
                              env=env, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, errors="replace")
        hlog, _ = hp.communicate(timeout=1800)
        jlog, _ = jp.communicate(timeout=1800)
        problems = []
        for who, log in (("host", hlog), ("joiner", jlog)):
            if FAULT.search(log):
                problems.append(f"{who}: fault {FAULT.search(log).group(0)}")
            if "OUT OF STEP" in log:
                problems.append(f"{who}: out of step")
            if not re.search(r"Battle map: sector 10", log):
                problems.append(f"{who}: no battle")
            problems += [f"{who}: unwanted /{n}/" for n in c["never"] if re.search(n, log)]
            problems += [f"{who}: missing /{w}/" for w in c["want"] if not re.search(w, log)]     # (round 361)
        # the rules in play the same on both (the host's), and, where the case set them apart, the joiner's own other
        in_play = [re.search(r"the rules in play (\w+) \(this player's own (\w+)\)", log) for log in (hlog, jlog)]
        if not all(in_play):
            problems.append("no 'rules in play' line")
        else:
            if in_play[0].group(1) != in_play[1].group(1):
                problems.append(f"rules in play differ: host {in_play[0].group(1)}, joiner {in_play[1].group(1)}")
            if in_play[0].group(1) != in_play[0].group(2):
                problems.append("the host's rules in play aren't its own")
            if m.get("own_rules_differ") and in_play[1].group(2) == in_play[1].group(1):
                problems.append("the joiner's own rules were meant to differ from the host's")
        sums = []
        for d in (host, join):
            f = os.path.join(d, "sums.txt")
            sums.append(open(f).read().splitlines() if os.path.exists(f) else [])
        n = min(len(sums[0]), len(sums[1]))
        differ = next((i for i in range(n) if sums[0][i] != sums[1][i]), None)
        if n == 0:
            problems.append("no checksums")
        elif differ is not None:
            problems.append(f"checksums differ at line {differ + 1}: {sums[0][differ]} / {sums[1][differ]}")
        return problems, f"{n} ticks alike" if not problems else ""
    finally:
        shutil.rmtree(host, ignore_errors=True)
        shutil.rmtree(join, ignore_errors=True)


BATTLE_STARTED = r"Battle map: sector \d+"
# the battle's menu (Escape), its last row Auto Resolve (at 1024 x 768), the debriefing, the result: a record written
RESOLVE = "wait:240,escape,wait:20,click:511:523,wait:90,enter,wait:90"   # (round 363: Colours above it; round 614: Keys too)


def research_one_short(save):
    """(round 438) the save with its Human research's last item taken out and its page's count one less: a save
    made before an item was added at the end of that page"""
    at = save.index(b"HRSH") + 4
    u32 = lambda o: struct.unpack_from("<I", save, o)[0]
    pos = at + 12 + 2 + 4
    plans = u32(pos); pos += 4
    last_count_at = last_item_at = None
    for _ in range(plans):
        pages = u32(pos); pos += 4
        for _ in range(pages):
            pos += 1
            items = u32(pos)
            if items:
                last_count_at, last_item_at = pos, pos + 4 + 12 * (items - 1)
            pos += 4 + 12 * items
    out = bytearray(save)
    struct.pack_into("<I", out, last_count_at, u32(last_count_at) - 1)
    del out[last_item_at:last_item_at + 12]
    return bytes(out)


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
    # research's scaling: each generation's share of the research done, the player's side and the other's
    for gen in ("1,1", "2,2", "3,3"):
        a, b = gen.split(",")
        out.append(case("skirmish", f"research at generations {gen}", battle(gen=gen), keys="wait:30",
                        want=[rf"research, the player's side, generation {a}: \d+ of", rf"research, the other side, generation {b}: \d+ of"],
                        watch=(r"research, the player's side, generation \d: (\d+) of (\d+)", "the player's side {0} of {1} done")))
    for hour in (0, 12, 23):

        out.append(case("skirmish", f"hour {hour}", battle(hour=hour), want=[BATTLE_STARTED]))
    for per in (1, 6, 7, 12):
        out.append(case("skirmish", f"units to an object {per}", battle(per=per), want=[BATTLE_STARTED], replay=per == 7))
    # (update 355) the attackers' and defenders' strengths: taken, and the stacked forces made
    for attack, garrison in ((300, 60), (200, 0)):
        out.append(case("skirmish", f"attackers {attack}%, defenders {garrison}%", battle(attack=attack, garrison=garrison),
                        want=[BATTLE_STARTED, rf"the attackers' budget {attack}%, the defenders' {garrison}%", r"Skirmish: attackers: \d+ objects drawn"]))
    for sector in (1, 3, 15, 30):
        out.append(case("skirmish", f"sector {sector}", battle(sector=sector), want=[BATTLE_STARTED]))
    for balance in (0, 1, 2, 3):
        out.append(case("skirmish", f"random campaign, balance {balance}",
                        f"v1 seed={SEED} kind=warmap balance={balance}", keys="wait:120",
                        want=[r"Skirmish: starting v1 .*kind=warmap", r"Screen 0x6E"], never=[BATTLE_STARTED]))
    # (round 440, the owner: "the enemy ai definitely works in the new maps") a Multiverse random campaign of 5 sectors
    # played on the war map: started (a slot, over the one there, its name), run at speed 9 with its messages answered;
    # the computer player moves its units on the made earth
    keys = "wait:60,enter,wait:30,up,enter,wait:30,down,enter,wait:60,9" + ",wait:300,enter,9" * 12
    out.append(case("skirmish", "Multiverse war map: the computer player moves on a made earth", f"v3 seed={SEED} kind=multiverse sectors=5 faction=0",
                    keys=keys, want=[r"Multiverse: 5 sectors made", r"War map AI: type \d+ from sector \d+ to \d+"], taken=False))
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
    # (update 345) the one base difficulty: each end played, its record replayed; and the hardest changing play
    for d in ("-2", "2"):
        out.append(case("modern", f"Difficulty = {d}", battle(), ini={"Modern": {"Difficulty": d}}, want=[BATTLE_STARTED], replay=True))
    out.append(case("modern", "Difficulty = 2 plays differently from the original's", battle(), ini={"Modern": {"Difficulty": "2"}},
                    keys="wait:900", fresh=dict(line=battle(), args=[], keys="wait:900", ini={"Modern": {"Difficulty": "0"}}), differ=True))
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
    out.append(case("forbidden", "a cheat typed in a skirmish: taken", battle(), keys="wait:120,s,h,y,m,wait:30",
                    want=[BATTLE_STARTED, r"Cheat: shym"]))
    out.append(case("forbidden", "the editor in a skirmish: refused", battle(), args=["--then", "0x9026"],
                    want=[BATTLE_STARTED, r"Editor: not in a skirmish"], never=[r"Editor on"]))
    # (round 415: since round 393 the editor turned on mid-game asks first, so it's turned on as a player does:
    # Escape, Campaign Options' Editor row, then "Turn the editor on"; --then's command comes after the keys)
    out.append(case("forbidden", "the editor in a campaign: on", None, args=["--human", "--open", "0x8A"],
                    ini={"Screen": {"Size": "640,480"}}, keys="wait:30,escape,wait:10,click:320:377,wait:10,click:320:295,wait:30",
                    want=[r"Editor on"]))
    # (round 429) the editor's "Save a copy for the original game": the game written in the original's form
    out.append(case("forbidden", "the editor: a copy for the original", None, args=["--human", "--open", "0x8A", "--then", "0x9076"],
                    ini={"Screen": {"Size": "640,480"}}, keys="wait:30,escape,wait:10,click:320:377,wait:10,click:320:295,wait:30",
                    want=[r"For the original: written as .*For the original.Human\.\d+"]))
    # (round 437) the pods carried to the original in the save's pod count: none to come ([Tweak] "Pods" 0) is 8 there
    out.append(case("forbidden", "the editor: a copy for the original, its pods", None, args=["--human", "--open", "0x8A", "--then", "0x9076"],
                    ini={"Screen": {"Size": "640,480"}, "Tweak": {"Pods": "0"}}, keys="wait:30,escape,wait:10,click:320:377,wait:10,click:320:295,wait:30",
                    want=[r"For the original: the pod count 0 made 8 \(0 still to come\)"]))
    # (round 438, the owner: new research "to old game saves ... nothing can get lost") a save from before the Human tree
    # grew: its last page one item short, loaded: read by its own counts, the Martians' research after it read too
    start = open(os.path.join(game, "Human.000"), "rb").read()
    out.append(case("forbidden", "research: a save from a smaller tree loads, the rest in step", None, args=["--human", "--load", "9"],
                    keys="wait:60", files={os.path.join("SaveGame", "Human.009"): research_one_short(start).decode("latin-1")},
                    want=[r"research was made for another tree"], never=[r"research can't be read"]))
    out.append(case("forbidden", "research: a save of this tree loads as it is", None, args=["--human", "--load", "9"],
                    keys="wait:60", files={os.path.join("SaveGame", "Human.009"): start.decode("latin-1")},
                    never=[r"research can't be read", r"made for another tree"]))
    # (update 354) the campaign maker: a random map made in the editor from the preface, then saved as a campaign
    out.append(case("forbidden", "the campaign maker: a random map saved as a campaign", None, ini={"Screen": {"Size": "640,480"}},
                    args=["--human", "--open", "0x9045", "--then", "0x9048", "--then-ticks", "150"], keys="wait:10,click:320:355,wait:200",  # (round 507: one row more under it, Saved seeds)
                    want=[r"Campaign maker: a random map from seed", r"Campaign maker: .+\.txt and .+\.000 written"]))
    # (update 344, lock-down 6: every refusal says why) records this build can't play, each refused with its reason
    kept = open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "tests", "records", "4F2A-91C3-0000-2-auto-resolve.rec"),
                encoding="latin-1").read()
    bad = {"another game's": (re.sub(r"(?m)^game wowengine.*$", "game altengine 1.0.1", kept), r"another game's"),
           "a newer format": (re.sub(r"(?m)^hooks 1$", "hooks 9", kept), r"newer than this build's"),
           "an unknown cheat": (kept.replace("---", "cheats no-fog warp-drive\n---", 1), r"isn't one this build knows"),
           "another tick rate": (re.sub(r"(?m)^tick-hz 30$", "tick-hz 60", kept), r"not this build's 30"),
           "no separator": (kept.replace("---\n", "", 1).replace("---\r\n", "", 1), r"no \"---\" line")}
    for what, (text, why) in bad.items():
        out.append(case("forbidden", f"a record of {what}: refused, the reason shown", None, args=["--open", "0x9025"],
                        keys="wait:20", files={os.path.join("SaveGame", "Skirmish.rec"): text}, want=[why],
                        never=[BATTLE_STARTED]))
    # ---- a network match of two engines ----
    out.append(case("match", "both as they come: in step", None, match={}))
    out.append(case("match", "each player's own rules set differently: the host's for both", None,
                    match={"host": {"Modern": {"Unlimited building": "1", "Bridge control": "1", "Computer player depth": "7"}},
                           "join": {"Modern": {"Enemy bases outlast their HQ": "1", "Upgraded buildings in battle": "0"}},
                           "own_rules_differ": True}))
    out.append(case("match", "each player's own colours", None,
                    match={"host": {"Colours": {"Hue Humans": "200", "Hue Martians": "90"}},
                           "join": {"Colours": {"Hue Humans": "359", "Hue Martians": "0"}}}))
    # (round 361, the owner) Constant: the host's speed for the whole match, the joiner's digits doing nothing
    out.append(case("match", "a constant clock (the host's speed 6): in step", None,
                    match={"host": {"Multiplayer": {"Speed control": "4", "Constant speed": "6"}},
                           "join_keys": "netwait,nett:300,1,nett:1400"},
                    want=[r"Match: the clock constant at speed 6"]))
    out.append(case("match", "walk about on, F8 and a cheat typed: nothing", None,
                    match={"host": {"Modern": {"Walk about": "1"}}, "join": {"Modern": {"Walk about": "1"}},
                           "join_keys": "netwait,nett:400,f8,s,h,y,m,nett:1000"},
                    never=[r"Walk about: at ", r"Cheat: "]))
    # ---- modes started from modes ----
    rec = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "tests", "records", "4F2A-91C3-0000-2-auto-resolve.rec")
    line = battle()
    out.append(case("modes", "a skirmish after a campaign: as fresh", line, args=["--open", "0x8A", "--then", "0x902A", "--then-ticks", "400"],
                    keys="wait:90", taken=False, fresh=dict(line=line, args=[], keys="wait:400")))
    out.append(case("modes", "a skirmish after a skirmish: as fresh", line, args=["--then", "0x902A", "--then-ticks", "400"],
                    keys="wait:200", fresh=dict(line=line, args=[], keys="wait:400")))
    out.append(case("modes", "a replay played twice: as the first", None, args=["--replay", rec, "--then", "0x9025", "--then-ticks", "260"],
                    keys="wait:300,enter,wait:30,enter,wait:260", taken=False,
                    fresh=dict(line=None, args=["--replay", rec], keys="wait:300,enter,wait:30,enter,wait:260")))
    # (round 423) the skirmish's save named in the install's language (its TEXT.ojd: "Schermaglia" in an Italian one)
    out.append(case("modes", "a campaign after a skirmish: its own start", battle(faction=0), args=["--then", "0x8A", "--then-ticks", "30"],
                    keys="wait:200", want=[r'War map from Human\.000: "(?!SaveGame)[^"]+"', r'War map from Human\.000: "SaveGame.Human\.\d+"']))
    # (round 423, the owner: pods' "frequency and amount should become an option") [Tweak] "Pods": none at 0, else
    # each landing counted against it (the clock run fast by 9, a pod due every hour)
    out.append(case("modes", "pods: none at Pods=0", None, ini={"Tweak": {"Pod Interval (hours)": "1", "Pods": "0"}},
                    args=["--human", "--open", "0x8A"], keys="wait:60,9,wait:1500", taken=False, never=[r"War map: pod \d"]))
    out.append(case("modes", "pods: counted against Pods", None, ini={"Tweak": {"Pod Interval (hours)": "1", "Pods": "3"}},
                    args=["--human", "--open", "0x8A"], keys="wait:60,9,wait:1500", taken=False, want=[r"War map: pod 1 of 3 landed"]))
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
        if n.lower() == "campaigns" and os.path.isdir(os.path.join(game, n)):
            # (update 354) a folder of its own, its files linked: the campaign maker writes new campaigns into it
            os.mkdir(os.path.join(d, n))
            for f in os.listdir(os.path.join(game, n)):
                os.symlink(os.path.abspath(os.path.join(game, n, f)), os.path.join(d, n, f))
            continue
        os.symlink(os.path.abspath(os.path.join(game, n)), os.path.join(d, n))
    os.mkdir(os.path.join(d, "SaveGame"))
    src = os.path.join(game, "WoWRevived.ini")
    text = open(src, encoding="latin-1").read() if os.path.exists(src) else ""
    with open(os.path.join(d, "WoWRevived.ini"), "w", encoding="latin-1", newline="") as f:
        # (round 415) the engine's own words in English, whatever the folder's install language: the checks read
        # them (since round 415 the engine shows them in [WoW Engine] "Language"'s, as it should)
        f.write(set_ini(text, merged({"WoW Engine": {"Language": "English"}}, ini)))
    return d


def run(engine, game, c):
    if c["match"] is not None:
        return run_match(engine, game, c)
    if c["replay"]:
        c = dict(c, keys=RESOLVE)
    d = folder_for(game, c["ini"])
    for rel, text in c["files"].items():
        with open(os.path.join(d, rel), "w", encoding="latin-1", newline="") as f:
            f.write(text)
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
            started = re.search(r"Skirmish: starting (v\d .*)", log)
            if not started:
                problems.append("no 'Skirmish: starting' line")
            else:
                for word in c["line"].split()[2:]:
                    k, v = word.split("=", 1)
                    if f" {k}={v}" not in " " + started.group(1):
                        problems.append(f"{k}={v} not taken")
        note = ""
        # a mode started from a mode: its battle's checksums those of the same started fresh
        if c["fresh"] and not problems:
            env2 = dict(os.environ, SDL_VIDEO_DRIVER="dummy", SDL_AUDIO_DRIVER="dummy", **c["env"])
            after, battles = battle_sums(engine, d, c["line"], c["args"], c["keys"], env2)
            f = c["fresh"]
            d2 = folder_for(game, f.get("ini", c["ini"])) if "ini" in f else d
            try:
                first, _ = battle_sums(engine, d2, f["line"], f["args"], f["keys"], env2)
            finally:
                if d2 != d:
                    shutil.rmtree(d2, ignore_errors=True)
            n = min(len(after), len(first))
            if n < 5:
                problems.append(f"too few checksums to compare ({len(after)} and {len(first)})")
            elif c["differ"]:
                k = next((i for i in range(n) if after[i] != first[i]), None)
                if k is None:
                    problems.append(f"plays the same as the other for all {n} checksums")
                else:
                    note = f"differs from tick {after[k].split()[0]}"
            elif after[:n] != first[:n]:
                k = next(i for i in range(n) if after[i] != first[i])
                problems.append(f"differs from the fresh start at {after[k]} / {first[k]}")
            else:
                note = f"{n} checksums alike, {battles} battles in the run"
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
    # research rises with the generation (1 < 2 < 3)
    done, extra = [], 0
    for c, (problems, note) in zip(todo, results):
        m = re.match(r"the player's side (\d+) of", note or "")
        if c["name"].startswith("research at generations") and m:
            done.append(int(m.group(1)))
    if len(done) == 3:
        rising = done[0] < done[1] < done[2]
        bad += 0 if rising else 1
        extra += 1
        print(f"{'ok  ' if rising else 'FAIL'} skirmish  research rises with the generation: {done[0]}, {done[1]}, {done[2]}")
    if not only or only in "replays":
        problems, line = kept_records(engine, game)
        bad += 1 if problems else 0
        print(f"{'ok  ' if not problems else 'FAIL'} replays   tests/records: {line}")
    total = len(todo) + extra + (1 if not only or only in "replays" else 0)
    print(f"{total - bad} of {total} configuration cases right")
    return 0 if bad == 0 else 1


if __name__ == "__main__":
    sys.exit(main(sys.argv))
