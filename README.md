<div align="center">
  <img src="images/discord/banner.jpg" alt="WoW Revived">
</div>

# WoW Revived

The definitive preservation patch and revival project for the classic Rage Software game Jeff Wayne's 'The War Of The Worlds' released in 1998.

**NEW : WoWEngine** - the game's engine rebuilt from the ground up in modern C++ and SDL3, natively for Windows, macOS and Linux. It runs on the original disc files, aims to play exactly like the original, and includes all of the features and file fixes made for WoWRevived, plus a Modern Options menu with battle zoom, HUD scaling, group keys, more save slots and more. See [Decomp/Recomp - WoWEngine](#decomprecomp---wowengine) below.

**The state space** - how many earths and maps there are to make: about **10^218,221** within the original game's limits ( every one playable by the original executable ) and about **10^218,568** within WoW Engine's. The original's frame is the lens; WoW Engine opens it up and folds back into it. ( Counted by `wowdump --statespace` and shown on the earth editor's Files menu; WoWEngine/docs/STATESPACE.md "The earths' space"; the chart below, and every digit of both numbers in [WoWEngine/docs/statespace](WoWEngine/docs/statespace). )

![The state space: the original game inside WoW Engine](WoWEngine/docs/statespace/chart.svg)

( In the game, Game Options' **Data Analysis** opens the same charts, drawn by the game: the shape, the bars,
the pie, the lines, WoW Engine's gain and the table ( each dimension by name with both counts ), a click apart, or G ( Left and Right too ); its **Counting** row steps through the base game's setups ( the default, as above ), with every option ( each of WoW Engine's on/off options another factor of 2 ) and every playthrough ( an absurd number ), kept as `[WoW Engine] "Data analysis counts"`. Every update's notes: WoWEngine/docs/PATCHNOTES.md. )

Both numbers are finite because each counts only what fits a set of limits. Anything open-ended counted in, such as new animations, factions, mods or colours past the palette, has no largest value, so the count becomes infinite ( WoWEngine/docs/STATESPACE.md "Where it goes infinite" ).

The crossover edge is where the two meet: maps, earths and .ojd files crafted or edited inside the original's limits play in both, and up to 28 bots ( one to each of the original map's 30 sectors, beside 2 players ) are to be allowed on the original map itself.

<table>
  <tr>
    <td align="center"><img src="images/wowengine/engine-warmap-640.png" alt="War Map - 640x480"><br>Original : 640x480</td>
    <td align="center"><img src="images/wowengine/engine-warmap-1080.jpg" alt="War Map - 1920x1080"><br>WoWEngine : 1920x1080</td>
  </tr>
</table>

