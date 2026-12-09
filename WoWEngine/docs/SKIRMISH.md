# Skirmishes: seeds, settings, records (update 309)

The owner's idea (updates 308-309): every game is a seed. One seed and a short block of settings decide a whole
battle or a whole war map, the same everywhere; a record is that and the orders given; replaying it is the same game
tick for tick. So everything is one line, from the seed to the state to the record, through the game's own systems:
a skirmish is a state the original's war map could have reached, made by the war map's own ways of making things,
and played by the ordinary battle and war map code. There is no second engine.

Two kinds, from Skirmish on the main menu (and in the network version's Single Player menu):

- **One battle**: a built-up base and the force sent against it, in one sector, then the result. Nothing is saved
  and no campaign is touched.
- **Random campaign**: all 30 sectors made from the seed's balance; it then plays, saves and loads as any campaign
  (it goes through Start New Campaign's slot and name, named after its seed).

## The settings

Each is fixed in the menu or left random (drawn from the seed). The menu keeps the last choices in the ini
(`[Skirmish] Choices`, the settings' line below).

| Setting | Values | Kind |
| --- | --- | --- |
| Kind | one battle, random campaign | both |
| Faction (round 450: "Faction: Humans") | Humans, Martians | both |
| Enemy (round 450) | the other faction (as every seed draws it), or the player's own: a civil war's battle (`civil=1`) | battle |
| Role (round 450, its own row) | defend the base, attack it | battle |
| Sector | 1-30 | battle |
| (from) | the neighbour the attackers come from: drawn among the sector's (0x4BD260), their entry edge 0x436050 | battle |
| Time (a battle's on More choices since round 450) | the hour, 0-23 (the menu steps by 3) | both |
| Forces | small, medium, large: a budget of build days, 80 / 200 / 400 (the defenders' garrison 60% of it) | both |
| Base | outpost, base, fortress: a third, two thirds or all of the sector's site plan | battle |
| Weapons (yours, theirs: one row, stepping through the pairs) | generation 1-3 (each type's upgrade chain) | both |
| Units per counter | the game's own (the type's +0x58), or 1-256 to every unit object (the menu steps 2-256) | both |
| Attackers' strength (More choices; update 355) | the attackers' budget, percent of the Forces': 100, 150, 200 (the menu's default), 300, 400 (`attack=`, 25-1000) | battle |
| Defenders' units (More choices; update 355) | the garrison's budget, percent of the Forces': 0, 30, 60 (as before), 100, 150 (`garrison=`, 0-1000) | battle |
| Attackers come from (More choices; update 355) | random, or one of the sector's land neighbours (the `from` field, once the sector is chosen) | battle |
| Attacking units, Defending units (More choices; round 478) | each unit type of the side's faction: ticked (it may come) or not (never), and its number: from the seed or exactly 1-20 counters (`attackunits=`, `defendunits=`) | battle |
| Builders drawn (More choices; round 478) | the share of drawn builder types kept: 0, 5, 10 (the menu's default), 25, 50, 100 (as before) (`builders=`, 0-100) | battle |
| Britain | evenly held, you're ahead, you're behind, a foothold | campaign |
| Seed | 13 characters in groups, Crockford's base 32 (`4F2A-91C3-0000-1`); I, L and O read as 1, 1, 0 | both |

Civil war pairings (Humans against Humans, Martians against Martians, round 450): the Enemy row, or `civil=1` in
the line. The battle is made on the faction's civil war start (core/CivilWar.h, the layout from `dat\CivilWar.txt`
when there is one, as a new civil war's), written to `SaveGame\Skirmish.civil` for the war map to start from; the
forces are drawn from the faction's own tables on both sides. They're never drawn from the seed: left random, the
enemy is the other faction, so every seed and record made before plays as it did. A random campaign is always the
regular one (`civil=0`).

**The settings' line** (`core/Skirmish.h` `Describe` / `Parse`), used in the ini, the record and the history:

    v1 seed=4F2A-91C3-0000-1 kind=battle faction=1 civil=0 defends=0 sector=19 from=23 hour=6 size=1 base=2 gen=2,3 per=0 balance=0

`-1` in any field is "drawn from the seed".

(Round 478, the owner: "try to avoid builder units in the invading forces, they can still spawn if pushed that way
but should be very uncommon", then "each unit type should just have a toggle on or off and the amount of them as
well, a full loadout potential for the invading or defending forces essentially, but not a requirement, just
exposing the variables from the seeds in a more open way".) Three more keys, each written only when set, so every
older line, record and seed reads and plays as it did:

- `builders=N`: of the types the draws pick, a builder (one that builds constructions: the Sappers Lorry, the
  Construction Vehicle, the Handling Machine, the Digging Mechanism) is kept N times in 100, by a stream of its own
  (`<force>-builders`), and drawn again otherwise. 100 (a line without it) makes no draw there at all, so the
  forces are the old ones exactly. The menu's line takes 10 when it has none.
- `attackunits=type:count,...` and `defendunits=...`: each named by the type's first generation (the weapons row
  upgrades it, as the draws do). Count 0: never in that side's force. Count N: exactly N counters of it, made first
  (their cost comes off the force's budget; past the sector's room they're cut as any are). A type not named is
  drawn from the seed as before. A list may name both factions' types; each side takes its own faction's.
  Boats are never drawn; (round 580) a boat named here (the Ironclad, 19) comes into a battle's attacking force when
  `carry=` gives boats a load and the sector isn't landlocked, past the land force, its riders aboard.
- `sides=N` (round 552, V034-PLAN.md 5.1; a battle's, 2-4, written only past 2): the computer's attacking unit
  objects dealt out in turn among sides 1 to N-1, each the others' enemy as well as the player's. Each added side
  comes in by another of the sector's entry points (the original's table) and is drawn turned round the colour wheel
  on top of its faction's ([Colours] "Hue third side" 120, "Hue fourth side" 240). A base of the computer's isn't
  split (with the player attacking, the line plays as two sides; a base per side is 5.2's). All the computer's
  sides are run by its one AI unless `bots=own` is given (round 556, below).
- `teams=` (round 553, 5.1; a battle's, with sides=, a digit 0-3 per side, the player's first, written only when
  given): sides with the same digit are on one team and don't fight each other (`teams=010`: the third side the
  player's ally; `teams=0101`: two against two). Taken only when the player's side and the first computer side
  differ. An ally is never fogged, lights the fog, counts with the player at the end, and is light blue on the
  minimap (a third side magenta, a fourth cyan).
- `bases=N` (round 554, V034-PLAN.md 5.2; a battle's, 2-4, written only when set; the sides raised to at least N):
  every side a base and its army on one battle map, side 0 the player's. The bases stand where a command post fits
  on its own ground, as far apart as the land lets them (which side has which spot the seed's), each its faction's
  plan for the sector drawn together to fit and fitted to the ground. Each army is the attack= budget, deployed
  round its own base (garrison= and from= don't apply). With teams=, sides share a team as above. On the menu: More
  choices, "Sides".
- `bots=own` (round 556, V034-PLAN.md 5.3; a battle's, written only when set): each computer side its own computer
  player (`BattleMap::AiStartOwn`, battlemap/BattleAi.cpp), sides 1-3 (a network match's 2-3) and the arena's
  player's side, rather than the original's one for every computer side. Each is the original's player in all but
  what it knows: its own groups (its side's unit list), holding the sector when it has constructions of its own
  there, its threats first each other team's key building (its HQ, else its first construction), then, holding, its
  own constructions and resources, up to 16; what its units see goes to its own player. Its attacks (the planner's
  ratio and pick) count only the other teams' threats; its own key building it defends as the original does. At
  depth 0 it waits for a lead (over three to one) before sending; at the engine's depths 1-10 it sends a share at the
  nearest, weakest base at once and re-plans. Nothing drawn: the same on both machines and in every replay. On the
  menu: More choices, "Computer sides" (shown with more than two sides; at 640 x 480 it takes the strengths note's
  room). The developers' `WOWENGINE_BOTS_LOG=1` logs each plan: side, threat (and its side), sent, roaming.
- **Network skirmishes** (round 555): Host Game's Campaign row, **Skirmish**. "Set up the skirmish" opens this menu
  ("Use for the match" goes back). Hosting makes the skirmish on the host's machine and sends `[[skirmish]]` after
  the rules: the whole line (Describe with every key), then `ref:side,...` (each war map object's side, by the
  numbers the saved game reads back with) and `x:y,...` (each side's base). The joining player's Accept page shows
  the line; it writes the `.multiverse` and `.homes` files beside its slot as the host's are. A battle: the host side
  0 (side 1 on the menus), the joining player side 1, sides 2-3 bots (the battle AI on both machines for their groups
  only); the battle box raised on both, either player starting the battle; with bots the end comes when one team is
  left, the same on both; then the match ends ("The skirmish is over", who holds the sector). A random campaign is a
  network campaign from the seed.

The menu: More choices has "Attacking units" and "Defending units" (each "all from the seed" or "N types chosen")
and "Builders drawn". Each units page shows one faction (the side's own when the settings fix it, "Show the
Humans/Martians" for the other), a page of types at a time: down the left a tick for each type (builders in red),
beside it its number, crossed while it's the seed's and ticked when it's a fixed number; a click on the number steps
it from the seed, 1, 2 ... 20, and round. Unticking a type makes its number "never"; setting a number ticks it. "All
from the seed again" clears the page's faction. The log names each force's make-up ("Skirmish: the attackers:
3 x 66, 2 x 69, ...").

(Update 355, the owner: "make the invading forces stronger ... the enemy has a base ... more options ... defaults
should also offer stronger invading forces".) **v2** adds `attack=` and `garrison=` (neither drawn from the seed):
the attackers' and the garrison's budgets as percents of the Forces' size. A line with both at v1's values (100,
60) is still written `v1` and without them, and makes its forces exactly as before (`SkirmishForces`), so every
older line, record and seed plays as it did; a line without them reads as those values. Any other value makes the
forces with `WarMap::SkirmishForcesStacked`: the same draws from the same stream, the whole budget kept, and past
the sector's room for objects (the original's 15 a side, 0x43AC40) the objects there's room for stand for more
units each, the plan's units shared over them in proportion (each at least its own, at most 6 up to 200%, then
in proportion, 9 at 300% and 12 at 400%, or the settings' units per counter if more: measured, at 6 a counter 300%
played as 200%). Measured at medium forces over twelve seeds (docs/ARENA.md, "Skirmish strengths"): the
attackers won 1 at 100%, 4 at 200%, 6 at 300% and 9 at 400% (lost 3, 2, 1 and 0). The menu's own line keeps the
two always (Describe's `all`), and a kept line from before update 355 takes the new default, 200%: the invaders
stronger by default, the first skirmishes' 100% a click away. The More choices page (the menu fits 640 x 480) has
them, where the attack comes from, and the units per counter; its row on the Skirmish menu says the attack's
strength.

## The draws

Each setting left random is drawn from a stream of its own: splitmix64 seeded with the seed XOR the FNV-1a hash of
the setting's name (`faction`, `defends`, `sector`, `from`, `hour`, `size`, `base`, `gen0`, `gen1`, `balance`). So
fixing one setting, or adding a new setting in a later version, never changes what a seed draws for the others
(tested: `tests/SkirmishTests.cpp`). The forces draw from streams of their own too (`garrison`, `attackers`, and
`garrison-<sector>` for each sector of a random campaign), and the campaign's balance from `balance-sectors`.

None of this touches the game's random numbers. Once the skirmish is made, the game's own (its srand and the
1024-value table, core/Random.h) start from the seed (`GameSeed`: the `game` stream's first value), so the battle or
campaign that follows is the same wherever and whenever it's played.

## Extending the ranges (the owner, update 335: read this before adding anything)

**A skirmish's Random draws from the whole range of every setting, and every range is meant to grow**: new sectors or
maps, new sizes and bases, new ratios of forces, new research generations, new campaigns as starts, new kinds (a
civil war's sides), new languages for its text. Whatever needs adding to the state space may be added, so long as
these rules are kept, because a seed is a promise that it plays the same battle wherever and whenever:

1. **A new setting gets a stream of its own** (a new name for `Stream`), so no other setting's draw changes.
2. **A wider range of an existing setting changes what old seeds draw**: bump `skirmish::Version` (the `v1` at the
   front of the settings line), keep the old version's draws readable for its records, and say it in the update's
   notes. Never widen a range silently: a test pins a known seed's draws (`tests/SkirmishTests.cpp`) and must fail
   first, then be changed on purpose.
3. **Random takes the new values too**: the draw covers the whole new range (and the menu's row steps through it,
   `Steps` in `frontend/Skirmish.cpp`), unless a value is beyond the original's numbers, which is only ever offered
   behind a warning (as more than six units to an object is) and never drawn at random.
4. **Every value reduces to its smallest form**: a setting is a number in its range or "random" (-1), written as a
   word and a number in the line; nothing else is kept, so every combination stays one short line.
5. **The modes keep their rules** (docs/MODES.md): a value a mode can't hold (a network match, the original game's
   saves) is refused there with its reason, never half-applied.

The same goes for campaigns, custom campaigns' keys (CUSTOM.md), the colours and the languages: each a range of
values with a smallest form, extended by adding to its range under the same rules.

## What the settings make (`warmap/Skirmish.cpp`)

On the player's faction's start file (Human.000 / Martian.000, read as a new campaign's would be):

- **The sector emptied**: both sides' units, constructions and resources there go (`ClearSide`).
- **The research**: for each side, every item whose type is of its generation or lower is done, triggers from
  generation 2, and a share of its enhancements (none, half, all), in the tree's order (`Research::CompleteWhere`,
  the cheat's completion 0x458460 for those items only). Nothing is kept: a battle skirmish's war map is thrown away.
- **The base**: the defenders' faction's site plan for the sector (AI.ojd, the lists 0x4411B0 walks), the command
  building's site first, then the rest in the plan's order, as many as the base level takes. Each building is the
  site's type at the defenders' generation, made finished, on its site as a construction made in a sector outside a
  battle is put (0x43D4F0: the first free site of its base type, its two points; a fence's both ends). This is the
  system that puts every building of a sector's plan in its place, from the war map to the battle map.
- **The forces**: each side's vehicles, drawn from its faction's land types (category 1, built by some factory;
  boats left out: they need a coast and a water edge to come in by) at its generation, until the budget of build
  days (record 43) is spent; each a new war map object made as the game makes one (0x42A220), within the sector's
  limit (0x43AC40). The attackers' objects come from the drawn neighbour, so the deployment brings them in at its
  edge, as an invasion's.
- **The hour**: the clock set to that hour of its day (the battle's light, and the night's headlights).

Then for one battle the sector's battle waits there (as `DetectBattles` leaves one) and the briefing comes: from
there it is the game's own way to the battle, the battle itself (the battle AI as the original's, the deployment,
the fog, Auto Resolve), and the debriefing. After the debriefing the result takes the war map's place: who holds the
sector now, against which side the player was (held / fell / took / repelled), with Again (the same seed), A new
seed, and Watch it again (the replay).

**Random campaigns**: each sector's balance from -1 (the other side's, firmly) to 1 (the player's): the two homes'
distances along the route graph give the front ((b - a) / (a + b), a and b the steps from the player's home and the
other's), the setting moves it (ahead +0.35, behind -0.35; a foothold leaves the other side only its home and its
neighbours), and each sector's own draw stirs it by up to 0.3. Over 0.15 it's the player's, under -0.15 the other
side's, between them no one's. A held sector's base (outpost, base, fortress over 0.45 and 0.75) and garrison (the
budget times how firmly it's held) grow with it; each home is a fortress with a full garrison. The campaign is saved
in its slot at once, and from there it's a campaign like any other: the war map AI, research, pods and the rest run
as they always do. A random campaign has no intro movie (it has no story to introduce).

**Map preview** (round 510, [Modern] "Map preview", on by default since round 558): the Skirmish menu and its More choices show the
earth the game will play on in the menu's left margin. A war map's or made earth's start comes from
`warmap::SkirmishOwners` (src/warmap/SkirmishStart.cpp), the very function WarMap::MakeSkirmishCampaign makes its
sectors from, with every random choice resolved from the seed as Start will: each sector in its side's colour (the
Humans green, the Martians red, no one grey; [Colours] "Map Humans", "Map Martians", "Map no one" as RRGGBB), the
homes dotted white, and a bar of the three shares under it (the Humans' from the left, the Martians' from the right),
the two sides' health bar. A battle shows its sector in the defenders' colour and the sector the attack comes from
in the attackers'. A made earth is made on its own thread, as the earth editor's, and appears when it is ready.

**Sectors set by hand** (round 563, `leans=`): `leans=7:100,12:-50` sets those sectors' leans over the draw and
`neutral=`, in percent the Humans' way (100 the Humans' firmly, -100 the Martians', under 16 either way no one's), so a
line reads the same whichever side is played; the homes keep theirs. The Skirmish menus' earth sets it: the mouse wheel
over a sector steps it by 25, over the bar of shares every sector but the homes at once; dragging a dotted home writes
`homes=`. Never drawn from the seed, written only when set.

**The opening battle** (round 562, V034-PLAN.md 5.5, `opening=`): a random campaign (or a Multiverse earth's) can open on
a battle rather than the war map. `opening=home`: the player's home attacked from a neighbour (the other side's, if one
is); `opening=front`: one of the other side's sectors beside the player's, drawn from the seed's "opening" stream,
attacked from the player's own; `opening=N`: sector N, attacked if it's the player's, else attacked by the player. The
sector is made as a battle skirmish's (its base, `base=` or a base; the forces from the size and the seed), then the
briefing and the battle; its end goes back to the war map as any campaign battle's. More choices steps it: none, home,
the front. Never drawn from the seed: a line without it plays as before. (The developer's WOWENGINE_MULTIVERSE_BATTLE,
round 369, goes the same way now.)

**Neutral sectors** (round 509, `neutral=`): the original's own campaign starts with sectors no one holds, and a
random campaign's come from the balance as above (a sector held under 0.15 either way). `neutral=N` sets them
instead: N percent of the sectors that aren't a home, those leaning least either way (the front) first, from 0 (every
sector held by the side it leans to; one leaning neither way by the side whose home is nearer) to 100 (every sector
but the two homes, the players' minimum). Each sector's lean is drawn as before, so a line without `neutral=` makes
the same war map it always did; the seed never draws it. A held sector that leans little still has the smallest
garrison a lean of 0.15 gives. More choices on the Skirmish menu (a war map's or a Multiverse earth's) steps it: as
the balance gives, none, 10, 25, 50, 75 percent, all but the homes.

**A war map's own pods** (round 588, `pods=` and `podhours=`, TASKLIST S5): how many of the Martians' pods come in
all (0-999) and every how many hours (1-720), for that game, over [Tweak] "Pods" and "Pod Interval (hours)", a mod's
"pod count" / "pod hours" and a custom campaign's. Never drawn from the seed; absent, the settings decide, so every
older line plays as it did. They're kept beside the save as `<save>.pods` ("count:hours", -1 the setting's) and read
again whenever it's loaded; a made earth whose line has `pods=` above 0 has its pods on whatever "Pods on made earths"
says. More choices (a war map's or a Multiverse earth's) steps them: as the settings, 0, 4, 8, 16, 30, 60 pods; as the
settings, 6, 12, 24, 48, 96 hours. Network games keep the host's settings, as before.

**Moved homes** (round 511, `homes=H:M` on the original's earth): either side's home in any sector of the original's
own map (More choices: Humans' home, Martians' home). warmap::OriginalWithHomes makes the earth (the original's,
homes and pods changed: the pods the eight sectors nearest the Martians' home); the war map's start, the preview and
the end of the war follow it. The home gets the capital's HQ and its base, each piece fitted to the sector's ground
(WarMap::FitSite: the plan's place, else the nearest that fits, rings of 16; for the capital a loose second search,
then the sector's command post); the old home a command post. A save keeps the homes in `<save>.homes`.

**Units per object.** An object's battle units are its BMOL list, whatever its length (BATTLEMAP.md "What the
battle takes from the war map"): the owner's early saves, edited to hold more vehicles to a handling machine or six
or more tripods to a counter, play as they are. The setting makes 2 to 256 to every unit object. Tried: four objects
of 256 deployed (the deployment places them one by one when they don't fit together) and played; 300 ticks of some
2,000 units took four minutes headless, so very large counts are slow.

## Records

A skirmish's battle records its orders as they're carried out (the commands of NETWORK.md Phase 1, each with the
battle's tick), and they're written at the result to `SaveGame\Skirmish.rec` (the one before kept as
`Skirmish.previous.rec`, as the logs are). Text, so it can be read, compared and kept:

    game-record 1
    game wowengine 0.3.3
    update 323
    hooks 1
    rules 14D9864C
    tick-hz 30
    start seed
    settings v1 seed=4F2A-91C3-0000-2 kind=battle faction=0 civil=0 defends=0 sector=12 from=15 hour=1 size=1 base=1 gen=1,2 per=0 balance=3
    cheats no-fog                (update 335: only when typed cheats were in force: no-fog, clear-damage, mat)
    ---
    =30 B43FA2B598162659
    35 300 0 0 0 0 0 0 0 | 25 26 27 28 29 33
    40 270 0 3810 5711 0 0 0 0 | -2147483648 25 26 27 28 29 33
    =60 A79B8DBFD5CDA308
    ...
    end 448 resolve

(Game Hooks v1, docs/HOOKS.md, since update 310: the header; then the orders, each the tick, the command's code,
who gave it, its six arguments, `|`, its ids; a group made by a selection is an order of its own (300), and orders
name their units, as a match's do, so the record has every group they name; `=tick` lines are the battle's checksum
every 30 ticks; `end` says when and how the battle was left, Auto Resolve or Return, and a replay leaves it the same
way. Update 309's older form, `WoWEngine skirmish record 1`, is still read.) **Watch it again** (on the result)
and **Watch the last skirmish again** (on the menu) play the record back: the same settings made again and the
record's orders carried out at their ticks in place of the player's. Tried: a battle with orders given, then its
replay: the battle's state alike at all 23 of their shared checkpoints (690 ticks). A record is good for the engine
version it names (a change to the battle's rules can change what the same orders lead to).

**Checking a record** (update 324). `WoWEngine <game folder> --replay <record> --verify` plays a record headless
(briefings skipped) to its end and exits 0 when every one of its checksums agrees, 1 with the first tick that
differs, 2 when it can't be played (another game's, a newer format, no battle). Tried: a recorded Auto Resolve
battle agreed (13 checksums, to tick 404); the same record with one checksum changed failed at tick 150; another
game's record was refused.
With `WOWENGINE_SUMS_LOG` set each checksum is also logged ("Sum: =tick hex"), so a kept record whose play changed
on purpose (round 613: a made map keeping its ground classes) can have its "=" lines written again from that run.

**Kept records as tests** (update 324). `tests/records/` keeps records; `tools/check_records.py <engine> <game
folder>` plays each with `--verify` and says which no longer agree (it needs the game's files, so it runs where they
are, not on GitHub). A change that alters play shows up as a record that differs, at its first tick.

**Sweeps that narrow** (update 324). `seed_sweep.py run ... --units 1` keeps every unit's place, heading, health and
group every 30 ticks beside the checksums (`WOWENGINE_BATTLE_UNITS=1`); `seed_sweep.py narrow <A> <B>` then names,
for each seed that differs, the first tick and the units that differ there, each as both sweeps had it.

**One state, three forms** (the owner, update 324). A record, a game being played and a save are the same state in
this engine: a seed and settings, orders by tick, checksums; a save is that state at one moment, a replay is the
orders carried out again, a game is the orders arriving from a player. So a game kept as its record can be played
back at any view size, zoom or frame rate (the ticks don't change with the picture), and the same method of time
serves scaling: a game's state is resolution-free, only its drawing is not.

**Checking a seed.** `WOWENGINE_BATTLE_CHECKSUMS=1` in the environment writes the battle's state (`Checksum`, the
network game's) to the log every 30 ticks. Two runs of one seed gave the same 49 checksums over 1,470 ticks.

## Sweeps (update 316)

`tools/seed_sweep.py run <engine> <game folder> <out> --seeds N --ticks T` plays N fixed seeds (the same ones each
time) headless, each battle for T ticks with the briefing skipped, and keeps each seed's resolved settings and its
checksums; `seed_sweep.py compare A B` says which seeds' battles differ between two sweeps and from which tick. So a
change to the engine shows exactly which battles it changes. `--skirmish "<settings line>"` (WoWEngine's own
switch, also 316) starts any skirmish straight from its line. Tried: 4 seeds, 300 ticks, swept twice: all alike;
the game's ini kept and put back.

## The history

`SaveGame\Skirmish.txt`: one line a skirmish played (replays aren't): the date, the settings' line, the result, and
how long it took. Small, and kept for ever.

## The editor (update 310)

The owner: people made campaigns by playing a save, renaming it from Human to Martian, playing the other side to make
its moves, and back. The editor is that without the renaming: both sides of one game are the player's to order, one
at a time. It is reached only on purpose and is never the first thing in a menu:

- **In a single-player game** (a campaign, a civil war, a custom campaign, a random campaign): the war map's Escape
  menu has *Editor: off / on* below Modern Gameplay, and, while it's on, *The other side: yours too (no computer) /
  the computer plays it*. Hotseat (the first) is the default: the computer plays neither side, on the war map
  (`AiTurn`) or in its battles (the battle AI). The second leaves the computer playing its own side while the player
  can still step over and order it. (Round 393, TASKLIST A1) Turned on in the middle of a game, it first says what it
  does and waits for *Turn the editor on*; and while the game stays open, every edit made through the save (a
  sector's owner and objects, a group's size, the date, research) is kept, *Undo the last edit (n to undo)* in the
  Escape menu taking them back one at a time, up to 200.
- **H** switches the side being ordered and seen, on the war map (its counters, Build List, research, view and fog,
  the view moved to that side's heartland) and in a battle (the side whose groups are selected and ordered). Only
  in the editor: in a game played as it is, single player or a match, H does nothing on the maps, so it can't be
  pressed by chance. (The war map's side switch is the joining player's view of a network match, `viewOther`.)
- **The save editor**: the main menu's Options has *Save editor*: every save of this side (the campaigns, the civil
  wars, the custom campaigns, and the multiplayer saves of this side's matches, the joining player's copies too),
  opened straight into the editor. A multiplayer save opens while it isn't being played and is written back to its own file (Network.nnn).
- **Everything shown, and edited from the war map** (update 351, the owner: "we clearly need to improve it to be a
  proper save editor"): with the editor on, every side's counters, constructions and resources are shown on the war
  map whatever the intel (a look only; the game's intel is kept), any sector can be selected, and a line at the foot
  of the map says which side is being ordered. The right-click popup on a sector adds **Edit sector** (the
  information icon): its holder (pressed: the Humans, the Martians, no one, in turn), every object in it with its side
  (pressed: removed), and **Add a Human unit** / **Add a Martian unit** (each side's vehicle types, eight to a page;
  one picked is added as a new unit the game would make, its battle place left for the battle's deployment). Each
  edit goes through the save's own form: the war map's state as the game would save it, changed with the same
  `SaveFile` functions the tools use, written to the game's slot and opened again in the editor (the side shown and
  whether the computer plays kept). So an edited save is the game's own form, loadable where the numbers allow.
  The save editor's list has both sides' saves, each named with its side, and starts with **A new Human save** and
  **A new Martian save** (the side's start file in the first free slot, opened in the editor).
  (Update 352) Edit sector's **Add** chooses a unit, a construction or a resource facility for either side, each
  of that kind's types (a page at a time), made live as the game makes a new object (`WarMap::AddObject`: its ids,
  a factory if its type builds, full health; a construction or resource finished, its work values 1 and 1 as the
  start files' are), the sector's holder worked out again as the game does, and the slot written. The resources are
  the facilities (the economy comes from them; there's no stock to set). The war map's menu has **Edit the game**
  while the editor is on: the date a day or a month on (the clock and the calendar together, `warmap::AdvanceDate`),
  and each side's research: every item with done or not yet (an earlier level made obsolete by the next counts as
  done), one pressed set done, or **Everything done** (the cheat's way, without its messages). Research only goes
  forward in the game, so nothing done is undone.
  (Update 353) **On the battle map** (a sector's View map, or a battle, in the editor): **Delete** takes the selected
  groups off the field (quietly, no explosion), and **Insert** moves the selected vehicles to the point under the
  mouse as they stand round their middle. Both go back to the war map and the save the way a battle's losses and
  places do (each vehicle's place and health with its war map object, the units gone taken from it, an object with
  none left gone): checked headless, London's lorries moved to the road and still there after saving and opening
  the battle map again, and taken off (gone from the save). A unit added on the war map is placed on its battle map
  by the deployment; Insert then puts it where it should stand. (Buildings keep their places: a battle doesn't move
  them, so their place isn't sent back; Delete removes them.)
  (Update 354, the owner: "the campaign editor could just flow into the save editor ... with a random seed as the
  main map ... a preface") **Make a campaign**, first in the save editor's list: a preface page (what a campaign made
  here is, the steps, and README-CUSTOM-CAMPAIGNS.txt for the rest: briefings, movies, colours), then its start:
  **From the Humans' start** / **From the Martians' start** (a new save from the side's start file, as A new save),
  or a **random map** from the seed shown (typed, or **New seed**), as the Humans or the Martians: the new save made
  over by the skirmish's random campaign maker (`WarMap::MakeSkirmishCampaign`, its settings drawn from the seed as
  the Skirmish menu's War map draws them, so the same seed and side make the same map there). It opens in the editor,
  edited as any save. The war map's menu then has **Save as a campaign** (with the editor on): its name and author
  typed, and **Save it** writes `Campaigns\<name>.000` (the war map's state as the game saves it, the message pad
  emptied so the editor's own lines don't carry over) and `Campaigns\<name>.txt` (name, author, kind from the side,
  start, pods as the save has them; comments for the seed of a random map, the colour lines and the briefing file),
  in the main folder's Campaigns, made if it isn't there. It's offered under Custom Campaigns at once (the folder is
  read each time that menu opens). Saving again under the same name writes both again. A civil war's save is refused
  with the reason: a civil war's start file is split between the sides again as it begins, so its save would be
  split twice (to come: a civil war written with layout lines that keep it as it stands). Checked headless (a random
  map saved, listed, begun from its start file with "Designed by" its author; the configuration tests' 96th check).
- **Not in a network match**: none of it is offered while a match is played (both machines must stay in step, and
  neither player may take the other's side). A skirmish's own battle doesn't offer it either.
- **Saving** is the game's own, to the save's own file, editor or not: nothing in the save says it was edited. The
  editor's state isn't saved; each opening chooses it. (Known: the research screen's alerts, "research done" and
  idle, stay with the side the game was opened as; each side's Research object keeps its own listener.)

Each side's research is now looked up by the side, not by the side being viewed (the editor flips the view). That
also put right a fault in civil war matches: the joining player's battles had the two sides' research the wrong way
round (`researchDoneBySide`, `researchMultiplierBySide`), which would have put the games out of step once research
differed.

## The rules fingerprint (update 310)

A short code (8 hex digits, the FNV-1a hash of every setting that changes play, the list a network match sends, its
`MatchRulesText`) kept beside each save as `<save>.rules` (the code, then the settings themselves), in each
skirmish's history line (`rules=`) and record (its `rules` line, the fifth), and in the log when a save is opened in the editor.
Two games with the same code were played by the same rules. **It is a check, not a guarantee**: anyone can change
their own files, and editing is welcome. It can show that rules differ; it can't stop it. A future version may sign
saves (Sieve's hashing), still as a way to tell, not to forbid.

## Sieving out bugs (the owner, update 310)

A record and its checksums are already a bug's address: the network game found its desyncs by replaying recorded
turns and comparing checksums tick by tick. Any fault that can be recorded (a skirmish's battle, in time any game)
can be replayed, narrowed to the tick it starts on by the first checksum that differs from a good run, and kept as a
test that the fix holds. The settings' line plus the record are small text; a collection of them is a suite. In time
the same goes for every game the Sieve harness meets: its seeds and records, sieved for the states that break it. Agents
playing the game (docs/PLAYTEST.md) are the natural testers here: each agent's game comes with its seed and record,
so a fault an agent meets arrives with its own replay. (And, the owner's wish, one day to play against an AI, and to
keep every AI model through the same state-space records: Potentia's own aim.)

## Still to do

- ~~**Network skirmishes**~~: done in round 555 (Host Game, Campaign: Skirmish); three or four human players are still to come.
- ~~**Each bot its own computer player**~~: done in round 556 (bots=own, More choices, "Computer sides").
- ~~**Civil war pairings**~~: done in round 450 for one battle (the Enemy row); a civil war's random campaign is still to come.
- **Boats** in the forces, where the sector has a coast and the attackers a water edge.
- **War map records**: the war map's orders (its commands are the same kind) recorded with its ticks, so a random
  campaign's whole history replays from its seed.

## Later: the owner's ideas, kept here (updates 308-309)

Not built; written down so the design leaves room for them, and so they're found again.

- **The editor is the seed system** (begun in update 310, "The editor" above). Every game is a seed plus its edits: the save editor, the campaign editor and
  the map editor are views of the same settings and objects, and can live in the menus (a sector's objects, a
  side's research, the hour, each as a setting). One mode: play both sides, with building at once, no cost, and
  research stepped up or down by plus and minus. It replaces the way campaigns were made by hand: playing a save,
  renaming it from Human to Martian, playing the other side to make its moves, and back.
- **Every save, of any kind** (single player, custom, multiplayer, civil war): easy to pick up, edit, record,
  check and log, as the skirmishes are.
- **A scripted harness around seeds** that ties into git (a seed and its record as small text files that diff and
  merge) and later Sieve.
- **Translations**: a translation syntax for campaigns and custom campaigns, to encourage translating them into at
  least the five regions' languages, and in time any spoken language.
- **Releases**: an auto-updater that builds, tests and publishes a new version only when all three platforms'
  builds succeed, keeping version increases to the fewest.
- **Sieve** (Potentia): the game as Sieve's proof. Every game has its smallest and largest saves and playthroughs;
  a seed and a record are the game's address in its state space, so a future harness can treat them as any line,
  trim what's padding (the archives' `0xCD` fill and `*`-padded names, Sieve/engine/wow.md; each padded field the
  format docs meet, recorded as met) and pack the rest to its minimum. Nothing of this is built until the game is
  right; the records and the settings' line are kept text, versioned and modular so it can be.
