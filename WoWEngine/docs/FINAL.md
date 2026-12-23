# WoWEngine's final task list (before the big handoff; drawn up in update 323)

The owner, after round 322: "prepare the final wowengine task list now, get and plan for as much as you can do
including multi agent reviews, training the new sieve to wow AI and everything you can fit into the upcoming task
list until you need input." This is that list. It replaces the order in SIEVE-PROJECTS.md "WoWEngine: what remains"
(which now points here) and gathers PLAN.md's open items (A5-A7, E1-E2, H5, I6-I27) and TASKS.md's 19 unticked lines
into one order. Every stage is one or more updates; each update keeps the rules: tests and a seed sweep before the
zip, a line in SIEVE-UPDATES.md, the zips numbered as HANDOFF.md says, nothing pushed.

What the session has to work with (checked in update 323): the engine builds and its 94 unit tests pass; the game's
files are installed in the session's container, so headless battles, skirmishes and sweeps run here; Python with
numpy is there for the training; four processor cores. The battle map's computer player (`BattleMap::Ai*`, from
0x445010-0x445D60) plays one side only today, so an arena needs it able to play either side, or both.

Each item says what it is, when it counts as done, and how it's checked. **[agents]** marks work given to a wave of
agents (docs/WAVES.md: they report, the session fixes).

## Progress

- **Update 324**: stage 1's wave 1 (five readers; four reports applied: skirmishes, hooks, the editor, TASKS/PLAN;
  the records reader's next), the docs brought true (HOOKS.md, SKIRMISH.md, STATESPACE.md, TASKS.md: ten lines ticked,
  five reworded); stage 2 done (`--replay --verify`, `tools/check_records.py` and `tests/records/`, `seed_sweep.py
  narrow`). Findings and fixes: docs/review/WAVE1.md.
- **Update 326**: wave 1's fifth report (records and replays) applied; and, at the owner's asking, a first step of
  first-person play: *walk about* (docs/WALKABOUT.md; renders and a film made with it).
- **Update 327**: the save bridge (docs/SAVES.md: saves stay the original's form; `--check-save` names each target
  game, `--convert-save` makes a save the original's); the hooks doc made the engine's own.
- **Update 328**: the owner's report from play: the music stopped as a skirmish's battle began. Fixed (stage 2½
  below, item M1); the remaining list set out from there.
- **Update 329**: M2 done; stage 3 begun: the AI on either side or both, `--arena` and `tools/arena.py`, a first
  small baseline (docs/ARENA.md); the owner's notes as PLAN I29-I33.
- **Update 330**: the warning past six units to an object; a FAQ for players; PLAN I34-I35.
- **Update 332**: the colour picker built (Game Options, Colours: a slider for each kind of side, its colours shown,
  the original colours a button away, a battle under way recoloured at once); the list condensed ("Now, in order").
- **Update 382** (round 389): the earths' and maps' state space counted (`core/StateSpace.h`, `wowdump --statespace`,
  the earth editor's Files menu, STATESPACE.md "The earths' space" with today's ceilings in the variables); the 3D
  buildings' plan in task 43.
- **Update 381** (round 388, phase 1): the war map editor's border drag (`CmdEarthBorder`) and merge (M,
  `CmdEarthMerge`); docs/LENS.md (the lens both ways, side by side with the original, the trailer's lines, hand-made
  pictures beside seeds); README section 15's lens paragraph.
- **Update 380** (round 387, phase 0): the save editor's object menu and group lens (`EditObjectMenu`, `[Editor]
  "Most to a group"`, a test); `[Modern] "Side swap"`; the original-game-only master switch (`[Modern] "Modern
  options"`, `ModernOn`, Presets' The original game only, Game Options' one button); the owner's WoWViewer and tools
  folder notes. wowtests 112.
- **Update 379** (round 386, phase 0): the save bridge splits groups past the original's 5 into groups it knows,
  every unit kept (`hooks::SplitLargeGroups`, `--convert-save --group-most n`, a test); the owner's constrain-to-the-
  original and Sieve notes (TASKLIST 0k-0m). wowtests 111.
- **Update 378** (round 385): the Keys screen by groups, nine rows a page, as many pages as keys (Keys.cpp); the
  battle map editor's and the war map editor's keys bindable (`KeyActions(group)`, `BoundKey(key, group)`,
  `BattleMap::EditorOn`); mouse middle / side and game pad buttons as keys (`core/InputNames.h`, main.cpp,
  SDL_INIT_GAMEPAD); the new keys in the settings table; the owner's keys, formations and absorbing notes.
- **Update 377** (round 384): WoW Human Game and WoW Martian Game shortcuts in the release; WoWEngine.log's
  "Started with:" and "Side at the start:"; the original's earth previewed in the earth editor (its 30 sectors in
  colours, `OriginalEarthPreview`), its Sectors row stepping to and from it, its Skirmish Earth row; the player's
  report, save swap and network notes (TASKLIST.md phase 0).
- **Update 376** (round 383): jelly drag (J), islands raised under a point dragged to sea and given wholly to it,
  `landpull=` (L), Shift+wheel a side, `Geography::points`; Restore's Keep chain as a menu (Presets); two tests.
  wowtests 110.
- **Update 375** (round 382): sectors' pull (`grow=`, the war map editor's wheel; a test); Restore every setting
  (Presets, two clicks; `Settings::RestoreDefaults`, `[Restore] Keep`; IniStore's `Values` and `Path`); the
  owner's living borders, roads and 3D buildings notes (TASKLIST.md phase 6b). wowtests 109.
- **Update 374** (round 381): WoWRevived.ini made and documented by the game too when it's missing (no
  WoWRevived.default.ini shipped any more; its test now checks the table makes the same file twice); the
  WoWInstaller shortcut (.cmd / .command / .sh) in the release, taken away by the launcher once installed;
  docs/TASKLIST.md, everything open in phases.
- **Update 373** (rounds 379-380): the war map editor (double click to open; drag, add, cut, size, shape, R reset, N new seed, H, undo through a history of 500
  lines; `cut=` in the line); the layered war map look and its two Modern options (the Martians' on); the earth
  editor's Size row (width and height as one, so it fits 640 x 480); "Custom:" in red (Button::warn); checked with
  the agent; the owner's round 379 notes.
- **Update 372** (round 378): fractals (docs/FRACTALS.md): core/Fractal reads Sieve's `sieve-fractal-v1`-`v6`
  (Sieve 0.13.80, Potentia e4a26f9) and draws a field; the 197 charted rulesets as WoWEngine\Fractals templates
  (shipped by make_release); the earth's `fractal=`, `fpower=`, `fuse=` (land, sea, borders) and the earth editor's
  rows; the battle map editor's F and G; `wowdump --fractal` and `--fractal-sheet`; the earth editor's files on a
  menu of their own (it fits 640 x 480 again); the owner's round 378 notes and tasks X10-X13. wowtests 108.
- **Update 371** (round 376): Pack for the original game (the earth editor, `wowdump --package`): the 30 sectors'
  made battle maps, their mini-maps (`EncodeSprite`) and their scenery kept off the new water (`WriteScenery`) in a
  rebuilt MAPS.WoW (`WriteKat`) the original reads; core/Package shared with the Multiverse battles; red notes past
  the original's limits; ENGINE_LIMITS.md's scenery, war map and map-maker sections; the owner's round 376 notes in
  MULTIVERSE.md. wowtests 107.
- **Update 370** (round 375): the earth editor's moves (a sector's middle put by a click, the borders formed again,
  moves= in the line, Backspace undoes); the save editor opens Multiverse saves and the earth editor, the earth
  editor's E the save editor; the owner's map editor notes. Checked: an earth with two moves drawn beside its
  original; the save editor's menu fits; full checks unchanged.
- **Update 369** (round 374): the battle map editor's ground tools (raise, lower, flatten, water, a pod at the
  mouse), the map's patches made again from its own ground (an original kept as it looks), kept with the save as
  <save>.groundNN. Checked: land04 rebuilt aligned against itself; full checks unchanged.
- **Update 368** (round 373): the editor's builds at once (for ever back to 3 there); made battle maps' own
  mini-maps and pixel shores; seeds kept (a made map's from the earth's line and its sector); Ctrl+C, Ctrl+X, Ctrl+V
  in every text box; the owner's task list X1-X6 (docs/MULTIVERSE.md). Checked: a battle on a made sector 5 with its
  own mini-map; full checks unchanged.
