# Multiverse: procedural war maps and battle maps (round 368 planned; round 369 the war map in)

The owner (round 368): "procedurally generating different earths from the multiverse in essence, with from
30-seedmax sectors or maybe even go as low as 2 ... procedural warmaps and battle maps", "people could save those
seeds and use them to create mods, so you could just pause a randomly generated map, dump the seed via options dump
map seed to text, then any map from any mod martian, human or otherwise could be reused and be its own state space",
"it might be easier to have more players or bots rather with randomly generated maps", "it can be a multiverse mode
with its own settings ... some modes and things might require their own save game folder such as a GameSave folder
alongside the original SaveGame folder ... a text document readme note inside each folder that explains each
folders purpose and what saves work or dont work with the original game".

When: after the main work (REMAINING.md A, the network and many-sides steps M1-M6), as its own general mode; then
a showcase mod made with it (factions other than Humans and Martians).

(Round 639: the plan for battle maps made wholly from the seed and matching the war map is docs/PROCEDURAL-MAPS.md; round 640: its first pass plays, `lands=5`, section 4a there.)

## Where it stands (round 369, the engine at update 364)

In: the war map. The Skirmish menu's third kind, **Experimental: Multiverse**, and its Sectors row (2-30 or random),
make an earth from the seed line (`v3 ... kind=multiverse sectors=N`) and start a random campaign on it.

- **The geography** (`warmap/WarMapData.h` Geography, `Geo()`): every table the war map read from the exe (bounds,
  waypoints, borders, links, the route graph, landlocked, adjacency, the homes) is now one object, the original's by
  default; the war map, its AI, production and the skirmish makers read it. `Count()` is the earth's sectors.
- **The generator** (`warmap/Generate.cpp`): a land mass from noise in an oval (one piece, lakes filled), sectors
  from spread points with straight borders bent a little and roughened close up (the owner: "more jagged ... firm up
  the edge with less polygons, then throw in noise"), a rough coast, borders and coastlines numbered as HWMHI.SPR's,
  each waypoint the point deepest inside, sea waypoints off the coast, land links where borders cross and sea links
  between coasts within reach, numbered north to south, names from syllables. `wowdump --earth <seed> <n> <out.bmp>`
  draws one and prints its tables.
- **The pictures** (`frontend/Earth.cpp`): the map painted from the side's own map (round 369, the owner: "look
  better with patterns"): blocks of the original's land laid on the earth's land, chosen by height (its darker,
  broken ground on the earth's high ground, its plains on the low), and blocks of its open sea (only the sea's own
  colours, so no Ireland) on the sea, the seams wandering by a smooth noise; a Human sees fields, hills and roads, a
  Martian red rock and canyons. Where a block has no land (or sea) under a pixel, the side's colours lit by the
  relief, the sector map, the mini-map and its
  sector map, each sector's mini-map highlight, CHI.SPR; given before the game's (`Resources::SetGenerated`), and the
  sectors' names before TEXT.ojd's. `WOWENGINE_EARTH_PNG=<file>` writes the painted map.
- **Its battles** borrow the original's land: each sector the battle map of one of the original's (homes London's and
  sector 3's; landlocked ones the landlocked ones'), `LandOf`; the battle map is told that sector, so its site plan,
  key buildings and capitals work as ever, and each unit's sector before becomes the original's neighbour that lies
  the same way (`EntrySector`) so it comes in at that side. A sector whose borrowed map has no sea is landlocked.
