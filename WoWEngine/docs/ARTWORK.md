# The game's artwork and data files

A catalogue of what *Jeff Wayne's The War of the Worlds* (1998) ships, as seen in an Italian install: what each
file is, what it shows and where WoW Engine uses it. It is for anyone reskinning the game, writing a mod or adding a
feature to WoW Engine that needs a picture.

**How it was checked.** `wowdump DAT/Dat.wow <folder>` lists and extracts the archive. `wowdump --obj OBJ.ojd`
prints the graphics table (GTypes): each id, the file and its shade slot. Sprites were decoded as `src/core/Sprite.h`
describes and coloured with the screen's shade table at level 0 (`src/core/ShadeTable.h`, `src/core/ShadeGroups.h`),
then looked at. Level 0 is not always the level the game draws with, so colours in the previews can differ from the
game (effects in particular come out dark). A use is only stated where it was found in `src/` or in the GType table.
Guesses are marked *(guess)*.

## Schema

Each entry gives:

| Field | Meaning |
|---|---|
| **Name** | the file, or a pattern (`RBH*.spr`); `H`/`HU` = Human game, `M`/`MA` = Martian game |
| **Kind** | `.spr` sprite, `.fnt` font, `.iob`/`.wof` model, `.shh/.shm/.shl` shade table, `.pal`, `.int`, `.raw`, `.dat`, `.smk` movie, sound |
| **Size / frames** | width x height, frame count (from the sprite header) |
| **Shows** | what the picture is |
| **Used by** | the GType (from OBJ.ojd) and the WoW Engine source that draws it |
| **Use for** | *ideas* for WoW Engine's own interface. These are suggestions, not things the engine does |

## What is in the install

