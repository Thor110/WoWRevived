WOWENGINE: QUESTIONS AND ANSWERS (update 330)

Does WoWEngine change my saves?
  No. Saves stay in the original game's format, so the original keeps loading them. The one exception is a civil
  war (the original can't hold one faction on both sides). "WoWEngine --check-save <save>" says which games load a
  save; "--convert-save" makes one loadable by the original where it can.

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
  any of the 360 degrees, with its colours shown as they'll look; "Random colours", "Every side alike" and "The
  original colours" are a button away. Colours are only a look: two sides alike are still enemies. In a game it
  sets that game's colours (kept with its saves); from the main menu, your own for every game. A custom campaign can
  give its own colours too (README-CUSTOM-CAMPAIGNS.txt).

Do I need anything else installed, such as Sieve?
  No. WoWEngine needs only the original game's files. Everything it has is its own.

Can I go straight to the editors?
  Yes: start WoWEngine with --map-editor (or --earth-editor) for the earth editor, from which the war map and battle
  map editors open, or --save-editor for the save editor. WoWViewer's Map Editor and Save Editor buttons open these
  when WoWEngine is beside it. To list or take out the game's files, the release's wowdump (wowdump <archive> lists
  one, wowdump <archive> <folder> extracts it) and WoWViewer both do.

Can I play in another language, or change it later?
  Yes: the launcher's Options, Language puts the game's text in English, French, German, Italian or Spanish at once.
  For the speech, briefings and movies too, install again from that language's discs or images (Options, Install
  again or repair): only the files that differ are written.

I already have the game installed with WoWRevived. Do I need to install again?
  No: extract this release into the game's folder (or anywhere, and point WoWLauncher at the game) and start
  WoWLauncher. It takes the install over as it is: it finds the game's language (from language.txt, the game's own
  text or WoWRevived's credits picture), brings the text and manual up to date, and starts WoW Engine, or on Windows
  the original game, from its Options.

How do I get the HD movies?
  WoWRevived's 1080p upscales come as a zip for your game's language, holding the FMV, FMV-Human and FMV-Martian
  folders: extract it into the game's folder (where Human.000 is), so each .mp4 sits beside the .smk it replaces.
  WoW Engine and the original game (from the launcher) both play the .mp4 where there is one. To save space, the
  launcher's Options, Install again or repair offers to remove the original .smk movies the HD ones replace;
  installing again from the discs puts them back.

Where's the manual?
  The launcher's Options, The manual opens it in your PDF reader. German and Spanish installs get manuals remade from
  the English scan (the printed ones were never scanned: if you have one, a scan would be very welcome).

Is anything known to be different from the original?
  A few things, listed in the docs. One you may see: in London, the Human lorries start south of Big Ben rather
  than north-east of it.
