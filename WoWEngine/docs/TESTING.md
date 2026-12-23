# Testing in play

What hasn't been seen working in a real game yet: each was built from the disassembly and tried headless as far as a
script can take it, but needs someone to play it. Started at update 247 (the owner: "aside from proper testing of
everything"). When something here is confirmed, say so and the update it was seen in; when it's wrong, the report
goes to the item's doc.

**What helps a report**: WoWEngine.log (beside the program; the run before is WoWEngine.previous.log), a screenshot,
and the save it happened in (SaveGame), plus the same moment in the original game where it can be had. A difference
from the original is the most useful thing to report: the engine's aim is to play as the original does, and the
Modern options are the only deliberate differences.

## The editors' hand checks (round 494, V034-PLAN.md 2.7)

Every key, click and row of the ten editors, to try by hand: tick each when it does what's written, and say the round
it was seen in; a difference goes to DECISIONS.md or the editor's doc. Made from the code (round 494), so it's what the
editors are meant to do. Keys marked *[Keys]* can be changed in WoWRevived.ini's [Keys] (Options, Keys); the rest are
fixed. "Mouse only" marks what has no key yet.

### Everywhere

- [ ] Ctrl+F1 to Ctrl+F10 from any editor go straight to: 1 Earth editor, 2 the drawing, 3 the war map editor (in the
  game; with no game, the earth editor's earth started as a campaign), 4 the battle map editor (the selected sector's
  map; no sector: "Select a sector on the war map, then Ctrl+F4."; no game: the Editors list says how to open one), 5
  Save editor, 6 Make a campaign, 7 AI editor, 8 Text editor, 9 Object editor, 10 Sound editor. A game being edited stays
  open. Outside the editors they do nothing.
- [ ] From the battle map editor: Ctrl+F4 does nothing; Ctrl+F7 to F10 open over the held battle, and their Back returns
  to it; the others leave the battle as Return to Warmap does (edits kept, no debriefing), then open.
- [ ] Ctrl+Tab the next editor in that order, Ctrl+Shift+Tab the one before, round from 10 to 1 (round 495).
- [ ] The Editors list (the Files menu's or the drawing's Editors): ten rows, each opening its editor; Back to where it
  was opened from.
- [ ] Every menu page: Escape is Back; Up / Down (and Tab, Shift+Tab) move; Left / Right step a slider; Enter or Space
  presses; a click acts on release over the row; sliders drag.
- [ ] H, with a game open in the editor (war map or battle map): the side being ordered switches; the war map says
  "Editor: now ordering the Humans." / "... Martians."; the battle drops its selection.
- [ ] Options, Keys: the Battle map editor's and War map editor's pages list their keys; a row pressed takes the next key
  and keeps it; The game's own keys puts the page back.

### 1. Earth editor (Ctrl+F1)

- [ ] Seed: a click or Enter steps it on, Left / Right or the wheel either way; the preview makes the new earth.
- [ ] Sectors: 2 up to the most, past either end the original's 30 ("Sectors: the original's (30)"), on again; random
  goes to 12. On the original's: Translate to the new format makes the British Isles a made earth (Backspace goes back).
- [ ] Size (x1.1 a step, 600-4096), Land (+-2, 10-80%), Islands (+-5), Roughness (+-5), Battle maps (the original's /
  made), Fractal (none, then each); with a fractal, its three uses (10-100%). A drawn earth says these don't change it.
- [ ] War map editor row (and a double click on the preview, mouse only): the drawing.
- [ ] Files: Seed file loads the next in Multiverse\Seeds; Dump the seed and Dump as a mod say "Written: ..."; Pack for
  the original game first says what it changes ("For the original game: ... Choose it again to go ahead."), Pack still
  chosen; Enter again packs ("sector n of 30", then "Packed in ..."); This seed, explained (pages of key = value, red
  past the original); Editors.
- [ ] Play this earth starts a skirmish on it; Back goes to where the editor was opened from.
- [ ] Keys: Left / Right step the row; Backspace undoes the last change; E the save editor (its Back comes back); V the
  preview flat, shaded by relief, or the war map's own look (round 495), round again (kept for next time); R resets the hand edits; N a new seed.
- [ ] Mouse only: click a sector in the preview, then where its middle goes: moved, the borders made round it again.

### 2. The drawing (Ctrl+F2)

- [ ] Keys: Ctrl+Z undo, Ctrl+Y redo; B Brush, F Fill, N New sector; [ and ] the brush smaller and larger (1-300); V
  View flat / relief / war map (a pixel changed since the earth was made shows flat until Enter makes it again); Home or W the whole map; = and - zoom about the mouse; the arrows pan; Enter makes the earth; Tab
  More tools / Paint tools; Escape closes the scripts list, else Back (unsaved: first "Not made yet: Esc again leaves
  without it, Enter makes it.").
- [ ] Left button, by tool: Add sector (a new sector dropped in, the others settle; at 30 the warning, then on to 50),
  Place sector, Brush and Border brush (Shift+click a straight line), Fill, Human home, Martian home, Split, Merge (press
  on one, let go on the other), Take out, Lock (a locked sector refuses the others), Smooth, Roughen, Coast, Move.
- [ ] Right click takes the colour under the mouse; right drag pans; the wheel zooms, adds or grows as Wheel says;
  Ctrl+wheel grows or shrinks the sector under the mouse (mouse only).
- [ ] The bar (mouse only): the colour swatches; Keep shape (0-100%); the Brush size slider and Size: map / screen; Even
  out; Shake; Renumber; Wheel / Random / At; Scripts (a .txt in Multiverse\Scripts run, Ctrl+Z undoes it); Mirror
  (Shift+click top onto bottom); Reshape by points; Seed's earth; New seed (unsaved: warns first); Editors.
- [ ] Make this earth: under two sectors "Draw at least two sectors first."; homes only: written; else the picture
  written and back to the earth editor ("Made from your drawing: n sectors ...").
- [ ] [Editor] Mirror layout and Flip layout move the bar and the colours. T (round 496) switches between plain and the
  side's own look (the side's backdrop behind, brass or red buttons), kept as [Editor] Theme.
- [ ] (round 569) Skirmish, random campaign: the wheel over London (or your home) makes its dots thicker (stronger)
  or thinner (weaker); Begin: a home at 300% has more units, at 25% only an outpost (homestrength= in the seed line).
- [ ] (round 570) Earth editor: Battle maps: made, then Made battle maps' size: 200%; Play this earth and fight a
  battle: the map is twice as wide, its trees and towns spread out, both sides deploy at its edges and the bases sit
  where they should; back on the war map the survivors and broken bridges are as they were left (mapgrow= in the line).
- [ ] (round 571) Display Settings, Group icons: by type; a battle with several groups of one type shows one icon
  for them with x2, x3...; a click selects all of them, Shift adds them, a second click looks at them; off, one each.
- [ ] (round 572) A demo battle (Display Settings, Demo battles, Watch one now): Space pauses (the note at the foot),
  F says it's kept (SaveGame\\Favourites.txt), Enter takes over (the note says your side), Enter again the other side
  with its group icons; give an order and Enter does nothing more. Win or lose: the result is your side's, and Last
  replay plays it the same. R in another demo starts it again. The seed book lists favourites, then games, then demos
  seen. The Pause key pauses your own battle and a replay.
- [ ] (round 656) A new Multiverse game (`mapgen=12`) as either side: on the war map a broad river runs through the
  Humans' home to the sea. Fight in the home: the river bends round the base, bridged where the roads cross. Fight in
  a neighbouring sector it crosses: the same river comes in at the edge facing the home and runs on, bridged.
- [ ] (round 655) Start the game with a WoWRevived.ini whose Skirmish choices were last left on the remixed maps:
  the Skirmish menu's Battle maps row shows "procedural"; set it to remixed, leave and come back: still remixed. A
  new Multiverse game's battles are procedural. An old seed line with `lands=4` plays its remixed maps as before.
- [ ] (round 654) A Multiverse earth with Battle maps: procedural (a new line, so `mapgen=11`): attack a sector: two
  to four big hills, each with a steep dark side; cliffs along part of the coast; no road, way in or build site on a
  cliff, and every unit able to reach the bases. Fight at the Martians' home: it stands on a level plateau in three
  stepped rings, the Grampians' HQ in the middle with the Grampians' base round it. At the Humans' home: a broad
  river winding past, bridged where the roads cross, London's HQ and base on dry land. An old line with `mapgen=10`
  makes the same map as before.
- [ ] (round 654) Lose your home sector with a message box up (new research, a battle report) or while a battle
  waits: the ending comes at once and no battle can be started after it. With Modern Gameplay, Losing the capital
  ends the game off: losing the home doesn't end the war; it ends when a side holds no sector and has no units.
- [ ] (round 653) A Multiverse earth with Battle maps: procedural (a new line, so `mapgen=10`): attack a sector: no
  specks of rock, brown or meadow a few cells across; the fields in a few larger farmlands; the land between the hills
  lying level more often (fewer ripples everywhere); a river of the map's own bending rather than running straight. An
  old line with `mapgen=9` makes the same map as before.
- [ ] (round 652) A Multiverse earth with Battle maps: procedural (a new line, so `mapgen=9`): attack a sector and look
  over the map: the fields in large blocks, each mostly one colour; the grasses in broad patches; where the war map
  tints the sector as rock, the crags stand up as ridges; a way in from the sea reached by a winding neck of varying
  width with a ragged end, not a straight causeway with a round pad. An old line with `mapgen=8` makes the same map
  as before.
- [ ] (round 651) `wowdump --mapgen-check <game> 0x4F2A91C3 30`: after the 30 made maps' rows, a "matchNN" line for
  each (land %, coast, relief, rivers and roads met) and a "match~" line; the last line still counts the measures in
  range. `tools/arena.py table` on an arena run lists battles that ended with a side at three units or fewer.
- [ ] (round 650) A Multiverse earth with Battle maps: procedural: attack a sector; the Briefing shows and the battle
  starts with no longer pause than before (shorter on a machine with several cores); the log has "sector N's map
  made in M ms (...)". The battle map looks as it did in round 649 for the same line.
- [ ] (round 649) The earth editor on a Multiverse earth with Battle maps: procedural: Pack for the original game; the
  folder has MAPS.WoW and DAT\1.nsb ... DAT\30.nsb; copied over a WoW.exe install, a campaign's battle maps are the
  procedural ones (hills, fields, villages), the mini-maps match them, units come in at the edges as before and the
  computer builds its base. `wowdump --package "<lands=5 line>" <game> <out>`: 30 maps, no notes.
- [ ] (round 648) The Skirmish menu, a Multiverse earth with Battle maps: procedural: Alt and the wheel over a sector of
  the earth beside the menu shows #1, #2 ... on it (back down to none); the seed line (Dump seed) has sectorseed=;
  double-click the sector: its battle map differs from before in its hills, fields and woods, the war map's roads,
  rivers and town places the same; the other sectors' maps as before.
  `WOWENGINE_SECTORSEED=8:1 wowdump --mapgen-earth`: only s08 differs.
- [ ] (round 647) A Multiverse earth with Battle maps: procedural, Match the war map on, Layered war map 2 and
  Railways 50% (mapgen=8): the war map shows dashed dark lines from town to town between neighbours; attack a sector
  a line crosses: its battle map has the railway where the war map shows it, leaving by the same edges, with no
  building or tree on the track. A Multiverse earth with Battle maps 1-4 and Railways on: no building on the track
  (the log's "Railways: N buildings and tree circles taken off the made railways").
  `WOWENGINE_RAILS=50 wowdump --mapgen-earth`: each sNN-rails.txt (cells) over sNN-cover.ppm.
- [ ] (round 646) A Multiverse earth with Battle maps: procedural, Match the war map on and Layered war map 2
  (mapgen=7): the war map's land has lighter patches (fields) round the towns, darker ones (woods, heath) and pale
  ones (rock) on the hills; attack a sector: its battle map has fields, crags and woods where the war map shows them.
  `wowdump --mapgen-earth`: each sNN-cover.ppm beside its battle map (sNN.atm, sNN-trees.txt).
- [ ] (round 645) A Multiverse earth with Battle maps: procedural, Match the war map on and Layered war map 2
  (mapgen=6): the war map shows thin roads and dots for towns; attack a sector: its battle map has a town or village
  where the war map's dot is and the war map's roads through it, leaving by the edges the war map shows. Headless: as
  round 644's with mapgen=6: "mapgen 6): ... 5 settlements ... 4 bridges". `wowdump --mapgen-earth`: the frame
  pictures show the roads (light) and places (dots).
- [ ] (round 644) A Multiverse earth with Battle maps: procedural and Match the war map on (mapgen=5): the war map
  shows thin rivers running to the sea; attack a sector with a river crossing it: the battle map has that river on
  the same course (it comes in on the edge the war map shows), with gentle banks; the neighbour across it has the same
  river at their border. Headless: `WOWENGINE_MULTIVERSE_BATTLE=4 ... --skirmish "v3 seed=4F2A-91C3-0000-2
  kind=multiverse faction=0 sectors=12 lands=5 mapgen=5 hour=12"`: "matching the war map ... mapgen 5): 4 rivers".
  `wowdump --mapgen-earth <game> 0x4F2A91C3 12 <out>`: each sNN-frame.pgm shows the earth's rivers in dark grey, and
  sNN.atm the same rivers.
- [ ] (round 643) `wowdump --mapgen-check <game> 0x4F2A91C3 12`: thirty "original" lines, a range, twelve "made"
  lines and the averages; the last line says how many measures are within the originals' range (none of the ground
  and woods ones marked '!'). Play `v2 seed=4F2A-91C3-0004-2 kind=battle sector=25 size=1 lands=5`: no road runs
  across the computer's base; the woods look as thick as an original map's.
- [ ] (round 642) Skirmish `v2 seed=4F2A-91C3-0004-2 kind=battle sector=8 size=1 lands=5`: the town by the sea has
  docks (two cranes on a paved quay, a dockyard behind); the log says "docks at cell 69,54". On a Multiverse earth
  with railways and procedural battle maps, a railway crossing a river goes over a Railway bridge, and no house or
  wood stands on the track. Sector 4 seed `4F2A-91C3-0001-2`: no way in on an island.
- [ ] (round 641) Play a procedural battle map (`kind=battle sector=8 lands=5`, or an earth with Battle maps
  "procedural"): farms and villages along its roads, sometimes a town (a grid of streets, terraces, shops, a factory
  and chimney, lamps), each building on level ground beside a street, none in the water or on the ways in; a road
  over a river crosses on a bridge; units drive along the streets and over the bridge. The log lists "a settlement
  at cell x,y" for each. A line with `mapgen=1` makes the map without them.
- [ ] (round 640) Earth editor: the Battle maps row runs on to "procedural (experimental)", with "Match the war map:
  on" under it; play the earth and fight a battle: a map of its own (hills, coast, rivers, fields, roads, woods,
  painted as the originals are), its sea where the war map's sea is around the sector, the attackers coming in on
  the edge facing the sector they came from, the mini-map matching. The log: "procedural battle map made" and "ways
  in from the war map". Match off: a map from the seed alone. A seed line `kind=battle sector=4 lands=5` plays too.
