# Waves: rounds of agents testing and sieving the engine (planned, update 317)

The owner (after update 316): "prepare for the next round of rounds, preparing for multi wave and multi agent testing
and sieving of the WoW Engine through to the Sieve engine and every other engine, in such a way that we do this
naturally and natively." This is the plan for those rounds. Nothing in it is new machinery: each wave uses what the
engine has (headless runs, `--agent` turns, `--skirmish`, records with checksums, `tools/seed_sweep.py`, the hooks'
commands, the unit tests) and leaves records the next wave starts from.

## How a round goes

Each round is a few waves, each wave a handful of agents working at once, each given one part and the files that
show it. Every agent reports findings, never edits; the session that ran the wave applies the fixes, runs the tests
and a sweep, and the next wave starts from that build.

1. **Wave 1, reading**: agents read one system each against the original's listing and the docs (as the reviews of
   updates 306 and 311 did): the battle map, the war map, the network game, the front end, the hooks and skirmishes.
   Out: findings with file and line, a failing case for each.
2. **Wave 2, playing**: agents play the game in turns (docs/PLAYTEST.md): a campaign, a civil war, a network match
   between two agents, skirmishes of many seeds, the editor. Each game's record is kept. Out: what went wrong, with
   the turn and the record.
3. **Wave 3, sieving**: the records of wave 2 and a sweep of seeds (`seed_sweep.py`) replayed against the new build;
   a record whose checksums change is a change to look at; one that shows a fault is narrowed to its first tick and
   kept as a test (SKIRMISH.md "Sieving out bugs").
4. **Wave 4, the files**: the hooks' commands over every save and archive the owner has (`--check-save`, `--padmap`,
   `--export-canonical` and back), and the docs checked against the code.

A round ends with an update: the fixes, the records kept as tests, and what the next round should look at.

## What each wave is given

- the update's number and its manifest (`WoWEngine --hooks`), so its findings name the build;
- its part, its files, the docs to read first, and what the last round found there;
- for playing: a game folder of its own (`tools/playtest.sh` makes one), seeds or a save to start from;
- the rule: report, don't edit; say when unsure; give a failing case.

## Through to the other engines

The same waves run on ALTEngine once its hooks are in (a recorder, checksums: its Notes/game-hooks.md) and on Sieve
itself (its own reviews already run so: Sieve/docs/REVIEW*.md). Potentia's Sieve/engine/hooks.md keeps the order.
The records each wave leaves are the start of the store the owner means: games kept as seeds and records, checked by
replay, sieved for the states that break them.

## In the round after next: an AI that plays

The waves' records are also what a modern AI would learn from (PLAN I13; Potentia IDEAS 19.278): agents first, then
a trained computer player, offered as a Modern Gameplay option beside the original's AI.
