# The lens: the original and the new, both ways (round 388, the owner)

The owner: "this original and old school game's rendering engine has been turned into a procedural game engine that
works both ways with its original and new form ... like a lens into its state space constraints via the original form
and the new expanded form."

## What it means

- **Every setting is a dimension, every limit a frame.** WoW Engine plays the original 1:1 with its settings at the
  original's values (Presets, As the original game; Game Options, Presets, The original game only hides everything
  new). The same settings opened up give the larger engine: any number of sectors (to 999, a toggle past it), earths of
  any size, groups up to the save format's 256, maps of any size, fractals, made battle maps.
- **The original's formats are the lens.** Anything WoW Engine makes can be held to the original's limits when asked,
  and then the original executable reads it: saves (groups split to its sizes, `--convert-save`), battle maps (Pack for
  the original game: MAPS.WoW, the .nsb scenery), war map pictures (.SPR, to come). Limits written down in
  ENGINE_LIMITS.md; the save editor's lens shows them in red as they're passed (the original would crash), never a lock.
- **Seeds all the way.** An earth, its battle maps, its fractals and its hand edits are a settings line: kept, shared,
  replayed and made again the same. Hand-made pictures (a war map background painted by hand, a texture) are the one
  thing a seed can't carry: they go in a mod beside the seed (README section 15 says so for players).
- **The frame for the original's war map.** When held to the original, an earth is the British Isles' frame: 1498 x 2544
  (the war map's mini-map takes only that shape), or the 1921-wide extended picture the engine swaps in for views wider
  than 1498 (MODERN.md "The war map's background": the original's picture with 423 columns of sea, so the mini-map and
  sectors line up). The engine frames a made earth into that size by itself, rather than two copies of a picture kept
  by hand.
- **Sieve both ways.** WoW Engine took Sieve's fractals (FRACTALS.md); the map formats and their limits are to become a
  dimension Sieve can walk (TASKLIST 0m).

## The crossover edge (round 390, the owner)

Where the two meet: an earth, a battle map or an .ojd file made or edited within the original's limits is a thing
both play. Crafting and editing maps and the .ojd files inside those limits is the crossover edge, where the new
engine's tools make the original game's content. Anything past it is WoW Engine's own, marked in red, never locked.
Up to 28 bots on the original map (2 players and 28 bots, one to each of its 30 sectors) is the same edge for players.

## In theory: the lens's sharp end, inside the original executable (round 391, the owner; an idea, not planned work)

The owner: a plugin or injection system that makes the new systems work in the original executable too, new
options, buttons and all, by side loading, as WoWRevived's own DLLs already do; the lens's tip tightened from the
original's side while WoW Engine scales it from the other.

**What there is to build on.** WoWRevived already loads code into the original WoW.exe:
`WoWPatches/Smackw32` (a stand-in SMACKW32.DLL the game loads for its videos; it plays the upscaled ones, finds which
build it's in, and patches bytes only where they match what it expects, `wow::PatchIfMatches`, as its credits hook at
0x405470 does) and `WoWPatches/_inmm` (a winmm driver). Either is a door in: code of ours running inside the game
before its first menu.

**The middle man.** FRONTEND.md has the original's menus down to their addresses: every full-screen menu is a
WFullScreenMenu (0x40A060) built by its own function (the main menu 0x405ED0, Game Options 0x408CF0, Quit 0x409460),
its buttons added by 0x40AA10 (the bottom one 0x40AB00), and each button's press a WM_COMMAND to WGame's handler
(0x402B80), which opens the next menu. So:

1. Hook WGame's handler (0x402B80): command ids the original never uses (WoW Engine's own, 0x9000 and up, already
   kept apart from the original's) go to the loaded DLL; the rest go on as before.
2. Hook a menu's builder after it adds its buttons: one more button (a "More..." page, or several) sending one of
   those ids. That's the middle-man page: between any two of the original's pages, holding pages of its own.
3. The DLL builds its pages with the original's own calls (0x40A060, 0x40AA10, the text at 0x40F6D0), so they look
   and fade as the original's do, and chain to any other page, the original's or its own: any menu anywhere, with
   any chain, as the engine's menus-as-data (TASKLIST, Phase 2) describes them; the same data could drive both.
4. A page's buttons then do what the original has no button for: set an option the DLL keeps (its ini, IniStore.h),
   swap the files the game reads next (a made earth's MAPS.WoW and .nsb, a save converted by the bridge, an .ojd
   inside its limits) before the original loads them, as the launcher's side-by-side plan (TASKLIST 49) would from outside.

**Its limits.** Only what the original's code can be pointed at: new files within its formats (the crossover edge),
options its code already reads, small patches checked byte for byte. New rules, more than 30 sectors, groups past
what it handles, all stay WoW Engine's. So the DLL sharpens the tip of the lens (everything the original can take,
reached from its own menus) and WoW Engine widens the rest; both read the same settings, seeds and menu data.