- [ ] (round 638) Place a defence (a Human gun emplacement or a Martian one) on the battle map, or fight in a sector
  with one under construction: only its base shows, with no turret turning; the log says "Battle: emplacement type N
  under construction". Once it's finished on the war map, the next battle has it whole and firing.
- [ ] (round 637) Take an enemy sector on the battle map, leave it: the voice says "Attack successful" (the log: "announced:
  attack successful"); lose one of yours: "Sector lost"; beat off an attack: "Invaders repelled"; an attack beaten:
  "Attack failed". Play on the war map, close the window with its close button: the campaign is in Resume Campaign
  as it was. The game in a read-only folder: the war map says the game couldn't be saved, with the folder.
- [ ] (round 636) The v0.3.5 draft release (docs/RELEASE-STEPS.md, step 4): the notes start with "# WoW Engine v0.3.5" and
  "What's new since v0.3.4"; each zip has the programs, PATCHNOTES.md and the readmes, Windows' with WoW_patched.exe and
  its two DLLs; the launcher's Options says "Patch notes (v0.3.5 update 656)" (or later).
- [ ] (round 635) War map: hold the left button on the mini-map and drag until a message box comes up (a battle, new
  research); let go and move the mouse: the map stays still and the box's button works (checked headless, a war map
  skirmish against the build before).
- [ ] (round 634) Battle map, M: the large map's dots sit where the small minimap's do (checked headless: a skirmish's
  side by side), and follow the units as they move.
- [ ] (round 634) Auto Resolve: two ironclads against a lorry or a construction vehicle win the sector; the log has
  "settled by strength" with both sides' figures. A small force against a large one loses as before.
- [ ] (round 633) Keys, Every key: set Caps Lock (or any key) as Left Ctrl; holding it with a digit on the battle map
  keeps a group, and the real Ctrl doesn't. Set a pad button as Escape: it opens and closes the menus. Set a key as
  Left click: it clicks where the pointer is. Swap two letters (two rows): each acts as the other in the editors.
- [ ] (round 632) Keys pages: two new groups, "Walk about's keys" and "The earth drawing's keys"; F8, F9 and X on the
  battle map's pages, Delete and Insert on the battle map editor's. Move "Walk forward" to another key: walking about,
  the new key walks while held and W does nothing. Move "Battle walk about" to another key: it opens walk about and
  leaves it. Move "Drawing brush" in the earth drawing: the new key picks the brush, B nothing; Ctrl+Z still undoes.
- [ ] (round 631) War map: + / - and the wheel zoom in and out (twice either way, never black past the map's edge), Z
  back; the mini-map's box follows; a click on a counter or sector picks what's under the pointer when zoomed; the
  edge scroll works at the same border. In the editor with units picked, + / - size their groups.
- [ ] (round 631) War map clock: speed 0 (the 0 key) moves the date about 16 hours a second, 9 about 14, 5 about 6,
  4 about 4, as the original. Keys pages: move "War map speed 7" to another key: that key sets 7, the 7 key nothing.
- [ ] (round 630) A Martian battle with an electric fence and no Power Plant: at the start the fence stands with no
  wires, they show for a moment, then it's dead. With a finished Power Plant on the map, the wires show from the start.
- [ ] (round 629) Display Settings: Lock the mouse "on the maps" in a window: the pointer can't leave the window on
  the war map or a battle map, and can on the menus; "always" holds it everywhere; Alt+Tab still leaves.
- [ ] (round 629) Smooth key scrolling on: hold an arrow on the war map and a battle map: the view glides up to speed and
  eases to a stop; Ctrl doubles it; off again, a press jumps as before. Walk about's arrows still walk.
- [ ] (round 629) Keys: rebind "Clock speed 3" to another key; it sets speed 3 on the war map, and 3 no longer does.
- [ ] (round 629) Modern Gameplay, Original Options: set the no-build border to 4 and build nearer a battle map's edge;
  The original's values puts every row back.
- [ ] (round 628) Martian electric fences with no Power Plant on the map: within a few seconds the wires go dead and
  vehicles can drive through; with a finished plant they keep flickering and stay live.
- [ ] (round 628) Order a vehicle across a big map, end the battle before it arrives, come back to the sector: it
  starts at the place it was ordered to.
- [ ] (round 628) Retreat a group through an arrow: its counter heads to that sector on the war map. Hover an arrow:
  "Retreat to" and the sector's name. The right-click Retreat item is gone once one side is empty.
- [ ] (round 628) War map, F3-F5 view: click a resource bar; it becomes the shown one and the others dim.
- [ ] (round 628) Change [Screen] "Scroll Speed": the battle map's edge scrolling follows it.
- [ ] (round 627) An ini from an older version with [Modern] "Seasonal touches" = 0: start the game once and the
  line and its comment are gone from WoWRevived.ini; the same after a reinstall and after Restore Defaults. With
  WOWENGINE_DATE=12-25 the Santa hats and the line of cheer show on the main menu.
- [ ] (round 626) A random campaign with moved homes (Skirmish, More choices, homes): take the Martians' home and
  the VICTORY movie plays; lose your own and DEFEAT plays. On the original earth, London lost is the Humans' defeat
  and sector 3 taken their victory, as before.
- [ ] (round 626) Back on the war map after a battle, the voice matches the battle's box: attack a sector and lose
  ("Attack failed"), defend one and win ("Invaders repelled"), attack and win ("Attack successful"), defend and lose
  ("Sector lost"); with Auto Resolve too.
- [ ] (round 625) A made earth (Multiverse) or a random campaign with moved homes: take or find an empty sector that
  fights on London's or the Grampians' battle map but isn't a home, move a construction unit in and open the Build
  List: the Command Post (Humans) or Communications Centre (Martians) is offered and, built, lets the sector build
  everything else. London and sector 3 on the original earth behave as before.
- [ ] (round 624) Two computers, Start Network Game with a Password (stars as you type; Alt+V shows it, again hides
  it): join from the other with no password ("this match needs a password"), then a wrong one ("the password is
  wrong"; the host's waiting screen says a player was turned away and still waits), then the right one: the match
  starts. A match with no password joins as before. WoWRevived.ini has no password in it afterwards.
- [ ] (round 623) WoWLauncher on Windows, Play with the original game, Options, The original game's options: change
  the resolution (and a larger one, which writes ddraw.ini), full screen (with a ddraw.dll from WoWRevived), the
  difficulty, fog, enemies seen, Enhanced assets and the Advanced values; then start each side: the original shows
  each, with its war map at 1600 wide and more. Start WoW Engine afterwards: its own files as before (DAT has no
  copies left; WoWLauncher's log: "The original's files put in DAT" then "taken out").
- [ ] (round 622) WoWLauncher on Windows, Play with the original game: Options, The original game's options, Larger
  minimaps on, then start a Human game and go into a battle: the mini-map is twice the size and its unit counters
  the larger ones. WoWLauncher's log: "Maps: 60 mini-maps made the larger ones". Turn it off and start again: the
  regular mini-map ("... made the regular ones again"). WoW Engine's mini-map is the regular one either way.
- [ ] (round 621) After a fresh install, or the new release dropped over an older one and WoWLauncher started
  once, play the original game in sector 22 (South Wales): no hole in the ridge. WoWLauncher's log: "Maps: LAND22.CLS
  ..." the first time.
- [ ] (round 620) Drop the new release over an install made before round 619 and start WoWLauncher once: then
  the original game's sector 8 fork is gravel with no mark round it (WoWLauncher's log: "Maps: LAND08.CLS ..."), and
  WoWEngine's too.
- [ ] (round 619) A battle in sector 8: where the railway from the bridge meets the line from the west (by the
  river, north of the depot), the track is gravel with rails and sleepers, no flat brown block. And after
  `wowinstall-cli --repair-maps <game folder>` (or a fresh install) the original game shows the same.
- [ ] (round 618) Attack a sector with a construction vehicle among the attackers and win: on the "Attack
  Successful!" box choose to stay, open the vehicle's Build List: the side's buildings (the HQ first) can be ordered.
- [ ] (round 617) At 1920 x 1080 (or any size above 640 x 480), rest the mouse on the war map and press Escape: the
  pointer stays where it was over the menu; Escape again: still there. The same in a battle.
- [ ] (round 616) With WoW Engine's options off (Game Options' button), play a war map until its music starts, open
  the menu with Escape and close it with Resume Campaign: the track plays on. The same in a battle. Sound Control
  (options on) shows "Music plays on past the menus"; off, closing the menu stops the track as the original did.
- [ ] (round 615) Start New Campaign: clear the name and press Begin Campaign (and Enter): nothing happens, the button's
  tooltip says to name the campaign; type one character and it begins. An old save with no name still loads.
- [ ] (round 615) On the war map with the music playing (or the CD Player's, or a battle's track still going after a
  battle), Escape and Resume: the music plays on. The same from the battle map's menu.
- [ ] (round 614) A Multiverse game with made battle maps on a railway sector (8, 10, 16 or 19) and one with rails=
  in its seed: the tracks lie on level ground over the hills, climbing gently, not bumping; with The map's buildings,
  Level made railways off, a new game's tracks follow the hills again.
- [ ] (round 614) From the battle map's Escape menu and the war map's: Modern Gameplay, Carrying; Modern Options;
  Colours, More colours; Keys: each over the map, none on the main menu's backdrop. Keys from the battle opens on the
  battle map's page.
- [ ] (round 614) Modern Options, page 2: Menus paged only when needed has the same wide backing as Menu layout.
- [ ] (round 614) A Multiverse game at 1920 x 1080: the war map scrolls to its right and bottom edges smoothly, the
  sea carrying on past the earth, and the mini-map's box still follows the view.
- [ ] (round 613) A made battle map (lands=4) of a sector with roads and a river: vehicles go quicker on its roads, a
  building can't be placed on a road, and the shallows are crossed where the original's are.
- [ ] (round 613) Colours, More colours, Made earths' look: Humans' war map and Martians' war map step through
  Blocks, Layers and Relief; a Multiverse game started after shows its war map painted that way (Relief: one piece,
  shaded hills, no seams). Both start on Relief; As made puts them back to Relief.
- [ ] (round 613) With no Choices line in the ini (or one from before), the Skirmish menu's Battle maps row shows made
  with new villages; a battle started shows a made map; an old seed line without lands= plays the original's map.
- [ ] (round 613) A Multiverse game whose home sector borrows London's map (seed 4F2A-91C3-0000-2, sectors=12, sector
  12): the base stands on the north bank by Big Ben, none of it in the Thames.
- [ ] (round 612) The same earth (rails=100, lands=2, sector 5): where two made railways cross, both lines' rails
  show over the other's gravel (as the original's Cotswolds diamond), no line ends in the junction; with Stations on
  every railway, each station stands beside its line with the platform toward the rails.
- [ ] (round 611) A Multiverse earth with made battle maps and Railways 100% (the earth editor; rails=100 in the line):
  a battle's map has its railways from the edges facing its land neighbours to a junction near the middle, the
  game's double track and gravel; the neighbour's map has its line leaving toward this one. Headless:
  `WOWENGINE_MULTIVERSE_BATTLE=5 ... --skirmish "v3 seed=4F2A-91C3-0000-2 kind=multiverse faction=0 sectors=12
  lands=2 rails=100 hour=12"`: "Battle map: 3 railways laid toward 3 neighbours". With Stations on every railway on,
  "Railways: 3 stations by rule on 3 lines", each beside its line.
- [ ] (round 610) A Martian campaign, Matter Transfer Station on: the research screen's Repair Facility page offers
  the Matter Transfer Station (80 days); once done, its Specifications line reads "Matter transfer stations allow
  the rapid distribution of materials over great distances."; a constructor's Build List has the station. With
  Matter transfer on and stations in two sectors, a factory in the poorer one builds faster; with Organisation, a
  unit sent between them takes half the time (the attack label too). Research done lines off: "Unused".
- [ ] (round 609) Network Campaign, Start Network Game: the Balance row steps through as the original, even,
  Humans +10/20/30%, Martians +10/20% and back; the joining player sees it before accepting. A match on Humans +30%:
  the Humans' factories build visibly faster than the Martians'. Saved and loaded: the same Balance.
- [ ] (round 608) The map's buildings: Station production and Reinforcements by rail on. A Human campaign holding
  sector 8 and 10: a unit sent from 8 to 10 arrives in about half the usual time (the attack label too), from 8 to 4
  in about two thirds; a factory in sector 8 builds a little faster. Off, or playing the Martians: the usual times.
  With Scenery stays destroyed, a battle in sector 8 that burns the station: afterwards 8 no longer speeds anything.
- [ ] (round 607) A battle in sector 8, 10, 16 or 19: the station stands beside the pair of tracks, square to them.
  Build a Railway Platform (the battle map editor's scenery list, or the battle's Build List with the map's own
  buildings): the ghost is red away from a railway and snaps green beside one, turned to it; X or the mouse wheel
  takes it to the other side; set down, it stands as the ghost showed. Dragging a station in the editor keeps it on a
  railway at its heading, or it goes back. A map with a diagonal railway: the station follows the diagonal.
- [ ] (round 606) A battle in sector 8, 10, 16 or 19: a railway station stands beside the line (platform by the
  track, the booking office away from it), its colours like the houses near it, lit as they are at any hour. F8
  (Walk about): the same station in 3D, the canopy over the platform, the office behind. Shoot it: it burns and falls
  as a cottage. The battle map editor's Railway Platform near a line turns to face it. Railway stations off: none.
