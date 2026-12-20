# War of the Worlds (1998, Rage Software) — Engine Limits Reference
*Reverse-engineered from IDA Pro disassembly of the game executable.*

---

## WOF / IOB Format (3D Unit Models)

Both `.WOF` (standalone) and `.IOB` (VOX-archive-embedded) use the same binary
format and are loaded by the same `WOFLib` constructor (`sub_49E330`).

### Per-model limits

| Field | Storage | Hard limit | Evidence |
|-------|---------|-----------|----------|
| `piece_count` | `uint16` at header[0x00] | **32767** (signed) | `movsx ecx, word ptr [esi+64h]` — read as *signed* word, loop `cmp edx, ecx; jl` |
| `total_vert_count` | `uint32` at header[0x08] | **32767** (signed) | `movsx edx, word ptr [esi+66h]` — upper 16 bits silently discarded; treated as signed int16 |
| `total_face_count` | `uint32` at header[0x04] | **32767** (signed) | Same pattern; used in ScrnPts allocation formula |
| Texture atlas width | fixed stride | **256 pixels** | Hardcoded stride `256` throughout renderer and encoder |
| Texture atlas height | `(end_off - tex_off) / 256` | Unlimited (heap) | No bounds check; just a byte array |

### Per-piece limits

| Field | Storage | Hard limit | Evidence |
|-------|---------|-----------|----------|
| `vert_count` | `uint8` at piece[0x11] | **255** | Storage type; face vertex indices are also bytes |
| `face_count` | `uint8` at piece[0x12] | **255** | Storage type |
| `mat_id` in face | `uint8` at face[3] | **254** (0xFF = skip) | `cmp eax, 0FFh; jge skip_face` at `0x49F1A7` |
| BSP children list | `int32[]` in piece, `-1` terminated | **16** | `cmp [arg_0], 10h; jge bail` at `0x49EB2A` |
| Piece record stride | fixed | **97 bytes** (0x61) | `add edi, 61h` at `0x49E485` |
| UV coords in face | `uint8` (offset from mat origin) | **255 pixels** from material top-left | Storage type |

### Material table

| Field | Limit | Evidence |
|-------|-------|----------|
| Material entries | **254 max** (mat_id 0–253 valid) | mat_id=0xFF causes face skip; no upper bounds check on table read — engine does `mat_table[mat_id*4]` blindly |
| Material record size | **4 bytes** each | `(tex_off - mat_off) / 4` |

### Memory allocations (no hard cap — heap only)

| Buffer | Formula |
|--------|---------|
| WorldPts | `5 × piece_count + 12 × total_verts` bytes |
| ScrnPts  | `8 × piece_count + 6 × total_verts` bytes |

### Lighting / shading

| Item | Limit | Evidence |
|------|-------|----------|
| Shade group ID per vert | **255** clamped | `cmp eax, 0FFh` in `sub_49DF40` — brightness result clamped to 0xFF |
| Minimum ambient shade | **8** | Enforced floor: `cmp cl, 8; jnb skip; mov [eax], 8` at `0x49E0B0` |
| Brightness levels | **13** (indices 0–12) | `LoadShadeTables` (`sub_40B6C0`) dispatches on 13-case jump table; `cmp eax, 0Ch` at `0x40B857` |
| SHH shade files | **13** variants (`dat\cdsepia.%s` etc.) | 13 jump-table cases × 1 SHH file per case |

### Practical 256×256 target

For a model with 256 pieces of 255 verts and 255 faces each:
- `total_verts` = 256 × 255 = **65,280** — exceeds the **32,767** int16 limit!
- Safe maximum: **~128 pieces × 255 verts** = 32,640 total verts (just under 32,767)
- Or with fewer verts per piece: **256 pieces × 127 verts** = 32,512 total verts ✓
- WorldPts = 5×256 + 12×32,640 ≈ **393 KB** — fine
- ScrnPts  = 8×256 + 6×32,640 ≈ **198 KB** — fine

> **Key constraint discovered:** `total_vert_count` in the header is read with
> `movsx` (sign-extending word read), not `movzx`. Values above 32,767 wrap
> negative and will corrupt the ScrnPts/WorldPts allocation. Keep
> `total_verts` ≤ **32,767**.

---

## Archive Format (.WoW files)

Used for `SFX\SFX.WoW`, `VOX\HUMAN.WoW`, `VOX\MARTIAN.WoW`.

