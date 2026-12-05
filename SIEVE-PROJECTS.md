# Sieve projects: Potentia, WoWEngine and ALTEngine (the shared handoff, 30 November 2026)

The same file sits at the top of all three repositories (Thor110/Potentia, Thor110/WoWRevived and
Thor110/AlienTrilogyResurrection); Potentia's copy is the one to change first, and the others are copied from it in
the same round. A new session on any of the three reads this first, then that project's own handoff. Each project's
working detail stays in its own documents; this file says how they fit, where each stands, and what's next.

## Sieve is optional

**Sieve is optional, never on by default (Edward, round 324: a standing rule).** WoWEngine and ALTEngine keep their
own status and their own natural state space. Sieve is an optional attachment or harness, never ticked on, never
required, and in their documents barely a side note. It is only ever implemented in them if an eventual Sieve
full-scale infinite RAID ratio system is engaged (connecting everything to all potential at one point in time,
through simulation and state space), and Sieve is meant to be fully open source and free for humanity. Nothing in
either engine depends on Sieve: their records, saves, manifests, padding maps and patch notes are their own plain
files. The one exception planned now is WoWEngine's trained AI, and even that is the engine's own: it is made,
stored and played by WoWEngine without Sieve, and is at most a Sieve data anchor or note (an artifact Sieve could
point at, never a dependency).

Each project aims first at its own state space, complete in itself (Edward, round 325; Potentia IDEAS 19.293). From
round 325 the sessions work on WoWEngine only; Potentia and ALTEngine are changed again only when Edward asks
(ALTEngine's copy of this file and of SIEVE-UPDATES.md stays at round 324 until then).

## The trailers (Edward, round 334)

Each project had a trailer not long ago; when the work in hand is done each gets a new one, long and short, showing
its updates, planned much more thoroughly, with no rush. Sieve's trailer and description explain state-space
programming, with WoWEngine and ALTEngine as its examples; the games' descriptions link Sieve only as a fellow project
of Edward's. WoWEngine's filming plan: its docs/MODES.md.

## The third game: *Overboard!* (Edward, round 331)

After WoWEngine and ALTEngine, Edward's planned third rebuild is *Overboard!* (Psygnosis, 1997; *Shipwreckers!* in
North America): the three an x, y and z of game state spaces (a strategy game seen from above, a first-person shooter,
a top-down action game), across platforms and architectures, each in its own natural state space first. Not begun;
no repository yet.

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
| Version | Sieve 0.13.80, manifest v34 (v35 draft), rope 17 | 0.3.3, update 370 (`WOWENGINE_UPDATE`) | 1.0.1 (`ALTEngine/VERSION`) |
| Deliveries | `Potentia-update-NNN-RRR.zip` (028-343 the last) | `WoWEngine-update-RRR.zip` (375 the last) | `ALTEngine-update-NNN-RRR.zip` (212-341 the last) |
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

## WoWEngine: the final task list (the session's focus)

**WoWEngine/docs/FINAL.md** (update 323) is the order now: eight stages that need nothing from Edward, then what
does. In short:

1. Look everything over: wave 1 of agents reading the systems of updates 309-322; TASKS.md, PLAN.md and the docs
   brought true.
2. Replay and sieving tools: `--replay --verify`, kept records replayed as tests, sweeps that narrow a difference
   to its tick and units.
3. The arena: the battle AI made able to play either side or both; `--arena` and `tools/arena.py` over hundreds of
   seeds; the original AI's baseline, which also measures skirmish balance.
4. WoWEngine's own AI (no Sieve needed): a modern AI of rules (a Modern Gameplay option, the original the default);
   the records turned into training data in a versioned text format of the engine's own; a small trained AI made here (numpy, its weights a
   text file named by its seeds, played by plain arithmetic so network games stay in step); training as a seed.
5. Playing and sieving: waves of agents playing every mode; their records, the arena's and a sweep replayed and
   narrowed; the hooks' commands over every file.
6. What skirmishes lack: network skirmishes, civil war pairings, boats, war map records, the save check where saves
   load and in the launcher.
7. Settings screens and the editing suite: colours and the picker, the keyboard screen, placing units and making
   campaigns, a first personal-options overlay, releases carrying their notes and manifest.
8. Wave 5 reading again, then the big handoff.

**Progress**: update 324 did stage 1's wave 1 (fixes in WoWEngine/docs/review/WAVE1.md) and stage 2.

**Needing Edward** (once the list runs out): play-tests; Windows checks; the original game's acceptance of files;
the AI's next step (a larger trained model: where, how large, how published); decisions (accessibility, menus by
the player, a release number); frames of the original.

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

## What every Sieve project takes from WoWEngine (round 438, Edward)

Edward: "learn everything from this project, adapt and use its modern options etc where and when throughout sieve
projects like altengine and sieve if anything is ever lacking and all state spaces kept flowing". WoWEngine is the
pattern the others follow where they lack something:

- **Everything new is an option, off by default**: the original first, Presets (as the original, the defaults,
  every modern option on), one master switch, a settings table that documents the ini, and the original's own
  settings never touched.
- **The state space**: every rule and file a dimension with the original's bound and the engine's (STATESPACE.md),
  charted, counted by a test; the files as state spaces of their own (TASKLIST F0), so charting them is how the
  original's limits are found.
- **Research, limits and conversions**: the original's tables and loaders read from the assembly; saves that load
  whatever the tree has become since (round 438: research read by the save's own counts); a copy for the original
  executable from any game (Windows first, the original WoW.exe plays it as it is), the engine's extras left out or
  folded into what the original's format holds (the pods' count, round 437).
