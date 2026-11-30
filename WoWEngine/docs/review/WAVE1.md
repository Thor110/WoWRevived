# Wave 1 (update 324): reading, five agents, findings and what was done

Run as docs/WAVES.md says: five readers, each one system, reporting only; the session applied the fixes. Each line
is a finding as reported, then what was done. "Kept" means a test now holds it.

## Skirmishes and seeds
- `ParseCode`'s 13-digit check read the value after its top bit was shifted out, so `G000-0000-0000-0` read as seed 0
  (two codes, one seed). **Fixed**: the first digit itself is checked. Kept.
- The skirmish hour set the clock's ticks but not the calendar's hour, so the briefing said 12:00am for noon.
  **Fixed**: `SetHour` sets both.
- The attackers' neighbour was drawn from every neighbour, sea routes included, though the forces are land units: 32
  pairs have no land entry, and the attackers stood at (0, 0). **Fixed**: only neighbours with a land entry point
  are drawn (a seed that drew a sea route now draws another; no other seed changes).
- A fixed `from` that isn't a neighbour of the sector (a line kept from another sector) was kept. **Fixed**: drawn
  again. Kept.
- A line or record of a newer version (`v2`, `game-record 2`) was played with version 1's draws. **Fixed**: refused.
  Kept.
- `--skirmish` without `seed=` always played seed 0. **Fixed**: a fresh seed.
- `kind=WarMap` read as a battle. **Fixed**: the word is read in any case. Kept.
- SKIRMISH.md's record header lacked the `update` line and named the rules the third line. **Fixed**.
- Left: the role row says "Random" when the side is fixed; hours the menu doesn't step through go to Random; sectors
  left to no one in a random campaign aren't refreshed (unsure).

## Hooks commands
- A padding map's file name with a space, or longer than about 130 characters, made a map that couldn't be read
  back. **Fixed**: the name runs to the last ` size `, and the header is built without a fixed buffer. Kept.
- A crafted map (a huge range or size) aborted the program. **Fixed**: the ranges and size are checked before
  anything is made. Kept.
- `--check-save` called a tagged save with an unknown version or campaign "WoWEngine only". **Fixed**: the header is
  read as the engine reads it. Kept.
- The slot number was read leniently (`Human.1abc` passed as the original's). **Fixed**: three digits, as the original
  writes them. Kept.
- `--check-manifest` compared only the first number of a size (`1920x4000` passed), and skipped numbers it couldn't
  read. **Fixed**: sizes part by part, unreadable values reported, another tick rate reported. Kept.
- A missing or unreadable input file looked like success; a failed write still said "written"; a command without its
  file started the game. **Fixed**: exit 3 with the reason; the write's failure said.
- HOOKS.md: the command list, the exit codes, the padding map's kinds (only `fill` is used), "not built" lines.
  **Fixed**.
- Left: a save cut short inside sector 30's tail, or with bytes added, is judged loadable by the original (the parser
  keeps that tail whole); `manifest 2` reads as "not a manifest".

## The editor and save editor
- The save editor listed the other faction's custom campaigns, and opening one read it as this side's and could tag
  it so. **Fixed**: the same list as the custom campaigns' Load list.
- In an editor battle the other side had no reinforcement or exit markers, so it could never retreat by one.
  **Fixed**: markers for both sides in the editor.
- The battle's end box counted the side looked at but judged "held" by the faction, so viewing the other side gave
  the wrong message. **Fixed**: outside a civil war, the side looked at decides.
- The rules fingerprint took `[Debug] Mat` as off always, though it changes play outside a network match. **Fixed**:
  added to the fingerprint when on (so every other game's code is unchanged).
- Left: the fingerprint hashes the ini's text, so `0.7` and `0.700000` differ; it covers the look-only Brightness
  settings; cheats (other than the Mat one) aren't in it.
- Held up: no way to reach the editor or the side switch in a network match; orders keep their side.

## TASKS.md and PLAN.md
- Ten of TASKS.md's 19 open lines were done in the code: ticked with the evidence. Five reworded to what's left.
  PLAN's open items checked: still open, except I11, I24, I25, I27 (partly).

## Records and replays (applied in update 326)
- Held up: orders, BattleGroup (300) included, record and replay exactly; three recorded battles (Auto Resolve,
  Return, a box selection over two objects) replayed with every checksum agreeing; briefing time doesn't matter.
- The `game-record N` check could never fire (the first line was read before it). **Fixed**: the first line's own
  number checked; `tick-hz` other than 30 and a `start` other than `seed` refused too.
- A record with no checksums "agreed"; one with no `---` played unattended for hours. **Fixed**: `--verify` exits 2
  when there's nothing to check; a record without its `---` isn't played.
- A record made under other rules was reported as a desync. **Fixed**: the log says the rules differ, and `--verify`
  exits 2 ("not judged") rather than 1.
- Malformed lines (a checksum that isn't hexadecimal, an order whose numbers don't read, lines out of tick order)
  were played as something else. **Fixed**: the record is refused with the line in the log.
- `--verify` ignored SIGTERM (timeout's default). **Fixed**: the loop hears the quit event; "stopped", exit 2.
- Update 309's records (groups by number, no checksums) are still read, now with a warning in the log.
- Left: the checksum leaves out group stances and orders, targets and reloads, shells in flight and the Build List's
  state, so an order that changes only those goes unseen until it moves or hurts something (a wider checksum would
  change every record's and network game's sums: a version of its own, later); a cancelled selection can come back
  on screen while recording (the record is unaffected).