| Field | Value / Limit | Evidence |
|-------|--------------|----------|
| Magic | `LxfS` (0x4C786653) | Checked at load; rejects if wrong |
| Header size | **8 bytes** | `push 8; ReadFile` at `0x4A3962` |
| Entry count | **uint32** (~4 billion) | Stored as `uint32`; `entry_count × 16` bytes allocated on heap; no cap |
| Entry record size | **16 bytes** | `shl eax, 4` (×16) for both alloc and ReadFile |

---

## Terrain Format (ATM / CLS)

Loaded by `sub_47B900`.

| Field | Limit | Evidence |
|-------|-------|----------|
| Sector's map name | One per sector (the sector table) | `[ebp+40h] * 64` indexes into `unk_4EAEC8` (64 bytes/entry): the sector table's landscape names, from OBJ.ojd record 8 (WoWEngine/docs/survey/part06.md), not a table of tile names (corrected round 431) |
| Map name length | **64 bytes** (including null) | `shl esi, 6` stride at `0x47B965` |
| Map grid width × height | Effectively unlimited (uint32) | No `cmp` found on dimensions; allocated on heap via `imul` |
| String sentinel | `0xFF` = end-of-string marker | `cmp al, 0FFh` at `0x47BA59`, `0x47BAEF`, `0x47BD49` |

---

### What WoW Engine's map maker keeps to (round 376, `core/LandMaker`, `core/Package`)

What the made battle maps keep to, so the original reads them as its own:

| Field | Limit | Evidence |
|-------|-------|----------|
| Width × height (header 0x00 / 0x04) | **uint32**, no check; the 30 maps on the discs are 101 to 301 vertices a side | `docs/BATTLEMAP.md` "The landscape"; arrays allocated from the header |
| Same size as the sector's own map | **Required in practice**: the war map's sites, entry points and the sector's site plan are in the original map's coordinates | The sites and entry points come from WoW.exe and OBJ.ojd, not from the map |
| Ground patches (header 0x08) | **65,535**: the half-cell patch map is u16 (0xFFFF = nothing drawn) | `TerrainTiles` reads the map as u16; the made maps share patches of the same shape once full |
| Height byte | **0-255**, rounded to 8 where patches line up (header 0x34 mask 0xF8) | `WriteCls` |
| ATM byte | low nibble the cell type (1-3 water, 8 impassable, 10 no building), high nibble the slope less 1 (0-15) | `docs/BATTLEMAP.md` "vertInf" |
| Where the original reads maps | **Only from MAPS\MAPS.WoW**: it looks for `Map\<name>`, a folder it hasn't got, so a loose map file is never used | `docs/MODERN.md` "Loose map files" (0x414FAB) |

---

## Scenery Format (`DAT\<sector>.nsb`)

Loaded by EnterBattleMap (0x439770) when `[Debug] "Load scenery"` is on; the world's object list's save
(WObjectList 0x47D240 / 0x47D360). The 30 files are loose in `DAT` (not in Dat.wow), and a loose `DAT` file is read
before the archive's in any case.

| Field | Value / Limit | Evidence |
|-------|--------------|----------|
| Header | u32 0, the tag `BMOL`, u32 count | 0x47D240 |
| Count | **uint32**, no cap found; the discs' files hold 243 to 3,845 objects each | `wowdump --scenery` |
| Object | u32 type, then its class's own Load without tags | vtbl+8 |
| Scenery (WScenery 0x4895E0) | x, y: **2 dwords**, kept on the map | `core/Scenery` |
| Tree circles 0xCF-0xD4 (0x48F3B0) | x, y and a seed: **3 dwords**; 8, 4 or 2 trees round it | `core/Scenery` |
| Bridges 445-447 (0x48D0A0) | **6 dwords**: x, y, the two ends | `core/Scenery` |
| Other types | **Unknown sizes**: no class but these three is in the discs' files, so a file with another type can't be read past it | |
| Positions | World units (vertex × the cell size, 20) | `core/Scenery` |

The file holds no map size: its objects are placed in the map's world units, so a scenery file goes with the map
of its sector. WoW Engine's pack for the original keeps a sector's scenery but drops its bridges and anything
standing where the made map has water (`package::KeepScenery`). With a `lands=5` line (round 649) each sector's scenery is
the procedural map's own, bridges included in the six dwords above; a full pack wrote 8-13 KB a sector.

---

## War Map (in WoW.exe)

| Field | Limit | Evidence |
|-------|-------|----------|
| Sectors | **30** (1-30; 0 the sea), fixed tables in the exe: borders, bounds, waypoints, links, names' text ids | `warmap/WarMapData.h`, `docs/WARMAP.md` |
| Sector map | The war map's picture and its sector-number map are files, but the tables that go with them are in the exe | |
| Battle map of a sector | OBJ.ojd's record (`ObjOjd::LoadSectorMaps`): a file name, `landNN.cls` | |
| Mini-maps | `maps\hmin%02d.spr` / `maps\mmin%02d.spr`, the sector's number | `%02d` |