- **Update 367** (round 372, the owner: "go ahead with the battle maps"): battle maps made from numbers (core/LandMaker:
  the CLS with its patches, the ATM, the ground painted from the borrowed map's), behind the seed line's lands=1 and
  the earth editor's Battle maps row; README section 15 brought up to date (Leave area, Constant the default); the
  Discord list (docs/DISCORD.md). Checked: land04 rebuilt from its own heights drawn; a made 181 and 251 land drawn;
  a battle in a made sector 5 (mv05.cls); wowtests' landmaker test; full checks unchanged.
- **Update 366** (round 371, the owner: "much more distributed islands and larger maps ... watch it grow shrink and
  move"): the earth's shape in the seed line (width, height, land, islands, rough), islands joined by sea, war maps of
  any size with the mini-map fitting the whole earth, the earth editor (live preview on its own thread, the wheel
  through seeds and settings, Play, Dump the seed, Dump as a mod, Seed files). Checked: earths of islands 40-80 and
  3600 x 2000 / 4000 x 1200 drawn; a 24-sector 3600 x 2000 archipelago played on both sides; the editor's picture,
  a seed step, both dumps; wowtests' islands test; full checks unchanged.
- **Updates 364-365** (rounds 369-370, the owner: "procedurally generating different earths from the multiverse in essence,
  with from 30-seedmax sectors or maybe even go as low as 2"; docs/MULTIVERSE.md "Where it stands"): the war map's
  tables made one Geography (the original's by default, so the regular game reads exactly what it did: the full
  checks unchanged), a generator of earths of 2-30 sectors from a seed (land, jagged borders, coasts, waypoints,
  links, homes, names), their war map pictures painted in the game's colours, Skirmish's third kind Experimental:
  Multiverse with a Sectors row, battles on the original's battle maps each sector borrows (entry points turned to
  the same side), saves in GameSave\Multiverse.nnn with the settings line beside each and the two folders'
  README.txt, Resume a Multiverse game. Checked: earths of 3, 7, 8, 12 and 30 sectors drawn; a 12-sector game
  started, saved, loaded back the same; a battle in an 8-sector earth's sector 5 fought on sector 4's land
  (`WOWENGINE_MULTIVERSE_BATTLE`); the Skirmish menu fits 640 x 480; wowtests' multiverse test. Then (the same
  round, the owner: "look better with patterns", "resets everything to be as if it was the original game ... bound
  such that any new options automatically find their place by type"): the earth painted from the side's own map in
  blocks chosen by height; Game Options, Presets (As the original game, WoW Engine's defaults, Every modern option
  on), by each setting's type (settingstable::PresetValue, tested over the whole table).
- **Update 363** (round 367, the owner: "make sure mod folders accept almost any format ... splash screen movies and
  images ... shortcuts to the engine with -modname", and "isn't flac the best and simple to implement"): mods reach
  the movies (FMV, FMV-Human, FMV-Martian: MP4 or SMK) and the music (Music-Human, Music-Martian), GameFiles::Overlaid;
  the music is found by `Music::Find` in every format, each mod's folder first, WAV streamed and the rest decoded into
  memory (`Music::PlayDecoded`); FLAC read everywhere sounds are (dr_flac v0.13.5, `DecodeFlac`, told from "fLaC"),
  and loose sounds take MP3 too (all through `DecodeAudio`); `--mod <folder>` (any number) starts with those mods in
  place of [Mods] Enabled. The splash pictures and backdrops were already sprites a mod's dat folder replaces.
  Checked headless: a mod's RAGELOGO.mp4 played, its OGG war map track and its FLAC battle track (20 s in place of
  the game's 297 s); wowtests' FLAC decode and loose FLAC through a mod's SFX.
- **Update 362** (round 366, the owner: "a mods folder too and mods menu to load in and out of mods that change up
  the entire game"): Mods in the main folder, each mod a folder laid out as the reskin dump (dat, MAPS, SFX, VOX,
  TEXTURES) with an optional mod.txt; Game Options (from the main menu), Mods turns each on or off ([Mods] Enabled),
  used from the next start: each on mod's folder looked in before every other (GameFiles::AddOverlayFirst, the first
  listed first), its TEXTURES first in the texture pack (TexturePack::Add), and its sprite pictures and textures used
  without Enhanced assets. README-MODS.txt, shipped; README-RESKIN.txt points to it. Checked: a test mod's main menu
  backdrop shown with Enhanced assets off, gone with the mod off; Game Options fits 640 x 480 with its new row.
- **Update 361** (round 365, the owner: "a dump for reskin option which dumps all the game's content in the form it
  needs to be overridden", and real time as the multiplayer default): the Colours model page's **Dump the game for
  reskinning** writes "Reskin dump" in the main folder (about 12 seconds, 4,657 files, 380 MB): dat\ (every file of
  Dat.wow, and every sprite's frames as the PNG overrides take them), MAPS\ (every file of MAPS.WoW), TEXTURES\ (the
  model textures as a texture pack of paletted PNGs: wowdump --texcheck, 484 the same, 0 differ), SFX\ and VOX\ (610
  sounds as the loose WAVs), and README-RESKIN.txt (each folder's readme, a campaign's own reskin). core/Export holds
  the exporters, wowdump --textures among their users. New matches' speed rule is Constant by default ([Multiplayer]
  "Speed control" 4, speed 5); wowdump has WoWViewer's icon on Windows, as wowrelay.
- **Update 360** (round 364, the task list's C1): the Colours menu's **See them on their models**: a page with the
  Human Command Post and construction vehicle and the Martian Communications Centre and construction unit, each
  drawn once by the battle renderer in a hidden battle (as the preview battle is made; the unit alone, its parts
  with it, cut out of the ground: `BattleMap::CutOut`) and turned live per pixel as the battle's tables turn theirs;
  Preset, Random and See them in a battle on the page; fits 640 x 480. And the many-sides mode, when it comes, named
  "Experimental:" in the menus (the owner: a one-off option, not recommended).
- **Update 359** (round 363, the owner: the colours seen before a game): the Colours menu's **See them in a battle**
  starts a short skirmish (the player's side holding a fortress on sector 12 at noon, a small force coming), its
  Escape menu has **Colours** (in every battle now), changes show at once and are the player's own, and leaving
  comes back to the Colours menu with no history line or record.
- **Update 358** (round 362, the owner: "the regular campaign doesn't use the different colours ... unless specifically
  instructed to"): the Human and Martian campaigns are in the original colours unless the Colours menu's new
  **Campaigns: these colours too** is set ([Colours] "In campaigns", off by default); colours chosen in a game, or a
  custom campaign's own, still apply to it, and the civil wars, skirmishes and network matches use the player's.
  And presets ("a band of decent presets"): the menu's Preset row steps through The original colours, Dusk (the
  owner's 200 and 90), Desert, Arctic, Royal, Forest and Ember, each photographed in a skirmish attacking and
  defending, units and buildings, and adjusted so the two sides stay easy to tell apart.
- **Update 357** (round 361, the owner): **Constant** speed for network matches (the host's speed, 1-10, the whole
  match, nobody's change taking); the battle map's Escape menu says **Leave area** (back to the war map) when no
  battle is on, Auto Resolve only for a battle; and a preview of many sides: `WoWEngine <game> --sides-preview
  <folder>` draws the war map and mini-map with each sector in its side's colour (30 sides, 2 players and 28 bots,
  the original two, all alike, a dark look; PLAN I36, I42).
- **Update 356** (round 359, players' reports): a builder moved with other units or made part of a battle group lost
  Build (and its Build List closed at once) until the battle map was opened again: Build now follows the unit's own
  war map object, as the game's +0x48 does, not the group's (a group made on the battle map has none). And the
  computer's factories stacked on one spot: an upgrade researched changes its factories' type where they stand, and
  the engine matched a site to its building by the exact type, so the site read as free and a new factory was ordered
  onto it; now by the base type, as the game's link to its site outlasts the type changing. Reproduced headless (a
  level 1 factory on its upgraded level 2 in sector 3) and gone with the fix; the log names any two of the computer's
  constructions on one point. README section 15 brought up to date.
- **Update 355** (round 357, the owner: "make the invading forces stronger ... more options ... defaults should
  also offer stronger invading forces"): the skirmish's More choices page: the attackers' strength (100-400% of the
  forces' size, 200% by default), the defenders' units (0-150%), where the attack comes from, the units per counter;
  past the sector's room for counters, each counter stands for more units. Settings line v2 (`attack=`,
  `garrison=`); every v1 line, record and seed plays as before. Measured in the arena (docs/ARENA.md).
- **Update 354** (round 356, the owner): campaigns made from the menus: the save editor's **Make a campaign** (a
  preface, a start from either side's start file or a random map from a seed), edited in the editor, then **Save as
  a campaign** in the war map's menu writing `Campaigns\<name>.000` and `<name>.txt`. The editing suite's planned
  pieces done (a civil war's save as a campaign to come).
- **Update 353** (round 355): the save editor on the battle map: Delete takes the selected units off, Insert moves
  the selected vehicles to the mouse; both kept in the save. The editor's war map and battle map editing done.
- **Update 352** (round 354): the save editor's rest on the war map: constructions and resources added (finished)
  as well as units, through the game's own object maker; Edit the game: the date, each side's research.
- **Update 351** (round 353, the owner: "a proper save editor"): the editor shows every side's counters; the save
  editor lists both sides' saves with a new save for each; a line on the war map saying which side is ordered; Edit
  sector from the right-click popup (the holder, objects removed, units added), each edit through the save itself.
- **Update 350** (round 352, worked as a task list): the Keys screen (Game Options, Keys: every map key shown and
  changed, PLAN I9); four of the review's cleanups (A10: 2, 4, 8, 9); M3 looked at (left by ear); a first step of
  the AI's fighting measured (focus fire, ARENA.md); crowded battles' bucket lists set aside (exactness).
- **Update 349** (round 351): A11, the assets' round trip, done (every archive rebuilt byte for byte, every
  compressed entry compressed again the same; the archives' last unknown, a 32-byte label before each entry, found);
  docs/REMAINING.md, everything still open in one place.
- **Update 348** (round 350): A4 on: three variants of WoWEngine's own planner measured against the original's
  (holding back, the nearest threat, both): none better; the battles are decided in the groups' fighting, the next
  step (ARENA.md "Variants").
- **Update 347** (round 349): the menus' backings square but for the last row (the owner); the save editor's new
  save from the start; a game string a copy lacks taken from the engine's own (Credits).
- **Update 346** (round 348): every menu's description on a darkened panel (the owner: as the custom campaign's
  briefing); A4 begun: the arena's long run (72 battles of five minutes: still about even, ARENA.md).
- **Update 345** (round 347): A3, one base difficulty (PLAN I37): Modern Gameplay, Difficulty, five steps, the
  original's in the middle; the computer's side's Enemy modifiers scaled; skirmishes and their records take it; in
  the configuration tests (each end replayed, the hardest playing differently, the original's unchanged).
- **Update 344** (round 346): A2, the rest of the lock-down list: limits timed in the arena (`tools/check_limits.py`;
  the look ahead's and the steering's searches made one pass, the same answers: 6 to an object now at the game's own
  speed, twice what it was; ARENA.md "Limits"),
  modes started from modes (each as fresh), a refused record's reason on screen in five languages; the
  configuration tests at 92 checks.
- **Update 343** (round 345): A1 finished: the configuration tests grown to 83 cases with a match of two engines
  (the rules in play now logged on both, the host's), research's scaling and the editor; found by them: the editor's
  command was refused in a match only, its rows hidden in a skirmish too, now refused in both with the reason logged.
  MODES.md's lock-down item 3 (the match's options) done with them.
- **Update 342** (round 344): the computer player in the menus (Modern Gameplay, Computer player: the original's a
  toggle, the bottom of the scale, the depth a slider after it), its own menu so every menu fits (checked at
  640 x 480 and 1024 x 768); the rule for menus as categories (PLAN I50); The default settings in Modern Gameplay,
  presets as a series (I51); alliances in games of many sides noted (I36).
- **Update 341** (round 343): **the configuration tests** (A1, `tools/check_config.py`: 72 cases, all right; the
  possibility space in STATESPACE.md); found and fixed by them: `--verify` said a record ending on a checksum's tick
  differed when every checksum agreed. **London's lorries (the owner's long-noted bug, PLAN A5) narrowed to one
  check** by a deployment trace. Colours a degree a step and "Every side alike"; PLAN I47-I49.
- **Update 337**: the retreat arrows checked in six combinations, all right; PLAN I41.
- **Round 342** (docs only): PLAN I45-I46.
- **Round 341** (the engine at update 340): WoWEngine's own AI built (a depth for each side, 0 the original's) and
  trained in the arena (about even with the original's so far, ARENA.md); a review of three agents
  (docs/review/REVIEW-341.md) and its safe cleanups applied; the rest of its list as A10-A12; PLAN I36 and I44.
- **Round 340** (docs only, so the engine's update number stays 339): the remaining lists brought together ("Now, in
  order"); PLAN I43; the trailer's assets note.
- **Update 338**: a seventh, a network match; the engine's strings all in five languages (checked); aiming for
  perfection written into the handoff; the trailer's theme noted.
- **Update 336**: each game's own colours kept beside its saves (a custom campaign's from its file), Random colours;
  the main README brought up to date.
- **Update 335**: the lock-down list's first item: a skirmish's record names the typed cheats it was played with,
  and its replay plays with them (an unknown one refused); SKIRMISH.md "Extending the ranges"; MODES.md "Switches".
- **Update 334**: the look-over: docs/MODES.md (every mode against every option, from the code), the lock-down list
  (item 0 below), filming and the trailers planned.
- **Update 333**: custom campaigns' own colours; PLAN I38-I40 noted.
- **Update 331**: stage 7's colours begun: each side's hue a setting (item 20's first step); the picker's design
  noted (PLAN I10).

## Now, in order (the remaining lists, brought together in round 340)

(Round 351: docs/REMAINING.md gathers everything still open, here and in PLAN, TASKS, MODES and ARENA, in one place.)

Done since the list began (updates 324-339): wave 1 and its fixes; the replay tools; walk about; the save bridge; the
music in every mode; the AI on either side and the arena; the warning past six units; the colour picker, each game's
own colours and random colours; custom campaigns' colours; the cheats kept in records; the modes against the options
(MODES.md); the retreat arrows checked in seven combinations; the main README brought up to date. What's left:

**Kept in view: London's lorries** (the owner's long-noted bug, PLAN A5): a new Human campaign's five lorries
start south of Big Ben in the engine, north-east of it in the original. Update 341 narrowed it to one check
(Westminster Bridge's last segment missing the fourth lorry by 3 units); the configuration tests watch it on every
run, and a frame of the original or a reading of that check settles it.

**A. To finish and lock down (no input needed)**
1. **The automated configuration tests** (*done in update 343*, `tools/check_config.py`, 83 cases: the skirmish
   settings, research's scaling with the generation, the Modern switches, the colours, briefings both ways, replays,
   the start files, walk about and the editor forbidden and allowed, cheats in a skirmish, a match of two engines
   (in step, the host's rules on both, each player's colours, F8 and cheats doing nothing), London watched. *Left*:
   the Martian side's retreat arrows in a match, which wait for network skirmishes (item 6), as no battle a script
   reaches gives the Martians a neighbouring sector): every skirmish setting, each Modern Gameplay option, the colours,
   briefings on and off, replays, music, headless, each mode's forbidden options checked as forbidden (MODES.md);
   research's scaling in skirmishes checked on the way; then campaigns' and civil wars' start files. The Martian
   side's retreat arrows in a network match added to them.
2. **The rest of the lock-down list** (MODES.md 3-6; *done in updates 343-344*): a match's options with two engines;
   limits in the arena (timed: docs/ARENA.md "Limits"); modes started from modes; every refusal saying why.
3. *Done in update 345*: **One base difficulty** (PLAN I37), easy to find, skirmishes taking it too.
4. **The arena's long runs**, then **WoWEngine's own AI** (rules, then a small trained one), toward Easy, Medium and
   Hard (PLAN I31).
5. **Agents playing every mode**, their records and the arena's replayed on each build.
6. **Network skirmishes**; civil war pairings, boats, war map records; the save bridge in the launchers.
7. *Done in updates 350-354*: **The keyboard shortcuts screen**; the editing suite (placing and removing units,
   making campaigns from the menus). Left: walk about's next steps; the colour picker's next (the war map's colours, a texture pack's, presets).
8. **Round 2 of the reading wave**; the player readmes in all five languages; then the big handoff.
9. **Filming, then the trailers** (last; MODES.md, TRAILER.md).

10. **The review's cleanups left** (docs/review/REVIEW-341.md, nine low-risk items: the record header from the
    manifest, the colour keys in one table, walk about's movement, one file reader and text helpers, the save checks,
    the tools' shared setup, the headless loops, the AI's small searches, the cheat and end names).
11. *Done in update 349*: **The assets' round trip** (`wowdump --roundtrip <game>`; Dat.wow, MAPS.WoW and sfx.wow
    rebuilt byte for byte, all 1,043 FFUH entries compressed again to the same bytes): every archive entry decoded and encoded again, each
    archive rebuilt and its hash compared, skipping without the game's files).
12. **WoWEngine's own AI, on**: longer and wider training runs (ARENA.md), the choices improved from the records, then
    small trained models (Easy, Medium, Hard) kept light for the release, larger beyond.

**B. Needing the owner**: play-tests (TESTING.md: colours in custom campaigns, music, the editor, network play);
Windows checks; the original game's acceptance of files (more than five units to an object among them); decisions
(the AI's next step, accessibility, menus by the player, a release number); frames of the original (London's
lorries, PLAN A5).

**C. Ideas kept for later (PLAN I-items, not planned work)**: up to 30 players with their colours, a growing lobby and
handicaps (I36: "Risk for The War of the Worlds"); the war map's colours as sliders (I42); limits and save versions
as sliders behind a Depth menu (I29, I38); campaigns' versions (I41); languages as layers (I40); a side-by-side
testing platform (I39); matches of many sides and their looks (I45); named presets on a slider (I46); scaling
pictures without limit (I35); chains of saves (I34); formations and build presets
(I32); releases and the launchers' updater (I33); new factions (I43).

## Stage 2½: music and sound in every mode (update 328)

The owner: "the music is supposed to play during skirmishes and battles on the battle map throughout the game's many
now available modes." The ethos, kept for every mode to come: the music plays throughout by default, the original's
own way is kept behind a setting, and **the music can always be turned straight off** (Sound, the music box: it acts
at once). Every option of this engine works so: a modern default, the original's way one setting away, and an off
switch.

- [x] **M1** (update 328) *The music stopped as a skirmish's battle began.* Two causes. The skirmish went into its
  briefing without the step a campaign's battle takes (BriefingTransition), so the war map's music timer, set as the
  war map was made, ran on under the battle and its step, finding the battle's track playing, stopped it and held
  the music off for good. And the original's own hold: any music step that finds a track playing stops it, and
  nothing plays until the map changes (a resume from the battle's menu did it). Fixed: the skirmish takes the
  briefing's step; and a MODERN FIX (on by default): a map's own track playing is left to play, the step coming back
  as it ends, and entering a battle moves on to the battle's tracks at once. `[Modern] "Music holds as the original"
  = 1` keeps the original's way. Tried headless: the battle's track 4 plays from the start and on through the menu
  (before: stopped, and no music after the menu).
- [x] **M2** (update 329: `tools/check_music.py`, four modes a script reaches: a skirmish with and without its briefing,
  the battle's menu and back, a replay: all right; the rest are M4's) *Music in every mode, checked headless*: a script that plays each mode for a few minutes and reads the
  log's tracks: a campaign's battle (each side), a civil war's, a custom campaign's, a skirmish (battle and random
  campaign), a replay, the editor, a network match's battle (two engines), walk about, Auto Resolve and back to the
  war map; each the right tracks, playing throughout, and the war map's after. Kept as a test where the game's files
  are (as tools/check_records.py).
- [ ] **M3** (update 350: the CD player's music carrying over and Music playback out of focus are settings already,
  `CD Player Music Continues` and `CD-Focus`; the briefing's sound fades over 120 ticks as the battle starts; what's
  left is by ear, the owner's with M4) *Sound across the modes*: the briefing's sound fading as the battle starts, the battle's ambient and
  speech in skirmishes and replays (a replay's selections speak as the player's did), the music's volume and the CD
  player's carrying over (`CD Player Music Continues`), the window out of focus (`CD-Focus`).
- [ ] **M4** *The owner's check in play* (TESTING.md): a skirmish with briefings on and off, the music playing
  throughout, and through the Escape menu.

## Stage 1: look everything over (no input)

1. **Wave 1, reading** [agents]: five readers, one system each, against the code, the listing and the docs:
   skirmishes and seeds (core/Skirmish, warmap/Skirmish, frontend/Skirmish); records and replays (BattleMap's
   Record/PlayBack, checksums); the editor and save editor (frontend/Editor, both-sides play); the hooks' commands
   (core/Hooks, main.cpp); and the shared files and build (sieve_notes.py, the workflow, make_release.py). Done when
   every finding is fixed or answered in docs/review/, each fix with a test or a kept record.
2. **TASKS.md and PLAN.md brought true** [agents]: one reader checks each of TASKS.md's 19 unticked lines and PLAN's
   open items against the code (several look done: playback recordings, the players and their commands, the network
   game); ticked, reworded or moved here. Done when every open line is open in fact.
3. **Docs against the code** [agents]: the readmes, SKIRMISH.md, HOOKS.md, STATESPACE.md (its manifest still shows
   update 316) and TESTING.md read against what the program does; every command in them run once. Done when each
   command shown works as written.

## Stage 2: replay and sieving tools (no input)

4. **`--replay <record> --verify`**: plays a record headless, exits 0 when every checksum agrees, 1 with the first
   tick that differs and both sums, 2 when the record can't be played (version, rules). Test: a kept record passes;
   the same record with one order changed fails at the right tick.
5. **Records as tests**: a folder of kept records (tests/records/) replayed by a test on every build, so a change
   to play shows up as a failing record. Starts with the records of update 311's checks.
6. **Sweeps that narrow**: `seed_sweep.py narrow <sweep A> <sweep B>` takes the first seed that differs and reports
   the first tick, the units whose state differs there, and the last orders before it (a bug's address).

## Stage 3: the arena (no input)

7. (update 329: done for the battle map, docs/ARENA.md) **The computer player on either side, or both**: the battle AI's state made one per side (its threat lists,
   tasks and plan), so `Setup` can give side 0, side 1 or both to it; the original's behaviour for the side it
   always played is unchanged (a sweep of side-1 battles before and after: alike). The war map's AI the same for
   random campaigns, if it fits in the stage.
8. (update 329: `--arena` and `tools/arena.py` built; a first 12-seed baseline, the 500 left for a long run) **`--arena`**: many skirmish seeds played headless with both sides computer players, each result a line (seed,
   settings, rules fingerprint, winner, ticks, losses each side, the record's file); `tools/arena.py` runs it across
   the cores and tables the results by sector, size, generation and side. Done when 500 seeds run and table, and a
   second run gives the same table (the arena is deterministic).
9. **The baseline**: the original AI against itself, by side and setting, written up (docs/ARENA.md). It also
   checks skirmish balance (the force budgets were a guess: the owner's item 11 in SIEVE-PROJECTS.md), and any
   setting where one side always wins is reported, not changed without the owner.

## Stage 4: WoWEngine's own AI (no input up to the decision in stage 8)

Everything here is the engine's own and needs nothing from Sieve (HANDOFF.md "Sieve is optional"): the arena, the
data, the training scripts and the weights live in this repository and play in the engine. The trained AI is an
artifact of WoWEngine, at most a data anchor Sieve could point at one day.

10. **The modern AI, version 0 (rules)**: a computer player of the engine's own beside the original's, as a Modern
    Gameplay option (`[Modern] "Computer player" = Original | Modern`), the original the default. Its choices
    (which target, when to group, when to retreat, what to build) are made from settings with ranges, so the arena
    can tune them. Its name and settings go into the record and the rules fingerprint. Done when it plays every
    skirmish setting without stalling and its arena results are tabled against the baseline.
11. **What a game teaches**: the records' orders and the state at each order turned into examples
    (`tools/ai_data.py`: per decision, a fixed list of numbers describing the state, the choice made, the result of
    the game). The format is plain text with its own version, the engine's own.
12. **The first trained AI (small, made here)**: a small model (a decision table or a small network, numpy only, a
    few thousand numbers) trained on the arena's games to choose as the winners chose; its weights a text file with
    its training seed, data version and rules fingerprint, so training it again gives the same file. Played in the
    engine by plain C++ arithmetic (no library), deterministic on every machine (the network game needs that), as a
    third choice (`Modern (trained)`). Done when it's measured in the arena against both others and replays agree.
13. **Training as a seed**: the arena, the data and the training
    each from a seed, so an AI is named by its seeds and can be made again exactly; a list of the AIs made, each
    with its arena results (docs/ARENA.md). The war map's choices the same way, after the battle map's.

## Stage 5: playing and sieving (no input)

14. **Wave 2, playing** [agents]: agents play in turns (PLAYTEST.md): a campaign each side, a civil war, a match
    between two agents, skirmishes, random campaigns, the editor and save editor; each game's record kept.
15. **Wave 3, sieving**: wave 2's records, the arena's records and a sweep replayed on the build after the fixes;
    every difference narrowed (item 6) and kept as a test (item 5).
16. **Wave 4, the files** [agents]: the hooks' commands over every save and archive in the container (`--check-save`,
    `--padmap`, `--export-canonical` and back), the results checked against HOOKS.md.

## Stage 6: what skirmishes still lack (no input)

17. **Network skirmishes**: a battle skirmish as a match (both machines build it from the line and the seed, then
    play in lockstep); a random campaign as the host's made save sent as the network game's save. Checked with two
    engines on one machine, as the network tests do.
18. **Civil war pairings, boats, and the war map's records**: a campaign replayed from its seed and record, checked
    by its own checksums.
19. **The save check where saves load** (the bridge's scan and conversion built in update 327: docs/SAVES.md): the `.rules` and the manifest read back when a save loads; a save from a
    newer build refused with a reason; the launcher's warning (C# WoWLauncher: `WoWEngine --check-save` called and
    its verdict shown).

## Stage 7: settings screens and the editing suite (no input, except where noted)

20. (update 331: the hues as settings; update 332: the picker, docs/MODERN.md "Colours") **Colours**: each side's hue from the settings, a skirmish's line and a custom campaign (PLAN I10), the 150
    degree rule kept as the default; a colour picker in Modern Options (the engine's own menu style).
21. **The keyboard shortcuts screen** (PLAN I9): every key of both maps listed and changeable, kept in `[Keys]`, in the
    Modern pages' size limits.
22. **The editing suite** (I25): placing and removing any unit on either side in the editor; a custom campaign made
    from the menus (sectors, sides, starting forces, saved as the CUSTOM.md format); each made file passed through
    the save check. Map objects (scenery, buildings on the land) after, if the stage has room.
23. **Developer options as personal options, a first step** (I26): the editor's actions offered as an overlay in a
    single-player game the player owns, off by default, never in a network game.
24. **Releases, the next step** (I27): `tools/make_release.py` puts the patch notes and the manifest in the release;
    the build workflow runs the records test (item 5) and a short sweep.

## Stage 8: round 2 and the handoff (no input)

25. **Wave 5, reading again** [agents] over stages 2-7, as wave 1 did; fixes and tests.
26. **The big handoff**: HANDOFF.md, PLAN.md, TASKS.md, the readmes, STATESPACE.md and its manifest, and
    SIEVE-PROJECTS.md brought up to date; this list ticked; what's left needing the owner set out as below.

27. **Round 390**: the first start is the original game only (H on the menus, one button for every modern option);
    the state space banner in README.md kept by a test; Phase 1 begun with one border's roughness (`edges=`). Next:
    Phase 1's E / Shift+E, a fractal along a border, the editor mid-game; then Phase 6c (BSP buildings drawn, a unit
    in first person, the tripod HUD, snapping back to the original's view).

28. **Round 391**: an idea written down, an injection DLL giving the original executable a middle-man menu page
    (LENS.md "In theory", TASKLIST 50); round 391 made it Phase 8, the end of the list, with the launcher side by side, the native WoWViewer and the original at its true limits.

29. **Round 392**: E / Shift+E over a border in the war map editor (checked with the agent); TASKLIST Phase 8 for
    the original executable, last (the new launcher to replace the old on Windows; the focus WoW Engine's side
    for now); 38a, the HD videos downloaded by the launcher; F / Shift+F a fractal along one border (Phase 1's
    border tools done); 29a-29b, units and build lists across the sides, mods packaged and shared, a leaderboard.

30. **Round 393**: TASKLIST's "The order of work", every open item in one list (A-J); A1 done (the editor asks
    first mid-game; every edit undone one at a time); A2 (undo and reset in every editor); Translate to the new
    format, the original's earth as a made one (`shape=original`, tested, checked with the agent).

31. **Round 394**: the guiding principle written at the top of TASKLIST; the seed explained key by key (A5, in part);
    the railways moved to the end (K); the updater early (C0); language packs (I1); the .ojd research (F2); the tip
    of the original's limits (LENS.md: the Matter Transfer Station placeable but idle, the Railway Platform never
    spawned).

32. **Round 395**: the battle editor's U (either faction's units for the side ordered, through the war map, checked
    with the agent: three Martian scouts as the Humans' own in London, kept on the war map); the save editor's
    paging rows named for what they page; LENS.md "Three lenses"; TASKLIST F4-F6 (custom factions, the formats and
    the unused right-click boxes, the three lenses mapped).

33. **Round 396**: the battle editor's U places finished buildings of either side too (a vehicle factory checked in
    London with the agent); TASKLIST A6 (road and sea brushes), I2 (bug sweeps), I3 (the trailer after the
    release); TRAILER.md "The next trailer's shots".

34. **Round 397**: the state space as exact factors (core/StateSpace.h), `wowdump --statespace-factors`,
    tools/statespace_chart.py: the radar chart (docs/statespace/chart.svg, in the README) and both numbers in full
    (218,218 and 218,563 digits); STATESPACE.md "The chart and the numbers written out", every variable explained.

35. **Round 398**: A4 in part (the earth and save editors go back where they came from); a reading of the docs for
    quick wins (TASKLIST Q1-Q12), three done: the Auto Resolve message, Clean up the kept copies, 12 o'clock; road,
    house and street lamp generation noted with D2.

36. **Round 399**: the launcher's Options page (`--options` opens on it): WoW Engine or the original game on Windows,
    WoWRevived's WoW_patched.exe in resources/original for the Windows release (make_release.py), copied into the
    game's folder when chosen, started with the side's .cd marker as WoWRevived's launcher does; LENS.md "One ini
    for both executables". WoWRevived's DLLs beside it are the owner's to add from WoWPatches' builds.

37. **Round 400**: the demo battle (`[Modern] "Demo battle after"`, `"Demo battle in editors"`): a battle skirmish,
    attack 600, garrison 30, a fortress, the computer on both sides, its seed and numbers over it, the next after
    five seconds, any key or click back with the choices and side restored (checked with the agent); TASKLIST V1-V4.

38. **Round 401**: the demo's random state-space line; docs/statespace/bars.svg; LENS.md "The finest tip" (the seven
    .raw files, 107,520 bytes, about 10^258,934 looks; the effects in OBJ.ojd and beyond; the owner's words on the
    effects system kept); TASKLIST F7, V2 in part, V6 noted.

39. **Round 402**: docs/DISCORD-DECEMBER.md (the announcement); the state space viewer drawn in the game
    (frontend/StateSpaceView.cpp), Game Options' "10^218562" row, the shape and the bars (checked with the agent).

40. **Round 403**: the viewer's five charts over the menu's artwork; docs/PATCHNOTES.md (zips 389-403), to be kept
    each round with README section 15; TASKLIST V7 (the battle described before it's fought); `[Modern] "Colour
    vision"` (the whole picture daltonised, last); TASKLIST AX1-AX3, the compatibility layers' tree, V8.

41. **Round 404**: A6 in part, the war map editor's sea and land brush (`paint=`, W / Shift+W, lakes kept, tested); the
    viewer's caption inside its frame on both sides; the owner's title card for the trailer.

42. **Round 405**: quick wins Q1 (`"Sound borders scaled"`), Q4 (already so), Q6 (`"Most to a group of singles"`), Q10
    (WoWEngine.desktop); the workflow's draft releases (I0); LENS.md "Projects unite".

43. **Round 406**: `[Modern] "Units to a built group"` (Production.cpp, a factory's group size); TASKLIST E6 (scales);
    Q2 waits on E2 (the war map AI written for one side).

44. **Round 407**: the projects-unite line in WoWEngine/README.md; TASKLIST's tree of changes (the airship fix) and the
    sector maps' size as a scale (E6, with X9).

45. **Round 408**: Q5, CivilWar.txt's `add` and `remove` lines (CivilWar.cpp ApplyChanges, tested); Q8, the Build
    List's finishing time kept inside its queue panel (both TESTING.md sightings); TASKLIST U1 (one setup page for
    every kind of game, wowrelay included) and U2 (menus a mod can lay out); S1, made coastal maps with sea an Ironclad
    fits in (landmaker::MakeSeaLand, tested), boats on dry land logged; S2-S4 for later.

46. **Round 409**: Q9, Original / Custom said in play (FrontEnd::AddEarthLine under Campaign Options', Battle
    Options' and the skirmish result's headings; the Multiverse Load menu's saves in red; EngineText 1942-1943),
    checked with the agent at 640 x 480; STATESPACE.md "Where it goes infinite".

47. **Round 410**: A6 done, the battle map editor's clone brush (BattleMap::CloneStroke, landmaker::CloneGround; the
    strokes after the .groundNN file's heights and ATM as "CLON"; the mouse mapped into the ground picture through
    the landscape's top and height offset), checked with the agent in London; TASKLIST O1-O5 (and its Patch notes
    heading, lost in round 408, put back); TRAILER.md's language and discs shots.

48. **Round 411**: A3's next step, the AI.ojd build sites as markers in the battle map editor (BattleMap::DrawSites,
    Setup::sites from WarMap::FactionSitesIn, I toggling; 188 in London), checked with the agent; TASKLIST O6-O9, V9.

49. **Round 412**: WoWPatches/CMakeLists.txt builds Smackw32.dll and _inmm.dll (32-bit MSVC, the static runtime, /Gz,
    their .def files), the workflow's Windows job putting them in resources/original; the launcher's copy into the
    game's folder made each time and over differing files (.previous kept). Not built here (no 32-bit MSVC); the
    sources pass a syntax check bar MinGW's 64-bit differences. TASKLIST P1 and the principle's round 412 note; J1a
    (Smackw32 plays .mp4 only, so a WoWLauncher install needs the movies laid out or a fallback), J1b, J1c.

50. **Round 413**: J1a's fallback: Smackw32's namespace original (smackw32_original.dll loaded on first need, its
    handles kept, every export forwarding on them; the set-up calls always), the installer taking WinSys/SMACKW32.DLL
    on Windows only, the launcher keeping a disc DLL (one not naming Smackw32_log.txt) under that name. The disc
    images couldn't be read here (archive.org's storage host refused by this session), so where the disc keeps the
    DLL is to be checked; both places are covered. J1d noted.

51. **Round 414**: N0, the player's icon (core/Ico, FrontEnd::PlayerIcons over the Icons folders, Colours' Your icon
    row drawing it, [Multiplayer] "Player icon"; three tests), checked with the agent; the Icons folder in the release
    (make_release.py); TASKLIST N1-N3; docs/METADATA.md (N4, a layout for far later).

52. **Round 415**: the sweeps (seed_sweep across battles, war maps, Multiverse earths and civil wars; direct runs);
    skirmish::Parse keeping sectors=-1 as random (tested); Resources' engine words in [WoW Engine] "Language"
    (SetEngineLanguage, main.cpp) where TEXT.ojd lacks them; UpgradedBuildings and MoMasterTurnOff shortened, the
    menus seen in all five languages; TASKLIST's release cut (R1-R5).

53. **Round 416**: clean-up: the warnings build (-Wall -Wextra) down to none; the original's DirectPlay session
    commands sent to the engine's Multiplayer menu; .gitignore for the update zips and Python caches (the two .pyc
    files untracked); TASKLIST B1, C1, 7, 13 ticked, J1e; the launcher making the original's Human.cd / MARTIAN.cd.

54. **Round 417**: the Windows build's failure (StateSpaceView.cpp's M_PI, MSVC C2065) fixed; a script checking every
    source file's std:: use against the headers it includes, fifteen headers added; the first Windows build since 390.

