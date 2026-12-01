# Multiverse: procedural war maps and battle maps (planned, round 368)

The owner (round 368): "procedurally generating different earths from the multiverse in essence, with from
30-seedmax sectors or maybe even go as low as 2 ... procedural warmaps and battle maps", "people could save those
seeds and use them to create mods, so you could just pause a randomly generated map, dump the seed via options dump
map seed to text, then any map from any mod martian, human or otherwise could be reused and be its own state space",
"it might be easier to have more players or bots rather with randomly generated maps", "it can be a multiverse mode
with its own settings ... some modes and things might require their own save game folder such as a GameSave folder
alongside the original SaveGame folder ... a text document readme note inside each folder that explains each
folders purpose and what saves work or dont work with the original game".

When: after the main work (REMAINING.md A, the network and many-sides steps M1-M6), as its own general mode; then
a showcase mod made with it (factions other than Humans and Martians).

## What it is

A mode of its own, **Multiverse**, beside Campaign, Civil war, Custom campaign and Skirmish. Each game is one
"earth": a war map of N sectors and a battle map for each, all made from one seed. The same seed and settings always
make the same earth, on any machine, so an earth can be named in a line of text, shared, replayed, raced and built
on.

- **Sectors**: from 2 up to a maximum the engine can hold (the original's 30 the default; past 30 the counts that
  are a byte or a fixed array in the original's form are the limit to lift first, SKIRMISH.md "Extending the
  ranges"). Small earths (2-6 sectors) are quick duels; large ones are the many-players games.
- **Players**: more sides fit naturally, since an earth is made for its player count: each side gets a start
  region of fair size and distance. The many-sides work (M3, M4, M6) is what this builds on.
- **Factions**: Humans, Martians, or a mod's own (the faction a mod defines; the Martian or Human rules under it
  until a mod's rules exist).

## The seed line

Like a skirmish's (SKIRMISH.md "The settings"), one versioned line, every value in a range:

    v1 kind=multiverse seed=<seed> sectors=<2..max> players=<n> factions=<list> land=<style> water=<amount>
       rivers=<amount> towns=<amount> resources=<amount> start=<rule> mods=<folders>

The generator reads only this line (and the named mods' files), so the line is the earth. Values not given take
their defaults; a newer engine reads every older version the same way it did (records stay replayable).

**Dump map seed to text**: in a multiverse game, Escape (paused), Options, Dump map seed: writes the line to
`Multiverse\Seeds\<name>.txt` and says where. **Start from a seed**: the Multiverse menu lists those files and takes
a line typed or pasted. A seed file can sit in a mod (`Mods\<mod>\Multiverse\Seeds\`), so a mod can ship its earths.

## What the generator makes

1. **The war map**: the sectors as regions on a generated land mass (a Voronoi-style split of a height field),
   their links (who borders whom), the sea and rivers between, the towns (the resources a sector gives), each
   side's starting sectors, and the war map picture drawn from those (terrain shaded by height, borders, names
   made up from the seed).
2. **Each sector's battle map**: the land heights (as a LAND<nn>.CLS holds them), the ground (.ATM), the roads,
   rivers and bridges, trees and scenery, the towns' buildings, placed by rules the original's maps follow (where
   the game's units can and can't go, bridges where roads meet water, deployment edges facing the neighbours).
   Made when a sector is first entered, from the seed and the sector's number, so a 200-sector earth costs nothing
   until it is played.
3. **The mini maps** and anything else a sector needs, the same way.

Everything a sector needs is in the engine's own forms, so the battle map, the AI, saves and records work on a
generated earth as they do on the original's. **Dump this earth** writes its files as a mod (`Mods\<seed name>\`,
MAPS\ and the war map's files): an earth kept, edited by hand and shared like any mod, or reused under any other
mod's look.

## Saves

The original's saves can't hold a generated earth, so the mode gets its own folder:

- `SaveGame\` stays the original's: saves the original game loads (and the engine's campaigns and civil wars, as
  now).
- `GameSave\` (new): saves only WoWEngine loads, the multiverse first (a save holds the seed line and the earth's
  state; the earth itself is made again from the line). Later, other engine-only modes may move here too.
- Each folder gets a `README.txt` saying what it is for, which saves in it the original game loads and which it
  doesn't, and where the other folder is.

## Order of the work (when its turn comes)

1. The seed line, its menu and the GameSave folder with the two readmes.
2. War maps: 2 to 30 sectors, links, start regions; drawn; played with the existing battle maps reused for each
   sector (picked by the seed) so the war map can be tested on its own.
3. Battle maps: heights, ground, water, roads and bridges, scenery, towns; checked by the route finder and the AI
   in the arena on many seeds (every generated map playable by both sides).
4. Dump map seed, Start from a seed, Dump this earth as a mod.
5. Past 30 sectors; more players and bots.
6. Records, sweeps and the configuration checks for the mode (every seed a test).
7. The showcase mod on top.
