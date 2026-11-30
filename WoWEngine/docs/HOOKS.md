# Game hooks (update 310): a game as a seed and a record, for Sieve

The owner's aim (updates 308-310; Potentia's Sieve/docs/IDEAS.md 19.257-19.261): every game is a seed; a played
game is its seed and a record of what was done; and a store such as Sieve can keep any of them, check them by replay,
and sieve them to their minimum "through not just compression but procedural nature game style save systems and
design systems". This file is the plan for the small, engine-neutral **hooks** that let an engine hand that to Sieve:
the same for WoWEngine and for ALTEngine (Alien Trilogy Resurrection, the owner's other rebuild). Nothing here
compresses anything; that waits until each game is right (Sieve's engine/README.md: game formats stay out of
Sieve's core; a hook reader is a tool beside it).

## What each engine has already

| | WoWEngine | ALTEngine |
| --- | --- | --- |
| A seed | the skirmish settings' line and seed (`core/Skirmish.h`), the game's srand from it | the original's six-word generator (`src/Game/OriginalRandom.h`), fixed at each level's start: the level, difficulty and rules are the seed |
| A record | `SaveGame\Skirmish.rec`: the settings, then one order a line with its tick (SKIRMISH.md "Records"); the network game's commands (`game/Command.h`) | the attract demos' input (`src/Game/DemoPlayback.h`: 900 u16 words a demo); no recorder yet |
| A state checksum | `WarMap::Checksum`, `BattleMap::Checksum` (FNV-1a 64), `--checksums`, `WOWENGINE_BATTLE_CHECKSUMS` | none yet |
| A rules fingerprint | `<save>.rules`, in records and the history (SKIRMISH.md) | `Bootstrap/SessionRules.h` is the list to hash |
| Saves | the original's format read and written exactly (`core/SaveFile.h`) | `slotN.json` (`src/Game/SaveGame.h`) |
| Padding known | the debug heap's `0xCD` fill after each battle object's SELO id; the archives' `0xCD` table fill and `*`-padded names (Sieve engine/wow.md) | `src/Formats/LevelTrim.h` (MAP0 to MAPT, a table of dropped bytes), Notes/unread-bytes-notes.txt |

## Game Hooks v1 (the spec)

Plain UTF-8 text, LF line ends (CRLF read too); a key a reader doesn't know is skipped.

**A record, `<name>.rec`:**

    game-record 1
    game wowengine 0.3.3              (the game's id, lower case; the engine's version)
    hooks 1
    rules 1A2B3C4D                    (the rules fingerprint)
    tick-hz 30                        (simulation ticks a second; ALTEngine's 69.74)
    start seed                        (seed | level <n> | save <sha256 of the canonical save>)
    settings v1 seed=4F2A-... kind=battle ...   (the engine's own line; opaque to Sieve)
    ---
    36 270 0 3780 5771 0 0 0 0 | 0    (an order: its tick, then the engine's own text)
    =30 9F3C0A11E2B4D5F6              (=tick and the state's checksum, 16 hex)
    end 690 result=held =690 0123456789ABCDEF

Order lines start with a digit, checksum lines with `=`; the engine chooses how often (30 ticks suggested).

**The rules, `<save>.rules`:** the fingerprint on the first line, then the `key=value` settings it hashes.

**A padding map, `<file>.padmap`:**

    padmap 1
    file Dat.wow size 25283808 sha256 <hex>
    <offset> <length> <kind> [value]

with `kind` one of `fill <byte>` (as `CD`), `zero`, `namepad <byte>` (as `2A`, `*`), `fixed <hex bytes>`,
`never-read` (content no one reads, kept exactly) and `runtime` (cleared when used).

**The canonical export, `<file>.content`:** the file without its `fill`, `zero`, `namepad` and `fixed` ranges (the
rest kept, or put in a `.residue`), such that expanding the content with the map gives the file back byte for byte;
each engine's tests prove it. A JSON save exports with its keys sorted and no spaces.

**On the command line, headless:** `--hooks` (the game, version, hooks version and rules fingerprint),
`--replay <rec> --verify` (exit 0 when every checksum matches, else the first tick that differs), `--checksums
<file>`, `--padmap <file>`, `--export-canonical <file> <out>`.

## What Sieve would do with them

- A record: stored as a text line, named by its SHA-256 and its header; the same header and orders are the same
  game, kept once. A folder of records is a test suite (IDEAS 19.258): replayed against each build, keeping the
  ones whose checksums change. The checksums can be worked out again, so they cost only their check.
- The rules: records grouped by them; a record is checked only against the same engine version and rules.
- A padding map: the content packed, the map kept; the padding costs next to nothing.
- The canonical export: one address for each content, so saves that differ only in padding are one.

Sieve already has exact packing with every file checked, archives opened and made again byte for byte (WoW's
FFUH understood, engine/wow.md), lines with addresses, seeds, and exact replay of training. It has nothing for
games yet, by design.

## The steps (hooks only)

WoWEngine:
1. The record's header (`hooks`, `tick-hz`, `start`) and its checksum lines, the old record still read. *Done in
   update 310* (format `record 2`, below).
2. `--replay <rec> --verify` headless, and a test.
3. `--hooks`.
4. A padding map for saves (the SELO pairs' `0xCD`; the name's tail once checked) and for `KAT!` archives, with a
   round-trip test.
5. The canonical export.

ALTEngine (written to its Notes, for its own sessions):
1. A recorder: each tick's input to a `.rec`, played back the way `DemoPlayback` plays; first settle how analogue
   mouse input becomes a fixed value a tick.
2. A state checksum (the player, creatures, doors, lifts, cells, the generator's six words and its draw count),
   behind a flag, and a test that one record run twice sums alike (first check the simulation steps at a fixed rate).
3. A rules fingerprint over `SessionRules`, the testing options and the version, in the slot's JSON and the record.
4. `--padmap` from `LevelTrim`'s table, `never-read` kept as residue so the trim is exact.

To wait: any compression, or Sieve code that knows a game's formats; WoWEngine's war map and network records and
signed saves; ALTEngine's lockstep and full snapshots; the layers of detail (IDEAS 19.259) and the auto-updater
(19.260).

## Version manifests (the owner, after update 311)

Each hook file names its version (`game-record 1`, `hooks 1`, `padmap 1`). The owner's idea goes further: a
**version manifest** that says, for each version, how wide each count is (a byte for up to 256 units to an object, two
for up to 65,536, and so on), the map sizes, the resolutions and the rest, so files scale "from min to max bytes per
the version manifest", and a reader that meets a version beyond what a game can hold refuses it gracefully and
says why (where a game can't tell, an outer check, Sieve's or an AI's, may have to). The manifest's own version is
then a gauge of how far each game's numbers reach. Not built; the version words in each file leave the room.

## Attribution

The owner: Sieve aims to record every contribution as exactly as it records everything else, from the libraries and
their licences (SDL3, stb_vorbis, cgltf: readme/THIRD-PARTY.txt), the people and the AIs who built each part, to the
testers' reports and the players' suggestions (named in docs/TESTING.md and MODERN.md "Ideas from players"). A hook
file can carry it the same way: a `by` line naming who made a record, a campaign or a padding map.

## The record format in WoWEngine (update 310)

`Skirmish.rec` now writes the v1 header above with `game-record 1` and `game wowengine <version>`, then the settings
line, `---`, the orders, a checksum line every 30 ticks of the battle, and `end <tick>`. The reader still takes the
older `WoWEngine skirmish record 1` files.