55. **Round 418**: the version chain: WOWENGINE_UPDATE 370 to 418, PATCHNOTES.md shipped (make_release.py) and its
    headings versioned, the test tying the update number, the newest notes entry and SIEVE-UPDATES.md; TASKLIST C0a-C0d
    (patch notes page, updater, any version, git mapping); R2 ticked (Windows and the DLLs green).

56. **Round 419**: C0a, the launcher's Patch notes page (paragraphs joined, wrapped, scrolled), The manual and Guides and
    help (ManualPath, Guides, OpenFile through SDL_OpenURL); --notes and --guides for screenshots; the release carries
    ENGINE_LIMITS.md and LANGUAGE-PACK-TUTORIAL.md; TASKLIST E7.

57. **Round 420**: C0e, UpdateInstall ([Launcher] "Installed update") and the repair (CopyDisc keeping files at their
    disc's size and tracks ripped whole; Options, Install again or repair); J1f, Prepare/UndoOriginalSizes in the
    launcher and the engine's own undo at start (DAT\WoWLauncher-sizes.txt), tried on the test folder; R1b noted.

58. **Round 421**: C0f, the launcher's Language (the TEXT files kept, CopyLanguageText on a choice; CopyDisc's
    sameRelease so another language's discs write every file); C0g noted; C0h, the manual remakes' pilot (tesseract,
    PyMuPDF insert_htmlbox, URW Bookman), page 5 in German and Spanish.

59. **Round 422**: C0h, both manuals whole (51 pages, the plans in manuals/de and manuals/es; remake.py: one size a
    page, paragraphs widened to the column, covers, rooms, the contents page's light text erased from its picture,
    the cover badge, fonts subset, the remake said in the metadata), shipped in resources and copied by CopyExtras for
    German and Spanish installs and on a language change; C0f, CopyDisc's ChangedOnly (another release's disc writes a
    file beside the old while comparing, replaces only what differs; result.changed, the launcher's list);
    tools/manual/README.md; noted: C0i HD movies, C0j campaigns and mods as one, C0k every language, C0l the library
    of documents, the in-game viewer's plan, R5's v0.3.3 and the version kept in step.

60. **Round 423**: S5 begun, [Tweak] "Pods" (WarMap::podCount, SetPodCount; the landing logged; two configuration
    cases); R1b, a test that every key of a battle's and a war map's line is explained and every number pushed past
    its range reads back inside it; make_release.py's package checked (v0.3.3, 65 MB) and the launcher's CopyExtras
    giving a German install its manual; check_config's campaign-after-skirmish case taking the skirmish's name in the
    install's language; noted: S5's seed keys, research item and the factions' equal and opposite, C0b's updater
    carried to Sieve and ALTEngine.

61. **Round 424**: three review agents (multiplayer control, performance, rounds 418-423). Fixed: the hello's data
    fingerprint (FrontEnd::DataFingerprint: update, OBJ.ojd and AI.ojd hashes, overlay and mod folder names, pack
    models; ProtocolVersion 4, a mismatch refused naming the part), [System] ZMapRes and [Main] Game Frequency in
    MatchRulesText (left out of the fingerprint at their defaults, as Pods at 8, by value); CopyDisc's sameRelease from
    [WoW Engine] "Human/Martian disc language", written when that disc's copy ends; ChangedOnly's wide paths,
    destructor cleanup and the old file moved aside before the swap; the launcher's Utf8() names and percent-encoded
    UTF-8 file URLs; the battle map's draw skipping objects 640 px off the window (not in captures). Added: R6 (v0.3.4
    and the updater's chains straight after the release), R7, R8, R9 and the Christmas hats (SeasonToday, local
    date, WOWENGINE_DATE to try; off by default; core/Seasons.h's table with each side's cheer in five languages,
    drawn under the menu in its buttons' font; tools/make_calendar.py writing docs/CALENDAR.md, 366 days). Left for after the release (they touch the simulation): the steering grid, the
    effects list's sorting, the id lookups, the group icons, the HUD scaling's passes.

62. **Round 425**: F1, the formats audit (docs/FORMATS.md); CopyDisc's CopyLanguageText no longer appends ids past
    TextTable::GameIds (the original's 1333), so the launcher's original WoW.exe never reads past its table; the
    sprites re-encoded and measured (the same sizes as the original's, all 455); --map-editor/--earth-editor and
    --save-editor; WoWViewer's OpenInEngine for its map and save editor buttons; README-FAQ and README-MULTIPLAYER
    brought up to date; F2-F5 noted (unpacking, voices, rendering's far end, every avenue).

63. **Round 426**: FrontEnd::ModHue (mod.txt's hue keys, under a game's own colours, over the player's); the log's
    first lines (the build, the platform, the settings not at their defaults but [Multiplayer]'s); R1b ticked (48
    battles swept clean), R4 and R7 brought up to date, the release cut's remaining steps listed as the owner's;
    docs/RELEASE-NOTES.md, put at the top of the draft release's notes by the workflow; README-MODS colours.

64. **Round 427**: the launcher's SmkWithMp4 (the .smk with an .mp4 beside them in FMV, FMV-Human, FMV-Martian,
    counted and removed from Install again or repair's dialog); WoWViewer compiled on Linux against the Windows Forms
    reference pack (0 errors), its text editor read (in-place edits, no new strings: the translation layer's first
    gap); README-FAQ's HD movies; R3's list grown by the HD movies and WoWViewer; the launcher's AdoptOlderInstall
    (an install with no [WoW Engine] "Language": language.txt, TEXT.ojd's sector name against the five, credits.png's
    size), tried on an Italian install with its language taken out; the new WoW Viewer noted (F5).

65. **Round 428**: a reviewer read the player documents against the code (12 faults, 6 small ideas); fixed: the
    release notes' and README's defaults and ini-only options, README-MULTIPLAYER's menu, README-SKIRMISH's pointers
    and Side swap, README-CUSTOM-CAMPAIGNS' intro movie and the 17 shipped, the FAQ's colours, --convert-save, problem
    reports, the ini-only switches, fog and slopes, the stale "update" headers, London's lorries; the launcher's
    Mp4Playable (ffmpeg and ffprobe on the PATH or the usual places) before it offers to remove the .smk; the guide
    list's label. Left as noted: Colour vision on a menu row (AX2).

66. **Round 429**: F8's save bridge in the game: CmdSaveForOriginal (0x9076) on SaveAsCampaignMenu (the war map's menu
    has no room at 640 x 480 with Undo; seen in German), hooks::ConvertForOriginal on the war map's SaveData, written to
    "For the original"; EdForOriginal/Done/Not (1948-1950) in five languages; a configuration case; F8, F9 and C0i's
    regional download noted.

67. **Round 430**: C0i's downloader: core/Zip (List with Zip64, SafeName, Extract with CRC-32 and .part files;
    Png's InflateRaw), tested with Python's zips and a unit test; the launcher's HdMoviesUrl (HD-MOVIES.txt, the
    install's Human disc language), HdMoviesThere, RunCaptured and FetchHdMovies (curl through SDL_CreateProcess,
    the size from a HEAD request, the bar, speed and time left; the FMV folders taken out, one folder down too), the
    Downloading phase, --get-hd-movies; tried on a local server; HD-MOVIES.txt shipped (make_release.py, CMake).

68. **Round 431**: AX2's Colour vision row (CmdColourVision 0x9077, CoVision and its four, 1951-1955); the Mods page's
    HD row (HdMoviesLink, CmdModHd 0x9078 starting WoWLauncher --get-hd-movies, the game closing; MoHdGet 1956); the
    launcher's Pause/Resume/Cancel (hdPaused, hdCancel; curl -C - resuming, 33 starting over; Exit keeping the part);
    Settings::Generation and FrontEnd::DrawSettings (Colour vision, Menu scale, HUD scale read once until a change);
    tools/check_formats.py (wowdump --roundtrip now with the VOX archives, --resave, --objcheck), in the full check;
    the stale notes (AiTable.h, Models.h, SoundTable.h, ENGINE_LIMITS' map names, MODELS.md's pieces); PrAbout's
    "everything is an option"; the artwork catalogue begun (docs/ARTWORK.md, next round).

69. **Round 432**: docs/ARTWORK.md (a reviewer extracted Dat.wow, decoded all 395 sprites to contact sheets, read the
    GType table and the source; uses verified, guesses marked); F10 (the icons into the launcher next) and F11 (the
    movies' own upscales and the five releases' timings recorded) noted.

70. **Round 433**: [Modern] "Downloads in the game" (0) gating the Mods page's HD row; the launcher's Options the one
    place downloads are offered by default.

71. **Round 434**: resources/UI-ICONS.txt (15 roles, each a sprite and frame from ARTWORK.md), shipped
    (make_release.py, CMake); ARTWORK.md "Interface icons by role"; README-MODS; F10's next step, the buttons drawn
    through it.

72. **Round 435**: HD-MOVIES.txt filled with the owner's five links; the size's fallback (curl -r 0-0, Content-Range)
    for storage that refuses HEAD; the five zips' directories read with ranged requests (all FMV folders at the top,
    stored and deflated); a full download of the Italian one through --get-hd-movies (8 files, CRCs right, the zip
    gone), ffprobe reading them as 1080p H.264; "about 600 MB" in the launcher, the game and the FAQ.

73. **Round 436**: F12: Settings::RestoreDefaults keeps every value outside the settings table (IniStore::SectionNames,
    shared with WoWPatches), tried with a scratch program (the original's keys and [Launcher]'s kept, the engine's
    own reset); the README's "From WoWRevived to WoW Engine"; the FAQ's old launcher answer.

74. **Round 437**: the pods end to end: Modern Gameplay's two step rows (CmdPodCount 0x9079, CmdPodInterval 0x907A,
    EngineText 1957-1960, fit 640 x 480 in German); FrontEnd::PodRules (a custom campaign's "pod count"/"pod hours",
    then the first mod's mod.txt, then [Tweak]; a network game's [Tweak] only), used by the war map and the copy for
    the original (whose save's u32 pod count is set to 8 less those still to come, check_config's case); Multiverse
    pods behind [Modern] "Pods on made earths" (CampaignFlags::MultiversePods 0x2000 kept in the save,
    Geography::podSectors: the original's table, a made earth's the 8 sectors fewest borders from its Martian home,
    no rand() drawn); StateSpace's row "Rules: the Martians' pods" (9 x 720 against 1000 x 720), the README's numbers,
    STATESPACE.md and the charts made again; tests for both.

75. **Round 438**: Research::Load reads by the save's own plan, page and item counts (the original's reads by its tree;
    the same wherever they agree), new items as made, ones gone read past, TreeDiffered() logged by the war map;
    check_config's two cases (a real start save one item short loads, MRSH after it in step; the save as it is,
    no difference noted); the made-earth sweep (four earths a run, 56 with WOW_LONG_TESTS=1, borders checked as line
    numbers); STATESPACE.md "The files as state spaces", TASKLIST F0; SIEVE-PROJECTS.md "What every Sieve project
    takes from WoWEngine"; no Human pod equivalent for now (S5).

