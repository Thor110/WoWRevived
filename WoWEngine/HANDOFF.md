# Handoff: WoWEngine after round 361 (the engine at update 357)

A new session starts with `SIEVE-PROJECTS.md` in the repository's top folder (the three projects' shared handoff:
WoWEngine's remaining work in order, the rules the three keep), then here. This file says what the project is, where things are, how it is built and tested, what
state it is in, and how the owner likes work delivered.

**Kept in view (the owner's long-noted bug):** a new Human campaign's lorries start south of Big Ben in the engine,
north-east of it in the original (PLAN A5, FINAL.md). Narrowed to one check in update 341. **The configuration
tests** (`tools/check_config.py`, TESTING.md; 99 checks from update 357) run before each zip from round 343 on, beside the unit tests, the
records and a seed sweep.

## Sieve is optional (the owner, update 324: a standing rule)

WoWEngine keeps its own status and its own natural state space. Sieve (Potentia) is an optional attachment or
harness, never ticked on, never required, and barely a side note in this project; it is only ever implemented here if
an eventual full-scale Sieve system is engaged. Everything the engine has, records, replays, saves, manifests, padding
maps, the hooks' commands and patch notes, is its own and works without Sieve. The trained AI (docs/FINAL.md stage 4)
is WoWEngine's own too: made, stored and played by the engine, at most a data anchor Sieve could point at. Sessions
work on WoWEngine only from update 325. One way to think of Sieve and Potentia here (the owner, update 326): the
owner's architecture and ethos for files and trimming data, followed without integrating Sieve, aiming at save
states that translate and scale, from the original engine and architecture to new translations, trimmings and
enhancements, as the systems of the day allow (docs/STATESPACE.md). New docs describe the engine's state space in its
own terms and avoid naming Sieve at all (update 327): everything forms its own state space natively; a catalogue may
read it, never the other way round. **Saves: original first, expanded later, the bridge in the middle**
(docs/SAVES.md): saves stay in the original's form (save v1) for as long as possible, and a new form comes only when
the launchers' save scanner is in place. (A note for Potentia when the owner next asks for it there: it might record
"save v1" in its metadata notes for this game.)

## What this is

WoWEngine is an SDL3 / C++20 rebuild of the engine of Jeff Wayne's 'The War of the Worlds' (Rage Software, 1998).
It is written from the original executable's disassembly. The aim is **1:1 parity with the original**: the same
rules, numbers, draw order and random-number use, routine by routine. Modern extras sit behind `[Modern]` ini options
that are off by default (docs/MODERN.md). The engine contains no game data; it runs on the original discs' files.

About 47,000 lines of C++ in `src/` and 8,000 lines of docs in `docs/`. The repository's other folders (WoWLauncher,
WoWPatches, WoWViewer, WoWArt, Shared, WoWDecomp) are the owner's related projects; work has been in `WoWEngine/`.

## What you need besides the repository

These were in the previous session's scratch space, not in the repository. Ask the owner for them:

1. **The IDA listing of the original executable**, `IDA-Output.txt` (about 52 MB, the full disassembly with IDA's
   names: `sub_XXXXXX`, `dword_XXXXXX`, `loc_...`). Every address in the docs and code comments refers to it.
   It was made from `WoW_patched.exe`, which the owner says is the retail executable but for loading `_inmm.dll`
   in place of `winmm.dll`; the copy listed is the Italian release, so its messages and characters are that
   release's.
   `docs/ida/functions.tsv` and `docs/ida/strings.tsv` are an index of it (`tools/ida_index.py` regenerates them),
   handy for finding a routine without opening the whole file.
2. **The game's files**: the copy used so far came from https://archive.org/details/wow-cd-1 (fetched at the
   previous session's request). It is an install of the original (Human and Martian discs' data: `DAT/`, `MAPS/`,
   `SFX/`, `VOX/`, `FMV/`, `OBJ.ojd`, `AI.ojd`, `SFX.ojd`, `TEXT.ojd`, `Human.000`, `Martian.000`, ...). The tests below were run on
   such a folder, with one saved game in `SaveGame/Human.001` (a Human campaign; loading it and opening London gives
   a battle with lorries by Big Ben and a bridge).
   The item's `WOW_CD1.zip` and `WOW_CD2.zip` are `.bin/.cue` images of the Italian discs (the other languages'
   releases, linked in the repository's main readme, are `.iso`). The engine's own installer makes the game
   folder from them, music included: `wowinstall-cli <game folder> "Wow Human.cue" "WoW Martian.cue"`.
   The owner has also supplied the English `TEXT.ojd` (drop it over the folder's `Text.ojd`: English menus and
   messages in the screenshots). `WoWEngine/dat` and `WoWEngine/maps` in the repository are the owner's fixed
   files for this version (docs/MODERN.md, "Files"): the `dat` ones can be copied into the game's `DAT` folder
   and are picked up as loose files; the `maps` ones wait for the installer to repack them.
   A folder made this way has no `SaveGame`; use `--human --open 0x8A` in place of `--load 1` (a new Human campaign gives
   the same London battle).

## Building

```
cmake -S WoWEngine -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build -j8
```

(or the presets in WoWEngine/README.md). SDL3 is fetched and built if it isn't installed.

## Running it headless (how everything was tested)

```
SDL_VIDEO_DRIVER=dummy SDL_AUDIO_DRIVER=dummy ./build/WoWEngine <game folder> [options] --ticks N --screenshot out.bmp "script"
```

- `--load 1` loads `SaveGame/Human.001`. `--martian --open 0x8A` starts a new Martian campaign. `--human` is the other
  side. `--open <command>` opens a screen by its command id (`--open 0x8117` is the Critical events menu, `0x6F` Load
  Game, `0x3EF` Display Settings).
- The script is comma-separated steps:
  - `wait:n` runs n updates.
  - `click:x:y` clicks at a point.
  - `down:x:y`, `move:x:y` and `up:x:y` drive the left button; `rdown:` and `rup:` the right.
  - `=text` types letters.
  - Key names: `enter`, `escape`, `up`, `down`, `left`, `right`, `backspace`, `home`, `comma`, `period`.
- **Without `--screenshot` the run doesn't exit.**
- The unit tests: `ctest --test-dir build` (or `./build/wowtests`), no game files needed. Add tests to `tests/` with each
  change that can be checked without the game's data; GitHub runs them on every push (README "GitHub").