**Before any of it**: the original's builds differ (Smackw32 already tells them apart), every hook needs its
expected bytes checked first, and a page that fails must leave the original exactly as it was. Kept as an idea
(TASKLIST 50, Phase 8: the end of the list, round 391) and done there.

## A campaign made in an instant, for both games (round 404, the owner)

With the original's constraints switched on, a campaign generated at random in an instant (its earth held to the
British Isles' frame and 30 sectors, its battle maps packed for the original, its saves in the original's sizes) is at
once a campaign both executables play: WoW Engine everywhere, the original executable on Windows. Every seed a new
campaign for a 1998 game, as many as there are seeds. And the fun side of it the owner named: as many projects as
there are names for them (WoWRevived, WoWEngine, WoWExpanded, WoWUltimate...), the naming problem of a state space
without end. TASKLIST B5 and E1 make it a button.

Projects unite (round 405, the owner): since the owner's Alien Trilogy reimplementation went up, others' have appeared
as trailers. The same state-space way of working (the original as the lens, every variable a setting, seeds and
records) could join such projects rather than each starting again; worth suggesting to them.

## One ini for both executables (round 399, the owner)

The original game kept its settings and limits in the registry; WoWRevived's patches redirect them into
WoWRevived.ini (WoWPatches/Common/RegistryRedirect.h, IniStore.h), the same file WoW Engine and the new launcher read
and write. So the launcher and WoW Engine can set the original executable up as well as themselves, and every limit
that was a registry value (Max units in sector, Max boats in sector, the AI's multipliers, Pod Interval, the open
rates: the old launcher's Advanced Settings) is now a line in one ini, to be probed for its true range from either
side (TASKLIST J3, F6). The launcher's Options (round 399) start WoWRevived's patched WoW.exe on Windows: it's
packaged in resources/original for the Windows release only. The patches' DLLs (Smackw32.dll, the winmm driver),
which redirect its registry to the ini, are WoWRevived's own builds (WoWPatches) and go beside it.

## The tip: the Matter Transfer Station and the railways (round 394, the owner)

The railways and the Matter Transfer Station exist in the original game's data but do nothing there, which makes them
the tip of its state space, the very edge of what its save format and engine hold:

- **The Matter Transfer Station** (type 122, Martian; MODERN.md has all its data): a whole building in the data, with
  a model the save format can name. The owner once hex-edited it into a save, but through the display number (the
  model a placed object shows), so the object stood as a proxy for the picture and wasn't the station's own type. A
  station placed as itself may work in the original to some extent; nobody has mapped it out. WoW Engine's save editor
  offers it (in red), as the original holds it.
- **The Railway Platform** (type 59, Human): an object with a name and a counter but no model. In a level, or
  clicked on, the original shows nothing and crashes, so it must never be spawned in anything made for the original;
  the save editor leaves it out.
- **The railway tracks** on some original battle maps (tiles, models or both: to be found).

How far each goes in the original, mapped out by test with the .ojd files fully decoded (TASKLIST F2, 54), is the
sharp edge of the lens: the original's limits tuned finely enough to see the new engine's on the other side. In WoW
Engine they come last, as K1 (the station as a model and a resource boost) and K2 (the railway network in the editor).

## The finest tip: the .raw images and the effects (round 401, the owner)

The owner: "figure out the limits of the original particle system state space .raw files ... the super fine tip of
the game engine's state space and compatibility layover". What the game has (Dat.wow, read with `wowdump`):

| File | Size | What it is |
| --- | --- | --- |
| B-SHAD01.RAW | 1,024 (32 x 32) | the mask under a Martian building's foot (class 14; BATTLEMAP.md) |
| GUNSHOT.RAW | 16,384 (256 x 64) | the Human lorries' gun beams: an atlas of 16-pixel cells, 4 quads drawn from the gun to the target |
| HEATRAY.RAW | 24,576 (256 x 96) | the Martians' heat rays, the same way (BATTLEMAP.md "Made ... Animated") |
| HARROW1/2.RAW, MARROW1/2.RAW | 16,384 each | the war map's route arrows, each side's two (WARMAP.md) |

Seven files, 107,520 bytes of 8-bit palette indices (FFUH-compressed in the archive, all but the mask): every one of
them a picture the game draws as it is, so their state space is every pixel's 256 values, about 10^258,934 looks,
kept apart from the earths-and-maps count because it changes how the game looks, not what it plays. They can be
replaced as loose files: the owner swapped them by name in tests with the original executable (heatray.raw and
gunshot.raw renamed for each other, each side firing the other's beam), which proves the original's loose DAT
override works, so the launcher and WoW Engine can use the same overrides for both executables (nothing needs
renaming now; it's the proof). The rest of what looks like a particle system (explosions, smoke, sparks, debris, the cascading
explosions) is effect types in OBJ.ojd, each a sprite with its own record, spawned by the battle (BattleMap::
SpawnEffect, SpawnPart): their state space is those records' fields and the sprites' frames, mapped with the .ojd
work (TASKLIST F2, F5, F7). Hard to make new things for in the original (its formats and counts are fixed), simple to
map: the format is known.

The owner (round 401), kept as said: "it is a particle simulation or effects system and as such has its own near
infinite state space, potential for different coloured lasers, bullets and a dynamic or modular expandable system
where new research options and types of ammunition or special units and buildings can be scripted in or added in or
toggle in to any game mode." Only some of its limits live in OBJ.ojd; where the rest are is part of the mapping.

## Three lenses, mapped (round 395, the owner)

The original game's .ojd files and its executable are the true tip, now known inside and out. The aim is a map of the
state space under three possibilities:

1. **The original engine as it is**: how far it can be pushed with its own files alone (the .ojd structure may fix
   a cut feature where the executable already supports its type, or let a bonus be applied), found by test.
2. **The new engine**: every variable scalable without end (players, sectors, shapes, customisations, mods,
   interfaces, colour shades, factions and more).
3. **The original engine with injection** (TASKLIST 50, 54): its problems fixed and its limits raised as far as
   possible; a future thing.

Drawn as one figure, a line round a shape: the original's small, WoW Engine's large, each variable an axis, so a
player can see where any setting, map, mod or faction sits. For now the work is the first two, and the new engine
first: it's made ready, then the launcher and the rest are done after (Phases 7-8).

**Customisable factions** (round 395, the owner): factions made by players, downloaded and played as a favourite
side, each marked whether the original engine can play it (and never mixed in a multiplayer game unless both have
it). Where it can't, the game says why and helps convert it, through what it knows of the formats: the models, their
animations, the buildings, the abilities (and the cut ones).

**The unused right-click boxes** (round 395, the owner): the sprite files hold what look like right-click menus and
editor boxes the original never shows. Each to be found, read out (WoWViewer, FRONTEND.md) and, where it fits,
repurposed: the editors' tools, the right-click menus of the battle and war maps, wherever the hierarchy has room.

## The battleground (round 391, the owner)

"Guide it all such that the editor and tools all make it easy to manipulate and control the original and new
executable almost seamlessly so that the lens is a directly viewable battleground in a way through all the games
systems." Every editor and tool sends what it makes to either game and starts it there, so one change is seen in
both side by side; and, for fun, the original executable found at its true limits (where it really breaks, not
where its makers stopped) and given them through the DLL. TASKLIST Phase 8 (49-54), the end of the list.

## Side by side with the original (Windows; planned, TASKLIST 49)

- WoWLauncher able to start the original executable (WoWRevived's patched WoW.exe) as well as WoW Engine, from the same
  install, for comparing the two side by side: the original with its own limits (30 sectors, its sizes, no modern
  options or mods), WoW Engine with everything.
- The launcher as the comparison's state machine: a **map manager** and a **mod manager**, each map and mod carrying
  metadata on whether the original can load it; when the original is started, the files it needs moved into the places
  it reads them from (its MAPS.WoW, loose DAT .nsb files, saves under its names) and put back after; when WoW Engine is
  started, its own places. Old and new each keep their own spaces.
- Until then, for advanced players: WoWRevived's own release (its patched WoW.exe and launcher) installed beside WoW
  Engine's game folder reads the same game files, and WoW Engine's Pack for the original game and `--convert-save` make
  maps and saves it can load (README section 15).
- Whether a Windows release should carry the patched WoW.exe itself is the owner's to decide (it needs no more than the
  game files, but the launcher's options for it would need keeping too).

## For the trailer

Lines that explain it well, kept for the next trailer:

- "The original game's engine rebuilt, and turned into a procedural engine that works both ways: the original as a lens
  into the new, the new folding back into the original's formats."
- "Every setting a dimension; the original's limits the frame. Make a map, an earth or a save, and hold it to the
  original with one button: the original game plays it."
- "Everything is a seed: an earth, its battle maps, its fractals, its hand edits, all in one line."
- Shots: the British Isles in 30 colours turning into a made earth; a sector dragged out to sea becoming an island;
  sectors rolling like jelly; a fractal stamped into a battle map; the Keys screen's pages; the original game only
  switch turning everything off and back on; a made battle map packed and played in the original executable.
