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

Round 538, the owner: rules the original fixes in its code that could be toggles, noted in TASKLIST.md G2-G4: a
group's single target (each member could fight its own), the special orders' table (0x47DA80: which types may lay
Black Dust and the rest, a file a mod could change), the scatter point past the map's edge (round 536). Each would be
a layer over the original's rule, off by default, a seed key where it changes play.

Round 538 (TASKLIST G5): the earths' scale. `width`/`height` 600-4096, `sectors` 2-50, `real=` with `realat=` and
`realscale=` a real British Isles larger on the canvas; `shape=original` fixed at the original's size and 30 sectors
for now. To come, each a toggle: the original's shape scaled with its sectors split along their own borders, a
general "fit the original's sectors" placement for any shape, and a battle map size.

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
    update 353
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

## The possibility space (update 341)

The owner (update 341): WoWEngine's state space as a possibility space, the base framework of the engine being every
game it can be. Each switch and each range below is a corner of it; `tools/check_config.py` (the configuration
tests) walks those corners a case at a time, and every case it finds wrong is a bug found before a player meets it.

**One battle skirmish's settings**, each a single byte or less, with the counts of each range:

| Setting | Range | Values |
| --- | --- | --- |
| faction | Humans, Martians | 2 |
| defends | attacks, defends | 2 |
| sector | 1-30 | 30 |
| from | the sector's neighbours | about 4 |
| hour | 0-23 | 24 |
| size, base | 0-2 each | 3 x 3 |
| each side's weapons | 1-3 each | 3 x 3 |
| units to an object | 0 (the type's own), 1-256 | 257 |

About 2.4 x 10^8 battles to a seed, and a seed is 64 bits: some 4 x 10^27 battles before a single order is given. A
random campaign adds its four balances. Over them sit the switches: some 17 Modern Gameplay and Modern Options
switches (2^17 = 131,072 ways), the computer player's depth for each side (11 x 11), the colours (360 to each of
three kinds of side, 4.7 x 10^7), the HUD and menu scales, the cheats, single player or a match, briefings shown or
skipped. Multiplied out, the configurations alone pass 10^40, and every order a player gives forks each again.

**The single byte's limits, and 2 to 30.** The original keeps most of these counts in a byte or less, and a skirmish
draws each from its own stream within the original's range; extending one is SKIRMISH.md "Extending the ranges". The
planned growth goes the same way: sides from 2 up to 30, one to each sector (PLAN I36, I45), so a "Random, everyone
against the computer" skirmish would draw the number of sides (2-30), each side's faction, colour and handicap, and
which are players and which bots, from its seed, each from a stream of its own, and the whole match is still one
line of settings and a record.

**What the tests cover so far** (update 341, 72 cases; update 343, 83, adding research by generation, the editor, cheats and a match of two engines; all right): every skirmish setting across its range, a random
campaign's four balances, each Modern switch turned from its default, the depths, the HUD's scales, the colours at
their ends, a battle from each start file (both campaigns, both civil wars, the custom campaigns found), records made
in five of the cases replayed with every checksum agreeing, walk about allowed and forbidden, and London's deployment
watched against the original (PLAN A5). Still to come: limits in the
arena (4), modes started from modes (5), every refusal saying why (6).

**How the owner put it** (update 341, kept for the documentation): "focusing on wowengine's state space potential
within the base framework of the game engine being the potential or possibility space ... all other configuration
combinations that make up basic single byte basic limitations for all potential between 2 and 30 as the dice roll
ranges for the random preset skirmish vs all ai button would achieve as an example." And of time control: "with time
control the nature of the message would just fill in to its own state space and infinite folds." The description
held up well as a working brief: switches, ranges, their sizes, and one example to test against, which is the form
this section and the tests took.

## The earths' space (round 389)

The owner: "note its possible dimension from min to max as a scale of its state space which can be displayed as n
possible games ... the original constraints per the original executable and modding constraints and the other limit
... the new constraints on the 64 bit system and whatever value limits are imposed by the variables we currently use."

`core/StateSpace.h` counts it and `wowdump --statespace [sectors]` prints it (the earth editor's Files menu shows the
total). Each dimension's number of values, as a power of ten, within the original game's limits and within WoW
Engine's (today's variables):

| Dimension | Original | WoW Engine | |
| --- | --- | --- | --- |
| An earth's seed | 1 | 10^19 | the original has one earth; WoW Engine a 64-bit seed |
| Its sectors | 1 | 10^1 | 2-30 |
| Its size | 1 | 10^7 | 600-4096 each way |
| Land, islands, roughness, the land's pull | 1 | 10^8 | |
| A fractal over it | 1 | 10^5 | 197 templates and none, power, use |
| Hand edits, each sector | 1 | 10^303 (30 sectors) | a moved middle (4096 x 4096), a pull (25-400%), cut |
| Battle maps made from a seed | 10^19 | 10^19 | Pack for the original game: 30 maps from one seed |
| A battle map edited by hand | 10^218,189 | 10^218,189 | each vertex's height (256) on a 301 x 301 map |
| A save's group | 10^1 | 10^2 | the original made 1-5; the format holds 256 |
| A skirmish battle's settings | 10^8 | 10^8 | "The possibility space" above |
| The Martians' pods (round 437) | 10^4 | 10^6 | the original: 8 in all fixed in its code, a save's count 0-8 come, one every 1-720 hours ([Tweak]); WoW Engine: 0-999 |
| **All together** | **10^218,221** | **10^218,568** | (with 999 sectors: 10^228,358) |

