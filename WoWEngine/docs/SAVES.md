# Saves: the original's form first, expanded forms later, the bridge in the middle (update 327)

The owner (after update 326): "original state spaces first, expanded state spaces later, bridge in the middle." Every
game, form and architecture has its own natural and native shape; WoWEngine's saves keep the original game's, so the
two never fall out of step, and the engine itself carries the bridge between the forms. This is the plan and what is
built of it. It is the engine's own and leans on nothing outside it.

## The forms there are

| Form | What it is | Who loads it |
| --- | --- | --- |
| **Save v1: the original's layout** | the game's own save, as WoW.exe writes it (`Human.00n`, `Martian.00n`; `.000` the start files) | WoW.exe, WoW_patched.exe (the WoWRevived patches keep the original's saves), WoWEngine |
| The original's layout, other names | the same bytes as `Custom.nnn`, `Network.nnn`, or a slot past 5 (More save slots) | WoWEngine; the original once renamed |
| The engine's header + v1 | `WOWE`, the engine's save version, the campaign word, then the original's layout: a civil war (both sides one faction) or a tagged custom campaign | WoWEngine only |
| Beside a save | `<save>.rules` (the rules fingerprint), `<save>.bridges` (Bridges stay broken), `<save>.match` (a network match's) | WoWEngine; the original ignores them |

**The rule:** a save is written in the original's form wherever the original can hold what it records. The engine's
header is used only where it can't (a civil war), and things the original has no room for are kept beside the save,
never inside it. So for now everything is **save v1**, with the engine's header the one exception, and the save
format doesn't move.

## When a new form comes

Only with the launchers' outer check in place (stage 6, item 19 of docs/FINAL.md): a save scanner in WoWLauncher (and
the engine's own launcher) that knows every version and asks before anything loads, so no game is ever handed a
save it can't read. Then, and only then, an expanded form (wider counts, the version manifest's ranges: HOOKS.md
"Version manifests") may be written, always with the way back to v1 built beside it. Until then: v1.

## The bridge (built in update 327)

- **The scan**: `WoWEngine --check-save <save>` gives the save's form, why, cautions (an object with more than the
  five battle units the original made), and now a line for each target game: WoW.exe and WoW_patched.exe ("loads as
  it is", "--convert-save makes it Human.001", or "no"), and WoWEngine ("loads as it is": the engine reads every form
  above).
