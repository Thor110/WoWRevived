# WoW Engine v0.3.4

WoW Engine rebuilds Jeff Wayne's 'The War Of The Worlds' (1998) for Windows, macOS and Linux, played from the
original game's discs or disc images. Everything new is an option: a fresh install plays as the original game; one
button in Game Options turns WoW Engine's options on, and Game Options, Presets has Every modern option on and the
new Modern game preset for the rest.

## Getting started

1. Extract the zip for your system anywhere you like.
2. Start **WoWInstaller** (WoWInstaller.cmd on Windows, .command on macOS, .sh on Linux) and give it the discs, or
   their .iso or .bin/.cue images (the music needs the discs or .bin/.cue). The music is ripped straight to lossless
   FLAC and the game's Dat.wow packed tighter, every file checked before it's kept: about 160 MB smaller than before.
3. From then on, **WoWLauncher** starts the game as either side. Its Options page has the patch notes, the manual,
   every guide, the language, Install again or repair and, on Windows, the original game itself.

Updating from v0.3.3 or an older WoWRevived: extract this release over it and start WoWLauncher; it brings the install
up to date by itself. Its Options page then offers **Tidy or shrink the install** to make an existing install smaller
too (the music to FLAC, Dat.wow packed); the row goes away once there's nothing left to do.

## What's new since v0.3.3

- **Editors that work together**: Ctrl+F1 to Ctrl+F10 and Ctrl+Tab move between every editor. The war map editor is a
  drawing program (paint, fill, add, place, move, split, merge and break up sectors, up to 50 of them, the British
  Isles included); the battle map editor drags units, buildings and scenery, pauses the battle while you work, and
  lays roads, railways and bridges; the AI, TEXT, OBJ and SFX editors open the game's data, kept to what the original
  game loads unless you say otherwise; Ctrl+F11 edits any menu where it stands.
- **Made earths that look made**: war maps painted from their own hills and seas, with rivers, terrain you can paint,
  and the Martian map's weather; real-world earths from a heights file at the original map's scale (lakes, borders and
  all); made battle maps with the original's towns, villages and farms, and bigger maps for bigger sectors.
- **3D**: Walk about (F8, an option) is true 3D now, every machine and building its own model; P runs the battle round
  you, C follows the fighting, R rides a unit (the Martians inside the green Martian HUD the PC game never used), each
  unit type's camera in RideCameras.ini. Demo battles and replays can play in 3D.
- **Skirmishes and sides**: three or four sides, teams and two to four bases on one map, each bot its own computer
  player; skirmishes hosted as network matches; the Skirmish menu's map is a small editor (drag the HQs, roll the wheel
  for strength, neutral sectors, the hour, pods); games that open on a battle; seed chains and Ctrl+L for every saved
  seed; each side's units chosen by type.
- **Modern Gameplay options** (all off by default): Flying Machines, Ironclads and Observation Balloons carrying units,
  by research if you like; houses and woods that stay destroyed and are rebuilt; the map's own buildings in the Build
  List; pods where and when you choose, ordered from the factories or researched; both sides' Build Lists; Undo in
  play (Ctrl+Z on the war map).
- **Demo battles**: take one over with Enter, pause, keep favourites, join a replay part way.
- **Menus and the HUD**: menus laid out from WoWEngine.ini, mirrored or flipped, every text colour a setting; every
  menu fits 640 x 480 in all five languages and is split into pages only when your screen needs it; health boxes five to
  a row; group icons for big battles; Data Analysis on Game Options.
- **Saves**: WoWEngine --scan-saves finds and fixes problems, keeping the old file; --state lists and edits every
  value in a save; Resume Campaign can sort by campaign; saving anything for the original game says first what it will
  change.
- **Dump the game for reskinning** writes models as OBJ, sprites, land and palettes as PNG and the game's tables as
  text, with a progress page and Cancel.
- **Faster battles**: a crowded battle does less than half the work it did, an ordinary one about a quarter, each
  playing out exactly as before.
- **Presets** are text files now, with a Modern game preset; WoWRevived.ini comes out with every setting live.
- Fixes, among many: units caught moving between sectors when a game was saved came back as the wrong side's; starting
  the original game from the launcher could fail with "_inmm.dll was not found"; See them on their models stopped the
  music.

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
