# Made battle maps: the original's structure, today's maker, the gaps, the plan (round 613 research)

The owner wants made (procedural) battle maps to become the default, "as accurate and detailed as possible", and
recalled: "it is the perfect structure for procedurally generating, no stored textures, just procedural patches I
believe?". This file checks that against the 30 disc maps and the engine. All numbers were measured on the English
install (`/home/user/game-en`) with `wowdump` and small throwaway programs linked against `libwowcore.a` (not kept in
the repo); "unverified" marks what wasn't measured.

## 0. The answer to the owner's belief

- **Not as stated: the ground *is* stored pixels.** Each `LANDnn.CLS` carries, after its heights, a pre-rasterised
  patch of 8-bit texels for every half cell (two triangles a cell), 1.85-7.29 MB of patch data a map, 92% of the
  file (LAND04: 5,967,143 of 6,450,272 bytes). Nothing is drawn from a rule at run time except the light.
- **There is no shared tile set.** Patches are per map; of 987,658 distinct patches over the 30 maps only 5,060
  occur in more than one map (flat water and flat grass ones). Inside a map a patch is reused only when two half
  cells have the same shape and the same texels (flat water ~100%, flat grass 64-70%, features 4-24%). Of 525,247
  distinct textured 16x16 blocks of the ground (resampled flat), 1,324 recur in another map; the pattern has no
  period (autocorrelation falls steadily from 1 to 256 px, no peak at 16/32/64/128/256).
