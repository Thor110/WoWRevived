# The December announcement (round 402)

Every update since the last Discord note (update 307's multiplayer lines), merged and tidied, ready to paste. The
running list, a line a round, stays in DISCORD.md.

**Just added (since update 307)**

- H switches sides on the CD Player, Multiplayer, Load Game and Custom Campaigns menus too.
- A fresh install starts as the original game only: nothing new showing, H to swap sides on the menus, and one button in Game Options turns every modern option on (the main menu comes back showing the new menus).
- The original game only (Game Options, Presets) hides every new option again in one click; Presets also has As the original game, WoW Engine's defaults and Every modern option on.
- Restore every setting puts everything back to its defaults with a second click, keeping what you choose (screen, language, keys, colours, mods, skirmish choices).
- Skirmishes (Main Menu, Skirmish): a single battle or a whole random campaign from a 13-character seed you can share; choose the side, sector, hour, forces, base and weapons, or leave any of them random.
- Skirmish invaders are stronger by default (200%); More choices sets both sides' strengths, where the attack comes from and the units to a group.
- Every skirmish battle is recorded and can be watched again, tick for tick.
- Multiverse (a Skirmish kind, experimental): a whole new earth made from the seed, 2 to 30 sectors, its own land, coasts, borders, names and homes, islands and any size, played as a random campaign; its saves go in a GameSave folder of their own.
- Multiverse battle maps of their own (experimental): each sector's map made the first time it's fought on, with its own mini-map.
- Original or custom, said in play: Campaign Options, Battle Options and a skirmish's result name the earth with its sectors, players and computer sides; a made earth's saves are marked Custom in red.
- Pack for the original game: a made earth's 30 battle maps put into a MAPS.WoW the original game plays.
- The earth editor: change the seed, sectors, size, land, islands, roughness and a fractal over it, and watch the earth made again; play it, dump its seed, dump it as a mod.
- The earth editor: Translate to the new format turns the original British Isles into a made earth to edit from; This seed, explained takes a seed apart key by key, in your language, red where it passes the original's limits.
- The war map editor: drag sectors (they roll like jelly), drag one out to sea for an island, drag a border line, merge (M), add (A), cut (Delete), grow and shrink with the wheel, roughen a border (E, Shift+E) or bend it along a fractal (F); R resets, N a new seed, Backspace undoes step by step.
- The war map editor's sea and land brush: W paints sea, Shift+W land, kept in the seed.
- Fractals: the 197 charted fractals of Sieve's fractal dimension as templates, for earths, borders and battle maps (mods can add their own).
- The editor: play both sides of a single-player game yourself, hotseat or against the computer; turned on mid-game it asks first, and every edit can be undone one at a time from the Escape menu.
- The battle map editor: a clone brush carrying the map's own roads and fields where you want them (Shift+C picks up, C lays down); the computer's build sites shown (I); raise, lower, flatten and flood the ground, land a pod, stamp a fractal, undo with Ctrl+Z or put it back with Ctrl+R; U places any unit or finished building of either side where the mouse is (a Martian unit can be the Humans' own).
- The save editor: open any save, change who holds a sector, add and remove units, buildings and resources, set the date and research, make a group larger or smaller (red past what the original can take).
- Civil wars: CivilWar.txt can add and remove units and buildings sector by sector.
- Campaigns made from the menus: Make a campaign and Save as a campaign turn any save into a custom campaign.
- The editors lead back to wherever they were opened from.
- Walk about: F8 on the battle map pauses it and walks the battlefield in first person (a Modern option).
- Colours: a player icon to pick (the Icons folder's, or your own .ico); each side's battle colours turned round the colour wheel, random colours, presets, tried in a short battle or on the models as you change them; each game keeps its own.
- The computer player has its own menu: the original's AI or WoW Engine's own at a depth you choose; Difficulty is one setting in five steps, the original's in the middle.
- The Keys screen: every key of the maps and editors, as many pages as needed; a key can be a mouse button or a game pad button.
- Mods: a Mods folder and menu to turn whole-game mods on and off, movies and music included; sounds, voices and music as WAV, OGG, MP3 or FLAC.
- Dump the game for reskinning: every picture, texture, sound and map written out as the engine reads them back.
- Saves stay in the original's format; WoWEngine --convert-save splits groups larger than five for the original game, keeping every unit.
- A demo battle plays when the menus are left alone (a Modern option, in minutes): the computer against itself, a big army besieging a fortress, Human and Martian sides in turn, its seed shown; any key brings the menu back.
- The state space in the game: Game Options' row that reads only 10^218562 opens its charts, drawn by the game: the shape, bars, a pie, lines and WoW Engine's gain, a click apart.
- The state space counted and charted: about 10^218,221 earths and maps the original game can play, 10^218,568 for WoW Engine, both numbers written out in full and drawn as charts in the README.
- Colour vision (a Modern option): the whole picture corrected for protanopia, deuteranopia or tritanopia, every screen and map.
- Auto Resolve now says on the war map who took the sector.
- The launcher's Options page shows the patch notes and opens the manual and every guide; on Windows it can start the original game (WoWRevived's patched WoW.exe and its two DLLs, built with the release) instead of WoW Engine, both reading the same WoWRevived.ini.
- The game's language changed from the launcher (speech and movies from that language's discs, only what differs written); German and Spanish manuals remade from the English scan, every page translated.
- The Martians' pods your way: how many and how often on the Modern Gameplay menu, in custom campaigns and mods, on Multiverse earths when switched on, and carried into copies for the original game.
- Network matches check that both players have the same game, mods and packs before starting; battles draw faster; something festive on the menus on Christmas Day.
- WoWEngine --map-editor and --save-editor open the editors straight away (WoWViewer's buttons too); mods can bring their own colours.
- Presets, Clean up the kept copies: the old logs and records removed with a second click.
- Units to a built group (a Modern option): factories build groups of any size, up to 256.
- Sound borders scaled (a Modern option): on wide screens sounds fade alike on every side.
- Linux releases have a WoWEngine.desktop launcher beside the programs.
- A Modern option shows noon and midnight as 12 on the war map's finishing times.
- Battle music plays all the way through (the original's stopping is a setting); menus fit every resolution.
- Multiplayer: Constant speed is the default; Leave area works on any battle map with no battle on.
- A WoWInstaller shortcut beside the programs to start from, and WoW Human Game and WoW Martian Game shortcuts to start as either side; WoWRevived.ini is made by the game if it's missing.
- Fixed: a construction vehicle in a group lost its Build order until the war map was reloaded.
- Fixed: the computer player could stack factories on one spot after an upgrade.
- Fixed: the save editor no longer offers the Railway Platform, which crashes the original.
- Fixed: the Build List's finishing time no longer runs over the list's frame.
- Fixed: random Multiverse earths could come out with only 2 sectors; the engine's menus in your own language, fitting their boxes.
- Made coastal battle maps always have open sea for the Ironclads.

**Coming next**

- The original-limits toggle and viewfinders for making maps the original can play.
- Seeds everywhere: every seed box loading any saved seed, and seed chains.
- Made battle maps with roads, towns, houses and street lamps, from a catalogue of the original maps.
- More sides and sectors: up to 28 bots on the original map, earths past 30 sectors, factions by count; scales for map sizes and forces.
- The automatic updater in the launcher, the HD videos downloaded through it, and language packs for all five languages.
- The launcher's options in pages, the old launcher's Advanced Settings among them.
- A built-in trailer from the demo battles; demo settings on a menu of their own; a coming battle described before it's fought, from the computer's own runs of it.
- The buildings in 3D from their own models, and units played in first person, snapping back to the original's view when off.
- Clan tags drawn pixel by pixel over the icons and shown in the lobbies; battle maps that go on live beside the war map.
- Custom factions to download, units and build lists across the sides, mods packaged and shared, and a leaderboard.
- The effects opened up: coloured lasers, new ammunition, scripted units and buildings.
- Full control of every colour, colour presets for each side's palette, and more accessibility options.
- Every fix, mod and limit as a layer you can switch on or off, the original loaded with or without each.
- One page to set up any kind of game, a wowrelay match included, and menus a mod can lay out.
- A camera that flies round a battle on its own, for replays, the demos and real battles.
- The real world as an earth, with real weather on the Human map.
- Bug sweeps, then the release; the new trailer after it.
- Railways last: a Human railway station, then track building, trains and stations.
