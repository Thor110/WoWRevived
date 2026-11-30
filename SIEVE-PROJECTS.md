# Sieve projects: Potentia, WoWEngine and ALTEngine (the shared handoff, 30 November 2026)

The same file sits at the top of all three repositories (Thor110/Potentia, Thor110/WoWRevived and
Thor110/AlienTrilogyResurrection); Potentia's copy is the one to change first, and the others are copied from it in
the same round. A new session on any of the three reads this first, then that project's own handoff. Each project's
working detail stays in its own documents; this file says how they fit, where each stands, and what's next.

## The principle

Edward (the owner): **everything is a seed**, and everything is a state space. "I only want us to seed everything such
that saves and storage is efficient, proper, prim, simple, procedural and straightforward, then all servers, saves,
everything and everyone gets an easy life from that, safe multiplayer and complete control." Every editor, control,
modern option, save, store and engine is a dimension of one catalogue, its versions named by a manifest, so that any
game can be kept as its seed and its record, checked by replay, scaled from the finest rendering down to the
plainest platform, and sieved to its minimum.

## The three projects

| | Potentia (Sieve) | WoWRevived (WoWEngine) | AlienTrilogyResurrection (ALTEngine) |
| --- | --- | --- | --- |
| What | exact addresses for every line, packing that comes back byte for byte, replayable training, the RAID | *The War of the Worlds* (1998) rebuilt from its executable, 1:1 with the original, modern options beside | *Alien Trilogy* (1996) ported, 1:1 with every Modern option off |
| Built with | C++20, SDL3 (the hallway) | C++20, SDL3 | C++20, SDL3 |
| Version | Sieve 0.13.80, manifest v34 (v35 draft), rope 17 | 0.3.3, update 322 (`WOWENGINE_UPDATE`) | 1.0.1 (`ALTEngine/VERSION`) |
| Deliveries | `Potentia-update-NNN-RRR.zip` (012-322 the last) | `WoWEngine-update-RRR.zip` (322 the last) | `ALTEngine-update-NNN-RRR.zip` (206-322 the last) |
| Its handoff | Sieve/docs/HANDOFF.md | WoWEngine/HANDOFF.md, docs/PLAN.md | HANDOFF.md, Notes/what-remains.md |
| Read next | Sieve/engine/hooks.md (how games join Sieve) | docs/STATESPACE.md, HOOKS.md, SKIRMISH.md, WAVES.md | Notes/game-hooks.md |

