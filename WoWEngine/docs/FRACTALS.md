# Fractals as map tools (round 378, update 372)

The owner: "record all the main charted and well known fractals as a base set of templates for users to use, they
could also use fractals as a mouse tool that places and uses the fractals in strange ways such as altering the
landscape or edges of lines on the warmaps sector boundaries ... just make these systems flow freely like that."
And: in general maps should be realistic (roads, towns laid out as the originals are); fractals are a tool and a
toggle for wacky and wonderful maps, never the default.

## What was taken from Sieve, and when

| | |
|---|---|
| From | Potentia (the owner's), its Sieve at **0.13.80** (`Sieve/CMakeLists.txt`), commit **e4a26f9**, 30 November 2026 |
| Specification | Sieve's `docs/SPECIFICATIONS.md` 12.0t, "The fractal dimension": `sieve-fractal-v1` to **`-v6`**, and the chart `sieve-fractal-chart-v2` |
| Taken | The **197 charted rulesets** (`Sieve/data/fractals/*.fractal`, 60 v1, 7 v2, 40 v3, 48 v4, 32 v5, 10 v6) and their chart (`chart.txt`: each one's title and source), copied unchanged into `WoWEngine/Fractals`; the rules' sources are in Sieve's `docs/FRACTAL-SOURCES.md` (*The Algorithmic Beauty of Plants*, Wikipedia, Fractint and others) |
| Not taken | Sieve's code. The reader, the turtle and the drawing are WoW Engine's own (`core/Fractal`), written from the specification; Sieve's drawing stays the reference picture, and WoW Engine's isn't promised to match it pixel for pixel (its depth is chosen for maps, where several rules apply its pick is its own splitmix of the seed, the step and the place, and it draws a field of 0-255 rather than a picture) |
| Used for | Terrain and map editing: the earth generator (land raised, sea cut, borders bent), the battle map editor's fractal stamp, and the templates as a set any mod adds to |

When Sieve's fractal dimension moves on (a `-v7`, more charted fractals), this table is where the newer version,
commit and date go, with what was taken again.

## The reader (`core/Fractal`)

- `Parse`: every family of v1-v6: substitutions; L-systems with angles in tenths or `360/N`, scale, seed, ignore,
  defined turns and scales, contexts and several rules a symbol, the 3D turtle (+ - & ^ \ / | ! [ ] " '); IFS maps;
  escape and converge formulas (prefix notation over complex numbers: + - * / ^ abs conj cos exp log sin, z c i x y,
  julia, view); elementary and life-like automata; attractors, flows (Runge-Kutta) and aggregates.
- `Draw`: a field of 0-255 at any size, the fractal fitted with its shape kept: an L-system's lines, an IFS's points
  (every sequence of maps to its depth), an escape set's inside and outside, an automaton's rows or field, an
  attractor's points, a flow's path, an aggregate's cells. Depth -1 picks one that keeps lines apart.
- The arithmetic is + - * / and square roots, sine and cosine from core/DetMath, exp and log made from them here, so a
  field (and an earth made with one) is the same on every machine.
- `Templates`: the main folder's `Fractals` (shipped with the release, from `WoWEngine/Fractals`), then each mod's
  `Fractals`, one of a name replacing the last. A `.fractal` file is a ruleset; `chart.txt` lines `fractal <name>
  <title>` and `source <where from>` title them.
- `wowdump --fractal <file> <out.png> [size] [depth]` draws one; `wowdump --fractal-sheet <folder> <out.png> [cell]`
  draws every template on one sheet (all 197 read and draw).

## Where they're used

- **The earth** (the seed line's `fractal=<name>`, `fpower=1-100`, `fuse=0|1|2`; the earth editor's Fractal row,
  whose wheel runs through the templates, and its use and power row): 0 the land is raised along the fractal (taking
  over from the oval as the power grows, so the land is the fractal's shape), 1 the sea is cut along it, 2 the
  sectors' borders are bent by it. The owner shared one on Discord as "fractal Martian borders!".
- **The battle map editor**: F stamps the chosen fractal into the ground under the mouse, 41 vertices across, its
  lines raised by up to 40 (Shift+F cuts them down, to water where it goes low enough); G picks the next template
  (Shift+G the one before). Kept with the save as the other ground edits are.

## Next (the owner's notes, round 378)

- A **fractal map toggle** wherever maps are made or edited (setting up, playing, editing): wacky and wonderful
  battle maps and war maps, beside the realistic ones that stay the default.
- Fractals as **colours, patterns and roads** too, not only ground: a ruleset's lines as a road net or a town's
  streets, its field as the ground's colours.
- **Martian earths**: fractal borders and land suit the Martians' side (emphasised by the owner); perhaps their
  earths' default style.
- **A mouse tool on the war map**: drag a fractal along a border between two points (with X4's border tools), or stamp
  it on the land.
- Templates of the owner's own and mods', and fractals as a seed's dimension in the state space (Sieve's way).