- [ ] (round 605) In a battle defending a base with turrets or gun emplacements: click one, Shift + click two more (all
  three show the selection corners), Shift + click one again (it's taken out); Ctrl + click the ground ahead of the
  Martians and every gun selected fires there. A drag box over guns alone selects them; a box with a vehicle in it
  takes only the vehicles. Ctrl + 1, click elsewhere, 1: the guns come back selected.
- [ ] (round 605) A Mined Wire Wall in the Martians' way: walkers crossing it set it off, and the wire breaks a post or
  two at a time, not all at once. With youlikeit typed, a factory's Build List in battle gives the same days as on
  the war map.
- [ ] (round 604) The v0.3.4 draft release (docs/RELEASE-STEPS.md, step 4): the notes start with "What's new since
  v0.3.3"; each zip has the programs, PATCHNOTES.md and the readmes, Windows' with WoW_patched.exe and its two DLLs;
  the launcher's Options says "Patch notes (v0.3.4 update 604)".
- [ ] (round 603) After the push: the GitHub workflow's Windows job passes Unit tests (222 tests, 0 failed) and the
  Draft release job runs.
- [ ] (round 602) At 1920 x 1080 with Menu scale 100%: Game Options, Modern Gameplay, Display Settings, Modern
  Options are one page (no Next Page). Menu scale 225%: Game Options pages again. Display Settings, Menus paged only
  when needed off: pages as at 640 x 480. At 640 x 480 nothing changes.
- [ ] (round 601) The launcher's Options on an install with FLAC music and Dat.wow packed: no Tidy row (Back right
  under Language). In WoWRevived.ini set [Install] Tidied=0 and put a file named x.part in the game's folder: the row
  is back as Tidy the install; click it, the row goes and Tidied=1. Play a game, restart the launcher: still no row.
- [ ] (round 600) Game Options, Modern Gameplay, Display Settings, Modern Options, Colours: Next Page directly under
  the last row, on a slider's backing with no knob, as wide as Previous Menu. Go to page 2, leave and come back: page
  1. Go to page 2, open a sub-menu, come back: page 2. Page Modern Gameplay, then open Game Options: page 1. Colours,
  See them on their models: the music goes on. Dump the game for reskinning: the progress page (centred, Cancel at
  its foot: once, a click says how many files were kept) counts up to 9, then
  "Reskin dump" holds MODELS (open an .obj in Blender: textured), dat PNGs, MAPS pictures, PALETTES, TABLES text.
- [ ] (round 599) A new install from the discs: no "files replaced" box naming the music. Then Install again or
  repair from the other language's discs: only the tracks whose music differs listed.
- [ ] (round 598) Install from the discs (or .bin/.cue) with Music as FLAC on: "Ripping Music-Human/02 Track02.flac"
  and so on, and no WAV in Music-Human or Music-Martian at any point, only NN TrackNN.flac. The launcher's Options,
  Tidy or shrink the install: a page that fits the window (Tidy, Smaller: Dat.wow packed tighter[, n tracks as FLAC],
  Back, a few grey lines); after Smaller, Options' heading says how many MB, and the row reads Tidy the install.
