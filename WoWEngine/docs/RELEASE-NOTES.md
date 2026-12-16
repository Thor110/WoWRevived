# WoW Engine v0.3.5

WoW Engine rebuilds Jeff Wayne's 'The War Of The Worlds' (1998) for Windows, macOS and Linux, played from the
original game's discs or disc images. Everything new is an option: a fresh install plays as the original game; one
button in Game Options turns WoW Engine's options on, and Game Options, Presets has Every modern option on and the
Modern game preset for the rest.

## Getting started

1. Extract the zip for your system anywhere you like.
2. Start **WoWInstaller** (WoWInstaller.cmd on Windows, .command on macOS, .sh on Linux) and give it the discs, or
   their .iso or .bin/.cue images (the music needs the discs or .bin/.cue). The music is ripped straight to lossless
   FLAC and the game's Dat.wow packed tighter, every file checked before it's kept: about 160 MB smaller than before.
3. From then on, **WoWLauncher** starts the game as either side. Its Options page has the patch notes, the manual,
   every guide, the language, Install again or repair and, on Windows, the original game itself.

Updating from v0.3.4 or an older WoWRevived: extract this release over it and start WoWLauncher; it brings the install
up to date by itself. Its Options page then offers **Tidy or shrink the install** to make an existing install smaller
too (the music to FLAC, Dat.wow packed); the row goes away once there's nothing left to do.

## What's new since v0.3.4

- **Every key can be changed**, for accessibility: the Keys menu (now on the war map and battle map's menus too) has
  every key the game reads, Walk about's keys and the earth drawing's keys. A key can stand in for any other, Ctrl,
  Shift and Alt included, or for a left or right click.
- **Players' reports, checked against the original game and fixed**:
  - The Martian Power Plant powers the electric fences again; fences laid with no plant show no wires.
  - Retreating through an arrow moves the counter as the original does.
  - Units sent across the map arrive where they were going.
  - Losing your capital loses the war on every earth, with the right ending.
  - The voice after a battle says what happened ("attack repelled" included).
  - Constructors can build as soon as a battle is won.
  - A Command Post can be built on London's and the Grampians' battle maps.
  - Several defence guns can be selected at once with Shift.
  - Mined wire walls trigger reliably and break up piecemeal.
  - The youlikeit cheat's build times show correctly in battle.
  - A defence under construction shows only its base until it's built.
  - Closing the window saves your campaign, and a save that can't be written says so.
  - Auto Resolve Battle goes to the stronger side by the original's own strength figures (two ironclads no longer
    lose to a lorry).
  - The war map's clock runs at the original's speeds.
- **New options**:
  - Lock the mouse inside the window (off by default).
  - Smooth key scrolling (off by default).
  - A war map zoom (on): +, - and the wheel, Z back to the game's own view.
  - Original Options (a button on Modern Gameplay): the original's own rules, such as the no-build border at a battle
    map's edge, each on a slider, with a button back to the original's values.
  - Music plays on past the menus (on).
- The war map's resource bars can be clicked as in the original, and the battle map's edge scrolling follows Scroll
  Speed.
- **Railways and stations**: small 1900s railway stations, built beside a railway and snapped to it, either side of
  the line. Made earths' railways run from battle map to battle map and cross like the original's. Two station
  bonuses, each an option: faster building and reinforcements by rail.
- **The Matter Transfer Station**: the Martian building the original names but never offers is restored, with two
  bonuses of its own, each an option.
- **Network matches**: a Balance setting (Even by default, as the original, or an edge for either side) and an
  optional password, never sent or kept as typed.
- **Made earths**: buildings stand on land, made battle maps are the default and keep the original's ground, and the
  detailed Relief painting of the war map is the default, with its choices on the Colours menu.
- **The original game from the launcher**: WoWLauncher's page for the original game has all of the old launcher's
  options and its Advanced page, plus Larger minimaps. Sector 22's terrain fix and sector 8's railway fix reach the
  original game too.
- **Smaller fixes**:
  - Menus opened in a battle or on the war map show that map behind them.
  - The war map picture fills large screens.
  - The mouse pointer no longer jumps as a map's menu opens.
  - A campaign must have a name to be saved.
  - The large battle map (M) shows its dots in the right places.
  - A message popping up while you drag the war map's mini-map no longer leaves the map following the mouse.

The full list, update by update, is PATCHNOTES.md beside the programs (and the launcher's Options, Patch notes).

## Good to know

- The civil wars are still a work in progress: their starting layouts are a first draft.
- New research pages (Pods from Mars, the carriers' research) show an "IMAGE NOT FOUND" picture until art is made for
  them.
- The original game (on Windows, the launcher's Options, Play with) plays the FLAC music with this release's
  _inmm.dll, which the launcher puts in place before each start.
- WoWRevived's HD movies are a separate download (https://github.com/Thor110/WoWRevived/releases/tag/loose, one
  zip for each release, about 600 MB): the launcher fetches them (Options, Install again or repair,
  Download the HD movies), or extract the zip for your language into the game's folder (each
  .mp4 beside its .smk) and they play (on Linux and macOS with ffmpeg installed); without them the original movies
  play.
- Found a problem? Send WoWEngine.log and WoWEngine.previous.log from the game's folder with a line on what
  happened (the WoWRevived Discord or a GitHub issue): they say what's needed to find it. This release is meant to
  bring in your reports, so every one helps.
- Everything about WoW Engine, with pictures, is in the WoWRevived README on GitHub (the WoW Engine section); the
  guides the release carries are in the launcher's Options, Guides and help.
