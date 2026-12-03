# Metadata, achievements and the users' backup (a layout, not built)

(Round 414, the owner: "lay it out so that we know what it would look like but dont build it yet so that all maps and
campaigns have meta data and maybe even achievements and much much more ... a system that hooks all of it up to a
user backup ... backing up all users save games as state spaces across the infinite game and game crossover or
faction swapping"; and: "we dont need leaderboards to release ... it is a super later thought kind of after the new
trailer far away".)

Nothing here is in the release. It is written down so that what's built before it (seeds, saves, mods, clan tags)
leaves room for it. The order: the release, the new trailer, then this, leaderboards last of all.

## 1. Metadata on everything

Every map, earth, campaign, save and mod carries a small text file beside it, the same layout for all, so any of
them can be listed, searched, compared and placed in the state space.

```
<thing>.meta            (UTF-8, "key = value" lines, as the engine's other side files)
kind      = earth | battle map | campaign | save | mod | replay | clan tag
name      = The Drowned Isles
made by   = (the player's chosen name, never anything private)
made with = WoW Engine 0.x.y (round NNN)
seed      = <the seed line>            (the whole thing made again from this, where it can be)
plays in  = WoW Engine; WoW.exe        (which executables: the "Original:" / "Custom:" marking, B1)
limits    = original | engine          (inside the original's limits or past them, ENGINE_LIMITS.md)
factions  = Humans, Martians           (or the custom factions it uses)
sectors   = 30
players   = 1-2; bots = 1
parent    = <the hash of what it was made from>   (an edited earth points at the earth it came from)
hash      = <the content's hash>       (core/Hash; the same content, the same hash, on every machine)
```

- `parent` makes a tree: every edit, translation (`shape=original`), faction swap and crossover is a branch of what
  it came from, the compatibility layers' tree (TASKLIST) with the player's own work on it.
- `hash` is how two copies are known to be the same thing without comparing them byte by byte.
- The state space charts (V8) can place any one of them: its point is its seed and settings.

## 2. Achievements (optional, local first)

Small records of things done, kept by the game in the player's folder, shown on a page of their own. Nothing sent
anywhere unless the player chooses.

```
Achievements.txt        (one line each: date, the achievement, the save or replay it came from)
2027-03-01  Held London with no losses          Human.003 (replay Skirmish-...rec)
2027-03-04  Played an earth of 30 sectors past the original's limits
```

- Each is checked from what the game already knows: a battle's result, its record (the replays prove it), the
  seed's settings.
- Kinds: battles (held, taken, with what), campaigns (finished, on which earth, which side, which civil war),
  editors (an earth made, packed for the original and played there), the lens (a map played in both executables),
  limits (the 256-tripod group, J1c).
- Every achievement's rules are a file the mods can add to, so a campaign can bring its own.

## 3. The users' backup: every save as a point in the state space

The far idea: the players' saves, earths and campaigns kept safe, and seen together as one space.

- **Local first.** A backup is a folder (or zip) the game writes: every save, its `.meta`, its seed and its
  side files, with an index. Restoring is unzipping it. No account, no server.
- **As state spaces.** A save is stored as its seed and settings plus the changes from them (the editor's undo
  history already records the changes), so most saves are a few lines and the same earth is kept once.
- **Shared, if chosen.** Later, an optional place to send a backup to (a self-hosted server, as wowrelay is), so a
  player keeps their saves across machines and can share an earth or a campaign by its hash.
- **Crossovers.** Because every save says which factions, earth and limits it uses, a save can be offered to the
  other side (faction swap), to the other executable (the original, when inside its limits), or to another earth
  (the same sides and sectors on a different map), each a new branch with the old one as its parent.

## 4. Leaderboards (last of all)

Only once the above exists, and only if it's worth the keeping: scores from replays (which can be checked by
playing them back, so nothing has to be trusted), by seed, by earth, by players-to-bots ratio and difficulty
(TASKLIST N3). Storing and managing them is a burden, so they wait until everything else is done.

## What's done now that this builds on

- Seeds and the settings line (SKIRMISH.md, MULTIVERSE.md); This seed, explained (core/SeedKeys.h).
- Records and replays that play back exactly (`--replay --verify`).
- Hashes of content (core/Hash), the rules fingerprint in the skirmish history.
- The editor's undo history; side files beside saves (`.colours`, `.multiverse`, `.groundNN`, `.sceneryNN`, `.rules`).
- Player icons and, to come, clan tags (TASKLIST N0-N1).
