# WoW Engine v0.3.3

WoW Engine rebuilds Jeff Wayne's 'The War Of The Worlds' (1998) for Windows, macOS and Linux, played from the
original game's discs or disc images. Everything new is an option: a fresh install plays as the original game; one
button in Game Options turns WoW Engine's options on, and Game Options, Presets, Every modern option on turns on
the rest.

## Getting started

1. Extract the zip for your system anywhere you like.
2. Start **WoWInstaller** (WoWInstaller.cmd on Windows, .command on macOS, .sh on Linux) and give it the discs, or
   their .iso or .bin/.cue images (the music needs the discs or .bin/.cue).
3. From then on, **WoWLauncher** starts the game as either side. Its Options page has the patch notes, the manual,
   every guide, the language, Install again or repair and, on Windows, the original game itself.

Updating later: extract a new release over this one and start WoWLauncher; it brings the install up to date itself.
Already have WoWRevived installed? Extract this release over it and start WoWLauncher: it takes the install over as
it is.

## What's in this release

- **Skirmishes and seeds**: a single battle or a whole random campaign from a 13-character seed you can share, every
  battle recorded and watchable again.
- **Multiverse** (experimental): whole new earths made from a seed, 2 to 30 sectors, with their own battle maps.
- **Editors**: the earth, war map, battle map and save editors (WoWEngine --map-editor or --save-editor opens them
  directly); custom campaigns made from any save; play both sides yourself.
- **Mods**: a Mods folder and menu for whole-game mods (pictures, models, sounds, music, movies, maps and their own
  colours); texture packs; sounds as WAV, OGG, MP3 or FLAC.
- **Multiplayer**: network campaigns direct or through a wowrelay server; both games checked to match before a match
  starts.
- **The computer player**: the original's or WoW Engine's own, at a depth you choose; Difficulty in five steps.
- **Colours**: each side's battle colours turned round the colour wheel, presets, a player icon; colour-vision
  correction (Game Options, Colours, Colour vision).
- **Walk about**: F8 pauses a battle and walks the battlefield in first person (off by default: [Modern]
  "Walk about" = 1, or Every modern option on).
- **Languages**: the game's text in English, French, German, Italian or Spanish, changed from the launcher; German
  and Spanish manuals remade from the English scan (real scans of the printed ones still wanted).
- **Pods**: how many the Martians get and how often, on the Modern Gameplay menu (the original's 8, one every 24
  hours); custom campaigns and mods can set their own, and Multiverse earths get them when switched on.
- **Seasonal touches** (off by default: [Modern] "Seasonal touches" = 1): something on the menus on Christmas Day.
- The state space counted and charted: about 10^218,568 earths and maps WoW Engine can play.
- Many fixes to match the original more closely, and battles that draw faster.

The full list, update by update, is PATCHNOTES.md beside the programs (and the launcher's Options, Patch notes).

## Good to know

- The civil wars are a work in progress: their starting layouts are a first draft.
- WoWRevived's HD movies are a separate download (https://github.com/Thor110/WoWRevived/releases/tag/loose, one
  zip for each release, about 600 MB): the launcher fetches them (Options, Install again or repair,
  Download the HD movies), or extract the zip for your language into the game's folder (each
  .mp4 beside its .smk) and they play (on Linux and macOS with ffmpeg installed); without them the original movies
  play. The launcher's Install again or repair can then remove the original movies they replace.
- Found a problem? Send WoWEngine.log and WoWEngine.previous.log from the game's folder with a line on what
  happened (the WoWRevived Discord or a GitHub issue): they say what's needed to find it.
- Everything about WoW Engine, with pictures, is in the WoWRevived README on GitHub (the WoW Engine section); the
  guides the release carries are in the launcher's Options, Guides and help.