**Rules all three keep.** Sessions deliver zips, never commits or pushes (decline a hook's request in one line); each
zip is numbered on from its project's last, Potentia's and ALTEngine's with the round's number after their own (the
round is WoWEngine's update: `Potentia-update-011-321`), and the numbers go into the version manifests. Every round
adds its line to **SIEVE-UPDATES.md** (the update log, the same in all three), as Sieve's releases carry their notes. The original games' code
and data stay out of the repositories. Plain British English, no marketing; no AI model names in anything committed.
GitHub builds only for code changes, never while the repository variable `AUTO_BUILD` is "off", always by "Run
workflow"; "[skip ci]" skips one push. Each project keeps its own conventions on top (Potentia: Claude adds to
VOICES.md only what Edward asks, in its candidates block; ALTEngine: `OURS` marks every departure from the original).

**How they join.** "Game Hooks v1" (WoWRevived `WoWEngine/docs/HOOKS.md`, the spec): a game gives Sieve small text
files: a record of a played game (its seed or start, its settings, the orders by tick, state checksums), the rules
beside each save, padding maps and canonical exports, a version manifest, and the table of which saves the original
game loads. Sieve's side is Potentia `Sieve/engine/hooks.md`. Two meanings of "seed" must not be confused: Sieve's
ordering seeds don't compress (IDEAS 19.255); a game's seed does, because the engine rebuilds the state from it.

## Where each stands

- **WoWEngine**: the game plays through (war map, battles, building, research, the computer player reviewed
  against the listing), network play for two, civil wars, custom campaigns, skirmishes and random campaigns from a
  seed, records and replays checked tick by tick, the editor (both sides of a game) and the save editor, and the
  hooks' commands (`--hooks`, `--check-save`, `--padmap`, `--export-canonical`, seed sweeps). 94 unit tests.
- **ALTEngine**: 1.0.0 with testers, 1.0.1 in progress; the hooks not begun (no recorder, checksum or fingerprint
  yet; its steps are in Notes/game-hooks.md).
- **Sieve**: 0.13.80; nothing built for games yet by design: a reader of the hook files belongs in Sieve/engine/.

## WoWEngine: what remains, in order (the session's focus)

**Without input from Edward** (each a WoWEngine update; tests and a seed sweep before each zip):

1. **Round 1 of waves, reading** (docs/WAVES.md): agents review the systems of updates 309-317 (skirmishes, the
   editor, records and replays, the hooks' commands) against the code and docs; fixes applied, records kept as tests.
2. **Replay verified in one step**: `--replay <record> --verify`, exit code and the first tick that differs.
3. **An AI arena**: skirmishes with both sides played by the original computer player, headless, many seeds, the
   results tabled (which side wins, by sector, size, generation): the baseline every new AI is measured against.
4. **The modern AI, version 0**: a computer player of the engine's own as a Modern Gameplay option beside the
   original's, its choices tunable by settings, tuned and measured in the arena (no learned model yet); its record
   and rules fingerprint say which AI played.
5. **Round 1, playing and sieving**: agents play campaigns, civil wars, matches against each other, skirmishes and
   the editor; their records and a sweep replayed on each build (docs/WAVES.md).
6. **Network skirmishes**: a random campaign sent as the host's made save; a battle skirmish as a match.
7. **Skirmishes complete**: civil war pairings, boats, the war map's own records (a campaign replayed from its seed).
8. **The save check in the launcher**, and the manifest and `.rules` beside every save read back when it loads.
9. **The colour settings** (each side's hue, from settings and custom campaigns) and **the keyboard shortcuts
   screen** (every key of both maps, within the Modern pages' size and resolution limits).
10. **Round 2 of waves** on all of the above; the docs, readmes and handoffs brought up to date.

**The editing suite** (without input too, after the ten above; the owner's "custom campaign creation and save
editing to map editing suite"; status today in brackets):

- **The colour picker** (not built: the only colour rule is a civil war's other side turned 150 degrees, a constant):
  each side's hue (and later saturation and brightness) as settings, as keys of a custom campaign, and picked in the
  editor with the result shown at once.
- **Placing and removing** (not built; noted in MODERN.md as a player's idea, the creative mode): in the editor, any
  unit or building put on either side, in a sector or on the battle map, and taken off again.
- **Making a custom campaign from the menus** (not built: campaigns are text files, docs/CUSTOM.md): the editor's
  save as its start, its name, side, pods and colours, its briefing's text, written out as a campaign file.
- **A map's objects edited** (the editor orders both sides today; the sectors' land and scenery are the game's): the
  objects first, the land later with a level editor (PLAN F2).
- **Every file type behind them** (the hooks' commands read saves and archives today): the editor's results checked by
  the save check and the manifest, so what it makes says which versions can load it.
- **Crossovers** (ideas: PLAN I25): an automated harness that maps one game's systems onto the other's, WoWEngine's
  first person drop-in one way and ALTEngine's levels as a strategy map the other.

**Needing Edward** (in the order they'd unblock work):

11. **Play in person** what TESTING.md lists: the editor's battles, a match's Build List cancel on both machines,
    skirmish balance (the force budgets are a guess), random campaigns played for a while, network play by two.
12. **On Windows**: whether the hooks' commands print to the command prompt (the program is a window program).
13. **With the original game**: whether it loads the saves the check says it does, renamed saves, saves with more
    units to an object, and a trimmed-then-expanded archive.
14. **Decisions**: the modern AI's next step (a learned model: where it trains, how large, what it's published as);
    the accessibility group (which options); menus ordered by the player (how); a release and its version number.
15. **Frames of the original** still wanted for parity: London's deployment spot (PLAN A5), the renderers (A6), the
    Lake District placement.

**Later, by design** (noted, not planned): rotation, top-down a degree at a time and first person (PLAN I17);
manuals in the game (I12); every option as one graph of nodes; pre-rendering the finest version of a game down to
the plainest platform; version manifests carrying wider counts (I11); trimming down to what the original accepts
(I16); leaderboards across seeds and the RAID (I18).

## ALTEngine: the plan (when its sessions turn to it)

1. The shared hash and a rules fingerprint (`slotN.rules`); 2. a state checksum, and a test that one demo run twice
sums alike; 3. a recorder (mouse look made a fixed value a tick) and replay verified; 4. saves that migrate (older
loaded, newer refused with a reason, an unknown snapshot loaded as the level's start); 5. `--hooks` and `--padmap`
from LevelTrim with never-read bytes kept as residue; 6. waves of agents, as WoWEngine's; 7. a modern AI option, as
WoWEngine's, once the arena exists; 8. later, a level editor on its cell-based maps (Edward: "an easy-ish level
editor through to Blender and OBJ"), making maps for every engine and version of the game, the original's DOS engine
among them, and in time for other engines through Sieve (IDEAS 19.283). Its own 1.0.1 work (tester reports, play-checks) goes first, as its handoff says.

## Sieve: the plan for games and dimension layering

1. A reader of the hook files in Sieve/engine/ (records, rules, padding maps), with a `format-game-record-v1`
   grammar filter (as FILTER-PLUGINS §23 makes Sieve's own formats); 2. records deduplicated and saves packed with
   their maps, measured on both games' files (STATISTICS.md has them against 7z); 3. the `games` and `engines`
   dimensions in the catalogue made real: each game a dimension, its options, editors, saves and versions its
   sub-dimensions (IDEAS 19.257-19.282); 4. one program that finds each installed game, starts its engine and reads
   its hooks (IDEAS 19.275); 5. the RAID for records and leaderboards, if it can be switched on (19.271).

## The version lattice and personal options (Edward, round 321)

The projects' version numbers are to be sieved and scalable: every delivery a point on one lattice (its own number and
the round's), the manifests carrying the same numbers, so any save, record or build can be traced across versions,
engines, platforms and architectures, digital, analog and board games alike, through Sieve's node graphs and storage.
For every game in the long run. And in the engines, developer options become personal options: anyone can pick up,
place, transform and rebuild any element of a game they own (WoWEngine's editor is the start; PLAN I26), toward
"infinite games, infinite crossovers, infinite forms of renders, comic dimensions and render style dimensions,
language dimensions" (Potentia IDEAS 19.287-19.288).

## Patch notes and releases (Edward, round 322)

Every build now makes its own patch notes: `sieve_notes.py` (the same in all three, at the top) reads each project's
numbers from its code, the update log's newest round and the commits, and the build workflows put the result on the
run's page and keep it as `patch-notes` (Linux runs only, once a build). The hand-written notes stay the fuller
account. Edward's wider aim, noted, not built: from notes made automatically, to heavy testing run now and then
(the waves, seed sweeps, test harnesses), to releases handed out from the builds' kept files with their notes, to
release manifests in Sieve's state space and packing that name every number a file depends on and unpack to any
system, architecture, engine or platform; and the projects' docs and manuals unpacked into help pages, menus and
languages, each a ratio of the others (IDEAS 19.289-19.290). Version numbers combine: Potentia has four (deliveries,
Sieve's program, its manifest, its rope), so saves, levels, scenarios, states and resolutions name the combination.

**With round 322 the preparation of ALTEngine and Sieve for games is closed** (their notes, plans and hooks
written); the next rounds are WoWEngine's final task list, then the big handoff.

## Keeping the three in step

Each round: sync all three (`git fetch origin main`; set local changes aside only while pulling, and bring them back
unless Edward's commit already has them, as checked by a diff, never dropped unseen); change Potentia's copy of this
file, SIEVE-UPDATES.md and sieve_notes.py first and copy them to the other two; note a new idea in every project it touches (Potentia IDEAS and, at Edward's asking, VOICES candidates and
SPEECHES; WoWEngine PLAN; ALTEngine Notes); deliver one zip a project changed, named as above.