- **But the owner is right about the structure underneath.** The picture is a painting made *from* a per-cell
  class map plus heights, and it is simple enough to generate:
  - every map has an ATM byte per cell whose low nibble is one of 15 ground classes (water depths, grasses, fields,
    roads, railway bed, rock, shore...), section 1.3; the painting follows it cell for cell (picture vs ATM of land04
    compared by eye: fields, roads, river, rail, crags line up exactly);
  - inside a class the texel is mostly one flat value: water 1/2 99.7-99.9% one texel (202, a few maps 198),
    grass classes 4/5 62-75% (9, 103 or 16), shallows 91%;
  - the variety on screen is the run-time light per vertex, the 64-level shade table (`LANDR<d><letter>.SHH`,
    shared by all maps) and the random dither (`dith.dat`, also random in the game: BATTLEMAP.md "Drawing the
    ground"), not texels;
  - the detail texels sit at class borders and in features: a speckled stochastic blend about 3 cells (60 px) wide
    (land pixels that are their class's plain texel: 32% at a border, 43% at 12-16 px, 55% at 24-32 px, 69% past
    64 px), dark-noise river banks, speckled roads and railway bed, patterned town paving, painted crags.
  - texel values are colour indices into that shared table (243 of 255 used overall, 94-160 a map), so "a
    material" is a texel index or a small mix of them, the same across maps.
- **So**: not "no stored textures", but the stored textures are themselves a rendering of a few procedural layers
  (class map, heights, flat class colours, noise blends, a few hand-made features). A generator that makes the class
  map and heights and then paints texels by the same rules can make maps the original couldn't tell apart, and the
  file format takes whatever is painted (the engine already writes it: LandMaker::WriteCls). How the 1998 tool made
  the paintings (procedural or painted by hand with noise brushes) is **unverified**; the measurements only say what
  the result is.

## 1. The original battle map, file by file

### 1.1 What a sector's battle uses

| File | Where | What | Engine reader |
|---|---|---|---|
| `LANDnn.CLS` | MAPS\MAPS.WoW (KAT!, FFUH-packed; 120 entries) | header, heights, half-cell patch map, patch offsets, patches | `Terrain::Load` src/core/Models.cpp:245; `TerrainTiles::Load` src/core/TerrainView.cpp:16 |
| `LANDnn.ATM` | MAPS.WoW | one byte a cell: class (low nibble), slope - 1 (high) | `Terrain::Load` Models.cpp:261; `Landscape::Create` src/core/Landscape.cpp:78 (byte to the cell's top-left vertex, :98-105) |
| `HMINnn.SPR` / `MMINnn.SPR` | MAPS.WoW | the Human / Martian mini-map picture | sprite reader (core/Sprite); `MakeMiniMap` src/core/LandMaker.cpp:480 |
| `DAT\nn.nsb` | DAT folder (loose; sector number, not map number) | scenery: BMOL object list (trees, tree circles, buildings, lamps, fences, walls, bridges, sound markers) | `LoadScenery` src/core/Scenery.cpp:6 (format Scenery.h:1-9) |
| `OBJ.ojd` record 8 | root | sector -> map name (`land04.cls`) | `ObjOjd::LoadSectorMaps` src/core/ObjOjd.cpp:487 |
| `OBJ.ojd` records 9, 10, 11 | root | hour lighting; per move class 17 class costs; max slope and slope base | ObjOjd.cpp:405 (rec 10); BATTLEMAP.md:1859-1866 |
| `AI.ojd` ops 3-6 | root | per side, per sector: build sites (type, x, y[, x2, y2]) in world units | `AiOjd::Parse` src/core/AiOjd.cpp:20, `Sites` :84; `ReadAi` / `ByLand` src/frontend/FrontEnd.cpp:1840-1858 |
| entry points | WoW.exe 0x436050 (a switch on previous x 100 + sector) | where units from each neighbour enter | `deploy::EntryPoint` src/core/Deployment.cpp:180 |
| `LANDR<d><letter>.SHH/.SHL/.SHM/.INT`, `DITH.DAT` | DAT\Dat.wow | shared shade tables (64 levels x 256 texels, RGB565), light-to-level table, dither | `ShadeTable::LoadShh` src/core/ShadeTable.cpp:11; `DitherTables::Build` TerrainView.cpp:43 |
| `maps\<name>.ils` | none ship | an alternative terrain the loader tries first | not read (BATTLEMAP.md "Building it") |

Engine-side extras for the 30 maps: station table (core/Station `SectorStations`), resource deposits by sector
(`WarMap::SetDeposits`, FrontEnd.cpp:2093; source not traced here, **unverified**).

### 1.2 The CLS, field by field (measured on all 30; BATTLEMAP.md:166-195, 267-300)

- 0x00/0x04 width/height in vertices: 101x176 to 301x351 (cells one fewer); 0x08 vertex count; 0x0C triangle count
  (2 x cells); 0x10 world width (cell x (w - 1) + 1); 0x14 projected height; 0x18/0x1C/0x20 top-edge offsets
  (0x18 = 0x1C - 2 on most, not on all: e.g. land04 0x09 / 0xEF; meaning partly open, FORMATS.md);
  0x24 cell 16.16 (20.0 on 29 maps, 20.0 x ~1.42 on land30 `0x1C6147`, ~19.5 on land06); 0x28 row step (cell x
  sqrt 1/2); 0x2C height scale 16.16 (0x44A4 to 0x1D958: 0.27 to 1.85, per map); 0x30 height offset (0 on 29 maps,
  0x2C on land20); 0x34 height mask 0xF8 on all 30 (patches line up on heights rounded down to 8); 0x38/0x3C/0x40
  offsets (from 0x44) of the patch map, the offset table, the patch data. Sections follow each other with no gaps
  (all 30).
- Heights: a byte a vertex, 0 = the water's level.
- Patch map: u16 per half cell, (w x 2 - 2) a row, 0xFFFF none. Unpatched half cells: about 21,500 over all maps, inside
  the land (classes 4, 5, 9, 8 mostly): cells too steep to rasterise (> 127 rows), drawn as holes.
- Patch: `{width | side bit 7, rows, middle row, kind}`, rows of `{x offset, count | run bit 7, texels}`; kind's low
  2 bits the corner it hangs from (measured: 96% top-left 0, 4% bottom-left 2; never 1 or 3), the next three pairs
  which corners' light goes to its three points.
- **Diagonal per cell**: the original splits a cell either way: 967,148 TL-BR, 485,655 TR-BL (one in three).
  Where the two diagonals' height differences differ, the original took the one whose ends differ *more* in 86% of
  cells (an artefact of its renderer or a rule; reason **unverified**). The engine's writer always splits TL-BR
  (LandMaker.cpp:804).
- Patch counts: 13,872 (land22) to 53,315 (land18) a map, under the 65,535 limit; each patch used 1.6-5.8 times.

### 1.3 The ATM (one byte a cell)

- High nibble: slope - 1, from the corners' rise in world units (bands fitted over all 30: LandMaker.h:72-78,
  `SlopeNibble` LandMaker.cpp:511).
- Low nibble, the class. Cells over all 30 maps, with OBJ.ojd record 10's costs for move class 1 (wheeled) / 3 and
  4 (the two that cross shallows) and what the painting shows (land04's ATM drawn beside its picture):

| Class | Cells | Class-1 cost | Classes 3/4 | Looks like (land04 by eye; **names unverified**) | Plain texel share |
|---|---|---|---|---|---|
| 0 | 4 | -1 | -1 | stray | - |
| 1 | 152,160 | -1 | -1 | deep sea (boats only, classes 5/6 cost 1) | 99.7% |
| 2 | 70,335 | -1 | -1 | mid water | 99.9% |
| 3 | 130,174 | -1 | 20 / 30 | shallows, river | 90.8% |
| 4 | 431,743 | 2 | 3 / 3 | grass (darker) | 74.6% |
| 5 | 289,891 | 3 | 5 / 7 | grass (lighter) | 61.9% |
| 6 | 81,817 | 7 | 6 / 8 | ploughed fields (the rectangles) | 37.1% |
| 7 | 11,469 | 5 | 4 / 5 | brown ground | 32.9% |
| 8 | 16,775 | -1 | -1 | impassable (rocks, building plots) | 13.5% |
| 9 | 38,711 | 10 | 8 / 5 | crags, rock outcrops | 30.7% |
| 10 | 60,465 | **1** | 1 / 1 | roads and town streets (the engine's "no building", Landscape `CanBuildAt`) | 32.9% |
| 11 | 55,358 | 6 | 5 / 7 | railway bed (and some paving: Railways.h:7-10) | 14.0% |
| 12 | 14,529 | 9 | 9 / 11 | beach / shore strip | 16.4% |
| 13 | 36,891 | 14 | 12 / 14 | mud / reed banks round lakes, crag skirts | 52.2% |
| 14 | 59,142 | 6 | 5 / 7 | (another field / heath kind) | 67.6% |
| 15 | 14,086 | 9 | 9 / 12 | light blobs (meadow / heath) | 77.7% |

  (Record 10 rows have 17 values; the 17th, 50 for classes 1-2, is not a class: **unverified**.) So the ATM is the
  map's real structure: movement cost, building rules, boats, rails, and the painting's layout.

### 1.4 Scenery and the rest (docs/CATALOGUE.md is the full count)

- `.nsb`: 19,277 objects over 30 sectors: 15,312 tree circles (each grows 2-8 trees from its saved seed at run
  time, Scenery.h:43-48), 348 lone trees, 1,787 buildings/models, 242 street lamps, 41 bridges (country 26, city 4,
  railway 11: each with its two ends), 1,804 unseen sound markers (sea, river, brook, wind, field...). Fences and
  walls appear only as AI sites (types 451-456), not in the .nsb (CATALOGUE.md lists none).
- AI.ojd: 3,294 single-point build sites over 30 sectors for both sides (fences excluded), 16 (sector 5) to 127
  (sector 11) a sector. Under them (5x5 cells round each): grass 4/5 mostly; 509 touch a road, 149 water, 82 a
  slope over 6, 57 inside the 16-vertex no-build border. So the designers put many sites beside roads and some
  where `CanBuildAt` would refuse (the game doesn't check a site: BATTLEMAP.md:160-164).
- Entry points: hard-coded per (neighbour, sector) in WoW.exe; boats at a second point.
- Mini-maps: per side, per map, a picture (no generation in the original).

### 1.5 How the picture is drawn (TerrainView.cpp:229-310; BATTLEMAP.md:267-300)

Per frame, per vertex: lit level (LightTheMap: sun by slope, 16-vertex shadows, 3x3 smoothing) - scorch - moving
light, x fog; through `LANDR .INT` to a level 8-63. Per half cell with a patch: placed at its hang corner's
projected y, drawn with the light interpolated from three corners, colour = shade table [level][texel], dither by
class (water classes 0-3 own sets, land set 8; small patches denser). Heights are masked to 0xF8 for placing
patches. So the same texels show differently by hour, side (`X`/`Y` tables in a Martian game) and infestation
digit; a generator only chooses texel indices.

## 2. The engine's made battle maps today

Settings: seed line `lands=0..4` (Skirmish.h:29, 88; parsed core/Skirmish.cpp:289; 0 = the original's map, the
default; experimental). Entry: `FrontEnd::BuildBattleMap` src/frontend/FrontEnd.cpp:3680-3860; maker
`package::MakeSector` src/core/Package.cpp:13-88; the same maker packs maps for the original game (`wowdump
--package`).

Step by step (lands >= 1; a Multiverse sector first borrows an original sector, `warmap::LandOf`,
FrontEnd.cpp:3690):

1. The borrowed `LANDnn.CLS/.ATM` loaded; size optionally grown (`mapgrow=`, `Enlarged` LandMaker.cpp:1315).
2. lands >= 3: towns planned to move (`PlanTownMoves` LandMaker.cpp:1074), clear of both factions' AI sites and the
   entry points (FrontEnd.cpp:3726-3742); lands = 4 also copies villages (`newTowns` 50%).
3. **Heights generated**: `MakeLand` (LandMaker.cpp:51): 5-octave value noise at 48 cells, water 0, ATM classes
   **4 or 5 from a second noise**, slope nibble from corners.
4. `MatchHeights` (:85): dry heights replaced rank for rank by the original's (same height distribution).
5. **The original's water copied**: every original water cell's corners set to 0 (Package.cpp:41-50); `EaseShores`
   (:276) lowers banks.
6. lands >= 2: `RestoreBuiltGround` (:99): the original's heights within 3 vertices of every building/lamp/bridge
   end, blended to 12.
7. `KeepHighlands` (:161): the original's top 12% dry heights kept (so painted crags sit on ridges).
8. `LimitSlopes` (:241), `FitDrawable` (:205), `JoinLand` (:292: pockets < 40 cells drowned, others joined by
   3-cell causeways).
9. Cells the original had as land with all corners at 0 keep the original's class (Package.cpp:72-80).
10. **Painting borrowed**: `GroundImage` (:527) rasterises the original's patches unlit; `WriteClsDraped` (:609)
    writes new patches (TL-BR split, `WriteCls` :693) whose texels are the original's at the same ground place,
    through the original's heights (moved towns: their cells' shift). Where made water/land disagrees with the
    original: tiled 160-px blocks of the original's land or water. Same patches written once.
11. Mini-map: the borrowed one recoloured where water changed (`MakeMiniMap` :480).
12. lands >= 2, each battle: the original's `.nsb` laid on the made land (`KeepScenery` :991 / `KeepOn`): trees moved
    up to 4 cells to dry gentle ground, buildings kept where dry, bridges kept if their ends are dry
    (FrontEnd.cpp:3813-3846); written as `dat\mvNN.nsb`.
13. Made earths with `rails=`: `BattleMap::LayMadeRails` (src/battlemap/BattleMap.cpp:5239): a seeded junction plan
    (`railways::Plan`), painted with the railway brush copied from a straight stretch of the map's own traced
    railway or sector 8's (`StraightStretch`), into the picture only.
14. Everything else is the borrowed sector's: AI sites (`ByLand`, FrontEnd.cpp:1847), entry points, key buildings,
    deposits, stations table, LANDR digit.

What is really generated: the height field's shape (its values are the original's distribution), the TL-BR
patch geometry, town placement (lands 3/4: moved/copied, not designed), rail lines (picture only). What is borrowed:
the water layout, all painting, all scenery and towns, all sites and entry points. Measured on land04 (seed 7777,
lands=2): the made picture is the original's layout draped over new hills (fields, roads, river, rail, town in the
same places); 44,014 patches, 8.45 MB CLS (original 42,515, 6.45 MB).

## 3. Gaps (made map vs what the structure allows)

Measured with `MakeSector` (seed 7777, lands=2) unless said.

- **G1 Ground classes thrown away.** The made ATM is only 1, 4, 5 (plus a few kept cells). Sector 4: original
  1/2/3 = 4,133/2,663/5,951 water cells, made all 12,747 class 1; roads 1,345 -> 1; rail 1,146 -> 0; crags 986 -> 0;
  impassable 331 -> 0; fields 3,862 -> 0. Sector 30 (London): 21,745 road cells -> 0. Effects: roads still drawn but
  cost 2-3 not 1 and allow building; shallows (class 3) closed to move classes 3/4 that wade them on the original;
  rails not traceable (`railways::Trace` reads class 11), so stations and `LayMadeRails` fall back to sector 8's
  track; dither sets for water depths all class 1's; impassable and rock become drivable grass.
- **G2 Painting not from the land.** The picture is the original's; new hills get no matching painting (crags only
  where the original's highlands were kept), roads and fields cross new hills unchanged, rivers are the original's.
  Large made maps (`mapgrow`) and new water get 160-px tiled blocks with visible seams.
- **G3 No class transitions of their own.** The original's ~3-cell stochastic borders exist only where draped; no
  rule makes them.
- **G4 Patch geometry.** Always TL-BR, hang corner rule of its own; the original splits one cell in three the other
  way (86% toward the larger-difference diagonal). Visible as folds on ridges running TR-BL (**not measured on
  screen**). Restored town ground meets made hills with steep seams (dark smear seen beside land04's river town).
- **G5 Water.** No made rivers, lakes, coasts or depth bands; water is the original's exactly. `EaseShores` is a
  height cap, not a bank shape; no beach (12) / mud (13) bands.
- **G6 Roads.** None generated. The original's roads (class 10 network, speckled painting) are draped where they were;
  road brush exists (`LayStrip`, LandMaker.cpp:649; skirmish `roads=`) but is not part of the maker; roads don't
  follow made towns (lands 3/4 move towns away from their roads).
- **G7 Rails.** `railways::Plan` ignores water, slope, towns and roads; laid into the picture only (no class 11,
  no slope limit for track); no railway bridges (type 447) over water; no level crossings where a made rail meets a
  road (the original paints crossings and has diamond crossings in the Cotswolds); stations only by rule.
- **G8 Bridges.** Kept only where the original had them and both ends stay dry; none made for made rails or roads;
  bridge decks are scenery with two ends (Scenery.h:6), easy to place once a road/rail crosses water.
- **G9 Towns.** lands 3/4 move or copy the original's town squares whole; no town grammar (streets of class 10,
  terraces facing streets, lamps every ~6 cells: CATALOGUE.md spacing) is generated.
- **G10 Scenery.** Tree circles are the original's, moved up to 4 cells; no forest generation from classes; sound
  markers stay at the original's places (a "river" sound where there is no river after town moves, **unverified**).
- **G11 AI build sites.** Borrowed from the original sector by `ByLand`. Measured (3,294 sites, 5x5-vertex
  `CanBuildAt`; seeds 1-3, lands 1 and 2): see the table appended below. They stay mostly buildable because the made
  land is gentler and has lost classes 8/10; but:
  - the sites' sense is lost: they were laid beside the original's roads, on its flats and high ground, by its
    towns; made hills and moved towns keep none of that;
  - `RestoreBuiltGround` protects scenery, **not AI sites** (Package.cpp:58);
  - `WarMap::SiteRoom` (src/warmap/Production.cpp:633, its landscape from `SetSectorLand`, FrontEnd.cpp:2155-2170)
    tests the **borrowed original's** landscape, not the made map's;
  - `AiPlaceAtSite` (src/warmap/WarMapAi.cpp:614) puts a building on its site with no ground test (as the original);
  - rules a site plan follows (measured on the originals): command building and factories on flat class 4/5
    ground; 15% of sites touch a road; 4.5% touch water (boat yards, water defences); defences closer together
    than `SiteRoom` allows (Production.cpp comment); none in the 16-vertex border except 57 (1.7%).
- **G12 Entry points** and the start view are the borrowed sector's (exe table); fine while water is borrowed, wrong
  once water or size is generated.
- **G13 Mini-map** recoloured, not drawn from the made map's classes.
- **G14 One look.** Every made map of a sector has the same painting and water; only hills and towns vary.

## 4. Plan: made maps generated from the structure

(Round 639: this outline is carried on, phase by phase, in docs/PROCEDURAL-MAPS.md, with the war map and the battle
maps made from one set of earth layers so they match. Its steps 2-13 are that plan's phases 1 and 4-16.)

Order: the class map first (it drives behaviour, painting and placement), then painting, then features, then
placement; each step keeps today's draped maker as the fallback and is measured against the 30 originals with a new
`wowdump --mapgen-check <game> <seed>` (one report, a line per sector, run in `check_formats.py`'s way).

1. **Keep the classes the maker already borrows** (small, immediate). **Done round 613**: on LAND04, 08 and 30 every
   class's cell count made equals the original's (London's 21,745 road cells and both shallows kept). In `MakeSector` copy the original's ATM class
   for every cell that keeps the original's painting (draped, same land/water), not only for water-edge cells; keep
   water depth classes 1/2/3. Files: src/core/Package.cpp:72-86. Measure: per-class cell counts made vs original
   (G1 table) within 2%; `railways::Trace` finds the same lines (count, total length) on made and original; arena
   six seeds as round 439.
2. **A class-map generator** (`landmaker::MakeClasses`, new, in core/LandMaker). From the seed and the heights:
   sea (1/2/3 by distance from shore: measure the original's depth-band widths), beach 12 and mud 13 bands at
   shores, rock 9 and impassable 8 on the steepest/highest ground, fields 6/14 as rectangles (measure sizes and
   angles from the 30 ATMs: connected-component stats), grass 4/5/15 by noise at the measured blob scale, brown 7.
   Measure: class histograms, component size distributions, adjacency matrix (which class borders which, how
   often) vs the originals' (a new `wowdump --classes` survey).
3. **Water as its own layer**: rivers by downhill flow from the heights (width growing downstream, class 3
   in the middle, 13 at the banks), lakes in basins, coast from the earth's war map side (`warmap` coast and
   landlocked flag). Keep the entry points' and sites' cells dry (step 9). Measure: river width and sinuosity,
   water share (CATALOGUE.md "Water" per sector), largest sea square for ironclads (`LargestSeaSquare`).
4. **Paint from classes** (`landmaker::PaintClasses`, replacing the drape when the class map is made):
   per map a palette choice per class (from the measured mode texels: grass 9/103/16, water 202/198...), plain
   texel fill, and the original's stochastic borders: a pixel's class picked from the neighbouring classes with
   the measured probability curve over 0-64 px (section 0), noise-modulated; per-class texture statistics
   (texel histograms per class measured in section 1.3) for the speckled classes (10, 11, 9, 13). Fill a per-pixel
   picture in GroundImage's shape, then write it with `WriteClsAligned`. Measure: per class, texel histogram
   distance (made vs original of the same class), plain-texel-by-border-distance curve, 3x3-uniform share; eyeball
   `wowdump --terrain` pictures side by side at hours 6, 12, 20.
5. **The original's diagonals**: choose each cell's split by the measured rule (larger-difference diagonal) and the
   hang corner as the original's. Files: `WriteCls` LandMaker.cpp:693-880 (patch geometry; the renderer already
   handles any corners). Measure: diagonal split ratio (~2:1) and agreement (~86%), unpatched cells count.
6. **Roads**: a road graph joining towns and entry points (A* over the class/slope cost with OBJ.ojd record 10's
   costs, shallow crossings preferred for bridges), written as class 10 cells (2-3 wide; measure from originals)
   and painted with the class 10 texture rule or `LayStrip` from an original's road. Measure: road share of cells
   per sector type (CATALOGUE.md style), every town reachable, road gradient max vs originals.
7. **Rails**: `railways::Plan` routed by A* instead of a fixed junction curve (cost from slope limit, water ->
   bridge, towns avoided), written as class 11 bands (5-6 cells, Railways.h:7-9); level crossings where they meet a
   road (class 10 over 11, painted crossing); railway bridges (447) where they cross water, country bridges (445)
   for roads. Measure: `railways::Trace` recovers each planned line; bridge count per crossing; max track gradient.
8. **Towns from a grammar**: street grid of class 10 inside a town square, terraces/houses (types from
   CATALOGUE.md by sector style) facing streets at the measured spacing (houses ~2.7-5 cells, lamps ~6 cells),
   village = 15+ buildings, farms alone; impassable 8 under building footprints as the originals have.
   Measure: CATALOGUE.md columns (buildings, lamps, nearest-neighbour medians) made vs original for the same style.
9. **Scenery from classes**: tree circles on grass by density noise (measure circles per grass cell and spacing,
   2,016 / 10,071 of the commonest kinds), sound markers by feature (sea on coast, river/brook along rivers,
   wind on high ground, field on fields, city/factory/docks with towns). Keep `.nsb` order rules (rand() order,
   Scenery.h). Measure: per-sector counts and spacings vs CATALOGUE.md.
10. **AI build sites generated** (and checked): per side, per sector, each original site's *role* (type, class from
    AI.ojd op 1) re-placed by rule: command building and factories on the largest flat buildable class 4/5 area
    near a road and away from the other side's entry, resource facilities near deposits, defences on approaches
    between entry points and the base, boat yards on shore (needs water side), fences along the base's edge. Then
    every site must pass `PostOk`/`CanBuildAt` on the **made** map for its type's footprint. Fix the borrowed checks:
    `SetSectorLand` (FrontEnd.cpp:2155) to return the made map's landscape, `RestoreBuiltGround` to also protect
    kept sites. Measure: share of sites buildable (target 100% on made, original 60-90%), mean distance to road,
    to the other side's entry; arena six seeds per sector: winners and AI construction counts vs originals.
11. **Entry points from the land** (once water/size is made): each neighbour's direction to the nearest dry edge
    point reachable by road; boats to the nearest sea edge. Measure: every entry on dry, joined land (or sea for
    boats); arena runs.
12. **Mini-map drawn from the made map** (class colours sampled from the originals' mini-maps per class).
    Measure: per-class colour match against the original's mini-map of the same sector.
13. **Make it the default**: lands=5 "from the structure" first experimental, then the default for made earths once
    steps 1-12 pass their checks on all 30 sector sizes; the original's maps stay the default for the original
    earth. Keep `--package` output loading in WoW.exe (patch count <= 65,535: `BeyondTheOriginal`,
    Package.cpp:91).

## Appendix: AI sites on made maps (measured)

3,294 single-point sites (AI.ojd, both sides, fences 451-456 left out); a site "buildable" when
`Landscape::CanBuildAt` (Landscape.cpp:196) passes for the 5 x 5 vertices round it, no water side; made maps by
`package::MakeSector` (seed `SectorSeed(seed x 7777, sector)`, lands=1 without scenery, lands=2 with it).

| Map | Buildable | Buildable on original, not on made | Site vertex at the water's level | Site vertex height moved > 30 |
|---|---|---|---|---|
| originals | 2,466 (75%) | - | - | - |
| lands=1, seeds 1/2/3 | 3,061 / 3,061 / 3,061 (93%) | 0 / 0 / 0 | 21 / 21 / 21 | 910 / 1,005 / 912 |
| lands=2, seeds 1/2/3 | 3,058 / 3,059 / 3,058 | 1 / 0 / 0 | 21 / 21 / 21 | 773 / 842 / 781 |

- Made maps pass *more* sites, for the wrong reasons: the roads (class 10, no building), impassable (8) and steep
  rock under sites are gone from the made ATM (G1) and `LimitSlopes` flattens. The result hardly depends on the seed.
- The water-level sites are the same 21 on every seed (the original's water is kept): boat yards and water defences
  on the original's shore. They stay valid only while the water is borrowed (plan step 3 must keep them).
- About a quarter of the sites (773-1,005) stand 30+ height units (raw) off the ground they were planned on: the
  base's layout (high ground, beside the road, behind the river) no longer means anything; with lands=2 a little
  less, since `RestoreBuiltGround` keeps ground round scenery (not round sites).
- Per sector (lands=1 seed 1, buildable original -> made): 1 56->59, 2 43->71, 3 54->91, 4 77->86, 5 9->13,
  6 85->99, 7 51->72, 8 65->100, 9 72->94, 10 78->81, 11 103->123, 18 86->100, 19 85->103, 20 135->139, 21 106->107
  (the rest in the run's log, not kept).