So a Multiverse earth's shape (any number of sectors, its own borders) can't go to the original without patching
WoW.exe; its 30 battle maps can, each made on its sector's own map's size (the earth editor's Pack for the original
game, or `wowdump --package`): remixed from the original's, or (round 649, a `lands=5` line) made wholly from the
seed, both checked against the limits above.

---

## The .ojd files and the executable's counts (round 461, measured round 516)

The owner (round 461): "learning the limits of the original ojd format and executable, such as in how many units and
types and ai things it can handle". Measured in WoW.exe (WoWEngine/resources/original, the English game's files),
round 516 (V034-PLAN.md 2.19). WoW Engine keeps all of these in one header, `src/core/OriginalLimits.h`, which the
editors' baseline level (the original's limits, docs/LENS.md) reads; a test checks each against the executable's own
sizes. `wowdump --limits <game folder>` says how full the four tables a mod fills are.

Kinds: **fixed** (a table of that size; nothing checks, so a bigger id writes past it), **checked** (the game tests
and refuses), **tunable** (a `[Tweak]` value), **heap** (no cap but memory).

### The tables a mod's files fill

| What | The original's | Kind | Where | The English files |
|------|----------------|------|-------|-------------------|
| Unit types (OBJ.ojd) | **1009**, ids 0-1008, 0xB0 bytes each | fixed | 0x51A0F0, cleared by 0x437750 (0xAD6C dwords), indexed id x 0xB0 unchecked (0x437D79) | 923 ids used (538 of them unit records proper, round 461), the highest 1008: full to its last id |
| AI types (AI.ojd) | **696**, ids 0-695, 8 bytes each | fixed | 0x518B10, cleared to 0x51A0D4 by 0x441580, written unchecked (0x44165A); id 696 would land on the Martian multiplier at 0x51A0D0 | the highest 630; a type past 695 can never have AI |
| Text lines (TEXT.ojd) | **1333**, ids 0-1332 | fixed | WText allocates 0x29A8 bytes (0x4144D5) | full to its last id |
| Sounds (SFX.ojd) | **450**, ids 0-449, 0x70 bytes each | fixed | SoundDef[0x1C2] at 0x58FE88 (0x466A50) | full to its last id |
| Samples cached | **500** | fixed | 0x5898B0, 0x34 bytes each | one side's 378 or 384 |
| A sound's samples | **3 groups of 5** | fixed | SoundDef +0x04-0x3F, counts at +0x40 | |
| Battle unit counters' units | 1, 3 or 5 | | OBJ.ojd | 505, 18 and 15 types |

### The war map

| What | The original's | Kind | Where |
|------|----------------|------|-------|
| Sectors | **30** (0 the sea) | fixed | 0xC0 bytes each at 0x4EAE18 |
| Units in a sector | **15** (and on their way) | tunable, checked | `[Tweak] Max units in sector`, 0x42AAF0, checked at 0x43AC40, refusal 7 at 0x42ABD0 |
| Boats in a sector | **5** | tunable, checked | `[Tweak] Max boats in sector`, 0x42AB30, refusal 8 |
| One type in a sector | 20, turrets 12, command buildings 1 | checked | OBJ.ojd record 52, 0x43C7F0 (the item greyed) |
| A factory's queue | **32** | checked | 0x4604B0 |
| Pods landed | **8** | checked | +0x4C < 8 (0x41A330); sectors from byte_4B9DE8[rand()&7] |
| Units coming into a sector | 32 + 32 counters | fixed | 0x4F76F0 (boats), 0x4F86B8 (land), cleared at 0x439770 |
| Objects in a sector | six lists | heap | sector +0x4C..+0x60 |
| AI build sites | a list per sector per side | heap | 0x518810 / 0x518990 |
| Messages on screen | **10** | checked | 0x420A30 |
| The view's objects | **1024** (x 10 draw nodes) | fixed | 0x41C24A -> 0x40CF00 |
| Battle units a counter makes | **5** | crash | a save may say up to 256; more than 5 crash WoW.exe (SAVES.md) |

### The battle map

