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
  (Round 641) an undecided battle with a side down to three units or fewer adds a second line,
  `arena last units: player:91@247,161`: each of those units' type and cell, to find one stuck.
- **`tools/arena.py run <engine> <game> <out> [--seeds N] [--first K] [--ticks T] [--jobs J]`**: many seeds across
  the cores (seed_sweep.py's seeds), each line appended; `arena.py table <out>` tables them by setting.

## The first baseline (update 329)

12 seeds, 6,000 ticks each (3 minutes 20 of the game's time), 4 at once: `docs/arena/baseline-329.txt`.

    12 battles: player-side 3, computer-side 2, both 7

Small on purpose: a battle takes about as long to play headless as it runs (6,000 ticks took 2 to 3 minutes each
here), so hundreds of seeds of whole battles are a job for a long run or a faster machine. What it shows so far:
most battles aren't settled in three minutes; settled ones went either way, and size 2 (the largest forces) was never
settled in the time. Too few battles to say anything about balance; the force budgets stay as they are.

## Balance, round 609

A player's report of a whole network campaign: "the balancing is quite off and martians can steamroll through the
humans". The same forces each way, the computer's battle AI on both sides: `--settings "kind=battle faction=F
defends=0 civil=0 size=1 attack=200 garrison=60"`, 16 seeds, 9,000 ticks, F = 0 (the Humans attack) and 1 (the
Martians attack); `docs/arena/balance-609-humans-attack.txt` and `-martians-attack.txt`.

    the Humans attack:   16 battles: player-side 2, computer-side 6, both 8
    the Martians attack: 16 battles: player-side 8, computer-side 2, both 6

Of the 20 settled, the Martians stood at the end of 14: the Humans took 2 of 8 Martian bases, the Martians 8 of 10
Human ones. In a network match the original also gave the joining player's faction the computer player's [Tweak]
Enemy figures (15% faster building). Hence the host's Balance row (README section 15, NETWORK.md): even by default,
and an edge of up to 30% for the Humans. Battles only; the war map's economy over a whole campaign isn't measured
here yet, so the presets are a first step for players to try and report on.

## Next

- Longer and wider runs (100+ seeds, 18,000 ticks or more), overnight or on the owner's machine; the table by sector.
- Losses each side and the time to the end as numbers in the line (for measuring, not only who stands).
- The war map's AI on both sides for random campaigns (a campaign played through by the computer alone). (Round 440:
  the computer's side checked on made earths of 5, 12 and 30 sectors against the British Isles, the player's side
  idle: it researches, moves, builds and invades on each; tools/check_config.py "Multiverse war map". Starting one
  headless: the slot, Proceed over the one there, Start campaign, a speed (9), Enter at each message.)
- Then stage 4: WoWEngine's own AI measured here against the original's.

## WoWEngine's own AI (update 340, built in round 341)

**The depth**: each side's computer player has a depth, 0 the original's (the default, its behaviour untouched: a
sweep alike) and 1 to 10 the engine's own. From depth 1 the AI:
- picks the threat nearest its forces and least strong (distance plus strength, strength counting more the deeper);
- sends a share of its groups at once, growing with the depth (four ninths at 1, all of them at 10), the rest roaming,
  where the original sends a third, two thirds or none by its count of threats;
- plans again every so often (every 20 seconds at depth 1, every 3 at 10) rather than only when every task is done.
Nothing random is added, so replays and network games stay exact. `[Modern] "Computer player depth"` (0-10) sets it
for the computer's side (update 342: in the menus too, Modern Gameplay, **Computer player**: a toggle for the
original's, the bottom of the scale, and a slider for the depth, 0 the original's, WoWEngine's own after it); it's in the rules code when not 0; a network match has none. `--arena-depth a,b` sets both
sides in the arena.