| Where | What | Count |
|---|---|---|
| `DAT/Dat.wow` (KAT!) | 395 `.spr`, 349 `.iob`, 145 `.wof`, 18 `.fnt`, 149 `.shh` + 150 `.shl` + 149 `.shm` shade tables, 16 `.pal`, 21 `LANDR*.int`, 7 `.raw`, `DITH.DAT`, `DIV_TAB.DAT`, `B15.HSM`, `B16.HSH` | 1403 |
| `DAT/` loose | `1.nsb`-`30.nsb` (each sector's scenery, `src/core/Scenery.cpp`), `Credits.spr` and `hu_month.spr` (loose copies that take the archive's place) | 32 |
| `MAPS/MAPS.WoW` | `LAND<n>.CLS` + `LAND<n>.ATM` (30 battle maps' land), `HMIN<n>.SPR` / `MMIN<n>.SPR` (30 mini maps each side) | 120 |
| `SFX/sfx.wow`, `VOX/human.wow`, `VOX/martian.wow` (SfxL) | sound effects; Human and Martian speech | 202, 153, 152 |
| `FMV/`, `FMV-Human/`, `FMV-Martian/` | Smacker movies | 8 |
| `OBJ.ojd`, `SFX.ojd`, `AI.ojd`, `Text.ojd` | tables | 4 |

## Catalogue

### Menu backgrounds and full screens (640 x 480, 1 frame)

| Name | Shows | Used by |
|---|---|---|
| `humanbd.spr`, `martbd.spr` | main menu backdrops: a dark red-lit room (Human); a purple Martian machine (Martian) | GType 0x36F (human); `frontend/Resources.cpp`, `FrontEnd.cpp`; per-size copies in `dat\extra\<w>x<h>\` |
| `legal1.spr`, `legal2.spr`, `LEGAL.SPR` | legal text; Dolby Surround screen; a "Legals Screen" tripod placeholder | 0x36D, 0x36E, 0x12; `frontend/Splash.h` |
| `SEPIATIT.SPR`, `TITLEFMV.SPR`, `HUMANFMV.SPR`, `MARTNFMV.SPR` | sepia title with tripod; stills marked "FMV sequence goes here" | 0x13, 0x16, 0x17 |
| `gtlogo.spr`, `RAGELOGO.SPR` (160x48) | publisher and developer logos | 0x36C, 0x14 |
| `HU_BRIEF.SPR`, `ma_brief.spr`, `madbrief.spr` | Briefing / Debriefing backdrops (papers on a desk; Martian) | 0x91; `frontend/Briefing.cpp` |
| `HU_RSCH.SPR`, `hu_rscht.spr`, `MR_RSCH.SPR`, `res_wire.spr` | research screen backdrop, its top layer, Martian version, the lamp's wire | 0x85, 0x86, 0x88; `frontend/ResearchScreen.*` |
| `cd_sep1.spr` | sepia CD Player backdrop (a gramophone horn) | 0xAF; `frontend/CdPlayer.h` |
| `cd_bd1`-`cd_bd7.spr` (320 wide) | per-track pictures for the CD Player | 0xAB-0xAE; image keys in `platform/Discord.cpp` |
| `BIGBLACK/BIGBLUE/BIGGREEN/BIGRED.SPR` (1600x1200) | flat colour fills | 0x5C-0x5F; 0x5C is the Fullscreen View's fade (`FrontEnd.cpp`) |
| `topfade.spr`, `botfade.spr` (640x32) | edge fades | 0x60, 0x61 |
| `credits.spr` (644x5692) | the scrolling credits, hidden team picture at the end | 0x344; `frontend/Credits.h`, docs/FRONTEND.md |

*Use for:* the launcher already shows `humanbd`/`martbd`/`legal*` (`launcher/main.cpp`). `BIGBLACK` is a ready dimmer
for modal dialogs *(idea)*.

### Buttons, frames and menu controls

| Name | Size / frames | Shows | Used by |
|---|---|---|---|
| `BIGMNBUT`, `BIGMNBTA`, `bigmnbtb` | 352x32 / 3 | main menu button: outline; dark glass states | 0x38-0x3A; `frontend/Menu.cpp` |
| `MEDMNBUT`, `MEDMNBTA` | 200x32 / 4 | medium button and glass | 0x36, 0x37 |
| `HUGEBUT`, `HUGEBUTa/b`, `hugetit(a)` | 540x32 / 3; 540x56 | wide button; title plate | 0x3B-0x41; `Menu.cpp` (style 2) |
| `WIDEBUT(A)`, `SLIMBUT` | 400x32 / 3; 250x15 / 3 | wide and slim buttons | 0x43, 0x44, 0x42; `Menu.cpp` (style 1 = 0x43) |
| `TITBDMM(A)` | 352x56 | menu title plate | 0x3E, 0x3F |
| `chkbox`, `chkboxa` | 32x32 / 4 | red X, red X lit, green tick, green tick lit | 0x49, 0x4A (not drawn by the engine) |
| `chkbox2(a)`, `chkbox3(a)` | 270x32, 352x32 / 4 | the same tick/X with a long plate | 0x4B-0x4E; `Menu.cpp` |
| `slidr`, `slidra`, `hugesld(a)` | 352x32 / 22; 520x32 / 22 | slider: knob at 11 positions, with and without track | 0x345-0x348; `frontend/Screen.cpp` |
| `popbut1`, `popdiv1`, `crdivide` | 150x12 / 3; 150x6 | popup menu item bar, dividers | 0x4F, 0x50, 0x51 |
| `CARET8` | 8x24 / 6 | text caret | 0x52; `Screen.cpp` |
| `Hprbut1/2(a)`, `mprbut*` | 280-310 wide / 3 | promotion list rows *(guess from the name)* | 0x45-0x48 |
| `CD*BT`, `cd_hl`, `cdhead`, `cd*alp` | see icons | CD Player transport buttons, track highlight, glass | 0x9C-0xAA; `frontend/CdPlayer.cpp` |
| `HUD-UL/UM/UR/BL/BM/BR` | 64-128 wide | the Martian HUD's frame pieces, unused by the PC game; drawn round a ridden Martian in Walk about (round 549) | 0x62-0x67 |
| `hmframe`, `MMFRAME` | 122x290, 121x130 | war map panel frame (copper / Martian) | 0x80; `warmap/WarMap.cpp` |
| `HBuildB1/B2`, `MBUILDB1/B2` | 132x340, 44x190 | the build window's column and list | 0x2FA, 0x2FB; `warmap/BuildWindow.cpp` |
| `hu_event`, `MA_EVENT`, `ma_scrn` | 366x185, 394x86, 371x122 | war map event message window | 0x68, 0x69; `WarMap.cpp` |
| `hu_buton`, `MA_BUTON` | 207x67 / 4; 80x18 / 4 | the event window's button (a bugle on a copper plate) | 0x6A; `WarMap.cpp` |

### Panel icons: war map

| Name | Size / frames | Shows | Used by |
|---|---|---|---|
| `UNIT-BUT`, `MAN-BUT`, `RES-BUT` | 36x58, 36x54, 42x60 / 4 | Unit View (tanks), Construction View (gears), Resource View (a factory) | 0x33, 0x35, 0x34; `WarMap.cpp` |
| `rese-but`, `MRESRCHB` | 50x36, 41x22 / 4 | Research button | 0x341; `WarMap.cpp` |
| `MUNITS`, `MFACT`, `MCOG` | 35x30, 32x31, 36x28 / 4 | Martian equivalents (green screens) | Martian GTypes |
| `Hmessage`, `MMESSAGE` | 34x36 / 4 | messages: a clipboard; "Msg" text placeholders | 0x342 |
| `HREPEAT`, `MREPEAT` | 11x8 / 6 | x1-x5 and infinity repeat badges | 0x6B; `BuildWindow.cpp` |
| `HPROMOTE`, `MPROMOTE` | 11x13, 6x5 / 4 | small up triangle | 0x2FC |
| `HBBup/down`, `HBTup/down`, `MBB*`, `MBT*` | 58x37, 32x16 / 4 | big and small up/down triangle buttons, copper | 0x2FD-0x300; `BuildWindow.cpp` |
| `HU_CALEN`, `hu_am_pm`, `hu_month`, `HU_TIME`, `hu_numbr`, `hu_num03`, `hu_twirl`, `hu_pend` | various | calendar, clock faces (144), months (60), digits, an animation of round weights *(guess: a pendulum)* | 0x93-0x9B; `WarMap.cpp`, docs/WARMAP.md |
| `hu_speed`, `MA_SPEED` | 120x58, 65x26 / 22 | game speed dial, 11 settings x 2 (lit) | 0x97; `WarMap.cpp` |
| `MA_WORLD`, `MA_SPIN` | 30x30 / 24; 9x12 / 50 | a turning globe; green rolling digits | Martian calendar |
| `HWM`, `MWM`, `HWMHI`, `MWMHI`, `CHI` | 1498x2544 | the war map of Britain, its sector map and highlight | 0x7D, 0x7E, 0x84; `WarMap.cpp`, `frontend/Earth.cpp` |
| `HMINI(HI)`, `mmini(hi)`, `HSECTOR`, `MSECTOR` | 100x170 / 1, 31 | the mini map and each sector's outline | 0x7F, 0x82, 0x83 |
| `BAR1-3`, `BARIND`, `bar-base`, `Steel`, `Coal`, `Oil`, `copper`, `helemen`, `coalind` | 16x100-203 | resource bars and their fills | 0xB4-0xBC; `WarMap.cpp` (0xB9 + kind) |
| `hu-mpad`, `MA-MPAD` | 210x295 | a blank pad *(guess: a notes or info panel)* | 0xB3 |
| `cselecth`, `cselectm` | 32x32 | the war map's selection corners | 0x54; `WarMap.cpp` |

### Panel icons: battle map orders and popup menu

`RBH*.spr` (Human, copper/white/red plates) and `RBM*.spr` (Martian, pink pods), **50x34, 2 frames**
(normal, lit; `RBMRSRCH` and `RBMXplsv` have 4). GTypes 0x1C-0x32 and 0x349-0x358. The engine draws them as the
popup menus' icons: Cancel 0x1C, Return to Warmap 0x2C, Information 0x2A (`battlemap/BattleMap.cpp`), Build 0x20,
Suspend 0x22, Resume 0x23, Cancel move 0x350 (`warmap/WarMap.cpp`).

Seen: `RBHattk` crosshair, `RBHAggro` / `RBHBsrk` / `RBHRtlt` tank + crosshair, `RBHAbndn` / `RBHXplsv` detonator,
`RBHbuild` crane, `RBHcncl` grey X, `RBHcnclM` crossed-out arrow, `RBHCtrlB` / `RBHFrze` / `RBHPulse` /
`RBHScare` gold X-like marks, `RBHgo` tick, `RBHinfo` "i", `RBHInfl` magnifier, `RBHrsrch` compasses and square,
`RBHrtrt` / `RBHChkn` tank retreating, `RBHrturn` return arrow, `RBHstop` black X, `RBHsusp` crossed-out crane,
`RBHtnnl` tunnel, `RBHvwmap` hills. **Blank in this install** (one flat colour, or all transparent on the Martian
side): `RBHhalt`, `RBHmove`, `RBHcamo`, `RBHrpair`, `RBHsmoke`, `RBHunit`, `RBHvwcon`, `RBHVwres`, `RBHvwUnt`,
`RBMMOVE`, `RBMRPAIR`, `RBMCAMO`, `RBMSMOKE`, `RBMUNIT`, `RBMVW*` except `RBMVWMAP`.

### Unit and building counters

| Name | Size / frames | Shows | Used by |
|---|---|---|---|
| `hu-cnt24`, `MA-CNT24` | 24x24 / 150 | each unit and building type as a tiny picture; **148 = X (idle / suspended), 149 = wrench (repairing)** | 0x76; `WarMap.cpp` (production icon), `BattleMap.cpp` (group icons) |
| `hu-cnt32`, `MA-CNT32` | 32x32 / 150 | the same on a round brown counter (148/149 empty) | 0x77; war map counters |
| `hu-cnt48`, `MA-CNT48` | 48x48 / 300 | the same on a square tile; 150-299 the greyed (unavailable) set | 0x78; `BuildWindow.cpp` |

Each type's frame comes from OBJ.ojd (`wowdump --units`, `ObjOjd::LoadUnitCounters`).

### Research

| Name | Size / frames | Shows | Used by |
|---|---|---|---|
| `res_d01`-`res_d30` | 334x234 | Human research blueprints (a drawing pinned on a board) | 0x301-0x320 |
| `RES_DET`, `RES_PHOT`, `RES_PROP`, `PGE_TOP`, `TAB_TOP`, `R_FOLD`, `R_DIVIDE`, `res_lamp` | | the folder, photo, proposals page and tabs | 0x87-0x90; `ResearchScreen.cpp` |
| `MR_DETAL`, `MR_PAGE`, `MR_PHOTO`, `MR_PROP`, `MR_TAB` | | the Martian versions | `ResearchScreen.cpp` |
| `RP_*.spr` (30) | 310x240 | Martian research pictures (coloured by `MRMR`) | not in the Human GType table |
| `RES_EXIT`, `mr_exit` | 54x57, 67x27 / 4 | exit: a brass lever; a Martian slot | 0x7C; `ResearchScreen.cpp` |

### Cursors (32x32 unless given)

`hnrmcurs` brass arrow (0x01), `hselcurs` / `hselplus` / `hselmns` brass select corners plain / + / - (0x02-0x04),
`hselec`, `ho-selec` (16x16 / 4, selection corners, 0x05, 0x06), `h-move` brass compass ring (0x09),
`h-attack` crosshair (0x0A), `hdontcur` red "not allowed" arrow (0x0B), `hwaitcur` 8-frame spinning hourglass ball
(0x0C), `hadd` / `hsub` / `hprom` arrow with + / - / up mark (0x0D-0x0F), `type` text I-beam (0x10),
`hove-ack` 48x48 / 7 red-and-white target pulse (0x1A), `hpower`, `hwpower` 10-frame coloured pips (0x07 drawn under a selection in `BattleMap.cpp`; *guess: strength*).
Martian: `NORMCURS` / `SELCURS` / `SELPLUS` / `SELMINUS` organic claws, `N-MOVE`, `N-ATTACK`, `MDONTCUR`,
`MWAITCUR` (red blob, 8 frames), `madd`, `msub`, `mprom`, `MOVE-ACK` (green star pulse).
The cursor table is `FrontEnd::DrawCursor` (`frontend/FrontEnd.cpp`); the battle map's selection drawing is in
`BattleMap.cpp`. Markers: `bld_mark` flag (0x11), `sub_mark`, `tun_mark`, `min_mark` (16x16 down arrows with a
sub, tunnel, mine, 0x359-0x35D), `HEXITARR` / `MEXITARR` (32x32 / 4: arrow up, right, down, left;
0x35E, `battlemap/Reinforcements.cpp`), `bomb` (0x370).

### Effects (battle map, palette slot 11 `BMEX` or 10/20)

| Name | Size / frames | Shows |
|---|---|---|
| `E01` | 64x64 / 15 | explosion ball |
| `EXPLOM40`, `EXPLOL50` | 40, 50 / 14 | explosions |
| `mush64/80/128` | / 14 | mushroom cloud |
| `BASICM64`, `BASICL80`, `BSCXM128`, `BSCXL150` | / 15-24 | blasts |
| `splsh32/50/80/120` | / 26-40 | water splash rings |
| `CRACKS16/M24/L32` | / 10 | ground cracks (`battlemap/Combat.cpp`) |
| `SMKWS32`, `SMKWL32`, `SMKFL32`, `SMKGS32`, `smksh32` | 32x32 / 8-24 | smoke puffs |
| `shock1` | 200x200 / 10 | shock wave |
| `tp_exp` | 64x64 / 17 | rings (a teleport or energy burst *(guess)*) |
| `ripple`, `w_froth`, `TWINK1-3`, `muck`, `gunk2`, `Dirt1`, `DIRTAN`, `BLACKB`, `BLACKD`, `TRESTUMP`, `BLOOD`, `project`, `BOTTOM2` | small | ripples, froth, glints, mud, dirt, scorch, tree stumps, shell flash (`BOTTOM2`, GType 0xFF, `BattleMap.cpp`) |
| `HEATRAY.RAW`, `GUNSHOT.RAW`, `HARROW1/2.RAW`, `MARROW1/2.RAW` | raw | beam and route-arrow textures (0x100, 0x101, 0x18, 0x19; `wowdump --arrows`) |

GTypes 0xBF-0x103. Which effect a weapon makes comes from OBJ.ojd's effect records (`battlemap/Effects.cpp`,
`Weapons.cpp`, `Combat.cpp`).

### Fonts

`E-F-4/8/12/16-W.FNT`, `E-F-4-WH`, `E-F-8-B`, `E-F-12-B` (Human sizes, white and black), `M-F-4/8/14/16-W`
(Martian), `HCNTFNT` / `MCNTFNT` (counter numbers), `TOOLTIP` / `MTOOLTIP`, `WFONTBIG`, `WFONTSML`, `TEST8X8`.
GTypes 0x6C-0x75 (class 7). Read by `src/core/Font.cpp`.

### Terrain, colours and tiles

| Name | What | Used by |
|---|---|---|
| `LAND<n>.CLS`, `.ATM` (MAPS.WoW) | each battle map's land | `core/Landscape.cpp`, `battlemap/BattleMap.cpp`; `wowdump --landscape` |
| `LANDR0-2{B,L,M,N,R,X,Y}.INT` | ground textures by terrain set and hour | `BattleMap.cpp` |
| `HMIN<n>`, `MMIN<n>.SPR` | battle mini map pictures | `BattleMap::SetUpMinimap` |
| `*.SHH/.SHM/.SHL` | shade tables (the real colours: 16-bit, 15-bit, 8-bit) per screen group: `HW*` war map, `HB*` briefing, `HR*` research, `BM*` battle map, `F1`-`F7`, `SE`, `CD*`, `LAND*`, `BMR*NA*` | `core/ShadeTable.cpp`, `core/ShadeGroups.h` |
| `*.PAL` (16) | 256 colours + blend table; the palette GTypes 0x2ED-0x2F9 name the groups | `core/Palette.cpp` |
| `B-SHAD01.RAW`, `DITH.DAT`, `DIV_TAB.DAT`, `B15.HSM`, `B16.HSH` | shadow, dither and lookup tables | `frontend/Resources.cpp`, `BattleMap.cpp` |

### Models

349 `.iob` (buildings and scenery: `tree*`, `red*` weed, `LH*_00F/30F/45F/60F/90F` London houses at angles,
`Abbey`, `Castle`, `Church`, the bases' parts `BC_*`, `EWP_*`, `HX_*`, `MB_*`, `TC_*` ...) and 145 `.wof` (units:
`AIRSHIP*`, `ironcl_*`, `tempes_*`, `fight_*`, guns, projectiles `Heat_r_*`, `projec_*`, shadows `SH_*`).
GType classes 1 and 2, `core/IsoObject.cpp`, `core/Models.cpp`, `core/WofMesh.cpp`; see MODELS.md and TEXTURES.md
(`wowdump --obj <archive> <out>` exports OBJ + MTL).

### Sounds (counts and kinds only)

`SFX.ojd` names 449 sounds: 69 ambient, 139 engine, 24 explosions, 27 special, 134 speech, 56 weapons. Archives:
`sfx.wow` 202 entries, `human.wow` 153, `martian.wow` 152. Music: `Music-Human/` and `Music-Martian/`, tracks 2-5
as WAV. Read by `core/SoundTable.cpp`, `platform/Sound.cpp`, `platform/Music.cpp`, `platform/Narration.cpp`.

### Movies

`FMV/RAGELOGO.smk`, `FMV/TITLE.smk`; `FMV-Human/` and `FMV-Martian/`: `INTRO`, `VICTORY`, `DEFEAT`. Smacker, read by
`core/Smacker.cpp`, played by `platform/Movie.cpp` (HD MP4 replacements: `platform/Mp4Movie.cpp`).

### Tables

`OBJ.ojd` (graphics table, units, weapons, effects: `core/ObjOjd.cpp`), `SFX.ojd` (sounds), `AI.ojd`
(`core/AiTable.cpp`), `Text.ojd` (strings, `core/TextOjd.cpp`; `wowdump --text` prints 1333 lines for this Italian one).

## Icons worth reusing for WoW Engine's own interface

All of these exist in every install, so a feature can draw them through the GType table (or `Resources`) without
shipping art. Sizes are width x height; frames count from 0.

| Icon | Name, frame | Size | In the game | Could mark *(ideas)* |
|---|---|---|---|---|
| **X (cancel / close)** | `hu-cnt24` frame 148 (0x94), also `MA-CNT24` 148 | 24x24 | orange X: a factory suspended / idle | the launcher's download **Cancel**, a close box on small panels |
| X, red | `chkbox` frame 0 (lit 1); `chkboxa` 0 | 32x32 | menu checkbox "off" | Cancel, a failed step in the updater |
| X button | `RBHstop` frame 0 (lit 1) | 50x34 | order icon (stop) | a large Cancel button |
| X, grey | `RBHcncl` frame 0 (lit 1); `RBMCNCL` | 50x34 | the popup menus' Cancel (0x1C) | close / dismiss |
| **Wrench** | `hu-cnt24` frame 149 (0x95), also `MA-CNT24` 149 | 24x24 | "being repaired" badge on a counter | settings, repair / verify game files, updater "fixing" |
| Gears | `MAN-BUT` frames 0-3 (states) | 36x54 | Construction View button | settings toggle *(the plate is tall; crop to the gears)* |
| Tick | `RBHgo` frame 0; `chkbox` frame 2 (lit 3) | 50x34; 32x32 | Resume order; checkbox "on" | done / installed / up to date |
| **Pause** | `CDPAUSBT` frames 0-3 | 22x39 | CD Player pause | the download's **Pause** |
| Play | `CDPLAYBT` 0-3 | 41x39 | CD Player play | Resume a download, start a movie |
| Stop | `CDSTOPBT` 0-3 | 41x39 | CD Player stop | stop a transfer |
| Previous / next | `CDPREVBT`, `CDNEXTBT` 0-3 | 41x39 | previous / next track | paging, carousel |
| Rewind / fast forward | `CDRWEDBT`, `CDFFWDBT` 0-1 | 64x64 | grey double arrows (not drawn by the engine) | replay speed, skip |
| Arrows | `HEXITARR` / `MEXITARR` frames 0 up, 1 right, 2 down, 3 left | 32x32 | reinforcement edge arrows | scroll hints; **down arrow = download** *(guess: nothing better exists)* |
| Up / down buttons | `HBBup`, `HBBdown` (58x37), `HBTup`, `HBTdown` (32x16), 4 states | | build list scrolling | list scrolling, version up / down |
| Down markers | `sub_mark`, `tun_mark`, `min_mark` | 16x16 | map markers | a small download marker *(guess)* |
| Info "i" | `RBHinfo` 0-1 | 50x34 | Information | help; stands in for a **question mark** (none was found) |
| Magnifier | `RBHInfl` 0-1 | 50x34 | an order (influence) *(guess)* | search, zoom |
| Clipboard | `Hmessage` 0-3 | 34x36 | war map messages | log, release notes, patch notes |
| Busy | `hwaitcur` 8 frames; `MWAITCUR` | 32x32 | wait cursor | download / unpack in progress |
| Repeat badges | `HREPEAT` 0-5 (x1-x5, infinity) | 11x8 | build repeat | loop / repeat toggles |
| Disc | none found; `cd_hl` is a highlight bar, `cd_bd*` are pictures | | | a disc icon would need new art |

## Interface icons by role (round 434)

So these don't go missing and can always be changed: WoW Engine names each icon it uses by its **role** (cancel,
repair, pause, play, download, ...), and `resources/UI-ICONS.txt`, shipped beside the programs, maps each role to a
sprite and frame from the table above. (Round 593, found reading the docs through: the file isn't read yet; the game
and the launcher still pick these sprites in their code, so for now only the PNG override below changes them. The
plan stands: code asks for the role, never the sprite.) A mod will change any of them three ways, none of which needs
the game's sprites at all:

- a `UI-ICONS.txt` of its own, in the mod's folder, read over the shipped one line by line (a role pointed at
  another of the game's sprites, or at a new `.spr` the mod brings in its `dat\` folder);
- a PNG replacing the sprite's picture itself (`<sprite>_frame_NN.png`, README-OVERRIDE.txt);
- a texture pack or a whole new sprite, as for any other picture.

The roles so far: cancel, cancel-large, fail, repair, settings, done, pause, play, stop, previous, next, download,
info, log, busy. A role a new feature needs is added to the file with its sprite, and written here.

## The Build List's icon sets (round 470)

The Build List's item pictures are GType 0x78 (a side's own file, Human or Martian), each type's frame its unit
table counter frame (record 23). Dumped from the Martian file (the owner: "there might be use cases for them all"):

- **Frames 0-149, the coloured set**: every type of both sides, each on its side's backing. In a side's own file the
  other side's types are there too, on this side's green backing (the owner's "green building icons ... just
  development leftovers"): pictures of the other side never shown in the game.
- **Frames 150-299 (0x96 on), the grey set**: the same pictures greyed, every type (the owner: the Human side's own
  icons, below). The game draws an item it can't
  build with these (0x4619A0); the editor draws the other side's types with them (`[Editor] "Other side's icons"=0`).
- **Frames 134-149**: empty placeholders (the backing only). (Round 512: each file has 300 frames, so there are no
  frames 300 on as first written; 131-133 are the Human mines, types 627, 628 and 630.)

The owner's reading (round 471): "the grey ones I believe are the human side ones ... as the martian green ones have
human units on some of them with slightly different colour renders, as mentioned they look to be development left
overs". So the grey pictures are taken as the Human side's own icons (the Human Build List's look), and the Human
units among the Martian file's green-backed coloured frames as leftovers from development: renders of the Human
units in other colours, never meant to be seen.

**Noted, to filter them out** (V034-PLAN.md 2.22): a list of the leftover frames, each a Human type's frame in the
Martian file's coloured set (found by the unit table: a type of faction 0 whose counter frame falls in 0-149 there),
kept out of every picker that shows icons (the editor's lists with "Other side's icons"=1, an icon browser, a mod's
icon tools), the grey frame used in their place. The Human file's own sets to be dumped the same way to see whether it
holds Martian leftovers too.

**Round 472, the Human file dumped**: the same layout (0-149 coloured on the Human side's brown backing, 150-299 grey,
300 on empty placeholders). Its Martian types are drawn as the Martians' own renders, not other colourings, so the
leftovers are the Martian file's Human types only. **Filtered** in the editor's Build Lists: `[Editor] "Other side's
icons"=1` draws those grey (the Human file's Martian pictures stay coloured); 2 shows the coloured set unfiltered.

Uses, each noted or built: the grey set for "can't build" (the game's) and for the other side's types in the editor
(round 469, built); the coloured set's other-side pictures as the other side's icons where colour matters
(`"Other side's icons"=1`, built round 470); the placeholders as room for new icons a mod brings (scenery, the pod,
natural features: V034-PLAN.md 2.20, noted), through the PNG override (OVERRIDE.md) frame by frame.

## Each frame's use (round 515)

`wowdump --icon-frames OBJ.ojd` lists both files' frames by use (core/MadeIcon.h FrameUses): picture, grey, the
other side's render (the Human file's Martian types, drawn by the editor's and both sides' lists), leftover (the
Martian file's Human types, never drawn), the other side's grey, backing (134) and empty. With the English OBJ.ojd
the frames nothing points at, 12, 24-26, 95 and their grey copies, are the backing alone as well: 41 empty frames in
each file. A pack can leave the 65 leftovers out without changing anything the game draws.

## Made icons (round 512)

The types with no picture of their own (frame 0, the first rifleman's: 390 of them, the scenery, houses, lamps, trees,
rocks and the pod) get one made by `WoWEngine --make-icons [folder]`: each set down in a hidden battle, drawn as the
battle draws it and cut out (BattleMap::CutOutScenery), cropped, made to fit 40 pixels (never larger), centred on the
side's empty frame 134 in the war map's colours, and written as Icons/Made/hu-cnt48_type_NNNN.png and ma-cnt48_...
(349 a side; 41 draw nothing), with hu-cnt48_sheet.png and ma-cnt48_sheet.png of them all. Read through the loose
folders, so a mod's Icons/Made takes the place of the made ones. Drawn in full colour where the game would draw the
type's frame, with [Modern] "Made icons" on (core/MadeIcon.h, Resources::MadeIcon).

## Everything WoW Engine adds is an option

What WoW Engine draws beyond the original is switched by settings (MODERN.md); with them off, the game's own
pictures appear as they did. New artwork fits the schema above:

- **PNG overrides** (OVERRIDE.md): a sprite's frame replaced by `<name>_frame_<NN>.png` (or `<name>.png` for one
  frame) in the game's or engine's `dat` folder, read while Enhanced assets is on (`frontend/Resources.cpp`). An
  entry here gives the name and the frame number to use.
- **Texture packs** (TEXTURES.md): the `.iob`/`.wof` models' textures and new shapes, `core/TexturePack.cpp`.
- **Mods** (`frontend/Mods.cpp`): a folder in `Mods` laid out like the reskin dump, on or off in Game Options.
- **Loose files** take the archive's place, as `DAT/Credits.spr` and `DAT/hu_month.spr` already do in this install.

A new picture should be documented with the same fields: name, kind, size and frames, what it shows, what draws it,
and whether it replaces a game file or is new.