| What | The original's | Kind | Where |
|------|----------------|------|-------|
| Object ids (everything selectable, both maps) | **32768** | fixed | dword_4F8748[0x8000], free ids on the stack at 0x518748 |
| The 3D view's objects | **4096**, a draw-list pool of 40,960 nodes | fixed | 0x484D00 -> 0x49F240 -> 0x40CF00 (maxObj 0x1000); the pool (0x44ED50) gives back null once empty (0x44EE00), x 50 more with `[Debug] Edit functionality` |
| Objects themselves | 1024 a chunk, more chunks as needed | heap | 0x40E700, 0x2AC bytes each |
| The battle AI's threats | **16** | checked | +0x47C |
| The battle AI's tasks | **32** | checked | +0x470, 0x4456B0 |
| Spare route nodes | **1024** | checked | 0x494220 ("insertNode: out of extra node space") |
| Mini-map dots | **1024** | checked | 0x4A1CD0 |
| A model's piece's children | **16** | checked | 0x49EB2A |
| Battle groups | not capped | heap | dword_59D9A4 |

### Elsewhere

| What | The original's | Where |
|------|----------------|-------|
| Players | 2 (the local player and one opponent) | dword_4E9B74 / 4E9B78 |
| Network providers and sessions listed | 10 each | 0x406E20, 0x44A4B0 |
| Save slots | 5, a 36-byte name | 0x44E7D0 |
| Text objects | 16 lines, 0x200 bytes; Printf 256 bytes | 0x40FA90, 0x40FA50 |
| Hours of the day | 24 | 0x4DA828 |
| The random table | 1024 | 0x4D14A8 |

Not yet proven: the GType table's size (0x4DAFD0, 56 bytes an id, the files' highest 880), the archives' counts
(read from the file, no cap found) and the research items' total. A bound not proven stays unknown, not guessed
(STATESPACE.md). The ida notes' "20 mines" and "12 turrets" (0x496A04, 0x496A5E) are equality tests in a jump table
over types (cases compare eax with 0x0D-0x18 in turn, each `je`), so they say which kind, not how many; the per-sector counts are OBJ.ojd's record 52.

## Sprite / Minimap Format (.SPR)

Used for `maps\hmin%02d.spr` and `maps\mmin%02d.spr` (minimap sprites).

| Field | Limit | Evidence |
|-------|-------|----------|
| String/name sentinel | `0xFF` | `cmp al, 0FFh` at `0x41747A` |
| End-of-data marker | `0xFE` | `cmp byte ptr [eax-1], 0FEh` at `0x4174FC` |
| Dimensions | No explicit CMP found | Loaded via `sub_4175B0`; dimensions appear to be read as `uint32` fields with no bounds check |
| Map index format | `maps\hmin%02d.spr` / `maps\mmin%02d.spr` | `%02d` format → indices 0–99; `and eax, 0FFFFh` before sprintf |

---

## Billboard / Screen-space Renderer (sub_49F890)

Used for rendering WOF units as sprites on the battle map.

| Item | Limit | Evidence |
|------|-------|----------|
| Sprite UV / tile coord | **63** (0x3F) clamped | Three `cmp x, 3Fh; jle; mov x, 3Fh` at `0x49F972/983/992/9A3` — all four UV components clamped |
| Animation frame dispatch | 4 explicit cases: **0, 64, 128, 192** | Jump table at `0x49FB67`; default catches all non-multiples-of-64 |
| Distance/LOD scale | 100,000 (0x186A0) | `mov [var], 186A0h` used as initial distance value |

---

## SHH Shade Table Format

Pre-baked normal-direction lighting lookup tables, loaded by `LoadShadeTables`
(`sub_40B6C0`). One SHH file per brightness level / light direction.

| Item | Limit | Evidence |
|------|-------|----------|
| Shade table variants | **13** (0–12) | 13-case jump table; `lea eax, [ebx-2EDh]; cmp eax, 0Ch` at `0x40B857` |
| File naming | `dat\cdsepia.%s` | First case = `cdsepia`; other cases follow similar pattern |
| Entries per table | **256** | One entry per palette index (uint8 palette) |

---

## Key Takeaways for Maximum-Detail Models

1. **Piece count:** up to **32,767** theoretically; limited in practice by WorldPts/ScrnPts memory and BSP traversal depth (16 recursive stack frames).
2. **Verts per piece:** **255 max** (uint8 field).
3. **Faces per piece:** **255 max** (uint8 field).
4. **Total verts across whole model: ≤ 32,767** — this is the critical constraint. The field is stored as uint32 but read as signed int16 (`movsx`). Exceeding 32,767 causes a negative allocation and crash.
5. **Material IDs: 0–253** valid (254 also works; 255 skips the face entirely).
6. **BSP children: 16 per piece** — a flat list (no nesting) of up to 16 pieces.
7. **Brightness: 13 levels** (0–12).
8. **Texture atlas: 256 wide × unlimited tall** (but keep it reasonable — it's a flat raw byte array).