- **A civil war** (update 236; docs/MODERN.md "The civil wars"), headless on an English install with no SaveGame folder:
  `--human --open 0x90 --screenshot c.bmp "wait:20,click:320:236,wait:20,click:320:170,wait:20,=rebels,wait:5,click:320:266,wait:150"`
  (the main menu's Human Civil War, the first slot, a name, Begin Campaign); `--martian` for the Martians'. It
  writes `SaveGame\HumanCW.001`. Add `8,wait:6000` to let a fortnight run (a "no research" box stops the clock).
  The start's layout is `dat\CivilWar.txt` (update 237): without `--no-loose` the engine's own copy is read, and
  the log says so ("Civil war layout: ..."); `wowdump --save` on the new file shows where everything went.
- **Textures** (update 237): `wowdump --textures <game folder> <outdir>` writes every unit's and building's
  texture by side (MODERN.md "Tools", Texture packs). The owner has a zip of its output (PNG, with a README).
- A script draws the picture before each mouse step (update 231), so menus are placed for the view size as in a
  running game: clicks at 1920 x 1080 are the picture's own pixels. `--frames <folder>` saves every update's
  picture (docs/TRAILER.md).
- Screenshots are BMP; `convert x.bmp x.png` makes them viewable.
- Two recipes used for every update:
  - **London battle:**
    `--load 1 --ticks 500 --screenshot a.bmp "click:300:250,wait:5,rdown:300:250,wait:20,click:300:292,wait:400"`
    (with no save: `--human --open 0x8A` and `wait:10,` before the first click)
  - **Martian battle:**
    `--martian --open 0x8A --ticks 500 --screenshot b.bmp "wait:10,click:280:320,wait:5,rdown:280:320,wait:20,click:280:362,wait:60"`
  - In the Martian battle, add `down:2:2,move:100:100,move:250:300,up:250:300,wait:3,click:420:420,wait:400` to
    box-select the walkers (since update 136 they deploy to the upper left of the command building, clear of it)
    and send them across it. `ROUTE FOUND` in the log is the move working; the route goes round the building.
- For a check the scripts can't reach, add temporary code in a copy of the file, rebuild, run and restore the file.
  Examples: forcing the pod with `s.pod = ... || true`, or printing a value with `SDL_Log`.
- **War map, a unit in transit saved and loaded** (needs a slot: copy `Human.000` to `SaveGame/Human.001`):
  `--human --load 1 --ticks 30 --screenshot w.bmp "wait:10,click:328:228,wait:5,move:120:270,wait:5,click:120:270,wait:10,move:450:420,5,wait:60,backspace,wait:5"`
  sends London's counter towards the next sector and runs the clock ten hours (a digit sets the speed, Backspace
  stops it; more than a day and a pod's event box takes the input). Add
  `,escape,wait:20,click:320:362,wait:30,up,wait:3,enter,wait:30` to Save & Exit (362 since the Modern Options row went in at 196; 330 opens Modern Options); `--load 1` again shows it where
  it was. Don't click a destination on another counter: that selects the counter.
- **Reference frames of the original** (the owner's, updates 143 and 144): a new Human game with London opened,
  the same with sector 28 opened, and a new Martian game's first battle; nothing moved, 640 x 480, 16-bit colour.
  PARITY.md's update 143 and 144 entries list what they showed. Sector 28 and the Martian start match; London's
  deployment spot is still open (what has been ruled out is listed there, don't repeat it). **Update 341 narrowed it
  to one check** (PLAN A5: Westminster Bridge's last segment against the fourth lorry, 3 units short; the trace
  `WOWENGINE_DEPLOY_TRACE=2`); `tools/check_config.py` watches it on every run.
  Ask the owner for more of these: they settle things reading can't.
- **A battle with fighting in it, start to finish (update 168; Stage 5.1).** A new Martian campaign's first pod
  lands in a Human sector (9, with the discs' start files and no change of view), and the whole loop runs
  headless: war map, the pod's box, the Briefing, the battle fought by the two sides' own behaviour, its end box,
  the Debriefing, the war map again with the losses carried. In the script the waits are the time: `--ticks`
  only adds updates after the script, before the screenshot.

      SDL_VIDEO_DRIVER=dummy SDL_AUDIO_DRIVER=dummy WoWEngine <game> --martian --open 0x8A --ticks 30 \
        --screenshot out.bmp "wait:30,8,wait:450,click:320:445,wait:200,click:320:240,wait:6000,\
        click:298:439,wait:400,click:298:439,wait:400,click:298:439,wait:400,click:298:439,wait:400,\
        rdown:300:150,wait:25,click:300:192,wait:90,click:320:240,wait:120"

  `8` sets the clock's speed; `click:320:445` is the pod box's button on the war map (Attack);
  `click:320:240` dismisses the Briefing; the battle takes some 6,000 to 7,500 updates and differs from run to
  run (the game's table of random numbers is seeded from the clock at start-up, 0x401AE8), so the end box's
  button (`298:439`, a Martian game's) is clicked several times 400 updates apart; then the popup
  (`rdown:300:150`), its Return to Warmap (`click:300:192`), the Debriefing (stop here for its figures), and a
  click back to the war map. About two minutes of real time. Cut the script short for a frame of any stage.
  The fighting is west of where the view opens: `click:566:430` on the mini-map straight after the Briefing
  puts the view on it (the Command Post), where frames 250, 500 and 900 updates on show the three Scouts and
  the Human vehicles at it.
- The headless battle recipe: after `--open 0x8A` and the script's opening clicks the Briefing is still up for
  some updates; wait about 80 before scripting clicks on the battle itself (`wait:80,down:45:45,wait:2,up:45:45`
  clicks the first group icon). `click:x:y` is a press and release in one step.
- **Before writing that the game doesn't have something**: an object's handler hands what it doesn't take on to
  its base class's (WSelectableObject 0x440300 for every unit and building), so one routine is never the whole
  answer. Update 155 declared the popup's Information item non-existent that way; the owner's frames showed it.
  Group keys and Shift-select really aren't there (the owner confirmed). When in doubt, ask the owner.
- Neither test battle has an enemy in range. So combat, retaliation, deaths and the AI's attacks have mostly been
  checked against the disassembly, not seen running. The owner's word on it: combat needs the game played, or
  waited through, until the two sides meet; there's no shortcut in the data.

## Where the knowledge is

- `docs/REMAINING.md` (round 351): everything still open, in one place and in order: what needs no input, what
  needs the owner, the ideas kept for later. Read it first; docs/FINAL.md is the working list behind it.
- `docs/PLAN.md`: the staged plan and task list for what's left. Its first section ("Where things stand") is the
  working order and the open questions being tracked. Start with it.
- `docs/MODERN.md`, "Modern fixes": the deliberate departures that are on by default (the owner's WoWRevived
  fixes). Marked `MODERN FIX` in the code; don't correct them back to the original.
- `docs/review/PARITY.md`: **the parity detail.** The parity review's three phases, each item ticked with the update that
  did it, and at the end the **Deferred** list (what's still open and why) and the architecture items' status.
- `docs/review/parity/*.md`: the eight reviewers' reports. Each finding has the original's addresses and the engine's
  file:line (line numbers as of update 126).
- `docs/BATTLEMAP.md`, `docs/WARMAP.md`, `docs/FRONTEND.md`, `docs/RESEARCH.md` and `docs/UNITS.md` describe each
  subsystem as the original does it, with addresses. *Provisional* marks anything inferred and not traced.
- `docs/ENGINE-MAP.md` maps the original executable's subsystems. `docs/survey/part01-14.md` is a survey of the whole
  exe. `docs/TASKS.md` and `docs/REVIEW.md` are the older task lists (PARITY.md takes precedence).
  `docs/review/range-*.md` are per-address-range routine reviews.
- `docs/MODERN.md`: the `[Modern]` options, the only deliberate departures.
- `docs/TEXTURES.md` (the battle map's texture packs), `docs/OVERRIDE.md` (PNGs in place of any sprite's frames),
  `docs/CUSTOM.md` (custom campaigns) and MODERN.md "Loose sound files": the rules for the files players and
  modders make. Their players' versions
  are `readme/README-*.txt`, which ship with the release (247): a change to the rules goes in both.
- `docs/TESTING.md` (247): what still needs seeing in play, and what helps a report.
- `docs/PLAYTEST.md` (298): agents playing headless in turns, alone or as a network match's two players.
- `docs/WAVES.md` (317): how the rounds of agents go (reading, playing, sieving, the files).
- `docs/STATESPACE.md` (315): every dimension of the engine as it stands (the picture, the rules, the game, the
  seeds, the files and their padding), and a first version manifest.
- `docs/SKIRMISH.md` (309-310): seeds, skirmishes and random campaigns, records and replays, the editor and save
  editor, the rules fingerprint. `docs/HOOKS.md` (310): the hooks a game gives Sieve (Game Hooks v1), shared with
  ALTEngine.
- `docs/TRAILER.md`: the trailer (first cut at update 230) and how to cut it again with `tools/trailer`; `--frames`
  records a scripted run's every update as pictures.
- Code comments follow the same convention: each routine names the original's address it ports, and says
  *Provisional* where it guesses.

## The three projects (update 314)

WoWEngine is one of three projects the owner means to fit together, all C++20 and SDL3: Potentia's Sieve (exact
archiving and addresses; github.com/Thor110/Potentia) and ALTEngine (Alien Trilogy, 1996, rebuilt;
github.com/Thor110/AlienTrilogyResurrection). The principle: everything is a seed ("seed everything such that saves
and storage is efficient, proper, prim, simple, procedural and straightforward"). WoWEngine's part so far: seeds and
records (docs/SKIRMISH.md) and the spec of the hooks a game gives Sieve (docs/HOOKS.md, "Game Hooks v1", with the
table of which saves the original game loads). How the three fit, the two meanings of "seed" (Sieve's ordering seeds
don't compress; a game's seed does, because the engine rebuilds the state), and the tasks in order are in Potentia's
`Sieve/engine/hooks.md`. Each project keeps its own conventions: here one zip an update; ALTEngine numbered zips
(zip 200 the last) under its HANDOFF.md; Potentia per its Sieve/docs/HANDOFF.md (Claude adds to VOICES.md only what
the owner asks, in its candidates block). All three build on GitHub only when needed (`AUTO_BUILD`, above in 313).

## State after update 311

- **Phase 1 (structure), Phase 2 (high-severity behaviour) and Phase 3 (the rest) of PARITY.md are done.** The
  exceptions are the items listed under "Deferred" there. Each of those needs a missing engine piece (bridges that
  break, a stateful route finder, repair, editor cursor modes) or tracing not yet done (the save's route entry
  bytes, the game's global frame counter).
- Big pieces still missing from the engine as a game (update 231; docs/PLAN.md "Where things stand" is the list
  to work from, docs/TASKS.md is older):
  - network play is in since update 282 (NETWORK.md); a real two-computer test by the owner is next
  - (the route finder runs over updates since PLAN 2.1, refined in 244; the bridges break since PLAN 2.2)
  - parts of the computer player (TASKS.md, Battle AI)
  - the two buildings the game names and never offers (E1, E2); the level and war map editors (F2; the editor and
    save editor are in, 310); network skirmishes (PLAN I6); the civil wars' balance and the
    rest of their list (F1, MODERN.md "The civil wars")

  Repair is in (WARMAP.md "Repair"). A battle is never saved part way in the original (its menu has no save), so
  there is no battle saving to add (PLAN.md, 4.4).
- The trailer, a Shorts version and title cards were made (230, 231; TRAILER.md). A world map mod was drafted
  outside the engine (`WoWEngine-Mods/WorldMap`, its README and DESIGN.md); nothing in the engine reads it.
- **Building on the battle map** is in (239; PLAN.md A10 has what's left). To try it headless on a new Human game
  (Oxford, sector 24, has a construction vehicle and no enemy; the test install's at 640 x 480):
  `--human --open 0x8A --ticks 5 --screenshot b.bmp "wait:10,click:60:230,wait:5,rdown:60:230,wait:20,click:60:272,wait:300,click:42:42,wait:10,rdown:400:300,wait:20,move:400:345,wait:5,rup:400:345,wait:20,click:55:140,wait:5,move:480:110,wait:5,move:482:112,wait:20,click:482:112,wait:30"`
  (View map on Oxford, the vehicle's group icon, its popup's Build, the list's first item, a green spot, placed).
  The texture packs are read (240; docs/TEXTURES.md). To try one: `wowdump --textures <game> <out>` and turn the
  BMPs into PNGs (or take the owner's zip), put them in `build/textures` (the program's folder), set `[Modern]
  "Enhanced assets"=1` in the test install's ini (restore it after) and run without `--no-loose`; `wowdump
  --texcheck <game> <pack>` checks a pack reads back as the game's. A frame with an unchanged pack is the same as
  without. Next: the rest of A10. The version is 0.3.3 (0.3.0 from 269, 0.2.9 before, 0.2.6 from 247).
- **Round 342** (docs only): PLAN I45 (matches of many sides, 1v1 to 4v4 and on, up to 30, bots, their look: each
  side's colour, all alike, a dark look, the factions mixed; the record naming what a match used and where it fell
  back) and I46 (named presets on a slider, research presets first).
- **Round 341** (the engine at update 340): **WoWEngine's own AI**: `Setup::aiDepth` per side (0 the original's,
  untouched; 1-10 its own: the nearest, weakest threat, a share sent growing with the depth, re-planning), `[Modern]
  "Computer player depth"` (in the rules code when not 0), `--arena-depth a,b`, `tools/train_ai.py` (each depth
  against the original's on both sides of the same seeds; first run about even: docs/ARENA.md). A three-agent review
  (docs/review/REVIEW-341.md): cleanups applied (one hue wrap, the walk capture keeping the guns' look counters,
  the tools' made inis removed, comments), the rest listed (FINAL.md A10); the padding maps shown to save nothing
  under a compressor (they're for canonical forms); the assets' round trip test still to write (A11). PLAN I36
  (bots, handicaps on buildings and starting units) and I44 (groups' shared specials; first-person control).
- **Round 340** (docs only; the engine stays at update 339): FINAL.md's remaining lists brought together; PLAN I43
  (new factions, one day); the trailer's note on recolouring and replacing every asset; the rule above.
- **Update 339**: notes only: PLAN I42 (the war map's red-to-green as a slider, set on the minimap), I36 grown (30
  sides' colours, a growing lobby, handicaps for a group or a player as choices in the match's seed and record);
  TRAILER.md's arrows scene (one scene, six to eight pictures, one line, at the end).
- **Update 338**: the retreat arrows' seventh combination, a network match (the Human player's four, red; the games in
  step); `WOWENGINE_DUMP_TICK` (the whole battlefield saved at a tick of any battle); TESTING.md's headless network
  battle brought up to date (Speed control=1). Checked: all 200 of the engine's strings in all five languages. Notes:
  aiming for perfection (above); the trailer's theme (TRAILER.md); scale beyond the original (PLAN I11, I29).
- **Update 337**: the retreat arrows checked in six combinations (both campaigns, both civil wars, a Human and a
  Martian custom campaign): all red for the Humans, purple for the Martians (TESTING.md "Retreat arrows"); two
  developer's settings for such checks: `WOWENGINE_SKIRMISH_START` (a skirmish's battle built from another start
  file) and `WOWENGINE_WALK_DUMP` (the whole battlefield saved); the log names each arrow. PLAN I41 (campaigns'
  versions); MODES.md "The rule of state spaces".
- **Update 336**: each game's own colours (`FrontEnd::gameHue`, `Hue()`, `<save>.colours` beside its saves, a custom
  campaign's from its file; the picker sets the game's in a game, the player's from the main menu); Random colours;
  the main README's WoWEngine section brought up to date (Modern Gameplay, custom campaigns, multiplayer, skirmishes,
  the editors, colours, walk about, saves, the FAQ); PLAN I12 (help pages, a PDF reader, a 3D box) and I10's notes.
  The engine never writes campaign files (the shipped ones can't be changed from the game).
- **Update 335**: a skirmish's record names the typed cheats in force when its battle began (`cheats no-fog
  clear-damage mat`), and a replay plays with the record's, not what's typed now (an unknown cheat refused; the
  rules code takes the ini's Mat only, the typed one being the record's); SKIRMISH.md "Extending the ranges" (the
  rules for adding to any range: its own stream, a version bump when old draws change, Random over the whole range,
  past the original's numbers only behind a warning); MODES.md "Switches, and their smallest form".
- **Update 334**: the look-over: **docs/MODES.md**, every mode (campaign, civil war, custom, skirmish battle and
  random campaign, replay, editor, network match, arena, walk about) against every option (Modern Gameplay, Skip
  briefings, cheats, Mat, the editor, walk about, colours, units to an object, save slots, music, records) as the
  code has them; the lock-down list (cheats in a recorded skirmish first: not in its record); filming and the new
  trailers planned (TRAILER.md "Next"). FINAL.md item 0 and 8.
- **Update 333**: custom campaigns' own colours (`hue humans`, `hue martians`, `hue civil war other side` in the file,
  CUSTOM.md, README-CUSTOM-CAMPAIGNS.txt; used in its battles, the picker's changes included); PLAN I38 (a save's
  scale in its header), I39 (a testing platform: the original, WoWRevived and WoWEngine side by side), I40 (language
  layers); I36 gains joining at random. Checked: a skirmish always has one side defending and one attacking (the
  Side and role row: random, or one of the four pairings), and network skirmishes are still to come (I6).
- **Update 332**: the colour picker (frontend/Colours.cpp; Game Options and the war map's menu, Colours: sliders for
  the Humans, the Martians and a civil war's rivals, their colours shown, the original colours a button away, a
  battle under way recoloured at once (`BattleMap::SetHues`); `ShadeTable::HueTurned`); FINAL.md's list condensed
  ("Now, in order", the automated configuration tests first); PLAN I36 (30 players, one a sector) and I37 (one base
  difficulty).
- **Update 331**: the colours' first step (PLAN I10): `[Colours] "Hue Humans"`, `"Hue Martians"`, `"Hue civil war
  other side"` turn each side's battle map colours (the other side's tables made once for each slot and turn); the
  units-to-a-group warning given its heading; PLAN notes: the picker's design (the war map's minimap panel, every
  kind of side, custom campaigns and online play) and a Depth menu in Modern Gameplay for the deeper sliders. The
  owner's third project after WoWEngine and ALTEngine: *Overboard!* (1997), the three an x, y and z of game state
  spaces (SIEVE-PROJECTS.md).
- **Update 330**: skirmishes past six units to an object ask first (`SkBeyondOriginal`, "Play it anyway"; the command
  line chooses without asking); readme/README-FAQ.txt (questions and answers for players, shipped); PLAN I34 (chains
  of saves) and I35 (pictures scaled without limit; both games in one folder safely); SAVES.md "Chains of saves". The
  owner's encouragement for every game: state-space gaming (each game's settings, seeds, records and saves as its
  own state space).
- **Update 329**: stage 2½'s M2 (`tools/check_music.py`: the music in four modes, all right); stage 3 begun: the
  battle AI made one player for each side it plays (`Setup::aiSides`, side 1 the original's one as before: 8 of 8
  seeds alike), `--skirmish "<line>" --arena <ticks>` (both sides the original's AI, headless, one result line) and
  `tools/arena.py` (seeds across the cores, tabled), a first small baseline (docs/ARENA.md). PLAN I29-I33 (limits
  and the save version as sliders, save scanning and correction, the AI's difficulty, formations and build
  presets, releases and the launchers' updater); I10 says the colour picker isn't built. A5 (London's lorries south
  of Big Ben, not north-east) seen again by the owner in play: still open, needs the original to check against.
- **Update 328**: the music stopped as a skirmish's battle began (the owner, from play): the skirmish now takes the
  briefing's step (its war map's music timer no longer runs under the battle), and a MODERN FIX keeps a map's track
  playing (`[Modern] "Music holds as the original"` keeps the original's hold). docs/FINAL.md: "Now, in order" and
  stage 2½ (music and sound in every mode, M1-M4). The ethos for every option: a modern default, the original's way a
  setting away, and an off switch (the music: Sound's music box, at once).
- **Update 327**: the save bridge (docs/SAVES.md, core/Hooks `ConvertForOriginal`): `--check-save` names each target
  game (WoW.exe and WoW_patched.exe, WoWEngine), `--convert-save <save> <out> [--slot n]` makes a save the original's
  (the engine's header off a tagged custom campaign's, the original's name; a civil war refused; never over a file);
  HOOKS.md made the engine's own. 98 tests.
- **Update 326**: *walk about* (`[Modern] "Walk about"`, F8 on the battle map: the battle paused and walked in first
  person, docs/WALKABOUT.md, src/battlemap/Walk.cpp, README-WALKABOUT.txt; `WOWENGINE_WALK` for renders and films);
  wave 1's records report applied (docs/review/WAVE1.md: the record's version, separator, tick rate, start and
  lines checked, rules compared, `--verify` exit 2 for nothing to check or other rules, and it hears a stop).
- **Update 325**: notes only: the engine aims at its own state space (docs/STATESPACE.md); the last round with a
  Potentia zip; from update 326 WoWEngine-only zips (the shared files' WoWEngine copies still get each round's line).
- **Update 324**: docs/FINAL.md stages 1 and 2: wave 1 of five reading agents and their fixes (docs/review/WAVE1.md:
  seed codes, the skirmish hour, sea-only entries, versions refused, padding maps' names and bounds, the save check's
  header and slots, the manifest's sizes, hooks exit codes, the save editor's faction, the editor's markers and end
  box, the fingerprint's Mat); TASKS.md brought true; `--replay <record> --verify`; `tools/check_records.py` with
  `tests/records/`; `seed_sweep.py --units 1` and `narrow`. 97 tests.
- **Update 323**: **docs/FINAL.md, the final task list** before the big handoff: eight stages needing no input
  (reviews by agents, replay and sieving tools, the arena, the Sieve-to-WoW AI, playing and sieving, skirmishes
  completed, settings screens and the editing suite, round 2 and the handoff), then what needs the owner. Work from
  it in order; PLAN.md and TASKS.md stay the detail.
- **Update 322**: patch notes made by every build: `sieve_notes.py` at the repository's top (the same in all three;
  `versions`, `notes`, `check`) and the workflow's "Patch notes" step (Linux, kept as `patch-notes`); PLAN I27. This
  closes ALTEngine's and Sieve's preparation; next is WoWEngine's final task list before the big handoff.
- **Update 321**: SIEVE-UPDATES.md, the three projects' update log (one line a round, in each top folder; add this
  update's line every round); the other two projects' zips now carry the round's number (`Potentia-update-011-321`);
  PLAN I26 (developer options as personal options, the version lattice).
- **Update 320**: the editing suite laid out with its status (the colour picker isn't built: one constant hue for
  a civil war's other side), crossovers with ALTEngine noted (PLAN I25, SIEVE-PROJECTS.md).
- **Update 319**: the owner's idea of one editor making maps for every engine and version (PLAN F2, Potentia IDEAS
  19.283); SIEVE-PROJECTS.md copied from Potentia's.
- **Update 318**: SIEVE-PROJECTS.md, the shared handoff of the three projects (in each repository's top folder),
  with WoWEngine's remaining work in order (without the owner's input, then needing it); PLAN I24.
- **Update 317**: docs/WAVES.md (the plan for rounds of agents testing and sieving the engine); the owner's
  rotation (two options: top-down a degree at a time, and first person), Sieve AIs, menus by a word and Sieve's pages
  as content noted (PLAN I13, I17, I22, I23). The next round: I21 and I23.
- **Update 316**: the hooks' commands (`--hooks` manifest, `--check-manifest`, `--check-save`, `--padmap`,
  `--export-canonical`, `--expand-canonical`; src/core/Hooks.*), records naming their update and refused beyond
  the build, `--skirmish`, seed sweeps (tools/seed_sweep.py); the update number in CMakeLists.txt (`WOWENGINE_UPDATE`,
  raise it with each update); PLAN I19-I21.
- **Update 315**: docs/STATESPACE.md (every dimension of the engine as it stands, and a first manifest); the zips'
  names fixed for all three projects; the owner's ideas on trimming, rotation and scale noted (PLAN I16-I18).
- **Update 314**: the three projects written up together (this file, "The three projects"; HOOKS.md "Save
  versions and the original game"; Potentia's Sieve/engine/hooks.md; ALTEngine's zip 200).
- **Update 313**: GitHub builds as seldom as possible (the workflow: code changes only, the `AUTO_BUILD` variable "off"
  stops push builds, "Run workflow" always builds, "[skip ci]"); the modern AI option, scaling every way and sieving
  bugs as a layer noted (PLAN I13-I15).
- **Update 312**: the owner's ideas after 311 written down: the colour dimension (each side's colours free to set,
  PLAN I10), version manifests (I11, HOOKS.md), the manuals in the game (I12), attribution (HOOKS.md).
- **Update 311**: the five-agent review's fixes (TESTING.md "The review"), HOOKS.md, the readmes and plan brought up
  to date.
- **Update 310**: the editor (both sides of a single-player game, hotseat or with the computer; H in the editor
  only; the save editor, multiplayer saves while not played), the rules fingerprint (`<save>.rules`), research by
  side (a civil war match fault), records in Game Hooks v1 with checksums and how the battle ended, replays checked
  as they play (HOOKS.md). A five-agent review (code, network, docs, duplication, hooks) and its fixes: a battle
  Build List cancel that diverged in matches, editor battles dropping the other side's orders, replays after a
  partial selection, state leaking between skirmishes and games, seed codes and ini ranges.
- **Update 309**: skirmishes (SKIRMISH.md): one battle or a random campaign from a seed, the result and history,
  records and replays; the lens on the battle's inputs (BATTLEMAP.md); 0x43D4F0 traced.
- **Updates 306-308**: the battle and war map AI reviewed against the listing again; ironclads spread on water;
  leaving players, questions waiting for popups, vehicle room for both match players, a cancelled visit construction
  taken out on both machines; H on the CD Player, Multiplayer, Load Game and Custom Campaigns menus.
- **Update 305**: Doom Slug's two ideas noted (MODERN.md "Ideas from players": custom formations and squad
  sizes; a creative mode to spawn any unit on either side).
- **Update 304**: three of the game's settings that weren't read are: `[Tweak] "Max Slope For Building On"`, `"ISO
  obj col rad mul"`, `[Screen] "Scroll Border"` (docs/review/SETTINGS.md, the audit corrected).
- **Update 303**: a match's visit keeps its vehicles' places too (`MapPlaces`, for both machines) and saves the
  match when it ends (NETWORK.md "Update 303").
- **Update 302**: units keep their battle map places between battles (written back from the battle, cleared on
  going to another sector; MODERN.md); the ini's fog and Time Of Day explained (TESTING.md "Questions from
  players").
- **Update 301**: the civil war joiner's report: "Undefended Sector Lost / captured" by the side looking, not the
  host's; the agent state's battle list without the units hidden in the fog.
- **Update 300**: the agents' review (TESTING.md "The agents' review"): battles out of step in a match from a
  selection's regrouping (now a command, `BattleGroup`; orders name units), questions one at a time with the
  right notes, Y/N in the box, the joining player's view kept over a recovery, `=text` typing; the auto-updater
  noted as an idea (MODERN.md).
- **Update 299**: the agents' pilot match (TESTING.md "The agents' pilot match"): in step throughout; fixed a
  ghost counter after a battle, View map's label, Battle Options on a visit, crossing questions (the later refused,
  its asker told), and the agent mode's notes, question, menus and Build List in the state file.
- **Update 298**: playtesting by agents (docs/PLAYTEST.md): `--agent <folder>` plays headless in turns (a
  picture and a state file each turn, its keys from a file; in a match the two games' turns pair at every 30
  ticks and the match waits for a quiet player), `tools/playtest.sh` starts a pair, PNG pictures (`WritePng`).
  The ironclads the original drops in small sectors noted (MODERN.md "Boats placed on water").
- **Update 297**: boats (and any vehicle group) that the deployment finds no room for are placed one by one, by
  their centre's ground, or a boat at the nearest water, not on land in the map's middle (MODERN.md "Boats placed
  on water"); pre-made civil war starts noted as an idea.
- **Update 296**: the idea of an improved computer player as a Modern Gameplay option noted (MODERN.md "Ideas
  from the owner").
- **Update 295**: building from the war map borrows the other side's preset sites of the same kind for a type the
  sector's list lacks, where the building fits (the battle map's placement test on the sector's landscape;
  MODERN.md "Building from the war map").
- **Update 294**: Modern Gameplay "Building from the war map": a construction vehicle's buildings ordered from the
  war map, each on a free preset site (AI.ojd's), else a box saying to place it by hand (MODERN.md).
- **Update 293**: H on the main menu switches sides; joining a match switches to the side it needs (NETWORK.md
  "Update 293", `FrontEnd::SwitchSide`).
- **Update 292**: after building on a visit (NETWORK.md "Update 292"): the visit state re-sent when it differs, P
  pauses, the joining player's constructions where placed, the battle's Build List closed on leaving.
- **Update 291**: View map in a match paused or not: unpaused it asks for the pause and opens once paused
  (NETWORK.md "Update 291"). Version 0.3.2 (the owner).
- **Update 290**: agreed speed by default; in a paused match the own sector under the mouse offers View map with
  units selected or under the mouse (NETWORK.md "Update 290").
- **Update 289**: the first two-computer match's reports (NETWORK.md "Update 289"): the joining player's moves
  (a checksum false alarm on counters' screen places; routes, the route finder and room by the counter's side;
  selection and shading by the screen's side; each player's own arrival messages and route arrows; one recovery
  a request).
- **Update 288**: the Mac build universal (arm64 + x86_64, `CMAKE_OSX_ARCHITECTURES` in CMakeLists.txt; the workflow
  checks it with lipo); the platforms written down (README.md "Platforms": 64-bit only, Windows / Linux x86-64).
- **Update 287**: GitHub's builds again: NOMINMAX on Windows (wowdump stopped on windows.h's min / max through
  IniStore.h), /fp:contract- dropped (unknown to that MSVC, ignored; /fp:precise contracts nothing), the session test's
  loops wait for the loopback (macOS's runner was slower than its rounds).
- **Update 286**: the network menu's captions the original's (TEXT.ojd 0x3FF, 0x40D, 0x400, 0x40E), four engine
  texts fewer (the owner).
- **Update 285**: a match's question in the game's own box at the bottom (the button or Enter accepts, Escape
  declines; a line with Y / N / Escape while a menu or another box is up; NETWORK.md "Update 285").
- **Update 284**: multiplayer: civil war sides and custom campaigns in Host Game (NETWORK.md "Update 284"); the
  joining player's war map laid out for its side and opened on its own home; Skirmish noted in MODERN.md's ideas.
- **Update 283**: multiplayer: paused visits to a sector's battle map to build (the owner's: the match stays paused
  until both are back on the war map, with notes), the recovery when out of step (the host's war map sent and both
  built again; a battle settled first), and causes of drift fixed (events' effects at once in a match, the pod's
  faction test, the battle popup's Suspend as a command, DetMath atan / asin / tan for the route curves, bridges and
  scenery); clicks no longer stop both clocks; the maps' view goes on while paused (NETWORK.md "Update 283"). The
  version is 0.3.1 (the owner).
- **Update 282**: the network match playable (NETWORK.md "Phases 4 to 7 as built", README-MULTIPLAYER.txt):
  Host / Join / Load Multiplayer Campaign, direct (LAN list) or through wowrelay; the host's start bytes and rules
  (`Settings::SetOverlay`); the match as stages (war map, battle, ...) each with its own lockstep, run by
  `FrontEnd::NetUpdate` (frontend/Multiplayer.cpp); research picks and the battle box as commands; questions (Y /
  N), pause, chat; the war map's owners, slots and battle report by the host's faction, the battle's sim faction
  the host's. Tested with two processes (docs/TESTING.md "Multiplayer": `--host-match`, `--join-match`, `nett:n`,
  `WOWENGINE_MATCH_SEED`): war map, a battle, Auto Resolve agreed, the war map again, relayed too, in step
  throughout. Next: the owner's two-computer test; the desync recovery; custom campaigns as matches.
- **Update 281**: multiplayer Phases 2 and 3 (lockstep, match rules, sockets, link, session, wowrelay) and the
  battle map's view / order sides (NETWORK.md). Next: the war map's view side, then the menus and the match in
  the front end (Phase 4).
- **Update 280**: multiplayer Phase 1 (NETWORK.md): the maps' orders as game::Command, issued and carried out at
  the next update; time a vote per player. The headless script's `=` types digits too.
- **Update 279**: multiplayer Phase 0 done (NETWORK.md: the view's random stream, checksums, `--checksums`,
  core/DetMath.h, no FMA); the main menu's Multiplayer entry and menu (its parts not built yet). Next: Phase 1.
  The determinism check: run a script twice with `--checksums a.txt` / `b.txt` and `cmp`.
- **Update 277**: the network game planned (docs/NETWORK.md; the original's network code and clock read out in
  docs/network/ORIGINAL-NETWORK.md and ORIGINAL-CLOCK.md). Update 278: the owner's answers in (the match options:
  speed and pause set before the match, with an Agreed mode; a relay server from the start, direct connect always;
  mixed systems documented as a known limit) and the task list drawn out (N0.1-N7.4). Next: Phase 0.
- **Update 276**: a building's parts beyond its health taken off at its start (0x48EB0D: buildings go up part by
  part, their unbuilt parts' ground free); civil wars: every research trigger met.
- **Update 275**: the 13 scenarios' author now yereverluvinunclebert.
- **Update 274**: Begin Campaign on the bottom button's plate.
- **Update 273**: the custom briefing's text on the rows' backing (0x3C, stretched with `DrawSpriteTaller`).
- **Update 272**: custom campaigns' `author` key, "Designed by ..." (string 1498) on the briefing; every shipped
  campaign given its author.
- **Update 271**: the shipped campaigns credited (CUSTOM.md); the first three marked as designed by Claude Opus 5.5.
- **Update 270**: briefing narration for custom campaigns (`.briefing.mp3/.ogg/.wav`, dr_mp3 0.7.4 in third_party),
  Auto Resolve Battle (Battle Options' bottom button), and the owner's 14 scenarios made custom campaigns (a
  separate zip, not in the repository: their saves and MP3s are 17 MB).
- **Update 269**: version 0.3.0.
- **Update 268**: CD Music Volume in Sound Control (`[Sound\Volume]` "CD Music", string 1496).
- **Updates 265-267**: the testers' and the owner's bug list (docs/TESTING.md has each). The heat rays (the beam
  quads' +0x26 0x40, missed in the sort) and building after a battle (a lost HQ's base counted gone once its deaths
  are posted) were done in 266, with the two Modern Gameplay options (Enemy bases outlast their HQ, Skip briefings).
  Update 267: an unfinished fence's health from its progress (0x4989F0), so its unbuilt posts are flags (the
  owner's screenshots; likely the "fences act like a building" report too: the unbuilt posts had been real ones). Not
  checked: two other +0x26 writers (0x4984C0 adds 0x30 to +0x1E and 0x40 to +0x26 for some class through its
  vtable; 0x489AE0 adds 4 or copies a parent's), whether the engine keys those objects the same.
- **A lesson from 237**: the war map's constructor moved its `units` argument into the other side's copy and then
  read `units` again, so every counter had frame 0, speed 0 and move class 0 (all looked like lorries and none
  moved). The parity battles didn't see it (a battle reads the table, not the counters). Fixed in 238. A new
  campaign's war map screenshot with the construction vehicles in sectors 12 and 24 is a quick look: their
  counters aren't the lorry's.
- **Update 252**: the engine's strings checked before the testers' build: all 59 in the five languages, only
  Latin-1 characters, every Modern Options and Modern Gameplay row with its tip (id + 20), every id the code uses
  in the table, and `CopyLanguageText` putting them into a scratch Italian install's TEXT.ojd (it rebuilds the file
  from WoWRevived's TEXT-xx.ojd plus every engine string it lacks each time the launcher starts an installed game,
  so an existing install gets new strings). The Modern Gameplay tip (1478) brought up to date (the bridge options).
- **Update 251**: docs only. The note that a vehicle ordered from the battle map is "made at (0, 0)" in the original
  corrected (BATTLEMAP.md "Building on the battle map", PLAN.md A10): it's always finished on the war map, since
  the clock doesn't run with a battle on, as the engine does. Units arriving from another sector deploy at the
  entry point for the sector they came from (core/Deployment.cpp, the game's 158 pairs). The owner is play-testing
  (TESTING.md) after this update: their reports come first.
- **Update 250**: docs only. PLAN.md tidied: "Where things stand" and the order left brought to 249, A10 rewritten
  (all of the original's building is in; left are provisional drawing points, one untraced test, the large view,
  and play), stale boxes ticked, section H for the owner's ideas of 245-249. PLAN.md's top is the list to work from.
- **Update 249**: **Full control on bridges** (`[Modern]` "Bridge control", was "Bridges fire back"; a vehicle's
  bridge link is set from heading for a bridge, 0x493374, and the group's move order leaves such members out,
  0x482F37, dropping the order when all are, 0x482F98: the option counts them; seen with the London lorries ordered
  back mid-crossing); **Bridges stay broken** (MODERN.md: destroyed bridges kept per sector in
  `SaveGame\<save>.bridges`, rebuilt by idle construction vehicles over 96 hours as their last job, the building
  site's flags at a rebuilding bridge's ends; the original rebuilds every bridge at each battle, the sector's scenery
  being reloaded from `dat\<sector>.nsb`); the OBJ notes (keep the structure and order; Blender reorders OBJ unless
  told not to); **the `.mp4`s on Linux and macOS through the ffmpeg program** when installed (`FfmpegMovie.cpp`),
  the `.smk` otherwise. Headless test aids used: a temporary `SDL_Log` of the units' links (removed), a
  `Human.000.bridges` beside the start file (read by `--open 0x8A` runs), a generated `FMV\TITLE.mp4` with
  `--open 0x8038`.
- **Update 248** (still 0.2.6): the main README's section 15 brought up to date; the stereo sounds' round trip
  (the engine reads WoWViewer's old mono-at-44100 export of a stereo sound as stereo; WoWViewer reads SFX.ojd,
  `WoWViewer/SfxTable.cs`, and writes, plays and checks each entry at its rate and channels: *not built here*, no
  .NET); buildings documented as staying as they are, and the `.mp4`s shipping separately until they play on
  macOS and Linux; **the documented WoWRevived.ini** (MODERN.md: `IniStore.h` and `Shared/GameSettings.cs` keep
  comments, `core/SettingsTable.h` has all 209 settings the engine reads, WoWLauncher documents an install's ini,
  `readme/WoWRevived.default.ini` ships, `WOWENGINE_SETTINGS_LOG` records what's read); **OGG** sounds
  (stb_vorbis); **unit models from OBJ / glTF / GLB** (docs/MODELS.md, `core/WofMesh`, `wowdump --obj` and
  `--objcheck`: all 145 WOFs round-trip exactly, and in battle the exported OBJs draw the same to the pixel);
  `readme/THIRD-PARTY.txt`. A fix found on the way: a save that can't be read crashed the engine (its error
  screen had the war map's id, 0x8A, which `ActiveWarMap` took for the war map); it has its own message now.
- **Update 247** (version 0.2.6): custom campaigns' `Campaigns` folder moved to the main folder (definitions and
  start files together; the engine's own examples in `WoWEngine/Campaigns`, a release's at its top level); the
  players' guides `readme/README-OVERRIDE.txt`, `README-CUSTOM-CAMPAIGNS.txt`, `README-TEXTURE-PACKS.txt` and
  `README-SOUNDS.txt`, shipped beside the programs by `make_release.py` (tried on Linux); `docs/TESTING.md`; loose
  sound files (D1, MODERN.md "Loose sound files": `SFX\<name>.wav` / `VOX\HUMAN\<name>.wav`, `core/Wav`,
  `[Sound]` Search Libraries First). The owner's remaining list after this: models and sounds in common formats
  (OGG needs a decoder, stb_vorbis proposed and not yet agreed; units' WOF from OBJ / glTF), then network play
  (A2 / A9) last, as a menu option; and testing everything in TESTING.md.
- **Update 246** did the owner's list from after 245, in their order:
  - **PNG sprite overrides** (docs/OVERRIDE.md): with Enhanced assets on, any `.spr` frame is replaced by a PNG
    beside it, named as WoWViewer exports frames (`<name>_frame_NN.png`, `<name>.png` for one frame), at the
    frame's size or 2, 4 or 8 times it (`Resources::ApplyPngOverride`, `Canvas::DrawColour`). Tried on the main
    menu's button plate (`dat\bigmnbut_frame_00.png` at 704 x 64, `--open 0x90`): drawn in full colour.
  - **Modern Gameplay** menu (0x9004; Game Options and the war map's menu, under Modern Options) with
    **Unlimited building** (MODERN.md "Modern Gameplay": OBJ.ojd's per-sector limit, but the command buildings',
    and the sector's room for new vehicles, not applied to the player's factories) and **Units on bridges fire
    back** (the aim's bridge link test, 0x491123, left out). Neither has been tried in a battle or on a full
    sector yet: worth a play-test.
  - **Custom campaigns** (docs/CUSTOM.md): `Campaigns\*.txt` in the main folder (247), the main menu's "Custom Campaigns", saves
    `SaveGame\Custom.nnn`. Tried headless on the English install: the Highlands Alone Human Civil War and the
    Martian Stranded started, saved, listed and loaded; the test saves were deleted after.
- **Test units** (245): `wowdump --addunit <save> <out> <sector> <type> <list> <dx,dy>` adds a unit of a type (its
  battle units' count, the type's full health) to a sector's list (0 the player's units, 1 the other side's), near
  the first placed object there; OBJ.ojd is read from the save's folder. As `--load 1` with the file as
  SaveGame\Martian.001 (or Human.001).
- **Fences** (243): `wowdump --addfence <save> <out> <sector> <type> <dx0,dy0> <dx1,dy1> <list>` adds a finished
  fence near a sector's command building, for a battle to look at (Human.000's Oxford, sector 24, list 2, then
  `--load 1` and View map on Oxford as in the building recipe). Martian.000 has the Humans' fences in sectors 15-21
  and 30. `wowdump --save` prints each fence's ends.
- **Always check the disassembly** (the owner, update 240): before saying how the original behaves, or building
  on a reading of it, look it up in `/home/user/ida/IDA-Output.txt` (the owner's IDA listing; ask for it if it's
  missing), not the docs' or a summary's word alone. A subagent's trace is a lead, not the answer: check its key
  addresses yourself. Update 239's notes had the war map's hours passing during a battle because a handler that
  forwards them (0x43B6C9) was taken for proof they arrive; the clock can't run in a battle at all (0x41AEA0 ->
  0x43D010). Say *provisional* where it isn't checked.
- Known open questions are in PARITY.md (S6's tree circles, the Deferred list) and under *Provisional* in the docs.
- Things worth a look in play, because they were only checked by reading the disassembly:
  - combat after update 132 (quiet vanishing kills, damage rounding, the firer's sparing)
  - the production icon's blink (no factory in the test saves has a queue)
  - the pod's landing in a Martian-held sector with no command building
  - the forfeit's return to the war map

## Working conventions the owner uses

- **Delivery is a zip per update, not a push.** The owner merges the zips into the repository themselves. Make
  `WoWEngine-update-N.zip` of the files changed against `origin/main`:
  - CRLF line endings
  - patches left out; since update 235 the unit tests (`WoWEngine/tests/`) and the workflow
    (`.github/workflows/wowengine.yml`) go in the zip like the rest (the owner asked for them)
  - binary files (`.ico`, `.spr`, `.dll`, `.ojd` and the like) copied as they are, not given CRLF
  - the parity frames were taken again in update 244: the update order (units the last started first, then the
    groups) moved one London lorry a few pixels and the route's later delivery one Martian minimap dot; both
    checked by eye. A session without the earlier frames takes its own from a run of the two recipes first
  - the parity frames are the same from run to run only because the random seed is the milliseconds since the
    engine started, which is the same few on an idle machine; on a busy one (just after a rebuild, or a
    restart) a run can come out with another seed and a different frame. Run it again before taking a
    difference for a fault
  - a run without `--screenshot` writes the first start's view size into the test install's ini: restore the
    ini afterwards
  - the parity checks are run with `--no-loose` (the game's files only); without it the engine's own `dat`
    and `maps` are used and the pictures differ
  - deleted files left out
  - no `<<<<<<<` markers

  - the zip is made to be extracted over the repository's main directory: its paths start `WoWEngine/`
    (`WoWEngine-update-136.zip/WoWEngine/src/...`)

  Send it over and describe what changed. No patches, no pushing.
  - The next number is **343** (the zips' and the rounds' number); the engine is at update 340.
  - **The engine's update number** (`WOWENGINE_UPDATE` in CMakeLists.txt, the manifest's `update`): raised only when
    the program changes (the owner, round 340). A round of docs, notes or comments alone keeps it, though its zip and
    its line in SIEVE-UPDATES.md take the next number; STATESPACE.md's manifest follows the CMake number.
  - **Aim for perfection** (the owner, update 338): the original's game in every detail, and every new mode, menu and
    option working in every combination with the rest; each new menu and message given all five languages (English,
    French, German, Italian, Spanish: core/EngineText.h, which a test holds to); each change checked in the modes
    it touches (docs/MODES.md), and its patch notes and the trailer's notes kept up with it.
  - **Menus to their specs** (the owner, update 331): every new menu or box is finished as the game's are, its
    heading at the top (`AddHeadingText`), its text, its buttons, its bottom button.
  - **Patch notes** (the owner, update 329): whenever patch notes are written or brought up to date, in any of the
    owner's projects, read the changes they cover first and understand them fully (the code, the docs, what was
    built and what was only noted): never a feature claimed that isn't built, nor one left out that is.
  - **The engine's sovereignty** (the owner, update 329): everything stays modular and dynamic inside the engine's
    own framework; the original's state space first, conversion layers beside it, nothing outside the engine ever
    required. A catalogue such as Sieve may one day attach, as an option a player chooses, never forced.
  - **Syncing the other two repositories** (a lesson of update 320): set local changes aside only while pulling,
    and bring them back unless the owner's commit already has them; a change not yet applied is otherwise lost.
  - **The zips' names** (the owner, updates 315 and 321): `WoWEngine-update-NNN.zip` here; the other two projects'
    `Potentia-update-NNN-RRR.zip` and `ALTEngine-update-NNN-RRR.zip`, numbered on from their own last, RRR this
    update's number. Every round adds its line to SIEVE-UPDATES.md in all three. The owner means
    these numbers to go into each project's version manifest (docs/STATESPACE.md, HOOKS.md), tying every save,
    record and build to the update it came from.
  - The start files are the same on every release's disc. The owner's testing folder had a day-old pair (the
    game's slot 0 save overwrites them, docs/ODDITIES.md): frames from updates 157 to 159 were taken from that
    state, kept in the scratch notes as the owner's pair. The test install uses the discs'.
  - A checking build finds memory faults the ordinary one hides: configure a second build folder with
    `-DCMAKE_CXX_FLAGS="-fsanitize=address,undefined -fno-omit-frame-pointer"` and run the recipes on it
    (about three minutes to build, runs some ten times slower).
  - The script's `click` on the speed slider (`down:590:30,wait:2,up:590:30` in a Martian game) starts the clock
    as the mouse does; a digit does it the keyboard's way.
  - The log file, with its CRASH and STALL lines, stays in for release (the owner, update 176): don't take it
    out as debugging.
  - To try a view size here: copy `WoWEngine/dat/extra` into the test install's `DAT`, add `[Screen]` `Size=1024,768`
    to its `WoWRevived.ini`, and take a screenshot of a menu (`--open 0x3EF` is Display Settings). Put both back
    after: the parity checks are at 640 x 480 with the game's own files. A screenshot run never writes the size.
  - WoWEngine.log's own lines to look for in a report from the owner: `CRASH:` (a fault, with what the
    engine was doing) and `STALL:` (the main loop stopped for 5 s). Neither can be built or run here on the
    Windows side, so a compile error in `main.cpp`'s `_WIN32` parts is possible: ask.
  - Frames from the owner: check they were taken with WoWRevived's **Enhanced Assets off** before chasing a
    difference in a sprite's pixels (update 158 lost time to this).
  - Work only in `WoWEngine/`. For a file format, `WoWViewer/` has the owner's own readers in C#.
  - Commit locally but don't push unless asked; a stop hook may ask to push, and the owner's answer has been no.
- At the start of each update, merge `origin/main` (the owner's merged copy) first.
- Each update:
  1. Implement.
  2. Build and run both test battles headless.
  3. Update the docs: tick PARITY.md with the update number, and add notes to the subsystem doc.
  4. Commit.
- Docs style: plain prose, the original's addresses in brackets, *Provisional* for anything not traced, no
  marketing. Code comments the same.
- The owner reports bugs seen in play (a black move marker, units behind bridges, the map seen loading in layers).
  Those have been the most valuable leads: check them against the disassembly first.

## Suggested next steps

1. The owner's list (update 243), what's left: **each special order tried in a battle.** Begun in 245: with
   `wowdump --addunit` (below) three Martian type 66 (Black Dust) in Martian.000's sector 3, their popup offers
   Black Dust in Force Fire's row, as the original lays the specials out; ordered onto a point, the group finds a
   route (21 nodes) and sets off, but in 1000 updates no gas is seen at the point and the group isn't seen
   arriving. To look at next: whether they arrive, and the special's fire mode at the target (Weapons.cpp
   `GroupOrder` / `GunTick`, BATTLEMAP.md "The modes and specials"). Done: fences (243), vehicles from the battle
   map (243, closed), the update order, the route finder's poll and the tree circles (244), the settings audit
   and the battle AI's notes (245: docs/review/SETTINGS.md; the AI's specials and Engage were in already). The
   bridges already break (PLAN 2.2), the repair icon and the counters' pips are in, and the original has no
   battle saving.
2. If the owner can play-test, ask what looks or behaves differently from the original; that has found more than
   reading has.
