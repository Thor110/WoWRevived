# Game hooks (update 310; made the engine's own in update 327): a game as a seed and a record

Every game already has its own state space, in its own native shape; these files are WoWEngine's description of
its own, in the engine's own words: a played game as its seed and a record of what was done (checked by replay), the
rules beside each save, the padding in its files, the save versions it knows, and a manifest of how far each of its
numbers reaches. They need nothing outside the engine and serve the engine first: replays, tests, save checks, the
save bridge (docs/SAVES.md) and the launchers. Any catalogue may read them as they are; none is required. (Until
update 327 this file was written toward one such catalogue, the owner's Sieve; that is now only one possible reader,
optional and never on: HANDOFF.md "Sieve is optional". The sections below keep their history.) The same kind of
files suit ALTEngine (Alien Trilogy Resurrection, the owner's other rebuild), in its own native shape.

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

Plain UTF-8 text, CRLF line ends as the engine writes them (LF read too); a key a reader doesn't know is skipped.

**A record, `<name>.rec`:**

    game-record 1
    game wowengine 0.3.4              (the game's id, lower case; the engine's version)
    update 592                        (the engine's update number)
    hooks 1
    rules 1A2B3C4D                    (the rules fingerprint)
    data ...                          (the data it was played with, the editors' saved changes among it: round 491)
    tick-hz 30                        (simulation ticks a second; ALTEngine's 69.74)
    start seed                        (seed | level <n> | save <sha256 of the canonical save>)
    settings v1 seed=4F2A-... kind=battle ...   (the engine's own line; opaque to Sieve)
    ai both                           (only when the computer began on both sides: a demo battle taken over, round 572)
    cheats <words>                    (only when typed cheats were on: update 335)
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

**On the command line, headless:** `--hooks` (the version manifest: the game, version, update, hooks version and
each range), `--replay <rec> --verify` (exit 0 when every checksum matches, 1 with the first tick that differs, 2 when
the record can't be played), `--skirmish "<line>" --arena <ticks>` (both sides the original's AI, one result line;
docs/ARENA.md), `--check-manifest <file>` (0 within this build, 2 beyond it, 1 not a manifest),
`--check-save <file>` (1 when it isn't a save; a line for each target game since update 327), `--convert-save <save>
<out> [--slot n]` (the save in the original's form, docs/SAVES.md; 1 when it can't be), `--padmap <file>`, `--draw-script <script> <out.png> ["<seed line>"]` (a war map drawing script run headless, MULTIVERSE.md; round 455), `--export-canonical <file> <out>` (writes `<out>`
and `<out>.padmap`) and `--expand-canonical <content> <padmap> <out>` (1 when the pair doesn't make the file). A
command missing its file names, or naming a file that can't be read, exits 3 (update 324).

WoWEngine's padding maps so far use two kinds, `fill <byte>` and `namepad <byte>` (the archives' `*`-padded names):
the parser reads four words a range (offset, length, kind, byte), so the other kinds above are the format's room, not
yet written. (Round 341's review: under a compressor the trimming saves nothing, the map costing more than the bytes;
the maps are for one canonical form of each file, docs/review/REVIEW-341.md.)

## What a catalogue could do with them (any reader; none required)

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
   update 310* (format `game-record 1`, below).
2. Replays checked headless: a record played back logs whether every checksum agrees (update 310); many seeds
   swept and compared across builds by `tools/seed_sweep.py` (update 316, SKIRMISH.md "Sweeps"); *done in update
   324*: `--replay <rec> --verify`, one step with an exit code (SKIRMISH.md "Checking a record").
3. *Done in update 316*: `--hooks` prints this build's version manifest (`manifest 1`: the version, the update number,
   each range); `--check-manifest <file>` says whether a file's manifest is within this build, and why not;
   `--check-save <file>` gives the save's verdict (loads in the original as it is / once renamed, and to what / in
   WoWEngine only / not a save), why, and cautions (an object with more battle units than the original made). Still
   to come: the same as a page of the launcher.
4. *Done in update 316*: padding maps (`--padmap <file>`): a save's (each battle object's two unset values, still
   `0xCD`) and a `KAT!` archive's (each table entry's `0xCD` fill and the `*` padding of each entry's name), every
   range holding only its value, so the content plus the map makes the file again byte for byte (checked by the
   whole file's FNV-1a 64; tests, and the game's own archives: Dat.wow 59,229 of 25,282,853 bytes padding, MAPS.WoW
   5,160 of 116,160,871, Human.000 928 of 19,312, each expanded back identical).
5. *Done in update 316*: the canonical export (`--export-canonical <file> <out>`: the content and `<out>.padmap`) and
   back (`--expand-canonical <content> <padmap> <out>`, refused if the pair doesn't make the file). The padding map
   names its hash `fnv1a64` (the spec above said sha256: the engine has no SHA-256, and the map only has to know its
   own file again).

All of these run before anything starts and need no game files (`src/core/Hooks.*`, `main.cpp`). Records name their
update (`update` WOWENGINE_UPDATE, 592 now) and are refused, with the reason in the log, when their hooks version is newer than the build's
or another game made them.

The order across the three projects (Sieve's reader, ALTEngine's first hooks, the launchers' harness) is in
Potentia's `Sieve/engine/hooks.md`, "The tasks that tie them".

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
then a gauge of how far each game's numbers reach. Partly built: `--hooks` gives each range and `--check-manifest`
compares them (sizes such as `1920x1080` part by part since update 324); the widths of each count are not yet in it.

## Save versions and the original game (the owner, after update 313)

The owner, re-emphasised: version numbers have to "pan out" to the original games' saves, so that an outer layer
(the C# WoWLauncher, the engine's own launcher, in time Sieve's harness round any game) records, checks and tells the
player when a save won't work with the original game, prevents loading a save of the wrong version, and where it
can, updates an imported save of a newer or older version to the nearest state the target can hold ("semi equal in
game state"), so the save still works. Built so far: `--check-save` (update 316; the engine's own header checked as
the engine reads it since update 324). What is known now for WoWEngine:

| A save | Loads in the original game? | Why |
| --- | --- | --- |
| `SaveGame\Human.001`-`005` / `Martian.001`-`005` written by the engine | yes | the original's layout, read and written byte for byte (tests: SaveTests) |
| the same names past 005 (the Modern "More saves", up to 999) | no: the original lists slots 1-5 only | the file is the original's layout; renamed into 1-5 it loads |
| `HumanCW.nnn` / `MartianCW.nnn` (civil wars) | no | the engine's 12-byte header (`WOWE`, its version, the campaign: core/Campaign.h) before the original's layout, and both sides one faction |
| `Custom.nnn` | as its tag says: a regular campaign's yes once renamed (`Human.00n`), a civil war's no | the same header when the campaign needs it |
| `Network.nnn` | the host's side, as a regular save, once renamed | the original's layout; the `.match` file beside it is the engine's |
| side files `.rules`, `.bridges`, `.match`, `.campaign` | ignored by the original | the save itself stays the original's |
| a save with more units to an object than the original ever made, or types it never has | probably (BMOL is 32 bits; untested in the original) | the "version manifest" (above) would say what each version holds |

A check would read the first four bytes (`WOWE` or not), the file's name and slot, the campaign tag, and the counts
and types in the objects against what the original makes, and say: works in the original as it is / works once
renamed / works in the engine only (why) / can be brought down (what would change: a civil war's other side to the
other faction, counts cut to the original's). The C# WoWLauncher (WoWLauncher/, Windows) already sets up the original
game's registry and patches; a save check is a page it could gain, and the engine's WoWLauncher (src/launcher) too.

## Bots (round 556, V034-PLAN.md 5.3, TASKLIST 27a)

With `bots=own` in a battle skirmish's line each computer side has its own computer player: `BattleMap::aiSide[4]`,
one for each battle side (`aiCur` the one at work), started by `AiStartOwn` and each planning in turn (`AiUpdate`:
sides 1, 2, 3, then the arena's 0). A player is its own state only (its groups, threats and tasks), so another kind of
bot (a script's, a stronger planner) can take one side's place without touching the others', and the same on every
machine: nothing it does is drawn from the view's random numbers, so records, replays and network matches stay in
step (the network check: 3000 ticks of a four-base match with both bots their own). `WOWENGINE_BOTS_LOG=1` writes
each plan (the tick, side, target and its side, sent, roaming), one line a plan, for a reader to follow the bots.

## Attribution

The owner: Sieve aims to record every contribution as exactly as it records everything else, from the libraries and
their licences (SDL3, stb_vorbis, cgltf, dr_mp3, dr_flac: readme/THIRD-PARTY.txt), the people and the AIs who built each part, to the
testers' reports and the players' suggestions (named in docs/TESTING.md and MODERN.md "Ideas from players"). A hook
file can carry it the same way: a `by` line naming who made a record, a campaign or a padding map.

## The record format in WoWEngine (update 310)

`Skirmish.rec` now writes the v1 header above with `game-record 1` and `game wowengine <version>`, then the settings
line, `---`, the orders, a checksum line every 30 ticks of the battle, and `end <tick>`. The reader still takes the
older `WoWEngine skirmish record 1` files.