**What the original's lens holds**: one earth (its war map's tables are in WoW.exe), but every battle map, made or
edited, within its sizes, and every save within its groups: so even the original's frame holds more games than could
ever be played. **What WoW Engine adds**: the earth itself becomes a dimension.

**Today's ceilings in the variables** (what widens next): the war map's sector map is a byte, its values past 31 the
border lines, so 30 sectors (31 at a stretch) until it's 16-bit (999, TASKLIST 25); a sector's moves and pulls are
kept by its point's number in the line (no limit); an earth's canvas 4096 x 4096 (a setting's clamp, the pictures'
memory); a group 256 (the save's count byte); a battle map's heights a byte each and its patches 65,535 (the CLS);
the seed 64 bits. Units and buildings by number and type (moving variables) multiply it again once their counts and
types grow (TASKLIST 0j, 27).

## The numbers that tie it together

Each delivery is numbered: **WoWEngine-update-NNN** (here), **Potentia-update-NNN-RRR** and
**ALTEngine-update-NNN-RRR** (the owner, updates 315 and 321; RRR is the round, this engine's update), each round a
line in the shared log, SIEVE-UPDATES.md at the top of all three repositories. The owner's intent: these numbers go into each project's manifest, so a save, a record or a
build names the update it came from, and the sieve can work backwards and forwards through every version of every
game that joins it.

## The chart and the numbers written out (round 397)

The owner: "plot out the state space small original engine and large new engine possibilities as if it were a
chart ... explain the algorithm, list and explain all the variables and note the theoretical potential number".

![The state space chart](statespace/chart.svg)

**The algorithm.** Every dimension above is a count of the values it can take, and the dimensions are independent:
a choice in one never limits another. So the number of distinct earths-and-maps is the product of the counts, and
its power of ten the sum of their logarithms. Each count is kept exactly as factors, a base to a power
(`core/StateSpace.h`): a 64-bit seed is 2^64, a map's 301 x 301 vertex heights 256^90,601. `wowdump
--statespace-factors` prints them; `tools/statespace_chart.py` multiplies them out with whole numbers (no rounding:
Python's integers have no size limit) into [statespace/original.txt](statespace/original.txt) and
[statespace/engine.txt](statespace/engine.txt), every digit, a hundred to a line (each about 220 KB), and draws
`statespace/chart.svg` (and `chart.png`, made from it at twice the size for the trailer, by any browser): one spoke a dimension, the distance out along it the number of digits in that dimension's
count on a log scale (so a choice of 5 and one of 10^218,189 can share a picture), the original's shape (orange)
inside WoW Engine's (blue), and (round 401) `statespace/bars.svg`, each dimension's two counts as a pair of bars
grouped by subject, the second of a series of charts that form from the variables. (Round 402) the game draws both
itself: Game Options' row that shows only "10^218562" opens it (frontend/StateSpaceView.cpp), the chart a row away. A test keeps the README's banner, the files' digit counts and the rows in agreement; run
the tool again when a row changes.

(Round 400, the owner:) the demo battles, the records and their lengths in time are a near-endless set of their own
on top of these: every battle a seed and a record that plays it back.

**The variables**, each row of the table above:

| Variable | The original | WoW Engine | Why |
| --- | --- | --- | --- |
| An earth's seed | 1 | 2^64 | the original has one earth; an earth from any 64-bit seed |
| Its sectors | 1 | 29 (2-30) | the war map's sector map is a byte; 999 when widened |
| Its size | 1 | 3,497^2 | 600-4096 pixels each way |
| Land, islands, roughness, the land's pull | 1 | 71 x 101 x 100 x 101 | land 10-80%, islands 0-100, rough 1-100, pull 0-100 |
| A fractal over it | 1 | 59,400 | 197 templates and none, power 1-100, three uses |
| Hand edits, each sector | 1 | (4096 x 4096 x 376 x 2)^30 | a moved middle, a pull of 25-400%, cut or kept |
| Battle maps made from a seed | 2^64 | 2^64 | packed for the original game: it plays them |
| A battle map edited by hand | 256^90,601 | 256^90,601 | each vertex's height on the largest map, 301 x 301 |
| A save's group | 5 | 256 | the original made 1-5; the save format holds 256 |
| A skirmish battle's settings | 239,811,840 | 239,811,840 | 2 x 2 x 30 x 4 x 24 x 3^4 x 257 (above) |
| The Martians' pods | 9 x 720 | 1000 x 720 | how many have come (a save's u32, 0-8 meaningful), the hours between |

The theoretical potential, then: **about 10^218,221 within the original game's limits** (218,222 digits) and **about
10^218,568 within WoW Engine's** (218,569 digits; with 999 sectors, 10^228,358). They count what can be made and
edited, before a single order is given in play: every game played forks each of them again.

## Where it goes infinite (round 409, the owner)

The owner: the space "would contain concepts such as animation and factions and how many could you make and render
and make look right or feel right in the original engine or new engine and with infinite colours instantly
accessible ... with the concepts as part of the state space calculation I think the answer comes out to infinite,
for many of the state space equations".

That's right, and it's the line between the two kinds of count here:

- **Bounded dimensions** (everything charted so far): each has a largest value, from a file's format (a byte, a
  16-bit patch number), a limit the original keeps (30 sectors, its map sizes) or one WoW Engine sets (4096 x 4096
  earths, 256 units to a group). Their product is a finite number, however large: 10^218,221 within the original's
  limits, 10^218,568 within the engine's.
- **Open dimensions**: new animations, new factions, new units and buildings scripted in, mods, colours past a
  palette's 256 (a PNG override is full colour), files of any length. None of these has a largest value: there's
  always one more frame, faction or mod. Count any one of them in and the total has no end. It is infinite (countably,
  as every one is a finite file), and so is every equation that includes one.

So the charts stay finite on purpose: each is the space **within a set of limits**, the original's or the engine's,
and says which. An open dimension, when it's charted (TASKLIST V8), gets a row of its own marked ∞, beside the finite
total of the bounded rows, so both answers show: a definite number for what fits the limits, and no limit at all
for what can still be made.

## The files as state spaces (round 438, the owner)

The owner: "the ojd files sort of become the state space variables such as state spaces within statespace equations
such the each variable is a state space flowing through the active level state space, and the original ojd
architecture would also reveal its limits this way".

So each of the game's files is a variable of the space above and a space of its own: OBJ.ojd's records (every unit,
building and weapon, each field with its range), AI.ojd's, SFX.ojd's, TEXT.ojd's lines, the battle maps, the
saves. A file's space is its records times each field's values; the game being played is one point in the product
of them all, moving as it's played (the "active level" space: the files fix what can happen, a game is where it is).

Charting a file needs two bounds, the same as every row so far:

- **The original's**: how many records and which values WoW.exe takes. Where its loader keeps a fixed table (the war
  map's sectors, the 8 pods), that's the bound; where the count is read from the file, the bound is whatever the
  loader's buffers and its checks hold, proven one loader at a time (FORMATS.md's audit, item 2: 0x414410,
  0x437750, 0x441580, 0x463D10, 0x40E7A0, 0x414DE0). Charting each file is how the original's limits become known,
  and a bound not yet proven shows as unknown, not guessed.
- **WoW Engine's**: its own variables' ranges, today's and where they could be widened.

TASKLIST F0 tracks it; the pods (round 437) are the first rule counted this way: 8 fixed in the original's code, a
save's u32 saying how many have come, against WoW Engine's 0-999.

## Made by hand and possible in theory (round 445, the owner)

The owner: "with example scripting, full git and version sweeping controls, it will make up its own series of full
on theoretical mod potential through a scripting and manual vs theoretical potential where the theoretical potential
such as models and animations or textures contains all possible human potential anyway". Two counts, then: what has
been made (the mods, scripts, seeds and records that exist, each in a version's history) and what could be (every
model, animation, texture and script the formats can hold, which "Where it goes infinite" above shows has no end).
The first is counted as it grows; the second is only ever bounded by the format each piece is written in.

## Its history (round 444, the owner)

The owner: "it should exceed potential and become an almost incalculable number ... to be displayed as a metric
somewhere ... keep track of them and their changes or evolutions properly". `docs/statespace/history.txt` keeps the
totals each time they change, a line a change with its round and what was added; a test holds its last line to the
count, so a new dimension can't go in without its line (and the patch notes say so). So far: 10^218,217 and
10^218,562 when first counted (round 389); 10^218,221 and 10^218,568 with the pods (round 437). Every dimension still
to come (the files' own spaces, F0; scripts, SCRIPTING.md; looks and worlds, M1 and O7) adds its line.

## The lens as a picture (round 441, the owner)

The owner: "basically all the game potential exists within the boundaries of the british isles and both games
engines as a lens or series of state spaces, that should be noted as a structure or three wavy circles or a chart or
something cool, in a way that shows them like a toroidal donut kinda like the sieve dimensions". Noted for the state
space viewer's next chart: the original's space inside WoW Engine's, both inside the British Isles' frame (every made
earth can be the British Isles made again, shape=original), drawn as nested rings round a torus, each ring a lens,
the files' own spaces (F0) as the rings' threads; the fractals as its texture. Not drawn yet.