- **Saves**: GameSave\Multiverse.nnn, tagged (the campaign word's Multiverse flag, so the original game and older
  engines never take it), its settings line beside it (.multiverse), each folder's README.txt written; Resume a
  Multiverse game on the Skirmish menu. No pods on an earth yet (their landing sectors are Britain's).

**Round 371** (the owner: "much more distributed islands and larger maps ... in the editor you could just scale the
numbers around for all the settings and watch it grow shrink and move"):

- **The earth's shape in the seed line** (`warmap::EarthSettings`, `EarthOf`): `width=` and `height=` (the canvas,
  600-4096 each; 1498 x 2544 the default, the British Isles' own), `land=` (its share, 10-80%; 42), `islands=`
  (0-100; 0 one land mass, more the oval weaker and the noise finer, and every piece of land kept), `rough=` (1-100;
  50, the coasts' and borders' roughness). Written only when set, so every line before reads the same.
- **Islands joined**: land no border or sea route reaches is joined by sea at the nearest coasts (a sector so joined
  takes the sea, its borrowed battle map inland or not); the homes the farthest apart counting another island as
  far as any. Note (the owner): **the Martians have no boats**, only fliers, so an island reached only by sea is the
  Humans' boats' and the Martians' fliers' (as in the original's own islands: no handler gets there to build). A
  setting to come weighs that (land bridges, or the forces leaning to fliers and boats), and a mod could add a unit
  that carries others over.
- **Any size of war map**: the war map reads the earth's own canvas; its mini-map holds the whole earth, its shape
  kept and centred in the 100 x 170 (`Geography::miniScale`, `miniX`, `miniY`; `WarMap::CentreOnMini`), the view's box
  and clicks on it to scale. The original's own mini-map arithmetic is untouched.
- **The earth editor** (`frontend/EarthEditor.cpp`; Skirmish, Experimental: Multiverse, the Earth row): the earth on
  the left, made again on a thread of its own whenever a row changes (the last made shown meanwhile), the homes
  hatched blue (the Humans') and red; the rows Seed, Sectors, Width, Height, Land, Islands, Roughness each stepped by
  a click, the mouse wheel over it (either way) or left and right, the seed's a seed at a time so the wheel runs
  through earths; Seed file takes each file in Multiverse\Seeds (the main folder's, then every mod's) in turn; Dump
  the seed writes Multiverse\Seeds\<code>.txt; Dump as a mod writes Mods\Multiverse <code>\ (mod.txt, its seed
  file, its war map as the side sees it and its sectors as PNGs, a README; the game's textures are the reskin dump's);
  Play this earth starts it. `WOWENGINE_EARTH_SYNC=1` (a developer's) makes the earth at once, for headless pictures.

**Round 372, battle maps** (`core/LandMaker`; experimental, the seed line's `lands=1`, the earth editor's "Battle
maps: made"): a sector's battle map made from numbers the first time it's fought on, written as the game's own files
(given in place of `maps\mvNN.cls` / `.atm`, `Resources::SetGeneratedFile`):

- **The CLS**: a header as the originals' (the borrowed map's size, cell, row step and height scale, so its entry
  points and sites keep their scale), the heights, and a patch for every half cell: each cell's two triangles either
  side of its top-left to bottom-right diagonal, their rows on screen from the corners' projected heights (rounded to
  8, as the originals'), the light between their corners as the renderer runs it. Read from the renderer
  (TerrainView) and checked on land04's own heights (`wowdump --landgen <cls> <atm> <out>`).
- **The ground**: the borrowed map's own painted ground (its patches drawn unlit, `GroundImage`) laid under the new
  land in one unbroken stretch at an offset the seed picks, so its fields, roads and town streets run on; where new
  land meets its water, or new water its land, a block of the right kind. Same-shape patches are shared past the
  file's 65,535.
- **The land**: rolling hills from noise, water where low (more on a coast), ground types 4 and 5, each cell's slope
  from its corners (the originals' rule, read from land04: the rise up to 3, then 3 and a quarter of it).
- **Not yet**: scenery (the original's trees and buildings would stand in the wrong places: off on a made land), its
  own mini-map (the borrowed one's shown), smooth shores (they step with the cells), roads that know the new water,
  the borrowed sites checked against the new land. `wowdump --landgen <cls> <atm> <out> <seed> [size] [water%]` makes
  one; `wowdump --terrain` draws it.

**Round 439, checked with the computer on both sides** (the owner: "do we know the enemy ai definitely works in the
new maps ... they can traverse the new terrain easily and properly"): a battle skirmish takes `lands=1` too (made
from its seed on its sector, made afresh each battle, `maps\skNN`), so the arena plays the AI against itself on made
land, seed for seed against the original's (`--skirmish "kind=battle lands=1" --arena <ticks>`). Six seeds found
Human vehicles that never moved: they had deployed where the borrowed map has its sea, which the computer player's
routes, sites and entry points (the original sector's) know nothing of, and the Martians turned back short of them.
Since then a made map keeps the borrowed map's sea where it is and makes only its land new (its hills, lakes and
rivers), and every piece of ground a vehicle can cross is made one (`landmaker::JoinLand`: dry and no steeper than
OBJ.ojd record 11 lets the ground classes 1-4 climb, slope 6; pockets the water cuts off under 40 cells drowned,
larger ones joined to the rest by a causeway three cells wide, until one piece is left). Why the pictures are red:
the arena's seeds had the Martians holding the sector, and a Martian-held sector is drawn in the red weed's shading,
as in the original; the same sector held by the Humans is its browns and greens. Made land still has no scenery
(trees, buildings) and its ground is the borrowed map's painting laid at an offset, so its fields and roads don't
follow the new hills: it stays experimental, off by default. The land a made map gives a sector is
different from before, so a Multiverse game with `lands=1` saved earlier fights on new land in its next battle.

**Round 373**: a made battle map's own mini-map (`landmaker::MakeMiniMap`: the borrowed mini-map's colours, its
water where the new water is; `Setup::miniMapFile`); shores painted pixel by pixel by the height there (a little
smoother; the land's own heights still step at the coast); **seeds kept**: a made map's seed is the earth's seed and
the sector's number, so it's made again the same from the settings line kept beside the save, nothing more to save.
In the editor, vehicles are built at once and a count of for ever goes back to 3 (`WarMap::BuildAtOnce`). Every
text box takes Ctrl+C (its text), Ctrl+X and Ctrl+V (at the caret); a seed code's "-" can be typed.

The task list from the owner's round 373 ("build everything up as a task list ... a really wild christmas present"):
X1 the editor's instant builds (done), X2 made maps' mini-maps, shores, seeds kept (done, shores in part), X3 a
battle map editor (terrain brush: raise, lower, flatten, water; a pod placer; kept with the sector), X4 war map
border tools (roughen between two points, roughen all, drag a sector's points; kept with the earth), X5 the editors
linked (save editor, campaign maker, earth editor, battle map editor reaching each other), X6 seeds everywhere
(Ctrl+C / Ctrl+V done; loading seeds back from every place the game saves one done in round 507, Ctrl+L or Saved
seeds in every seed box, core/SeedBook.h; seed chains done in round 508, SaveGame\Chains).

**Round 374, the battle map editor (X3)**: in the editor on a battle map, Page Up / Page Down raise and lower the
ground under the mouse (a radius of 5 vertices, falling off), End flattens it to the middle's height, (round 410) Shift+C
picks up the ground's painting under the mouse and C lays it down elsewhere (the clone brush: roads and fields from
the map's own picture, the strokes kept after the .groundNN file's heights and ATM), W turns it to
water (all four corners at 0, ATM 1) or back to land (ATM 4), each cell's slope again; P lands a pod at the mouse
(`LandPod(sun, x, y)`). The map's patches are made again (`landmaker::WriteClsAligned`: its own ground at its own
places, its header's top edge kept, so an original map looks as it did where it isn't changed: land04 rebuilt checked
against itself) and the land, its light and its scorch with them. Kept beside the game's save as `<save>.groundNN`
(heights, then ATM) and laid on the map whenever it's entered (`Setup::groundEdits`, `groundEdited`). Not yet: the
vertices' occupied marks (buildings standing) are made afresh, so building checks forget them until the next battle.
Scenery placed from U's Everything else (round 487) is kept the same way, as `<save>.sceneryNN` (`type x y` lines,
`Setup::placedScenery`, `sceneryPlaced`), and stands again whenever the sector's map is made.

**Round 375**: the earth editor's moves (X4, first part): click a sector on the earth, then where its middle goes;
its point moves and every border forms round the points again (the seed line's `moves=point:x:y,...`, so an edited
earth is still a line; `Geography::pointOf` names each sector's point); Backspace undoes the last move. The editors
linked (X5, first part): the save editor lists Multiverse saves (opened onto their earth) and has an Earth editor
row; the earth editor's E opens the save editor.

**The owner's map editor notes (round 375), kept for the full editor**: a well-made editor screen (text and buttons,
prompts, the mouse, every setting reachable), keys that go from editor to editor (the save editor to the terrain
editor at a key, an original game's save too, a changed map saved as a new one); the original's .nsb scenery read,
edited and written within the original engine's limits (documented: sectors 30, the save's and the map files'
sizes), so made maps and earths can be packaged for the original game, with a passive red notice (not a block) when
something goes past what the original holds; battle maps extended at their edges to any size (coastal sectors such as
Southampton wider, so all the ironclads find room: the original only lands 2 or 3 of 5), their mini-maps made from
their geometry and shrinking as they grow, a double-click to enlarge a mini-map and pan it; any building or unit
placed (two whole bases on one map for a skirmish), the AI's and buildings' preset sites shown as icons; any number
of players on a battle map as a setting; AI.ojd, OBJ.ojd and TEXT.ojd openly moddable, in the five languages.

Next, in order: the rest of X4 (roughen an edge between two points, merge and split sectors), the full map editor
screen, the rest of X6, then the made maps' scenery and sites (MV3), the map seed dumped and an earth dumped as a mod (MV4), more than 30
sectors and more players (MV5), its tests and records (MV6).

## For the original game (round 376)

The earth editor's **Pack for the original game** (and `wowdump --package "<line>"|<seed> <game folder> <out>`)
makes the earth's battle maps into files the original game reads, in `Multiverse\For the original game\<seed>\`:

- `MAPS\MAPS.WoW`: the game's own archive rebuilt (`WriteKat`, laid out as the original's: the header, 44 bytes an
  entry, each entry's bytes after its label of 32), with each of the 30 sectors' LANDnn.CLS and .ATM made from the
  seed as WoW Engine makes them (`package::MakeSector`, the same seed for a sector as a Multiverse battle's:
  `SectorSeed`) on the sector's own map's size, light and ground, and both sides' mini-maps of them (HMINnn and
  MMINnn.SPR, `EncodeSprite`), all packed with the game's own FFUH encoder. Everything else is the game's. The
  whole archive goes, as the original never reads a loose map file.
- `DAT\<sector>.nsb`: the sector's scenery kept off the made map: its bridges dropped (their rivers have gone) and
  anything whose cell is now water (`KeepScenery`, `WriteScenery`).
- `README.txt`: the line, what's in it, and to keep a copy of the game's MAPS and DAT before copying these over.

Only the battle maps go: the war map's sectors and borders are tables in WoW.exe (ENGINE_LIMITS.md "War Map"). The
maps keep to the original's limits (ENGINE_LIMITS.md "What WoW Engine's map maker keeps to"): the sector's own map's
size, at most 65,535 ground patches. Anything past one is a passive red note under the earth (and in the README),
not a block. It takes about a minute (30 maps compressed), on a thread of its own; the status line counts the
sectors. Checked: a battle on sector 4 played from the packed MAPS.WoW alone (`--no-loose`), its ground and
mini-map the made ones.

## The owner's notes, round 376 (to be worked on next)

- **Pack made maps for the original** when within its limits: in (above). The .nsb limits documented
  (ENGINE_LIMITS.md "Scenery Format").
- **The map editor mid-game** from any game (not online), to "cheat" or edit; keypresses recorded heavily so a run of
  edits and menu moves can be undone many steps back.
- **The editor on the battle map**: enter and leave battle maps freely, drag units, spawn or build anything; both
  factions' build menus with instant drop-in placement; H swaps the open build menu to the other faction; click and
  place a unit, a factory, anything; an extra menu for every extra unit and building and any custom thing.
- **The original's limits as the default bounds, a toggle past them**: larger unit and building caps, massive
  terrain, maps above the original's sizes made and saved. Like the saves (checked, translated, kept apart by
  origin), map files get a new version / header of the engine's own when they go past the original's; a passive
  note at the bottom of the screen when a map saved is too large for the original (it would crash it).
- **Cutting a large map down to the original's limits**: turning the limits toggle on in a map too large slices a
  piece out of it (a quarter or more, as much as it must), a square viewfinder dragged over a large mini-map to pick
  the spot; the piece carried across to the cut-down version, with prompts and warnings to save or back up, and the
  seeds noted in the logs.
- **A war map editor for real maps**: open the war map, scale a 30-sector earth with 30 hand-made battle maps, save
  it and export it for the original game (the battle maps through the pack; the war map's own tables would need
  the exe's to be patched, so that part stays WoW Engine's unless a patcher is made).
- New ideas and modern options to be suggested as they come up, the documentation and old ideas reviewed.

## The war map drawn by hand (round 451)

The owner (round 451): "I can't make heads nor tails of the war map editor. It should really be a simple drawing
program that can display much larger if necessary rather than locked at the centre. Its drawing tools or features
should focus on the edges as if it was the original untextured colour to sector map and thick basic lines ... I can
only just about tell that I can make sectors bigger sometimes by dragging sectors, but other times it just
regenerates a new world" (that was N, a new seed, and R, the edits reset: neither is on the drawing screen).

The earth editor's **War map editor** row (and a double click on its earth) opens the drawing (frontend/EarthEditor.cpp,
`EarthDrawScreen`): the whole window, whatever its size, the sector map in flat colours (`warmap::DrawnColour`: the
sea a deep blue, each of the 30 sectors its own, far apart), every border and coast a dark line three screen pixels
thick at any zoom, each sector's number at its middle.

- The colours' column on the left: the sea, then sectors 1-15 and 16-30. **New sector** (N) picks the first number
  not drawn.
- **Brush** (B): paint with the left button, a circle the brush's size (**Brush -**, **Brush +**, `[` and `]`, in
  the earth's pixels, shown round the mouse). **Fill** (F): one click fills the region of one colour under it.
- A right click takes the colour under the mouse; dragging with the right button moves the view; the wheel (or `+`,
  `-`) zooms about the mouse; the arrows move; **Whole map** (W or Home) fits it again.
- **Undo** and **Redo** (Ctrl+Z, Ctrl+Y), 200 strokes back.
- The status line: the colour, the brush, what's under the mouse, how many sectors are drawn; the keys under it.
- Nothing is made while drawing. **Make this earth** (Enter) writes the picture to `Multiverse\Drawn\<name>.png`
  (8-bit paletted, each sector's index its number, compressed: a few tens of kilobytes; the name is the seed's code
  and the drawing's hash, so a changed drawing is a new line) and sets the line's `drawn=<name>` and `sectors=`; the
  earth is made from it and the earth editor shows it, saying how many sectors were drawn and how many have a stray
  piece (one cut off from its sector and touching another joins that one, as a made earth's do; an island apart in
  the sea stays its sector's).
- **Seed's earth** clears `drawn=`: the earth the seed makes again (the picture stays in its folder). **Reshape by
  points** opens the older editor below. **Back** (Esc) asks once if the drawing hasn't been made.

How a drawn earth is made (`warmap::GenerateEarth`, `EarthSettings::drawn`): the picture is read through the front
end's loader (`SetDrawnLoader`: the main folder's Multiverse\Drawn, then each mod's), each pixel the nearest of
`DrawnColour`'s 31 colours, so a picture painted in another program reads back too. The land is exactly the drawn
land (lakes kept), each land pixel's sector exactly as drawn, the numbers kept as drawn (closed up where one is
missing); the moves, cuts, grows, edges and paints of a made earth are left out. The seed still makes what a
picture can't say: the relief, the names, the homes (the two sectors furthest apart), the battle maps each sector
borrows. Without its picture (another machine, a missing file) the line makes the seed's earth instead, so a drawn
earth is shared as its mod (Dump as a mod copies the picture into the mod's Multiverse\Drawn). The test "drawn earth:
made as drawn" checks it pixel for pixel. The editor starts from the earth as it stands: a made one, a drawn one or
the original's (its border lines given to the sector beside them).

Still to come: choosing the homes by hand, drawing the land's height, a drawing larger or smaller than the earth it
started from (Size in the earth editor sets the canvas first).

### Homes, new seeds and the other editors (round 453)

The owner: "the HQ or home base can be anywhere, you should be able to place it ... per sector, as well as undo";
"the warmap editor also needs to be able to generate seeds rather than having to go back to the main menu";
"WarMap Editor, Save Editor, Level Editor, they all need binding together ... perhaps F1 / F2 / F3".

- **Human home** and **Martian home**: tools on the drawing's bar; a click on a sector puts that side's home there
  (if it was the other side's, the other side takes the old one). A flag marks each, blue the Humans', red the
  Martians'. They undo and redo with the strokes. The line keeps them as `homes=H:M` (0: the generator's choice);
  the generator puts the side's home there and the London and Grampian battle maps with it (warmap::GenerateEarth).
  Moving only the homes on a made earth sets homes= and leaves the earth as the seed made it.
- **New seed**: a fresh seed's earth in the drawing, its other settings kept (no drawing, no homes put by hand);
  asks once if the drawing isn't made yet; Ctrl+Z past its first stroke goes back to the earth before.
- **Editors** (and Ctrl+F1-F8 from any editor): 1 the earth editor, 2 the drawing, 3 the war map editor in the game
  (a game being edited comes back; else the earth starts as a new campaign, its slot chosen as any, opened in the
  editor), 4 the selected sector's battle map (its View map), 5 the save editor, 6 Make a campaign, 7 and 8 the AI
  and OJD editors (WoW Viewer's for now). Ctrl, not F alone: the war map's F1-F5 are its views.

### The view kept, the preview shaded and the zoom (round 457)

- The drawing's **View** (flat colours or the relief) is kept in WoWRevived.ini, `[Editor] "Earth view"` (0 or 1; round
  495: 2, the war map's own look, the earth painted as the war map paints it, for a made earth; what's changed in the
  drawing since the earth was made shows flat until Enter makes it again).
- The earth editor's preview shows the earth the same way. **V** on the earth editor switches it. `[Editor] "Preview
  view"` gives the preview its own: -1 (the default) follows Earth view, 0 flat, 1 the relief, 2 the war map's own look (V goes round all three).
- (Round 496) **T** in the drawing: plain greys, or the side's own look (its menu backdrop behind, brass or red buttons),
  kept as `[Editor] "Theme"` (0 or 1). (Round 498) The same setting themes Reshape by points (T there too) and the
  earth editor's preview: the side's backdrop darkened behind the earth, the earth framed in brass (Humans) or red
  (Martians).
- (Round 499) **Shift + a right click** in the drawing (or the Menu key) opens a tool menu at the mouse in the battle
  map's own popup plates, ten of them in two columns: Cancel (the grey X), Undo (the crossed-out arrow), Add sector
  (the crane), Remove a sector (the black X), Whole map (the magnifier), View (the hills), Reshape by points (the
  compasses), Editors (the "i"), Make this earth (the tick) and Back (the return arrow). The plate under the mouse is
  lit, its name beside it; a click takes it, a right click, Escape or a click off it shuts the menu; the arrows and
  Enter work it from the keyboard. A Martian game shows the Martians' own pod plates. A plain right click still
  takes a colour.
- (Round 500) **Reshape by points** has the same menu (Shift + a right click, or the Menu key): Cancel, Undo, Add a
  sector, Cut a sector, Merge a sector (the three on the sector where the menu was opened), Larger, A new seed, The
  other side's look, Reset the hand edits and Back, named as the [Keys] screen names those keys.
- A double click on the preview opens the drawing. `[Editor] "Zoom into the drawing"=300` makes it grow out of the
  preview over 300 milliseconds (0, the default: at once).
- Restore every setting (Game Options) puts all three back to their defaults.

### Smoothing, roughening, the coast, mirroring, the slider and the relief (round 456)

- **Smooth** and **Roughen** (the second page): dragged over borders, Smooth makes each pixel the sector most of its
  neighbours are; Roughen makes borders ragged the generator's way. **Coast** paints sea with a ragged edge.
- **Mirror**: the left half copied onto the right, mirrored (Shift+click: the top onto the bottom), for fair skirmish
  earths. The copies are new sectors; a sector across the middle stays one; a home on the first half gives the other
  side's home its mirror. Locked sectors don't stop it (they're copied like the rest).
- **Brush 63** is a slider: press on it and drag left or right (1-300, the bar under the name its share). **Size**:
  map (the earth's pixels, as before) or screen (the same on screen at any zoom). [ and ] still step it.
- **Shift+click** with any brush draws a straight line from where the last stroke ended.
- **View** (or V): flat colours, or shaded by the earth's relief (lit from the top left, higher land lighter).
- **Ctrl+F4** from the drawing goes straight to a sector's battle map in its editor: the earth is started as a campaign
  for the editor (its slot and name asked as any), then the selected sector's battle map (the colour picked, or the
  sector under the mouse) opens. Make the drawing first if it's changed: a battle map is the made earth's.
- Script words: `smooth X Y R`, `roughen X Y R`, `coast X Y R`, `mirror` and `mirror vertical`.
- The drawing's layout can be mirrored or flipped (WoWRevived.ini, `[Editor] "Mirror layout"=1`: the colours on the
  right and the buttons from the right; `"Flip layout"=1`: the buttons at the bottom, the status at the top). The map
  and the text stay as they are.

### Sector tools, the wheel and drawing scripts (round 455)

The owner: "cycle mouse wheel to add new sectors and it could have another toggle to randomly add them or add them all
from a point, either selected or hovered"; "making sure everything can always hook into and or call everything freely
for the moddability".

The bar has a second page (**More tools**, or Tab; **Paint tools** goes back):
- **Split**: a click cuts a sector in two halves of the same size across its longest way, the cut ragged.
- **Merge**: press on a sector and let go over the one it joins (a home on it goes with it).
- **Take out**: a click takes a sector out; the others wobble in to fill its place, keeping their shares.
- **Even out**: every sector settles to the same size. **Shake**: the borders made afresh, every size kept.
- **Lock**: a click locks a sector (a yellow frame round its number) or frees it; the jelly, Place sector, Split,
  Merge and Take out leave it alone (the brushes still paint it).
- **Renumber**: the sectors numbered again in rows from the top left; homes and locks follow.
- **Wheel**: zoom (as before), add (up drops a sector in, down takes one out) or grow (up grows a sector by a quarter,
  down shrinks it); + and - still zoom. **Random**: on, anywhere on the land (or any sector); off, **At** the mouse or
  the selected sector (the colour picked). What's wheeled while the sectors settle waits its turn, up to 12.
- **Scripts**: the drawing scripts in Multiverse\Scripts (the main folder's and every mod's on); a click runs one, and
  one Ctrl+Z undoes all of it. Four come with the game: Three more sectors, Even and shaken, Split four, Fill to
  thirty.

**Drawing scripts** are text files, a tool a line (`#` starts a note). X and Y are earth pixels or shares (`40%`), S a
sector's number or `random`:

    add X Y | add random | add at S     a new sector dropped in (the jelly)
    remove S                            a sector taken out, the others filling its place
    grow S F                            grown or shrunk (1.5 or 150%)
    even | shake [N]                    every sector the same size | the borders made afresh
    keep P                              Keep shape, 0-100, for what follows (50 to start)
    split S | merge A B | renumber      as the buttons
    move S DX DY                        (round 484) sector S's whole outline moved by DX, DY (pixels or %, may be minus)
    lock S | unlock S
    brush V X Y R | sea X Y R | line V X Y X2 Y2 R | fill X Y V
    border X Y X2 Y2 R                  the border of the sector at X Y pulled to X2 Y2
    place X Y                           a new sector plugged in, the others pushed into a ring
    home human S | home martian S
    seed N | repeat N <line>

The same script and seed make the same earth. A line that isn't understood, or can't be done (a 31st sector, a locked
one), is named and the rest still run. On the command line, headless: `WoWEngine --draw-script <script> <out.png>
["<seed line>"]` runs one on the earth a line makes and writes the drawing as a picture in the drawing's colours (one a
drawn earth reads back); exit 0 when every line ran, 1 when one didn't. In code, every tool is a function of
warmap/Drawing.h on a picture, its change an undoable stroke: the screen, the scripts, the command line and the tests
all call the same ones.

### New sectors and new brushes (round 454)

The owner: "we could just draw a new sector rather than an existing sector by default"; "generate a whole new sector
similar size to the others and bounce the others around their existing volume ... like jelly, still attached, but
one piece maintaining volume"; "try to maintain shape too ... a tool slider".

- **Add sector** (the tool the drawing opens with): a click on land drops in a new sector the size of the others. For
  about a second the sectors wobble like jelly to make room: each keeps its area (shrunk by its share of the new one),
  stays one piece and keeps a ragged border; the land's outline doesn't change. **Keep shape** (0, 25, 50, 75, 100%,
  a button that cycles) holds each sector to where it was. Ctrl+Z takes the new sector out in one step.
- **Place sector**: a click plugs a new sector in; what was there is pushed outward into a ring round it.
- **Border brush**: dragged from inside a sector, it pulls that sector's border along, land only, its edge ragged
  like the made earths'.
- **Brush** and **Fill** paint a new sector each stroke until a colour is picked (a swatch or a right click); **New
  sector** turns that back on. The brush starts larger (an earth's width / 40).
- All 30 sectors drawn: the tools say so (30 is what the saves hold for now; more is V034-PLAN.md 1.10).
- (Round 492, the owner: "if you try to draw twice at 30 sectors it can warn and then make a larger map than the original could handle") **Past 30**: the first time all 30 are drawn the tools say so, the original's most,
  and the next try goes past it, up to the engine's 50; the swatches become 1-25 and 26-50. An earth already past 30
  opens ready to draw on. The earth editor's Add does the same at 30. Such an earth plays and saves in WoW Engine
  only (its save's sectors 31 on in the engine's own block, SAVES.md).

## The war map editor (round 379; since round 451 "Reshape by points" on the drawing)

The earth editor's **War map editor** row (or a double click on its earth, round 380) opens the earth as the war map shows it (painted the side's own way,
filling the screen), to change it by hand and see it made again at once:

- **Drag a sector**: press on it, let go where its middle should go; the borders form round it again (a move, kept
  in the line's `moves=`).
- **A** adds a sector where the mouse is (a new point after the drawn ones, so the others come out as they were);
  **Delete** (or X) cuts the sector under the mouse, its land going to its neighbours (the line's `cut=`, at least
  two kept); **+** and **-** make the earth larger or smaller, its shape kept, **[** and **]** narrower or wider (the
  moved points go with it); **a border line** pressed and dragged moves it (round 388: one sector grows into the other, by their pulls); **M**
  merges the sector under the mouse into the neighbour it shares the longest border with; **jelly drag** (round 383, J turns it off): the sectors near the one dragged follow it, less the further they are, so
  sectors roll round each other; **a sector dragged out to sea** raises an island under it, wholly its own (a sea
  link joins it; the Martians have no boats); **W** (round 404) paints sea where the mouse is and **Shift+W** land, a fiftieth of the earth across, kept in the
line's `paint=x:y:r:land` (a painted lake stays a lake, a painted island stays however small); **the line's `edges=a:b:r`** (round 390) sets one border's own roughness (its two sectors' points; 0 straight to 100, on rough='s scale; round 392: **E** over a border in the war map editor roughens it a step, **Shift+E** smooths it; **F** bends it along the earth's fractal, a quarter more each press, **Shift+F** none, `a:b:r:f`); **L** steps the pull from the land (0-100%, `landpull=`: sectors on
  high ground reach further, those on the low coast less); **Shift with the wheel** grows or shrinks every sector on
  that side (nearer the same home); **the mouse wheel** over a sector grows or shrinks it (round 382: its pull, 25-400%, the line's `grow=`; a grown
  sector takes its neighbours' land, a shrunk one becomes an enclave); **R** resets the hand edits (moves, cuts and
  pulls) and **N** gives a new seed (round 380); **H** shows the other side's look; **Backspace** steps back through every change, in this
  editor and the earth editor (the last 500 lines); **Escape** goes back.
- Every change is a line, so a hand-made earth is still a seed and its edits, saved, dumped and played as any other.
- The earth is made on its own thread after each change and painted on the main one (about 0.6 s at the default
  size); `WOWENGINE_EARTH_SYNC=1` makes it at once for the headless checks. Checked with the agent: a drag, an
  added sector, a cut and its undo, H.

**The looks**: a made earth's war map is painted from blocks of the side's own map, or (round 379, the owner: the
Martians' "dont come out that nice ... try some simpler layered map and colour rules") in layers by height: six
bands along the side's own land colours, lit from the north west, a darker line between bands, the sea in three
bands by depth, and the earth's own borders drawn dark. `[Modern] "Layered war map, Martians"` (on) and
`"Layered war map, Humans"` (off) choose; the blocks stay as the other choice.

**Painted from the relief** (round 524, V034-PLAN.md 3.1a): the third look, 2 in either setting. `warmap/EarthPaint`
measures the side's own land and sea colours from its map over its sector map (the commonest 32 and 12, outliers
left out), then paints each pixel as a colour first: the land from the plains' commonest colour towards the hills'
darker ones by its height, lit from the north west by the slope of the relief blurred over about 10 pixels (a fifth
of its grain kept), the sea from the shallows' colours by the coast to the deeps'; the nearest of the side's colours
is taken with a 4 x 4 ordered dither. One piece, no seams, and the sectors' tints work over it as on the original.
`wowdump --earth-picture <Dat.wow> <line> <H|M> <out.bmp>` paints one outside the game.
Round 525: its rivers (`[Modern] "Rivers on made earths"`, the area of land a river needs, 0 none): `warmap::Drainage`
fills the relief's hollows by a priority flood from the coast (with a little hash on their floors, so a river wanders
across), counts the land draining through each pixel, and paints a river where the count passes the setting, a
pixel wide, two past four times it, three past sixteen; in the sea's colours, still land in the sector map.
Round 526: the look's settings (`"Relief light"`, `"Relief height colours"`, `"Relief dither"` in hundredths,
`"Relief shallows"` in depth) and each side's colours file, `Multiverse\Colours\Humans.txt` / `Martians.txt`:
`land` and `sea` lines of palette indices (1-255), `plains`, `hills`, `shallow`, `deep` lines of #RRGGBB; `#` starts a
remark; what's left out keeps the measured. `wowdump --earth-picture` with `WOWENGINE_COLOURS_OUT=<file>` writes the
measured ones (a file ready to edit), `WOWENGINE_COLOURS=<file>` paints with one.
Round 527: the colour brush. `tint=x:y:radius:RRGGBB,...` in the seed line (map pixels, as paint=), each a soft
circle of colour (weight (1-d²)², up to 0.9) mixed into the colour the light is applied to; inside a strong one the
nearest of all 255 palette indices is used. In the war map editor T paints one at the mouse (radius a 25th of the
map, at least 16), Shift+T steps the colour.
Round 528: the four relief settings are also on the Colours page, Made earths' look, as sliders ("As made" puts them
back).
Round 529: `[Modern] "Human map grid"` (degrees between lines, 0 none), `"Human map grid folds"` (hundredths of the
original's), `"Human map paper rows"`: the original Human map's graticule (WARMAP.md) over a made earth's sea, at the
original's scale, its upright meridian as far across the canvas and 50 north as far from the bottom as on HWM.
Round 530: `real=<name>`, a real earth: `Multiverse\Real\<name>.asc`, an ESRI ASCII grid (header ncols, nrows,
xllcorner / xllcenter, yllcorner / yllcenter, cellsize, NODATA_value; rows of metres from the north), laid on the
canvas through the original's projection (WARMAP.md "The Human map's grid"): land above 0 metres, relief the square
root of the height, the sea's depth its shallows and deeps, islands of 300 pixels and more kept; the seed lays the
sectors. A file not found is logged and the earth is made as without it.
Round 532: `realat=<lon>:<lat>` (degrees, east and north positive) puts that place at the canvas's middle, upright
(no shear or turn), and `realscale=<percent>` scales it (100: 274 pixels a degree of latitude; 5-400); without realat
the original's own projection, scaled about the canvas's middle. Past the file's edge its edge's sea carries on.
Round 533: `[Modern] "Martian map weather moving"` (0 off, 1 on): with Martian map weather on, thin cloud drifts over
the sea (two fifths as strong over the land) as the Martians' map is shown: two layers of a 256-pixel cloud that
wraps, made from the seed, laid over the drawn map each frame (nothing in the game or its saves changes).
Round 534: `lands=2`, made battle maps with scenery (experimental): as lands=1, and the borrowed sector's own
scenery (dat\<sector>.nsb) kept where the made land lets it stand (landmaker::KeepScenery): trees on dry ground of
slope 5 or less, else moved to the nearest such cell within 4, else left out; anything else only where its slope is 3
or less and no water lies within 2 cells; bridges only still over water. Written as dat\mvNN.nsb (skNN in a battle
skirmish) each battle and loaded in place of the original's. The arena, six seeds, lands=1 against lands=2: the same
side won each, the undecided stayed undecided.
Round 535: made battle maps look made: the ground the original's painting draped over the new heights
(landmaker::WriteClsDraped: each pixel the texel the original drew at the same place on the ground), the kept water's
banks eased (landmaker::EaseShores: no land above 3 + 5 a vertex from the water) and no water of its own (MakeLand with
water 0: the original's rivers, lakes and sea are the map's). Six seeds in the arena against the original's land: the
same winners.
Round 536: made battle maps laid out as the original's: the made heights given the original's own in rank order
(landmaker::MatchHeights), the original's ground kept round each solid scenery object (RestoreBuiltGround: within 3
vertices, blended to 12) and no slope past 4 a vertex (LimitSlopes); then every house, lamp, fence, wall and bridge whose
cell is dry kept where the original put it, unseen markers always, trees moved as before. wowdump --scenery-survey
counts them for every sector.
Round 537: made battle maps' slopes measured as the original's (landmaker::SlopeNibble at the map's height scale, in
world units, fitted to the original's 30 ATMs), so the original's ground kept round towns no longer walls in pockets;
a solid thing in the original's water kept there (the borrowed map given to KeepScenery); a land cell whose corners
all sit at the water stays land as the original's.
Round 531: `[Modern] "Martian map weather"` (percent, 0 none): the Martians' picture of a made earth with cloud over the
sea (noise warped by noise round seven vortices from the seed, a veil under it), thinner over the land, and an
orange haze strongest within about 500 pixels of the map's edges.
Round 539: `lands=3`, the original's towns moved by the seed: each town, village and farm swapped whole (scenery,
ground, painting) with an empty square of open country elsewhere on its sector, clear of the water, bridges, other
towns, the bases' sites and the entry points.
Round 538: the original's battle maps catalogued (docs/CATALOGUE.md, `wowdump --catalogue`), the pattern made towns
will follow; a larger British Isles noted (TASKLIST G5): today `real=` with `realscale=`, later `shape=original` scaled
with more sectors fitted to the original's, and battle maps larger than the borrowed one.
Round 540: made battle maps keep the original's highest ground (landmaker::KeepHighlands), so the crags it painted
on its ridges stand on ridges.
Round 541: `lands=4`, new villages: copies of the sector's own villages put in open country by the seed, as well as
lands=3's moves; every made cell kept drawable.
Round 542: a real earth's lakes and borders: `Multiverse\Real\<name>.water.asc` (1 water, 0 not) and
`<name>.regions.asc` (a whole number a region, 0 none), ESRI ASCII grids as the heights, each optional. The water is
water whatever its height, lakes of 20 pixels and more kept; the sectors are the regions, filled across the land,
the smallest merged into the neighbour with the longest shared border until there are no more than `sectors=`.

**The original's earth** (round 384): a war map skirmish on the British Isles has the earth editor too, showing its 30
sectors each in a colour (read from the game's own sector map); its Sectors row steps between "the original's (30)"
and made earths of 2 to 30.

**Original or custom**: a made earth's row on the Skirmish menu says "Custom:" in red, and the save editor's
Multiverse saves are red too, so what's the original's and what isn't is clear at a glance.

## The owner's notes, round 382 (to be worked on next)

- **Living borders**: a mode where each side's buildings and fences dictate its borders, so the sectors' shapes
  follow its forces (bounded, a certain amount at each place); capitals (a sector's middle) that move by the seed.
  The first step is in: each sector's pull (`grow=`).
- **Roads**: the roads on the made war maps (laid in from the side's own map by the painting) came out well: use
  road nets to shape sectors, or levels made around roads, merged with the coasts' algorithm.
- **3D buildings from their own models**: the buildings' IOB models are real 3D (the Human HQ exported to OBJ shows
  its top, front and two sides); draw them as models with the 3D and rotation toggle, the missing faces shown as
  they are or mirrored, and a simple in-game model editor to finish them (the HQ lacks two walls and a corner).
- Every setting that changes anything can be the player's and can be carried in the seed.

## The owner's notes, round 380 (to be worked on next)

- **A level editor for the new engine, with the original's restraints as a toggle**: everything free-flowing by
  default; only war map editing, battle map editing and save editing held to the original game's formats when
  "compatible with the original" is on, and then the editors keep to its bounds (30 sectors, its map sizes, one HQ,
  its types and counts; ENGINE_LIMITS.md).
- **Everything exported in the original's formats when compatible**: the war map pictures (HWMHI / MWMHI and the
  sector map, the mini-maps, the borders) and textures as .SPR, the battle maps as CLS / ATM in MAPS.WoW, the
  scenery as .nsb (in: round 376's pack). The war map's sectors and borders are tables in WoW.exe, so a new earth in
  the original needs those tables written into the exe: a "soft transfer" patch (beside WoWPatches), the one step
  that makes a new war map playable in the original executable. Until then the pack carries the battle maps only.
- **Saves tied to what they were made on**: a save made on a custom campaign or a made earth is kept with it (its
  line, its campaign) and carries its sector names.
- **Sector names**: names made for places (the generator's, from syllables; a name-to-place generator to grow
  from it); the Martians always call sectors by number. Sectors bounded at **999** by default (the saves' three
  digits), a toggle past it; **30** the original's, and the bound when compatible with the original.

## The owner's notes, round 379 (to be worked on next)

- The war map editor to grow into the full one: drag border lines themselves (X4), merge and split, the viewfinders
  (X10) with the warning that what's outside isn't kept and the earlier file kept as `.previous`.
- **Clean-up buttons**, each with a clear warning: clear the logs and the `.previous` files, clear the replays (from
  the replay menus), and settings chains throughout.
- **Original or custom everywhere**: wherever a map, mode, player count or bot count is chosen, loaded or played,
  the original's plain and anything else marked ("Original:" / "Custom:", red), where the text fits: the war map
  itself, Load Game, the battle map; the counts (1 or 2 players, n bots, n sectors) said with it.
- **Defaults flow into the original**: every default leads to the original game's own maps and rules; the made and
  larger ones only when chosen.
- **One last look through everything** before a release with the new features (code, menus at 640 x 480, every
  language, the readmes, the checks).

## The owner's notes, round 378 (to be worked on next)

- **Viewfinders for cutting down to the original's limits** (not built yet; round 376 noted the battle map's):
  a battle map's viewfinder is a square the original's largest size, dragged over a large map's mini-map; a war
  map's is a **square or a circle** (toggled), its radius zoomed in and out within bounds, dragged over a large
  earth's mini-map, the generator doing its best to cut out **30 sectors** inside it as a new earth, with prompts
  to save or back up and the seeds kept in the logs.
- **Factions and players**: more than two factions, but only ever **two live players** with any number of bot
  factions; the real-time war map and battle map play noted before could reach 30 players, and in theory more
  players and more sectors, so everything is to flow dynamically by count, nothing fixed at two.
- **Realistic maps first**: catalogue how the original battle maps were made (where lamp posts stand along roads,
  which buildings line streets, boat yards in little bays) so generated maps place them the same way: "a generator
  of sorts in the bounds and frames of those original maps", with free rein across the whole system beside it.
- **Mash-ups**: two Grampian Mountains, or London with two Houses of Parliament and Big Bens, roads and buildings
  placed at random within the original's rules; random single-map skirmishes on them.
- **Fractals** (docs/FRACTALS.md): a tool and a toggle (wacky and wonderful maps), never the default; they could
  be colours, patterns or roads; fractal sectors suit the Martians, to be emphasised.

## The owner's notes, round 377 (to be worked on next)

- **Made maps shaped like the originals**: the generation steered by the original battle maps (their orientation,
  layout and character worked out first), with the Grampian Mountains and London as the two poles; a larger, more
  circular, "finished" Grampian Mountains as a style or preview.
- **Crossover presets**: duplicate battle maps with two Martian or two Human settlements, or London against the
  Grampian Mountains.
- **Skirmish bases**: maps made with two built-up bases; a scale for how built up and fortified, a scale for how many
  units, or everything chosen by hand through the editors, the skirmish's setup flowing into the editor and back at
  any point. Never during play, except single player, and then with a warning and a check that it's meant.
- **Map files kept like the logs**: as `.log` and `.previous.log` (and the replays), a `.nsb` and a `.previous.nsb`
  (named to match the logs) so a map saved over can be had back.
- **The original's lock**: every unit, building and thing placed kept to what the original allows when its limits
  are on (one HQ a map, the original's types only, its counts and its other limits); WoW Engine's own maps free of it.
- **Rules from Sieve**: bases and maps laid out by fractals and ordering systems, either Sieve itself or its fractal
  rules copied in (Potentia's Sieve, the owner's), for battle maps and war maps alike.

## The owner's notes for it (rounds 368-371), kept

- **Draw the earth by hand**: in the editor, drag sectors' borders, add and remove points, draw a sector's shape,
  add, cut or join sectors, smooth or roughen an edge ("connect the dots"): an earth from the seed, then edited, its
  edits kept with its line (a hand-made earth is a seed plus its edits).
- **Everything one editor**: the earth editor, the save editor, the campaign maker, the reskin dump and a battle
  map (level) editor as one workflow, down to the last pixel or joint in the long run; the battle maps are numbers
  drawn by the renderer, so the original levels become editable the same way (study the real maps to learn how to
  draw levels: their streets, bridges of each kind, each faction's special buildings).
- **Scripting**: missions, mini scenarios and special tasks on the war map and the battle map; custom campaigns
  with them.
- **Extensible data**: OBJ.ojd's unit and building types, voices and sounds, all extendable by mods; whole new
  factions in place of Humans and Martians, a game barely recognisable; menus and sub-menus as classes laid out from
  text (an ini-like layout a mod can move things around in), drawn by the engine's own methods.
- **The seed system free-flowing and infinitely extensible**: a "Christmas re-release" of the game with all of it.
- **Seeds everywhere** (round 372): wherever a seed can be typed or is saved, it can be loaded back from any place the
  game saves one (the Skirmish menu's seed box, the earth editor, records, dumps); seed boxes take Ctrl+C and Ctrl+V;
  seeds saved in chains or series, so a mod can hold several maps used together.
- **Railways and the cut features**: the railway tracks in the original's battle maps found, tracks a placeable piece
  and the stations only on them, what they did worked out from the economy and TEXT.ojd (economy boosters, sending
  resources); the Matter Transfer Station; the cut units, buildings, moves and voice lines TEXT.ojd and the data keep,
  noted and brought back where they can be.
- **Toggles to 3D** for mods with real 3D buildings; anything changed or extended.

- The mouse wheel through seeds is the editor's (a seed being played stays as it is); the seed can always be dumped,
  and a replay notes its seed (records already name their settings line).
- The mini-map must grow with the earth: an earth wider or taller than Britain needs its own mini-map box (the
  game's 100 x 170 is shaped for Britain), scaled to the earth; with MV5.
- Generated battle maps need their own small maps (maps\hmin / mmin) made with them.
- Make every algorithm free-flowing and controllable (a setting each, in the seed line), so the earth, its look and
  its art are all one seed; "even the art can become a seed".
- Earth itself as a seed: a seed line whose land is drawn from a map of the real coasts (a height field given in
  place of the noise) at the original's scale; Britain as one earth among the rest.
- Plan the full-map mod with care, everything seeded.

- Change the seed while looking at the map: the mouse wheel over a sector, or over several picked, stepping through
  seeds so the earth flows ("it could look fractal"); other controls to travel the state space it makes.
- Battle maps from the earth: their land, streets and factories generated as the originals are laid out (the
  ground's colours are drawn from simple numbers); the war map's look per sector from its battle map's heights and
  ground, so a sector isn't one colour; every sector a player's with an HQ each, limits on the seed's settings like
  a rubber band.
- New simple boxes for the war map's mini-map (the game's are made for Britain's shape).
- Mods: an earth's seed kept in a mod and reused under any look; custom buildings and models; rotation and a first
  person view for mods with real 3D buildings, behind a flag in the mod's own settings.
- Replays: the last hours of play always kept, small (the orders, as the records are), so something just seen can
  be replayed even if recording wasn't on; replays faster or slower with the game's own speed control; filmed at
  any view; "a full movie editor, save editor, game editor, seed-flowing interface". The orders may one day be
  reduced to simpler instructions still.
- Seeds from other systems (Sieve's generators, perhaps); factions from throughout the multiverse; a research menu
  of one's own; menus built and scripted in the game, after the generation is done.

## What it is

A mode of its own, **Multiverse**, beside Campaign, Civil war, Custom campaign and Skirmish. Each game is one
"earth": a war map of N sectors and a battle map for each, all made from one seed. The same seed and settings always
make the same earth, on any machine, so an earth can be named in a line of text, shared, replayed, raced and built
on.

- **Sectors**: from 2 up to a maximum the engine can hold (the original's 30 the default; past 30 the counts that
  are a byte or a fixed array in the original's form are the limit to lift first, SKIRMISH.md "Extending the
  ranges"). Small earths (2-6 sectors) are quick duels; large ones are the many-players games.
- **Players**: more sides fit naturally, since an earth is made for its player count: each side gets a start
  region of fair size and distance. The many-sides work (M3, M4, M6) is what this builds on.
- **Factions**: Humans, Martians, or a mod's own (the faction a mod defines; the Martian or Human rules under it
  until a mod's rules exist).

## The seed line

Like a skirmish's (SKIRMISH.md "The settings"), one versioned line, every value in a range:

    v1 kind=multiverse seed=<seed> sectors=<2..max> players=<n> factions=<list> land=<style> water=<amount>
       rivers=<amount> towns=<amount> resources=<amount> start=<rule> mods=<folders>

The generator reads only this line (and the named mods' files), so the line is the earth. Values not given take
their defaults; a newer engine reads every older version the same way it did (records stay replayable).

**Dump map seed to text**: in a multiverse game, Escape (paused), Options, Dump map seed: writes the line to
`Multiverse\Seeds\<name>.txt` and says where. **Start from a seed**: the Multiverse menu lists those files and takes
a line typed or pasted. A seed file can sit in a mod (`Mods\<mod>\Multiverse\Seeds\`), so a mod can ship its earths.

## What the generator makes

1. **The war map**: the sectors as regions on a generated land mass (a Voronoi-style split of a height field),
   their links (who borders whom), the sea and rivers between, the towns (the resources a sector gives), each
   side's starting sectors, and the war map picture drawn from those (terrain shaded by height, borders, names
   made up from the seed).
2. **Each sector's battle map**: the land heights (as a LAND<nn>.CLS holds them), the ground (.ATM), the roads,
   rivers and bridges, trees and scenery, the towns' buildings, placed by rules the original's maps follow (where
   the game's units can and can't go, bridges where roads meet water, deployment edges facing the neighbours).
   Made when a sector is first entered, from the seed and the sector's number, so a 200-sector earth costs nothing
   until it is played.
3. **The mini maps** and anything else a sector needs, the same way.

Everything a sector needs is in the engine's own forms, so the battle map, the AI, saves and records work on a
generated earth as they do on the original's. **Dump this earth** writes its files as a mod (`Mods\<seed name>\`,
MAPS\ and the war map's files): an earth kept, edited by hand and shared like any mod, or reused under any other
mod's look.

## Saves

The original's saves can't hold a generated earth, so the mode gets its own folder:

- `SaveGame\` stays the original's: saves the original game loads (and the engine's campaigns and civil wars, as
  now).
- `GameSave\` (new): saves only WoWEngine loads, the multiverse first (a save holds the seed line and the earth's
  state; the earth itself is made again from the line). Later, other engine-only modes may move here too.
- Each folder gets a `README.txt` saying what it is for, which saves in it the original game loads and which it
  doesn't, and where the other folder is.

## Order of the work (when its turn comes)

1. The seed line, its menu and the GameSave folder with the two readmes.
2. War maps: 2 to 30 sectors, links, start regions; drawn; played with the existing battle maps reused for each
   sector (picked by the seed) so the war map can be tested on its own.
3. Battle maps: heights, ground, water, roads and bridges, scenery, towns; checked by the route finder and the AI
   in the arena on many seeds (every generated map playable by both sides).
4. Dump map seed, Start from a seed, Dump this earth as a mod.
5. Past 30 sectors; more players and bots.
6. Records, sweeps and the configuration checks for the mode (every seed a test).
7. The showcase mod on top.

## Translate to the new format (round 393, the owner)

On the original's earth (Sectors: the original's), the earth editor's **Translate to the new format** row makes the
British Isles again as a made earth: `shape=original` in the line takes the land from the original's sector map
(every island kept, the Isle of Man among them) and puts each of the 30 sectors' points at the middle of the original
sector, its size the original's 1498 x 2544. The borders then form round those points as a made earth's do, so it's
what the original's map looks like in the new engine, and from there every editor tool works on it (drag, merge, add,
grow, roughen, fractals). A place to start a map for the original's limits from, or just to see. The front end hands
the generator the original's sector map (`warmap::SetOriginalShape`) while the original's pictures are in use.

(Round 441, the owner: "our engines version procedurally generated of the british isles ... the same size and map
sort of but generated") with its 30 sectors all there it plays as the original's map does: the original's numbers
and names, London (30) and the Grampian Mountains (3) the homes, each sector its own battle map, the original's
pod sectors; only its borders and land are made. Its border lines come in as land (they had been taken for sea,
leaving 30 islands joined only by sea). `WOWENGINE_DEBUG_EARTH=1` prints each made sector's neighbours and waypoint.

(Round 461, the owner: "generate the original maps in different ways such as the human main base being the grampian
mountains, but not altering the general topology or artwork, such that the original is always acting like a lens on
all implementations and generations between all scales and faction combinations".) Already: this earth with
`homes=3:30` has the Humans at the Grampian Mountains and the Martians in London, each sector keeping its own battle
map. Still to come (V034-PLAN.md 2.17): the original's own map, its borders and pictures as they are, with the homes,
the starting HQs, pods and garrisons put by the line, for every pairing of factions.

## This seed, explained (round 394, TASKLIST A5)

The earth editor's Files menu, **This seed, explained**: the line taken apart, four keys a page, each key's value as a
row (red where the original game's value differs: the per-group count, the size, the sectors, made battle maps) and
under it what the key is and its range, in the game's language. The texts are `core/SeedKeys.h`; a test checks that
every key a full line can carry has one in all five languages.

## Ctrl+wheel grows a sector (round 464)

On the drawing screen Ctrl and the wheel over a sector grow it (up, a quarter larger a step) or shrink it (down), the
jelly pushing its neighbours, whatever the Wheel button's mode; the plain wheel keeps that mode (zoom by default).

Round 611 (TASKLIST A6f, the owner: "generated railways will become a part of the seed, we should also ensure they
actually flow from battlemap to battlemap as if they were connected"): `rails=` (0-100, the earth editor's Railways
row: none, 25, 50, 75 or 100%), the share of the earth's land links that carry a railway, each link's drawn from
the seed (the same both ways). A battle's map has a railway leaving at each such neighbour's entry point, the
neighbour's map one facing back, meeting at a junction the sector's seed places; on the original's maps or made
ones. docs/BATTLEMAP.md "Railways" has the details.

**Round 613: made battle maps by default, their ground kept, the war map in relief.** The Skirmish and Multiverse
menus now start with made battle maps (lands=4); a seed line without lands= still means the original's maps. A made
map keeps the original's ground class per cell where it keeps its painting (roads, railway bed, fields, rock, crags,
the three water depths), and a made earth's sectors take the AI build sites of the map they borrow (warmap::LandOf).
The war map of a made earth is painted from its relief for both sides by default (Colours, More colours, Made earths'
look). docs/MAPGEN.md analyses the battle map structure and plans the fully generated map.

(Round 614) A made earth's war map pictures (MapGType, the sector map and the region map) are carried on to at least
1921 x 1081, the earth at the top left and the sea (or 0, no sector) beyond, so a 1920 x 1080 view scrolls to every
edge; places keep their coordinates and the mini-map works from the earth's own size. A made battle map's railways lie
on graded beds ([Modern] "Level made railways", docs/BATTLEMAP.md).
