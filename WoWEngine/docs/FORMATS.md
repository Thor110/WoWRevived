# The game's file formats: what's understood, written and expandable

(Round 425, TASKLIST F1, the owner: "make sure all the ojd files and formats are fully understood ... editable and
expandable while maintaining functionality with the original executable".) An audit of every format the game reads:
where the engine reads it, what writes it, which round trips are proven, the bytes not yet understood, and how much
room the original WoW.exe has for more. Kept up to date as the gaps below close. File references are to the
repository as of round 425.

Headroom numbers come from parsing an installed game's files. "WoW.exe table" = fixed static array in the exe.

| Format | Read (engine) | Written | Byte-exact round trip | Unknown bytes | Extra entries in WoW.exe | Status |
|---|---|---|---|---|---|---|
| TEXT.ojd | core/TextOjd.cpp:25 | Installer.cpp:429-490 (adds records at the end); WoWViewer Reusables.cs:45 (edits text in place) | none | 3-byte record lead (0xFF + line no., not read) | **No.** Table holds 1333 ids (TextOjd.h:21, 0x414410). Disc uses ids 0-1331, so only 1332 is free | understood; not expandable |
| OBJ.ojd | ObjOjd.cpp (GTypes, units, battle tables, sectors, arrows, research) | **nothing** | none | rec 6/10/11/12/13, 24, 33, 53, 56-60, 62 "unclear" (survey/part06.md:470-530); fields field52/56/28/4C/92/98/A1-A4 (ObjOjd.h:60-118) | unit table 1009 (0..1008; part06.md:50); disc max 1008, 923 used, so ~86 ids free in gaps. Sectors 0-30 fixed (0x4EAE18+n*0xC0). Day times 24. GType table 56 B/id at 0x4DAFD0, size **unverified** (disc max 880) | structure understood, semantics partly; no writer |
| AI.ojd | core/AiTable.cpp, core/AiOjd.cpp | core/AiOjd.cpp (round 490: every record kept, writes back the same bytes) | `wowdump --aicheck` in check_formats.py | op 6's x2,y2 unclear (part06.md:566) | table 696 × 8 B, zeroed (part06.md:568). Disc ids up to 630 (130 entries), so 631-695 free; unit types ≥696 can never have an AI entry. Site lists: no cap found (**unverified**) | understood; engine comments out of date (AiTable.h: "value/weight/list" are really class/strength/sector, part06.md:787) |
| SFX.ojd | core/SoundTable.cpp | nothing (WoWViewer SfxTable.cs reads only) | none | opcodes 8/9/10 written but never read (part09.md:213); "priority" is really the DSBCAPS flags (part09.md:443) | **No new sounds**: SoundDef[450] (part09.md:208). Disc uses ids 1-449 (only 0 free). Sample cache 500 (part09.md:218); one side uses 378 (Martian) or 384 (Human), so about 116 more samples fit, in groups of at most 3×5 per sound | understood; not expandable by id |
| SfxL .WoW (SFX, VOX) | Archive.cpp | WoWViewer SfxlArchive.cs:43; engine none | sfx.wow by `wowdump --roundtrip` (wowdump.cpp:137); **VOX\HUMAN/MARTIAN.WoW not covered** | none | count u32, read from the file, heap (ENGINE_LIMITS.md "Archive") | understood |
| KAT! (Dat.wow, MAPS.WoW) | Archive.cpp | WriteKat (Archive.h:62); WoWViewer KatArchive.cs:21 | `--roundtrip` on real files (TESTING.md:512, 1,043 FFUH entries); synthetic: WarMapTests.cpp:272, HooksTests.cpp:91 | entry +0 u32 "unknown" (Archive.h:5), kept as it is | count read from the file; cap **unverified** (0x414DE0 not in ENGINE_LIMITS). Loose files override only in `dat\`; maps only come from MAPS.WoW (ENGINE_LIMITS.md map table) | understood; adding entries untested against WoW.exe; entries sharing one offset (round 597, core/Repack: FILE_Load 0x415200 seeks to the offset and reads the length, the 32-byte labels unread) read the same |
| FFUH | Ffuh.cpp | Ffuh::Compress | CoreTests.cpp:62; `--roundtrip` re-encodes every entry the same | none | n/a | done |
| .spr | Sprite.cpp | EncodeSprite (one frame only); WoWViewer SprEncoder.cs (multi-frame) | engine: decode only (WarMapTests.cpp:272). WoWViewer *claims* byte-exact on 3 sprites (SprEncoder.cs:2), no test | ENGINE_LIMITS' 0xFF/0xFE sentinels don't match the engine's layout (Sprite.h:2-7); WoWViewer offsets "2 bytes out of step" (Sprite.h:7) | frame count u16, no cap found; mini-maps `%02d` | mostly understood; readers disagree |
| .cls/.atm | Landscape.cpp, TerrainView (patches) | LandMaker WriteCls/WriteClsAligned (LandMaker.h:45-55); WoWViewer CLSEncoder.cs:51 (patches the original) | WarMapTests.cpp:233 (made map reads back; not compared with a disc map) | header 0x0C, 0x18-0x20 partly (BATTLEMAP.md:99-110); Models.h:17-20 still says the patch data "isn't worked out" (out of date: BATTLEMAP.md:193) | size u32, no check, but must match the sector's original size (war map tables in the exe); patches ≤65,535 | understood; packable (Package.h) |
| .nsb scenery | Scenery.cpp | WriteScenery (Scenery.h:30) | WarMapTests.cpp:272 (synthetic) | sizes of types other than scenery, trees and bridges unknown (ENGINE_LIMITS.md "Scenery") | count u32, no cap found | partial |
| .wof | Models.cpp, WofView | Export ApplyMeshes (adds geometry to pieces that exist); WoWViewer WOFEncoder.cs | `wowdump --objcheck`: all 145 models (MODELS.md:70); TextureTests.cpp:238 | header 0x04-0x30 partly; piece flags apart from 0x20 | ≤255 verts/faces per piece, ≤32,767 total (ENGINE_LIMITS.md). Pieces: 32767 there vs "up to 500" in MODELS.md:10 (**conflict**). New pieces not supported | editable within its pieces |
| .iob | Models.cpp | texture pack paints the atlas (TextureTests.cpp:87); WoWViewer IOBEncoder.cs:52 | none | header 0x12/0x16 "height(?)" (Models.h:12) | **unverified** | partial |
| .fnt | Font.cpp | WoWViewer FNTEncoder.cs (pixels only, header cloned) | none | none known; WoWViewer reads the table from 0x08, the game from 0x0A (Font.h:6) | glyph count u16; glyph = char+32, so 224 at most in Latin-1 (**unverified** cap) | understood; WoWViewer off by 2 |
| Saves (Human/Martian.nnn) | SaveFile.cpp | SaveFile::Write; WoWViewer SaveEditorForm.cs:726 | SaveTests.cpp:52 (synthetic); Human/Martian.000 by `wowdump --resave` (TASKS.md:61) | HRSH/MRSH research, sector economy, DMGL, each object's battle part carried as opaque bytes (SaveFile.h:4-6) | 5 slots; ≤5 battle units per object (SAVES.md:39; the format holds 256, which crashes WoW.exe); `--convert-save --group-most` splits groups | understood where edited; bridge exists |
| SHH / LANDR .INT / dith.dat / .smk | ShadeTable.cpp, Smacker.cpp | no | none | — | 13 shade variants fixed (ENGINE_LIMITS.md) | read-only |

## Notes
- **The owner's premise "the original just wouldn't notice extra entries" (TASKLIST.md:154) does not hold for the id tables.** TEXT (1333), SFX (450) and the unit table (1009) are full or nearly full on the disc, and nothing shows the loaders checking bounds (MODERN.md:614 says TEXT "would write past its table"). The real room is in the gaps: ~86 unit ids, AI 631-695, about 116 SFX samples per side, and counts that are read from the file (archives, scenery, models, map size).
- **Fixed in round 425**: CopyLanguageText used to write the engine's own ids (1400 up) into the install's TEXT.ojd,
  which the launcher's "Play with the original" WoW.exe also reads, past its 1333-id table. It now writes only ids
  inside the original's table; the engine's own strings are built in (core/EngineText.h, five languages) and used
  wherever TEXT.ojd hasn't them. An install merged before is written back to WoWRevived's TEXT at the launcher's next
  start.
- **Sprites, measured (round 425)**: the engine's run-length encoder writes every one of an install's 455 sprites
  (241 single-frame, 214 multi-frame) at exactly the original's sizes, with identical pictures; the archives are
  99.6-100% entries. The original's encoding is as tight as its scheme goes.
- ENGINE_LIMITS.md "Terrain": 0x4EAEC8 is the sector table's map name (part06.md:481), not a tile-name table.
- WoWViewer's TEXT writer keeps the first 0x289 bytes and assumes the same entry count and only string records after them (Reusables.cs:48-65). It can't add strings, and a type 3/4 record after 0x289 would break it (unverified whether one exists: 71 type-4 records are on the disc).
- No byte-exact test runs in CI on real data. `--roundtrip`, `--resave` and `--objcheck` are manual tools.

## Gaps worth closing (ranked)
1. ~~**OBJ.ojd / AI.ojd / SFX.ojd / TEXT.ojd writers**~~ (done: AI.ojd round 490, core/AiOjd; all four round 491, core/OjdFile, one record form with each file's opcode table; `wowdump --ojdcheck` round-trips each disc file with every field set again, in check_formats.py).
2. **Bounds-check proof** for each loader (0x414410, 0x437750, 0x441580, 0x463D10, 0x40E7A0 GType size, 0x414DE0 KAT count), recorded in ENGINE_LIMITS.md with each table's free ids. An editor should refuse ids past them.
3. ~~Keep engine-only TEXT ids away from any WoW.exe~~ (done in round 425, above).
4. **Run the real-data round trips in ctest** when the game folder is there. Add VOX archives, fonts, sprites (engine multi-frame encoder) and IOB.
5. (Round 431: the stale comments put right, AiTable.h, Models.h, SoundTable.h, ENGINE_LIMITS.md's map name table, MODELS.md's piece limit.) **Name the unknown OBJ fields** (records 6/10-13, field52/56/28/4C/92/98/A1-A4) and the WOF/IOB/CLS header words. Fix the stale comments (AiTable.h, Models.h:17, SoundTable priority) and the WoWViewer FNT/SPR offset bugs.
6. ~~Settle the WOF piece limit~~ (round 431: 500 the game's own models' most, 32767 the loader's) and the .nsb object sizes beyond the three known classes.