76. **Round 439**: Skirmish lands=1 for battles (FrontEnd::BuildBattleMap's made land, sk files made afresh each
    battle; Describe writes it); the arena compared on six seeds, lands=0 against lands=1 (landprobe: units never
    moving, by type); the cause found with WOWENGINE_DEPLOY_TRACE (now naming the ground's type, slope and flags) and
    whole-battlefield pictures: deployment on the borrowed map's sea and on pockets the made water cut off;
    package::MakeSector keeps the borrowed sea, landmaker::JoinLand joins crossable ground (slope 6, record 11's
    classes 1-4; three cells wide) by ramps, pockets cut off by water drowned; tests; TRAILER.md's shape and talking
    points; TASKLIST C9, D2's still-to-do, M1.

77. **Round 440**: the war map's computer player on made earths (a random campaign each of the British Isles and
    Multiverse 5, 12 and 30 sectors, started past the save prompts and run at speed 9 with its messages answered:
    AI moves 22-80, invasions, research, a constructor, battles), one of them a check_config case; TASKLIST O7b, O7c,
    E3b, E3c, M1's looks; TRAILER.md's systems card and release links.

78. **Round 441**: shape=original made faithful: FrontEnd::KeepOriginalShape gives the border lines as land of no
    sector (255; as 0 they were sea, every sector its own island, no land adjacency: the homes 99 apart, 29 sectors
    to 1); Generate keeps the original's numbers (no renumbering from the north, which had London's 30 in Cornwall),
    and with all 30 the original's homes, battle maps (land[s] = s), pod sectors and names; the campaign's log names
    the homes' neighbours; WOWENGINE_DEBUG_EARTH prints each sector's neighbours and waypoint; a test with a stand-in
    shape (border lines, numbers down the columns); checked headless against the original's waypoints (each within a
    few dozen pixels) and played (81 AI moves, an invasion, a battle on made land).

79. **Round 442**: docs/SCRIPTING.md (the language's design over the seed line, custom campaigns, records, hooks and
    fractals; objectives, markers, rules, repeats; kept a seed; six stages after v0.3.3); TASKLIST O8 (over or under,
    the grey shimmer), O8b (painting colours), O8c (each side's era view), C4b, eras' units and research; TRAILER.md.

80. **Round 443**: TASKLIST O7f (alien worlds, lava, mood), "Where things stand" brought up to date.

81. **Round 444**: docs/statespace/history.txt (rounds 389 and 437, from the repository's history), the README test
    checking its last line against the count with 30 and 999 sectors; STATESPACE.md "Its history".

82. **Round 445**: TASKLIST O7g (preset ranges, true random, the Tour on tiny made earths), SCRIPTING.md's first
    showcase.

83. **Round 446**: make_release.py's store notes (note_blocks, discord_notes split under 2,000 characters with links
    in <>, steam_notes in BBCode: headings, bold, italic, lists and numbered lists, links), out/store-notes/ kept
    out of the players' zips, the workflow's store-notes artifact from the Linux run, --notes.

84. **Round 447**: docs/DECISIONS.md, the decisions of rounds 438-447 written down (the release, the off-by-default
    audit, Discord, disc images, repairs); TASKLIST R11, R12.

85. **Round 448**: v0.3.3 released by the owner; the version raised to 0.3.4 (CMakeLists.txt); docs/SYSTEMS.md, the
    systems' reference; DECISIONS.md and TASKLIST brought up to date (R5 done, R6 next).

86. **Round 449**: the v0.3.3 trailer: TRAILER-033.md (the cut, the Short, the description, the notes from
    recording), shots033.py (25 shots), timeline033.py, short033.py; main.cpp's arena drawn with --frames; cap.sh's
    arguments as the shell takes them.
87. **Round 450**: the Skirmish menu's Faction, Enemy and Role rows (short labels, five languages; EngineText
    1961-1965); same-faction battles requestable (`civil=1`, made on the faction's civil war start, written to
    SaveGame\Skirmish.civil); left random, the other faction as before; a battle's hour on More choices; a test.
88. **Round 451**: the war map drawn by hand: `EarthDrawScreen` (EarthEditor.cpp: full window, flat colours, thick
    borders, brush, fill, take a colour, pan, zoom, undo/redo, Make this earth); `drawn=` (Skirmish, SeedKeys, five
    languages) and `warmap::GenerateEarth` making an earth exactly as drawn (`SetDrawnLoader`, `DrawnColour`,
    `DrawnFromPicture`, `DrawnName`); Bmp.cpp's compressed paletted PNG; the mod dump takes the picture; EngineText
    1966-1986; a test; MULTIVERSE.md "The war map drawn by hand".
89. **Round 452**: the earth editor's preview with thick borders and coasts at any scale, in DrawnColour's colours;
    TASKLIST K2 (factions as plug-ins, far future); H1 answered (3D rotation and the BSP buildings not built yet).
90. **Round 453**: the editors bound together (Ctrl+F1-F8, the Editors list); homes put by hand (homes=); the
    drawing's New seed; the owner's new ideas noted (TASKLIST A7b-A11, O3, H1, V9, 28b).

91. **Round 454**: the drawing's Add sector (the default tool, the jelly), Keep shape, Place sector and the Border
    brush; a new sector by default; V034-PLAN.md (v0.3.4 in phases); A12, A13, K3 and K4 noted.

92. **Round 455**: the drawing's tools as functions (warmap/Drawing.h), drawing scripts (warmap/DrawScript.h,
    Multiverse\Scripts, --draw-script); Split, Merge, Take out, Even out, Shake, Lock, Renumber; the wheel's tools and
    toggles; K5 and the release's timing noted.

93. **Round 456**: Smooth, Roughen, Coast, Mirror; the brush slider in map or screen pixels; Shift+click lines; the
    relief view; Ctrl+F4 from the drawing to a sector's battle map editor; the drawing's layout mirrored and flipped.

94. **Round 457**: the drawing's View kept ([Editor] Earth view) and the earth editor's preview shaded the same way
    (V; its own Preview view); the drawing grown from the preview ([Editor] Zoom into the drawing); skirmish previews
    by side and neutral generation noted (V034-PLAN.md 2.12, 2.13).

95. **Round 458**: the battle map editor's placing by hologram ([Editor] Place by hologram): the chosen unit's own
    model, light green (red where play wouldn't take it), set down with a click.

96. **Round 459**: + and - on a selected counter in the war map editor (groups up to 256); dragging, mixed groups and
    each save block's own width noted (SAVES.md).

97. **Round 460**: the battle map editor's Ctrl+drag of vehicles as the hologram, Ctrl+Z; war map buildings and undo
    in play noted (V034-PLAN.md 1.7c, 1.7d).

98. **Round 461**: buildings, scenery and pods dragged in the battle map editor; a vehicle dragged alone out of its
    group or into another; the pod in the place menu; Ctrl+F1-F8 from the battle map editor; the original's limits
    begun in ENGINE_LIMITS.md; homes on the original earth, recoloured icons and cleaned files noted (V034-PLAN.md).

99. **Round 462**: `[Editor] "Build lists in the editor"`: the game's own Build Lists in the battle map editor, every
    type offered and made at once (V034-PLAN.md 1.7k); generated and composed icons noted (2.20).

100. **Round 463**: B for the builder's Build List, N for the place menu, M for a large minimap; the right button
     cancels a drag or a U hologram; icons for everything and longer menu pages noted (V034-PLAN.md 2.21, 1.7l).

101. **Round 464**: travelling counters in the editors: double click arrives, right click calls back, the wheel moves
     them along their route (V034-PLAN.md 1.7n); Ctrl+wheel grows a sector on the drawing screen.

102. **Round 465**: `[Modern] "Longer menu pages"`: every list's rows a page from the room the menus have
     (V034-PLAN.md 1.7l).

103. **Round 466**: `[Menu pages]`: Room, Rows and each list's own cap, kept to what fits the screen.
104. **Round 467**: a mod's own menu page limits (mod.txt `menu room`, `menu rows`, `<list> rows`), under the
     player's [Menu pages] (FrontEnd::ModNumber).
105. **Round 468**: each list's own room (`[Menu pages]` "<list> room", a mod's "<list> room"), FrontEnd::MenuRoom(list).
106. **Round 469**: the editor's Build Lists with the other side's types of the builder's kind (WarMap::BuildOptions).
107. **Round 470**: `[Editor] "Other side's icons"` (grey or coloured); the Build List's icon sets written up (ARTWORK.md).
108. **Round 471**: the leftover icons noted for filtering (ARTWORK.md, V034-PLAN.md 2.22).
109. **Round 472**: the leftover icons filtered (`"Other side's icons"` 1 filtered, 2 unfiltered); the Human file dumped.
110. **Round 473**: the pod in a Martian builder's editor list (BattleMap::EditorLandPodBy); harmlessBlasts for the editor's pods.
111. **Round 474**: Build List tooltips with the description ([Modern] "Build List tips" 0/1/2, 1 the default by the owner's choice; WarMap::BuildWindowTip, wrapped with WrapText).
112. **Round 475**: pods' landing sector and load chosen or drawn ([Tweak] "Pod sector", "Pod load", "Pod units"; mod.txt keys; two Modern Gameplay rows; WarMap::PodChoice in DropPod; a custom campaign's own keys over them). The request in play (research or Build List, then a sector picked on the war map) and the PS1 port (K7, a very last) noted.
113. **Round 476**: pods requested in play from a Martian factory's Build List, the sector picked on the war map ([Modern] "Pod requests", [Tweak] "Pod request hours"; WarMap::RequestPod, podPickRef, the queue entry's target tagged with the sector; LandPod shared with DropPod); the "one feature, several ways in" modding note.
114. **Round 477**: the pod as a Martian research item ([Modern] "Pod requests" 2; Research::AddOwnPage, page 62 "Landing Pods" at the end of General Enhancements, and Research::AddOwnItem on it; WarMap::PodsOffered; [Tweak] "Pod research hours"); ResearchScreen::OwnPicture, the "IMAGE NOT FOUND" placeholder (dat\research\image_not_found_<side>.png, <side>_page_<NN>.png); pods landing among the Humans checked to start their battle.

