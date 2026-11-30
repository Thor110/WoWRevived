# The arena: the original's AI against itself (begun in update 329)

docs/FINAL.md stage 3. The baseline any new computer player is measured against: skirmish battles with both sides
played by the original's battle AI, headless, each a line of results. WoWEngine's own, needing nothing outside it.

## How it works

- **Either side, or both** (update 329): the battle AI was one player, always the computer's side. It is now one for
  each side it plays (`BattleMap::AiSide`, `Setup::aiSides`: bit 1 the computer's, the default; bit 0 the player's
  side too). Each has its own threats, own groups and tasks, its own faction and lists (the computer's units 1,
  constructions 3, resources 5; the player's side 0, 2, 4), and is told of sightings and losses for its side. The
  computer's one works exactly as before: a sweep of 8 seeds gave the same checksums before and after.
- **`WoWEngine <game> --skirmish "<line>" --arena <ticks>`**: the skirmish with both sides the AI's, briefings skipped,
  played until the battle is decided or has run that many ticks; one line:

      arena decided tick=3105 v1 seed=9WDV-SQ5Z-MMZ0-N kind=battle faction=0 ... stands=player-side units=24,0

  (`stands`: the side still standing, `player-side` being the side the settings' `faction` names; `both` when
  neither is wiped out within the ticks; `units`: each side's battle units left). Deterministic: the same seed gave
  the same line again.
- **`tools/arena.py run <engine> <game> <out> [--seeds N] [--first K] [--ticks T] [--jobs J]`**: many seeds across
  the cores (seed_sweep.py's seeds), each line appended; `arena.py table <out>` tables them by setting.

## The first baseline (update 329)

12 seeds, 6,000 ticks each (3 minutes 20 of the game's time), 4 at once: `docs/arena/baseline-329.txt`.

    12 battles: player-side 3, computer-side 2, both 7

Small on purpose: a battle takes about as long to play headless as it runs (6,000 ticks took 2 to 3 minutes each
here), so hundreds of seeds of whole battles are a job for a long run or a faster machine. What it shows so far:
most battles aren't settled in three minutes; settled ones went either way, and size 2 (the largest forces) was never
settled in the time. Too few battles to say anything about balance; the force budgets stay as they are.

## Next

- Longer and wider runs (100+ seeds, 18,000 ticks or more), overnight or on the owner's machine; the table by sector.
- Losses each side and the time to the end as numbers in the line (for measuring, not only who stands).
- The war map's AI on both sides for random campaigns (a campaign played through by the computer alone).
- Then stage 4: WoWEngine's own AI measured here against the original's.
