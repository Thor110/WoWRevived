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

## Side by side with the original (Windows; planned, TASKLIST 0p)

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
