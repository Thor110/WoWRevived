# Modes and what each allows (the look-over of update 334)

The owner (after update 333): "a last run down and look over ... to lock down and bolt in all the systems and testing
systems for sieving a framework of state spaces that constrain modern options, cheats, limits, multiplayer, single
player, skirmish, all the simple crossovers that make many countless modes." This file is that framework as it
stands in the code: every way to play, every option, and whether each may meet each. A blank in the table is a
crossover no rule covers yet; those are the lock-down list's work (below).

## Switches, and their smallest form (the owner, update 335)

Underneath, every mode is a handful of switches (single player or network, campaign or civil war or custom or
skirmish, the editor on or off, each Modern option, each cheat), and every setting a number in a range. The modes
are their combinations, which is why there are so many from so few. The aim: every state and configuration kept in
its smallest form (a switch, a number, a line of text), for every mod and every way to play, so each combination is
easy to name, test, record and replay. Extending a range follows SKIRMISH.md "Extending the ranges".

**The rule of state spaces** (the owner, update 337), short enough to keep: there is no end to the states or their
combinations; give each its smallest form, keep every version, refuse what a mode can't hold and say why, and add to
any range freely by the rules for adding. The whole could be given a value by equations and ratios, but a value too
large to measure, kept for the fun of it.

## The modes

| Mode | How it starts | Its state is kept as |
| --- | --- | --- |
| Campaign | New Campaign, either side | a save (the original's form) |
| Civil war | the side's Civil War entry | a save with the engine's header |
| Custom campaign | Custom Campaigns, a file in Campaigns | a save (tagged; the original's form under it) |
| Skirmish, battle | Skirmish menu, or `--skirmish` | its record (`Skirmish.rec`) and history line |
| Skirmish, random campaign | the same, kind War map | a save, like a campaign's |
| Replay | Watch it again, or `--replay` | the record it plays |
| Editor | Escape, Editor, in a single-player game; Options, Save editor | the game's own save |
| Network match | the Multiplayer menu | `Network.nnn` and its `.match` |
| Arena | `--skirmish ... --arena` (headless only) | its result line |
| Walk about | F8 in a battle (an overlay, the battle paused) | nothing: a view |

## The options against the modes (as the code has them in update 334)

| Option | Campaign / civil / custom | Skirmish | Replay | Editor | Network match | Arena |
| --- | --- | --- | --- | --- | --- | --- |
| Modern Gameplay rules | the player's | the player's | the player's (a record made under other rules is "not judged") | the player's | **the host's, for both** | the player's |
| Skip briefings | the player's | the player's | always skipped by `--verify` | the player's | the match's option | always skipped |
| Typed cheats | yes | yes, **in the record** (update 335) | **the record's** | yes | **never** | no input |
| `[Debug] Mat` | in the rules code | in the rules code | compared as rules | in the rules code | fixed off | in the rules code |
| The editor, H to switch side | single player only | **no** (its rows hidden) | no | yes | **never** | no |
| Walk about (F8) | if on | if on | if on | if on | **never** | no |
| Colours (picker, `[Colours]`) | the player's; a custom campaign's own first | the player's | the player's | the player's | each player's own | the player's |
| Units to an object past 6 | as the save has them | **asks first** (the menu); the command line doesn't | as the record's line | as the save | as the host's save | as the line |
| More save slots | yes | (a random campaign's save) | - | yes | `Network.nnn` 1-999 | - |
| Music | throughout; the original's hold a setting | the same | the same | the same | the same | silent (headless) |
| Records with checksums | - | **battles only** | plays one | - | the match's own checksums | its line |

## The lock-down list (in order: each a test or a rule, so the crossover can't go wrong unseen)

1. *Done in update 335*: **Cheats in a recorded skirmish** (found in this look-over): a cheat typed during a skirmish (no fog, the cleared
   damage layer, the Mat flag) changes play but isn't in the record, so its replay can differ and `--verify` call it a
   fault. Rule: the record names the cheats in force (`cheats` line), the replay sets them the same; a record whose
   cheats this build can't set is "not judged".
2. *Done in update 343*: **The configuration tests** (`tools/check_config.py`, 83 cases: walk about's F8 forbidden
   when off and in a match, cheats taken in a skirmish and ignored in a match, the editor refused in a skirmish and a
   match, its reason logged) (FINAL.md "Now, in order" 1): every row of the table above run headless against each
   mode it allows, and each mode it forbids checked as forbidden (the editor's rows hidden in a skirmish, F8 doing
   nothing in a match, cheats ignored in a match).
3. *Done in update 343* (the configuration tests' match group): **The network match's options**: each Modern Gameplay rule, Skip briefings and the colours checked in a match of two
   engines on one machine: the rules the host's on both, the colours each player's own, the checksums alike.
4. **Limits**: units to an object 1-256 played in the arena, the slow ones timed; saves with more than 5 checked by
   `--check-save` (its caution) and, with the owner, by the original (PLAN I29, I38).
5. *Done in update 344* (the configuration tests' modes group; `--then <command> --then-ticks <n>` starts a second
   mode in one run): a skirmish after a campaign and after a skirmish, each battle's checksums those of the same
   skirmish started fresh; a replay played twice, the second as the first; a campaign after a skirmish from its own
   start file and name. (A replay after a match and the editor after a skirmish: the editor is refused in a skirmish,
   update 343; a match can't be left for a replay in one run, so that pair is the owner's in play.)
   **Modes started from modes**: a skirmish after a campaign (the campaign's state not carried over), a replay after a
   match, the editor after a skirmish, Again after a replay: each starts clean (wave 1 checked the skirmish ones).
6. *Done in update 344 for the menus' cases*: a record the build can't play is refused on screen with its reason (the
   last skirmish's replay: unreadable, newer, an unknown cheat, another tick rate, another start, another game's, not
   a battle; five of them in the tests), as the log already said; the skirmish that can't be made, a save that can't
   be loaded and the hooks' commands already said why; the editor's refusal in a skirmish or match is the log's
   (its row isn't shown there). **Every refusal says why**: a record, a save, a manifest or a setting the build can't take is refused with its
   reason, in the log and, where a player sees it, on screen (the hooks' commands do; the menus' cases to list).

## Filming and preview footage (when the AI and the tests are ready)

For the trailers (below) and preview clips:

- **Many instances at once**: `tools/arena.py`'s jobs run battles side by side; with `--frames` each keeps its pictures
  for a film. Colours set per instance (`[Colours]` in each game folder's ini), so the same battle can be filmed in
  several colourings.
- **Multi-agent skirmishes**: agents playing both sides (PLAYTEST.md's turns), and the modern AI against the original's
  (FINAL.md stage 4), their records kept, so any good battle can be filmed again exactly from its record at any
  resolution and from any view (walk about included: SKIRMISH.md "One state, three forms").
- **The shots**: a skirmish's seed and settings line written on each clip, so viewers can play the same battle.

## The trailers (the owner, update 334: no rush, planned thoroughly)

Each project had a trailer not long ago (WoWEngine's: docs/TRAILER.md). When the work above is done, each gets a new
one, long and short, showing its updates. They should be planned much more thoroughly than the last: WoWEngine's
showing skirmishes from seeds, records and replays, the editor, the colours, walk about, network play and the modern
AI; ALTEngine's its own. Sieve's trailer and description are where state-space programming is explained, with both
games as its examples; the games' own descriptions mention Sieve only as a fellow link among the owner's work (on
YouTube and GitHub), never as something the games need.