- **Checks**: tests, records replayed, seed sweeps, config cases and format round trips in one script, green
  before every zip; a long sweep behind WOW_LONG_TESTS.
- **Decisions kept** (round 447): what's settled in conversation written down each round (WoWEngine's
  docs/DECISIONS.md), beside the ideas still to build.
- **The launcher and installer**: discs or images, language packs, HD downloads with pause and resume, an updater
  off by default (v0.3.4), taking over older installs as they are.

Far future (Edward, round 438): releases for every system, the original executable's releases among them, and in
time Android and Apple's phones and tablets; noted, not planned.

## Sieve ideas to take up when Sieve is booted (Edward, round 459)

Edward, in his own words (WoWEngine round 459, while the save's per-block widths were being written, WoWEngine
docs/SAVES.md "Groups up to 256, mixed groups, and each block's own width"):

> "a note for this and sieve, that the wave form of multiverses could be displayed by symbols that separate them ie
> symbol^ to shorten addresses in theory just like math does in general, a math scaling system, this has to be noted
> in sieve ideas for when I boot up sieve, we have our own sieve file for it"

> "IE 128 = 64*2 or 32 *4 or 16 * 8 etc and due to byte storage and calculation rules these can scale in all forms
> across all vectors and be in theory used at their limit of 256 to 256 to more easily constrain information and
> identify shortcuts, formulae or ways to identify information in the infinite state spaces"

> "akin to the save system we are now crafting but full vector or scale such that it tries to aim for reducing
> addresses in meaningful ways or patterns to real files if possible"

> "it would be an all data types to all data types date space ruleset or dimension across saves, maps and more"

What it asks of Sieve, as understood here (to be read against Potentia's IDEAS when Sieve is next opened):

- **Addresses written as scales**: a place in the multiverses (a seed, a sector, an era, a save, a file) written with
  separating symbols and powers, `symbol^n`, the way mathematics shortens large numbers, so a long address becomes a
  short expression of its scales.
- **Factorings as shortcuts**: a count written by its byte-sized factors (128 = 64 x 2 = 32 x 4 = 16 x 8), each layer
  at most 256 by 256, so a quantity in any dimension is a product of small, byte-bounded steps; looking for the
  factoring that fits a block is a way to constrain it, and the factorings that recur are the shortcuts and formulae.
- **Full vector, aimed at real files**: the same per-block widths as WoWEngine's saves (each block a version of its
  own: v1 a byte, v2 two), carried into every dimension of Sieve's catalogue, so an address shrinks where its pattern
  is regular, and those patterns are looked for in real files (as the filters and the dictionary do now).
- **One ruleset for every type to every type**: a dimension of its own (read "date space" as data space) that holds
  how any data type is written as any other, across saves, maps and more, the per-block widths and the scale
  addresses its first rules.

### Vector art and image dimensions (Edward, WoWEngine round 559)

> "also could you note under sieve ideas a vector art dimension for the new potential sieve dimensions"

> "that would translate well into the system I think as well vector and images dimensions"

- **Vector art as a dimension**: a picture held as its shapes (paths, fills, strokes, their order and transforms)
  rather than its pixels, each shape a step of small, bounded numbers, so a drawing is an address in a space of
  shapes as a seed is in a space of games; scaled to any size without loss, and the factorings and per-block widths
  above apply to its points and colours as to any other block.
- **Images as a dimension beside it**: the pixel pictures (the games' sprites, palettes, textures, made icons) as
  their own dimension, with the crossings between the two its rules: a sprite traced into vectors, vectors rendered
  back at any size or colour depth, a palette's quantising a rule of its own (as WoWEngine's texture packs and the
  re-encoding planned for WoWTools do now).
- **Into the 3D model dimension** (Edward: "also note that the vector art dimension can naturally translate to some
  extent into the 3D model dimension as shapes of equal proportions, the platonic solids and just shapes in
  general"): a 2D shape's rules carried a dimension up, the regular polygons to the platonic solids and shapes in
  general to their solids, so a vector drawing and a 3D model are neighbours in the catalogue, one extruded, turned
  or traced into the other (as WoWEngine's IOB mesh fit already stands a picture up as a model).
- **The fractal dimension, and every dimension through the filters** (Edward: "as well as the fractal dimension and
  all dimensions as per the cross dimensional filtering that sieve offers"): shapes and pictures also read by their
  fractal dimension (how their detail grows as they're looked at closer: a coastline's, a tree's, a made earth's
  land), and the vector, image, 3D and fractal dimensions each passed through Sieve's cross-dimensional filtering
  with every other dimension it holds, so a shape found in one is looked for in all (as WoWEngine's made earths
  already come from fractal noise, core/Fractal).
- **Render styles as layers over both**: the "render style dimensions" above (comic, original, higher colour depth)
  read as rules from either form to a picture, so one drawing has every style and every size it can be shown at.

## Keeping the three in step

Each round: sync all three (`git fetch origin main`; set local changes aside only while pulling, and bring them back
unless Edward's commit already has them, as checked by a diff, never dropped unseen); change Potentia's copy of this
file, SIEVE-UPDATES.md and sieve_notes.py first and copy them to the other two; note a new idea in every project it touches (Potentia IDEAS and, at Edward's asking, VOICES candidates and
SPEECHES; WoWEngine PLAN; ALTEngine Notes); deliver one zip a project changed, named as above.
