# Review of round 341: three agents, what they found, what was done

Run at the owner's asking: "a multi agent review looking for code deduplication, cleanup, padding bytes, savings,
trimmings, notes, and a look at decompressing and recompressing the games' assets". Three readers, reporting only.

## Duplication and cleanup (WoWEngine's recent code)

(Update 350: items 2, 4, 8 and 9 below applied: the colour keys in one table; `core/FileBytes.h`'s ReadFileBytes and
ReadFileText for 14 of the 21 copies, the rest checking the stream, in text mode or in the installer; FirstUnitOf
and the AI's limits named; the cheat and end names in one table each. 1, 3, 5, 6 and 7 left.)

Applied in round 341:
- the hue wrap to 0-359 written once (`ShadeTable::NormalDegrees`), used by the picker, the battle map;
- Random colours draws over the sliders' own steps (`Steps + 1`, not a typed 24); an unused include gone;
- the walk-about pictures keep the guns' beam and flash counters as they were (drawing them stepped those counters:
  the look only, now not even that);
- the record writer's comment describes the record it writes (it described update 309's);
- `[Colours] "Hue Humans"`'s description no longer says the picker is "to come";
- `seed_sweep.py` and `check_music.py` remove a WoWRevived.ini they made where there was none.

Left, as a task list (FINAL.md "Now, in order" A10), each low risk and worth doing in one round of its own:
1. The record's header checks made one with the manifest's (`hooks::Beyond`), the header written from
   `CurrentManifest` (one source of the formats' numbers; about 30 lines).
2. The colour keys in one table (`{ini key, file key, default}`) shared by the picker, `<save>.colours` and custom
   campaigns, `<save>.colours` read by the custom campaigns' key = value reader.
3. Walk about's two movement routines made one; its capture split in three; a span's first solid row worked out once.
4. One whole-file reader in core (about 20 copies now), one `text::Lower` and `text::Trim` (about 9 copies).
5. Hooks.cpp's two save checks sharing the file name, the tag test, `Slot()` and `U32()`.
6. The Python tools' shared setup (`tools/headless.py`: the dummy display, the kept ini, the options).
7. main.cpp's arena and replay loops as one headless runner; the raw 30 ticks a second named.
8. BattleAi.cpp's small searches (`FirstUnitOf`, the 16 and 32 limits named), the original's behaviour kept exact.
9. The cheat flags' names and the end commands' names each in one table.

Checked, and right: the original's AI (depth 0) untouched by the new AI (a sweep alike); the new AI's depth in the
rules code; the colours kept out of it.

## Padding and savings (the game's own files)

Every file trims and expands back byte for byte (the two archives, the three sound archives, the start saves, the
.ojd files; one byte changed is refused). The padding found: Dat.wow 59,229 bytes (0xCD fill and `*` name padding),
MAPS.WoW 5,160, Human.000 928, Martian.000 2,200; none in the sound archives or the .ojd files. Not yet in the maps
(about 21 KB in all): each archive entry's 32-byte name repeating its table entry's, a table word always 0, the sound
archives' name tails, a save name's tail.

**What it shows**: trimming doesn't pay under a compressor. xz and zstd code the fill and name padding almost for
nothing, and the map costs more than the bytes it saves (Dat.wow ends about 9 KB worse with xz). The padding maps are
for one canonical form of each file (an address for its content), not for size; a map written as a rule ("a KAT!
table") rather than a range a line would cost almost nothing. Where the size is: the sound compresses only to 78-87%
and the archives to 68-74%; real savings would come from coding the PCM sound and the FFUH pictures by their kind.

## Unpacking and packing the assets again

No test does it yet, in either repository. WoWEngine has the decoder and the game's own encoder (`core/Ffuh.h`,
tested on made-up data only); Sieve's engine/wow.md records a one-off check by hand of Dat.wow's 926 FFUH entries. The
test to write (FINAL.md "Now, in order" A11): `wowdump --roundtrip <game>`, every entry of every archive decoded and
encoded again, the archive rebuilt with its padding map, its hash compared, skipping cleanly without the game's files.

## The two engines' principles (WoWEngine and ALTEngine)

The same principles, worked out apart: padding by kind from a table, only proven bytes trimmed, the unexpected
refused, content plus map gives the file back (WoWEngine's exactly; ALTEngine's but for never-read bytes, to be
carried as residue), the original files untouched; and ALTEngine's order of operations, the trim always last, each
step reversible: unpack, fix, trim, store, expand, repack. Written up for Sieve in Potentia's engine/hooks.md.
