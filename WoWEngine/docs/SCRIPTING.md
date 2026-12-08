# Scripting, objectives and mission markers (round 442: planned, not built)

The owner (round 441): "a repeating programming math language built into the engine for scripting ... series of
fractals and combos"; (round 442): "scripting language if and where possible for fully custom campaigns and single
level battle skirmishes with specific objectives and all sorts of crazy mission markers through a truly dynamic rule
and state space architecture".

This is the design, written before v0.3.3 goes out and built after it (TASKLIST C4b). Everything in it is an
option: a game without a script plays exactly as it does now, and the original game's campaigns never need one.

## What it stands on (already in)

- **The seed line** (core/SeedKeys.h, SKIRMISH.md, MULTIVERSE.md): a line of `key=value` words that makes every
  skirmish, earth and battle map, kept beside each save and in every record. A script is the same idea grown: more
  words, and words that are rules rather than numbers.
- **Custom campaigns** (CUSTOM.md): a text file of keys (kind, start, pods, hues, pod count and hours, a civil war's
  layout) and its own files beside it (intro, outro, briefing, narration, reskins).
- **Records and replays** (SKIRMISH.md): every battle a seed and its players' commands, played back exactly. A
  script's effects must be part of what a record replays, so a scripted battle is still a seed.
- **Hooks** (HOOKS.md): the places other code joins in (the manifest, `WoWEngine --hooks`).
- **The agent driver** (`--agent`, MODES.md) and the screenshot key scripts: a running game driven from outside.
- **Fractals** (FRACTALS.md): 197 templates, a key and a tool everywhere: the repeating shapes the owner means.

## The language

Small, line by line, readable in a text editor, in the same `key = value` style as everything else, so a campaign
file, a mod's `mod.txt` and a skirmish line can all carry it:

    # an objective: hold the sector for 20 minutes of battle
    objective = hold sector for 20:00
    # a marker on the battle map, named, shown on the mini-map, the objective's place
    marker = "The Bridge" at 2400,1600 radius 300
    objective = reach "The Bridge" with 3 units
    # a rule: when it happens, what follows
    when unit lost "Ironclad" then message 1951
    when time 10:00 then reinforce side 0 with 62,62,89 at entry 4
    # repeating: the same rule over a range, or a fractal's shape
    repeat 5 marker = "Beacon #" at fractal 37 step #

- **Objectives**: hold, reach, destroy, protect, survive, collect (resources), research (an item), each with a time
  and a side; the battle or campaign ends on them as well as on the original's rule (one side gone).
- **Markers**: named places on the battle map or war map, drawn as the game's own icons (UI-ICONS.txt), shown on
  the mini-map, a script's to move.
- **Rules**: `when <event> then <action>`, the events the game already raises (a unit lost, a sector taken, a pod
  landed, research done, an hour struck; round 582: scenery down, scenery rebuilt, a pod's wreck cleared, WarMap's
  SceneryFell, SceneryRebuilt and PodCleared) and the actions it already has (a message, units added, a sector's owner, a
  speed, a sound, a movie).
- **Repeating**: `repeat N` and `#` for the count; fractals and seeds as sources of places and numbers, so a script
  can lay out a hundred markers or a whole campaign's battles from one line.

## How it stays a seed

A script is text kept in the save and the record like the seed line, and runs inside the simulation's tick, from
its own deterministic random stream (core/Random's streams), never the clock or the screen. The same script, seed
and commands give the same game, so records, network matches (the host's script, checked as the rules are) and the
state space all hold. Each objective, marker and rule is a dimension of the state space (STATESPACE.md "The files as
state spaces").

## Built in stages (after v0.3.3)

1. Objectives for single battles (hold, survive, destroy) as skirmish keys, with the end box and records.
2. Markers on the battle map and mini-map.
3. `when ... then` rules over the existing events and actions.
4. The same in custom campaigns (the war map's events, sectors, research).
5. `repeat`, fractals and seeds as sources: scripts that make scripts.
6. A mod's own scripts, and the editors writing them (a marker placed with the mouse, an objective from a menu).

The first showcase (round 445, the owner): the Tour, one button, the Earth, the Moon and Mars in a loop on tiny
made earths, each a quick battle or two, a line about the real place and no more (TASKLIST O7g).