- [ ] (round 597) Install from the discs (or images with music): as it ends, "Packing Dat.wow tighter", then "Music to
  FLAC: n of 8 tracks"; Music-Human and Music-Martian hold NN TrackNN.flac and no WAVs; the game looks and sounds the
  same, both executables (the original's CD music from the FLACs with the new _inmm.dll). The launcher's Options, Tidy
  or shrink the install: Smaller: archives only, then Install again or repair: the WAVs back. WoWRevived.ini's
  [Install] "Smaller archives" = 0 and "Music as FLAC" = 0: an install leaves the files as the discs have them.
- [ ] (round 596) The war map: each counter's health boxes under it as before (a group of 5 one row); Display
  Settings, Health boxes a row at 2: the boxes go two to a row, each row centred under the counter; at one row, the
  original's.
- [ ] (round 595) In the editor on a Human campaign, put Martian units into a Human sector, then into another with a
  lower number; each one's sector menu says "Battle: 1 of 2" and "Battle: 2 of 2"; Save as a campaign, start it: the
  first made is fought first. A click on the row moves it sooner. Modern Gameplay, Battles in the editor's order off:
  the lower number first.
- [ ] (round 594) In the editor on a Human campaign, H to the Martians, send a Martian group to a neighbouring sector
  and, while it's on its way, make any edit (or save and load): it comes back still Martian, and the Human side can't
  order it. Human Repair Workshops leave Martian units alone.
- [ ] (round 594) A skirmish with Units per counter 8 or more: the boxes under each group icon are in rows of 5, every
  unit's shown, none running into the next icon; Display Settings, Health boxes a row: one row brings back the
  original's single row.
- [ ] (round 593) Put a PNG of the same name as one in the game folder's Icons into a mod's Icons folder, turn the
  mod on: the player icon shown is the mod's; turn it off: the game folder's again.
- [ ] (round 592) Language French, German, Italian or Spanish, Screen 640x480: Skirmish and Create a campaign have a
  Next page row and nothing below the screen; Modern Gameplay's Carrying (German) and Pods (French) are wider, every
  caption inside its row and the check boxes at the left; open a save in the editor: its note goes on two or three
  lines, clear of the globe. `tools/menu-check.sh <game> <build>` ends "every row fits".
- [ ] (round 591) A crowded battle (Skirmish, a battle, size 2, More choices' attack and garrison at their most): it
  plays smoothly at the highest speed; explosions, smoke and the units' lights (at night) are drawn where they were,
  in front of and behind the right things. Replays of older records still play the same.
- [ ] (round 590) Change a setting (Modern Gameplay, Bridge control): WoWEngine.log has "Setting: [Modern] Bridge
  control = 1 (was 0)"; the start of the log has "Folders:". Put a file x.part and a copy of smackw32.dll named
  smackw32.dll.previous in the game folder; Presets, Clean up the kept copies twice: x.part and WoWEngine.previous.log
  gone, smackw32.dll.previous still there, the log saying why. The launcher's Options, Tidy the install: the line above
  the rows says what was removed and left; seven rows and Back fit.
- [ ] (round 589) Game Options, Presets: Modern game is a row (its tool tip says what it turns on). Click it: "Set:
  Modern game"; Modern Gameplay shows Carrying research on, Bridge control on, Pod requests 2. Copy Presets\Modern.txt
  to Mine.txt, change its Name: back to Presets, a row Mine. In French, the row reads Jeu moderne.
- [ ] (round 588) Skirmish, a random campaign, More choices: Pods and A pod every (hours) step through as the
  settings, then their values; the seed line shows pods= and podhours=. Start it: the log says "The game's own pods"
  and "War map: N pods, one every H hours"; SaveGame has <save>.pods. Load it later: the same line in the log.
- [ ] (round 588, TASKLIST Q11b) Bridges stay broken on: break a bridge in a campaign battle, win or retreat, fight in
  that sector again: the bridge is down until a construction vehicle rebuilds it.
- [ ] (round 587) [Modern] Walk about = 1, a battle, F8, select a unit, R: RideCameras.ini appears beside
  WoWRevived.ini with the type's section ("auto found, from its model"). Ctrl+PageUp: higher, the line at the top shows
  the values and the file says Height = auto+N; Ctrl+M: the unit's own model round you; Ctrl+End: looking down;
  Ctrl+Backspace: back to [Default]'s. Edit the file while riding (Height = 200, Pitch = -20), save: the camera moves
  within a second. V, Ctrl+Up / Down: nearer and farther behind. [Modern] Ride cameras = 0: round 549's eye.
- [ ] (round 586) On any menu (the main menu, Game Options, the Editors list): Ctrl+F11, the band at the top names it.
  Click a row: framed, named in the band. Drag it onto another: it moves there. Shift+Down: one lower. Delete: gone,
  the band says 1 hidden; Delete on the way back: the band says it stays. F2, type a name, Enter: the row has it. Leave
  the menu and come back: as edited. Ctrl+F11, R: the engine's menu again. Insert after hiding: all back. Escape ends.
- [ ] (round 585) The war map: F6: the message says the Holdings view is on and your sectors are bright, the enemy's
  dark; F6 again: off. F7: the tally panel (your side first, the enemy's units and buildings "?" outside the editor);
  F7 again: gone. Keys screen, the war map's page: both rows, each changeable. [Macros] F10=F3,wait:30,F4: F10 shows
  the first resource, then the second ("Macro: F10" in the messages).
- [ ] (round 584) The war map editor: open a game in the editor, F3: the line at the foot says the wheel works; the
  wheel over a sector: the message says its resource's new amount and the shading changes; F4, another sector, again.
  Ctrl+Z: the last sector's resource back, the first's as it was. Save, load in play: the Resource view the same.
  SaveGame\<save>.deposits has a line for each changed sector.
- [ ] (round 583) The map's buildings: Build the map's own buildings on. In a battle with no enemy left, select a
  construction vehicle and open its Build List: after the side's own, the map's buildings (a cottage, a church ...).
  Choose one: the outline is red on buildings and units, green on open ground; click: it stands at once (the log:
  "Built scenery: type n at x,y"). Buildable scenery: untick a type and it's gone from the list. With Scenery stays
  destroyed on, fight there again: it stands. The pages fit 640 x 480.
- [ ] (round 582) The map's buildings: Scenery stays destroyed and Tell me when scenery is rebuilt on. As the Martians,
  land a pod in a Human sector and fight there without destroying it; fight there again: the pod stands where it came
  down (the log: "1 pod(s) from earlier battles standing") and the scorch round it is as dark. The war map's messages
  say "<sector>: n piece(s) of scenery down" after a battle; with Rebuild the sector's buildings, "scenery rebuilt" and
  (in a Human sector) "a pod's wreck cleared", each with a box. The menu fits 640 x 480.
- [ ] (round 581) Modern Gameplay, The map's buildings: Scenery stays destroyed on. Fight a battle where houses or woods
  fall, save, load, and fight in that sector again: what fell isn't there (the log: "Scenery stays destroyed: n of the
  sector's n fallen piece(s) left down"). With Rebuild the sector's buildings on, let the days pass on the war map in a
  sector someone holds: the log says "Scenery type ... rebuilt" one at a time. Both menus fit 640 x 480.
- [ ] (round 580) Skirmish, More choices, Seeds: play "Carrying - Martians.txt": two Flying Machines with a Handling
  Machine hung under each ("x2" beside it); Unload sets them down. Then "Carrying - Humans.txt": two Ironclads with a
  unit on deck ("x3"), Unload near the shore. Modern Gameplay, Carrying: Carried units in battle at its middle step
  shows the icon instead; the menu fits 640 x 480.
- [ ] (round 579) Watch the last skirmish again and press Enter part way: "Joined at m:ss" and the battle is
  yours; finish it, then Watch it again plays the whole, the same. F12 in a campaign battle and in a skirmish: each
  "kept in Favourites.txt", and the seed book lists them first. Demo battles and The battles' choices fit 640 x 480.
- [ ] (round 578) The builds: the push's Actions run is green on Windows, Linux and macOS, and macOS builds in
  minutes, not hours. In the battle map editor, draw a road, stamp a fractal, undo: the road stays.
- [ ] (round 577) Research in pages: the original's research screen looks as it did (every folder's tabs, each
  page's text whole). In a mod or a game with more pages than fit (or with Carrying research on and a long folder),
  the folder shows "Tabs 1 of 2 >>" under its tabs, which steps to the next ones, also with a page open; a page's
  text past its picture ends in "More (1 of 2) >>". Modern Gameplay fits 640 x 480 with its heading and Previous
  Menu; Pods and research has the pods' rows before a game and Research in pages always.
- [ ] (round 576) Carrying research (Carrying menu: Carriers need research, with Flying Machines and Ironclads
  carry): a new campaign. Before any research, Move with a carrier and a land unit doesn't load them. As the Humans,
  Landers I is on a page beside the Ironclad's (its picture); once done the Ironclad carries, and each grade more adds
  one to its load. As the Martians, Handling I beside the Flying Machine's; in an attack, a carrying Flying Machine
  that's hit now and then drops its rider: over land it lands hurt, over water it's lost; fewer with each grade.
- [ ] (round 575) Balloons carry (Carrying menu): send an Observation Balloon and a one-unit land counter (a Sappers
  Lorry) together over the sea; in the attack it rides aboard and Unload works over land only. With
  `[Modern] Carriers=28:2:any` a Construction Vehicle takes 2 one-unit counters by land and sets them down beside it.
- [ ] (round 574) Carrying in a skirmish battle: Battle Skirmish, More choices, Attackers carried: Both; attack with
  Flying Machines and Ironclads in the attacking forces. The land units start aboard; Unload sets them down at full
  health. Watch the record again: the same.
- [ ] (round 573) Carrying in battle (Modern Gameplay, Carrying: Flying Machines carry on): send a Flying Machine
  group and a Martian group of 3 together at a Human sector. In the battle the riders aren't on the map; the Flying
  Machines show their icon with x1, and its group icon is there. Over water there's no Unload; over land right-click
  the carrier, Unload (or U): they step off beside it and fight. A loaded carrier doesn't fire. Shoot one down loaded:
  its rider is lost in the debriefing. The same with Ironclads (Boats carry) by a shore.
- [ ] (round 568) Game Options, Data Analysis: the heading reads Data Analysis; G to the table, every row's name and
  both counts readable; Counting steps base, with every option (Options row added), every playthrough (Playthroughs
  row), and back, the numbers in the caption growing. Skirmish, random campaign: the wheel with Shift over the bar
  changes the neutral share, Ctrl the balance, over the bar's ends the weapons; Shift over the earth the hour.
- [ ] (round 567) Earth editor, a made earth of 24 sectors: the note under the preview says how many sectors' battle
  maps are far from their size; Battle map sizes: by sector size: fewer (the earth itself the same). Play it: a large
  sector's battle is on a large map.
- [ ] (round 566) Earth editor, Translate (the original's shape), then Sectors 40, Play this earth: the British Isles
  with 40 sectors, London and the Martian landing where they were, the new parts inside the old borders. Draw the
  earth, More tools, Break up: 2, click it to 3, click a sector: three parts; Ctrl+Z puts it back.
- [ ] (round 565) Skirmish, War map, More choices: double click London on the earth: London's battle map opens in the
  editor without a slot to choose; Escape, Leave area: More choices again with the same earth. Again: the same slot is
  used. A double click on the sea: the drawing.
- [ ] (round 564) Modern Gameplay, Carrying: Flying Machines carry on. Martians: select a Flying Machine group and a
  Handling Machine in one sector, Move to a sector only the sea reaches (the Isle of Man): they go together and
  arrive together. With the Handling Machine alone it's refused (Land units can't cross there). An Ironclad group of
  1 with a lorry group of 5: refused (room for 2), with 3 Ironclads it sails. Never a boat or flier carried.
- [ ] (round 563) Skirmish, War map, the earth beside the menu: drag London's dotted home to Southampton (the Humans' home
  row says Southampton); the wheel over a sector steps it green / grey / red, darker when weaker; the wheel over the bar
  moves them all; Start: the war map as shown. More choices, Drag the homes on the map: off, and neither works. Swap
  HQs under the bar: the two homes trade (the rows say so). On both menus the earth is level with the rows beside it.
  On a Multiverse earth with islands, drag a home onto a lone island: it stays put; Homes on islands: on, and it goes.
- [ ] (round 562) Skirmish, War map, More choices, Opening battle: the front. Start: the briefing and a battle in an enemy
  sector beside yours; win or Auto Resolve it and the war map goes on. Your home attacked the same. A custom campaign with
  "opening battle = 30" (London, both sides there in its start file) opens on that battle. make_release.py on Windows:
  out/WoWEngine-v0.3.5.zip, its folder WoWEngine-v0.3.5 (the version in CMakeLists.txt).
- [ ] (round 561) Battle map editor: Shift+L at both ends of a straight road, then L, L, L across the map, L on the
  last point again: a road laid along the points, curved; Ctrl+L, more points: straight. Ctrl+Z takes back a point.
  K the same with a railway. J, J across a river: a bridge (Shift+J the kind). A battle skirmish's code shows roads=.
  The Editors list: the brushes row, its widths and curves.
- [ ] (round 560) Side swap: Computer player menu, Side swap: full; in a campaign press H: the computer plays the side
  you left (it moves and builds there), H again gives it back; in a battle the same. Demo battles: Display Settings,
  Demo battles, Watch one now: music plays, a battle where nothing happens for 40 seconds moves on, maps vary. The
  Skirmish menu: the earth beside the menu; a war map skirmish's earth double clicked opens its drawing.
- [ ] (round 559) WoWEngine.ini: open the main menu, Skirmish and Game Options once (the file appears in the game
  folder with their sections); comment out a row's line, move one, put a caption in quotes, add
  `add = Quick battle | skirmish kind=battle seed=7`: each shows, the quick battle starts. Copy Menus\Pages.ini in as
  WoWEngine.ini: the main menu on two pages at 640 x 480 (Next Page, the heading and Exit on both), one page with
  Longer menu pages on a tall screen. The Mods menu's *Menus file* row cycles Off / Read and written / Read only.
  Windows: make_release.bat by double click (no Native Tools prompt) builds the original's DLLs.
- [ ] (round 558) Windows: make_release.bat from the "x64 Native Tools Command Prompt": out\WoWEngine-v0.3.5\resources\original
  has WoW_patched.exe, Smackw32.dll and _inmm.dll. An install from the discs: HumanMartianPlaylist.m3u8 in the main
  folder listing the eight tracks; from .iso images (no music): no playlist; the .bin/.cue given later: the playlist.
- [ ] (round 557) Windows: the launcher's Options, Play with: the original game, with a WoWRevived.ini that already
  chose it; Human or Martian starts WoW_patched.exe (no "_inmm.dll was not found"). Delete _inmm.dll from the game's
  folder and resources\original: the launcher names it and doesn't start.
- [ ] (round 556) Skirmish, More choices: Sides "4, a base each", then Computer sides "each its own player" (the Sides
  row says "each bot its own"); Start. The three computer sides fight each other as well as you, each going for the
  others' bases (Modern Gameplay, Computer player depth 5 to see them go at once). With teams=0101 your ally attacks
  your enemies. Host it as a network match: both machines stay in step and both bots fight on their own.
- [ ] (round 555) Two machines: Multiplayer, Host Game, Campaign: Skirmish, Set up the skirmish: Sides "4, a base each,
  1+3 v 2+4", Use for the match, Host; join from the other. Both see the battle box, either starts it; the bots
  (sides 3 and 4) fight on both; the match stays in step and ends for both when one team is left. Also bases=2 (one
  base each) and a random campaign (Skirmish: Random campaign). Display Settings: Watch in 3D, Replay clock, Hide the
  HUD change the replays; Colours, More colours: the third and fourth sides' colours in a sides=4 battle.
- [ ] (round 554) `WoWEngine <game> --skirmish "v2 seed=4F2A-91C3-0004-1 kind=battle size=1 bases=4 teams=0101"`:
  the log says "Skirmish: 259 places a command post fits" and four "Skirmish: base N, side ..." lines; four bases
  stand apart on the land (yours and three of the computer's, each in its colour), each army round its own base;
  the side across from you is your ally. The Skirmish menu's More choices page has "Sides: ..." stepping through
  the layouts.
- [ ] (round 553) `WoWEngine <game> --skirmish "v2 seed=4F2A-91C3-0004-1 kind=battle size=1 defends=1 sides=3 teams=010"`:
  the log says "Skirmish: the teams (teams=010)"; the third side's units (in their turned colour) are light blue on
  the minimap, never under the fog, fight alongside you, and the battle ends when the other side's gone.
  `sides=4 teams=0101` is two against two; `sides=3` alone shows a magenta third side on the minimap.
- [ ] (round 552) `WoWEngine <game> --skirmish "v2 seed=4F2A-91C3-0004-1 kind=battle size=1 defends=1 sides=3"`:
  the log says "Skirmish: 3 sides on the battle map" and each added group "Deploy: side 2's group ... comes in";
  the attackers come in two bodies, one in its faction's colours and one turned (pale magenta Martians), and they
  fight each other as well as you. The same line without sides=3 plays as it always did.
- [ ] (round 551) Play a battle skirmish, then `WoWEngine --replay <game>/SaveGame/Skirmish.rec`: the war map's calendar
  (the clock or the globe, whole) is at the top right with its slider; 4 (or a press on the slider) plays it faster, a left or right click elsewhere back to
  normal; the log's "Replay: every checksum agrees" still comes. F9 hides the group icons, minimap and slider, F9
  again shows them. With [Modern] "Watch in 3D" = 3 the replay (and a demo battle) opens in 3D from above, following
  the fighting; Escape back. "Hide the HUD" = 1: the replay starts with the HUD hidden.
- [ ] (round 550) With [Modern] "Walk about" = 1, Shift+F8 on a battle, P, select a construction vehicle, hold the
  right button on the 3D view: the battle's menu opens at the mouse; Build, pick a building: a green or red footprint
  on the 3D ground follows the mouse, a click places it. Ride the construction vehicle (R), hold the right button: its
  menu; Build: the footprint is where the sight is, a click places it. The Command Post from any side: one bunker,
  one tower, four sandbag corners (no second roof).
- [ ] (round 549) With [Modern] "Walk about" = 1, Shift+F8 on a battle, P: the group icons and minimap are over
  the view; a click on the minimap takes the view there. Select a tank, R: the view is from the tank; Up drives it on,
  Left / Right turn it, Down stops it, Space fires; R gets out. On the Martian side (faction=1), riding a tripod
  shows the green Martian HUD frame; H changes its corners (9 ways: by name, one piece in all four, turned), G its sight
  (a ring round the middle, doubled, the cross); V third person, the unit seen from behind, Page Up / Down nearer and farther.
- [ ] (round 548) With [Modern] "Walk about" = 1, Shift+F8 on a battle, then Q / E round to the far side: the
  buildings are open from behind (round 550: the mirroring taken out); L tints the pictures red and lists the pictures in
  WoWEngine.log. P: the battle runs, things move and fire, the bursts and smoke see-through; click a unit, it's
  marked, click the ground, it goes there. C: the camera follows the fighting. F8 back to the battle.
- [ ] (round 547) With [Modern] "Walk about" = 1, F8 on a battle: the view starts as the battle looks and glides
  into the view from above; the buildings and houses are solid models (open at the back when turned), trees still
  pictures; V glides to the ground and back; Home glides back to the game's angle; F8 glides back and the battle is
  centred where you were looking. A building's OBJ from `wowdump --obj`, changed and put beside its picture in a
  texture pack (Enhanced assets on), is drawn changed; WoWEngine.log names it.
- [ ] (round 546) With [Modern] "Walk about" = 1, F8 and Shift+F8 on a battle with tanks, guns and tripods: each is
  its own 3D model, solid from every side as you walk round it, coloured as in the battle (each side's tint too);
  "Walk about drawing" = 1 brings back round 545's pictures.
- [ ] (round 545) With [Modern] "Walk about" = 1, F8 and Shift+F8 on a battle: the ground smooth, buildings, trees
  and machines clean upright pictures facing you as you turn, no jagged edges, no black wire streaks; "Walk about
  drawing" = 0 brings back the old cut-outs.
- [ ] (round 544) With [Modern] "Walk about" = 1, Shift+F8 on a battle: the view from above looks like the battle's
  own; arrows pan, Ctrl+Left / Right and Q / E turn round, Ctrl+Up / Down tilt, the wheel comes closer, Home goes
  back, V walks and V again rises, F8 returns to the battle unchanged. F8 alone still walks, the HQ standing on its
  ground.
- [ ] (round 543) Phase 3 as a whole: a Multiverse earth with Layered war map 2 on both sides and Rivers on made
  earths 3000, played as Humans and as Martians: the map painted from its hills, the tints, highlights and frontiers
  as on the original's; the same in French, German, Italian and Spanish.
- [ ] (round 542) With a real earth whose folder has `<name>.water.asc` and `<name>.regions.asc` beside
  `<name>.asc`: its lakes are water on the war map, and the sectors' borders run along the regions'.
- [ ] (round 541) Skirmish, "lands=4" on sectors 4 and 8: more farms and villages in the fields than on lands=3, each
  whole; no black squares anywhere on the map.
- [ ] (round 540) Skirmish, "lands=2" on sector 4: the pale crags in the top left on a ridge, as on the original's map.
- [ ] (round 539) Skirmish, "lands=3" on a town sector (4, 6, 8, 11, 15): the towns elsewhere than on lands=2, whole
  (houses, lamps, streets), their edges blending into the fields; nothing in the water; both sides' bases where
  they were; another seed, other places.
- [ ] (round 538) `wowdump --catalogue <game folder>` on the owner's copy: docs/CATALOGUE.md's counts match (959
  buildings in sector 30, street lamps in sectors 4, 6, 8, 11, 15 and 30). The seed keys' help for `sectors` reads 2-50.
- [ ] (round 537) Skirmish, "lands=2" on sector 26: the watermill by the river; no dark squares on the banks; vehicles
  reach every part of the land the original lets them reach.
- [ ] (round 536) Skirmish battles with "lands=2" on a town sector (6, 8, 19, 30): streets, houses, lamps and fences
  where the original has them, on flat ground, the new hills round them; the log line's "left out" near 0; vehicles
  drive up and down every slope.
- [ ] (round 535) Skirmish battles with "lands=2" on a few sectors: the ground as the original's (its roads, fields,
  river banks where they were) shaded by different hills; no squares; banks sloping to the water; no new lakes over
  the base.
- [ ] (round 534) Skirmish, a battle with "lands=2": trees and houses on the made hills (lands=1 has none); none in
  water or on cliffs; the log line "scenery on its made land: N kept, N moved, N left out"; the earth editor's Battle
  maps row steps original, made, made with scenery.
- [ ] (round 533) Martians, Layered war map, Martians=2, Martian map weather=100, Martian map weather moving=1; a
  Multiverse game: thin cloud drifts slowly over the sea (fainter over the land); =0: still, as round 531; on the
  Humans' side or the original's earth: nothing moves.
- [ ] (round 532) An .asc of Iceland (lon -26 to -11, lat 62 to 67.5) as Multiverse\Real\iceland.asc; Skirmish with
  "real=iceland realat=-18.8:64.9": Iceland in the middle of the map; Human map grid=1: the meridians closer than the
  parallels (as at 65 north); realscale=50: half the size; no rectangle on the sea where the file ends.
- [ ] (round 531) Layered war map, Martians=2, Martian map weather=100: a made earth's Martian sea has swirls of
  lavender cloud and orange haze along the edges, wisps over the land; 200 stronger; 0 none; the same seed the same.
- [ ] (round 530) An ESRI ASCII grid of the British Isles (e.g. gdal_translate -of AAIGrid from SRTM / ETOPO / GEBCO,
  about lon -11 to 3, lat 49.5 to 60) as Multiverse\Real\uk.asc; Skirmish with "real=uk": the war map's coasts as the
  original's, Kent and the Channel where the original has them, the mini-map Britain; a missing file is logged and
  the usual made earth comes.
- [ ] (round 529) Layered war map, Humans=2, Human map grid=1: a made earth's sea has faint lines a degree apart
  (about 145 pixels across, 274 down at 1:1), none on land; Human map grid folds=0: straight; Human map paper rows=1:
  the sea's rows alternate.
- [ ] (round 528) Colours, Text colours: move Headings; the row changes colour as it moves; Previous Menu: the
  Colours page's heading in the new colour. Showing steps menus, messages, briefing, research; The original's text
  colours puts them back. Colours, Made earths' look: Light and shade 0 then a made earth (Layered 2): flat.
- [ ] (round 527) Earth editor on a made earth, Layered war map Humans=2: T paints a green circle at the mouse with
  the hills still shaded; Shift+T then T: sand; Backspace takes it back; save, reload: the circles are there (tint= in
  the line); with Layered war map=0 T says the colours only show at 2.
- [ ] (round 526) As round 524 with Relief light=200 (stronger hills), 0 (flat); Relief dither=0 (steps); a
  Multiverse\Colours\Humans.txt with "plains #5E8A3C": greener lowland; a bad line is logged and the rest applies.
- [ ] (round 525) As round 524, Rivers on made earths=3000: rivers from the high ground to the coasts, wider
  downstream, none stopping inland; 1000 more of them, 0 none.
- [ ] (round 524) [Modern] Layered war map, Humans=2 and Martians=2, a Multiverse game: the war map's land shaded by
  its hills, light shallows by the coasts, no seams; the sector tints, the selected sector's light and the frontier
  drawn over it as ever; the mini-map the same picture small.
- [ ] (round 522) [Editor] State browser=1, the war map editor, E on a sector: Game state lists the sections with
  counts; the economy shows six kinds and the efficiency; game, day, +10 moves the date by ten days and the game
  opens again with it; Undo puts it back; Previous Menu goes back a step each time.
- [ ] (round 521) `--state <save> research.HRSH`: the current item and every item's state and hours; set an
  available item's state to 2 into a new save and load it: the research screen shows it done.
- [ ] (round 520) `WoWEngine --state Human.000 sector.3`: sector 3's owner and objects with their units; `--set
  game.year=1899 --set sector.3.owner=0 --out test.sav`, then load test.sav (renamed Human.001) in WoW Engine and
  WoW.exe: the date and London's owner changed, nothing else.
- [ ] (round 519) [Modern] "Sort saves"=1 with saves of different dates: Resume Campaign lists the latest game date
  first; =2 the regular saves, then the civil war's, each newest first; =0 (or unset) by slot as before. The same
  in the Custom Campaigns' and the Multiverse's Load menus.
- [ ] (round 518) `WoWEngine --scan-saves SaveGame` and `GameSave`: each save under its game / campaign / earth,
  sorted by date; `--fix` on a copy of an old save: "<save>.old" beside it, the save still loads, a second --fix
  says nothing.
- [ ] (round 517) `WoWEngine --check-save Human.000`: a "blocks:" line, every block v1, nothing past the original's;
  a save with a group made 12 in the war map editor (+): "a group's battle units 12 (v1, past the original's 5)".
- [ ] (round 516) `wowdump --limits <game folder>`: four lines, unit types, text lines and sounds "full to its last
  id", AI types up to 630; a mod's OBJ.ojd with a type past 1008 says PAST and the command fails.
- [ ] (round 515) `wowdump --icon-frames OBJ.ojd` (the developer tools build): both files listed, 300 frames each, the
  Martian file's leftovers 0-11, 13-23, 27-36, 71-94, 96-97, 125-127, 131-133; dump one (wowdump --sprite) to see.
- [ ] (round 514) [Editor] Build lists in the editor=1, Scenery in the Build Lists=1, icons made (--make-icons): in the
  battle map editor a Construction Vehicle's Build List, scrolled to its end, shows the scenery with icons; one picked
  follows the mouse as its own model, green on ground, red on water; each click sets one down; the right button stops.
  Saved with the sector; U's every-type list in the same order.
- [ ] (round 513) [Modern] Both sides' Build Lists=1: a Martian factory's Build List, scrolled down, ends with the
  Human vehicles, grey and greyed (no time under them, a click does nothing). =2: they have their days and can be
  ordered; one finished is your counter in that sector. The computer's lists are unchanged; =0 as the original.
- [ ] (round 512) Run `WoWEngine --make-icons`: Icons/Made holds hu-cnt48_type_NNNN.png and ma-cnt48_type_NNNN.png
  (349 each) and the two _sheet.png; each a recognisable house, lamp, tree or rock on its side's backing.
- [ ] (round 511) Skirmish, war map, More choices: Humans' home and Martians' home step through the sectors, never
  the same one; the preview's white dots follow. Start: the war map opens on your home, the capital's HQ there (the
  log: "sector N is the ...' home, its capital's HQ"), London or the Grampians an ordinary command post. Save, quit,
  load: the homes stay. A battle in either home has its HQ standing on dry ground.
- [ ] (round 510) With [Modern] Map preview=1, the Skirmish menu shows the earth at its left: a random campaign in green,
  red and grey with the homes dotted and the shares bar; Start makes the same owners (count them on the war map's
  mini-map); changing Britain's balance, Neutral sectors or New seed changes the preview. A battle shows its sector
  and the attackers' one. A Multiverse earth appears after a moment. Off (the default), no preview.
- [ ] (round 509) A war map skirmish's More choices shows Neutral sectors: as the balance gives; each click steps none,
  10%, 25%, 50%, 75%, all but the homes, and back. With none every sector is held; with all but the homes only the
  two homes are; the log's "Skirmish campaign: ... no one's" count matches. The same seed with the row on as the
  balance gives makes the same war map as before.
- [ ] (round 508) A text file of two battle seed lines in SaveGame\Chains shows under Ctrl+L, Seed chains; choosing it
  starts the first; the result offers Next in the chain (2/2), focused; after the second, The chain is done with the
  tally; Again stays in the chain, A new seed leaves it; Add to my chain writes My chain.txt (each line once).
- [ ] (round 507) Ctrl+L on the Skirmish menu, its More choices, the earth editor, its Files and the campaign maker
  opens Saved seeds; each kept seed is listed once, newest first; picking one loads it (the Skirmish menu every choice,
  the earth editor its earth with Backspace undoing it, the campaign maker its code); Previous Menu goes back.
- [ ] (round 506) [Editor] Full window=1 at a large window: the earth editor's earth fills the room beside the menu
  (mirrored: the menu on the left), clicks on the earth pick the right sector; the AI editor's type list and the save
  editor's list show more rows a page; clicks land on the rows; off, every editor is as before.
- [ ] (round 505) A mod's layout.txt (e.g. `war map panel -40 0`) and [Layout] in the ini move the pieces; the
  ini wins; pieces stay on the screen at any window size; clicks on moved buttons and minimaps land.
- [ ] (round 504) Modern Options' Menu layout slider: from the next menu opened, mirrored swaps the columns, flipped
  puts the heading at the foot (Up and Down follow); clicks, sliders and checkboxes still work; original unchanged.
- [ ] (round 503) With [Editor] Mirror layout=1 the earth editor's menu is on the left and the earth on the right
  (clicks on the earth and the rows still land); Flip layout=1 puts its text above the earth and Reshape by points'
  help at the top (drag, add and cut still land where shown).
- [ ] (round 502) Modern Options' HUD layout slider: on the war map (Humans and Martians) and in battle, mirrored,
  flipped and both move the panel, calendar, minimap and icons; their buttons, the minimap's clicks and the speed
  slider still work where they now are; original is unchanged.
- [ ] (round 501) With [Editor] Theme=1 the Editors list (from the drawing's Editors button, or Ctrl+F1-F10's list) shows
  the sepia tripod title picture with the Rage logo bottom left, Humans and Martians; Theme=0 shows the menus' backdrop.
- [ ] (round 500) In Reshape by points, Shift + a right click (or the Menu key) opens the ten plates; Add, Cut and
  Merge act on the point or sector where the menu was opened; Undo, Larger, A new seed, Side, Reset and Back as their
  keys; a right click, Escape or a click off the plates shuts it.
- [ ] (round 499) In the drawing, Shift + a right click (or the Menu key) opens the ten popup plates at the mouse;
  hover lights a plate and names it; a click on Add sector or Remove switches tool (Remove shows the second page);
  Make, View, Whole map, Reshape, Editors, Back and Undo do as their buttons; a right click, Escape or a click off
  the plates shuts it; a plain right click still takes a colour.
- [ ] (round 498) With [Editor] Theme = 1 the earth editor's preview sits on the darkened backdrop in a brass (Humans)
  or red (Martians) frame, a red warning line still red; Reshape by points the same, T there switching it (and the
  drawing's with it, one setting).

### 3. War map editor (Ctrl+F3)

- [ ] Turned on from the war map's menu (Escape) or Options, Editor; off again the same way. The foot of the map says
  who's being ordered. Not offered in skirmishes or network matches.
- [ ] Menu rows: The other side (the computer plays it / yours too); Undo the last edit; Edit the game; Save as a
  campaign.
- [ ] Keys: B the buildings menu of the side being ordered *[Keys]*; E the selected sector's Edit sector *[Keys]*
  (round 494); Ctrl+Z undoes the last edit; with counters selected,
  = and - make each group one larger or smaller (the message says if it's past the original's most); Escape drops
  carried counters or a held building; Ctrl+F4 the selected sector's battle map. The war map's own keys still work.
- [ ] Buildings menu: a row a building (Matter Transfer Station red) takes it in hand; a click on a sector places it on
  a free site ("No free preset slots available, ..." when none); Shift+click keeps it in hand; right click or Escape lets
  it go.
- [ ] Edit sector (hold the right button on a sector, or E with it selected): Held by (Humans, Martians, no one); a made earth's
  Make it the Humans' / Martians' home; each object (one more, one fewer, Remove); Add (a unit, construction or resource
  of either side, then its type).
- [ ] Mouse only: Ctrl+drag a counter to another sector ("n counter(s) moved to ..."; refused where there's no room or
  for boats inland); a second press on a travelling counter brings it in at once; a quick right click calls it back; the
  wheel moves it along its route.
- [ ] Edit the game: the date a day or a month on; each side's research (a row done at a press; Everything done).
- [ ] Save as a campaign: a name and an author typed, Save it (Campaigns\<name>); Save a copy for the original game says
  first what it changes, if anything, then writes For the original\<file>.
- [ ] Reshape by points (the drawing's button): drag a sector's point, drag a border, the wheel grows a sector (Shift:
  its whole side); keys A add, Delete or X cut, = - larger smaller, ] [ wider narrower, E border rougher (Shift
  smoother), F the fractal along it (Shift none), W paint sea (Shift land), M merge, J jelly, L pull from the land, H the
  other side's look, R reset, N new seed, Backspace undo, Escape back. All but X, the keypad's + - and Escape are in
  [Keys]' War map editor page.

### 4. Battle map editor (Ctrl+F4)

- [ ] Ground, under the mouse *[Keys]*: Page Up raise, Page Down lower, End flatten, W water (again: land), P a pod
  lands, F the fractal stamped up (Shift+F cut down), G the next fractal (Shift+G the one before), C lays the clone brush
  (Shift+C picks it up); Ctrl+Z undoes (a drag first if it came after), Ctrl+R puts the ground back as it was.
- [ ] Units: U or N the place menu at the mouse *[Keys]*; Delete takes the selected off quietly; Insert moves them to
  the mouse, keeping their places; B the selected builder's Build List (its pod item lands a pod).
- [ ] Panels over the held battle *[Keys]*: E Unit records, A AI tables, T Texts. Space pauses (orders wait), O the path
  nodes, I the build sites.
- [ ] With walk-about on (F8): W, Page Up / Down, Delete and the rest walk, not edit (round 494's fix).
- [ ] Mouse only: Ctrl+drag a vehicle (its selection or group), a building or scenery; Ctrl+Shift+drag one vehicle out of
  its group or into another; a right press while dragging puts everything back; Ctrl+Z undoes a drag.
- [ ] [Editor] Place by hologram = 1: the picked unit follows the mouse, a click sets it down, a right click cancels it,
  Escape sets it where U was pressed.
- [ ] (round 497) [Modern] Placement hologram = 1, in play: a building chosen from a Build List shows as its own model,
  light green inside the green outline where it can go, red where it can't; a building type none of whose kind is on
  the map, and the fences, walls and military bridge, show the outline alone. Off (the default): the outline alone, as
  the original's. Headless: `WOWENGINE_PLACE=<tick>,<type>` starts the placement at that tick.
- [ ] Place menu: the side's units (Martians: a pod first), More of them, the other side, constructions, Everything else
  (scenery on this map / every scenery type, Ten pages on).
- [ ] Unit records: a type, its six sliders (10-300%) changing the battle at once; Put back as the game's; Save as a mod.
- [ ] AI tables: the tweaks (two pages), a type's strength; Put all back; Save as a mod; AI editor (Ctrl+F7).
- [ ] Texts: ten a page, a type's four texts, a text typed (it changes at once); Put back; Save as a mod.

### 5. Save editor (Ctrl+F5)

- [ ] Make a campaign; Earth editor (Back returns); A new Human save / A new Martian save (opened in the editor; every
  slot taken: says so); a row a save of either side (civil war, custom, multiplayer, Multiverse in red) opened in the
  editor; More saves; Back.

### 6. Make a campaign (Ctrl+F6)

- [ ] From the Humans' / Martians' start; the seed field (a typed code becomes the seed); New seed; A random map, as the
  Humans / Martians ("Random campaign: <code>" on the map). Back to the save editor.

### 7. AI editor (Ctrl+F7)

- [ ] How AI.ojd is read (six pages, Next); Unit types (a type's Class 1-7 and Strength, its OBJ.ojd link, Take this type
  out; Add a type the file hasn't); Build sites for each side (a sector's sites, a site's type and points, fences' two
  ends, Add a site, Take this site out).
- [ ] Level (kept to the original / the engine's own, red); Check it; Use it in this game now; Save as a mod; Put it in
  the game's folder (refused with problems at the original's level; first says what it replaces, again writes, the
  game's own kept as AI.ojd.original); Undo the last change; Start again from the file.
- [ ] A value past the level: "... is past the limits kept to; not changed."

### 8-10. Text, Object and Sound editors (Ctrl+F8, F9, F10)

- [ ] How it's read (two pages); the lists (Texts by number; Unit types and buildings, Graphics ids, Sectors, Times of
  day, Arrow types, Records that set what follows; Sounds by number), More of them, Go to number.
- [ ] A group's links: a text's sound (Play it), the units that use it; a sound's texts; a unit's text and its AI.ojd
  entry (Ctrl+F7). Each link opens the other editor's page; Back to the list walks back through them.
- [ ] A record: its fields typed (a bad value or one past the level: not changed, saying why), its links, Copy this
  record, Take this record out; Add a record (Which opcode?).
- [ ] Check it and save it: the level, the check, Save as a mod, Put it in the game's folder (warns first what it
  replaces), Undo the last change, Start again from the file.
- [ ] While a replay plays, every editor's save is refused.

Noted from the code while writing these (round 494): Edit sector was reached only by holding the right button on a
sector (now E as well); with walk-about on in the battle map editor, W and Page Up / Down edited the ground (now they
walk); the [Keys] War map editor page is Reshape by points' (the in-game war map editor's only changeable key is B,
on the War map page); in the battle map editor Page Up / Page Down raise and lower the ground rather than scroll.

## The hooks' commands (update 316, docs/HOOKS.md)

Tried here: `--hooks`; `--check-save` on the start files (as they are), a civil war save (engine only) and a slot
past five (renamed); `--padmap`, `--export-canonical` and `--expand-canonical` on Dat.wow, MAPS.WoW and Human.000
(each back identical); `tools/seed_sweep.py` twice over 4 seeds (alike). To see: the commands on Windows (the
program is a window program: whether its printed lines reach the command prompt there), and `--check-save` on the
owner's own saves, edited ones with more units to an object among them; whether the original game loads a save
the check says it does.

## The review (update 311)

Five agents reviewed the code, the network game, the docs, duplication and the hooks for Sieve and ALTEngine.
Fixed: a battle Build List cancel in a match carried out differently on the two machines (one killed the unit on
the battle map, the other took it off the war map: the window open on one only decided it); in the editor, a
battle's orders for the side H switched to were dropped; a replay went wrong after a selection of part of a group
(the new group wasn't in the record: now a group made by a selection is an order of its own, as in a match);
Auto Resolve and Return now recorded and replayed at their tick; a random campaign's or skirmish's state carried
into another game; the seed shown wasn't always the seed played; out-of-range ini values; a seed code with two
spellings; research already done or obsolete marked done again. Tried: a recorded battle with a drag selection,
orders and Auto Resolve replays with every checksum agreeing and the same result. To see in play: an editor battle
with orders to both sides, and a match battle's Build List cancel on both machines.

## The editor (update 310, docs/SKIRMISH.md "The editor")

Tried headless: the editor turned on from the war map's menu, H switching the war map to the Martians (their home,
counters and colours), H doing nothing with the editor off, the save editor listing and opening a civil war save.
To see in play: a battle in the editor (both sides' groups by H, no battle AI in hotseat), the computer-plays toggle,
a multiplayer save opened, edited and then played as a match again, and the .rules file beside saves. Also: a civil
war match's battles after research differs (the research-by-side fix).

## Skirmishes (update 309, docs/SKIRMISH.md)

Tried headless: one battle from several seeds (bases from outpost to an 86-building fortress, both sides, dawn and
night); the result, the history line and Again; a seed run twice alike (49 checksums); a battle with orders and its
replay alike; 256 units to an object; a random campaign made, saved, and run on. To see in play:
- whether the bases and forces feel right for each size and generation (the budgets are the engine's own guess:
  80 / 200 / 400 build days);
- the attackers' entry: they come in by the edge of the sector they're drawn from, as an invasion's, but some
  sectors' edges are close to the base;
- a random campaign played for a while: the war map AI's response to a map it didn't build, pods, the research
  levels;
- the menu at the larger screen sizes, and in the other languages (its texts are in all five).

## Questions from players (update 302)

- **Fog of war won't turn off**: `[BattleMap] EnableFogOfWar=0` does turn it off (or the datsun cheat); in the
  documented ini every setting is a commented example, and a line still starting with `;` does nothing (the
  section's description says so now). What looks like fog on a new campaign's battle maps is the night: the
  campaign starts at midnight and the battle map is lit for the war map's hour. The curtains cheat with
  `[Game] Time Of Day=12` (uncommented) lights every battle map at noon (tried: both work).
- **Building on steeper slopes** (update 304): `[Tweak] "Max Slope For Building On"` (6) is the game's setting for
  it, and the engine wasn't reading it (nor two others: docs/review/SETTINGS.md); it is now, and it's in the
  documented ini. Oxford's map: 687 of 1089 squares buildable at 6, 777 at 10 or more (the rest water, no-build or
  impassable ground, whatever the slope).
- **Units back at the start of the map**: fixed (MODERN.md "Units stay where the battle left them").
- **The slow construction vehicle** (update 306): checked against the listing. Its speed (its type's base speed
  at +0x54, the slope table filled from +0xB4, the ground's cost) is worked out as the original does it. Oxford's
  ground round the Command Post costs 56 to 336 against the divisor of 25, so the vehicle crawls there in the
  original too. Not changed.
- **Red placements round the Oxford HQ** (update 306): the placement test is the original's: no-build or
  impassable ground, a slope over `Max Slope For Building On`, or ground already taken (objects, the vehicles'
  footprints, mines and fence posts) shows red. Round the HQ, 29 of the 650 nearest squares are steeper than 6,
  and the HQ's own parts and the scenery next to it take more. Nothing found that the original allows and the
  engine refuses; a screenshot of the same spot in the original would settle it.

## The agents' review (update 300)

Four pairs of agents (docs/PLAYTEST.md), 50 to 100 turns each: building and visits (Humans host), battles
(Martians host), the clock, questions and screens (Humans host), and a Human civil war. Three pairs stayed in step
throughout; the battles pair's every battle went out of step. Fixed after it:
- **Battles out of step** (the battles pair, all four battles): a selection that wasn't one whole group (Shift
  adding a group, one unit picked out of its group) made it a group of its own at once, on the selecting player's
  machine only, and every order after named group numbers the other machine didn't have. In a match the new group
  is now made by a command on both machines at the same tick (`BattleGroup`), and orders name the units, their
  groups found as they're carried out. Single player is as before. Found by replaying the pair's recorded turns
  (the same seed): out of step at the first battle's tick 30 until the change; with it, a battle of selections,
  Shift-merges, single units picked out, moves and popups ran 690 ticks in step. Also: such a group was made the
  host's side whatever its units' (`AddGroup(true)`).
- Questions: "Asked the other player." comes from the match once a question is really asked (a P while the other
  player's question waited said "asked" and "answer theirs first" together); a player's second question while
  their first waits is refused and they're told (EngineText 1578) (the clock pair: the host's pause replaced its own
  speed question, the other player's box went on showing the speed, and Enter there answered the pause); Y and N
  answer the box at the bottom too, as the state file said they did.
- After a recovery the joining player keeps their own view: where the map was, its view, and their messages (the
  host's came with its save: the Humans saw "Battle in Sector 4").
- (update 301) "Undefended Sector Lost" or "... captured" went by the host's side: the civil war's joining player
  was told "captured" when they lost Northumberland, the Martians "Lost" when their pod took Sector 9. It goes by
  the side looking now (`Mine`). The battle's state file listed the other side's units hidden in the fog; it
  lists only those seen.
- Agent mode: `=text` types spaces, capitals and digits (chat came through as one word); the guide's gaps (event
  boxes holding the keyboard, the command building a move needs, the war map minimap's click, own scripts kept in
  one's own folder).

Seen, not yet looked at:
- A construction cancelled from the battle's Build List queue slot may still have counted: two Rapid Heat Rays
  placed, one cancelled, the war map's count went from 6 to 8 (build pair, join turns 53-55). *Found* (update
  307): on a look at a sector, the cancel was carried out on the war map, but only the other player's game took
  the construction out of the sector; the looking player's, its Build List being the battle's, left it for a
  battle to kill and nothing did. The two games went out of step there too. Now both take it out, and it goes
  off the looking player's battle map. *Provisional*: not yet seen in a match.
- Building placement red over much open ground near the Command Post (Lake District: no green found); compare with
  the original.
- A factory order that did nothing with no note (probably the cost; nothing greyed). *Looked at* (update 307): a
  vehicle is refused without a word when its sector has no room for it (0x4603B0, the original's way). What the
  original checks is whether the factory's owner is a player rather than the computer; the engine asked which
  side it was, so in a match the joining player's vehicles were never refused for room and the host's were. Both
  are now, at the order and as a repeat comes round.
- No battle result on the war map after an Auto Resolve or a battle settled by a recovery (who took the sector).
- The match ending reads "Connection reset by peer" when the other player simply leaves. *Fixed* (update 307):
  the leaving player's message is read even when the close comes on its heels, and a reset reads "the other side
  closed the connection".
- (update 307) A question arriving while the player had a popup open or a drag under way took the mouse, and the
  popup's item or the drag was lost: the box now waits for the popup to close or the drag to end (the question is
  on the line at the top meanwhile, and Y / N answer it).
- A queue slot's finishing time ("00am 1 Oct") clipped on its left, drawn over the Build List's frame. *Fixed*
  (update 408): it's measured and moved right just enough to start inside the queue panel.
- Battles weren't fought to the end on the map by any pair (the battles pair's all broke first): to try again now.

## The agents' pilot match (update 299)

Two agents played a network match (docs/PLAYTEST.md), 46 turns each, Humans hosting against Martians: moves, the
clock's questions both ways (accepted, declined), a pause, View map and building on both sides, a pod's battle
taken to Auto Resolve. The two games stayed in step throughout (all 1381 ticks' checksums alike). Fixed after it:
- a counter emptied by a battle stayed drawn (a Martian Scout standing on in the Humans' sector after the Auto
  Resolve, on its player's map only): `FreeCounter` hides it now;
- "View map" named the sector under the mouse but opened the selected one ("View map (Sector 7)" opened Sector 4):
  it names the one it opens;
- Battle Options on a visit offered Auto Resolve Battle with no battle on: its bottom button is Return to Warmap
  there;
- two questions crossing: the later took the earlier's place, whose asker never heard; now a question while the
  other player's waits isn't asked, and its asker is told (EngineText 1577); a speed asked by a digit notes
  "Asked the other player." as the others do;
- agent mode: notes kept until the next turn (they went by the screen's updates, which race on while a game waits
  for the other), the question, the battle's Build List and menus' buttons in the state file, keys not understood
  reported.

Seen, not yet looked at (to check by hand):
- the "Paused" line runs into the calendar at 640 x 480 (host step 16);
- a new construction's finishing time ("04pm 2 Oct") drawn over the war map's Build List (host step 25) (the same label; *fixed*, update 408);
- armoured lorries near the Command Post barely moved for about 60 ticks after a move order though a route was
  found (host turns 35-40), on a night map;
- no group icons seen along the top of the battle map in the pod's battle (night; join steps 36-40);
- after the Auto Resolve, no message on the war map of who took the sector.

## Modern options and files (updates 240-247)

- **PNG sprite overrides** (OVERRIDE.md, README-OVERRIDE.txt). The shading: a PNG is drawn in full colour where the
  game draws the sprite as it is, and matched to the sprite's colours where the game shades or fades it. If
  colours go wrong in the second case (a fading menu, a shaded battle map sprite), the matching may need reworking
  (`textures::Indices` against the sprite's level 0, `Resources::ApplyPngOverride`). Try a menu button, a
  background, a war map counter and a battle map icon, each at 1x and at 2x or 4x.
- **Texture packs** (TEXTURES.md, README-TEXTURE-PACKS.txt): a reworked unit and building through a whole day on the
  battle map (the shading as the light changes); a civil war's other side from `civilwar/`.
- **Unlimited building** (MODERN.md "Modern Gameplay"): more than 12 turret emplacements and more than 20 of one
  unit type in a sector; a factory finishing vehicles in a sector that holds "Max units in sector" already; that
  moving a group into such a sector is still refused; that the computer player keeps the limits; one command
  building per sector.
- **The `.mp4` movies on Linux and macOS** (249; MODERN.md "The movies"): the owner's `.mp4`s with ffmpeg
  installed, on Linux and on a Mac (started from the Finder too); without ffmpeg, the `.smk`s.
- **Bridges stay broken** (249; MODERN.md): a bridge destroyed in a battle, the sector left and fought in again
  (the bridge still down, units going round); a construction vehicle in the sector rebuilding it (the flags at its
  ends) and the bridge back after; a save with a broken bridge passed on with its `.bridges` file.
- **Full control on bridges** (the same, "Bridge control"): a Human vehicle attacked while crossing a bridge returns
  fire; Force Fire given to one on a bridge; with the option off, neither (the original). The new orders were seen
  working headless (249).
- **Custom campaigns** (CUSTOM.md, README-CUSTOM-CAMPAIGNS.txt): each example played for a while; a definition with
  its own start file in the main folder's Campaigns; a Custom.nnn save copied to another install and loaded there;
  a Martian custom campaign beside a Human one (each listed only in its side's game, neither replacing the other's
  save).
- **Unit models** (248; MODELS.md, README-TEXTURE-PACKS.txt "Models"): a model made in a 3D tool (Blender) as OBJ
  and as glTF, with new shapes for some parts, in a battle; an animated unit (a walker) with a changed part; a gun's
  part changed, checking it still fires from its muzzle.
- **The documented WoWRevived.ini** (248; MODERN.md): WoWLauncher on an existing install (every setting documented,
  nothing changed); the old WoWRevived launcher saving a setting after (the comments kept: its C# side wasn't built
  here); an uncommented example taking effect.
- **WoWViewer's sounds** (248): playing, exporting and replacing a stereo sound (a briefing) and a mono one; SFX.ojd
  found beside the game's folder (not built here).
- **Menus**: Modern Gameplay from Game Options and from the war map's menu; Custom Campaigns and its load menu; at
  the larger menu scales.

## A tester's report (update 253)

- **Defence counters** (WARMAP.md "Counters"): turrets, mines and fences built during a game share one counter a
  type and sector with a number, as the ones the start file has do ("2/3" while one is going up).
- **The Build List in a battle** (BATTLEMAP.md): it closes when the construction vehicle is deselected (a click on
  open ground, another unit selected), not while placing; it opens centred down the screen at large resolutions.
  Not tried headless (no scripted battle with a construction vehicle).
- **The research screens**: each page's picture behind its texts, on both sides (missing since update 181; seen
  headless, Martian at 640 x 480 and 1920 x 1080, Human at 640 x 480).

## Multiplayer: the first match's reports (update 289)

- The joining player sending units: no "out of step", the units arriving, "Unit/s arrived" only for the player
  whose units they are; the host not seeing the joining player's route arrows (nor the other way round) without
  intel; the joining player selecting their own sectors and getting the popup (Build List, View map when paused).
- Pods landing in a long match.
- Speed: under "either player's" (the default) a speed change by either player goes for both at once, with no
  question; "agreed" asks.

## Multiplayer: questions in the game's box (update 285)

- With Pause (or Speed) set to agreed: a pause asked by one player opens in the other's box at the bottom, on the
  war map and in a battle (Return to Warmap, Auto Resolve). Its button or Enter accepts, Escape declines; with a
  menu open it's a line at the top answered with Y, N or Escape. Tried headless: declined with Escape and accepted
  with Enter on the war map, Auto Resolve accepted with Enter in a battle.

## Multiplayer: sides and custom campaigns (update 284)

- Host Game: Campaign cycles through a new campaign, the civil war and your side's custom campaigns; a civil war
  shows Side below it. The joining player's screen names both sides; each player's war map opens on their own
  home with their own counters.
- A custom campaign the other player also has in Campaigns: its movies and reskins on both.

## Multiplayer: visits, the recovery (update 283)

- Pause a match (either pause option), then "View map" on one of your sectors: its battle map, "Paused" at the
  top; build there with a construction vehicle (not tried headless: no start puts one on a sector's battle map
  that a script can reach). The other player: "The other player is on a battle map", and Pause / Resume, the
  speed digits and the clock refused with a note. Leave it (Return to Warmap): the building is on the war map for
  both, and resuming works.
- The clock: under "either player's" or "the host's" speed, clicks on the map and the popup no longer stop it.
- "The two games are out of step" shouldn't show; if it does, the match should go on from the host's war map
  (both players told). Developers: `WOWENGINE_FORCE_DESYNC=n` on the joining player's engine puts it out of step at
  tick n (tried on the war map and in a battle: both go on in step); the script's `pause` key pauses.

## Multiplayer (update 282)

Two computers (or two copies of the game on one, each with its own game folder, as below), one started as the
Humans and one as the Martians: readme/README-MULTIPLAYER.txt says how to play. What to try, and say how it went:
- Host Game's options, the waiting screen's address, Join Game by address, by the LAN list, and through a relay
  (wowrelay, README-RELAY.txt) by its code; the joining player's screen of the host's match, and Accept.
- The joining side wrong (both started as the same faction): the message saying which side to start as.
- The war map on both: each player's own counters, fog, research and messages; orders carried out a moment after
  they're given; each speed option (the Original one's flashing calendar while one player waits); each pause
  option (the Pause key, Pause Match in the menus, the questions and Y / N).
- A battle: either player's Attack / Defend starting it for both, the briefings (both left before it starts), each
  commanding their own side, Return to Warmap and Auto Resolve asked and answered, the debriefings, the war map again.
- Chat (Enter on a map), a player leaving (the other told), a lost connection.
- Load Multiplayer Campaign on the host after a match was left.
- "The two games are out of step" should never show: if it does, both players' WoWEngine.log and saves, please.
- Headless (developers): `--host-match [port|relay]` and `--join-match <address or code>` start a match from the
  command line (the joining one accepted at once); the script's `netwait` waits for the match, `nett:n` until n
  ticks have run, single letters are keys; `--checksums` writes a line a tick ("N stage tick checksum") to compare;
  `WOWENGINE_MATCH_SEED` fixes the match's seed. Two game folders made with `cp -al` and their own SaveGame and
  WoWRevived.ini keep the two copies apart. A battle: a Martian host with `[Multiplayer] Skip briefings=1`,
  seed 12345, `netwait,nett:30,8,nett:200,click:320:445,nett:250,click:320:445,nett:3300` (the battle at tick 254).
  (Update 338: with `[Multiplayer] Speed control=1` in both folders, since the default became "agreed" and a script
  doesn't agree; sector 10's battle follows.)

## Multiplayer groundwork (update 279)

- The main menu's Multiplayer, under Custom Campaigns: its menu (Host Game, Join Game, Load Multiplayer Campaign),
  each saying it isn't ready yet.
- Nothing else should look or play differently: the smoke, glints and ground's dither now take their random numbers
  from a stream of their own, and the game's sines and cosines are the engine's own (the same to 16 places).
- GitHub's test run on Windows and macOS: "detmath: sine and cosine the same bits everywhere" passing there too.

## Buildings going up; civil war research (update 276)

- A building placed on the battle map, and one under construction in a saved sector: its model, its first parts
  only and the four flags; more of its parts in later battles as its construction goes on; whole once finished. A
  damaged building saved and fought again: without the parts it had lost.
- Z-Fighter's report: building close beside a building that's going up, where the original allows it.
- Civil wars, both sides: the encounter-gated research (Hover Bombs after Bombarding Machines, and the like) open
  once its own prerequisites are done, with no encounter needed.

## Campaign authors (update 272)

- Each shipped campaign's briefing headed "Designed by ..." in the game's language; Highlands Alone, Quiet Skies and
  Stranded (no briefing text) show a briefing of that line and Begin Campaign.

## Custom campaigns from the WotW Companion, narration, Auto Resolve (update 270)

- The 14 campaigns (the separate zip's Campaigns folder in the main folder): each listed for its side, started,
  its briefing read, and its war map as the scenario says. "Secondary Line Holds" is a repaired copy (it had been
  through a text-mode copy).
- Narration: the three with an `.mp3` read their briefing out as it's shown, at Master x Speech, and stop on Begin
  Campaign. Not heard headless (no sound device there).
- Auto Resolve Battle, Battle Options' bottom button: in a battle with both sides, the stronger side left (round 634: AI.ojd strength) takes
  the sector, the debriefing counting the other's objects; with only one side, as Return to Warmap.

## CD Music Volume (update 268)

- Sound Control's new slider under Master: the music (war map, battle map, menus, the CD player) quieter and louder
  as it moves, at once; Master still over it; kept in the ini; its name in each language's install.

## Fences under construction (update 267)

- A fence placed on the battle map (and one loaded unfinished): the first post standing and a flag at every other
  post's place along the line, as in the original; units walk through the flags; once finished (on the war map),
  the next battle has the whole fence. Not tried headless: a new game's construction vehicle has no fences yet.

## After the owner's first look at 265 (update 266)

- **Heat rays on the Human HQ**: Martian rays aimed at the HQ drawn over its corner sandbags, as in the original.
- **Building after a battle**: destroy an enemy HQ and leave the battle at once, before the rest of its base has
  finished exploding: the sector is yours on the war map and you can build there.
- **Enemy bases outlast their HQ** (Modern Gameplay): with it ticked, the enemy's other buildings stay after its HQ
  goes; the sector stays theirs until they're destroyed. Without it, the original.
- **Skip briefings** (Modern Gameplay): no Briefing on the way into a battle, no Debriefing on the way out; the
  result still announced on the war map, and the campaign saved.

## The testers' and the owner's reports (update 265)

- **Installer**: an Italian and a French install from their discs (the manual copied as `wotw-man-italian-v1.pdf` /
  `wotw-man-french-v1.pdf` beside TEXT.ojd); an English install (`wotw-man-english-v1.pdf` from resources); the
  playlist `HumanMartianPlaylist.m3u8` in the main folder either way (since round 558 written by the install, listing
  only the tracks it ripped; none without music).
- **Ground impacts**: a shell or rocket landing on open ground shows its impact (the crater, smoke and light parts).
- **Firing effect**: rockets' and mortars' flashes at their record's length, not drawn out to the target.
- **A builder lost**: a construction vehicle killed part way through a building, the building destroyed with it;
  its Build List entries gone and the list closed if it was open.
- **The computer's fences**: they run between their two points, not as a single post.
- **Human research**: the lamp cord under the papers; the Martian picture and the proposals under it see-through.
- **Cheats**: punyhumans takes the Humans, atchooo the Martians, whichever side is played; in a civil war the war's
  own faction's cheat takes the other side and the other does nothing; no cheats in a network game.
- **A new building**: placed and building, with no fire or smoke until it's damaged.
- **The minimap**: no dots for the other side's units under the fog.
- **Research speech**: stops on leaving the screen and changes with the page.
- **Retreat arrows**: red (Human) or purple (Martian), each pointing off its nearest edge.
- **Deployment**: attackers coming in from the side of the sector they came from, in the campaigns and in both civil
  wars (where the sides used to be confused, putting one at the top left); a land unit from a sector whose pair has
  only a boat point comes in near it.
- **War map Build List**: centred at screen sizes over 480 rows; closed by a press on the map.
- **Battle Options**: the last button (Modern Gameplay) on the rounded bottom plate.
- **Saving after a battle**: quit (or end the program) just after a battle and load: the battle's result is there.
- **The Human Civil War**: each side starts with two Construction Vehicles (the Rebels' in the Grampians).
- **CD music**, war map and battle map: against the original, how often it plays. The engine now holds the music off
  once a track has been stopped part way (a menu's Resume, or a step coming before a track's end) until the next
  briefing or the war map's return (WARMAP.md "Music"). If it's now too quiet, say so: a Modern option could bring
  back playing on.

## Custom campaigns' own files (update 264)

- A save made by the original game renamed Custom.nnn: listed under Resume Custom Campaign for its side only, and
  played (seen headless with a copy of Martian.000). To try: saving it, and it loading again as a tagged save.
- A campaign with an intro (.smk seen headless; an .mp4 to try), a briefing of two pages, and a reskin folder (39
  recoloured Martian unit pictures used in a battle, Enhanced assets off, seen headless). To try: the outro movie
  on winning; a resumed save finding them through Custom.nnn.campaign in play (seen headless in the log).

## Battle Options (update 262)

- The battle map's menu (263: in the war map's order, Sound Control among them): Critical Event Options, Sound
  Control, Modern Options and Modern Gameplay, each back to it
  and Resume to the battle. Seen headless (under AddressSanitizer, Enhanced assets toggled in a battle too). To
  try: settings changed in a battle taking effect there (the HUD and menu scales, the window, the cursor).

## Civil war sides and the weed (update 261)

- Choose Side for each civil war: the Rebels and the Resistance start as before; the Loyalists in London, the
  Imperialists in the Grampian Mountains. Seen headless: each starts in its home, and a saved second side loads as
  it (unit test). Back from the slots returns to Choose Side. To play: a whole civil war on the second side,
  including its end (losing the home, taking the other's).
- The red weed: a battle at the Martians' base in the regular Martian game (and the Human one) has red land and red
  weed, the first battle after starting included (it was green: the shade digit was the battle before's). Seen
  headless at noon. At night a Martian game's battle map is green as a whole, units and buildings too: its night
  tables (the Y set, LANDR?Y and the BM tables) are the Martians' night view, left as they are. In the Martian Civil War, the Resistance's sectors green, the Imperialists' red
  (seen headless, from both sides).

## Music playback on the main menu (update 260)

- With Music playback on (Modern Options), the main menu minimised or left for another window: its music goes on.
  Off, it stops and comes back with the focus. In the game (war map, battle) the sounds still stop with the window.

## Crash logs (update 258)

A crash on Windows now lists the calls that led to it in WoWEngine.log ("CRASH: the calls:"), each with its
module and offset, and with WoWEngine.pdb beside the program (a release since 258 has it) the routine's name, file
and line. Keep the .pdb with WoWEngine.exe. Two reports are waiting on such a log:

- **Modern Options opened from the war map's menu** (0.2.8, a tester: "war map: drawing", reading address 0xB418).
  The owner found it: Enhanced assets toggled while playing (update 259). Resources let go of every decoded frame,
  and the war map's map pictures, kept as pointers, were then read freed (AddressSanitizer: heap use after free in
  `WarMap::DrawMap`). Now nothing handed out is freed (`Resources::Retire`), and the war map gets its pictures
  again (`Resources::Generation`). Seen headless under AddressSanitizer: toggled three times from the war map's
  menu, then the map and the research screen, clean. To try: toggling it in a battle, and the new look appearing.

## The crash after a battle (update 256)

- A campaign played on past battles where the computer player's construction vehicles lose vehicles and then
  build again (the tester's log: a Martian campaign, a battle in sector 12, the crash in the next hour). The
  cause is covered by a unit test; the game itself not replayed.
- Turrets, fences and mines built while others of the type stand in the sector: the new one goes up over its
  time, the old ones stay finished.

## Resources (update 255)

- A resource building (iron, coal, oil; the Martians' three) placed on the battle map with a construction vehicle,
  left to finish on the war map: the Resource view's bar for the kind rises in its sector and less in the sectors
  near it; a second one in the same sector adds less than the first (r B / (n + r - 1) each). Seen headless
  through the war map's order and its hours, with the building given 1 health first as a battle hands it back.
- Other buildings placed on the battle map are finished at their full health too (a repair vehicle no longer
  goes to them).

## The window (update 254)

- Play in window (Modern Options), then a smaller or larger resolution in Game Options: the window takes the
  new size at once, the picture unstretched in it (before: only after a restart). The same full screen, then
  Play in window. Alt + Enter both ways after it. Not tried headless (the test driver has no real window).

## The civil wars (updates 236-237)

- The balance of the start layouts (the Human Civil War's draft gives London's side 17 sectors to the player's 3).
- A battle between the two sides played through: their forces start far apart, and the colours (the other side's
  hue turn) were only checked on a regular battle made to count as a civil war.
- The computer player over a long game without pods.

## The battle map (updates 239-245)

- **Building on the battle map** (BATTLEMAP.md, PLAN.md A10): placing each kind of building, turret, mine and fence
  with a construction vehicle; the green and red placement; the construction going up; vehicles ordered from the
  battle map finishing on the war map.
- **Fences** (BATTLEMAP.md "Fences"): built, shot through post by post, the wires; vehicles kept out by them.
- **The special orders** (BATTLEMAP.md "The modes and specials"): Black Dust, the scans and the other specials with
  enemies present (in 245 a group ordered to Black Dust a point with no enemy near set off but wasn't seen to
  arrive or fire; the original didn't fire in the same save either).
- **Bridges** breaking under fire and the units on them (PLAN.md 2.2).
- **The route finder spread over updates** (PLAN.md 2.1): large groups ordered across a big map at once; nothing
  stalls or stutters.
- **The update order** (244): units and groups as the original, newest first: watch for anything that now acts a
  tick early or late (a unit firing, a group arriving).

## The war map

- Repair (WARMAP.md "Repair"), the counters' pips, the Build List cancel-only for construction vehicles.
- A whole campaign won and lost on each side, with the endings.

## Sound (update 247 on)

- **Loose sound files** (247; MODERN.md "Loose sound files", README-SOUNDS.txt): a replaced effect heard (seen
  used in the log headless, never listened to); a replaced voice line in VOX\HUMAN and VOX\MARTIAN (not seen
  yet); one of the stereo war room sounds; a WAV at 44100 Hz and one in stereo for a mono sound;
  Search Libraries First on.

## Music (update 328)

- A skirmish, briefings on and off: the battle's music from the start, playing on when units are selected, and on
  through the Escape menu and back. Then `[Modern] "Music holds as the original" = 1`: the original's way (a resume
  from the menu stops the music for the rest of the battle). The Sound menu's music box turns it off at once.

## Colours (updates 332-336)

- Game Options, Colours from the main menu: the sliders, Random colours, The original colours; a battle shows them.
- A custom campaign with `hue martians = 200` in its file: its battles in those colours; the picker opened during it
  says "This game's colours", a change shows at once, and after saving and loading the campaign it's still there
  (`Custom.nnn.colours` beside the save); a new game of another campaign has its own.

## Retreat arrows (update 337: checked in six combinations)

The arrows (the reinforcement and exit markers, type 0x3DB) were black and all pointing up until update 265. Checked
again in update 337: the Human and Martian campaigns, both civil wars and a Human and a Martian custom campaign
(Dead London, Initial Incompetence), each a skirmish's battle built from that start file
(`WOWENGINE_SKIRMISH_START=<start file>`) and the whole battlefield saved (`WOWENGINE_WALK_DUMP=<file.bmp>` with F8;
the log names each arrow's place, "a retreat arrow at"). All six right: red for the Humans, purple for the Martians,
each pointing off the edge it's by. The arrows are drawn at the interface table's level 0, so the fog doesn't darken
them, and the colour picker doesn't turn them (they aren't units). To repeat: the two settings above, and a sector
where the player holds a neighbour (the arrows come from those).

Update 338: a seventh, **multiplayer**: the network battle above (sector 10), the Human player (the one joining) with
four arrows, red, each pointing off its edge; the two games in step. The whole battlefield saved at a battle's tick
in any game, a match's too: `WOWENGINE_DUMP_TICK=<tick>` with `WOWENGINE_WALK_DUMP=<file.bmp>`. Still to see: a Martian
player's arrows in a match (in this battle the Martians hold no neighbouring sector, so have none).

## The configuration tests (update 341)

`python3 tools/check_config.py <engine> <game folder> [--jobs n] [--only word] [--list]`: 72 cases headless, each in a
folder of its own (the game's files linked, the ini copied with the case's settings), about two minutes on four
cores. Groups: skirmish (every setting across its range), modern (each switch from its default, the depths, the HUD's
scales), colours, starts (a battle from each start file), replays (records made in the cases and the kept ones, each
with `--verify`), forbidden (walk about off and on), parity (London's lorries, reported against the original's spot,
never failed). Exit 0 when all are right. First run: all right after one fix (a record ending on a checksum's tick
verified as differing).

**The deployment trace**: `WOWENGINE_DEPLOY_TRACE=1` logs every spot the war map units' deployment tries and what
refused each (the ground at a vertex, a unit or a building's part or a bridge's segment, with its type, radius and
place); `=2` tries the rest of the ring the spot was found on as well, for the log. `WOWENGINE_DEPLOY_ANGLES=reverse`
runs the angles the other way, a hypothesis to compare against, never for play. London (a new Human campaign,
sector 30): `--human --open 0x8A` and the keys `wait:60,click:600:400,wait:10,rdown:600:400,wait:15,move:600:442,
rup:600:442,wait:120,enter,wait:30` (the war map at 1024 x 768, London's View map).

Update 343: 83 cases. Added: **match** (two engines on this machine, a Martian host and a Human joining sector 10's
battle, the network recipe above: their `--checksums` alike tick by tick, both logging the same "rules in play",
the host's, while the joiner's own differ; each player's own colours; walk about's F8 and a typed cheat doing
nothing), research at each generation (rising: 28, 61, 79 of 90 items for the player's side), the editor refused in a
skirmish ("Editor: not in a skirmish") and on in a campaign, a cheat taken in a skirmish. The match cases take about
three minutes each; `--only match` runs them alone.

Update 344: 92 checks. Added: **modes** (a skirmish after a campaign and after a skirmish, a replay played twice,
each battle's checksums those of a fresh start; a campaign after a skirmish from its own start file), started in one
run with `--then <command> --then-ticks <n>` (the second mode played n updates); and five records the build can't
play (another game's, a newer format, an unknown cheat, another tick rate, no separator), each refused with its
reason, now on screen too ("This record can't be played" and why). `tools/check_limits.py` times the arena at each
count of units to an object (docs/ARENA.md "Limits").

Update 347: the session's test folder's Text.ojd was an older Italian file (ending at 0x533); it now links
WoWRevived's own TEXT-IT.ojd, as an install has. To see: Options, its Credits row captioned (Crediti in Italian);
the save editor's first row, A new save from the start, opening a new campaign's save in the editor.

## The assets' round trip (update 349)

`wowdump --roundtrip <game folder>`: DAT\Dat.wow, MAPS\MAPS.WoW and SFX\sfx.wow each rebuilt from its entries (the
table, each entry's 32-byte label and bytes) and compared with the file; each FFUH entry decompressed, compressed
again with the game's encoder and compared. All three the same, 1,043 of 1,043 compressed entries the same (about a
minute). An archive not there is skipped. Exit 0 when everything came back the same.

## The save editor (update 351)

To try: Options, Save editor: both sides' saves listed (Humans: ..., Martians: ...); A new Human save and A new
Martian save each opening that side's new campaign in the editor; on the war map, the other side's counters shown,
the line at the foot naming the side being ordered (H switches it); right-click a sector, the information icon, Edit
sector: Held by (pressed in turn: Humans, Martians, no one), Remove on a unit, Add a Human or Martian unit; each change
seen on the map at once and kept in the save (loading it again shows it). Checked headless: a Martian Fighting Machine
added to London (the save's AUNI list, and the game raised the battle at once), the armoured car removed, London's
holder changed, each in the saved file (`wowdump --save`).

Update 352: Edit sector, Add: a unit, construction or resource for either side (a Human vehicle factory added to
London, finished, in the save's HCON with work 1 and 1); the war map's menu, Edit the game: the date a day or a month
on (a month on read back: 1/10/1898, 720 hours elapsed), Human research's level 2 vehicle factory set done (read back
done after loading the save again; level 1 obsolete, shown done).

Update 353: the editor's battle map: select units and press Delete (gone, and gone from the save after returning),
or Insert with the mouse elsewhere (the selected vehicles moved there, and still there after saving and opening the
battle map again). The headless script's keys now include `insert` and `delete`.


Update 354: the campaign maker: Options, Save editor, Make a campaign (the preface fits at 640 x 480), A random map
as the Humans (the seed's map in a new save, opened in the editor), the war map's menu, Save as a campaign, a name
and an author typed, Save it: `Campaigns/<name>.000` and `<name>.txt` written, the campaign listed under Custom
Campaigns, begun from its start file with "Designed by" its author and none of the editor's messages. A civil war's
save refused with its reason. The configuration tests' 96th check runs the random map and the save from the command
line (`--open 0x9045`, a click, `--then 0x9048`); each case's Campaigns folder is now its own (the game's files
linked into it), so nothing is written into the game folder.

Update 355: the skirmish's More choices (Skirmish, More choices: both menus fit at 640 x 480): the attackers'
strength and the defenders' units stepped and kept in `[Skirmish] Choices`; a line from before takes 200%. The
configuration tests add two cases (attackers 300%, defenders 60%; attackers 200%, no defenders), each checked as
taken and its stacked forces made. A unit test reads v1 and v2 lines (v1's values keep a line v1). The strengths
measured in the arena (docs/ARENA.md, "Skirmish strengths").

Update 356: the computer's factories stacked. A new Human campaign run headless with the clock at its fastest
(`--human --open 0x8A`, keys `wait:60,9` then `wait:300,enter,9` 150 times): before the fix the log had
`War map AI: stacked: types 97 and 96 both at 3250,1330 in sector 3` (a level 1 factory ordered onto its upgraded
level 2); after it, none in the same run. The log line stays, so a stack in play is named. A builder's Build after
being regrouped on the battle map: checked from the code (a group made on the battle map has no war map object, and
Build now asks the unit's own); in play, select a construction vehicle with other units, move them, then select it
alone: Build is in its popup and its Build List stays open.

Update 357: Constant speed: the configuration tests' match case "a constant clock (the host's speed 6)" (two engines
in step, the joiner pressing 1); by hand, speeds 2 and 10 over the same ticks reached 2 and 9 September, the joiner's
1 and Backspace ignored, the clock going on under a "pod landed" box. Leave area: a new Human game, View map on
Oxford, Escape: the bottom button reads Leave area and goes back through "Returning to war rooms". The sides
preview: `WoWEngine <game> --sides-preview <folder>` writes ten pictures (the war map at half size, the mini-map at
three times, five looks each).

Update 358: colours in the regular campaigns. [Colours] Hue Humans 200, Hue Martians 90: with "In campaigns" off a
new Human campaign's Oxford battle map is in the original colours (the construction's corners yellow), with it on in
the turned ones. The Colours menu from the main menu fits at 640 x 480 with its new row.
The colour presets: each photographed in a skirmish on sector 12 at noon, the Humans and then the Martians attacking
(units) and defending (a fortress: buildings and defences), all turned with their side; Arctic and Royal changed
after the first look (both sides blue; Martians too near Desert's).

Update 359: the colours' preview battle: main menu, Colours (fits 640 x 480 with its new row), See them in a battle:
the briefing, then sector 12's fortress at noon; Escape shows Colours; Preset there to Dusk, back and Resume: the
base, units and fences turned at once; Auto Resolve: back to the Colours menu, no result screen, no record.

Update 360: the Colours menu's model page: See them on their models: the four models drawn ("Colours: the Human models
drawn (its command building, its construction machine)" and the Martian line in the log), each alone, cut out
cleanly; Preset to Dusk turns them as the battle does (the Humans blue, the Martians green). Fits 640 x 480.

Update 361: the reskin dump: Colours, See them on their models, Dump the game for reskinning: about 12 seconds,
4,657 files ("Reskin dump: ... files" in the log for each part); `wowdump --texcheck <game> "<game>/Reskin dump/TEXTURES"`:
484 the same, 0 differ; sprite PNGs looked at (counters, the clock, the backdrops); the model page still fits 640 x 480.
New matches default to Constant speed.

Update 362: mods: a test mod (Mods\TestMod\dat\extra\640x480\humanbd.png, a mod.txt naming it) listed in Game Options,
Mods as "Test Mod (Tester): off"; with [Mods] Enabled=TestMod the main menu's backdrop is the mod's ("Mod: ..." and
"Override: dat\extra\640x480\humanbd.png" in the log) with Enhanced assets off; without it, the game's. Game Options
fits 640 x 480 with Mods.

Update 363: a mod's movies and music, `--mod`, FLAC: `WoWEngine <game> --mod MediaTest` with
Mods\MediaTest\FMV\RAGELOGO.mp4 ("Movie RAGELOGO: playing ...\Mods\MediaTest\FMV\RAGELOGO.mp4"), a 20-second
Music-Human\02 Track02.ogg ("Playing track 2 for 20 seconds" at the war map) and Music-Martian\04 Track04.flac
(a Martian skirmish battle: "Playing track 4 for 20 seconds", the game's being 297); wowtests: "flac: decoded ..."
and "loose sounds: a FLAC ... from a mod's folder replaces the sample". Still to hear: FLAC music on Windows and
macOS; a mod's MP3 voice line in a campaign.

Update 364: the Multiverse (docs/MULTIVERSE.md). `wowdump --earth <seed> <sectors> <out.bmp>` draws an earth and
prints its tables (3, 12, 30 sectors looked at). `WoWEngine <game> --skirmish "v3 seed=4F2A-91C3-0000-2
kind=multiverse faction=0 sectors=12" --screenshot shot.bmp "wait:60,click:320:251,wait:30,enter,wait:60,enter,wait:300"`:
"Multiverse: 12 sectors made ...", GameSave\Multiverse.001 with .multiverse and README.txt (and SaveGame's README.txt),
the war map on the new earth; `--human --load 3001` loads it back onto the same earth (the screens the same but the
cursor and clock). `WOWENGINE_EARTH_PNG=<file>` writes the painted map. `WOWENGINE_MULTIVERSE_BATTLE=5` (a developer's)
starts a battle in sector 5 at once: "Battle map: sector 4, land04.cls" for an 8-sector earth, the attackers in from
their side. Note: headless, a war map's clock doesn't run on the key 0 with message boxes coming (a random campaign
the same), so a battle the computer starts isn't seen headless yet. Still to see by hand: a Martian Multiverse game,
the Resume menu, boats on an earth's sea routes, a sector taken and lost.
Presets (round 369): `--then 0x9053` applies As the original game: "Presets: As the original game, 9 settings changed",
every [Modern] switch 0 but Music holds as the original and Original Display Settings 1, Hue Humans 0, Mods Enabled
empty; wowtests' "presets" test runs the rule over the whole table. The Presets page and Game Options fit 640 x 480.

Update 366: `wowdump --earth "v3 seed=... kind=multiverse sectors=24 islands=60 width=3600 height=2000" out.bmp` draws any
earth. The earth editor headless: `WOWENGINE_EARTH_SYNC=1 WoWEngine <game> --then 0x9054 --then-ticks 30 --screenshot ...`
(the picture beside the rows); `--then 0x9055` steps the seed (the line kept one on), `--then 0x9057` dumps the seed,
`--then 0x9058` the mod (Mods\Multiverse <seed>\ with mod.txt, README.txt, Multiverse\Seeds\, earth-*.png). Still to
try by hand: the wheel over each row, left and right, Seed file with several files, Play from the editor, a
Martian game on an island earth (the fliers only across the sea).

Update 367: `wowdump --landgen <LANDnn.CLS> <LANDnn.ATM> <out>` rebuilds an original from its own heights (the patch
writer's check); `... <out> <seed> 181 18` makes a new land; `wowdump --terrain <out>.cls <out>.atm OBJ.ojd 12 <dat> out.bmp`
draws it. In a game: `WOWENGINE_MULTIVERSE_BATTLE=5` with `lands=1` in the line: "Multiverse: sector 5's battle map made
(251 x 251, its ground land04's)", "Battle map: sector 4, mv05.cls". Still to see by hand: a whole battle fought on a
made land (routes, building, the AI), Martian ground, a coast's sea.

Update 368: the made sector 5's battle with its own mini-map (its water where the made land's is). Still to try by
hand: Ctrl+C / Ctrl+V in the Skirmish seed box and a save's name; in the editor (Game Options, the editor on), a
factory's Build List: a vehicle made at once, a count clicked to for ever made 3 at once.

Update 369: `wowdump --landgen LAND04.CLS LAND04.ATM <out>` (no seed) rebuilds it aligned: drawn, it matches the
original but for a few pixels at the river. Still to try by hand: in a game with the editor on, a battle: Page Up,
Page Down, End, W, P under the mouse; leave and come back (the ground as edited); load the save again.


## The game's own files written back the same (round 431)

`python3 tools/check_formats.py <wowdump> <game folder>`: the five archives rebuilt from their entries (Dat.wow,
MAPS.WoW, sfx.wow, VOX\human.wow, VOX\martian.wow) and every FFUH entry compressed again, the two start saves read
and written again, and every unit model taken to OBJ and back, each compared byte for byte (docs/FORMATS.md gap 4).
Needs the game's files; part of the full check where they are.
