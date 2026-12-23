# Procedural battle maps that match the war map (round 639 plan)

The owner (round 639): "lay out a long and detailed plan to making accurate battlemap procedural generation so that
with the multiverse we have another default toggle option that allows the warmap and battlemap to generate to match
and look alike, but also have fully procedural battlemaps versus what we have now which is a remix of the original
maps, which can be carried forward as that toggle, but procedural would be default."

This is the plan. Round 640 built a first, playable pass through most of it, round 641 its settlements and bridges (section 4a: what's done, what's a
stand-in, what's next). It builds on docs/MAPGEN.md (round 613): the measurements of the 30
original maps (section 1), what today's maker does (section 2), the gaps G1-G14 (section 3), and the 13-step outline
(section 4), whose step 1 is done. This file turns that outline into phases with settings, files, checks and an
order, and adds the half MAPGEN.md doesn't cover: **one earth, two views**, so a sector's battle map and its patch of
the war map are made from the same layers and look like the same place.

## 1. What the owner asked for, as settings

Three choices for a Multiverse earth's battle maps, on one row:

| Row choice | Seed line | What it is | Default |
|---|---|---|---|
| **Procedural** | `lands=5` | Every battle map made from the seed alone: heights, water, ground classes, painting, roads, rails, towns, trees, mini-maps, AI sites, entry points. Nothing taken from the 30 original maps. | **Yes** (the menus' new default for a Multiverse earth) |
| **Remixed** | `lands=1`-`4` | Today's maker, kept as it is: an original sector's map borrowed and re-made (new hills, the original's painting draped, its towns moved or copied). Its own sub-choices stay as today's values 1-4. | No (kept as the toggle) |
| **Original** | `lands=0` | The borrowed original map unchanged. | No |

A second row, only with Procedural:

| Row choice | Seed line | What it is | Default |
|---|---|---|---|
| **Match the war map: On** | `landmatch=1` (or absent) | Each battle map is cut from the earth's own layers: its coast, hills, rivers, roads, railways and towns are where the war map shows them; a river or road leaving one sector's map comes in on the neighbour's at the same place. The war map is painted from the same layers. | **Yes** |
| **Match the war map: Off** | `landmatch=0` | Each battle map is procedural but free: made from the sector's seed, only keeping what the game needs to agree with the war map (sea or no sea, which edges the neighbours come in by, a home's size). Quicker, more varied, no cross-sector agreement. | No |

Rules this follows (standing rules of the project):

- **The seed line holds it**, so a game is made again the same from its line, nothing more to save (as `lands=` since
  round 373). No SettingsTable rows in [Main], [Tweak] or [Debug]; the replay fingerprint isn't touched.
- **Old lines don't change.** A line without `lands=` still means the original's maps (round 613's decision). Only the
  menus' *new* games get `lands=5 landmatch=1` written. A save made with `lands=4` keeps fighting on remixed maps.
- **A generator version in the line**, `mapgen=1`: written whenever `lands=5` is. Every later change to the
  generator that alters a map raises it, and the code keeps the old versions' rules (or at least refuses to give a
  saved game a different map than it had: see phase 15). Without this, improving the generator would move every
  saved game's hills under its buildings.
- **The original campaign is untouched.** The plain Human and Martian campaigns keep the disc maps. Procedural maps
  are for Multiverse earths, including the original-shaped earth (`shape=1`), the drawn earths and the real earths.
- **Nothing is downloaded.** Everything is made from the seed and, where a phase says so, measured from the player's
  own installed game files at run time.
- **Menus fit 640 x 480** in all five languages; rows on the Skirmish menu (Multiverse), the earth editor and the
  demo battles' page.

## 2. The idea: one earth, two views

Today a Multiverse earth has a war map made from its seed (`warmap/Generate.cpp`: the sector map, the relief, the
borders, links and names) and battle maps borrowed from the original 30 (`warmap::LandOf`). The two never agree: a
coastal sector on the war map can fight on an inland valley, and the hills on the war map mean nothing on the
battle map.

The plan makes **earth layers** the single source both are drawn from:

```
seed + earth settings
        |
        v
  Earth layers (war map scale, ~1 px = 1-2 battle cells)
    relief . sea and coast . rivers and lakes . land cover
    settlements . roads . railways . bridges . resources
        |                                   |
        v                                   v
  War map picture (EarthPaint)      Sector frame (per sector)
  painted from the layers            the layers cut out, scaled up
                                             |
                                             v
                                    Battle map layers (cell scale)
                                    heights . water . classes .
                                    roads . rails . towns . trees
                                             |
                                             v
                                    Game files as the originals':
                                    CLS (heights, patches) . ATM .
                                    NSB scenery . HMIN/MMIN mini-maps .
                                    AI sites . entry points
```

Two consequences shape everything below:

1. **Detail is added, never contradicted.** The battle map adds what the war map is too coarse to show (a hedge, a
   ford, a lane), but when shrunk back to war map scale it must give the war map's own picture again: the same
   coast, the same high ground, the same river crossings. Phase 1 defines the measure of that.
2. **Neighbours agree at their border.** The layers are continuous over the whole earth, so the strip either side of
   a border is made from the same data on both sectors' maps. A road that leaves sector 7 at its east edge comes in
   on sector 8's west edge at the matching place.

With `landmatch=0` the earth layers are skipped for the battle maps: each sector's frame is filled from its own
sub-seed, keeping only the sea side, the neighbour directions and the home flag.

## 3. Where it fits in the code today

- `src/warmap/Generate.cpp` / `Generate.h`: the earth (`Geography`: `sectorMap`, `relief`, `labels`, `points`,
  borders, links, homes). New layers go into `Geography` beside `relief`.
- `src/warmap/EarthPaint.cpp`: the war map picture from the relief, in the side's own palette indices. It will paint
  the new layers too.
- `src/core/LandMaker.cpp` / `.h` (1,470 lines): heights, `MatchHeights`, `LimitSlopes`, `FitDrawable`,
  `JoinLand`, `EaseShores`, `WriteCls` / `WriteClsAligned` / `WriteClsDraped`, `MakeMiniMap`, `KeepScenery`,
  `PlanTownMoves`, `LayStrip`. Most of the back end is reused; the procedural front end is new.
- `src/core/Package.cpp` (`package::MakeSector`): today's remix pipeline. It stays as the Remixed choice. The
  procedural pipeline is a sibling, `package::MakeProcedural`.
- `src/frontend/FrontEnd.cpp` `BuildBattleMap` (around lines 3680-3860): picks the pipeline by `lands=`.
- `src/core/Railways.*`, `src/core/Station.*`: railway trace, plan, stations.
- `src/core/Scenery.*`: the .nsb format, tree circles.
- `src/core/Deployment.cpp` `deploy::EntryPoint`: entry points (the exe's table today).
- `src/frontend/FrontEnd.cpp` `ReadAi` / `ByLand` (~1840) and `SetSectorLand` (~2155), `src/warmap/Production.cpp`
  `SiteRoom` (~633), `src/warmap/WarMapAi.cpp` `AiPlaceAtSite` (~614): the AI's build sites.
- `src/core/Skirmish.*` and `SeedKeys.h`: the seed line keys (`lands` is clamped 0-4 today).
- `tools/wowdump`: the measuring and drawing commands (`--earth`, `--landgen`, `--terrain`, `--package`).

## 4. The phases

Each phase lists **what** it makes, **where**, **how it's checked** and **what it leaves**. Every phase ends with a
playable state: until a layer is made, the procedural pipeline uses a plain stand-in for it, never the original
maps. Rough size is in rounds (one round = one update zip).

### Phase 0. The toggle, the line and the stand-in pipeline (1 round)

- `lands=5`, `landmatch=`, `mapgen=` in `Skirmish.h/.cpp`, `SeedKeys.h` (five languages), `EarthOf`.
- `package::MakeProcedural(settings, sector, frame)`: the pipeline's skeleton, every stage a function that later
  phases fill. Its first stand-in: heights from today's `MakeLand` noise, water nowhere, classes 4/5, painting a
  flat class colour per class, no scenery, the borrowed map's sites and entry points. Playable, ugly, honest.
- `BuildBattleMap` chooses `MakeSector` (1-4) or `MakeProcedural` (5).
- Menus: the Multiverse Skirmish menu's Battle maps row reads Procedural / Remixed / Original; Remixed's sub-choice
  (scenery, towns moved, villages) on the row under it as today; "Match the war map" under Procedural. The earth
  editor's row likewise. New games written with `lands=5 landmatch=1 mapgen=1`.
- README section 15 says it's in and experimental while the phases land; DECISIONS quotes the owner.
- **Checked**: a Multiverse game started from the menu has the three keys in its line; a line without `lands=`
  still borrows; full.sh and the configuration cases (a new case for `lands=5`).
- **Leaves**: everything that makes it look right.

### Phase 1. Measuring: the originals' rules as numbers (2 rounds)

Nothing can be called accurate without targets. MAPGEN.md has the first measurements; this phase makes them a
tool that every later phase reports against.

- `wowdump --mapgen-survey <game> <out>`: over the 30 originals (read from the player's install), writes one text
  file of targets:
  - classes: cell share per class; connected-component size distribution per class (fields, crag clusters, grass
    blobs); the 16 x 16 adjacency matrix (how often each class borders each other); per-class mean slope;
  - water: depth-band widths (class 1/2/3 by distance from the shore), river widths and sinuosity, lake sizes, shore
    band (12/13) widths;
  - roads: class 10 width, share of cells, junction degree, gradient; railways: class 11 width, curvature, gradient;
  - painting: per class the plain texel and its share, the texel histogram, the plain-texel-by-border-distance curve
    (0-64 px), 3 x 3 uniform share;
  - patches: diagonal split ratio and the larger-difference rule (MAPGEN 1.2: 2:1, 86%), hang corners, patch reuse;
  - towns and scenery: CATALOGUE.md's columns (buildings, lamps, spacings), tree circles per grass cell and their
    spacing, sound markers per feature;
  - AI sites: per role, distance to road, to water, to the other side's entries; flatness under them.
- `wowdump --mapgen-check <game> <seed> [sectors]`: makes the procedural maps of an earth and scores each against
  the survey: a line a sector, one number a measure, with a pass band. Run by `check_formats.py`'s way in full.sh
  once phase 4 lands (a fixed seed, a few sectors, so the check stays quick).
- **The original's own war map against its battle maps**: for the 30 original sectors, how far their battle map
  agrees with the original war map's relief and coast (water share, the coast's side, the high ground's side). This
  says how close "look alike" must be to be as good as the original game's own.
- **The match measure** (for `landmatch=1`): a battle map shrunk to war map scale against the war map's slice:
  - the coastline's mean distance (in war map pixels);
  - relief correlation;
  - each river and road crossing of the frame's edge within N cells of where the earth layer has it;
  - the neighbour's map agreeing across each shared border.
- **Checked**: the survey's numbers match MAPGEN.md's where both measured (class counts, diagonals).

### Phase 2. Earth layers on the war map (3 rounds)

The war map gets the layers both views are drawn from. All in integer hashing and `+ - * /` and `sqrt` on doubles,
as `GenerateEarth` already is, so every machine makes the same earth.

- **Relief** (exists): kept; a second, finer octave stored at the same resolution for battle-scale use.
- **Sea and coast** (exists as the land mask): kept; the coast's distance field added (for depth bands).
- **Rivers and lakes** (new): flow directions down the relief, accumulation, rivers where flow passes a threshold
  (widths growing downstream), lakes filled in basins, mouths at the coast; stored as polylines with a width per
  point. Rivers avoid running along borders (a border river would put half a river on each map; allowed but rare).
- **Land cover** (new): per pixel a cover kind from height, slope, wetness (distance to water), and a noise: grass,
  fields, heath, rough ground, rock, marsh, woodland density. The kinds map to the battle map's classes in phase 6.
- **Settlements** (new): a town or village list (place, size, kind: city, town, village, farmstead). Each home
  sector gets its capital (a city for the Humans' home); size by flatness, water and the sector's pull.
- **Roads** (new): a graph joining the settlements: inside a sector, the nearest neighbours; between sectors, along
  each land link (the link's crossing point is the road's border crossing, so the war map's own route and the road
  agree); A* over slope and water cost; river crossings become bridges.
- **Railways** (exists as `rails=`, `railways::Linked`): moved onto this graph: between towns along links, gradient
  limited, bridges over water.
- **Bridges**: every road or rail crossing of a river or narrow sea, with its kind (country, city, railway).
- **The war map picture** (`EarthPaint`): rivers, lakes, towns, roads and railways painted in the side's own
  indices, as fine lines and dots at the war map's scale (the original war map shows rivers and towns only lightly;
  phase 1's look at the original war map sets how strongly). A row "Details on the war map: On/Off" (default On
  with procedural maps) in the earth editor.
- **Checked**: two runs of an earth give byte-equal layers; `wowdump --earth` draws the layers; every settlement is
  joined; no road runs into the sea; the original-shaped earth (`shape=1`) gets rivers where Britain's are, roughly
  (an eye check against the original war map).
- **Leaves**: battle maps don't use the layers yet.

### Phase 3. The sector frame (2 rounds)

A war map sector is an irregular shape; a battle map is a rectangle (in world units, drawn isometric). The frame is
the link between them.

- **Size**: from the sector's land area, as `mapscale=1` does today, within the original's limits (101-301 x
  176-351 vertices) and the patch limit (65,535: estimated before painting, the size cut if it would go over).
- **Placement**: the frame covers the sector's bounding box plus a margin (land beyond the border is shown and can
  be fought on, as the originals show it). The war map's north is the battle map's top (screen up, world -y).
- **Scale**: world units per war map pixel, kept in `Setup` with the mapping both ways, so phase 12's mini-map and
  every later stage use one function.
- **Entry points**: for each neighbour, the point on the frame's edge nearest where the land link crosses the
  border (the road's crossing, phase 2), moved to dry, joined ground; boats at the nearest sea edge; fliers anywhere
  on that side. These replace the exe's table for procedural maps (`deploy::EntryPoint` given a table per map).
- **The start view**: over the defender's base, as today.
- **landmatch=0**: the frame's size and entry sides from the sector alone; no layers cut.
- **Checked**: every entry point on dry land joined to the map's main land piece (or sea for boats); a test for the
  mapping (a point there and back within a cell); the frame's patch estimate under the limit on the largest sector.

### Phase 4. Heights (3 rounds)

- **Base**: the earth's relief in the frame, scaled up smoothly (bicubic), water level 0 at the coast.
- **Detail**: noise at battle scale (ridged for hills, a domain warp so ridges wander, a calmer noise on low
  ground), its amplitude by land cover (rock and heath rougher, fields and towns calm). It is high-passed, so it
  never changes the war-map-scale shape (the match measure's relief correlation).
- **Scale**: the CLS height scale (0x2C, 0.27-1.85 on the originals) chosen from the frame's relief range, so steep
  sectors look steep; heights masked to 0xF8 as the originals'.
- **Reused**: `LimitSlopes` (OBJ.ojd record 11's slope limit), `FitDrawable` (no cell over 127 rows),
  `JoinLand` (no stranded pockets), `MatchHeights` as an option (the original's height distribution).
- **Flat where it must be**: town sites, AI base sites, entry points and station sites flattened (phase 8 and 11
  mark them first; heights are made again after).
- **Checked**: the survey's slope histogram per class; no undrawable cell; one land piece (or joined by sea);
  relief correlation with the war map over the frame.

### Phase 5. Water (3 rounds)

- **Sea**: the earth's coast in the frame, detailed at cell scale by noise but kept within a few cells of the war
  map's coastline; depth bands 1/2/3 by distance from shore at the measured widths.
- **Rivers**: the earth's rivers that cross the frame, entering and leaving at the same points as on the neighbours'
  maps; widened to their width at cell scale, deep middle (class 2/3) and shallow edges (class 3), banks 13; small
  streams from flow at cell scale where the earth has none (class 3, fordable).
- **Lakes**: the earth's lakes; small ponds from cell-scale basins.
- **Shores**: beach 12 on gentle sea shores, mud and reeds 13 round lakes and slow rivers (measured shares).
- **Fords and crossings**: where a road meets a river with no bridge, a shallow ford (class 3) as the originals
  have.
- **Boats**: the largest sea square (`LargestSeaSquare`) checked against the Ironclads' needs; a coastal sector
  whose frame has too little sea grows its frame seaward.
- **Checked**: depth-band widths, river width and sinuosity, water share by sector kind against the survey; every
  river crossing the frame matches the neighbour's map (the match measure).

### Phase 6. Ground classes (2 rounds)

MAPGEN step 2, driven by the earth's land cover:

- fields 6 and 14 as rectangles aligned to the nearest road (sizes and angles from the survey's components);
- grass 4, 5 and 15 by noise at the measured blob scale; brown 7;
- crags 9 on the steepest and highest ground, impassable 8 on sheer rock and under building plots (phase 8 marks
  them);
- roads 10 and railways 11 from phase 7, shores 12 and 13 from phase 5;
- the slope nibble from the corners (`SlopeNibble`, as now).
- **Checked**: class shares, component sizes and the adjacency matrix against the survey (a pass band each); move
  class costs (OBJ.ojd record 10) as the originals' (roads cheapest, crags dear, shallows only for the classes that
  wade).

### Phase 7. Roads, railways and bridges at battle scale (3 rounds)

- **Through roads**: the earth's roads in the frame, entering and leaving where the neighbours' do; routed at cell
  scale by A* over slope and class cost; 2-3 cells of class 10 (the survey's width).
- **Local roads**: lanes joining farms and villages to the through roads; town streets come in phase 8.
- **Railways**: the earth's lines, 5-6 cells of class 11 (Railways.h), gradient limited, gentle curves; level
  crossings where they meet a road (class 10 over 11, painted as the originals' crossings); stations by
  `core/Station`'s rules where a line passes a town.
- **Bridges**: country (445), city and railway (447) bridges as scenery with their two ends, over every water
  crossing; the "Bridges stay broken" option works on them as on the originals'.
- **Checked**: `railways::Trace` finds every laid line (count, length); every town reachable by road; road and
  track gradients within the survey's; a bridge at every water crossing; the neighbour's map agrees at each border.

### Phase 8. Towns, villages and farms (3 rounds)

- **A town grammar**: a street grid of class 10 bent to the ground; terraces and houses facing the streets at the
  measured spacing (CATALOGUE.md: houses about 2.7-5 cells apart); street lamps about every 6 cells; a square or a
  church at the middle; the building types by the region's style (CATALOGUE.md groups the originals' kinds).
- **Sizes from the earth**: city for a capital (London-like: dense, many streets), towns, villages of 15+
  buildings, lone farms with fields round them.
- **Class 8 under footprints**, flat ground under them (phase 4 flattens first).
- **Key buildings**: a home sector's command building site, and the rule of round 625 (a capital's map blocks a
  Command Post) given by a flag on the frame, not by the map's number.
- **Checked**: CATALOGUE.md's columns per town size against the originals'; no building on water or crag; streets
  joined to the through roads.

### Phase 9. Painting (4 rounds; the hardest)

MAPGEN.md section 0 found the ground is stored pixels, but pixels made from the class map by simple rules. This
phase paints by those rules.

- **Plain fills**: each class's plain texel (the survey's mode: water 202 or 198, grass 9 / 103 / 16, ...), chosen
  per map from the measured variants so maps differ as the originals do.
- **Borders**: the original's stochastic blend about 3 cells wide, by the measured plain-texel-by-distance curve,
  modulated by a noise so it isn't a straight band.
- **Speckled classes** (roads 10, rail bed 11, crags 9, mud 13, fields 6): texels drawn from the class's measured
  histogram with the measured neighbour statistics (a small Markov model per class, fitted by phase 1's survey and
  kept in the code as tables of numbers, not pictures). Field furrows along the field's angle; rail sleepers across
  the track; town paving in its pattern.
- **An optional higher fidelity**, "Painting: from your disc's maps": the class's look synthesised from small
  samples of the player's own installed maps at run time (texture synthesis from exemplars). Nothing is copied
  whole and nothing is shipped; off by default until it's measured better than the statistical painting.
- **The original's patch geometry**: each cell split on the larger-difference diagonal (MAPGEN step 5), hang
  corners as the original's; `WriteCls` taught both splits.
- **Patch budget**: flat areas painted with the plain texel only, so their patches are shared; the count kept under
  65,535 (the size cut by phase 3 if not).
- **Checked**: the survey's per-class texel histogram distance, the border curve, the 3 x 3 uniform share, the
  diagonal ratio; pictures side by side (`wowdump --terrain`) at hours 6, 12 and 20, Human and Martian held, beside
  an original of the same kind; the owner's eye is the last check.

### Phase 10. Scenery (2 rounds)

- **Trees**: tree circles on grass and heath by the land cover's woodland density (the survey's circles per cell
  and spacing); woods as clusters, hedgerow lines of lone trees along field edges where the originals have them
  (measured first).
- **Lamps, fences, walls** in towns (phase 8).
- **Sound markers** by feature: sea on the coast, river and brook along water, wind on high ground, fields, city,
  factory and docks with towns.
- **The .nsb rules**: written in the order the game's rand() expects (Scenery.h), tree circles with their seeds.
- **Checked**: per-map counts and spacings against CATALOGUE.md; no tree on a road, rail, water or building.

### Phase 11. AI build sites, deposits and the computer player (3 rounds)

MAPGEN step 10 and gap G11.

- **Sites by role**: each side's site plan made from the roles in AI.ojd (command building, factories, resource
  buildings, defences, boat yards, fences): command and factories on the largest flat buildable ground near a road
  and away from the other side's entries; defences on the approaches between the entry points and the base; boat
  yards on the shore; fences round the base's edge. Each site must pass `PostOk` / `CanBuildAt` on the **made** map.
- **The war map's checks on the made map**: `SetSectorLand` and `SiteRoom` given the procedural map's landscape,
  not a borrowed one.
- **Entry points** from phase 3; the start view.
- **Checked**:
  - every site buildable (target 100%; the originals are 75%);
  - the arena (`--arena`, the AI on both sides) on a spread of procedural sectors (coastal, inland, home, small,
    large), six seeds each, against the same forces on original maps: no unit that never moves, decided battles in
    a similar share, the AI building its base.

### Phase 12. Mini-maps (1 round)

- Human (HMIN) and Martian (MMIN) mini-maps drawn from the class map, each class's colour sampled from the
  originals' mini-maps (phase 1), towns and roads drawn as the originals draw them.
- **Checked**: per-class colour against the originals'; the mini-map's clicks land where they should (the frame's
  mapping).

### Phase 13. Editors and packaging (2 rounds)

- **The earth editor**: the rows from phase 0; a double click on a sector shows its procedural battle map (as round
  565's for remixed maps); "Make this sector again" with a sub-seed (written as `sectorseed=N:S` so the line keeps
  it).
- **The battle map editor** works on procedural maps as on any: ground edits kept as `.groundNN`, scenery as
  `.sceneryNN`.
- **Dump as a mod** and `--package` for WoW.exe: procedural maps written within the original's limits (patch
  count, file sizes; the red notice where they're passed).

### Phase 14. Speed, threads and caching (1 round)

- A map made behind the Briefing on a thread of its own, as today; target under two seconds for the largest frame
  on a modest PC (measured on the build machine; the log says how long).
- The earth layers made once a game and kept in memory; a sector's map made when it's first fought on and kept for
  the session.
- Optional cache on disk (SaveGame\<save>.maps\, keyed by line and `mapgen=`), deleted with the save; off if the
  made time is short enough.

### Phase 15. Determinism, network, replays, versions (1 round)

- Two runs, and the Windows, macOS and Linux builds, give byte-equal CLS, ATM and NSB for the same line (a test in
  full.sh's way: a hash of each for a fixed seed, checked on every platform build).
- A network match's machines compare their maps' hashes before the battle starts; a difference stops it with a
  message, never a silent desync.
- Replays carry the line (they do), so `mapgen=` replays the map it was played on.
- `mapgen=`: the generator's rules frozen per version. When a later round changes a map's look, it raises the
  number, and a saved game's line keeps its old number and its old maps (or, where keeping old code isn't sensible,
  the save is told once that its maps were renewed, a decision for the owner when it first comes up).

### Phase 16. Making it the default (1 round)

- Before the switch, all of these pass:
  - the survey's checks on 5 earths x every sector x both sides' looks;
  - the match measure;
  - the arena;
  - determinism on all three platforms;
  - the owner's eye on a gallery (`wowdump` pictures of a dozen sectors beside originals of their kind).
- The Multiverse menus' default becomes `lands=5 landmatch=1`; Remixed and Original stay on the row.
- README section 15, the release notes, DECISIONS (quoting the owner), TESTING lines for players.

### Later (not in this plan's count)

- Mars (TASKLIST M1): the same pipeline with no water, red rock covers, Martian structures.
- Larger-than-original maps for every sector by default once the patch budget allows.
- Seasons and weather on the ground's painting (snow cover as a class look).

## 4a. Progress

**Round 640** (the owner: "lay out a long task list and work through as many phases as you can"). `lands=5` plays:
a Multiverse earth's battles, a battle skirmish's (`kind=battle ... lands=5`) and the arena's, on maps made wholly
from the seed. In `core/ProcMap.h/.cpp`; `tools/wowdump.cpp` has `--mapgen-survey`, `--mapgen-paint`, `--mapgen-make`
and `--mapgen-earth` to look at them without playing.

**Round 641** (the owner: "keep going with the next phases, villages and roads, buildings could all be procedurally
done rather than copied from the originals"). `mapgen=2`: the settlements, their streets, buildings and lamps, the
landmarks and the bridges, all laid out by rules from the seed; nothing is copied from the originals' towns. The
footprints and spacings come from `wowdump --mapgen-buildings` (each building type's model radius, how far the
originals stand it from a road and from its nearest neighbour; section 4b). A line with `mapgen=1` makes round 640's
map, without them.

**Round 642** (the owner: "work through each one bye one until done"). `mapgen=3`: the ways in and sites kept on the
main land (a headland of coast round each, then a neck nine vertices wide where still apart), the railways of a
made earth known to the generator (kept clear, a Railway bridge or an embankment over water), docks by coastal
towns. Walls and fences are left out: the originals place none as scenery (`docs/MAPGEN.md`: only as the AI's
defence sites). `mapgen=2` still makes round 641's maps byte for byte.

**Round 643** (the owner: "yes move on to the procedural work next finish it up"). `wowdump --mapgen-check <game>
<earth seed> <sectors>` measures the 30 originals and an earth's made maps side by side (`procmap::MeasureMap`):
water, grass, fields, rock, roads and shore as shares of the map; trees and buildings to 1,000 dry cells; the main
land's share of the dry land; the mean slope; and the share of the computer player's build sites (AI.ojd) a
building fits on by `Landscape::CanBuildAt`. On 0x4F2A91C3 (12 sectors) every ground and woods measure is inside the
originals' range (the averages, originals/made: water 23.8/21.6, grass 51.7/62.2, fields 9.4/9.4, rock 3.6/2.2,
roads 3.8/2.4, shore 3.8/2.2, slope 1.9/2.0); 0x1234 and 0xBEEF likewise (one measure on one map just outside).
Sites: the originals 77% (50-96), `mapgen=3` 94%, `mapgen=4` 97% (`Request::sites`: no road or paving on a land
site's 5 x 5 cells; the rest are at the edge or in the war map's sea). `mapgen=4` also sets the woods by the dry land
(13.8 circles to 1,000 dry cells, the originals' mean) in place of about 480 on any map. Each generator 1-4 is pinned
by hash in the tests; the network battle check takes in `BattleMap::LandHash`.

**Round 644** (the owner: "yes move on to the procedural work next finish it up"). Phase 2's rivers: the earth's
drainage (`warmap::RiverFlow`, round 525's over the broad relief, with each pixel's way down) is the one river layer;
a battle map matching the war map (`mapgen=5`) carves the rivers its frame holds, each pixel a reach to the next,
half-width 1.6, 2.4 or 3.4 vertices as the flow grows, its course shaken by up to a vertex and a half, its banks
falling over seven vertices, and makes none of its own. A river needs a sixth of a sector's land on the average to
drain through it (a 12-sector earth: 2-4 a map; 3000 gave ten or more, half a sector's land none on most). The war
map draws the same rivers on such an earth. `--mapgen-check` (0x4F2A91C3, 12; 0x1234, 20): every ground and woods
measure within the originals' range; slope 1.8 against `mapgen=4`'s 1.7 (2.4 before the banks were eased).

**Round 645** (the owner: "excellent work, repo updated, continue"). Phase 2's towns and roads:
`warmap::TownsAndRoads` scores every few pixels of each sector (flat, low, a river near, not the shore, a fifth of the
spacing inside the sector), takes the best greedily about three a sector spaced by the sector's mean size, the best a
town where the sector is big enough, then joins each sector's places by their shortest tree and each two neighbours
by their nearest places, A* over the pixels (a road laid before cheap, a river dear, the shore dearer). A battle map
matching the war map (`mapgen=6`) lays the roads its frame holds and its settlements at the frame's places, and the
war map draws them. `--mapgen-check` (0x4F2A91C3, 12): every ground and woods measure within range; roads 4.6%
(originals 3.8%), buildings 0.6 to 1,000 dry cells (0.8). In play (sector 4): 5 settlements, 4 bridges.

**Round 646** (the owner: "Continue phase 2"). Phase 2's land cover: `warmap::LandCover` gives each land pixel a
kind by rank over the land (rock 5% on the highest and steepest; fields 16% round the towns and roads on low gentle
ground; heath 10% on the high ground left; woods 12% in patches of the earth's noise; meadow on low ground by water;
grass the rest), no rock or woods on a river. A battle map matching the war map (`mapgen=7`) takes each cell's kind
from its frame (warped by up to most of a pixel, so the kinds meet in curves): crags and sheer rock where it's rock,
fields in blocks (nine in ten) where it's fields, heath as ploughland and bare ground, meadow, and its woods where the
earth's are; the steepest cells are crags anywhere. The war map tints its land by it. `--mapgen-check` (0x4F2A91C3, 12):
122 of 132 in range as before (sites% the ten out); fields 10.5% (originals 9.4%), rock 0.1-8% a map.

**Round 647** (the owner: "not bad at all, I found a building on the railway so that is something to watch for but yes continue!"). Phase 2's railways: `warmap::EarthRailways` lays each railway `rails=` picks
(`railways::Linked`, two neighbouring sectors) from one sector's chief place to the other's, A* over the earth's
pixels (track already laid cheap, the height's change dear, roads cheaper, a river dearer, never the sea), smoothed.
A battle map matching the war map (`mapgen=8`) takes the line through its frame (`procmap::AddRails`,
`FrameRailsWorld`: world units, clipped inside the map, a point every 30 or less) as its railway in place of its own
plan, so it runs on from map to map; the war map draws it. And the owner's building on the railway: an original or
remixed map's own building, left where the earth's railway was laid over it. Every battle map now clears buildings
within three cells of the bed and trees within a cell and a half as it loads (`railways::ClearOfLines`).
`--mapgen-check` (0x4F2A91C3, 12): without railways as round 646 (122 of 132); with them (`WOWENGINE_RAILS=50`) 122 of 132 too, buildings 0.4 to 1,000 dry cells (0.6 without, the originals 0.8; the track keeps them off its ground).

**Round 648** (the owner: "Start phase 13"). Phase 13 begun: "Make this sector again", a sub-seed per sector
(`sectorseed=N:S`, 1-999) mixed into the sector's own seed (`skirmish::WithSubSeed`), stepped with Alt and the wheel
over the sector on the Skirmish menus' earth (the sector shows "#S"; a double click opens the new map in the editor).
The earth's layers are the earth's, so the rivers, roads, town places, cover and railways stay; the sector's hills,
fields, woods and streets are made again. The battle map editor's ground and scenery edits (`.groundNN`,
`.sceneryNN`) work on procedural maps unchanged. Left in 13: procedural maps in dump as a mod and `--package`.

**Round 649** (the owner: "Finish phase 13"). Phase 13 done: the pack for WoW.exe (Pack for the original game,
`wowdump --package`) with a `lands=5` line makes every sector's map with `procmap::Make` (`package::ProceduralRequest`:
the sector's seed and sub-seed, the original's size and CLS header, coast from the war map, the original's entry
points as ways in, AI.ojd's sites), its own scenery and mini-maps; `BeyondTheOriginal` checks each. A full pack
(`v3 seed=9WDV-SQ5Z-MMZ0-N kind=multiverse sectors=12 lands=5 sectorseed=4:3`): 30 maps, 2 m 30 s, MAPS.WoW 145,918,599
bytes (the original 116,160,871; the remixed `lands=4` pack 136,775,079), each `.nsb` 8-13 KB, no notes. Dump as a mod
needed nothing: its seed line carries `lands=5`, `mapgen=` and `sectorseed=`.

**Round 650** (the owner: "Start phase 14"). Phase 14 done. Measured (release build, `WOWENGINE_TIMINGS=1 wowdump
--mapgen-earth`, earth 0x4F2A91C3 with 30 sectors and railways): 0.45-2.3 s a map on one core, of which painting
(`WriteClsPainted`) 89-97%, heights 4-15 ms, rivers and necks 1-6, fitting 1-5, roads 15-65, settlements 7-38, classes
3-16, woods 1-7. `WriteCls` now makes each row's patches on threads and keeps them once in the old order: all 30
sectors' CLS, ATM and NSB byte for byte the same, the largest (land30, 251 x 251) 0.72 s on four cores, the earth 22 s
(46 s before); the pack for WoW.exe the same bytes in 20 s, and a remixed (`lands=4`) pack the same bytes in 13 s. The earth layers were already kept once per earth and the
sector maps once a session; no disk cache (the made time is short enough). Each map's time is in the log.

**Round 651** (the owner: "Prepare phase 16"). Phase 16's gates measured; the default not switched (the owner's).

| Gate | Measured (round 651) |
|---|---|
| Survey: 5 earths x every sector | Earths 0x4F2A91C3, 0x13572468, 0x9E3779B9, 0x2468ACE0, 0xC0FFEE11, 30 sectors each (`--mapgen-check`): every measure but the sites within the originals' range widened by a tenth (1,500 of 1,500); sites 92-94% usable (originals 77%), marked because the check asks 100%. The looks are the seed's pick of the 30 originals' sets, the same for either side. |
| Match measure | New: `procmap::MatchFrame`, per map and `match~` in `--mapgen-check`. Five earths: land/sea agreement 88.5-92.2% (69-99.5% a map), coastlines 27-59 px apart on the average (war map pixels; the map's water opened by three cells so rivers aren't coasts; 1-6 maps an earth with a coast on one side only, counted apart), relief correlation 0.69-0.81, rivers leaving the frame met 635 of 729 (87%), roads 1,708 of 1,711. |
| Arena | 36 seeds, both sides the computer, 6,000 ticks, `kind=battle` with and without `lands=5`: 14 decided against 17, the same result on 29 seeds, the same side ahead on 34. Stalemates with a few units at a map edge happen on the originals too (8ZWT). `arena.py`'s table had dropped battles ending at three units or fewer (fixed). |
| Determinism, 3 platforms | The pinned hash test passes on Linux (gcc, clang); Windows and macOS run it in CI when pushed (the owner's). |
| Owner's eye | The gallery: 12 sectors (1, 3, 5, 6, 8, 11, 14, 17, 20, 23, 26, 29) painted by `wowdump --terrain`, each original beside the procedural map of that sector. Seen: no big field patchwork, no tall crags, and the necks to sea-side ways in are straight causeways with round ends. |

Left for the switch: the owner's look at the gallery, then the Multiverse menus' default to `lands=5 landmatch=1`, and
the answer on `shape=1` earths (section 6).

**Round 652** (the owner: "Improve maps first"). `mapgen=9`, the round 651 gallery's three faults put right; versions
1-8 unchanged (their hashes pinned as before, version 9's added).

| What the gallery showed | Measured | `mapgen=9` |
|---|---|---|
| No field patchwork | The originals' land changes class between neighbouring cells 2-10 times in 100, mapgen 8's 15-20 (the cover changed kind every cell or two, a war map pixel being about half a cell); an original field is mostly one texel, a made one the whole mix | Fields 14-22 x 10-16 cells, each with its own colour (three texels in four one of its look's); the cover the commonest kind within two cells; grass, meadow and brown 2.5 times broader, heath about twice; looks picked among the originals with a fields look. Neighbours now change class 7-13 times in 100 |
| No tall crags | Rock shares alike (made 3.1%, originals 3.6%) but painted on flat ground | Ridges up to 80 high where the earth's cover is rock, rising over about ten vertices; slope 2.1 (originals' 1.9, in range) |
| Straight causeways, round pads | Necks the shortest way, 9 vertices wide throughout; headlands a perfect circle of 18 | The cheapest way through a noise of costs (it wanders), 7-13 wide along it; the headland's edge 13-24 out |

Measured again: five earths x 30 sectors, every measure but the sites within the originals' range (1,500 of 1,500);
match land 88.5-92.2%, coast 26.7-34.0 px (27-59 before), relief 0.69-0.81, rivers 636 of 729, roads 1,708 of
1,711; the arena over 36 seeds: 14 battles decided against 17 on the originals (as in round 651), the same result on 25 seeds (29 before) and the same side ahead on 33 (34). A pack for WoW.exe from round 649's line: MAPS.WoW 119,285,442 bytes (145,918,599), the fields'
colours sharing their patches.

**Round 653** (the owner: "Improve maps more"). `mapgen=10`; versions 1-9 unchanged (version 10's hash added).

| Measured against the 30 originals | Originals | `mapgen=9` | `mapgen=10` |
|---|---|---|---|
| Fields (6): pieces to 1,000 land cells, median size | 0.05, 1,014 | 0.50, 92 | 0.25, 216 |
| Crags (9): pieces, median, share in pieces under 20 | 0.37, 11, 4% | 1.40, 4, 26% | 0.59, 10, 23% |
| Brown (7): share in pieces under 20 | 0.3% | 15% | 6% |
| Level land (slope 0) / steep (5-7) | 30% / 5% | 11% / 0 | 16% / 0 |

(The pack for WoW.exe from round 649's line, whose maps have no earth under them; MAPS.WoW 107,094,359 bytes.) How:
a tidy pass after the classes (pieces under 8 / 150 / 16 / 16 cells of rock / farmland / brown / meadow become the
land round them, holes in farmland under 150 become fields); the hills smoother (three octaves, a third of the
detail) and the heights through t^1.4; the map's own rivers meander more, the earth's wander up to 4.5 vertices
(none at the edges). Tried and dropped: terraces (contour lines on every slope), a steeper slope limit (vehicles must
climb every cell). Measured again: five earths, 1,500 of 1,500 non-site measures in range; match land 88.7-92.4%,
coast 26.7-35.1 px, relief 0.72-0.83, rivers 640 of 729, roads 1,707 of 1,711; the arena over 36 seeds: 13 battles decided against 17 on the originals, the same result on 30 seeds (25 with mapgen=9) and the same side ahead on 35 (33). Still unlike: the originals'
few big, steep, shaded hills and their sea cliffs.

**Round 654** (the owner: "Hills and cliffs first"; and the homes "the same way the original has a special stepped
circle in the grampian mountains and the humans a big river"). `mapgen=11`; versions 1-10 unchanged (version 11's hash
added). Big hills: 2-4 a map, 14-26 vertices across (by the map's size), 70-120 high, on the highest ground clear of
the ways in and the bases, each with a steep arc whose vertices are held through the slope limit (`hillFixed`, the
limit's upper envelope keeping the rest climbable). Sea cliffs: land within two vertices of open sea (7 x 7 all
water), where a noise is over 0.56, raised to 30-120 and held. The held ground is restored after the shores are
eased and cleared under roads and building sites before they're levelled. The homes (`Request.capital`): the
Martians' a plateau 84 over its surroundings ringed by three steps 4 vertices wide and 28 high, the Humans' a river
9 vertices wide on the course with the most land along it, bending past the HQ, carved after the islands are joined
so the roads bridge it. Measured on 201 x 201 maps without an earth (three seeds): slope 6-7 on 0.5-1.7% of the land
(the originals 1.1%, mapgen 10 none), slope 5 0.3-2.8% (the originals 4.2%), rock 0.9-5.1%; the ring 3 steps every
time, the river 1,900-2,100 vertices with one or two bridges. Not measured this round: the survey, the match and the
arena (they need the game's files, which this round's container hadn't).

**Round 655** (the owner: "Switch the default"). The menus' battle maps are `lands=5` (with `landmatch=1`, its
default); a line with `lands=4` or no `lands=` plays as before; the menu's kept line from before the switch moves once.

**Round 656** (the owner: "Carry London river on"; "just make sure things are still fairly random"). `mapgen=12`.
The Humans' home river is the earth's: warmap::RiverFlow marks the main stream through the home (from its pixel of
most drainage, down to the sea, up the largest branch for twice the sector's breadth) as flow 4; each battle map whose
frame it crosses cuts it 9 vertices wide after JoinLand (bridged), and the home's map bends it round the base. With no
earth under a map, 12 is 11 (the same hash). Checked on two generated earths: 66-270 war map pixels over 2-3 sectors,
each sector's map cut, the HQ dry.

| Phase | State after round 656 |
|---|---|
| 0. Toggle, line | **Done.** `lands=5` (0-5), `landmatch=` (0-1, default 1), `mapgen=` (written with every `lands=5` line; a later number reads as this one's) in `Skirmish.h/.cpp` and `SeedKeys.h` (five languages). The earth editor's Battle maps row cycles to "procedural (experimental)" with a "Match the war map: on/off" row under it; the demo page's lands row has it. `BuildBattleMap` makes `maps\mvNN.cls/.atm`, `dat\mvNN.nsb` and the mini-map with `procmap::Make` for 5, `MakeSector` for 1-4 as before. The menus' default stays `lands=4` until phase 16. |
| 1. Measuring | **First part done.** `--mapgen-survey` measures every original map's look per ground class (its texels and their shares, inside a class and at its borders) into `src/core/ProcLooks.inc` (30 maps; made again byte for byte from the same game). The class shares over the 30 (MAPGEN.md) are what the generator's classes are tuned to. Still to do: `--mapgen-check` scoring a made map against them. Round 643: **done**, `--mapgen-check` compares an earth's made maps with the 30 originals measure by measure (see 4a). |
| 2. Earth layers | **Rivers done (round 644, `mapgen=5`).** `warmap::RiverFlow`: the drainage over the broad relief (round 525's), each river pixel's flow 1-3 and its way down; a battle map's frame takes them (`procmap::AddRivers`) and carves them as reaches pixel to pixel, wider downstream, with banks over seven vertices, and none of its own; the war map draws the same rivers (ReliefLook::riverArea -1). A river needs a sixth of a sector's land on the average (`BattleRiverArea`). **Towns and roads done (round 645, `mapgen=6`)**: `warmap::TownsAndRoads`, about three places a sector, joined within it and across each shared border, drawn on the war map and laid by the battle maps (`procmap::AddTowns`). **Land cover done (round 646, `mapgen=7`)**: `warmap::LandCover`, six kinds by rank (rock 5%, fields 16%, heath 10%, woods 12%, meadow, grass), tinting the war map and followed by the battle maps' ground and woods (`procmap::AddCover`). **Railways done (round 647, `mapgen=8`)**: `warmap::EarthRailways`, chief town to chief town between the neighbours `rails=` links, drawn on the war map and laid by the battle maps (`procmap::AddRails`, `FrameRailsWorld`, `Setup::madeRailLines`). **Phase 2 done.** |
| 3. Frame | **Done for the shape and the ways in.** `procmap::FrameOf`: the sector's box on the war map with a 15% margin, widened to the battle map's shape round its middle; the battle map's top is north. `procmap::WaysIn`: each neighbour's units come in on the edge facing it on the war map (from the map's middle toward the neighbour's middle), at the nearest land there for land units and the nearest sea for boats; `BattleMap::Setup::entryPoint` gives them to the deployment, the reinforcements and the railway exits in place of the borrowed map's table. The map's size is still the borrowed map's (its AI sites keep their places). Round 642 (`mapgen=3`): each way in and site has a headland of coast round it (18 vertices), and one still apart from the main land is joined by a neck nine vertices wide the shortest way, before the shores are eased (JoinLand's three-cell causeway left a walker stranded in round 641's arena). |
| 4. Heights | **First pass.** With landmatch: the earth's relief under the frame (55%), the seed's hills (35%) and detail (10%); without: the seed's alone. Dry land 4-144 as the originals' gentle maps, then the shores eased, slopes limited to what vehicles climb, every cell drawable. Round 652 (`mapgen=9`): ridges up to 80 high where the earth's cover is rock. Round 653 (`mapgen=10`): smoother hills, flatter low ground. |
| 5. Water | **First pass.** With landmatch the coast is the earth's, roughened by noise; without, a coastal sector has the sea on the side with the fewest land ways in, an inland one lakes in its hollows. 0-2 rivers from a high spring across the far third of the map to the water or an edge, meandering down the hills; boats' ways in kept as sea with a channel to the edge; every piece of land joined (`JoinLand`). Round 644 (`mapgen=5`, landmatch): the rivers are the earth's (phase 2). Round 652 (`mapgen=9`): the necks to the ways in wander, 7-13 vertices wide, and the headlands are ragged. |
| 6. Classes | **First pass.** Water 1/2/3 by distance from the shore; beach 12 by the sea, banks 13 by a river; crags 9 and impassable 8 on high rocky ground; fields 6 and heath 14 in blocks in farmland; grass 4/5, meadow 15 and brown 7 by noise. Shares near the originals' (round 640's runs: grass 4+5 about 50%, fields 6+14 about 8%, crags 1-3%, roads about 2%). Round 646 (`mapgen=7`, landmatch): the fields, heath, meadow and rock where the earth's land cover has them (phase 2). Round 652 (`mapgen=9`): larger fields, broader patches, the cover smoothed over two cells. Round 653 (`mapgen=10`): small pieces tidied into the land round them, fields gathered into farmlands. |
| 7. Roads | **First pass.** Between the ways in and each side's first build site, the cheapest way round hills and rock (Dijkstra over the cells), two cells wide. Where a road crosses water (round 641, `mapgen=2`): a Country bridge (445, a City one 446 in a town) from bank to bank when the crossing is 2-14 cells with a bank at each end, else a ford, the ground raised under it. Each settlement's streets join the roads. Railways (round 642, `mapgen=3`): on a made earth with `rails=`, `Request::rails` is the battle map's own plan (`railways::PlanFromPlaces`, which `BattleMap::LayMadeRails` lays); its cells (4.5 each side) are kept clear of buildings and woods, and where water reaches the bed's middle (1.5 cells each side) for 1.5-16 cells with a bank at each end a Railway bridge (447) spans it, else an embankment raises the bed's ground. Round 645 (`mapgen=6`, landmatch): the earth's (phase 2). Round 647 (`mapgen=8`, landmatch): the railways the earth's too, and every battle map (any kind) clears its railways' beds of buildings and trees as it loads. |
| 8. Towns | **First pass (round 641, `mapgen=2`).** Farms, villages and at most one town, one to four of them by the map's size, on the flattest dry ground near the roads (not on rock, not by the ways in or the bases' sites). A town: a high street and cross streets 9-11 cells apart (a grid), 22-39 buildings (terraces, houses, shops in the look for their street's way, a cotton factory with its chimney, a church, pubs, a school), their lots paved, street lamps about six cells apart, its sound. A village: a street and sometimes a lane, 6-13 cottages, timber houses, a pub, a chapel or church, a village hall, a shop. A farm: a farmhouse and a barn by a lane. Buildings stand beside the streets (off them by their footprint), spaced as the originals' (about 3 cells apart in a town, 5-7 in a village), the ground levelled under each and kept clear of trees, fields and rock. Then the landmarks, each by chance: a lighthouse on the coast, a water mill by a river, a windmill on a hill, a stone circle with standing stones, a manor, an abbey or a castle. Docks (round 642, `mapgen=3`): a coastal town, and half the coastal villages, on the sea within 20 cells beyond it (water joined to the map's edge, a third of the cells within 10 of the shore wet; one set of docks to 30 cells of shore): two or three cranes (243) 3.2 cells in from the water's edge, 2.9 apart, a dockyard (246) eight in, joined to the streets, the quay paved, the docks' sound (692). Round 645 (`mapgen=6`, landmatch): the earth's (phase 2). |
| 9. Painting | **First pass.** `procmap::PainterFor`: each pixel's class from the four nearest cells' middles, shaken near a border (widely between grasses, narrowly at water, rock and roads), then a texel by the class's measured look; the inside of a class repeats among four variants per cell so patches are shared (the CLS's 65,535 limit). One of the 30 originals' look sets, picked by the seed. Round 652 (`mapgen=9`): each field painted mostly in one colour of its own, its patches shared with fields of that colour; the look set one with fields. |
| 10. Scenery | **First pass.** Tree circles (0xD2, a seventh 0xD0) in woods noise on the grasses, away from roads, the ways in and the settlements; about 480 a map, as the originals' about 510. The buildings, lamps, bridges and the towns' and factories' sounds (round 641, phase 8); the docks' (round 642). No walls or fences: the originals have none as scenery. Round 643 (`mapgen=4`): the woods' count by the dry land, 13.8 circles to 1,000 dry cells as on the originals. Round 646 (`mapgen=7`, landmatch): the woods where the earth's land cover has them, a few copses elsewhere. |
| 11. AI sites | **Done for the ground.** The borrowed sector's sites, kept dry and level (4-cell discs); `mapgen=4` lays no road or paving across them. `--mapgen-check`: 97% of sites usable against the originals' 77%. |
| 12. Mini-maps | **Done for now.** `procmap::MiniMap`: each pixel the colour the original's mini-map shows that class in most. |
| 13-16 | 13 **done** (rounds 648-649): "Make this sector again" (`sectorseed=`), the battle map editor checked on procedural maps, procedural maps packed for WoW.exe (Pack for the original game, `--package`) within its limits, dump as a mod carrying them in its line. 15 begun (round 643): each generator's map (`mapgen=1`-`4`; 5-8 with no earth under them, round 647) is pinned whole by hash in `procmap: every generator's maps the same bits everywhere`, run on Windows, macOS and Linux; a network battle's check includes `BattleMap::LandHash` (records and replays unchanged). Earlier tests check `mapgen=2`'s settlements and bridges and `mapgen=3`'s ways in, railways and docks over eight seeds. 14 **done** (round 650): the painting threaded (same bytes), the largest map 0.72 s on four cores, the log timed, no disk cache needed. 16 **prepared** (round 651): the gates measured (above); round 652 (`mapgen=9`) improved the fields, crags and necks the gallery showed and measured again; round 653 (`mapgen=10`) tidied the classes and smoothed the land; round 654 (`mapgen=11`) added the big hills, sea cliffs and the capitals; 16 **done** (round 655, the owner: "Switch the default"): the menus' default is `lands=5`. 15: versions 9 and 10 pinned too (rounds 652-653). |

### 4b. The buildings' measures (`wowdump --mapgen-buildings`, round 641)

Each type's footprint is its model's radius as the battle map takes it (0.66 x the larger of its picture's width and
depth, in cells of 20 world units). "Road" is the median distance from the originals' buildings of that type to the
nearest road cell, "nearest" to the nearest other building; town houses stand on paved ground (class 10), so their
road distance is under a cell. (Round 642: the table also gives the median distance to water, classes 1-3: the
cranes 3.0 cells, the dockyards 6.0, the water mills 0.6, the lighthouses 6.3.)

| Type | Name | Footprint | Originals | Road | Nearest |
|---|---|---|---|---|---|
| 230 | VHall | 2.6 | 25 | 3.1 | 6.6 |
| 232 | Chapel | 2.6 | 10 | 2.8 | 9.4 |
| 233 | ShopOne | 2.9 | 16 | 3.0 | 6.5 |
| 234 / 235 | PubOne / PubTwo | 2.0 / 2.2 | 8 / 34 | 1.5 / 2.7 | 8.0 / 7.4 |
| 236 | Barn | 4.6 | 20 | 11.2 | 10.9 |
| 237 | HouseTwo | 1.5 | 58 | 0.5 | 2.0 |
| 238 | Cottage | 2.2 | 124 | 3.0 | 7.1 |
| 239 | FarmHouse | 3.6 | 33 | 3.4 | 9.1 |
| 240 | SchoolOne | 4.2 | 5 | 4.0 | 4.5 |
| 244 | Church | 2.9 | 19 | 3.0 | 7.0 |
| 247 | House1 | 2.4 | 35 | 0.5 | 2.7 |
| 249 | Lighthouse | 1.1 | 18 | far | 31.2 |
| 251 / 252 | Terrace1 / 2 | 3.0 | 76 / 39 | 0.4 / 0.5 | 3.4 |
| 254 | Timberhouse | 2.7 | 77 | 2.8 | 6.3 |
| 256 / 257 | CottonFactory / Chim | 4.3 / 0.5 | 12 / 44 | 1.5 / 0.8 | 3.0 / 1.9 |
| 268-271 | Shops (r_l, u_d) | 1.9-2.0 | 41 | 0.4 | 2.0-2.8 |
| 272 | StreetLamp | none | 242 | 4.4 | 7.0 (lamp to lamp 6.0) |
| 279 | Stonecircle | 0.7 | 14 | 14.0 | 4.9 |

## 5. Order and milestones

| Milestone | Phases | What a player sees | Rounds (rough) |
|---|---|---|---|
| A. The toggle and the measures | 0, 1 | Procedural is a choice, plain-looking; the checks exist | 3 |
| B. One earth | 2, 3 | War maps with rivers, towns and roads; battle maps sized and entered from the right sides | 5 |
| C. Land that matches | 4, 5, 6 | Battle maps whose coast, hills and rivers are the war map's, in flat class colours | 8 |
| D. Built land | 7, 8, 10, 11 | Roads, railways, bridges, towns, trees, AI bases on them | 11 |
| E. Looks like the original | 9, 12 | The original's painting and mini-maps | 5 |
| F. Finished | 13, 14, 15, 16 | Editors, speed, determinism; the default switched | 5 |

About 37 rounds in all. Milestone E can start in parallel with D once C's class map exists, since painting depends
only on the classes and heights. The default isn't switched until F; until then `lands=5` is "Procedural
(experimental)" and the menus' default stays Remixed (`lands=4`) as decided in round 613. (Round 655: switched; the
label is "procedural".)

## 6. Risks and open questions

- **Painting fidelity** is the largest risk: the originals' detail texels at class borders and in crags were made by
  a tool nobody has (MAPGEN.md: "unverified"). The statistical painting may read as close but not the same; the
  disc-exemplar option is the fallback. The owner's eye decides.
- **Patch budget**: richly painted large maps can pass 65,535 patches. The size cut in phase 3 and plain fills in
  phase 9 hold it; maps for WoW.exe (`--package`) are the strictest.
- **The 0xF8 height mask** makes fine detail step in 8s; detail noise has to be measured on screen, not only in
  numbers.
- **The original-shaped earth** (`shape=1`): procedural maps there won't be Britain's real towns; the owner may want
  that earth to default to Remixed. Asked when phase 16 comes.
- **Saved games across generator versions** (phase 15): keeping old rules forever costs code; the owner decides how
  far back to keep.
- **Border agreement with irregular sectors**: a frame's margin overlaps the neighbour's land; units can't cross
  there into the next sector (the battle is one sector), so the margin is scenery to fight on, as the originals'.
- **Performance** of flow, A* and painting at 301 x 351: measured in phase 14; simpler rules if needed.

## 7. Where things are kept

- This file is the plan; each phase, as done, adds a "Done round N" line here with what was measured.
- docs/MAPGEN.md keeps the original's structure and the measurements; its section 4 points here.
- TASKLIST A6r is the item; DECISIONS round 639 holds the owner's words and the settings decided.
