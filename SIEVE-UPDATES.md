# Sieve projects: the update log (begun 30 November 2026)

One line a round, the same file at the top of all three repositories (Potentia's copy changed first, as
SIEVE-PROJECTS.md is). A round is numbered by WoWEngine's update; the other two projects' deliveries in it carry
their own number and the round's: `Potentia-update-011-321.zip`, `ALTEngine-update-205-321.zip` beside
`WoWEngine-update-321.zip` (Edward, update 321). So every project's versions sit on one lattice: each delivery names
where it is in its own line and where the three are together, and the version manifests (WoWEngine docs/HOOKS.md,
STATESPACE.md) carry the same numbers, so saves, records and builds can be traced and traversed between versions,
engines and platforms. Each project keeps its own fuller notes too (Potentia's CHANGES.md and HANDOFF.md, WoWEngine's
HANDOFF.md, ALTEngine's PATCH-NOTES.md and Notes/what-remains.md). Every round adds its line here; it is part of
making the round, as Sieve's notes are part of its releases.

**Made by the builds too (round 322).** `sieve_notes.py`, beside this file in all three, reads every version number
from where its project keeps it and writes patch notes (the numbers, this log's newest round, the commits and the
folders they touched); each build runs it and puts the notes on the run's page and in a kept file, `patch-notes`.
`python3 sieve_notes.py check` says whether this log has the round the code is at.

**The numbers each project has** (they move independently, so a round can show a mismatch, and that is expected):

| Project | Numbers | Where they're kept |
| --- | --- | --- |
| WoWEngine | version 0.3.3; update 353 (the engine; the rounds go on: a round of docs alone keeps it) | WoWEngine/CMakeLists.txt |
| Sieve (in Potentia) | program 0.13.80; manifest v34 (v35 in draft); rope 17 | Sieve/CMakeLists.txt, tools/cli/draft.hpp, pack.hpp |
| Potentia | delivery 028 (the zips) | this log |
| ALTEngine | version 1.0.1; delivery 212 | ALTEngine/VERSION, this log |

So Potentia alone has four numbers (its deliveries, Sieve's program, the manifest Sieve makes, the rope), and a save,
level, scenario or record can name every one it depends on: the combination, not one number, is its version
(Potentia IDEAS 19.289).

| Round | WoWEngine | Potentia | ALTEngine | What |
| --- | --- | --- | --- | --- |
| 313 | 313 | (unnumbered) | (unnumbered) | builds on GitHub only when needed in all three (`AUTO_BUILD`); a modern AI, scaling and sieving bugs noted |
| 314 | 314 | (unnumbered) | zip 200 | the three projects written up together: Sieve/engine/hooks.md, save versions and the original game |
| 315 | 315 | 005 | 201 | WoWEngine docs/STATESPACE.md and a first manifest; the zips' names fixed |
| 316 | 316 | 006 | - | the hooks' commands (manifest, save check, padding maps, canonical export), seed sweeps |
| 317 | 317 | 007 | - | WoWEngine docs/WAVES.md (rounds of agents); rotation, Sieve AIs, menus by a word noted |
| 318 | 318 | 008 | 202 | SIEVE-PROJECTS.md, the shared handoff, with WoWEngine's remaining work in order |
| 319 | 319 | 009 | 203 | one editor for every engine (Alien Trilogy's cell levels first) noted |
| 320 | 320 | 010 | 204 | the editing suite laid out with its status; crossovers noted |
| 321 | 321 | 011-321 | 205-321 | this log; the paired numbers; the version lattice; developer options as personal options noted |
| 322 | 322 | 012-322 | 206-322 | patch notes made by every build (`sieve_notes.py`); every project's numbers tabled; the release pipeline noted; ALTEngine's and Sieve's preparation closed |
| 323 | 323 | 013-323 | 207-323 | WoWEngine's final task list (docs/FINAL.md): reviews, tools, the arena, the Sieve-to-WoW AI, then the handoff |
| 324 | 324 | 014-324 | 208-324 | WoWEngine's final list begun: wave 1 of agents read and fixed, `--replay --verify`, kept records as tests, sweeps that narrow; one state, three forms noted; **Sieve optional, never on, in both engines (the standing rule); from 325 WoWEngine only** |
| 325 | 325 | 015-325 | - | each project its own state space noted (Potentia IDEAS 19.293); from here WoWEngine only, Potentia and ALTEngine untouched until Edward asks (ALTEngine's copies of these files stay at round 324) |
| 326 | 326 | - | - | WoWEngine only: walk about (the battle map in first person, paused); the records review applied (this copy only: Potentia's and ALTEngine's catch up when Edward asks) |
| 327 | 327 | - | - | WoWEngine only: saves stay the original's (save v1); the save bridge (`--check-save` per target game, `--convert-save`); original first, expanded later, the bridge in the middle |
| 328 | 328 | - | - | WoWEngine only: the battle music plays throughout (a skirmish's war map timer, the original's hold made a setting); music in every mode set out; a modern default, the original a setting away, an off switch |
| 329 | 329 | - | - | WoWEngine only: music checked in every mode a script reaches; the AI on either side or both, the arena and a first baseline; limits, save version, save correction, AI difficulty, formations and releases noted (PLAN I29-I33) |
| 330 | 330 | 016-330 | - | a warning past six units to an object; a FAQ for players; chains of saves, pictures scaled without limit, state-space gaming noted (WoWEngine PLAN I34-I35, Potentia IDEAS 19.294-19.297) |
| 331 | 331 | 017-331 | 209-331 | each side's battle colours a setting (the picker's first step); the picker's design and a Depth menu noted; Overboard! (1997) the planned third game; ALTEngine: profile colours noted |
| 332 | 332 | 018-332 | 210-332 | the colour picker built; WoWEngine's final list condensed; 30 players and one base difficulty noted; ALTEngine: its font, every version (DOS, PlayStation, Saturn) and the Saturn's sound chip noted; texture packs painted by players noted |
| 333 | 333 | 019-333 | - | custom campaigns' own colours; a save's scale in its header, a side-by-side testing platform, language layers noted; Edward's words in VOICES |
| 334 | 334 | 020-334 | 211-334 | the look-over: WoWEngine's modes against its options (docs/MODES.md) and the lock-down list; filming and new trailers planned for all three |
| 335 | 335 | - | - | WoWEngine only: cheats kept in skirmish records; the rules for extending any range; every mode as switches in their smallest form |
| 336 | 336 | 021-336 | - | each game's own colours kept with its saves, random colours; the main README brought up to date; colour presets and ranges noted |
| 337 | 337 | 022-337 | - | the retreat arrows checked in six combinations; campaigns' versions and the rule of state spaces noted |
| 338 | 338 | 023-338 | - | retreat arrows in a network match checked; the engine's text in all five languages checked; aiming for perfection and the trailers' theme (all data already exists) noted |
| 339 | 339 | 024-339 | - | notes: the war map's colours as a slider, 30 sides' colours and handicaps, the trailer's arrows scene |
| 340 | 340 (docs; the engine at 339) | 025-340 | - | the remaining lists brought together; new factions as an idea; every asset replaceable noted |
| 341 | 341 (the engine at 340) | 026-341 | 212-341 | WoWEngine's own AI built and trained (about even with the original's so far); a three-agent review and its cleanups; the two engines' shared principles written up; bots, handicaps and groups' specials noted |
| 342 | 342 (docs; the engine at 340) | 027-342 | - | notes: matches of many sides (1v1 to 4v4 and on, up to 30, bots) and their looks; named presets on a slider |
| 343 | 343 (the engine at 341) | 028-343 | - | WoWEngine's configuration tests (72 cases) and its possibility space; London's lorries narrowed to one check; colours a degree a step, every side alike; colour preferences, the trailer's colour blend and time control noted |
| 344 | 344 (the engine at 342) | - | - | WoWEngine only: the computer player in the menus (the original's a toggle at the bottom of the scale, the depth a slider); menus as categories that fit every resolution; Modern Gameplay's default settings; alliances and presets noted |
| 345 | 345 (the engine at 343) | - | - | WoWEngine only: the configuration tests finished (83 cases: a match of two engines, research by generation, the editor and cheats where forbidden); the editor refused in a skirmish |
| 346 | 346 (the engine at 344) | - | - | WoWEngine only: the lock-down list finished: limits timed in the arena (crowded battles twice as fast, the same results), modes started from modes each as fresh, a refused record's reason on screen |
| 347 | 347 (the engine at 345) | - | - | WoWEngine only: one base difficulty (Modern Gameplay, Difficulty: five steps, the original's in the middle; skirmishes and their records take it) |
| 348 | 348 (the engine at 346) | - | - | WoWEngine only: menus' descriptions on a darkened panel; the arena's long run (WoWEngine's own AI still about even with the original's) |
| 349 | 349 (the engine at 347) | - | - | WoWEngine only: the menus' backings square but for the last row; the save editor's new save from the start; Credits' caption from the engine where a copy's text lacks it |
| 350 | 350 (the engine at 348) | - | - | WoWEngine only: three variants of the engine's own AI planner measured against the original's (none better; the fighting is where battles are decided) |
| 351 | 351 (the engine at 349) | - | - | WoWEngine only: the assets' round trip (every archive rebuilt byte for byte, every compressed entry the same); everything that remains written up (docs/REMAINING.md) |
| 352 | 352 (the engine at 350) | - | - | WoWEngine only: the Keys screen; four of the review's cleanups; sound across the modes looked at; focus fire measured (worse, not kept) |
| 353 | 353 (the engine at 351) | - | - | WoWEngine only: the save editor made a proper one's start: every side shown, both sides' saves, Edit sector (holder, remove, add units) through the save itself |
| 354 | 354 (the engine at 352) | - | - | WoWEngine only: the save editor's rest on the war map: constructions and resources added, the date, each side's research |
| 355 | 355 (the engine at 353) | - | - | WoWEngine only: the save editor on the battle map (Delete takes units off, Insert moves vehicles to the mouse, both kept in the save) |
| 356 | 356 (the engine at 354) | - | - | WoWEngine only: campaigns made from the menus: the save editor's Make a campaign (a start from either side or a random map from a seed), Save as a campaign writing the campaign file and its start file |
| 357 | 357 (the engine at 355) | - | - | WoWEngine only: skirmishes' invaders stronger by default (200%), and More choices: the attackers' and defenders' strengths, where the attack comes from, units per counter |
| 358 | 358 (the engine at 355) | - | - | WoWEngine only: the owner's London frame read against the deployment path (PLAN A5): the check's arithmetic the same as the original's; what remains needs the original running |
| 359 | 359 (the engine at 356) | - | - | WoWEngine only: players' reports fixed: a builder's Build lost after grouping; the computer's factories stacked on one spot after an upgrade; README section 15 brought up to date |
| 360 | 360 (the engine at 356) | - | - | WoWEngine only: wowrelay.exe given WoWViewer's icon (the game's own IconGroup131); the owner's 28 bots and 2 players and constant-time match noted (PLAN I36) |
| 361 | 361 (the engine at 357) | - | - | WoWEngine only: Constant speed for network matches; Leave area on the battle map when no battle is on; a preview of many sides on the war map and mini-map (--sides-preview) |
| 362 | 362 (the engine at 358) | - | - | WoWEngine only: the regular campaigns in the original colours unless the player chooses otherwise; real time, four-sided battles and online skirmishes planned (PLAN I36) |
| 363 | 363 (the engine at 359) | - | - | WoWEngine only: the colours seen in a battle from the Colours menu; Colours in every battle's Escape menu; the model preview and the next steps laid out |
| 364 | 364 (the engine at 360) | - | - | WoWEngine only: the Colours menu's model page (each side's command building and construction machine, turned live) |
| 365 | 365 (the engine at 361) | - | - | WoWEngine only: the game dumped for reskinning from the Colours menu; Constant the multiplayer default; wowdump with WoWViewer's icon |
| 366 | 366 (the engine at 362) | - | - | WoWEngine only: Mods: a Mods folder and a Mods menu to turn whole-game mods on and off |
| 367 | 367 (the engine at 363) | - | - | WoWEngine only: mods change the movies and music too; --mod for a shortcut; FLAC (and MP3) for sounds, music and narration |
| 368 | 368 (the engine at 363) | - | - | WoWEngine only: the Multiverse mode planned (docs/MULTIVERSE.md) |
| 369 | 369 (the engine at 364) | - | - | WoWEngine only: Multiverse war maps: earths of 2-30 sectors from a seed, played on the original's battle maps, saved in GameSave |
| 370 | 370 (the engine at 365) | - | - | WoWEngine only: Multiverse earths painted from the side's own map; Game Options, Presets (as the original game, defaults, every modern option on) |
| 371 | 371 (the engine at 366) | - | - | WoWEngine only: Multiverse islands and war maps of any size; the earth editor (live preview, seeds by the wheel, dumps) |
| 372 | 372 (the engine at 367) | - | - | WoWEngine only: Multiverse battle maps made from numbers (experimental); the Discord list; README section 15 up to date |
| 373 | 373 (the engine at 368) | - | - | WoWEngine only: the editor's builds at once; made battle maps' mini-maps; copy and paste in text boxes; the owner's task list X1-X6 |
| 374 | 374 (the engine at 369) | - | - | WoWEngine only: the battle map editor's ground tools (raise, lower, flatten, water, pods), kept with the save |
| 375 | 375 (the engine at 370) | - | - | WoWEngine only: the earth editor's moves; the editors linked (Multiverse saves in the save editor); the full map editor's notes |
| 376 | 376 (the engine at 371) | - | - | WoWEngine only: an earth's battle maps packed for the original game (MAPS.WoW rebuilt, scenery kept off the water); ENGINE_LIMITS.md's scenery and war map sections |
| 377 | 377 (docs only) | - | - | WoWEngine only: the owner's notes on made maps shaped like the originals, crossover presets, skirmish bases, the original's lock |
| 378 | 378 (the engine at 372) | - | - | WoWEngine takes Sieve's fractal dimension: its 197 charted rulesets (Sieve 0.13.80, Potentia e4a26f9, 30 November 2026; `sieve-fractal-v1`-`v6`, `sieve-fractal-chart-v2`) as WoWEngine\Fractals templates, read by its own core/Fractal; used for terrain and map editing (docs/FRACTALS.md) |
| 379 | 379 (the engine at 373) | - | - | WoWEngine only: the war map editor (drag, add, cut, size, undo history); a layered war map look; made earths marked Custom: in red |
| 381 | 381 (the engine at 374) | - | - | WoWEngine only: WoWRevived.ini made, not shipped; the WoWInstaller shortcut; docs/TASKLIST.md |
| 382 | 382 (the engine at 375) | - | - | WoWEngine only: sectors' pull (grow=); Restore every setting with its Keep chain; living borders and 3D buildings planned |
| 383 | 383 (the engine at 376) | - | - | WoWEngine only: jelly drag, islands by dragging to sea, the land's pull, Restore's Keep menu |
| 384 | 384 (the engine at 377) | - | - | WoWEngine only: side shortcuts; the log's start lines; the original British Isles previewed in 30 colours |
| 385 | 385 (the engine at 378) | - | - | WoWEngine only: the Keys screen by groups and pages; the editors' keys; mouse and game pad buttons as keys |
| 386 | 386 (the engine at 379) | - | - | WoWEngine only: the save bridge splits large groups for the original; the maps as Sieve's state space noted |
| 387 | 387 (the engine at 380) | - | - | WoWEngine only: the save editor's group lens; Side swap; the original game only switch |
| 388 | 388 (the engine at 381) | - | - | WoWEngine only: border drag and merge in the war map editor; docs/LENS.md |
| 389 | 389 (the engine at 382) | - | - | WoWEngine only: the earths' and maps' state space counted, the original's and WoW Engine's |
| 390 | 390 (the engine at 383) | - | - | WoWEngine only: first start the original only; the state space banner; one border's roughness (edges=) |
| 391 | 391 (the engine at 383) | - | - | WoWEngine only: in theory, an injection DLL for the original executable's menus (LENS.md) |
| 392 | 392 (the engine at 383) | - | - | WoWEngine only: E / Shift+E a border's roughness, F a fractal along it (Sieve's templates); Phase 8 (the original executable) planned last |
| 393 | 393 (the engine at 383) | - | - | WoWEngine only: the task list in one order; the editor asks first and undoes every edit; undo and reset in every editor; Translate to the new format (shape=original) |
| 394 | 394 (the engine at 383) | - | - | WoWEngine only: the seed explained key by key; the tip of the original's limits (Matter Transfer Station, railways) noted |
| 395 | 395 (the engine at 383) | - | - | WoWEngine only: the battle editor places either side's units (U); three lenses and custom factions noted |
| 396 | 396 (the engine at 383) | - | - | WoWEngine only: the battle editor places buildings too; trailer shots and the road and sea brushes noted |
| 397 | 397 (the engine at 383) | - | - | WoWEngine only: the state space charted (the original inside WoW Engine) and both numbers written out in full |
| 398 | 398 (the engine at 383) | - | - | WoWEngine only: editors lead back; quick wins (Auto Resolve message, clean up, 12 o'clock); road, house and lamp generation noted |
| 399 | 399 (the engine at 383) | - | - | WoWEngine only: the launcher's Options page, the original executable on Windows; one ini for both executables noted |
| 400 | 400 (the engine at 383) | - | - | WoWEngine only: the demo battle on idle menus; the in-game visualisation and configuration counts noted |
| 401 | 401 (the engine at 383) | - | - | WoWEngine only: the state space's bar chart; a random fact in the demo battle; the .raw images and effects mapped as the finest tip |
| 402 | 402 (the engine at 383) | - | - | WoWEngine only: the December announcement; the state space viewer in the game |
| 403 | 403 (the engine at 383) | - | - | WoWEngine only: five charts in the state space viewer; patch notes kept (PATCHNOTES.md); colour vision |
| 404 | 404 (the engine at 383) | - | - | WoWEngine only: the war map editor's sea and land brush (paint=); the viewer's caption inside its frame |
| 405 | 405 (the engine at 383) | - | - | WoWEngine only: quick wins (sound borders, group most by kind, Linux .desktop); draft releases from the workflow |
| 406 | 406 (the engine at 383) | - | - | WoWEngine only: units to a built group; scales noted |
| 407 | 407 (the engine at 383) | - | - | WoWEngine only: a note to other projects in the README; the tree of changes and map sizes noted |
| 408 | 408 (the engine at 383) | - | - | WoWEngine only: CivilWar.txt add and remove lines; the Build List's finishing time inside its panel; made coastal maps with room for Ironclads |
| 409 | 409 (the engine at 383) | - | - | WoWEngine only: Original or Custom said in play, with the earth's counts |
| 410 | 410 (the engine at 383) | - | - | WoWEngine only: the battle map editor's clone brush |
| 411 | 411 (the engine at 383) | - | - | WoWEngine only: the AI's build sites shown in the battle map editor |
| 412 | 412 (the engine at 383) | - | - | WoWEngine only: the original executable's two DLLs built with the Windows release |
| 413 | 413 (the engine at 383) | - | - | WoWEngine only: the original executable plays the disc's .smk movies through its own Smacker library |
| 414 | 414 (the engine at 383) | - | - | WoWEngine only: a player icon picked on the Colours menu |
| 415 | 415 (the engine at 383) | - | - | WoWEngine only: bug sweeps; random Multiverse sectors, the engine's language and two menu rows fixed |
| 416 | 416 (the engine at 383) | - | - | WoWEngine only: clean-up before the release |
| 417 | 417 (the engine at 383) | - | - | WoWEngine only: the Windows build fixed (M_PI; headers made explicit) |
| 418 | 418 (the engine at 383) | - | - | WoWEngine only: the version ships with its patch notes; the update number the round's again |
| 419 | 419 (the engine at 383) | - | - | WoWEngine only: the launcher's patch notes, manual and guides |
| 420 | 420 (the engine at 383) | - | - | WoWEngine only: installs updated in place and repaired; the original's backgrounds by size |
| 421 | 421 (the engine at 383) | - | - | WoWEngine only: the language changed from the launcher; the manuals remade (pilot) |
| 422 | 422 (the engine at 383) | - | - | WoWEngine only: the German and Spanish manuals remade whole; another language's discs write only what differs |
| 423 | 423 (the engine at 383) | - | - | WoWEngine only: the pods' count an option; the release checked end to end; the seed keys' ranges tested |
| 424 | 424 (the engine at 383) | - | - | WoWEngine only: the reviews' fixes (matches compare their games' data; the language reinstall; Windows paths); faster battle drawing; Christmas hats |
| 425 | 425 (the engine at 383) | - | - | WoWEngine only: the shared TEXT.ojd kept safe for the original; the editors by name; the formats audited (FORMATS.md) |
| 426 | 426 (the engine at 383) | - | - | WoWEngine only: mods' own colours; logs that open with the build and the changed settings; the v0.3.3 release notes |
| 427 | 427 (the engine at 383) | - | - | WoWEngine only: the HD movies' cleanup in the launcher; WoWViewer's build checked |
| 428 | 428 (the engine at 383) | - | - | WoWEngine only: the guides checked against the game and put right; the movie cleanup only where the .mp4 plays |
| 429 | 429 (the engine at 383) | - | - | WoWEngine only: a save for the original game from the editor, on every system |
| 430 | 430 (the engine at 383) | - | - | WoWEngine only: the launcher downloads the HD movies for the install's region; core/Zip |
| 431 | 431 (the engine at 383) | - | - | WoWEngine only: Colour vision on the Colours page; the download paused, resumed, cancelled and offered from the game; the formats checked against the game's own files |
| 432 | 432 (the engine at 383) | - | - | WoWEngine only: the game's artwork catalogued (ARTWORK.md) |
| 433 | 433 (the engine at 383) | - | - | WoWEngine only: downloads offered from the launcher's Options; in the game only when switched on |
| 434 | 434 (the engine at 383) | - | - | WoWEngine only: the interface icons named by role (UI-ICONS.txt), changeable by mods |
| 435 | 435 (the engine at 383) | - | - | WoWEngine only: the HD movies live, the five releases' zips in the downloader |
| 436 | 436 (the engine at 383) | - | - | WoWEngine only: WoWRevived handed over: settings the engine doesn't own kept through a restore; the move written up |
| 437 | 437 (the engine at 383) | - | - | WoWEngine only: the pods on the menus, in custom campaigns, mods and Multiverse earths; the original copy's pod count; pods in the state space |
| 438 | 438 (the engine at 383) | - | - | WoWEngine only: saves load across a grown research tree; made earths swept; the files as state spaces; SIEVE-PROJECTS.md: what every project takes from WoWEngine |
| 439 | 439 (the engine at 383) | - | - | WoWEngine only: made battle maps checked with the AI on both sides; they keep the original's sea and are joined for vehicles; the trailer's shape |
| 440 | 440 (the engine at 383) | - | - | WoWEngine only: the war map's AI checked on made earths; Mars, eras, period battle lines and new looks noted |
| 441 | 441 (the engine at 383) | - | - | WoWEngine only: the British Isles made again plays as the original's map: its numbers, names, homes and battle maps; border lines kept as land |
| 442 | 442 (the engine at 383) | - | - | WoWEngine only: the scripting language designed (SCRIPTING.md); weather, painting and era views noted |
| 443 | 443 (the engine at 383) | - | - | WoWEngine only: alien worlds and lava noted; what remains brought up to date |
| 444 | 444 (the engine at 383) | - | - | WoWEngine only: the state space's history kept, a line a change, held to the count by a test |
| 445 | 445 (the engine at 383) | - | - | WoWEngine only: preset ranges, true random and the Tour (Earth, Moon, Mars on tiny maps) noted |
| 446 | 446 (the engine at 383) | - | - | WoWEngine only: the release makes its Discord and Steam notes too (store-notes) |
| 447 | 447 (the engine at 383) | - | - | WoWEngine only: DECISIONS.md, the conversations' decisions kept; repair guidance and Discord ideas noted |
| 448 | 448 (the engine at 383) | - | - | WoWEngine only: v0.3.3 released; the version raised to 0.3.4; SYSTEMS.md, how the systems fit together |
| 449 | 449 (the engine at 383) | - | - | WoWEngine only: the v0.3.3 trailer planned, recorded and cut (TRAILER-033.md) |
| 450 | 450 (the engine at 383) | - | - | WoWEngine only: the Skirmish menu's Faction, Enemy and Role rows; battles against your own faction |
| 451 | 451 (the engine at 383) | - | - | WoWEngine only: the war map editor as a drawing program; earths made exactly as drawn (drawn=) |
| 452 | 452 (the engine at 383) | - | - | WoWEngine only: the earth editor's preview with thick borders; factions as plug-ins noted (far future) |
| 453 | 453 (the engine at 383) | - | - | WoWEngine only: the editors bound together (Ctrl+F1-F8); homes put by hand; the drawing's New seed; new ideas noted |
| 454 | 454 (the engine at 383) | - | - | WoWEngine only: the drawing's Add sector (jelly), Keep shape, Place sector, Border brush; the v0.3.4 plan |
| 455 | 455 (the engine at 383) | - | - | WoWEngine only: the drawing's tools as functions and scripts (--draw-script); sector tools; the wheel's tools |
| 456 | 456 (the engine at 383) | - | - | WoWEngine only: Smooth, Roughen, Coast, Mirror; the brush slider; the relief view; Ctrl+F4 from the drawing |
| 457 | 457 (the engine at 383) | - | - | WoWEngine only: the drawing's View kept; the preview shaded alike (V); the zoom into the drawing |
| 458 | 458 (the engine at 383) | - | - | WoWEngine only: the battle map editor's placing by hologram |
| 459 | 459 (the engine at 383) | - | - | WoWEngine only: + and - on a war map editor counter's group |
| 460 | 460 (the engine at 383) | - | - | WoWEngine only: the battle map editor's Ctrl+drag with the hologram |
| 461 | 461 (the engine at 383) | - | - | WoWEngine only: every battle map element dragged, groups by hand, the pod in the menu |
| 462 | 462 (the engine at 383) | - | - | WoWEngine only: the game's own Build Lists in the battle map editor (option) |
| 463 | 463 (the engine at 383) | - | - | WoWEngine only: B, N and M keys; right-click cancels a drag |
| 464 | 464 (the engine at 383) | - | - | WoWEngine only: travelling units handled in the editors |
| 465 | 465 (the engine at 383) | - | - | WoWEngine only: longer menu pages by the screen's room (option) |
| 466 | 466 (the engine at 383) | - | - | WoWEngine only: [Menu pages] limits |
| 467 | 467 (the engine at 383) | - | - | WoWEngine only: a mod's own menu page limits (mod.txt) |
| 468 | 468 (the engine at 383) | - | - | WoWEngine only: each list's own menu room |
| 469 | 469 (the engine at 383) | - | - | WoWEngine only: the editor's Build Lists with the other side's types |
| 470 | 470 (the engine at 383) | - | - | WoWEngine only: the editor's choice of icon set for the other side's types |
| 471 | 471 (the engine at 383) | - | - | WoWEngine only: notes on the leftover Build List icons |
| 472 | 472 (the engine at 383) | - | - | WoWEngine only: the leftover Build List icons filtered |
| 473 | 473 (the engine at 383) | - | - | WoWEngine only: the pod in the editor's Build Lists, harmless editor pods |
| 474 | 474 (the engine at 383) | - | - | WoWEngine only: Build List tooltips with descriptions |
| 475 | 475 (the engine at 383) | - | - | WoWEngine only: pods' landing sector and load chosen or drawn |
| 476 | 476 (the engine at 383) | - | - | WoWEngine only: pods requested from the Build List, the sector picked on the war map |
| 477 | 477 (the engine at 383) | - | - | WoWEngine only: pods researched as a unit (General Enhancements), then built; "IMAGE NOT FOUND" research pictures |
| 478 | 478 (the engine at 383) | - | - | WoWEngine only: skirmish forces by unit type (ticks and numbers); builders rarely drawn |
| 479 | 479 (the engine at 383) | - | - | WoWEngine only: war map editor counters dragged between sectors, Ctrl+Z |
| 480 | 480 (the engine at 383) | - | - | WoWEngine only: the battle map editor's pause, orders waiting |
| 481 | 481 (the engine at 383) | - | - | WoWEngine only: buildings placed on the war map in the editors (B) |
| 482 | 482 (the engine at 383) | - | - | WoWEngine only: undo and redo of war map orders in play ([Modern] "Undo in play") |
| 483 | 483 (the engine at 383) | - | - | WoWEngine only: a Multiverse game's home moved in the editor, its base with it |
| 484 | 484 (the engine at 383) | - | - | WoWEngine only: the war map drawing's Move (a sector's whole outline moved) |
| 485 | 485 (the engine at 383) | - | - | WoWEngine only: WoWRevived.ini written as live lines, not commented examples |
| 486 | 486 (the engine at 383) | - | - | WoWEngine only: Unit records over the battle map editor's battle (E); mods' units.txt |
| 487 | 487 (the engine at 383) | - | - | WoWEngine only: scenery placed from U (kept beside the save), resource buildings on U, O shows the path nodes |
| 488 | 488 (the engine at 383) | - | - | WoWEngine only: AI tables over the battle map editor's battle (A); mods' ai.txt |
| 489 | 489 (the engine at 383) | - | - | WoWEngine only: the game's texts over the battle map editor's battle (T); mods' texts.txt |
| 563 | 563 (the engine at 383) | - | - | WoWEngine only: the Skirmish menu's earth as a small editor (homes dragged, leans=) |
| 564 | 564 (the engine at 383) | - | - | WoWEngine only: carriers on the war map, Flying Machines and Ironclads taking land units (5.10) |
| 577 | 577 (the engine at 383) | - | - | WoWEngine only: the research screen in pages; Pods and research menu (5.10) |
| 578 | 578 (the engine at 383) | - | - | WoWEngine only: the Windows and macOS builds fixed, tools/platform-check.sh (5.12) |
| 579 | 579 (the engine at 383) | - | - | WoWEngine only: replays joined part way, a favourite from any battle (5.14) |
| 580 | 580 (the engine at 383) | - | - | WoWEngine only: carried units drawn with their carrier, Humans carrying in skirmishes, the carrying seeds (5.10 done) |
| 581 | 581 (the engine at 383) | - | - | WoWEngine only: scenery stays destroyed and rebuilt from the economy, The map's buildings menu (5.13) |
| 582 | 582 (the engine at 383) | - | - | WoWEngine only: the pods' craters kept, the scenery's war map events (5.13) |
| 583 | 583 (the engine at 383) | - | - | WoWEngine only: the map's own buildings in the Build List, each a [Mods] switch (5.13 done) |
| 584 | 584 (the engine at 383) | - | - | WoWEngine only: the war map editor's Resource views, the wheel changing a sector's deposits (5.11) |
| 585 | 585 (the engine at 383) | - | - | WoWEngine only: F6 Holdings view, F7 tally, [Macros] function keys (5.11) |
| 576 | 576 (the engine at 383) | - | - | WoWEngine only: carrying research, the Landers' and Handling grades (5.10) |
| 575 | 575 (the engine at 383) | - | - | WoWEngine only: carriers as table entries, Observation Balloons carry, [Modern] "Carriers" (5.10) |
| 574 | 574 (the engine at 383) | - | - | WoWEngine only: carrying in skirmish battles (carry=), riders set down beside their carrier (5.10) |
| 573 | 573 (the engine at 383) | - | - | WoWEngine only: carrying in battle, riders aboard, Unload (U), held fire (5.10's battle half) |
| 572 | 572 (the engine at 383) | - | - | WoWEngine only: demo battles taken over, paused, again, favourites; recent and favourite seeds; the Pause key (5.14) |
| 571 | 571 (the engine at 383) | - | - | WoWEngine only: group icons by type, [Modern] "Group icons" (5.5, Phase 5 done) |
| 570 | 570 (the engine at 383) | - | - | WoWEngine only: made battle maps larger than the borrowed ones, mapgrow= (5.5, 5.9) |
| 569 | 569 (the engine at 383) | - | - | WoWEngine only: each home's own strength, homestrength= (5.7 done) |
| 568 | 568 (the engine at 383) | - | - | WoWEngine only: Data Analysis (the table, counting options and playthroughs); the Skirmish earth's wheel controls (5.7) |
| 567 | 567 (the engine at 383) | - | - | WoWEngine only: battle maps dealt by sector size, mapscale=1 (5.9) |
| 566 | 566 (the engine at 383) | - | - | WoWEngine only: the British Isles past 30 sectors, broken up inside the original's borders; the drawing's Break up (5.8) |
| 565 | 565 (the engine at 383) | - | - | WoWEngine only: a double click on the Skirmish menu's earth opens a sector's battle map editor, and back (5.7) |
| 562 | 562 (the engine at 383) | - | - | WoWEngine only: the opening battle (opening=, "opening battle ="); make_release's zip name |
| 561 | 561 (the engine at 383) | - | - | WoWEngine only: road, railway and bridge brushes in the battle map editor (roads=) |
| 560 | 560 (the engine at 383) | - | - | WoWEngine only: the side swap's full swap; the demo battles' own menu; the Skirmish earth beside the menu |
| 559 | 559 (the engine at 383) | - | - | WoWEngine only: WoWEngine.ini, the menus laid out from a file; make_release finds Visual Studio's CMake |
| 558 | 558 (the engine at 383) | - | - | WoWEngine only: the playlist written by the install (ripped tracks only); make_release.py builds the original's DLLs from WoWPatches |
| 557 | 557 (the engine at 383) | - | - | WoWEngine only: the original game's exe and DLLs copied before every start from the launcher (_inmm.dll not found), a missing one named |
| 556 | 556 (the engine at 383) | - | - | WoWEngine only: each bot its own computer player (bots=own, More choices "Computer sides"; 5.3) |
| 555 | 555 (the engine at 383) | - | - | WoWEngine only: network skirmishes (Host Game, Campaign: Skirmish, bots on both machines), effects in the order made (a match's step), round 551's options and the other sides' colours on menus |
| 554 | 554 (the engine at 383) | - | - | WoWEngine only: two to four bases on one battle map (bases= in a battle skirmish, the More page's Sides row) |
| 553 | 553 (the engine at 383) | - | - | WoWEngine only: teams and allies on a battle map (teams= in a battle skirmish) |
| 552 | 552 (the engine at 383) | - | - | WoWEngine only: three or four sides on a battle map (sides=3/4 in a battle skirmish), Phase 5 begun |
| 551 | 551 (the engine at 383) | - | - | WoWEngine only: the demo battles and replays watched in 3D, the replay clock, F9 hides the HUD (Phase 4 done) |
| 550 | 550 (the engine at 383) | - | - | WoWEngine only: the right button's menu and building in the 3D view, riding too; the mirrored backs taken out |
| 549 | 549 (the engine at 383) | - | - | WoWEngine only: riding a unit in Walk about, the Martian HUD, the panels in the 3D view |
| 548 | 548 (the engine at 383) | - | - | WoWEngine only: the battle running in Walk about's 3D view, orders there, watching, buildings' backs |
| 547 | 547 (the engine at 383) | - | - | WoWEngine only: Walk about's buildings as 3D models, glides between views, building OBJs |
| 546 | 546 (the engine at 383) | - | - | WoWEngine only: Walk about's units as their own 3D models |
| 545 | 545 (the engine at 383) | - | - | WoWEngine only: Walk about drawn in true 3D, smooth and clean |
| 544 | 544 (the engine at 383) | - | - | WoWEngine only: the battle from above, panned and turned (Walk about, Shift+F8) |
| 543 | 543 (the engine at 383) | - | - | WoWEngine only: Phase 3 done (the checks, five languages, docs) |
| 542 | 542 (the engine at 383) | - | - | WoWEngine only: real earths' lakes and borders from files (3.5) |
| 541 | 541 (the engine at 383) | - | - | WoWEngine only: new villages from the seed, lands=4; no undrawable cells (3.4 done) |
| 540 | 540 (the engine at 383) | - | - | WoWEngine only: made battle maps' crags on ridges (3.4) |
| 539 | 539 (the engine at 383) | - | - | WoWEngine only: made battle maps' towns moved by the seed, lands=3 (3.4) |
| 538 | 538 (the engine at 383) | - | - | WoWEngine only: the original's battle maps catalogued (3.4); scale and AI ideas noted as toggles |
| 537 | 537 (the engine at 383) | - | - | WoWEngine only: made battle maps' slopes measured as the original's (3.4) |
| 536 | 536 (the engine at 383) | - | - | WoWEngine only: made battle maps laid out as the original's (3.4) |
| 535 | 535 (the engine at 383) | - | - | WoWEngine only: made battle maps draped, banks eased (3.4) |
| 534 | 534 (the engine at 383) | - | - | WoWEngine only: scenery on made battle maps, lands=2 (3.4) |
| 533 | 533 (the engine at 383) | - | - | WoWEngine only: the Martian map's weather moving (3.2c) |
| 532 | 532 (the engine at 383) | - | - | WoWEngine only: real earths anywhere, realat= and realscale= (3.5) |
| 531 | 531 (the engine at 383) | - | - | WoWEngine only: the Martian weather on made earths (3.2c) |
| 530 | 530 (the engine at 383) | - | - | WoWEngine only: real earths from a heights file at the original's scale (3.5) |
| 529 | 529 (the engine at 383) | - | - | WoWEngine only: the Human map's grid measured and drawn on made earths (3.2b) |
| 528 | 528 (the engine at 383) | - | - | WoWEngine only: the Text colours page and the Made earths' look page (3.3c) |
| 527 | 527 (the engine at 383) | - | - | WoWEngine only: the colour brush on made earths, tint= (3.3b) |
| 526 | 526 (the engine at 383) | - | - | WoWEngine only: the relief look's settings and colours files (3.3a) |
| 525 | 525 (the engine at 383) | - | - | WoWEngine only: rivers on made earths from the relief (3.1b) |
| 524 | 524 (the engine at 383) | - | - | WoWEngine only: made earths painted from their relief (3.1a); Phase 3 amended |
| 523 | 523 (the engine at 383) | - | - | WoWEngine only: Phase 3 laid out |
| 522 | 522 (the engine at 383) | - | - | WoWEngine only: the state browser in the game |
| 521 | 521 (the engine at 383) | - | - | WoWEngine only: the research in the state browser |
| 520 | 520 (the engine at 383) | - | - | WoWEngine only: the state browser begun |
| 519 | 519 (the engine at 383) | - | - | WoWEngine only: the Load lists sorted |
| 518 | 518 (the engine at 383) | - | - | WoWEngine only: saves scanned, fixed and sorted |
| 517 | 517 (the engine at 383) | - | - | WoWEngine only: each save block's own version |
| 516 | 516 (the engine at 383) | - | - | WoWEngine only: the original's limits measured |
| 515 | 515 (the engine at 383) | - | - | WoWEngine only: the icon frames listed by use |
| 514 | 514 (the engine at 383) | - | - | WoWEngine only: scenery in the editor's Build Lists |
| 513 | 513 (the engine at 383) | - | - | WoWEngine only: both sides in every Build List |
| 512 | 512 (the engine at 383) | - | - | WoWEngine only: made icons for every type without one |
| 511 | 511 (the engine at 383) | - | - | WoWEngine only: the original earth with its homes moved |
| 510 | 510 (the engine at 383) | - | - | WoWEngine only: map preview on the skirmish menus |
| 509 | 509 (the engine at 383) | - | - | WoWEngine only: neutral sectors in random campaigns (neutral=) |
| 508 | 508 (the engine at 383) | - | - | WoWEngine only: seed chains (SaveGame\Chains), Next in the chain |
| 507 | 507 (the engine at 383) | - | - | WoWEngine only: saved seeds in every seed box (Ctrl+L) |
| 506 | 506 (the engine at 383) | - | - | WoWEngine only: the menu-built editors filling the window ([Editor] Full window) |
| 505 | 505 (the engine at 383) | - | - | WoWEngine only: the HUD's pieces movable (layout.txt, [Layout]) |
| 504 | 504 (the engine at 383) | - | - | WoWEngine only: Menu layout, every menu mirrored and flipped |
| 503 | 503 (the engine at 383) | - | - | WoWEngine only: Mirror / Flip layout in the earth editor and Reshape by points |
| 502 | 502 (the engine at 383) | - | - | WoWEngine only: HUD layout, the maps' panels mirrored and flipped |
| 501 | 501 (the engine at 383) | - | - | WoWEngine only: the themed Editors list on the game's sepia title picture with the Rage logo |
| 500 | 500 (the engine at 383) | - | - | WoWEngine only: the tool menu in Reshape by points too |
| 499 | 499 (the engine at 383) | - | - | WoWEngine only: the drawing's right-click tool menu in the game's popup plates |
| 498 | 498 (the engine at 383) | - | - | WoWEngine only: Reshape by points and the earth editor's preview in the side's look |
| 497 | 497 (the engine at 383) | - | - | WoWEngine only: play's placement hologram ([Modern] Placement hologram) |
| 496 | 496 (the engine at 383) | - | - | WoWEngine only: the drawing in the side's own look ([Editor] Theme, T) |
| 495 | 495 (the engine at 383) | - | - | WoWEngine only: the war map's own look as the earth editors' third view; Ctrl+Tab cycles the editors |
| 494 | 494 (the engine at 383) | - | - | WoWEngine only: the editors' hand checks (2.7); E edits a sector; walk-about keys fixed in the battle map editor |
| 493 | 493 (the engine at 383) | - | - | WoWEngine only: exports for the original warn first in one line, chosen again to go ahead; Phase 2 laid out |
| 492 | 492 (the engine at 383) | - | - | WoWEngine only: more than 30 sectors (up to 50), warned once at 30; the save's own SCTN block for 31 on; Phase 1 done |
| 491 | 491 (the engine at 383) | - | - | WoWEngine only: the TEXT, OBJ and SFX editors (Ctrl+F8-F10) on one .ojd core; replays keep their data and save nothing while playing |
| 490 | 490 (the engine at 383) | - | - | WoWEngine only: the AI editor (Ctrl+F7): AI.ojd explained and edited, kept to the original by default |
| 586 | 586 (the engine at 383) | - | - | WoWEngine only: the menu editor on Ctrl+F11 (5.11 done) |
| 587 | 587 (the engine at 383) | - | - | WoWEngine only: RideCameras.ini, each unit type's riding camera, auto from its model, read again when it changes (4.6) |
| 588 | 588 (the engine at 383) | - | - | WoWEngine only: Phase 7 begun, every TASKLIST [~] item finished or split (7.1); a random campaign's own pods, pods= and podhours= |
| 589 | 589 (the engine at 383) | - | - | WoWEngine only: the Modern game preset (7.7); preset files in Presets, each a row on the Presets menu |
| 590 | 590 (the engine at 383) | - | - | WoWEngine only: logs and clean-up (7.3): each setting changed in the log, the folders at the start, core/Tidy for the game's Presets and the launcher's Tidy the install |
| 591 | 591 (the engine at 383) | - | - | WoWEngine only: crowded battles faster (7.2): the view list sorted once a tick, the effects' and lights' views moved in one walk, the scenery in a grid for the steering |
| 592 | 592 (the engine at 383) | - | - | WoWEngine only: every menu fits 640x480 in five languages (7.4): tall menus on pages, wide rows widen the menu, long messages wrapped; tools/menu-check.sh |
| 593 | 593 (the engine at 383) | - | - | WoWEngine only: the docs read through (7.5): README section 15, guides and shipped readmes put right against the code; a mod's icons win over the game folder's |
| 594 | 594 (the engine at 383) | - | - | WoWEngine only: the other side's units on routes kept theirs through a save (RTSD block; TASKLIST B1); health boxes in rows of 5 under the group icons (H1) |
| 595 | 595 (the engine at 383) | - | - | WoWEngine only: the contested sectors' battles in the editor's order, one after another (BTLQ block; the editor's sector menu; [Modern] "Battle order") |
| 596 | 596 (the engine at 383) | - | - | WoWEngine only: the war map's counters' health boxes in rows too ([Modern] "Health boxes a row"; H1) |
| 597 | 597 (the engine at 383) | - | - | WoWEngine only: a smaller install (7.9): Dat.wow packed tighter, the music as FLAC, checked; _inmm.dll plays FLAC ([Install] "Smaller archives", "Music as FLAC") |
| 598 | 598 (the engine at 383) | - | - | WoWEngine only: the music ripped straight to FLAC; the launcher's Tidy or shrink a page, offering only what's left ([Install] "Packed Dat.wow") |
| 599 | 599 (the engine at 383) | - | - | WoWEngine only: a new install no longer lists its music as replaced |
| 600 | 600 (the engine at 383) | - | - | WoWEngine only: paged menus tidied, the models page keeps the music, the reskin dump readable with progress |
| 601 | 601 (the engine at 383) | - | - | WoWEngine only: the launcher's Tidy row hidden once there's nothing to tidy or shrink |
| 602 | 602 (the engine at 383) | - | - | WoWEngine only: menus split into pages only when the screen needs it |
| 603 | 603 (the engine at 383) | - | - | WoWEngine only: the Windows CI's tests pass again |
| 604 | 604 (the engine at 383) | - | - | WoWEngine only: v0.3.4's release notes and steps |
| 605 | 605 (the engine at 383) | - | - | WoWEngine only: v0.3.4 out, the version 0.3.5; several defence guns selected by Shift, mined wire set off by walkers and breaking post by post, the cheat's build times in battle |
| 606 | 606 (the engine at 383) | - | - | WoWEngine only: the railway station (7.8's first part), an IOB made from a model for the normal view and a mesh for Walk about, beside the line in sectors 8, 10, 16 and 19 |
| 607 | 607 (the engine at 383) | - | - | WoWEngine only: railways read from every map's ground as lines; railway stations snap beside the pair of tracks at their heading (red elsewhere, X or the wheel for the other side), 360 headings |
| 608 | 608 (the engine at 383) | - | - | WoWEngine only: the railway stations' two bonuses as options, Station production (10% a station, 10% more a pair) and Reinforcements by rail (land legs from or to a held station sector faster), the Humans' |
| 609 | 609 (the engine at 383) | - | - | WoWEngine only: balance for network matches, measured in the arena (the Martians stood in 14 of 20 settled battles of equal forces); the host's Balance row ([Multiplayer] "Sides"): even by default, as the original, or a 10-30% edge for the Humans or 10-20% for the Martians. |
| 610 | 610 (the engine at 383) | - | - | WoWEngine only: the Matter Transfer Station restored (research beside the Repair Facility, built by the Martian constructors, on by default) with its two bonuses as options (Matter transfer: station sectors pool supply; Organisation: half the time between station sectors); the research screen's fallback for "Unused" and "not used" done lines. |
| 611 | 611 (the engine at 383) | - | - | WoWEngine only: railways between a made earth's sectors (rails= in the seed, the earth editor's Railways row), each leaving its battle map facing the sector it runs to so neighbouring maps join; [Modern] "Stations on every railway" (off) places stations by rule on any map's railways. |
| 612 | 612 (the engine at 383) | - | - | WoWEngine only: made railways cross as the original's diamond (each line's rails over the other's gravel) and run through their junction in pairs; stations by rule beside the rails facing them; automated translation noted for later (Greek, then Russian, then every language). |
| 613 | 613 (the engine at 383) | - | - | WoWEngine only: a made earth's sectors take the build sites of the map they borrow (no more base in the Thames on London's map); the war map's painting for made earths (Blocks, Layers, Relief) on Colours, More colours, Made earths' look, Relief the default; made battle maps (lands=4) the menus' default, keeping the original's ground kinds (roads, shallows, rail bed); docs/MAPGEN.md, the battle map structure analysed with a plan. |
| 614 | 614 (the engine at 383) | - | - | WoWEngine only: made battle maps' railways levelled as the originals' are (measured: a bed's corners 0.1-4 apart; [Modern] "Level made railways", on); menus opened from the battle map or war map drawn over it; Keys on both maps' menus; the paged-menus row's wide backing; a made earth's war map picture at least 1921 x 1081. |
| 615 | 615 (the engine at 383) | - | - | WoWEngine only: a campaign can't begin without a name (at least one character, as the original); closing the war map's or battle map's menu no longer stops the music playing. |
| 616 | 616 (the engine at 383) | - | - | WoWEngine only: the music plays on past the war map's and battle map's menus with WoW Engine's options off too; [WoW Engine] "Music plays on past the menus" (on, in Sound Control). |
| 617 | 617 (the engine at 383) | - | - | WoWEngine only: the pointer stays where the mouse is as the war map's and battle map's menus open and close on pictures larger than 640 x 480. |
| 618 | 618 (the engine at 383) | - | - | WoWEngine only: a sector is the winner's as the battle is decided on the battle map, so the winner's constructors can build there at once. |
| 619 | 619 (the engine at 383) | - | - | WoWEngine and the installer: sector 8's railway fork, a faded block in the original map, given its gravel in LAND08.CLS itself (MAPS.WoW at install, or as the map loads). |
| 620 | 620 (the engine at 383) | - | - | WoWEngine, WoWLauncher and the installer: sector 8's fork outline repaired too; MAPS.WoW repaired on update. |
| 621 | 621 (the engine at 383) | - | - | WoWEngine, WoWLauncher and the installer: sector 22's hole put in MAPS.WoW; Phase O (the original executable from the new launcher) planned. |
| 622 | 622 (the engine at 383) | - | - | WoWLauncher and the installer: the original game's Larger Minimaps (made at twice the size, swapped into MAPS.WoW as it starts); the original game's options page begun. |
| 623 | 623 (the engine at 383) | - | - | WoWLauncher: the original game's options page with all of the old launcher's settings and its Advanced page; the loose minimaps gone from the release. |
| 624 | 624 (the engine at 383) | - | - | WoW Engine: an optional password for network matches (protocol 5, a hash of the host's challenge, never saved); the task list and the documentation checked against the code. |
| 625 | 625 (the engine at 383) | - | - | WoW Engine: a Command Post (or Communications Centre) can be built in sectors fighting on London's or the Grampians' map that aren't a home (a player's report). |
| 626 | 626 (the engine at 383) | - | - | WoW Engine: losing either capital ends the war as in the original; on moved homes and made earths a win now plays VICTORY; the voice after a failed attack or a held defence says so. |
| 627 | 627 (the engine at 383) | - | - | WoW Engine: the seasonal touches always on; the old setting leaves WoWRevived.ini at the next start, an install or reinstall. |
| 628 | 628 (the engine at 383) | - | - | WoW Engine: the Martian Power Plant powers the electric fences; units reach their route's end next visit; retreat moves the counters and the arrows have tooltips; war map resource bars clickable; battle map Scroll Speed. |
| 629 | 629 (the engine at 383) | - | - | WoW Engine: Lock the mouse and Smooth key scrolling options; the war map's clock speeds rebindable; Original Options under Modern Gameplay. |
| 630 | 630 (the engine at 383) | - | - | WoW Engine: the Martian electric fence laid with no Power Plant starts with its wires hidden, as in the original. |
| 631 | 631 (the engine at 383) | - | - | WoW Engine: war map zoom; the war map clock at the original's speeds (speeds 5-10 were too slow). |
| 632 | 632 (the engine at 383) | - | - | WoW Engine: walk about's and the earth drawing's keys, and the battle map's F8, F9, X, Delete and Insert, can be changed on the Keys pages. |
| 633 | 633 (the engine at 383) | - | - | WoW Engine: every key can be moved (Keys, Every key), modifiers and clicks too, for accessibility. |
| 634 | 634 (the engine at 383) | - | - | WoW Engine: Auto Resolve weighs each side's strength (the original's AI figures), not the number of units; the large battle map's (M) dots in the right places again. |
| 635 | 635 (the engine at 383) | - | - | WoW Engine: a war map message coming up while the mini-map is dragged lets the drag go (the map no longer follows the mouse with the button up). |
| 636 | 636 (the engine at 383) | - | - | WoW Engine: v0.3.5's release notes and release steps ready; docs on an older version number brought up to date. |
| 637 | 637 (the engine at 383) | - | - | WoW Engine: taking a sector says "Attack successful" again; closing the window saves the campaign; a save that can't be written says so. |
| 638 | 638 (the engine at 383) | - | - | WoW Engine: a defence under construction shows only its base (no turret turning without firing) until it's built. |
| 639 | 639 (the engine at 383) | - | - | WoW Engine: the plan for procedural battle maps that match the war map (docs/PROCEDURAL-MAPS.md); no change to the game. |
| 640 | 640 (the engine at 383) | - | - | WoW Engine: procedural Multiverse battle maps (lands=5, experimental) that match the war map around the sector; units come in from the side they came from. |
| 641 | 641 (the engine at 383) | - | - | WoW Engine: procedural battle maps build their own farms, villages, towns, landmarks and bridges by rule (mapgen=2). |
| 642 | 642 (the engine at 383) | - | - | WoW Engine: procedural battle maps keep every way in on the main land, bridge or embank their railways with nothing built on the track, and give coastal towns docks (mapgen=3). |
| 643 | 643 (the engine at 383) | - | - | WoW Engine: procedural battle maps measured against the 30 originals (`wowdump --mapgen-check`), no road across the computer's base sites and woods as dense as the originals' (`mapgen=4`), every generator pinned in the tests and the land in the network check. |
| 644 | 644 (the engine at 383) | - | - | WoW Engine: procedural battle maps carve the war map's own rivers along the same course (`mapgen=5`), so neighbours meet at their border, and the war map draws them. |
| 645 | 645 (the engine at 383) | - | - | WoW Engine: Multiverse earths get their own towns and roads, drawn on the war map and laid by every procedural battle map along the same course (`mapgen=6`). |
| 656 | 656 (the engine at 383) | - | - | WoW Engine: London's river carried on (`mapgen=12`): the Humans' home river is the earth's own main stream, over the neighbouring battle maps to the sea, bridged, shown on the war map, each earth's its own way. |
| 655 | 655 (the engine at 383) | - | - | WoW Engine: procedural battle maps are the menus' default (`lands=5`, matching the war map); the remixed and original maps still a choice; old seeds play as before. |
| 654 | 654 (the engine at 383) | - | - | WoW Engine: procedural battle maps get big hills with steep scarps and sea cliffs (`mapgen=11`); the Martians' home on a stepped plateau like the Grampians, a river past the Humans' like London's, the made earths' homes on the capitals' own plans; the game over can no longer be dodged, and `Losing the capital ends the game` (Modern Gameplay, on) can let the war go on. |
| 653 | 653 (the engine at 383) | - | - | WoW Engine: procedural battle maps tidier and calmer (`mapgen=10`): no specks of rock, brown or meadow, fields gathered into larger farmlands, smoother land with more level ground between the hills, and rivers that bend. |
| 652 | 652 (the engine at 383) | - | - | WoW Engine: procedural battle maps look more like the originals (`mapgen=9`): fields in large blocks of one colour, broader patches of grass, crags standing up on the war map's rock, and winding necks with ragged ends to the ways in from the sea. |
| 651 | 651 (the engine at 383) | - | - | WoW Engine: procedural battle maps measured against their war map (`wowdump --mapgen-check`'s match measure), on five earths, in the arena and in a gallery, ready for the owner to make them the default; the arena's table counts every battle. |
| 650 | 650 (the engine at 383) | - | - | WoW Engine: battle maps' ground painted on all the cores, the same maps three times faster on four (the largest under a second); each map's making timed in the log; phase 14 done. |
| 649 | 649 (the engine at 383) | - | - | WoW Engine: Pack for the original game and `wowdump --package` make procedural battle maps for WoW.exe from a `lands=5` line, within the original's limits; phase 13 done. |
| 648 | 648 (the engine at 383) | - | - | WoW Engine: a procedural sector's battle map can be made again from the menu's earth (Alt and the wheel over it; `sectorseed=` in the seed line), the rest of the earth unchanged. |
| 647 | 647 (the engine at 383) | - | - | WoW Engine: Multiverse earths lay their own railways town to town, drawn on the war map and laid by every procedural battle map along the same line (`mapgen=8`); no building or tree is left on any battle map's railway. |
| 646 | 646 (the engine at 383) | - | - | WoW Engine: Multiverse earths get their own fields, heath, rock and woods, tinted on the war map and followed by every procedural battle map's ground and woods (`mapgen=7`). |