115. **Round 478**: skirmish forces by unit type (core/Skirmish `builders=`, `attackunits=`, `defendunits=`, UnitChoices; WarMap::SkirmishPlan, SkirmishKinds, SkirmishBuilder, SkirmishForceChoices; the More choices rows and FrontEnd::SkirmishUnitsMenu, two columns of ticks and numbers; Menu::AddButtonBeside, FocusAt).
116. **Round 479**: war map counters dragged between sectors in the editors (WarMap::CounterDropOk, EditorMoveCounters, DrawCounterDrag, EditMoveCommand; FrontEnd's EditMoveCommand case and ApplySaveEdit's `before`; Ctrl+Z as the editor's Undo on the map).
117. **Round 480**: the battle map editor's pause (BattleMap::editorPaused, Space; orders wait in `issued` and are applied on the first running tick; "Battle editor pause" on the Keys screen).

118. **Round 481**: buildings on the war map in the editors (B: FrontEnd::EditBuildingsMenu, WarMap::EditorHoldBuilding/BuildingDropOk/EditorPlaceBuilding; placed on a free AI site, undoable through the save's Undo).

119. **Round 482**: undo and redo in play, `[Modern] "Undo in play"` (WarMap::undoPoint before each changing order; Ctrl+Z / Ctrl+Y reopen the war map from the kept bytes; cleared by a battle; never networked; refused once the move's units have set off, WarMap::AnySetOff, as the right button's cancel).

120. **Round 483**: a home moved in the editor (Multiverse games: Edit sector's "Make it the ... home", CmdEditHome; the line's homes= written beside the save, the base moved, undone with the line through editUndoLine).

121. **Round 484**: the drawing's Move (draw::MoveSector, the script's move; V034-PLAN.md 1.5 finished).
178. **Round 541**: 3.4 finished: lands=4, new villages copied from the original's (TownMove copy, PlanTownMoves' moveTowns/newTowns, MoveScenery adds and clears, MovedOriginal copies, TownShifts one way); towns off the original's high ground; landmaker::FitDrawable (no cell over 120 rows on screen) and KeepHighlands capped by the banks; WaterDistance shared with EaseShores; the survey's cliff count and WOWENGINE_SURVEY_TOWNS=4. 110 villages added over 30 sectors, nothing undrawable; arena six seeds as the original's. 179 tests.
179. **Round 542**: 3.5's lakes and borders: RealGrid::Nearest, RealHeights water and regions, warmap::ProjectLayers, LoadRealFiles (name.asc, name.water.asc, name.regions.asc; the Earth editor and wowdump through it); Generate keeps the file's water as water and its lakes of 20 pixels and more as lakes, and lays the sectors by the regions (filled across the land, merged smallest-first by the longest shared border down to the count, points at the middles). 180 tests.
180. **Round 543**: Phase 3 done: 3.5 ticked, V034-PLAN's Phase 3 marked done; the screenshot script's sleep:n (real milliseconds, for work on other threads); full.sh; the war maps in five languages at 640 x 480 (made beside borrowed, each side; the Earth editor). 180 tests.
181. **Round 544**: Phase 4 begun: Walk about's view from above (Walk::orbit, OrbitPan, OrbitPlace; Shift+F8, V; pan, turn, tilt, zoom, the wheel through WalkWheel); DrawWalk keeps nearer rows from the ground behind, steps 1.5 from above, and each standing column stands on its own lowest pixel. 180 tests.
182. **Round 545**: Walk about drawn in true 3D: src/core/Raster3D (r3d::Camera, Target: supersampled 2x, a depth buffer of 1 / distance, near-plane clipping, perspective-correct bilinear textures, see-through texels by coverage), the ground a height mesh, each unit and prop captured alone (CaptureAlone) and drawn as a camera-facing picture (Walk::Sprite, WalkSprites, DrawWalk3D); [Modern] "Walk about drawing" (1; 0 the old cut-outs); telegraph wires left out of single-object captures. 181 tests.
183. **Round 546**: Walk about's units as their WOF models: WofInstance::Faces (Draw's order, variants and lighting through LightPiece / DepthOrder, no face culled), r3d::Indexed (8-bit atlas through a shade table's levels, bilinear inside the face's texels, light blended between levels; Triangle shared through Raster), BattleMap::ShadeFor (DrawLand's table choice, hue turns included), WalkModels; [Modern] "Walk about drawing" 2 by default. 182 tests.
184. **Round 547**: buildings and scenery as IOB meshes in Walk about (core/IobMesh: BuildIobMesh fits the points to the patches and the game's view, IobMeshFromPieces, ExportIobObj; r3d::Indexed width and wrap; WalkIob, WalkIobMesh); glides between the battle's view, the view from above and walking (Walk::Pose, ViewPose, OriginalPose, WalkSwitch, OrbitHome); IOB OBJs from `wowdump --obj` and from texture packs; [Modern] "Walk about drawing" 3 by default.
185. **Round 548**: Walk about's backs (CloseIobMesh: mirrored, walls; [Modern] "Walk about backs" 1); the battle running in the 3D view (P: WalkRefresh, WalkUnits / WalkProps / WalkEffects, see-through effects through r3d Texture::half), clicks selecting and ordering there (WalkPick, WalkMouse, DrawWalkMarks), watching (C: WalkWatch), what's missing (L: tints, the pictures listed). 184 tests.
186. **Round 549**: riding a unit (first or third person, V, [Modern] "Ride view"; the HUD laid out 9 ways, H, and its middle pieces as the sight, G; R: WalkRide, WalkRideKey, WalkRideUpdate; the battle's own move, halt, attack and force-fire orders), the Martian HUD (HUD-UL...BR.SPR, 0x62-0x67) drawn round a ridden Martian, the panels over the running 3D view (WalkOnPanels, WalkToMinimap). 184 tests.
187. **Round 550**: the right button's menu in the 3D view (WalkRawMouse, the popup laid out at the mouse, the placement footprint drawn on the 3D ground), riding with it (the ridden unit's menu, WalkRideAim: the tool at the sight), machines only ridden; round 548's mirrored backs and closing walls taken out (CloseIobMesh and [Modern] "Walk about backs" gone). 184 tests.
188. **Round 551**: Phase 4 done: [Modern] "Watch in 3D" (the demo battles and replays opened in the 3D view from above, watching); the replay clock (the war map's whole calendar, its speed slider and digits, 1-10 ticks an update, a press of either button back to 1; [Modern] "Replay clock"); F9 and [Modern] "Hide the HUD" (the group icons, minimap and clock hidden). 184 tests.
189. **Round 552**: 5.1 begun: a side on the battle map as a number (BattleGroup::Side, Unit::side, Hostile in place of players != between two units); a battle skirmish's sides=3 or 4 deals the computer's attackers among two or three sides, each by its own entry point and colour ([Colours] "Hue third side" / "Hue fourth side"). 185 tests.
190. **Round 553**: 5.1's second step: teams and allies on a battle map (teams= in a battle skirmish, a digit per side, Setup::teams, Hostile as a different team); an ally never fogged, lighting the fog, counted with the player at the end, its sightings kept from the enemy AI; minimap colours for an ally and the third and fourth sides. 186 tests.
191. **Round 554**: 5.2: two to four bases on one battle map (bases= in a battle skirmish): each side a base (its faction's plan moved to a spot where a command post fits, as far from the others as the land lets them, drawn together and fitted to the ground) and an army round it; the More page's Sides row; FitSite's width fixed. 187 tests.
192. **Round 555**: network skirmishes (Host Game, Campaign: Skirmish, set up on the Skirmish menu; sides 3-4 bots on both machines, bases and teams as for one player, the match ending with the battle); effects set off in the order made (a network battle's step); Watch in 3D, Replay clock, Hide the HUD on Display Settings and the other sides' colours under Colours, More colours.
193. **Round 556**: each bot its own computer player (bots=own, More choices "Computer sides"; V034-PLAN.md 5.3): every computer side its own groups, threats and plans, going for the other teams' bases; a network match's bots each their own, in step on both machines.
194. **Round 557**: the original game's exe and DLLs brought into the game's folder before every start (the launcher, Windows), a missing one named; the owner's plan for the resources folder, downloads and versions noted.
195. **Round 558**: the playlist written by the install (only the ripped tracks); make_release.py builds the original game's two DLLs from WoWPatches on Windows.
196. **Round 559**: WoWEngine.ini, the menus laid out from a file (rows hidden, moved, renamed, added; pages past the screen's room; a mod's own); make_release finds Visual Studio's CMake.
197. **Round 560**: the side swap's full swap (the computer takes the side left); the demo battles' own menu (music, active battles, random procedural maps); the Skirmish menus' earth beside the menu, double click into its drawing.
198. **Round 561**: road, railway and bridge brushes in the battle map editor (5.6): lines kept as vector points, curved or straight, in the seed line as roads=; their settings on the Editors list.
199. **Round 562**: the opening battle (5.5): a random campaign or a custom campaign opening on a battle map, the war map after it; make_release's zip named right again; the agents' review planned for the end of Phase 8.
200. **Round 563**: the Skirmish menu's earth as a small editor: homes dragged, sectors' holds set with the wheel (leans=), the bar moving them all; Swap HQs, the earth centred on the menu; no home on a sea-only sector ([Modern] "Homes on islands"); 5.7-5.10 and the factions category planned.
201. **Round 564**: carriers on the war map (V034-PLAN 5.10): Flying Machines (1 each) and Ironclads (2 each) take land units sent with them their own way, only land units ever loaded; Modern Gameplay's Carrying menu; the Lander, its research and the Martians' handling research planned.
204. **Round 567**: 5.9 begun: mapscale=1 (the earth editor's Battle map sizes) deals the borrowed battle maps by size (the largest sectors first, the nearest share of the maps' area, coast or inland as before; off as before so old seeds keep their earths); warmap::OriginalMapSizes, MapScales, FarFromScale, the note under the earth editor's preview and wowdump --earth's map scale line. 200 tests.
205. **Round 568**: Game Options' 10^N row is Data Analysis (an engine text, both sides), its heading too; a sixth chart, the table (each dimension's name, both counts as powers of ten); a Counting row ([WoW Engine] "Data analysis counts": 0 the base game's setups, the default; 1 with each [Modern] option a factor of 2 or more; 2 every playthrough, 200 counters' war map orders hour by hour for a year). 5.7's controls by the wheel on the Skirmish earth: Shift over the bar the neutral share, Ctrl the balance, the bar's ends each side's weapons, Shift over the earth the hour, Ctrl pods. 201 tests.
206. **Round 569**: 5.7 done: each home's own strength, homestrength=H:M (25-300%, 100 as before), the wheel over a home on the Skirmish menus' earth, 25% a step, its white dots thicker or thinner; the home's garrison scaled, its base a base under 60% and an outpost under 35%. Package's BeyondTheOriginal counted the CLS's vertices as its patches (fixed: the offset table). 5.13 planned (the map's own buildings kept fallen, built, rebuilt). 202 tests.
207. **Round 570**: 5.5 and 5.9's larger battle maps: mapgrow=100-200 (the earth editor's Made battle maps' size), a made map enlarged from the one it borrows (landmaker::Enlarged, ScaledScenery; Package's MakeSector at a size), the war map kept on the borrowed map's scale and the battle map scaling in and out at its edges (BattleMap's scaleX/scaleY: groups, sites, entry points, broken bridges, the units' places, built constructions); with mapscale=1 grown only to the sector's share. Larger maps painted by blocks, no town moves. 5.1 done (5.3's bots=own). 204 tests.
208. **Round 571**: 5.5 done: [Modern] "Group icons" (0-2, Display Settings), a battle's group icons gathered by unit type (hud::IconsByType) with their count, a click selecting every group of the icon (GroupIcon::refs). Phase 5 done but 5.10's battle map carrying, 5.11, 5.13 and 5.12. 7.9 planned: the install re-encoding the files smaller, loose or repacked. 205 tests.
209. **Round 572**: 5.14: demo battles paused (Space), taken over (Enter: game::BattleTakeSide, an order, the record's "ai both" so a replay begins with the computer on both sides; Enter again before the first order the other side, the war map's view with it), again (R), favourites (F); SaveGame\\Demos.txt and Favourites.txt in the seed book (seedbook::AddHistory's label); the Pause key in any non-network battle (BattleMap::watchPaused); group icons for the side viewed. A taken-over record in tests/records. 206 tests.
210. **Round 573**: 5.10, the battle map's half: WarMap counters' cameCarried / cameCarrying (an attack's arrival; not saved, cleared on moving and at the battle's end), BattleGroup::carryRoute / carried, warmap::Board (each route's riding groups whole on its carriers up to each load, tested), BattleMap::SetUpCarrying in Deploy before anything starts (the riders out of `units` into `aboard`), Unload (game::BattleUnload, the popup's 0x80CE / 0x7301 and U) placed by Place round the carrier where CanUnload finds ground, RidersGo on a death or leaving, the riders counted in UnitHealths / LostRefs / RetreatedRefs, GunTick holding fire with riders, DrawRiders; [Modern] "Carried in battle", "Loaded carriers hold fire". Not in skirmish battles.
203. **Round 566**: 5.8 done: shape=original past 30 sectors breaks the original's sectors up (the largest first, draw::Split, each part inside its sector; the original's 30 keep numbers, names, homes, pods and battle maps, the parts borrow their sector's map), and the drawing's Break up (draw::BreakUp, 2-4 parts, the wheel or the button the count); the research screen's pages and faction research layouts noted for the extra step. 199 tests.
202. **Round 565**: a double click on a sector of the Skirmish menus' earth opens its battle map in the editor (its slot taken without asking) and Leave area comes back to the menu (5.7); the rest of carrying set as a step after Phase 5, carriers as table entries.
177. **Round 540**: made battle maps' crags on ridges: landmaker::KeepHighlands (the original's top 12% of dry ground kept, blended over 10 vertices, fixed through LimitSlopes) in package::MakeSector for lands=1-3; biomes noted (M1: ice and snow, for sectors or parts of them). Scenery all kept; arena six seeds as the original's, seed 5 decided. 178 tests.
176. **Round 539**: 3.4, lands=3: the original's towns moved by the seed (landmaker::PlanTownMoves: each group of built things and 4 cells round it swapped with a dry empty square elsewhere, clear of water, bridges, other towns, both sides' build sites and the entry points; MoveScenery, MovedOriginal, TownShifts; WriteClsDraped's per-cell shift, its edges dithered; package::MakeSector's towns). Seed keys, the Earth editor's row (EeLandsTowns), the survey's WOWENGINE_SURVEY_TOWNS. 291 moved over 30 sectors, every building kept; arena six seeds as the original's. 178 tests.
175. **Round 538**: TASKLIST G1 done: `wowdump --catalogue` and docs/CATALOGUE.md (the 30 sectors' buildings, lamps, tree circles, lone trees, bridges, style and spacing; each scenery type's OBJ.ojd object name, kept as ObjOjd objectName, tested). Noted as toggles: G2 (a group's members fighting on their own, Modern), G3 (special orders moddable, specials.txt), G4 (the original's limits as settings), G5 (shape=original scaled with more sectors fitted to the original's, a general fit-the-original toggle, battle map size). The `sectors` help text 2-50 (SectorCapacity). 177 tests.
174. **Round 537**: 3.4, made battle maps' slopes measured as the original's: landmaker::SlopeNibble(h0..h3, heightScale) in world units (bands fitted to all 30 original ATMs: 1, 2, 4, 8, 21, 41, 75, 140, then doubling), ClimbableRise (40 world units), MakeLand at the source map's height scale, LimitSlopes' step from it (rise 0), the battle map editor's brush at the map's scale; KeepScenery's borrowed map (a solid in water kept where the original's cell is water too: all 1,787 buildings kept); MakeSector keeps the original's land type on cells whose corners all sit at the water (no dark squares). Walled pockets gone (lands=2 reach as lands=1's and the original's); standoff seed BAK6-TB3X-VXT3-Y decided (2,543); arena six seeds, lands=1 and 2: every decided battle the original's winner.
173. **Round 536**: 3.4, made battle maps laid out like the original's (the owner: "make everything spawn semi-similar to the original game"): landmaker::MatchHeights (the made heights given the original's own in rank order), RestoreBuiltGround (the original's ground round each solid scenery object, full within 3 vertices, blended out to 12, those within 3 held), LimitSlopes (exact lower and upper envelopes, 4 a vertex, water and held vertices fixed), KeepScenery's rules (unseen markers always, bridges with both ends dry, solids where their cell is dry, SceneryKept::each); MakeSector takes the scenery (PackMaps and BuildBattleMap pass it with lands=2); wowdump --scenery-survey. All 30 sectors: houses 1,785 kept, 2 left out (as on the original's land), lamps 242, bridges 41, unseen 1,804 all kept, tree circles 126 moved of 15,312; steep ground 1.05% against the original's 1.32%. Arena six seeds: four the same winner, two undecided by one survivor each (the scatter rule's off-map point; an idle vehicle).
172. **Round 535**: 3.4, made battle maps that look made: landmaker::WriteClsDraped (each pixel the original's texel at the same ground place, barycentric column and row through the original's heights; where the made cell's kind matches the original's), landmaker::EaseShores (chamfer distance from water, cap 3 + 5 a vertex, before JoinLand), MakeLand water 0 (no sea), package::MakeSector with no made water and draped; arena, six seeds, lands=0 against 2: the same winners (two after 6,000 ticks, by 9,440).
171. **Round 534**: 3.4, scenery on made land: lands=2 (Skirmish, SeedKeys, the earth editor's row cycling 0-2, EeLandsScenery 2367), landmaker::KeepScenery (trees kept or moved within 4 cells to dry ground of slope 5 or less, the rest kept only with no water within 2 cells and slope 3 or less, bridges only still over water; the list's order kept), BattleMap::Setup::sceneryFile (dat\mvNN.nsb / skNN.nsb made each battle); package::KeepScenery (the pack) through the same rule; arena, six seeds, lands=1 against 2: the same outcomes; a test.
170. **Round 533**: 3.2c finished, the Martian weather moving: [Modern] "Martian map weather moving" (0), WarMap::SetMovingWeather / DrawMovingWeather (a 256 x 256 wrapping cloud from the seed, two drifting layers, blended toward the painted weather's cloud colour, the land at two fifths), weatherFrame counted in Tick; set by StartWarMap for the Martians on a made earth with Layered war map 2.
169. **Round 532**: 3.5, real earths anywhere: realat= / realscale= (EarthSettings realAt, realLon, realLat, realScale; warmap::ProjectionAt, EarthProjection), Geography::projection (the painter's grid follows it), the real loader given the projection, the file's edge carried on.
168. **Round 531**: 3.2c's first half, the Martian weather on made earths (ReliefLook::weather / weatherSeed: noise warped by noise round seven vortices, a veil, the haze at the edges; [Modern] "Martian map weather").
167. **Round 530**: 3.5's first step, real earths: warmap/RealEarth (ParseAsciiGrid, RealGrid::Sample, ProjectGrid through ProjectionFor, SetRealLoader / LoadReal), EarthSettings / skirmish::Settings real=, the generator's land, relief and sea depths from the heights (a square root of the metres; the sea's level 0; islands of 300 pixels and more kept).
166. **Round 529**: 3.2b, the Human map's grid measured from HWM (warmap/Graticule: OriginalProjection, ProjectionFor, ToMap, ToEarth, GridWeight; WARMAP.md "The Human map's grid") and drawn on made earths' sea ([Modern] "Human map grid", "... folds", "Human map paper rows").
165. **Round 528**: 3.3c, the Text colours page (every [Colours] text level, four groups, each row in its own level; CmdTextColours 0x90B0-0x90B2, frontend/TextColours.cpp) and the Made earths' look page (the relief settings, CmdReliefLook 0x90B3-0x90B4); texts 2332-2366.
164. **Round 527**: 3.3b, the colour brush on made earths (key T, Shift+T the colour; tint= in the seed line; warmap::Tint / ParseTints / TintsText).
163. **Round 526**: 3.3a, the relief look's settings (light, height colours, dither, shallows) and each side's colours file (Multiverse\Colours, ApplyColoursText / ColoursText).
162. **Round 525**: 3.1b, rivers from the relief (warmap::Drainage, a priority flood, [Modern] "Rivers on made earths"); the editors' views follow the look.
161. **Round 524**: 3.1a, made earths painted from their relief (warmap/EarthPaint, Layered war map = 2, wowdump --earth-picture); Phase 3 amended (3.2a dropped, the goal, 3.5 the real world at the original's scale); the Martian weather found in MWM.SPR.
160. **Round 523**: Phase 3 laid out in V034-PLAN.md, nine steps in order (3.2a measure, 3.1a-b relief pictures, 3.3a-c colours, 3.2b folds, 3.2c weather, 3.4 battle maps).
159. **Round 522**: The state browser in the game ([Editor] "State browser"): Game state on the war map editor's sector menu, by section, the sector's economy live from the war map, settable values stepped through ApplySaveEdit; 2.11 done.
158. **Round 521**: The research in the state browser, by the block's own counts, items' state and hours settable; 2.11 continues (the economy, a screen).
157. **Round 520**: The state browser begun: every value of a save viewable and settable by path (core/StateBrowser, --state); 2.11 continues (research, economy, a screen).
156. **Round 519**: The Load lists sorted ([Modern] "Sort saves" 0/1/2); 2.15 done.
155. **Round 518**: Saves scanned, fixed and sorted (core/SaveSort, --scan-saves [--fix]); 2.15's first part, the Load lists next.
154. **Round 517**: Each save block's own version, the width its largest count needs (core/SaveBlocks, --check-save's blocks line); 2.16 done.
153. **Round 516**: The original's limits measured (ENGINE_LIMITS.md, core/OriginalLimits.h, wowdump --limits); 2.19 done; the editors' baseline reads them.
152. **Round 515**: The Build List sprites' frames listed by use (wowdump --icon-frames, core/MadeIcon FrameUses); 2.18 done, the icon passes finished.
151. **Round 514**: Scenery in the editor's Build Lists, every type with its made icon, set down by the placement tool with its own hologram; 2.21 done.
150. **Round 513**: Both sides' Build Lists in play ([Modern] "Both sides' Build Lists" 1 seen, 2 ordered), each type in its own side's picture; 2.25 done.
149. **Round 512**: Made icons for every type without a Build List picture (--make-icons, Icons/Made, [Modern] "Made icons"); 2.20 done.
148. **Round 511**: The original earth with its homes moved (homes=H:M on the original map): capital HQs fitted to the new homes' ground, pods nearest the Martians' home, kept with the save; 2.17 done.
147. **Round 510**: Map preview on the Skirmish menus ([Modern] "Map preview"): the start in side colours with a shares bar, from the same code that makes it; 2.12 done.
146. **Round 509**: Neutral sectors in random campaigns: neutral= 0-100 in the seed line, the front first; More choices' Neutral sectors row; 2.13 done.
145. **Round 508**: Seed chains: SaveGame\Chains and Multiverse\Chains, Next in the chain on each result, Add to my chain; 2.6 done.
144. **Round 507**: Saved seeds (core/SeedBook.h): every kept seed line in one list, Ctrl+L or a Saved seeds row in every seed box (2.6's first half).
143. **Round 506**: [Editor] "Full window": the menu-built editors laid on the whole window (FrontEnd::MenuLayer, Screen::room); 2.8 done.
142. **Round 505**: The HUD's pieces movable by a mod's layout.txt and [Layout] (core/HudPieces.h); 2.9 done.
141. **Round 504**: [Modern] "Menu layout": every menu's rows mirrored and / or flipped, Up and Down following (2.9).
140. **Round 503**: The drawing's Mirror and Flip layout in the earth editor and Reshape by points too (2.9).
139. **Round 502**: [Modern] "HUD layout": the war map's and the battle map's panels mirrored and / or flipped (2.9).
138. **Round 501**: The themed Editors list on the game's sepia title picture with the Rage logo (2.4 finished); screens can borrow another group's colour tables.
137. **Round 500**: The tool menu in Reshape by points too, one shared piece with the drawing's (2.4).
136. **Round 499**: The drawing's right-click tool menu in the battle map's popup plates (Shift + right click, Menu key) (2.4).
135. **Round 498**: Reshape by points and the earth editor's preview in the side's look (2.4); 2.18 clarified as a far-future tidy, icon passes ordered.
134. **Round 497**: Play's own placement hologram, [Modern] "Placement hologram", off by default (2.10 finished).
133. **Round 496**: The drawing in the side's own look ([Editor] Theme, T), the first of 2.4.
132. **Round 495**: The war map's own look as the earth editors' third view (2.3); Ctrl+Tab cycles the editors (2.8).
131. **Round 494**: Phase 2 begun: the editors' hand checks in TESTING.md (2.7); E opens Edit sector; walk-about's keys no longer edit the battle map.
130. **Round 493**: Exports for the original warn first, a plain line of what they change by themselves, and go ahead when chosen again; a wide save saved for the original comes out as its 30 sectors alone; Phase 2 laid out in order, 2.2 found done.
129. **Round 492**: More than 30 sectors (up to 50): warned once at 30, then drawn, played and saved in the engine's own sector block; Phase 1 done (1.10).
128. **Round 491**: The TEXT, OBJ and SFX editors (Ctrl+F8-F10) on one shared .ojd core, linked to each other and the AI editor; replays keep their data and save nothing while playing (1.7j).
127. **Round 490**: The AI editor (Ctrl+F7): AI.ojd explained and edited, kept to the original by default (1.7j).
126. **Round 489**: The game's texts over the battle map editor's battle (T; mods' texts.txt) (1.7j).
125. **Round 488**: AI tables over the battle map editor's battle (A: the war map AI's tweaks, a type's strength; mods' ai.txt) (1.7j).
124. **Round 487**: Scenery placed from U's Everything else (kept as `<save>.sceneryNN`), resource buildings on U, O shows the path nodes (1.9).
123. **Round 486**: Unit records over the battle map editor's battle (1.7j's first editor; mods' units.txt).
122. **Round 485**: WoWRevived.ini written as live lines, not commented examples (a player's report; settingstable::Document).

## Needing the owner (when the list above runs out, in the order they unblock work)

- **Play** what TESTING.md lists: the editor's battles, a match's Build List cancel on two machines, the force
  budgets (the arena will have measured them by then), random campaigns, network play by two.
- **On Windows**: whether the hooks' commands print to the command prompt; the launcher's save warning.
- **With the original game**: whether it loads what the save check says it does, renamed saves, more units to an
  object, and a trimmed then expanded archive.
- **The AI's next step**: whether a larger trained AI is wanted, where it would train (this container, the owner's
  machine, GitHub), how large it may be, and how it's published (beside the release).
- **Decisions**: the accessibility group (which options); menus ordered by the player (how, I22); a release and its
  version number (0.3.3 is still the version; 0.4.0 might mark the skirmishes, records and AI).
- **Frames of the original**: London's deployment spot (A5), the renderers (A6), combat checked by eye (A7), the Lake
  District placement; and E1-E2 (the unused Matter Transfer Station and Railway Platform: whether to finish them).

## Later, by design (noted, not in this list)

Rotation and first person (I17); manuals in the game (I12); scaling to every platform and the vector consoles
(I14, I20, I24); trimming to what the original accepts (I16); leaderboards and the RAID (I18); menus by a word (I22);
the crossover harness with ALTEngine (I25); version manifests
with wider counts (I11).
211. **Round 574**: 5.10, carrying in skirmish battles: skirmish::Settings carryFliers / carryBoats (carry=F:B, 0-5, a battle's only, tested), MakeSkirmishBattle giving the sector's attackers one route with cameCarrying / cameCarried, the battle's flierLoad / boatLoad from the seed and carryHold forced on; More choices' Attackers carried row (param 42, the ini's loads). SetUpGrounds counts the units aboard (riding groups had no ground costs, so Unload placed them far off); kept record tests/records/7C3A-11B2-5D40-1-carry.rec (Unload in it); More choices' description dropped for battles at 640 x 480.
212. **Round 575**: 5.10, carriers as table entries: warmap::CarrierEntry / CarrierTable / FindCarrier (its temporary overload deleted) / ParseCarriers, CarryRules::balloons / balloonLoad / extra; BattleMap::Setup::carriers and CarrySetDown; WarMap::CarrierCounter (carrying marked by the table; only a sea or sky carrier lifts its riders off land links); [Modern] "Balloons carry", "Balloon load", "Carriers"; the Carrying menu's descriptions as tips at 640 x 480 (tested: carrier table).
213. **Round 576**: 5.10, carrying research: [Modern] "Carrying research", [Tweak] "Carrying research hours"; warmap::CarryRules::research / grades, CarrierTable(r, players) gated by grade, DropChance; WarMap::CarryingNow, the Landers' (page 63) and Handling's (page 64) own pages and three enhancement items each, their texts (EnhancementItem, 0xF0 / 0xF3 on); Research::Own, skipped by SkirmishResearch; BattleMap::Setup::otherCarriers / dropChance, CarryLoad / CarrySetDown per side, DropRiders after a hit (no roll with the option off) (tested: carrying research).
214. **Round 577**: 5.10, the research screen in pages: [Modern] "Research in pages"; Research::Plan::windowFirst / windowSize, PageShown, VisiblePages, SetPageWindow (StepOpen and LastVisiblePage by the window); research::SplitPages; ResearchScreen::FitWindows / TreeBottom (the Human drawer's front 0x1A4, the Martian 470), the "Tabs n of m >>" tab (TabsCommand), PageLines with "More (n of m) >>" for the text and the proposals, wrapped texts a line at a time; FrontEnd::PodsMenu (Pods and research: the pods' rows, [Tweak] "Pod research hours" and "Carrying research hours" rows, Research in pages), Modern Gameplay fitting 640 x 480 (tested: research in pages).
215. **Round 578**: 5.12, the Windows and macOS CI: every `far`/`near` identifier renamed (windows.h's empty macros; wowdump's broke the Windows build from 567); the AI editor test's types kept in a local (macOS, -Wdangling-gsl); the workflow's per-runner job count (macOS's unlimited make -j); BattleMap's fractal undo keeping the paths; the Mac log's warnings in the engine's code cleared; tools/platform-check.sh (MinGW and clang syntax passes).
216. **Round 579**: 5.14's rest: [Modern] "Join replays", BattleMap::JoinPlayback, FrontEnd::ReplayKey (the record's orders and checksums to the join, then the player's; the side taken where the computer had both); [Keys] "Battle keep favourite" (F12), FrontEnd::KeepFavourite, KeepSeedLine (a campaign battle as a battle line: sector, faction, civil, defends, hour, a fresh seed); the replay's hint and notes (replayNote); DemoChoicesMenu (0x90C4), the Demo battles menu fitting 640 x 480 (tried: a joined replay's record verifies, 20 checksums).
217. **Round 580**: 5.10's rest done: BattleMap::MakeRiderModels / DrawRiderModel (each riding type's WOF at 0.6 of its scale, slung low under a flier, on a boat's deck, the count beside it), [Modern] "Riders drawn" (1) and the Carrying menu's three-step row; WarMap::MakeSkirmishBattle bringing in boats named in attackunits= when carry= gives them a load on a coast; resources/Multiverse/Seeds (Carrying - Humans / Martians), copied by make_release.py; round 578's lost doc headings restored.
218. **Round 581**: 5.13's first and third options: [Modern] "Scenery stays destroyed" (BattleMap Prop keyX/keyY and fell, Circle fell, the fallen left out after the scorch's own leaving out, FallenScenery() handed back with the bridges; WarMap::FallenPiece per sector, SaveGame\<save>.scenery beside the save), [Modern] "Rebuild the sector's buildings" (WarMap::RebuildScenery hourly, 48 hours a piece divided by the holder's resource ratios, as Produce); FrontEnd::MapBuildingsMenu with the bridges' two rows moved from Modern Gameplay; not in network matches.
219. **Round 582**: 5.13, the pods' craters and the scenery events: WarMap events SceneryFell / SceneryRebuilt / PodCleared (RunEvent's messages, Critical by [Event] "Scenery Rebuilt"), FallenPiece type -179 for a standing pod, RebuildScenery's first piece the holder can put right (a wreck the Humans'), the agent state's scenery down; BattleMap::LandPod(blasts), the kept pods before the battle's own, FallenScenery() with the standing pods, the Damage Layer's fade skipped with sceneryStays; MapBuildingsMenu's [Event] row (tried: a pod handed in stands, comes back in the .scenery as -179).
220. **Round 583**: 5.13 done, the map's own buildings in the Build List: [Modern] "Build the map's own buildings", [Mods] "Buildable scenery off" and its page (BuildableSceneryMenu); WarMap::MapOwnSceneryTypes (dat\1-30.nsb's types less the pod), SceneryBuildable, SceneryListed, BuildOptions' play branch; game::BattlePlaceScenery, BattleMap::PlaceBuiltScenery and builtScenery (kept as -type with Scenery stays destroyed); the placement's scenery footprint from Radius46 (tried: listed, red over the base, placed on open ground, kept in the .scenery).
221. **Round 584**: 5.11's first part, the war map editor's Resource views: WarMap::Deposit / DepositsText / ReadDeposits and depositEdits (ResourceGain, FacilityOutput), EditorWheel's Resource-view branch (5 a step, Shift 1), SaveGame\<save>.deposits (StartWarMap, SaveCampaign, WriteDepositsFile, a new campaign removes it), editUndoDeposits with each undo point, a wheel run one point; the editor's foot line EdStatusWheel (tried: four notches 0 to 20 in the file, Ctrl+Z one run back, the line fits 640 x 480).
222. **Round 585**: 5.11's second part, the war map's free function keys and macros: WarMap holdingsView (ShadeSectors' Holdings pass) and tallyShown / DrawTally (Finished, FacilityOutput, the counters' units), [Keys] "War map holdings view" F6 and "War map tally" F7 (Keys.cpp, SettingsTable); [Macros] (FrontEnd::StartMacro / RunMacro: keys through OnKey, wait:n, WheelUp/Down, file:<name> from Multiverse\Macros) (tried: F6, F7 and F10 = F3,wait:20,F4 in a war map skirmish, the panel fits).
223. **Round 586**: 5.11 done, the menu editor on Ctrl+F11: menulayout::Complete / WriteSection / ReplaceSection (a test), Menu::KeepEngineRows / ResetLayout / RowAt / RowShift, FrontEnd::MenuEditKey / MenuEditMouse / MenuEditText / DrawMenuEditor / ToggleMenuEditor (MenuFile.cpp), [Editor] "Menu editor", the Editors list's row (tried: the earth editor's menu, a row hidden, renamed, dragged, moved by Shift+Down, Insert, R, Escape; the Editors list's row; both fit 640 x 480).
224. **Round 587**: 4.6's camera, RideCameras.ini: core/RideCamera (Parse, File::For, ParseValue, FromModel, Section, Header; a test), BattleMap::RideCamsRead / RideCamsWrite / WalkRideTune / RideTypeName, WalkRideUpdate's seat from the model (auto) and the file, [Modern] "Ride cameras" (Display Settings' row, RcRow / RcTip 2558-2559), README-WALKABOUT.txt, a mod's own file read only (tried: a Scout Machine ridden, its section written with auto found 33.8 / 72.7; Ctrl+M and Ctrl+PageDown written; the file edited while riding, read again; pitch -25 looking down).
225. **Round 588**: Phase 7 begun, 7.1 done: the 26 TASKLIST [~] items finished or split (R4b, R9b, R10b, R7b, A3b, S5b, F1b, F5b, F8b, V2b, Q11b, C0h2, E6b, F6b, I1b, J1b, J1a2 the rest); S5's pods in the seed line: skirmish::Settings pods / podHours (a test), seedkeys, FrontEnd::gamePods (<save>.pods), PodRules, LinePods, More choices' rows 43-44 (SpRow / SpHours / SpSetting / SpTip, 2560-2563) (tried: a random campaign with pods=3 podhours=2, its .pods written and read, the war map's rules from it; the page at 640 x 480).
226. **Round 589**: 7.7, the Modern game preset as a file: core/PresetFile (Parse, Preset::Name / About in five languages, Base; a test), FrontEnd::FindPresetFiles (the main folder's Presets, then each mod's), the Presets menu's rows from param 10 applied over their base, resources/Presets (Modern.txt, README.txt) shipped by make_release (tried: the menu at 640 x 480 with the row, a click setting 16 settings, the ini written).
227. **Round 590**: 7.3, logs and clean-up: Settings::SetString logs each change ("Setting: [s] k = v (was w)", [Multiplayer] left out), the log's "Folders:" line (the game, the programs, preset files, mods); core/Tidy (Classify, Removable, Folders, Find, Clean; a test) used by Presets' Clean up the kept copies (no longer every .previous, which took the launcher's kept smackw32.dll.previous where the game and the programs share a folder) and the launcher's Options row 7, Tidy the install (rows 20 apart); PrCleanWarn in five languages.
283. **Round 646**: phase 2's land cover: warmap::LandCover (BroadRelief's height and slope, the water and towns' distance fields, four noises at the sector's scale; kinds taken by rank: rock 5%, fields 16%, heath 10%, woods 12%, meadow by water, grass) and CoverOf (kept per earth); ReliefLook::cover (the land's tint); procmap::AddCover (Frame::cover); `mapgen=7` takes each cell's kind from the frame (warped up to a pixel) for its crags, fields, heath, meadow and woods; wowdump's sNN-cover.ppm, sNN-trees.txt and --earth-picture's procedural layers; tests for both.
284. **Round 647**: phase 2's railways and none built on: railways::ClearOfLines (buildings 230-279 within the bed + 3 cells, tree circles 0xCF-0xD4 within + 1.5, of railways::Nearest) in BattleMap::LoadScenery for every lands kind; warmap::EarthRailways (railways::Linked pairs of adjacent sectors, chief place to chief place, A* in a padded box: on rail 0.3, else (1 + |broad change| x 10) x 0.7 on a road, a river +6, diagonals x 1.4142, never the sea; two running means of seven) and RailwaysOf (kept per earth, seed and percent); ReliefLook::railPercent / railSeed (every fourth pixel left, a dashed line); procmap::Version 8, AddRails (Frame::rails) and FrameRailsWorld (world units, Liang-Barsky to 8 units in, a point every 30 or less, pieces under 60 dropped); FrontEnd: q.rails and Setup::madeRailLines from them at mapgen 8 (BattleMap::LayMadeRails lays them in place of PlanFromPlaces); Earth.cpp's towns/cover/rails whatever the rivers setting; wowdump --mapgen-earth sNN-rails.txt (WOWENGINE_RAILS), --earth-picture; tests: "procmap: the earth's railways cut out for a battle map, and cleared of buildings (round 647)", "warmap: an earth's railways (round 647)", the pinned list's eighth (no earth: as 4).
288. **Round 651**: phase 16 prepared (not switched): procmap::MatchFrame (the map shrunk to the frame's pixels, a pixel land where most of its cells are dry, its mean height; landAgree; coastDistance between 4-way coast pixels both ways, the map's water opened by a square of three cells' pixels first, -1 where one side only has a coast; relief the Pearson correlation over pixels land on both, n >= 8; river edges met by water within two pixels' cells; road segments crossing the frame's edge met by class 10) printed per sector and as match~ by --mapgen-check; tools/arena.py takes the arena decided/undecided line, not the last "arena " line (a battle ending at three units or fewer had been lost from the table), the last units after it; FrontEnd: WOWENGINE_MAPGEN_OUT writes the made sector's CLS/ATM/NSB; measured: 5 earths x 30 sectors, 36 arena seeds, a 12-sector gallery (wowdump --terrain); a test.
293. **Round 656**: `mapgen=12` (procmap::Version 12), the owner: "Carry London river on": warmap::RiverFlow's capitalSector (the Humans' home): from the home's pixel of the most drainage, down `to` to the sea and up the largest predecessor for 2·sqrt(the home's pixels) + 8 steps, flow 4; FrontEnd passes geo.humanHome at mapgen 12 (the cache keyed by it), the war map's look (`capitalRiver`) too. ProcMap: flow-4 reaches (`thames`, half 4.5) kept out of phase 5 and cut after JoinLand, shaken as the others (none at the edges); on the home's map each point within the base's reach + 10.5 pushed out to it (none within 16 vertices of the edge); else round 654's own river. A test on two generated earths; version 12's hash (11's) pinned.
292. **Round 655**: the default switched (the owner: "Switch the default"): skirmish::DefaultLands 5 (OldDefaultLands 4); Describe(all) writes mapgen= whatever lands (the menu's line), and FrontEnd's Skirmish choices move a kept line with lands=4 and no mapgen= to 5 once; EeLandsProcedural without "(experimental)". A test.
291. **Round 654**: `mapgen=11` (procmap::Version 11), the owner: "Hills and cliffs first": big hills (2-4, R 14-26 scaled by min(W,H)/200 clamped 0.5-1.3, P 70-120, best of 60 by height clear of the kept places; a ragged outline, a smoothstep profile, a steep arc held as `hillFixed` through LimitSlopes' upper envelope); sea cliffs after EaseShores (land 1-2 vertices from open sea, Fbm >= 0.56, 30-120 high, held); the held ground restored after EaseShores and cleared under roads and settlements before their LimitSlopes. Request.capital/capitalX/Y/Reach: 2 a Grampians plateau (base + 84) in three rings 4 wide and 28 apart, held; 1 a London river (half width 4.5, the course across the land with the most land along it, bending past the HQ) carved after JoinLand so its crossings are bridged; Made.capitalRings/capitalRiver. FrontEnd sets the capital from the home's sites; ByLand gives a generated earth's home its capital's AI.ojd plan, moved onto the borrowed land's HQ site and clamped into its sites' box; SkirmishBase fits every piece of a generated home's plan. WarMap::RaiseEnding (the queue cleared, the box reset, no pending battle), MapBattle, the visit and BoxCommand 0x8072 refused while ending; SetHomeEndsGame (`[Modern] "Losing the capital ends the game"`, a match rule), HoldsNothing ends the war when off. A test; version 11's hash pinned; the docks test's seeds widened.
290. **Round 653**: `mapgen=10` (procmap::Version 10), the owner: "Improve maps more": after the classes, a tidy pass (groups rock 8/9, farmland 6/14, brown 7, meadow 15; 4-way pieces under 8, 150, 16, 16 cells take the commonest neighbouring class of 4, 5, 6, 14, 7, 15; then holes of 4/5/7/15 bounded only by farmland under 150 become 6 or 14; pieces holding a keep vertex or a settlement cell not filled), classCells recounted and fieldTone recomputed from the blocks; heights: hills Fbm 3 octaves (not 5), detail a third about 0.5, the dry land's 0-1 height through t^1.4; own rivers' step score Smooth(rz, /7) x 0.3 (from /9 x 0.12); the earth's rivers' shake plus (Fbm /24 - 0.5) x 6 each way, times min(1, edge distance / 16). Versions 1-9 byte for byte; version 10 pinned 0x3266714551029d09; test "procmap: the classes tidied, the land more level (mapgen=10, round 653)". Five earths: 1,500 of 1,500 non-site measures in range; match land 88.7-92.4%, coast 26.7-35.1 px, relief 0.72-0.83, rivers 640 of 729, roads 1,707 of 1,711; the arena over 36 seeds: 13 battles decided against 17 on the originals, the same result on 30 seeds (25 with mapgen=9) and the same side ahead on 35 (33).
289. **Round 652**: `mapgen=9` (procmap::Version 9), the maps nearer the originals (the owner: "Improve maps first"): fields in blocks 14-22 x 10-16 with a tone each (fieldTone, 1 + block hash % 251) passed to PainterFor, which paints a toned field cell three texels in four as mainOf(class, tone) (the look's pick keyed by the tone), keying the shared patches by that texel so same-coloured fields share them; the looks picked among OriginalLooks() with a fields (class 6) look; the earth's cover through a 5 x 5 mode filter (coverSmooth); the grass, meadow and brown noises 2.5 times broader, heath 13 from 7; crags: the frame's rock cover per vertex box-blurred (R 5, twice) and lifted by min(1, 1.6 rk) x (0.35 + 0.65 ridge^2) x 80, ridge 1 - |2 Fbm - 1|, on land, 3-240; the necks by Dijkstra over a noise cost 10-40 a vertex instead of breadth first, Half 3-6 by Smooth along the neck; the headland's distance x (0.75 + 0.6 Fbm). Versions 1-8 byte for byte (hash test, version 9 pinned 0x57f8ec354ea4beee); test "procmap: crags raised on rock, broader patches (mapgen=9, round 652)". Five earths: 1,500 of 1,500 non-site measures in range; match land 88.5-92.2%, coast 26.7-34.0 px, relief 0.69-0.81, rivers 636 of 729, roads 1,708 of 1,711; the arena over 36 seeds: 14 battles decided against 17 on the originals (as in round 651), the same result on 25 seeds (29 before) and the same side ahead on 33 (34).
287. **Round 650**: phase 14, speed: landmaker::WriteCls makes each row's patches on threads (an atomic row counter, at most 16 threads, one under 16 rows; the thread_local drape shifts and painter read first for them; the first exception passed on), then de-duplicates them serially in the old order, so every Write*Cls's file is unchanged; landmaker::SetWriteThreads (0 the machine's); wowcore links Threads::Threads; procmap::Made::timings / totalMs (eight stages, steady_clock only read); FrontEnd logs "sector N's map made in M ms (...)"; wowdump --mapgen-earth prints "made in N ms", WOWENGINE_TIMINGS=1 the stages; test "procmap: the same map made on one thread and on four (round 650)".
286. **Round 649**: phase 13 finished, procedural maps packed for WoW.exe: package::Procedural (version, sectorSeeds, AI.ojd's bytes) as PackMaps' last argument; package::ProceduralRequest (the sector seed through skirmish::WithSubSeed; size, cell, row step and height scale from the original's CLS header; coastal from the war map; the original's entry points, deploy::EntryPoint for 1-99 and move classes 0 and 5, as kept-dry discs, road ends and boat entries; AI.ojd's lists for the sector as sites and 4-cell discs, the first a road end); PackMaps makes procmap::Make's map, checks it with BeyondTheOriginal, writes procmap::MiniMap for both sides and the made scenery for every sector; EarthEditor's CmdEarthPack and wowdump --package pass it for a lands=5 line; test "package: procedural maps packed for the original game (round 649)".
285. **Round 648**: phase 13 begun, "Make this sector again": skirmish::Settings::sectorSeeds (sectorseed=N:S,..., written with lands=5), ParseSectorSeeds / SectorSeedsText / SectorSubSeed / WithSubSeed (splitmix of the sector seed and S x 0xD1B54A32D192ED03); FrontEnd's procedural q.seed through it (logged); MapPreviewMenu::CmdSectorSeed 0x90CB from WheelAt with Alt over a sector, "#S" drawn at each such sector's middle (middles kept with the picture), the preview's earth line leaving sectorseed out; SeedKeys' sectorseed in five languages; wowdump --mapgen-earth WOWENGINE_SECTORSEED; the battle map editor's .groundNN / .sceneryNN on procedural maps checked; test "seed line: sectorseed= makes one procedural sector's map again (round 648)".
282. **Round 645**: phase 2's towns and roads: warmap::TownsAndRoads (candidates every spacing/4 pixels scored by flatness, height, water near; greedy by score, spacing sqrt(mean sector land / 3) x 0.75; per-sector MST and one road per adjacent pair, A* with road reuse 0.3, river +12, shore +3) and TownsOf (kept per earth); ReliefLook::towns; procmap::AddTowns (Frame::places, Frame::roads); `mapgen=6` carves the frame's roads (1 cell either side, shaken) before joining the ways in, and lays its settlements at the frame's places; tests for both.
281. **Round 644**: phase 2's rivers: warmap::RiverFlow (Drainage's downstream kept; BroadRelief; BattleRiverArea, a sixth of the mean sector's land), procmap::AddRivers / Frame::river, riverWay; `mapgen=5` carves the frame's rivers (reaches pixel to pixel, half-width 1.6-3.4 vertices by flow, shaken by noise, banks over seven vertices) and none of its own; ReliefLook::riverArea -1 for such earths; test of a river carried onto a map.
280. **Round 643**: phase 1 `wowdump --mapgen-check` (procmap::MeasureMap: water, grass, fields, rock, roads, shore %, trees and buildings to 1,000 dry cells, main land %, slope; LandOf; the AI.ojd sites' share Landscape::CanBuildAt allows) against the 30 originals' range and averages; `mapgen=4` (Request::sites: a land site's 5 x 5 cells never road or paving; woods 13.8 to 1,000 dry cells); a test pinning mapgen 1-4 by hash of heights, ATM, CLS and NSB; BattleMap::LandHash mixed into the network check only; arena 6 seeds x mapgen 3/4.
279. **Round 642**: `mapgen=3` (procmap::Version 3): ways in on headlands and joined by broad necks before the shores are eased (boats' ways kept open); Request::rails from railways::PlanFromPlaces (shared with BattleMap::LayMadeRails), the rails' cells kept clear of buildings and woods, Railway bridges 447 where the bed's middle (1.5 cells each side) crosses 1.5-16 cells of water with two banks, embankments otherwise; docks (cranes 243, dockyard 246, paved quay, sound 692) on the sea (joined to the edge, 30 cells apart) by coastal towns and half the villages; walls and fences left out (none in the originals as scenery); mapgen=2 checked byte for byte against round 641's build; Made counts and docksAt logged with the made seed; wowdump --mapgen-buildings water column, --mapgen-make railways and -rails.txt; a mapgen=3 test.
278. **Round 641**: procmap::Make phase 8, `mapgen=2` (Request::version, procmap::Version 2): settlements by rule (farms, villages, a town with a street grid, paved lots and lamps), buildings beside the streets by their measured footprints (shops in their street's look), ground levelled under them, kept clear of trees, fields and rock; landmarks (lighthouse, water mill, windmill, stone circle, manor/abbey/castle); bridges 445/446 where roads cross water, fords otherwise; Made counts and places, logged by BuildBattleMap; wowdump --mapgen-buildings and --mapgen-make's buildings list; the mapgen=1 test kept, a mapgen=2 test; PROCEDURAL-MAPS.md 4a and 4b.
277. **Round 640**: core/ProcMap (procmap::Make: heights, the earth's coast and relief under the sector (FrameOf), rivers, ways in from the war map (WaysIn, BattleMap::Setup::entryPoint), roads by Dijkstra with fords, classes, tree circles, PainterFor with the 30 originals' measured looks in ProcLooks.inc, MiniMap); landmaker Ground.cls and WriteClsPainted; lands=5 / landmatch= / mapgen= (Skirmish, SeedKeys, the earth editor's and demo page's rows, EngineText 2694-2695); FrontEnd::BuildBattleMap's lands=5 branch; wowdump --mapgen-survey / --mapgen-paint / --mapgen-make / --mapgen-earth; two tests; PROCEDURAL-MAPS.md section 4a.
276. **Round 639**: docs/PROCEDURAL-MAPS.md, the procedural battle maps plan (lands=5, landmatch=, mapgen=; earth layers shared by the war map and battle maps; phases 0-16 with their checks); TASKLIST A6r; MAPGEN.md section 4 points to it.
275. **Round 638**: BattleMap::StartUnit: an unfinished emplacement (IsEmplacement, progress under 1.0) has its guns and turrets cleared and no part renderers (only its base, 0x48F7C0), logged; TASKLIST R16 done.
274. **Round 637**: WarMap decidedSector / decidedFrom (SectorDecided keeps the holder before it hands the sector over; FightBattle's holder from it; cleared as FightBattle ends); AnnounceBattleResult logs the result; FrontEnd::SaveOnClose from main.cpp's window close (not in a battle or a replay; a match ended as Quit does); SaveCampaign's failed write shown on the war map (EngineText SaveFailed, 2693).
273. **Round 636**: v0.3.5 readied: RELEASE-NOTES.md rewritten for what's new since v0.3.4 (updates 605-635), RELEASE-STEPS.md moved on to v0.3.5 (update 636, 232 tests, 0.3.6 after), README section 15's release line; old version numbers brought up to date in WoWEngine/README.md, PLAN.md, HOOKS.md, STATESPACE.md and TESTING.md.
272. **Round 635**: WarMap::ReleaseHolds (dragging, draggingSpeed, researchHeld, leftHeld, pressedCounter, the rubber band, counterDrag) called as OpenBox, ShowQuestion and the information page open; OnMouseMove does nothing more than note the mouse while a box or page is up. BattleMap: the end box clears miniDrag, dragging and boxActive. Was: the modal box took the button's release, so a mini-map drag outlived it.
271. **Round 634**: Auto Resolve and the war map's unfought battles by strength: WarMap::ResolveWinner sums AI.ojd weight x CrewOf over each side's units and constructions in the sector (0x441E70's measure), the head count then the holder on a tie; logged. Was the head count of battle units (a lorry group's five beat two ironclads). The minimap's dots (MakeDots) in the picture's own pixels, scaled as DrawPanels draws them: the large map's (M) had wrapped past 255 in the byte.
270. **Round 633**: Every key (Keys group KeysEvery, 86 rows "Key <name>", the row labelled by the key itself): FrontEnd::RemapKey (BoundKey over KeysEvery, not while CapturingKey) applied in main.cpp to keyboard, mouse middle / side and pad presses before anything else and before recording; modifiers moved by SDL_SetModState as the key goes down and up; input::ClickLeft / ClickRight rows clicking at the pointer; FrontEnd::NoteHeld / KeyHeld (keys held as pressed, cleared on focus loss) under WalkKeyHeld; Walk.cpp's Shift / Ctrl from the mod state; script words hold: / let:, and script keys through RemapKey; EngineText KyEveryHeading, KyEveryTip, KyFixed rewritten; 86 [Keys] rows.
269. **Round 632**: the rest of the keys rebindable: Keys groups KeysWalk (27 actions, "Walk ...") and KeysDrawing (17, "Drawing ..."); the battle map's "Battle walk about" (F8), "Battle hide the HUD" (F9), "Battle station's other side" (X); the editor's "Battle editor take off" (Delete), "Battle editor move here" (Insert); FrontEnd::BoundKey with an `only` list (walking: the battle map's F8, F9, F12 only, then the walk group); FrontEnd::WalkKeyHeld and BattleMap::Setup::walkKeyHeld for Walk.cpp's held keys; the earth drawing (0x907B) translated without Ctrl; EngineText 2640-2690 in five languages; KyFixed rewritten; 49 [Keys] rows.
268. **Round 631**: war map zoom (WarMap::SetView picture / land, landPixels scaled with ScaleInto; FrontEnd::WarView, ZoomWar, warZoom; wheel, + / -, Z; [Modern] "War map zoom"; [Keys] "War map zoom in" / "out" / "reset"; edge border and tool tip anchors in the picture's pixels; the agent's points scaled); the clock's table at 0x4BA470 made the game's (0-4, 6-16) and divided by "Game Frequency" (WarMap::SetGameFrequency); the speed keys' rebinding checked.
267. **Round 630**: the electric posts' lines hidden at wiring with no Power Plant (0x48BE30's 0x48C36B-0x48C3DA): Unit::wiresHidden set in LayFence for a finished post with a previous post when PowerPlants() is 0, skipped by DrawWires, cleared by PostPowerTick's first pass (0x48C650 -> 0x48B700); draw only; BATTLEMAP.md's provisional note replaced.
266. **Round 629**: the player's notes' options: [Modern] "Lock mouse" (FrontEnd::MouseLockWanted, SDL_SetWindowMouseGrab in main.cpp's fitPicture) and "Smooth key scrolling" (FrontEnd::SmoothScrollKey on the bound scroll keys, GlideUpdate each update, Screen::ScrollBy for WarMap and BattleMap, not while walking), both under Scroll Speed in Display Settings; [Keys] "War map speed 1"-"10" (KeyAction::arg, EngineText KySpeed; KyFixed no longer names the digits); Original Options (0x90C9, reset 0x90CA): seven [Tweak]/[Screen] rows as sliders, ApplyOriginalOptions; EngineText 2615-2639; README section 15.
265. **Round 628**: another player's notes (the owner's decisions in DECISIONS): Fences.cpp PostPowerTick / PowerPlants (0x48C650, dword_59E174; Driving Crushable and DrawWires honour powerDead); BattleGroup.goals, Unit hasGoal, UnitHealth goal, WarMap::SetUnitGoal / unitGoals (session, guarded by the place), MapPlaces negative slots (0x490F10 / 0x4222C0); WarMap::RetreatsGo (0x4217E0) also on the one-side ending, RetreatedRefs every group that left alive, Retreat item needs both sides (0x43D010); retreat arrow tooltip (0x487580); WarMap::ResourceBarAt / barHeld, Canvas::DrawSpriteRows blend (0x8113, 0x426A67); Screen::scrollSpeed in BattleMap::EdgeScroll; WARMAP.md and BATTLEMAP.md notes corrected.
264. **Round 627**: the owner's: [Modern] "Seasonal touches" retired (SeasonToday always on); IniStore::Retire (a value line or commented example and the comments directly above it, with the blank line before); settingstable::Retired / IsRetired, swept first in Document (the engine's start, the installer's DocumentSettings, RestoreDefaults); RestoreDefaults' foreign values and kept sections and Presets' lines skip retired names; tools/make_calendar.py's header; README section 15, README-FAQ. Test of the retired line leaving an ini, idempotent.
263. **Round 626**: the owner's check that losing a capital loses the war: both homes end it as 0x4212A0 does (EndsCampaign, already by the earth's homes); WarMap::EndCode by warmap::Geo's homes (a win on moved homes or a made earth had sent 0, played as DEFEAT); warmap::IsHome for the capital invasion sound 0x13A, the war map AI's stay (0.8) and front weights (2.0, 1.4) and KeyBuildingLost; the undefended capital left as 0x41AB00 has it. Then a player's report: the battle report's +0x6C the side holding the sector as the battle began (both FightBattle paths), so 0x41AED0's 0x13D / 0x13F (invaders repelled, attack failed) play. Test of the homes on both earths.
262. **Round 625**: a player's report (the capitals' maps blocked the Command Post): warmap::CommandBuilding (the capital's form only in the side's own home of the earth played) and IsCommandBuilding (that form, or the capital's on its own borrowed map; the game's test on the original earth); BuildOptions, FinishConstruction, SiteTaken, HasCommandPost, AiSiteObject and the AI's sector survey through them; SkirmishBase retypes a made earth's borrowed capital sites as on moved homes and orders the plan by its own map's HQ; the battle map's key building, start view, Scan and the home forfeit by the earth's homes. Test of both earths.
261. **Round 624**: TASKLIST N5, the owner's: core/Sha256.h (FIPS 180-4, a test of its known answers); net::Session protocol 5: Hello.challenge (the host's 16 random bytes each connection), MsgPassword (SHA-256 of challenge + password, empty for none), PasswordAnswer, SendSetup held for the right answer, Refused; FrontEnd mpHostPassword / mpJoinPassword (never written), the Password rows on Host Game and Join, a direct host listening again after a refusal (MpTurnedAway); Button::secret / reveal, ShownText (drawn, the caret, CaretFromX, AgentButtons), Alt+V and the swallowed "v", Ctrl+C / X refused while hidden; Menu::SetLastSecret; `--match-password`, hidden on the log's command line; EngineText 2612-2614. Then the owner's check of the list and the docs: TASKLIST N5, J1b, K1, item 24 ticked, J1e, J1f, K2, 24a brought up to date, A6g / A6h / A6i's second uses renamed A6o / A6p / A6q, Phase O's note on languages corrected; README-MULTIPLAYER.txt's Balance and Password; README section 15.
260. **Round 623**: the owner's choice: launcher/OriginalOptions (Resolutions from SDL's display modes and the old list, SetResolution's writes as Form1.cs comboBox2: Size, Support screen size, BuildList Top from the real height, the four sound borders from the base size, ddraw.ini [ddraw] width / height; the presets as comboBox4; the side's strength at each start as button1 / button2; Form2's ranges and Restore; OBJ.ojd's six turret bytes through a temporary file; FilesForOriginal: the size's backgrounds, the war map's TEMP files at 1600 / 1680 / 1920 wide or its MWM below, mmini, dat\extra\HD with Enhanced assets, the 24 px counters over them); WoWLauncher's page drawn from Rows, right button / wheel / Shift; PrepareOriginalSizes puts FilesForOriginal's list. minimaps::Halved and SwapArchive's fallback (the test grew). WoWEngine/maps' 61 loose files taken out as the owner did.
259. **Round 622**: the owner's choices: core/LargerMinimaps (IsMinimap, Doubled: Sprite decode, each pixel made four, EncodeSprite, FFUH packed as the input; MakeLarger; SwapArchive: each HMIN / MMIN entry compared with the loose regular copy and the larger one, swapped only between those two, written through a temporary file only for a change, regular copies kept loose first when missing); Installer::SetLargerMinimaps; wowinstall-cli --larger-minimaps; WoWEngine/maps/extra/larger (60 files, 1.2 MB); WoWLauncher's PrepareOriginalSizes puts dat/extra/UNITS' 24 px counters in DAT with the backgrounds, startGame swaps MAPS.WoW; the options page's rows 18 apart (eight), a new page over the picture (originalRows, 21 rows). On the real MAPS.WoW: on, on again (nothing), off: the disc's archive byte for byte. Test: "minimaps: larger ones swapped into the archive and back, byte for byte".
258. **Round 621**: the owner's notes: maprepairs' land22 hole (RepairLand22Hole): the nine vertices (73,149 74,149 75,148 75,149 76,148 76,149 77,148 78,148 80,148) at 1 set to 253, taken as land22's (176 x 176) only where the vertices either side of them (columns 147 and 150, rows 72-81) are all 200 or more; on the disc's LAND22.CLS the result is WoWRevived's maps/LAND22.CLS byte for byte, and a second run (or the loose fixed file) changes nothing. Test: "maprepairs: land22's hole filled once, other maps untouched". The digging: the 60 loose minimaps are the disc's stored bytes exactly; the old launcher's AssetLayout swapped MAPS-Regular.WoW / MAPS-Larger.WoW; Phase O written in TASKLIST.md.
257. **Round 620**: the owner's notes: maprepairs' land08 fork now a fixed parallelogram (corners 3261,1659 3332,1618 3476,1732 3410,1782 in GroundImage's picture, the block's hull pushed 7 pixels out), texels 96 and 7 inside it given the texel 300,237 on (outside it); taken as land08's only where at least 15% of it is sleepers (128); 6,841 texels, 129 patches on the original's file; on round 619's output 112 patches, the ground the same but one texel. WoWLauncher's UpdateInstall calls Installer::RepairMaps whenever the update number changes (logs "Maps: ..."). Checked: wowinstall-cli --repair-maps twice (repaired, then nothing), render.
256. **Round 619**: the owner's note: core/MapRepairs (land08, 301 x 176): the fork block found in GroundImage's picture (x 3268-3469, y 1624-1776; 6,007 texels of 96 where a 9 x 9 window is at least 60% 96 and 128), each given the texel 300,237 further down the line; landmaker::RepaintCls rewrites the 118 patches that change at the end of the patch data (none shared), the rest of the file byte for byte (6,260,887 to 6,281,389 bytes). Installer::RepairMaps (Finish, wowinstall-cli --repair-maps) on MAPS.WoW: written back identical but for LAND08.CLS (checked: WriteKat of the unchanged entries is the original byte for byte); a second run changes nothing. BattleMap repairs the bytes as it reads them. Test: "landmaker: RepaintCls changes the texels asked for and nothing else". Checked by render (wowdump --terrain) and screenshot.
255. **Round 618**: the owner's note: BattleMap::CheckBattleEnd calls BuildHost::SectorDecided as the battle is decided (not in a network match with bots), and WarMap::SectorDecided makes battleSector the side's left in it, so ItemEnabled's holder side (0x43C7F0) is the winner's while play goes on; FightBattle settles the losses on leaving as before. Checked: Multiverse battles 1 and 3 attacked and won with atchooo log "sector n decided on the battle map, now the player's".
254. **Round 617**: the owner's note: FrontEnd::Update works the screen's point out again from pointerX/pointerY (ToScreen) when the screen changes (mouseScreen) and passes it to the new screen's OnMouseMove; Draw places the game's pointer from the picture's point each frame (DrawCursor takes the screen's point), so the menu centred over a larger map no longer drew it off toward the bottom right. Checked at 1920 x 1080: the old build lost the pointer from view on Escape, the new keeps it in place on opening and closing.
253. **Round 616**: the owner's log (WoW Engine's options off, so "Music holds as the original" = 1) showed MusicPlaysOn never ran; it now reads [WoW Engine] "Music plays on past the menus" (default 1, untouched by the options switch and presets: PresetValue skips [WoW Engine]), a check in Sound Control (SnMusicOn/SnMusicOnTip, 2610-2611) with WoW Engine's options on. Tested headless with the owner's settings: track 2 on the war map and track 4 in battle play on past the menu.
252. **Round 615**: the owner's notes: CmdEditCampaign refuses a blank or all-space campaignName (logged "Campaign: no name yet"), CnNameFirst (2609) as Begin Campaign's tooltip; FrontEnd::MusicPlaysOn on resuming from CmdWarMapMenu / WarMap::ResearchCommand and BattleMap::MenuCommand (any track playing plays on, the step's timer its time left; not with "Music holds as the original" or the music off); check_config's RESOLVE click (511, 523) for 614's Keys row.
251. **Round 614**: the owner's look at 613: the originals' railway bed measured (tools in the scratch: a cell's corner span 0.1-4.2 on class 11, grass 2-7, made maps 2-9); package::MakeSector grading the borrowed bed (its corners, water's edge included, the mean of themselves and their bed neighbours 3000 times, then fixed for LimitSlopes; all eight railway maps at or below the original's span) with levelRails; BattleMap::GradeMadeRails for a seed's lines (each line's profile sampled a cell apart and smoothed 200 times, the bed 60 each side set to it and 80 more eased, class 11 under the bed; 2-5 to 0.5-2 on the seeds tried) and the ground picture drawn again over it; [Modern] "Level made railways" (1; on in network matches) on The map's buildings (MbLevelRails, MbLevelRailsTip 2607-2608); FrontEnd::MenuLook by the held map, MenuOver through it and four menus moved onto it; Keys on Campaign Options and Battle Options (KeysFirstPage); the paged-menus row widened; Earth.cpp's pictures padded to 1921 x 1081.
250. **Round 613**: the owner's look at a Multiverse game: AI.ojd's sites and both factions' sites remapped by warmap::LandOf on a generated earth (FrontEnd ByLand, in StartWarMap and ApplyAiOjdToGame), so a made sector borrowing London has London's plan (187 buildings, measured on seed 4F2A-91C3-0000-2 sector 12; the Thames had sector 12's 67); [Modern] "Layered war map, Humans" / "... Martians" as rows on Made earths' look (EngineText RlPaintHumans to RlPaintRelief, 2602-2606), As made resetting them, 2 (Relief) the default for both; skirmish::DefaultLands 4 for the menus' line (a line without lands= still the original's maps); docs/MAPGEN.md, the map structure's deep dive, and its step 1 (package::MakeSector keeping the original's ATM class wherever land stays land and water water, unless a larger map; measured equal on LAND04/08/30); MgRow and MgSame shortened in four languages; WOWENGINE_SUMS_LOG (each checksum logged) and the demo-taken record's checksums written again for the made map's kept ground; TASKLIST A6g (level crossings, bridges) and A6h (made battle maps' default).
249. **Round 612**: the owner's look at 611: railways::Plan pairs the exits through the junction (the most nearly opposite first; a leftover to the straightest edge point clear of the others by a quarter of the shorter side) as Catmull-Rom curves sampled about every 30 world units, laid straight between (curves off), so RailLines and the drawn track agree; landmaker::StripStroke::inner and StripPath::inner, LayStrip skipping a band's middle; LayMadeRails' two passes (the bed 110 wide, then every line's tracks, 88 wide, inner 12); the tests for the pairing; TASKLIST C0k's translation order (Greek, Russian, every language; text, then VOX).
248. **Round 611**: the railway plan's steps 4 and 5 (TASKLIST A6f): railways::Linked (a link's railway from the earth's seed, the same both ways), EdgeExit, Plan (each exit's leg to a junction the sector seed puts in the middle 35-65%%, bent once; one exit runs on to the far edge), StraightStretch; Landscape::WorldYToScreenY; skirmish::Settings::rails (rails=, 0-100) and its SeedKeys entry; the earth editor's Railways row (EeRails); FrontEnd gathering each land link's exit (deploy::EntryPoint of EntrySector, scaled to a larger made map), railSeed (SectorSeed) and railSourceMap (sector 8's); BattleMap::LayMadeRails (madeRails, madePaths 100 wide, railSourceGround), LayPath's source ground, LayStrip without the same-size rule, RailLines with madeRails; station::RuleStations and [Modern] "Stations on every railway" (MbRuleStations, not in network matches); the tests.
247. **Round 610**: the Matter Transfer Station (type 122) and its bonuses: Research::AddTypeItem (an item from the type's records at the end of the Repair Facility's page, 33, after an older save's), DoneText / Placeholder / Item::infoText (Research done lines: the information page's text, else 0x212 and the name, for a missing, "Unused" or "not used" line); WarMap::MatterTransferBy in BuildOptions (the Repair Facility's builders, the player's or a match's), SetMatterTransfer / SetMatterBonuses from FrontEnd::StationOptions, MatterHolder, EconomyPhase's pooled supply, RouteHours' Organisation (2x); [Modern] "Matter Transfer Station" (1), "Matter transfer" (0), "Organisation" (0) on The map's buildings and in MatchRulesText, "Research done lines" (1) on Research and Pods; MbMts, MbPool, MbOrganise, RdRow and their tips in five languages; the test.
246. **Round 609**: balance for network matches (a player's report: "martians can steamroll through the humans"): the arena first (tools/arena.py, attack 200, garrison 60, size 1, 16 seeds each way, 9,000 ticks: the Martians stood in 14 of 20 settled battles; docs/arena/balance-609-*.txt), then game::MatchOptions::sides in the start message's briefings byte (bits 1-4; old bytes 0), SideEdge and EdgeOf (2-4 the Humans +10/20/30%, 5-6 the Martians +10/20%), FrontEnd's MatchSides on the war map's armour, manufacture and research and the battle's armour (from 1 the Enemy figures made the Friend ones); [Multiplayer] "Sides" (1, even) on the host's menu as Balance, in the match's info and restored from a save; MpBalance, MpBalanceTip, MpSides0-6 in five languages; the test.
245. **Round 608**: the railway plan's step 3, both bonuses as options (TASKLIST A6e): core/Station Tally, Standing, Count (pairs half a turn apart within 320), ProductionFactor (0.10 a station, 0.10 a pair), RailFactor (0.5 an end), SectorStationCount; BattleMap::StationTally from the standing type 59 props and PropHeading; WarMap stationDefaults / stationTally / Stations / SetStations (with sceneryStays) / StationsText / ReadStations (SaveGame\<save>.stations), StationProductionFactor in Produce's dt, RailServed (held, Human, a station), RouteHours (leg by leg, land units) for StartRoute's hoursLeft and the attack label; FrontEnd::StationOptions in both option paths ([Modern] "Station production", "Reinforcements by rail", off; none with Railway stations off, a made land or a network match); MbStationWork, MbRail and their tips in five languages; the test.
244. **Round 607**: the railway plan's steps 1 and 2. core/Railways (Trace: the railway bed's cells, ATM type 11, followed across their width from seeds with a clear axis (PCA, 3:1), steps of 2 cells re-centred on the band, through gaps of up to 10 steps, stopped at another line, kept if 15 cells long and three quarters solid, run on to a near edge, simplified to half a cell; Nearest, Length, At, Straight), checked on the 30 maps. core/Station: 360 headings, Snap (CentreOffset 100, SnapReach 260, straight over 130 each way, the footprint's ground clear), SectorStations from rough points snapped; Beside and LineOffset gone. BattleMap::RailLines (traced once, the editor's kind 1 paths added), StationSpot(flip) inside 200 of the edges, PropHeading; PlaceBuiltScenery and EditorPlaceScenery refuse a station off a railway; UpdatePlacing's station branch (the raw mouse point, no easing, the ghost remade at each new heading, StationHoloW/H 320 x 260); X and the wheel (PlacingWheel); EditorDragDrop keeps a station on a railway at its heading; CutOutScenery's heading. The test checks the line functions and every degree's gtype.
243. **Round 606**: 7.8's first part, the railway station (TASKLIST A6c): core/IobMaker (MadeFace, MadeIob, MakeIob: the faces seen rasterised with a depth buffer at the game's angle, each face's pixels cut into patches of at most 127 x 255, split at empty rows, flat lit by its normal, see-through where another face owns a pixel; the header's width, 0x12 and 0x16 from the extent; every face packed in an atlas for the Walk about mesh; a test), core/Station (the model in design units scaled 1.5, its paints Brick, Wall, Gable, Slate, CanopyRoof, Under, Valance, Paving, Paling, Board; 72 headings as gtypes 0x7E00 on and dat\\station_NNN.iob; ApplyType giving type 59 the cottage's armour and parts; Beside and SectorStations' table for sectors 8, 10, 16, 19), Resources::AddMadeGTypes and LoadFile's MadeFile, type 59's heading in the .nsb and .sceneryNN, BattleMap::StationSpot for the editor and PlaceBuiltScenery, WalkIobMesh's made mesh, [Modern] "Railway stations" (MbStations, The map's buildings).
242. **Round 605**: v0.3.4 out, the version 0.3.5 (CMakeLists.txt, update 605). Players' reports: BattleMap::AddingToSelection(kind) and SelectKind (1 vehicle, 2 an armed construction), Shift + click adding or taking out a gun, the drag box's second pass for guns, SelectMembers selecting buildings' own groups rather than regrouping; Crushable with the fences' posts (0x48A8B0) and Unit::wireCut (0x48B630, set in PostGone); Die's post explosion fired by its fence (0x48A28E, u.group and u.fenceOf), so 0x488200 spares the wire; DrawBuildWindow's supply product 1 with resourceCheat.
241. **Round 604**: v0.3.4's release prepared: docs/RELEASE-NOTES.md rewritten (what's new since v0.3.3; the Discord split checked, four messages), docs/RELEASE-STEPS.md (the release run, the draft's checks, publishing, the Discord post, the version to 0.3.5 after).
240. **Round 603**: the Windows CI's three failing checks: tests/Test.h CHECK_EQ copies its values (a reference into Parse's temporary optional read freed memory under MSVC), SaveTests' fixed save read in its own scope before remove_all (Windows won't remove an open file).
239. **Round 602**: menus paged only when needed: FrontEnd::MenuRoom(list, menu), the menu flag taking the screen's room without Longer menu pages under [Menu pages] "Only when needed" (SettingsTable; Display Settings' check, PgNeededRow / PgNeededTip 2573-2574), used by MenuFile's two rooms and MenuArea; lists and the "has room" extras unchanged.
238. **Round 601**: the launcher's Options Tidy row only while there's something to do: core/Tidy's tidy::Version (1), [Install] "Tidied" (SettingsTable), main.cpp's tidyDone (scans only while the install's version is older, half-written files only, writes the version when clean), tidyLeft and tidyRowShown, the row erased and Back's index following it; a Tidy click writes the version.
237. **Round 600**: paged menus: Menu::LayPage's page row at the next row's place (no +8), ApplyLayout gives it the slider glass 0x346/0x348 and no plate, widened to a pinned way back (Screen::DrawButton's lit frame for it); FrontEnd::Show drops the entered menu's stored page (or the left one's when going back); SwitchSide(keepMusic) and borrowingWarMap for the models page; ReskinDump as steps (ReskinSteps, ReskinStepUpdate, ShowReskinProgress, CoDumping 2571; Cancel, CmdColourDumpStop 0x90C8 and CoDumpStopped 2572, also the page's centring) with OBJ models, sprite PNGs, land and palette PNGs, the tables as text, the originals in "original files"; WOF/IOB OBJ export leaves out map_Kd for an empty texture.
236. **Round 599**: the FLAC rip's "changed" only for a track the install had (FLAC decoded and compared with the disc's samples, or a WAV read and compared) whose music differs; the same music left unwritten; a fresh install lists none (Installer.cpp, core/Flac included).
235. **Round 598**: the owner's three after 597: Installer rips straight to FLAC with [Install] "Music as FLAC" on (the track read into memory, install/Shrink's new WriteCheckedFlac: encoded, decoded, written as .flac.new, read back, renamed; a WAV only when that fails); the launcher's Tidy or shrink a page of rows (tidyScreen, --tidy) in place of SDL's four-button box, which on Windows came out wider than a 1080p screen; LeftToShrink (Dat.wow against [Install] "Packed Dat.wow", which Shrink now writes; the WAVs left) decides the rows, and with nothing left the Options row is Tidy the install; the shrink's result one line at Options' head; HooksTests checks LeftToShrink before and after and WriteCheckedFlac.
234. **Round 597**: 7.9, the install made smaller: core/Repack (Sprite: runs joined, rows shared within and after their frame, kept only when the pictures match; Kat: entries with the same stored bytes share one offset, every entry read back and compared, written beside), core/Flac (Encode: fixed orders 0-4 and LPC 8/12 by Levinson-Durbin with 14-bit coefficients, Rice partitions estimated from sums, independent/left-side/right-side/mid-side; Verify by dr_flac; ReadPcmWav), install/Shrink (ShrinkSettings [Install] "Smaller archives" / "Music as FLAC", Shrink: archives when they gain 64 KB, tracks two at a time, the playlist; TrackFile), Installer (a FLAC kept for the same release, a stale FLAC removed on a fresh rip, the playlist by TrackFile), the launcher (Phase::Shrinking, after an install by the settings, Options row 6 Tidy or shrink with its four-button box, HasMusic takes .flac), wowinstall-cli --no-shrink, _inmm.dll LoadFlac; tests for each; Dat.wow 25.3 to 22.8 MB and the music 415 to 257 MB on the English install, the engine's frames the same pixel for pixel.
233. **Round 596**: H1 on the war map: WarMap::SetHealthRow / HealthRow (FrontEnd sets it from [Modern] "Health boxes a row" beside SetBattleOrder, both places), the counters' strength pips through hud::PipAt in rows (the one row of at most 8 when 0), the original's strongest-first sort kept; HbTip and the setting's note name the war map; V034-PLAN 5.10 ticked; checked by screenshots at 0 and 2.
232. **Round 595**: the contested-battles queue: SaveFile::battleOrder written as the BTLQ block at the very end (after RTSD; Parse takes either off first), ContestedSectors / AddNewBattles (ApplySaveEdit appends what an edit made contested); WarMap::Contested, BattleOrder (the kept order's still-contested sectors, then in the editor the new ones), BattlePlace, BattleSooner; DetectBattles walks the order first, then by number; [Modern] "Battle order" (on; always on in a match); the editor's sector menu row (CmdEditBattle 0x90C7, BqRow / BqTip) and Modern Gameplay's tick box (BqCheck / BqCheckTip, 2567-2570); HooksTests "the battles' order"; checked in the game with sectors 15 and 8.
231. **Round 594**: B1: SaveFile writes the other side's route objects' places (route, object) in an RTSD block at the very end and Parse sets their list to 1 (the original's routes hold no side; UseSave made every route unit the player's), WarMap::SaveData sets a route object's list from its counter; HooksTests "the other side's units on routes stay theirs" (start-file ids all 0, so places, not ids). H1: [Modern] "Health boxes a row" (5; 0 the original's one row of 8), hud::PipRows / PipAt, LayOutGroupIcons spaces every icon to the largest group's rows, DrawGroupIcons draws each row centred; CoreTests "health boxes in rows"; Display Settings row (HbRow, HbOriginal, HbTip 2564-2566).
230. **Round 593**: 7.5, the docs read through: README section 15, WoWEngine/README.md (0.3.4, menu-check, dr_mp3/dr_flac, the release's contents, the road map at 592), MODERN, HOOKS, NETWORK, SKIRMISH, TEXTURES and the eleven readmes in readme/ checked against the code (menu names, Side swap's row, Walk about drawing 3, 2-50 sectors, Ctrl+F1-F10, pods on made earths, textures read with any mod on, research page names unpadded, no docs\ links or round numbers); Colours.cpp PlayerIcons looks in the overlays first so a mod's icon wins; UI-ICONS.txt said to be unread. B1 extended with the Repair Workshop report and the contested-battles queue.
229. **Round 592**: 7.4's menus: WOWENGINE_MENU_CHECK (Screen::Draw for rows, Canvas::DrawString for text off the screen) and tools/menu-check.sh (every 0x90 menu, five languages, 640x480, on a copy of the install); LayOutMenu pages any menu taller than the room (Menu::ApplyLayout no longer returns early when the rows are the same but too tall); Menu::FitWidth widens the full-width rows (Button::widen, Canvas::DrawSpriteWidened drawing out the middle column past a clean run) or ends a row with "..." and its caption as the tip; WarMap::Log wraps a message wider than 520 - 0x28; FitLine for the drawing screen's status; FrontEnd::ShownPath for "Saved as a mod"; 125 findings to none. Queued: H1 (health boxes in rows) and B1 (the editor's Martian units under the Human player after a reload).
228. **Round 591**: 7.2, crowded battles faster, measured with callgrind (a size 2 skirmish, attack=999 garrison=99, 1,200 ticks: 53.0 to 22.1 billion instructions; an ordinary size 2 battle about four times faster in the arena): BattleMap::InsertView (an object put where a stable sort would, the list sorted once a tick by RekeyViews when an update has moved keys), UpdateEffects' views moved after the walk, PoseLightViews (the units' lights' views in one walk), PropGrid for ObjectAt's scenery (propMoves from the editor); records, sweeps and the arena's lines the same; TASKLIST P2 done, the rest P2b.
