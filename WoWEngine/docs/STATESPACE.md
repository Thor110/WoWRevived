# WoWEngine's state space, as it stands (update 315; the manifest brought up to date in update 324)

The owner: "everything is a state space", and (update 325) "everything should aim for its own state space": this file
is WoWEngine's own, complete in itself and needing nothing outside the engine (HANDOFF.md "Sieve is optional"). The
owner's ethos for it (update 326), which the engine follows without taking Sieve in: files and saves trimmed to what
they hold, and save states that translate and scale, from the original engine and its architecture to new
translations, trimmings and enhancements, as far as the systems of the day allow. And for every option (update 328): a
modern default, the original's way one setting away, and an off switch (the music, say: Sound's music box). Before WoWEngine is sieved (its saves and files trimmed to what they hold,
its settings made ranges, its versions given a manifest: docs/HOOKS.md, Potentia's Sieve/engine/hooks.md), this is the
inventory of what varies in it today and how far: each dimension, its range, and where it's kept. It is the base a
version manifest is written from (HOOKS.md "Version manifests"); a dimension added later is a line added here.

## The picture

| Dimension | Range now | Where |
| --- | --- | --- |
| View size | 13 sizes, 640 x 480 to 1920 x 1080 (`Modes`); the menus centred, never scaled past what fits | FrontEnd.cpp, MODERN.md "Resolution" |
| HUD scale | 50% to 300% (`[Modern] "HUD scale"`), capped so the panels fit the view: at 640 x 480 it can't grow | MODERN.md, C4 |
| Menu scale | as large as the view allows (225% at 1920 x 1080) | MODERN.md |
| Battle zoom | steps in and out, R resets (`[Modern] "Battle zoom"`) | MODERN.md |
| Frame rate | the game's 30 updates a second (fixed: "Game Frequency"); drawing as fast as vsync allows | main.cpp |
| Projection | 2.5D: an isometric land of height cells, buildings as pre-rendered pictures (IOB), vehicles as 3D models (WOF) seen from one angle; scenery as sprites | BATTLEMAP.md |
| Assets | the game's own, Enhanced Assets (2x HD sprites), PNG overrides at 1x-8x, texture packs, OBJ/glTF models | TEXTURES.md, OVERRIDE.md |
| Colours | each sprite through its own palette and shade tables; a civil war's other side turned 150 degrees in hue (one constant) | PLAN I10 |

## The rules (what changes play)

196 settings in WoWRevived.ini, each with its default and description (`core/SettingsTable.h`, the documented ini):
54 `[Tweak]` (the game's balance), 23 `[Vehicles]` (driving), 10 `[BattleMap]`, 4 `[Game]`, 19 `[Modern]`, 32
`[Keys]`, 21 `[Colours]` and the rest for the screen, sound, events and menus. The ones that change play are the
network match's rules (`MatchRulesText`: Tweak, Vehicles, BattleMap, Game and the Modern Gameplay rules), hashed as
the **rules fingerprint** (8 hex digits) beside each save and in each record.

**Modern Options** (how it looks and handles): sticky popup menus, war map status strip, selection keys, more save
slots, battle zoom, HUD scale, menu scale, Enhanced Assets, original Display Settings, menu fade, Discord, windowed,
stretch, system pointer, input recording. **Modern Gameplay** (the rules): upgraded buildings in battle, unlimited
building, bridges stay broken, bridge control, building from the war map, enemy bases outlast their HQ, skip
briefings. **Accessibility** as a group of its own doesn't exist yet: the nearest are the HUD and menu scales, the
system pointer, sticky popups and selection keys (an idea: PLAN I9's keyboard screen, larger text, colour choices).

## The game

| Dimension | Range now | Where |
| --- | --- | --- |
| Sectors | 30 (the war map's own: borders, neighbours, sites from the executable and AI.ojd) | WarMapData.h |
| Sides | Humans, Martians; civil wars (each faction against itself) | MODERN.md "The civil wars" |
| Unit types | per faction, each in an upgrade chain of up to 3 generations (OBJ.ojd) | ObjOjd.h |
| Units to an object | any (the save's BMOL count is 32 bits); the original made 1-5; skirmishes 1-256 | BATTLEMAP.md "the lens" |
| Units in a sector | the type's limit (OBJ.ojd record 52, 20 or 12), or none (Unlimited building) | Production.cpp |
| Research | each side's tree of items, by generation in skirmishes | Research.h |
| Save slots | 1-5 (the original's), 1-999 (More save slots), and the kinds: regular, civil war, custom, network | SaveGame.h |
| Players | one against the computer; two over a network (lockstep); one playing both (the editor) | NETWORK.md, SKIRMISH.md |

## The seeds

A skirmish's settings line (core/Skirmish.h, version 1): kind (battle, campaign), side, role, sector 1-30, the
attackers' neighbour, hour 0-23, forces (3 sizes), base (3 levels), weapons (generation 1-3 each side), units to an
object (0 or 1-256), Britain's balance (4 shapes), and the seed (64 bits, 13 characters). Each setting left random is
drawn from its own stream; the format is fixed (a test pins a known seed's draws).

## The files

| File | What's known of its padding |
| --- | --- |
| Saves (the original's layout) | the debug heap's `0xCD` fill in the two unset values after each battle object's id (MakeUnit / MakeBuilding); the 36-byte name's tail after its NUL is unchecked |
| `DAT\Dat.wow`, `MAPS\MAPS.WoW` (`KAT!`) | each 44-byte table entry's name followed by `0xCD`; each entry's data preceded by a 32-byte name padded with `*` (Sieve engine/wow.md) |
| `SFX`, `VOX` (`SfxL`) | none found: the data follow the table without gaps |
| Records, settings lines, `.rules` | text, nothing padded |

Whether the original game accepts a file with its padding trimmed (or zeroed) is untried: the original reads
the tables by fixed sizes, so a trimmed archive would have to be expanded back before the original sees it. The
engine could read a trimmed form directly once a padding map exists (HOOKS.md).

## The manifest (a file since update 316: `WoWEngine --hooks`)

    manifest 1
    game wowengine 0.3.3
    update 337
    hooks 1
    record game-record 1
    settings-line 1
    view 640x480..1920x1080
    hud-scale 50..300
    tick-hz 30
    sectors 30
    generations 3
    units-per-object 1..4294967295
    skirmish-units-per-object 1..256
    save-slots 1..999
    original-save-slots 1..5
    rules-fingerprint fnv1a64-8hex
    padmap 1

(`src/core/Hooks.cpp` `CurrentManifest`; the update number is `WOWENGINE_UPDATE` in CMakeLists.txt, raised with each
update. `--check-manifest <file>` compares another manifest with it, range by range.)

## The numbers that tie it together

Each delivery is numbered: **WoWEngine-update-NNN** (here), **Potentia-update-NNN-RRR** and
**ALTEngine-update-NNN-RRR** (the owner, updates 315 and 321; RRR is the round, this engine's update), each round a
line in the shared log, SIEVE-UPDATES.md at the top of all three repositories. The owner's intent: these numbers go into each project's manifest, so a save, a record or a
build names the update it came from, and the sieve can work backwards and forwards through every version of every
game that joins it.