- **The conversion**: `WoWEngine --convert-save <save> <out> [--slot n]` writes the save in the original's form: the
  engine's header taken off a tagged custom campaign's save (the original's layout under it, byte for byte), any save
  named for the original (`Human.00n` or `Martian.00n` by its side, slot 1-5), never over a file that's there. A civil
  war is refused with the reason: the original has no way to hold one faction on both sides.
- Tested: a tagged Martian custom campaign's save made `Martian.001`, the same bytes as the original's layout and
  judged "loads in the original as it is"; a civil war refused; an original save kept byte for byte.
- **Groups kept to the original's sizes** (round 386, the owner: "it can scan for too many units in a group and reduce
  them"): the original made at most 5 battle units to an object (its save format holds up to 256: one lead and 255
  parts, which would crash it). `--convert-save ... [--group-most n]` (5 by default, 0 to leave them) splits a unit's
  object with more into several of at most n each, every unit kept and each new object with ids of its own
  (`hooks::SplitLargeGroups`); the check's "more than 5 battle units" caution goes with it. A test: a group of 12 made
  5, 5 and 2. Not yet: units travelling on a war map route (their objects in the route's list are left as they are),
  and WoWRevived's C# launcher calling it (item 1 below).

## Next (in this order)

1. **The launchers** (FINAL.md item 19): WoWLauncher calls `--check-save` over the save folder before starting
   WoW.exe or WoW_patched.exe, lists what each will load, and offers `--convert-save` for the rest (a prompt, never a
   silent change); the engine's own launcher the same for WoWEngine.
2. **Saves read back with their notes**: the `.rules` and the version beside each save compared when it loads, and
   said when they differ (a way to tell, not a lock).
3. **The other way**: a save of the original's loaded by WoWEngine is already v1; a WoWEngine save with more battle
   units to an object than the original made could be offered to the original with the extras taken off (asked
   first: it changes the game).
4. **Test suites over saves**: scanners run over every save in a folder, and save-to-mod checks (a save made with
   one set of Modern options, texture packs or custom campaigns, scanned for what another set can load), each a
   test the build runs.

## Groups up to 256, mixed groups, and each block's own width (round 459, the owner)

The owner: "as per the original save format ... we can add in theory up to 256 units per individual group in the map,
that should be easy and accessible such that you can select a unit and click plus or minus to add a new unit to that
group, plus the ability to mix and match groups naturally exists as I tested that in the original game with a hex
editor, each unit has its type numbers, the lead has its too, so it is just simple to mix and match and that is even
the tip of the original game complexity save lens".

- **Up to 256 to a group** (one lead and 255 more: the save's own bound). Since round 387 the save editor's object
  menu has had one more / one fewer; since round 459 the war map editor does it on the map: select a counter, **+**
  one more unit in its group, **-** one fewer, the line at the top saying how many and whether that's past the
  original's most (red where the original would crash; WoWEngine plays it). Each is an edit through the save's own
  form, undone as any edit is.
- **Mixed groups**: each battle unit in an object carries its own type number, the lead its own, so a group of mixed
  kinds is a plain save the original reads (the owner's hex editor test). Next: in the editors, a unit of another type
  put into a group, or a unit taken out into a group of its own, by dragging (V034-PLAN.md 1.7); the lens's checks say
  which mixes the original copes with.
- **Each block's own width, scaled by version** (the owner: "the sectors, units, battlemaps, all ranges should retain
  their own version to restrain or constrict save file size such that unit groups can only be 256 large, or if larger
  it uses v2 and 2 bytes etc ... as per all state spaces each and every state or section or format of the save or block
  of the saves data such as war map sectors, resources, units and just everything follow that byte to version scaling
  rule"): the extended form isn't one wider save but each block (the sectors, each sector's lists, a group's units, the
  resources, the routes, the battle maps) with a version of its own saying how wide its counts are: v1 the original's
  (a byte where the original has a byte), v2 two bytes, and so on, a block widened only when what it holds needs it.
  So a save stays the original's wherever it can, and its shape alone says which game and which variation can read
  it. The sector block (past 30, V034-PLAN.md 1.10) is the first that will need it.
- **(Round 492) The sector block past 30, done**: a made earth of 31-50 sectors keeps the original's layout for
  sectors 1-30, then "SCTN", u32 the block's version (1), u32 the sectors in all, sectors 31 on as 1-30 are written;
  then u32 where "SCTN" starts (counted from the end of the engine's tag) and "SCTN" again, the save's last 8 bytes,
  so a reader finds it from the end. The tag's campaign word has WideSectors (0x4000); an engine from before refuses
  it. A save of 30 or fewer is byte for byte as before. (core/SaveFile.h; SaveTests "sectors past 30".)

- **(Round 594, TASKLIST B1) The other side's units on routes**: the original's routes hold no side (only the
  player's units ever travelled there; its computer player moves without routes), so a unit of the other side on a
  route (the editor's, Side swap's, a network match's) came back the player's on loading, and stayed theirs once it
  arrived. Now, after everything else (after SCTN's), "RTSD", u32 version 1, u32 the count, then each: u32 the route
  and u32 the object in it (both from 0; not ids, since a start file's are all 0); then u32 where "RTSD" starts and
  "RTSD" again. Written only when there are any, so a save with none is byte for byte the original's. A save already
  hit (the other side's units now in the player's lists) isn't guessed at: the editor's owner change puts them back.
  (core/SaveFile.cpp; HooksTests "the other side's units on routes".)

- **(Round 595, TASKLIST B1) The battles' order**: the contested sectors' battles in the order they're fought (each
  sector the editor makes contested added at the end; the editor's sector menu moves one sooner): "BTLQ", u32 version 1,
  u32 the count, the sectors; then u32 where "BTLQ" starts and "BTLQ" again, the save's last 8 bytes (after RTSD's
  when both are there; a reader takes either off the end first). Written only when there's an order, so a save with
  none is byte for byte as before. [Modern] "Battle order" 0 fights by sector number, as the original.
  (core/SaveFile.cpp; WarMap::BattleOrder; HooksTests "the battles' order".)

- **(Round 517) Every block's version, done**: worked out from the save (core/SaveBlocks.h), the width each block's
  largest count needs: v1 up to 256, v2 up to 65,536, v3 up to 2^24, v4 past; beside it whether WoW.exe plays it.
  `--check-save` prints them. Nothing is written for it: the original's counts are u32s already, so the shape alone
  says each block's version, and SCTN keeps its own.

- **(Round 518) Saves scanned, fixed and sorted** (2.15, first part): `--scan-saves <folder> [--fix]`
  (core/SaveSort.h): each save's game, campaign, side and earth from its bytes, its name and the files beside it; the
  repairs that are certain (a shared id, an unknown owner) made with the old file kept as `<save>.old`; the rest
  noted. The Load lists and the launchers sorting by the same come next.

The owner took this further for Sieve (round 459): addresses written as scales (`symbol^n`), counts by their byte-sized
factors (128 = 64 x 2 = 32 x 4 = 16 x 8, each layer up to 256 by 256), aimed at real files' patterns; his words are in
SIEVE-PROJECTS.md "Sieve ideas to take up when Sieve is booted".

## The motto, for every form to come

Original first, expanded later, the bridge in the middle: a conversion that is only numbers scaled between a minimum
and a maximum, organised by tags, so any form can be reached from any other where the target can hold it, and is
refused, with the reason, where it can't. Nothing is forced: the original's form stays the default.

## Chains of saves (the owner, update 330)

Saves strung together as deltas, and the moves between two of them found to some depth (PLAN I34). WoWEngine already
keeps the moves themselves in its records (SKIRMISH.md "One state, three forms"), so a chain of a save, a record, the
next save is the engine's own counter; working out the moves between two saves made without a record is the harder
part, and not begun. Most players will keep to the original's save shapes and sizes, which is as it should be.

## Units left part way between sectors (round 464)

The editors can stop a travelling counter anywhere on its route (the wheel, V034-PLAN.md 1.7n). What the save keeps of
it is what the game keeps of any route under way: its path, the segment it last reached, the way left on that segment
and in all, and its hours still to go (worked out again from its speed). Loaded, it goes on from there.