**From WoWRevived to WoW Engine.** WoW Engine takes over from the original WoWRevived and works alongside everything it made: extract a WoW Engine release over a WoWRevived install and start WoWLauncher, and it takes the install over as it is ( the game's files, its language, WoWRevived.ini and every setting in it, the saves, language packs, the HD movies ). Both share one WoWRevived.ini: the old launcher's and the original game's settings are kept as they are, even by WoW Engine's Restore every setting. The original game still runs from WoW Engine's launcher ( Options, Play with, on Windows: WoWRevived's patched WoW.exe and its two DLLs ), saves move between the two ( the editor's Save a copy for the original game ), and the old WoWViewer opens WoW Engine's map and save editors when the engine is beside it. The old C# launcher is no longer needed; WoWRevived's original releases stay available for anyone who wants them.

**OLD : WoWRevived for the original executable**

The game is usually installed to "C:\Program Files (x86)\Jeff Wayne's 'The War Of The Worlds'", but a folder you can write to without administrator rights, such as "C:\Games\Jeff Wayne's 'The War Of The Worlds'", is recommended. The game's settings are saved next to it in WoWRevived.ini, so the folder can be moved or copied for modding, preservation, or portable use.

**Download and mount the disc images or insert the discs one by one.** https://archive.org/details/jeffwaynewowgame_202110

**To mount the disc images, you may need Daemon Tools Lite.** https://www.daemon-tools.cc/eng/products/dtlite

**IMPORTANT : Do NOT use the installer, just follow the instructions below.**

**IMPORTANT : Do NOT launch WoW_patched.exe or WoW_network.exe directly!**

- 1 : Copy the Human disc contents to your installation folder.
- 2 : Copy the contents of the Martian disc to your installation folder ( when prompted, choose *not* to replace files, or do, it doesn't matter anymore, but fewer writes are better for SSD longevity )
- 3 : Download the latest version from the Releases page, extract the contents and place the files in your install folder making sure to replace existing files.
- 4 : Right-click "WoWLauncher.exe" and choose **Send to > Desktop (create shortcut)**, then launch it and enjoy the game!

**If you need a visual guide for installation, watch the YouTube video.** https://www.youtube.com/watch?v=tDKG9-QHSSY

LANGUAGES : Language packs are now stand-alone releases that ship with the relevant files required to convert any language installation to any other language

SETTINGS : The game's settings are kept in WoWRevived.ini in the install folder instead of the registry, so the installation is fully portable and the launcher no longer needs administrator permissions. Settings from an older version are imported from the registry automatically the first time the launcher runs. ( On Windows 11 the launcher only asks for administrator permission once, to enable DirectPlay. )

NOTE : If you choose to make a language patch using the text editor, feel free to send the "TEXT.ojd" file my way and I will add it to the releases.

WANTED : Regional Manuals : We are looking for high-quality scans of the original physical German (DE) and Spanish (ES) manuals. If you own a physical copy and can provide a scan, please join the Discord or open an Issue! ( Until then, the German and Spanish manuals are remade from the English scan, their text translated and set over its pages in the original's type: a stand-in, replaced by a real scan if one is ever found. )

# To-Do List

Current progress is about as far as the project is likely to go, I spent a lot of time on this project trying to make sure the game runs perfectly on modern systems and fixing bugs in the original game where I could.

However I am still going to keep track of any issues with the project here, for myself or future developers to take note of.

Main features

- In the Spanish release, the Scout and Fighting machine voice lines are in Italian for some reason.
- Edinburgh and Southampton have issues spawning Ironclad vessels when entering the battlemap due to not having enough space for a full compliment of 5 sea units.
	- In order to do this, the terrain import and export system needs revising.
- Scrolling to the very edge of some maps crashes due to a fault in the BLIT routine.
- In the top left of the War Map when in construction view (F2), an unused empty/template building background is displayed alongside a number, the number varies, this can be seen in both the Human and the Martian campaign.
	- I believe this is some type of sentinel unit that represents the entire faction though I am not certain yet.

Toolkit features

- Revise terrain import and export pipeline in order to plan for fixing coastal maps sea unit spawn zones.
- Find remaining shader tables for the few remaining sprites that haven't been located in the sprite viewer.
- Correct terrain preview colouring in the terrain viewer.
- Fix remaining bugs in the building viewer.
- Finish the save editor and map editor.

Potentially cancelled features

- Add "Now Playing : Track Name" message pumped to the in-game message log.
	- Potentially simple but means tracking down exactly how it is utilised because the last 10 message log entries are baked into save files, probably just string length would be a factor.
- In-Game UI colour picker accessibility options. ( WoWEngine has a colour picker for each side's units: see Colours above. )
	- Requires tracking palette indexes referenced within the executable, which are then mapped to palettes through the colour entry value in the game settings via OBJ.ojd and shader tables by the executable to arrive at a colour.
	- Colour range would be entirely limited to all of the colours across all of the palettes as changing colours within palettes could impact sprite rendering.
	- After tracking them all down, the launcher would have to patch the executable with the new palette index and where applicable update the game settings ( WoWRevived.ini ) with the new object index.
- Zoom feature implementation.

# Road Map

The road map for this project.
- [✅ 0 : Main Game Functionality](#main-game-functionality) ( 100% Complete )
	- Iron changed to say Steel in multiple entries in the TEXT.ojd file.
	- Leading space added to some text to improve appearance in the Critical Event Options menu.
	- Missing entry created for the Credits button in the options menu.
	- Build List screen location is now dynamically set as per the resolution setting chosen in the launcher.
	- Missing pixels have been restored for some building sprites.
	- Cotton Factory COTTFACT.IOB rendering problem with the smokestacks has been fixed.
	- Violent stretching of the Human Airship unit has been fixed, it seems this was fixed in the original game files but hadn't been renamed from the cancelled ZEPPLIN3.WOF to AIRSHIP3.WOF in the game files.
	- Alt-tabbing now works as cnc-ddraw is working with the latest version of the smacker wrapper.
	- Custom networking executable included and accessible via the launcher when networking is enabled.
		- WoW_network.exe is not Rage's retail executable: it is a custom build with a working network stack, passed on by someone who was in contact with one of the developers. Its memory layout is completely different from the retail build, so the patch DLLs verify every address against the running build before touching it.
	- A hole in Sector 22 South Wales terrain geometry has been patched.
	- Entering or exiting the menu no longer stops the music from playing like it did in the original game.
	- Discord rich presence features implemented with multiple states. ( Main Menu, CD Player Track Name & Image, Human Campaign, Martian Campaign & Network Campaign )
		- These also work in the network executable, where multiplayer games show the side being played.
	- Game executables no longer requires administrator privileges to launch.
	- Various executable edits:
		- 1\. 1 byte to skip the "NO CD INSERTED" message in the CD Player menu.
		- 2\. 2 bytes to skip creation of the 8/16 bit colour toggles in the "Display Settings" menu.
			- this is because the 8 bit colour mode doesn't work on modern systems.
		- 3\. 2 bytes to skip creation of the "Lights" toggle in the "Display Settings" menu.
			- this prevents a crash from occuring when using the infiltration skill in-game.
		- 4\. 1 byte to skip checking for the original .smk movie files to save storage space, this patch also allows my movies to play through the wrapper.
		- 5\. 9 bytes to redirect to the winmm shim to allow localised playback of the games music.
		- 6\. 2 bytes to skip creation of the resolution slider which doesn't change the resolution without restarting the game.
		- 7\. 12 bytes changed to adjust the drag select border size from 640x640 to 2048x2048 in the battle map.
	- Languages supported:
		- 1\. English
		- 2\. French
		- 3\. German
		- 4\. Italian
		- 5\. Spanish
	- Known "bugs" which I consider non-issues for the time-being.
		- Occasional crashes on startup or during gameplay which are caused by a bug in the windows compatibility layer. ( specifically apphelp.dll )
- [✅ 1 : Custom Launcher](#custom-launcher) ( 100% Complete )
	- Advanced settings options, now including the ability to adjust the turret build limit.
	- Portable settings: every registry call the game makes is redirected to WoWRevived.ini in the install folder, which both the vanilla and network executables can read. ( previously the registry entry types had to be switched between the two, as the network executable stores some entries as dwords, which caused the vanilla executable to start up at 320x240 )
	- Custom keyboard shortcut settings. (WIP - cancelled for now)
	- Automatic regeneration of the base settings, and a one-time import of settings from older registry based installs.
	- Automatic cleanup of unnecessary files and Smackw32.dll moved to main directory.
	- Custom pre-set difficulty settings. (Easy, Medium[default], Hard, Extreme)
	- Dynamic asset swapping pipeline with custom assets curated for each supported resolution.
	- Automatic Windows 11 DirectPlay setup.
	- Automatic Compatibility settings applied.
	- Inner and outer, regular and ambient sound borders now updated through the launcher according to the users chosen resolution.
	- Resolution list is filtered to only show resolutions supported by the monitor.
	- Optional accessibility option enhanced minimaps toggle, doubling the size of the battlemap minimaps. (3D View)
	- New native working resolutions added.
		- 1280x768 &nbsp;&nbsp;&nbsp;(15:9)
		- 1280x1024	&nbsp;&nbsp;(5:4)
		- 1360x768 &nbsp;&nbsp;&nbsp;(16:9)
		- 1366x768 &nbsp;&nbsp;&nbsp;(16:9)
		- 1600x900 &nbsp;&nbsp;&nbsp;(16:9)
		- 1600x1024	&nbsp;&nbsp;(5:4)
		- 1680x1050	&nbsp;&nbsp;(16:10)
		- 1920x1080	&nbsp;&nbsp;(16:9)
	- Overclocked resolutions added. ( These resolutions are scaled from the nearest matching aspect ratio and resolution. )
		- Every resolution the monitor reports is supported. ( Overclocked resolutions are only available when using fullscreen mode. )
- [✅ 2 : File Extractor](#file-extractor) ( 100% Complete )
	- .WoW archives can be previewed and their contents extracted.
	- Waveform preview, play and replace sound files from .WoW archives.
	- Decompressing files optional but is enabled by default.
- [✅ 3 : Sprite Viewer](#sprite-viewer) ( 99% Complete )
	- Sprite viewer can extract and replace game sprites.
	- Export original palette and palette with the shader tables applied. ( this feature is currently partially broken and hidden )
	- Preview with the original palette or with the shader tables applied. ( shader tables applied is how it looks in-game )
	- Replace single frame and multi-frame sprites with custom ones.
	- Quantisation of imported images will reduce them to the closest equivalent colour found in the palette through the associated shader table.
	- Known "bugs" with the Sprite Viewer. ( The remaining 1% )
		- 1\. Shader tables are not applied to all sprites yet, only a very small number of shader tables are left to be identified.
- [✅ 4 : Unit Viewer](#unit-viewer) ( 100% Complete )
	- Unit viewer can export .WOF models and their embedded textures.
	- Ability to import custom models.
	- Preview the units texture.
- [✅ 5 : Terrain Viewer](#terrain-viewer) ( 95% Complete )
	- Terrain viewer can export .CLS geometry and their tile indexed texture map.
	- Ability to import custom geometry.
	- Preview the terrains tilemap.
	- Known "bugs" with the Terrain Viewer:
		- 1\. Not heavily tested beyond export and import.
		- 2\. Colour preview isn't quite right.
- [✅ 6 : Building Viewer](#building-viewer) ( 90% Complete )
	- Building viewer can export .IOB BSP geometry.
	- Ability to export building sprites.
	- Import currently only allows for replacing existing pixels in a sprite due to run-length encoding.
	- Known "bugs" with the Building Viewer. ( The remaining 10% )
		- Importing has a bug that shifts some sprites.
- [✅ 7 : Font Viewer](#font-viewer) ( 100% Complete )
	- Font viewer can export .FNT files to .png images.
	- Ability to import edited fonts.
- [❌ 8 : Save Editor (WoWViewer's; the engine has its own, below)](#save-editor) ( 25% Complete )
	- Save Name, Time & Date editing functionality implemented, along with Swap Sides and Delete Save buttons.
	- Override standard limit of 1753 as the minimum date and set the year manually to as low as year zero.
	- Sector & Area names loaded dynamically from TEXT.ojd to support the regional releases.
	- Building, unit group and unit parsing implemented.
- [✅ 9 : Text Editor](#text-editor) ( 100% Complete )
	- All 1397 strings are editable. ( Default game has 1396, new string added for the missing Credits button text, original files also supported )
	- UTF-8 + ISO-8859-1 encoding supported.
	- File is recompiled from scratch based on modifications.
	- Import & Export as .txt file.
	- Undo changes to current string.
	- Edited strings highlighted.
	- Saving keeps the previous file as TEXT.ojd.bak, and strings containing characters the game can't display are reported instead of being saved.
	- Rich text editing with newline support (\n to \r\n handling when loading and the opposite when saving )
- [❌ 10 : Map Editor](#map-editor) ( 10% Complete )
	- Basic parsing of .nsb levels.
	- .ojd files can be parsed, but there is still more decoding to do.
- ✅ 11 : No-CD Music Fix ( 100% Complete )
	- Custom winmm shim that allows for localised audio playback.
	- Added functionality to allow music playback to continue when the window loses focus or is minimised.
	- Persistence added to the "In-Game Music Enabled/Disabled" and sound options through the winmm shim.
	- Master volume now applies to music playback.
- [✅ 12 : Video Playback Intercept](#video-playback-intercept) ( 100% Complete )
	- Custom Smackw32.dll that plays upscaled videos at the games resolution.
	- Simple 1920x1080 upscales of all the original videos which get scaled to the games resolution.
	- Includes code for hijacking the credits sequence so that it doesn't crash and creating a custom overlay to display the credits sequence as intended.
- [✅ 13 : Custom Extended Backgrounds](#custom-extended-backgrounds) ( 100% Complete )
	- Upscaled splash screens and main menu backgrounds for resolutions above 640x480.
	- Resolution agnostic custom backgrounds made for specific menus. ( CD Player, Human Briefing, Human Research, Martian Briefing & Martian Research )
	- Extended the width of the war map background, this allows higher resolutions to work. ( specifically 1920x1080 )
	- Martian warmap now shows the coast of Europe in the bottom right corner. ( The human warmap does not which I believe suits the lore with it being styled like an old paper map )
- [✅ 14 : Enhanced Original Assets](#enhanced-original-assets) ( 100% Complete )
	- Reworked many assets in the game to improve their appearance.
		- Martian & Human Unit Icons are now the same for both factions, which makes it easier to tell when using the infiltration skill.
		- Music Track Artwork is now brighter.
		- Reworked 129/445 .spr files in total which includes the vast majority of the user interface, building unit icons, warmap unit icons and battlemap unit icons.
			- This count doesn't include the menu backgrounds and legal screens, which is another 9 files.
			- The extended warmap background includes another 4 files.
			- Full count 142/445 .spr files.
			- Remaining sprite files include mouse cursors, visual effects and parts of menus where there is very little space to add any detail.
- [✅ 15 : Decomp/Recomp](#decomprecomp---wowengine) ( 90% Complete )
	- WoWEngine built.
		- An SDL3 / C++20 rebuild of the game's engine, written routine by routine from the disassembly of the original executable. ( about 47,000 lines of code )
		- Runs natively on Windows, macOS and Linux as a 64-bit program, no compatibility layers, DirectDraw wrappers or DirectPlay setup required.
		- Contains no game data, it runs on the files from the original Human and Martian discs.
		- Aims for 1:1 parity with the original: the same rules, numbers, draw order and random number use.
		- Its own installer and launcher, WoWLauncher, copies the game from the discs, mounted disc images (.iso, .bin/.cue) or folders, and rips the music, on all three platforms.
	- All of the WoWRevived features and file fixes included.
		- The updated TEXT.ojd for all five languages, the fixed Cotton Factory, Airship and Sector 22 files and the restored building pixels.
		- Extended backgrounds for every supported resolution and the extended war map, picked automatically for the resolution in use, no file swapping required.
		- Enhanced Assets as an option.
		- WoWRevived's 1080p upscales of the movies are played when they are installed, otherwise the original Smacker movies play through the engine's own decoder.
		- Volume sliders that are saved, master volume applied to the music, music that keeps playing when the window loses focus. ( optional )
		- No 8/16 bit colour toggles and no "Lights" toggle, so infiltration can't crash the game.
		- Discord rich presence.
	- Modern fixes, on by default once WoW Engine's options are turned on ( a fresh install starts as the original game ).
		- The resolution is applied at once from the Display Settings menu, no restart required, and the first start uses the desktop's resolution.
		- Starting a new campaign never overwrites the start files.
		- Upgraded buildings fight at their upgraded level in battle.
		- Loose map files in the MAPS folder are used, like loose files in the DAT folder.
	- Modern options implemented.
		- A Modern Options menu, opened from Game Options and the war map's Campaign Options.
		- Battle zoom. ( +, -, mouse wheel, R to reset )
		- War map zoom. ( +, -, mouse wheel, Z to reset; round 631 )
		- HUD scale from 50% to 300% for the war map and battle map panels and their tool tips.
		- Menu scale for the menus, up to 225% at 1920x1080 (as large as the resolution allows).
		- Group keys ( Ctrl + digit to keep, digit to select ) and Shift to add to the selection in battle.
		- More save slots, in pages of five, up to 999.
		- Key bindings for both maps in WoWRevived.ini.
		- Popup menus that stay open, a war map status strip, windowed mode, picture stretching and the system mouse pointer.
		- Input recording and playback.
		- A Modern Gameplay menu for changes to the rules of play. ( opened from Game Options and the war map's Campaign Options )
			- Upgraded buildings in battle.
			- Unlimited building: your factories and construction vehicles ignore the per-sector limits from OBJ.ojd ( turrets, mines, fences, buildings and units ), except one command building per sector.
			- The map's buildings ( a menu of its own on Modern Gameplay, round 581 ): Full control on bridges: in the original a unit heading for or crossing a bridge can't aim or take a new order until it's off it. Bridges stay broken: a destroyed bridge stays down until a construction vehicle in the sector with nothing else to build rebuilds it; kept beside the save, so the save format is unchanged. **Scenery stays destroyed** ( `[Modern] "Scenery stays destroyed"`, off ): the houses, farms, woods and key buildings destroyed in a sector's battles stay down at its next battles, kept beside the save in `SaveGame\<save>.scenery` ( the original already leaves out scenery standing on ground its battles scorched; this keeps everything that fell ). **Rebuild the sector's buildings** ( `[Modern] "Rebuild the sector's buildings"`, off ): a held sector's economy puts its fallen scenery back, one piece every 48 hours at its holder's building speed there ( the sector's resource ratios, as the factories' ); a sector nobody holds rebuilds nothing. With Scenery stays destroyed a Martian pod that landed in a battle and wasn't destroyed stands where it came down at the sector's next battles, and the scorched craters no longer fade between battles; only the Humans' economy clears a pod's wreck, the same 48 hours ( round 582 ). The war map's messages say what each battle knocked down and each piece rebuilt; **Tell me when scenery is rebuilt** ( `[Event] "Scenery Rebuilt"`, off ) opens a box for it too. Not in network matches. The battle maps made from a seed ( lands= ) keep theirs as before. **Build the map's own buildings** ( `[Modern] "Build the map's own buildings"`, off ): a construction vehicle's Build List in a battle lists the houses, farms, churches and other buildings the original's battle maps stand, after the side's own; one is put up at once and free, where a building of its size could stand ( round 583 ). **Buildable scenery** ( a page of its own on The map's buildings ) turns each type off or on, kept as `[Mods] "Buildable scenery off"` ( the types' numbers, "|" between ), so a mod says which can be built. The Build List in a battle opens, as the original's does, only while no enemy is on the map; with Scenery stays destroyed what's built is kept with the sector too. Not in network matches or the editors ( which list every type already ).
			- Enemy bases outlast their HQ, Skip briefings, and Building from the war map.
		- Auto Resolve Battle, at the bottom of the battle's Battle Options menu. ( Round 634: the stronger side wins, by the original game's own strength figures from AI.ojd, not by the number of units. )
	- Civil wars ( work in progress ): a Human Civil War and a Martian Civil War, each faction against itself, with no pods.
		- The start layouts are a text file, DAT\CivilWar.txt, for balancing without rebuilding.
		- The other side is told apart on the battle map by its colours, and on the war map by the side colours.
	- Custom campaigns: a Custom Campaigns entry on the main menu, under the civil war.
		- Each campaign is a text file in the Campaigns folder of the main folder: a Human or Martian campaign or either civil war, from the game's start or a start file of your own ( any save, e.g. one made with WoWViewer's save editor ), with or without pods.
		- Saved as SaveGame\Custom.001 to Custom.999 with a Load menu of their own; a save carries its whole campaign, so saves can be shared without the files that made them.
		- Guide: README-CUSTOM-CAMPAIGNS.txt.
	- Railway stations ( round 606, on by default; `Railway stations` under [Modern], Game Options, Modern Gameplay, The map's buildings ): a small 1900s station, a platform with its canopy, a booking office, lamps, a fence and a name board, stands beside the railway in sectors 8, 10, 16 and 19, drawn in the style of the game's own buildings in the battle's normal view and as a full 3D building in Walk about. It can be shot down like the cottages. The battle map editor places more ( the Railway Platform in its scenery list ), as does the battle's Build List with the map's own buildings. ( Round 607 ) A station is placed only beside a railway: the ghost shows red everywhere else, and near a track it snaps beside the pair of rails, turned square to them at any angle, and turns green; press X or roll the mouse wheel to put it on the track's other side. The railways are read from each map's own ground, the original maps' and made ones', and the editor's railway brush adds its own. ( Round 608 ) Two bonuses for the stations, each an option, off by default, on the same page:
		- Station production ( `Station production` under [Modern] ): a sector held by the Humans builds 10% faster for each railway station standing in it, and 10% more for each pair facing each other across the tracks.
		- Reinforcements by rail ( `Reinforcements by rail` under [Modern] ): Human land units go half again as fast on the war map from or to a sector their side holds with a station, and twice as fast between two such sectors.
		- The Matter Transfer Station ( `Matter Transfer Station` under [Modern], on by default, round 610 ): the Martians' building the original names, draws and never offers. Research it beside the Repair Facility ( 80 days ), then the Martian constructors build it. Its two bonuses are options, off by default ( round 610 ):
			- Matter transfer ( `Matter transfer` ): every sector a Martian side holds with a finished station shares its whole supply with the others, however far apart.
			- Organisation ( `Organisation` ): a Martian unit sent from one station sector to another gets there in half the time. One station a sector is enough for both.
	- Railways between sectors ( round 611, the seed line's rails=, Railways on the earth editor's page, none by default ): on a made earth, the share of the land links between two sectors ( 25% to 100% ) that carry a railway. Each one leaves a sector's battle map at the edge facing the sector it runs to, where that sector's units come in, and the neighbour's map has its end facing back the same way, so the two maps join as if they were one line; on each map the lines meet at a junction the seed places near the middle. ( Round 612 ) The railways run through the junction in pairs and cross there as the original's diamond crossings do, each line's rails over the other's gravel; one left over runs on to the edge, clear of the others. The track is the game's own double track and its gravel, taken from a straight stretch of the map's own railway or, with none, sector 8's. A railway station snaps to them like any other.
		- Stations on every railway ( `Stations on every railway` under [Modern], off by default; Modern Gameplay, The map's buildings ): stations placed by a rule on any battle map with a railway, the made earths' too: one on each line at least 1500 world units long, at the straight stretch nearest its middle with room beside it, none within 900 of another. With it on, the four sectors' own stations make way for the rule's. Not in network matches.
	- Research done lines ( `Research done lines` under [Modern], on by default, round 610; Research and Pods ): where the game's own "research completed" line is missing, "Unused" or one of its 175 "not used" placeholders, the research screen shows the item's own description, or "Research finished for" and its name.
		- The Martians run no trains, so neither bonus is theirs. With Scenery stays destroyed, stations built or destroyed in a battle count from then on ( kept beside the save as SaveGame\<save>.stations ); otherwise each sector has its battle map's own.
	- Towards v0.3.5 ( round 605, from players' reports after v0.3.4 ):
		- Several defence guns selected at once: Shift + click your turrets and emplacements ( or drag a box over them ), then Ctrl + click the ground to Force Fire with them all. Part of Group keys and Shift select ( `Selection keys` under [Modern], on by default ).
		- Mined Wire Walls go off when the Martians walk through them, and break up post by post as in the original rather than all at once.
		- With the youlikeit cheat, the Build List in battle shows the same build times as on the war map.
	- Procedural battle maps ( round 640, the default since round 655; the plan round 639 ): Multiverse battle maps made wholly from the seed: hills, coast and lakes, rivers, fields, rock, roads between the ways in and the bases, woods, painted with the original maps' own ground looks, with a mini-map of their own. Battle maps: procedural on the earth editor ( lands=5 in a seed line, kind=battle too ). With Match the war map on ( landmatch=1, the default ) the coast, sea and hills are the war map's own around the sector, and units come in on the edge facing the sector they came from. Round 641 ( mapgen=2 ): farms, villages and sometimes a town of their own along the roads ( streets, terraces, cottages, shops, a factory, lamps ), landmarks ( a lighthouse, a water mill, a windmill, standing stones, a manor, abbey or castle ) and bridges where roads cross rivers, all laid out by rules rather than copied from the originals; a line with mapgen=1 makes the map without them. Round 642 ( mapgen=3 ): every way in stands on the main land, never on an island; on an earth with railways no building or wood stands on the track and the line crosses water on a railway bridge or an embankment; coastal towns have docks with cranes and a dockyard. A line with mapgen=2 keeps round 641's map. Round 643 ( mapgen=4 ): no road or paving crosses the computer player's base sites, and the woods are as dense as on the original maps; wowdump --mapgen-check <game> <earth seed> <sectors> measures an earth's maps against the 30 originals. A line with mapgen=3 keeps round 642's map. Round 644 ( mapgen=5 ): the war map's rivers are the battle maps' rivers, on the same course, and the war map draws them. A line with mapgen=4 keeps round 643's map. Round 645 ( mapgen=6 ): the earth has its own towns and roads, drawn on the war map, and each battle map lays the same ones, so a road leaving one sector carries on into the next. A line with mapgen=5 keeps round 644's map. Round 646 ( mapgen=7 ): the earth has its own fields, heath, rock and woods, tinted on the war map, and each battle map's ground and woods follow them. A line with mapgen=6 keeps round 645's map. Round 647 ( mapgen=8 ): on an earth with railways ( rails= ) the earth lays each railway itself between two neighbouring sectors' towns, along the valleys and roads; the war map draws it and each battle map lays the same line, so it runs on from map to map. A line with mapgen=7 keeps round 646's map. On every kind of battle map, a building or tree left standing on a railway's track is now cleared when the map loads. Round 648 ( Make this sector again ): on the menus' earth, Alt and the mouse wheel over a sector gives it another battle map, its number shown on the sector ( #1, #2 ... ; back to none for its own ), kept in the seed line as sectorseed=8:1,... ; the earth, its rivers, roads, towns and railways stay as they are, only that sector's hills, fields, woods and streets are made again. A double click on the sector shows the new map in the battle map editor, whose ground and scenery edits are kept with the game as on any map. Round 649: the earth editor's Pack for the original game ( and wowdump --package with a lands=5 line ) makes procedural battle maps for WoW.exe too: each of the original's 30 sectors gets a map made from the line ( its generator and sectorseed= ), the original's size and ways in, the computer player's base sites kept clear, with its own scenery and mini-maps, all within the original's limits; Dump earth as a mod carries them in its seed line. Round 650: battle maps are made several times faster: each map's ground is painted on all the computer's cores ( the largest procedural map in under a second on four cores, 1.3 on two, about 2.4 on one; the remixed maps too ), byte for byte the same maps as before; the log says how long each took. Round 651: the procedural maps measured for becoming the default ( five earths against the 30 originals, how closely each follows its war map, the arena, a gallery beside the originals ); wowdump --mapgen-check prints the match too. Since round 655 they are the menus' default ( the remixed maps, lands=1-4, and the original's still a choice on the Battle maps row; a line with lands=4 or none plays as before ). Round 652 ( mapgen=9 ): the procedural maps look more like the originals: fields in large blocks each mostly of one colour, broader patches of grass, crags standing up in ridges where the war map shows rock, and winding necks of varying width with ragged ends to the ways in from the sea. A line with mapgen=8 keeps round 651's map. Round 653 ( mapgen=10 ): tidier and calmer: no specks of rock, brown or meadow, the fields gathered into larger farmlands, smoother land with level ground between the hills, and rivers that bend. A line with mapgen=9 keeps round 652's map. Round 654 ( mapgen=11 ): two to four big hills with steep, shaded scarps, cliffs along part of the open coast, and the homes shaped like the capitals: the Martians' on a level plateau in three stepped rings ( the Grampians' circle ), a broad river winding past the Humans' with bridges where the roads cross ( London's ); on a Multiverse earth the homes also take London's and the Grampians' own base plans round their capital HQs. A line with mapgen=10 keeps round 653's map. Round 656 ( mapgen=12 ): London's river is the earth's own, the main stream through the Humans' home, carried down to the sea and up past the home over the neighbouring sectors' battle maps ( bridged, shown on the war map ), each earth's its own way, the base on its bank. The plan and how far it's got: WoWEngine/docs/PROCEDURAL-MAPS.md.
	- Around the release ( v0.3.5, round 636 ): what's new since v0.3.4 is the release's own notes ( WoWEngine/docs/RELEASE-NOTES.md, the text of the GitHub release and the Discord post ), and the steps to release it are WoWEngine/docs/RELEASE-STEPS.md; every update's detail is PATCHNOTES.md beside the programs.
	- Around the release ( v0.3.4, round 604 ): what's new since v0.3.3 is the release's own notes ( WoWEngine/docs/RELEASE-NOTES.md, the text of the GitHub release and the Discord post ); every update's detail is PATCHNOTES.md beside the programs.
	- Around the release ( v0.3.3 ):
		- Seasonal touches ( always on, no setting; round 627 retired the old `Seasonal touches` line, which leaves WoWRevived.ini on the next start or reinstall ): a small touch on the menus on certain days, by your own computer's date. docs/CALENDAR.md lists the days.
		- Already have WoWRevived installed? Extract the release over it and start WoWLauncher: it takes the install over as it is, its language found from the old install's own files.
		- WoWRevived's HD movies, one zip for each of the five releases, about 600 MB each: [the HD movies' release](https://github.com/Thor110/WoWRevived/releases/tag/loose) ( English, French, German, Italian and Spanish ). The launcher downloads the one for your game's release ( Options, Install again or repair, Download the HD movies: the zip for your game's release, with a progress bar, the speed and the time left ), or extract the zip for your language into the game's folder ( each .mp4 beside its .smk ); the launcher's Install again or repair can then remove the original .smk movies they replace, and installing again puts them back.
		- `WoWEngine --map-editor` opens the earth editor ( the war map and battle map editors a step away ) and `--save-editor` the save editor; WoWViewer's buttons open them when the engine is beside it.
		- Network matches compare both players' games ( release, mods, texture packs ) before they start, and say what differs.
		- How many pods the Martians get, and how often, is an option too: Game Options, Modern Gameplay, Pods and research, Pods and A pod every ... hours ( `Pods` and `Pod Interval (hours)` under [Tweak] in WoWRevived.ini; the original's 8, one every 24 hours, 0 for none ). A custom campaign or a mod can set its own ( `pod count =` and `pod hours =` ), Multiverse earths get them with [Modern] `Pods on made earths` = 1, where they land and what they carry can be chosen too ( Modern Gameplay, Pods and research, Pods land and Pods carry; [Tweak] `Pod sector`, `Pod load` and `Pod units`, e.g. `Pod units=62, 62, 91`; a mod's `pod sector =`, `pod load =` and `pod units =`; drawn as the original by default ), and with [Modern] `Pod requests` = 1 ( Modern Gameplay, Pods and research, Pod requests ) ( = 2: once "Pods from Mars" is researched, General Enhancements, "Landing Pods" ) a Martian player can order a pod from a tripod factory's Build List and click the sector where it lands ( the right button: drawn; it lands [Tweak] `Pod request hours` later, 72 ), and a copy of a game for the original WoW.exe carries the pods still to come ( the original's limit is 8 in all, fixed in its code ). A research page with no picture of the game's ( new ones like Landing Pods ) shows an IMAGE NOT FOUND picture, in the side's own size and colours, until one is made: put it in `DAT\research\martian_page_62.png` ( or `human_page_NN.png` ); the two blank examples are `DAT\research\image_not_found_human.png` and `image_not_found_martian.png`. **Research in pages** ( Modern Gameplay, Pods and research; `[Modern] "Research in pages"`, 1 ): what doesn't fit on the research screen goes on further pages, as a mod's or the engine's own extra pages can need. A folder with more tabs than fit above the drawer ( the Martians': the screen's foot ) shows as many as fit and one more, **Tabs 1 of 2 >>**, that steps to the next ones; a page's text or its proposals that run past their picture end in **More (1 of 2) >>**. The original's own fit, so they look as they did; 0 shows everything at once, as the original. The hours the Pods from Mars and the carriers' research take are on the same menu ( `[Tweak] "Pod research hours"`, 240, `"Carrying research hours"`, 48 ).
		- Saves keep loading when the research grows: a save made before new research items were added ( by WoW Engine or a mod's OBJ.ojd ) loads with everything in place, the new items locked as in a new game.
	- Network play: Network Campaign on the main menu ( Start Network Game, Join Network Campaign, Load Network Campaign ), a campaign, civil war or custom campaign for two players, connected directly ( found on the local network by itself ) or through the relay server wowrelay with a four-character code. Both games play by the host's rules; matches save as Network.nnn. The Host Game menu's **Campaign** row also offers **Skirmish**: any battle or random campaign set up on the Skirmish
menu, two to four sides, bases, teams and bots included ( see Skirmishes below ).
( README-MULTIPLAYER.txt, README-RELAY.txt )
		- Balance ( `Sides` under [Multiplayer], on the host's menu, round 609 ): how the two factions build, research and are armoured in the match. Even by default: both by the same figures. As the original: the joining player's faction gets the computer player's help ( it builds 15% faster ), as it always did. Or an edge for one side: the Humans 10, 20 or 30% ahead, or the Martians 10 or 20% ( that much faster building and research, that much more armour ). A match saved before keeps the original's way.
		- Password ( round 624 ): an optional Password line on Start Network Game and Join Network Campaign. With one, the host's match goes only to a player who types the same; anyone else is told the password is wrong, and a direct host goes on waiting. Typed as stars, Alt+V shows or hides it ( its tooltip says so ). It crosses the network only as a SHA-256 hash of a new random challenge and the password, and is never written to WoWRevived.ini, a save, a replay record, the seed line or the log: it is forgotten when WoWEngine closes. Empty means no password, as before. `--match-password <text>` sets it from the command line. ( README-MULTIPLAYER.txt, "Passwords" )
	- Skirmishes: Skirmish on the main menu, made from a seed you can share. One battle ( a built-up base and the force sent against it, in a sector, hour, size and weapons you choose or leave to the seed ) or a random campaign of all thirty sectors. After a battle: play it again, a new seed, or watch the replay. ( README-SKIRMISH.txt )
	- The editor: in any single-player game, Escape, Editor lets you order both sides ( H switches between them ), with or without the computer; Options, Save editor opens any of your saves in it, multiplayer saves included while they aren't being played.
	- The rules fingerprint: each save gets a small .rules file with a code for the rules it was played with, a way to tell, not a lock.
	- Modding without converting files to the game's formats. ( each with a guide shipped beside the programs )
		- PNG pictures in place of any sprite, frame by frame, named as WoWViewer exports them, at 1x, 2x, 4x or 8x the size. ( README-OVERRIDE.txt )
		- Texture packs for the battle map's units, buildings and scenery, including separate looks for a civil war's other side. ( README-TEXTURE-PACKS.txt )
		- Loose sound files: WAV, OGG, MP3 or FLAC ( or the game's own .snd ) in SFX and VOX in place of any sound effect or voice line. ( README-SOUNDS.txt )
		- Unit models from OBJ, glTF or GLB in a texture pack, part by part, keeping the game's animation. ( README-TEXTURE-PACKS.txt )
		- Buildings stay as they are: they aren't 3D models but pictures rendered beforehand and cut into pieces, so they're reworked with texture packs and PNGs rather than replaced as models.
	- A documented WoWRevived.ini: every setting with its description and default, written by the launcher or the game, whichever starts first, and kept as the game saves settings; delete it and it's made again with every setting at its default, or use Game Options, Presets, Restore every setting, which keeps the screen, the language, the keys, the colours, the mods and the skirmish's choices ( Presets, Restore every setting: what's kept, turns each on or off ). Every setting is a live line ( `EnableFogOfWar=1` ), so editing its value works; a line starting with ; is a note only, and an older ini's commented-out settings are made live, keeping what was written in them.
	- Building on the battle map as in the original: construction vehicles place buildings, turrets, mines and fences, with the green and red placement outline; fences laid post by post and shot down post by post.
	- Breakable bridges, and the route finder spread over the game's updates as in the original.
	- A log file that records crashes and stalls, to make bug reports easier.
	- WoWRevived's 1080p movies ship separately: they play on Windows, and on macOS and Linux through ffmpeg when it's installed (the original movies otherwise), so the original movies are kept.
	- Still to do: testing everything in play, then the road map ( WoWEngine/docs/TASKLIST.md ).

This might not all happen but I wanted to create a more accessible guide for running the game on modern systems, while the information exists much of it is scattered across the internet.

Discord server : https://discord.gg/bwG6Z3RK8b

## Main Game Functionality

Some quality of life changes have been made to the game, from incorrect text entries to the removal of unnecessary buttons and more.

Critical Event Options - Edited

This was fixed by adding two leading spaces to the TEXT.ojd file for these entries.

<div align="center">
  <img src="images/menu-critical-edited.png" alt="Critical Event Options - Edited">
</div>

Critical Event Options - Unedited

<div align="center">
  <img src="images/menu-critical-unedited.png" alt="Critical Event Options - Unedited">
</div>

Display Settings - Edited

This was fixed by patching the executable to jump past the instructions to create these buttons.

The resolution slider was also removed because this is now handled by the launcher and the original functionality required restarting the game.

<div align="center">
  <img src="images/menu-settings-edited.png" alt="Display Settings - Edited">
</div>

Display Settings - Unedited

<div align="center">
  <img src="images/menu-settings-unedited.png" alt="Display Settings - Unedited">
</div>

Unit Border Selection - Changed from 640x640 to 2048x2048

<div align="center">
  <img src="images/custom-border-select.png" alt="Unit Selection Border">
</div>

The render order for the building file COTTFACT.IOB has been fixed which previously caused the frontmost smokestack to get rendered behind the main building.

<div align="center">
  <img src="images/building-factory-smokestack-ordering.png" alt="Smokestack Render Order">
</div>

Some missing pixels have been restored for building sprites, seen in the following previews.

<div align="center">
  <img src="images/building-martian-pixels-restored.png" alt="Missing Pixels Restored">
</div>

Violent stretching of the Human Airship unit has been fixed, it seems this was fixed in the original game files but hadn't been renamed from the cancelled ZEPPLIN3.WOF to AIRSHIP3.WOF in the game files.

Screenshot taken from a video posted by Sulus in the Discord server.

<div align="center">
  <img src="images/airship-stretching-fixed.png" alt="Violent Airship Model Stretching">
</div>

Sector 22 South Wales Terrain Geometry Hole

<div align="center">
  <img src="images/south-wales-terrain.png" alt="Sector 22 South Wales Terrain Geometry Hole">
</div>

Sector 22 South Wales Terrain Geometry Hole Fixed

<div align="center">
  <img src="images/south-wales-terrain-fixed.png" alt="Sector 22 South Wales Terrain Geometry Hole Fixed">
</div>

Discord Rich Presence

<div align="center">
  <img src="images/discord-rich-presence.png" alt="Discord Rich Presence">
</div>

## Custom Launcher

A custom launcher that makes it easy to access both campaigns as well as adjust settings.

![Launcher](images/launcher.png)

I tried to match the original launcher as best as possible, I was even able to find a high quality version of the launcher image embedded in the games installer.

<div align="center">
  <img src="images/launcher-original.png">
</div>

Custom Keyboard Shortcuts - Work In Progress - Not Currently Enabled

<div align="center">
  <img src="images/keycodes.png">
</div>

Advanced Settings

<div align="center">
  <img src="images/advanced-settings.png">
</div>

Larger Minimaps Accessibility Option - Larger Minimaps

<div align="center">
  <img src="images/minimaps-larger.png" alt="Larger Minimaps">
</div>

Larger Minimaps Accessibility Option - Regular Minimaps

<div align="center">
  <img src="images/minimaps-regular.png" alt="Regular Minimaps">
</div>

## File Extractor

A custom file extractor for extracting files from the .WoW archive format the game uses.

<div align="center">
  <img src="images/file-extractor.gif" alt="File Extractor">
</div>

## Sprite Viewer

A fully functional sprite viewer.

<div align="center">
  <img src="images/sprite-viewer.png" alt="Sprite Viewer">
</div>

## Unit Viewer

A fully functional unit viewer.

<div align="center">
  <img src="images/unit-viewer.png" alt="Unit Viewer">
</div>

Using this part of the application you can extract the 3D models for the units.

<div align="center">
  <img src="images/unit-viewer-zepp-extracted.png" alt="Zeppelin - Extracted - Viewed in Blender">
</div>

This is the Zeppelin unit as seen in-game, the screenshot is courtesy of Z-Fighter from the WoWRevived Discord server.

<div align="center">
  <img src="images/unit-viewer-zepp-in-game.png" alt="Zeppelin - In-Game">
</div>

## Terrain Viewer

A work in progress terrain viewer.

<div align="center">
  <img src="images/terrain-viewer.png" alt="Terrain Viewer">
</div>

## Building Viewer

A fully functional building viewer, this uses the same window as the unit viewer.

<div align="center">
  <img src="images/building-viewer.png" alt="Building Viewer">
</div>

## Font Viewer

A fully functional font viewer.

<div align="center">
  <img src="images/font-viewer.png" alt="Font Viewer">
</div>

## Save Editor

A work in progress save editor.

![Save Editor](images/save-editor.png)

## Text Editor

A text editor that makes it easy to adjust any entry in the TEXT.ojd file.

![Text Editor](images/text-editor.png)

## Map Editor

A work in progress "Map Editor" that currently just parses the .nsb level data.

<div align="center">
  <img src="images/map-editor.png" alt="Map Editor">
</div>

## Video Playback Intercept

A custom Smackw32.dll that intercepts the original smacker calls and replaces them with a more modern system for playing the newly upscaled videos.

![Video Playback Intercept](images/wrapper.png)

## Custom Extended Backgrounds

Upscaled menu sprites for all supported resolutions which are swapped around when changing the resolution in the launcher.

Human Background Menu

<div align="center">
  <img src="images/menu-background-human.png" alt="Human Background Menu">
</div>

Martian Background Menu

<div align="center">
  <img src="images/menu-background-martian.png" alt="Martian Background Menu">
</div>

Original Backround Menu

All of the original menu backgrounds sat in the corner at 640x480 no matter the resolution you were using.

<div align="center">
  <img src="images/menu-background-original.png" alt="Menu Background Original">
</div>

## Martian War Map

Though this could use a little cleanup, I added the coast of Europe to the Martian view of the war map.

<div align="center">
  <img src="images/custom-martian-warmap.png" alt="Martian War Map">
</div>

Similarly I expanded the Human view of the war map, I chose not to add the edge of Europe, partially because making it look right would be difficult, but also because the style is that of a paper map of the British Isles, which in real life likely wouldn't include Europe in the games timeline and setting.

## Expanded Backgrounds

These are a work in-progress, AI (Gemini) was used to generate portions of the extended backgrounds, but they have undergone extensive editing.

There is still a lot of cleanup left to do before these images are viable for use, but I have done my best to try and ensure that they are resolution agnostic and people using different resolutions won't miss out on much.

CD Player Menu - Expanded - Finished

<div align="center">
  <img src="images/custom-cd-player.png" alt="CD Player Menu">
</div>

CD Player Menu - Original

<div align="center">
  <img src="images/custom-cd-player-original.png" alt="CD Player Menu - Original">
</div>

Human Briefing Menu - Expanded - Finished

<div align="center">
  <img src="images/custom-human-briefing.png" alt="Human Briefing Menu">
</div>

Human Briefing Menu - Original

<div align="center">
  <img src="images/custom-human-briefing-original.png" alt="Human Briefing Menu - Original">
</div>

Human Research Menu - Expanded - Finished

<div align="center">
  <img src="images/custom-human-research.png" alt="Human Research Menu">
</div>

Human Research Menu - Original

<div align="center">
  <img src="images/custom-human-research-original.png" alt="Human Research Menu - Original">
</div>

Martian Briefing Menu - Expanded - Finished

<div align="center">
  <img src="images/custom-martian-briefing.png" alt="Martian Briefing Menu">
</div>

Martian Briefing Menu - Original

<div align="center">
  <img src="images/custom-martian-briefing-original.png" alt="Martian Briefing Menu - Original">
</div>

Martian Research Menu - Expanded - Finished

<div align="center">
  <img src="images/custom-martian-research.png" alt="Martian Research Menu">
</div>

Martian Research Menu - Original

<div align="center">
  <img src="images/custom-martian-research-original.png" alt="Martian Research Menu - Original">
</div>

## Enhanced Original Assets

These are the human battle map unit icons.

<div align="center">
  <img src="images/human-comparison.gif" alt="Human Battle Map Unit Icons">
</div>

These are the martian battle map unit icons.

<div align="center">
  <img src="images/martian-comparison.gif" alt="Martian Battle Map Unit Icons">
</div>

Many more assets have been reworked, most of which is barely noticeable but in general adds a little more colour depth to the interface.

Please note that these enhanced assets are disabled by default and can be enabled in the launcher.

## Decomp/Recomp - WoWEngine

WoWEngine is a rebuild of the game's engine in C++20 with SDL3, written routine by routine from the disassembly of the original executable. The aim is 1:1 parity with the original game: the same rules, the same numbers, the same draw order and the same use of random numbers. Anything that changes how the game plays sits behind an option in the Modern Options menu, the only changes made without asking are fixes for faults in the original.

It runs natively on Windows, macOS and Linux as a 64-bit program, so there is no need for compatibility settings, a DirectDraw wrapper or DirectPlay. Like the patched game, it keeps its settings in WoWRevived.ini in the game's folder, so existing installations carry straight over.

The engine contains no game data, it runs on the files from the original Human and Martian discs.

The source code and its documentation are in the [WoWEngine](WoWEngine) folder, see [WoWEngine/README.md](WoWEngine/README.md) for how to build it.

### Installing

WoWEngine comes with its own installer and launcher, WoWLauncher, laid out like the WoWRevived launcher. ( This is not the original game's installer, which should still not be used for the patched game. )

Start with **WoWInstaller** beside the programs ( WoWInstaller.cmd on Windows, WoWInstaller.command on macOS, WoWInstaller.sh on Linux ): it opens WoWLauncher to install the game, and is taken away once the game is installed, leaving WoWLauncher to start it from then on. **WoW Human Game** and **WoW Martian Game** beside it start the game as either side straight away ( H on the main menu switches sides too ), and stay after the install. WoWRevived.ini is written by the launcher or the game, whichever starts first, with every setting described; delete it and it's made again with every setting at its default.

- Insert either disc, or both, and it finds them within a couple of seconds, or choose **Use Disc Images...** to install from .iso or .bin/.cue images instead.
- It copies the game, rips the music from the discs and copies in the updated TEXT.ojd for the language of your discs.
- With the game installed, it opens on the launcher screen with **Start Human Game** and **Start Martian Game**; its **Options** page also has **Patch notes** ( every update's, newest first ), **The manual** ( the PDF the install laid out, opened in your PDF reader; German and Spanish installs get manuals remade from the English scan, translated page by page ) and **Guides and help** ( every guide in the release, from the questions and answers to mods, texture packs and running a relay, opened in your own viewer ), **Language** ( the game's text in any of the five languages at once; its speech and movies from that language's discs, installed again, which writes only the files that differ ) and **Install again or repair**, which copies only what's missing ( an install from .iso images has no music: give it the discs or .bin/.cue images afterwards and only the music is added ).
- Extract a new release over an older one and start WoWLauncher: it brings the install up to date by itself ( the game's text, new settings ) and says so; the discs aren't needed again.
- On Windows, its **Options** page can start the original game instead ( WoWRevived's WoW_patched.exe with its two DLLs, Smackw32.dll and _inmm.dll, built with the release and copied into the game's folder when chosen and again before each start, which names any file that's missing rather than failing; the disc's own Smacker library is kept beside them as smackw32_original.dll, and plays any movie that has no upscaled .mp4, so the disc's .smk movies still play ).

- **A smaller install** ( round 597 ): as it ends, the install packs DAT\Dat.wow tighter ( each sprite's runs joined, a row the same as one before it shared, the same entries stored once: about 25 MB to 22.8 MB, the same pictures, read by both executables ) and keeps the ripped music as FLAC ( lossless, about half the size: some 160 MB less ). Every file is checked before it replaces the old one: the archive entry by entry, each track decoded again and compared sample for sample. `[Install] "Smaller archives"` and `"Music as FLAC"` ( both on ) say which; the launcher's Options, **Tidy or shrink the install** does it for an install already there ( **Smaller: archives and music** or **Smaller: archives only**, the choice kept for later installs ). Round 598: with "Music as FLAC" on, the music is ripped straight to FLAC from the disc ( no WAV written, each track checked as it's made ); Tidy or shrink is a page of rows in the launcher ( no longer a message box ), each row there only while it has something to do, and once the install is as small as it goes the row is **Tidy the install** again. Round 601: once the install is tidy too ( no half-written files left over; checked at the launcher's start, and after a Tidy ) the row isn't shown at all, and `[Install] "Tidied"` keeps the tidy version that was found done, so it isn't looked for again until a release adds a new kind of tidying ( a higher version ), when the launcher checks once more at its start. Round 599: a new install no longer lists its music among the files replaced; only a track whose music differs from the install's own is. WoW Engine plays FLAC, and so does the original game with WoWRevived's _inmm.dll from this release. MAPS.WoW is left as it is: the game's own packing is already as tight as it goes there.

The music can only be ripped from a disc or a .bin/.cue image, as .iso images only hold the data track. Reading the music straight from a drive works on Windows and Linux, on macOS it has to come from a .bin/.cue image.

### 640x480 vs 1920x1080

The original game drew everything at 640x480. WoWEngine draws the war map and battle map at the full resolution chosen, and the resolution is applied the moment it is changed in the Display Settings menu.

War Map

<table>
  <tr>
    <td align="center"><img src="images/wowengine/engine-warmap-640.png" alt="War Map - 640x480"><br>640x480</td>
    <td align="center"><img src="images/wowengine/engine-warmap-1080.jpg" alt="War Map - 1920x1080"><br>1920x1080</td>
  </tr>
</table>

Battle Map

<table>
  <tr>
    <td align="center"><img src="images/wowengine/engine-london-640.png" alt="Battle Map - 640x480"><br>640x480</td>
    <td align="center"><img src="images/wowengine/engine-london-1080.jpg" alt="Battle Map - 1920x1080"><br>1920x1080</td>
  </tr>
</table>

### Everything from WoWRevived

All of the features and file fixes made especially for WoWRevived are included:

- The updated TEXT.ojd files for English, French, German, Italian and Spanish.
- The fixed game files: the Cotton Factory smokestacks, the Airship model, the hole in Sector 22 South Wales and the restored building pixels.
- The extended backgrounds for every supported resolution and the extended war map. The engine picks the right ones for the resolution in use, so no files are swapped around.
- Enhanced Assets, as an option in the Modern Options menu.
- WoWRevived's 1080p upscales of the movies are played when they are installed, otherwise the original Smacker movies play through the engine's own decoder.
- Volume sliders that are actually saved, the master volume applied to the music and the music playback option that keeps the music playing when the window loses focus.
- The Display Settings menu without the broken 8/16 bit colour toggles and the "Lights" toggle that could crash the game when using infiltration.
- Discord rich presence, with the same states as WoWRevived.

<table>
  <tr>
    <td align="center"><img src="images/wowengine/engine-research-1080.jpg" alt="Human Research - 1920x1080"><br>Human Research - 1920x1080</td>
    <td align="center"><img src="images/wowengine/engine-cd-player-1080.jpg" alt="CD Player - 1920x1080"><br>CD Player - 1920x1080</td>
  </tr>
</table>

### Modern Fixes

These are fixes for faults in the original game and are on by default once WoW Engine's options are turned on ( a fresh install starts as the original game; one button in Game Options turns them on ):

- The resolution is applied at once, without restarting the game, and the first start uses the desktop's resolution.
- Starting a new campaign never overwrites the Human.000 and Martian.000 start files, which the original game could do.
- Upgraded buildings fight at their upgraded level, in the original game a Level 3 Vehicle Factory still fought as a Level 1 on the battle map. ( can be turned off )
- Loose map files placed in the MAPS folder are used, as loose files in the DAT folder already were.

### Modern Options

The Modern Options menu is opened from Game Options in the main menu, or from Campaign Options on the war map.

<div align="center">
  <img src="images/wowengine/engine-modern-options.png" alt="Modern Options">
</div>

| Option | Default | What it does |
|---|---|---|
| Upgraded buildings in battle | On | Upgraded buildings fight at their upgraded level |
| Popup menus stay open | Off | The right-click popup menus stay open after the button is let go, items are clicked |
| War map status strip | Off | A strip at the bottom left of the war map naming the sector or button under the mouse |
| Group keys and Shift select | On | Ctrl + a digit keeps the selection, the digit selects it again, pressed twice it moves the view there, Shift adds to the selection: vehicles to vehicles, defence guns to defence guns ( round 605: Shift + click or a drag box over your turrets and emplacements, then Ctrl + click to Force Fire with them all ) |
| More save slots | On | The Load and Save menus have pages of five, up to slot 999 |
| Battle zoom | On | +, - or the mouse wheel to zoom the battle map, R to reset |
| HUD scale | 100% | The size of the war map and battle map panels and their tool tips, from 50% to 300% |
| Menu scale | 100% | The size of the menus, up to 225% at 1920x1080 (the largest that fits the resolution) |
| Fade between menus | Off | The original game's fade between menus |
| Enhanced assets | Off | WoWRevived's Enhanced Assets, switched on or off without a restart; also reads a texture pack from the TEXTURES folder (see WoWEngine/docs/TEXTURES.md) |
| Original display settings | Off | The original Display Settings menu |
| Play in a window | Off | Windowed mode, the window's size is remembered |
| Stretch the picture | Off | Fill the screen instead of keeping the picture's shape |
| System mouse pointer | Off | The system's mouse pointer instead of the game's |
| Music playback | Off | Keep the music playing when the window loses focus |
| Discord rich presence | On | Discord rich presence |
| Record input / Play a recording | | Record a game's input and play it back |
| HUD layout | Original | Where the maps' panels sit: mirrored, flipped or both |
| Menu layout | Original | Where the menus' rows sit: mirrored, flipped or both |

A first start is **the original game only**: its menus and its values, with H on the main menu to switch sides and one
button in Game Options, **WoW Engine's options: turn them on**, which brings every new option and menu entry in ( the
main menu is made again to show them ). After that, Game Options, Presets, **The original game only** turns them off
again.
**Undo in play** ( `Undo in play = 1` under [Modern] in WoWRevived.ini ): on the war map of a single-player game Ctrl+Z
takes your last order back ( a move, a Build List's order, a retreat; a move only until its units set off, as the
right button's cancel ) and Ctrl+Y makes it again, the last 50, until a
battle is fought; never online.
**Side swap** ( `Side swap = 1` under [Modern] in WoWRevived.ini, or the Computer player menu's *Side swap* row ) lets H switch the side you play in a single-player game, never online; `Side swap = 2` is the full swap, the computer taking up the side you left ( on the war map and in a battle under way ) until H gives it back. In the save
editor, a unit's group can be made larger or smaller; past eight units it's shown in red, with the warning that the
original game would crash on it ( WoW Engine plays it ).

WoW Engine works as a lens both ways ( WoWEngine/docs/LENS.md ): the original game's limits are the frame, opened up
by its settings into a much larger engine, and anything it makes can be held to the original's limits so the original
game plays it. An earth, its battle maps, its fractals and its hand edits are all a seed; pictures painted by hand ( a
war map background, a texture ) are the one thing a seed can't carry, and go in a mod beside it. An idea for later, written down in LENS.md "In theory": a side-loaded DLL for the original executable, as WoWRevived's Smackw32.dll already is, adding a middle-man page between the original's own menus that holds new pages and options and swaps in made maps and files the original can read. For comparing the two
side by side, advanced players can install WoWRevived's own release ( its patched WoW.exe ) against the same game
files: WoW Engine's Pack for the original game and `--convert-save` make maps and saves it loads. A launcher that does
this for you, with a map and mod manager, is planned. How many earths and maps there are to make, within the
original's limits and within WoW Engine's, is counted on the earth editor's Files menu, Game Options' Data Analysis and by `wowdump --statespace`
( about 10^218,221 the original can play and 10^218,568 for WoW Engine; WoWEngine/docs/STATESPACE.md "The chart and
the numbers written out" explains how they're counted, every variable, and links both numbers written out in full; both are finite within their limits, and infinite once anything open-ended, such as animations, factions, mods or colours, is counted in ).

The keys can be changed from Game Options, **Keys**: every key of the war map, the battle map, the battle map editor
and the war map editor listed nine to a page ( as many pages as there are keys, so new ones get pages of their own ),
a row pressed waiting for the new key, the game's own keys a button away. A key can be any keyboard key, the mouse's
middle or side buttons, or a game pad's button. They're kept in WoWRevived.ini under `[Keys]`.
The war map's clock speeds ( 1 to 9, and 0 for 10 ) are on the Keys pages too ( round 629 ), and so are the war map's
zoom keys ( round 631 ).
Walk about's keys and the earth drawing's have pages of their own ( round 632 ), and the battle map's F8 ( walk about ),
F9 ( hide the HUD ) and X ( a station's other side ) and the battle map editor's Delete and Insert are on theirs. A
walk about key held moves for as long as it's held, whatever it's bound to. Escape, Ctrl and a digit and the drawing's
Ctrl+Z and Ctrl+Y move with Every key, below.

Every key can be moved ( round 633, for accessibility ): the Keys menu's **Every key** pages have a row for each key the
game reads, Escape, Return, Ctrl, Shift, Alt, the arrows, F1 to F12, the letters and digits and more. A key, mouse
button or game pad button set on a row acts as that key everywhere, in the menus and every editor too, and the key it
stands for does nothing unless it's set on another row ( so swapping two keys is two rows ). A key set as Ctrl, Shift
or Alt holds it; Left click and Right click let a key click where the pointer is. They're `Key Escape`, `Key A` and so
on under [Keys] ( the signs in words: `Key Equals`, `Key Semicolon`, `Key Full Stop` ). Typed text stays as typed.

The war map zooms like the battle map ( round 631, from a player's notes ): + and - or the mouse wheel, Z to go back
to the game's own view ( R is the research screen there ). Each step is a quarter closer or further, from twice as
close to twice as far, never past the map's edge; the panels and the mini-map stay as they are, and the mini-map's
box shows the zoomed view. It's on unless `War map zoom`=0 under [Modern]; the keys are `War map zoom in`, `War map
zoom out` and `War map zoom reset` under [Keys]. In the war map editor, + and - still size the picked units' groups.

The war map's clock now runs at the original's speeds ( round 631 ): 0, 1, 2, 3 and 4 game hours a second, then 6,
8, 10, 12, 14 and 16. The engine had read the table as 0 to 10, so speeds 5 to 10 were slower than the original's;
the top speed ( the 0 key ) gave 10 hours a second where the game gives 16. The clock also follows `Game Frequency`
under [Main] as the original does, instead of taking it as 30.

Two scrolling options sit under Scroll Speed in Display Settings ( round 629, from a player's notes ):

| Option | Default | What it does |
|---|---|---|
| Lock the mouse | Off | Keeps the pointer inside the game's window, on the maps only or always, so the screen's edge scrolls the map in a window or with a second screen ( `Lock mouse` under [Modern]: 0, 1 or 2 ) |
| Smooth key scrolling | Off | Holding a scroll key glides the war map or battle map, up to the Scroll Speed ( twice it with Ctrl ), and eases to a stop when let go, instead of a jump a press ( `Smooth key scrolling` under [Modern] ) |

Battle Zoom

<div align="center">
  <img src="images/wowengine/engine-battle-zoom.jpg" alt="Battle Zoom">
</div>

HUD Scale - 200% on the war map at 1920x1080

<div align="center">
  <img src="images/wowengine/engine-hud-scale.jpg" alt="HUD Scale">
</div>

More Save Slots

<div align="center">
  <img src="images/wowengine/engine-more-save-slots.png" alt="More Save Slots">
</div>

A Martian pod landing in a Human sector at 1920x1080

<div align="center">
  <img src="images/wowengine/engine-martian-landing.jpg" alt="Martian Pod Landing">
</div>

### Civil Wars ( work in progress )

Two new campaigns, started from the main menu under Start New Campaign: **Human Civil War** when playing as the Humans, **Martian Civil War** when playing as the Martians.

- The Human Civil War sets the Humans against each other, the player's side starting from Scotland against London.
- The Martian Civil War is set after the Humans have lost the Earth, the player's Martians starting from London against Scotland.
- There are no pods in either, the computer player plays the other side with its own faction's rules, and the other side's units are shown in different colours on the battle map.
- Each side has its own unit table, so the other side's units take the enemy armour settings as in the regular game.
- There are no ending movies; a civil war goes straight to the credits.
- Civil war campaigns are saved separately ( HumanCW.001, MartianCW.001 ) so the original game never sees them, and they are listed in the same Load menu with "(Human Civil War)" or "(Martian Civil War)" after their names.

The starting layouts are a first draft and the two sides still need evening out. They are read from DAT\CivilWar.txt when a civil war begins, so which sectors each side starts with can be changed there and tried with a new campaign, no rebuild needed. Its `remove = sector type [count]` and `add = sector player|other type [count]` lines change a start object by object, the added ones copied from the start file's own.

### Modern Gameplay

Rules the engine can change, in a menu of their own (Game Options, Modern Gameplay), all off by default but the first and the last:

| Option | Default | What it does |
|---|---|---|
| Upgraded buildings in battle | On | Buildings upgraded on the war map fight at their new level |
| Unlimited building | Off | Factories and construction vehicles ignore the per-sector limits (one command building per sector) |
| Building from the war map | Off | A construction vehicle's buildings ordered from the war map's Build List |
| Enemy bases outlast their HQ | Off | Destroying the enemy's command building doesn't blow up the rest of its base |
| Skip briefings | Off | Straight from the war map into battle and back |
| Losing the capital ends the game | On | ( round 654 ) As the original: a side whose home sector falls loses at once, and nothing can be fought after it ( the original let a battle slip in before the movie ). Off: the war goes on until a side holds no sector and has no units ( `[Modern] "Losing the capital ends the game"`; a match rule in network games ) |

**The map's buildings** (a button on Modern Gameplay, round 581; the bridges' two rows moved there):

| Option | Default | What it does |
|---|---|---|
| Full control on bridges | Off | Units crossing a bridge aim, return fire and take new orders |
| Bridges stay broken | Off | A destroyed bridge stays down until a construction vehicle rebuilds it, kept beside the save |
| Scenery stays destroyed | Off | Houses, farms, woods and key buildings destroyed in a sector's battles stay down at its next battles, kept beside the save (SaveGame\<save>.scenery); a landed pod stays standing and the craters don't fade (round 582) |
| Rebuild the sector's buildings | Off | A held sector's economy rebuilds its fallen scenery, a piece every 48 hours at the holder's building speed there; a Human sector clears a landed pod's wreck the same way (round 582) |
| Build the map's own buildings | Off | A construction vehicle's Build List in a battle lists the buildings the original's battle maps stand, put up at once and free ([Mods] "Buildable scenery off" turns types off; the Buildable scenery page) (round 583) |
| Tell me when scenery is rebuilt | Off | A box on the war map when a piece stands again or a pod's wreck is cleared ([Event] "Scenery Rebuilt"; the messages say it either way) (round 582) |

Below the switches:

- **Difficulty**: five steps, the original's in the middle. Easier or harder changes how tough the computer's units
  are and how fast it builds and researches, in campaigns, civil wars, custom campaigns and skirmishes alike.
- **Computer player**: the original's computer player is the default and the bottom of the scale; untick it, or move
  the Depth slider from 1 to 10, for WoWEngine's own, which plans further the deeper it goes. Measured in hundreds of
  headless battles against the original's: about even so far, and still being worked on.
- **Carrying**: Ironclads, Flying Machines, Balloons and boats carrying units, their loads and the research they need.
- **The map's buildings**: the battle map's own buildings in the Build List.
- **Pods and research**: the Martian pods, how often they land and what they carry, and research.
- **Original Options** ( round 629 ): some of the original game's own registry settings, now in WoWRevived.ini's
  [Tweak] and [Screen], as sliders: the no-build border at a battle map's edge ( lower lets you build nearer it ),
  the steepest ground to build on, units and boats in a sector, how far units see, the right button's quick cancel
  and the edge-scroll border, with a button back to the original's values. The rules' rows aren't shown in a network
  game, where the host's rules count.
- **The default settings**: every switch here back as it started.

The battle map also has **Auto Resolve Battle** in its options menu: the rest of the fight settled on the war map.

### Custom Campaigns

Main Menu, Custom Campaigns: a campaign is a small text file in the Campaigns folder saying what kind it is (Human,
Martian or either civil war), where it starts, whether the pods land, its own colours, and optionally its own intro
and ending movies, briefing, read-out narration and unit reskins. Seventeen come with WoWEngine: the fourteen converted
from yereverluvinunclebert's WotW Companion Application and Z-Fighter's, and three examples ( Quiet Skies, Stranded and
Highlands Alone ). The engine never changes the campaign files,
so the shipped ones stay as they are; new campaigns are welcome in the Discord's custom campaigns section. How to
write one: README-CUSTOM-CAMPAIGNS.txt.

### Multiplayer

Network Campaign on the main menu: a campaign, civil war or custom campaign for two players, connected directly ( the
other machine is found on the local network by itself, or by its address ) or through the relay server with a
four-character code. Both games play by the host's rules, stay in step tick by tick, and save as Network.nnn. The
host chooses how the clock is run, **Constant** by default: the war map's clock at a speed the host picks for the whole
match, with no stopping and starting ( the original's way, and the host's or either player's control, are a choice
away ).
The host's **Balance** row sets how the factions are built, researched and armoured: even ( the default ), as the
original ( the joining player's faction built 15% faster, the computer player's help left over ), or an edge of 10-30%
for the Humans or 10-20% for the Martians, for players who find one side too strong.
An optional **Password** on Start Network Game and Join Network Campaign keeps a match to the players who know it:
typed as stars ( Alt+V shows it ), sent only as a hash, and never saved.
( README-MULTIPLAYER.txt, README-RELAY.txt )

### Skirmishes

Main Menu, Skirmish: a single battle, or a whole random campaign, made from a seed. Each seed is a 13-character code to
share: the same code makes the same battle. Choose your faction, the enemy's (the other faction, or your own for a
civil war's battle: Humans against Humans, Martians against Martians), your role (defend or attack), sector, forces,
base, each side's weapons generation and Britain's balance, or leave any of them random. **More choices** has the
battle's hour, the attackers' strength (100% to
400% of the forces' size, 200% by default, as the defenders have their base as well), the defenders' units (none to
150%), which neighbouring sector the attack comes from, each side's units by type ( Attacking units and Defending units: a
tick for whether a type can come, and beside it how many, from the seed or exactly 1 to 20 ), how often builders are
drawn ( 10% by default, so they rarely invade ), and the units to a group; more than six units to a group asks
first, as it goes beyond what the original was played with. Measured over twelve seeds, the attackers win 1 battle at
100%, 4 at 200%, 6 at 300% and 9 at 400%. Every skirmish battle is recorded and can be watched again, checked tick for
tick, cheats included; music plays through them. ( README-SKIRMISH.txt )

**Sides, bases and teams** ( More choices, the **Sides** row; each click steps to the next layout, and the seed line
keeps it, so a shared code brings the same layout ):

| Sides row shows | Seed line | What you get |
|---|---|---|
| 2 | ( nothing ) | the original's battle: one base, its defenders and the invaders |
| 3 / 4, each against each | sides=3 / sides=4 | the invaders split into rival armies, each its own colours and way in, fighting you and each other |
| 3, 1+3 v 2 | sides=3 teams=010 | the third side your ally: never fogged, it lights your fog, and it wins with you |
| 4, 1+3 v 2+4 | sides=4 teams=0101 | two against two |
| 2, a base each | bases=2 | the "dual fortress": both sides a base and an army, far apart on one map |
| 3 or 4, a base each | bases=3 / bases=4 | every side a base and an army, spread out over the land |
| 4, a base each, 1+3 v 2+4 | sides=4 bases=4 teams=0101 | four bases, two against two |

teams= has a digit a side, the first yours: sides with the same digit are allies. bases= is for a battle skirmish
( 2 to 4; the sides are at least as many ); a base=0 battle gives every side an outpost army instead of a base. The
third and fourth sides' colours are **Colours, More colours** ( `[Colours] "Hue third side"` = 120 and `"Hue fourth side"`
= 240, degrees round the colour wheel ).

**Bots** ( More choices, the **Computer sides** row, shown with more than two sides; `bots=own` in the seed line ):
**one player for all** is the original's way, one computer player commanding every computer side; **each its own
player** gives every computer side ( and, in a network match, each bot ) a computer player of its own, with its own
groups and plans: it defends its own base and goes out for the other teams' bases as well as whatever it sees, so
rival bots fight each other as hard as they fight you, and an allied bot attacks your enemies. With the original's
depth ( `[Modern] "Computer player depth"` 0 ) a bot waits for a lead of three to one before it sends groups, roaming
and attacking what it meets until then; at depth 1-10 ( Modern Gameplay, Computer player, **Depth** ) each bot sends
part of its forces at the nearest, weakest enemy base at once and re-plans as the battle goes. The bots play the same
on every machine and in every replay. For example `sides=4 bases=4 bots=own` is four bases, every bot against every
other; `sides=4 bases=4 teams=0101 bots=own` is you and a bot against two bots.

**Watching battles** ( Options, **Display Settings** ): **Watch in 3D** plays the demo battles, the replays or both in
the 3D view, the camera following the fighting ( `[Modern] "Watch in 3D"` 0-3 ); **Replay clock** gives a replay the
war map clock's speeds, its slider and the digits 1-9 and 0 ( `"Replay clock"`, on by default ); **Hide the HUD** hides
the group icons and minimap in replays and demos or in every battle ( `"Hide the HUD"` 0-2 ), and F9 hides or shows it
in any battle. **Group icons** ( `[Modern] "Group icons"` 0-2 ) is for battles with many groups, as large multiplayer games
have: off, one icon per group as in the original; by type when crowded, once the icons would take more than a row; or
always by type. Each unit type's groups then share one icon with their count ( x3 ): a click selects them all, Shift
adds them to the selection, a second click looks at them. **Health boxes a row** ( `[Modern] "Health boxes a row"`, 5;
Display Settings ) puts the health boxes under each group icon in rows of that many, every unit's shown, and spaces the
icons to the group with the most, so a large group's boxes no longer run into the next icon; 0 is the original's one
row of at most 8. The war map's counters show their boxes the same way, in rows of that many under each counter.

**Network skirmishes**: Network Campaign, Start Network Game, **Campaign: Skirmish** ( the row steps through new campaign, civil war,
custom campaigns and Skirmish ). **Set up the skirmish** opens the Skirmish menu itself, every choice and More choices
page as for one player, with **Use for the match** to come back; the host's menu then shows the skirmish's seed and its
**Sides** in words. Hosting makes the skirmish once, on the host's machine, and sends it with the rules: the joining
player's Accept page shows the whole line, and both machines play the same battle or random campaign. In a battle
skirmish the host is side 1 and the joining player side 2; with sides=3 or 4 the extra sides are **bots**, the computer
player run the same way on both machines ( their orders are the game's, not either player's, so the match stays in
step ). Teams work as for one player ( sides=4 teams=0011: the two players allies against two bots; teams=0101: each
player with a bot ). With **Computer sides: each its own player** ( bots=own ) the two bots each have their own
computer player. The battle opens with the war map's battle box, either player's Defend / Attack starting it for both;
when one team is left the match ends for both, "The skirmish is over", with who holds the sector. A random-campaign
skirmish ( kind=warmap ) is a whole network campaign from the seed, to its end. Seeds can be typed straight into the
Skirmish menu's seed box, so a battle can be set up ahead of time and kept as a saved seed ( Ctrl+L ).

### The Editor and the Save Editor

In the editor, vehicles ordered from a factory are built at once ( a count of for ever becomes 3 there ). On the
battle map in the editor, the ground under the mouse can be shaped: **Page Up** raises it, **Page Down** lowers it,
**End** flattens it, **W** turns it to water ( or land again ), **Shift+C** picks up the ground's painting under the mouse ( a road, a field ) and **C** lays it down wherever the mouse is, **I** shows or hides the computer player's build sites ( each side's, from AI.ojd, named under the mouse ), **P** lands a Martian pod there, **F** stamps a
fractal into it ( **Shift+F** cuts one down ) and **G** picks the next fractal; **Ctrl+Z** undoes the last change
and **Ctrl+R** puts the ground back as it was before the first; **U** places a unit or a finished building of either side's at the mouse,
for the side you're ordering ( a Martian unit can be the Humans' own ), kept on the war map as any unit is ( a
sector's battle map is open from the war map's View map, a sector selected and the right button ). The ground is
painted again from the map's own, so an original map keeps its look where it isn't changed, and the changes are kept
with the game's save.

In a single-player game, Escape, Editor: order both sides of a battle or campaign, H to switch side, with or without
the computer playing the other. From the main menu, Options, **Save editor** opens any save of either side in it
( multiplayer saves included while they aren't being played ), or a new save from either side's start. Never in a
network match.

- With the editor on, every side's units, constructions and resources show on the war map, any sector can be
  selected, and a line at the foot of the map says which side you're ordering.
- Right-click a sector, **Edit sector**: change who holds it, remove anything in it, or add any unit, construction
  or resource facility of either side.
- Escape, **Edit the game**: the date a day or a month on, and each side's research, item by item or all at once.
- **Colour vision** ( `[Modern] "Colour vision"`: Protanopia, Deuteranopia or Tritanopia ) corrects the whole
  picture for colour blindness, every screen and map.
- A **demo battle** plays after some minutes with nothing pressed on the menus ( `[Modern] "Demo battle after"`, in
  minutes, 3 with WoW Engine's options on, 0 never ): the computer on both sides, a large invading army against a
  fortress, its seed and the state space's numbers over it, the battle music playing ( "Demo battle music" ); any key
  or click goes back to the menu. A battle where nothing is hurt for 40 seconds moves on to the next ( "Demo battle
  quiet" ), and each one's battle map is drawn from its seed, the original's or one made ( lands= in "Demo battle
  settings" fixes it ). Every choice is a row of Display Settings' *Demo battles* menu, with *Watch one now*.
  A demo battle has keys of its own ( `"Demo battle keys"`, on ): **Space** pauses it, **Enter** takes control of it as
  it stands ( Enter again, until your first order, for the other side ), and it plays on as your own skirmish, its
  result, history and record yours; **R** plays it again from its start ( the computer plays the same from the same
  seed line ), and **F** keeps its seed line in SaveGame\Favourites.txt. Every demo's line goes in SaveGame\Demos.txt
  ( the last 50 seen ), and the **seed book** lists the favourites first, then the games played, then the demos seen,
  any of them a seed box's line to play. A record of a demo taken over replays exactly, the take where it was. The
  **Pause** key holds any battle that isn't a network match's ( yours, a replay, a demo ) and lets it go on, orders
  given meanwhile carried out when it does ( `"Pause key"`, on, Display Settings ).
  A skirmish's **replay** can be joined part way ( `"Join replays"`, on, the Demo battles menu ): **Enter** while it
  plays takes it over from that moment, its orders so far kept and yours from there, and the game goes on as your
  own, its result, history and record yours ( the record replays the whole, the replay's part then yours ). **F12** (
  `[Keys] "Battle keep favourite"` ) keeps **any battle** as a favourite: a skirmish's own seed line, or for a
  campaign's or a war map skirmish's battle, its sector, your side, who holds it and the hour as a battle skirmish's
  line, the rest from a fresh seed. The Demo battles menu's battle choices ( forces, strength, base, sector, sides,
  battle maps ) are on their own page, *The battles' choices*, so both fit 640 x 480.
- The war map's free function keys ( round 585, V034-PLAN 5.11 ): **F6** the **Holdings view**, each sector shaded by
  who holds it ( yours bright, the enemy's dark, no one's as it is ) over whichever view's counters, and **F6** again
  to turn it off; **F7** the **tally**, a panel with each side's sectors, units and buildings and what its facilities
  make an hour of each resource ( the enemy's units and buildings only in the editor ). Both are `[Keys]` actions
  ( "War map holdings view", "War map tally" ), on the Keys screen; neither goes into the save.
- **Macros** ( `[Macros]` in WoWRevived.ini, round 585 ): a function key ( `F10`, or `Shift+F12`, `Alt+F3` ) that
  presses other keys, a comma list as [Keys] names them, `wait:n` for n updates ( 30 a second ), `WheelUp` and
  `WheelDown`: `F10 = F3,wait:60,F4,wait:60,F5` shows each resource in turn. `file:<name>` plays
  `Multiverse\Macros\<name>.txt` instead ( the game's or a mod's, so a mod brings its own keys ). A macro's key is
  taken before the game's; empty, the key is the game's own. Ctrl+F keys stay the editors' switcher.
- The launcher has an **Options** page ( Escape goes back ): on Windows its first row chooses what the Start buttons
  start, WoW Engine or the original game ( WoWRevived's WoW_patched.exe, packaged with the Windows release and copied
  into the game's folder when chosen ); both read the same WoWRevived.ini.
- From the save editor, the earth editor's back button and Escape go back to the save editor ( and the other way
  round from the earth editor's E ), so the editors lead into each other and back.
- Turned on mid-game, the editor first says what it does and asks to be meant; every edit after that can be taken
  back one at a time with **Undo the last edit** in the Escape menu, for as long as the game is open.
- On the war map, the views work in the editor as in play ( F1 Unit, F2 Construction, F3-F5 Resource ), and in a
  Resource view the **mouse wheel** over a sector gives it more or less of that resource ( 5 a step, Shift 1, 0 to 999 ),
  the shading and the tips changing at once ( round 584, V034-PLAN 5.11 ). The changed deposits are kept beside the save
  ( `SaveGame\<save>.deposits`, one line a sector: its number and its six deposits ), play from it too, and **Ctrl+Z**
  takes back a turn of the wheel on one sector's resource at a time. A sector not changed keeps its land's ( OBJ.ojd ).
  Not in network matches.
- On the battle map, **Delete** takes the selected units off the field and **Insert** moves the selected vehicles to
  the mouse; both are kept in the save.
- On the battle map, **Ctrl** and the left button on a vehicle ( on its body ) picks it up, with the selection it's in
  or its group: it follows the mouse as a light green hologram ( red where the game wouldn't let it stand ) and is set
  down where the button is let go; **Ctrl+Z** puts it back.
- The same **Ctrl** drag moves a building ( press on the ground it stands on ) and any scenery: trees, houses, lamps and
  landed pods. **Ctrl+Shift** on a vehicle takes it alone: let go on open ground and it becomes a group of its own, let
  go on another group's vehicle of the same side and it joins that group ( any mix of types ). **Ctrl+Z** undoes each.
  A building's new place is kept in the save; a scenery object's shadow stays where it was until the map is made again.
- **U**'s list of Martian units starts with **A pod**: it lands where U was pressed, as **P** does.
- **E** in the battle map editor opens **Unit records** over the battle, held while it's open: the selected unit's
  type ( or, with nothing selected, a list of the types on the map ) with its health, sight, speed, build days,
  research days and most in a sector as sliders, 10% to 300% of the game's own. A change shows in the battle at once
  ( the type's units keep their health in proportion ) and lasts while that game is edited; **Put back as the
  game's** undoes the type's, turning the editor off undoes them all, and **Save as a mod** writes them to
  Mods\Unit records\units.txt, which Game Options, Mods turns on for any game. Any mod can carry a units.txt:
  `<type> <name> <value>` a line ( `1 health 135` ), the names health, sight, speed, build, research and most.
- **U**'s place menu ends with **Everything else (scenery)**: the scenery on this map, or every scenery type there is,
  a page at a time ( **More**, **Ten pages on** ). The object stands where U was pressed; **Ctrl** drags it and
  **Ctrl+Z** takes it away. Placed scenery is kept beside the save ( `<save>.sceneryNN` ) and stands there each time
  the sector's battle map is made. Resource buildings are on U's buildings pages too.
- **O** in the battle map editor shows the path nodes the route finder uses: grey on land, blue on water, red where
  the first selected vehicle can't go, bridges' yellow with their links, the selected units' routes green ( the next
  step white ). O again hides them.
- **A** in the battle map editor opens the **AI tables** over the battle: the computer player's war map tweaks ( the
  fourteen [Tweak] AI values, two pages ) and, with a unit selected, the strength the computer counts its type at, as
  sliders. They count when the war map's AI runs again and last while that game is edited; **Put all back as the
  game's** undoes them and **Save as a mod** writes Mods\AI tables\ai.txt. Any mod can carry an ai.txt:
  `tweak AI Eff Threshold = 0.6` and `weight 1 40` lines.
- **T** in the battle map editor opens the game's **Texts** over the battle: the selected unit's name and research
  texts, or every text by number ( ten a page ). Pick one and type: it shows at once and lasts while that game is
  edited ( `\n` is a new line ); **Put back as the game's** undoes it and **Save as a mod** writes
  Mods\Texts\texts.txt. Any mod can carry a texts.txt: `<id> <text>` a line ( `3 Garholm Keep` ).
- **Ctrl+F7** opens the **AI editor**: AI.ojd, the computer player's table. *How AI.ojd is read* explains its records
  and bytes and how the computer uses them; *Unit types* sets each type's class and strength; *Build sites* goes side,
  sector, site and sets where each building goes ( a new site lands where the battle is looking ). By default every
  change stays within what the original game loads ( *Check it* lists anything past it ); *Use it in this game now*,
  *Save as a mod* ( Mods\AI editor ) or *Put it in the game's folder* ( the original keeps AI.ojd.original ).
- **Ctrl+F8**, **Ctrl+F9** and **Ctrl+F10**: the TEXT, OBJ and SFX editors. Each of the game's other .ojd files
  opened record by record: what each opcode does, its fields typed in, its bytes; lists by text, unit, graphics id,
  sector, sound ... with *Go to number*. They link to each other ( a text's sound with *Play*, a unit's name and its
  AI entry ). By default every change stays within what the original loads; *Check it and save it* saves it as a
  mod or puts it in the game's folder ( the original kept as X.ojd.original ).
- A replay keeps the data it was played with ( your edits saved as mods among it ) and nothing is saved while one
  plays: the editors and the save slots refuse, so a replay can't overwrite anything.
- **Bots, each its own player**: a battle skirmish's **Computer sides** row ( More choices; bots=own in the seed line ) gives every computer side its own computer player, defending its own base and going out for the other teams' bases, so rival bots fight each other too; in a network match each bot has its own as well.
- **Network skirmishes**: Network Campaign, Start Network Game, Campaign: Skirmish hosts any skirmish from the Skirmish menu, set up ahead of time: two players on one battle map with a base each, up to four sides with the extra ones bots on both machines, teams (the two players together against two bots, or each with a bot), or a whole random campaign. Display Settings has Watch in 3D, Replay clock and Hide the HUD; Colours, More colours the third and fourth sides' colours.
- **Several bases on one map**: a battle skirmish with bases=2 to 4 (More choices, Sides) gives every side a base and an army on one battle map, spread out over the land: the "dual fortress" skirmish, up to four bases.
- **Teams and allies**: teams= in a battle skirmish puts sides together: teams=010 gives you the third side as an ally, teams=0101 is two against two.
- **Three- and four-way battles**: a battle skirmish with sides=3 or sides=4 splits the invaders into rival armies, each in its own colours and coming in its own way, fighting you and each other.
- **Watch replays in 3D, at speed, without the HUD**: [Modern] "Watch in 3D" plays the demo battles and replays in the 3D view, the camera following the fighting. Replays have the war map's clock and speed slider (digits too; a click goes back to normal), and F9 hides the HUD in any battle.
- **The right button in 3D**: the battle's right-click menu opens in the 3D view, and Build places the building where you point (or, riding, where the sight is). The mirrored building backs are gone (they doubled the Command Post).
- **Ride a unit**: in Walk about, R puts you in a tank or tripod: the arrows drive it, Space fires; Martians ride inside the unused Martian HUD from the game's files.
- **Ride cameras** ( `RideCameras.ini`, beside WoWRevived.ini, round 587; `[Modern]` "Ride cameras", 1 by default; Display Settings' row *Ride cameras* ): where the camera sits when you ride each kind of unit, a section a unit type, read again whenever the file changes, so you can edit it, save it and the camera moves while you ride: no restart, no rebuild. `[Default]` is every type's; a type's own section ( `[Scout Machine - 1st Gen 0x3E]`: the 0x number is the type, the words are for reading ) takes only the lines it names over it. **Height** ( the eye over the ground ) and **Forward** ( along the way the unit faces, + ahead ) are `auto`, `auto+6` / `auto-4` ( auto moved ) or a number of their own; **Side** ( + to its right ), **Pitch** ( degrees, + up, - down ), **Model** ( 1: the ridden unit's own model drawn round you ), **Behind** and **Above** ( third person, V: 0 by its size ). **auto** is worked out from the unit's model: the front of its topmost part ( a tripod's head, a tank's turret ) with the eye just ahead of it; a unit without a model gets the old eye ( a little over its picture's top ). The engine writes a type's section the first time it's ridden, with what auto found as a comment. While riding, **Ctrl** with **Up / Down** moves the camera forward or back, **PageUp / PageDown** up or down, **Left / Right** sideways, **Home / End** tilts it, **M** shows the model, **Backspace** puts back `[Default]`'s ( Shift: bigger steps; in third person Up / Down and PageUp / PageDown set Behind and Above ): each writes the type's section, and a line at the top shows the values for a few seconds. A mod's own RideCameras.ini ( in its folder ) is used in its place while the mod is on, read only. `"Ride cameras"` = 0 rides with round 549's eye and ignores the file.
- **The battle in 3D**: in Walk about, P lets the battle run in the 3D view with clicks to select and order, C follows the fighting, L shows what's still a picture.
- **Walk about's buildings in 3D**: buildings and houses are their own 3D models in Walk about (open at the back), the views glide into each other, and building OBJs can be exported (`wowdump --obj`) and replaced in texture packs.
- **Walk about's units in 3D**: the machines, guns and tripods are their own 3D models in Walk about, solid from every side; [Modern] "Walk about drawing" = 1 for upright pictures instead.
- **Walk about in true 3D**: with Walk about on, the battle paused is drawn as smooth 3D ground with every building, tree and machine standing as a clean picture facing you; [Modern] "Walk about drawing" = 0 for the older look.
- **The battle from above, turned**: with Walk about on, Shift+F8 looks down on the paused battle at the game's own angle; arrows pan, Ctrl+Left / Right turns it round, the wheel zooms.
- **Phase 3 done**: how the war map looks, every part an option, off by default; checked in all five languages at 640 x 480.
- **Real lakes and borders**: a real earth can have a water file beside its heights (its lakes kept as lakes) and a regions file (its sectors following real counties or countries, joined to fit the count).
- **New villages from the seed (lands=4)**: made battle maps can add villages and farms of the original's own kinds in open country, whole, wherever the seed finds room; and no square of a made map is ever left undrawn (experimental, off by default).
- **Crags on ridges**: made battle maps keep the original's highest ground, so the rock and crags its painting shows stand on ridges as in the original.
- **Towns moved by the seed (lands=3)**: made battle maps can lift each of the original's towns, villages and farms whole, houses, lamps, streets and all, and set it down somewhere new on every seed, the fields taking its old place (experimental, off by default).
- **The battle maps catalogued**: every building, street lamp, tree and bridge on the original's 30 battle maps listed with its own name and spacing (WoWEngine/docs/CATALOGUE.md), the guide for towns made from the seed.
- **Made battle maps' slopes as the original's**: made battle maps measure their hills as the original's do, so no land is walled in, the banks by the rivers stay land, and the watermills stay by their rivers.
- **Made battle maps laid out as the original's**: with lands=2, every town, street lamp, fence and bridge stands where the original put it, on its own ground, the new hills rising round it, no steeper than vehicles climb.
- **Made battle maps draped**: made battle maps (lands=1, 2) show the original's own painting draped over the new hills, the banks sloping to the water, no squares.
- **Scenery on made battle maps** (experimental): `lands=2` makes each sector's battle map from the seed and keeps the original's trees, houses, lamps and fences wherever the new ground lets them stand.
- **Martian map weather moving**: `[Modern] "Martian map weather moving"` (0 off, 1 on): with Martian map weather, its cloud drifts over the sea (wisps over the land) as the map is shown.
- **Real earths anywhere**: `realat=<lon>:<lat>` (the map's middle) and `realscale=<percent>` (100: the original's 274 pixels a degree) with `real=`; the Human map grid follows the region's own meridians.
- **Martian map weather**: `[Modern] "Martian map weather"` (0; 100 as the original's): swirling cloud over a made earth's sea and an orange haze at the map's edges, on the Martians' map with Layered war map 2.
- **Real earths**: `real=<name>` in a Multiverse seed line: `Multiverse\\Real\\<name>.asc` (an ESRI ASCII grid of real heights in metres by longitude and latitude, the player's or a mod's) made into the earth at the original war map's scale and projection, the sectors laid over it from the seed.
- **Human map grid**: `[Modern] "Human map grid"` (0; 1 a line every degree), `"Human map grid folds"` (100), `"Human map paper rows"` (0): the original Human map's latitude and longitude lines, measured from its picture (274 pixels a degree), drawn over a made earth's sea with Layered war map 2.
- **Text colours**: Colours, More colours, Text colours: every `[Colours]` text level (menus, messages, briefing, research) as a slider, each row drawn in its colour; Colours, More colours, Made earths' look: the relief settings as sliders.
- **Painted colours**: in the war map editor on a made earth (Layered war map = 2) T paints a soft circle of colour, Shift+T picks the colour (forest, meadow, sand, rock, snow, marsh, red weed, shallows, deep); kept in the seed line as `tint=x:y:radius:RRGGBB,...`.
- **Relief colours**: `[Modern] "Relief light"`, `"Relief height colours"`, `"Relief dither"`, `"Relief shallows"`, and `Multiverse\\Colours\\Humans.txt` / `Martians.txt` (the side's colours for made earths: land / sea indices, plains / hills / shallow / deep).
- **Rivers on made earths**: `[Modern] "Rivers on made earths"` (with Layered war map 2) draws rivers worked out from the earth's hills, running downhill to the sea; 3000 is a good start.
- **Made earths painted from their hills**: Colours, More colours, Made earths' look, Humans' war map / Martians' war map: Relief (round 613; `[Modern] "Layered war map, Humans"` / `"... Martians"` = 2) paints a made earth's war map from its own relief in one piece, shaded hills and shallows by the coast, in the side's own colours; `wowdump --earth-picture` writes one.
- **Made battle maps by default**: ( round 613 ) a new skirmish or Multiverse game's battle maps are made from its seed with new villages ( lands=4, the earth editor's Battle maps row ); a seed line without lands= still plays on the original's maps, so older seeds and saves are as they were. Since round 655 the default is procedural maps ( lands=5, matching the war map ): the menu's last choices left on the old default move to it once, and remixed maps chosen again stay chosen.
- **Made battle maps keep their ground kinds**: ( round 613 ) a made battle map keeps the original's roads, railway bed, fields, rock, crags and shallow water as the ground they are, not all grass and deep water, so roads are quick and can't be built on and shallows can be forded as on the original. docs/MAPGEN.md is the plan for making the whole map from the seed.
- **Campaigns are named**: ( round 615 ) Begin Campaign needs a name of at least one character, as in the original; saves made without one still load.
- **Music past the menus**: ( round 615 ) closing the war map's or battle map's menu leaves the music playing, whichever track it is; the next follows as it ends. ( round 616 ) This holds with WoW Engine's options off too; Sound Control's **Music plays on past the menus** ( `[WoW Engine] "Music plays on past the menus"`, on ) switched off brings back the original's stop.
- **The pointer stays put**: ( round 617 ) on pictures larger than 640 x 480 the mouse pointer stays where it is as the war map's or battle map's menu opens and closes ( it jumped toward the bottom right ).
- **Build once the battle is won**: ( round 618 ) after an attack wins, staying on the battle map, the construction vehicles can build there at once ( the sector stayed the beaten side's until the map was left ).
- **The original game's options**: ( round 623 ) WoWLauncher, Options, The original game's options ( there when Play with is the original game ) has every setting WoWRevived's old launcher had for the original, except the network version and the keyboard shortcuts: Resolution ( the old launcher's list that your display has, then its larger sizes through ddraw.ini ), Full screen ( cnc-ddraw's ddraw.dll, when the game's folder has it ), Difficulty ( Easy, Medium, Hard, Extreme, or Custom ), Advanced settings ( damage reduction divisor, max units and boats in a sector, the research open rates, the pod interval, the computer's hours per turn, both sides' strength, the turret build limit in OBJ.ojd, Restore ), fog of war, enemy units on the war map, music out of focus, Enhanced assets, Larger minimaps, Restore the defaults, Tools ( WoWViewer ) and the manual. Left click changes a row, the right button or the wheel steps back, Shift by ten. They write the same WoWRevived.ini keys the old launcher did ( `[Main] "Difficulty"`, `[Main] "Full Screen"`, `[Screen] "Size"`, `[BattleMap] "EnableFogOfWar"`, `[Debug] "Enemy Visible"`, `[Sound\Volume] "CD-Focus"`, `[Modern] "Enhanced assets"`, `[Tweak]` and `[Research]` values ), so WoW Engine reads the ones it shares. The files the original needs for them ( its resolution's backgrounds and war map, Enhanced assets, the larger minimaps' counters ) go into DAT as it starts and come out before WoW Engine starts; the side's strength is set at each start for the difficulty, as the old launcher did.
- **Larger Minimaps for the original game**: ( round 622 ) WoWLauncher, Options, The original game's options ( there when Play with is the original game ): Larger minimaps on doubles the battle map's mini-map in the original game, as WoWRevived's old launcher did. The larger mini-maps are made from the regular ones at twice the size and sit in MAPS\extra\larger; as the original game starts they are swapped into MAPS\MAPS.WoW ( and the 24 pixel unit counters into DAT ), and with it off the regular ones go back. WoW Engine never sees them: it reads the regular ones loose in MAPS. `[Launcher] "Larger minimaps"` = 0 ( off, the default ) or 1.
- **Sector 22's hole for the original game**: ( round 621 ) WoWRevived's fix for the hole in Sector 22 South Wales was a loose map file, which the original executable never reads. The installer, and WoWLauncher the first time it starts after an update, now put it in MAPS\MAPS.WoW itself, so both WoW Engine and the original game have it. Not a setting.
- **Sector 8's railway fork**: ( round 619 ) the faded brown block where its railways fork ( a mistake in the original map ) is put right in the map file itself: the installer repairs MAPS\MAPS.WoW, so the original game shows it right too, and WoWEngine repairs it as the map loads for a folder installed before ( WoWLauncher also repairs it the first time it starts after an update, round 620, so dropping a new release over an old install fixes the original game too; or run `wowinstall-cli --repair-maps <game folder>` ). The rails and sleepers stay as drawn; only the bare ground between them gets the line's gravel. Not a setting.
- **Level made railways**: ( round 614 ) on a made battle map the railway lies on level ground, graded gently along the line as the original maps' railway beds are, not over every bump ( Game Options, Modern Gameplay, The map's buildings, Level made railways; `[Modern] "Level made railways"`, on by default ).
- **Menus over the map**: ( round 614 ) every menu opened from the battle map's or war map's menu, Carrying and the rest, is drawn over that map; Keys is on both maps' menus, opening on that map's keys.
- **Made earths' war map fills a wide screen**: ( round 614 ) a made earth's war map picture is at least 1921 x 1081, the sea carrying on past the earth, so a 1920 x 1080 view scrolls to its edges.
- **Made earths' bases**: ( round 613 ) a made earth's sector builds its base from the sites of the original battle map it fights on, so a home on London's map has London's own base on the north bank.
- **Game state in the editor**: with `[Editor] "State browser"=1`, the war map editor's sector menu has Game state: every value of the game and the sector by section, the sector's economy as the war map works it out, and steps for any value that can be set.
- **State browser**: `WoWEngine --state <save> [filter]` lists every value in a saved game (dates, view, pods, messages, routes, owners, every object's type, place, work and each unit's health and place) with where the save keeps it; `--set path=value --out <file>` edits them into a new save.
- **Sorted Load lists**: [Modern] "Sort saves" (off by default) lists saved games newest first, or by campaign and then newest.
- **Saves scanned and fixed**: `WoWEngine --scan-saves <folder> [--fix]` lists every save by the game that loads it, its campaign, side and earth, says what's wrong, and with --fix repairs what it safely can and brings old saves up to date (the old file kept as `<save>.old`).
- **Save blocks by version**: `WoWEngine --check-save <save>` lists each block (sectors, lists, groups, messages, routes, pods) with the width its largest count needs, v1 a byte up to v4, and which are past what the original plays.
- **The original's limits**: ENGINE_LIMITS.md lists what WoW.exe holds (unit types, AI types, texts, sounds, sectors, objects, the AI's slots), each with where it was found; `wowdump --limits <game folder>` checks a mod's .ojd files against them.
- **Icon frames by use**: `wowdump --icon-frames OBJ.ojd` lists what each Build List icon frame is for (own pictures, greys, the other side's, the never-drawn leftovers, the empty ones), for packs that want to leave the unused ones out.
- **Scenery in the Build Lists** (editor): with [Editor] "Scenery in the Build Lists", a constructor's Build List in the battle map editor ends with every piece of scenery (349 types), each with its made icon; pick one and click it down on the map, its own model as the placement hologram.
- **Both sides' Build Lists**: with [Modern] "Both sides' Build Lists" your factories and constructors also list the other side's types of their kind, each in its own side's picture: 1 to look at, 2 to build (no research or prerequisite of the other side's needed). Not the computer's lists, not network matches.
- **Made icons**: `WoWEngine --make-icons` draws a Build List icon for every type the game has none for (houses, lamps, trees, rocks, the pod: 349 a side) from its own model on the side's icon frame, into Icons/Made; [Modern] "Made icons" draws them.
- **Moved homes**: a random campaign on the original map can put either side's home in any sector (Skirmish, More choices, Humans' home and Martians' home; `homes=H:M` in the seed line). The capital's HQ and the home's base are fitted to the new sector's ground, and the old home gets an ordinary command post. Only a side's own home asks for the capital's building; any other sector, on any earth, builds an ordinary Command Post or Communications Centre, even one fighting on London's or the Grampians' battle map (round 625). Taking the other side's home in battle wins the war, as London and the Grampians do in the original (round 626).
- **Map preview**: on by default ( [Modern] "Map preview" = 0 turns it off; the Original preset does too; Display Settings' *Skirmish map* row ), the Skirmish menus show the war map you're about to play beside the menu, as the earth editor shows its earth ( a double click on a war map's earth opens its drawing; 2 shows it small in the menu's margin instead ), each sector in its side's colour (the Humans green, the Martians red, no one grey) and a bar of the shares under it, worked out by the same code that makes the game.
- **The Skirmish menu's earth as a small editor** ( a war map's or a Multiverse earth's, with Map preview on ): drag
  either side's dotted home to another sector ( the Humans' home to Southampton, the Martians' to London; dropped on the
  other home, the two swap ), turn the **mouse wheel over a sector** to step who holds it by 25% ( up toward the Humans'
  green, down toward the Martians' red, 0 no one's ), or over the **bar of shares** under the earth to move every sector
  at once; over a **home** the wheel sets its own strength, 25% to 300% ( its dots thicker or thinner: a strong home's
  garrison larger, a weak one's only a base under 60% or an outpost under 35% ). With **Shift** the wheel over the bar
  sets the neutral share and over the earth the hour, with **Ctrl** over the bar the balance and over a made earth pods,
  and over the bar's two ends each side's weapons. Each sector is shaded by how firmly it's held. All of it goes into the
  seed line ( `homes=`, `leans=`, `homestrength=` ), so the
  game starts exactly as shown. A **Swap HQs** button under the bar trades the two homes, wherever the earth is shown
  ( the Skirmish menu and More choices ). The earth sits level with the middle of the menu's rows beside it. A home
  can't be dropped on a sector the sea cuts off ( a lone island like the Isle of Man, where neither side could build up )
  unless `[Modern] "Homes on islands"` is 1 ( More choices' *Homes on islands* ), and a made earth always puts both homes
  on its largest land.
  `[Modern] "Drag homes on the map"` ( 1, on; More choices' *Drag the homes on the map* ) set to 0 turns the dragging and the wheel off.
  A **double click on a sector** opens its battle map in the editor ( the earth started as a campaign for the editor,
  its save slot taken for you: the one this seed has, else the first empty ); **Leave area** comes back to the menu. A
  double click on the sea opens the drawing.
- **Carrying** ( Modern Gameplay, *Carrying* ): Martian **Flying Machines** and Human **Ironclads** can carry land units
  over the sea. Select the carriers and the land units together and Move: if the carriers have room for all of them,
  they go the carriers' way. A Flying Machine carries 1 battle unit ( a group of 3 machines takes a Martian group of
  3 ), an Ironclad 2 ( a group of 5 lorries needs 3 ). Only land units ride: never a boat, a flier or another carrier.
  The Humans' **Observation Balloons** can carry too ( `"Balloons carry"`, 0, `"Balloon load"`, 1; set down over land ), and a mod adds its own carriers of any kind with `[Modern] "Carriers"`: `type:load:where` entries ( where land, shore or any ), e.g. `28:2:any` for a Construction Vehicle carrying 2 over land; an entry for 77, 19 or 25 replaces the menu's, load 0 takes it out. `[Modern] "Flying machines carry"` and `"Boats carry"` ( 0 ), `"Flying machine load"` ( 1 ) and `"Boat load"` ( 2 ), each 1-5. Not in network matches yet. With `[Modern] "Carrying research"` ( 0; the Carrying menu's **Carriers need research** ) carrying is learnt: the Humans research **Landers I-III** ( a page beside the Ironclad's ), the Martians **Handling I-III** ( beside the Flying Machine's ); a side carries only from grade I, each Lander grade past the first adds one to an Ironclad's load ( up to 5 ), and a hit Flying Machine with riders drops its last one 30% of the time at grade I, 15% at II, 5% at III ( it lives, hurt, over land; over water it's lost ). The grades take `[Tweak] "Carrying research hours"` ( 48 ), twice that and three times; the computer player isn't held to them.
  **In battle**, units that came into an attack on carriers start it **aboard**, off the map: the last one taken on is
  shown with its carrier as its own model, slung low under a Flying Machine or Balloon or standing on an Ironclad's
  deck, with how many ride it ( `[Modern] "Riders drawn"`, 1; 0 shows the counter's icon over the carrier, as before;
  the Carrying menu's **Carried units in battle** row: off, aboard with the icon, aboard with the model ), and their group icons stay. Right-click the carrier and choose
  **Unload** ( or press **U** ) to set them down beside it, offered only where it can: a Flying Machine over land, an
  Ironclad within reach of the shore. A carrier destroyed takes its riders with it; one that leaves the map takes them
  along. A loaded carrier holds its fire. `[Modern] "Carried in battle"` and `"Loaded carriers hold fire"` ( both 1,
  the Carrying menu ). **Skirmish battles** carry too: Battle Skirmish, More choices, **Attackers carried** ( off, by Flying Machine, by Ironclad or both, at the Carrying menu's loads ), kept in the seed line as `carry=F:B` so its record replays the same; there a loaded carrier always holds its fire. The draws leave boats out, so an Ironclad comes into a skirmish battle when the line names it ( `attackunits=19:2` ) with a boat load ( `carry=0:3` ) on a sector that isn't landlocked: the Humans can carry there too. Two lines to try carrying with each side come with the game, `Multiverse\Seeds\Carrying - Humans.txt` and `Carrying - Martians.txt`, listed in the **seed book** ( Skirmish, More choices, Seeds ). ( The menus' descriptions now sit on the same glass backing as their
  options, as wide as them. )
- **Opening battle**: a game can open on a battle map rather than the war map, and go on to the war map when the battle's
  over. A random campaign's More choices, *Opening battle*: your home attacked, or the front ( one of the enemy's sectors
  beside yours, for you to take ); `opening=home`, `opening=front` or a sector's number in the seed line. A custom
  campaign's file takes `opening battle = <sector>`: that sector's battle, with what its start file has there, so a
  battle map made by hand in the editor is the campaign's first level.
- **Neutral sectors**: a random campaign can start with sectors no one holds, from none to every sector but the two homes. More choices on the Skirmish menu, *Neutral sectors*, or `neutral=` (0-100) in the seed line.
- **A random campaign's own pods** ( round 588 ): More choices on the Skirmish menu, *Pods* and *A pod every (hours)*, or `pods=` ( 0-999 in all ) and `podhours=` ( 1-720 ) in the seed line: the Martians' pods in that game, kept beside its save ( `<save>.pods` ) so it plays the same when loaded, over the settings ( Modern Gameplay's pods rows, a mod's or a campaign's ). Absent, as the settings. On a made earth, `pods=` above 0 turns its pods on.
- **Seed chains**: skirmish seeds played one after another. Ctrl+L on the Skirmish menu, then Seed chains; each result offers Next in the chain, and Add to my chain keeps a game you liked in `SaveGame\Chains\My chain.txt`. Any text file of seed lines there (or in a mod's `Multiverse\Chains`) is a chain.
- **Saved seeds**: Ctrl+L in any seed box (the Skirmish menu, the earth editor, the campaign maker) lists every seed the game has kept (past skirmishes, Multiverse saves, seed files, mods' seeds); pick one to load it.
- **Editors filling the window**: with `[Editor]` "Full window" set to 1 in WoWRevived.ini, the earth editor, the save editor, the AI and OJD editors and the record editors use the whole window: the earth editor's earth grows into the room beside its menu and the lists show more rows a page.
- **A movable HUD**: a mod's `layout.txt`, or your own `[Layout]` section in WoWRevived.ini, moves the war map's panel, calendar, messages and status strip and the battle's minimap and group icons (pieces stay on the screen).
- **Menus file** (`WoWEngine.ini`, beside WoWRevived.ini; `[Modern]` "Menus file", the Mods menu's row *Menus file*, each click the next: Off, Read and written (the default), Read only): every menu's rows laid out in a file of their own. The engine writes a menu's section the first time it's shown (`[Main Menu 0x90]`, then a line a row: `t1036 = Start New Campaign`, the key a TEXT.ojd string's id or the row's command, the same in every language). Comment a line out (`;`) and the row is hidden; move lines and the rows move; give a row a caption in quotes (`t1025 = "Settings"`) and that's its text (a row showing a value keeps it); `add = Caption | action` puts in a row of your own: `open 0x9020` (any menu or command), `skirmish kind=battle seed=7` (a skirmish from its settings line, started at once), `toggle Modern/Walk about` (a setting switched, the row showing on or off), `set Modern/Difficulty 1`. Rows the file doesn't name stay where the engine put them; delete a section to have it written again. A menu taller than the room the screen gives the menus (the lists' room: Longer menu pages, `[Menu pages]` "Room" or "Menus file room") goes on pages, whether the file lays it out or not (round 592: any menu, so every menu fits 640x480 in each language), a Next Page row cycling them with the heading and the way back on every page ( round 600: right under the last row, on a slider's backing as wide as the way back, and a menu opens on its first page each time it's entered ). Round 602: only where the screen needs it: the room is what the screen gives the menus at its size and **Menu scale** ( 1080 rows at 1920 x 1080 with the menus at 100%, so Game Options, Modern Gameplay and the rest are one page; 480 at 225% or at 640 x 480 ), whether or not Longer menu pages is on, by `[Menu pages] "Only when needed"` ( 1; Display Settings' row *Menus paged only when needed*; 0 pages every menu as at 640 x 480 ); `[Modern]` "Menus file pages" = 0 lets it run on instead. A mod's own WoWEngine.ini (in its folder) lays out that mod's menus, read only. Examples in the Menus folder (Original-only, Quick-play, Renamed-options, Pages; Menus\README.txt). WoWLauncher's menus will have a WoWLauncher.ini the same way.
- **Menus fit the screen** (round 592): a row whose words are wider than the menu widens the whole menu (as far as the screen less 8 pixels a side); in a menu with a text block or in columns, a row still too wide is shortened with "..." and its whole caption is its tool tip. War map messages longer than the room go on as many lines as they take. For testers: `WOWENGINE_MENU_CHECK=1` in the environment logs any row wider than its row or text off the screen ("Menu check:"), and `WoWEngine/tools/menu-check.sh <game folder> <build folder>` opens every menu in the five languages at 640x480 on a copy of the install and lists what doesn't fit.
- **Menu editor** ( **Ctrl+F11** on any menu, round 586; `[Editor]` "Menu editor", 1 by default; also the Editors list's row *Ctrl+F11 Menu editor* ): the menu edited where it is shown, the Menus file's section for it written at each change and the menu laid out again from it at once. A band at the top ( at the foot when the row picked is under it ) names the menu and the row. **Click** a row to pick it ( Up / Down the one before or after ); **drag** it onto another row, or **Shift+Up / Down**, to move it; **Delete** hides it ( the menu's way back stays ); **Insert** shows every hidden row again; **F2** gives it a caption of its own ( type it, Enter keeps it, Escape doesn't; an empty one or the engine's own takes the caption off ); **R** puts the engine's menu back ( its section taken out and written again as the engine has it ); PageUp / PageDown turn a paged menu's pages; **Escape** or Ctrl+F11 ends. It needs `[Modern]` "Menus file" at 1 ( read and written ) and the game folder's own WoWEngine.ini ( a mod's is read only ): otherwise a line at the top says why.
- **Menu layout**: a Modern Options slider (`[Modern]` "Menu layout") mirrors and / or flips every menu's rows (the heading at the foot when flipped, Up and Down following).
- **Editors mirrored and flipped**: the drawing's `[Editor]` Mirror layout and Flip layout now also lay out the earth editor and Reshape by points.
- **HUD layout**: a Modern Options slider (`[Modern]` "HUD layout") mirrors and / or flips where the war map's panel and calendar and the battle's minimap and group icons sit; the pictures and text stay as they are.
- **The game's unused pictures in the themed editors**: with [Editor] Theme=1 the Editors list sits on the game's sepia title picture of the tripod (never shown by the original), with the Rage logo in its corner.
- **A tool menu in the game's own icons**: Shift + right click in the war map drawing or Reshape by points (or the Menu key) opens the battle map's popup plates (Cancel, Undo, Add sector, Remove, Whole map, View, Reshape, Editors, Make, Back).
- **The side's look everywhere the earth is drawn**: `[Editor] "Theme"` (T in the drawing or Reshape by points) also frames the earth editor's preview and Reshape by points in brass or red over the side's backdrop.
- **Placement hologram** (`[Modern] "Placement hologram"`, off by default): a building chosen from the Build List shows under the mouse as its own see-through model, green where it can go, red where not, inside the original's outline.
- **T in the drawing** switches it to your side's own look ( the side's backdrop, brass or red buttons ) and back.
- **V shows the war map's own look**: in the earth editor and the drawing, V goes flat, relief, then the earth as the
  war map paints it. **Ctrl+Tab** goes to the next editor, **Ctrl+Shift+Tab** the one before.
- **E edits a sector** in the war map editor ( the selected one ), beside holding the right button on it. Walking about
  in the battle map editor ( F8 ) keeps W and Page Up / Down for walking.
- **Exports for the original warn first**: saving a copy for the original, packing an earth's battle maps for it, or
  putting an edited .ojd in the game's folder says first, in one line, what it will change by itself ( sectors left
  out, groups split, a file replaced ); choose it again to go ahead. Nothing to change: it goes straight ahead.
- **More than 30 sectors**: a made earth can have up to 50. Drawing past 30 warns once ( the original's most ), then
  goes on; the earth editor's Add the same. Such an earth plays, saves and loads in WoW Engine only.
- **Ctrl+F1** to **Ctrl+F10** work in the battle map editor too: it's left as Return to Warmap leaves it ( its edits
  kept ), then the editor asked for opens; **Ctrl+F3** goes back to the war map editor.
- **Roads, railways and bridges** in the battle map editor: **L** lays a road, **K** a railway, point by point where
  it's pressed; press again on the last point to end the line. The line is kept as its points ( vectors, not paint ),
  so it can be undone a point at a time ( Ctrl+Z ), is saved with the sector, and goes into the battle skirmish's seed
  line as `roads=` ( each line `kind:curves:width:the stretch picked up:x:y:x:y...` ), so a shared seed draws the same
  roads. Each line is cut from the map's own: **Shift+L** ( or Shift+K ) at both ends of a straight stretch of the
  map's road ( or track ) picks it up, and the brush lays that stretch along the line, turned to it. Lines curve
  smoothly from each piece's direction to the next point, or run straight point to point: **Ctrl+L** / **Ctrl+K**
  switches ( `[Editor] "Road brush curves"`, 1 by default ). `[Editor] "Road brush width"` ( 16 ) and `"Railway brush
  width"` ( 14 ) set how wide they're laid, 4 to 64. **J** lays a bridge: J at one end, J at the other, across water;
  **Shift+J** picks the kind ( Country, City, Railway ). The settings are on the Editors list, *Battle map
  editor's road and railway brushes*, and the keys can be changed under Keys.
- A group placed with **U** or dragged stands in a triangle ( a grid for more than ten ), so the three tripods a
  builder makes no longer stand on one spot.
- `[Editor] "Place by hologram"=1`: what **U** places waits under the mouse as that hologram, showing each unit where it
  will stand, until a click sets it down ( Escape sets it down where U was pressed ).
- `[Editor] "Build lists in the editor"=1`: in the battle map editor a construction vehicle's or a factory's own
  **Build List** ( select it, hold the right button, Build ) offers every type it makes, with research and the
  sector's limits set aside, and what it makes is finished at once: a vehicle stands beside its factory, a building
  is placed as usual and stands complete. After its own types come the other side's of its kind ( a factory's the
  other side's factories', a construction vehicle's the other side's builders' ), in grey icons, or coloured with
  `[Editor] "Other side's icons"=1` ( the Martian file's leftover Human pictures kept grey; 2 shows them too ). A
  Martian builder's list ends with the pod: picked, one lands below the builder. An editor's pod scorches the ground
  as the game's does but harms nothing. U's place menu stays as it is.
- `[Modern] "Build List tips"`: the tooltip over a Build List item, on the war map or the battle map, gives the
  type's description too ( 1, the default: name and description; 2: the description alone; 0: the name only, as the original ).
- On the battle map, **B** opens the selected builder's own Build List ( as the right-button menu's Build does; B again
  shuts it ), and **M** makes the minimap large, nearly the whole screen with its shape kept ( M again puts it back;
  clicking it still moves the view ). In the battle map editor **N** opens U's place menu.
- In a Multiverse game opened in the editor, a sector's **Edit sector** menu can make it the Humans' or the Martians'
  home: the side's base moves there and the earth is made again with it ( Ctrl+Z puts it back ).
- In the war map and save editors **B** opens a menu of every building of the side you're viewing; pick one and carry
  it over the map ( green over a sector with a free place for it, red where there's none ), click to place it there,
  on the place the computer would build it ( Shift keeps it in hand; right button or Escape puts it down; Ctrl+Z
  takes it out ).
- In the battle map editor **Space** pauses the battle while you edit the map ( "Paused" at the top ); orders given
  while it's paused wait ( the top line counts them ) and are carried out the moment Space runs it on again.
- The **right button** while dragging with Ctrl puts everything back where it was, and on a hologram from U takes it
  away, so a drag or a placing can be called off instead of dropped.
- In the war map and save editors, a counter on its way between sectors can be handled directly: **double click** it
  and it arrives at once, a quick **right click** calls it back to the last sector it reached, and the **wheel** over
  it moves it along its route ( forward or back ), so a save can be left with units part way.
- In the war map and save editors, **Ctrl + the left button** on a unit's counter picks it up ( with the other selected
  counters if it's one of them ) and carries it as a see-through copy, **green** over a sector it can go to and **red**
  where it can't ( the sea, a sector with no room for it, or a boat inland ). Let go and it's there at once, written to
  the save as any edit; **Ctrl+Z** puts it back ( the same as the menu's Undo ), and the right button or Escape calls
  the drag off.
- **Battles one after another** ( for custom campaigns ): each sector the editor leaves with both sides standing in it
  joins the end of a list of battles, and when the game is played they're fought in that order, one after the other,
  rather than by sector number. The editor's sector menu shows a contested sector's place ( **Battle: 2 of 3 when
  played** ), and a click moves it one sooner ( the first goes to the end ). The list is kept in the save, so Save as a
  campaign takes it with it. Modern Gameplay, **Battles in the editor's order** ( `[Modern] "Battle order"`, on; off,
  by sector number as the original ).
- `[Modern] "Longer menu pages"=1`: on a screen taller than the menus need, the lists in them ( saves, campaigns, mods,
  keys, the editors' lists ) show more rows a page, so there are fewer pages to go through; it works with "Menu scale"
  too. At 640 x 480 every page is as it was.
- `[Menu pages]` limits them: **Room** the tallest a menu grows ( in its own pixels; 600 keeps the keys screen's menu
  under its lamp at 1280 x 1024 ), **Rows** the most rows a page any list shows, and **Saves rows**, **Campaigns rows**,
  **Mods rows**, **Keys rows**, **Save editor rows**, **Units rows**, **Research rows**, **Seed keys rows** one list's.
- A mod can give its own in its mod.txt (`menu room = 560`, `menu rows`, `keys rows` and the rest, lower case), for
  its own backdrop; the player's `[Menu pages]` values win over a mod's.
- Each list can have its own room too (**Keys room**, **Saves room** and the rest; a mod's `keys room`), for a screen
  whose backdrop differs; it comes before Room.
  A cap only ever shortens a page: one that doesn't fit the screen is ignored, and the page shows what fits.
- On the earth drawing screen, **Ctrl+wheel** over a sector grows it ( up ) or shrinks it ( down ), its neighbours
  giving way, whatever the Wheel button is set to.
- On the war map, select a counter and press **+** for one more unit in its group or **-** for one fewer ( 1 to 256, the
  save's own limit; the line at the top says when it's past what the original game copes with ).
- **Make a campaign** ( first in the save editor ): start from either side's start or from a random map made from a
  seed, edit it, then Escape, **Save as a campaign**: a name and an author, and the campaign is written to the
  Campaigns folder, ready under Custom Campaigns.

Every edit goes through the save's own format, so an edited save is a save like any other.

### Colours

Game Options, Colours: each side's battle colours ( the Humans, the Martians, a civil war's rivals ) turned round the
colour wheel a degree at a time, with the colours shown as they'll look; Random colours, Every side alike and a
Preset row ( the original colours, Dusk, Desert, Arctic, Royal, Forest and Ember ) a button away, and **See them in a
battle** opening a short battle to try them on ( a battle's Escape menu has Colours too ). **See them on their models**
shows each side's command building and construction machine in the colours as you change them, and its **Dump the
game for reskinning** writes the whole game's content ( pictures, model textures, sounds, maps ) to a "Reskin dump"
folder, each part laid out as the engine reads it back, with a README-RESKIN.txt saying which readme covers what. Round 600: a page
says how far it has got while it writes ( it takes a minute or two; **Cancel** stops it, keeping the parts done ), and the content comes out readable as well:
every vehicle and building as an OBJ model with its texture ( MODELS ), the sprites as PNGs ( dat ), each battle map's
land as a height picture and a ground picture ( MAPS ), each palette as a PNG swatch ( PALETTES ) and the game's
tables ( TEXT, AI, OBJ, SFX ) as text ( TABLES ); the original files themselves are kept apart in "original files".
In Game Options, Colours, **Your icon** picks a player icon from the Icons folder ( WoW Engine's, WoWViewer's red one, or any .ico put there or in a mod; a mod's icon replaces the game folder's of the same name ), shown at the row's end; clan tags drawn over these, shown to the other players in a match, are to come.
A battle under way changes at once. In a game it sets that game's colours, kept beside its saves; from the main menu,
your own for the civil wars, skirmishes and network matches, and for the Human and Martian campaigns only when
**Campaigns: these colours too** is set (off by default, so a campaign stays in the original colours unless you choose
otherwise); a custom campaign can name its own; in a network match each player sees their own choice. Only the look:
the rules stay the same.

### Mods

A Mods folder in the main folder: each mod a folder laid out as the reskin dump ( pictures, model textures and new
shapes, sounds, voices, music, movies, the battlefields' land ), with an optional mod.txt naming it. Game Options, Mods
turns each on or off for the next start; mods on are used before the game's own files, the first listed winning where
two change the same file, with no need for Enhanced assets. Sounds and music can be WAV, OGG, MP3 or FLAC, movies MP4
or SMK. `WoWEngine --mod "<folder>"` ( any number of times ) starts with just those mods, for a shortcut of its own.
( README-MODS.txt )

### Presets

Game Options, Presets ( from the main menu ): **As the original game** sets every gameplay setting as the original
had it ( every modern option off, the multiplayer clock and the colours the original's, no mods ), **WoW Engine's
defaults** puts them back, and **Every modern option on** turns them all on. The screen, the language, the keys and
the sound stay as they are. Each preset goes by the kind of setting, so options added later find their place.

**Preset files** ( round 589 ): every `.txt` in the main folder's **Presets** ( and a mod's own Presets folder ) is a
row of its own on the same menu, read each time the menu is shown, so a preset is changed or added without a rebuild.
**Modern game** ( `Presets\Modern.txt`, shipped ) is the modern game in one choice: from WoW Engine's defaults it turns
on carrying and its research ( the Landers, Handling ), bridges that stay broken and can be fought over, upgraded
buildings in battle, the map's own scenery kept fallen, rebuilt and buildable, the placement hologram, grouped icons,
building from the war map, pods asked for by research, the status strip, 12 o'clock times, research in pages, the
newest saves first and more save slots. It leaves the player's own choices alone ( Unlimited building, Undo in play,
Enemy bases outlast their HQ, Side swap, Skip briefings, Walk about, the difficulty ). Each is still a setting of its
own, to turn back afterwards. A file's `[Preset]` section has its `Name` ( `Name.fr`, `.de`, `.it`, `.es` for the
other languages ), its tool tip `About` and its `Base` ( `defaults`, `original` or `none` ); every other section's lines
are set as written. `Presets\README.txt` explains the form.

### Multiverse ( experimental )

Skirmish's third kind: a whole new earth made from the seed, 2 to 50 sectors of it ( past 30 only in WoW Engine ), its land, coasts, borders, names
and the two homes, and a random campaign played on it. Its battles are fought on the original game's battle maps
for now, each sector borrowing one. Its saves go in a GameSave folder beside SaveGame, since only WoW Engine loads
them; each folder has a README.txt saying what it holds. Its earth editor draws the earth beside its settings ( seed,
sectors, size, land, islands, roughness ) and makes it again as you change them, the mouse wheel running through seeds;
an earth can be played, its seed dumped to a text file, or the whole earth dumped as a mod. Click a sector on the
earth and then a new place for its middle, and the borders form round it again ( Backspace undoes ); E opens the save
editor, which opens Multiverse saves and has the earth editor too. Experimentally, each
sector's battle map can be made too: new hills and water painted with an original map's ground, with its own
mini-map, a coastal sector's always with open sea its Ironclads fit in. While a made earth is played, Campaign Options and Battle Options say so in red under their headings ("Custom:", with its sectors, players and computer sides; the original's "Original:"), and its saves are marked Custom; everything is made again the same from the seed kept beside the save. Every text box takes Ctrl+C and
Ctrl+V, so seeds can be copied and pasted. Pack for the original game makes the earth's 30 battle maps, with
their mini-maps, into a MAPS.WoW the original game reads, and each sector's scenery kept off the new water, in
Multiverse\For the original game ( keep a copy of the game's MAPS and DAT folders before copying them over ); only the
battle maps go, as the original's war map is part of WoW.exe. Anything past the original's limits is noted in red. Fractals: the 197 charted fractals of Sieve's fractal dimension ship as templates in the
Fractals folder ( a mod can add its own ). The earth editor lays one over the earth, raising the land, cutting the sea
or bending the borders, the mouse wheel running through them; in the battle map editor F stamps the chosen one into
the ground under the mouse ( Shift+F cuts it down ) and G picks the next. The war map editor ( the earth editor's War map editor row, or a double click on its
earth ) is a plain drawing program over the whole window: the sector map in flat colours, each sector its own and the sea blue, every border and coast a thick dark line, each sector's number at its middle. Pick a colour from the column on the left ( the sea, or sectors 1 to 50; **New sector** or N picks the first number not used ), paint with the left button ( **Brush -** and **Brush +**, or [ and ], set its size ), or **Fill** a region with one click; a right click takes the colour under the mouse, dragging with the right button moves the view and the mouse wheel zooms about the mouse ( **Whole map** fits it again ); Ctrl+Z and Ctrl+Y undo and redo. Nothing changes until **Make this earth** ( or Enter ): the drawing is saved as a picture in Multiverse\Drawn ( any paint program can open it ) and the earth is made from it, its sectors exactly as drawn ( the seed line's drawn= ); a piece of a sector cut off from it and touching another sector joins that one, and you're told how many. **Seed's earth** goes back to the earth the seed makes; Dump as a mod takes the drawing with it. **New seed** puts a fresh seed's earth in the drawing ( Ctrl+Z goes back to the one before ), and **Human home** and **Martian home** put each side's home on the sector you click, a flag on it, undone like any stroke ( the seed line's homes= ). The drawing opens with **Add sector**: a click on land drops in a new sector the size of the others and, for about a second, the sectors wobble like jelly to make room, each keeping its area and staying one piece ( **Keep shape**, 0 to 100%, holds them to where they were; Ctrl+Z takes the new sector out ). **Place sector** plugs one in and pushes what was there into a ring round it, and the **Border brush**, dragged from inside a sector, pulls its border along with a ragged edge. Brush and Fill paint a new sector each stroke until you pick a colour. Drawing past 30 sectors says once that the original game stops at 30; 50 is the most, and the tools say so. **More tools** ( or Tab ) shows the sector tools: **Split** cuts a sector in two, **Break up** ( **Break up: 2** ) breaks one into 2 to 4 parts inside its own borders ( click the button again, or roll the wheel, for how many ), **Merge** joins one to the sector you let go over, **Take out** removes one while the others fill its place, **Even out** makes every sector the same size, **Shake** redraws the borders keeping the sizes, **Lock** keeps a sector as it is, and **Renumber** numbers them again from the top left; **Move** drags a sector's whole outline somewhere else on the land, the sectors round it filling where it was. **Wheel** makes the mouse wheel zoom, add sectors ( up adds, down takes out ) or grow them, with **Random** and **At** ( the mouse or the selected sector ) saying where. **Smooth**, **Roughen** and **Coast** ( sea with a ragged edge ) are dragged like the brush, and **Mirror** copies the left half onto the right ( Shift: the top onto the bottom ) for fair skirmish earths, the homes mirrored too. The brush's size is a slider ( **Brush 63** ), in the map's pixels or the screen's ( **Size** ), Shift+click draws a straight line, and **View** ( or V ) shades the drawing by the earth's relief. Ctrl+F4 from the drawing opens a sector's battle map in its editor. The drawing's View is kept, and the earth editor's preview shows the earth the same way (V switches it; `[Editor]` "Earth view", "Preview view"); `[Editor]` "Zoom into the drawing"=300 grows the drawing out of the preview. In WoWRevived.ini, `[Editor]` "Mirror layout" and "Flip layout" ( 1 on ) put the drawing's colours on the right and its buttons at the bottom. **Scripts** runs a drawing script from Multiverse\Scripts: a text file, one tool a line ( `add 40% 30%`, `repeat 3 add random`, `split random`, `renumber` ), undone in one step; four come with the game, and `WoWEngine --draw-script <script> <out.png>` runs one from the command line ( docs/MULTIVERSE.md lists the words ). **Editors**, or Ctrl+F1 to Ctrl+F10 from any editor, goes straight to another: the earth editor, this drawing, the war map editor in the game ( the earth started as a new campaign, opened in the editor ), the selected sector's battle map, the save editor, Make a campaign, the AI editor and the TEXT, OBJ and SFX editors; a game being edited stays open behind them. **Reshape by points** opens the older editor, which moves the points the seed's sectors grow from: drag a sector to move it, A adds one, Delete cuts one, + and - size it,
[ and ] change its shape, the mouse wheel over a sector grows or shrinks it ( Shift: its whole side ), a border line dragged moves it, M merges a sector into its neighbour, its neighbours follow a dragged sector like
jelly ( J turns that off ), a sector dragged out to sea becomes an island of its own, L sets how much the land's height
pulls ( R, N and Backspace work on the earth editor's own screen too ), E over a border makes it rougher and Shift+E smoother ( the seed line's edges=, straight to jagged ), F bends it along the earth's fractal ( Shift+F straightens it again ), W paints sea where the mouse is and Shift+W land ( the seed line's paint= ), R resets the hand edits, N gives a new seed, H shows the other side's look, Backspace steps
back through every change and Escape goes back with everything kept. A made earth's war map is painted in
layers by height, from blocks of the side's own map, or from its relief in one piece ( Colours, More colours, Made earths' look: Humans' war map and Martians' war map, Blocks, Layers or Relief; `[Modern] "Layered war map, Humans"` and `"Layered war map, Martians"`; Relief for both by default since round 613 ), and the
Skirmish menu marks a made earth "Custom:" in red. A war map skirmish on the original's earth has its Earth row too, showing the British Isles' 30 sectors each in its own colour, and a made earth is a step of its Sectors row away. There, **Translate to the new format** makes the British Isles again as a made earth ( its land and a sector at the middle of each of its 30, the seed line's shape=original ): a place to start a map from, to edit as freely as any other. **Battle map sizes** ( as dealt, or by sector size: the seed line's mapscale=1 ) gives each sector of a made earth the original battle map nearest its size on the war map, the large sectors the large maps; as dealt, the default, keeps every seed's earth as it was, and the note under the preview says how many sectors have a map more than twice or under half their share ( `wowdump --earth` lists them ). With made battle maps, **Made battle maps' size** ( 100% to 200%, the seed line's mapgrow= ) makes each one larger than the original map it borrows: its hills, water and ground spread over the larger map, its trees and buildings moved out with it, both sides' forces, bases and entry points placed to match, and the war map's record of the battle ( survivors, broken bridges ) as before; with Battle map sizes by sector size a map grows only to its sector's share. A larger map is painted with blocks of the original's ground rather than its whole picture, and its towns stay where the original has them. Raise its Sectors past 30 and the original's sectors are broken into smaller ones inside their own borders, the largest first, so the British Isles keep their shape: the original's 30 keep their numbers, names, homes ( London and the Martian landing ), pods and battle maps, and each new part borrows its sector's battle map. The earth editor's Files menu has **This seed, explained**: the earth's seed line taken apart key by key, each with what it is and its range in the game's language, a value in red where it isn't the original game's. Together these are a level editor for WoW Engine: free by default, with the
original game's limits as a toggle for war maps, battle maps and saves that the original executable can play ( its
30 sectors, its map sizes and formats ); the battle maps already go across through Pack for the original game, and
a new war map will need the executable's sector tables patched, which is planned.
( README-SKIRMISH.txt, WoWEngine/docs/MULTIVERSE.md, WoWEngine/docs/FRACTALS.md, ENGINE_LIMITS.md )

### Leaving a Sector

On the battle map, when no battle is on, **Leave area** ( in the Escape menu; **Return to Warmap** in the right-click menu ) goes back to
the war map, for both players in a network match.

### Walk About

With "Walk about" = 1 under [Modern] in WoWRevived.ini, F8 on the battle map pauses the battle and walks
the battlefield in first person, the buildings and machines drawn as 3D models ( `"Walk about drawing"` 3, the default; 1 or 0 stand them as upright pictures or flat cut-outs of the game's own ).
Shift+F8 ( or V while walking ) looks down on it from above instead: arrows pan, Ctrl+Left / Right or Q / E turn it
round, Ctrl+Up / Down tilt, + / - or the wheel zoom, Home goes back to the game's own way.
( README-WALKABOUT.txt )

### Saves and the Original Game

WoWEngine's saves stay in the original game's format wherever the original can hold what they record ( a civil war is
the one exception ), so saves move between the original, WoWRevived and WoWEngine. `WoWEngine --check-save <save>` says
which games load a save, and `--convert-save` makes one loadable by the original where it can, splitting any group of more than five units into groups of five for it ( `--group-most`; the forces are kept ). ( WoWEngine/docs/SAVES.md )

### Menus

Every new menu fits at 640x480 and is in all five of the game's languages; the menus' rows have the square backing,
the last row the rounded one, as the original's do, and descriptions sit on a darkened panel, on the same square
backing and width as the rows ( its edges joining theirs ), so they read over the war map and battles. A record the game can't play says why on screen.

### Questions

README-FAQ.txt answers the usual ones: the music, saves, seeds, replays, the editor, units to a group, colours.

### Bug Reports

WoWEngine writes a log, WoWEngine.log, next to WoWEngine.exe, with a CRASH line if the game crashes and a STALL line if it stops responding. The log from the previous run is kept as WoWEngine.previous.log, so please include both when reporting a problem on the Discord or in an Issue.

What the log says ( round 590 ): the build and the platform, which folders were used ( the game's, the programs', how many preset files and mods, how many on ), every setting not at its default, the mods and texture pack loaded, and then each setting you change while playing ( `Setting: [Modern] Bridge control = 1 (was 0)` ); the [Multiplayer] names and relay addresses are never written to it.

**Tidying** ( round 590 ): Game Options, Presets, **Clean up the kept copies** ( a second click to do it ) and the launcher's Options, **Tidy or shrink the install**, Tidy ( round 597: the same row also makes the install smaller, see Installing ) do the same: the log and skirmish record before last, and half-written `.part` / `.tmp` files a stop left, are taken away from the game's folder, the programs', SaveGame, GameSave, Mods and each mod's folder. A paused HD movie download, the `.old` copies kept before a save was fixed, and the original game's own files the launcher keeps aside ( `.previous`, such as its smackw32.dll ) are left, each said in the log; DAT is never looked in.

### Still To Do

- WoWEngine's own computer player made stronger, toward Easy, Medium and Hard.
- The rest of the network game ( three or four human players ); a civil war's save made a campaign.
- London's lorries: they start south of Big Ben in WoWEngine, north-east of it in the original.
- Testing everything in play. ( What remains: WoWEngine/docs/REMAINING.md )

## Credit

Thanks to angrylion for the original executable patch and winmm.dll shim which I used as a reference for my own fixes : https://www.old-games.ru/forum/threads/patchi-vozvraschajuschie-cd-audio-the-patchs-to-restore-cdda-playback.51778/#post-877625

English manual sourced from : https://oldgamesdownload.com/wp-content/uploads/Jeff_Waynes_The_War_of_the_Worlds_Manual_Win_EN_OldGamesDownload.com_.pdf

Thanks to Dan Redfield for the Credits patch to the TEXT.ojd file which I then used as reference to patch the other languages versions of that file.

Thanks to the uploader of the regional releases which were useful for constructing the language patches.

Italian : https://archive.org/details/cd-wow-98-it

Spanish : https://archive.org/details/cd-wow-98-es

German : https://archive.org/details/cd-wow-98-de

French : https://archive.org/details/cd-wow-98-fr

My language patches do not require the specific regional release and instead ship with the relevant files required to convert any language installation to any other language.

Thanks to RetroKet for setting up and managing the Discord server as well as encouragement and helping identify some bytes in the .WoW archive format.

Thanks to yereverluvinunclebert for creating the front of the filing cabinet drawer, which will be used in a future version for the expanded backgrounds : https://www.deviantart.com/yereverluvinuncleber/gallery

As well as providing 13 custom campaigns from their 2000's WotW Companion Application for me to convert and ship with WoWEngine.

Thanks to Z-Fighter for help testing the project and providing a never-ending supply of screenshots for reference which have saved me a lot of time not needing to fire the game up to see how something should look, as well as for finding a crash in the original game that would occur when using infiltration if lights are disabled in the options.

As well as providing a custom campaign and numerous ideas for improving the new version of the game engine.

Thanks to "that dutch guy" for help testing and for reminding me to add a skirmish mode to the multiplayer.

Thanks to Sulus for posting a video of the violent geometry tearing on the airship model when it turns around.

Thanks to FunkyFr3sh for cnc-ddraw, which provides the DirectDraw translation layer for modern systems. See ddraw-license.txt for the full MIT license.

Thanks to Izzat for reminding me that "CD Music Volume" should be its own slider in the sound options menu.

Thanks to the Discord community for supporting the project and helping out with testing.
