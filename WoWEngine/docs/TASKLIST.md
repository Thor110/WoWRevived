# The task list (round 381, the engine at update 374; from round 391 the standing list, worked through phase by phase)

Everything still open, in the order it would be done: the owner's notes of rounds 368-381 (docs/MULTIVERSE.md,
docs/FRACTALS.md), docs/REMAINING.md's lists and the session's tasks (X1-X16, M1-M6, MV3-MV6, R0). Each item names
where its detail is. Ticked items stay a round, then move to "Done" at the bottom. REMAINING.md stays the overview
of what the engine is; this is the list to work from.

## The order of work (round 393: every open item, in the order it's being done)

The phases below hold each item's detail; this is the one list to work down, top to bottom, jumping back only where
a later item needs an earlier one. Ticked here as they're done.

**The release cut** (round 415, the owner: "let me know when we can look to pushing a release ... a few multi agent
reviews right at the end looking for bugs and duplication"; "focus on all the main game features ... before working
on the trailer"). The list below is far longer than one release: much of it (D, E, G, H, J, K, O, N, most of V) is
years of work the owner has marked as after the release. What stands between now and the release:
- [x] R1. The sweeps (I2, round 415): 40 battle seeds, 12 each of war map campaigns, Multiverse earths and civil war
  battles through tools/seed_sweep.py, and 12 war map and Multiverse runs of 1,800 ticks checked for their exit and
  warnings: all ran clean. Found and fixed: a Multiverse earth left on random sectors had 2 once its line was read
  again; the engine's own words in English when TEXT.ojd lacked them, not the install's language; two rows too wide
  for their menus (Modern Options in four languages, Presets in English); the menus checked in all five languages.
- [x] R2. A run of the workflow on GitHub (release unticked; round 418: the owner reports Windows and the DLLs green): the Windows job building WoWPatches' two DLLs for the
  first time (the owner). (Round 417: the first try failed on MSVC's missing M_PI; fixed, and every file's standard
  headers made explicit. Windows hadn't built since update 390, each run cancelled by the next push, so a run left
  to finish is what's needed.)
- [ ] R3. The owner's hand checks on Windows: an install from the discs; the original game from the launcher's
  Options (its movies, .mp4 and the disc's .smk through smackw32_original.dll); a match through wowrelay
- [x] R1b. The seeds and the state space variables fine-tuned before the release (round 420, the owner): every seed
  key explained (core/SeedKeys.h, tested), counted (core/StateSpace.h) and its range kept; versions loadable by all
  that follow (saves and records name their update; lines of older formats read). (Round 423: every key of every kind
  of line tested to be explained, every number pushed past its range read back inside it; round 426: a last sweep of
  48 battles, plain, civil war and large with fortresses, 900 ticks each, all clean)
- [x] R4. The multi-agent review (the owner's, at the end): the source read for bugs and for duplication, each
  finding checked before it's fixed; the fixes, the tests, records, sweeps and configuration checks again. (Round 424:
  three reviewers, multiplayer control, performance and rounds 418-423, their findings checked and fixed; round 425:
  the formats audit, its TEXT.ojd risk fixed. A full "run the review workflow" across the whole source stays the
  owner's call) (Round 588, V034-PLAN.md 7.1: the review rounds 424-425 done; the whole source's review is 8.1's, split to R4b)
- [ ] R4b. The multi-agent review of the whole source and of every mode, its findings checked before they're fixed: V034-PLAN.md 8.1 (Phase 8)
- [x] R5. (Round 448: v0.3.3 published by the owner from run 46839578473; the version now 0.3.4.) The version raised (CMakeLists.txt, 0.3.3 now), README section 15, PATCHNOTES.md and the Discord
  announcement made one account; then "Run workflow" with "release" ticked, the draft checked and published (the owner)
  (Round 422, the owner: "maybe push a release build v0.3.3 and prepare for the trailer once we push a build we can
  step up the number of the build and try to keep in sync finally": the release goes out as v0.3.3, serious testing
  first; from then on each published build raises the version, so the version, the update number, the tag and the
  patch notes stay in step)
  (Round 446, the owner: "have the make release also generate the patch notes for discord and steam") the run's
  store-notes artifact has them, DISCORD.md (messages to post one by one) and STEAM.txt (Steam's markup), made from
  docs/RELEASE-NOTES.md
- [x] R5c. (Round 605: v0.3.4 published by the owner; the version now 0.3.5.) (Round 604) v0.3.4: the release notes (docs/RELEASE-NOTES.md) and the steps (docs/RELEASE-STEPS.md)
  ready; the owner's release run, the draft checked and published, the Discord post; then the version to 0.3.5.
- [ ] R13. (Noted after round 604, for after the release; the owner: "note for the future that it might make sense to remove the Ctrl requirement from the function keys throughout the editor / the original warmap function keys dont use it for example") The editors' function keys without
  Ctrl: Ctrl+F1-F10 switch editors and Ctrl+F11 edits a menu, while the original war map's F1-F5 (unit,
  construction, three resource views) take no Ctrl, and WoW Engine's F6 (holdings), F7 (tally), F10-F11 (macros) and
  F12 (keep a favourite) don't either. Plain keys would clash on the war map and battle map with those, so the likely
  shape: plain F keys inside the editors' own screens (earth editor, drawing, save, AI and OJD editors, where the F keys
  are free), Ctrl kept where the game's own F keys live, or an option ([Keys]) choosing which; each key already a
  [Keys] setting, so the player can rebind meanwhile.
- [x] R15. (Round 637, players' reports) The voice after taking a sector ("Attack successful", not "repelled"); the window's close saves the campaign; a failed save shown.
- [x] R16. (Round 637, Darth1138: "defenses are placed prebuilt instead of their unconstructed bases"; round 638, "When I place standard buildings down, they are shown as properly unbuilt, with only the base of the building there. However, with defences, they are shown as completely built, just unable to fire until they are 'built' by the digging mechanism/sappers lorry") Done in round 638: an unfinished emplacement has only its base (no turret, guns or parts) until built.
- [ ] R5d. (Round 636, the owner: "can you update release notes md accordingly for the next release, version numbers and all, look around and do one last tidy up as well for any documentation that might still be on the previous version number etc") v0.3.5: the release notes (docs/RELEASE-NOTES.md) and the steps (docs/RELEASE-STEPS.md) ready, docs on the old version brought up to date; the owner releases, then the version goes to 0.3.6.
- [x] R14. (Round 605, players' reports after v0.3.4) Several defence guns selected at once by Shift (and a drag box
  over guns); Mined Wire Walls set off by walkers and breaking post by post; the youlikeit cheat's build times in
  battle's Build List.
- [ ] R6. **Straight after v0.3.3 is published (round 424, the owner, to be done without fail):** the version raised
  to **v0.3.4** (CMakeLists.txt) so every build after the release says it is newer than it; and the updater (C0b-C0d)
  set accordingly before any build that carries it goes out: **off by default** ([Launcher] "Automatic updates"),
  switched on for testing only, and when on, following explicit **chains and rulesets** (which releases or commits it
  may move to, which files each may touch, by a manifest of names and hashes; saves, the ini's values, mods and the
  player's files never touched); the launcher's **git commit chain**, forwards and **backwards** (any release or commit
  on the chain chosen, installed, and undone back to the one before, each version's files kept as .previous)
- [ ] R8. The manuals for every language reachable offline and on demand (round 424, the owner): each language's PDF
  downloadable from the repository or the releases (the launcher linking to it and fetching it, C0b's downloader) and
  detected wherever it's put (the game's folder, or beside the launcher), so a player who wants to play offline keeps
  it; and **the in-game viewer (C0h's plan) before the trailer**, beside the game's other in-game documents (the
  guides the launcher lists, the keyboard page)
- [x] R9. Seasonal touches (round 424, the owner): Santa hats on the main and pause menus on 25 December and a line of
  cheer for each side under them in the five languages, by the player's own local date ([Modern] "Seasonal touches",
  **off by default**; done in 424; round 627: always on, the setting retired); the days in one table (src/core/Seasons.h) and a calendar of all 366 days made
  from it (docs/CALENDAR.md, tools/make_calendar.py), so a day's cheer is a line added; in the long run a touch for
  special days or every day of the year (hats, simple dress-up, mirrored), events of their own, and a "turn every
  touch on" button (Round 588, V034-PLAN.md 7.1: Christmas done (round 424, the calendar's table); the other days split to R9b)
- [ ] R9b. Seasonal touches past Christmas: special days or every day of the year (hats, dress-up, mirrored), events of their own, a "turn every touch on" button; a day's line added to src/core/Seasons.h (after the release)
- [x] R10. Logs that are always useful (round 424, the owner): every log says what a fixer needs (the version and update,
  the settings that differ from the defaults, each touch and option in play, what was loaded from where), so a log a
  player sends is enough to find a problem; any counting of which options players use only ever from logs they choose
  to send, never collected otherwise. (Round 426: every log opens with the build and platform and the settings not at
  their defaults, players' names and relay addresses left out) (Round 588, V034-PLAN.md 7.1: the log's opening lines done in round 426; the rest is 7.3, split to R10b)
- [x] R10b. Logs that are always useful, the rest: each touch and option in play and what was loaded from where, so a sent log is enough: V034-PLAN.md 7.3 (round 590: "Setting:" lines for each change, the "Folders:" line)
- [x] R7. A fluff-up and documentation pass before the release (round 424, the owner): every guide and readme the
  release carries read through as a player would (the README's section 15, the README-*.txt guides, PATCHNOTES.md,
  the folders' readmes), out-of-date lines brought up to date, rough edges in the menus' wording smoothed. (Rounds
  425-426: the FAQ, multiplayer and mods guides, README section 15 read through, the v0.3.3 release notes at the top
  of PATCHNOTES.md, the Discord announcement) (Round 588, V034-PLAN.md 7.1: the v0.3.3 pass done (rounds 425-426); v0.3.4's is 7.5, split to R7b)
- [x] R7b. (round 593, done as V034-PLAN.md 7.5) The fluff-up and documentation pass for v0.3.4: every guide and readme read as a player would, the menus' wording smoothed: V034-PLAN.md 7.5

**Before v0.3.3 goes out, all that's left is the owner's:** R3 (the hand checks on Windows: an install from the discs,
the original game from the launcher, a match through wowrelay, a German or Spanish manual opened, WoWViewer built
and its Map Editor button opening the engine's editor (it compiles: checked in round 427 with the .NET SDK), the HD
movies extracted and played by both executables, then the .smk removed and the original's movies still playing), R4's full review if
wanted ("run the review workflow"), and R5 (Run workflow with release ticked, the draft checked, published). Then R6.

**Where things stand (round 437, the owner: "finishing everything else that remains up as a task list")**
- Done for v0.3.3: the release cut's R1-R2 and R7-R10 (the guides read through, the release notes, the seasonal
  touches, logs worth sending), the HD movies (downloaded, paused, resumed, checked and unpacked by the launcher), the
  language change, WoWRevived's installs taken over, the formats audit (F1's first pass), the pods' options (S5's
  first half: the menu, custom campaigns, mods, Multiverse earths, the copy for the original, the state space).
- Next (round 438, the owner: "general all systems should be looked over a little before release ... and some
  tests"; begun in 438: made earths swept, saves across a grown research tree; the owner: "take your time to round
  off the edges and polish everything up to make it easy to control everything in the wow state spaces"): a light
  look over every system before the release (the made earths' generation and what follows from it:
  homes, borders, battle maps, the pods' landing sectors; the war map, battles, saves, multiplayer, the launcher),
  each with a test where one is missing; the random draws checked as good as the original's or better (the pods
  keep the original's rand() & 7 over eight landing sectors, a made earth's own eight). (Rounds 438-441, done: saves
  across a grown research tree, 56 made earths swept, made battle maps played by the computer on both sides and fixed
  (stranded units), the war map's computer player on made earths, the British Isles made again fixed and played;
  each with a test or a configuration check.)
- (Round 448: v0.3.3 published; what follows is R6 and on. docs/RELEASE-NOTES.md is rewritten for v0.3.4 when it goes out.)
- Left before the release (round 443), all the owner's: R3 (the Windows hand checks, C9's colours among them), R4 if
  wanted, R5 (publishing). Left open but not blocking it, experimental and off by default: made battle maps' scenery
  and ground painting, one standoff seed and walled plateaus (D2). After it: R6 (v0.3.4, the updater), the trailer
  from the release build, then the notes above in their order (S5's second half, SCRIPTING.md's stages, the looks
  and worlds of M1, O7b-O7f, O8-O8c, the eras of E3b-E3c).
- [ ] (Round 536, found in the arena) A possible Modern option, off by default: the "scatter when hit" point (a group on
  stance 0 sent 400 away in a random direction, 0x483880) kept on the map. The game's own rule can pick a point past
  the edge; the route ends on the map but the last leg drives to the point, so the vehicle parks off the map and the
  battle can't be finished by force (seed 4F2A-91C3-0006-1, lands=2, a type 29 at 559,-13).
- [ ] (Round 538, the owner: "if we properly catalogue the buildings, objects, units and more we could make things
  better") **G1. A catalogue of everything the game places**: every scenery type the 30 battle maps use (its name,
  what it is, its footprint, where and how often, how far apart), every unit's special orders and research gates,
  the map styles (town, London, countryside, coast, the Martians' ground). Started round 538 (`wowdump --catalogue`,
  docs/CATALOGUE.md); the guide for made towns (D2) and for the toggles below.
- [ ] (Round 538, the owner, from a tester) **G2. Group members fighting on their own** (a Modern option, off by
  default; the player's own units first, the computer's later if wanted): "a group of 5 martian constrictors ... against
  5 human trucks, they split up and stun them". Now (the original's rule, BattleMap::GroupTarget, 0x482880) a group has
  one target and every member fights it; a Constrictor's hold (its weapon, types 0x53-0x55: no special order of its
  own in 0x47DA80) stops that one, and the rest sit by. The option: when a group ordered to attack has more members
  than its target needs (the target held, stunned or dying, or a spare member), each spare member takes the nearest
  enemy no groupmate has, and moves and fires on its own, the group regathering when the fight ends. A seed key or an
  ini setting by what it changes (it changes play: a seed key, kept with replays and network games).
- [ ] (Round 538, the owner) **G3. Special orders moddable**: the right-click menu's special orders (Black Dust
  0x80D5-0x80D7, Shock Bomb, Explosives, Infiltrate, Pulse, Freeze, Scare, Control, Scan, Submerge, Tunnel) come from a
  fixed table in the executable (0x47DA80, BattleMap::CanDo: types, levels and research gates). Make it a file a mod
  can ship (specials.txt beside units.txt: type, order, level, research item), so e.g. the Constrictors can be given
  Black Dust ("the user said they should have black smoke"); the original's table the default, each change a layer
  the player turns on, as every other change is.
- [ ] (Round 538) **G4. The original's limits as toggles**: G2 and G3 join the scatter point (round 536) as rules the
  original's executable fixes that become settings; the state space (docs/STATESPACE.md "The rules") lists each, the
  OJD files' (OBJ.ojd's unit records, AI.ojd's) and the game's own, and what scripting and the editors can change.
- [ ] (Round 538, the owner) **G5. A larger UK and more sectors from any shape**: "you could take any old map shape
  and cycle it through scales sectors etc all settings and keep the shape even with more sectors IE UK with 100
  generated sectors and try to retain the original if possible". Today: `real=` with `realscale=` (percent) makes a
  real-heights British Isles larger on the canvas (`width`/`height` 600-4096), with made sectors laid over it;
  `sectors=` takes 2-50 (SectorCapacity, round 492; the help said 2-30 until round 538). Not yet: `shape=original`
  keeps the original's 1498x2544 and its 30 sectors whatever `width`, `height` and `sectors` say; no setting fits
  the original's sectors into more made ones; a battle map is always its borrowed map's size (D5). To do, each a
  toggle: (a) `shape=original` scaled (`width`/`height` or a percent) with `sectors=N` splitting each original
  sector into several along its own borders (capacity raised past 50 for 100); (b) a general "fit the original's
  sectors" toggle, the made sectors placed where the original's fall when the shape allows, for any shape "just for
  fun"; (c) a battle map size (`battlesize=` percent), the made land larger than the borrowed map (D5).
- [ ] C9. The battle maps' colours checked against the original executable (round 439, the owner: "that looks too
  red far too red or orange"): a sector's shading follows its Martian infestation, the original's rule (the red weed
  where the Martians have built); WoW Engine's whole-battlefield picture (WOWENGINE_WALK_DUMP) draws it unlit, so it
  looks redder than a battle on screen; the owner's side-by-side on Windows at a Martian base and a Human-held sector
- [ ] M1. Mars (round 439, the owner: "a cool addition for only martian factions or human factions ... with no water
  and no access to boats, just madness for the fun of it and red landscape ... why not add state space options"): an
  option, off by default, for made battle maps with no water at all and the red weed's shading everywhere (the
  shading the original gives a Martian-held sector), boats left out of the forces; and its mirror for the Humans (the
  land green and held). Each a key of the seed line, so a row of the state space. (Round 440, the owner: "yellow or
  desert maps ... much more variety especially with the custom obj.ojd and random scenery items etc plus
  moddability") more looks the same way: a desert's yellows, snow, autumn, each a shading and a ground palette for
  made land, the scenery drawn from OBJ.ojd's own (or a mod's) at random where it fits, every one an option and a mod's
  to change. (Round 441, the owner:) the grey old Moon, icy moons and asteroids as earths of their own, each its look
  and its land's rules (no water, low gravity's longer shots, a mod's to turn). (Round 440, the owner:) swamp: shallow water of a depth the tripods walk through and the Humans' vehicles
  don't, a new ground class (its own row in the ATM's types and in OBJ.ojd's move costs, record 10), drawn in a green
  or blue a mod can turn; and fuller forests on larger maps from the game's own tree models and sprites. Each look
  and scene type a pattern the generator makes and a row of the state space. (Round 540, the owner: "make sure there
  is more mountains with snow and ice or it is a biome as we discussed marsh, grass and desert, now plus ice biomes
  for sectors or parts of sectors") biomes: grass (the original's), marsh, desert and ice (snow on the peaks, frozen
  lakes and ground, pale rock), each a ground palette, a shading and its scenery, chosen for a whole sector or laid
  over parts of one (by height: snow above a line; by a noise or a painted mask: a marsh in a valley, a desert's
  edge), every one a toggle and a key of the seed line. Round 540 first made the made land high where the original
  painted its pale crags (KeepHighlands), so the ground's own rock stands on ridges; snow and ice as a look come with
  the biomes.
- [ ] M2. The new looks in the original game too (round 444, the owner: "some of the new terrain and colour styles
  might be possible with the original engine ... override them accordingly alongside the original executable"): as
  the pack for the original game already carries made battle maps (MULTIVERSE.md "For the original game": their
  CLS, ATM and mini-maps, which WoW.exe reads), M1's looks packed the same way where the original's files allow:
  the shade tables (SHH, 13 variants fixed, ENGINE_LIMITS.md) and the ground's pictures replaced, a desert or the
  Moon's grey for WoW.exe, installed beside it on Windows and taken back out on request; what its formats can't
  hold is noted as WoW Engine's only
- [ ] R11. Repair guidance (round 446, the owner: "make sure the launcher or installer guides users through fixing
  broken installations using discs or disc images"): when the game's files are missing or broken, the launcher says
  what's wrong and leads the player through Install again or repair with their own discs or images, step by step,
  in the five languages; after the release. (Disc images are never downloaded for the player: DECISIONS.md.)
- [ ] R12. Discord's state of play (round 446, the owner, far future: "achievements and more images or preset stances
  or play moments ... an interconnected achievement to currently playing or deciding discord state space"): the
  rich presence showing where the player is in the state space (the world, the seed, the preset, the moment),
  more images, achievements; optional like the rest. (Round 447, the owner: "a layer of discord rich presence
  potential for different features, playstyles and even the achievements or more like titles") a layer of its own:
  each feature and playstyle its own presence (the arena, a Multiverse earth, the Tour, a scripted battle), and
  titles earned in play shown there
- [ ] T1. Time as a nudge (round 438, the owner: "an option where time influences the seed generation in some way
  just to try and nudge the result somewhere interesting for events or other things ... a fun toggle ... not
  default"): off by default; when on, the date and hour fold into what a seed makes (an earth's weather, events,
  the day's season), the time used written into the seed line so the game stays repeatable and shareable; later a
  way to tune the generators against it (roads, factories, the particle .raw simulations).
- The owner's, before the release: R3 (Windows hand checks), R4 when asked, R5 (publishing).
- After the release, in order: R6 (v0.3.4: the updater, off by default, then chains of updates and the commit history
  forwards and backwards); S5's second half (the "Request a pod from Mars" research item with its icon and picture,
  pods on a timer, bought or refilled as mod and campaign rules; round 438, the owner: no Human equivalent for now,
  only the Martians' pod as it is, until the sides are balanced or the frame allows more units and OBJ.ojd entries); the pods and the
  other set-up switches in the seed line (U1); the state space viewer naming each spoke and bar in the five languages
  (its tip a dimension's name and note); then the phases below in their order.

**A. The editors** (Phase 1)
- [x] A1. The editor from any game, every step recorded and undoable (3; round 393)
- [x] A2. Clear and recorded flow: what's kept, reset or made again said each time; Reset and Regenerate everywhere (6; round 393)
- [x] A3. Placing anything on the battle map: both build menus, H swapping, an extra menu for everything else (4;
  round 395 in: the battle editor's U, either faction's units placed for the side being ordered, kept on the war map,
  checked with the agent; round 396: buildings too, finished, the menu's rows switching faction and kind, the log
  saying where the ground wouldn't take one in play. Round 411: the AI's build sites as markers in the battle map
  editor, both factions' from AI.ojd (blue the Humans', red the Martians'), the one under the mouse named, I hiding
  them; checked in London. Round 487: the extra menu, U's Everything else (scenery, kept beside the save as
  `<save>.sceneryNN`), resource buildings on U's pages, O showing the path nodes (O1). Left: custom things) (Round 588, V034-PLAN.md 7.1: both build menus, H, U's Everything else, the AI's sites done; custom things split to A3b)
- [ ] A3b. Custom things placed on the battle map: a mod's own objects on U's pages, with factions as plug-ins (K2; after the release)
- [x] A4. Editors linked, the menu path kept (5; round 398 in: the earth editor and the save editor each go back to
  where they were opened from, its back button and Escape, checked with the agent; the battle map from the war map
  editor's game through View map, round 395. Round 453, the owner: "WarMap Editor, Save Editor, Level Editor, they
  all need binding together ... perhaps F1 / F2 / F3 like the economies": Ctrl+F1-F8 from any editor to another
  (Ctrl, as the war map's own F1-F5 are its views), their list on the drawing's Editors button and the earth
  editor's Files page; the game being edited kept open behind the others. Ctrl+F1 earth editor, F2 war map drawing,
  F3 the war map editor in the game (the earth started as a new campaign opened in the editor), F4 the selected
  sector's battle map, F5 save editor, F6 Make a campaign, F7 AI editor and F8 OJD editor (WoW Viewer's for now,
  their rows red). Checked with the agent: F3 then F4 into sector 3's and 27's battle maps. Still to do: the keys
  from inside a battle map (it has to be left by its own menu first), and the AI and OJD editors in the engine) (Round 588, V034-PLAN.md 7.1: done: round 461 the keys from inside the battle map editor (the map left as Return to Warmap leaves it, then the editor asked for), rounds 490-491 the AI editor and the TEXT, OBJ and SFX editors in the engine, Ctrl+F7-F10)
- [x] A5. Seeds everywhere: every seed box loads any saved seed (round 507: Ctrl+L, Saved seeds), Ctrl+C / Ctrl+V, chains (33; round 508: seed chains); a seed line explained
  key by key (what each is, its range, the original's value, the change from it) (round 394 in: the earth editor's
  Files, This seed, explained, core/SeedKeys.h, every key tested to have its text in five languages)

- [x] A6 (round 409: the battle map editor's clone brush, Shift+C picking up the ground under the mouse and C laying it
  down, so a road, a field's edge or a square is carried from the map's own painting; kept with the sector, undone
  with Ctrl+Z, rebindable; checked with the agent in London, a road laid across a park and still there on coming
  back. Round 404 in: the war map editor's W paints sea where the mouse is, Shift+W land, a lake kept as a lake and a
  painted island kept, the line's paint=, tested). Drawing roads and sea (round 396, the owner): in the battle map editor, a road brush (the ground painted
  from the map's own road texels, as made maps already borrow the original's; roads are in the painted ground, not
  the tile types), W already making water; on the war map editor, a sea and land brush over the earth (kept in the
  line, as the moves are); both under the original-constraints toggle (B3) and the viewfinders (B4)

- [x] A6b. (After round 547, the owner: "a road drawing and train track drawing brush in the battle map editor, so
  that people can freely draw roads and tracks in a modular manner, as well as bridges and the like") In the battle
  map editor: a road brush and a train track brush drawn along the mouse's path from modular pieces (straights,
  bends, crossings, ends) cut from the original maps' own painted roads and rails, turned to the path and joined;
  a bridge tool laying a Country, City or Railway bridge (445-447) across water between two clicks, joined to the
  road or track reaching it. Kept with the sector, undone with Ctrl+Z, rebindable. Today: the clone brush (A6) carries
  a road by hand; bridges can be dragged, not added (DECISIONS.md "After round 547").

  Round 561: done as lines of points (L road, K railway; Shift picks up a straight stretch of the map's own as the
  picture; curved or straight, Ctrl+L / Ctrl+K; PATH chunk, roads= in the seed line) and J's bridge between two clicks
  (Shift+J the kind). Left: a road joined to the bridge's ends by itself, and the route finder made again at once
  under a new bridge.
- [x] A6c. (Round 561, the owner: "I need you to try and make an actual train station building") a train station
  building for the battle map, laid beside a railway line; a default-on setting when it comes. Done round 606: core/Station,
  made as an IOB by core/IobMaker for the normal view and a mesh for Walk about; [Modern] "Railway stations" (1).
  Round 607: railways read from every map's ground as lines (core/Railways); a station snaps beside the pair of
  tracks at their heading, red elsewhere, X or the wheel for the other side; 360 headings.
- [x] A6e. (Round 607, the owner: "both bonuses as options") a station's bonuses, each an option: more production
  for each station (a pair, both sides of a line, more again), and faster reinforcements over the railway. Done
  round 608: [Modern] "Station production" (10% a station, 10% more a pair) and "Reinforcements by rail" (a land
  unit's leg from or to a held station sector half again as fast an end), the Humans', off by default.
- [x] A6g. (Round 609, a player's report through the owner: "martians can steamroll through the humans") balance for
  network matches: measured in the arena (the Martians stood in 14 of 20 settled battles of equal forces), then the
  host's Balance row ([Multiplayer] "Sides"): even by default, as the original, or 10-30% for one faction.
- [x] A6h. (Round 609, the owner) the Matter Transfer Station (type 122) buildable by the Martians after its
  research, with the research screen's rule for a missing "completed" line; its two bonuses as options, matter
  transfer and organisation. Done round 610: [Modern] "Matter Transfer Station" (1), "Matter transfer" and
  "Organisation" (0), "Research done lines" (1).
- [ ] A6i. (Round 609, the owner: "provided we can guarantee all the messages match the originals, we could also
  look at trimming them from the TEXT.ojd in the future altogether") TEXT.ojd's unused and placeholder lines
  replaced by the engine's rules, once every message shown is checked against the original's word for word.
- [ ] A6o. (Listed as A6g in round 613, an id already used; renamed round 624.) (Round 613, the owner: "on the cotswolds map there are regular footpaths that cross through the train
  tracks ... These have sections with more grass below the tracks for that small strip passing through it ... Does
  the random seed generator take this into account? There is also a bridge but I don't know if that is specific to
  railways") made railways' level crossings and bridges: where a made railway crosses a road or footpath, the path's
  strip kept through the bed (the Cotswolds' grass under the rails); over water, a bridge (the generic bridge, types
  445-447, first checked for being the railway's own or any road's) or the line bent round. Today made rails are laid
  over both, with the ground's movement types left as they were.
- [x] A6p. (Listed as A6h in round 613; renamed round 624.) (Round 613, the owner: "we aren't actually generating any new maps at all? Just reusing the old ones? Which
  was supposed to be an option but the very format of the maps ... is ideal for procedural generation"; then "make
  battle maps default too") made battle maps the menus' default (lands=4). Done round 613.
- [ ] A6q. (Listed as A6i in round 613; renamed round 624.) (Round 613, the owner: "a full deep dive and analysis on the map structure and ensure we can get them
  procedurally generating with as much accuracy and detail as possible") docs/MAPGEN.md: the original's battle map
  structure, how made maps work now, the gaps, and the plan, worked through from round 614.
- [ ] A6r. (Round 639, the owner: "lay out a long and detailed plan to making accurate battlemap procedural generation so that with the multiverse we have another default toggle option that allows the warmap and battlemap to generate to match and look alike, but also have fully procedural battlemaps versus what we have now which is a remix of the original maps, which can be carried forward as that toggle, but procedural would be default.") docs/PROCEDURAL-MAPS.md: the plan, phases 0-16 (about 37 rounds). Battle maps
  Procedural (lands=5, the default once phase 16 passes), Remixed (lands=1-4, today's, kept), Original (lands=0);
  "Match the war map" (landmatch=1, default) cuts each battle map from the earth's own layers; mapgen= the generator's
  version. Takes in A6q's steps 2-13.
  Round 640 (the owner: "lay out a long task list and work through as many phases as you can"): the first playable pass, `lands=5` playing with phases 0, 3-7, 9, 10 and 12
  in a first form and phase 1's survey (PROCEDURAL-MAPS.md section 4a). Next: --mapgen-check (1), earth layers (2),
  towns (8), bridges and railways (7), then 13-16.
  Round 641 (the owner: "keep going with the next phases, villages and roads, buildings could all be procedurally done
  rather than copied from the originals"): phase 8's first pass as `mapgen=2` (farms, villages, a town, landmarks)
  and bridges over water in phase 7 (PROCEDURAL-MAPS.md 4a, 4b). Next: walls, docks, railways (7), --mapgen-check
  (1), earth layers (2), then 13-16.
  Round 642 (the owner: "work through each one bye one until done"): `mapgen=3`: the ways in kept on the main land
  (the arena's stranded unit gone), railways kept clear and bridged or embanked, docks on open water; walls and
  fences left out (none in the originals). Next: --mapgen-check (1), earth layers (2), then 13-16.
  Round 643 (the owner: "yes move on to the procedural work next finish it up"): `--mapgen-check` (1), every generator pinned and the land in the
  network check (15), no road across a base's ground and woods as dense as the originals' (`mapgen=4`, 11). Next:
  earth layers (2), then 13, 14 and 16.
  Round 644 (the owner: "yes move on to the procedural work next finish it up"): phase 2's rivers: the earth's
  (`warmap::RiverFlow`) carved by every battle map under them and drawn on the war map (`mapgen=5`). Next: the land
  cover, towns and roads on the earth (2), then 13, 14 and 16.
  Round 645 (the owner: "excellent work, repo updated, continue"): phase 2's towns and roads (`warmap::TownsAndRoads`), laid by
  the battle maps (`mapgen=6`) and drawn on the war map. Next: the land cover (2), then 13, 14 and 16.
  Round 646 (the owner: "Continue phase 2"): phase 2's land cover (`warmap::LandCover`), followed by the battle maps'
  ground and woods (`mapgen=7`) and tinting the war map. Next: the railways on the roads' places (2), then 13, 14 and 16.
  Round 647 (the owner: "not bad at all, I found a building on the railway so that is something to watch for but yes continue!"): phase 2's railways (`warmap::EarthRailways`), drawn on the war map and laid by the
  battle maps (`mapgen=8`); a railway laid over any battle map clears its bed of buildings and trees
  (`railways::ClearOfLines`). Phase 2 done. Next: 13, 14 and 16.
  Round 648 (the owner: "Start phase 13"): phase 13's "Make this sector again" (`sectorseed=`, Alt and the wheel over a sector on
  the menus' earth); the battle map editor on procedural maps checked. Next: procedural maps in dump as a mod and
  `--package` (13), then 14 and 16.
  Round 649 (the owner: "Finish phase 13"): procedural maps packed for WoW.exe (Pack for the original game,
  `wowdump --package` with a `lands=5` line). Phase 13 done. Next: 14, then 16 (the owner's).
  Round 650 (the owner: "Start phase 14"): the battle maps' painting threaded, same bytes, about three times faster
  on four cores; each map's making timed in the log. Phase 14 done. Next: 16 (the owner's).
  Round 651 (the owner: "Prepare phase 16"): the gates measured (survey on five earths, the match measure, the arena,
  a gallery); the default not switched. Next: the owner's eye and the switch.
  Round 652 (the owner: "Improve maps first"): `mapgen=9`, fields in blocks of their own colour, broader patches,
  crags on the earth's rock, winding necks with ragged ends; gates measured again. Next: the owner's eye and the switch.
  Round 653 (the owner: "Improve maps more"): `mapgen=10`, the classes tidied (no specks, larger farmlands), smoother
  land, rivers that bend; gates measured again. Next: the owner's eye and the switch (or the big hills and cliffs).
  Round 654 (the owner: "Hills and cliffs first"): `mapgen=11`, big hills with scarps, sea cliffs, the Grampians'
  stepped ring and London's river at the homes, the capitals' own plans on made earths. Next: the gates measured
  again with the game's files, the owner's eye and the switch.
  Round 655 (the owner: "Switch the default"): **switched**: the menus' battle maps procedural (`lands=5`), the
  menu's kept line moved once. Next: `mapgen=11` tried in the game and measured with the game's files.
  Round 656 (the owner: "Carry London river on"): `mapgen=12`, the Humans' home river the earth's own, over its
  neighbours' maps to the sea, bridged, the base on its bank.
- [x] M9. (Round 615, the owner: "we may as well ensure the player names their saves"; "the CD music still stops
  playing when I close the pause menu") campaigns need a name; the music plays on past the maps' menus. Done round 615; round 616 (the owner: "the music
  still cancels") gave it its own setting, as WoW Engine's options off had skipped it.
- [x] M10. (Round 617, the owner: "the mouse cursor moves position from where it was to bottom right") the pointer
  is placed from the mouse on the picture as the screens change. Done round 617.
- [x] M11. (Round 618, the owner: "constructors can still not build a HQ or any buildings ... after winning a battle
  in the battlemap") the sector is the winner's as the battle is decided. Done round 618.
- [x] M12. (Round 619, the owner: "a patch of railway track that is rendering oddly in sector 8") land08's fork
  given its gravel in LAND08.CLS (core/MapRepairs: installer and as the map loads). Done round 619.
- [x] M13. (Round 620, the owner: "there is still a slight mark ... Also as an update fix for new versions") the
  fork's outline repaired too; WoWLauncher repairs MAPS.WoW on each update. Done round 620.
- [x] M14. (Round 621, the owner: "LAND22 is / was a fix to a hole in the terrain") sector 22's hole put in
  MAPS.WoW for the original game too (core/MapRepairs). Done round 621.
- [x] M15. (Round 622, the owner: "the larger ones shouldn't override the original for the new engine so they can sit
  in an extra folder / so go with b") the original game's Larger Minimaps (Phase O's O3-O5). Done round 622.
- [x] M16. (Round 623, the owner: "the original game page should bring across all of the old launchers options")
  the original game's options page and its Advanced page (Phase O's O1, O2, O6). Done round 623.
- [x] M17. (Round 624, the owner: "go ahead with N5 and then make sure the task list is kept up to date and check over
  all of the documentation accordingly as well, including the main readme section 15") the network password (N5),
  then this list and the documentation checked against the code: N5, J1b, K1 and item 24 ticked; J1e, J1f, K2 and
  24a brought up to date; Phase O's notes corrected. Done round 624.
- [x] M21. (Round 628, another player's notes; the owner: "2 needs fixing", "7 fixing this is also worthwhile", "8 that definitely needs fixing then") Power Plant and electric fences, destinations kept, retreat counters and tooltip, resource bar clicks, battle Scroll Speed.
- [x] M22. (Round 629, the owner: "3 are worthwhile additional options", "in the long run every key should be rebindable") mouse lock and smooth key scrolling options; rebindable keys, the speed keys first; an Original Options page under Modern Gameplay. Later: war map zoom ("5 worthwhile adding a zoom there as well"). Done in round 629 but the war map zoom.
- [x] M27. (Round 634, the owner: "did we also look at the auto resolve, apparently 2 ironclads in human vs human lost against a truck which shouldnt happen, how does auto resolve in battles work out strength etc") Auto Resolve by the original's AI.ojd strength, not the head count.
- [ ] M28. (Round 634, the owner: "the minimaps also look terrible because they are low res but that is a separate issue, we could look at rerendering the minimaps via the terrain or an overhead render or something in the future as a modern option") A Modern option: the minimaps drawn again from the battle map's ground (or an overhead render of the 3D view) at the size shown, sharp on the large map (M), the game's own pictures kept as the default.
- [x] M29. (Round 635, the owner: "the notification should take priority and the moving around on the minimap be released") A message box coming up lets go of a mini-map drag (and whatever else the button held), war map and battle map.
- [ ] M27b. (Round 634) The arena's measure of the closest pairings (a top-mark lorry group against first-mark ironclads), to see whether the weights want a Modern adjustment for Auto Resolve.
- [x] M26. (Round 633, the owner: "everything should always be rebindable because of accessibility generally") Every key: any key the game reads moved to any key, mouse or pad button, everywhere (modifiers and clicks too). Nothing fixed.
- [x] M25. (Round 632, the owner: "in the long run every key should be rebindable") walk about's 27 keys and the earth drawing's 17 as Keys groups; F8, F9, X on the battle map's pages, Delete and Insert on the editor's. Still fixed: Escape, Ctrl+digit, the drawing's Ctrl+Z / Ctrl+Y, the earth editor's own screen.
- [x] M24. (Round 631, the owner: "5 worthwhile adding a zoom there as well", "could you check the time as the user says they think it might run slower or different to the original") war map zoom; the clock's speed table (0x4BA470) made the original's, over "Game Frequency"; the speed keys' rebinding checked. Next: the rest of the keys rebindable (walk about, the editors' fixed keys).
- [x] M23. (Round 630, the owner: "we will also need to do the hiding of the wires after all of this") the electric fence's wires hidden for an update when wired with no Power Plant (0x48C650). Then: war map zoom; the rest of the keys rebindable (walk about, the editors' fixed keys).
- [x] M20. (Round 627, the owner: "just strip that ini option altogether, heck its one day a year, it doesnt need to be an ini option. So make sure the ini gets updated on a reinstall etc as well.") the seasonal touches always on;
  [Modern] "Seasonal touches" retired: its line and comment leave WoWRevived.ini at the engine's start, an install or
  reinstall and Restore Defaults, and presets skip it. Done round 627.
- [x] M19. (Round 626, the owner: "Losing the capital is losing the game I believe, so we also need to check and match that behaviour in such a way that it matches the original game behaviour.") both capitals end the war as in the original; the ending, the capital sound
  and the AI's capital weights by the earth's homes; and the battle result's voice for a sector that didn't change hands
  (a player's report). Done round 626.
- [x] M18. (Round 625, a player's report: "One thing of note is that the battlemap which in the OG game contains the capital sector (London/Grampian Mountains) somehow prevents me from building anything like a Command Post when unoccupied.") the capital's building asked for only in the side's own home; a
  Command Post or Communications Centre everywhere else. Done round 625.
- [x] A6k. (Round 614, the owner: "we should also flatten railway tracks a little or entirely, gauge how they are done
  across the original maps") made maps' railway beds levelled as measured on the originals; [Modern] "Level made
  railways". Done round 614.
- [x] A6l. (Round 614, the owner: "make sure the background of the warmap is always 1081 wide") a made earth's war map
  pictures at least 1921 x 1081. Done round 614. (The original earth's: its DAT\warmap\ extended pictures, as before.)
- [ ] A6j. (Round 613, the owner: "we might even end up removing the old way to present it as it looked bad") the
  war map's Blocks and Layers paintings removed, once the owner decides.
- [x] A6f. (Round 607, the owner: "generated railways will become a part of the seed, we should also ensure they
  actually flow from battlemap to battlemap as if they were connected") railways made with a generated map's seed,
  running on from sector to sector as best a rectangular battle map allows; then stations by rule on every map.
  A single track, if one comes, reuses the painted track or cuts it in half (noted only). Done round 611: rails= in
  the seed line (the earth editor's Railways row), each railway leaving its map facing the sector it runs to, and
  [Modern] "Stations on every railway" (off).
- [x] A6d. (Round 561, the owner: "implement the matter transfer station eventually as another default on toggle of
  wowengine/wowreviveds settings") the matter transfer station, a default-on setting when it comes. Done round 610.
- [x] A7a. (Round 453, the owner: "the HQ or home base can be anywhere, you should be able to place it ... per
  sector, as well as undo") each side's home put by hand on a Multiverse earth: the drawing's Human home and Martian
  home tools (a click on a sector; the other side's moves to the old one if they meet), flags on the drawing, undone
  and redone with the strokes; the line's homes=H:M (core/Skirmish, SeedKeys, tested). Only homes moved on a made
  earth: Make this earth sets homes= and keeps the earth as made, nothing drawn. (The drawing's New seed, the owner:
  "the warmap editor also needs to be able to generate seeds": a fresh seed's earth in the drawing, Ctrl+Z past its
  first stroke back to the earth before.)
- [x] A7b. A home moved in a running game (the owner, round 453: "from the warmap main map, editor map etc"): the
  war map editor's Edit sector moving a side's HQ (its command building) to another sector, undone as every edit
  is (A1), and recorded as the replays record moves
- [x] A8. (Round 453, the owner; done round 484 with Move) Brushes for the war map drawing: a seam brush that pulls a border round and redraws
  it fuzzy, as the made earths' borders are ("so that you can in a sense pull the sector border around and redraw
  it"); more brushes and tools after it (smooth, roughen, a line tool, a sector's outline moved whole)
  Round 454: [~] Add sector (the default tool: a new sector dropped in, the others wobbling like jelly to keep their
  areas, Keep shape 0-100%), Place sector (plugged in, the others pushed into a ring), Border brush (the seam brush's
  first form), each stroke a new sector by default; the rest are V034-PLAN.md 1.5
- [ ] A12. (Round 454, the owner) More than 30 sectors: "if you try to draw twice at 30 sectors it can warn and then
  make a larger map than the original could handle". The warning is in; the rest is V034-PLAN.md 1.10
- [x] A25. (Round 459, the owner) + and - on a selected counter in the war map editor, groups up to 256: SAVES.md
- [x] A26a. (Round 460) The battle map editor's Ctrl+drag of vehicles with the hologram, Ctrl+Z: V034-PLAN.md 1.7b (Round 588, V034-PLAN.md 7.1: done: V034-PLAN.md 1.7b)
- [x] A30. (Round 460, the owner) Groups placed and dragged in triangles (a grid for many), shown so by the hologram
- [ ] A31. (Round 460, the owner) A battle map as a game's starting level, made by hand or script, the war map after
  it; live moves between the two; groups for large multiplayer: V034-PLAN.md 5.5
- [x] A32. (Round 461) The battle map editor: buildings, scenery and pods dragged; a vehicle alone out of its group or
  into another (Ctrl+Shift); the pod in the place menu; Ctrl+F1-F8 from the battle map editor (V034-PLAN.md 1.7g-1.7j)
- [x] A38. (Round 466) [Menu pages] Room, Rows and each list's cap, kept to the screen (V034-PLAN.md 1.7o)
- [x] A39. (Round 467) A mod's own menu page limits in its mod.txt, under the player's (V034-PLAN.md 1.7o)
- [x] A40. (Round 468) Each list's own room, in [Menu pages] and a mod's mod.txt (V034-PLAN.md 1.7o)
- [x] A41. (Round 469) The editor's Build Lists hold the other side's types of the builder's kind (V034-PLAN.md 1.7k)
- [x] A44. (Round 473) The pod in the editor's Build Lists; an editor's pod lands harmlessly in its scorched crater
- [x] A45. (Noted round 473; round 477 the research way in; round 476 the Build List request with its sector picked on the war map; round 475 the rules: [Tweak] "Pod sector", "Pod load", "Pod units", mod keys, Modern Gameplay rows; next the request in play, kept in the save) Pod requests: their landing sector and load chosen or random (V034-PLAN.md 2.23)
- [x] A46. (Noted round 473) Build List item tooltips: name, description or both (V034-PLAN.md 2.24)
- [x] A48. (Round 478; noted round 477) Skirmish forces mostly without builders (`builders=`, the menu's 10%); each unit type ticked or not and its number, for the attackers and the defenders (`attackunits=`, `defendunits=`; More choices) (V034-PLAN.md 2.26)
- [ ] A49. (Noted round 477, the owner: "this can tile out for new research options and remind me to make some or get
  you to make some") Research pictures for WoW Engine's own pages, which show "IMAGE NOT FOUND" until then: the
  Martians' "Landing Pods" (page 62), `dat\research\martian_page_62.png`, 310 x 240. Size and colours: the examples
  `dat\research\image_not_found_human.png` (334 x 234) and `image_not_found_martian.png` (310 x 240). The owner's or ours.
- [ ] A47. (Noted round 473) Both factions in every Build List, each type's own half of the icons (V034-PLAN.md 2.25)
- [x] A43. (Done round 472, the editor's Build Lists) (Noted round 471) Filter the leftover icons out: the Human units in the Martian file's green set (V034-PLAN.md 2.22)
- [x] A42. (Round 470) [Editor] "Other side's icons"; the Build List's icon sets written up (ARTWORK.md)
- [x] A37. (Round 465) Longer menu pages by the screen's room (option; V034-PLAN.md 1.7l)
- [x] A36. (Round 464) Travelling counters in the editors: double click, right click, the wheel (V034-PLAN.md 1.7n); Ctrl+wheel grows a sector on the drawing screen
- [x] A35. (Round 463) B, N and M on the battle map; the right button cancels a drag or a hologram (V034-PLAN.md
  1.7m); everything with an icon and placeable (2.21) longer menu pages (1.7l) and travelling units in the editors (1.7n) noted
- [x] A34. (Round 462) The game's own Build Lists in the battle map editor, every type, made at once (option, off by
  default; V034-PLAN.md 1.7k); generated icons noted (2.20)
- [ ] A33. (Round 461, the owner) The original earth as it is with its homes moved (2.17); one icon recoloured per side
  (2.18); the original's limits measured (2.19); every editor over the battle without leaving it (1.7j)
- [x] A28. (Round 460, the owner) Buildings on the war map: dragged in the editors from a menu of all; in play a
  constructor needed, the place found by the AI's placement rules: V034-PLAN.md 1.7c (round 481 the editors' side; play was update 294)
- [x] A29. (Round 460, the owner) Undo and redo in single-player play through the records: V034-PLAN.md 1.7d (round 482, [Modern] "Undo in play")
- [ ] A26. (Round 459, the owner) Every map element dragged in the editors with the hologram's green and red; units
  dragged into and out of groups, mixed types: V034-PLAN.md 1.7
- [ ] A27. (Round 459, the owner) Each block of a save its own version and width (v1 a byte, v2 two): V034-PLAN.md 2.16
- [ ] A23. (Round 457, the owner) Every save fixed and updated, the original game's too, and detected (which game,
  campaign, mod, earth) and kept sorted: V034-PLAN.md 2.15
- [ ] A24. (Round 457, the owner) Every earth of up to 30 sectors written in the original's own save form, whatever its
  shape: the goal of what plugs into the original; past it, the engine's own: V034-PLAN.md 1.10
- [ ] A20. (Round 457, the owner) War map previews on the skirmish menus and others, sectors red and green by side
  (the map as a health bar), neutral grey, at larger sizes: V034-PLAN.md 2.12
- [ ] A21. (Round 457, the owner) Neutral sectors as a factor for generating earths: V034-PLAN.md 2.13
- [x] A22. (Round 457, the owner) The preview's view kept and shared with the drawing; the zoom into the drawing:
  V034-PLAN.md 2.14
- [x] A17. (Round 456, the owner; round 458 the editor's in, [Editor] "Place by hologram") A light green hologram of the unit or building being placed in the battle map editor
  (and an option for play): V034-PLAN.md 2.10 (Round 588, V034-PLAN.md 7.1: done: V034-PLAN.md 2.10, round 497 play's own, [Modern] "Placement hologram")
- [ ] A18. (Round 456, the owner) Every value of a game's state viewable, kept and editable: V034-PLAN.md 2.11
- [x] A19. (Round 456, the owner, end game; rounds 549 and 587) A lead unit taken in hand first person, a tripod's own HUD (the PC files'
  unused Martian HUD): V034-PLAN.md 4.6
- [x] A16. (Round 456, the owner) The UI and HUD scalable and customisable, the layout mirrored and flipped (where things
  sit, not the text or the picture): the drawing's in ([Editor] "Mirror layout", "Flip layout"); the rest V034-PLAN.md 2.9 (Round 588, V034-PLAN.md 7.1: done: V034-PLAN.md 2.9)
- [x] A15. (Round 455, the owner: "making sure everything can always hook into and or call everything freely for the
  moddability") every tool a function, a script word, a command line and a test. The drawing's first:
  warmap/Drawing.h, warmap/DrawScript.h, --draw-script, Multiverse\Scripts (V034-PLAN.md 1.12); each editor after it
  the same way as it's reached
- [x] A14. (Round 454, the owner; round 455: the wheel, Random and At toggles, and the sector tools in) The drawing's tools as toggles that add up: the wheel adding sectors, random or from
  a point, the selected sector or the hovered one; more tools as they come (V034-PLAN.md 1.11, with a list of ideas) (Round 588, V034-PLAN.md 7.1: done: V034-PLAN.md 1.11)
- [ ] A13. (Round 454, the owner) Custom campaigns from the Discord's custom campaigns forum: "hook into discord as I
  have a custom campaigns forum where people post custom campaigns and we could access them all". V034-PLAN.md 6.1
  (a read-only bot, the token never shipped, authors' consent, files checked)
- [ ] A9. (Round 453, the owner) The editors in the game's own look: each side's aesthetic, the main menu's
  backdrop behind them, a right-click menu for the tools that reuses the game's right-click icons where they fit,
  and the other loose logos and pictures in the files (J1's unused right-click menus and editor boxes)
- [ ] A10. (Round 453, the owner: "the editors ... need to change render styles") a render style cycle button in
  every editor: shapes and plain colours (the default, as the drawing is), the war map's real colours (as the game
  shows the earth), and shaded relief once the war map's own pictures are made from the topology (O3)
- [x] A11. (Round 453, the owner: "insta build drag and drop units in the warmap and battlemap ... for when
  editing") What's there: the battle map editor's U places either faction's units and buildings instantly where
  clicked (round 395-396), and the war map editor's Edit sector adds units, constructions and resources instantly
  (update 351-352), with instant builds in the editor (X1). Still to do: a unit or group dragged to a new place on
  the battle map editor, and a counter dragged between sectors on the war map editor (the drop instant, undoable).
  Done: the battle map editor's drag (rounds 460-461) and the war map editor's (round 479: Ctrl + the left button,
  green or red, written to the save, Ctrl+Z)

**Accessibility** (round 403, the owner: "accessibility should be the aim ... nothing can block any colour or change")
- [x] AX1. A colour-blindness pass: `[Modern] "Colour vision"` (Normal, Protanopia, Deuteranopia, Tritanopia), the
  whole picture corrected after everything is drawn, so no screen or palette is left out
- [ ] AX2. (Round 411, the owner: "tweakable colours for the UI like that looks awesome", of the editor's site markers.) Full control of colours: the text colour anywhere ([Colours] already holds the menus' and messages'), every
  UI colour a setting, presets fitted to the game's palettes (each side's), Colour vision on a menu row. (Round 589: the Modern game preset, preset files in Presets (7.7).) (Round 588: Phase 7 begun, every [~] item finished or split (7.1); a random campaign's own pods (S5).) (Round 587: RideCameras.ini, each unit type's riding camera, auto from its model (4.6).) (Round 586: the menu editor on Ctrl+F11 (5.11 done).) (Round 585: the war map's F6 Holdings view and F7 tally, [Macros] (5.11).) (Round 584: the war map editor's Resource views, the wheel over a sector, SaveGame\<save>.deposits (5.11).) (Round 583: the map's own buildings in the Build List, [Mods] "Buildable scenery off" (5.13 done).) (Round 582: the pods' craters kept, the scenery's war map events (5.13).) (Round 581: scenery stays destroyed, rebuilt from the holder's economy, The map's buildings menu (5.13).) (Round 580: carried units drawn with their carrier, [Modern] "Riders drawn"; the Humans' Ironclads carrying in skirmish battles; Multiverse\Seeds' carrying lines for each side (5.10's rest done).) (Round 579: replays joined part way, [Modern] "Join replays"; any battle a favourite, F12; the demo battles' choices on their own page (5.14 done).) (Round 578: the Windows and macOS builds fixed, tools/platform-check.sh (5.12).) (Round 577: the research screen in pages, [Modern] "Research in pages"; Pods and research, Modern Gameplay fitting 640 x 480 again (5.10).) (Round 576: carrying research, the Landers' and Handling grades, [Modern] "Carrying research" (5.10).) (Round 575: carriers as table entries, the Observation Balloon, [Modern] "Carriers" (5.10).) (Round 574: carrying in skirmish battles, carry=; riders set down beside their carrier (5.10).) (Round 573: carrying in battle, aboard and Unload (5.10's battle half).) (Round 572: demo battles taken over, paused, again, favourites; recent and favourite seeds; the Pause key (5.14).) (Round 571: group icons by type, [Modern] "Group icons" (5.5, Phase 5 done).) (Round 570: made battle maps larger than the borrowed ones, mapgrow= (5.5, 5.9).) (Round 569: each home's own strength, homestrength=, the wheel over a home (5.7 done).) (Round 568: Data Analysis, its table and counting row; the Skirmish earth's wheel over the bar and the earth (5.7).) (Round 567: battle maps dealt by sector size, mapscale=1; how many are far off shown (5.9).) (Round 566: the British Isles past 30 sectors, broken up inside the original's borders; the drawing's Break up (5.8).) (Round 565: a double click on the Skirmish menu's earth through to a sector's battle map editor and back (5.7).) (Round 564: carriers on the war map, Flying Machines and Ironclads taking land units (5.10).) (Round 563: the Skirmish menu's earth as a small editor, homes dragged, leans= by the wheel, Swap HQs; no home on a sea-only sector.) (Round 562: the opening battle, opening= and "opening battle =" (Phase 5.5); make_release's zip name.) (Round 561: road, railway and bridge brushes in the battle map editor, roads= (Phase 5.6).) (Round 560: the side swap's full swap, the demo battles' own menu, the Skirmish earth beside the menu (5.4, U3).) (Round 559: WoWEngine.ini, the menus laid out from a file; make_release finds Visual Studio's CMake.) (Round 558: the playlist written by the install; the original's DLLs built by make_release.py.) (Round 557: the original game's files copied before every start; the resources folder kept as it is.) (Round 556: each bot its own computer player, bots=own (Phase 5.3).) (Round 555: network skirmishes, Host Game's Campaign: Skirmish, bots on both machines (Phase 5.2); round 551's options and the other sides' colours on menus.) (Round 554: two to four bases on one battle map, bases=, the Sides row (Phase 5.2).) (Round 553: teams and allies on a battle map, teams= (Phase 5.1).) (Round 552: three or four sides on a battle map, sides= (Phase 5.1 begun).) (Round 551: the demo battles and replays watched in 3D, the replay clock, the HUD hidden (Phase 4 done).) (Round 550: the right button's menu and building in the 3D view, riding too; the mirrored backs taken out (Phase 4).) (Round 549: ride a unit with the Martian HUD, the panels in the 3D view (Phase 4).) (Round 548: the battle runs in the 3D view, clicks order there, watching, the backs closed, what's missing (Phase 4).) (Round 547: Walk about's buildings as their 3D models, the views glide, building OBJs (Phase 4).) (Round 546: Walk about's units as their 3D models (Phase 4).) (Round 545: Walk about drawn in true 3D, smooth (Phase 4).) (Round 544: the battle from above, turned with a key (Phase 4).) (Round 543: Phase 3 done.) (Round 542: real earths' lakes and borders from files, 3.5.) (Round 541: new villages from the seed, lands=4; no undrawable cells (3.4 done).) (Round 540: made maps' crags on ridges; biomes noted (M1).) (Round 539: towns moved by the seed, lands=3 (3.4).) (Round 538: the battle maps catalogued (G1, docs/CATALOGUE.md); G2-G5 noted as toggles.) (Round 537: made battle maps' slopes measured as the original's, no walled pockets, every building kept, the standoff seed decided (3.4).) (Round 536: made battle maps laid out like the original's, its towns, lamps and bridges on their own ground, hills shaped like its own (3.4).) (Round 535: made battle maps draped with the original's ground, banks eased, no made water (3.4).) (Round 534: scenery on made battle maps, lands=2 (3.4).) (Round 533: the Martian map's weather moving, 3.2c finished.) (Round 532: real earths anywhere, realat= and realscale= (3.5).)
(Round 531: the Martian weather on made earths, still (3.2c, first half; O4).)
(Round 530: real earths from a heights file, real=, at the original's scale (3.5, first step; O6).)
(Round 529: the Human map's grid measured as a projection and drawn on made earths (3.2b, O3's angle and folds).)
(Round 528:
  the Text colours page has every [Colours] text level; the presets remain.)
- [ ] AX3. More accessibility as it shows itself (larger text, captions for speech, a high-contrast look, slower
  speeds, held keys as toggles, the cursor's size): each a setting, the original's look the default

**Compatibility layers** (round 403, the owner): every fix, file format, variant, mod and limit a node on a tree of
compatibility and flexibility layers, each toggled: the original loaded without a fix (the airship file fix, the Cotton
Factory and Sector 22 files, TEXT.ojd's) or with it, the mods and the engine's limits the same way, every combination
possible and shown as a chart (F6, V8); WoWRevived's fixes and WoW Engine's as one list. (Round 404, the owner:) each layer
counted in the state space, and shown and switched in the editors and the native WoWViewer (51), so the crossover of
every fix and change is one more modular dimension. (Round 407, the owner:) the tree of every possible change within
the original's .ojd files and architecture, the very tip, out to the new engine's limits, shown natively and for fun:
turn off the airship fix and the original's stretching glitch comes back (reproduced where the engine can, simulated
where it can't, and its metadata saying which), every node carrying what it is, what it needs and which executable
plays it.

**One setup for every kind of game, and menus a mod can lay out** (round 408, the owner: civil war, skirmish,
multiplayer "and all the different options are all cross compatible and might be able to be displayed in a simpler
format, such as a format that can boot and or access wowrelay servers and or just setup various games and game
types"; the many menus liked as they are; "customisable in a free flowing nature such that mods could do whatever they
wanted")
- [x] U0. (round 450, the owner: "faction martian/human and enemy faction human/martian and role defend or attack as
  three options ... just Faction : Human etc works better") the Skirmish menu's Faction, Enemy and Role rows; a battle
  against your own faction (`civil=1`, on the faction's civil war start). Still to come: a civil war's random campaign.
- [x] U0b. (round 451, the owner: "I can't make heads nor tails of the war map editor ... a simple drawing program
  ... the original untextured colour to sector map and thick basic lines") the war map drawn by hand
  (MULTIVERSE.md "The war map drawn by hand"). Still to come there: the homes chosen by hand, the land's height
  drawn, a drawing of another size than the earth it began from.
- [ ] U1. One page to set up any game: campaign, civil war, skirmish, Multiverse, and a match through a wowrelay server
  or direct, from one set of choices that cross over (side, faction, earth, start file, forces, AI, rules), the whole
  game its seed line; a Modern option beside the menus, which stay as they are
- [x] U2. (round 559: WoWEngine.ini, README section 15 "Menus file"; WoWLauncher.ini still to come) Menus a mod can lay out: today a mod (its folder per shortcut, `--mod`) replaces the pictures, text, sounds,
  music, movies, maps and rules, but the menus' entries and order are in the code (as the original's were in its
  exe); a Menus.txt in a mod naming each menu's entries, their order, which are hidden and what they open, the
  engine's own layout its default, so a mod can take over the interface. (Round 415, the owner: every way the menus
  can be laid out and configured is a state space of its own, beside the mods', a lesser one but its own web.)
  (Round 558, the owner: "it should be possible to remove menu options for the mods through an ini system and add
  them through the scripting system preferably ... comment them out in an ini and have menu options disappear or
  appear in the original wowengine as a user ... it can have a built in set of example files like all the other
  things") every row hideable by a line in an ini the player edits (the game's own and a mod's), rows added by
  scripts, example files shipped
  (The owner: "it was essentially like all possible menu configs or layouts would become a part of the ini or a
  different ini file": every menu's layout written out in an ini of its own, the engine's own the default; "like a WoWEngine.ini
  besides a WoWLauncher.ini for example".)

- [x] U3. (round 560: [Modern] "Map preview" 1 beside the menu, 2 the margin; Display Settings' Skirmish map row) (Round 559, the owner: "wasnt the other map more centred and spaced away from the menu ... double click the
  map etc to jump into the editor ... just reuse it") the Skirmish menus' map preview as the earth editor's: the menu
  moved aside, the earth in the room beside it, a double click into the drawing (and the editors from there)
- [ ] U4. WoWLauncher.ini: the launcher's pages laid out as WoWEngine.ini lays out the game's menus

**Sea and air where they belong** (round 408, the owner: boats "unable to build docks or boats when on a map without
water or space for them ... specially logged if they ever find themselves anywhere"; "unless forced essentially that
is how buildings and units of the sea and air types should spawn to make things equal and balanced", the limits
those of the .ojd and the game's state space now, widened as the disassembly shows the original's true ones)
- [x] S1. A made coastal battle map always has a stretch of sea an Ironclad fits in (landmaker::MakeSeaLand: the 4
  seeds in 100 without one get more sea, the rest unchanged; tested); a boat on a map with no water is logged as
  "BOAT ON DRY LAND"; docks and boats only in sectors not landlocked (a made earth's sector coastal only where its
  borrowed original map is)
- [ ] S2. Five Ironclads into Southampton (and each small coastal sector) on the original maps, in a real battle:
  all on the water with room (the update 297 fix places them one by one, then the nearest water); the original put
  three or none in some
- [ ] S3. Flying machines deployed over the sea where their entry lies over it (the deployment search allowing the
  air types water, when the map and seed line up, not always); the editors keep their freedom to put anything
  anywhere, logged
- [ ] S4. The rules as layers: each placement rule a switch (the compatibility tree), its limits the .ojd's now and
  the original's true ones once found, mapped to the engine's
- [x] S5. Pods as a part of the game of their own (round 423, the owner): their frequency and amount options (done in
  423: [Tweak] "Pods", how many come in all, the original's 8, beside "Pod Interval (hours)"; 437: both on the
  Modern Gameplay menu, a custom campaign's and a mod's own ("pod count", "pod hours"), Multiverse earths' behind
  [Modern] "Pods on made earths", the copy for the original's pod count, and a row of the state space: the
  original's limit is 8 in all, fixed in its code, a save saying how many have come; more there takes a hex edit of
  that 8, still to find in WoW.exe and try (J)); (round 437, the owner:) pods on a timer, bought, or refilled at
  once, as rules a mod or campaign cycles through, for every kind of game; (round 438) new research items go at the
  end of their page (a new page at the end of its plan): saves from before then load (Research::Load reads by the
  save's counts), and the copy for the original leaves them out, as WoW.exe reads by its own tree; then in the seed line
  (pods=count, podhours=interval), so how many pods and how often is part of every seed and its state space; a research
  item, "Request a pod from Mars" (paid for through the matter transfer, with a line of lore in the research screen
  that sounds and looks right), to call one more down; and for the Humans and every faction their equal and opposite (round 438, the owner: not
  yet, and maybe not at all: the Martians' pod as it is until the sides are balanced or the frame holds more)
  (a reinforcement call of their own), each faction's colouring, spectrum and lighting seen through the lens of the
  state space
  (Round 424, the owner:) with an icon and a research picture of its own that match the pods (the battle map's pod
  graphic, the one the battle editor's P lands, for the icon; a picture beside the Martians' own research ones, the
  matter transfer's or the observation platform's in their style, for the research screen); a Modern Martian research
  option in every campaign, off by default as the rule is (flipped on specially, like the other Modern options); at
  its least, if the whole is too much, the frequency, the amount and a cost as Modern options. (Round 436, the owner:)
  pods given the same free control in campaigns ported to the original executable (.000 start saves and mods): what a
  save can carry of the pods (its pod count and hours, SAVES.md) set so the original loads and plays them as meant.
  In time the campaign
  and skirmish set-ups rolling into the one seed state space (U1) gives every such switch one place (Round 588, V034-PLAN.md 7.1: done: the count and interval, Modern Gameplay's rows, a mod's and a campaign's, Multiverse earths', the request by research and from the Build List (rounds 475-477, V034-PLAN.md 2.23), and round 588 pods= and podhours= in the seed line and the Skirmish menu's More choices, kept beside the save as .pods; the rest split to S5b)
- [ ] S5b. Pods, the rest (round 423 on, the owner): more than 8 in WoW.exe (its fixed 8, a hex edit still to find and try, J); the Landing Pods research's own picture and icon (the "IMAGE NOT FOUND" picture until one is made); the Humans' equal and opposite (round 438, the owner: not yet, maybe not at all). After the release

**The game's files, every one** (round 425, the owner)
- [ ] F0. The files as state spaces (round 438, the owner: "the ojd files sort of become the state space variables
  ... each variable is a state space flowing through the active level state space, and the original ojd
  architecture would also reveal its limits this way"): each file a row of the state space (STATESPACE.md "The
  files as state spaces"), counted from its records and their fields' ranges, the original's frame from each
  loader's proven bound (FORMATS.md's item 2, ENGINE_LIMITS.md) and WoW Engine's from its own; a bound not yet
  proven charted as unknown, so the chart shows where the original's limits are still to be found
- [x] F1. Every format fully understood, editable and expandable, the original still working (TEXT.ojd, OBJ.ojd's
  records, AI.ojd, SFX.ojd and the .WoW sound archives, KAT! archives, .spr, .cls/.atm, .iob/.wof, .fnt, saves): what
  each holds, what's read and written, round trips tested byte for byte, the bytes still unknown, and how many entries
  WoW.exe copes with (the owner: "the original just wouldn't notice extra entries"); written up in docs/FORMATS.md,
  the gaps closed one by one. (Round 425, the audit: that holds for the formats whose counts are read from the file
  (archives, scenery, models, map sizes), but TEXT (1333 ids), SFX (450 sounds) and the unit table (1009) are fixed
  arrays in WoW.exe, full or nearly full on the disc: room only in their gaps (~86 unit ids, AI 631-695, ~116 more
  sound samples a side). Fixed at once: the engine's own text no longer written into TEXT.ojd past 1333. Next, in
  FORMATS.md's order: writers for OBJ/AI/SFX/TEXT.ojd, the loaders' bounds proven, real-data round trips in the
  tests, the unknown fields named, WoWViewer's font and sprite offsets put right). (Round 436, the owner:) the
  original executable pushed to its limits from what the research found: new units in the unit table's free ids
  (about 86), AI entries in 631-695, sounds in the free sample room, each tried in WoW.exe and recorded in
  ENGINE_LIMITS.md (Round 588, V034-PLAN.md 7.1: the audit, the writers (the AI, TEXT, OBJ and SFX editors, rounds 490-491) and the real-data round trips (round 431) done; the rest split to F1b)
- [ ] F1b. The formats, the rest: the unknown fields named (FORMATS.md), and the original pushed to its limits (units in the unit table's free ids, AI 631-695, sounds in the free sample room), each tried in WoW.exe on Windows and recorded in ENGINE_LIMITS.md: the owner's, with Phase 8.2's pass or after the release
- [ ] F2. The game unpacked (an option, reversible from the launcher): the .wow archives turned into loose files the
  engine reads (as its loose dat, maps and sounds already are), and packed back when wanted; on Windows the original
  executable still given its archives (unpacking takes it out of play until they're packed again, said plainly);
  so an install is ready for the Sieve's hooks and its compression runs. (Round 425, measured on the Italian install:
  the engine's run-length encoder writes all 455 of the game's sprites, single- and multi-frame, at exactly the
  original's sizes with identical pictures, so the original's encoding is already as tight as that scheme goes, and
  the archives are 99.6-100% entries, no padding to win. Where an install really gets lighter: the sounds, 110 MB of
  plain PCM in sfx.wow and the two VOX archives, which the engine already reads as OGG (D1/248) at a tenth of the size
  or less; the movies as .mp4; both engine-only, the original keeping its own. The owner's earlier finding of smaller
  sprites from WoWViewer's encoder, worth comparing file by file to see where it gains)
- [x] F5. (Round 559, the owner: a new WoW Viewer "which works like the old one, built it into wowrelay I think,
  moving wowrelay into wowtools or as wowviewer ... mirror the old engine executable names and functionality ... the
  window based viewer of assets and extraction capabilities ... decode, re-encode and requantify" (the C# one made the
  original files smaller and better), the files' remaining faults fixed, higher colour depth where wanted: WoWTools,
  wowrelay one of its parts, "in the long run it can and should be able to do everything".) Every avenue leads somewhere (round 425, the owner): WoWViewer hands its map and save editors to WoW Engine's
  (--map-editor / --earth-editor, --save-editor, done in 425; its own forms only where the engine isn't beside it);
  extracting and viewing every file, as WoWViewer does, in the engine too (wowdump extracts and lists now; a viewer
  page in the game for the archives' pictures, sounds, texts and tables to come), each tool reaching the others.
  (Round 427, the owner:) the C# WoWViewer can wait: a new WoW Viewer, an SDL3 toolkit on the engine's own code, as
  modular and windowed (not full screen) as WoWViewer is, doing much of what the game's tools do in its own way and
  more, the one thing it most needs being a TEXT.ojd editor (one that can also add strings, FORMATS.md gap 1); that
  editor in the engine too if it's wanted there. (The owner, round 427:) the new one mirrors the old one's whole
  layout and every tool, form by form (the WinForms designer files are its map), and the TEXT.ojd editing tools go
  into the game itself as well; every tool and layer built so a later translation or processing run (C0k) can drive
  it. (Round 430, the owner:) being SDL3 like the engine, the new WoW Viewer can be a full program-style editor beside
  the in-game one, as a common game engine's editor is (panels, a scene view, an outliner, inspectors): the maps,
  the earths, the saves, the models and their animations, and a place to mend the BSP buildings' missing faces for
  the 3D view (H1, not built yet: the IOBs' planes and triangles are read for the lighting, not drawn as 3D) (Round 588, V034-PLAN.md 7.1: WoWViewer's editors handed to the engine's, wowdump, the in-game TEXT/OBJ/SFX editors done; the new WoW Viewer split to F5b)
- [x] F8c. The install made smaller (V034-PLAN 7.9, round 597): Dat.wow packed tighter and the music as FLAC, checked before each swap, by [Install] "Smaller archives" / "Music as FLAC"; the launcher's Options, Tidy or shrink the install; _inmm.dll plays the FLACs. Round 598: ripped straight to FLAC; Tidy or shrink a launcher page, offering only what's left. Round 599: a new install doesn't list its tracks as replaced. Round 601: no Tidy row once the install is tidy and shrunk ([Install] "Tidied", tidy::Version). Round 602 (not F8c's): menus paged only when the screen needs it ([Menu pages] "Only when needed"). Round 603: the owner has ripped real discs to FLAC three times; the Windows CI's tests fixed. Round 600 (not F8c's): paged menus' Next Page, page 1 on entry, the models page keeps the music, the reskin dump readable with progress.
- [ ] F5b. The new SDL3 WoW Viewer (WoWTools, wowrelay one of its parts): the old one's layout and every tool, form by form, a program-style editor beside the in-game ones, the files' faults fixed and re-encoded smaller (7.9 shares the re-encoding): after the release
- [ ] F6. Maps and mods across versions (round 425, the owner): the editors opened straight from the command line skip
  the intros (done: --map-editor, --save-editor, with --mod for any mod or series of mods, so maps are made for any of
  them); each mod and map saying the version and rules it was made under (its manifest, HOOKS.md) and translated
  forward simply when the format moves on, or, better, formats right from the release so they needn't move; the aim
  where they must: the state spaces of WoW Engine and the Sieve aligned, the limits found (FORMATS.md, ENGINE_LIMITS.md)
  combing out what's possible
- [ ] F7. For the Sieve's documents (to carry to Potentia, whose copy of the shared files changes first; round 425, the
  owner): a lookup-table toolset, a multiplication table of primes read from either end, for guessing games and
  prediction tables over a range of keys (factorising by the sizes of keys, narrowing a guess from both ends) and
  scaling to them: a Sieve feature idea, to be written up there and used one day
- [x] F8. Clean-up routines (round 428, the owner): beside the .smk clean-up (done, 427/428), one place for the
  install's tidying: old logs and records (Presets has it), the kept .previous files, the files a mod or an update
  left behind; and saves scaled between the two executables on every system, not only Windows (the save bridge:
  --convert-save splits groups past what the original holds; offered from the launcher and the save editor, the
  original's limits, ENGINE_LIMITS.md, its baseline), with the size variants and controls the engine has past them.
  (Round 429: in the game on every system, the editor's Save as a campaign page has Save a copy for the original
  game, written to "For the original" by hooks::ConvertForOriginal; a configuration case checks it) (Round 588, V034-PLAN.md 7.1: the .smk clean-up, Presets' old logs and records, Save a copy for the original game done; the rest is 7.3, split to F8b)
- [x] F8b. One place for the install's tidying: the kept .previous files, what a mod or an update left behind, from the launcher too: V034-PLAN.md 7.3 (round 590: core/Tidy, Presets' Clean up and the launcher's Tidy the install)
- [ ] F9. The war map as a diorama (round 428, the owner; an option, off by default): the war map drawn partly in 3D,
  bumpy like a miniature of the battle maps under it (each sector's ground from its battle map's heights, shrunk and
  shaded), so the land looks right; the square battle maps against the round sectors are why it's a diorama, not the
  true ground. Keep watching for every option and variable like it as the systems grow
- [ ] F10. The game's artwork catalogued and used (round 431, the owner): docs/ARTWORK.md (round 432) lists every
  picture, model, font, sound and table by kind, what it shows and where the game uses it, with the icons worth
  reusing; next, the launcher's download buttons drawn with the game's own (HU-CNT24 frame 148's X for Cancel, frame
  149's wrench for repair and settings, the CD Player's pause and play for Pause and Resume), loaded from the
  install's Dat.wow; every new piece of artwork tagged the same way. (Round 434, the owner: "make sure those frames or sprites are documented so they don't go
  missing ... even such that it isn't these sprite names at all for mods") resources/UI-ICONS.txt names each icon by
  its role (cancel, repair, pause, play, download, ...), shipped beside the programs; the code asks for the role, a
  mod's own UI-ICONS.txt maps it anew (to any sprite, its own included), PNGs replace the pictures; ARTWORK.md
  "Interface icons by role". Next: the launcher and the game drawing their buttons through it
- [ ] F11. The movies upscaled our own ways (round 431, the owner; after the release): from each release's .smk, line
  doubling, scaling and filtering, a hand-finished artistic pass, then an ML upscaler as a layer of its own (F4); and
  first, the five releases' movies set side by side: each movie's frame count, frame rate, length, the frames where
  the language versions' timing parts and their audio tracks, recorded to the timestamp (docs, one table a movie),
  from their .smk (only the Italian ones are here; the others from their discs or images)
- [x] F12. WoWRevived handed over to WoW Engine (round 436, the owner: "deprecate and merge / replace the original
  wowrevived ... free flowing compatibility between all tools"): an old install taken over as it is (427: its
  language; 436: every setting WoW Engine doesn't own kept, even by Restore every setting: the original game's own
  keys, the old launcher's, the new launcher's records); one WoWRevived.ini for all; the original from the launcher;
  saves both ways; WoWViewer opening the engine's editors; the README's "From WoWRevived to WoW Engine". Next, after
  the release: the new SDL3 WoW Viewer mirroring the old one tool for tool (F5), so the C# programs can rest (Round 588, V034-PLAN.md 7.1: the take-over, one ini, saves both ways, the README's "From WoWRevived to WoW Engine" done; the new WoW Viewer is F5b)
- [ ] F3. Voices for every language (far later): every language release's speech, briefings and sounds extracted side
  by side (their differences listed), and from them voice models for the Humans' and the Martians' voices, so a
  translation can have its own spoken lines and new or modded units their own voices; a modder's lines generated in
  the same voices
- [ ] F4. Rendering's far end (after everything else): upscaling (an ML upscaler such as DLSS or FSR where the system
  has one, or the engine's own), the BSP/IOB models mended and drawn at any scale, system scaling throughout, as
  options; the state space of resolutions and looks the movies' variants already point to (C0i)

**Matching the original, and what its maps were marked with** (round 409, the owner; notes, each waiting on the one
before it)
- [ ] O1. The battle maps' markers read and placed: the original's sites (the AI's suggestions of where to build) and
  its path nodes, shown as icons in the battle map editor (A3), carried over by the old-to-new map translation (made
  maps get theirs too); then, as a Modern Gameplay option, a better system of them (more and smarter sites, nodes
  the computer's routes follow), for battles that look and play better. (Round 487: the path nodes shown, O in the
  battle map editor; the sites since round 411. Left: carried over by the translation, the better system.)
- [ ] O3. (Round 453, the owner: "use the map topology to generate the warmap sector shading and topology colours ...
  it wouldn't look like ... every sector was cut out of the old british isles map for both factions ... make sure it
  flows better, much better") a made earth's war map pictures (each side's look) made from its own relief: shading
  from the heights, colours by height and land, the sectors' tints laid over one continuous picture, no seams where
  borrowed pieces of the British Isles meet; the original's earth kept as it was, this an option for made ones
- [ ] O2. The original earth made again by the generator: from the game's own sector colour map (the earth editor's
  preview already reads it), the generator tuned to come as close as it can to the original's own war map pictures,
  the Human and the Martian, by comparing the images; the comparison's settings (each a tweakable parameter) a new
  state space of their own, an angle on map generation
- [ ] O3. Both sides' war map pictures matched in every way they can be described: their colours (a simple, tweakable
  colour system for either side, any earth, or an orbital view), the Human map's slight angle and its folds (a free,
  semi-random fold, noted as such: its angle and folds parameters), the sectors, 1:1 where it can be
- [ ] O4. The Martian war map's weather (drawn behind the sectors in the original, as its technology's view): first a
  still matched to the original, then animated; an easy toggle
- [ ] O5. Weather on the battle maps (later): from the game's own graphics (its water splashes) or simulated as
  pixels; a future system, after O4
- [ ] O6. The real world as an earth (round 410, the owner): a real map of the world made into a war map by the same
  generator, as many sectors as a realistic map needs, scaled as if it were the British Isles at the original's own
  resolution, so a new game starts looking like the original map and is really a huge world war map, behind fog of
  war or not; it needn't keep to the original game. The Mods' planned world map made this way instead, automated
  cleanly. Its own seed key (the region, the sectors' count, the scale), so a real-world scenario is a seed like
  any other
- [ ] O7. The Martians on it: a limited number of pods to each continent (or region), set in the seed; many factions
  and systems at play (E: more sides, factions by count)
- [ ] O7b. Mars as an earth (round 440, the owner: "we can theoretically get mars data for maps like earth data
  planned for maps of full super planet scale matched to british isles original game scale"): a real map of Mars
  (its public height and surface data) made into a war map as O6 makes the real world, the whole planet at the
  scale where the British Isles would be the original's map, the sectors laid by the same generator; with M1's red
  land, no seas, no boats. Its own seed key, so a row of the state space
- [ ] O7d. The original's maps inside larger ones (round 441, the owner: "the original maps integrated as parts of
  bigger expanses"): the British Isles made again (shape=original, now faithful) set into a larger made earth, the
  original's sectors among new ones, and the same for its battle maps (D5's extended edges); scalable to a whole
  planet (O6), each piece's origin kept in the seed
- [ ] O7e. Worlds linked (round 442, the owner: "a map or level or series of levels could now be made that have
  multiple planets and maps or sectors or terrains ... at first a basic earth and the moon scenario ... link levels
  through a portal or sinkhole ... rather than be a forced initiative it should emerge"): a game of several earths
  (the Earth and the Moon to begin), each its own war map and battle maps, joined by links of their own (a portal, a
  sinkhole, a launch) that carry units between them; realism a set of toggles (air, gravity), never a limit; a made
  earth kept to the land the player asks for. Not forced: it comes once earths, links and rules (SCRIPTING.md) are
  general enough that a seed can simply say so
- [ ] O7f. Alien worlds that mix every look (round 443, the owner: "wild alien levels that mix all of the possible
  environments including mood, add lava and more ... this can just add to the seed system"): a made earth or battle
  map whose looks are drawn from every kind there is (green land, the red weed, desert, snow, swamp, the Moon's grey,
  ice), mood (the light, the hour, the weather) and new ground: lava, a ground class no unit crosses that burns what
  stands beside it. Each a key of the seed line, made of what the game has now (its shadings, ground classes and
  move costs) and grown as new pieces are made. The game itself stays as it is: the same sides, units and aims, the
  variety only in where it's played
- [ ] O7g. Preset ranges and the tour (round 444-445, the owner: "options and variables present themselves from the
  state space which can become configurations or presets ... from preset ranges to true random"; "the educational
  thing should be like a one off button and just simply loop earth mars moon and maybe more ... nothing too much or
  too preachy ... super small maps of each planet to make the game more accessible and levels play through
  quicker"): presets that are ranges, not points (a key given "pick from these", the rest drawn from the seed as now),
  and true random as every key left to the seed; then one button, the Tour: the Earth, the Moon and Mars in a loop
  (more worlds later), each a tiny made earth of 2 or 3 sectors with its own look and land (M1, O7b), quick to play
  through, a line about the real place on its briefing and no more; looks kept within what the original game can
  show where possible (M2). Made with SCRIPTING.md's stages 4-5, the worlds linked as O7e says
- [ ] O7c. Period battle lines (round 440, the owner: "a real world scale and map with period accurate battle lines
  and factions"): real-world earths (O6) started from a historical layout, each side's sectors as the period's
  front lines were, more than two factions where the period had them (E2)
- [ ] O8. Real weather (round 410, the owner): the Martian war map's animated weather (O4) stays the Martians' own; for
  the Humans, an option to take the real world's weather for the place shown (a weather service, when online;
  never needed to play) and, for fun, to draw it over the Human map too, in grey; each a toggle. (Round 442, the
  owner:) the weather either over the sectors or under them as the original draws it, each its own toggle, and the
  Humans' grey shimmer from the real weather a separate one
- [ ] O8b. Painting the land's and water's colours (round 442, the owner: "make it easy to paint terrain colours and
  even the waters"): the earth editor's and battle map editor's brushes (paint=, the ground brushes) given a colour:
  the land's hue and the water's shade painted where wanted, kept in the seed line and a mod's to change; a row of
  the state space
- [ ] O8c. Each side's view through its era (round 442, the owner: "as mars getting the martian telescope humanity
  could get a 2000s era and every other decade era"): the Martians' war map seen through their telescope as now;
  the Humans' through their era's instruments, 1898's map table, a 1940s plotting room, a 2000s satellite view,
  each decade a look (E3b's eras), chosen with the era, a mod's to add
- [ ] O9. Room to explore how a war map is shown: animations in places on the war maps, any display style; each a
  parameter of the open state space, after O2-O3's 1:1 match has shown the original's own parameters, so every
  possibility is a seed under every circumstance

**Icons and clan tags** (round 414, the owner: "the icons can be picked for players just like the colours to be used
as clan tags, three of them, across the wow multiplayer space, plus the ability to pixel edit custom ones")
- [x] N0. The player's icon: Game Options, Colours, Your icon, the Icons folder's .ico files in turn ([Multiplayer]
  "Player icon"), drawn at the row's end; core/Ico reads and writes .ico (tested); the presets WoW Engine's and
  WoWViewer's (the original WOWSTART.EXE's third to come, J1d); checked with the agent (round 414)
- [ ] N1. Clan tags: a logo the size of an icon, drawn pixel by pixel over any of the three templates (saved with
  EncodeIco), sent as image data in the lobbies and shown beside the player's name, for any number of players; optional,
  so a match works with or without it
- [ ] N2. Live battle maps (the owner): a battle map fought while the war map goes on (in a match at a constant rate),
  so a side can lose the sector behind it while it attacks another: battle map and war map kept in step live (the
  engine's background battles in matches, M1-M2, are the start of it)
- [ ] N3. Ratios as numbers of the state space (the owner): players to bots, the computer's difficulty against a
  player's rank, Humans against AI; each a setting and a count, with a hook for leaderboards (29b)
- [x] N5. (Done round 624: an optional Password line on Start Network Game and Join Network Campaign, typed as
  stars, Alt+V showing it; the host's challenge answered with SHA-256, protocol 5; a direct host goes on waiting
  after turning a wrong one away; kept only while the engine runs, no ini key, by the owner's "general protection".)
  A password for network games (round 613, the owner: "we should add a password field to the network campaign
  mode, it should be starred out when typing with the V key noted for viewing the password or hiding it in the
  tooltip for that field, it should be optional to have a password of course, this would be for general protection,
  functionality and for when we have multiplayer fully tested and working with more than 2 players to a battlemap"):
  an optional Password row on Host Game (and asked for on joining a match that has one), typed as stars, V showing
  or hiding it, the row's tooltip saying so; empty means none. Checked by the host on joining (sent as a hash, not
  as typed), never kept in saves, records or the seed line. An option as ever, with its ini key and README section 15.
- [ ] N4. Metadata, achievements and the users' backup (round 414, the owner: laid out, not built; far later, after
  the release and the new trailer; leaderboards last of all): docs/METADATA.md

**Patch notes** (round 403, the owner): docs/PATCHNOTES.md, an entry a zip, kept in agreement with README section 15,
the code, the docs and the comments each round.

**The demo battle and the visualisation** (round 400, the owner)
- [x] V1. The demo battle: minutes idle on the menus, a computer-against-computer battle skirmish (a big invading army,
  a small fortress garrison), its seed and the numbers over it; any key back (MODERN.md "The demo battle")
- [x] V2 (round 403 in: five charts a row apart, the shape, the bars, the pie, the lines and WoW Engine's gain, over the
  menu's own artwork darkened, not a solid panel; round 402 in: the state space drawn by the game itself, reached from Game Options' row showing only
  "10^218562", nondescript; the shape and the bars a row apart, the numbers and key under them; round 401 in: one demo battle in three swaps its numbers line for a random dimension of the state space, the
  original's count and WoW Engine's, off-hand; docs/statespace/bars.svg, the series' second chart, each dimension's
  pair of bars by subject; the owner: a series of charts by subject, forming from the variables, off the wall rather
  than in the player's face). Human against Martian, visualised in the game: the state space chart drawn on a screen of its own (the
  original's shape inside WoW Engine's, docs/statespace), the demo battle's line among the spokes, its seed's place
  shown; the war map's sectors changing hands as a picture of the possibilities (Round 588, V034-PLAN.md 7.1: the charts, the state space viewer and the demo battle's line done; the war map's picture split to V2b)
- [ ] V2b. The war map's sectors changing hands drawn as a picture of the possibilities, beside the state space charts (after the release)
- [ ] V3. The demo as a built-in preview: a run of demo battles across factions, sizes and maps, captured (the
  agents' frames) into the trailer's footage, the numbers counting up as it goes (TRAILER.md)
- [ ] V7. The battle described before it's fought (round 403, the owner): the seed's elements as pages of sliders and
  information (This seed, explained, A5, is the first page), and a forecast of the coming battle from the arena's runs
  of it (both sides the computer's, a few headless at speed: who stands, how long, the losses) put in words, with a
  hook for an AI model to write it; in the skirmish menu and the launcher. Partly now: the explanation; next the
  forecast
- [ ] V8. Charts without end (round 403, the owner): a page to fuss with the charts, their kinds combined (lines
  wrapped round pies, onto 3D cones), fractal scaling over them, any dimension against any other; charts formed from
  the variables by the same modular system as the rest. (Round 409, the owner: "the infinite factor of the state space
  equations can be noted in places as well".) The open dimensions (animations, factions, mods, colours past the
  palette) each a row marked ∞ beside the bounded rows' finite totals, in the game's viewer, the README's charts and
  `wowdump --statespace` alike (STATESPACE.md "Where it goes infinite")
- [x] V9. (Round 548: C, watching in the 3D view; round 551: [Modern] "Watch in 3D" for the demo battles and replays, the replay clock) Flythroughs (round 411, the owner): the camera flying round a battle on its own, smooth and flowing, panning
  across the field from one fight to the next (as space battles' cameras roam in some strategy games): for replays
  and the movie editor, for the demo battles on the menus, and a toggle or a key in a real battle to sit back and
  watch; its path, speed and choices settings in the seed system like the rest (fractal paths among them). (Round
  453, the owner asked if it was built: not yet; noted here since round 411. With the battle's pause and Walk about,
  it's the cinematic flow: the pause, the free camera, back to play.)
- [x] V5. (round 560: Display Settings, Demo battles) The demo's own menu (round 400, the owner): its side (half each, Humans, Martians), size, forces, base,
  map and more as rows of a menu of their own (today `[Modern] "Demo battle side"` and `"Demo battle settings"`)
- [ ] V6. Replays reskinned (round 400, the owner; round 401: a reskin pack picked for a replay, or for a mode, "watch
  it in one mode", though loose-file overrides already do it): a record played back with other models, textures and colours
  (texture packs, OBJ/glTF models), and models made for the original game working in WoW Engine and the other way
  round (MODELS.md, TEXTURES.md), so a replay is a seed for its own look too
- [ ] V4. The options and toggles counted too (round 400, the owner: "x many state space of options and toggles as
  well as difficulty"): every [Modern] switch, the difficulty, the AI's depths, the colours and the keys added as rows
  of core/StateSpace.h, so the chart and the numbers take in the configurations as well as the maps

**Quick wins** (round 398, the owner: "review all the documents for ideas ... that could be easily and quickly
implemented along the way"; a reading of the docs, each roughly under a hundred lines, done between the larger items)
- [x] Q1. The sound's four borders all scaled on larger screens, a Modern option (ODDITIES.md "sound borders") (round 405: `[Modern] "Sound borders scaled"`)
- [x] Q2. (round 560: [Modern] "Side swap" = 2) Side swap's full swap: the computer takes the side left (0e; round 406: waits on E2, the war map's computer
  player is written for one side, its research, lists and plans, so it must first be able to play either)
- [x] Q3. Clean-up buttons: the logs, the .previous files, the replays, each with a warning (C1, 13; round 398: Presets,
  Clean up the kept copies, every .previous file, checked with the agent; the replays themselves kept for now)
- [x] Q4. Restore every setting: the Colours and Keys resets joined to the chain (17a) (round 405: already so: the keys are read from the ini at each press and Restore applies the colours at once, so a reset section takes effect straight away)
- [x] Q5. CivilWar.txt `add` / `remove` lines for a sector's units and buildings (MODERN.md "civil war layout"; round
  408, tested)
- [x] Q6. A most to a group for each kind in the save editor (handling machines and diggers 4; 0n) (round 405: the kinds the original fields one at a time, `[Editor] "Most to a group of singles"`, 4)
- [x] Q7. A message on the war map after Auto Resolve saying who took the sector (TESTING.md; round 398 in)
- [x] Q8. A new construction's finishing time drawn over the war map's Build List (TESTING.md; round 408: measured and kept inside the queue panel)
- [x] Q9. "Original:" / "Custom:" in Load Game, the war map, the battle map and the skirmish summary (B1; round 409: a
  made earth's saves "Custom:" in red in its Load menu; Campaign Options, Battle Options and the skirmish's result a
  line under the heading, "Custom:" in red or "Original:", with sectors, players and computer sides, only with WoW
  Engine's options on; seen in the game at 640 x 480)
- [x] Q10. A Linux .desktop file written by the launcher at install (16) (round 405: WoWEngine.desktop beside the programs in a Linux release, made by make_release.py, finding its own folder)
- [x] Q11. A bridge broken in a battle seen broken at the next (MODERN.md, PLAN H5; round 406: in the code already, the
  battle's end handing its broken bridges to the war map, kept in .bridges; a real battle's check is left) (Round 588, V034-PLAN.md 7.1: in the code since round 406; the real battle's check split to Q11b)
- [ ] Q11b. A bridge broken in a battle seen broken at the next, checked in a real campaign: TESTING.md, the owner's pass (V034-PLAN.md 8.2)
- [x] Q12. Midnight and noon as 12am / 12pm, a Modern option off by default (ODDITIES.md; round 398: `[Modern] "12 o'clock"`)

**B. Original or custom, and kept to the original when asked** (Phase 2)
- [x] B1. "Original:" / "Custom:" everywhere, with player, bot and sector counts (7; round 409, Q9)
- [ ] B2. Defaults lead to the original (8); up to 28 bots on the original map
- [ ] B3. The original-compatible toggle in the editors (9), two original toggles (9a), the war map's size (9b, 9c)
  (round 393 in: Translate to the new format, the original's earth as a made one to start from, `shape=original`)
- [ ] B4. Viewfinders: cut or scale for the exports (10)
- [ ] B5. Export in the original's formats (11) and everything the engine writes constrainable (0l)
- [ ] B6. The soft transfer: the sector tables patched into WoW.exe (12)
- [ ] B7. A campaign made in an instant for both games (round 404, the owner; LENS.md): one button, a random campaign
  held to the original's constraints, written where both executables find it (the original's on Windows)

**C. Files, settings, menus and keys** (Phase 3, 0h)
- [ ] C0. The automatic updater, early (round 394, the owner: "integrate the automatic updater as soon as possible"):
  the launcher checks the releases, downloads and installs an update, and the HD videos (I1) and language packs
  through the same path. (Round 418, the owner: the version chain.) Built so far: each release carries PATCHNOTES.md,
  each entry headed by its zip, round and version; WOWENGINE_UPDATE is the round, checked by a test against the
  newest entry and SIEVE-UPDATES.md; each round's commit is "Round NNN: ...". To come, in this order:
  - [x] C0a. The launcher's Patch notes page: the notes it shipped with, the newest first, readable in the launcher
    (round 419: Options, Patch notes; and Options, The manual (the PDF the install laid out) and Guides and help,
    every guide the release carries, each opened in the system's own viewer)
  - [x] C0e. A release extracted over an older install brings it up to date by itself (round 420, the owner): the
    launcher sees the update number change ([Launcher] "Installed update"), merges the game's text and extras (as at
    every start), the game adds each new setting to WoWRevived.ini, and the screen says what was done; no disc needed.
    Install again or repair (Options): the install over a game copies only what's missing (a file at its disc's size
    kept, a track ripped whole kept), so an .iso install given the .bin/.cue images or the discs gains its music; any
    later update needing something from the discs is mended the same way
  - [x] C0f. The language changed from the launcher (round 421, the owner): Options, Language, the five releases'
    text (WoWRevived's TEXT files, kept with the release now) put in at once; the speech, briefings and movies from
    that language's discs through Install again. (Round 422, the owner: "make sure each update only the sfx, text and
    movies as per necessary":) a disc of another release now writes only the files that differ from the install's,
    compared byte for byte as they're read (whichever files the releases don't share: text, speech, sounds, movies,
    and the music if it differs), everything else left untouched; the launcher lists what changed
    (DAT\WoWLauncher-language.txt). Which files differ between the five releases is still to be confirmed from their
    discs (only the Italian install is here)
  - [ ] C0i. The HD movies (round 422, the owner; to talk over once this round is done): WoWRevived's upscaled movies
    for all five languages uploaded as a release of their own on GitHub (a loose release, beside the game's), the
    launcher downloading them with one click or a tick ("the original WoWRevived movie upscales"), as the mod launcher
    does for mods; and from that, a platform for the movies' variants: scales, resolutions, upscales, downscales and
    mishaps, each a branch with its parent (METADATA.md), the same state space as everything else. (Round 426, how,
    for now: the movies are .mp4 files beside the .smk in FMV, FMV-Human and FMV-Martian, which both executables play
    from the game's folder; one GitHub release of their own (a tag such as hd-movies-1) holding a zip for each set
    of movies that differs (the language versions whose timing differs, each zip laid out as the game's folders,
    plus one of the movies every language shares, if they can be told apart), each under GitHub's 2 GB a file;
    players extract the one for their language over the game until the updater fetches it by the install's
    language. Round 435: live, the owner's release github.com/Thor110/WoWRevived/releases/tag/loose, its five zips
    (WoWRevived-<Language>-v1.1.3.zip, about 595 MB, FMV, FMV-Human and FMV-Martian at the top, the eight .mp4 named
    as the .smk, 1920x1080 H.264 at 25 frames a second) in HD-MOVIES.txt; each zip's directory read from GitHub with
    ranged requests, and the Italian one fetched and unpacked in full by the launcher. Round 427: the owner has the
    five zips ready (FMV, FMV-Human, FMV-Martian with the .mp4 beside each
    .smk); the launcher's Install again or repair offers to remove the .smk the HD movies replace, Install again
    putting them back; README-FAQ says how. (Round 428-429, the owner:) each zip the three FMV folders at its top,
    for extracting straight over the game; when the updater fetches them it picks the zip by the release the
    install's speech and movies came from ([WoW Engine] "Human disc language", which the installer writes, the text's
    "Language" only standing in where an older install has none), so a region gets its own timings. (Round 430:
    built in the launcher: HD-MOVIES.txt beside it holds each region's link (the owner fills them in as the zips go
    up; an update may bring a newer list, and every older zip stays reachable, versions kept as everything else is);
    Install again or repair offers "Download the HD movies (<region>, about 800 MB)" while they aren't in, with a bar,
    the MB done of the whole, the speed and the time left; curl fetches it (Windows 10 and later, macOS, Linux), only
    the three FMV folders are taken out (a folder above them in the zip is read the same; each file's CRC checked,
    written beside its place and moved in whole), the zip removed, then the .smk clean-up offered; WoWLauncher
    --get-hd-movies does it from a script. Tried on a local server with both layouts. Still to come (the owner,
    round 430): the same from the game itself (a Game Options row starting the launcher's fetch, or the engine's own
    once the updater is shared code), and from the new WoW Viewer; updating in the game and restarting into the new
    version, the saves and their state carried across (C0b-C0d)) Still to try on Windows: the original WoW.exe with a .smk removed (the
    DLL plays the .mp4 by name, but whether WoW.exe looks for the .smk first isn't known))
  - [ ] C0k. Every language, later (round 422, the owner: "record this process for the pdfs ... prepare a series of
    tests and routine to create at least the text and manuals for all spoken and or written languages ... a super
    future thing for now just the base five languages but planning the systems and hooks for future infinite"): the
    manual process is written down (tools/manual/README.md) so it runs for any language: OCR plan once, a translation
    per language (plans with html), a check of every page (nothing English left, nothing overflowing), the PDF built;
    the same for the game's text (TEXT.ojd through the language packs, C0g) and the engine's strings (EngineText). Hooks
    kept open: the language list isn't fixed to five anywhere new (round 427: WoWViewer's text editor, which edits
    TEXT.ojd's strings in place, filtered by side, as the layer for translations; it can't add strings yet, so a
    writer that keeps every record and can add them (FORMATS.md gap 1) comes first, then translation and encoding
    run through it automatically) (the launcher's Language list and the packs read
    what's there); translations need only be functional, made better by players later
    (Round 422, the owner:) the missing scans are temporarily resolved by the remakes and otherwise unresolvable (the
    README keeps asking for real ones), so every other language's manual has to be made, automatically or by hand or
    both, even, for the fun of the automation, as far as Egyptian hieroglyphs; in the long run language conversion is
    meant to be an automated process for all of the sieve and its games (the original games, the sieve's own, or
    both): a far-future aim, the hooks for it kept open meanwhile
    (Round 612, the owner: "note that one of the last / far future jobs to do is to automate translation to new languages ... at the very least for the text to start with and VOX after that if possible"; Russian asked for by a player, the original's music fix having been a Russian patch;
    "one of the users is also Greek, so put Greek as planned first, Russian as second, then third is all known and spoken languages for the fun of it".) One of the last jobs: automated translation, the text first (TEXT.ojd's lines, the engine's strings, the
    manuals), the VOX after it if it can be done. The order: **Greek** first, **Russian** second, then every known
    written and spoken language, for the fun of it.
  - [ ] C0j. Custom Campaigns and mods as one (round 422, the owner; to talk over): they have much in common (a
    folder of files that changes the game); one menu for both, and one way to load either, a command naming the file
    or folder (as `--mod` does), whatever each needs found in it; ties in with U2 (menus a mod lays out)
  - [ ] C0g. Languages beyond the five (round 421, the owner): translations made by players, supplied through GitHub
    and WoWRevived and offered by the launcher (the language packs, I1)
  - [x] C0h. The manuals (round 421, the owner): the German and Spanish manuals were never scanned; remade from the
    English scan instead, its pages' text recognised (OCR, tesseract), translated and set over the scan in the
    original's type (URW Bookman, the free twin of ITC Bookman, matched page against page), the pictures and page
    numbers kept; the French and Italian ones from their discs checked against it; each replaced by a real scan if one
    is ever given (the launcher asks for them). Pilot: page 5 in both languages. Then all of it, page by page; a
    footnote or highlight in the trailer (real and remade manuals, the five languages). (Round 421, the owner:) the
    manuals previewed in the game too (a page of Game Options turning the PDF's pages, if it can be done well); and
    some of what they say is out of date (the game changed after they were printed): an errata page beside each,
    kept as the game and the engine change
    (Round 422, the in-game viewer, how:) the manuals' pages shipped as pictures (made by the same tools, 51 a
    language, ~10-20 MB each, perhaps an optional download like the HD movies) and shown with the engine's own PNG
    reader on a page of Game Options (next, previous, page number, wheel, zoom to fit); not a PDF library in the
    engine (PDFium heavy to build everywhere, MuPDF's AGPL); after the release unless wanted sooner
    (Round 422, the owner:) one page at a time at small resolutions, two side by side (as the printed booklet
    opens) at wide ones, and the pages kept in order either way: the scan's pages are single (near square, each a
    slightly different size, so each fitted to its half), but page 1 is the cover's whole spread (back and front),
    which is cut in two (front first, back last) when the pictures are made, or split by the viewer as it shows it;
    with this the game supports the main languages and reaches its documents without fuss (Round 588, V034-PLAN.md 7.1: the pilot and the way done; the manuals themselves are 7.4, split to C0h2)
  - [ ] C0h2. The remade German and Spanish manuals, page by page, and the in-game viewer's pages: V034-PLAN.md 7.4
  - [ ] C0l. A library of documents (round 422, the owner: "here is the original, here is the new, here are strange
    guides and scenarios or mods"): one shelf, in the launcher and the in-game viewer alike, with the original
    manuals (scans and remakes, marked which), a new manual for the game as it is now (the engine's features, the
    errata folded in), and the rest beside them: guides, strange scenarios, mods' own documents, players' own; each
    with its kind, language and what it's for (the .meta of METADATA.md), the launcher's Guides list grown into it
  - C0b. The updater: the GitHub releases listed (their tags v0.x.y, each with its notes), the newer ones offered,
    downloaded and installed with the files replaced kept as .previous
    (Round 557, the owner: "leave it as it is for now, I guess one system to begin with is better but we'll make it
    flow later with full versions available as their own zips and eventually the whole state space and all git
    commits and flows or versions as a node graph or tree") the release's resources folder (language texts, manuals,
    the original's files) stays until this downloader carries them; full versions stay offered as their own zips
    beside it, and the versions, commits and their crossovers are shown as a graph or tree (C0c-C0d)
    (Round 422, the owner: the languages' files, manuals and movies needn't all go with the release.) Content in
    three ways, any of them: in the release (as the manuals are now, ~12 MB each), in the repository fetched by the
    launcher at install or on a tick (language packs, the other manuals, the in-game viewer's pages), or a download of
    its own (the HD movies, C0i); the same downloader and patcher for all, so the release can slim down once it works
    (Round 423, the owner:) written to be carried across to the owner's other SDL3 projects (Sieve, ALTEngine): the
    updater kept apart from the game (its own source files, no game headers; the repository, tags and file list as
    settings), so the same routine updates, patches and steps through versions in each of them
    (Round 423, the owner:) after v0.3.3 it's switched on and off for testing ([Launcher] "Automatic updates", off
    until it's proven; a test channel pointing at a draft or a fork), and it only ever touches the files it's told to:
    each release names its files and their hashes (a manifest), the updater replaces exactly those, keeps the old as
    .previous, and never touches saves, the ini's own values, mods or the player's files
  - C0c. Any version: an earlier release chosen and installed as well as a newer one, so the project's versions are
    one more space to move through (saves and records name the update they were made with, so each knows its own)
  - C0d. The versions mapped to git: each release tagged at its commit (the workflow's draft does), each round's
    commit named for it, so a version, its zip, its notes and its commit are found from one another, from the
    launcher too. (Round 421, the owner:) in the end one dropdown in the launcher choosing any commit far enough on
    to be compatible (or made so by a hook), its patch notes beside it; the notes the early versions never had
    rebuilt from their commits and the delivery log (SIEVE-UPDATES.md, DISCORD.md, FINAL.md)
- [x] C1. Clean-up buttons and .previous files (13; round 398, Q3)
- [ ] C2. Saves tied to what they were made on (14)
- [ ] C3. The ini generated, not shipped (15); Restore defaults in chains finished (17a)
- [ ] C4. Menus as data (17d); keys and buttons from mods and scripts (17c, 0h)
- [ ] C4c. One control room for every option (round 447, the owner: "preset range sliders for all the options ... in
  one interface ... one extra pause type menu that controls them all during editing and can also constrain the
  battle and warmaps accordingly, ie all menus in all menus and all editable options"): every setting and seed key
  in one menu, each a slider over its range (or a range of it: O7g's preset ranges), reachable from the pause menu
  while editing or playing, its constraints applied to the war map and battle map made from it; built on menus as
  data (C4), so every menu holds every other and scripts (SCRIPTING.md) and mods hook in the same way
- [ ] C4b. (Round 442: designed in docs/SCRIPTING.md, objectives, markers, rules and repeats, built in six stages
  after v0.3.3.) A scripting language of the engine's own (round 441, the owner: "a repeating programming math language built
  into the engine for scripting ... series of fractals and combos of model fractal combos", "planned and partially
  implemented, no?"): planned, not built. What there is: the seed line (a language of keys that makes every earth and
  skirmish, core/SeedKeys.h), fractals as a key and a tool (197 templates, FRACTALS.md), the hooks (HOOKS.md), the
  screenshot key scripts and --agent; still to come, one small language over them that repeats and combines (a
  fractal of fractals, a model of models), every script a seed of the state space

**D. Made maps that look made by hand** (Phase 4, 42)
- [ ] D1. Catalogue the original battle maps (17)
- [ ] D2. Made battle maps with roads, towns and scenery (18); roads as the generator's guide (42); round 398, the
  owner: road generation, house layouts along the roads and street lamps along them, each a setting kept in the seed
  and drawn on by the editor's brushes (A6), the original maps' catalogue (D1) their guide. (Round 439, the owner:
  "those maps look very strange" and "make sure they can traverse the new terrain": the arena on made land, six seeds
  against the original's land, found units stranded; made land now keeps the borrowed map's sea and is joined into
  one piece a vehicle can cross. Still to do: scenery (made land has no trees or buildings), its ground painted to
  follow the new hills (the borrowed map's painting is laid at an offset, so its fields and roads cross them), ramps
  long enough to climb into a plateau the cliffs wall in, and one seed (BAK6-TB3X-VXT3-Y, sector 17) still a
  standoff on made land where the original's is decided; made battle maps stay experimental, off by default)
  (Rounds 534-537: scenery kept, the ground draped, laid out as the original's, slopes measured as its own; no walled
  pockets left and the standoff seed decided. Still to do: roads, houses and lamps from the seed.)
- [ ] D3. Fractals as a toggle and a tool everywhere (22)
- [ ] D4. Styles and mash-ups (19); skirmish bases (20); the fairness check (21)
- [ ] D5. Battle maps extended at their edges (23)

**E. More sides, more sectors** (Phase 5, 0f, 0i, 0j)
- [ ] E1. Sectors past 30, to 999 (25); sector names (26)
- [ ] E2. Factions and players by count (27); bots scalable and hookable (27a)
- [ ] E3. Units and build lists across the sides (29a); units that absorb units (0j)
- [ ] E3b. Eras (round 440, the owner: "eras for modern or ancient or normal era tripods vs humans ... wagons with
  horses and trebuchets or medieval machinery"): each era a set of factions with its own units, made as WoW Engine
  makes models (OBJ/glTF, MODELS.md) and given OBJ.ojd records (F1, F0's limits); the 1898 era the original's. Where
  it stands: the engine has the original's two factions, each split into two sides by the civil wars (core/Campaign
  .h's side and faction model), with units, colours and research per side; more factions by count (E2) and new unit
  types beyond OBJ.ojd's records are still to come
- (Round 442, the owner:) every faction's eras with their own simple units, variants and research added through the
  mods, as the made factions grow (E2): a unit a model and an OBJ.ojd record, a research item a record and a page
  (Research::Load reads old saves across a grown tree, round 438)
- [ ] E3c. An era as a demo mod for the original executable (round 440, the owner: "a demo mod for porting or
  converting to use with the original executable using the original model and animation systems"): one era's units
  packed into the original's own formats (WOF/IOB models, OBJ.ojd records within its limits, SPR counters), so
  WoW.exe plays them in place of the 1898 units; in WoW Engine, the same era beside the others and many factions
- [ ] E4. The network game's rest (28); network play reads ownership only (0f)
- [ ] E5. Crowded battles faster (29); formations and ways to move (0i)
- [ ] E7. Skirmishes as a full RTS (round 419, the owner: "the battlemap game or systems are much more scalable
  towards proper rts and the warmap could become option realtime setting for the multiplayer"): skirmish maps made or
  tuned for both HQs on one battle map (each side's full base and strong forces, a fair fight from both ends), up to
  four players or more where it works; super-huge battle maps and war maps by the settings (E6's scales, X9's
  extended edges); the war map in real time as a multiplayer option (beside N2's live battle maps); every choice a
  setting in the seed line, so each way to play is a point of the state space
- [x] E6. Scales (round 406, the owner: "a scale system for how big individual sectors maps are and the general unit
  numbers or build numbers per individual group ... building larger units to begin with", every one a setting, off
  until found, the one switch turning everything on or off): round 406 in, `[Modern] "Units to a built group"` (a
  factory's groups that many battle units, 1-256; never in a network game); next a sector's battle map size scaled
  (round 407, the owner: a scale in the seed for the size of each sector's map; today a made map takes the size of the
  original map it borrows, so its entry points and sites keep their scale: scaling it scales those too, with X9),
  the war map's own groups and a start's forces scaled, groups joining into one (0j) (Round 588, V034-PLAN.md 7.1: done: "Units to a built group" (406), a sector's battle map size scaled (mapscale=, round 567; mapgrow=, round 570); the war map's own groups split to E6b)
- [ ] E6b. The war map's own groups and a start's forces scaled, groups joining into one (0j): after the release, the owner's call

**F. The computer player, tests and mods** (Phase 6, 0m)
- [ ] F1. WoW Engine's own AI stronger (30); agents in every mode (31); the cleanups left (32)
- [ ] F2. Moddable AI.ojd, OBJ.ojd and TEXT.ojd in five languages (34); the research first (round 394): what the .ojd
  files can hold and where the engine's limits really are in them; the original form of every language's files
  recorded (the five releases the README lists on archive.org), so each can be put back exactly
- [ ] F3. Mods packaged and shared, a leaderboard (29b); maps as Sieve's state space (0m)
- [ ] F4. Customisable factions (round 395): made by players, downloaded and played, each marked whether the original
  engine can play it; where not, why, and help converting it (models, animations, buildings, abilities)
- [ ] F5. The formats probed (round 395): the model, animation, building and ability formats, the cut abilities; the
  sprite files' unused right-click menus and editor boxes found, read out and repurposed for the editors' tools and
  the maps' right-click menus where there's room
- [ ] F7. The .raw images and the effects mapped (round 401, LENS.md "The finest tip"): the seven .raw files'
  cells, palettes and uses read out in full; OBJ.ojd's effect records (lifetimes, sprites, parts) listed with their
  ranges; what the original accepts of new ones found by test. The owner, round 401, in their words: "it is a
  particle simulation or effects system and as such has its own near infinite state space, potential for different
  coloured lasers, bullets and a dynamic or modular expandable system where new research options and types of
  ammunition or special units and buildings can be scripted in or added in or toggle in to any game mode" (only some
  of its limits are in OBJ.ojd: where the rest live is part of the mapping)
- [x] F6. The three lenses mapped (round 395, LENS.md "Three lenses"; round 397 in: the chart of the first two,
  docs/statespace/chart.svg, and both numbers written out in full, STATESPACE.md "The chart"): the state space drawn as one figure, the
  original's limits and WoW Engine's on every axis; how far the original goes on its own files (the .ojd fixes and
  bonuses it already supports), found by test (Round 588, V034-PLAN.md 7.1: the chart and both numbers done; the test against WoW.exe split to F6b)
- [ ] F6b. How far the original goes on its own files (the .ojd fixes and bonuses it already takes), found by test in WoW.exe on Windows: the owner's, with F1b

**G. Living borders** (Phase 6b)
- [ ] G1. Territory over time (39b); living borders (40); moving capitals (41)

**H. 3D and first person** (Phases 6b and 6c)
- [ ] H1. The BSP buildings drawn, double-sided (43, 45); snapping back to the original (48). (Round 430, the owner:)
  the 3D toggle and the original's ways as one set of choices to switch between, and free control of the battle map's
  view whatever the models are: turn, pan and tilt even with the 3D models off and the BSPs incomplete (the
  missing faces shown as they are, mirrored where the model is symmetric, or the pictures kept facing the camera).
  What's there now: zoom (+, -, the wheel, R) and Walk about's paused first-person view (F8), which turns and flies
  through the battle in 3D; the view turned in a running battle isn't built yet. (Round 452, the owner asked: not
  yet. Walk about draws the field as flat cut-outs; the BSP buildings as 3D meshes (45) and the view turned in a
  running battle are both still to do.) (Round 453, the owner: "the BSP viewer is meant to be a toggle on option, as
  always and kind of a free camera with the pause, but one could also toggle it on or off and go directly back to
  gameplay"; "if the right scale can be found, which is the scale it is rendered at already, ... we can make it all
  look right maybe ... use it as a space to map out what would need to be made and ... view what is missing from as
  a level viewer") The BSP view an option, off by default: the battle paused and a free camera over the buildings
  as 3D at the game's own scale, a key back to play at once; doubling as a level viewer that shows what's missing
  (faces, walls, models never made), a checklist for H3.
- [ ] H2. A unit played in first person (46); the tripod HUD (47)
- [ ] H3. A simple model editor, the missing walls (44)

**I. The release** (Phase 7)
- [x] I1. The HD videos downloaded by the launcher (38a; the owner uploads them first; round 430: built, C0i, the links
  to come in HD-MOVIES.txt); and language packs (round
  394): each language's voices, text and movies a pack, with a backup pack of the original's, so the five languages
  swap in and out and back (separate files per language, through the updater, C0) (Round 588, V034-PLAN.md 7.1: built (round 430, C0i); the links and the language packs split to I1b)
- [ ] I1b. The HD videos' links in HD-MOVIES.txt once the owner uploads them; language packs, each language's voices, text and movies, swapped through the updater (C0): after the release
- [x] I0. Releases from the builds (round 405, the owner): the workflow's "Run workflow" with "release" ticked makes a
  draft release v<version> of the three builds and the patch notes, refusing a version that has one already (so the
  numbers never leap forward); the owner checks and publishes. Only Windows' carries WoW_patched.exe. (Round 588, V034-PLAN.md 7.1: built (round 405); first used for v0.3.4 at V034-PLAN.md 8.3)
- [ ] I2. Bug sweeps (round 396, the owner: "do some bug sweeps"): every mode played through by the agents, every
  menu at 640 x 480 in the five languages, the logs read for warnings; then R0, one last look through everything
  (37); the release (38, the owner)
- [ ] I3. After the release (round 396, the owner): the trailer, mid-length, made from a planned series of skirmish
  simulations and footage captured automatically (TRAILER.md "The next trailer's shots")

**K2. Factions as plug-ins** (round 452, the owner, far future: "line up the ojd / faction system in such a way we
can separate the base engine from itself and factions become a plug and play type system where any faction can
take almost any old spot unless scripted campaigns require specific units that only belong to specific factions via
specific research trees ... Load factions from the games you own and play them like this in many different ways ...
a state space that can flatten all multiverses down into this game's engine systems")
- [ ] K2a. The engine apart from its two factions: everything that says Human or Martian (the OJD tables, the
  research trees, the pictures, sounds and texts, the AI's build lists) read from a faction's own package, so a
  faction is a folder a mod adds; the engine's rules (one ruleset, the state space's bounds) the same for every one.
  The civil wars and the side/faction split (round 236 on) are the first step already taken: a side is a slot, a
  faction what fills it.
- [ ] K2b. Any faction in any slot: a skirmish, a Multiverse earth or a network match picks a faction per side from
  those installed; a scripted campaign names the factions (or units and research trees) it needs, and only those
  fill its slots.
- [ ] K2c. Factions converted from other games the player owns, "flat packed" to this engine's ruleset (one or two
  games may fit as they are; others converted down): an importer per game, reading the player's own files, never
  shipping theirs.
- [ ] K2d. The state space widened to count factions: units, research and designed units bounded by the ruleset and
  the map sizes (STATESPACE.md), every installed faction a dimension of it.
- Commercial note (the owner's thought, nothing decided): a game tool that loads factions from games the player
  owns; rights, licences and what may be sold are the owner's to settle first.

**K3. The game scaled through every way of drawing** (round 454, the owner, far future: "extend this all through the
sieve engine or in a similar fashion such that the game can scale through pixels, voxels, tris, quads, nurbs and more,
plus dlss5"): the same game drawn at whatever level the machine and the player choose, the original's sprites to
voxels, triangles, quads and NURBS surfaces, with upscaling (DLSS 5 and its kind) on top; the Sieve engine's idea of
one game through many forms carried to the drawing.

**K4. The original executable hooked to take more than 30 sectors** (round 454, the owner, far future: "eventually
maybe the original engine can be hooked to accept more sectors anyway"): after A12 in this engine, with J's hooks.

**K6. Every scale on one ladder** (round 456, the owner: "with the sector to factor to economy to era to multiverse
scales we will have a true infinite of sorts, plus a way to simulate all things within this and in theory other
engines"): a sector, a faction, its economy, an era, the multiverse, each a layer the next holds, simulated or summed
as needed; with K5 for other engines. V034-PLAN.md "Far future".

**K7. A port to the PS1, one of the very lasts** (round 475, the owner: "a super far future idea for noting could be
porting this to the PS1 through the various new PS1 dev kits and engines if possible, the kind of thing at the very end
of the list alongside a few other very lasts"): through the homebrew PS1 SDKs and engines, the engine cut to the
console's memory, its drawing and its CD. V034-PLAN.md "Far future".

**K5. One engine to every engine: a translation database, codename Game Hook** (round 455, the owner: "could call it
Game Hook as a codename the system that converts engines"; it grows out of HOOKS.md's Game Hooks files; the owner, far future: "taking the map and
topological state space to game engine generation in such a path that it removes itself from the game and people
build crazy wacky layers to it, it could almost plug in to sieve as well in a chain, to theoretically convert all games
to all games, so you could plug in half life 2 and through a premade conversion chain get half life 2 factions, but the
list of what files to use for what in what ways would all have to be manually crafted"; "the end result would [be] a
game like the war of the worlds and infinite sector generation tiling with infinite factions that could get premade
flows for what models and animations and resources to use for what things plus all the file format specs and
conversion tools etc"; "Game Engine : Game Engine Translation Database for all engines and modes and menus and settings
to freely flow between all game engines at their absolute top performance"). What it stands on already: the seed line
and records (a game as text), the hooks' manifests (HOOKS.md), the formats written down (FORMATS.md), the drawing as
scripts (round 455), factions as plug-ins (K2) and the Sieve's chains. What it would need, in order:
- [ ] K5a. A role list: every kind of thing a game is made of (a unit's model, its animations, its sounds, its stats,
  a building, a map's tiles, a menu, a setting), one name each, the engine reading everything through it
- [ ] K5b. A game's map onto it, made by hand as the owner says: for each game, which of its files fill which role
  and how (the converters per format; WoW's own first, as the worked example)
- [ ] K5c. Rules translated: what a unit does in its own game said in this engine's terms (an FPS's soldier has no
  war map stats; someone decides them), kept beside the map so each game's flow is a file anyone can change
- [ ] K5d. Chains: one game's map feeding another's, through the Sieve where it fits
- Notes: only files the player owns, never shipped; each game's licence decides what may be shared (a map of roles
  holds no game's data, so maps can be shared); "absolute top performance" is per engine: each keeps its own fastest
  way, the database only says what's what.

**J. The original executable too** (Phase 8, for later and for fun)
- [x] J1. The launcher side by side, replacing the old one on Windows (49; round 399 in: the launcher's Options page,
  its first row which executable Start starts, WoW Engine or WoWRevived's patched WoW.exe, Windows only, packaged in
  resources/original for the Windows release; next: more pages of options in the old launcher's order (its Advanced
  Settings, now ini lines), WoWRevived's DLLs beside the exe; round 412: the two DLLs built by the workflow and
  copied in with it) (Round 588, V034-PLAN.md 7.1: the Options page and the DLLs done; the old launcher's other pages split to J1b)
- [x] J1b. (Done round 623, Phase O: WoWLauncher's page of the original game's options and its Advanced page.) The old launcher's Advanced Settings as pages of the new one, in its order (each an ini line and most a menu row already): after the release, or left to the menus
- [x] J1a. The original's movies (round 412; round 413 in: the second way, the owner's: the Windows install keeps the
  disc's WinSys/SMACKW32.DLL as smackw32_original.dll, the launcher keeps a root one the same way, and Smackw32 hands
  any movie with no .mp4 to it, the calls on its handle and the set-up calls going to it too; built by the workflow,
  to be tried on Windows; where the disc keeps the DLL to be checked on the images). WoWRevived's Smackw32.dll plays no .smk; it plays each movie's .mp4 from
  FMV-Human or FMV-Martian (TITLE and RAGELOGO from FMV), as WoWRevived's installer lays them out. An install made by
  WoWLauncher has only the discs' .smk, so the original executable would show no movies. Either the launcher lays the
  .mp4 files out when the original is chosen (the HD videos, 38a), or Smackw32 falls back to the disc's own Smacker
  library (kept as SMACKW32.DLL.previous) for a movie with no .mp4: to be decided and tried on Windows (Round 588, V034-PLAN.md 7.1: built by the workflow (round 413); the Windows trial split to J1a2)
- [ ] J1a2. The original's movies through Smackw32 tried on Windows (.mp4, or the disc's Smacker library for a movie without one): the owner's pass, V034-PLAN.md 8.2
- [ ] J1e. The original started right (round 416, the owner: "a tickbox and comparison tool for the new engine"):
  the launcher names the disc marker for the side (Human.cd or MARTIAN.cd) before starting WoW_patched.exe, and
  (round 416) makes it when WoWLauncher's own install left both off, so either Start button starts the original as
  that side; both read the same WoWRevived.ini, its language too (the DLLs read [WoW Engine] "Language", round 416);
  still to do: before starting it, the saves the original would load checked
  (WoWEngine --check-save: groups past its limits, made earths, which live in GameSave and it never sees), any it
  can't play named and kept out of its way; its screen settings (cnc-ddraw's scaling, J1b) set for it; tried on Windows
  (round 623: the screen settings done, ddraw.ini's width and height for sizes past 1920 x 1080 and Full screen;
  the saves' check and the Windows trial still to do)
- [x] J1f. The original's screen backgrounds (round 420, the owner: "make sure the launcher and old engines wowrevived
  inis are compatible ... the sub folders of the dat"): WoWRevived.ini is shared safely (the original reads only its
  own sections, its values plain text in the same forms); the backgrounds for the original's [Screen] "Size" copied
  from dat\extra\<size> into DAT before it starts (the ones there kept as .previous, the copies listed in
  DAT\WoWLauncher-sizes.txt), taken out again before WoW Engine starts, by the launcher or the engine itself; the
  original's larger war maps for 1600 wide and more (WoWRevived's TEMP-/NORM- files) not done yet (round 623: done,
  the TEMP files put in as the plain names at 1600, 1680 and 1920 wide, launcher/OriginalOptions FilesForOriginal)
- [ ] J1b. The original at larger screens (round 412, the owner): cnc-ddraw's scaling never came out right; the aim is
  the engine's own way (twice the pixels or as many as fit, the HUD and the panels scaled with it), for the original
  executable too, through the injection DLL (J3) if cnc-ddraw can't
- [ ] J1c. The original's limits tried for fun (round 412, the owner): one group of 256 tripods in a sector, made by
  the save editor (past its red line), loaded by the original executable: does it load, play, or crash, and where
  (the counts to 256 as a test series, ENGINE_LIMITS.md); the injection DLL to fix what breaks
- [ ] J1d. A third icon (round 413, the owner): WoWLauncher with an icon of its own, so WoW Engine, WoWLauncher and
  WoWViewer each have theirs (wowrelay lives in tools); the original's own third icon, WOWSTART.EXE's (a tripod firing
  an orange heat ray), taken from the disc, and the choice left to the player (the icon they like, or the original's)
  (the owner: the original shipped two icons and used them so; WoWViewer's red one came from an editor icon hidden in
  the game's executables, unused until WoWRevived; now all three in use; perhaps somewhere in the interface too,
  though they're the Martians' look)
- [ ] J2. WoWViewer native (51), opening the world (52); one set of tools for both (53)
- [ ] J3. The injection DLL (50); the original at its true limits (54)

**K. Railways, at the very end** (round 394, the owner: "only note the old railway stuff as editor and you make it
at the end of everything else")
- [x] K1. (Done rounds 606-611: the Railway Platform (59) as a model the Humans build, rounds 606-607; Station
  production and Reinforcements by rail, round 608; the Matter Transfer Station restored with its own bonuses, rounds
  610-611.) The railway station as a model and a resource boost for the Humans (24): small enough to ship in an early
  release if it's ready, but last on this list. The Matter Transfer Station (122) and the Railway Platform (59) are
  the tip of the original's limits (LENS.md "The tip"): the first placeable there but doing nothing, the second
  crashing it if spawned (round 394: the save editor leaves 59 out and marks 122 red); mapped out with F2 and J3
- [ ] K2. The railway network in the editor, in steps (24a): the original maps' tracks placed, then track building,
  trains and stations (rounds 606-614: stations built and placed, the original maps' railways as data (607), made
  earths' railways between sectors, crossings and level beds (611-614); still to do: track building by hand, and
  trains)

(Round 399, the owner: every variable of the state space mapped to something that can be tweaked beside the seed,
its limits and structure shown by the space itself; the old registry settings, now ini lines both executables read,
probed for their true ranges, LENS.md "One ini for both executables".)

(Round 395, the owner: the new engine first, made ready; then back to the launcher and the rest, I and J.)

**The owner's** (whenever they come): the player's report (0c), hand checks (1), London's lorries, frames of the
original, play-tests and Windows checks (35), filming and the trailers (36).

## Phase O: the original executable from the new WoWLauncher (round 621, planned; built rounds 622-623)

The owner: "I also noticed that the new WoWLauncher doesn't offer any of the options the previous one did for when
users want to use the original executable ... So we need to plan this all carefully". Nothing here is built until
the owner has chosen. (Round 624: all of it built in rounds 622-623, as the table and O1-O6 say; only the owner's
in-play check on Windows is left, TESTING.md.)

What the old launcher (WoWLauncher/Form1.cs, Form2.cs) offered, where it kept it, and the new one today:

| Old launcher | Where (WoWRevived.ini, which the patched WoW.exe reads through RegistryRedirect) | New WoWLauncher |
|---|---|---|
| Start Human / Martian | runs WoW_patched.exe | yes ("Play with: the original game") |
| Resolution | [Screen] "Size", and the four backgrounds moved into DAT | yes, round 623 (the size, ddraw.ini's larger ones, the war map's TEMP files) |
| Full screen | "Full Screen" | yes, round 623 (when the folder has cnc-ddraw's ddraw.dll) |
| Difficulty (Easy to Extreme, Custom) | "Difficulty" and the [Tweak] values it sets | yes, round 623 (and the side's strength at each start) |
| Fog of war | [Battle] "EnableFogOfWar" | yes, round 623 |
| Enemy visible on the war map | [Debug] "Enemy Visible" | yes, round 623 |
| Music keeps playing out of focus | [Volume] "CD-Focus" | yes, round 623 |
| Enhanced Assets | 129 sprites moved between DAT and DAT-EXTRA\HD | yes, round 623 (the same [Modern] "Enhanced assets"; dat\extra\HD into DAT only while the original runs) |
| Larger Minimaps | MAPS.WoW swapped with MAPS-Larger.WoW / MAPS-Regular.WoW; 24 px counters from DAT-EXTRA\UNITS | yes, round 622 (made at twice the size; the 60 entries swapped inside MAPS.WoW) |
| Advanced (Form2) | [Tweak] max units, max boats, pod interval, AI hours, strengths; [Battle] damage divisor; [Research] open rates; turrets | yes, round 623 (its Advanced page) |
| Keyboard shortcuts | the patch DLLs' key bindings | not brought (the owner: "they were never working") |
| Tools (WoWViewer), the manual | | yes, round 623 |
| Network version | "Enable Network Version" (WoW_network.exe) | not brought (the owner: "not required") |

- [x] O1. (Done round 623. The owner: "the original game page should bring across all of the old launchers options, though the network version is not required, nor the keyboard shortcuts as they were never working.") An "Original game options" page in WoWLauncher, there when "Play with" is the original game (Windows):
  a row for each of the table's settings, written to the same WoWRevived.ini keys (many WoW Engine reads too, so
  the two stay one set of settings), fitting 640 x 480. (Round 624's check: the page is in English only, as the rest
  of WoWLauncher is; the five languages are WoW Engine's menus, not the launcher's.)
- [x] O2. (Done rounds 622-623.) The original's file swaps done as round 420's backgrounds are: put in just before WoW_patched.exe
  starts, taken out before WoW Engine starts (Enhanced Assets into DAT; the 24 px counters with the larger minimaps).
- [x] O3. (Done round 622.) The larger minimaps for the original: the 60 HMIN / MMIN entries replaced inside MAPS.WoW (unpacked and
  packed again as MapRepairs does, every other entry byte for byte) instead of WoWRevived's two whole archives; the
  regular ones put back from WoWEngine/maps (the disc's own bytes, which is what that folder is for; round 623: that
  folder is gone, so the regular ones are kept from the archive itself, or a larger one halved, LargerMinimaps.h). WoW Engine keeps
  the regular ones (its HUD scale does the job; the owner, update 226), which the loose copies in MAPS already give it.
- [x] O4. (The owner: "so go with b", round 622: made at twice the size, kept in WoWEngine/maps/extra/larger.) Where the larger minimaps come from: (a) WoWRevived's own, from its release's
  MAPS-Larger.WoW, kept in WoWEngine/maps/larger; (b) made from the regular ones at twice the size when needed
  (nothing to keep; looks as WoWRevived's appear to, doubled); (c) drawn again from each battle map's ground at
  twice the size (sharper, but not the original's look).
- [x] O5. (Done round 622.) MODERN.md's "re-encoded minimaps" corrected once O3 / O4 settle what WoWEngine/maps holds and why.
- [x] O6. (Done round 623: the owner took WoWEngine/maps away.) Then: the loose LAND22.CLS can go from a release (MapRepairs does it in MAPS.WoW for both executables).

## The guiding principle (round 394, the owner)

Every control flows naturally. Where an option or a button would make something easier, it shows itself as a gap: a
variable that can't be reached, a step that takes too long. Each is filled the same way, as a setting kept in the
seed, its default the original's. The seed's controls are to be explained, taken apart, diagnosed and understood by
the player (A5: a screen that shows a seed line key by key, what each means and its range, the original's value beside
it), as well as changed, saved and played, so that a player never knows it couldn't always be done this way. The
original's files and limits are the lens for the settings, the interface, the launcher and the conversions.

(Round 412, the owner: "every parameter that can be added should be added in theory and should become a state space,
green weed or red weed population density for civil war campaigns and more, all can be tied to the calculation and or
its own variable".) So every parameter found is added: a setting in the seed line (its default the original's), a row
of the state space count (core/StateSpace.h) or a variable of its own when it's open-ended (STATESPACE.md "Where it goes
infinite"). The first named: the red weed's density and, in the civil wars, the green weed's (P1 below).
- [x] P2. The performance review's simulation-side findings (round 424; after the release, each checked against the
  records and sweeps since they touch play): the steering's neighbour search through a bucket grid (Driving.cpp
  Gather/ObjectAt/LookAhead scan every unit and prop), the effects kept apart from the view list and sorted once a tick
  (Effects.cpp), RekeyViews' props' fog levels kept until the fog changes, an id-to-index map for units (the update
  loop's and Engage's lookups), the group icons laid out per tick not per frame, the scaled HUD's passes cut to the
  rows that changed, the ini's settings read every frame cached, and the frame not redrawn when nothing has changed
  (Round 591, V034-PLAN.md 7.2, measured with callgrind on a crowded skirmish: the view list no longer sorted whole for
  each effect, light, shell and pod added (InsertView, sorted once a tick by RekeyViews), the effects' and the units'
  lights' view objects moved in one walk a tick, the scenery in a bucket grid for ObjectAt: a crowded battle's work
  53.0 to 22.1 billion instructions, an ordinary one about four times faster, records and sweeps the same; the ini's
  per-frame reads were cached in round 431; the rest is P2b)
- [ ] P2b. The performance review's rest (split from P2, round 591): the units in a grid for ObjectAt and Gather
  (they move inside a tick, so kept as they move), a unit's model posed again only when something it's posed from has
  changed (WofInstance::Transform and Walk, now a quarter of a crowded battle), FogReveal, an id-to-index map for
  units, the group icons per tick, the scaled HUD's passes, the frame not redrawn when nothing has changed
- [x] B1. (round 595: the battles' order done: each sector the editor makes contested joins a list, fought in
  that order, the save's BTLQ block, the sector menu's Battle row, [Modern] "Battle order".) (round 594: the cause found and fixed: the original's routes hold no side, so the other side's units on a route
  came back the player's; the save's RTSD block now keeps it, SAVES.md. The Repair Workshop and the editor's battles
  were the same cause. Left: the queue of contested sectors for custom campaigns, below.) A player's report (round 592, queued after the Phase 7 rounds): "when I was using the editor to move Martian
  units about, exited the campaign and reloaded it, I suddenly somehow, gained control of those Martian units while
  still playing the Human campaign"; and (round 593, from the same report) "Human Repair Workshops actually repair the
  Martian units too." The owner: "I believe that also means that if you set up multiple battles in sectors during
  editing, none of them will actually play out when you load from the game, they will just belong to the wrong side.
  All of this stems from the same faction issue for the most part". With it, a feature for custom campaigns: "being
  able to set up a series of conflicts that could play out one after the other ... If you make a sector contested, it
  is added to the first of a list of battles to play out when you actually play the campaign."
- [x] H1. (round 594: Display Settings, Health boxes a row, 5 by default; BATTLEMAP.md "Group icons"; round 596 the war map's counters, WARMAP.md "Counter pips") Health boxes in rows (queued after the Phase 7 rounds, the owner: "when groups contain moe than 5 units, the
  health bar boxes start to overlap ... this could be easily resolved by stacking them in rows of 5 below the unit
  itself, ensuring that every health bar box is shown ... make sure that many groups and many units can scale
  vertically and horizontally according to which unit has the most health bar boxes"): every box shown, five to a row
- [ ] P1. Weed density (round 412, the owner): how thickly the red weed grows, and in the Martian civil war the
  green weed of the Martians who spare the Earth, a setting each (skirmish and Multiverse seed keys, CivilWar.txt for
  the civil wars), the original's growth the default, counted in the state space

## v0.3.4: check everything over, then build what's missing (round 453)

(Round 454: the order of work, phase by phase with a task list each, is docs/V034-PLAN.md.)

The owner: "I believe most of the stuff in the last two messages sort of exists, if not note it down for double
checking and implementation. I actually think the release was a lot more weak than it could have been given all the
new systems, so we will aim for [v0.3.4] to be much better. I need to do more testing once all of this is ready."
Each line is checked by hand in the game (and with the agent where it can) before v0.3.4, marked as it stands now:

- [ ] V34-1. The editors flow into one another: Ctrl+F1-F8 and the Editors list (built round 453, A4); from inside a
  battle map too (not yet); every editor's Escape back where it came from
- [x] V34-2. Seeds from the war map editor: the drawing's New seed (built round 453); the earth editor's N
- [ ] V34-3. Homes anywhere: on the drawing (built round 453, A7a); in a running game from the war map editor (A7b, round 483 for Multiverse games;
  not yet); undone, and recorded as replays record moves
- [ ] V34-4. Instant builds and placing in the editors: the battle map editor's U (built 395-396), the war map
  editor's Edit sector (built 351-352), instant builds (X1); dragging units and counters (A11, not yet)
- [x] V34-5. A seam brush and more brushes on the drawing (A8: the border brush, Smooth, Roughen, Coast, Mirror, the sector
  tools in, rounds 454-456; V034-PLAN.md 1.5 has what's left) (Round 588, V034-PLAN.md 7.1: done: V034-PLAN.md 1.5)
- [ ] V34-6. The editors in the game's own look, right-click tool menus with the game's icons, the main menu's
  backdrop (A9, not yet)
- [ ] V34-7. A render style button in the editors: shapes and plain colours, the real colours, shaded (A10, not yet)
- [ ] V34-8. Made earths' war map pictures from the relief, no seams, both sides' looks (O3, not yet)
- [ ] V34-9. The BSP view as an option: a free camera on the pause, a key straight back to play, a level viewer of
  what's missing (H1, not yet; Walk about, F8, is the paused 3D view there now)
- [ ] V34-10. A cinematic flythrough button in a battle (V9, not yet)
- [x] V34-11. Skirmishes with two to four bases, players or bots (28b; round 554: bases=2-4, the player and the computer's sides; players over the network not yet) (Round 588, V034-PLAN.md 7.1: done: V034-PLAN.md 5.2, round 555 players over the network)
- [ ] V34-12. Factions as plug-ins (K2): far future, not for v0.3.4
- [ ] V34-13. The owner's own testing pass once the above are in, with TESTING.md's lists brought up to date

## Phase 0: reports and quick ones (round 384)

0a. [x] **Side shortcuts**: a release has "WoW Human Game" and "WoW Martian Game" (.cmd / .command / .sh) beside
    the programs, starting WoWEngine with --human or --martian; kept after the install (WoWInstaller goes).
0b. [x] **The log says how the game started**: WoWEngine.log's "Started with:" (the command line) and "Side at the
    start:", so a report like "Start Martian Game starts a regular game" can be settled from the log.
0c. [ ] **A player's report** (round 384): Start Martian Game seemed to start the Humans' game; the engine and the
    launcher both pass and read --martian correctly here (checked), so it may be the machine (security software
    stripping the argument) or a misreading: their WoWEngine.log's two lines will say. The main menu's Custom
    Campaigns and Civil War rows are new entries the original hasn't: the "original menus only" switch (17b) hides
    them.

0d. [x] **The original's earth previewed** (9c, round 384): the earth editor shows the British Isles' 30 sectors each
    in its own colour (from the game's sector map) for a war map skirmish on the original's earth; its Sectors row
    steps between "the original's (30)" and made earths of 2-30; the Skirmish menu has its Earth row for it too.
0e. [x] **Save swap** (round 387: `[Modern] "Side swap"`, off: H in a single-player game switches the side you
    order, as the editor does, never in a network match; off by default so it can't be pressed by chance; the
    computer goes on playing its own side; a full swap, the computer taking the side left, is the next step) (round
    384, the owner): a Modern option that lets H swap sides in the middle of a single-player
    game (not only in the editor, where it already does), the computer taking over the side left; never in network
    play, as with the cheats.
0f. [ ] **Network play reads ownership only** (round 384, the owner): through a wowrelay server, each machine reads no
    other sector data than who holds each sector (so nothing can be read to cheat); a direct match sends the full
    data, as it must to stay safe.

0g. [x] **Keys, every one, paged by count** (round 385): the Keys screen built from groups (war map, battle map,
    battle map editor, war map editor), nine rows a page, as many pages as keys; the editors' keys bindable; mouse
    middle and side buttons and game pad buttons bindable as keys.
0h. [ ] **Keys from mods and scripts** (round 385, the owner): a mod's or a script's own key groups (a keys file in
    the mod, read into the same tables), shown on their own pages and bound the same way.
0i. [ ] **Formations and ways to move** (round 385, the owner; a Modern Gameplay option): formation keys, units with
    their own formations and ways to walk and attack.
0k. [x] **Groups kept to the original's sizes** (round 386): the save bridge splits a group past 5 units into
    groups of 5 for the original, forces kept (`--convert-save --group-most n`; SAVES.md). Next: route objects, and
    WoWRevived's C# launcher calling the bridge before it starts the original.
0n. [x] **The save editor's group lens** (round 387): a unit's row shows its group's size, red past the original's
    most (`[Editor] "Most to a group"`, 8); its menu makes the group one larger or smaller (1-256, the save's own
    bound), past the most saying the original would crash there, saved as asked. Next: a most for each kind
    (handling machines and diggers 4, buildings), the battle map's own placement and the .nsb limits the same way.
0l. [ ] **Everything the engine writes constrainable to the original** (round 386, the owner): saves (in: groups),
    maps, mini-maps, battle maps (in: the pack), war maps (the exe patch, 12), all held to the original's 30 sectors,
    British Isles size and limits when asked; one install able to start the original WoW.exe (patched, WoWRevived's)
    beside the engine, so anything made can be tried in both.
0m. [ ] **Maps as Sieve's state space too** (round 386, the owner): the map formats and their limits a dimension Sieve
    can walk (the two-way hook: WoW Engine took Sieve's fractals; Sieve takes WoW Engine's maps), through HOOKS.md.
0j. [ ] **Units that absorb units** (round 385, the owner; a mod or an option): a unit taking in others of its type,
    two tripods of three becoming one of six, up to 256 in a group, the original save format's own bound (one lead and
    255 parts: the original game would crash on it, the format holds it); the save checker to warn of such a save
    for the original and mend it where it can.


## Phase 1: the editors finished and checked (the map editor suite)

(Round 485, a player's report, done: WoWRevived.ini written as live lines; DECISIONS.md round 485.)
(Round 528: the Text colours page and the Made earths' look page (3.3c, AX2 in part).)
(Round 527: the colour brush on made earths, tint= in the seed line (3.3b).)
(Round 526: the relief look's settings and each side's colours file (3.3a).)
(Round 525: rivers on made earths from the relief (3.1b).)
(Round 524: 3.1a made earths painted from their relief; Phase 3 amended, 3.5 the real world at the original's scale.)
(Round 523: Phase 3 laid out in V034-PLAN.md, nine steps in order.)
(Round 522: the state browser in the game, [Editor] "State browser" (2.11 done).)
(Round 521: the research in the state browser, items' state and hours settable (2.11 continues).)
(Round 520: the state browser begun, core/StateBrowser, --state [--set path=value --out file] (2.11 continues).)
(Round 519: the Load lists sorted, [Modern] "Sort saves" (2.15 done).)
(Round 518: saves scanned, fixed and sorted, core/SaveSort, --scan-saves [--fix] (2.15 part one; the Load lists next).)
(Round 517: each save block's own version, core/SaveBlocks, --check-save (2.16 done).)
(Round 516: the original's limits measured, ENGINE_LIMITS.md, core/OriginalLimits.h, wowdump --limits (2.19 done).)
(Round 515: the Build List sprites' frames listed by use, wowdump --icon-frames (2.18 done; the icon passes finished).)
(Round 514: scenery in the editor's Build Lists, every type placeable with its icon (2.21 done).)
(Round 513: both sides' Build Lists in play, [Modern] "Both sides' Build Lists" (2.25 done).)
(Round 512: made icons for every type without one, --make-icons and [Modern] "Made icons" (2.20 done).)
(Round 511: the original earth with its homes moved, homes=H:M, the capitals fitted to the ground (2.17 done).)
(Round 510: Map preview on the Skirmish menus, [Modern] "Map preview" (2.12 done).)
(Round 509: neutral sectors in random campaigns, neutral= and More choices' row (2.13 done).)
(Round 508: seed chains, Next in the chain, Add to my chain (2.6 done).)
(Round 507: saved seeds in every seed box, Ctrl+L (2.6's first half); the owner's note on neutral sectors for 2.13.)
(Round 506: [Editor] "Full window", the menu-built editors on the whole window (2.8 done).)
(Round 505: the HUD's pieces movable, a mod's layout.txt and [Layout] (2.9 done).)
(Round 504: [Modern] "Menu layout", every menu mirrored / flipped (2.9).)
(Round 503: the drawing's Mirror / Flip layout in the earth editor and Reshape by points (2.9).)
(Round 502: [Modern] "HUD layout", the maps' panels mirrored and flipped (2.9).)
(Round 501: the themed Editors list on the sepia title picture with the Rage logo (2.4 done).)
(Round 500: the tool menu in Reshape by points too, one shared piece (2.4's tool menus done).)
(Round 499: the drawing's right-click tool menu in the game's popup plates, Shift + right click or the Menu key (2.4).)
(Round 498: Reshape by points and the earth editor's preview in the side's look ([Editor] Theme, T); 2.18 a
far-future tidy, the icon passes ordered 2.20, 2.25, 2.21, 2.18.)
(Round 497: play's placement hologram, [Modern] "Placement hologram" (2.10 finished). To look at: in the Martian base
of skirmish seed 4F2A-91C3-0000-1 (sector 19), every open spot tried came out red for placement; check against the
original.)
(Round 496: the drawing in the side's own look, [Editor] Theme / T (2.4 begun).)
(Round 495: the war map's own look as the earth editors' third view (2.3); Ctrl+Tab cycles the editors (2.8).)
(Round 494: Phase 2 begun: the editors' hand checks in TESTING.md (2.7); E opens Edit sector; walk-about keys fixed in the battle map editor.)
(Round 493: exports for the original warn first, one plain line, chosen again to go ahead; Phase 2 laid out in order, 2.2 found done.)
(Round 492: 1.10, more than 30 sectors: up to 50, warned once at 30, the save's own SCTN block for 31 on; Phase 1 done.)
(Round 491: 1.7j's TEXT, OBJ and SFX editors, Ctrl+F8-F10, on one .ojd core; replays keep their data line and save nothing while playing.)
(Round 490: 1.7j's AI editor, Ctrl+F7, AI.ojd explained and edited, kept to the original by default; the OJD editor left.)
(Round 489: 1.7j's text, T over the battle map editor's battle; the AI and OJD editors from WoW Viewer left.)
(Round 488: 1.7j's AI tables, A over the battle map editor's battle; the game's text next.)
(Round 487: 1.9 done, scenery and resource buildings from U, the path nodes on O; A3 and O1's first half noted.)
(Round 486: 1.7j begun, Unit records over the battle map editor's battle, E; the AI's tables and the text next.)

1. [ ] **Hand checks by the owner** of what's only been checked headless: the battle map editor's keys (Page Up and
   Down, End, W, P, F, Shift+F, G), the instant builds, Ctrl+C / Ctrl+V, the wheel in the earth editor, the war map
   editor's drag and keys, a double click on the earth (TESTING.md gets a section for each).
2. [x] **War map border tools** (X4; round 388 in: a border line pressed and dragged moves it, one sector growing into
   the other by their pulls; M merges a sector into the neighbour it shares the longest border with; A splits by
   adding a sector where the mouse is; checked with the agent. Round 390: one border's own roughness, the line's
   `edges=a:b:r` (the two sectors' points, 0 straight to 100 on rough='s scale), tested. Round 392: E over a border
   in the war map editor roughens it a step (10), Shift+E smooths it, checked with the agent. Round 392 too: F over a border bends it along the earth's fractal, a quarter more each
   press, Shift+F none, the line's `a:b:r:f`; tested. Roughening all is the earth's own Roughness row): drag a border line itself (its points), roughen or smooth an edge between two
   points, roughen all; merge two sectors and split one; a fractal dragged along a border (X12). Kept in the line.
3. [x] **The editor from any game** (X7; round 393: it was already in every single-player game's Escape menu, never
   online or in a skirmish; now turned on mid-game it says what it does and waits to be meant, and every save edit
   is kept so *Undo the last edit* takes them back one at a time, up to 200; checked with the agent): Game Options' editor reachable mid-game in single player (never online),
   with a warning and a check that it's meant; every keypress and menu step recorded so edits undo many steps back.
4. [~] **Placing anything on the battle map** (X7; round 395: U in the battle editor, below): both factions' build menus, H swapping the open one's faction,
   instant drop-in; an extra menu for every other unit, building and custom thing; drag units; the AI's preset
   sites and building sites as icons.
5. [~] **Editors linked** (X5; round 453: Ctrl+F1-F8 and the Editors list, A4): from the war map editor into a sector's battle map and back; the save editor, the
   campaign maker, the earth editor and the battle map editor each a key from the others, the menu path kept so
   Escape goes back to where it was, every change carried and cached.
6. [x] **Clear and recorded flow** (round 380; round 393: R, N and Backspace on the earth editor's screen too, R
   clearing the borders' own edits as well; the battle map editor's ground undone with Ctrl+Z, put back with Ctrl+R;
   the save edits undone one at a time, A1): what's kept, reset or made again said in the status line each time;
   Reset and Regenerate in every editor (the war map editor's R and N done).

## Phase 2: original or not, said everywhere, and kept to when asked

7. [x] **"Original:" / "Custom:" everywhere** (X15; round 409: Q9, the war map and battle map menus, Load Game's made-earth saves and the skirmish's result, with the counts): the war map in play, Load Game, the battle map, the skirmish's
   summary; with the counts (1 or 2 players, n bot sides, n sectors) where they fit at 640 x 480. (The Skirmish
   menu's earth row and the save editor's Multiverse saves done in round 379.)
8. [ ] **Defaults lead to the original**: every default gives the original's maps and rules; the made and larger
   ones only when chosen (a check per mode in the configuration tests).
9. [ ] **The original-compatible toggle** (X16): the war map, battle map and save editors held to the original's
   bounds when it's on (30 sectors, its map sizes, one HQ a side, its types and counts; ENGINE_LIMITS.md); passive
   red notes past them when it's off.
9a. [ ] **Two original toggles** (round 382, the owner): "the original original map" (the British Isles as on the
    discs, always kept for the toggle that restores the original game) and "a 30-sector original map made here",
    exported to override it for the original executable; the editors (save, campaign, earth, war map, battle map:
    one utility) flowing between them.
9b. [ ] **The war map's size held to the original's when compatible**: 1498 x 2544 (the mini-map's 100 x 170 takes
    only the British Isles' shape), or the 1921-wide extended picture (the original's with 423 columns of sea, for
    views wider than 1498: MODERN.md "The war map's background") when it's that layout; the extended Europe kept for
    the wide views and the original for the narrow ones and the restore-the-original toggle.
9c. [ ] **The original map previewed like a made one** (round 383, the owner): the British Isles' 30 sectors each in
    its own colour in the earth editor's preview (read from the game's own sector map), with its player and bot
    counts (1 or 2 players, 28 or 29 bots), so the original is chosen and seen the same way as any earth. Round 390,
    the owner: up to 28 bots are to be allowed on the original map itself (30 sectors: 2 players and 28 bots).
10. [ ] **Viewfinders** (X10), **two movements** (round 383, the owner): for the exports to the original game, a cut
    (grab a piece at the original's size) and a scale (the viewfinder grows to take the whole land and it's shrunk
    to fit, its shape kept), and anything between the two, from min to max; a battle map's square at the original's largest size; a war map's square or circle,
    its radius zoomed within bounds, cutting out 30 sectors as a new earth; the warning that what's outside isn't
    kept; the file before kept as `.previous`.
11. [ ] **Export in the original's formats** (X8, X16): the war map pictures (HWMHI / MWMHI, the sector map, the
    mini-maps, the borders) and textures as .SPR when compatible; the battle maps (done: the pack, round 376).
12. [ ] **The soft transfer**: the war map's sector tables written into WoW.exe (a patch beside WoWPatches), so a new
    30-sector earth plays in the original executable. Needs the tables' exact layout (WarMapData.h has them).

## Phase 3: files kept tidy

13. [x] **Clean-up buttons** (X14; round 398: Presets, Clean up the kept copies, Q3): clear the logs and the `.previous` files, clear the replays (from the replay
    menus), each with a clear warning; `.nsb` and `.previous.nsb` kept as the logs are when a map is saved.
14. [ ] **Saves tied to what they were made on** (X16): a save of a custom campaign or a made earth kept with it,
    carrying its line, its campaign and its sector names.
15. [ ] **Generated, not shipped** (round 381): the documented WoWRevived.ini is made by the game or the launcher
    (done); go through the release for anything else shipped that could be made instead (the playlist, the
    folder readmes, the fractal chart's titles).
16. [ ] **The installer shortcut** (round 381, done): WoWInstaller.cmd / .command / .sh beside the programs, taken
    away once the game is installed. Next: a real Windows .lnk with the game's icon (the Linux .desktop file done, round 405)
    written by the launcher at install with its absolute path.

17a. [x] **Restore defaults, in chains** (round 381, the owner; round 382 in: Game Options, Presets, Restore every
    setting, a second click to do it): WoWRevived.ini made again from the table, keeping the sections `[Restore]
    Keep` lists (the screen, the language, the keys, the colours, the mods, the skirmish's choices by default); a
    section taken off the list is reset with the rest, one added is kept. Round 383: the chain as a menu (Presets,
    Restore every setting: what's kept), each section a click between kept and reset. Next: the Colours and Keys
    resets joined to it.
17b. [x] **The original game's menus only** (round 387 in: `[Modern] "Modern options"`; Presets, The original game
    only: the original's values and menus, WoW Engine's main menu entries, option rows, colours, keys, mods, presets
    and editor hidden, one button in Game Options to turn them on; left on by default for now, the owner to decide
    whether a first start boots the original only) (round 381, the owner): one Options switch that shows the original's
    menus and features alone, with one extra button there to switch everything new back on.
17d. [ ] **Menus as data** (round 382, the owner): each menu an ini-like layout a mod can change: rows added,
    removed or reordered (a mod can drop the original-game toggle; it's only the main game's), a slider turned into
    a text multi-toggle or back by editing it; the first and last rows always given their proper top and bottom
    backings; new control kinds easy to add.
17c. [ ] **Keys and buttons from mods too**: every mode, toggle and button's hotkey a binding a mod can add or change
    (its own keys file), and the player's Keys screen still over them all.

## Phase 4: made maps that look made by hand

17. [ ] **Catalogue the original battle maps** (X11): their roads, bridges, towns, lamp posts along roads, which
    buildings line streets, boat yards in bays, the sites; written down per map.
18. [ ] **Made battle maps with roads, towns and scenery** (MV3, X11): placed by the catalogue's rules, the
    original's look; scenery kept on land (the pack's rule) and placed anew.
19. [ ] **Styles and mash-ups** (round 377): Grampian, London, a larger rounder Grampian; two Londons (two Big Bens),
    two Martian or Human settlements, London against the Grampians; presets for them.
20. [ ] **Skirmish bases** (round 377): two built-up bases, scales for how built up and fortified and how many units,
    or chosen by hand through the editors; the original's lock (one HQ, its types) when compatible.
21. [ ] **A fairness check** for made skirmish maps: the arena on each, the AI on both sides, unfair ones refused.
22. [ ] **Fractals as a toggle and a tool** (X12): a fractal map toggle wherever maps are made; fractal roads,
    colours and patterns; the war map's fractal mouse tool; a Martian fractal style.
23. [ ] **Battle maps extended at their edges** (X9): coastal maps wider for the ironclads; mini-maps scaled to size,
    a double click to enlarge and pan.
24. [x] (Done rounds 606-611, K1.) **Railways and the cut features** (REMAINING B): the tracks found, stations only on them, the Matter Transfer
    Station and the Railway Platform (new models needed).
24a. [ ] **A railway network, in steps** (round 394, the owner; at the very end of the list, K2; every step a setting, the original's game the default):
    first an old railway platform the Humans can build (so many to a side, a use of their own); then the tracks the
    original maps already have (their tiles or models, or both: to be found) placed and drawn by the battle map editor,
    the ground under them drawn, cleared and undone with the editor's tools; then a track-building system that weaves
    through a map; then trains as units, stations, and a true train network, a step toward real time play, offered
    and hinted at, never forced. Built so each step extends the last. (Rounds 606-614: the platform, the original
    maps' tracks as data, made earths' railways; track building and trains to come, K2.)

## Phase 5: more sides, more sectors

25. [ ] **Sectors past 30** (MV5, X16): bounded at 999 by default (the saves' three digits), a toggle past it, 30
    when compatible; every fixed table made by count.
26. [ ] **Sector names**: a name-to-place generator (the earth's syllables grown); the Martians name sectors by
    number always.
27a. [ ] **Bots scalable and hookable** (round 383, the owner): any number of bot sides, the same on every system
    (lockstep, records), and every part (bots, scripts, new units, utilities) able to hook into any other (HOOKS.md).
27. [ ] **Factions and players by count** (X13, M3): two live players at most, any number of bot factions; nothing
    fixed at two; side numbers on both maps.
28. [ ] **The network game's rest** (M1, M2, M4, M5, M6): background battles, joining a battle under way, peace
    between sides, up to 4 sides on a battle map, network skirmishes, single player with up to 29 bots, then 30
    online.
28b. [~] **Skirmishes with several bases** (round 554: bases=2-4 in a battle skirmish, V034-PLAN.md 5.2) (the owner asked, round 453: "the dual fortress version of skirmish ...
    two or more defending bases as per players or bots up to 4 on battlemap"): not built yet. A battle skirmish of
    two to four bases on one battle map, each a player's or a bot's, its sides and bases in the seed line; it needs
    item 28's up to 4 sides on a battle map first.
29. [x] **Crowded battles faster** (REMAINING A7): the buckets kept as lists. (Round 591: the scenery in a bucket grid, the view list sorted once a tick; the units' grid is P2b.)
29a. [ ] **Units and build lists across the sides** (round 392, the owner): a custom campaign, a save, a faction or a
    mod able to give a side the other's units as its own (a Martian unit controlled as a friendly one), and to add or
    remove anything from either faction's build lists, through what the .ojd files already hold (OBJ.ojd's units and
    their sides, AI.ojd's lists) and the campaign's own files (CUSTOM.md), each a setting and kept in the seed line.
    Done through the existing framework so each such opening adds itself to the state space (STATESPACE.md).
29b. [ ] **Mods packaged and shared** (round 392, the owner): guided docs on how to package a mod, a custom campaign,
    a faction or a system properly (what goes where, its manifest, what the original can load); later a central
    place to find and install them from the launcher (beside the HD videos' downloads, 38a) and a leaderboard of
    players' scores (REMAINING I18: across seeds, records checked by replay so a score is the game's own).

## Phase 6: the computer player, tests and the rest

30. [ ] **WoWEngine's own AI stronger** (REMAINING A1, F10-13): the groups' fighting choices, measured in the arena;
    small trained models for Easy, Medium and Hard.
31. [ ] **Agents playing every mode** (REMAINING A2); the Multiverse's records, sweeps and configuration checks
    (MV6).
32. [ ] **The review's cleanups left** (REMAINING A5); **sound across the modes** (A6).
33. [x] **Seeds everywhere** (X6, rounds 507-508): every seed box loads seeds from everywhere one is saved; seed chains.
34. [ ] **Moddable AI.ojd, OBJ.ojd and TEXT.ojd**, in the five languages; menus built from text.
35. [ ] **Needing the owner** (REMAINING B): London's lorries, frames of the original, play-tests, Windows checks,
    the original's acceptance of files, the decisions.
36. [ ] **Filming and the trailers** (REMAINING A10), the showcase mod.

## Phase 6b: living borders, moving capitals, 3D buildings (round 382, the owner)

Every setting here is a setting the player can change and one the seed line can carry.

39. [x] **Sectors that grow and shrink** (round 382: `grow=` in the line, 25-400%; the war map editor's wheel over
    a sector, 10% a step; R resets it with the moves): each sector's pull, its share of the land as a weight, the
    borders a weighted division of it (a pixel goes to the point whose distance over its pull is least). A grown
    sector takes its neighbours' land; a shrunk one becomes an enclave. Next: the pull from buildings (40).
39a. [x] **Jelly drag, islands, the land's pull, a side's growth** (round 383): a dragged sector's neighbours follow
    it (J); dragged to sea it raises an island of its own; `landpull=` (L) sets each sector's pull by its height;
    Shift with the wheel grows every sector on one side. Restore's Keep chain as a menu of toggles (17a).
39b. [ ] **Territory over time** (round 383, the owner agreed): in a campaign, a sector held grows a step a day, so
    the borders move as the war goes; a gentler first form of 40.
40. [ ] **Living borders**, a mode: the borders formed in play by each side's buildings and fences, each sector's
    weight its constructions' (bounded, so none grows past a share), made again as they're built or lost; the war
    map's sector shapes changing through a campaign.
41. [ ] **Moving capitals**: a sector's middle (its point) drifting toward its strength through a campaign, by the
    seed (`drift=`), the borders following.
42. [ ] **Roads as the generator's guide**: the roads the made war maps showed (the side's own map's roads laid in
    by the painting) came out well: use road nets to shape sectors (borders along or across them), or levels made
    around roads alone, and merge them with the coasts' algorithm where they meet.
43. [ ] **3D buildings from their own models** (round 389, the plan: an IOB's points and its face list, as WoWViewer's
    IOBDecoder reads them, drawn as a mesh in walk about and with the rotation toggle; each triangle textured from the
    building's own picture by projecting its corners the original's way, so it's exact from the original's angle and
    stretched where a side was never drawn; the missing walls made later, 44; not built yet. Round 389, the owner:
    drawn from both sides (no faces culled), so a half-faced model still shows whole; the rest filled by mirror
    mapping and shape-to-pixel-to-voxel analysis or gridforming, to look as right as it can at every angle in its
    original pixel style; the toggle off puts back the original's angle and pictures exactly): the IOB buildings carry real 3D (their BSP planes and triangles, the
    Human HQ's top, front and two sides; WoWViewer's IOBDecoder reads them): draw them as models with the 3D and
    rotation toggle, the missing faces shown as they are (or mirrored where the model is symmetric) until made.
44. [ ] **A simple model editor**: add vertices and faces, pick a texture from the building's own atlas, mirror a
    side; finish the buildings' missing walls (the HQ's two walls and a corner; its doubled single wall where the
    front door should be); saved as an OBJ in a texture pack.

## Phase 6c: the buildings in 3D, and units played in first person (round 390, the owner)

Every part a toggle; with the toggles back at the original's, the view snaps back to the original's angle and its
2.5D drawing, exactly.

45. [ ] **The BSP buildings drawn** (43 first): the IOBs' planes and triangles, already read for the lighting, drawn as
    meshes with their faces textured from the buildings' own pictures (BSP textures); seen from any angle with the
    rotation toggle and in walk about (F8, which exists: a paused first-person view of the battle map).
46. [ ] **A unit played in first person** (the PS1 spin-off's idea): a selected unit taken over, its weapons fired at
    the crosshair, moved with the keys, in single player (and skirmish); the battle going on around it; Escape or the
    key gives it back to its orders. A setting, off by default.
47. [ ] **The tripod HUD**: the owner has seen red corner and crosshair pictures in the PC game's files, unused in its
    play (perhaps left from the PS1 game's tripod view): find them in the DAT files (WoWViewer), and use them as the
    first person view's HUD; drawn ones in their style until found.
48. [ ] **Snapping back**: turning rotation, 3D buildings or first person off returns the camera to the original's
    angle and the 2.5D pictures at once, in play, so the two can be compared side by side.

## Phase 7: the release

37. [ ] **R0, one last look through everything**: the code, every menu at 640 x 480 in the five languages, the
    readmes, TESTING.md, the checks (unit tests, records, sweeps, configuration), a build from a clean checkout on
    each system, the release folder's contents (`make_release.py`), README section 15 and the Discord list.
38. [ ] **The release** (the owner): its number, its notes, the Christmas re-release.
38a. [ ] **The HD videos downloaded by the launcher** (round 392, the owner): the five languages' new HD MP4s
    uploaded by the owner as zips attached to a GitHub release (release assets, up to 2 GB each, not files in the
    repository); WoWLauncher offering the ones for the installed language, downloading (WinHTTP on Windows, curl
    elsewhere), checking the size and a SHA-256 kept in a small list beside them, and unpacking into FMV-Human,
    FMV-Martian and FMV, where the engine already plays MP4s from.

## Phase 8: the original executable driven too, the lens as a battleground (round 391, the owner; last, after 7's review)

The owner: "guide it all such that the editor and tools all make it easy to manipulate and control the original and
new executable almost seamlessly so that the lens is a directly viewable battleground in a way through all the
games systems." Partly planned for the launcher already; done at the end of the list, the release (7) not waiting on it.
The owner, round 391: the idea is for the new launcher to replace WoWRevived's old one on Windows entirely, and to max
out the original engine just for the fun of it in the long run; **the focus for now is WoW Engine's side of the lens**
(Phases 1-7).

49. [ ] **Side by side with the original** (round 388, the owner; Windows; docs/LENS.md): WoWLauncher starting the
    original executable too, with a map manager and a mod manager whose entries say whether the original can load
    them, moving the files the original needs into its places when it's started and back after; until then, the
    README tells advanced players how to install WoWRevived's patched WoW.exe beside it for comparing.
50. [ ] **In theory** (round 391, the owner; an idea, not yet planned work): a plugin or injection system for the
    original WoW.exe through a side-loaded DLL (as WoWRevived's Smackw32 and winmm already load), adding a middle-man
    page between the original's menus (its command handler and menu builders hooked) that holds new pages, options
    and chains, and swaps in made maps and files the original can read. LENS.md "In theory".
51. [ ] **WoWViewer reproduced natively** (round 387, the owner): its views (archives, sprites, models, sounds, the
    .ojd files) in the engine's own tools for every system, AI.ojd, OBJ.ojd and TEXT.ojd edited within the original's
    specs (as far as WoWRevived's patches go, translations later); the release folder tidied: wowrelay and the tools in
    a tools folder, the programs and the shortcuts at the top.
52. [ ] **WoWViewer opening the world** (round 391, the owner; not needed, for the sake of it): the native WoWViewer
    drawn to look like the original game's own menus; an asset double clicked or opened from a right-click menu
    ("Open with") goes to an outside program (a paint program, a sound editor, Blender for OBJs) and comes back in
    when saved; and the other way, WoWViewer as the program the system opens the game's file kinds with.
53. [ ] **One set of tools for both executables**: the editors (earth, war map, battle map, save), WoWViewer and the
    launcher each able to send what they make to either game and start it there, a red mark where only WoW Engine can
    play it, so a change is seen in both side by side with a click: the lens as a battleground both games can be
    watched in.
54. [ ] **The original at its true limits** (round 391, the owner: "fun to see the original engine at its true limits
    and maybe even hijack its limits to give it its true limits"): find by test where the original executable really
    breaks (sectors, groups, map sizes, units on a map, its tables' sizes), not where its makers stopped; then, through
    the DLL (50) and checked patches, widen its tables so it reaches them. ENGINE_LIMITS.md gets the measured limits
    beside the made ones.

## Done (kept a round)

- Round 389: the earths' state space counted (`wowdump --statespace`, the earth editor's Files menu, STATESPACE.md).

- Round 388: border drag and merge in the war map editor; docs/LENS.md (the lens, side by side, the trailer).

- Round 387: the save editor's group lens; Side swap; the original game only switch; groups split by the bridge (386).

- Round 385: the Keys screen by groups and pages; the editors' keys; mouse and game pad buttons as keys.

- Round 384: side shortcuts; the log's start lines; the original's earth previewed in 30 colours.

- Round 383: jelly drag; islands by dragging to sea; landpull; Shift+wheel a side; Restore's Keep menu.

- Round 382: sectors' pull (`grow=`, the war map editor's wheel); Restore every setting with its Keep chain.

- Round 381: WoWRevived.ini made by the game when missing (no default copy shipped); the WoWInstaller shortcut.
- Round 379-380: the war map editor; the layered look; "Custom:" in red; the earth editor fits 640 x 480.
- Round 378: fractals (Sieve's 197 as templates); round 376: the pack for the original game.