**Training** (`tools/train_ai.py`): each depth plays the original's AI on the same seeds on both sides, and its wins,
losses and unsettled battles are counted. The first run (round 341: depths 2, 5 and 8, four seeds each on both sides,
4,500 ticks, `docs/arena/train-341.txt`):

    depth  won  lost  open   (against the original's AI)
        2    2     3     3
        5    3     2     3
        8    2     3     3

**What it shows**: the first version is about even with the original's, no better yet: eight battles a depth are far
too few to call, and three in eight weren't settled in two and a half minutes of the game. The harness works and is
exact (the same seeds give the same lines). Next: longer battles and many more seeds (a long run), then the choices
themselves improved where the records show them failing; then **small trained models** (Easy, Medium, Hard: PLAN I31)
kept as small as they can be so the release stays light, larger ones possible beyond, each named by its seeds. A
training harness in Sieve is planned as an optional plug-in reading the arena's lines; the engine never needs it.

**The long run** (round 348, FINAL.md A4; possible since update 344 made crowded battles twice as fast): depths 2,
5 and 10, twelve seeds each on both sides, 9,000 ticks (five minutes of the game), `docs/arena/train-346.txt`:

    depth  won  lost  open   (against the original's AI, each seed on both sides)
        2    5     9    10
        5    7     7    10
       10    6     7    11

Still about even with the original's at 5 and 10, a little worse at 2; and with twice the time, two in five battles
still unsettled, so the battles themselves are long (the original's AI keeps a garrison and attacks in waves, and so
does ours). What it says for the next step: the depth alone isn't enough to win; the choices to improve are which
threat is taken (the nearest and weakest at present) and when to hold back (ours sends a share at once, the
original's waits for a lead of three to one or five to one). Those, measured the same way, before any trained model.

**Variants** (update 348): the two choices the long run pointed at, tried behind a developer's switch
(`WOWENGINE_AI_TRY`, the arena's only: `hold` waits for its groups to be at least twice the threats before sending,
as the original waits for three to one; `near` takes the nearest threat whatever its strength; `both`), depth 5,
eight seeds on both sides, 9,000 ticks (`docs/arena/variants-348-*.txt`):

    variant  won  lost  open
    current    5     6     5
    hold       5     7     4
    near       4     7     5
    both       5     7     4
    focus      3     7     6   (update 350: the armed one with the least health in sight, not the first)

None does better than what's there (focus fire, the first step in the fighting itself, worse: the original's
first-seen choice spreads fire across the threats that are shooting, which the original's battles may suit), so the
depth's choices stay as they are (the switch, unset, changes nothing:
sweeps and records the same). What that says: the planner's few choices aren't where the battles are decided; the
groups' own fighting (where they stand, when they pull back, which unit they fire at) is the original's in both
players, and that's where a stronger computer player must differ. Next: those, a step at a time, measured the same way;
then the small trained models (PLAN I31).

## Limits (update 344, MODES.md's lock-down list 4)

(Update 350: the grid's buckets kept as lists as units move, to take the square away, set aside for now: within an
update units move one at a time and each look sees the places as they are then, so exact lists need every write of
a place hooked across the battle's code; the risk to exact replays outweighs it until that's done with care.)

`tools/check_limits.py <engine> <game> [--ticks T] [--per 1,6,...] [--limit S]` plays one skirmish's battle in the
arena at each count of units to an object and times it (one run at a time; seconds include starting up; 30 updates a
second is the game's own speed). Seed 4F2A-91C3-0000-2, 150 ticks, four cores, headless:

| Units to an object | Units (each side) | Before update 344 | Update 344 |
| --- | --- | --- | --- |
| 1 | 168, 14 | 55.6 a second | 64.3 |
| 6 | 238, 84 | 16.2 | 31.9 |
| 12 | 322, 168 | 7.4 | 18.1 |
| 24 | 490, 336 | - | 7.6 |
| 32 | 601, 448 | - | 5.8 |
| 64 | 1050, 896 | under 0.7 (600 ticks not done in 15 minutes) | 1.0 |
| 128 | | | under 0.17 (150 ticks not done in 15 minutes) |
| 256 | | | not timed (the run was stopped; slower still) |

What the timing found: the look ahead's search for the nearest object (0x47FE10, `ObjectAt`) went over every unit
once for each of the four buckets it looks in, with the type's table looked up for each, and the steering's
neighbours (`Gather`) the same; both now go over the units once, the cheap test of place first, and give the same
answers in the same order (battles of 6 to an object checked checksum by checksum against the old code, five seeds: identical;
the sweeps and records unchanged). So 6 to an object, the most the original's numbers advise, now plays at the game's
own speed; past it the battle slows as the count of units squared (the original's grid of buckets is the same size
whatever the count), which is why the skirmish asks first past 6. Kept for later: the buckets as lists kept as units
move (the original's own grid, 0x449920) would take the rest of that square away.


## Skirmish strengths (update 355, round 357)

The owner: "make the invading forces stronger in the skirmishes as the enemy has a base". The attackers had the
forces' budget and the defenders 60% of it plus their base, and the attackers were cut off at the sector's 14
objects. Measured with `--skirmish "v2 seed=4F2A-91C3-000<d>-2 kind=battle size=1 attack=<a> garrison=60" --arena
9000` (both sides the original's computer player, medium forces, everything else drawn from twelve seeds `d` =
0-9, A, B; the attackers' result from where they stand at the end, undecided after 9000 ticks):

| attack | attackers won | lost | undecided | attackers' units left (sum) | defenders' units and buildings left |
| --- | --- | --- | --- | --- | --- |
| 100% (v1, as before) | 1 | 3 | 8 | 66 | 997 |
| 200% (the menu's default) | 4 | 2 | 6 | 170 | 795 |
| 300% | 6 | 1 | 5 | 405 | 606 |
| 400% | 9 | 0 | 3 | 630 | 268 |

(A first run with every stacked counter held to 6 units played 300% as 200%, 4 won and 2 lost; the most a counter
stands for now grows past 200%: 9 at 300%, 12 at 400%.) 200% leaves the base the better of it on most seeds, so
the default is a fight; 300% and 400% are for an invasion that should win.
