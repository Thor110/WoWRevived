WOWENGINE: QUESTIONS AND ANSWERS

Does WoWEngine change my saves?
  No. Saves stay in the original game's format, so the original keeps loading them. The one exception is a civil
  war (the original can't hold one faction on both sides). "WoWEngine --check-save <save>" says which games load a
  save; "WoWEngine --convert-save <save> <output>" makes one loadable by the original where it can (groups larger
  than the original holds split, every unit kept). In the game, with the editor on: Escape, Save as a campaign,
  Save a copy for the original game writes it into a "For the original" folder, to put beside Human.000.

Can I turn the music off?
  Always: Sound, the music box, at once. Battle music now plays all the way through; [Modern] "Music holds as the
  original" = 1 brings back the original's way (the music stopping after a while).

What's a skirmish seed?
  A 13-character code. The same code makes the same battle or random campaign, so you can share it.

Can I watch a battle again?
  Every skirmish battle is recorded; "Watch it again" plays it back, checked tick for tick.

How do I play both sides, or edit a save?
  Single player: Escape, Editor (H switches side). Options, Save editor opens any save. Never in multiplayer.

How many units can a group have?
  The original made 1 to 5; 5 or 6 run fine. Skirmishes go up to 256, but more than 6 asks first: it may run slowly
  and its saves may not load in the original. The original's numbers are the advised ones.

Is there a difficulty setting?
  Yes: Game Options, Modern Gameplay, Difficulty. Five steps, the original's in the middle (the default); easier or
  harder changes how tough the computer's units are and how fast it builds and researches, in every single-player
  game and skirmish. Network matches play the original's.

Can the computer play harder?
  Game Options, Modern Gameplay, Computer player. The original's computer player is the bottom of the scale and the
  default; untick it, or move the Depth slider, for WoWEngine's own (1 to 10), which plans more the deeper it goes.
  It's still being trained (it plays about evenly with the original's so far). Network matches use the original's.
  Modern Gameplay's "The default settings" puts it, and every other row there, back as they started.

Can I walk around the battlefield?
  Turn on [Modern] "Walk about", then press F8 on the battle map (README-WALKABOUT.txt).

Is there a colour picker for each side?
  Yes: Game Options, Colours. A slider turns each side's battle colours (Humans, Martians, a civil war's rivals),
  any of the 360 degrees, with its colours shown as they'll look; "Random colours" and "Every side alike" are a button
  away, and the Preset row steps through sets of colours, the original's first. Colours are only a look: two sides alike are still enemies. In a game it
  sets that game's colours (kept with its saves); from the main menu, your own for every game. A custom campaign can
  give its own colours too (README-CUSTOM-CAMPAIGNS.txt).

Do I need anything else installed, such as Sieve?
  No. WoWEngine needs only the original game's files. Everything it has is its own.

Can I go straight to the editors?
  Yes: start WoWEngine with --map-editor (or --earth-editor) for the earth editor, from which the war map and battle
  map editors open, or --save-editor for the save editor. WoWViewer's Map Editor and Save Editor buttons open these
  when WoWEngine is beside it. To list or take out the game's files, WoWViewer does (wowdump, built from the engine's
  source and not in the release, does too: wowdump <archive> lists one, wowdump <archive> <folder> extracts it).

Can I play in another language, or change it later?
  Yes: the launcher's Options, Language puts the game's text in English, French, German, Italian or Spanish at once.
  For the speech, briefings and movies too, install again from that language's discs or images (Options, Install
  again or repair): only the files that differ are written.

Is the old WoWRevived launcher still needed?
  No: WoW Engine's launcher does what it did (and starts the original game too, on Windows). Both share one
  WoWRevived.ini, so the old launcher's settings and the original game's stay as they are, even through Presets,
  Restore every setting, which only puts WoW Engine's own settings back to their defaults.

I already have the game installed with WoWRevived. Do I need to install again?
  No: extract this release into the game's folder (or anywhere, and point WoWLauncher at the game) and start
  WoWLauncher. It takes the install over as it is: it finds the game's language (from language.txt, the game's own
  text or WoWRevived's credits picture), brings the text and manual up to date, and starts WoW Engine, or on Windows
  the original game, from its Options.

How do I get the HD movies?
  They're on WoWRevived's GitHub, one zip for each release: github.com/Thor110/WoWRevived/releases/tag/loose. The
  launcher fetches yours: Options, Install again or repair, "Download the HD movies" (about 600 MB for your
  game's release), with a bar, the size, the speed and the time left; it can be paused, resumed or cancelled, and
  carries on where it stopped. With [Modern] "Downloads in the game" = 1 in WoWRevived.ini, the game's Game
  Options, Mods page offers it too. Or by hand: WoWRevived's 1080p upscales come
  as a zip for your game's language with the FMV, FMV-Human and FMV-Martian folders
  at its top: extract it straight into the game's folder (where Human.000 is), so each .mp4 sits beside the .smk it
  replaces.
  WoW Engine and the original game (from the launcher) both play the .mp4 where there is one; on Linux and macOS WoW
  Engine needs ffmpeg installed for them (otherwise the .smk plays). To save space, the launcher's Options, Install
  again or repair offers to remove the original .smk movies the HD ones replace (only where the .mp4 can play);
  installing again from the discs puts them back.

Where's the manual?
  The launcher's Options, The manual opens it in your PDF reader. German and Spanish installs get manuals remade from
  the English scan (the printed ones were never scanned: if you have one, a scan would be very welcome).

Is anything known to be different from the original?
  A few things, listed in the docs. One you may see: in London, the Human lorries start south of Big Ben rather
  than north-east of it.

How do I report a problem?
  Send WoWEngine.log and WoWEngine.previous.log from beside WoWEngine (the program's folder) (the last two runs) with a line on what
  happened: on the WoWRevived Discord or as an issue on its GitHub page. Each log opens with the version and every
  setting you've changed, so it says most of what's needed.

Which options are only in WoWRevived.ini?
  A few have no menu row yet; set them in WoWRevived.ini (beside the game) under [Modern], 1 for on:
    Walk about = 1            F8 on the battle map walks the battlefield in first person (README-WALKABOUT.txt)
    Seasonal touches = 1      a touch on the menus on its day (Christmas Day: Santa hats and a line of cheer)
  Game Options, Presets, Every modern option on turns most of these on at once. (Colour vision has its row on
  Game Options, Colours; Side swap on Game Options, Modern Gameplay, Computer player: 1 H switches whose side
  you order, 2 the computer takes the side you left.)

Can I turn the fog of war off, or build on steeper ground?
  The fog: [BattleMap] EnableFogOfWar = 0. Slopes: [Tweak] "Max Slope For Building On". A line starting with ; in
  the ini is a comment and does nothing. (A new campaign starting in the dark is the midnight start, not fog.)
