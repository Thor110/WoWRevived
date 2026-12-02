# How WoW Engine's systems fit together (round 448)

The owner (round 448): "make sure that all systems work together as best as possible somewhere along the lines for
reference at least, plus we have the original nsb and all the gen tools as example or preservation and
modernisation all wrapped up to its absolute limits". The reference: each system, what it takes and gives, and how
it stays joined to the original game's own files. ENGINE-MAP.md maps the original executable; this maps WoW Engine.

## The thread through everything: the seed line

`key=value` words (core/SeedKeys.h for each key's text in five languages, core/Skirmish.cpp for reading and writing
them) make every skirmish, Multiverse earth and made battle map. The line is kept beside each save
(`<save>.multiverse`, `.colours`, `.groundNN`) and at the head of every record, so any game can be made again from
it. Each key is a dimension of the state space (core/StateSpace.h, STATESPACE.md, its history in
docs/statespace/history.txt).

## The systems, in the order a game flows through them

| System | Code | Takes | Gives | Joined to the original by |
| --- | --- | --- | --- | --- |
| Installer and launcher | src/install, src/launcher | discs or images, language, HD movies | the game's files, WoWRevived.ini | the same folder and ini as WoWRevived and WoW.exe; other programs' settings kept (Settings::RestoreDefaults) |
| Settings and presets | frontend/Settings, core/SettingsTable.h, Presets.cpp | WoWRevived.ini | every option, a first start as the original | the original's own [Tweak], [Options] and the rest, read as WoW.exe reads them |
| Earths | warmap/Generate.cpp | a seed line (or shape=original: the original's sector map) | sectors, borders, links, homes, pod sectors, names | shape=original keeps the original's 30 sectors, numbers, homes and battle maps (round 441) |
| Made battle maps | core/LandMaker, core/Package | a sector's seed and its borrowed original map | CLS, ATM, mini-map | the borrowed map's sea, size, entry points and sites kept; joined for vehicles (round 439) |
| The original's scenery | core/Scenery (.nsb), Package::KeepScenery | the original map's .nsb | in the pack for the original game, the scenery that still fits the made land (in WoW Engine itself made land has no scenery yet: TASKLIST D2) | the original's own format, read and written as WoW.exe reads it |
| War map and battles | src/warmap, src/battlemap | a save or a made start | the game, its computer players | the original's rules, read from its assembly (docs/survey, docs/review) |
| Saves | core/SaveFile, core/Research | the game | .000-.999 files | the original's format; the engine's tag only where it adds (civil wars, custom, Multiverse); research read across a grown tree (round 438); a copy for WoW.exe (hooks::ConvertForOriginal) |
| Records and replays | core/Skirmish, battlemap | a seed and the players' commands | the same battle, exactly | checked against kept records (tools/check_records.py) |
| Editors | frontend/EarthEditor, Editor, battlemap's editor | any save, earth or map | the same, changed; campaigns | write the formats the game reads; the pack for the original game (MULTIVERSE.md) |
| Mods and overrides | frontend/Mods, OVERRIDE.md, TEXTURES.md | a Mods folder | pictures, models, sounds, maps, colours, pods, icons | the original's file names, so a mod replaces what the game already loads |
| Custom campaigns | core/CustomCampaign | a text file and a start save | a campaign | a start file in the original's save format |
| Multiplayer | src/net, src/relay | two engines | one game in lockstep | the host's rules and data checked to match (DataFingerprint) |
| Hooks | HOOKS.md, `WoWEngine --hooks` | other programs | the manifest of what can join | WoWPatches for WoW.exe itself |
| Tools | tools/*.py, wowdump | the game's files | checks, charts, sweeps, releases | round trips of every format (check_formats.py, FORMATS.md) |

## Kept and made new together

The original's files are never changed in place: WoW Engine reads them, and what it makes (made maps, packs for
the original, mods) sits beside them under its own names, so the original game and WoWRevived's tools go on working
on the same install. Where the original's formats can carry something new (made battle maps, pod counts, research
saves), it's written so WoW.exe reads it too; where they can't, it's WoW Engine's only and says so (BeyondTheOriginal,
the editors' red values, "This seed, explained").

## The checks that hold it together

Every round's full checks: the unit tests (tests/, wowtests), the kept records replayed (tools/check_records.py), a
seed sweep compared (tools/seed_sweep.py), the configuration cases (tools/check_config.py: settings, skirmishes, editors, the copy for the original, research
across trees, the war map's computer player on a made earth), and every format's round trip (tools/check_formats.py). A change to any system
that breaks another shows there before a zip goes out.
