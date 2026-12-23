# Patch notes

(Round 403, the owner: "we should start to keep an accurate log of patch notes as I only give rough commit names and
numbers".) One entry for each update zip, newest first: what changed for players, then what changed underneath. Each
round adds its entry here with its zip, beside README section 15, DISCORD.md, SIEVE-UPDATES.md and FINAL.md; the
entries are kept in agreement with section 15 (what the README tells players) and with the code, so the notes, the
documentation, the comments and what the game does stay one account. Updates before 389 are in DISCORD.md (players'
lines, round by round) and FINAL.md (the work, item by item). DISCORD-DECEMBER.md gathers the lines for the December
announcement.

## WoWEngine-update-656 (round 656, v0.3.5 update 656)

London's river carried on (the owner: "Carry London river on").

- **The Humans' home river** is now one of the earth's own rivers: the main stream through the home sector, broad,
  running down to the sea and upstream beyond the home, so it crosses the neighbouring sectors' battle maps too and
  meets each map at its edge. The war map shows it.
- **Still random**: its course follows each earth's own land, so every earth's runs its own way; near the home it
  bends round the base, which stands on one bank.
- Bridges where the roads cross it, on every map it runs through.
- A new generator, `mapgen=12`, for new seed lines; a line with `mapgen=11` or earlier makes the same map as before.
- Underneath: a test on two generated earths; version 12 pinned.

## WoWEngine-update-655 (round 655, v0.3.5 update 655)

Procedural battle maps are now the default (the owner: "Switch the default").

- **New games** on the Skirmish menu (battles and Multiverse earths) use procedural battle maps that follow the war
  map, with the round 654 hills, cliffs and capitals. The remixed maps and the original's are still on the menu's
  Battle maps row.
- **Your last choices**: if you last played with the old default (remixed maps), the menu moves you to procedural
  once; choose remixed again and it stays.
- **Old seeds** play exactly as before: a line with `lands=4` (or none) keeps its maps.
- The menu's row says "procedural" rather than "procedural (experimental)".
- Underneath: a test; the menu's kept line now always carries `mapgen=`.

## WoWEngine-update-654 (round 654, v0.3.5 update 654)

Big hills and sea cliffs on procedural battle maps (the owner: "Hills and cliffs first"), the homes shaped like London and the Grampians,
and the game over that couldn't be dodged.

- **Big hills**: two to four a map, each with a steep, shaded scarp on one side, as on the originals; the rest of
  every hill still climbable, and every road and building site kept off the scarps.
- **Sea cliffs**: about half of the coast rises steeply out of the open sea; the ways in and the boats' ways stay
  open.
- **The homes**: on a procedural map the Martians' home stands on a level plateau in three stepped rings (the
  Grampians' circle), and a broad river winds past the Humans' home, with bridges where the roads cross (London's
  river). On a Multiverse earth the homes take London's and the Grampians' own base plans round their capital HQs.
  A new generator, `mapgen=11`, for new seed lines; a line with `mapgen=10` or earlier makes the same map as before.
- **Game over can't be dodged**: in the original, a button pressed or a battle fought before the losing movie let
  the war go on after London fell. Now the ending comes at once and nothing can be started after it.
- **Losing the capital ends the game** (Game Options, Modern Gameplay, on by default): off, the war goes on after a
  home falls, until a side holds nothing at all.
- Underneath: a test for the hills, cliffs, ring and river; version 11 pinned; nothing yet tried in the game.

## WoWEngine-update-653 (round 653, v0.3.5 update 653)

Procedural battle maps made tidier and calmer (the owner: "Improve maps more"). A new generator, `mapgen=10`, for new
seed lines; a line with `mapgen=9` or earlier makes the same map as before.

- **No specks**: rock under 8 cells, brown or meadow under 16 and fields under 150 become the ground round them, and
  small holes of grass inside fields become fields, so the fields gather into larger farmlands and the rock into
  outcrops, as on the originals.
- **Smoother land**: the hills rounder and the low ground flatter, so there's level ground between the hills rather
  than ripples everywhere (16% of the land level, from 11%; the originals 30%).
- **Rivers bend**: a map's own rivers meander more, and the war map's rivers wander further across the battle map
  (but meet the next map at its edge as before).
- Measured: five earths x 30 sectors, every measure but the build sites within the 30 originals' range; the match
  with the war map as before (land 88.7-92.4%, coast 26.7-35.1 px, relief 0.72-0.83); the arena over 36 seeds: 13 battles decided against 17 on the originals, the same result on 30 seeds (25 with mapgen=9) and the same side ahead on 35 (33).
- Underneath: a test; version 10 pinned.

## WoWEngine-update-652 (round 652, v0.3.5 update 652)

Procedural battle maps made to look more like the originals before they become the default (the owner: "Improve maps
first"). A new generator, `mapgen=9`, for new seed lines; a line with `mapgen=8` or earlier makes the same map as
before.

- **Fields**: larger (14-22 by 10-16 cells), each mostly one colour of its own, so they read as a patchwork of
  fields as on the originals rather than a speckle; the ground's look is picked among the originals that have one
  for fields.
- **Broader patches**: the light and dark grass, meadow, brown and heath in patches about two and a half times as
  broad, and the war map's land cover followed as the commonest kind round each cell, so the ground isn't mottled
  (neighbouring cells change kind 7-13 times in 100, the originals 2-10, before 15-20).
- **Crags**: where the war map shows rock, the land rises in ridges up to 80 high, as the originals' rock stands on
  steep ridges, instead of rock painted on flat ground.
- **Necks to the ways in from the sea**: they wind, wider and narrower along their way, and the headland at the end
  is ragged, not a straight causeway with a round pad.
- Measured: five earths x 30 sectors, every measure but the build sites within the 30 originals' range; the map's
  coast 27-34 war map pixels from the war map's (27-59 before); the arena over 36 seeds: 14 battles decided against 17 on the originals (as in round 651), the same result on 25 seeds (29 before) and the same side ahead on 33 (34).
- A pack for WoW.exe from the same line is smaller (MAPS.WoW 119 MB from 146 MB): the fields' colours share their
  patches.
- Underneath: `procmap::PainterFor` takes a field colour per cell; a test.

## WoWEngine-update-651 (round 651, v0.3.5 update 651)

Phase 16 prepared: procedural battle maps measured for making them the default (the owner: "Prepare phase 16").
The default isn't switched: that's the owner's decision once the measures are seen.

- **The match measure**: `wowdump --mapgen-check` now also says how well each procedural map follows its war map
  ("match08    land 90.9%, coast 21.27 px, relief 0.80, rivers 7 of 7, roads 12 of 12") and all of them together
  (`match~`): the land and sea pixel by pixel, the coastlines' distance, the hills' agreement, the rivers and roads
  leaving the sector met on the battle map's edge. Five earths: 88-92% of the land agrees, relief 0.69-0.81, 87% of
  the rivers and all but 3 of 1,711 roads met.
- **The survey on five earths**: every measure but the build sites within the 30 originals' range on all 150 maps.
- **The arena** over 36 seeds on procedural and original maps: 14 battles decided against 17, the same result on 29.
  The arena's table now counts a battle that ended with a side down to three units or fewer (it had missed them).
- **A gallery** of a dozen sectors, the original beside the procedural map, for the owner's eye.
- For developers: `WOWENGINE_MAPGEN_OUT=<folder>` writes each procedural map the game makes (`mvNN.cls/.atm/.nsb`)
  to that folder, to look at it with the tools.
- Underneath: `procmap::MatchFrame` / `MatchMeasure`; a test.

## WoWEngine-update-650 (round 650, v0.3.5 update 650)

Phase 14: battle maps made faster (the owner: "Start phase 14").

- **Battle maps painted on all the cores**: painting a map's ground was 93% of the time it took to make; each row of
  it is now painted on a thread of its own. The maps are byte for byte the same as before (every sector of an earth
  and the pack for WoW.exe compared). Release build, four cores: the largest procedural map 0.72 s (was 2.3 s), a
  whole earth's 30 maps 22 s (was 46 s), the pack for the original game 20 s. The remixed maps (lands 1-4) are made
  the same way and are faster too.
- **How long it took** is in the log for each procedural map, stage by stage ("sector 8's map made in 410 ms
  (heights 12, ..., painted 360)"); `wowdump --mapgen-earth` prints it too (`WOWENGINE_TIMINGS=1` the stages).
- Nothing else changed: the map is made behind the Briefing as before, the earth's rivers, towns, cover and
  railways are worked out once an earth, and no disk cache was needed.
- Underneath: `landmaker::SetWriteThreads`, `procmap::Made::timings` / `totalMs`; a test.

## WoWEngine-update-649 (round 649, v0.3.5 update 649)

Phase 13 finished: procedural battle maps packed for the original game (the owner: "Finish phase 13").

- **Pack for the original game** (the earth editor) with Battle maps: procedural (`lands=5`) now makes each of the 30
  sectors' battle maps from the seed line, as WoW Engine does: the line's generator (`mapgen=`) and remade sectors
  (`sectorseed=`), the original sector's size, its ways in kept dry and joined by roads, the computer player's base
  sites (from the game's AI.ojd) kept level and clear. Each sector gets its own scenery (`DAT\N.nsb`) and both sides'
  mini-maps. Other lines pack the remixed maps as before.
- `wowdump --package "<a lands=5 line>" <game> <out>` does the same from the command line. A full pack: 30 maps in
  about two and a half minutes, MAPS.WoW 146 MB (the original's 116 MB, the remixed pack's 137 MB), nothing past
  the original's limits.
- Dump earth as a mod already carries the procedural maps in its seed line (`lands=5`, `mapgen=`, `sectorseed=`).
- Underneath: `package::Procedural`, `package::ProceduralRequest`, `PackMaps`' new last argument; a test.

## WoWEngine-update-648 (round 648, v0.3.5 update 648)

Phase 13 begun: make one sector's procedural battle map again (the owner: "Start phase 13").

- **Make this sector again**: on the Skirmish menus' earth (a Multiverse earth with Battle maps: procedural), Alt and
  the mouse wheel over a sector gives that sector another battle map; the sector shows its number (#1, #2 ...), and
  rolling back to none gives it its own again. The earth stays as it is (its coast, rivers, roads, towns, land cover
  and railways), and so does every other sector; only that sector's hills, fields, woods and the towns' streets are
  made again. A double click on the sector opens the new map in the battle map editor, as before.
- Kept in the seed line as `sectorseed=8:1,...` (sector:sub-seed, 1-999), so the game, its saves, replays and a network
  match all make the same map. Lines without it play as before.
- The battle map editor on procedural maps: its ground edits (`<save>.groundNN`) and placed scenery
  (`<save>.sceneryNN`) are kept as on any map (checked; nothing changed).
- Underneath: `skirmish::Settings::sectorSeeds`, `ParseSectorSeeds` / `SectorSeedsText` / `SectorSubSeed` /
  `WithSubSeed`; `MapPreviewMenu::CmdSectorSeed`; `wowdump --mapgen-earth` takes `WOWENGINE_SECTORSEED=8:1`; a test.

## WoWEngine-update-647 (round 647, v0.3.5 update 647)

The war map's railways are the battle maps' railways, and nothing is built on a railway any more (phase 2; the owner:
"not bad at all, I found a building on the railway so that is something to watch for but yes continue!").

- **No buildings on the railways** (every kind of battle map): a Multiverse earth with railways (`rails=`) lays them
  over the battle map, and on the original and remixed maps (Battle maps 1-4) the map's own buildings stayed where
  they were, so a house could stand on the track. Now, as the map loads, any building within three cells of the bed
  and any tree within a cell and a half are taken away (the log says how many). Saves and replays are unchanged.
- **Railways on the earth** (`mapgen=8`, the new default, with Battle maps: procedural, Match the war map on and
  `rails=` above 0): the earth lays each railway itself, between the chief towns of two neighbouring sectors (the
  pairs `rails=` picks, as before), over the land the easy way: along the valleys and the roads, round the hills, a
  river crossed only where it must be, never across the sea; where two lines meet they share the track. The war map
  draws them (Layered war map 2) as a dashed dark line, and each battle map lays the same line through it, so a
  railway leaves one map where it enters the next.
- The war map's towns and land cover now show on those earths whatever the Rivers setting.
- Measured (`wowdump --mapgen-check`, 12 sectors): unchanged without railways (122 of 132 in range).
- Lines written before keep their map (`mapgen=1`-`7`; with `mapgen=7` the railways are planned on the battle map as
  before).
- Underneath: `railways::ClearOfLines` (BattleMap::LoadScenery); `warmap::EarthRailways` / `RailwaysOf`,
  `ReliefLook::railPercent` / `railSeed`; `procmap::AddRails` (`Frame::rails`) and `FrameRailsWorld`;
  `BattleMap::Setup::madeRailLines`; `--mapgen-earth` writes each map's railways (sNN-rails.txt, with
  WOWENGINE_RAILS=N set); `--earth-picture` paints them; two tests.

## WoWEngine-update-646 (round 646, v0.3.5 update 646)

The war map's land cover is the battle maps' ground (phase 2; the owner: "Continue phase 2").

- **Land cover on the earth** (`mapgen=7`, the new default, with Match the war map on): each earth gets its own
  fields, heath, rock, woods and meadow. Rock lies on the highest and steepest ground (about 5% of the land), fields
  round the towns and along the roads on the low, gentle ground (16%), heath on the high ground left (10%), woods in
  patches (12%), meadow on low ground by water, grass the rest; the shares are set by rank, so a low earth and a high
  one both have them.
- **The battle maps follow it**: a procedural battle map lays fields in blocks where the earth has fields (one block
  in ten left as pasture), crags and sheer rock where it's rock, heath (ploughland and bare ground) where it's heath,
  meadow where it's meadow, and its woods where the earth's woods are (a few copses elsewhere), the edges between
  them curved rather than in the war map's squares. Neighbouring maps agree at their border.
- **The war map shows it** (Layered war map 2): fields a little lighter, woods and heath darker, rock paler, in the
  side's own colours.
- Measured against the originals (`wowdump --mapgen-check`, 12 sectors): every ground and woods measure within their
  range; rock now varies from map to map (0.1-8%) as the originals' does (0-22%).
- Lines written before keep their map (`mapgen=1`-`6`).
- Underneath: `warmap::LandCover` / `CoverOf`, `warmap::CoverKind`, `ReliefLook::cover`; `procmap::AddCover`,
  `Frame::cover`; `--mapgen-earth` writes each map's cover (sNN-cover.ppm) and trees (sNN-trees.txt);
  `--earth-picture` paints a procedural line's rivers, towns and cover; two tests.

## WoWEngine-update-645 (round 645, v0.3.5 update 645)

The war map's towns and roads are the battle maps' towns and roads (phase 2; the owner: "excellent work, repo updated, continue").

- **Towns and roads on the earth** (`mapgen=6`, the new default, with Match the war map on): each earth gets its own
  places, about three a sector on its flattest dry land (a river near is liked, the shore and the sector's borders
  aren't), the best of each sector a town where the sector is big enough and the rest villages and farms; each
  sector's places are joined by roads, and every two sectors that share a border by their nearest places, each road
  the cheapest way round the hills, crossing rivers only where it must and never following the shore.
- **The battle maps lay them**: a procedural battle map lays the earth's roads under it along their course (about two
  cells wide; a bridge or a ford where one crosses a river) and its settlements at the earth's places (within ten
  cells, on the flattest dry ground there), so the road that leaves one sector's map comes into its neighbour's, and
  the ways in and the bases are joined to that network. No towns or roads of a map's own any more.
- **The war map draws them** (painted from its relief, Layered war map 2): its roads a shade darker than the land, its
  towns and villages dots of its darkest colour.
- Measured against the originals (`wowdump --mapgen-check`, 12 sectors): every ground and woods measure within their
  range; roads 4.6% of the map (the originals 3.8% on average, up to 8.6%).
- Lines written before keep their map (`mapgen=1`-`5`); a game on such an earth starts about two seconds later (the
  roads are worked out once).
- Underneath: `warmap::TownsAndRoads` / `TownsOf`, `ReliefLook::towns`; `procmap::AddTowns`, `Frame::places`,
  `Frame::roads`; the frame pictures of `--mapgen-earth` show the roads and places; two tests.

## WoWEngine-update-644 (round 644, v0.3.5 update 644)

The war map's rivers are the battle maps' rivers (phase 2 begun; the owner: "yes move on to the procedural work next finish it up").

- **One set of rivers for both views** (`mapgen=5`, the new default, with Match the war map on): the earth's rivers
  are worked out once from its hills (every hollow filled so each runs to the sea, as round 525's rivers on the war
  map are) and each procedural battle map carves the ones under it, along the same course, wider downstream,
  wandering a little, in a gentle valley rather than a cut. A map has no rivers of its own any more, so two
  neighbours' maps have the same river where it crosses their border, and a river on the war map is on the battle
  map. A battle map has a river or two (a river needs a sixth of a sector's land draining through it on the average,
  whatever the earth's size).
- **The war map shows them**: on such an earth the war map draws those rivers unless `[Modern] "Rivers on made
  earths"` asks for others (the setting's 0 now means "the battle maps' rivers" there).
- Measured against the originals (`wowdump --mapgen-check`, two earths of 12 and 20 sectors): every ground and woods
  measure within the originals' range, as with `mapgen=4`.
- Lines written before keep their map (`mapgen=1`-`4`); without Match the war map, nothing changes.
- Underneath: `warmap::RiverFlow` (the drainage and each pixel's way down), `BroadRelief`, `BattleRiverArea`;
  `procmap::AddRivers`, `Frame::river`; `--mapgen-earth`'s frame pictures show the rivers; a test that the earth's
  river is carried onto the map and nowhere else.

## WoWEngine-update-643 (round 643, v0.3.5 update 643)

The procedural maps measured against the originals, kept the same on every machine, and their bases' ground kept
clear (the owner: "yes move on to the procedural work next finish it up").

- **Measured against the originals** (phase 1): `wowdump --mapgen-check <game> <earth seed> <sectors>` measures the
  30 original maps (water, grass, fields, rock, roads, shore, trees and buildings to the dry land, how much of the
  dry land is one piece, the slope, and how many of the computer player's build sites its buildings fit on), then an
  earth's procedural maps, marking each measure outside the originals' range, and prints both sets' averages. Three
  earths of 12-16 sectors: every ground and woods measure within the originals' range.
- **Bases' ground** (`mapgen=4`, the new default): no road or town paving is laid across a computer player's build
  site (the game won't build on road), so roads end beside a base. The sites a building fits on: 97% on made maps
  against 77% on the originals (the rest are at a map's edge or in the war map's sea, where the game already moves
  them).
- **Woods as dense as the originals'**: as many tree circles as the originals have for the dry land (13.8 to 1,000
  dry cells), so a small map isn't crowded and a large one isn't bare (before: about 480 whatever the size).
- **The same map on every machine** (phase 15): each generator's maps (1-4) are pinned whole in the tests (heights,
  classes, painted ground, scenery), which the Windows, macOS and Linux builds all run; a network battle's check
  takes in the land it began on, so two machines that somehow made different maps are told at once (out of step)
  rather than drifting apart later. Replays and records are unchanged.
- In the arena (the computer on both sides, six seeds), `mapgen=4` maps decide four battles as `mapgen=3` did three;
  the two left undecided are undecided on the original maps too.
- Lines written before keep their map (`mapgen=1`-`3`).
- Underneath: `procmap::MeasureMap`, `LandOf`, `Request::sites`; `BattleMap::LandHash`; `--mapgen-check` (and
  `WOWENGINE_MAPGEN_OUT` for its maps' files); a test pinning each generator and checking a site's ground.

## WoWEngine-update-642 (round 642, v0.3.5 update 642)

The rest of the settlements phase, one by one (the owner: "work through each one bye one until done", after round 641 named the causeway, railways,
walls and fences, and docks).

- **Ways in no longer stranded** (`mapgen=3`, the new default for procedural maps): a way in or a base site the sea
  or a lake would cut off is drawn on a headland of the coast, and if still apart it is joined to the main land by
  a neck of land nine vertices wide, before anything else is laid. Round 641's arena found a Martian machine stuck
  for good on the thin causeway such a place used to get (sector 4, seed 4F2A-91C3-0001-2); on the same seed now
  every way in and site stands on the main land and every unit there finds its route.
- **Railways on procedural maps**: on a Multiverse earth with railways (`rails=`), the battle map is made knowing
  where its railways will run (the same plan the battle map lays them by), so no house, farm or wood stands on the
  track's bed, and where a line crosses water there is a Railway bridge from bank to bank (up to 16 cells), or an
  embankment where the water is wider or runs to the map's edge. Bridges span all the water under the track, not
  only its middle.
- **Docks**: a coastal town (and half the coastal villages) has docks on the sea nearest it (water joined to the
  map's edge, never a lake or a pond), one set to a stretch of shore:
  two or three cranes on a paved quay about three cells in from the water's edge and 2.9 apart, a dockyard behind
  them joined to the streets, and the docks' sound, as the original maps measure.
- **Walls and fences** are not added: the original maps have none as scenery (their fences and walls are the
  players' own defences, built in play), so nothing of that kind is placed by the generator.
- Lines written before keep their map: `mapgen=2` makes round 641's map byte for byte (checked against round 641's
  own build on ten maps), `mapgen=1` round 640's.
- Underneath: `procmap::Version` 3; `Request::rails`; `Made` counts necks, railway bridges, embankments and docks
  and lists the docks' places (all logged); `railways::PlanFromPlaces`, shared by `BattleMap::LayMadeRails` and the
  front end; `wowdump --mapgen-buildings` gains a water column, `--mapgen-make` railways (`WOWENGINE_MAPGEN_RAILS`)
  and a `-rails.txt`; a `mapgen=3` test; the made map's seed in the log line.

## WoWEngine-update-641 (round 641, v0.3.5 update 641)

Procedural villages, towns, landmarks and bridges (the owner: "keep going with the next phases, villages and roads,
buildings could all be procedurally done rather than copied from the originals").

- **Procedural battle maps now have settlements** (`lands=5`, generator `mapgen=2`): farms, villages and sometimes
  a town, laid out by rules from the seed, nothing copied from the original maps' towns. A town has a grid of
  streets lined with terraces, houses and shops (each shop in its look for the street's way), a cotton factory with
  its chimney, a church, pubs and a school, its lots paved and its streets lit by lamps about six cells apart. A
  village has a street or two of cottages and timber houses with a pub, a chapel or church, a hall and a shop; a
  farm a farmhouse and a barn by a lane. The buildings stand beside the streets, spaced as the originals', on
  levelled ground, clear of trees, fields and rock, and never by the ways in or the bases' build sites.
- **Landmarks**, each by chance: a lighthouse on the coast, a water mill by a river, a windmill on a hill, a stone
  circle with standing stones, and a manor, an abbey or a castle.
- **Bridges**: where a road crosses a river or a lake's neck, a Country bridge (a City bridge in a town) from bank to
  bank; a ford only where the crossing is too long or too tangled for one.
- Lines written before keep their map: `mapgen=1` makes round 640's land without the settlements; new lines write
  `mapgen=2`.
- Underneath: `procmap::Make`'s phase 8 (`core/ProcMap.cpp`); `Request::version`; `Made` counts settlements,
  buildings, lamps and bridges and lists the settlements' middles (the log prints them); `wowdump --mapgen-buildings`
  measures every building type's footprint and how the originals stand it (docs/PROCEDURAL-MAPS.md 4b);
  `--mapgen-make` writes `<out>-buildings.txt`; a new test checks `mapgen=2`'s buildings and bridges.

## WoWEngine-update-640 (round 640, v0.3.5 update 640)

The procedural battle maps' first playable pass (the owner: "lay out a long task list and work through as many phases as you can").

- **Battle maps: procedural (experimental)**, `lands=5`: a Multiverse earth's battle maps made wholly from the seed:
  hills, coast and lakes, rivers, fields, rock, roads between the ways in and the bases, woods, painted with the
  original maps' own ground looks and given a mini-map of their own. Nothing of the original sector's map is kept
  but its size and its bases' build sites. Chosen on the earth editor's Battle maps row (it now runs on to
  "procedural (experimental)"), on the demo battles' page, or as `lands=5` in a seed line (`kind=battle` too).
- **Match the war map** (`landmatch=1`, the default with procedural maps): the battle map's coast, sea and hills are
  the war map's own under the sector, and units come in on the edge facing the sector they came from (a neighbour to
  the north of it on the war map: the north edge). `landmatch=0` makes the map from the seed alone.
- `mapgen=1` is written with every `lands=5` line: the generator's version, so improving it later can keep a saved
  game's map as it was.
- The menus' default stays the remixed maps (`lands=4`) until the plan's last phase; lines without `lands=5` play as
  before.
- Underneath: `core/ProcMap` (the generator, its frame on the war map, its ways in, painter and mini-map),
  `src/core/ProcLooks.inc` (the 30 original maps' looks per ground class, measured by `wowdump --mapgen-survey`), and
  `wowdump --mapgen-paint`, `--mapgen-make` and `--mapgen-earth` to look at maps without playing. Progress against
  the plan is docs/PROCEDURAL-MAPS.md section 4a.

## WoWEngine-update-639 (round 639, v0.3.5 update 639)

A plan, no change to the game (the owner: "lay out a long and detailed plan to making accurate battlemap procedural
generation ... procedural would be default").

- **docs/PROCEDURAL-MAPS.md**: how Multiverse battle maps become fully procedural, made from the same earth layers as
  the war map so the two match. Today's remixed maps stay as a choice. Seventeen phases (0-16), with the settings,
  the files, the measures each phase is checked by, and the order.

## WoWEngine-update-638 (round 638, v0.3.5 update 638)

A player's report (Darth1138: "When I place standard buildings down, they are shown as properly unbuilt, with only the base of the building there. However, with defences, they are shown as completely built, just unable to fire until they are 'built' by the digging mechanism/sappers lorry"; the owner: "Which I believe is the case as I encountered a turret spawning complete and still able to face enemies but unable to shoot.").

- **A defence under construction shows only its base.** The engine had taken away an unfinished emplacement's guns
  (as the original does) but left its turret, which was drawn whole and turned toward the enemy without firing. As in
  the original (0x48F7C0: no children until it's built), an unfinished defence now has no turret, guns or other
  parts, only its base, until its construction finishes; the next battle then has it whole and firing. The log
  names each one ("Battle: emplacement type N under construction (P%): its base only, no turret or guns").

## WoWEngine-update-637 (round 637, v0.3.5 update 637)

Two players' reports (Darth1138: "Okay, now the opposite problem has happened with this new update. Whenever I take a enemy sector, it reports that the 'enemy' attack has been repelled. It does correctly state when a controlled sector has been lost"; bowenwxm: "My games don't appear to be saving, just put an hour into my first "proper" playthrough and come back to it and it's not in my saves folder or available in the menu.").

- **Taking a sector says "Attack successful" again.** Round 618 hands a sector to the winner as soon as the battle
  map decides it (so constructors can build at once), and round 626's voice read who held the sector after that
  hand-over, so a won attack sounded like a defence held ("Invaders repelled"). The war map now keeps who held the
  sector as the battle began. All four results are as in the original: Attack successful, Attack failed, Invaders
  repelled, Sector lost. The log says which was given, and why.
- **Closing the window saves the campaign.** The game saved on Quit, on going back to the main menu, on starting a
  campaign and on the way back from every battle (as the original does), but closing the window (its close button,
  Alt+F4) left without saving, losing the time since the last battle. It now saves as Quit does (not mid-battle,
  where the save made on the way in stands).
- **A save that can't be written says so on the war map**, with the folder (for example a game installed where
  Windows won't let it write, such as Program Files). It had only been in the log.

## WoWEngine-update-636 (round 636, v0.3.5 update 636)

Ready for v0.3.5 (the owner: "can you update release notes md accordingly for the next release, version numbers and all, look around and do one last tidy up as well for any documentation that might still be on the previous version number etc").

- **The release notes for v0.3.5** (docs/RELEASE-NOTES.md, the text of the GitHub release and the Discord post): what's
  new since v0.3.4, from updates 605 to 635.
- **The release steps** (docs/RELEASE-STEPS.md) for v0.3.5: the tag, the zips' names, the 232 unit tests, the launcher's
  "Patch notes (v0.3.5 update 636)", and after it's out the version goes to 0.3.6.
- Docs still on an older version brought up to date: WoWEngine/README.md's version line, PLAN.md's version history,
  the manifest examples in HOOKS.md and STATESPACE.md, and the release zips' names in TESTING.md. Historic entries
  (the patch notes, DECISIONS, FINAL, the v0.3.3 trailer, the v0.3.4 plan) keep the versions they were written for.

## WoWEngine-update-635 (round 635, v0.3.5 update 635)

A message box coming up lets go of the mouse (the owner: "while I was moving the warmaps minimap around a notification popped about a battle and I got stuck between a notification and moving around on the minimap, the notification should take priority and the moving around on the minimap be released").

- **A war map message that comes up while you drag the mini-map lets the drag go.** The box took the mouse button's
  release, so the drag never ended: with the button up, the map went on following the mouse until the next click.
  Now a box, a question or an information page coming up lets go of whatever the button was holding (the mini-map,
  the speed slider, the Research button, a counter pressed, a selection band, the editor's carried counters), and
  nothing under the box follows the mouse while it's up. The speed slider is let go without starting the clock (the
  box has just stopped it).
- The same on the battle map: the box at a battle's end lets go of a minimap drag or a selection box under way.

## WoWEngine-update-634 (round 634, v0.3.5 update 634)

Auto Resolve weighs each side's strength (the owner: "did we also look at the auto resolve, apparently 2 ironclads in human vs human lost against a truck which shouldnt happen, how does auto resolve in battles work out strength etc").

- **Auto Resolve Battle goes to the stronger side.** It had counted each side's battle units, so a group of five
  lorries beat two ironclads (one battle unit each). It now uses the original game's own measure of strength, the one
  its war map AI weighs attacks with: each object's battle units left times its type's weight in AI.ojd (an ironclad
  187 to 333, a construction vehicle 25 to 35, a factory or resource building 0, defences 60 to 180), summed over each
  side's units and constructions in the sector. Losses in the battle before it's resolved count, as the units lost
  are gone. A tie goes to the side holding the sector, as before.
- The same rule settles a battle the war map settles without a battle map. The log says each side's strength.
- **The large battle map (M) has its dots in the right places again.** The units' and buildings' dots were bunched
  towards the top left (the owner: "when I press M and it brings up the larger minimap, the red and yellow dots that represent the units and buildings are in the top left of the screen but before they were in the centre of the map"): each dot's place is kept in a byte, as the original's is, and the large map's
  places past 255 wrapped round. They're now kept in the minimap picture's own pixels and scaled as the large map
  draws them.

## WoWEngine-update-633 (round 633, v0.3.5 update 633)

Every key can be moved (the owner: "everything should always be rebindable because of accessibility generally").

- **Every key**: new pages on the Keys menu, one row for each key the game reads: Escape, Return, Space, Tab,
  Backspace, Delete, Insert, Home, End, Page Up/Down, the arrows, both Ctrls, Shifts and Alts, Pause, F1 to F12, the
  digits and letters, and = - [ ] , . / ; ' ` \ with Keypad +, - and Enter. A key, mouse button or game pad button set
  on a row acts as that key everywhere: the maps, the menus, every editor, walk about. The key it stands for does
  nothing unless it's set on another row, so two keys can be swapped.
- **Modifiers move too**: a key set as Ctrl, Shift or Alt holds it while held (Ctrl and a digit, Shift to add to a
  selection, the drawing's Ctrl+Z), and a Ctrl, Shift or Alt key set as something else stops being one.
- **Left click and Right click** rows: a key or button set there clicks where the pointer is.
- The pages for each screen's actions stay as they were, applied after Every key. Held keys (walk about's walking)
  now follow both, and a game pad's or mouse's button held counts as held.
- The Keys menu's last page says what moves where; nothing is fixed any more. Escape while a row waits for its key
  still keeps the old one (the real Escape key, whatever Every key says).

## WoWEngine-update-632 (round 632, v0.3.5 update 632)

The rest of the keys on the Keys pages (the owner: "in the long run every key should be rebindable").

- **Walk about's keys can be changed**: a new group of pages, "Walk about's keys", 27 rows: walking (W, S, A, D and the
  arrows), turning round from above (Q, E, comma, full stop), rising and sinking (Page Up, Page Down), looking up and
  down (= and -), Home and End, and V, P, C, L, R, O, Space, H and G. A held key moves while it's held as before,
  whatever key it is (a mouse's middle or side button too). Shift and Ctrl keep their parts.
- **The battle map's F8 (walk about), F9 (hide the HUD) and X (a station's other side)** are on the battle map's pages;
  the battle map editor's **Delete** (take the selected units off) and **Insert** (move the selected vehicles to the
  mouse) on its pages.
- **The earth drawing's keys** have a group of their own, "The earth drawing's keys", 17 rows (B, F, [ and ], V, T,
  Home, W, N, = and -, the arrows, Return and Tab). Ctrl+Z and Ctrl+Y stay as they are.
- The keys that still don't move are listed on the last page: Ctrl and a digit for a battle's groups, Escape (the maps'
  menus, and out of walk about), and the drawing's Ctrl+Z / Ctrl+Y.

## WoWEngine-update-631 (round 631, v0.3.5 update 631)

The war map's zoom (the owner: "5 worthwhile adding a zoom there as well") and its clock checked against the
original (the owner: "could you check the time as the user says they think it might run slower or different to the
original").

- **The war map's clock runs at the original's speeds.** The original's speeds are 0, 1, 2, 3, 4, 6, 8, 10, 12, 14
  and 16 game hours a second; the engine had 0 to 10, so speeds 5 to 10 were slower, and the top one (the 0 key)
  gave 10 hours a second where the game gives 16. It also follows [Main] "Game Frequency" as the game does. Network
  games at a constant speed ([Multiplayer] "Constant speed", 5 by default) now run at that slider step's real speed
  (6 hours a second for 5).
- **War map zoom**: + and - or the mouse wheel, Z back to the game's own view, from twice as close to twice as far
  and never past the map's edge. The panels stay as they are; the mini-map's box shows the zoomed view. [Modern]
  "War map zoom" (on); the keys can be changed on the Keys pages ("War map zoom in", "out", "reset"). The editor's
  + and - on picked units still size their groups.
- The speed keys 1-9 and 0 checked: each can be changed on the Keys pages, and a key given another action's place no
  longer does its old one.

## WoWEngine-update-630 (round 630, v0.3.5 update 630)

The electric fence's wires at wiring (the owner: "we will also need to do the hiding of the wires after all of this").

- **A Martian electric fence laid with no Power Plant** shows no wires at first, as in the original: the post's lines
  are made and hidden at once (0x48C36B), and come back for a moment at the post's first update before the fence dies.
  Draw only; replays and their records are unchanged.

## WoWEngine-update-629 (round 629, v0.3.5 update 629)

Options from another player's notes (the owner: "3 are worthwhile additional options", "in the long run every key
should be rebindable", "perhaps we add and expose an Original Options under Modern Gameplay that reveals some of the
useful original registry settings that are now .ini settings").

- **Lock the mouse** (Display Settings, under Scroll Speed): the pointer stays inside the game's window, on the maps
  only or always, so the screen's edge scrolls the map in a window or with a second screen. Off by default.
- **Smooth key scrolling** (the same place): a scroll key held glides the war map or battle map, speeding up to the
  Scroll Speed (twice with Ctrl) and easing to a stop when let go. Off by default; off, each press jumps as before.
  Not while walking about.
- **The war map's clock speeds can be rebound**: ten new rows on the Keys pages, "Clock speed 1" to "Clock speed 10".
- **Original Options** (a button on Modern Gameplay): the no-build border at a battle map's edge, the steepest
  ground to build on, units and boats in a sector, how far units see, the right button's quick cancel and the
  edge-scroll border, each a slider, with a button back to the original's values. The rules' rows are hidden in a
  network game.
- Underneath: [Modern] "Lock mouse" (0-2) and "Smooth key scrolling" (FrontEnd::MouseLockWanted, SDL_SetWindowMouseGrab
  in main.cpp; FrontEnd::SmoothScrollKey / GlideUpdate, Screen::ScrollBy on WarMap and BattleMap); [Keys] "War map
  speed 1" to "10" (KeyAction gains an arg for the row's number); FrontEnd::OriginalOptionsMenu / ApplyOriginalOptions
  (the war map's sector limits and quick cancel, and Screen::scrollBorder, taken at once; the battle's at its start);
  EngineText 2615-2639. No [Main], [Tweak] or [Debug] rows were added; the Original Options rows change existing ones.

## WoWEngine-update-628 (round 628, v0.3.5 update 628)

Another player's notes, checked one by one against the original (the owner: "2 needs fixing", "7 fixing this is
also worthwhile", "8 that definitely needs fixing then", "1 retreat is done via the arrows around the battlemap when
in a battle").

- **The Martian Power Plant now powers the electric fences.** In the original the plant's only job is that: each
  electric fence post (the Martian fences) flickers a wire every second or two, and when it finds no finished
  Power Plant on the map its wires go dead, so the fence stops shocking and can be driven through. The engine had
  them live for ever.
- **Units sent across the map arrive where they were going.** A vehicle still driving when the battle ended
  (or when you left the sector) is placed at its route's end on the next visit, as in the original, rather than
  where it stopped. Kept for the session and for network games.
- **Retreat works like the original.** Pulling a group out through a retreat arrow now moves its counter to the
  sector the arrow leads to (yours on a war map route; the computer's straight there), including when one side has
  no one left. The Retreat item on the right-click menu only shows while both sides are on the map, and the
  arrows have their tooltip back: "Retreat to" and the sector's name.
- **The resource bars on the war map (F3-F5 view) can be clicked** to show that resource, and the ones not shown
  are drawn at half strength, as in the original.
- **The battle map follows [Screen] "Scroll Speed"** for edge scrolling; it had used a fixed speed.
- Underneath: Fences.cpp PostPowerTick / PowerPlants (0x48C650 with the plant count dword_59E174, the game's
  random stream); BattleGroup.goals and WarMap::SetUnitGoal (0x490F10 / 0x4222C0); WarMap::RetreatsGo (0x4217E0);
  WarMap::ResourceBarAt and barHeld (0x8113 / 0x41CBA8, the 50% blend from 0x426A67); BattleMap TipOwner 20000+
  (0x487580). The original takes the fences' timers from the game's random stream (0x4025F0), so battles with
  Martian electric fences play differently from before: tests/records' demo-taken and auto-resolve records have
  their checksums written again (WOWENGINE_SUMS_LOG), checked first that with the power tick off they agreed.

## WoWEngine-update-627 (round 627, v0.3.5 update 627)

- **The seasonal touches no longer have a setting: they're always on** (the owner: "My thinking is just strip that ini option altogether, heck its one day a year, it doesnt need to be an ini option. So make sure the ini gets updated on a reinstall etc as well."). The [Modern] "Seasonal
  touches" line, which was 0 by default and so hid the touches from nearly everyone, is retired.
- An old install's WoWRevived.ini loses the line and its comment by itself: at the game's next start, on an install
  or reinstall, and on Restore Defaults. Preset files that still carry the line no longer put it back.
- Underneath: IniStore::Retire (a setting's value line or commented example and the comment above it);
  settingstable::Retired / IsRetired, run first in Document; Restore Defaults and Presets skip retired names.
  A test of an ini with and without the line, run twice.

## WoWEngine-update-626 (round 626, v0.3.5 update 626)

- **Losing a capital loses the war, as in the original, on every earth** (the owner: "Losing the capital is losing the game I believe, so we also need to check and match that behaviour in such a way that it matches the original game behaviour." "I am fairly certain losing London loses the game, I am not sure if the same is the case for the Grampian mountains but I would imagine it is."). Checked against
  the original: winning a battle in the other side's home ends the war. If the Martians take London, the Humans
  lose; if the Humans take the Grampians (sector 3), the Martians lose. Both capitals count, and the engine already
  did this. Losing your own home's command building with no battle on also loses the game, as in the original.
- Fixed: with the homes moved (a random campaign's homes=) or on a made earth, taking the Martians' home ended the
  war with the DEFEAT movie instead of VICTORY (the ending was worked out from the numbers 30 and 3, not the
  earth's homes). The ending now follows the earth's homes. The original earth is unchanged.
- The "invasion of a capital" sound and the computer player's extra weight on guarding and holding its capital now
  follow the earth's homes too (30 and 3 on the original earth, as before).
- As in the original, a capital left with no units and no defences that the enemy simply walks into is lost like
  any other undefended sector, without a battle, and that doesn't end the war (0x41AB00 has no such test).
- **The voice after a battle now matches what happened** (a player's report, Darth1138: "Another thing I noticed that I think is a bug: the voice or whatever whenever an attack fails never says that the attack was repelled. Instead, they act as if the sector has been 'lost'"). Back on the war map
  the voice said "Sector lost" (or "Attack successful") after every battle, whoever had held the sector. Now, as in
  the original, it gives all four: Attack successful, Attack failed, Invaders repelled and Sector lost, the same as
  the box at the end of the battle.
- Underneath: warmap::IsHome; WarMap::EndCode by the earth's homes; the invasion sound (0x13A), the war map AI's
  stay and front weights, KeyBuildingLost through IsHome; the battle report's +0x6C the side holding the sector as the battle began (it had been the beaten side, so 0x41AED0's "held" sounds 0x13D / 0x13F never played). Test: the homes on both earths.

## WoWEngine-update-625 (round 625, v0.3.5 update 625)

- **A Command Post can be built in a sector that fights on London's or the Grampians' battle map** (a player's report:
  "One thing of note is that the battlemap which in the OG game contains the capital sector (London/Grampian Mountains) somehow prevents me from building anything like a Command Post when unoccupied."). On a made earth, or the original's with its homes moved, an empty sector using one of those two maps offered
  only the capital's own building (Parliament, the Martian Base), which nothing can build, so no command building at
  all. Now the capital's building belongs only to the side's own home; every other sector offers the Command Post
  (Humans) or the Communications Centre (Martians). The original earth plays as before: London and sector 3 are the
  homes there, as in the original game.
- A made earth's sector on London's map no longer starts with a second Parliament (nor one on the Grampians' map a
  second Martian Base): it gets an ordinary command post, as the old home of a moved one already did.
- Losing the command building in a sector numbered 30 or 3 of a made earth no longer forfeits the units there as if
  it were a capital: the homes of the earth being played are the capitals.
- The same rule decides what counts as a sector's command building, on the war map (the sector's Build List, the
  computer player) and in battle (the key building, the start view, Scan): a moved home's capital counts there, and a
  Parliament a made earth put on a sector before this update still counts. On the original earth it is the game's
  own test, so its records play as before.
- Underneath: warmap::CommandBuilding / IsCommandBuilding;
  WarMap::BuildOptions, FinishConstruction, SiteTaken, HasCommandPost, AiSiteObject and the AI's sector survey;
  SkirmishBase's plan retyped on made earths; the battle map's key-building tests and KeyBuildingLost's homes. Test:
  the command building on the original earth and on a made one with its homes and borrowed maps moved.

## WoWEngine-update-624 (round 624, v0.3.5 update 624)

- **A password for network matches** (TASKLIST N5, the owner: "we should add a password field to the network campaign mode, it should be starred out when typing with the V key noted for viewing the password or hiding it in the tooltip for that field, it should be optional to have a password of course, this would be for general protection, functionality and for when we have multiplayer fully tested and working with more than 2 players to a battlemap"): Start Network Game and Join Network
  Campaign have an optional Password line. With one, the host's match goes only to a player who types the same;
  anyone else is told "the password is wrong" (or "this match needs a password"), and a host waiting for a direct
  connection says a player was turned away and goes on waiting. It's typed as stars; Alt+V shows or hides it (its
  tooltip says so). Empty, as by default, a match is open as before.
- The password never crosses the network as typed: the host sends each player who connects a new random challenge
  and the joining game answers with a SHA-256 hash of it and the password. It is kept only while WoWEngine runs,
  never in WoWRevived.ini, a save, a replay record, the seed line or the log.
- Both players need this update: the network protocol is now version 5 (an older engine is told the versions differ).
- The task list and the documentation checked against the code (the owner: "go ahead with N5 and then make sure the task list is kept up to date and check over all of the documentation accordingly as well, including the main readme section 15"): items done but
  unticked ticked (the old launcher's Advanced Settings, the railway station and its boosts), three duplicated item
  ids renamed, Phase O's notes corrected (WoWLauncher's page is in English only), README-MULTIPLAYER.txt given its
  Balance and Password rows.
- Underneath: core/Sha256.h; net::Session's challenge, MsgPassword, PasswordAnswer, Refused; Button::secret /
  reveal and ShownText, Menu::SetLastSecret; `--match-password`; EngineText MpPassword, MpPasswordTip, MpTurnedAway
  (2612-2614). Test: SHA-256's known answers and a password's five cases over a real connection.

## WoWEngine-update-623 (round 623, v0.3.5 update 623)

- **The original game's options, all of them** (the owner: "the original game page should bring across all of the
  old launchers options, though the network version is not required, nor the keyboard shortcuts as they were never
  working."): WoWLauncher's page for the original game now has the old launcher's resolution (with the larger
  sizes through ddraw.ini), full screen, difficulty presets, fog of war, enemies on the war map, music out of focus,
  Enhanced assets, Larger minimaps, Restore, Tools (WoWViewer) and the manual, and an Advanced page with every value
  of its old Advanced window (the turret build limit included). Left click changes a row, the right button or the
  wheel steps back, Shift by ten.
- The files the original needs for its resolution (backgrounds and war map) and for Enhanced assets go into DAT just
  before it starts and come out before WoW Engine starts, as its backgrounds and counters already did.
- The loose minimaps are gone from the release (the owner: "I also deleted the maps folder as I believe we don't
  need them anymore."): WoWLauncher keeps the archive's own as the larger ones go in, and can halve a larger one back
  to the regular picture.
- Underneath: launcher/OriginalOptions (Rows, Step, Restore, ApplyDifficultyForSide, FilesForOriginal, the turret
  limit), minimaps::Halved, `WoWLauncher --original-options` / `--original-advanced`.

## WoWEngine-update-622 (round 622, v0.3.5 update 622)

- **Larger Minimaps for the original game** (the owner: "the larger ones shouldn't override the original for the new
  engine so they can sit in an extra folder / so go with b"): WoWLauncher's Options has a new page, The original
  game's options, while Play with is the original game. Its first row, Larger minimaps, doubles the battle map's
  mini-map in the original game as WoWRevived's old launcher did: the 60 mini-maps at twice the size (made from the
  regular ones, in MAPS\extra\larger) are swapped into MAPS\MAPS.WoW as the original starts, with the 24 pixel
  unit counters put in DAT, and taken out again with it off. WoW Engine keeps the regular ones.
- The launcher's Options rows sit a little closer together to make room for the new row.
- Underneath: core/LargerMinimaps (Doubled, MakeLarger, SwapArchive: the archive back to the disc's bytes exactly
  when the option goes off; a mod's own mini-map left alone), Installer::SetLargerMinimaps, `wowinstall-cli
  --larger-minimaps <folder> on|off`; MODERN.md's "re-encoded minimaps" corrected.

## WoWEngine-update-621 (round 621, v0.3.5 update 621)

- **Sector 22's hole for the original game too** (the owner: "LAND22 is / was a fix to a hole in the terrain"):
  WoWRevived's fix for the hole in South Wales was a loose file, which only WoW Engine reads. The installer, and
  WoWLauncher after an update, now put it in MAPS\MAPS.WoW itself, so the original executable has it too.
- Planned, not built yet: the original game's options in the new WoWLauncher, and its larger minimaps (TASKLIST.md
  "Phase O").
- Underneath: core/MapRepairs' land22 repair (the nine sunken ridge vertices; the result is WoWRevived's
  LAND22.CLS byte for byte).

## WoWEngine-update-620 (round 620, v0.3.5 update 620)

- **Sector 8's railway fork, the last mark** (the owner: "there is still a slight mark from where it as but it is
  99% gone"): the block's dark outline and the bare patches beside the switch rails get the line's gravel too.
- **Repaired on update** (the owner: "Also as an update fix for new versions"): WoWLauncher repairs MAPS\MAPS.WoW
  the first time it starts after an update, so a release dropped over an older install fixes the original game's
  sector 8 too, without reinstalling. A map already right is left alone. Not a setting.
- Underneath: core/MapRepairs' fork a fixed shape measured on the original's file; UpdateInstall calls
  Installer::RepairMaps.

## WoWEngine-update-619 (round 619, v0.3.5 update 619)

- **Sector 8's railway fork** (the owner: "a patch of railway track that is rendering oddly in sector 8 ... right
  where the two directions of track cross over / fork"): the faded brown block in the original map is given the line's gravel
  between its rails and sleepers, which stay as drawn. Not a setting.
- The installer puts it right in MAPS\MAPS.WoW itself, so the original game shows it right too; for a folder
  installed before, WoWEngine repairs it as the map loads, and `wowinstall-cli --repair-maps <game folder>` repairs
  the file.
- Underneath: core/MapRepairs and landmaker::RepaintCls (the map's own patches rewritten, the rest of the file
  byte for byte).

## WoWEngine-update-618 (round 618, v0.3.5 update 618)

- **Build as soon as the battle is won** (the owner: "after a battle, constructors can still not build a HQ or any
  buildings"): once an attack wins, staying on the battle map, the construction vehicles' Build List offers your
  buildings (the HQ and the rest) at once. The sector stayed the beaten side's until the battle map was left.
- Underneath: BuildHost::SectorDecided from BattleMap::CheckBattleEnd; WarMap::SectorDecided sets the sector's holder.

## WoWEngine-update-617 (round 617, v0.3.5 update 617)

- On screens larger than 640 x 480 the mouse pointer no longer jumps toward the bottom right as the war map's or
  battle map's menu opens or closes: it stays where the mouse is.
- Underneath: FrontEnd keeps the screen the mouse's point was worked out for (mouseScreen) and works it out again
  from the picture's point on a change; the pointer is drawn from the picture's point.

## WoWEngine-update-616 (round 616, v0.3.5 update 616)

- Closing the war map's or battle map's menu now leaves the music playing with WoW Engine's options off too (the
  first start's "original game only"), where round 615's fix didn't reach. New option in Sound Control: Music plays
  on past the menus (on by default; [WoW Engine] "Music plays on past the menus" in WoWRevived.ini).
- Underneath: FrontEnd::MusicPlaysOn reads its own [WoW Engine] setting instead of [Modern] "Music holds as the
  original"; texts 2610-2611.

## WoWEngine-update-615 (round 615, v0.3.5 update 615)

- **Campaigns must have a name** (the owner: "I can save a game with no save name, I don't think the original game
  accepts that ... we may as well ensure the player names their saves"): Begin Campaign, or Enter in the name, does
  nothing while the name is empty or only spaces, and its tooltip says to name the campaign first. Saves already
  made without a name still load.
- **Music plays on past the menus** (the owner: "the CD music still stops playing when I close the pause menu in the
  warmap, this is probably the same for the battlemap as well"): closing the war map's or the battle map's menu
  stopped any track that wasn't that map's own (a battle's track still going on the war map, or the CD Player's);
  now whatever is playing plays on and the next track follows when it ends. `[Modern] "Music holds as the original"`
  = 1 keeps the original's stop.
- Underneath: FrontEnd's CmdEditCampaign refusing a blank campaignName; FrontEnd::MusicPlaysOn (the timer set to the
  track's time left) on Commands::Back from CmdWarMapMenu / WarMap::ResearchCommand and BattleMap::MenuCommand; a
  "Music: track n plays on" log line in MusicStep; EngineText CnNameFirst (2609).

## WoWEngine-update-614 (round 614, v0.3.5 update 614)

- **Level railways on made battle maps** (the owner: "we should also flatten railway tracks a little or entirely, gauge
  how they are done across the original maps"): measured on the originals first: a railway bed cell's corners are
  0.1 to 4 height steps apart (mostly under 1.5), where the grass beside them is 2 to 7; made maps had their tracks
  2 to 9 over the new hills. Now a made map's railway bed is levelled across and graded gently along (every one of
  the eight railway maps measured at or below its original), and a seed's own railways (rails=) are laid on a bed
  levelled across, its height along the line a long running mean, the ground beside it eased back to its own (5 to
  0.5-2 on the maps tried). New option, on by default: The map's buildings, Level made railways
  (`[Modern] "Level made railways"`).
- **Menus over the map they're opened from** (the owner: "meny menus such as "Carrying" show the main menu background
  when being accessed from the battlemap, probably the warmap as well"): every menu further in (Carrying, The map's
  buildings, Display Settings, More colours, Text colours, Made earths' look and the rest opened through Modern
  Gameplay, Modern Options or Colours) is now drawn over the battle map or war map underneath, as their first menu
  is, not on the main menu's backdrop.
- **Keys in battle and on the war map** (the owner: "Keys are also not available as an option while in the battlemap
  or warmap"): Battle Options and Campaign Options have Keys; from the battle it opens on the battle map's keys.
- **Menus paged only when needed** has the wide backing of the row above it (the owner: "it should use the same wide
  one as the option above it").
- **The war map picture at least 1921 x 1081** (the owner: "we should make sure the background of the warmap is
  always 1081 wide to ensure we can smoothly scroll around the warmap at full resolution in both the original and
  the new engines"): a made earth's war map picture, its sector map and its region map are carried on to at least
  1921 x 1081 (WoWRevived's widest pictures are 1921 wide), the earth at the top left and the sea beyond it, so a
  1920 x 1080 view scrolls the whole of it; the mini-map is unchanged.
- Underneath: package::MakeSector's railway bed grading (RailGradePasses 3000, the bed's corners held for
  LimitSlopes) and its levelRails; BattleMap::GradeMadeRails (MadeRailBed 60, MadeRailBlend 80, MadeRailGradePasses
  200; logs the bed's corner span before and after), LayMadeRails drawing the ground picture again over the graded
  heights; BattleMap::Setup::levelRails; FrontEnd::MenuLook going by the map held (battleMap, warMap), MenuOver
  through it, DisplaySettings, ColourMoreMenu, TextColoursMenu and ReliefLookMenu through MenuOver;
  FrontEnd::KeysFirstPage; Earth.cpp's padding (PaddedWidth 1921, PaddedHeight 1081); EngineText MbLevelRails,
  MbLevelRailsTip (2607-2608).

## WoWEngine-update-613 (round 613, v0.3.5 update 613)

- **Buildings on land on made earths** (the owner: "buildings are getting spawned in ocean areas on London"): a made
  earth's sector now takes the build sites of the original map it fights on, not of the original sector that shares
  its number; a home on London's map has London's own base (187 buildings on the north bank) instead of another
  sector's plan in the Thames. The AI editor's sites follow the same rule.
- **The war map's painting on a menu** (the owner: "We setup a detailed one, no?"): Colours, More colours, Made
  earths' look has Humans' war map and Martians' war map rows (Blocks, Layers, Relief), the ini's "Layered war map"
  keys, until now ini-only. Relief is the detailed one, painted from the earth's hills in one piece, and now the
  default for both sides (the owner: "yes make relief the default").
- **Made battle maps by default** (the owner: "make battle maps default too"): the Skirmish and Multiverse menus
  start with Battle maps made from the seed with new villages (lands=4); a seed line without lands= still means the
  original's maps, so older seeds, records and saves play as they did.
- **Made battle maps keep the original's ground** (docs/MAPGEN.md, the deep dive the owner asked for: "a full deep dive
  and analysis on the map structure"): a made map keeps every cell's ground kind where it keeps the original's
  painting, so its roads are roads again (quick to cross, not built on), its shallows fordable, its railway bed,
  fields, rock and crags as drawn; before, all its land was grass and all its water deep.
- The earth editor's Made battle maps' size row shortened in French, German, Italian and Spanish to fit 640x480.
- Underneath: FrontEnd ByLand (AI.ojd sites keyed by warmap::LandOf for a generated earth); EngineText 2602-2606; skirmish::DefaultLands 4, the menu's line
  always writing lands= (Describe all); tests/records' demo-taken record (a lands=4 battle) has its checksums
  written again (its map's ground changed on purpose), from a --verify run with WOWENGINE_SUMS_LOG.

## WoWEngine-update-612 (round 612, v0.3.5 update 612)

- **Railway crossings like the original's** (the owner: "the railway tracks are overlapping and don't properly connect ... I just checked cotswolds in the original game and the overlapping there works just fine in a diamond cross there so it should elsewhere as well"): made railways cross as a diamond, each line's rails
  laid over the other's gravel, and a sector's railways now run through its junction in pairs rather than all ending
  there; a leftover one runs on to the edge clear of the others.
- **Stations beside made railways** (the owner: "the railway station facing the wrong way and too far into / onto the tracks such that even if it was flipped around it wouldn't be in the right location"): the track laid is now exactly the line the station snaps to, so
  a station by rule stands beside the rails facing them, not on them facing away.
- Underneath: railways::Plan pairs the exits and gives smooth points (Catmull-Rom, about 30 apart); StripStroke and
  StripPath's inner (a band's middle left as it is) for the tracks' second pass; BattleMap MadeRailWidth 110,
  MadeTrackWidth 88, MadeTrackInner 12 (sector 8's tracks measured 14-42 from the middle).
- Noted for later: automated translation, Greek first, then Russian, then every language (TASKLIST C0k).

## WoWEngine-update-611 (round 611, v0.3.5 update 611)

- **Railways between sectors** (the owner: "generated railways will become a part of the seed, we should also ensure they actually flow from battlemap to battlemap as if they were connected"): a made earth's seed line takes rails=N, the share of its land links
  that carry a railway (the earth editor's Railways row: none, 25, 50, 75 or 100%). Each railway leaves a sector's
  battle map at the edge facing the sector it runs to, at the point that sector's units come in by, and the
  neighbour's map has its end facing back, so the two maps join as if they were one line; on each map its railways
  meet at a junction the sector's seed places in the middle, bending a little on the way. A map with one railway
  has it run on through to the far edge. Laid with the railway brush's way of copying the ground: the whole bed,
  both tracks and the gravel, from a straight stretch of the map's own railway or sector 8's. Stations snap to them.
- **Stations on every railway** ([Modern], off by default, The map's buildings): a station by rule on each long
  line of any battle map, the made earths' included, kept apart; instead of the four sectors' own. Not in network
  matches.
- Underneath: railways::Linked, EdgeExit, Plan, StraightStretch; station::RuleStations; Landscape::WorldYToScreenY;
  BattleMap::LayMadeRails (Setup railExits, railSeed, railSourceMap, stationsByRule), LayPath from another map's
  ground (LayStrip no longer asks the two grounds to be one size); skirmish rails=; the seed explainer's entry.

## WoWEngine-update-610 (round 610, v0.3.5 update 610)

- **The Matter Transfer Station** (the owner: "restoring that unit now and giving it the same kind of bonuses would
  make sense", then "excellent work, repo updated, work through 1/2/3 next and then I will look everything over"): the Martians' building the original names, draws and never offers is restored, on by
  default ([Modern] "Matter Transfer Station", The map's buildings). A research item at the end of the Repair
  Facility's page (80 days by its records), then the Martian constructors build it (30 days). The player's own
  research and Build Lists; a computer player's choices stay the original's. In a network match the host's rule.
- **Its two bonuses**, each an option, off by default (the owner: "the bonus that adds up to being quicker is
  general organisation and it improving the economy works similarly, though it doesn't need 2"): **Matter
  transfer**, every sector a Martian side holds with a finished station adds its whole supply to the others' (no
  Distance Crippler between them, joined or not); **Organisation**, a Martian unit sent from one station sector to
  another takes half the time. One station a sector is enough.
- **Research done lines** (the owner: "could we not adjust the entire research system to saying essentially "Type
  research completed"?"), on by default (Research and Pods): a finished item whose own line in TEXT.ojd is
  missing, "Unused" or one of the 175 "not used ..." placeholders shows its information page's text instead (the
  station's: "Matter transfer stations allow the rapid distribution of materials over great distances."), else
  "Research finished for" and its name. Off, the line as the original shows it.
- Underneath: Research::AddTypeItem (a type's item read from its records, at a page's end), DoneText and
  Placeholder, Item::infoText; WarMap::MatterTransferBy (whatever builds the Repair Facility builds the station),
  MatterHolder, the pooled supply in EconomyPhase, Organisation in RouteHours; warmap::MatterTransferType; the three
  [Modern] rules in MatchRulesText, written only when not at their defaults (so every game's, save's and record's
  rules fingerprint stays as it was), and on the joining machine the rules the host didn't send are their defaults
  (RulesDefaults; Difficulty and Computer player depth too, which before took the joining player's own). Checked in a loaded Martian game: the item at 1,440 hours, available at once; the
  constructor's Build List with the station once done; the done line the station's page text (the original's
  "Unused"); with stations in sectors 3 and 2 sector 2's supply 32.5/42.5/45 to 35/55/60 pooled, sector 1 without
  one unchanged; 3 to 2 24.1 hours to 12.0 with Organisation.

## WoWEngine-update-609 (round 609, v0.3.5 update 609)

- **Balance for network matches** (the owner, passing on a player's report of a whole network campaign with their
  brother: "the balancing is quite off and martians can steamroll through the humans"; and: "yes fold it in, go ahead with your suggested order"): the host's menu has a new **Balance**
  row ([Multiplayer] "Sides"). *Even*, the default: both factions build, research and are armoured by the same
  figures. *As the original*: the joining player's faction keeps the computer player's help, as it always had (the
  [Tweak] Enemy figures: 15% faster building). Or an edge for one side: the Humans 10, 20 or 30% ahead, or the
  Martians 10 or 20% (build and research times divided by 1.1-1.3, armour times as much). Shown to the joining
  player before they accept and kept in the match's save; a match saved before plays on as the original. Single-
  player campaigns and skirmishes are untouched.
- Measured first in the arena (docs/ARENA.md "Balance, round 609"): the same forces (attack 200, garrison 60, size
  1, 16 seeds each way, 9,000 ticks), the Martians stood at the end of 14 of the 20 battles that were settled; the
  Humans won 2 of 8 settled attacks, the Martians 8 of 10.
- Underneath: game::MatchOptions::sides, kept in the start message's briefings byte (bit 0 the briefings, bits 1-4
  the balance; a byte from before reads as 0); game::EdgeOf; FrontEnd's MatchSides on the war map's armour,
  manufacture and research modifiers and the battle's armour. Test: the byte both ways and an old one.

## WoWEngine-update-608 (round 608, v0.3.5 update 608)

- **Railway station bonuses** (the owner: "excellent work, repo updated, go ahead with step 3, both bonuses as options."), two options on The map's buildings, off by default:
  **Station production**: a sector held by the Humans builds 10% faster for each railway station standing in it,
  and 10% more for each pair facing each other across a line. **Reinforcements by rail**: Human land units move
  half again as fast on the war map from or to a sector their side holds with a station, twice as fast between two.
  The Martians run no trains, so neither bonus is theirs. With Scenery stays destroyed, stations built or destroyed
  in a battle count from then on (kept in SaveGame\<save>.stations).
- Underneath: station::Count (pairs: half a turn apart, within 320), ProductionFactor, RailFactor,
  SectorStationCount; BattleMap::StationTally; WarMap::Stations, SetStations, StationsText / ReadStations,
  StationProductionFactor (in Produce), RailServed and RouteHours (StartRoute and the attack label);
  FrontEnd::StationOptions. Checked in a loaded Human game: each station sector's production 1.1; 8 to 4 60.8 hours
  to 40.6, 8 to 10 53.5 to 26.7; the options off, or the Martians, unchanged.

## WoWEngine-update-607 (round 607, v0.3.5 update 607)

- **Railway stations snap to the railway** (the owner: "that also means stations can't be built away from a railway track, so it should show red everywhere except a point it can snap to / users should also be able to rotate it to place it on either side of the tracks"): placing a station (the battle map editor's
  Railway Platform, or the battle's Build List) shows it red everywhere but beside a railway; there it snaps beside
  the pair of tracks, turned to them, and turns green. X or the mouse wheel puts it on the track's other side. The
  four sectors' own stations are placed the same way, so each sits square to its track. A station faces any angle,
  to the degree.
- Underneath: core/Railways reads every map's railways from its ground cells (type 11) as lines of world points
  (Trace, Nearest, Length, At, Straight), checked on all 30 maps; the editor's railway brush lines join them.
  core/Station::Snap gives a station's place and heading beside a line (100 from its middle, clear ground), and
  SectorStations snaps its rough points. 360 headings (gtypes 0x7E00 on, each made the first time it's shown).
  BattleMap::RailLines, StationSpot and PropHeading; PlaceTool's flip and heading; PlacingWheel for X and the wheel.

## WoWEngine-update-606 (round 606, v0.3.5 update 606)

- **Railway stations** (the owner: "go ahead, as it is the 1900s I would expect a fairly small rail platform with a roof, platform and building. try to match the original style as best as possible."): a small station of the 1900s stands beside the railway in sectors 8, 10, 16
  and 19: a brick platform with ramps and a white edge, a canopy on iron posts with a fretted valance, a brick booking
  office with a slate roof, chimney, sash windows and doors, two lamps, a paling fence and a name board. In the
  battle's normal view it is a picture drawn as the game's own buildings are (the game draws buildings as pictures
  made beforehand, an IOB, not as 3D models), in the game's palette and lit by the battle's sun; in Walk about it
  is a 3D building. It has a cottage's armour and can be destroyed. The battle map editor's Railway Platform sets one
  down, turned to the nearest line (`[Modern]` "Railway stations", on by default; Game Options, Modern Gameplay, The
  map's buildings; not with a map's own scenery file nor in network matches).
- Underneath: core/IobMaker makes an IOB (and its Walk about mesh) from flat painted faces; core/Station is the
  station's model, made for 72 headings (gtypes 0x7E00 on, files `dat\station_NNN.iob` made in memory, never
  written), and its places. The Railway Platform (type 59) keeps its heading in a sector's .nsb and the editor's
  .sceneryNN as one more number.

## WoWEngine-update-605 (round 605, v0.3.5 update 605)

- **v0.3.4 is out; the version is now 0.3.5** (the owner: "v0.3.4 is out, raise the version to 0.3.5").
- **Several defence guns selected at once** (a player: "I can't seem to select multiple defence guns at once, which makes my preferred tactic of selecting a load of emplacement guns and manually firing in front of advancing martians impossible to do"): with Group keys and Shift select on (`[Modern]`
  "Selection keys", on by default), Shift + click adds one of your armed constructions (turrets, gun emplacements)
  to the guns already selected, Shift + click on a selected one takes it out, and a drag box with no vehicles in it
  takes the guns in it. Ctrl + click on the ground then Force Fires with all of them. Each gun keeps its own group
  (they are never merged), and vehicles and guns aren't mixed in one selection.
- **Mined Wire Walls** (a player: "Mined wire walls seem really buggy, they don't trigger half the time, and when they do, the whole of the wire blows up rather than breaking up piecemeal like in the original"): the fences' posts can be crushed, as the original sets them (0x48A8B0), so a
  walker crossing a wire sets off its post's charge (1 in 4 each update it stands on one; the Mined Wire Wall's post
  carries the large explosion, the plain wires a small one) until the wire there is cut; before, walkers stepped over
  the wire and only gunfire set it off. And a post's own blast is fired by its fence, as the original's death
  message does (0x48A28E), so it spares the rest of the wire: before, each post's blast reached the next and the
  whole wire went at once. Tried in three Martian attacks on a Human fortress: the walkers set the wires off as they
  crossed, and the posts went one by one.
- **The youlikeit cheat's build times in battle** (a player: "Using the "youlikeit" cheat to get maximum efficiency doesn't display the correct build time values when on the battle map, i.e. a small defence turret will say 4.6 days to complete when in battle, but then on the war map will correctly say 4.0 days to complete"): the Build List's days now take the resource
  cheat into account (every supply ratio 1, as the queue's progress already did), so in battle they match the war
  map's.

## WoWEngine-update-604 (round 604, v0.3.4 update 604)

- **v0.3.4's release prepared** (the owner: "excellent work, it is running on github now, it has passed, just the mac one has to finish next and then I can push the next release. / Please prepare the release markdown and instructions along with patch notes."): docs/RELEASE-NOTES.md rewritten for v0.3.4, what's new since
  v0.3.3 for players (the release's text on GitHub, and through make_release.py --notes the Discord post in four
  messages and the Steam text); docs/RELEASE-STEPS.md, the steps from the release run to the published release and the
  Discord post. No change to the game.

## WoWEngine-update-603 (round 603, v0.3.4 update 603)

- **The Windows build on GitHub passes its tests again** (the owner: "of note the windows build failed on git and has been for a while, it doesn't fail when built locally but I figured it is worth looking at so that I can grab the release artifacts from there for the next release"): nothing in the game was wrong; three
  checks failed only under Windows' compiler, so the workflow stopped before the release artifacts. The test helper
  CHECK_EQ held a reference into a value already gone (`Parse(...)->attackUnits`), which MSVC's debug build reads as
  an empty string; it now keeps a copy. The saves test still had a save open when it removed its folder, which
  Windows refuses; it's closed first. The same three had failed every Windows run since 3 December.

## WoWEngine-update-602 (round 602, v0.3.4 update 602)

- **Menus paged only when the screen needs it** (the owner: "the page system for the main menus / I thought it was supposed to only split them into pages if it was required for the given resolution? / For example Game Options has 2 pages, but doesn't need that on 1920x1080, it could quite happily have the extra 2 options in a single page at that resolution."): a menu's pages now follow the room the screen
  gives the menus at its size and Menu scale, not 640 x 480's, so at 1920 x 1080 with the menus at 100% Game Options,
  Modern Gameplay, Display Settings and the rest are a single page. At a Menu scale that leaves only 480 rows (225%
  at 1080p) or at 640 x 480 they page as before. `[Menu pages] "Only when needed"` (on by default; Display
  Settings, Menus paged only when needed) says which; off pages every menu as at 640 x 480. The lists (saves, mods,
  keys and so on) keep to Longer menu pages as before.

## WoWEngine-update-601 (round 601, v0.3.4 update 601)

- **No Tidy row once there's nothing to do** (the owner: "if all tidy operations are complete, we shouldn't show the "Tidy the install" button at all / if we ever add new tidy options, it can be gated behind a version number check and then it can check again at startup / otherwise it is just a button that does nothing 99% of the time other than tell users it is done"): the launcher's Options lists Tidy the install only
  while there's something to shrink or half-written files to clear. Whether there are is looked for at the launcher's
  start only while `[Install] "Tidied"` is below the launcher's tidy version (1); found tidy, or tidied with the row,
  the version is written and the row is gone. A later release that adds a new kind of tidying raises the version,
  and the launcher checks again at its next start. The log and skirmish record before last don't bring the row back:
  the programs keep one of each on purpose.

## WoWEngine-update-600 (round 600, v0.3.4 update 600)

- **Paged menus tidied** (the owner: "there is a slight gap between "data analysis" and "next page" on the "game options" menu / next page on the modern gameplay also has the same issue, but it also doesn't have the right images behind it ... none of them return to page 1 after being exited, they all should ... it seems it always keeps the stored page, even when transitioning between two different menus that have multiple pages"; then: "wrong backing again, now it has the one with the notches at the bottom, it should use the same backing as the sliders but no front slider."): Next Page sits right under the last row (no
  gap) on every paged menu (Game Options, Modern Gameplay, Display Settings, Modern Options, Colours and any other
  long one), drawn on the sliders' backing with no knob, as wide as the way back. A menu opens on page 1 each time
  it's entered; coming back to it from one of its own pages keeps the page it was on, and one menu's page no longer
  carries over to another.
- **The music keeps playing** (the owner: "pressing "see them" on models colours causes the music to stop playing"): See them on their models borrows the war map to draw the models
  without stopping the music or restarting its timer.
- **The reskin dump readable, with a progress page** (the owner: "dump the game for reskinning also lags, we should give some sort of in progress message for that / it also only dumps the original game files, it should dump them in a readable format where possible which I thought it already did, otherwise they are of very little practical quick use to the end user"): Dump the game for reskinning now writes in
  nine parts, a centred page saying how many are done with Cancel under it (the owner, after seeing it: "the
  dump progress isn't centred, may as well add a cancel button at the bottom as well to make the UI look complete";
  Cancel keeps the parts finished and says how many files they made), and adds readable copies: OBJ + MTL for every WOF and IOB model
  (textures from the dump's TEXTURES), the sprites as PNG, each battle map's heights and ground as PNGs, the palettes
  as swatches and TEXT/AI/OBJ/SFX.ojd as text. The original files go in "original files" (dat, MAPS). On the English
  install: about 5,500 files in 30 seconds.

## WoWEngine-update-599 (round 599, v0.3.4 update 599)

- **A new install no longer lists its music as replaced** (the owner: "a brand new installation shouldn't tell me
  the 8 flac files were replaced"): round 598's rip straight to FLAC put every track in the list of files another
  release's discs replaced. A track is listed now only when the install already had it (as FLAC or WAV) and the
  disc's music differs; one that's the same is left as it is, not written again.

## WoWEngine-update-598 (round 598, v0.3.4 update 598)

- **The music ripped straight to FLAC** (the owner: "can't the music be ripped as flac rather than converted during
  the installation?"): with `[Install] "Music as FLAC"` on, each track is read from the disc, made FLAC and checked
  (decoded before and after it's written) with no WAV written in between; a track whose FLAC isn't right is kept as
  a WAV. The shrinking at the end then has only Dat.wow (and any WAVs from an older install) to do.
- **Tidy or shrink the install is a page** (the owner: "the tidy or shrink install opens up a message box that is so
  large I can't see all of the text or even the buttons even on 1080p"): rows in the launcher's own window, as
  Options', with a few lines under them saying what Smaller does; the result is one line at the head of Options (each
  file's line in the log), not a box.
- **Only what's left** (the owner: "I don't think we should show tidy or shrink if it has been done"): the page offers
  Smaller only while Dat.wow isn't packed yet (`[Install] "Packed Dat.wow"` keeps its size once it is) or there are
  WAVs left, and names what it would do ("Dat.wow packed tighter, 8 tracks as FLAC"); when there's nothing left, the
  Options row is **Tidy the install** and tidies straight away, as before round 597.
- Underneath: install/Shrink's WriteCheckedFlac (the rip and Shrink share it) and LeftToShrink; WoWLauncher --tidy
  opens on the page; the test checks both.

## WoWEngine-update-597 (round 597, v0.3.4 update 597)

- **A smaller install** (V034-PLAN 7.9, the owner: "automate the process during installtion to extract and re-encode
  everything with better RLE plus huffman encoding to ensure that the filesize of the overall installation is smaller
  than the original files"; "Both, then we can just update _inmm.dll for the vanilla build to run the FLAC music"):
  - DAT\Dat.wow written again smaller (25.3 MB to 22.8 MB): each sprite's runs joined, a row the same as one before
    it pointing at that one, then packed as it was; the 175 entries that are copies of others stored once. The same
    pictures in every frame and the same bytes for everything else, checked entry by entry before it replaces the old;
    the original game reads it as before (its loader seeks to each entry's offset). MAPS.WoW is left as it is: the
    game's own packing gains only a few hundred bytes there.
  - The ripped music made FLAC (lossless, about 160 MB less over the eight tracks): each track decoded again and
    compared sample for sample, written beside the WAV, read back, and only then the WAV taken away; the playlist
    names the new files. WoW Engine plays them; WoWRevived's _inmm.dll now plays a track's .flac when there's no
    .wav, for the original game.
  - As the install ends, by `[Install] "Smaller archives"` and `"Music as FLAC"` (both on); wowinstall-cli the same
    (`--no-shrink` to leave the files as the discs have them). For an install already there: the launcher's Options,
    **Tidy or shrink the install** (the row that was Tidy the install): Tidy, Smaller: archives and music, or
    Smaller: archives only, the choice kept for later installs. A progress bar; Exit stops it with every file whole.
  - Measured first and the measurements kept (DECISIONS round 597): the game's own RLE and Huffman are already near
    the best those can do (re-encoding every sprite gains 2%, packing the files the game left unpacked 0.1 MB, the
    battle maps nothing), so the savings are the shared copies and the music.
- Underneath: core/Flac (a FLAC encoder: fixed and LPC predictors, Rice partitions, the four stereo forms; as small
  as ffmpeg's on the game's music), core/Repack (sprites and KAT! archives), install/Shrink; tests for each.

## WoWEngine-update-596 (round 596, v0.3.4 update 596)

- **Health boxes in rows on the war map too** (TASKLIST H1, the owner: "make sure the warmap health boxes function
  the same way"): each counter's health boxes go in rows of Display Settings' Health boxes a row (5), every unit's
  shown, each row centred under the counter, as the group icons in battle (round 594). The base game's counters hold
  at most 5, so they look as before; a larger group's boxes no longer stop at 8. 0 keeps the original's one row.
- V034-PLAN 5.10 (carrying) ticked: done but the two pieces it leaves to 6.2's factions.

## WoWEngine-update-595 (round 595, v0.3.4 update 595)

- **Battles one after another, for custom campaigns** (TASKLIST B1, the owner: "If you make a sector contested, it is
  added to the first of a list of battles to play out when you actually play the campaign"): each sector the editor
  leaves with both sides standing in it joins the end of a list, and when the game is played its battles come in that
  order, one after the other, rather than by sector number.
  - The editor's sector menu shows a contested sector's place ("Battle: 2 of 3 when played"); a click moves it one
    sooner, the first going to the end.
  - The list is kept in the save (a small block of the engine's at the end, only when there is one), so "Save as a
    campaign" takes it into the start file.
  - Modern Gameplay, Battles in the editor's order (`[Modern] "Battle order"`, on; off fights them by sector number,
    as the original). Always on in a network match, so both machines agree.

## WoWEngine-update-594 (round 594, v0.3.4 update 594)

- **Units of the other side no longer change hands on loading** (TASKLIST B1, a player's report: "when I was using
  the editor to move Martian units about, exited the campaign and reloaded it, I suddenly somehow, gained control of
  those Martian units while still playing the Human campaign"): the original's saves have no side for a unit on the
  move between sectors (in the original only the player's ever were), so any of the other side's caught travelling
  when the game was saved came back the player's, and stayed so. The editor saves after every edit, so moving them
  there did it at once; Side swap and network matches could too. Now the save keeps whose they are in a small block of
  the engine's at the end, written only when there are any, so other saves are byte for byte the original's.
  - The same cause was behind the Human Repair Workshops mending Martian units (they were the player's by then), and
    battles set up in the editor not playing out on loading (the attackers had become the defenders' own).
  - A save that was already hit keeps the units where they went; the editor's owner change puts them back.
- **Health boxes in rows** (TASKLIST H1, the owner: "stacking them in rows of 5 below the unit itself, ensuring that
  every health bar box is shown"): the boxes under each battle group icon now go five to a row, every unit's shown,
  and the icons are spaced to the group with the most, so a large group's boxes no longer run into the next icon.
  Display Settings, Health boxes a row (`[Modern] "Health boxes a row"`, 1 to 10, 5 by default; 0 the original's
  one row of at most 8).

## WoWEngine-update-593 (round 593, v0.3.4 update 593)

- **The docs read through** (V034-PLAN.md 7.5): README section 15, the engine's README and guides, and the eleven
  readmes in the release were each checked against what the game does now. About fifty lines were stale and are put
  right: menu names (Network Campaign, Start Network Game, Resume Campaign, Modern Gameplay's Computer player and Pods
  and research rows, Colours' More colours), Side swap's menu row and its two values, Walk about's 3D models as the
  default, made earths' 2 to 50 sectors, the editors' Ctrl+F1 to Ctrl+F10, pods on made earths, the texture pack and
  PNG pictures read while any mod is on, the research page pictures' names, wowdump not being in the release, and the
  log's place beside the program. The readmes no longer point at files the release doesn't have.
- **A mod's icons win**: a player icon in a mod's Icons folder now replaces the game folder's one of the same name, as
  Icons\README.txt says (it was the other way round). UI-ICONS.txt is said to be not read yet; the PNG override is the
  way to change the interface's icons for now.

## WoWEngine-update-592 (round 592, v0.3.4 update 592)

- **Every menu fits 640x480 in each language** (V034-PLAN.md 7.4): every menu the engine opens (151 of them) was shown
  in English, French, German, Italian and Spanish at 640x480 and its words checked against the screen; 125 rows and
  lines didn't fit. Now none do:
  - A menu taller than the screen (Skirmish, Create a campaign, the German Files menu) goes on pages with a Next page
    row, the heading and the way back on each, as menus laid out by WoWEngine.ini already did.
  - A row wider than its menu (Carrying in German, Pods in French, the saved seeds, the save editor's sides) widens the
    whole menu to fit, as far as the screen allows; the rows' backings are drawn out from their middles, so a check
    box stays at the left. Where a menu can't widen (a text block, two columns), the row ends in "..." and its tool tip
    has the whole caption.
  - War map messages too long for the line (the editor's note in French, German and Italian) go on more lines, short
    of the globe and clock; the drawing screen's status line ends in "..." if it must, and its German new-seed note is
    shorter; "Saved as a mod" names the file from the game folder (Mods\AI tables\ai.txt), not the whole path.
  - For testers: `WOWENGINE_MENU_CHECK=1` logs anything that doesn't fit; `tools/menu-check.sh` runs the whole check
    on a copy of the install.

## WoWEngine-update-591 (round 591, v0.3.4 update 591)

- **Crowded battles faster** (V034-PLAN.md 7.2, TASKLIST P2 and 29), measured with callgrind on a crowded skirmish
  (size 2, attack=999, garrison=99, 1,200 ticks): 53.0 billion instructions before, 22.1 billion now; an ordinary size
  2 battle runs about four times faster headless. Every battle plays out exactly as before: the records, the seed sweeps
  and the arena's results are the same.
  - The view list (what's drawn, in depth order) was sorted whole for every effect, light, shell and pod added: a
    quarter of a crowded battle's time. Now each is put in its place, and when an update has already moved the keys
    the list is sorted once at the update's end (RekeyViews), as it already was.
  - Each moving effect and each unit's light looked through the whole view list for its own object every update; now
    they're all moved in one walk of the list.
  - The steering's search for what's in a unit's way looks at the scenery of the four buckets round it only (a grid
    made again when scenery is added or the editor moves some), in the same order, so it finds the same thing.
  - What's left of the review (the units in a grid, models posed only when they've changed, the fog, the HUD) is
    TASKLIST P2b.

## WoWEngine-update-590 (round 590, v0.3.4 update 590)

- **Logs that are always useful** (V034-PLAN.md 7.3, TASKLIST R10b): WoWEngine.log now has a line for each setting
  changed while playing ("Setting: [Modern] Bridge control = 1 (was 0)"; a value not in the file counts as its
  default, so a first start filling the file in says nothing; [Multiplayer]'s names and addresses left out, as at the
  start), and at the start which folders were used: the game's, the programs', how many preset files and mods
  are there and how many are on. With the build, the settings not at their defaults, the mods and the texture pack
  already there, a sent log is enough to see what was played with.
- **One place for tidying** (TASKLIST F8b): Game Options, Presets, Clean up the kept copies and the launcher's Options,
  **Tidy the install** (a new row) do the same thing: the log and skirmish record before last and half-written files
  (.part, .tmp) left by a stop in the game's folder, the programs', SaveGame, GameSave, Mods and each mod's folder are
  taken away; a paused HD movie download, the .old copies kept before a save was fixed and the original game's own files
  the launcher keeps aside (.previous, such as its smackw32.dll) are left, each said in the log. Before, every .previous
  file went, which could take the original's smackw32.dll where the game and the programs share a folder. DAT is never
  looked in.
- Underneath: core/Tidy (a test), Settings::SetString's log line, the launcher's options seven rows 20 apart.

## WoWEngine-update-589 (round 589, v0.3.4 update 589)

- **The Modern game preset** (V034-PLAN.md 7.7): Game Options, Presets, **Modern game**: one choice for the modern
  game, from WoW Engine's defaults: carrying (Flying Machines, Ironclads, Balloons) with its research (Landers,
  Handling), Bridge control and Bridges stay broken, upgraded buildings in battle, the map's scenery kept fallen, rebuilt
  and buildable, the placement hologram, grouped icons, building from the war map, pods asked for by research, the
  status strip, 12 o'clock, research in pages, newest saves first and more save slots. Each stays a setting of its own.
- **Preset files**: every .txt in the main folder's Presets (and a mod's) is a row on the Presets menu, read each time
  it's shown: [Preset] Name (in each language), About (the tool tip), Base (defaults, original or none), then any
  section's lines, set as written. The Modern game is Presets\Modern.txt; copy it to make your own.
- Underneath: core/PresetFile (Parse, a test), FrontEnd::FindPresetFiles and the rows from param 10, make_release
  copies resources/Presets.

## WoWEngine-update-588 (round 588, v0.3.4 update 588)

- **Phase 7 begun, 7.1 done**: every TASKLIST item marked [~] (partly done) is now either finished or split: what's
  done ticked, what's left a new item of its own naming where it goes (a Phase 7 or 8 item, the owner's Windows checks,
  or after the release). 26 items: six were already done in V034-PLAN (A26a, A17, A16, A14, V34-5, V34-11) and A4's
  last part had landed in rounds 461 and 490-491.
- **A random campaign's own pods** (S5's last engine part): More choices on the Skirmish menu, *Pods* and *A pod every
  (hours)*, or pods= (0-999) and podhours= (1-720) in the seed line: the Martians' pods in that game, kept beside its
  save as .pods so it plays the same when loaded, over the settings. Absent, as before. On a made earth, pods= above 0
  turns its pods on.
- Underneath: skirmish::Settings pods / podHours (written only when set, never drawn; a test), seedkeys' two keys in
  five languages, FrontEnd::gamePods read in StartWarMap and applied last in PodRules, LinePods for a made earth's flag.

## WoWEngine-update-587 (round 587, v0.3.4 update 587)

- **Ride cameras** (V034-PLAN.md 4.6, the extra step after Phase 5): where the camera sits when you ride each kind of
  unit is now a file, **RideCameras.ini** beside WoWRevived.ini, a section a unit type over a [Default]: Height,
  Forward, Side, Pitch, Model (the ridden unit drawn round you), Behind and Above (third person). It's read again
  whenever it changes, so a camera is tuned while riding: edit, save, and it moves. Height and Forward can be "auto",
  worked out from the unit's model (the front of its topmost part, the eye just ahead), "auto+6" / "auto-4", or a
  number. A type's section is written the first time it's ridden, with what auto found as a comment. Ctrl with the
  arrows, PageUp / PageDown, Home / End, M and Backspace tune it while riding and write the section; a line at the top
  shows the values. A mod's own RideCameras.ini is used while the mod is on (read only). [Modern] "Ride cameras" (1, a row on Display
  Settings); off rides with round 549's eye.
- Underneath: core/RideCamera (Parse, a type's Seat over [Default], ParseValue, FromModel, Section, Header; tested);
  Walk about's riding puts the model's points in the unit's frame for auto, checks the file's time every 30 updates,
  and writes a section through menulayout::ReplaceSection.

## WoWEngine-update-586 (round 586, v0.3.4 update 586)

- **The menu editor** (V034-PLAN.md 5.11, the last of it): **Ctrl+F11** on any menu edits it where it is shown. Click
  a row to pick it, drag it onto another (or Shift+Up / Down) to move it, Delete hides it, Insert shows the hidden
  again, F2 gives it a caption of its own, R puts the engine's menu back, Escape ends. Each change is written to
  WoWEngine.ini's section for the menu (round 559's menus file) and the menu is laid out again from it at once, so the
  file and the editor are one. A band at the top (the foot, when the row picked is under it) names the menu and row.
  [Editor] "Menu editor" (1) turns Ctrl+F11 off at 0; the Editors list has a row for it. It needs [Modern] "Menus file"
  at 1 and the game folder's own WoWEngine.ini (a mod's is read only); otherwise a line says why.
- Underneath: menulayout::Complete / WriteSection / ReplaceSection (tested); Menu keeps the rows the engine made
  (KeepEngineRows) so ResetLayout and the file lay it out again; Menu::RowShift for menus drawn beside a picture (the
  earth editor, Data Analysis); FrontEnd::MenuEditKey / MenuEditMouse / MenuEditText / DrawMenuEditor (MenuFile.cpp).

## WoWEngine-update-585 (round 585, v0.3.4 update 585)

- **The war map's free function keys** (V034-PLAN.md 5.11): **F6**, the Holdings view: every sector shaded by who holds
  it (yours bright, the enemy's dark, no one's as it is), over the counters of whichever view is up; F6 again turns it
  off. **F7**, the tally: each side's sectors, units and buildings and what its facilities make an hour of each of its
  resources, in a panel on the map (the enemy's units and buildings "?" outside the editor). Both on the Keys screen
  ([Keys] "War map holdings view", "War map tally"); neither is kept in the save.
- **Macros**: [Macros] in WoWRevived.ini binds a function key (F1-F12, Shift+ or Alt+ before it) to a list of keys,
  "F3,wait:60,F4,wait:60,F5"; wait:n waits n updates, WheelUp and WheelDown turn the wheel; file:<name> plays
  Multiverse\Macros\<name>.txt (the game's or a mod's). The macro's key is taken before the game's own; the keys it
  presses go through the game's [Keys] as the player's would. Ctrl+F keys are never a macro's (the editors' switcher).
- Underneath: WarMap holdingsView / tallyShown / DrawTally; FrontEnd::StartMacro / RunMacro (the steps played over
  the updates); the settings table's [Macros] section (F10, F11, Shift+F12 listed, empty).

## WoWEngine-update-584 (round 584, v0.3.4 update 584)

- **The war map editor's Resource views** (V034-PLAN.md 5.11, the first part): in the editor, F3-F5 (or Space) show
  each resource as in play, and the mouse wheel over a sector adds or takes 5 of it (Shift: 1), 0 to 999; the shading,
  the tips and the economy follow at once. The line at the foot says so in those views. What's changed is kept beside
  the save, SaveGame\<save>.deposits ("sector d0 d1 d2 d3 d4 d5" a line), and the game played from that save uses it;
  a sector not changed has its land's deposits from OBJ.ojd. Ctrl+Z takes back one turn of the wheel (one sector, one
  resource) at a time, and an ordinary edit's undo puts the deposits back as they were with it. A new campaign in the
  slot takes the file away. Not in network matches (both machines use the land's).
- Underneath: WarMap::Deposit / DepositsText / ReadDeposits and depositEdits (ResourceGain and FacilityOutput read
  Deposit); EditorWheel's Resource-view branch; FrontEnd's editUndoDeposits beside each undo point, WriteDepositsFile.

## WoWEngine-update-583 (round 583, v0.3.4 update 583)

- **The map's own buildings in the Build List** (V034-PLAN.md 5.13, now done): **Build the map's own buildings** on
  The map's buildings ([Modern] "Build the map's own buildings", 0). A construction vehicle's Build List in a battle
  lists, after the side's own, the houses, farms, churches and other scenery the original's battle maps stand (the
  types found in dat\1-30.nsb; not the pod). Choosing one places it as a building is placed, green where a building of
  its size could stand; it goes up at once and costs nothing. It's an order like any other (recorded, replayed). With
  Scenery stays destroyed what's built is kept with the sector and stands again at its next battles.
- **Buildable scenery**: a page on The map's buildings, one row a type (its name and number), eight a page, to turn
  each off or on; kept as [Mods] "Buildable scenery off" (the numbers, "|" between) so a mod can say which are built.
- The Build List in a battle opens, as the original's, only while no enemy is on the map. Not in network matches; the
  editors' lists already have every type.
- Underneath: game::BattlePlaceScenery (0x12F); BattleMap::PlaceBuiltScenery and builtScenery (a built piece comes back
  as -type in the .scenery file); WarMap::SceneryTypesIn / MapOwnSceneryTypes / SceneryBuildable / SceneryListed /
  SetBuildScenery; the placement tool's scenery footprint its own ground (Radius46), not its hit points.

## WoWEngine-update-582 (round 582, v0.3.4 update 582)

- **The pods' craters kept** (V034-PLAN.md 5.13): with Scenery stays destroyed, a Martian pod that landed in a battle
  and wasn't destroyed stands where it came down at the sector's next battles (no blast again), and the scorched
  ground no longer fades between battles. With Rebuild the sector's buildings, a sector the Humans hold clears a pod's
  wreck the same way it rebuilds a piece (48 hours at its building speed); the Martians' sectors keep theirs.
- **The scenery's events**: the war map says what a battle knocked down ("Sector 24: 3 piece(s) of scenery down"),
  each piece rebuilt and each wreck cleared, as events of the war map's own (the ones a script will hook, SCRIPTING.md).
  **Tell me when scenery is rebuilt** on The map's buildings ([Event] "Scenery Rebuilt", 0) opens a box for them too.
  An agent's state lists the scenery down, sector by sector.
- Underneath: WarMap events SceneryFell, SceneryRebuilt, PodCleared (after the original's twenty); FallenPiece type
  -179 a standing pod; RebuildScenery takes the first piece its holder can put right; BattleMap::LandPod(..., blasts),
  the kept pods landed before the battle's own (its place kept as the deployment's centre), FallenScenery() handing
  back the standing pods; the Damage Layer's fade skipped with setup.sceneryStays.

## WoWEngine-update-581 (round 581, v0.3.4 update 581)

- **Scenery stays destroyed** (V034-PLAN.md 5.13): the houses, farms, woods and key buildings destroyed in a sector's
  battles stay down at its next battles, kept beside the save (SaveGame\<save>.scenery). [Modern] "Scenery stays
  destroyed" (0).
- **Rebuild the sector's buildings**: a held sector's economy puts its fallen scenery back, one piece every 48 hours at
  its holder's building speed there. [Modern] "Rebuild the sector's buildings" (0).
- **The map's buildings**, a new menu on Modern Gameplay: those two, and Full control on bridges and Bridges stay broken
  moved there from Modern Gameplay. The default settings button resets all four.
- Not in network matches.
- Underneath: BattleMap Prop keyX/keyY and fell, Circle fell, FallenScenery(), setup.sceneryStays / fallenScenery;
  WarMap::FallenPiece, SetFallenScenery, RebuildScenery (hourly, after RebuildBridges), FallenSceneryText /
  ReadFallenScenery; FrontEnd::MapBuildingsMenu.

## WoWEngine-update-580 (round 580, v0.3.4 update 580)

- **Carried units seen with their carrier** (V034-PLAN.md 5.10): the last unit aboard is drawn as its own model,
  slung low under a Flying Machine or Balloon, on an Ironclad's deck, with how many ride it. [Modern] "Riders drawn"
  (1; 0 the counter's icon, as round 573). The Carrying menu's **Carried units in battle** row now has three steps:
  off, aboard with the icon, aboard with the model.
- **The Humans carry in skirmish battles**: an Ironclad named in attackunits= (19) comes in, its riders aboard, when
  carry= gives boats a load and the sector has a coast (before, the draws left boats out and the Humans never carried).
- **Try carrying with each side**: two seed lines come with the game, Multiverse\Seeds\Carrying - Humans.txt and
  Carrying - Martians.txt, in the seed book (Skirmish, More choices, Seeds).
- Underneath: BattleMap::MakeRiderModels / DrawRiderModel (a WofInstance per riding type, at 0.6 of its scale, posed
  with the carrier's heading); WarMap::MakeSkirmishBattle's named boats; make_release.py copies Multiverse\Seeds.
- Fixed in the docs: round 578's headings in DECISIONS.md and here had been lost.

## WoWEngine-update-579 (round 579, v0.3.4 update 579)

- **Join a replay part way** (V034-PLAN.md 5.14): Enter while a skirmish's replay plays takes it over from that
  moment. The record's orders so far stand, you play on, and the game is yours from there (its result, history line
  and record); that record replays the whole thing, the replay's part then yours (tried: joined at 0:13, its 20
  checksums agree to the end). A replay says so at the top: "A replay. Enter: join it from here. F12: a favourite."
  On by default: **Join replays** ([Modern] "Join replays", the Demo battles menu).
- **A favourite from any battle**: F12 ([Keys] "Battle keep favourite") keeps the battle in SaveGame\Favourites.txt,
  which the seed book lists first. A skirmish's battle (played, replayed or a demo) keeps its own seed line; a
  campaign's or a war map skirmish's battle keeps its sector, your side, who holds it and its hour as a battle
  skirmish's line, the rest drawn from a fresh seed.
- **Fixed**: the Demo battles menu ran off the screen at 640 x 480 (heading and Previous Menu out of sight). Its
  battle choices are on their own page, **The battles' choices**.
- Underneath: BattleMap::JoinPlayback (the record's orders so far handed back, the checks and the record's ending
  dropped, the HUD shown); FrontEnd::ReplayKey, KeepFavourite, KeepSeedLine (KeepDemoLine's, for any line),
  DemoChoicesMenu.

## WoWEngine-update-578 (round 578, v0.3.4 update 578)

- **The Windows and macOS builds fixed** (V034-PLAN.md 5.12). Windows had failed since round 567 on one line of
  wowdump: a variable named `far`, which windows.h turns into nothing. Every such name (`far`, `near`) is renamed
  through the code, so the trap can't come back. macOS failed one test (the AI editor's: a check holding into a
  vector that was already gone, which GCC on Linux let pass) and took two hours to build: `--parallel` with no count
  is an unlimited `make -j` under the Mac's Makefiles, every compile at once on a three-core runner. Each runner
  now builds with its own job count.
- **Fixed**: in the battle map editor, undoing a fractal stamp took away every road, railway or path stroke drawn
  before it.
- Underneath: `tools/platform-check.sh`, run on Linux before a push, compiles every file as Windows (MinGW) and
  through clang's dangling-reference warnings (macOS's compiler), the two ways the builds had broken; the warnings
  the Mac build showed in the engine's own code cleared.

## WoWEngine-update-577 (round 577, v0.3.4 update 577)

- **The research screen in pages** (V034-PLAN.md 5.10): what doesn't fit goes on further pages. A folder with more
  tabs than fit above the drawer (the Martians': the screen's foot) shows as many as fit and one more tab, **Tabs 1
  of 2 >>**, that steps to the next ones, even with a page open. A page's text or its proposals that run past their
  picture end in **More (1 of 2) >>**. The original's own pages fit, so they look as they did. On by default:
  **Research in pages** ([Modern] "Research in pages"; 0 shows everything at once, as the original).
- **Pods and research**: a new menu under Modern Gameplay with the pods' five rows (before a game, as before), the
  hours the Pods from Mars and the carriers' research take (new rows: [Tweak] "Pod research hours", "Carrying
  research hours") and Research in pages.
- **Fixed**: Modern Gameplay ran off the screen at 640 x 480 (its heading and Previous Menu out of sight) since the
  pods' rows were added; with them on their own menu it fits again. The default settings button sets the research
  hours back too.
- Underneath: Research::Plan's window of tabs (PageShown, VisiblePages, SetPageWindow; the folders unroll only the
  window's), research::SplitPages; a wrapped text on the page kept a line at a time so it can go over a page's end
  (tested: research in pages).

## WoWEngine-update-576 (round 576, v0.3.4 update 576)

- **Carrying research** (V034-PLAN.md 5.10): a new Carrying row, **Carriers need research**, off by default. Carrying
  is then learnt as cheap research: the Humans' **Landers I-III**, on a page beside the Ironclad's with its picture
  (the Ironclad's turret space turned over to troops and machines), and the Martians' **Handling I-III**, beside the
  Flying Machine's with its see-through picture (pilots trained to carry other machines). A side carries only from
  grade I. Each Lander grade adds one to an Ironclad's load (up to 5). A hit Flying Machine with riders drops its
  last one 30% of the time at grade I, 15% at II and 5% at III: over dry ground it lands at half health, over water
  it's lost. The grades take 48, 96 and 144 hours ([Tweak] "Carrying research hours"). The computer player isn't
  held to them. With the row off nothing changes, and records replay as before.
- Underneath: warmap::CarryRules grades per side (WarMap::CarryingNow), CarrierTable / DropChance by grade, the
  battle's setup with each side's carriers and drop chance, BattleMap::DropRiders; Research::Own items left alone by
  the skirmishes' research generations (tested: carrying research).

## WoWEngine-update-575 (round 575, v0.3.4 update 575)

- **Observation Balloons carry** (V034-PLAN.md 5.10): a new Carrying row, off by default. A Human Balloon takes a land
  unit with it (**Each Balloon carries**, 1-5) and sets it down over land, as a Flying Machine does
  ([Modern] "Balloons carry", "Balloon load").
- **Carriers as table entries**: carrying belongs to a unit type now, not to two units. A mod adds its own carriers of
  any kind with `[Modern] "Carriers"` in WoWRevived.ini: `type:load:where` entries (where: land, shore or any), e.g.
  `28:2:any` makes the Construction Vehicle a land lander carrying 2. An entry for the Flying Machine (77), Ironclad
  (19) or Balloon (25) replaces the menu's; load 0 takes it out. A land carrier's riders keep to land links; only a
  sea or sky carrier takes them over the sea. Only land units ever ride.
- The Carrying menu fits 640 x 480 again: its descriptions are the rows' tool tips, and also shown under the rows when
  Longer menu pages gives the room.
- Underneath: warmap::CarrierTable / FindCarrier / ParseCarriers (tested); the battle's setup holds the table, and a
  carrier's set-down place (over land; within reach of land) comes from its entry.

## WoWEngine-update-574 (round 574, v0.3.4 update 574)

- **Carrying in skirmish battles**: Battle Skirmish's More choices has a new **Attackers carried** row: off, by Flying
  Machine, by Ironclad, or both (the loads from Modern Gameplay's Carrying menu). The attackers' land units then start
  aboard the attacking carriers, as in a campaign attack. It's in the seed line as **carry=F:B** (the flier's and the
  boat's loads, 0-5), so the record replays it the same; in a skirmish loaded carriers always hold their fire.
- **Fixed**: units set down by Unload could be put far from their carrier (their group had no ground to stand on, as
  it left before the battle's ground costs were worked out); they now step off beside it. At 640 x 480, More choices'
  description gives way to the new row for battles (the rows' tips say the same).

## WoWEngine-update-573 (round 573, v0.3.4 update 573)

- **Carrying in battle** (V034-PLAN.md 5.10, the battle map's half): land units that came into an attack on Flying
  Machines or Ironclads start the battle aboard them. The last one taken on is shown over its carrier with the count;
  **Unload** on the carrier's right-click menu (or **U**) sets them down beside it, offered only over land for a Flying
  Machine and near the shore for an Ironclad. A destroyed carrier takes its riders with it, one leaving the map takes
  them along, and a loaded carrier holds its fire. Two new rows on Modern Gameplay, Carrying: **Carried units ride in
  battle** ([Modern] "Carried in battle") and **Loaded carriers hold fire** ([Modern] "Loaded carriers hold fire"),
  both on. (Skirmish battles: update 574.)
- **Menus' descriptions on the rows' own glass**: every menu text block (the Carrying menu's, a briefing's, the
  Computer player's and Difficulty's) now sits on the same see-through glass as the menu's heading and rows, as wide as
  they are (it was the wider push-button width, past the rows' edges), darkened behind so it always reads.
- Underneath: the war map marks the counters that arrived carried or carrying (not saved; cleared when they move again
  or the battle ends); battle groups carry the route they came on; warmap::Board seats each route's riding groups,
  whole, on that route's carriers up to each load (tested); Unload is an order (game::BattleUnload), so it's recorded.

## WoWEngine-update-572 (round 572, v0.3.4 update 572)

- **Jump into a demo battle**: while one plays, **Enter** takes control of it as it stands (Enter again for the other
  side, until your first order), and it goes on as your own skirmish. **Space** pauses it, **R** plays it again from the
  start, **F** keeps its seed as a favourite. Demo battles' keys, on the Demo battles menu ([Modern] "Demo battle keys").
- **Favourite and recently seen seeds**: SaveGame\Favourites.txt and SaveGame\Demos.txt (the last 50 demos), both
  in the seed book, favourites first.
- **Pause any battle** with the Pause key (not a network match's); Display Settings' Pause key row ([Modern] "Pause key").
- A demo taken over is recorded with the take, so its replay plays the same; the group icons and the debriefing follow
  the side you play after a swap (also Side swap's H: the group icons now show for the other side).

## WoWEngine-update-571 (round 571, v0.3.4 update 571)

- **Group icons by type** (V034-PLAN.md 5.5, groups for large multiplayer games): Display Settings' **Group icons**
  row ([Modern] "Group icons": off, the original's, one icon per group; by type when crowded, once the icons would
  take more than a row; or always by type). Each unit type's groups share one icon showing how many it holds; a click
  selects them all, Shift adds them to the selection, a second click looks at them. Phase 5 done but its extras.
- Planned (V034-PLAN.md 7.9): the install re-encoding the game's files smaller (WoWViewer's RLE, FFUH's Huffman),
  loose or packed again.

## WoWEngine-update-570 (round 570, v0.3.4 update 570)

- **Larger battle maps** (V034-PLAN.md 5.5 and 5.9): with Battle maps: made, the earth editor's **Made battle maps'
  size** makes each sector's map larger than the original map it borrows, 100% to 200% (25% a step; 100%, the
  default, as before). Hills, water and ground are spread over the larger map and its trees and buildings moved out
  with it; both sides' forces, sites and entry points are placed to match. With Battle map sizes: by sector size, a
  map grows only up to its sector's share of the land. In the seed line as `mapgrow=N`.
- A larger made map is painted with blocks of the original's ground rather than draped with its picture, and the
  original's towns stay where they are on it.

## WoWEngine-update-569 (round 569, v0.3.4 update 569)

- **Each home's own strength** (V034-PLAN.md 5.7): on the Skirmish menus' earth the mouse wheel over a home makes it
  stronger or weaker, 25% a step from 25% to 300% (its white dots thicker or thinner); the home's garrison grows or
  shrinks with it, and under 60% its fortress is a base, under 35% an outpost. In the seed line as
  `homestrength=H:M` (the Humans' first; 100:100, the default, as before).
- Fixed: the check for maps past what the original can hold read a battle map's vertex count as its count of ground
  patches, so the largest original-sized maps were reported as too many.

## WoWEngine-update-568 (round 568, v0.3.4 update 568)

- **Data Analysis** (the owner: "the name of the button ... should be words not numbers for the graphs button, data
  analysis or something like that"): Game Options' row that read 10^N is Data Analysis, an engine text for both sides,
  and the screen's heading with it. A sixth chart, **the table**: each dimension by name with the original's count and
  WoW Engine's as powers of ten (10^1.5M for the very large). A **Counting** row steps through the base game's setups
  (the default, as before), with every option (each of WoW Engine's on/off options another factor of 2, more where an
  option has more choices) and every playthrough (200 counters' war map orders, hour by hour, for a year: an absurd
  number); kept as `[WoW Engine] "Data analysis counts"` (0, 1, 2).
- **The Skirmish menu's earth by the wheel** (V034-PLAN.md 5.7): Shift over the bar the neutral share, Ctrl over the
  bar the balance, the bar's two ends each side's weapons, Shift over the earth the hour, Ctrl over a made earth pods.

## WoWEngine-update-567 (round 567, v0.3.4 update 567)

- **Battle maps in proportion to their sectors** (V034-PLAN.md 5.9): the earth editor's new row Battle map sizes: by
  sector size (mapscale=1 in a seed line) gives each sector of a made earth the original battle map nearest its size
  on the war map, the big sectors the big maps and the small ones the small; as dealt, the default, keeps every earth
  as it was. Under the preview the editor says how many sectors have a battle map far from their size (more than
  twice or under half their share), and `wowdump --earth` lists them.

## WoWEngine-update-566 (round 566, v0.3.4 update 566)

- **The British Isles with more than 30 sectors** (V034-PLAN.md 5.8): choose the original's shape (the earth editor's
  Translate, or shape=original in a seed line) and raise the sector count past 30: the original's sectors are broken
  into parts inside their own borders, the largest first, so the map keeps its shape. London, the Martian landing,
  the pods, the names and the battle maps stay the original's; each new part borrows its sector's battle map.
- **Break up on the drawing** (More tools): click a sector to break it into 2, 3 or 4 parts inside its own borders;
  click the button again, or roll the wheel, to choose how many. Undone with Ctrl+Z.

## WoWEngine-update-565 (round 565, v0.3.4 update 565)

- **From the Skirmish menu's earth into a sector's battle map editor** (V034-PLAN.md 5.7): double click a sector of the
  earth beside the menu (a random campaign's or a Multiverse earth's) and its battle map opens in the editor, the earth
  started as a campaign for the editor with its save slot taken for you (the one this seed already has, else the first
  empty). Leave area brings you back to the menu you came from. A double click on the sea still opens the drawing.

## WoWEngine-update-564 (round 564, v0.3.4 update 564)

- **Carriers on the war map** (V034-PLAN.md 5.10): with Modern Gameplay, Carrying, Martian Flying Machines (1 battle
  unit each, a group of 3 carrying a Martian group of 3) and Human Ironclads (2 each) take land units sent with them:
  select both and Move, and if the carriers have room for all of them they go the carriers' way, over the sea or
  anywhere. Only land units are carried, never a boat, a flier or another carrier. Each load a setting (1-5); off by
  default and not in network matches yet. The battle map's half (the load shown, Unload on the right button's menu),
  the Human Lander and the research for both sides come next.

## WoWEngine-update-563 (round 563, v0.3.4 update 563)

- **The Skirmish menu's earth as a small editor**: drag the dotted homes to any sector; the mouse wheel over a sector
  steps who holds it by 25% (green the Humans', red the Martians', 0 no one's), over the bar under the earth every sector
  at once; sectors shaded by how firmly they're held. Kept in the seed line (homes=, leans=). [Modern] "Drag homes on the
  map", on More choices.
- **Swap HQs** under the earth's bar wherever it's shown; the earth centred on the height of the menu's rows beside it.
- **No homes on lone islands**: a made earth puts both homes on its largest land (another island had counted as the
  farthest sector of all, so a home could start on one); a dragged home can't go on a cut-off sector unless [Modern]
  "Homes on islands" (More choices).

## WoWEngine-update-562 (round 562, v0.3.4 update 562)

- **The opening battle** (V034-PLAN.md 5.5): a game can open on a battle map and go on to the war map after it. A random
  campaign's More choices, Opening battle (your home attacked, or the front for you to take), opening= in the seed line;
  a custom campaign's "opening battle =" a sector, fought with what its start file has there, so a battle map made by
  hand is the campaign's first level.
- **Fix: make_release.py named the release after a DLL**: building the original game's DLLs left the zip as
  _inmm.dll.zip and its folder as _inmm.dll; they're WoWEngine-v<version> again.

## WoWEngine-update-561 (round 561, v0.3.4 update 561)

- **Road, railway and bridge brushes in the battle map editor** (V034-PLAN.md 5.6, TASKLIST A6b): L a road, K a
  railway, laid point by point, each line kept as its points (vectors) so it's undone a point at a time, saved with the
  sector and written in a battle skirmish's seed line (roads=); the picture is the map's own road or track, a straight
  stretch of it picked up with Shift and laid along the line turned to it. Curved (smooth from each piece's direction)
  or straight lines, Ctrl+L / Ctrl+K. J lays a bridge between two clicks, Shift+J its kind. [Editor] "Road brush
  width", "Railway brush width", "Road brush curves", on the Editors list's new brushes menu; the list's help is its
  tooltip now.

## WoWEngine-update-560 (round 560, v0.3.4 update 560)

- **The side swap's full swap**: [Modern] "Side swap" = 2 (the Computer player menu's Side swap row): H in a
  single-player game hands your side to the computer and gives you the other, on the war map (the computer player
  takes up the side left, its build sites that faction's) and in a battle under way; H again swaps back. 1 is the old
  swap, where the computer goes on playing its own side.
- **The demo battles' own menu** (Display Settings, Demo battles): when they play (3 minutes idle by default with WoW
  Engine's options on), whose side they're seen from, the forces, the attackers' and defenders' strengths, the base,
  the sector, the sides, the battle map (random by default: the original's or one made from the seed), the music, a
  quiet battle moving on to the next after 40 seconds with nothing hurt, the editors' menus, and Watch one now.
- **The Skirmish menus' earth beside the menu**: laid out as the earth editor's, the menu moved aside and the earth
  larger beside it; a double click on a war map's earth opens its drawing. Display Settings' Skirmish map row: beside
  the menu, in the margin (as before), or off.

## WoWEngine-update-559 (round 559, v0.3.4 update 559)

- **The menus laid out from a file (WoWEngine.ini)**: beside WoWRevived.ini (the settings), WoWEngine.ini lays out
  every menu. The engine writes a menu's section the first time it's shown (`[Main Menu 0x90]`, a line a row:
  `t1036 = Start New Campaign`, the key the row's TEXT.ojd string id or its command, the same in every language).
  Comment a line out and the row is hidden; move lines and rows move; a caption in quotes is the row's own text;
  `add = Caption | action` adds rows of your own (`open 0x9020`, `skirmish <settings line>`, `toggle Section/Key`,
  `set Section/Key value`). A menu laid out taller than the screen's room for menus (the lists' room) goes on pages,
  a Next Page row cycling them, the heading and the way back on each. A mod's own WoWEngine.ini lays out its menus.
  The Mods menu's *Menus file* row: Off, Read and written (the default), Read only. Examples in the Menus folder.
- **make_release finds CMake without the Native Tools prompt**: the original game's DLLs are built with the CMake
  Visual Studio installs (found through vswhere), so make_release.bat works from a double click again.

## WoWEngine-update-558 (round 558, v0.3.4 update 558)

- **The playlist written by the install**: HumanMartianPlaylist.m3u8 is no longer shipped in resources and copied;
  the install writes it in the main folder, listing only the music tracks it ripped (no playlist without music), and
  the launcher brings it up to date when the music comes later (the discs or .bin/.cue images given afterwards).
- **The original game's DLLs in a release made at home**: tools/make_release.py (make_release.bat) builds Smackw32.dll
  and _inmm.dll from WoWPatches (32-bit) into the release's resources\original on Windows when they aren't there, as
  the GitHub workflow always has; a release that can't have them isn't made, and says why.
- **Map preview on by default**: the Skirmish menus show the war map the game will play on, changing with the
  settings ([Modern] "Map preview" = 0 turns it off; the Original preset does too).

## WoWEngine-update-557 (round 557, v0.3.4 update 557)

- **The original game from the launcher (Windows)**: WoW_patched.exe and its two DLLs (Smackw32.dll, _inmm.dll) are
  brought into the game's folder from the release's resources\original before every start of the original, not
  only when Options, Play with is switched to it. An install whose WoWRevived.ini already chose the original (from an
  earlier install) never had them copied, so Windows couldn't find _inmm.dll. A file still missing is now named in
  the launcher's own message, with what to do, rather than left to Windows' error.

## WoWEngine-update-556 (round 556, v0.3.4 update 556)

- **Each bot its own computer player** (V034-PLAN.md 5.3): a battle skirmish's More choices has **Computer sides**
  (shown with more than two sides; `bots=own` in the seed line). "One player for all" is the original's way;
  "each its own player" gives every computer side its own computer player, with its own groups, threats and plans: it
  defends its own base and goes out for the other teams' bases as well as what it sees, so rival bots fight each
  other and an allied bot attacks your enemies. In a network match each bot (sides 3 and 4) has its own, the same on
  both machines (checked: 3000 ticks of a four-base match in step). Computer player depth 1-10 makes each attack at
  once; the original's depth waits for a lead. The Sides row adds "each bot its own".
- The developers' `WOWENGINE_BOTS_LOG=1`: each bot's plans (side, target and its side, sent, roaming).

## WoWEngine-update-555 (round 555, v0.3.4 update 555)

- **Network skirmishes**: Multiplayer, Host Game, **Campaign: Skirmish**. "Set up the skirmish" opens the Skirmish
  menu itself (every choice, More choices included) with "Use for the match" to come back; the host's menu shows the
  seed and the battle's Sides in words. The host makes the skirmish once and sends it with the rules (the joining
  player's Accept page shows its line); both machines then play the same battle or random campaign. A battle
  skirmish: the host side 1, the joining player side 2, any third and fourth side **bots**, the computer player run the
  same way on both machines; bases= and teams= as for one player (sides=4 teams=0011 the two players against two
  bots, teams=0101 each with a bot). The battle opens with the battle box, either player starting it; when one team
  is left the match ends for both ("The skirmish is over").
- **Menus for round 551's options**: Display Settings has **Watch in 3D**, **Replay clock** and **Hide the HUD**; the
  Colours page has **More colours** with the **third and fourth sides'** colours (and Text colours and Made earths'
  look, moved there so the page fits at 640 x 480).
- **Fix (network battles)**: the shells' landings and cascading blasts went off in the order of their effect slots,
  which smoke made only outside each player's own fog takes on one machine only; two machines could set them off in
  other orders and fall out of step (a bases skirmish at its 1003rd tick). They go off in the order they were made.
- Developer: `WOWENGINE_BATTLE_EVERY` / `WOWENGINE_BATTLE_FROM` narrow the battle checksum lines, `WOWENGINE_HIT_LOG`
  logs each hit from a tick, `WOWENGINE_RESEARCH_LOG` the research multipliers each battle starts with.

## WoWEngine-update-554 (round 554, v0.3.4 update 554)

- **Two to four bases on one battle map** (V034-PLAN.md 5.2, the "dual fortress" skirmish): a battle skirmish's
  `bases=2`, `3` or `4` gives every side a base and an army of its own on one battle map, yours and one to three of
  the computer's. The bases stand as far apart as the land lets them (on a map with a coast they're along the land,
  not in the sea), each its faction's own plan for the sector drawn together to fit its part of the map and fitted
  to the ground; each army is the attackers' strength and starts round its own base. `teams=` works with them
  (`bases=4 teams=0101`: two bases against two). The More choices page has a **Sides** row that steps through the
  layouts: 2-4 sides attacking, or a base each, and their teams.
- **Fix**: placing a building on the nearest ground it fits (round 511's moved homes, homes=) read the battle map's
  width wrongly and only ever tried the building's own spot; it now looks round it as meant.

## WoWEngine-update-553 (round 553, v0.3.4 update 553)

- **Teams and allies on a battle map** (V034-PLAN.md 5.1, the second step): a battle skirmish's `teams=` gives each
  side its team, a digit per side, the player's first (`sides=3 teams=010`: the third side fights alongside you;
  `sides=4 teams=0101`: two against two). Sides on one team don't fire on each other. An ally's units are never
  under the fog, light the fog round them as yours do, and count as yours when the battle ends; what they see isn't
  passed to the enemy's AI. On the minimap an ally is light blue, a third side magenta and a fourth cyan. A line
  without `teams=` plays as round 552's (every side against every other); a two-sided battle as it always did.

## WoWEngine-update-552 (round 552, v0.3.4 update 552)

- **Three or four sides on a battle map** (V034-PLAN.md 5.1, the first step): a battle skirmish's `sides=3` or
  `sides=4` deals the computer's attacking forces out in turn among two or three computer sides. Each side comes in
  by its own way onto the map (another of the sector's entry points, from the original's own table), is drawn in its
  own colour (`[Colours] "Hue third side"`, 120 degrees, and `"Hue fourth side"`, 240, turned on top of the
  faction's), and is every other side's enemy: they fight the player and each other. A line without `sides=` (or
  with 2) plays exactly as before; every record and seed still agrees.

## WoWEngine-update-551 (round 551, v0.3.4 update 551)

- **Watch in 3D** (V034-PLAN.md 4.4, Phase 4 done): `[Modern] "Watch in 3D"` (0 never, the default; 1 the demo
  battles; 2 the replays; 3 both) opens those battles in Walk about's 3D view from above, the battle running and the
  camera following the fighting (C), slowly turning. Escape or F8 goes back to the battle's own view.
- **The replay clock**: a replay (`--replay`) has the war map's whole calendar at the top right of the battle (the
  Human clock with its date, pendulum and speed slider, or the Martian globe, days and goo), and the slider and the
  digits 1-9 and 0 (10) set its speed as on the war map: 1 to 10 battle ticks an update. A press of the left or the
  right button anywhere else goes back to the battle's own speed, as a click stops the war map's clock. Fast or not,
  the replay is the record's (its checksums agree). `[Modern] "Replay clock"` (on).
- **The HUD hidden**: F9 hides or shows the battle's HUD (the group icons, the minimap, the replay clock) in any
  battle and either view, and nothing hidden takes the mouse; the menu, pages and end box still come up.
  `[Modern] "Hide the HUD"`: 0 never (the default), 1 hidden from the start in the replays and demo battles, 2 in
  every battle.

## WoWEngine-update-550 (round 550, v0.3.4 update 550)

- **The right button in the 3D view** (V034-PLAN.md 4.3, with Walk about on and the battle running): holding the
  right button opens the battle's menu where the mouse is, and its orders work as in the battle. Build opens the
  Build List; the building is a footprint on the 3D ground, green where it fits and red where not, that follows the
  mouse, and a click places it.
- **Building from a ridden unit**: riding a construction machine, the right button opens its menu; the building's
  footprint sits where the sight is, so you aim it by turning, and a click places it.
- **The doubled Command Post fixed**: the mirrored backs added in round 548 put a second roof on the Command Post
  and closed its sandbag corners into squares. The mirroring is taken out (with [Modern] "Walk about backs"):
  buildings in the 3D view are their own pictures' faces, open behind.

## WoWEngine-update-549 (round 549, v0.3.4 update 549)

- **Ride a unit** (V034-PLAN.md 4.6, with Walk about on): in the 3D view, R puts you in a unit (the first one
  selected, else your own unit in the middle of the view) and the battle runs on round you. Up or W drives on the way
  you face, Down or S stops, Left and Right turn, Space fires at what's in the middle of the view, + and - look up
  and down; R gets out, Escape gets out and goes back to the battle.
- **The Martian HUD**: riding a tripod or another Martian machine, the view is framed by the green Martian HUD the PC
  game's files hold but never drew (HUD-UL ... HUD-BR.SPR), with the unit's health under it. Its corners come in
  pieces each differ, so H lays the frame out nine ways: as named, one corner piece mirrored into all four corners
  (4 ways), and those turned a quarter (4 more) ([Modern] "Martian HUD layout"); its two middle pieces also close
  into a ring round the middle as the sight, at their size or doubled (G; [Modern] "Martian HUD sight").
- **First or third person**: V while riding (or [Modern] "Ride view" = 1) puts the camera behind and above the
  unit, Page Up / Down nearer and farther. Flying machines ride at their height in the air and fire their heat ray
  at the sight.
- **The panels in the 3D view** (4.3): with the battle running in the 3D view, the group icons and the minimap are
  drawn over it; the group icons work as in the battle, and a click on the minimap takes the 3D camera there.

## WoWEngine-update-548 (round 548, v0.3.4 update 548)

- **The battle runs in the 3D view** (V034-PLAN.md 4.3, with Walk about on): P in Walk about lets the battle go on
  round you, the machines and tripods moving and fighting as their 3D models, the bursts, shells and smoke flying in
  the air (the see-through ones blended as the battle blends them). With it running, a click selects a unit or a box
  of them and a click on the ground orders them there, as in the battle's own view; the selected units are marked
  with their corners and health bars.
- **Watching** (4.4): C turns the view from above into a camera that follows the fighting by itself, slowly turning
  round it (from walking, C goes up first). Home or V take the camera back.
- **Buildings closed at the back** (4.5): the side each building's picture never showed is its front mirrored, so
  turned round it's whole. [Modern] "Walk about backs": 1 (the default) mirrored, 2 also walls dropped from open
  edges (for plain boxes), 0 open as in round 547.
- **What's missing** (4.2): L tints what the 3D view still draws as a picture (red), the made-up backs (blue, purple)
  and a texture pack's models (green), and lists the pictures by name in WoWEngine.log: a checklist for the models
  still to make (the trees, chimneys and a few unit types in a battle).

## WoWEngine-update-547 (round 547, v0.3.4 update 547)

- **Walk about's buildings and scenery as 3D models** (V034-PLAN.md Phase 4, with Walk about on): the buildings,
  houses, churches, factories and the Martian buildings are drawn as their own IOB models in the 3D view, each one
  rebuilt from the game's own file and wrapped in its own picture, so seen from the game's angle it looks just as the
  game draws it and turned round it's a solid building. Their backs, which the game never drew, are left open (the
  owner: better than flat pictures). 268 of the game's 349 building models fit; trees, the red weed and a few
  others stay upright pictures.
- **Seamless views**: F8 glides from the battle's own view into the view from above (it starts exactly as the game
  looks), V glides down onto the ground and back up, Home glides back to the game's angle, and F8 or Escape glides
  back to the battle's view, which comes back centred on what you were looking at.
- **Building models from a texture pack**: `wowdump --obj` now also writes every building that fits as an OBJ
  (its picture the texture), and an OBJ or glTF of a building's name beside its picture in a texture pack replaces
  it in Walk about (MODELS.md "Buildings"). The export makes its folder if it's missing.
- [Modern] "Walk about drawing" is 3 by default now (buildings as models too); 2 keeps round 546's (units only).

## WoWEngine-update-546 (round 546, v0.3.4 update 546)

- **Walk about's machines and tripods as their own 3D models** (V034-PLAN.md Phase 4, with Walk about on): every
  vehicle, gun, tripod and the HQ's model parts are drawn as the game's own 3D models in the 3D view, posed as they
  stand, lit by the battle's sun and coloured through the battle's own colour tables (each side's tint too), solid
  from every side as you walk round them or turn the view from above. The textures are smoothed and the light blended
  between the game's shades, so nothing is jagged.
- [Modern] "Walk about drawing" is 2 by default now (the models); 1 keeps round 545's upright pictures, 0 the old
  cut-outs.
- Still to come: the buildings, trees and other scenery as models (the buildings' IOB models made clean).

## WoWEngine-update-545 (round 545, v0.3.4 update 545)

- **Walk about drawn in true 3D, clean and smooth** (V034-PLAN.md Phase 4, with Walk about on): the ground is smooth
  triangles from the battle map's own heights, painted with its own colours, and every building, tree, tripod and
  machine stands as a clean upright picture of itself that turns to face you, all drawn at twice the size and
  averaged down so no edge is jagged. On foot and from above (Shift+F8) alike.
- A new setting, [Modern] "Walk about drawing": 1 (the default) the 3D drawing, 0 the old column cut-outs of rounds
  326-544.
- Still to come: the vehicles and tripods as their own 3D models, then the buildings as their models made clean.

## WoWEngine-update-544 (round 544, v0.3.4 update 544)

- **The battle from above, turned to any side** (V034-PLAN.md Phase 4, with Walk about on): Shift+F8 on the battle
  map, or V while walking, pauses the battle and looks down on it from the game's own angle, round the middle of the
  view. Arrows or W A S D pan, Ctrl+Left / Right or Q / E turn round, Ctrl+Up / Down tilt, + / - or the wheel come
  closer, Home goes back to the game's own way, V walks, F8 or Escape returns to the battle.
- **Walk about looks better**: buildings, trees and machines stand where they meet the ground, so a base and its trees
  no longer float or stand far off, and nothing further back paints over what stands in front.
- Turned to a side, the buildings and trees are still the game's flat pictures standing up, thin from the side; the
  buildings as true 3D models come next.

## WoWEngine-update-543 (round 543, v0.3.4 update 543)

- **Phase 3 done** (V034-PLAN.md): how the war map looks. Made earths painted from their own hills and seas, rivers,
  the Human map's grid, the Martian map's weather (moving too), every colour a setting and paintable, real earths from
  height files anywhere at the original's scale with their lakes and borders, and made battle maps that look like the
  game's own (the original's painting, towns, villages, lamps and bridges, moved or added by the seed). Each an
  option, off by default.
- The phase's checks: every test, record, seed and configuration case as before; the war maps seen in all five
  languages at 640 x 480, a made earth beside the original's, Humans and Martians, and the Earth editor.
- Found by the screenshots: the Earth editor's Battle maps row ran off both edges at 640 x 480 in French, German,
  Italian and Spanish; its label and the made choices' "(experimental)" are shorter there now ("Batailles",
  "Battaglie", "Batallas"; "essai", "Test", "prova", "prueba"). French "Islands" read "les" (the game's font has no
  capital I with a circumflex): "Iles" now.
- For testers' scripts: `sleep:n` waits n milliseconds of real time (docs/PLAYTEST.md), for an earth being made.

## WoWEngine-update-542 (round 542, v0.3.4 update 542)

- **Real earths' lakes and borders** (V034-PLAN.md 3.5): beside `Multiverse\Real\<name>.asc` (the heights), two more
  files of the same kind can be given, each optional:
  - `<name>.water.asc`: 1 where there's water (lakes, rivers, lochs), 0 elsewhere. That water stays water on the
    war map whatever its height; a lake of 20 pixels and more is kept as a lake (as a painted one is), not filled in
    as made earths' small hollows are.
  - `<name>.regions.asc`: a whole number for each region (county, country, province; 0 for none). The sectors follow
    them: each region a sector, land no region covers given to the nearest region across the land, and where there
    are more regions than the sectors asked for, the smallest joined to the neighbour it shares the most border with
    until the count fits (an island to the nearest). Each sector's point at the land nearest its middle.
- Without them, a real earth is made as before. Nothing is fetched: the files are the player's or a mod's.
- 180 tests.

## WoWEngine-update-541 (round 541, v0.3.4 update 541)

- **New villages from the seed: `lands=4`** (V034-PLAN.md 3.4, experimental, off by default): as lands=3 (the towns
  moved), and the seed adds villages and farms of the original's own kinds in open country: copies of the sector's
  own villages, whole (houses, lamps, fences, painted lanes and yards, the ground they stand on), half as many again
  as the towns that could move, each where there's room (dry, clear of the other towns, bridges, the bases' sites
  and the entry points, and off the high crags). Across the 30 sectors on one seed: 110 new villages, 2,317 buildings
  and 296 lamps where the original has 1,787 and 242.
- **No black holes on made maps**: where two kept grounds met in a cliff too steep for the game to draw (a copied
  village on a crag; the original's high ground beside a lake the made map holds at the sea's level), a square of
  the ground was left undrawn. Every made cell is now kept drawable (its highest corner lowered as needed), and the
  kept high ground eases down to the water as the banks do. None on any of the 30 sectors, lands=1 to 4; fewer
  cells cut off than before (sector 3's edge strips gone).
- The Earth editor's Battle maps row and the seed keys' help list the new choice.
- Checked with the computer on both sides, six seeds on lands=4: every decided battle won by the same side as on
  the original's land.
- 179 tests.

## WoWEngine-update-540 (round 540, v0.3.4 update 540)

- **The crags stand on ridges again** (made battle maps, lands=1, 2 and 3): the owner saw the pale crags in sector
  4's top left lying on low ground. The made maps lay the original's painting over new hills, so the rock the
  original painted on its ridges ended up on whatever the seed made there. Now the original's highest ground (its top
  eighth) keeps its own height, blending into the made hills around it, so the painted rock and crags stand on a
  ridge as in the original; the rest of the land is the seed's as before.
- The arena's six seeds on lands=2: every decided battle won by the same side as on the original's land, and seed 5
  (one idle vehicle left since round 537) now decided as on the original's.
- Biomes noted for later (TASKLIST M1): grass, marsh, desert and now ice and snow, for a whole sector or parts of
  one.
- 178 tests.

## WoWEngine-update-539 (round 539, v0.3.4 update 539)

- **Towns moved by the seed: `lands=3`** (V034-PLAN.md 3.4, experimental, off by default): made battle maps as
  lands=2, but each of the original's towns, villages and farms is lifted whole, its houses, street lamps, fences, its
  painted streets and yards and the ground it was built on, and set down somewhere else on the map, picked by the
  seed; the open fields and trees that were there take the town's old place. So the same sector is laid out
  differently on every seed while every town looks as the original's designers drew it. A town is never put in the
  water, on a bridge, onto another town, or near either side's base sites or where units enter the map; London, a
  town with a river or bridge in it, and a town with no room left stay where they are. The edges of each moved piece
  are blended into the ground round it.
- Across the 30 sectors on one seed: 291 towns and farms moved; every building (1,787), lamp (242) and bridge (41)
  kept.
- Checked with the computer on both sides, six seeds: every decided battle won by the same side as on the original's
  land.
- The Earth editor's Battle maps row and the seed keys' help list the new choice. The pack for the original game
  (`wowdump --package`) still makes lands=1's maps.
- 178 tests.

## WoWEngine-update-538 (round 538, v0.3.4 update 538)

- **A catalogue of the original's battle maps** (docs/CATALOGUE.md, made by `wowdump --catalogue <game folder>`):
  every sector's buildings, street lamps, tree circles, lone trees and bridges, its style (city, town, villages and
  farms, woodland, open country) and how far apart its things stand; every scenery type with its own name from
  OBJ.ojd (OTYPE_StreetLamp, OTYPE_WaterMill, London's houses OTYPE_LH1-23 in five turned variants). It is what the
  made towns (roads, houses and lamps from the seed, next in 3.4) will follow: London's 959 houses in sector 30; the
  towns in sectors 4, 6, 8, 11 and 15; street lamps 4-7 cells apart.
- **The seed keys' help**: `sectors` takes 2-50 (it has since round 492); the help said 2-30.
- **Ideas noted as future toggles** (TASKLIST G2-G5, STATESPACE.md): a group's members fighting on their own (a
  Modern option: five Constrictors stunning five trucks, not one); the right-click special orders a file a mod ships
  (Black Dust for any unit); the original's fixed limits as settings; a larger British Isles from the original's shape
  with more sectors fitted to its own, and battle maps larger than the borrowed map.
- Underneath: OBJ.ojd's whole object name kept for each type (ObjOjd objectName). 177 tests.

## WoWEngine-update-537 (round 537, v0.3.4 update 537)

- **Made battle maps' slopes measured as the original's** (V034-PLAN.md 3.4, experimental, lands=1 and 2): how steep
  a cell is now follows its rise in the world, the way the original's maps record it, instead of the raw height
  numbers. The original maps differ up to seven times in how tall a height step stands, so on a low map (sector 26)
  the original's own gentle hills read as cliffs: round a town kept on its own ground, rings of "cliff" walled in
  small pockets of land no vehicle could reach. They're gone: lands=2 now leaves no more land out of reach than the
  original does (its islands across water), and the made hills keep within what vehicles climb on every map.
- **Every building kept**: a watermill or jetty the original stands in its river stays there (the original's water is
  the made map's own), so all 1,787 houses, mills, walls and fences across the 30 sectors are kept, with every lamp,
  bridge and sound marker; tree circles moved 6 of 15,312 (126 before).
- **No dark squares by the rivers**: a narrow bank in a river's bend, all four corners at the water's edge, was taken
  for water (drawn as a dark block, closed to vehicles); it stays land as the original has it.
- The battle map editor's terrain brush measures slopes at the map's own scale too.
- The standoff seed (BAK6-TB3X-VXT3-Y, sector 17, open since round 439) is decided on made land as on the original's,
  by the same side.
- Checked with the computer on both sides, six seeds, the original's land against lands=1 and lands=2: every decided
  battle won by the same side as on the original's land; one the original's land leaves undecided decided by the
  side ahead; one (seed 5, lands=2) left with a single unhurt vehicle of the losing side against 139.
- 176 tests.

## WoWEngine-update-536 (round 536, v0.3.4 update 536)

- **Made battle maps laid out like the original's** (V034-PLAN.md 3.4, experimental, lands=2; the owner: "make
  everything spawn semi-similar to the original game and how it was laid out even across the generated maps, ie
  street lamps and all the map types"):
  - Towns, streets, houses, lamps, fences, walls and bridges stand where the original put them, on the ground they
    were built on: round each one the made hills give way to the original's own ground (fully within 3 cells, blended
    out to 12), so a town keeps its flat streets and the hills rise round it. Before, a quarter of the houses, nearly
    a third of the street lamps and most of the hidden sound markers (birdsong, water, the town's noises) were left
    out.
  - The made hills are as many and as high as the original's (its lowlands and peaks, elsewhere), and no steeper than
    vehicles can climb: before, made land stood as a plateau nearly twice the original's height, and over 1,500 tree
    circles had to be moved off its slopes.
  - Hidden markers (sounds and weeds) are always kept; a bridge is kept while both its ends are on dry land.
  - Across all 30 sectors: every house but 2 (the same 2 the original's own land can't keep by this rule), every lamp,
    bridge and sound marker kept; 126 of 15,312 tree circles moved a few cells, none left out.
- Checked with the computer on both sides, six seeds, the original's land against lands=2: four the same winner; two
  left undecided by one last vehicle of the side that lost on the original's land (one sent off the map's edge by the
  game's own "scatter when hit" rule, one parked unhurt where the other side never went).
- wowdump --scenery-survey <game> <seed>: every sector's scenery kept, moved and left out by kind, and its heights
  against the original's.
- 175 tests.

## WoWEngine-update-535 (round 535, v0.3.4 update 535)

- **Made battle maps look like the game's own** (V034-PLAN.md 3.4, experimental, lands=1 and 2): the patchy squares
  and stepped cliffs are gone.
  - The ground is the original map's own painting draped over the new hills: each spot shows what the original drew
    at the same place on the ground, so its fields, roads, towns and river banks lie where they were, shaded by the
    new hills. Before, it was the original's painting shifted to a place the seed picked, with tiled squares wherever
    the water didn't match.
  - The banks of the original's rivers, lakes and sea slope down to the water, a few cells wide, instead of dropping
    straight from the made land's height (the stepped cliffs).
  - The made land has no water of its own any more: the original's rivers, lakes and sea are kept as they are
    (since round 439), and the made lakes and extra coastal sea covered the original's towns and the bases' sites,
    drawn flat.
- A Multiverse game with made battle maps saved earlier fights on the new land in its next battle.
- Checked with the computer on both sides, six seeds, the original's land against lands=2: the same side won each
  (two of them later, by tick 9,440).
- The pack for the original game (made maps as a mod) makes them the same way.
- 174 tests.

## WoWEngine-update-534 (round 534, v0.3.4 update 534)

- **Scenery on made battle maps** (V034-PLAN.md 3.4, experimental, off by default): `lands=2` in a seed line (or the
  earth editor's Battle maps row, "made, with scenery") makes each sector's battle map from the seed as `lands=1`
  does, and keeps the original map's own trees, houses, lamps, fences and walls on it wherever the new ground lets
  them stand: a tree whose spot is now water or a cliff moves to the nearest dry, gentle ground (within 4 cells) or
  is left out; a house, lamp, fence or wall stays only where its ground is gentle and there's no water within 2 cells
  (never moved, so towns stay together and nothing narrows a causeway); a bridge only where it still spans water.
- Checked with the computer on both sides, six seeds, lands=1 against lands=2: the same side won each time, and the
  battles left undecided stayed so.
- The log says how many were kept, moved and left out.
- The pack for the original game (made battle maps written as a mod) keeps its scenery by the same rule; before, it
  kept everything not standing in water.
- 174 tests.

## WoWEngine-update-533 (round 533, v0.3.4 update 533)

- **The Martian map's weather moves** (V034-PLAN.md 3.2c, the second half): `[Modern] "Martian map weather moving"`
  (0 off, 1 on) has thin cloud drifting over a made earth's sea on the Martians' map as it's shown, with fainter
  wisps over the land: two layers moving their own ways, made from the seed. It goes with `"Martian map weather"`
  (whose strength it takes) and Layered war map 2; the painted weather stays under it.
- Drawn as the map is shown, nothing kept in the game or its saves; the same on every machine.
- 173 tests.

## WoWEngine-update-532 (round 532, v0.3.4 update 532)

- **Real earths anywhere** (V034-PLAN.md 3.5): `realat=<longitude>:<latitude>` puts that place at the middle of a
  real earth's map (east and north positive, so `realat=-18.8:64.9` is Iceland), and `realscale=<percent>` sets its
  scale against the original war map's (100: 274 pixels a degree of latitude, as the original's British Isles).
  Without `realat` the British Isles lie where the original has them, as in round 530.
- The Human map's grid (round 529) follows the earth: on a real earth its lines are that region's true meridians and
  parallels.
- Past the edge of a heights file the sea at its edge carries on, so there's no seam where the file ends.
- 173 tests.

## WoWEngine-update-531 (round 531, v0.3.4 update 531)

- **The Martian map's weather on made earths** (V034-PLAN.md 3.2c): `[Modern] "Martian map weather"` (0; 100 as the
  original's, up to 200) paints the Martians' map of a made earth (Layered war map 2) with swirling cloud over its
  sea, thinner wisps over its land and an orange haze along the map's edges, as the original's Martian map has them
  painted in. Made from the seed, so the same earth has the same weather. Still, for now; animated is to come.
- `wowdump --earth-picture` takes `WOWENGINE_WEATHER=<percent>`.
- 173 tests.

## WoWEngine-update-530 (round 530, v0.3.4 update 530)

- **Real earths** (V034-PLAN.md 3.5, the first step): `real=<name>` in a Multiverse seed line makes the earth from a
  file of real heights, `Multiverse\Real\<name>.asc` (an ESRI ASCII grid of metres by longitude and latitude, the
  plain text grid GDAL, QGIS and the public elevation sets export; the player's or a mod's, nothing is fetched). It is
  laid through the original Human map's own projection (round 529), so the British Isles come out where, and as
  large as, they are on the original's war map: its land is where the heights are above the sea, its hills and the
  sea's depths drawn from the real ones, and the seed lays the sectors over it as on any made earth.
- `wowdump --earth-picture` reads real earths from the folder `WOWENGINE_REAL` names.
- 172 tests.

## WoWEngine-update-529 (round 529, v0.3.4 update 529)

- **The Human map's grid, measured** (V034-PLAN.md 3.2b): the faint lines on the original Human war map are lines of
  latitude and longitude a degree apart, and fitting them gives the picture's own projection: 274 pixels a degree of
  latitude, the meridians closing in to the north as on a real map, a slight fall to the east, every real coast in
  its place (written down in WARMAP.md). This is the scale a real-world earth will be made at (3.5).
- **The same grid on made earths**: `[Modern] "Human map grid"` (0; 1 a line every degree, as the original) draws it
  over a made earth's sea on the Humans' map painted from its hills (Layered war map 2), at the original's scale and
  angle, each line with a slight tilt and shift of its own like the original's (`"Human map grid folds"`, 100);
  `"Human map paper rows"` (0) lightens every other row of the sea as the original's picture does.
- `wowdump --earth-picture` takes `WOWENGINE_GRID`, `WOWENGINE_FOLDS` and `WOWENGINE_PAPER`.
- 171 tests.

## WoWEngine-update-528 (round 528, v0.3.4 update 528)

- **Text colours** (V034-PLAN.md 3.3c, TASKLIST AX2): a new page off the Colours page with every text colour the game
  reads from `[Colours]` as a slider: the menus' (headings, buttons, other text, the glow's two ends), the messages'
  (the war map's, the info pages', the message boxes' text and buttons), the briefing's and the research screen's.
  "Showing" steps through the four groups. Each row is drawn in the colour it's set to as you move it; the menus
  take the new colours at once, other screens the next time they open. "The original's text colours" puts them back.
- **Made earths' look**: a page off the Colours page with the four relief settings from round 526 (light and shade,
  height colours, dither, shallows) as sliders, and "As made" to put them back.
- Nothing changes until a slider is moved.

## WoWEngine-update-527 (round 527, v0.3.4 update 527)

- **Painting colours onto a made earth** (V034-PLAN.md 3.3b): in the war map editor on a made earth painted from its
  hills (Layered war map = 2), **T** paints a soft circle of colour at the mouse (forest, meadow, sand, rock, snow,
  marsh, red weed, shallows, deep) and **Shift+T** picks the next colour. The hills' light and shade stay over it, the
  sector colours still work, and undo takes it back. Where the brush is strong the painting may use any of the
  palette's colours, so snow and sand show even on a side whose map has none.
- **Kept in the seed line**: `tint=x:y:radius:RRGGBB,...` beside paint=, so the same earth comes back painted.
- The key is in Settings, Keys ("War map editor paint colour").
- 170 tests.

## WoWEngine-update-526 (round 526, v0.3.4 update 526)

- **A made earth's relief look, adjustable** (V034-PLAN.md 3.3a): `[Modern] "Relief light"` (how strongly the hills
  are lit and shaded), `"Relief height colours"` (how far high ground turns to the hills' colour), `"Relief dither"`
  (the fine pattern blending one colour into the next) and `"Relief shallows"` (how far out the sea stays light). All
  as before at their defaults.
- **Each side's colours as a file**: `Multiverse\Colours\Humans.txt` and `Martians.txt`, a player's or a mod's, set
  which of the side's palette colours the painting may use (`land`, `sea`) and its four key colours (`plains`, `hills`,
  `shallow`, `deep`, as #RRGGBB); anything left out keeps the side's own. The nearest of the side's colours is taken
  for each pixel, so the sector tints keep working; for a colour the side's map never uses, add its index to the line.
  `wowdump --earth-picture` with `WOWENGINE_COLOURS_OUT=<file>` writes the side's measured colours to start from, and
  `WOWENGINE_COLOURS=<file>` paints with one.
- 169 tests.

## WoWEngine-update-525 (round 525, v0.3.4 update 525)

- **Rivers on made earths** (V034-PLAN.md 3.1b): with a made earth painted from its relief (Layered war map = 2),
  `[Modern] "Rivers on made earths"` draws its rivers, worked out from its hills: every hollow is filled so each river
  runs downhill to the sea, wandering across the flats; a pixel becomes river where more than that many pixels of
  land drain through it (3000 is a good start, less for more rivers), wider downstream. On the Humans' map they're
  their sea's blue, on the Martians' dark channels. 0 (none) by default. Painting a game's earth with rivers takes a
  few seconds more when the game opens.
- The editors' views (the drawing's war map look, the earth editor's preview) paint with the same look and rivers.
- `wowdump --earth-picture` takes `WOWENGINE_RIVERS=<pixels>`.
- Underneath: `warmap::Drainage` (core), a test of a walled valley with a hollow draining out of its mouth. 168 tests.

## WoWEngine-update-524 (round 524, v0.3.4 update 524)

- **Made earths' war maps painted from their own hills** (V034-PLAN.md 3.1a): `[Modern] "Layered war map, Humans"`
  and `"... Martians"` take a new value, **2**: the picture painted in one piece from the earth's relief. The land runs
  from the side's plains colour to its hill country by height and is lit from the north west by its hills, the sea
  runs from light shallows by the coast to dark deeps; no blocks of the British Isles, no seams, no bands. It keeps to
  the colours the side's own map uses, so every sector tint, highlight and frontier works on it as on the original.
  0 (blocks) and 1 (layers) as before; the Humans' default stays 0, the Martians' 1.
- `wowdump --earth-picture <Dat.wow> <Multiverse line> <H|M> <out.bmp>` paints one and lists the side's colours
  (`WOWENGINE_ORIGINAL_BMP=<file>` writes the original's map in the same colours beside it).
- Phase 3's plan amended: the old 3.2a (measuring the original's colours) was already done by the painter, so dropped;
  the goal set down (realistic, working, and on to the real world at the original's scale, a new 3.5); the Martian
  map's weather found to be painted into its picture.
- Underneath: warmap/EarthPaint (MeasureColours, PaintRelief), no SDL. 167 tests now.

## WoWEngine-update-523 (round 523, v0.3.4 update 523)

- **Phase 3 laid out** (V034-PLAN.md): how a made earth's war map looks, in nine steps: the original's two maps'
  colours measured first, then a made earth's picture painted from its own relief (no seams of borrowed British Isles
  pieces) and everything made from it (the mini-map, the sector lights, the drawing's and the earth editor's views),
  each side's colours a setting, the land's and water's colours painted by brush and kept in the seed, the rest of the
  UI's colours, the Human map's folds and angle, the Martian map's weather, and last made battle maps with scenery,
  roads, towns and smoothed cliffs. Each an option, off by default; nothing changes in play this update.

## WoWEngine-update-522 (round 522, v0.3.4 update 522)

- **The state browser in the game** (V034-PLAN.md 2.11, now done): with `[Editor] "State browser"=1` the war map
  editor's sector menu (E on a sector) has **Game state**. It lists the game's values by section (the economy, the
  game's date, the view, the pods, the research, the messages, the routes, and this sector's holder and objects),
  each section's count beside it; a value's tool tip says where the save keeps it and what moves it in play.
- **The economy, live**: the sector's six resource kinds as the war map works them out now (demand / spread demand,
  supply / spread supply, the ratio) and its efficiency; they aren't in the save, so they're read from the running
  war map and shown only.
- A value that can be set opens its own page: its value, where it's kept, and steps of -100, -10, -1, +1, +10 and
  +100, each made through the save editor (undoable with the editor's undo, the game opened again with it). Text
  values are shown there and left to the save editor's own pages. 0 (off) as before.

## WoWEngine-update-521 (round 521, v0.3.4 update 521)

- **The research in the state browser** (V034-PLAN.md 2.11): `--state <save> research` lists both sides' research,
  read by the block's own counts as the game reads it: the item being researched, what's selected, and every item of
  every page of every plan with its state (0 locked, 1 available, 2 done, 3 obsolete), whether it's been looked at and
  its hours left. The Human start file's are 494 values.
- An item's state and hours, and the current item, can be set (`--set research.HRSH.plan.0.page.1.item.0.state=2`),
  written in place so the block keeps its shape. A block that can't be read to its end says how much is left
  (`research.unread`); every save to hand reads to its last byte.
- 166 tests now.

## WoWEngine-update-520 (round 520, v0.3.4 update 520)

- **The state browser, begun** (V034-PLAN.md 2.11): `WoWEngine --state <save> [filter]` lists every value a save
  holds, one line each: its path (`sector.3.AUNI.0.unit.0.health`), its value, whether it can be set, where the save
  keeps it (the block and the field, with the original's address) and what moves it in play. The game's name and
  date, the war map's view, the pods, every message, every route, every sector's owner, and every object: its type,
  id, place, sector, a construction's work and a resource's values, and each of its battle units' health and place.
  The Human start file has 946.
- `--state <save> --set path=value [--set ...] --out <file>` sets values through the save's own setters and writes the
  result to a new file (never over the save); a value the game keeps for itself (an id, the hours) is refused, with
  what moves it.
- Next for 2.11: the research and each sector's economy (worked out by the war map as it runs) in the same list, and
  the list as a screen in the game.
- 165 tests now.

## WoWEngine-update-519 (round 519, v0.3.4 update 519)

- **The Load lists sorted** (V034-PLAN.md 2.15, its second part, and with it 2.15 done): [Modern] "Sort saves", 0 by
  slot as the game lists them (the default), 1 the newest game date first, 2 by campaign (the regular campaign, the
  civil war, each custom campaign by its file, each made earth) and the newest first in each. A save that can't be
  read keeps to the end. The regular, custom and Multiverse Load menus all follow it.
- The launchers sort by the same through `WoWEngine --scan-saves <folder>` (round 518), which groups every save by
  game, campaign and earth, newest last within each.

## WoWEngine-update-518 (round 518, v0.3.4 update 518)

- **Saves scanned, fixed and sorted** (V034-PLAN.md 2.15, its first part): `WoWEngine --scan-saves <folder>` says of
  every save in a folder which game loads it (WoW.exe and WoW Engine, or WoW Engine only), its campaign (a side's
  campaign, a civil war, a custom campaign by the name beside it, a Multiverse game, a network match, a start file),
  its side and its earth (the original's, the original's with the homes moved, or a made one and its sectors), then
  lists them grouped by those and sorted by date.
- It says what's wrong that can be put right (two objects sharing an id, a sector held by a side the game doesn't
  know) and what can't (an object filed under the wrong sector, a group bigger than the original makes), and whether
  the save is in an older form. `--scan-saves <folder> --fix` puts right what it can and writes each in the current
  form, the old one always kept beside it (`<save>.old`, then `.old2`); the game's own start files are never
  rewritten.
- 164 tests now.

## WoWEngine-update-517 (round 517, v0.3.4 update 517)

- **Each block of a save with its own version** (V034-PLAN.md 2.16, SAVES.md "Each block's own width"): a save's
  blocks (the sectors, a sector's lists, a group's battle units, the messages, the routes, a route's units, the pods)
  each have a version, the width their largest count needs: v1 up to 256 (a byte, the owner's "unit groups can only be
  256 large"), v2 two bytes, v3 three, v4 past that. `WoWEngine --check-save` prints a line of them, and which are past
  what WoW.exe plays (a group of 12 is v1 but past the original's 5; 45 sectors v1 but past its 30).
- Worked out from the save itself, nothing new written: the original's layout keeps its counts in u32s, so every
  block still reads as it is, and the shape alone says what it needs. The one block the engine writes on its own,
  "SCTN" (round 492, sectors past 30), already carries its version.
- 163 tests now.

## WoWEngine-update-516 (round 516, v0.3.4 update 516)

- **The original's limits measured** (V034-PLAN.md 2.19): ENGINE_LIMITS.md "The .ojd files and the executable's
  counts" is now a full table: the files' tables (1009 unit types, 696 AI types, 1333 text lines, 450 sounds, 500
  samples), the war map's (30 sectors, 15 units and 5 boats a sector, a queue of 32, 8 pods, 10 messages) and the
  battle's (32768 object ids, a 3D view of 4096 objects and 40,960 draw nodes, the AI's 16 threats and 32 tasks, 1024
  spare route nodes and mini-map dots), each with where in WoW.exe it was found and whether the game checks it.
- They're kept in one place, `src/core/OriginalLimits.h`; the editors' original level (TEXT, AI, OBJ and SFX editors,
  the Build Lists) reads its bounds from there, so the baseline is the measured one.
- `wowdump --limits <game folder>`: how full each of the four tables a mod fills is, and whether anything is past
  the original's. The English game's: unit types, text lines and sounds all full to their last id; AI types up to 630
  of 695. The formats check runs it.
- 162 tests now.

## WoWEngine-update-515 (round 515, v0.3.4 update 515)

- **The icon frames listed** (V034-PLAN.md 2.18, the last of the icon passes): `wowdump --icon-frames OBJ.ojd` says
  what each of the two Build List sprites' 300 frames is for: each side's own pictures and their grey copies, the
  other side's renders and greys, the Martian file's leftover Human renders (never drawn), the empty backings. A pack
  or mod can leave out the frames the game never draws; nothing in the original's files is removed or changed.
- Found on the way: frames 12, 24-26 and 95 (and their grey copies) are empty backings too, in the middle of the
  pictures, so each file has 41 empty frames, not 31.
- 161 tests now.

## WoWEngine-update-514 (round 514, v0.3.4 update 514)

- **Everything placeable from the Build Lists** (V034-PLAN.md 2.21, an option: [Editor] "Scenery in the Build
  Lists", off by default, with Build lists in the editor): in the battle map editor, a constructor's Build List ends
  with every piece of scenery the game has (349 types: houses, halls, lamps, trees, rocks, the pod, the original's
  unnamed objects), in the records' own order (category, then number), each in its made icon (round 512's
  --make-icons; without them, the empty frame and the type's number). Pick one and the placement tool takes it, its
  own model as the hologram, green where it can stand (anywhere on the ground but water and impassable land) and red
  where not; each click sets one down, as many as you like; the right button puts it away. They're kept with the
  sector as U's scenery is.
- U's "every type" list is the same list in the same order.

## WoWEngine-update-513 (round 513, v0.3.4 update 513)

- **Both sides in every Build List** (V034-PLAN.md 2.25, an option: [Modern] "Both sides' Build Lists", off by
  default): your factories and constructors also list what the other side's factories or constructors make, after
  your own. Each in its own side's picture, as the owner described: in the Martians' lists the Human types are drawn
  grey, the Martian ones green; the Humans' lists show the Martians' own renders.
  - 1: the other side's types are there to be seen, greyed, never ordered.
  - 2: they can be ordered too, with the limits per sector as any type, but without the research or the
    prerequisite building their own side would need (none of those stands in your sector).
- Only your own builders, never the computer's, and never in a network match (both players would need it).

## WoWEngine-update-512 (round 512, v0.3.4 update 512)

- **Icons made for everything without one** (V034-PLAN.md 2.20): the game's Build List pictures cover the units and
  buildings each side makes; the rest (houses, halls, lamps, trees, rocks, the pod, the original's unnamed objects)
  have none. Run WoW Engine with `--make-icons` and it draws each of them as the battle draws it, lays the picture on
  the side's own empty icon frame (green for the Martians, the Humans' stone) and writes them to Icons/Made, 349 for
  each side's Build List, with a sheet of them all, in a few seconds. `--make-icons <folder>` writes them elsewhere.
- With [Modern] "Made icons" on (off by default), a type without a picture of its own is drawn with its made icon in
  the Build Lists; the next icon passes (2.25, 2.21) put them in front of you, every type placeable from its icon.
- A mod can bring its own: a PNG of 48 x 48 at Icons/Made/hu-cnt48_type_NNNN.png (or ma-cnt48) in the mod's folder.
- 160 tests now.

## WoWEngine-update-511 (round 511, v0.3.4 update 511)

- **Move the homes on the original's earth** (V034-PLAN.md 2.17): a random campaign on the original's own map (its
  borders and pictures untouched) can put either side's home in any sector. More choices on the Skirmish menu has
  Humans' home and Martians' home rows (London and the Grampians at first, "(the original's)"); each click steps to
  the next sector, never the other side's home; `homes=H:M` in the seed line keeps them. The map preview shows them.
- The home's HQ is the capital's (London's 278, the Grampians' 830) wherever the home is, and the sector that was the
  home has the side's ordinary command post. Each piece of the moved home's base is fitted to its new ground: put
  where its plan had it if it fits, else the nearest place that does. The Martians' capital is very large (drawn for
  the Grampians alone): where no level open ground holds it, the nearest place clear of water and impassable ground;
  failing that, the sector's command post stands for it (the home is still the home: the war is won and lost by its
  battle). The Martians' pods land in the eight sectors nearest their home.
- A saved game keeps its moved homes (beside the save, as `.homes`) and opens on the player's home; the home's
  battles are set up with the right home on each side, which also fixes a made earth's other home.
- 159 tests now.

## WoWEngine-update-510 (round 510, v0.3.4 update 510)

- **Map preview on the skirmish menus** (V034-PLAN.md 2.12, an option: Modern Gameplay's [Modern] "Map preview", off
  by default): the Skirmish menu and its More choices show the earth you're about to play, beside the menu. A random
  campaign's every sector is in its side's colour at the start (the Humans green, the Martians red, no one grey), the
  homes dotted, and under it a bar of the shares, the two sides' health bar. It is worked out by the same code that
  makes the war map, so what the preview shows is what Start gives; change the balance, neutral sectors or the seed
  and it changes with them. A battle shows its sector and where the attack comes from. A made (Multiverse) earth
  appears once it's made. The colours are [Colours] "Map Humans", "Map Martians" and "Map no one".
- Underneath: the random campaign's start (each sector's lean and owner) is its own piece (warmap/SkirmishStart),
  tested against the game's own counts (158 tests now).

## WoWEngine-update-509 (round 509, v0.3.4 update 509)

- **Neutral sectors in random campaigns** (V034-PLAN.md 2.13): the original's campaign starts with sectors no one
  holds; a random campaign's now can too, by choice. The seed line's new `neutral=` (0-100) is the share of the
  sectors that aren't a home left to no one, the ones nearest the front first: 0 every sector held, 100 every one but
  the two homes. On the Skirmish menu, a war map's or Multiverse earth's More choices has **Neutral sectors**: *as the
  balance gives* (the default, exactly as before), *none*, 10%, 25%, 50%, 75%, *all but the homes*.
- Lines without `neutral=` make the same war maps they always did; the seed never draws it.
- Seed lines loaded into the earth editor keep your Neutral sectors choice, as they keep the balance.
- Underneath: a unit test for the new key (157 tests now); SeedKeys explains it in the five languages.

## WoWEngine-update-508 (round 508, v0.3.4 update 508)

- **Seed chains** (V034-PLAN.md 2.6, finished): a chain is a text file of seed lines, played one game after another.
  Yours are in `SaveGame\Chains` (a mod's or the game's in `Multiverse\Chains`); the Saved seeds list (Ctrl+L on the
  Skirmish menu) has *Seed chains* at its top, a chain a row with how many games it holds. Choosing one starts its
  first game; each skirmish's result then offers **Next in the chain (2/5)**, focused so Enter goes on, and after the
  last game the tally (*The chain is done: 3/5 won*). Again replays a game without leaving the chain; a game of your
  own (Start, A new seed) ends it. **Add to my chain** on any result keeps that game's line in `My chain.txt`, so a
  run of games you liked becomes a chain to replay or pass on. A chain can also be one line, its games split by ` | `.
- With chains, 2.6 is done: Ctrl+C / Ctrl+V (round 373), any kept seed in any seed box (round 507), chains.
- Underneath: core/SeedBook.h reads chains, with a unit test (156 tests now).

## WoWEngine-update-507 (round 507, v0.3.4 update 507)

- **Saved seeds in every seed box** (V034-PLAN.md 2.6, its first half): every seed the game has kept is gathered into
  one list (the skirmish history, the last skirmish's record, the line beside each Multiverse save, the seed files of
  the game and its mods), newest first, each once, with where it was found. **Ctrl+L** in any seed box (the Skirmish
  menu and its More choices, the earth editor and its Files, the campaign maker) opens it, and a *Saved seeds* row
  shows it wherever the menu has room (the earth editor's Files, the campaign maker, a war map skirmish's More choices,
  and the Skirmish menu itself with Longer menu pages). Picking one loads it: the Skirmish menu takes the whole line
  (its kind and every choice as it was played), the earth editor its earth (your side, hour, size and weapons kept;
  undoable as any edit), the campaign maker its code. The seed boxes' tool tip says so (Ctrl+C / Ctrl+V were already in).
- Underneath: core/SeedBook.h gathers and summarises the lines, with two unit tests (155 tests now).

## WoWEngine-update-506 (round 506, v0.3.4 update 506)

- **The editors filling the window** (V034-PLAN.md 2.8, its last part): `[Editor]` "Full window" (off by default).
  On, the menu-built editors (the earth editor, the save editor and its menus, the AI and OJD editors, Unit records,
  AI tables, Texts, the Editors list) are laid on the whole window instead of a 640 x 480 picture scaled up: their
  rows stay in the middle at the Menu scale, the earth editor's menu goes to the window's side with the earth taking
  all the room beside it, and the editors' lists show as many rows a page as the window holds (the AI editor's type
  list at 1920 x 1080 and Menu scale 150: 17 a page instead of 10). Clicks follow. Off, nothing changes. With this
  2.8 is done.
- Underneath: FrontEnd::MenuLayer gives a menu's layer its size (640 x the room, or the window in the menu's pixels
  for an editor), Screen::room tells a screen the part of the window it has; the AI and OJD editors' rows a page now
  come from PageRows ("AI editor", "OJD editor"), unchanged unless Full window is on.

## WoWEngine-update-505 (round 505, v0.3.4 update 505)

- **The HUD's pieces movable** (V034-PLAN.md 2.9, finished): a mod can carry a `layout.txt` moving the war map's
  panel, calendar, messages and status strip and the battle's minimap and group icons by any number of pixels; the
  player's own `[Layout]` section in WoWRevived.ini wins over it. Pieces are kept on the screen and clicks follow
  them. With HUD layout, Menu layout, the HUD and Menu scales and the editors' Mirror / Flip, 2.9 is done.
- Underneath: core/HudPieces.h reads both forms, with a unit test (153 tests now).

## WoWEngine-update-504 (round 504, v0.3.4 update 504)

- **Menu layout: the menus mirrored and flipped** (V034-PLAN.md 2.9): a new slider at the foot of Modern Options,
  `[Modern]` "Menu layout": original, mirrored, flipped, or both. Mirrored swaps the two columns; flipped puts the
  heading at the foot and the last row at the top, with Up and Down following. The plates and text are drawn as they
  are and the menu stays in its place. Every menu, the menu-built editors included; taken as each menu opens.

## WoWEngine-update-503 (round 503, v0.3.4 update 503)

- **Mirror and flip in the earth editor and Reshape by points** (V034-PLAN.md 2.9): the drawing's `[Editor]` "Mirror
  layout" and "Flip layout" now apply to both. The earth editor mirrored has its menu on the left and the earth on the
  right; flipped, the earth's line of text sits above it. Reshape by points flipped has its line of help at the top.
  The war map and battle map editors follow round 502's HUD layout, as they are the game's own maps.

## WoWEngine-update-502 (round 502, v0.3.4 update 502)

- **HUD layout: the maps' panels mirrored and flipped** (V034-PLAN.md 2.9): a new slider in Modern Options under
  HUD scale, `[Modern]` "HUD layout": original, mirrored, flipped, or mirrored and flipped. On the war map the panel
  (frame, view buttons, Research, minimap) and the calendar move to the other side and / or the other edge, the
  messages follow the calendar, the status strip and the editor's line take the free corner. In battle the minimap
  moves corner and the group icons are laid from the other side and / or the foot. Pictures and text are drawn as
  they are; only where they sit changes. Taken at once; off by default.

## WoWEngine-update-501 (round 501, v0.3.4 update 501)

- **The game's loose pictures in the Editors list** (V034-PLAN.md 2.4, finished): with [Editor] "Theme" = 1 the
  Editors list sits on the game's sepia title picture of the tripod (SEPIATIT, never shown by the original) with the
  Rage logo in its bottom left corner, for both sides. Theme 0 keeps the menus' own backdrop. The publisher's logo
  (gtlogo) turned out to be a whole-screen splash, not a corner logo, so it isn't used there.
- Underneath: a screen can borrow colour tables from another group (Resources::LoadExtraShade, Screen::LoadExtraShades,
  loaded right after the screen's own group); the sepia picture's table (F2F2, slot 13) and the logo's (F1F1, slot 12)
  belong to the title screens, which the menus' group leaves empty.

## WoWEngine-update-500 (round 500, v0.3.4 update 500)

- **The tool menu in Reshape by points too** (V034-PLAN.md 2.4): Shift + a right click (or the Menu key) opens the
  game's popup plates there: Cancel, Undo, Add, Cut and Merge (on the spot where it was opened), Larger, A new seed,
  The other side's look, Reset the hand edits and Back. One shared menu now serves both editors.

## WoWEngine-update-499 (round 499, v0.3.4 update 499)

- **A right-click tool menu in the war map drawing, in the game's own popup plates** (V034-PLAN.md 2.4): Shift + a
  right click (or the Menu key) opens the battle map's popup icons at the mouse: Cancel, Undo, Add sector, Remove,
  Whole map, View, Reshape by points, Editors, Make this earth and Back. The lit plate is named beside the menu, as
  the game's popup names its items. Martian games show the Martians' pod plates. A plain right click is unchanged.

## WoWEngine-update-498 (round 498, v0.3.4 update 498)

- **The side's look for Reshape by points and the earth editor's preview** (V034-PLAN.md 2.4): with [Editor] "Theme"
  = 1 (T in the drawing, and now T in Reshape by points too) both show the earth on the side's darkened backdrop in a
  brass (Humans) or red (Martians) frame. One setting for all three. The earth editor's red warning line stays red.
- **2.18 clarified** (the owner): every unit already has its icon in each side's colours; the duplicates are only the
  leftover renders of the other side's units in each pack, never seen in the game. 2.18 becomes the last icon step,
  a far-future tidy of unused frames, and the icon passes are ordered 2.20, 2.25, 2.21, then 2.18.

## WoWEngine-update-497 (round 497, v0.3.4 update 497)

- **Play's placement hologram** (V034-PLAN.md 2.10, an option): with [Modern] "Placement hologram" = 1, a building
  chosen from the battle map's Build List shows under the mouse as its own model, see-through, light green where it
  can go and red where it can't, inside the original's outline (still drawn). The editor's hologram's look, shared.
  Where none of its kind stands on the map, and for fences, walls and the military bridge, the outline alone, as the
  original's. Off by default. For headless checks, WOWENGINE_PLACE=<tick>,<type> starts a placement.

## WoWEngine-update-496 (round 496, v0.3.4 update 496)

- **The drawing in the side's own look** (V034-PLAN.md 2.4, an option): T in the war map drawing switches between plain
  greys (the default) and the side's own look: the side's menu backdrop behind the earth with the panels darkened over
  it, the buttons brass and wood for the Humans or red and green for the Martians, in the side's own font. Kept as
  [Editor] "Theme" (0 or 1). The help line names V and T.

## WoWEngine-update-495 (round 495, v0.3.4 update 495)

- **The war map's own look in the earth editors** (V034-PLAN.md 2.3, 2.8): the drawing's View (V) and the earth editor
  preview's V now go round three ways: flat colours, shaded by relief, and the war map as the game paints it (the side's
  own colours, the sea, the homes). It's painted the first time it's chosen; in the drawing, what you've changed since
  the earth was made shows in flat colours until Enter makes it again. The choice is kept ([Editor] "Earth view" and
  "Preview view", 0-2).
- **Ctrl+Tab cycles the editors**: from any editor, Ctrl+Tab goes to the next in Ctrl+F order (earth editor, drawing,
  war map, battle map, save editor, campaign maker, AI, text, object, sound) and Ctrl+Shift+Tab to the one before.

## WoWEngine-update-494 (round 494, v0.3.4 update 494)

- **The editors' hand checks** (V034-PLAN.md 2.7, the first of Phase 2): TESTING.md has a tick-box for every key, click
  and menu row of all ten editors (Ctrl+F1 to Ctrl+F10), what each should do in the editors' own words, which keys can
  be changed in [Keys], and what still needs the mouse.
- **E edits a sector** in the war map editor: with a sector selected, E opens its Edit sector (holding the right button
  still does). It's on Options, Keys' War map page ("Editor: edit the selected sector"). The line at the foot of the map
  now says so and fits at 640 x 480: "Editor: ordering the Humans. H: other side; E: edit a sector."
- **Walking about in the battle map editor**: W, Page Up, Page Down, End, P, F, G, Delete and Insert walk (or do
  nothing) while walking about, rather than editing the ground or the units under the view.

## WoWEngine-update-493 (round 493, v0.3.4 update 493)

- **Exports for the original warn first**: when an export for the original game would change something by itself,
  it says what in one plain line ("For the original game: ... Choose it again to go ahead.") and does it only when
  chosen again. The save editor's *Save a copy for the original* names what it changes: sectors past 30 left out
  (with the units and buildings in them), a made earth's game played on the original's British Isles, groups of more
  than 5 split into 5s (every unit kept), the pods still to come. The earth editor's *Pack for the original game* says
  the war map stays the original's 30 sectors, bridges and scenery in the new water are taken out, and it's written to
  a folder of its own. The AI and OJD editors' *put it in the game's folder* says which file it replaces and where the
  game's first copy is kept. An export that changes nothing goes straight ahead, as before.
- A save of more than 30 sectors, saved for the original, now comes out as the original's 30 sectors alone (before,
  the engine's block for sectors 31 on was left on the end of the file).
- Underneath: `hooks::Conversion::changes` lists what a conversion changed by itself; `FrontEnd::OriginalExportWarn`
  holds the warning until the same choice comes again; a test makes a 45-sector save with a group of 12 and checks
  the list. Phase 2 laid out in order (V034-PLAN.md); 2.2 found done.

## WoWEngine-update-492 (round 492, v0.3.4 update 492)

- **More than 30 sectors** (V034-PLAN.md 1.10, the last of Phase 1): a made earth can now have up to **50**
  sectors, the engine's most. The original's 30 stays the default and the most a seed picks by itself, so every
  seed's earth is as it was.
- **Warned once, then past it**: in the drawing, when all 30 are drawn a new sector says "All 30 sectors are drawn,
  the original's most. Again goes past it, up to 50: an earth only WoW Engine plays"; the next try draws sector 31,
  and the colour swatches become 1-25 and 26-50. At 50 it says that's the most. The earth editor's **Add** does the
  same at 30, and a seed line's `sectors=` takes 2-50.
- **Played and saved**: an earth of 31-50 sectors plays as any made earth (its borders, its owners, the mini-map,
  each sector its own name and a battle map of the original's dealt out again once all 30 are taken). Its save
  keeps the original's layout for sectors 1-30, then the engine's own block for 31 on, so it loads again
  (`wowdump --resave` writes it back the same). An earth of 30 or fewer saves exactly as before.
- Underneath: the war map's tables hold 50 (`warmap::SectorCapacity`); the sector map stays a byte a pixel, an earth
  of more than 30 numbering its borders straight after its sectors (`Geography::borderBase`; 31 for 30 or fewer, as
  the original's HWMHI); sector names past 30 use text ids of their own; the save's sectors are a list, with
  `CampaignFlags::WideSectors` and the versioned `SCTN` block (core/SaveFile.h).

## WoWEngine-update-491 (round 491, v0.3.4 update 491)

- **Three more editors, one for each .ojd file left** (V034-PLAN.md 1.7j): **Ctrl+F8** the TEXT editor, **Ctrl+F9**
  the OBJ editor, **Ctrl+F10** the SFX editor (the AI editor stays Ctrl+F7). Each has its own home page, its own
  *How it's read* pages and its own lists: TEXT by text id; OBJ by unit, graphics id, sector, time of day, arrow and
  setting; SFX by sound and setting. A list is 7 a page, with *Go to number* and *Go to it*.
- **Each record explained and edited**: its opcode's name and what it does, its fields 4 a page (typed in, checked as
  you type), its bytes, *Copy* and *Take out*; *Add a record* picks an opcode from the file's own list.
- **They work together**: a text says which sound speaks it (*Play* it) and which units use it; a sound lists the
  texts it speaks; a unit links to its name's text and to its AI.ojd entry in the AI editor, and the AI editor's unit
  types link back to the OBJ editor. Back walks one history across the editors.
- **Kept to the original by default**, as every editor: TEXT ids 0-1332, sounds 1-449, units 0-1008, sectors 0-30,
  factions 0-2, SFX groups 1-3 of at most 5 samples; the engine's level (shared with the AI editor) lifts them.
  *Check it and save it*: the problems, *Save as a mod* (Mods\TEXT editor, OBJ editor, SFX editor), *Put it in the
  game's folder* (only with a clean check; the original kept as X.ojd.original), *Undo* (50) and *Start again*.
- **Replays and the editors**: a skirmish record now keeps the data it was played with (OBJ.ojd's and AI.ojd's
  contents and the mods', so the editors' saved changes are part of it); a record played with other data says so, and
  `--replay --verify` doesn't judge it (code 2), as with other rules. **While a replay plays nothing is saved**: the
  save slots, the editors' *Save as a mod*, *Put it in the game's folder* and *Use it in this game now*, and the unit
  records', texts' and AI tables' saves all refuse, with a note on the page, so a replay can't overwrite anything.
- Underneath: `OjdFile` (core/OjdFile.h) reads and writes all four .ojd files from one record form, keeping every
  record's bytes; `wowdump --ojdcheck` round-trips each real file with every field set again (check_formats.py).

## WoWEngine-update-490 (round 490, v0.3.4 update 490)

- **The AI editor** (V034-PLAN.md 1.7j, Ctrl+F7, the seventh editor; the A panel's last row): AI.ojd, the computer
  player's table, opened and explained. *How AI.ojd is read* walks through it in six pages: the records and their
  bytes, the unit types (class and strength), the build sites, the AI's turn every 5 game hours, how it builds, and
  the limits kept to. *Unit types* lists each type with its class (what the computer does with it) and strength;
  a type's page cycles its class, takes a new strength, says what one counts for in a Human and a Martian game, and
  shows its three records' bytes. *Build sites* goes side, sector, site: a site's type (picked from that side's
  buildings), its point or a fence's two points, and its bytes. Types and sites can be added and taken out.
- **Kept to the original by default**: every change stays within what WoW.exe's loader takes (types 1-695, classes
  1-7, strength 0-16383, sectors 1-30, points 0-32767, two points only for fences), and *Check it* lists anything
  past them. The engine's own level (the row, marked) lifts these for the engine alone.
- **Use it in this game now** puts the edited file into the war map being edited (its classes, strengths and sites,
  the battle's site marks too); **Save as a mod** writes Mods\AI editor\AI.ojd; **Put it in the game's folder** writes
  the game's own AI.ojd (the original reads it), only when the check at the original's level is clean, keeping the
  first one as AI.ojd.original. Undo (50 steps) and Start again from the file.
- Underneath: `AiOjd` (core/AiOjd.h: every record kept, line numbers and all, so it writes back the same bytes; Types,
  Sites, AddSite, AddType, RemoveSite, RemoveType, LimitsFor, Problems); `wowdump --aicheck`, run by check_formats.py
  on the game's AI.ojd; `FrontEnd::OpenAiEditor / AiEditorMenu / AiEditorCommand / ApplyAiOjdToGame` (AiEditor.cpp),
  the war map's AI read from bytes once (`ReadAi`); `BattleMap::EditorSector / EditorSetSites / EditorViewMiddle`;
  texts 2171-2226; a test (147).

## WoWEngine-update-489 (round 489, v0.3.4 update 489)

- **The game's texts over the battle** (V034-PLAN.md 1.7j, the third editor over a battle): T in the battle map editor
  opens Texts: the selected type's name and research texts, or every text by number, ten a page. Pick one and type:
  it shows at once wherever it's used and lasts while that game is edited (`\n` a new line). Put back as the game's
  undoes it; Save as a mod writes Mods\Texts\texts.txt.
- **Mods can change any text**: a texts.txt of `<id> <text>` lines, laid over TEXT.ojd's and the engine's own.
- A text field picked to be changed starts with its caret at the end.
- Underneath: `TextEscaped / TextUnescaped / ParseTextEdits / TextEditsText` (core/TextOjd.h), `Resources::SetTextEdits
  / GameString`, `FrontEnd::TextsMenu / LoadModTexts / ApplyTextEdits / SaveTextEditsMod`, `Menu::CaretAtEnd`; texts
  2161-2170; Keys "Battle editor texts"; a test (146).

## WoWEngine-update-488 (round 488, v0.3.4 update 488)

- **AI tables over the battle** (V034-PLAN.md 1.7j, the second editor over a battle): A in the battle map editor opens
  the computer player's war map tweaks (fourteen [Tweak] values, two pages) and, with a unit selected, the strength it
  counts that type at, as sliders over the held battle. Changes count when the war map's AI runs again and last while
  that game is edited; Put all back undoes them, turning the editor off too. Save as a mod writes Mods\AI tables\ai.txt.
- **Mods can change the AI's tables**: an ai.txt of `tweak <key> = <value>` and `weight <type> <value>` lines; network
  matches compare it.
- Underneath: `AiEdits / ParseAiEdits / AiEditsText` (core/AiTable.h), `WarMap::AiTweakFields / SetAiTweak /
  SetAiWeight`, `FrontEnd::AiTablesMenu / ApplyAiEdits / SaveAiEditsMod / PutBackAiEdits`, the ini's tweaks read
  through the one table; texts 2152-2160; Keys "Battle editor AI tables"; a test (145).

## WoWEngine-update-487 (round 487, v0.3.4 update 487)

- **Scenery placed in the battle map editor** (V034-PLAN.md 1.9, A3's extra menu): U's place menu has a last row,
  **Everything else (scenery)**: the scenery on this map, or every scenery type the game has (trees, houses, lamps,
  silos, walls...), a page at a time with More and Ten pages on. The picked object stands where U was pressed;
  Ctrl drags it, Ctrl+Z takes it away. Placed scenery is kept beside the save (`<save>.sceneryNN`, `type x y`
  lines) and stands there again each time the sector's battle map is made, made lands' too.
- **Resource buildings** (the kinds a sector's resources come from) are on U's buildings pages with the rest.
- **O shows the path nodes** (O1): the route finder's grid, grey on land, blue on water, red where the first selected
  vehicle can't go; bridge nodes yellow with their links; the selected units' routes green, the next step white.
- Underneath: `BattleMap::PlaceSceneryObject` (LoadScenery's body, shared), `EditorPlaceScenery / EditorSceneryHere /
  DrawNodes`, `Setup::placedScenery / sceneryPlaced`, `PlacedSceneryText / ParsePlacedScenery` (core/Scenery.h);
  texts 2147-2151; Keys "Battle editor path nodes"; a test (144).

## WoWEngine-update-486 (round 486, v0.3.4 update 486)

- **Unit records over the battle** (V034-PLAN.md 1.7j, the first editor opened over a battle without leaving it): E
  in the battle map editor opens the selected type's health, sight, speed, build days, research days and most in a
  sector as sliders (10% to 300% of the game's own), the battle held behind. Changes show in the battle at once and
  last while that game is edited; Put back as the game's undoes a type's, turning the editor off undoes them all.
  Save as a mod writes Mods\Unit records\units.txt.
- **Mods can change unit records**: a units.txt of `<type> <name> <value>` lines; network matches compare it.
- Underneath: `ObjOjd::SetUnitField / GetUnitField / ApplyUnitEdits`, `WarMap::SetUnitField`, `FrontEnd::UnitRecordsMenu`,
  `BattleMap::EditorPickedType / EditorHealthScaled / EditorTypesHere`; texts 2134-2146; a test (143).

## WoWEngine-update-485 (round 485, v0.3.4 update 485)

- **WoWRevived.ini comes out usable**: every setting is now written as a live line with its default
  (`EnableFogOfWar=1`), not as a commented example (`; EnableFogOfWar=1`) that did nothing until the `;` was taken
  off. A player on 0.3.3 edited the commented lines for the fog of war, the build times and building near the edges
  and nothing changed; an ini like theirs is put right as the game or launcher starts, keeping the values they wrote.
  A line starting with `;` is a note only.
- The build and research time settings are described in the ini: `[Tweak]` "...Manufacture Modifier" and
  "...Research Modifier" multiply the days, so lower is faster; Friend is your side, Enemy the computer's.
- Underneath: `settingstable::Document` sets each unset setting (an old commented example's value, or the default);
  `IniStore::ExampleValue`; the window's and screen's sizes and the first-start mark stay unwritten; the first
  start is told by `[Modern]` holding only defaults (`Settings::OnlyDefaults`); the engine documents the ini after
  the first start's and the language's settings. Two tests (142).

## WoWEngine-update-484 (round 484, v0.3.4 update 484)

- The war map drawing's last brush from the list (V034-PLAN.md 1.5, "a whole sector's outline moved"): **Move** on
  the More tools page. Drag a sector and let go: its whole outline moves by that much onto the land there (the sea and
  locked sectors stay as they are), and the sectors round it fill where it was, a ring at a time. One stroke, so
  Ctrl+Z puts it back. Scripts have it too: `move 6 10% -5%` (or in the earth's pixels).
- Underneath: draw::MoveSector (Drawing.h); the script's move; the drawing's MoveTool and BMove; engine texts DrMove,
  DrMoved, DrMoveHelp (2131-2133); a test (moved about as far as asked, every sector still drawn, the coast as it was,
  undone exactly, locked and missing sectors refused).

## WoWEngine-update-483 (round 483, v0.3.4 update 483)

- A home moved in the editor (V034-PLAN.md 1.8; the owner: "it would less be while it was running and more during
  the editor phases of the map"): in a Multiverse game opened in the editor, a sector's Edit sector menu has "Make it
  the Humans' home" and "Make it the Martians' home" (the home it already is says so). The side's base (its buildings
  in the old home, which stand on the home's battle map, London's or the landing's, and go with it) moves there, the
  sector becomes the side's, and the earth is made again with the new home (the game's settings line beside its save
  gets homes=). Ctrl+Z on the map, or the editor's Undo, puts the home, the base and the line back. The original
  earth's homes stay where they are (V034-PLAN.md 2.17).
- Underneath: CmdEditHome (0x908B) in FrontEnd::EditorCommand; FrontEnd::editUndoLine (the Multiverse line kept with
  each edit, written back before the undo's reload); engine texts EdHomeHere, EdHomeIs, EdHomeMoved (2128-2130).

## WoWEngine-update-482 (round 482, v0.3.4 update 482)

- Undo and redo in play (V034-PLAN.md 1.7d, the owner: "undo build or warmap moves ... during gameplay that is,
  provided it isnt online"), an option, off: `[Modern] "Undo in play"`. On a single-player game's war map Ctrl+Z
  takes your last order back (a move sent, a Build List's order, a retreat, a factory held or let go), the war map
  opened from the game as it was just before it; Ctrl+Y makes it again. A move can be taken back only until its units
  set off (an hour of the route gone), in the spirit of the right button's cancel (the owner: "make sure undo cant do
  if units have started moving between sectors"); after that the map says it's too late. The last 50, until a battle is fought or
  another game opened; never in a network match.
- Underneath: WarMap::undoPoint (handed the save's bytes in Tick before the orders that change the game are applied),
  WarMap::PlayUndoCommand (0x908A); FrontEnd::playUndo/playRedo; StartWarMap takes the game's bytes; engine texts
  PlUndone, PlRedone, PlNoUndo, PlSetOff (2124-2127); WarMap::AnySetOff over
  each point's sent counters (their first ref and the sector they left); the settings table's entry.

## WoWEngine-update-481 (round 481, v0.3.4 update 481)

- Buildings on the war map in the editors (V034-PLAN.md 1.7c, the owner: "draggable buildings from a build menu that
  gives all buildings"): in the war map and save editors, B opens a menu of every construction and resource of the
  side being viewed (More of them for the next page, the other faction's from its own row). Pick one and it's carried
  as a see-through copy of its counter, green over a sector with a free place for it, red where there's none. A click
  puts it there at once, on the place the AI's placement rules keep for it (the same sites the battle and the computer
  build on), written to the save as every edit is; Ctrl+Z takes it out. Shift keeps it in hand for another; the right
  button or Escape puts it down. In play, building from the war map (a constructor there, the place found for it)
  is the [Modern] "Building from the war map" option, as before.
- Underneath: WarMap::EditorHoldBuilding, BuildingDropOk (FreeSite), EditorPlaceBuilding (EditorAdd at the site's
  battle position), EditBuildingsCommand (0x9087), EditPlaceCommand (0x9089); FrontEnd::EditBuildingsMenu; engine
  texts WmHolding, WmPlaced, KyWarBuildings (2121-2123); "War map editor buildings" on the Keys screen.

## WoWEngine-update-480 (round 480, v0.3.4 update 480)

- The battle map editor's pause (V034-PLAN.md 1.7f, the owner: "units could be ordered around in the battlemap
  editor as well"): Space holds the battle while the map is edited, the top line saying so. Orders given meanwhile
  (both sides, H switching) wait, counted on that line, and are carried out on the first tick it runs again, as every
  order is, so a record of the battle plays back the same. A key of its own on the Keys screen ("Battle editor pause").
- Underneath: BattleMap::editorPaused (Update runs PausedUpdate while it's on), EditorPaused; engine texts BeEdPaused,
  BeEdWaiting, KyEdPause (2118-2120).

## WoWEngine-update-479 (round 479, v0.3.4 update 479)

- Counters dragged between sectors (V034-PLAN.md 1.7, the owner: "a counter dragged between sectors on the war map
  editor; the drop instant and undoable"): in the war map and save editors, Ctrl + the left button on a unit's counter
  picks it up (with the selection it's in), carried as a light green see-through copy, red over the sea, a full sector
  or (for a boat) an inland one. Let go on a sector and it's there at once, written to the game's save as every edit
  is; Ctrl+Z on the map undoes it (the editor's Undo, which stays on the map from the key and opens the menu from the
  menu). The right button or Escape calls the drag off. A game with no save of its own moves it and says it can't be
  undone.
- Underneath: WarMap::CounterDropOk, EditorMoveCounters, DrawCounterDrag, EditMoveCommand (0x9086), TakeEditorDrop;
  FrontEnd::ApplySaveEdit takes the save from before an edit already made on the map; engine texts WmMoved, WmMoveNo,
  WmMovedKept (2115-2117).

## WoWEngine-update-478 (round 478, v0.3.4 update 478)

- Skirmish forces your way (the owner: "each unit type should just have a toggle on or off and the amount of them as
  well, a full loadout potential for the invading or defending forces essentially, but not a requirement"): Skirmish,
  More choices, "Attacking units" and "Defending units". Each page lists one faction's unit types (the side's own
  when the settings fix it; "Show the Humans/Martians" for the other), a page at a time: a tick for whether the type
  can come at all, and beside it its number, "from the seed" (drawn as before) or exactly 1-20 counters, a click
  stepping it. Builders are in red. "All from the seed again" clears the page. Nothing chosen plays as before.
- Builders rarely invade (the owner: "they can still spawn if pushed that way but should be very uncommon"):
  "Builders drawn" on More choices, 10% by default for the menu (0, 5, 10, 25, 50, 100). A builder chosen by number
  always comes.
- The settings line: `builders=`, `attackunits=` and `defendunits=` (SKIRMISH.md), written only when set, so older
  lines, records and seeds play exactly as they did. The log lists each force's make-up.

## WoWEngine-update-477 (round 477, v0.3.4 update 477)

- Pods researched as a unit (the owner: "the research panel version is so that you can research it as a unit"):
  `[Modern] "Pod requests"` = 2 (Modern Gameplay, "Pod requests: researched, then in the Build Lists"). A Martian
  player's research has a page of its own, "Landing Pods", at the end of General Enhancements (the owner: "as a
  research option it should go under general enhancements"), with "Pods from Mars" on it, open from the start; it
  takes `[Tweak] "Pod research hours"` (240, ten cycles). Until it's done the tripod factories don't offer the pod;
  once it is, they do, and ordering one works as with 1 (the sector picked on the war map, landing "Pod request
  hours" later).
- The page is added at the end of its plan and the item on it, so saves made with or without them load either way
  (round 438's rule). A Martian computer player never researches it. Not in a network game.
- "IMAGE NOT FOUND" (the owner: "make a blank image tile that just uses the background image colour and has text
  saying IMAGE NOT FOUND ... for new research options"): no picture of the game's shows a pod (all 38 Martian
  research pictures checked), so a research page without a picture shows a placeholder in the side's own picture
  size and background colour: `DAT\research\image_not_found_human.png` (334 x 234, the papers' colour) and
  `image_not_found_martian.png` (310 x 240, the panel's purple), shipped as examples to paint over. A page's own
  picture goes in `DAT\research\<human | martian>_page_<NN>.png` (the pods' page is 62); without either file the
  engine draws the placeholder itself.
- Checked: a pod landing in a Human-held sector starts a battle, as in the game ("Pod landed in enemy sector" with
  Attack, then the battle map with the pod in its crater). The war map's log now says "among the Humans" for one.
- The "Pod requests" row now steps through none, in the Build Lists, and researched then in the Build Lists.
- Noted for next (the owner): skirmish invasions mostly without builder units, and a list of the unit types a
  skirmish may send (V034-PLAN.md 2.26).

## WoWEngine-update-476 (round 476, v0.3.4 update 476)

- Pods asked for in play (V034-PLAN.md 2.23, the owner's design: "something you can set in the research panel or if
  it is a build option ... then you might pick a sector on the warmap"), `[Modern] "Pod requests"`, off by default
  (Game Options, Modern Gameplay, "Pod requests"):
  - In a Martian game, the player's tripod factories (96-98) end their war map Build List with the pod.
  - Picked, the list shuts and the war map asks for a sector ("Click the sector for the pod to land in (right click:
    drawn)"). A click sends it there; the right button leaves it to the pods' rules ("Pod sector", or drawn).
  - It joins the factory's queue and lands `[Tweak] "Pod request hours"` (72 game hours, at least 1: its flight from
    Mars, never at once) later, carrying the pods' load
    ("Pod load", "Pod units", or drawn), told as any pod is ("Pod landed: Sector 7"). It doesn't count against the
    pods on the timer.
  - Not in a network game. The pod has no Build List picture yet (V034-PLAN.md 2.20).
- Next: the same request from the research panel (the toggle's second way in), and the requested pod's own load.
- Modding notes: README-MODS.txt section 5 and SYSTEMS.md "One feature, several ways in": the pods as the example of
  one rule reached several ways, each a toggle (the owner: "an example to write about in the modding notes").

## WoWEngine-update-475 (round 475, v0.3.4 update 475)

- Where the Martians' pods land and what they carry can now be chosen (V034-PLAN.md 2.23; the owner: "where it will
  land and what units it will contain or if it gets a random assortment like the original"). Game Options, Modern
  Gameplay has two new rows below the pods' count and interval:
  - "Pods land": drawn as the original (the default), or every pod in one of the original's eight pod sectors.
  - "Pods carry": drawn from the original's four loads (the default), or always one of them.
- The same in WoWRevived.ini, [Tweak] "Pod sector" (any sector the earth has, 1-30), "Pod load" (0-4) and
  "Pod units" (a list of unit types, "62, 89, 91", at most 16, over the load); a mod's mod.txt "pod sector",
  "pod load" and "pod units" over them. The default settings button and the presets put them back to drawn.
- Not in a network game: there the original's draws are used. Both random draws are still made when a pod's sector or
  load is chosen, so the rest of the game's random numbers stay as the original's.
- The log names each pod's units: "War map: pod 1 of 8 landed in sector 7 carrying 62,91".
- A custom campaign's own "pod sector", "pod load" and "pod units", over a mod's and the player's, as its pod count and
  hours already are (the owner: "settings that can be strictly set in custom campaigns setup files so that it follows
  what the creator sets and isnt overridden").
- Still to come for 2.23 (the owner's design, round 475): a pod requested in play, as a research item or a Build List
  item (an option which, or both), then a sector picked on the war map for it to land, its load chosen or drawn.

## WoWEngine-update-474 (round 474, v0.3.4 update 474)

- Build List tooltips with descriptions (`[Modern] "Build List tips"`, on by default at 1): 0 shows the name, as the
  original does (with "Requires ..." and the battle-map-only line); 1 adds the type's description, the text of its
  information page; 2 shows the description alone. It applies on the war map and the battle map, to items and queue
  slots alike. The description is word wrapped to 240 pixels, and its own line breaks are kept. The owner chose 1 as the default:
  "the first with the name and description in the tooltip is the best of the two I think so that should be default,
  it should help players understand the game better".

## WoWEngine-update-473 (round 473, v0.3.4 update 473)

- The pod in the editor's Build Lists: with `[Editor] "Build lists in the editor"` on, a Martian builder's list ends
  with the pod (type 0xB3); picked on the battle map, a pod lands below the builder, clear of it.
- An editor's pod lands as the game's does, with its two blasts (type 0x3DA: heard, and the ground scorched into the
  crater the original leaves; the owner: "I believe there is an explosion animation for a pod landing ... we could do
  that in the editor as well"), but harms nothing: the blasts' damage is left out in the editor (U's pod and P's too),
  so a pod set down beside a building doesn't destroy it. 0x3DA itself has no picture of its own (no model, no parts):
  what the original shows is the scorched crater.
- Noted (V034-PLAN.md 2.23-2.25): asking for a pod with its landing sector and load chosen or random; a tooltip on
  every Build List item (name, description or both); both factions in every Build List, each type's own icons.

## WoWEngine-update-472 (round 472, v0.3.4 update 472)

- The leftover icons are filtered out: with `[Editor] "Other side's icons"=1`, the Human types' pictures in the Martian
  Build List sprite (other colour renders left from the game's making) are drawn grey instead; the Human sprite's
  Martian pictures are the Martians' own renders and stay coloured. A new value, 2, shows the coloured set unfiltered.
  0 (grey for the other side's types) stays the default.
- The Human file's Build List sprite dumped and written up beside the Martian one (ARTWORK.md): the same layout.
- Checked in a Human game: a Human factory's list shows the Martian types coloured at 1 and grey at 0.

## WoWEngine-update-471 (round 471, v0.3.4 update 471)

- Notes only: the owner's reading of the Build List icons kept in ARTWORK.md (the grey set the Human side's own
  icons; the Human units among the Martian file's green-backed pictures leftovers from development, in other colour
  renders), and a filter for those leftovers planned (V034-PLAN.md 2.22, TASKLIST A43). The settings' text updated
  to match.

## WoWEngine-update-470 (round 470, v0.3.4 update 470)

- `[Editor] "Other side's icons"` (0 by default): with Build lists in the editor, the other side's types are drawn
  from the grey set (0) or the coloured set as the list's own sprite holds them (1, on this side's green backing).
- The Build List's icon sprite written up (ARTWORK.md "The Build List's icon sets"): frames 0-149 coloured, every type
  of both sides; 150-299 grey (the game's "can't build"); 300 on empty placeholders, room for a mod's new icons
  (scenery, the pod) through the PNG override.

## WoWEngine-update-469 (round 469, v0.3.4 update 469)

- With `[Editor] "Build lists in the editor"` on, a builder's Build List also holds the other side's types of its
  kind, after its own: a factory's the other side's factories' (the Martian Constructor lists the Human factory's
  vehicles), a construction vehicle's the other side's builders'. Picked, they're made at once and placed as its own
  are (vehicles in rows below the factory). Checked: five type 10 vehicles made from a Martian Constructor's list.
- The other side's types are drawn with their grey icons: a side's icon set holds the other side's only as green-backed
  pictures (the owner: "not sure why the green building icons exist, just development leftovers"), while the grey
  set has every type.
- Not built, at the owner's word ("no large minimap on the warmap, we only needed that on the battle map"): the war
  map keeps its small mini-map; M on the battle map is unchanged.

## WoWEngine-update-468 (round 468, v0.3.4 update 468)

- Each list can have its own room, for a screen whose backdrop differs from the rest: `[Menu pages]` **Saves room**,
  **Campaigns room**, **Mods room**, **Keys room**, **Save editor room**, **Units room**, **Research room**, **Seed
  keys room** (all 0, none of their own, by default), and the same in a mod's mod.txt in lower case (`keys room = 560`).
- The order, first given wins: the list's own room in the ini, then in a mod's mod.txt, then Room, then a mod's
  `menu room`. The rules stay: a room under 480 is none, and a room past the screen's height is the screen's.
- Checked at 1280 x 1024 on the keys screen: Room=1000 with Keys room=560 gives 11 rows a page (8 pages).

## WoWEngine-update-467 (round 467, v0.3.4 update 467)

- A mod can bring its own menu page limits in its mod.txt (README-MODS.txt), for a backdrop of its own whose clear
  band is shorter or taller than the original's:
  - `menu room = 560`: the tallest the menus grow with "Longer menu pages", in their own pixels (as [Menu pages] Room).
  - `menu rows = 10`: the most rows a page any list shows (as Rows).
  - `saves rows`, `campaigns rows`, `mods rows`, `keys rows`, `save editor rows`, `units rows`, `research rows`,
    `seed keys rows`: one list's (as the [Menu pages] row of the same name).
- The player's own `[Menu pages]` values come first; a mod's are used only where the player's is 0. The first mod in
  the list that gives a key wins, and the rules stay: a limit only shortens, and one past what fits the screen is
  ignored. Checked at 1280 x 1024 on the keys screen: a mod's `keys rows = 6` gives 12 pages, the player's Keys
  rows=12 over it gives 8, and a mod's `menu room = 560` gives 11 rows a page.

## WoWEngine-update-466 (round 466, v0.3.4 update 466)

- Limits for the menu pages, in a new `[Menu pages]` section (all 0, no limit, by default):
  - **Room**: the tallest the menus grow with "Longer menu pages", in their own pixels (480 is a 640 x 480 menu's).
    At 1280 x 1024, Room=600 keeps the keys screen's menu under the lamp in its picture (12 rows a page, 8 pages).
  - **Rows**: the most rows a page any list shows, longer pages or not.
  - One list's own cap, before Rows: **Saves rows**, **Campaigns rows**, **Mods rows**, **Keys rows**, **Save editor
    rows**, **Units rows**, **Research rows**, **Seed keys rows** (Keys rows=6: six keys a page).
- The caps are kept to the screen (the owner: "if the cap doesnt fit the resolution, it gets ignored"): a page's rows
  are the fewer of what fits and the cap, so a cap past what fits changes nothing (Keys rows=40 at 640 x 480 leaves
  the original 9), and Room past the screen's height is the screen's.
- Answering the owner's question: a larger UI scale ("Menu scale") leaves fewer of the menus' own pixels, so its pages
  are shorter and there are more of them, never fewer rows than the original's.
- Underneath: FrontEnd::PageRows(base, list) with the list's name; MenuRoom kept to [Menu pages] Room.

## WoWEngine-update-465 (round 465, v0.3.4 update 465)

- New option, off by default: `[Modern] "Longer menu pages"`. Where the screen is taller than the menus need, the menus
  get the room: their lists show more rows a page and so have fewer pages. At 1280 x 1024 the keys screen goes from 9
  pages to 5 (the war map's keys on one page); with "Menu scale" at 150, to 8. The saves (Load, Save, Resume custom
  campaign, Multiverse), the custom campaigns, the mods, the keys, the save editor's list, the editors' unit and
  research lists and the seed explanation all follow it. At 640 x 480 every page stays as the original's.
- Underneath: one page system for every list, FrontEnd::PageRows(base): the list's own count at 480, one more row for
  each tallest row's height of room beyond it; FrontEnd::MenuRoom: the picture's height in the menus' own pixels at the
  menu scale. The menus are still laid out in 640 x 480 and centred on its middle; with the option the rows past it
  draw above and below, and a scaled menu is laid on a layer that tall (MenuArea, ToScreen and the layer's origin).
- The UI's scales (the owner: "make sure it all also accounts for the ability to scale the UI up or down"): the room
  is counted in the menus' own pixels at "Menu scale" (as large as the screen holds), so a larger menu scale gives fewer
  extra rows and never runs a page off the screen; "HUD scale" (50 to 300) sizes the maps' panels, whose lists (the
  Build List) are laid out in the panels' own space already, so they follow it as before.

## WoWEngine-update-464 (round 464, v0.3.4 update 464)

- In the war map and save editors, units travelling between sectors can be handled directly:
  - **Double click** a travelling counter: it arrives at the end of its route at once.
  - A quick **right click** on it: it's called back to the last sector it reached (its start if it hadn't reached one),
    with no arrival message, as a retreat before setting off is.
  - The **wheel** over it: it moves along its route, an eighth of the way to the next sector a step, forward or back
    (never before its start; past the end it arrives). Its hours still to go follow its own speed, so it can be left
    part way and the save holds it there, as the game holds a route under way.
- Only in the editors and never in a network game; play's orders are unchanged.
- The earth drawing screen: **Ctrl+wheel** over a sector grows it (up) or shrinks it (down), its neighbours giving
  way, whatever the Wheel button is set to (its grow mode from round 455 already did this without Ctrl; the war map
  editor's earth view has grown sectors under the wheel since round 382).
- Underneath: WarMap::EditorTravel (arrive, call back, move along) and EditorWheel; FrontEnd::OnWheel asks the war map
  before the battle zoom; the double click is two presses on the same counter within 12 updates.

## WoWEngine-update-463 (round 463, v0.3.4 update 463)

- **B** on the battle map opens the selected builder's own Build List, by the same rules as the right-button menu's
  Build (so in play only where Build would be offered); B again shuts it. In the battle map editor **N** opens the
  place menu as U does, so the game's list and the editor's list each have a key.
- **M** on the battle map makes the minimap large: as big as fits the screen with a margin, its width to height kept,
  centred; the dots grow with it and a click on it moves the view as on the small one. M again puts it back.
- In the battle map editor the **right button cancels**: during a Ctrl drag everything goes back where it was (a
  building's ground and a scenery object's taken up again), and on a hologram from U the hologram is taken away with
  the war map object made for it. The left button's release after a cancel is ignored.
- The three keys are in the shortcuts screen and can be changed under `[Keys]` ("Battle build list", "Battle large
  map", "Battle editor place menu").
- Noted: everything with an icon and placeable, units, buildings and the natural world alike, laid out by the .ojd
  records' own constraints (V034-PLAN.md 2.21); the menus' lists (saves, campaigns, settings) showing more rows a page
  where the screen has room, one page system in the menus sized by every scaling (1.7l); in the editors, units
  travelling between sectors made to arrive at once (double click), called back (right button) or moved along their
  route (wheel) so a save can hold them part way (1.7n).
- Underneath: BattleMap::SizeMinimap (the minimap's place and size, used at set-up and by M), the big minimap drawn
  nearest-neighbour; EditorDragDrop(cancel); BuildHost::EditorUnmake (WarMap: RemoveObject in the editor); engine
  texts KyBuildList, KyBigMap, KyEdPlaceMenu (2076-2078) in the five languages.

## WoWEngine-update-462 (round 462, v0.3.4 update 462)

- New option, off by default: `[Editor] "Build lists in the editor"`. In the battle map editor, select a construction
  vehicle or a factory, hold the right button and choose **Build**: its own Build List opens (as in play, even with
  both sides there) and offers **every type it makes**, research and the sector's limits set aside. A vehicle picked
  is made at once and stands beside its factory, its place saved as a moved unit's is; a building picked is placed
  as in play and stands finished. U's text place menu is kept as it is, so both ways are there.
- Noted: icons rendered into the game files' empty icon slots by an automated pass; a thing with no icon of its own
  (a street lamp, the Matter Transfer Station, the cut unit) shown as a stock icon with its render over it; the
  Martian pod's own build-menu icon looked at in the HD, standard and general icon packs (V034-PLAN.md 2.20).
- Underneath: WarMap::EditorBuildLists (BuildOptions, ItemEnabled and OrderConstruction in the editor), the
  vehicles it makes kept in `editorMade` and handed over by BuildHost::TakeEditorMade; BuildHost::EditorLists lets
  the battle popup's Build stand in the editor; BattleMap::EditorPlaceMade puts them beside the factory.

## WoWEngine-update-461 (round 461, v0.3.4 update 461)

- The battle map editor's Ctrl drag now takes **buildings** (press on the ground the building stands on) and
  **scenery**: trees, houses, lamps and landed pods, each shown as the hologram (green or red) and set down where the
  button is let go. **Ctrl+Z** puts each back. A moved building keeps its health, side and group, and its new place is
  written to the save as the vehicles' are. A scenery object's shadow is part of the ground's lighting, so it stays
  where it was until the map is made again.
- **Ctrl+Shift** and the left button on a vehicle takes it alone: let go on open ground and it stands in a group of its
  own; let go on another group's vehicle of the same side and it joins that group, whatever the types. Ctrl+Z puts it
  back in its old group. (The save keeps its war map grouping for now: the battle's groups are the editor's.)
- **U**'s list of Martian units starts with **A pod**, landing where U was pressed (as P does).
- **Ctrl+F1 to Ctrl+F8 from the battle map editor**: it's left as Return to Warmap leaves it (the debriefing passed
  by), then the editor asked for opens; Ctrl+F3 is back to the war map editor.
- Noted: the original earth as it is with the homes put anywhere (V034-PLAN.md 2.17); one icon recoloured for each
  side in place of the files' two copies (2.18); the original's limits measured, begun in ENGINE_LIMITS.md (2.19);
  every editor over the battle without leaving it (1.7j); the game's own Build Lists as the editor's place menu, an option beside U's (1.7k); the game's files cleaned of padding and duplicates and laid
  out for the original executable too, and the engine's own simple factions for other games (far future).
- Underneath: BattleMap::EditorMoveBuilding (a building started again where it's set down), EditorMoveProp and
  PropGround, EditorNewGroup and AddGroupSlots (AddGroup split), FreeGround (Die's ground taken out alone),
  EditorDragUndo; the screenshot script's `ctrlshift`; engine text EdPlacePod (2075) in the five languages.

## WoWEngine-update-460 (round 460, v0.3.4 update 460)

- The battle map editor's drag: hold **Ctrl** and press the left button on a vehicle to pick it up (with the selection
  it's in, or its whole group), carry it as the light green hologram (red where play wouldn't take it), let go to set
  it down. **Ctrl+Z** puts it back.
- A group placed or dragged in the battle map editor stands in a triangle (a grid for more than ten), and the
  hologram shows every unit where it will stand: the three tripods of a builder's group no longer on one spot.
- Noted: a battle map as a game's starting level (V034-PLAN.md 5.5); orders in the battle map editor (1.7f).
- Noted: buildings on the war map (dragged in the editors; in play a constructor and the AI's placement rules), undo
  and redo in single-player play through the records (V034-PLAN.md 1.7c, 1.7d).

## WoWEngine-update-459 (round 459, v0.3.4 update 459)

- In the war map editor, select a unit's counter and press **+** for one more unit in its group or **-** for one
  fewer, up to the save's 256; the top line says how many and, in the original's terms, whether it would crash there.
  Undone as any edit (the editor's undo).
- Noted: dragging every map element with the hologram's green and red, units dragged into and out of groups, mixed
  groups (V034-PLAN.md 1.7); each block of a save its own version and width (2.16, SAVES.md).

## WoWEngine-update-458 (round 458, v0.3.4 update 458)

- The battle map editor's placing by hologram ([Editor] "Place by hologram"=1, off by default): a unit or building
  chosen from the place menu (U) waits under the mouse as a see-through light green hologram of its own model, red
  where play wouldn't take it; a click sets it down there, Escape where U was pressed. When none of its kind is on the
  map yet, the hologram is the space it takes.
- Underneath: BattleMap::EditorHold, drawn from the model the Colours page cuts out (CutOut) once per hold.

## WoWEngine-update-457 (round 457, v0.3.4 update 457)

- The war map drawing's View (flat colours or the relief) is kept as a setting ([Editor] "Earth view"), so it's as
  you left it next time, and the earth editor's preview follows it: the preview shaded by the relief too.
- V on the earth editor switches its preview flat or shaded. The preview can have its own ([Editor] "Preview view":
  -1 as the drawing, 0 flat, 1 relief); Restore every setting puts all three back.
- Double-clicking the earth editor's preview can grow the drawing out of it ([Editor] "Zoom into the drawing", the
  milliseconds it takes; 0, the default, opens it at once as before).
- Underneath: the relief shading is one function (warmap::draw::Shade) the drawing and the preview share.
- Noted: war map previews on the skirmish menus and others, the sectors red and green by side (a health bar between
  two players), neutral sectors in the generator, at larger window sizes (V034-PLAN.md 2.12, 2.13); every save fixed,
  updated and sorted by what it's for (2.15); every earth of up to 30 sectors in the original's save form (1.10).

## WoWEngine-update-456 (round 456, v0.3.4 update 456)

- The war map drawing: Smooth, Roughen and Coast (the sea brush with a ragged edge), and Mirror (the left half copied
  onto the right, or Shift the top onto the bottom, for fair skirmish earths; the homes mirrored too).
- The brush's size is a slider on the bar, in the map's pixels or the screen's (the same size on screen at any zoom).
- Shift+click with a brush draws a straight line from the last point.
- View (or V): the drawing flat or shaded by the earth's relief.
- Ctrl+F4 from the drawing opens a sector's battle map in its editor, the earth started for the editor on the way.
- Drawing scripts know smooth, roughen, coast and mirror. A new test for them.
- Noted: the placement hologram (V034-PLAN.md 2.10), every value of the state viewable and editable (2.11), a lead unit
  taken in hand first person with the unused Martian HUD (4.6), every scale on one ladder (far future).
- The drawing's layout mirrored or flipped, options off by default ([Editor] "Mirror layout", "Flip layout"): the bar,
  the colours and the status swap sides; the map and the text don't. Every screen's and a UI scale are planned
  (V034-PLAN.md 2.9).
- Looked into: moving a home in a running game (it means making the earth again under the game; next after the
  editors' flow, V034-PLAN.md 1.8).

## WoWEngine-update-455 (round 455, v0.3.4 update 455)

- The war map drawing's second page of tools (More tools, or Tab): Split, Merge, Take out, Even out, Shake, Lock and
  Renumber. Taking a sector out, evening out and shaking all wobble like Add sector, each sector keeping its share.
- The wheel can add and take out sectors, or grow and shrink them, as well as zoom: Wheel, Random and At (the mouse or
  the selected sector) on the bar. What's wheeled while the sectors settle waits its turn.
- Drawing scripts: text files in Multiverse\Scripts (and in mods), a tool a line, run from the drawing's Scripts button
  and undone in one step. Four examples come with the game. `--draw-script` runs one from the command line.
- Underneath: every drawing tool is now a function of its own (warmap/Drawing.h), called by the screen, the scripts,
  the command line and five new tests alike, so anything can call any of them.
- The screenshot scripts take wheelup and wheeldown.
- Noted: v0.3.4 waits until the far future ideas are next (V034-PLAN.md); one engine to every engine, a translation
  database (K5, far future).

## WoWEngine-update-454 (round 454, v0.3.4 update 454)

- The war map drawing opens with Add sector: a click on land drops in a new sector the size of the others, and for
  about a second every sector wobbles like jelly to make room, keeping its area and staying in one piece. Keep shape
  (0, 25, 50, 75, 100%) holds the sectors to where they were. Ctrl+Z takes the new sector out.
- Place sector: a click plugs a new sector in and pushes what was there into a ring round it.
- Border brush: dragged from inside a sector, it pulls the sector's border along with a ragged edge, land only.
- Brush and Fill paint a new sector each stroke until a colour is picked; New sector turns that back on. The brush
  starts larger. Each tool shows a line of help when it's chosen.
- All 30 sectors drawn: the tools say it's the most for now. More than 30 is planned (V034-PLAN.md 1.10).
- The v0.3.4 plan: docs/V034-PLAN.md lines up everything for v0.3.4 in eight phases, a task list each.
- Noted: custom campaigns from the Discord's forum (A13, plan 6.1); the game scaled through every way of drawing (K3,
  far future); the original executable taking more than 30 sectors (K4, far future); the drawing's tools as
  toggles that add up, the wheel adding sectors, and more tool ideas (A14, plan 1.11).

## WoWEngine-update-453 (round 453, v0.3.4 update 453)

- The editors flow into one another: Ctrl+F1 to Ctrl+F8 from any editor goes straight to another (the earth
  editor, the war map drawing, the war map editor in the game, the selected sector's battle map, the save editor,
  Make a campaign; the AI and OJD editors are WoW Viewer's for now). Their list is on the drawing's Editors button
  and the earth editor's Files page. A game being edited stays open behind the others.
- The war map editor in the game from the drawing: Ctrl+F3 starts the earth as a new campaign opened in the editor.
- Each side's home placed by hand on a Multiverse earth: the drawing's Human home and Martian home tools, flags on
  the sectors, undone with Ctrl+Z; kept in the seed line as homes=.
- The drawing's New seed: a fresh seed's earth without going back to the menus; Ctrl+Z goes back to the one before.
- Noted for later (TASKLIST): a seam brush, editors in the game's own look, a render style button, war map pictures
  made from the relief, the BSP view as a free camera toggled on the pause, dragging units in the editors, and
  skirmishes with several bases.

## WoWEngine-update-452 (round 452, v0.3.4 update 452)

- The earth editor's preview draws its borders and coasts as thick dark lines, worked out at the preview's own size,
  so they no longer fade or run together when a large earth is scaled down; its sectors are in the drawing's colours,
  so a sector is the same colour in the preview and the war map editor.
- Noted for the far future: factions as plug-ins (TASKLIST K2).

## WoWEngine-update-451 (round 451, v0.3.4 update 451)

- The war map editor is a plain drawing program now: the whole window, the sector map in flat colours with thick
  dark borders and coasts and each sector's number. Pick a colour (the sea, or sectors 1-30, or New sector), paint
  with the brush or fill a region, take a colour with a right click, drag with the right button to move, the wheel
  to zoom; undo and redo. Nothing changes until Make this earth: the drawing is saved as a picture
  (Multiverse\Drawn, which any paint program can open) and the earth is made exactly as drawn (`drawn=` in the
  seed line). Seed's earth goes back to the seed's; Reshape by points opens the old editor.
- A drawn earth's picture goes with it when it's dumped as a mod.
- Underneath: PNG pictures can be written compressed (runs deflated), a drawing a few tens of kilobytes.

## WoWEngine-update-450 (round 450, v0.3.4 update 450)

- The Skirmish menu's faction, enemy and role are three short rows: "Faction: Humans", "Enemy: Martians", "Role:
  defend the base" (they shared one long row before).
- A battle against your own faction: the Enemy row steps through random, the other faction and your own. Humans
  against Humans or Martians against Martians is made on that faction's civil war start (its layout from
  dat\CivilWar.txt when there is one), `civil=1` in the settings' line. Left random, the enemy is the other faction,
  so every seed and record made before plays as it did; a random campaign is always the regular one.
- A battle's hour moved to More choices, so the menu still fits 640 x 480.

## WoWEngine-update-449 (round 449, v0.3.4 update 449)

- The v0.3.3 trailer planned, recorded and cut (docs/TRAILER-033.md): its shots scripted and filmed from the engine
  at 1080p (tools/trailer/shots033.py), the cut (timeline033.py, about three minutes) and a 1080 x 1920 Short
  (short033.py) made by the first trailer's tools, the video's description ready to paste.
- For filming: `--arena` with `--frames` now draws the battle it plays (the computer on both sides), so the arena
  can be recorded; `tools/trailer/cap.sh` keeps a quoted skirmish line as one argument.

## WoWEngine-update-448 (round 448, v0.3.4 update 448)

- v0.3.3 is out; this is the first update towards v0.3.4 (the version raised, so later builds can't be taken for
  the release).
- docs/SYSTEMS.md: how WoW Engine's systems fit together, each with what it takes and gives and how it stays joined
  to the original game's files, the checks that hold them together.

## WoWEngine-update-447 (round 447, v0.3.3 update 447)

- docs/DECISIONS.md: what's been settled in conversation (releasing 446 as v0.3.3, everything new checked off by
  default, Discord rich presence kept as WoWRevived had it, disc images never downloaded for the player, the big new
  systems after the release), newest first, added to each round. TASKLIST R11 (repair guidance) and R12 (Discord's
  state of play).

## WoWEngine-update-446 (round 446, v0.3.3 update 446)

- For whoever publishes a release: tools/make_release.py now also writes the release notes for Discord and Steam
  (out/store-notes/: DISCORD.md, cut into messages under Discord's 2,000 characters with links that don't unfold,
  and STEAM.txt in Steam's own markup), from the same notes the GitHub release starts with. The build workflow keeps
  them as the store-notes artifact; `make_release.py --notes` makes only them.

## WoWEngine-update-445 (round 445, v0.3.3 update 445)

- Ideas set down (TASKLIST O7g, SCRIPTING.md): presets as ranges as well as fixed points, true random as every
  setting left to the seed, and the Tour: one button looping the Earth, the Moon and Mars on tiny made earths, each a
  quick battle, a line about the real place on its briefing; the first thing the scripting language will show.

## WoWEngine-update-444 (round 444, v0.3.3 update 444)

- The state space's history kept: docs/statespace/history.txt has its totals each time they've changed (first
  counted in round 389, the pods added in 437), a line a change; a test holds the last line to the count, so every
  new dimension comes with its line and its patch note.

## WoWEngine-update-443 (round 443, v0.3.3 update 443)

- Ideas set down (TASKLIST O7f): alien worlds mixing every look and mood there is, with lava as a new kind of
  ground, each a key of the seed line; the game itself the same, the variety in where it's played. The list of
  what remains before and after the release brought up to date.

## WoWEngine-update-442 (round 442, v0.3.3 update 442)

- For modders and the road ahead: docs/SCRIPTING.md, the design of a scripting language of WoW Engine's own
  (objectives such as hold, reach, destroy and survive; named markers on the battle map; "when ... then" rules over
  the game's own events; repeats and fractals), every script kept in the save and the record as the seed line is.
  Built after v0.3.3, in stages.
- Ideas set down (TASKLIST): the weather over or under the war map's sectors and the Humans' grey shimmer of the
  real weather, each a toggle; land and water painted any colour; each side's view of the war map through its era.

## WoWEngine-update-441 (round 441, v0.3.3 update 441)

- The British Isles made again (the earth editor's Translate to the new format, or shape=original in a Multiverse
  line) now plays as the original's map does: its 30 sectors keep the original's numbers and names, London and the
  Grampian Mountains are the homes again, each sector fights on its own battle map, and the pods land where the
  original's do. Two faults fixed on the way: the original's border lines had been taken for sea, cutting the
  islands into 30 pieces joined only by sea (the armies couldn't march), and the sectors had been numbered again
  from the north, so London's sector 30 was in Cornwall. Checked with the computer playing it: it marches, invades
  and fights.
- Ideas set down (TASKLIST): the original's maps as parts of larger made expanses, moons (the grey Moon, icy moons,
  asteroids) as earths of their own.

## WoWEngine-update-440 (round 440, v0.3.3 update 440)

- The computer player checked on Multiverse war maps: random campaigns on made earths of 5, 12 and 30 sectors,
  played on the war map beside one on the British Isles, the computer researching, moving its units, building and
  invading on every one, battles following. A check of it is now part of the configuration checks.
- Ideas set down for later (TASKLIST): Mars as an earth from real Mars data at the original's scale, period battle
  lines on real-world earths, eras with their own factions and units (and one as a mod the original game can play),
  desert, snow and other looks for made land; the trailer's notes on the systems it runs on and where it's released.

## WoWEngine-update-439 (round 439, v0.3.3 update 439)

- Made battle maps (experimental, off by default) checked with the computer playing both sides: battles on made land
  played against the same battles on the original's land. Units could be stranded where the made land had filled in
  the original's sea, or on a pocket the made water cut off. Now a made map keeps the original map's sea and remakes
  only its land, and its land is joined into one piece a vehicle can cross (small cut-off pockets drowned, larger
  ones joined by a three-cell causeway). Five of the six seeds tried now play out as they do on the original's land.
- A battle skirmish can be fought on made land too ("lands=1" in its settings line), so the arena can test it.
- Why a battle can look red: a sector the Martians have built in is drawn with the red weed, as in the original;
  Human-held sectors are the original's greens and browns.
- The deployment trace (WOWENGINE_DEPLOY_TRACE) now says what the refused ground is: its type, slope and flags.
- For the trailer: its shape set down (the launcher first, briefly, then the game and every new thing shown working,
  the automated battles and replays among the talking points).

## WoWEngine-update-438 (round 438, v0.3.3 update 438)

- Saves keep working when the research grows: a save made before new research items were added (by WoW Engine, or
  by a mod's OBJ.ojd) now loads with everything in place, the new items starting locked as they would in a new
  game; before, everything after the change would have been read out of step. The log says when it happens.
- Made earths looked over: a sweep of 56 earths (four seeds, every size from 2 to 30 sectors) checked whole,
  reachable, named, each sector with a battle map and the pods' landing sectors their own; four of them in every
  test run.
- For modders: the state space idea carried to the files (STATESPACE.md "The files as state spaces"): each .ojd a
  space of its own, charting them the way to find the original's limits.

## WoWEngine-update-437 (round 437, v0.3.3 update 437)

- The Martians' pods on the menus: Game Options, Modern Gameplay has Pods (8, 16, 32, 999, none, 4; the original's
  8) and A pod every ... hours (24, 48, 6, 12; the original's 24), each a click to the next; The default settings
  puts them back, as do Presets' As the original game and WoW Engine's defaults (Every modern option on keeps
  yours). In a network match the host's count, as before.
- A custom campaign or a mod can set its own pods: "pod count = 16" and "pod hours = 12" in the campaign file or the
  mod's mod.txt (the campaign's over the mod's over yours; README-CUSTOM-CAMPAIGNS.txt, README-MODS.txt).
- Pods on Multiverse earths ([Modern] "Pods on made earths" = 1, off by default; Presets, Every modern option on
  turns it on): they land in the sectors nearest the Martians' home, as the original's do round Grampian.
- A copy of a game for the original WoW.exe carries the pods still to come: the original lands one while fewer than
  8 have come, so its save's count is set to match (none for a game without pods).
- The state space counts the pods as a dimension of their own: the original's limit (8 in all, fixed in its code; a
  save says how many have come) against WoW Engine's (0-999), one every 1-720 hours: now about 10^218,221 for the
  original and 10^218,568 for WoW Engine, the charts drawn again.

## WoWEngine-update-436 (round 436, v0.3.3 update 436)

- WoW Engine takes over from the original WoWRevived and works with what it made: Presets, Restore every setting now
  puts only WoW Engine's own settings back to their defaults, keeping everything else in WoWRevived.ini (the
  original game's own settings, the old launcher's, and the launcher's record of the install), so both games and
  every tool go on sharing one file. The README says how to move from WoWRevived to WoW Engine.

## WoWEngine-update-435 (round 435, v0.3.3 update 435)

- The HD movies are live: HD-MOVIES.txt has the five releases' zips (github.com/Thor110/WoWRevived/releases/tag/loose,
  about 600 MB each), so the launcher's Download the HD movies fetches the one for your game's release. Tried in
  full with the Italian zip: downloaded, its eight 1080p movies checked and put in the FMV folders, the zip removed.
- The download's size is found from GitHub too (its links refuse a header-only request; the first byte is asked for).

## WoWEngine-update-434 (round 434, v0.3.3 update 434)

- For modders: WoW Engine's interface icons named by role in UI-ICONS.txt beside the programs (cancel, repair,
  pause, play, download and the rest, each a sprite and frame from the game's own, listed in docs/ARTWORK.md); a
  mod's own UI-ICONS.txt points any role at another picture, its own included (README-MODS.txt).

## WoWEngine-update-433 (round 433, v0.3.3 update 433)

- Downloads are offered only where you'd look for them: the launcher's Options (Install again or repair). The game's
  Mods page offers the HD movies only with [Modern] "Downloads in the game" = 1 (off by default; Presets, Every
  modern option on turns it on), and never once they're in.

## WoWEngine-update-432 (round 432, v0.3.3 update 432)

- For modders: docs/ARTWORK.md, the game's artwork and files catalogued: every kind of picture, model, font, sound
  and table, what it shows, where the game uses it, and the icons worth reusing for new features.

## WoWEngine-update-431 (round 431, v0.3.3 update 431)

- Colour vision is on Game Options, Colours now: a row steps through normal, red-blind, green-blind and blue-blind.
- The HD movies' download can be paused, resumed and cancelled, and carries on where it stopped (closing the
  launcher keeps what's come); the Mods page can offer "Download the HD movies" too, handing it to the launcher
  (from update 433 only when switched on).
- Presets says it plainly: everything WoW Engine adds is an option, off until you choose it.
- Menus and the battle map read the settings they use every frame once, until a setting changes.
- For modders: tools/check_formats.py writes the game's own files back and compares them (the five archives, the two
  start saves, every unit model); the technical notes the formats audit found out of date put right.

## WoWEngine-update-430 (round 430, v0.3.3 update 430)

- The launcher downloads WoWRevived's HD movies: Options, Install again or repair, "Download the HD movies" fetches
  the zip for your game's release (about 800 MB) with a bar, the size done, the speed and the time left, puts the
  movies in the game's FMV folders, then offers to remove the original movies they replace. The links are in
  HD-MOVIES.txt beside the launcher (filled in as the zips are published). WoWLauncher --get-hd-movies does the same.
- For modders: core/Zip reads .zip files (stored, deflated, Zip64), each file checked, none written outside its folder.

## WoWEngine-update-429 (round 429, v0.3.3 update 429)

- A save for the original game from inside WoW Engine, on every system: with the editor on, Escape, Save as a
  campaign, Save a copy for the original game writes the game in the original's form (groups larger than it holds
  split, every unit kept) into a "For the original" folder beside the game, to put beside Human.000 (as
  WoWEngine --convert-save does from the command line).

## WoWEngine-update-428 (round 428, v0.3.3 update 428)

- The guides read through against the game and put right: where Network Campaign is, the custom campaigns that ship
  (17, the 14 converted from WoWRevived among them) and their intro movies, the colour presets, Side swap and the
  other settings that are only in WoWRevived.ini (a new FAQ answer lists them), --convert-save's arguments, what's on
  by default on a fresh install, and new answers on reporting a problem and on the fog of war and building slopes.
- The launcher offers to remove the original .smk movies only where the HD .mp4 can play: always on Windows, and on
  Linux and macOS only with ffmpeg installed (without it the .smk is what plays).
- The launcher's guide list names the engine's own README for what it is: "Building WoW Engine".

## WoWEngine-update-427 (round 427, v0.3.3 update 427)

- WoWRevived's HD movies: extract the zip for your language into the game's folder (each .mp4 beside the .smk it
  replaces) and both executables play them; the launcher's Options, Install again or repair then offers to remove
  the original .smk movies they replace, saying how much space it frees (installing again puts them back).
- Dropped over an older install (WoWRevived's, or the original installer's): the launcher takes it over as it is,
  finding the game's language (language.txt, the game's own TEXT.ojd, or WoWRevived's credits picture) and keeping it
  in WoWRevived.ini, so the text, the manual and the engine's own words are right from the first start.
- WoWViewer checked: it builds with the round 425 change (its Map Editor and Save Editor buttons opening the
  engine's editors), its text editor as before.

## WoWEngine-update-426 (round 426, v0.3.3 update 426)

- A mod can bring its own colours: "hue humans = 180" and the like in its mod.txt (README-MODS.txt), used in every
  game and editor started with it on, so WoWViewer's Map Editor button opens the editors in any mod's colours.
- Every log now opens with the build and the settings not at their defaults, so a log sent with a report says what
  a fixer needs first.
- Getting ready for v0.3.3: the release's own notes for players (RELEASE-NOTES.md, at the top of the GitHub
  release), a last sweep of 48 battles clean, the release checklist brought up to date.

## WoWEngine-update-425 (round 425, v0.3.3 update 425)

- The original game started from the launcher is safe with the game's text again: the launcher no longer writes
  WoW Engine's own words into the shared TEXT.ojd (they'd have run past the original's table of 1333); the engine
  has them built in, in all five languages. The launcher puts the file right at its next start.
- Straight to the editors: WoWEngine --map-editor (or --earth-editor) opens the earth editor, the war map and battle
  map editors a step away, and --save-editor the save editor. WoWViewer's Map Editor and Save Editor buttons open
  them when WoWEngine is beside it.
- docs/FORMATS.md: every game file format, what's understood, what writes it, and how much room the original has.
- The guides brought up to date: the questions and answers (languages, manuals, the editors) and the multiplayer
  guide (what both players need to match).

## WoWEngine-update-424 (round 424, v0.3.3 update 424)

- Network matches: the two games now compare what they're made of before a match (the engine's update, the unit and
  computer player tables, the mods and loose folders in use, the texture packs' models) and refuse to start if they
  differ, saying which part, instead of going out of step later; the battle grid's size and the game's updates a
  second are the host's for both. (Engines from before this update can't join this one's matches.)
- Changing the language in the launcher and then installing again from that language's discs now replaces the
  speech, sounds and movies as it should (it could skip them, the install thinking the discs were its own); each
  disc's language is remembered once its copy has finished, so a cancelled copy is tried again in full.
- The installer and the launcher cope with folders named in any alphabet on Windows (the manual and guides open
  from them too), and a file in use is never left missing.
- The battle map draws faster: what's well off the screen isn't shaded or drawn.
- Seasonal touches, off by default ([Modern] "Seasonal touches" = 1 turns them on): on 25 December, by your own
  computer's date, two Santa hats on the main and pause menus and a line of Christmas cheer under them, the Humans'
  from the War Room and the Martians' from the Elders, in the game's language. docs/CALENDAR.md lists every day of
  the year (29 February too) with what it holds, made by tools/make_calendar.py from the one table of days.

## WoWEngine-update-423 (round 423, v0.3.3 update 423)

- How many pods the Martians get is an option now: [Tweak] "Pods" in WoWRevived.ini (the original's 8; 0 for none),
  beside "Pod Interval (hours)"; in a network game the host's.
- Getting ready for v0.3.3: the release packaged and checked end to end (the five languages' text, all three manuals,
  the guides), a German install given its manual by the launcher; every seed key of every kind of line checked to
  be explained, and every number in a hand-edited line kept to its range.

## WoWEngine-update-422 (round 422, v0.3.3 update 422)

- German and Spanish manuals: the printed ones were never scanned, so both are remade from the English scan, every
  page's text translated and set over it in the original's type (URW Bookman), the pictures and page numbers kept,
  the contents page's light text taken out of its picture and set again, the cover's badge reading DEUTSCH or
  ESPAÑOL. The game's own words are used for its units, buildings and menus. A German or Spanish install gets its
  manual (the launcher's Options, The manual), and changing the language in the launcher brings that language's
  manual too. They say in the PDF's details that they are remakes; a real scan, if anyone has one, still wanted.
  (The build-list diagrams on pages 40-41 keep their English labels for now.)
- Installing again from another language's discs now writes only the files that differ from the install's (compared
  byte for byte as they're read: the text, speech, sounds and movies the releases don't share); everything else is
  left as it was, and the launcher lists what changed (DAT\WoWLauncher-language.txt).
- For modders and translators: tools/manual (ocr.py, remake.py, README.md), the manual remakes' process written
  down to run for any language; the plans are plain JSON in manuals/<language>.

## WoWEngine-update-421 (round 421, v0.3.3 update 421)

- The launcher's Options, Language: the game's text in any of the five languages at once (WoWRevived's TEXT files are
  kept with the release now, not taken away after the install); for its speech, briefings and movies too, install
  again from that language's discs or images, which then writes every file of that release (only a same-language
  install again keeps the files it has).
- The German and Spanish manuals, remade from the English scan: a pilot page in both (TASKLIST C0h), the text
  recognised, translated and set over the scan in the original's type; the rest to come page by page.

## WoWEngine-update-420 (round 420, v0.3.3 update 420)

- A release extracted over an older install brings it up to date: the launcher sees the new update number, merges the
  game's text and files, and says so on its screen ("Updated to v0.3.3 (update 420, from update N)"); no disc needed.
- Options, Install again or repair (discs or images): installing over a game copies only what's missing, so a game
  installed from .iso images (no music) gains its music from the .bin/.cue images or the discs, nothing else copied
  again; the missing-music notice says so.
- The original game started from the launcher at a larger screen size gets its four screen backgrounds for that size
  (from dat\extra\<size>, copied into DAT, the disc's kept); WoW Engine takes them out again when it starts, by the
  launcher or by a shortcut, so each executable sees its own. WoWRevived.ini is shared safely by both.
- The manual for a German or Spanish install, whose printed manuals were never scanned: Options says so ("not scanned
  yet"), and choosing it explains, asks anyone with the printed manual to share a scan (Discord or a GitHub issue),
  and offers the English manual when it's installed.

## WoWEngine-update-419 (round 419, v0.3.3 update 419)

- The launcher's Options page: Patch notes (the release's PATCHNOTES.md, newest first, scrolled with the wheel, the
  arrow keys or Page Up / Page Down), The manual (the PDF the install laid out, in the install's language, opened in
  the system's PDF reader) and Guides and help (every guide the release carries, each a row: the questions and
  answers, skirmishes, multiplayer, the relay, custom campaigns, mods, overrides, texture packs, sounds, walk about,
  WoWRevived's engine limits and language packs, the folders' readmes, opened in the system's own viewer).
- The release carries ENGINE_LIMITS.md and LANGUAGE-PACK-TUTORIAL.md too.
- TASKLIST E7: skirmishes as a full RTS (both HQs on one map, four players or more, huge maps, the war map in real
  time for matches).

## WoWEngine-update-418 (round 418, v0.3.3 update 418)

- The version ships with its patch notes: the release has PATCHNOTES.md beside the programs; each entry's heading names
  its zip, round and version; WOWENGINE_UPDATE (the update number saves, records and matches carry) is the round's
  again, 418 (it had stayed at 370); a test keeps the newest entry, that number and SIEVE-UPDATES.md's newest row in
  step.
- The Windows build green again, WoWRevived's two DLLs built by the workflow for the first time (TASKLIST R2).
- TASKLIST C0: the launcher's patch notes and updater laid out (every version's notes, earlier versions to go back
  to, the versions mapped to their commits and tags).

## WoWEngine-update-417 (round 417)

- Fixed: the Windows build (MSVC) failed on the state space viewer's M_PI, which MSVC doesn't define; the Linux and
  macOS compilers do. Its own constant now.
- Every source file's standard headers included directly, the ones GCC's library brought in by chance and MSVC's
  might not (<algorithm>, <cctype>, <cstdio>, <iterator>): checked across the whole engine with a script.
- (Windows was last built at update 390: the runs since were each cancelled by the next push, so rounds 391-416 have
  their first Windows build with this one.)

## WoWEngine-update-416 (round 416)

- The launcher's original game: Start Human Game or Start Martian Game makes the disc marker the original reads
  (Human.cd or MARTIAN.cd) when WoWLauncher's install left it off, so the original starts as the side chosen.
- WoWRevived's DLLs (Smackw32, _inmm) take the language from WoWRevived.ini's [WoW Engine] "Language" too, as a
  WoWLauncher install has no language.txt: the original's movies' timing and its music's track names in the
  install's own language, not English.
- The original's network menu ([Main] "Enable Network Version"): a session picked leads to WoW Engine's Multiplayer
  menu instead of a "not rebuilt" screen (its DirectPlay sessions are replaced by the engine's matches).
- Clean-up before the release: the build's only two warnings gone (an unused function in wowdump, a copied loop
  variable in a test); the compiled Python caches no longer kept in the repository (.gitignore: __pycache__, *.pyc
  and the update zips); TASKLIST's finished items ticked (B1, C1, items 7 and 13), J1e noted (the original started
  right: the disc marker, its saves checked first, its screen).

## WoWEngine-update-415 (round 415)

- Fixed: a Multiverse earth left with its sectors to the seed came out with 2 sectors once its settings line was read
  again (the Skirmish menu kept, or the command line): "sectors=-1" was taken as the minimum; tested.
- Fixed: the engine's own words were in English, not the install's language, wherever TEXT.ojd didn't have them (a
  string added by an update before the launcher merged it in); now [WoW Engine] "Language"'s.
- Fixed: Modern Options' first row ran into the second column in French, German, Italian and Spanish, and Presets'
  last row past the menu's sides in English: both shortened, every language checked at 640 x 480.
- The bug sweeps: 40 battle seeds, 12 each of war map campaigns, Multiverse earths and civil war battles, all clean.
- TASKLIST: the release cut, what stands between now and the release (R1-R5).
- tools/check_config.py: the engine's words in English for every case; the editor turned on mid-game by its question
  (as round 393 made it), as a player does.

## WoWEngine-update-414 (round 414)

- Game Options, Colours, Your icon: the player picks an icon, the Icons folder's .ico files in turn, shown at the row's
  end ([Multiplayer] "Player icon", none by default). The Icons folder ships with WoW Engine's icon and WoWViewer's red
  one as the presets; any .ico put there (or in a mod's Icons) joins them.
- core/Ico: .ico read (1, 4, 8, 24, 32 bits, AND masks, PNG inside) and written (32 bits), tested.
- TASKLIST N1-N3: clan tags drawn over the templates and sent in lobbies, live battle maps beside the war map, the
  players-to-bots and difficulty-to-rank ratios in the state space.
- docs/METADATA.md: metadata on every map, earth, campaign and save, achievements, and the users' backup as state
  spaces, laid out for far later (after the release and the new trailer); leaderboards last of all.

## WoWEngine-update-413 (round 413)

- The original executable plays the disc's .smk movies: WoWRevived's Smackw32 hands any movie with no .mp4 to the
  disc's own Smacker library, which the Windows install keeps as smackw32_original.dll (from the disc's WinSys
  folder; the launcher keeps a root-level one the same way when it puts Smackw32 in). Built by the workflow, not yet
  tried on Windows.
- TASKLIST J1d: a third icon, WoWLauncher's own (the original WOWSTART.EXE's tripod and heat ray, or the player's).

## WoWEngine-update-412 (round 412)

- The Windows release carries WoWRevived's two DLLs for the original executable, Smackw32.dll and _inmm.dll, built
  by the workflow from WoWPatches (WoWPatches/CMakeLists.txt, 32-bit MSVC) beside WoW_patched.exe; the launcher's
  Options copies them into the game's folder each time the original is chosen, over a differing file of the same name
  (the disc's SMACKW32.DLL kept as .previous).
- TASKLIST: every parameter a setting and a state space (the guiding principle, round 412); P1, the red and green
  weed's density; J1a (the original's movies: Smackw32 plays the .mp4 files only), J1b (the original at larger
  screens), J1c (256 tripods in one group, loaded by the original).

## WoWEngine-update-411 (round 411)

- The battle map editor shows the sector's build sites from AI.ojd, where the computer player builds: the Humans'
  blue, the Martians' red, the one under the mouse named; I hides and shows them (rebindable).
- TASKLIST O6-O9 (the real world as an earth, pods by continent, real weather for the Humans, room for any war map
  display) and V9 (flythroughs: the camera roaming a battle, for replays, the demos and real battles).

## WoWEngine-update-410 (round 410)

- The battle map editor's clone brush: Shift+C picks up the ground under the mouse (a road, a field, a square), C lays
  it down where the mouse is, from the map's own painting; kept with the sector's save, Ctrl+Z undoes it, rebindable
  on the Keys screen. A road laid across a park in London and found there again on coming back.
- Campaign Options' earth line says "computer: 0" in the editor's hotseat.
- TASKLIST O1-O5: the original maps' markers (AI sites, path nodes), the original earth and war map pictures matched
  by the generator, the Martian map's weather; TRAILER.md: every language in turn, and the discs it needs.

## WoWEngine-update-409 (round 409)

- Original or Custom, said in play: a made earth's saves read "Custom:" in red on its Load menu; Campaign Options,
  Battle Options and a skirmish's result have a line under the heading, "Custom: 12 sectors, players: 1, computer: 1"
  in red or "Original: 30 sectors, ..." (only with WoW Engine's options on, so the original game's menus are as
  they were).
- STATESPACE.md "Where it goes infinite": the bounded dimensions' finite totals beside the open ones (animations,
  factions, mods, colours), each of which makes the count infinite; said in the README beside both numbers, and the
  ∞ rows planned for every chart (TASKLIST V8).

## WoWEngine-update-408 (round 408)

- CivilWar.txt's `remove = sector type [count]` and `add = sector player|other type [count]`: a civil war's start
  changed object by object (the copies cloned from the start file's own); tested.
- The war map Build List's finishing time ("00am 1 Oct") stays inside its queue panel, no longer clipped or drawn over
  the list's frame.
- Made coastal battle maps always have sea an Ironclad fits in: the few seeds whose noise left only ponds (about 4 in
  100) get more sea, every other map unchanged; tested. A boat on a map with no water at all is logged ("BOAT ON DRY
  LAND").
- TASKLIST S1-S4: sea and air units where they belong.
- TASKLIST U1 and U2: one page to set up any kind of game (wowrelay matches included), and menus a mod can lay out.

## WoWEngine-update-407 (round 407)

- WoWEngine/README.md (the readme the release carries) ends with one line to other projects: mapping a game as a graph
  of switches, an invitation to share notes.
- TASKLIST: the tree of changes with the airship fix as its example (reproduced or simulated, said in its metadata);
  the sector maps' size as a seed scale (E6, with X9).

## WoWEngine-update-406 (round 406)

- `[Modern] "Units to a built group"`: a factory's new groups that many battle units (1-256; 0, the default, the type's
  own; never in a network game). Built and tested in the suite, not yet played through in a game.
- The state space viewer: G (or Right) the next chart, Shift+G (or Left) the one before; each side keeps its own look.
- TASKLIST: E6 (scales: map sizes, built groups, forces, groups joining); Q2 waits on E2; Q11 in the code already.

## WoWEngine-update-405 (round 405)

- `[Modern] "Sound borders scaled"`: all four sides of the sound borders scaled on a larger screen (the original
  scales two; ODDITIES.md).
- The save editor's most for the kinds the original fields one at a time (handling and digging machines among them):
  `[Editor] "Most to a group of singles"`, 4; the rest 8.
- A Linux release has WoWEngine.desktop beside the programs, a launcher that finds its own folder.
- Releases from the builds: "Run workflow" with "release" ticked makes a draft GitHub release of the three builds and
  the patch notes, named for CMakeLists.txt's version and refused if that version has one; only Windows' carries
  WoW_patched.exe.
- TASKLIST: Q1, Q4, Q6, Q10 and 17a done; LENS.md "Projects unite".

## WoWEngine-update-404 (round 404)

- The war map editor's sea and land brush: W paints sea where the mouse is, Shift+W land, a fiftieth of the earth
  across; kept in the seed line (`paint=`), a painted lake kept as a lake, a painted island kept however small;
  rebindable on the Keys screen; explained in This seed, explained; tested.
- The state space viewer's caption moved up, inside its frame on both sides (the Martians' letters are larger).
- LENS.md "A campaign made in an instant, for both games" (TASKLIST B7).
- TRAILER.md: the owner's title card. TASKLIST: every layer of fixes counted and switched in the editors and WoWViewer.

## WoWEngine-update-403 (round 403)

- The state space viewer's charts: the shape, the bars, the pie (two rings, the original's inside), the lines, and
  WoW Engine's gain (its digits over the original's as bars, the original's line over them); its row steps through
  them.
- The viewer drawn over the menu's own artwork, darkened as the menus' plates are, a thin frame round it.
- The viewer's frame and grid in each side's tint, its words in the menus' own text colour (checked on both sides).
- `[Modern] "Colour vision"`: the whole picture corrected for protanopia, deuteranopia or tritanopia.
- TASKLIST: accessibility (AX1-AX3), the compatibility layers' tree, V7 (the battle described before it's fought), V8
  (charts without end).
- This file: the patch notes, an entry a zip.

## WoWEngine-update-402 (round 402)

- The state space viewer in the game: Game Options' row that reads only 10^218562 opens it; the shape and the bars.
- docs/DISCORD-DECEMBER.md: every update since the last Discord note, ready to paste.

## WoWEngine-update-401 (round 401)

- The demo battle sometimes shows a random dimension of the state space instead of its numbers line.
- docs/statespace/bars.svg: the second chart, each dimension's two counts as bars by subject.
- LENS.md "The finest tip": the seven .raw images (shadow mask, beam atlases, war map arrows) and the effects in
  OBJ.ojd mapped; the owner's words on the effects system kept; TASKLIST F7.

## WoWEngine-update-400 (round 400)

- The demo battle: `[Modern] "Demo battle after"` minutes idle on the menus, a computer-against-computer battle
  skirmish (attack 600%, garrison 30%, a fortress), Human and Martian sides in turn (`"Demo battle side"`), its
  settings a line of skirmish keys (`"Demo battle settings"`), in the editors only with `"Demo battle in editors"`;
  any key or click back, the choices and side restored.

## WoWEngine-update-399 (round 399)

- The launcher's Options page: on Windows, Play with WoW Engine or the original game (WoWRevived's WoW_patched.exe,
  packaged in resources/original for the Windows release, copied into the game's folder when chosen).
- LENS.md "One ini for both executables": the old registry settings, now ini lines both read, to be probed.

## WoWEngine-update-398 (round 398)

- The earth and save editors go back to where they were opened from.
- Auto Resolve says on the war map who took the sector.
- Presets, Clean up the kept copies (every .previous file, a second click).
- `[Modern] "12 o'clock"`: noon and midnight as 12 on the war map's finishing times.
- TASKLIST's quick wins (Q1-Q12), from a reading of every doc.

## WoWEngine-update-397 (round 397)

- The state space as exact factors; `wowdump --statespace-factors`; tools/statespace_chart.py writes both numbers out
  in full (docs/statespace/original.txt and engine.txt) and draws the radar chart in the README.

## WoWEngine-update-396 (round 396)

- The battle map editor's U places finished buildings of either side too.
- TRAILER.md's next trailer's shots; TASKLIST A6 (road and sea brushes), I2 (bug sweeps), I3 (the trailer after the
  release).

## WoWEngine-update-395 (round 395)

- The battle map editor's U: a unit of either faction placed for the side being ordered (a Martian unit as the
  Humans' own), kept on the war map.
- The save editor's paging rows named for what they page.
- LENS.md "Three lenses"; TASKLIST F4-F6.

## WoWEngine-update-394 (round 394)

- The earth editor's This seed, explained: a seed line key by key, in the game's language, red where it passes the
  original's limits (core/SeedKeys.h, tested).
- The save editor leaves out the Railway Platform and marks the Matter Transfer Station red (LENS.md "The tip").
- TASKLIST: the guiding principle, railways at the end (K), the updater early (C0), language packs, the .ojd research.

## WoWEngine-update-393 (round 393)

- TASKLIST's order of work, every open item in one list.
- The editor asks before turning on mid-game; every edit undone one at a time (up to 200).
- Undo and reset in every editor: the earth editor's R, N and Backspace; the battle map editor's Ctrl+Z and Ctrl+R.
- Translate to the new format: the original's earth as a made one (`shape=original`).

## WoWEngine-update-392 (round 392)

- The war map editor: F over a border bends it along the earth's fractal (Shift+F none).
- TASKLIST 29a-29b: units and build lists across the sides, mods packaged and shared, a leaderboard.

## WoWEngine-update-391 (round 392)

- The war map editor: E over a border roughens it, Shift+E smooths it.
- TASKLIST Phase 8: the original executable driven too, last; 38a, the HD videos downloaded by the launcher.

## WoWEngine-update-390 (round 391)

- LENS.md "In theory": an injection DLL giving the original executable a middle-man menu page.

## WoWEngine-update-389 (round 390)

- A fresh install starts as the original game only; turning the modern options on returns to a refreshed main menu.
- The state space banner in the README, kept to the count by a test.
- One border's own roughness in the seed line (`edges=`).
