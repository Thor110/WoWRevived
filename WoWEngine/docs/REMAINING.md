# What remains (round 369, the engine at update 364)

## Now (round 656): London's river carried on (`mapgen=12`)

(Round 656, the owner: "Carry London river on".) The Humans' home river is the earth's own main stream through the
home, carried over its neighbours' maps to the sea. Left: `mapgen=11`-`12` tried in the game and measured with the
game's files (survey, match, arena); slope 5 rarer than the originals'.

## Round 655: procedural battle maps the default

(Round 655, the owner: "Switch the default".) The menus' battle maps are `lands=5 landmatch=1`; old lines and the
remixed choice as before. Left: `mapgen=11` tried in the game and measured again with the game's files (survey, match,
arena); slope 5 rarer than the originals'; a home's river not carried on to its neighbours' maps (done round 656).

## Round 654: big hills, sea cliffs, the homes as London and the Grampians (`mapgen=11`)

(Round 654, the owner: "Hills and cliffs first".) Two to four big hills with steep scarps, cliffs on about half the
open coast, a stepped plateau under the Martians' home and a river past the Humans'; the made earths' homes take the
capitals' own plans; the game over can't be dodged, and an option keeps the war going after a capital falls. Not yet
done: the survey, match and arena measured again against the originals (no game files in this round's container),
and the whole tried in the game. Still left: slope 5 rarer than the originals' (about 1% to their 4%); a home's
river doesn't run on to its neighbours' maps; the owner's eye and the switch to `lands=5 landmatch=1`.

## Now (round 653): procedural maps tidier and calmer (`mapgen=10`); the switch is the owner's

(Round 653, the owner: "Improve maps more".) No specks of rock, brown or meadow; fields in larger farmlands; smoother
land with more level ground; rivers that bend; versions 1-9 unchanged. Measured again (the survey in range, the match
as before, the arena over 36 seeds: 13 battles decided against 17 on the originals, the same result on 30 seeds (25 with mapgen=9) and the same side ahead on 35 (33)). Still unlike the originals: their few big, steep, shaded hills and sea cliffs. Left: the owner's
eye and the switch to `lands=5 landmatch=1`.

## Now (round 652): procedural maps nearer the originals (`mapgen=9`); the switch is the owner's

(Round 652, the owner: "Improve maps first".) Fields in large blocks of their own colour, broader patches of grass,
crags standing on the earth's rock, winding necks with ragged ends; versions 1-8 unchanged. The gates measured again
(the survey in range, the match's coast closer, the arena over 36 seeds: 14 battles decided against 17 on the originals (as in round 651), the same result on 25 seeds (29 before) and the same side ahead on 33 (34)). Left: the owner's eye on the new gallery and the switch to
`lands=5 landmatch=1` (and whether `shape=1` earths keep Remixed).

## Now (round 651): phase 16 prepared; the switch is the owner's

(Round 651, the owner: "Prepare phase 16".) The gates measured: the survey on five earths (every measure but the
sites in range), the new match measure (88-92% of land agrees), the arena (14 of 36 decided against 17 on the
originals, the same result on 29), the gallery; determinism on Windows and macOS runs in CI when pushed. Left: the
owner's eye on the gallery and the switch to `lands=5 landmatch=1` (and whether `shape=1` earths keep Remixed).

## Now (round 650): battle maps made faster; phase 14 done

(Round 650, the owner: "Start phase 14".) Every battle map's ground painted on threads, byte for byte the same maps;
the largest procedural map 0.72 s on four cores; the log times each map. Phase 14 done. Left: 16 (making procedural
maps the default), the owner's decision.

## Now (round 649): procedural maps for WoW.exe; phase 13 done

(Round 649, the owner: "Finish phase 13".) Pack for the original game and `wowdump --package` make procedural maps from a
`lands=5` line (each sector's own scenery and mini-maps, within the original's limits). Phase 13 done. Left: 14 (speed,
threads, caching) and 16 (the default switch, the owner's).

## Now (round 648): make this sector again

(Round 648, the owner: "Start phase 13".) Phase 13 begun: a procedural sector's map made again from a sub-seed (`sectorseed=`, Alt and
the wheel over the sector on the menus' earth); the battle map editor's ground and scenery edits checked on procedural
maps. Phase 13 left: dump as a mod and `--package` for WoW.exe with procedural maps; then 14 and 16.

## Now (round 647): the war map's railways on the battle maps; none built on

(Round 647, the owner: "not bad at all, I found a building on the railway so that is something to watch for but yes continue!") Phase 2's railways: `warmap::EarthRailways` lays each between two neighbouring sectors'
chief towns over the earth, the war map draws them and the battle maps lay the same line (`mapgen=8`); and every
battle map clears the buildings and trees from a railway's bed as it loads (`railways::ClearOfLines`), which a
building left by an original or remixed map stood on. Phase 2 done; next 13, 14 and 16.

## Now (round 646): the war map's land cover on the battle maps

(Round 646, the owner: "Continue phase 2".) Phase 2's land cover: `warmap::LandCover` gives each earth pixel grass, fields,
heath, rock, woods or meadow, the battle maps lay their ground and woods by it (`mapgen=7`) and the war map tints its
land by it. Phase 2 left: the railways moved onto the roads' places; then 13, 14 and 16.

## Now (round 645): the war map's towns and roads on the battle maps

(Round 645, the owner: "excellent work, repo updated, continue".) Phase 2's towns and roads: `warmap::TownsAndRoads` places about three settlements a sector and
joins them, the battle maps lay them (`mapgen=6`) and the war map draws them. Phase 2 left: the land cover (the
earth's fields, heath, rock and woods, so the battle maps' ground agrees with it) and the railways moved onto the
roads' places; then 13, 14 and 16.

## Now (round 644): the war map's rivers on the battle maps

(Round 644, the owner: "yes move on to the procedural work next finish it up".) Phase 2 begun: the earth's rivers (`warmap::RiverFlow`) are carved by every procedural battle map
under them (`mapgen=5`), the war map draws the same ones, and neighbours agree at their border. Next in phase 2: the
land cover, the towns and the roads on the earth (so the battle maps' towns and roads are the war map's too), then
13, 14 and 16.

## Now (round 643): measured, pinned, bases clear

(Round 643, the owner: "yes move on to the procedural work next finish it up".) Phase 1's `--mapgen-check` measures the made maps against the 30 originals (all ground and woods
measures within their range; averages close, grass a little high and rock and shore a little low); phase 11's
sites: no road across a base's ground (`mapgen=4`), 97% usable against the originals' 77%; phase 15: every
generator pinned in the tests on all three platforms, the land in the network check. Next: the earth layers
(phase 2: rivers, towns and roads on the war map that the battle maps take), then 13, 14 and 16 (the default is the
owner's to switch after a look at a gallery).

## Now (round 642): ways in joined, railways, docks

(Round 642, the owner: "work through each one bye one until done".) Done, each in `mapgen=3`: the ways in and sites kept on the main land (a headland, then
a broad neck; the arena's stranded machine of round 641 is gone, its seed's last attacker now a builder holding at
its way in, which the defenders never look for: the AI's, not the land's); railways known to the generator, kept
clear and bridged or embanked over water; docks on open water by coastal towns. Walls and fences: none, as the
originals have none as scenery. Still to do in phase 7-8: stations placed with the made railways by default (the
"Stations on every railway" option does it today), settlements taken from the war map's own towns (phase 2),
`--mapgen-check` (phase 1), then 13-16.

## Now (round 641): procedural settlements and bridges

(Round 641, the owner: "keep going with the next phases, villages and roads, buildings could all be procedurally
done rather than copied from the originals".) Phase 8 has its first pass (`mapgen=2`): farms, villages and a town
laid out by rules, landmarks, bridges where roads cross water (docs/PROCEDURAL-MAPS.md 4a and 4b). Still to do for
it: walls and fences round farms and churchyards, docks and cranes on a town's waterside, railways and their
stations and bridges (447), settlements taken from the war map's own towns (phase 2), and a check of how the AI's
bases sit among the houses over many seeds. Found in round 641's arena runs and older than it (the same land with `mapgen=1`): a `kind=battle` map made without an earth can leave a way in on an island joined by a thin causeway (`JoinLand`), where a large unit finds no route (sector 4, seed 4F2A-91C3-0001-2: one Martian machine left at cell 247,161, undecided at tick 14000); its ways in want phase 3's edge-facing rule without an earth too. The arena now prints "arena last units" (type@cell) for a side down to three. Then `--mapgen-check` (phase 1), the earth layers (phase 2) and 13-16.

## Now (round 640): procedural battle maps, first pass

(Round 640, the owner: "lay out a long task list and work through as many phases as you can".) `lands=5` plays: phases 0, 3, 4-7, 9, 10 and 12 have a first pass and
phase 1 its survey (docs/PROCEDURAL-MAPS.md section 4a). Next, in order: `--mapgen-check` scoring a made map against
the originals (phase 1); the war map's own rivers, towns and roads as earth layers (phase 2) so the battle maps can
carry them; towns and villages (phase 8); bridges and railways (phase 7); then the editors, speed and the default
switch (13-16).

## Now (round 639): the plan for procedural battle maps

(Round 639, the owner asked for "a long and detailed plan to making accurate battlemap procedural generation" with
the war map and battle maps matching, procedural as the default and today's remix kept as a toggle.) The plan is
docs/PROCEDURAL-MAPS.md (TASKLIST A6r): phases 0-16, about 37 rounds; nothing built yet. Phase 0 (the toggle and the
stand-in pipeline) is the next step when the owner says go.

## Now (round 638): defences under construction

(Round 638, Darth1138: "When I place standard buildings down, they are shown as properly unbuilt, with only the base of the building there. However, with defences, they are shown as completely built, just unable to fire until they are 'built' by the digging mechanism/sappers lorry"; the owner: "Which I believe is the case as I encountered a turret spawning complete and still able to face enemies but unable to shoot.") An unfinished emplacement now has only its base: no turret, guns or
parts until it's built (the original's 0x48F7C0). TASKLIST R16 done.

## Now (round 637): players' reports: the voice after taking a sector, saving

(Round 637, Darth1138: "Okay, now the opposite problem has happened with this new update. Whenever I take a enemy sector, it reports that the 'enemy' attack has been repelled. It does correctly state when a controlled sector has been lost"; bowenwxm: "My games don't appear to be saving, just put an hour into my first "proper" playthrough and come back to it and it's not in my saves folder or available in the menu."; the owner: "lets check a few things such as ensuring that it auto-saves when exiting a battlemap, like the original does".) The voice fixed (the holder as the battle began);
the window's close saves; a failed save is shown. Asked of the players: what "defences are placed prebuilt" means
(Darth1138, with a picture and WoWEngine.log), and for bowenwxm, where the game is installed, how the game was left
and the "Saving game to slot" lines of WoWEngine.log.

## Now (round 636): ready for v0.3.5

(Round 636, the owner: "can you update release notes md accordingly for the next release, version numbers and all, look around and do one last tidy up as well for any documentation that might still be on the previous version number etc".) docs/RELEASE-NOTES.md is v0.3.5's (what's new since v0.3.4) and
docs/RELEASE-STEPS.md the steps for it; the version stays 0.3.5 (CMakeLists.txt), update 636. Next: the owner runs the
release (RELEASE-STEPS.md); once it's out, the version goes to 0.3.6.

## Now (round 635): a message box lets go of the mouse

(Round 635, the owner: "while I was moving the warmaps minimap around a notification popped about a battle and I got stuck between a notification and moving around on the minimap, the notification should take priority and the moving around on the minimap be released".) Done: WarMap::ReleaseHolds as a box, a question or an information page opens; the
battle map's end box does the same. Checked headless against the build before (the drag no longer outlives the box).

## Now (round 634): Auto Resolve by strength; the large map's dots

(Round 634, the owner: "did we also look at the auto resolve, apparently 2 ironclads in human vs human lost against a truck which shouldnt happen, how does auto resolve in battles work out strength etc".) Auto Resolve and the war map's unfought battles go to the stronger side by the
original's AI.ojd strength (0x441E70), not the head count of battle units. The large map's (M) dots are in place again. Next: a measured check in the arena of
the closest pairings (a full group of top-mark lorries against two first-mark ironclads is near even by the weights).

## Now (round 633): every key can be moved

(Round 633, the owner: "everything should always be rebindable because of accessibility generally".) The Keys menu's "Every key" pages move any key the game reads, everywhere, before each
screen's own bindings; modifiers and left / right clicks included. Nothing is fixed. Next: hand checks of the
modifier moves (a real keyboard, which a script can't hold), then the release path.

## Now (round 632): walk about's and the editors' keys rebindable

(Round 632, the owner: "go ahead with round 632"; "in the long run every key should be rebindable".) Walk about (27
actions) and the earth drawing (17) have groups of their own on the Keys pages; F8, F9 and X join the battle map's,
Delete and Insert the battle map editor's. Still fixed: Escape, Ctrl+digit groups, the drawing's Ctrl+Z / Ctrl+Y, and
the earth editor's own screen (Left / Right, Backspace, E, V, R, N), its rows being its settings rather than actions.

## Now (round 631): war map zoom; the clock's speeds

(Round 631, the owner: "go ahead with round 631"; "could you check the time as the user says they think it might run
slower or different to the original".) The war map zooms (+, -, wheel, Z) and its clock uses the original's speed
table (0x4BA470: 0-4 then 6-16 hours a second) over "Game Frequency". Next: the rest of the keys rebindable (walk
about, the editors' fixed keys).

## Now (round 630): the electric fence's wires hidden at wiring

(Round 630, the owner: "we will also need to do the hiding of the wires after all of this".) A finished Martian post
wired with no Power Plant started hides its lines until its first update (0x48BE30's 0x48C36B), the last provisional
point of round 628. Next: war map zoom, and the rest of the keys rebindable (walk about, the editors' fixed keys).

## Now (round 629): the options from the player's notes

(Round 629, the owner: "3 are worthwhile additional options".) Lock the mouse and smooth key scrolling in Display
Settings; the clock speeds on the Keys pages; Original Options under Modern Gameplay. Next (round 630, the owner: "we
will also need to do the hiding of the wires after all of this"): the electric fence's wires hidden for an update
when it's wired with no Power Plant (0x48C650's first pass). Later: war map zoom, and the rest of the keys.

## Now (round 628): another player's notes, the faithful fixes

(Round 628, the owner: "2 needs fixing", "7 fixing this is also worthwhile", "8 that definitely needs fixing then".)
The Power Plant powers the electric fences; units reach their route's end on the next visit; retreat moves the
counters as the original does, with the arrows' tooltip; the resource bars can be clicked; the battle map uses
Scroll Speed. Next (round 629): a mouse lock option, smooth key scrolling, rebindable keys (the speed keys first),
and an "Original Options" page under Modern Gameplay for the useful registry settings. Later: war map zoom.

## Now (round 627): the seasonal touches always on

(Round 627, the owner: "My thinking is just strip that ini option altogether, heck its one day a year, it doesnt need to be an ini option. So make sure the ini gets updated on a reinstall etc as well.") The [Modern] "Seasonal touches" setting is gone; its line leaves the ini at the next start,
an install or reinstall and Restore Defaults. Next: another player's bug reports and suggestions.

## Now (round 626): losing a capital loses the war on every earth

(Round 626, the owner: "Losing the capital is losing the game I believe, so we also need to check and match that behaviour in such a way that it matches the original game behaviour.") Checked: taking either side's home in battle ends the war, as in the original; with
the homes moved or on a made earth, the ending is now the right one (it had shown DEFEAT for a win). The voice
after a battle now says Attack failed or Invaders repelled when the sector didn't change hands (a player's report).

## Now (round 625): a Command Post on the capitals' maps

(Round 625, a player's report: "One thing of note is that the battlemap which in the OG game contains the capital sector (London/Grampian Mountains) somehow prevents me from building anything like a Command Post when unoccupied.") The capital's own building is now asked for only in the side's own home, so a
sector fighting on London's or the Grampians' map elsewhere builds an ordinary command post. Nothing else on the list
changed (round 624's "Now" still holds).

## Now (round 624): the network password; the task list and the documentation checked

(Round 624, the owner: "go ahead with N5 and then make sure the task list is kept up to date and check over all of the documentation accordingly as well, including the main readme section 15".) Network matches have an optional password (TASKLIST N5), sent only as a hash
of the host's challenge and never saved. TASKLIST, REMAINING, README section 15 and README-MULTIPLAYER.txt were
checked against the code: what was done is ticked, three duplicated ids renamed (A6o, A6p, A6q), Phase O's notes
corrected. Open, in TASKLIST: the map structure plan (docs/MAPGEN.md, A6q), level crossings and bridges for made
railways (A6o), TEXT.ojd's trimming (A6i), track building and trains (K2), and the owner's Windows checks.

## Now (round 623): every one of the old launcher's options for the original game

(Round 623, the owner's choice.) WoWLauncher's page of the original game's options has all of the old launcher's
settings but the network version and the keyboard shortcuts, with its Advanced page. Phase O is done but for the
in-play check on Windows (TESTING.md).

## Now (round 622): the original game's larger minimaps

(Round 622, the owner's choices.) WoWLauncher's new page of the original game's options begins with Larger
minimaps, swapped into MAPS.WoW as the original starts. The rest of the old launcher's options come next (round 623,
TASKLIST.md "Phase O").

## Now (round 621): sector 22's hole for the original game too; the original executable planned

(Round 621, the owner's notes.) Sector 22's hole is filled in MAPS.WoW by the installer and WoWLauncher, so the
original game has it too. What the original executable needs from the new launcher (its options, the larger
minimaps) is planned in TASKLIST.md "Phase O", waiting on the owner's choices.

## Now (round 620): the fork's last mark; the maps repaired on update

(Round 620, the owner's notes.) The fork's dark outline given its gravel too; WoWLauncher repairs MAPS.WoW when it
first starts after an update, so a release dropped over an older install fixes the original game's map as well.

## Now (round 619): sector 8's railway fork drawn properly

(Round 619, the owner's report.) The faded block at the fork of sector 8's railways is given its gravel in the map
file itself (the installer's MAPS.WoW, or as the map loads). Open as in round 614.

## Now (round 618): build in a sector as soon as the battle is won

(Round 618, the owner's report.) After an attack won on the battle map, the constructors' Build List was the
beaten side's; the sector is now the winner's as the battle is decided. Open as in round 614.

## Now (round 617): the pointer stays put as the menus open and close

(Round 617, the owner's report.) On larger pictures the pointer jumped toward the bottom right as the war map's or
battle map's menu opened or closed; it now stays where the mouse is. Open as in round 614.

## Now (round 616): music past the menus, with the original's options

(Round 616, the owner's report.) Round 615's fix was skipped with WoW Engine's options off (the first start's
"original game only"), which turns "Music holds as the original" on. It now has its own setting, on by default.
Open as in round 614.

## Now (round 615): campaigns named; music past the menus

(Round 615, the owner's notes.) A campaign can't begin without a name (at least one character), as in the original;
closing the war map's or battle map's menu no longer stops the music playing. Open as in round 614.

## Now (round 614): level railways, menus over the map, Keys in game

(Round 614, the owner's look at round 613.) Made battle maps' railways are levelled as the originals' are (measured
first: a bed cell's corners 0.1 to 4 apart; the made ones were 2 to 9), as an option on by default; every menu opened
from the battle map or war map is drawn over it; Keys is on both maps' menus; the paged-menus row has its wide
backing; a made earth's war map picture is at least 1921 x 1081. Open: the map structure plan's next steps
(docs/MAPGEN.md, TASKLIST A6q, first listed as A6i), level crossings and bridges (A6o, first listed as A6g), the password (N5, done round 624).

## Now (round 613): London's buildings on land; the war map painting on a menu

(Round 613, the owner's look at a Multiverse game.) A made earth's sectors now take the build sites of the map they
borrow, so London's base stands on London's land, not in the Thames; the war map's painting (blocks, layers or the
relief in one piece) has its menu rows, Relief the default; made battle maps (lands=4) are the menus' default. Open:
the map structure's deep dive and plan (docs/MAPGEN.md, TASKLIST A6q, first listed as A6i), level crossings and bridges for made
railways (A6o, first listed as A6g).

## Now (round 612): railway crossings and stations fixed

(Round 612, the owner's look at round 611.) Made railways now cross as the original's diamond (the Cotswolds' one
the reference) and run through their junction in pairs; stations by rule stand beside the rails facing them. Noted:
automated translation as one of the last jobs, Greek, then Russian, then every language (TASKLIST C0k).

## Now (round 611): railways between sectors

(Round 611, the owner: "excellent work, repo updated, work through 1/2/3 next and then I will look everything
over".) Item 3, the railway plan's steps 4 and 5 (TASKLIST A6f): rails= in a made earth's seed, each railway
leaving its battle map facing the sector it runs to, and [Modern] "Stations on every railway". The order of 1/2/3
is done; the owner looks everything over next. After that: 7.8's second part (full 3D buildings), the players'
reports, Phase 6; A6i (trimming TEXT.ojd) once every message is checked.

## Now (round 610): the Matter Transfer Station

(Round 610, the owner: "excellent work, repo updated, work through 1/2/3 next and then I will look everything over".) Items 1 and 2 of the order in one round: the Matter Transfer Station buildable after
its research (on by default), its two bonuses as options (Matter transfer and Organisation, off), and the
research screen's rule for a placeholder "completed" line (Research done lines, on). Next, item 3: the railway
plan's steps 4 and 5 (TASKLIST A6f).

## Now (round 609): balance for network matches

(Round 609, the owner: "yes fold it in, go ahead with your suggested order".) A player's report, "the balancing is quite off and martians can steamroll through the humans", measured
in the arena (the Martians stood in 14 of 20 settled battles of equal forces) and given a host's setting: Balance,
even by default, as the original or an edge of 10-30% for one faction. Next in the order: round 610, the Matter
Transfer Station (type 122) buildable after its research, with the research screen's fallback for a missing
"completed" line; round 611, its two bonuses as options; then the railway plan's steps 4 and 5.

## Now (round 608): the stations' two bonuses

(Round 608, the owner: "excellent work, repo updated, go ahead with step 3, both bonuses as options.") Step 3 of the railway plan done: [Modern] "Station production" and "Reinforcements by
rail", both off by default (TASKLIST A6e). Next, steps 4 and 5: railways made with a generated map's seed and
running on from sector to sector (A6f), then stations by rule on every map. Then 7.8's second part (full 3D
buildings) with the players' bug reports, then Phase 6.

## Now (round 607): railways as data, stations snapped to them

(Round 607, the owner: "that also means stations can't be built away from a railway track, so it should show red everywhere except a point it can snap to / users should also be able to rotate it to place it on either side of the tracks / ... both bonuses as options, go ahead with steps 1 and 2".) Steps 1 and 2 of the railway plan done: every
map's railways are read from its ground (ATM type 11) as lines, and a station snaps beside the pair of tracks at
their heading, to the degree, red anywhere else, X or the wheel for the other side. Next, the railway plan's steps
3-5: the two station bonuses as options (more production per station, a pair more; faster reinforcements over the
railway), railways made with a generated map's seed and running on from sector to sector, and stations by rule on
every map. Then 7.8's second part (full 3D buildings) with the players' bug reports, then Phase 6.

## Now (round 606): 7.8's first part, the railway station

(Round 606, the owner: "go ahead, as it is the 1900s I would expect a fairly small rail platform with a roof, platform and building. try to match the original style as best as possible.") 7.8's first part done: the railway station, a default-on option (TASKLIST A6c). Next, 7.8's
second part (full 3D buildings) with the players' bug reports, then Phase 6.

## Now (round 605): v0.3.4 is out, work towards v0.3.5

(Round 605, the owner: "v0.3.4 is out, raise the version to 0.3.5" ... "so we need to make sure users can shift click multiple turrets / as well as check the mined wire walls and the cheat time values display".) 8.3 done: v0.3.4 is published and the version is 0.3.5. The first players' reports are
fixed (TASKLIST R14). Next, as round 603 planned: 7.6 and 7.8 with the players' bug reports, then Phase 6.

## Round 604: what was left of v0.3.4

(Round 604, the owner: "excellent work, it is running on github now, it has passed, just the mac one has to finish next and then I can push the next release. / Please prepare the release markdown and instructions along with patch notes.".) 8.3 under way: the notes (docs/RELEASE-NOTES.md) and the steps
(docs/RELEASE-STEPS.md) are ready; the owner runs the release, then the version goes to 0.3.5.

(Round 603, the owner: "real disc install/ripping works fine, tested many times now. Even 3 times since the FLAC implementation. / I am actually thinking about putting out the next release sooner rather than later / Then we can get some actual bug reports from users to work with as well".) The disc install and the rip straight to FLAC are tried on real discs; the GitHub
Windows build is green again (round 603), so the release artifacts come from the workflow. The release (Phase 8) may
come before 7.6 and 7.8, which would then follow it with the players' bug reports.

(Round 573, the owner: "give me an overview of what remains ... that way we can make sure everything stays up to date
documentation wise everywhere".) The working plan is docs/V034-PLAN.md; this is its open work in order, kept with each
round. Phases 1-5 are done, with the extra step after Phase 5 (4.6, riding a unit, its cameras in RideCameras.ini, round 587) (5.12, the Windows and macOS builds, done in round 578; 5.14's rest in round 579; 5.10's rest in round 580; 5.13 in rounds 581-583; 5.11 in rounds 584-586).

(Round 587, the owner: "I think we should swap phase 6 and 7 so that we do the clean up and refining next, that way I can push for a new release. But we should also move phase 8 back one, so the new order would be 786".) The order is Phase 7, Phase 8 (the release), then Phase 6.

**Phase 7, clean up and refine** (7.1 done, round 588: no [~] items left, each one's rest an item of its own; 7.7 done, round 589: the Modern game preset; 7.3 done, round 590: logs and tidying; 7.2 done, round 591: crowded battles faster (the rest TASKLIST P2b); 7.4's menus done, round 592: every menu fits 640x480 in each language; 7.5 done, round 593: the docs read through; 7.9 done, round 597: the install made smaller; 7.6 waits for the owner): the manuals (7.4's rest, R8, the owner's, round 597: "Leave them to me");
after Phase 7: the health boxes in rows (TASKLIST H1, done round 594, the war map's counters round 596) and the reported editor bug (TASKLIST B1, its cause fixed round 594; the queue of editor battles for custom campaigns done round 595); the cut units and abilities as options (7.6); full 3D buildings, the
railway station first (7.8, two parts: the railway station, then the rest; round 597).

**Phase 8, testing and the release**: TESTING.md brought up to date and the agents' review of every mode (8.1); the
owner's testing pass (8.2); the release, v0.3.4 (8.3).

**Phase 6, the community** (after the release): custom campaigns from the Discord forum (6.1, which may move to a later
phase: round 574); mods and factions packaged and shared (6.2);
Discord rich presence per mode (6.3).

**Later**: a mobile build; a voice model only with the voice actors' or rights holders' leave; the far-future list
(V034-PLAN "Far future", TASKLIST K). Also open from before: the computer player made stronger, three or four human
players in a network game, London's lorries' start (README "Still To Do").

The sections below are the overview as it stood at round 369, kept for its detail.

Everything still open for WoWEngine, gathered in one place from docs/FINAL.md ("Now, in order"), PLAN.md, TASKS.md,
MODES.md and ARENA.md, in the order it would be done. Each line says what it is, where its detail is, and whether it
needs the owner. FINAL.md stays the working list; this is the overview. (Round 381) **docs/TASKLIST.md** is the list to work from
now: everything open, the owner's Multiverse and editor notes with it, in phases.

## Where things stand

The engine plays the original game 1:1 (campaigns, both sides, battles, the war map, saves in the original's form)
with the modern extras behind settings, and adds: civil wars, custom campaigns, skirmishes from seeds with records
and replays, network matches, the editor and save editor, walk about, colours, one base difficulty, WoWEngine's own
computer player at ten depths, and a test harness (unit tests, the configuration tests' 99 checks, records,
sweeps, the arena, limits, the assets' round trip). The final list's items 1, 2, 3 and 11 are done; the rest below.

## A. Work that needs no input (in order)

1. **WoWEngine's own computer player, made stronger** (FINAL A4 and A12, ARENA.md, PLAN I31). Measured so far: about
   even with the original's at every depth (the long run, round 348), and three variants of its planner no better
   (round 350), and focus fire (the first step in the fighting itself) worse (round 352). Next: the groups' other
   fighting choices (where they stand, when they pull back, which unit they fire at), a
   change at a time, measured in the arena; then small trained models for Easy, Medium and Hard, kept light for the
   release. The largest piece left; open-ended by nature.
2. **Agents playing every mode** (FINAL A5): agents playing turns in each mode, their records and the arena's kept and
   replayed on each build, so a change to play is seen at once.
3. **Network skirmishes, and the rest of the network game** (FINAL A6, PLAN I6): skirmishes between two players;
   civil war pairings; boats; war map records; the save bridge in the launchers. With network skirmishes, the last
   configuration check: the Martian side's retreat arrows in a match.
4. **The editing suite** (FINAL A7, PLAN I25; the keyboard shortcuts screen done in round 352, Game Options, Keys; the
   save editor's first editing in round 353: every side shown, Edit sector's holder, removing and adding units; round
   354: constructions and resources added, the date, research; round 355: the battle map's Delete and Insert; round
   356: campaigns made from the menus, Make a campaign and Save as a campaign). Next: a civil war's save made a
   campaign (layout lines that keep it as it stands); walk about's next steps (PLAN I17); the colour picker's next
   (the war map's colours, a texture pack's, presets: I10, I42, I47).
5. **The review's cleanups left** (FINAL A10, docs/review/REVIEW-341.md): five of nine (round 352 did the colour keys,
   the file reader, the AI's small searches, the cheat and end names); left: the record header from the manifest,
   walk about's movement, the save checks, the tools' shared setup, the headless loops.
6. **Sound across the modes** (FINAL M3): looked at in round 352: the settings are there and the briefing's sound
   fades; what's left is listening (ambient and speech in skirmishes and replays), with the owner's M4.
7. **Crowded battles faster still** (ARENA.md "Limits"): 6 units to an object plays at the game's speed since update
   344; past it the battle slows with the square of the count. The buckets kept as lists as units move would take
   that away, but exact lists need every write of a unit's place hooked (set aside in round 352 for that reason).
8. **Round 2 of the reading wave, the readmes in five languages, then the big handoff** (FINAL A8).
9. **Multiverse: procedural war maps and battle maps** (docs/MULTIVERSE.md, the owner's round 368; round 369 put the
   war map in: earths of 2-30 sectors, played on the original's battle maps; next the battle maps): its own mode, an
   earth of 2 to many sectors made from one seed line, each sector's battle map generated; the seed dumped to text
   and reused by mods; a GameSave folder beside SaveGame for saves only the engine loads, each with a readme. After
   the main work above and the many-sides steps; then the showcase mod with new factions.
10. **Filming, then the trailers** (FINAL A9, MODES.md, TRAILER.md, PLAN I48): last, when the AI and the tests are
   ready; records filmed at any resolution and view, the colour blend shot.

## B. Needing the owner

- **London's lorries** (PLAN A5, kept in view): a new Human campaign's lorries start south of Big Ben in the engine,
  north-east in the original. Narrowed to one check (update 341: Westminster Bridge's last segment missing the
  fourth lorry by 3 units). A frame of the original on the discs' start files, or that check read in the original's
  code, settles it.
- **Frames of the original** for what reading can't settle: the provisional renderers (PLAN A6: the WOF triangle
  filler, the blitter modes, the shade groups' other slots), and combat by eye (PLAN A7: quiet kills, damage
  rounding, retaliation, the pod's landing).
- **Play-tests** (TESTING.md): colours in custom campaigns, music (FINAL M4: a skirmish with briefings on and off,
  through the Escape menu), the editor and the save editor's new save, network play, the menus' new backings,
  Difficulty and Computer player.
- **Windows checks**: the builds, the crash and stall logs, main.cpp on Windows (G1).
- **The original game's acceptance of files**: a save with more than five units to an object; an engine-written save
  loaded in the original.
- **Decisions**: the AI's next step and its release form, accessibility, menus by the player (I22), a release number.
- **New assets**: the Matter Transfer Station and the Railway Platform (PLAN E1, E2) need models made.

## C. Ideas kept for later (PLAN I-items, not planned work)

Many sides: up to 30 players with their colours, bots, handicaps and alliances (I36, I45); time control for a host
and higher frame rates (I49); presets and defaults as a series, named presets on a slider (I46, I51); menus as
categories everywhere (I50); colours as every player's own preference (I47); limits, save versions and save scanning
as settings (I29, I30, I38); saves chained as deltas (I34); pictures and briefings scaled without limit (I20, I35);
languages as layers (I40); the manuals in the game (I12); campaigns' versions (I41); formations and build presets
(I32); a group's specials shared (I44); leaderboards across seeds (I18); bugs sieved as a layer of the game (I15);
padding trimmed (I16); every dimension catalogued (I24); developer options as personal options (I26); a side-by-side
testing platform (I39); new factions (I43); releases and the launchers' updater (I27, I33); separate war map counters
for a civil war's other side (H5).

## Done since the final list began (round 323 on)

Wave 1's reading and fixes; the replay tools; walk about; the save bridge; music in every mode; the AI on either side
and the arena; the warning past six units; the colour picker, each game's colours, a degree a step; custom campaigns'
colours; cheats in records; the modes against the options; the retreat arrows in seven combinations; the main README;
WoWEngine's own AI and its training; the configuration tests (95 checks, a match of two engines among them); the
lock-down list (limits timed, modes from modes, every refusal saying why); crowded battles twice as fast; one base
difficulty; the computer player and difficulty in the menus with the default settings; the menus' backings and
descriptions; the save editor's new save; the assets' round trip; the save editor's war map and battle map editing; campaigns made from the menus; the skirmishes' stronger invaders and More choices; the Keys screen; four of the review's cleanups.
