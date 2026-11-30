#!/usr/bin/env python3
"""Patch notes for the Sieve projects (round 322): the same file at the top of Thor110/Potentia, Thor110/WoWRevived and
Thor110/AlienTrilogyResurrection, changed in Potentia first, as SIEVE-PROJECTS.md and SIEVE-UPDATES.md are.

  python3 sieve_notes.py versions            every version number this repository holds, one line each
  python3 sieve_notes.py notes [--since REF] patch notes in Markdown: the versions, the update log's newest round,
                                             and the commits since REF (by default the last 30, or as many as the
                                             checkout has), with the folders they touched
  python3 sieve_notes.py check               that the update log has a line for this repository's newest number

The build workflows run `notes` on every build and put its output on the run's page and in what the run keeps, so
every build carries its own notes without anyone writing them; the hand-written notes (each project's own, and
SIEVE-UPDATES.md) stay the fuller account. Only Python's standard library; no network; nothing is written but
standard output. The numbers each project has are read from where the project keeps them, never copied here:

  WoWEngine  the version (CMakeLists.txt `project`) and the update (WOWENGINE_UPDATE): "0.3.3 update 321"
  Sieve      the program's version (Sieve/CMakeLists.txt), the manifest version it makes (the draft's number less
             one: tools/cli/draft.hpp), the newest rope (tools/cli/pack.hpp), and Potentia's delivery number (the
             newest Potentia column of SIEVE-UPDATES.md): four numbers that move independently
  ALTEngine  its version (ALTEngine/VERSION) and its delivery number (SIEVE-UPDATES.md)

A save, record, level, scenario or build can then name every number it depends on (Potentia IDEAS 19.289).
"""
import os
import re
import subprocess
import sys

ROOT = os.path.dirname(os.path.abspath(__file__))


def read(*parts):
    p = os.path.join(ROOT, *parts)
    if not os.path.exists(p):
        return None
    with open(p, encoding="utf-8", errors="replace") as f:
        return f.read()


def find(text, pattern):
    m = re.search(pattern, text or "", re.M)
    return m.group(1) if m else None


def log_rows():
    """The update log's rows: (round, wowengine, potentia, altengine, what)."""
    rows = []
    for line in (read("SIEVE-UPDATES.md") or "").splitlines():
        cells = [c.strip() for c in line.strip().strip("|").split("|")]
        if len(cells) == 5 and cells[0].isdigit():
            rows.append(tuple(cells))
    return rows


def delivery(column):
    """The newest number in one column of the log (1 Potentia, 2 ALTEngine, by its own count)."""
    for row in reversed(log_rows()):
        m = re.match(r"(?:zip )?(\d+)", row[column])
        if m:
            return m.group(1)
    return None


def versions():
    """(project, name, value) for every number this repository holds."""
    out = []
    w = read("WoWEngine", "CMakeLists.txt")
    if w:
        out.append(("wowengine", "version", find(w, r"project\(\s*WoWEngine\s+VERSION\s+([\d.]+)")))
        out.append(("wowengine", "update", find(w, r"set\(WOWENGINE_UPDATE\s+(\d+)\)")))
    s = read("Sieve", "CMakeLists.txt")
    if s:
        out.append(("sieve", "version", find(s, r"project\(\s*Sieve\s+VERSION\s+([\d.]+)")))
        draft = find(read("Sieve", "tools", "cli", "draft.hpp"), r"kDraftVersion\s*=\s*(\d+)")
        out.append(("sieve", "manifest", f"v{int(draft) - 1}" + (f" (v{draft} in draft)" if draft else "") if draft else None))
        out.append(("sieve", "rope", find(read("Sieve", "tools", "cli", "pack.hpp"), r"kNewestRope\s*=\s*(\d+)")))
        out.append(("potentia", "delivery", delivery(2)))
    a = read("ALTEngine", "VERSION")
    if a:
        out.append(("altengine", "version", a.strip()))
        out.append(("altengine", "delivery", delivery(3)))
    rows = log_rows()
    if rows:
        out.append(("sieve-projects", "round", rows[-1][0]))
    return [(p, n, v or "unknown") for p, n, v in out]


def git(*args):
    try:
        return subprocess.run(["git", "-C", ROOT, *args], capture_output=True, text=True, check=True).stdout
    except (OSError, subprocess.CalledProcessError):
        return ""


def notes(since=None):
    lines = ["# Patch notes", ""]
    head = git("log", "-1", "--format=%h %cs").strip()
    if head:
        lines += [f"Built from {head}.", ""]
    lines += ["## Versions", ""] + [f"- {p} {n}: {v}" for p, n, v in versions()] + [""]
    rows = log_rows()
    if rows:
        r = rows[-1]
        lines += ["## The newest round (SIEVE-UPDATES.md)", "",
                  f"Round {r[0]}: WoWEngine {r[1]}, Potentia {r[2]}, ALTEngine {r[3]}. {r[4]}", ""]
    rng = [f"{since}..HEAD"] if since else ["-30"]
    commits = [c for c in git("log", "--no-merges", "--format=%h%x09%cs%x09%s", *rng).splitlines() if c]
    lines += ["## Changes", ""]
    if not commits:
        lines += ["(no history in this checkout)", ""]
    for c in commits:
        h, d, subject = c.split("\t", 2)
        tops = sorted({f.split("/", 1)[0] for f in git("show", "--name-only", "--format=", h).split() if f})
        where = f" ({', '.join(tops[:6])}{', ...' if len(tops) > 6 else ''})" if tops else ""
        lines.append(f"- {d} {h}: {subject}{where}")
    return "\n".join(lines) + "\n"


def check():
    rows = log_rows()
    if not rows:
        print("SIEVE-UPDATES.md: no rows")
        return 1
    have = dict(((p, n), v) for p, n, v in versions())
    update = have.get(("wowengine", "update"))
    if update and update != "unknown" and not any(r[0] == update for r in rows):
        print(f"SIEVE-UPDATES.md has no line for round {update} (WOWENGINE_UPDATE): add it with this update")
        return 1
    print(f"SIEVE-UPDATES.md: {len(rows)} rounds, the newest {rows[-1][0]}")
    return 0


def main(argv):
    if argv[1:2] == ["versions"]:
        for p, n, v in versions():
            print(f"{p} {n} {v}")
        return 0
    if argv[1:2] == ["notes"]:
        since = argv[argv.index("--since") + 1] if "--since" in argv[:-1] else None
        sys.stdout.write(notes(since))
        return 0
    if argv[1:2] == ["check"]:
        return check()
    print(__doc__)
    return 2


if __name__ == "__main__":
    sys.exit(main(sys.argv))
