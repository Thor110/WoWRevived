#!/usr/bin/env python3
"""The game's own files written back the same (round 431, docs/FORMATS.md gap 4): every archive rebuilt from its
entries (Dat.wow, MAPS.WoW, sfx.wow and the two VOX archives) and every FFUH entry compressed again, the two start
saves read and written again, every unit model taken to OBJ and back, and (round 490) AI.ojd read and written again by
the AI editor; each compared byte for byte.

  check_formats.py <wowdump> <game folder>

Needs the game's files, so it runs where they are, not in CI. Exit 0 when everything comes back the same.
"""
import os
import subprocess
import sys
import tempfile


def run(args):
    p = subprocess.run(args, capture_output=True, text=True, errors='replace')
    return p.returncode, (p.stdout + p.stderr).strip().splitlines()


def main(argv):
    if len(argv) < 3:
        print(__doc__)
        return 2
    wowdump, game = argv[1], argv[2]
    bad = 0
    code, out = run([wowdump, '--roundtrip', game])
    last = out[-1] if out else '(nothing)'
    ok = code == 0 and ' rebuilt the same' in last and last.split(' of ')[0].strip() == last.split(' of ')[1].split()[0]
    print(('ok   ' if ok else 'FAIL ') + 'archives: ' + last)
    bad += not ok
    with tempfile.TemporaryDirectory() as tmp:
        for save in ('Human.000', 'Martian.000'):
            path = next((os.path.join(game, n) for n in os.listdir(game) if n.lower() == save.lower()), None)
            if not path:
                print('skip saves: no ' + save)
                continue
            code, out = run([wowdump, '--resave', path, os.path.join(tmp, save)])
            ok = code == 0 and out and 'written the same' in out[-1]
            print(('ok   ' if ok else 'FAIL ') + save + ': ' + (out[-1] if out else '(nothing)'))
            bad += not ok
    dat = next((os.path.join(game, d, f) for d in os.listdir(game) if d.lower() == 'dat'
                for f in os.listdir(os.path.join(game, d)) if f.lower() == 'dat.wow'), None)
    if dat:
        code, out = run([wowdump, '--objcheck', dat])
        # (round 547) the WOFs' line counts every model that differs, the buildings' (IOB) too, which come last
        line = next((l for l in reversed(out or []) if 'differ' in l), '')
        ok = code == 0 and ' 0 differ' in line
        print(('ok   ' if ok else 'FAIL ') + 'models: ' + ('; '.join(out[-2:]) if out else '(nothing)'))
        bad += not ok
    # (round 490) AI.ojd read and written back by the AI editor's reader and writer
    ai = next((os.path.join(game, n) for n in os.listdir(game) if n.lower() == 'ai.ojd'), None)
    if ai:
        code, out = run([wowdump, '--aicheck', ai])
        ok = code == 0 and out and 'written the same' in out[-1]
        print(('ok   ' if ok else 'FAIL ') + (out[-1] if out else 'AI.ojd: (nothing)'))
        bad += not ok
    # (round 491) the four .ojd files read and written back as the TEXT, AI, OBJ and SFX editors do
    for want in ('text.ojd', 'ai.ojd', 'obj.ojd', 'sfx.ojd'):
        f = next((os.path.join(game, n) for n in os.listdir(game) if n.lower() == want), None)
        if not f:
            continue
        code, out = run([wowdump, '--ojdcheck', f])
        ok = code == 0 and out and 'written the same' in out[-1]
        print(('ok   ' if ok else 'FAIL ') + (out[-1] if out else want + ': (nothing)'))
        bad += not ok
    # (round 516) the game's .ojd files within the original's fixed tables (wowdump --limits)
    code, out = run([wowdump, '--limits', game])
    ok = code == 0 and len(out) >= 1
    print(('ok   ' if ok else 'FAIL ') + 'the original\'s tables: ' + ('; '.join(o.split('  ')[0] for o in out) if out else '(nothing)'))
    bad += not ok
    print('formats: ' + ('all the same' if not bad else f'{bad} not the same'))
    return 1 if bad else 0


if __name__ == '__main__':
    sys.exit(main(sys.argv))
