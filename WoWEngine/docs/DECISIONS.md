# Decisions and stances (begun round 447)

The owner (round 447): "make sure anything and everything newly noted is saved in docs in the repos for me like
stuff like in these conversations we have here". What's settled in conversation, as well as in the code, is kept
here: each decision, who made it and why, newest first. Ideas still to build go in TASKLIST.md; this file holds the
answers. Each round adds what its conversation settled.

## Round 656

- **The owner: "Carry London river on"**, and while it was made: "just make sure things are still fairly random, there is just a nice place for the home bases to go". Settled:
  - the Humans' home's river is the earth's own: the main stream through the home sector (the pixel of it most land
    drains through), down to the sea and up its largest branch for twice the sector's breadth, marked on the earth's
    river layer as the capital's river (flow 4); so its course is the earth's drainage, each earth's its own, and the
    war map draws it where the battle maps carve it;
  - every battle map its frame crosses (the home's and its neighbours') cuts it nine vertices wide after the land is
    joined, so the roads bridge it; it meets the next map at their border as the earth's other rivers do;
  - on the home's map it bends round the base (its course pushed out to the base's reach and a bank of it), so the
    base has its place on one bank; a home with no earth under it (or no river) has round 654's own river;
  - a new generator, `mapgen=12`, the new lines' default; `mapgen=1`-`11` make the same maps byte for byte (with no
    earth under them 12's maps are 11's, pinned so);
  - the Grampians' ring and the rest kept as they were: nothing more fixed than the homes' places.

## Round 655

- **The owner: "Switch the default"** (asked, with round 654's maps, whether to try `mapgen=11` in the game first or switch the
  default now). Settled:
  - the menus' battle maps are procedural (`lands=5`), matching the war map (`landmatch=1`, already its default),
    for the Skirmish menu's battles and Multiverse earths alike; the remixed maps (`lands=1`-`4`) and the original's
    (`lands=0`) stay a choice on the menus;
  - a line without `lands=` still means the original's maps, and a line with `lands=4` still plays remixed maps, so
    every seed, record, save and replay plays as it did;
  - the menu's own kept line (the last choices) from before the switch has `lands=4` and no `mapgen=`; it takes the
    new default once. The menu's line now always carries `mapgen=`, so remixed maps chosen again stay chosen;
  - the menus' label is "procedural", no longer "procedural (experimental)";
  - not done first: `mapgen=11` tried in the game, and the survey, match and arena measured again with it (no game
    files this round); the owner chose to switch now.

## Round 654

- **The owner: "Hills and cliffs first"** (asked, with round 653's maps, whether to switch the default now or go after the originals'
  big hills and cliffs first). Settled:
  - a new generator, `mapgen=11`, the new lines' default; `mapgen=1`-`10` make the same maps byte for byte (their
    hashes unchanged, version 11's pinned);
  - two to four big hills a map (14-26 vertices across their foot on a map of 200, smaller on a small map; 70-120
    high), on the highest of 60 places tried and clear of the ways in and the bases; each has a ragged outline and a
    steep arc on one side, a scarp held through the slope limit, so the map has slopes of 6 and 7 again (no made map
    had a cell over 4; the originals have 1.1%); the rest of every hill stays climbable;
  - sea cliffs: land within two vertices of the open sea, where a noise says so (about half the coast), rises
    30-120 straight from the water, held the same way; not by the ways in or the boats' ways;
  - every road and building site is cleared of the held ground before the slope limit runs again, so nothing is
    built on a cliff and every way in is still reachable;
  - the default stays `lands=4`: the switch is the owner's.
- **The owner: "I wanted to check we are making sure the HQs for each faction in the multiverses are rendered uniquely and such that they properly depict both the main bases of London and the Martians, the same way the original has a special stepped circle in the grampian mountains and the humans a big river"**; "I was thinking the circular pattern of the grampian mountains could be universal, but it
  doesn't matter." Settled:
  - the HQ itself was already the capital's own (London's 278, the Grampians' 830) on every home since round 625; on a
    made earth the home now also takes the capital's own base plan (London's or the Grampians', the AI.ojd plan with
    its HQ and the buildings round it), moved so its HQ is where the borrowed map's HQ stood and kept inside that
    map's sites, each piece set on the ground;
  - on a procedural map (`mapgen=11`) the Martians' home stands on a level plateau ringed by three steps 28 high
    (the Grampians' stepped circle), and the Humans' home has a broad river winding past it on its widest side,
    bridged where the roads cross (London's Thames); the circle stays the Martians' only, as the owner said it
    doesn't matter;
  - left: a river on the Human home's map doesn't run on to its neighbours' maps.
- **The owner: "the original has a bug where if you manage to press a button or have a battle happen before the game over movie appears, you can continue the game after losing london ... this could be an option as well to add to all the games toggles, if losing the main base loses the game, add this. But I was wondering if that bug is still a thing in ours and if so we should prevent it."** Settled:
  - it was still possible here: the ending waited behind any message box already up, and a battle could still be
    fought from the war map meanwhile, whose report took its place; now the ending comes first, the queue of
    messages cleared, and no battle or visit can start once the war is over (from the war map, a box's button or
    the orders);
  - an option, `[Modern] "Losing the capital ends the game"` (Modern Gameplay, on by default, as the original): off,
    the war goes on after a home falls until a side holds no sector and has no units left; in network games it is a
    match rule, the host's.

## Round 653

- **The owner: "Improve maps more"** (asked, with round 652's gallery, whether to switch the default now or improve
  the maps further). Settled:
  - a new generator, `mapgen=10`, the new lines' default; `mapgen=1`-`9` make the same maps byte for byte (their
    hashes unchanged, version 10's pinned);
  - measured first, against the 30 originals: their rock lies in outcrops (a median of 11 cells), their fields in a
    few large farmlands (a median of about 1,000 cells, 0.05 pieces to 1,000 land cells), brown and meadow in few
    pieces; mapgen 9's rock came in specks (a median of 4 cells, a quarter of it in pieces under 20), its fields in
    pieces of about 90 (ten times as many), brown with 15% in specks. And their land: a third of it level (slope 0),
    a twentieth steep (5-7); mapgen 9's a ninth level, nothing over 4;
  - the classes tidied after they're laid: a piece of rock or the impassable under 8 cells, brown or meadow under
    16, farmland (fields and ploughland together) under 150, becomes the land round it (the commonest of its
    neighbours); a hole of grass, brown or meadow inside farmland under 150 becomes fields; the ways in and the towns'
    ground left as they are. Fields' pieces now a median of about 200 cells, rock's 10, brown's 32;
  - the land smoother: the hills in three octaves of noise (not five), a third of the fine detail, the heights through
    a gentle curve (t^1.4) so the low ground lies flatter; level ground 16% from 11%. Tried and dropped: soft terraces
    (they drew contour lines over every hillside) and a steeper slope limit (the limit is what keeps every cell
    climbable for vehicles, so it stays); a curve of t^1.7 left a few maps flatter than any original (slope 0.4);
  - the map's own rivers bend more (the meander's noise finer and stronger: the smoother land gave them fewer bends
    to follow, and one ran ruler-straight); the earth's rivers wander up to four and a half vertices, not one and a
    half, but not at the map's edges, where a neighbour's map carries them on;
  - what is still unlike the originals: their few big hills with steep, shaded sides and cliffs by the sea; the
    made maps' relief is the war map's, gentler and spread out. The default stays `lands=4`: the switch is the
    owner's.

## Round 652

- **The owner: "Improve maps first"** (asked whether to switch the default to procedural maps now or first improve
  the fields, crags and sea causeways the round 651 gallery showed). Settled:
  - the improvements are a new generator, `mapgen=9`, the new lines' default; lines with `mapgen=1`-`8` make the same
    maps byte for byte as before (the pinned hashes unchanged, version 9's added);
  - what was wrong, measured: the battle map's cover changed kind every cell or two (a war map pixel is about half a
    cell), so the ground came out mottled; the originals' land changes class between neighbouring cells 2-10 times
    in 100, mapgen 8's 15-20; each original field is mostly one texel where the made fields painted the whole mix;
    the rock was painted flat where the originals' stands on steep ridges (the shares were already alike, 3.1% and
    3.6%); the necks to sea-side ways in were the shortest way, ruler-straight and 9 vertices wide throughout, ending
    in a perfect circle;
  - the fields: each field (blocks 14-22 x 10-16 cells, from 9-14 x 7-11) gets its own colour, three pixels in four
    one texel of its look, the rest the look's mix; fields of one colour share their patches, so the CLS's patch
    count goes down (LAND01 7.9 MB from 11.8 MB), and the looks are picked among the originals that have a fields
    look (on the others the fields fell back to the grasses' colours);
  - the patches: the earth's cover taken as the commonest kind within two cells; the grasses, meadow and brown in
    patches 2.5 times as broad, the heath about twice; neighbouring cells now change class 7-13 times in 100;
  - the crags: where the earth's cover is rock, ridges raised up to 80 (blurred over ten vertices so they rise from
    a foot); the slope measure 2.1 from 1.9 (the originals 1.9, within their range);
  - the causeways: the neck is the cheapest way through a noise of costs, so it wanders, 7-13 vertices wide along
    it, and the headland round a way in is ragged (13-24 vertices out) rather than round;
  - the default stays as it was (`lands=4`): the switch is still the owner's, asked again with the new gallery.

## Round 651

- **The owner: "Prepare phase 16"** (making procedural maps the default). Settled:
  - prepared and measured, not switched: the default (`lands=5 landmatch=1` on the Multiverse menus) is the owner's
    call once the gates are seen, so the menus still default to `lands=4`;
  - the gates as the plan lists them, each measured: the survey on five earths (0x4F2A91C3, 0x13572468, 0x9E3779B9,
    0x2468ACE0, 0xC0FFEE11) x 30 sectors: every measure but the sites within the 30 originals' range (1,500 of
    1,500), the sites 92-94% usable where the originals' are 77% (the check asks 100%, so it marks them);
  - the match measure, new (`procmap::MatchFrame`, in `--mapgen-check`): each map shrunk to its war map frame's
    pixels, land against land; five earths: 88.5-92.2% of pixels agree (69-99% a map), the coastlines 27-59 px apart
    on the average, relief correlated 0.69-0.81, 87% of the rivers leaving a frame met by water on the map's edge and
    all but three of 1,711 roads by road;
  - the map's water is "opened" by three cells before its coast is traced (a frame pixel is smaller than a cell, so
    every river and pond on the map had counted as a coast); a map whose frame has no coast but the map has (or the
    other way) is counted apart, not given a made-up distance;
  - the arena: 36 battles, both sides the computer, 6,000 ticks, the same seeds on procedural (`lands=5`) and
    original maps: 14 decided against 17, the same result on 29 seeds and the same side ahead on 34. Undecided
    battles that end with a few units stranded at an edge happen on the originals too (8ZWT: one at the top edge on
    both), so it's the battle AI's, not the maps'; the arena's table had missed battles that ended with a side at
    three units or fewer (fixed);
  - determinism on three platforms: the pinned hash test (`procmap: every generator's maps the same bits
    everywhere`) runs on Windows, macOS and Linux when the owner pushes; here it passes on Linux (gcc and clang);
  - the gallery: a dozen sectors painted as the game draws them, each original beside the procedural map of an
    earth's same sector, for the owner's eye; what it shows: the procedural maps have no big field patchwork nor tall
    crags as the originals do, and a way in from the sea gets a straight causeway with a round end (the neck that
    keeps it reachable), the most artificial thing on them;
  - left for the owner with the switch: whether the original-shaped earth (`shape=1`) defaults to Remixed instead
    (the plan's open question).

## Round 650

- **The owner: "Start phase 14"** (speed, threads and caching). Settled:
  - measured first (release build, 30 sectors of an earth): 0.45-2.3 s a map, 93% of it painting the ground's
    patches (`WriteCls`), the rest under 0.15 s;
  - so the painting is what's threaded: each row's patches made on its own thread, then kept once in the same order,
    so the file is byte for byte the same on any number of cores (checked on all 30 sectors and on the pack for
    WoW.exe, and pinned by the existing hash test); the largest map 0.72 s on four cores, 1.3 s on two (measured), 2.4 s on one: over the plan's two seconds only on a one-core machine;
  - no setting: it uses the machine's cores (at most 16); the tests can ask for one or four;
  - the map is still made behind the Briefing as before (the screen drawn first, then the map); the earth's layers
    (rivers, towns, cover, railways) were already made once per earth and kept, and a sector's map once a session;
  - no disk cache: the plan made it "off if the made time is short enough", and it is;
  - the log says how long each map took, stage by stage.

## Round 649

- **The owner: "Finish phase 13"** (phase 13, editors and packaging). Settled:
  - the pack for WoW.exe (the earth editor's Pack for the original game, `wowdump --package`) makes procedural maps
    when the line says `lands=5`, as the game would: the line's generator (`mapgen=`) and sub-seeds (`sectorseed=`);
    other lines pack the remixed maps as before, so nothing changes unless the line asks;
  - each map keeps the original sector's size (WoW.exe's map grid and its entry points are the original's), its ways
    in from the original's entry points, and the computer player's base sites from the game's own AI.ojd;
  - its scenery is the made map's own (every sector gets a `dat\N.nsb`), as the original's would stand in the new
    water and fields;
  - the limits are checked as for the remixed pack (`BeyondTheOriginal`): a full pack made none, 146 MB of MAPS.WoW
    against the original's 116 MB and the remixed 137 MB (no size limit found);
  - dump as a mod needed nothing: the seed line it writes already carries `lands=5`, `mapgen=` and `sectorseed=`.

## Round 648

- **The owner: "Start phase 13"** (phase 13, editors and packaging). Settled:
  - "Make this sector again" is a sub-seed per sector (`sectorseed=N:S`, S 1-999) mixed into that sector's own seed,
    so the earth and the other sectors are untouched and the line still says everything (saves, replays, network);
  - it's on the Skirmish menus' earth, where a double click already opens a sector's battle map: Alt and the wheel
    over the sector, as Shift and Ctrl already step other choices there; the sector shows "#S". No new setting or row;
  - only for procedural battle maps (`lands=5`): the remixed maps (1-4) have their own sector seeds and the plan's
    item was for these;
  - the battle map editor needed nothing: its ground and scenery edits are kept per save whatever made the map.

## Round 647

- **The owner: "not bad at all, I found a building on the railway so that is something to watch for but yes continue!"** (phase 2's railways). Settled:
  - the building was an original or remixed map's own, left standing where the earth's railway (round 611's) was
    laid over it; the procedural maps already kept their own off the track. Every battle map now clears buildings
    within three cells of the bed and trees within a cell and a half as it loads, whatever made it; the map's own
    buildings are scenery, so it changes no save or record;
  - the earth lays the railways itself (`mapgen=8`): the same pairs `rails=` picked (`railways::Linked`), each from
    one sector's chief place (its town, else its biggest) to the other's, A* over the earth's pixels: a pixel already
    railway cheap, then the height's change (ten times), roads cheaper, a river dear (a bridge), never the sea;
    smoothed so it bends rather than steps;
  - the battle map takes the line through its frame as it is (world units, clipped 8 units in from the edges, a point
    every 30 or less) in place of its own plan, so neighbours meet at the border; its own rules (bridges, embankments,
    nothing on the track) as round 642's;
  - the war map draws them on the same earths as the towns and cover, now whatever the Rivers setting (that had hidden
    the towns and cover with rivers off); no new setting.

## Round 646

- **The owner: "Continue phase 2"** (phase 2's land cover). Settled:
  - six kinds (grass, fields, heath, rock, woods, meadow) set by rank over the land rather than by thresholds, so
    every earth has about the same shares whatever its heights: rock 5%, fields 16%, heath 10%, woods 12%; meadow
    by water on low ground; grass the rest. Fields go round the towns and roads (round 645's), rock on the highest and
    steepest, heath on the high ground left;
  - the battle map keeps its own rules for what the earth can't say at its scale (the steepest cells crags anywhere,
    a building's ground grass, the shore's sand and banks) and takes the kind from the earth for the rest; the first
    try left almost half of a fields area as grass (blocks of about ten cells, one in four left out by chance), so one
    in ten now;
  - the fields' share was 20% at first, which put the made maps' fields at 12.6% against the originals' 9.4%: 16%;
  - the war map shows it only on Layered war map 2 earths with such battle maps, as their rivers and towns; no new
    setting.

## Round 645

- **The owner: "excellent work, repo updated, continue"** (phase 2's towns and roads). Settled:
  - about three places a sector, spaced by the sector's mean size (so a battle map has a few whatever the earth's scale), the best a town where the sector has at least half the mean land, the rest villages (seven in ten) and farms; a place a fifth of its spacing inside its sector and off the shore;
  - roads: each sector's shortest tree, then one road for each two sectors sharing a border, between their nearest places; A* over the war map's pixels, a road laid before costing little so later ones share it, a river crossing dear and the shore dearer (the first try ran half the roads round the coasts);
  - a battle map's settlements are the earth's places on it, each laid within ten cells of its place by the same flat-ground rule as before; a map makes none of its own (its count follows the earth);
  - the war map draws them only on Layered war map 2 earths with such battle maps; no new setting.

## Round 644

- **The owner: "yes move on to the procedural work next finish it up"** (phase 2, the earth's layers, begun with its rivers). Settled:
  - one river layer for both views: the war map's own drainage (round 525's, the hollows filled), each river pixel's way down kept, so a battle map draws a river as a line of reaches rather than a staircase of pixels;
  - the battle maps' rivers don't hang on a setting (a seed line must make the same map everywhere): they need a sixth of a sector's land on the average to drain through them, found by trying a 12-sector earth (a fixed 3000 gave ten or more a map, half a sector's land left most maps without), so a map has a river or two whatever the earth's size;
  - with the earth under it, a map has the earth's rivers and none of its own (a river on a battle map but not on the war map would contradict it); without Match the war map, its own as before;
  - its banks fall to the water over seven vertices (a river cut straight down made the slopes steeper than any original's);
  - the war map draws the same rivers on such an earth when `[Modern] "Rivers on made earths"` is 0 (no new setting); a number there still draws its own.

## Round 643

- **The owner: "yes move on to the procedural work next finish it up, it must just be a one off or user error"** (the second half about a player's missing SDL3.dll: the release zip has it beside the programs; nothing changed for it). Settled:
  - `--mapgen-check` judges a made map by the 30 originals' range for each measure, widened by a tenth; the averages printed beside it are what tuning aims at;
  - a build site counts as usable by the game's own test (`Landscape::CanBuildAt`); the originals manage 77%, so the made maps are held to doing better, not to 100% (sites at a map's edge or in the war map's sea are moved in play by `FitSite`);
  - the generator becomes `mapgen=4` for the bases' ground and the woods' density; 1-3 keep their maps, each pinned by hash in the tests;
  - the network check takes in the land's hash, but `BattleMap::Checksum` doesn't change, so kept records and replays still agree.

## Round 642

- **The owner: "work through each one bye one until done"** (after round 641 named four: the causeway, railways, walls and fences, docks). Settled:
  - the generator becomes `mapgen=3`; everything new is under it, and `mapgen=2` is checked to make round 641's maps byte for byte;
  - a way in is first given a headland of coast, then a broad neck if still apart; a boats' way in is kept open where a neck would cross it;
  - the procedural map takes the railways from the battle map's own plan (`railways::PlanFromPlaces`), so the two always agree; the battle map still lays the track;
  - walls and fences are left out: the originals place none as scenery, only as the players' defences;
  - docks go on the sea only (water joined to the map's edge, a third of the cells within 10 of the shore wet), within 20 cells of the town, 30 cells or more apart (a lake gave a town and a village two sets of docks side by side), cranes and dockyards at the originals' measured distances (`wowdump --mapgen-buildings`' new water column).

## Round 641

- **The owner: "keep going with the next phases, villages and roads, buildings could all be procedurally done rather than copied from the originals".** Settled while building phase 8:
  - nothing is copied from the originals' towns: only each building type's measures (its model's footprint, how far the originals stand it from a road and from its neighbours, `wowdump --mapgen-buildings`) go into the rules;
  - the settlements are a new generator, `mapgen=2`; `mapgen=1` keeps round 640's rules (the test pins its map), so a line played before makes the same land;
  - buildings stand off the streets by their own footprint and never on the ways in or the bases' sites, so units keep their roads and the AI its build sites; a town's lots are paved as the originals' are;
  - a road over water gets a bridge (the original types, 445 and 446 in towns) when the crossing is 2-14 cells with a bank at each end, else a ford as before.

## Round 640

- **The owner: "lay out a long task list and work through as many phases as you can".** Settled while building the first pass of docs/PROCEDURAL-MAPS.md:
  - a procedural map keeps the borrowed sector's map size and its bases' build sites for now (phase 3's own sizes and phase 11's own sites come later), so the AI's tables stay right;
  - with landmatch, the ways in come from the war map (the edge facing each neighbour, at land for land units and at sea for boats), not the borrowed map's table, so units don't arrive on causeways out into a sea the borrowed map hadn't;
  - each map is painted with one of the 30 originals' measured looks, picked by the seed; the looks are measured from the player's own game when the table is made again (`wowdump --mapgen-survey`), and the table in the code was made from the English CD's maps;
  - the generator is pinned by a test: changing what it makes means raising `mapgen=` (procmap::Version) and keeping the old rules for old lines (phase 15);
  - the menus' default stays `lands=4` until phase 16, as round 639 settled.

## Round 639

- **The owner: "lay out a long and detailed plan to making accurate battlemap procedural generation so that with the multiverse we have another default toggle option that allows the warmap and battlemap to generate to match and look alike, but also have fully procedural battlemaps versus what we have now which is a remix of the original maps, which can be carried forward as that toggle, but procedural would be default."** The plan is docs/PROCEDURAL-MAPS.md. Settled as the plan's settings (built from its phase 0 on):
  - three choices on one Battle maps row for a Multiverse earth: Procedural (`lands=5`), Remixed (today's `lands=1`-`4`, kept as they are), Original (`lands=0`);
  - with Procedural, "Match the war map" (`landmatch=1`, the default): the war map and every battle map are made from one set of earth layers (relief, coast, rivers, land cover, towns, roads, railways), so a sector looks like its patch of the war map and neighbours agree at their borders; Off makes free procedural maps;
  - `mapgen=` records the generator's version, so improving it later doesn't move a saved game's hills;
  - a line without `lands=` still means the original's maps, and the plain campaigns keep the disc maps;
  - Procedural becomes the menus' default when the plan's phase 16 checks pass. Until then it's marked experimental, and Remixed (`lands=4`) stays the default, as round 613 settled.

## Round 638

- **Darth1138: "When I place standard buildings down, they are shown as properly unbuilt, with only the base of the building there. However, with defences, they are shown as completely built, just unable to fire until they are 'built' by the digging mechanism/sappers lorry"; the owner: "Which I believe is the case as I encountered a turret spawning complete and still able to face enemies but unable to shoot."** The engine kept the original's rule that an emplacement not yet built has no
  guns, but only the guns: its turret stayed, drawn whole and aiming. **Settled**: as in the original (0x48F7C0, +0x3C
  0: no children), an unfinished emplacement starts with no turret, guns or parts, only its base model; finished on
  the war map, it comes into the next battle whole. Construction doesn't advance during a battle (the war map's
  clock stands still), so nothing has to be added back mid-battle. Checked by the build, the checks and the log line;
  an unfinished defence wasn't staged on screen headlessly.

## Round 637

- **Darth1138: "Okay, now the opposite problem has happened with this new update. Whenever I take a enemy sector, it reports that the 'enemy' attack has been repelled. It does correctly state when a controlled sector has been lost"** Round 626's fix read `owner[]` as the side that held the sector, but round 618's
  SectorDecided had already given it to the battle's winner: a won attack's holder was the attacker, so the report
  read "held". **Settled**: WarMap keeps the holder from before SectorDecided (decidedSector / decidedFrom) for the
  battle's report; the log names the result. Checked by reasoning and the log; a headless test through the
  atchooo cheat doesn't reach it (the cheat takes the other side's war map objects too, so no battle is reported).
- **Darth1138: "Also, defenses are placed prebuilt instead of their unconstructed bases"** Not reproduced or
  understood yet (the owner: "I don't know quite what they mean by defenses being placed prebuilt"); asked for a
  picture and the log. The battle map starts a construction at its progress (0x48E9D0: health and parts by
  progress); nothing in rounds 605-636 changed that.
- **bowenwxm: "My games don't appear to be saving, just put an hour into my first "proper" playthrough and come back to it and it's not in my saves folder or available in the menu."; the owner: "lets check a few things such as ensuring that it auto-saves when exiting a battlemap, like the original does".** Checked: the engine saves the campaign in its slot on the way back from every
  battle (update 265), on Quit, on Main Menu, and as a campaign starts. Found: closing the window saved nothing,
  and a failed write was only in the log. **Settled**: FrontEnd::SaveOnClose (outside a battle) and the war map's
  SaveFailed message. Asked of the player: where the game is installed, how it was left, and the log.

## Round 636

- **The owner: "can you update release notes md accordingly for the next release, version numbers and all, look around and do one last tidy up as well for any documentation that might still be on the previous version number etc".**
- **Settled**: the release is v0.3.5 (the version CMakeLists.txt has had since round 605), its notes what's new since
  v0.3.4 (updates 605 to 635), grouped for players: every key changeable, players' reports fixed against the original,
  new options, railways and stations, the Matter Transfer Station, network matches, made earths, the original game
  from the launcher, smaller fixes. The steps are RELEASE-STEPS.md's, version numbers moved on by one.
- **Kept as they were**: the history (PATCHNOTES' older entries, DECISIONS, FINAL, HANDOFF's past rounds, the v0.3.3
  trailer's files, V034-PLAN.md) names the versions of its time; test records keep the version they were recorded
  with. SIEVE-PROJECTS.md's version row is left for its own round: that file is changed in Potentia first and copied.

## Round 635

- **The owner: "while I was moving the warmaps minimap around a notification popped about a battle and I got stuck between a notification and moving around on the minimap, the notification should take priority and the moving around on the minimap be released"; "I am no longer holding down the mouse button but it is as if I were still holding the warmap minimap because the notification took place while I was dragging around the minimap".**
- **Why it stuck**: the box is modal and answers the button alone, so the release that ends a mini-map drag
  (`dragging`) went to the box and the drag stayed on; OnMouseMove kept centring the view on the mouse.
- **Settled**: the box takes priority, as the owner asked. Whatever the button held is let go as the box opens
  (WarMap::ReleaseHolds: the mini-map, the speed slider without turning time on, the Research button, a pressed
  counter, the rubber band, the editor's carried counters), and the mouse moves nothing under a box or an information
  page. The battle map's end box lets go of its minimap drag and selection box the same way. No setting: a stuck drag
  is a fault, not a choice.

## Round 634

- **The owner: "did we also look at the auto resolve, apparently 2 ironclads in human vs human lost against a truck which shouldnt happen, how does auto resolve in battles work out strength etc"**
- **How it worked**: Auto Resolve (the engine's own, update 270; the original has no such button) ended the battle
  with its losses so far, then gave the sector to the side with more battle units left (`CrewOf`: an object's BMOL
  count), the holder on a tie. That was a stand-in from before battles could be fought (TASKS.md, "more men wins").
  An ironclad is one battle unit; a lorry object five, so one lorry group beat two ironclads.
- **What it is now**: the original's own strength, 0x441E70 (`ObjectStrength`), which its war map AI uses to weigh
  every attack (docs/WARMAP.md): battle units times the type's AI.ojd weight. Summed over each side's units and
  constructions there (the AI counts defences, class 7, as what it would meet; factories and resource buildings
  weigh 0). The weights are the game's designers' figures, so a mod's AI.ojd changes Auto Resolve with the AI. The
  [Tweak] multiplier scales both sides alike, so it doesn't change who wins. Equal strength: the head count, then the
  holder. `WarMap::ResolveWinner`.
- **Not a simulation**: it doesn't play the battle out. The weights put two first-mark ironclads (374) a little under a
  full group of five top-mark lorries (385); against a first-mark lorry group (155) or a construction vehicle (25-35)
  they win clearly. If the closest pairings should be measured, the arena can play them (TASKLIST).
- No settings rows: the rule changed in place (Auto Resolve is an engine option already, [Modern]-free).
- **The owner: "when I press M and it brings up the larger minimap, the red and yellow dots that represent the units and buildings are in the top left of the screen but before they were in the centre of the map".** The dots (0x8077, 0x4A1D80) keep x and y in a byte, as the original does; round 463's large
  map worked them out at its drawn size, so past 255 pixels they wrapped round into the top left. They're worked out
  in the picture's own pixels again (the original's) and scaled as drawn; the small minimap is unchanged.
- **The owner: "the minimaps also look terrible because they are low res but that is a separate issue, we could look at rerendering the minimaps via the terrain or an overhead render or something in the future as a modern option".** Noted for later as a Modern option (TASKLIST M28): the minimap drawn again from the battle map's
  own ground (its terrain, as the 3D view has it) or an overhead render, at the size it's shown, instead of the
  game's small hmin / mmin pictures scaled up.

## Round 633

- **The owner: "everything should always be rebindable because of accessibility generally"** (after round 632, which listed Escape, Ctrl and a digit, the drawing's Ctrl+Z / Ctrl+Y and the
  earth editor's own screen as still fixed).
- **One layer under everything, rather than an action for every key of every screen.** There are hundreds of keys
  across the editors, menus and text fields; a row per action for each would be thousands of rows and miss the next
  key added. "Every key" moves the key itself as it arrives (main.cpp, before the Alt+Enter, Pause and Escape checks
  and before recording), so whatever reads it, now or later, gets the moved key. The per-screen pages stay for moving
  one screen's action without moving the key everywhere; they apply after it.
- **The same rule as every other Keys page**: a key set on a row acts as the row's key; the row's own key does
  nothing unless set on another row (so a swap is two rows). An empty row is the key itself.
- **Modifiers**: the game reads Ctrl, Shift and Alt as a state (SDL_GetModState) in some fifty places; moving the key
  sets or clears that state as the moved key goes down and up, so none of them needed changing.
- **Left click and Right click** are rows a key can be set on (a key that clicks), for players who can't use a mouse's
  buttons; the mouse's own left and right buttons can't be moved (a row is chosen by clicking it).
- **The signs' rows are named in words** (`Key Equals`, `Key Semicolon`, `Key Left Bracket`): `=` and `;` in a name break
  the ini (the settings tests caught it). The rows show the sign itself.
- **What isn't moved**: typed text (names, the text editor) stays as typed, since a letter moved for play shouldn't
  change what's written; Escape while a Keys row waits for its key cancels as the real Escape, so a moved Escape can
  never lock the menu. Recordings keep the moved key, so a replay plays the same on any keyboard.
- **Script words** hold:<key> and let:<key> (SDL's key names) press and let go a key as a player would, through Every
  key and the held keys, so walking on a moved key could be checked: J for "Walk forward" walked; K set as W walked
  and W did nothing; F1 set as Escape left walking as Escape does, and Escape did nothing.

## Round 632

- **The owner: "go ahead with round 632"; earlier: "in the long run every key should be rebindable".**
- **Walk about's keys are a group of their own**, not the battle map's: while walking, the battle map's bindings
  don't apply (W walks, it doesn't pick anything), except its walk about (F8), hide the HUD (F9) and keep a favourite
  (F12) rows, so walk about can be left with whatever key opens it. Held keys (walking, turning, rising) are read each
  update from the key bound to the action (`FrontEnd::WalkKeyHeld`), so a mouse button bound to one is held as well;
  a game pad's button isn't read as held (it reaches the game as a press only).
- **The arrows, comma and full stop have rows of their own** ("Walk forward 2" and so on) though they repeat W, S, A
  and D while walking: from above and riding they do other things (pan, camera), so one key can't stand for both.
- **The earth drawing's keys** are a group; Ctrl with a key is never translated there, so Ctrl+Z and Ctrl+Y stay.
- **Not moved, and why**: Escape (leaving any screen must always work), Ctrl + a digit (the digit is the battle's
  group, the keys a pair), Shift and Ctrl as modifiers in walk about, and the earth editor's main screen (its keys
  step its rows' settings, a menu rather than actions). All are listed on the Keys pages' last page.
- **Checked in a skirmish battle** with "Battle walk about"=K: K opened walk about and closed it, F8 (freed) did
  neither, and V while walking switched to the view from above. Held keys can't be held from a key script, so walking
  on a moved key is in TESTING.md.
- No [Main], [Tweak] or [Debug] rows: the 49 new rows are in [Keys], outside the replay rules fingerprint.

## Round 631

- **The owner: "go ahead with round 631"; "also could you make sure all the speed 0-9 keys are rebindable when you do
  the rebinds, plus could you check the time as the user says they think it might run slower or different to the
  original, though I am not sure so compare the original time routines and all the ways the new time routine might
  engage and see what is what while you are in there".**
- **The clock was slower.** 0x4BA470, read float by float, is 0, 1, 2, 3, 4, 6, 8, 10, 12, 14, 16; the engine had
  0-10 since the clock was first written, so slider positions 5-10 (keys 5-9 and 0) ran at 5/6 down to 10/16 of the
  game's. Fixed to the game's table. The step is divided by "Game Frequency" (dword_4B84C8, 0x41F640's `fild`), not
  30, so a changed frequency keeps the hours a second as the game does. The rest matches: the Advance time hour in
  place of the step (+0x30), the keys (0x41A450: 1-9, 0 for 10, refused while a sector holds both sides), every "off"
  setting speed 0, the update's 33 ms (30.3 a second, 0x401CAA), and the network flag's position 10 when both are on
  (the engine's "Speed control" 0). The network "Constant speed" stays a slider step (5 by default), so it's now that
  step's real speed, 6 hours a second.
- **The speed keys.** Already on the Keys pages since round 629 ("War map speed 1"-"10", 0 the tenth); checked with a
  key moved (F9 for speed 7: F9 gave 7, the 7 key nothing). There is no speed-0 key in the game; Backspace ("War
  map stop time") stops the clock and is rebindable.
- **War map zoom** as the battle's: the map's view drawn at its size and scaled to the picture, the panels laid on at
  the HUD scale. Its reset is Z, as R is the research screen on the war map. [Modern] "War map zoom" on by default
  as "Battle zoom" is: nothing changes until a zoom key or the wheel is used, and neither did anything on the war map
  in play before. It isn't on the Modern Options menu, whose two columns are full; the ini and the Keys pages have it.

## Round 630

- **The owner: "we will also need to do the hiding of the wires after all of this"; "go ahead with round 630".** The
  game's post start (0x48BE30) builds the lines and, with dword_59E174 (the Power Plants started) at 0, sets every
  line's ends to -1; the first update (0x48C650, +0xE8 bit 3 clear) builds them again. A building's progress is fixed
  for a battle, so posts are only wired at their start (LayFence); the engine marks the post (Unit::wiresHidden) there
  and clears it at the post's first power update. It's draw only, so not in the checksum and the records hold.

## Round 629

- **The owner: "go ahead with round 629"; "we will also need to do the hiding of the wires after all of this".** Round
  629 is the options; the wires' hiding (round 628's one provisional point) is round 630.
- **Where the options went.** Lock the mouse and smooth key scrolling are about scrolling, so they sit under Scroll
  Speed in Display Settings rather than on Modern Options, whose two columns are full. Both are [Modern] and off by
  default, so play is the original's until they're turned on. Lock the mouse has three steps (off, on the maps,
  always): on the maps only, so the menus and other windows stay easy to reach.
- **"Every key should be rebindable ... I don't know how much room there is for extra speed honestly, it sounds like
  that might be overkill".** No extra speeds; the war map's ten clock speeds became [Keys] actions, so they're on the
  Keys pages. The battle map's digits are the selection groups (Ctrl + digit), which stay as they are; the walk
  about's keys and the editors' fixed keys are next in line.
- **Original Options.** Seven of the original's registry values (the owner's example, the no-build border, among
  them), each a slider round the original's value with its default in the tool tip, and a reset. The [Tweak] rows
  are the game's rules (the replay fingerprint), so they're hidden in a network game, where the host's count; the
  war map takes its limits at once, a battle its values as it starts. No settings rows were added to [Main],
  [Tweak] or [Debug].

## Round 628

- **Another player's eight notes, taken one by one.** The owner: "1 retreat is done via the arrows around the
  battlemap when in a battle", "2 needs fixing", "3 are worthwhile additional options", "4 is already covered in the
  ini as another user reminded the, but perhaps exposing that option somewhere other than the ini would make sense,
  perhaps we add and expose an Original Options under Modern Gameplay that reveals some of the useful original
  registry settings that are now .ini settings", "5 worthwhile adding a zoom there as well", "6 in the long run every
  key should be rebindable, though I don't know how much room there is for extra speed honestly, it sounds like that
  might be overkill if I am honest", "7 fixing this is also worthwhile", "8 that definitely needs fixing then".
  So round 628 does the faithful fixes (1, 2, 7, 8, and the battle map's Scroll Speed found on the way); round 629
  the options (mouse lock, smooth key scrolling, rebindable keys starting with the speed keys, no extra speeds,
  Original Options); war map zoom later.
- **1, retreat.** The original has both the arrows and a Retreat item on the right-click menu (0x4217E0 moves the
  counters: the player's by a war map route, the computer's directly). The engine's counters didn't follow every
  retreated group; now every group that left alive is moved, also when the battle ends with one side empty. The
  menu's Retreat shows only with both sides present (0x43D010), and the arrow tooltip (0x487580) is back.
- **2, destinations.** The original places a vehicle that was still on its way at its route's last node
  (0x490F10 keeps it as the target; 0x4222C0 places it there). The engine keeps the goal for the session,
  dropped if the counter is placed again or moves to another sector; in a network game it goes with the places.
- **8, the Power Plant.** Its only use in the original is the electric fences' power check (0x48C650). The engine
  follows it with the game's random stream for parity; the one update's blank wires when a fence is laid with no
  plant isn't reproduced (provisional, noted in BATTLEMAP.md).
- **7, the resource bars.** The original's click (0x8113) sets the shown kind; WARMAP.md had said it wasn't needed,
  which was wrong.

## Round 627

- **The owner: "My thinking is just strip that ini option altogether, heck its one day a year, it doesnt need to be an ini option. So make sure the ini gets updated on a reinstall etc as well."** The setting had been off by default since round 424, so the touches it guarded reached
  almost nobody, and an old ini would keep its 0 even if the default changed. So the row is removed from the
  settings table rather than defaulted on, and a short list of retired settings (settingstable::Retired) is
  taken out of every ini the engine documents: at each start, on an install or reinstall (DocumentSettings) and
  on Restore Defaults; presets skip a retired name. A retired name is listed there for good, so a copy of an old
  ini dropped in later is cleaned too. [Modern] is outside the replay rules, so no record changes. README and the
  FAQ say only that a small touch shows on certain days, so the days stay a surprise.

## Round 626

- **The owner: "Losing the capital is losing the game I believe, so we also need to check and match that behaviour in such a way that it matches the original game behaviour." "I am fairly certain losing London loses the game, I am not sure if the same is the case for the Grampian mountains but I would imagine it is."** The original game (0x4212A0, with the battle's result) ends the war when either home is
  taken in battle: the Martians winning at London (30) is the Humans' defeat, and the Humans winning at sector 3
  (the Grampians) is the Martians' defeat. Both capitals count, as the owner thought. Losing your own home's
  command building with no battle on is a defeat too (byte_4E9B94). The engine already ended the war for both homes
  (WarMap::EndsCampaign, by the earth's homes since round 511), but the ending's code still tested the numbers 30
  and 3, so a win on moved homes or a made earth played DEFEAT. That is now by the earth's homes, as are the capital
  invasion sound and the war map AI's capital weights. On the original earth nothing changes.
- **A player's report (Darth1138): "Another thing I noticed that I think is a bug: the voice or whatever whenever an attack fails never says that the attack was repelled. Instead, they act as if the sector has been 'lost'"** The owner: "That is the voice over sound that appears with the popup message box at the bottom of the screen after winning or losing a battle. This is definitely worth fixing as well." The original's announcement (0x41AED0) compares the
  report's winner (+0x68) with its +0x6C: different, the sector changed hands (0x13C "Attack successful" for the
  player, 0x140 "Sector lost"); the same, it didn't (0x13D "Invaders repelled" when the player won, 0x13F "Attack
  failed"). The four lines are VOX G82, G81, G84 and G83A, the four boxes 0x49A-0x49D. The engine had +0x6C as
  the beaten side, never equal to the winner, so only the first two ever played. +0x6C is now the side holding the
  sector as the battle began (the meaning the battle map's box already used), and the voice matches the box.
- **An undefended capital walked into isn't a defeat**, as in the original: 0x41AB00 clears an undefended sector's
  objects (UndefendedSectorLost) without testing for a home. It is left as the game has it; ending the war there
  too would be a Modern option if wanted.

## Round 625

- **A player's report: "One thing of note is that the battlemap which in the OG game contains the capital sector (London/Grampian Mountains) somehow prevents me from building anything like a Command Post when unoccupied."** The owner: "Something to look at, my guess is that the base game rules prevent building it and as such any map that places it in any other state forbids it." The owner's guess is right: the game asks for London's Parliament
  (0x116) in sector 30 and the Martian Base (0x33E) in sector 3 (0x43C990, 0x45F970), and neither can be built by
  anything. The engine had asked by the battle map a sector borrows, so every sector on a made earth (or the original's
  with moved homes) fighting on those two maps was stuck. **The capital's form belongs to the side's own home**
  (warmap::CommandBuilding: the earth's Human or Martian home), everywhere else the Command Post or Communications
  Centre; the same rule says what counts as the command building (and a capital's form standing on its own map, as a made
  earth put them before). On the original earth both give exactly what the game does (a Communications Centre in
  sector 3 is still not the Martians' command building; a first try that counted either form anywhere changed a
  replay record, so it was narrowed), so no option was added.
- **The original's own capitals stay as the game has them.** A side that loses its home on the original earth still
  can't build a command post there (only the capital's building is asked for, and nothing builds it), as in the
  original; that's a rule of the game, not this bug. Offering a Command Post there would be a Modern option if wanted.
- **A battle in a home sector forfeits by the earth's homes**, not by the numbers 30 and 3, so a made earth's sector 30
  is an ordinary sector.

## Round 624

- **The owner: "go ahead with N5 and then make sure the task list is kept up to date and check over all of the documentation accordingly as well, including the main readme section 15".** The password first (TASKLIST N5, the owner's words of round 613: "we should add a password field to the network campaign mode, it should be starred out when typing with the V key noted for viewing the password or hiding it in the tooltip for that field, it should be optional to have a password of course, this would be for general protection, functionality and for when we have multiplayer fully tested and working with more than 2 players to a battlemap").
- **Alt+V, not V, shows the password.** A plain V is a letter a password may hold, and Ctrl+V already pastes in every
  box (round 373), so the key the owner named is taken with Alt; the tooltip says so.
- **No ini key for the password.** "General protection" is better served by not writing it anywhere: it is kept
  only while the engine runs, never in WoWRevived.ini, a save, a record, the seed line or the log. (The rule that
  every option has its ini key is kept for settings; a password is not a setting.)
- **Sent as a hash of a challenge, not of the password alone.** The host makes a new random challenge for each
  player who connects and the joining game answers with SHA-256 of the challenge and the password, so an answer
  overheard once is no use again. Matches aren't encrypted: the password keeps a match to the players told.
- **A direct host goes on waiting after a wrong password**, so one mistyped attempt doesn't cancel the match; a
  relayed one ends, as the relay's code is spent once a player has joined through it.
- **Task 203 and 204 were already done** (TASKLIST B1, rounds 594-595; H1, rounds 594 and 596): the last round's
  summary listed them as open by mistake, from a stale list. The duplicated TASKLIST ids (A6g, A6h and A6i, each
  used twice) are renamed A6o, A6p and A6q where round 613 added them, the earlier ones keeping theirs.

## Round 623

- **The owner: "the original game page should bring across all of the old launchers options, though the network version is not required, nor the keyboard shortcuts as they were never working."** So the page has each of them: resolution, full screen,
  difficulty and its Advanced values, fog, enemies seen, music out of focus, Enhanced assets, Larger minimaps,
  Restore, Tools and the manual, writing the same WoWRevived.ini keys as the old launcher (one set of settings: WoW
  Engine reads the ones it shares, as it always has, from the same file). Its file moves are made just before the
  original starts and undone before WoW Engine starts, never when a row is clicked. Not brought: the network version,
  the keyboard shortcuts.
- **The owner: "I also deleted the maps folder as I believe we don't need them anymore."** Right: WoWEngine/maps' 60 minimaps were the disc's own (only the
  swap-back copies) and LAND22.CLS is put right in MAPS.WoW by core/MapRepairs. Without them, WoWLauncher keeps the
  archive's own minimaps loose in MAPS before the larger go in, and can halve a larger one back to the regular
  picture if none is left; maps/extra/larger stays (the larger ones).

## Round 622

- **The owner: "the larger ones shouldn't override the original for the new engine so they can sit in an extra folder / so go with b / yes to 3 / for 2 the original game page should bring across all of the old launchers options, though the network version is not required, nor the keyboard shortcuts as they were never working."**
  So: the larger minimaps are made from the regular ones at twice the size (b), each pixel made four, and kept in
  WoWEngine/maps/extra/larger (MAPS\extra\larger in a release), a folder WoW Engine never reads. WoWLauncher swaps
  them into MAPS.WoW's 60 HMIN / MMIN entries just before the original game starts when [Launcher] "Larger
  minimaps" is 1, and the regular ones back (from the loose copies, the disc's bytes) when it's 0; the archive comes
  back byte for byte, and an entry that is neither copy (a mod's) is left alone. The 24 pixel counters go into DAT
  with the original's backgrounds and come out before WoW Engine starts. MODERN.md's line corrected (3). The original
  game's options page is begun with this row; round 623 brings the rest of the old launcher's options, all but the
  network version and the keyboard shortcuts.

## Round 621

- **The owner, on the loose files in WoWEngine/maps: "LAND22 is / was a fix to a hole in the terrain"**, then: "yes to 1 / for 2 don't we actually now need the larger versions to swap/repack in and out for the original executables MAPS.WoW? / 3 is a maybe until we work out the specifics of what to do here / if they are identical, they aren't the ones we needed, what do you think is the best solution here? / I also noticed that the new WoWLauncher doesn't offer any of the options the previous one did for when users want to use the original executable / So we need to plan this all carefully"
  What was dug up: LAND22.CLS differs from the disc's in nine height bytes (rows 73-80, columns 148-149 of
  the ridge in South Wales, 1 raised to 253), the hole the README's pictures show; the 60 HMIN / MMIN minimaps are
  the disc's, byte for byte, kept as the "regular" half of WoWRevived's Larger Minimaps (its launcher swapped whole
  archives, MAPS-Regular.WoW and MAPS-Larger.WoW); the larger half isn't in the repository; MODERN.md's "re-encoded
  minimaps" is wrong; and the original executable never reads a loose map file, so the loose LAND22.CLS has
  only ever fixed WoW Engine. Done now (1): the hole is a MapRepairs repair like sector 8's fork, so the installer
  and WoWLauncher put it in MAPS.WoW for the original game too (the result is WoWRevived's LAND22.CLS byte for
  byte). The rest (the larger minimaps for the original, the old launcher's options for the original, MODERN.md's
  line) is planned in TASKLIST.md "Phase O" before any of it is built, as the owner asked.

## Round 620

- **The owner: "there is still a slight mark from where it as but it is 99% gone"** The mark was the fork block's dark outline (texel 7) and a few bare patches beside the switch
  rails that round 619's test (a window mostly bare ground and sleepers) didn't reach. The block is now a fixed
  parallelogram measured on the original's file, 7 pixels wider all round, and both texels inside it take the line's
  gravel. A map 619 already repaired comes out the same as the original repaired at once (one texel apart in the
  ground's picture).
- **The owner: "if we just patch the CLS file directly, the repacked MAPS.WoW can just be loaded by the original executable anyway / I was thinking inbetween unpacking and repacking the MAPS.WoW during installation / Also as an update fix for new versions / As we had planned for the installer to be able to be dropped over any old install"** That is how it works: MapRepairs unpacks MAPS.WoW, patches LAND08.CLS itself and packs it again
  (every other entry byte for byte), and the original executable reads it as before. The installer did it; a release
  dropped over an older install didn't yet (only WoWEngine repaired the map as it loaded it). Now WoWLauncher does it
  when it first starts after an update (UpdateInstall, with the rest of an update's fixes), so the original game gets
  it too without reinstalling; each repair leaves a map already right alone, so every later update can run it again.

## Round 619

- **The owner: "I also just noticed a patch of railway track that is rendering oddly in sector 8 it appears faint, faded or as if it has something on top of it, it is right where the two directions of track cross over / fork / it seems to render oddly in the original as well so it isn't an original issue but should be fixed if possible and not be a setting"** The fork in land08's ground (the map's own pre-drawn patches) is a block where the
  junction's rails and sleepers were drawn on bare ground: texel 96 between the sleepers where the rest of the line has
  its gravel. A first try laid track over it from the traced lines, but it picked the wrong gap (the river crossing)
  and its strips didn't line up; the owner: "the patch work train tracks in your screenshots looks very strange ...
  none of the track pieces are aligned accordingly / so we might be better off looking at the true underlying cause".
  So only the bare texels change, each taking the gravel of the same line further down it, and every rail and sleeper
  stays where the original drew it. The owner: "I wonder if it is possible to patch the actual map file for this
  during the installation process and thus make the fix compatible with the original game as well": the installer
  repairs MAPS\MAPS.WoW in place (wowinstall-cli --repair-maps for an install made before), and the engine repairs
  the map as it reads it, so an older install is right in WoWEngine without reinstalling. Not an option, as asked.

## Round 618

- **The owner: "built, updated and tested, cursor stays put now".** Round 617's fix stands.
- **The owner: "after a battle, constructors can still not build a HQ or any buildings, the build list and availability needs to be updated after winning a battle in the battlemap"** The war map kept the sector as its holder's from the battle's start until the battle map was
  left, and the Build List offers only the holder's side's buildings (0x43C7F0: "the type's faction must be the
  sector's owner's"). So after an attack won, play going on on the battle map, the winner's constructors had nothing
  to build. The original works the owner out again as the battle is decided (0x43AA18 on), so the sector is now the
  winner's at that moment (WarMap::SectorDecided). Not an option: it is the original's way. On the war map,
  constructors build only with "Building from the war map" on (Modern Gameplay), as in the original.

## Round 617

- **The owner: "built, updated and tested, music works now".** Round 616's music fix stands.
- **The owner: "when opening or closing the pause menu the mouse cursor moves position from where it was to bottom right from where it was, that is worth fixing next as it is jarring"** On a picture larger than 640 x 480, a menu over the map is centred (or scaled), so a point on
  the map is a different point on the menu. The game's own pointer kept the last screen's point until the mouse moved
  and was drawn from it, off toward the bottom right. Now the point is worked out again from the mouse on the picture
  whenever the screen changes, and the pointer is always drawn where the mouse is. Not an option: it is a fix, and
  the original (always 640 x 480) never had the difference.

## Round 616

- **The owner: "built, updated and tested, but the music still cancels in both the battlemap and warmap when closing the pause menu."** The owner's log showed why round 615's fix never ran: on a first start the game is in "the
  original game only" (WoW Engine's options off), which turns [Modern] "Music holds as the original" on, and round
  615 kept the original's stop behind that setting. The menus' music now has its own setting, [WoW Engine] "Music
  plays on past the menus" (on by default, in Sound Control). It is in [WoW Engine], which the options switch and the
  presets don't change, so the music plays on with WoW Engine's options off too. "Music holds as the original" still
  holds the music between tracks as the original did.

## Round 615

- **The owner: "I can save a game with no save name, I don't think the original game accepts that, or rather it doesn't let you put in less than one character / it can however load these games, but for the sake of it, we may as well ensure the player names their saves".** Begin Campaign (and Enter in the name box) is refused while the
  name is empty or all spaces, with a tooltip on the button saying why (CnNameFirst, five languages). Not an option:
  it is the original's rule. Unnamed saves already made still load as they did.
- **The owner: "I also noticed the CD music still stops playing when I close the pause menu in the warmap, this is probably the same for the battlemap as well".** Traced: resuming from either map's menu runs that map's music step,
  which (since update 328) leaves the map's own tracks playing (2-3 on the war map, 4-5 in battle) but stopped any
  other: a battle's track still going after the battle, the CD Player's. Measured with the log: track 2 on the war
  map and track 4 in battle play on past the menu. Now resuming never stops what's playing, any track, and the step
  comes back as it ends. Both maps. The original's stop stays behind [Modern] "Music holds as the original" = 1.

## Round 614

- **The owner: "we should also flatten railway tracks a little or entirely, gauge how they are done across the original maps as I just loaded up a map and tracks across bumpy terrain look terrible and wouldnt work of course".** Gauged first, on the 30 original maps' railway bed cells (ATM class 11): the mean span of a cell's four corner
  heights is 0.1 to 4.2, mostly under 1.5, against 2 to 7 for grass; the made maps had 2 to 9. So "a little", not
  "entirely": the originals' beds climb and fall gently along the line but are level across it. The borrowed bed is
  smoothed along itself and held while the hills ease round it (every railway map at or below its original); a
  seed's own lines get a bed levelled across, a long running mean along, and the ground eased back beside it. An
  option, on by default ([Modern] "Level made railways"), always on in network matches so both machines make the
  same map.
- **The owner: "meny menus such as "Carrying" show the main menu background when being accessed from the battlemap, probably the warmap as well."** It was both: a menu chose its backdrop from the menu it came from, so the first menu
  in was over the map and the next on the main menu's. Now the map held underneath decides, for every menu
  further in. The main menu, Load and Save keep the backdrop they always had.
- **The owner: "the menus paged only when needed checkbox has the wrong backing image, it should use the same wide one as the option above it".** Done: the row is widened as the Menu layout row is.
- **The owner: "Keys are also not available as an option while in the battlemap or warmap".** Keys added to Campaign
  Options and Battle Options, after Colours; from the battle it opens on the battle map's own keys.
- **The owner: "we should make sure the background of the warmap is always 1081 wide to ensure we can smoothly scroll around the warmap at full resolution in both the original and the new engines".** Read as the picture being at
  least 1921 wide (WoWRevived's extended war map pictures are 1920 + 1) and 1081 tall, so a 1920 x 1080 view never
  runs off it. A made earth's pictures (the war map, its sector map and region map, which a dumped mod carries too)
  are carried on to that size, the earth where it was and the sea beyond it, so every place on the earth keeps its
  coordinates and the mini-map is unchanged. The original earth's own pictures are 1498 wide with the extended 1921
  ones in DAT\warmap\ for wide views, as before.
  Then the owner: "sorry 1921 yes, the height/tall is the warmap itself so shouldnt be limited, it can be larger, I don't know the true limits of the original engine in that regard". Kept as made: 1921 and 1081 are
  only the least; a wider or taller earth keeps its own size, nothing is cut. The original engine's own limit on
  the picture's height is not measured yet.

## Round 613

- **The owner: "we should add a password field to the network campaign mode, it should be starred out when typing with the V key noted for viewing the password or hiding it in the tooltip for that field, it should be optional to have a password of course".** Noted as TASKLIST N5: optional, starred, V to show or hide (said in the row's
  tooltip), checked by the host on joining, never kept in saves or seed lines.
- **The owner: "The new terrain painting for the warmap, I see the old weird one that looks like it was chopped out of the original map. We setup a detailed one, no?"** It was set up (round 524: Layered war map 2, painted from the earth's relief in one piece), but only in the ini, with the
  Humans' default 0 (blocks from their own map) and the Martians' 1 (layers). That broke the standing rule that
  every option is reachable from the menus; the two now have rows on Colours, More colours, Made earths' look
  (Blocks, Layers, Relief). Then the owner: "yes make relief the default and make battle maps default too, we might
  even end up removing the old way to present it as it looked bad": Relief is the default for both sides; the
  blocks and layers stay as choices for now, to go if the owner decides.
- **The owner: "buildings are getting spawned in ocean areas on London".** A real bug: AI.ojd's build sites are
  kept by the original's sector numbers, and a made earth looked them up by its own; its sector 12 fighting on
  London's map got the original sector 12's plan. Now each made sector takes the plan of the map it borrows
  (warmap::LandOf), in a new game and in the AI editor alike.
- **The owner: "we aren't actually generating any new maps at all? Just reusing the old ones?"** By default, yes:
  made battle maps exist (lands=1-4, the earth editor's Battle maps row) but were left experimental with the
  original maps as the default. Now made maps with new villages (lands=4) are the menus' default; a seed line
  without lands= keeps meaning the original's maps, so nothing already saved changes.
- **The owner: "I think we need to do a full deep dive and analysis on the map structure and ensure we can get them procedurally generating with as much accuracy and detail as possible ... from what I recall it is the perfect structure for procedurally generating, no stored textures, just procedural patches I believe?"** The analysis is docs/MAPGEN.md (round 613), with its plan. The answer:
  not as remembered on disk (each map's ground is a stored painting, about 92% of its CLS, with no shared tile set),
  but right underneath: the painting follows a 15-class map per cell, mostly one flat colour a class, the texture on
  screen the light, the shade table and the dither, so it can be painted again from generated classes. Its step 1
  (keep the classes on made maps) is done this round; the rest is TASKLIST A6q (first listed as A6i), from round 614.
- **The owner: "Does the random seed generator take this into account?"** (footpaths crossing the Cotswolds'
  railway, with grass under the rails). No: made rails are painted over roads, paths and water alike. Noted as
  TASKLIST A6o (first listed as A6g), with the bridge.
- **The owner: "I am guessing you are just placing loads in that screenshot to check it works?"** Yes: rails=100 and
  Stations on every railway were on for the test; by default a made earth has no railways and stations stay off.

## Round 612

- **The owner: "the railway tracks are overlapping and don't properly connect ... I just checked cotswolds in the original game and the overlapping there works just fine in a diamond cross there so it should elsewhere as well".** A railway's two tracks are laid again over every line's bed, so where two lines cross each
  one's rails lie over the other's gravel; and a sector's exits are paired into lines that run *through* the junction
  (the most nearly opposite pair first), so railways cross rather than end in a heap. An exit left over runs on to
  the edge point most nearly straight on from it, clear of every other exit (it had run to the opposite edge, which
  could put it beside another line).
- **The owner: "the railway station facing the wrong way and too far into / onto the tracks such that even if it was flipped around it wouldn't be in the right location".** The cause: the track was laid as the brush's curves between a few plan points, which bulge away
  from the straight-segment line the station snapped to, so the station could stand on the drawn track and face the
  line it measured. The plan's lines are now smooth curves given as points about every 30 world units, laid straight
  between them: the line drawn and the line snapped to are one. The station then faces the track from beside it, as
  on the original's maps (same distance, CentreOffset 100).
- **Automated translation (C0k, far future): the owner: "note that one of the last / far future jobs to do is to automate translation to new languages ... at the very least for the text to start with and VOX after that if possible".** Recorded in TASKLIST C0k: Greek first ("one of the users is also Greek, so put Greek as planned first, Russian as second, then third is all known and spoken languages for the fun of it"), Russian
  second (asked for by a player), then every known language; the text first, the VOX after it if possible.

## Round 611

- **The owner: "generated railways will become a part of the seed, we should also ensure they actually flow from battlemap to battlemap as if they were connected"** (round 607), the third of "work through 1/2/3". A made earth's seed line takes rails=N (0-100),
  the percent of its land links carrying a railway, drawn for each link from the earth's seed (the same both ways),
  so the same seed always gives the same railways and a network match's two machines agree.
- **"As if they were connected"**: a rectangular map can't carry a line on exactly, so each railway leaves at the
  point the units from that neighbour come in by (deploy::EntryPoint for the original neighbour lying the same way,
  as the made earths' battles already use), which faces the neighbour; the neighbour's map does the same facing
  back. Two links to neighbours lying the same way share one exit.
- **The track's look**: the game's own, copied as the railway brush copies it, but the whole bed (100 world units:
  both tracks, the sleepers and the gravel), since the 14-pixel editor brush took only the gravel between the rails.
  From the map's own railway if it has one, else sector 8's map.
- **Laid apart from the editor's paths**, so a sector's edits (and its saved ground) never carry them, and they are
  laid again on every battle; the station snapping and the rule see them with the traced railways.
- **Stations by rule** off by default ([Modern] "Stations on every railway"): one on each line 1500 world units or
  longer, the straight stretch nearest its middle, none within 900 of another; it replaces the four sectors' own
  table while on. Not in network matches, as the stations aren't.

## Round 610

- **The owner: "excellent work, repo updated, work through 1/2/3 next and then I will look everything over".** Items 1 (the Matter Transfer Station with the research line rule) and 2 (its bonuses) done
  together, as they share the code; item 3, the railways, next.
- **The station's builder**: the data names none (records 49-51), so whatever builds the Repair Facility (its page
  neighbour, the Martian constructors 89 and 90) builds it; a mod that changes the Repair Facility's builders
  changes the station's with them.
- **Only the player's side**: the research item goes in the player's own tree and the Build List entry to the
  player's builders, so a computer player's choices (and so the records and arena runs) stay the original's. In a
  network match both Martian trees and both players' builders, the host's rule for both.
- **"It doesn't need 2"**: unlike the railway station's pairs, one Matter Transfer Station a sector is all either
  bonus asks. Matter transfer pools *supply* only (demand still spreads by distance as before), so each station
  sector gains the others' supply in full; Organisation halves a route from one station sector to another, start
  and end, whatever lies between.
- **The rules' fingerprint kept**: a new rule goes into the network rules text only when it isn't at its default,
  as Difficulty and Computer player depth already did, so the records in tests/records and every save's .rules stay
  judged; and the joining machine takes a rule the host didn't send at its default (before, Difficulty and depth fell
  back to the joining player's own setting, a way two games could differ).
- **Research done lines** on by default: the fallback replaces only the placeholders ("Unused", the "not used ..."
  lines, a missing one); every line the original shows players stays word for word. The way to trimming TEXT.ojd
  later (round 609's note) once the rest is checked.

## Round 609

- **A player's report, through the owner: a whole network campaign played through with their brother, and
  "the balancing is quite off and martians can steamroll through the humans".** Measured before anything was changed: in the arena the Martians stood at the end of 14 of 20 settled
  battles of equal forces, and the code showed the original's network rule giving the joining player's faction the
  computer player's [Tweak] Enemy figures (15% faster building). Settled: a host's **Balance** row, *even* by default
  for new matches, *as the original* one step away, and an edge of 10/20/30% for the Humans or 10/20% for the
  Martians; single-player campaigns left as they are. The owner: "yes fold it in, go ahead with your suggested
  order".
- **The owner: "provided we can guarantee all the messages match the originals, we could also look at trimming them
  from the TEXT.ojd in the future altogether."** Noted for later (TASKLIST): the engine's own texts already sit in
  EngineText in five languages; TEXT.ojd's research "completed" lines (175 of them "not used ...") could be replaced by
  one rule ("Research finished for" + the name, or the item's own description), and TEXT.ojd trimmed once every
  message the game shows is checked to match the original's word for word. Not before that check.
- **The Matter Transfer Station's bonuses (the owner: "the bonus that adds up to being quicker is general
  organisation and it improving the economy works similarly, though it doesn't need 2")**: the Martians' own
  version, not trains: matter transfer (MTS sectors pool supply, no distance cost) and organisation (faster between
  any two MTS sectors, one needed at each end, no pair). Rounds 610-611, off by default like the stations'.

## Round 567

- **The owner (round 563): "make sure that battle map to war map scales and ratios all make sense unless otherwise
  specified"**: the borrowed battle maps can be dealt by size (mapscale=1, Battle map sizes: by sector size), but the
  default stays as dealt, so a seed already shared makes the same earth ("unless otherwise specified" read as: the
  scale is the player's choice, and an old seed's earth doesn't change under it). The engine says how many sectors are
  far off either way.

## Round 566

- **The owner: "make sure that the research options and pages all get sub pages so that as many research options as
  can exist can be displayed properly, similar to the UI scaling for the menu and hud, this needs to layout the
  relevant amount of martian or human research options as per the artwork across the background and where the options
  fit and how many can fit and look correct"; "this would be simple and is important for intuitive user access"**:
  the research screen goes in pages, laid out over each side's artwork, done in the extra step after Phase 5 with the
  new research grades that would overflow it (V034-PLAN.md 5.10).

- **The owner: "we can also make sure it is easy for users to make modded factions custom research menus, as the
  human / martian ones have their own layout and artwork, custom factions research menus could be completely custom
  as per the engines system"**: a faction's research layout (its picture and the places its options go) is read from
  a file of its own, so a modded faction's research screen is its own.

- **The owner: "you may have to specially craft a save with the right research and units to properly test carrying or
  loading units for each faction accordingly"**: carrying is tried in the game from saves made for it, one a side.

- **5.8 as the owner asked in round 563**: the original's shape past 30 sectors keeps the original's 30 as they were
  (numbers, names, homes, pods, battle maps) and breaks the largest up into parts, so a campaign on it plays as the
  original's with more fronts; the parts borrow their sector's battle map until 5.9 sizes maps to sectors.

## Round 565

- **The owner: "the research would essentially amount to saying correctly repurposing turret space for human factions
  and training flying machine pilots to carry other units, as the research description or notes for those cheap
  research grades 3 per faction"; "these should all make for super simple additions with on and off switches and more
  settings that make for a true restoration of the original game"**: the three grades a side's research texts say so
  (V034-PLAN.md 5.10); each an on/off switch and settings.

- **The owner: "continue with the current phase work and we will do that after this phase as an extra step before the
  next phase because it should fit simple and make the game much better"**: the rest of carrying (the battle map's
  half, the Lander, the research) after Phase 5, before Phase 6.
- **The owner: "maybe humans could have air units that carry too a single unit each, but it can all be optional, I think
  this would be a non default, the default would be as specified the human boat and martian flying machine as the
  default loaders, but all and multiple of the same types would be possible ie sea and sky and land units such as boat
  and blimp or more each for the game throught the moddable system ... the base is just what we have here three research
  options and skills or units for both factions"**: carriers become table entries (any type, sea, sky or land, its load
  and where it sets down), a mod free to add more; the Balloon carrying 1 an option off by default.
- Round 565's work: 5.7's double click on a sector of the Skirmish menus' earth through to its battle map editor, and
  back to the menu from Leave area.

## Round 564

- **The owner: "there could also be an option for human battleships without turrets that function as landers that
  carry a unit or two, or customisable amount as per all variables such that human or martian carrying units could do
  multiple, but the default would be one individual unit from within a group per one vehicle such as handler for the
  martians, I think that is 5:1 so 4 space left for flying machines as they come in packs of 5 I think, do check that,
  then the human boat can carry 2 by default"; "it should be simple and look good, plus make it really easy to land units
  in the expected manner and even make it look good"**: checked against OBJ.ojd's record 55: Flying Machines come 3 to a
  counter, not 5, and a Handling Machine 1, so a Flying Machine counter carries up to 3 by default (a Martian group of 3,
  or a Handling Machine and a Digging Mechanism with room for one more). The Human Lander (the Ironclad without turrets)
  carries 2. Each load a setting; all in V034-PLAN.md 5.10.
- **The owner: "in theory you could make it so that a flying machine can carry 2 handlers or individual units, but it
  would look like one, the latest one I guess, that way it would look good and feel good by letting any loadable type
  look good, flow good and use existing controls like the right click menu to unload on land for boats that have to get
  close to land or for the martians that also equally have to be flying over land, this allows room for a land type
  lander that neither faction has or needs but it is a type that could theoretically exist for all factions in the
  future, for example a pod is sort of this already"**: the carrier shows only the last unit loaded, with a count when
  it holds more; Unload is a right button menu row (U its key), offered at a shore for a lander and over land for a
  flying machine; carrying is a unit type's property (load, where it may unload), so a land lander for any faction is a
  later table entry, the pod the nearest thing to one now.
- **The owner: "and again the default would be martian flying machines carry 1 unit each and human boats carry 2 units,
  land units, not sea units like boats or flying machines or loaders in general carrying themselves for example, that
  cant be allowed, so make sure of that and work through all of that as well as the remainder of the current phase
  next"**: only land units (move class 0-2) can be loaded; boats, submersibles, balloons, flying machines and carriers
  can't, so no carrier carries another. 5.10 next, then the rest of Phase 5.

- **The owner: "also make sure there are naturally three versions of the boat and its strength that has no turrets, the
  research equivalents as well for it all to fit and maybe even the requirement to research or improve handling strength
  so that flying machines dont drop machines when shot at, anything dropped might make it if land is below it"; "boats
  have strength and flying machines have a chance to drop or handling strength and general strength as all their equal
  three research options, as one faction gets a new unit the other gets an ability, or it could be a custom unit but it
  doesnt make sense or does it I dunno, maybe that can all be flexible as per the moddability"; "they would just be
  simple cheap research options for both factions, extra research options outside the original save format unless it
  has room for it that is which it might so make sure that all conforms if specified to original vs new engine rules
  and limits as always"**: V034-PLAN.md 5.10: the Lander in three generations with its research, the Martians' Handling
  research in three steps against dropping, both cheap; in the original's save only where it has room, else the
  engine's own block, never in an original-rules game; table entries a mod can change.
- **The owner: "there should be research options that look right as well as in the title image should have flying
  machines and boats as research options / images to reuse from the games existing research options, that is to say
  when you view the research option there is the martian see through transparent image which would be the same as the
  flying machine, but this would be an enhancement, as would the others for the human and an image of a boat that
  likely already exists"**: the new research pages use the game's own pictures: the Flying Machine's see-through one
  for the Martians' Handling steps (an enhancement), the Ironclad's for the Lander's.
- **The owner: "these would all as always be extra options toggleable ... we can have handlers and loading units like
  this as the default for the modern options on as always to try and aim for a base absolute improvement to the main
  game with the most things possible, we could also restore old and cut abilities like human gas grenades could use
  the black smoke but make it green ... make options to have on or off, not all by default"; "towards the end of all
  this you can make the railway station as a full 3D and maybe we can look at figuring out fixing and remapping the
  missing BSP data to full 3D models and reusing the existing textures ... a custom obj pack that overrides the
  originals and ships, we will go through buildings and stuff one at a time"**: every addition its own setting (and
  OBJ.ojd entry); a Modern preset turning the modern improvements on together (V034-PLAN.md 7.7); the cut units and
  abilities gone through, the easy ones made as options (7.6); full 3D buildings as an OBJ pack, the station first
  (7.8). The carrying settings stay off by default until that preset (the original's game unchanged unless chosen).
- Round 564's work: the war map's half of carrying (warmap/Carrying.h, the Carrying menu); the battle map's half and
  the Lander next.

## Round 563

- **The owner: "the user could toggle a setting and move either factions hq with a drag around in the sectors of the
  warmaps minimap ... try to generate parliament in southampton or grampian mountains ... I just want to make sure that
  you could drag the little dashed HQs on the main menu warmap preview and rearrange the map, from the main menu, a mini
  editor essentially outside of the main editor"**: the Skirmish menus' earth (Map preview) takes drags of the homes,
  written as homes= (round 511's, which the More choices rows stepped through one at a time); on the other home, they
  swap. [Modern] "Drag homes on the map", on More choices.
- **The owner: "the user can grab and poke or prod or alter or mouse wheel any thing on screen, including the minimap
  preview ... adjust strength from neutral 0 to 100% green or -100% red ... the same kind of controls you would have in
  the warmap editor, but not as many ... it becomes a mini window of the real warmap editor and can double click through
  to a full screen battlemap editor"** and **"make sure you could basically scroll the green or the red side of the
  health or hq such that its strength grows to its limits and or becomes neutral ... adjust the strength vectors of the
  seed system via the mouse wheel over the warmap mini preview sectors"**: the wheel over a sector steps its lean by 25
  (leans= in the seed line, the Humans' way positive, so it reads the same whichever side is played; under 16 either
  way no one's), over the bar of shares every sector at once; sectors shaded by their hold so the steps show. The rest
  (more of the war map editor's controls there, a double click through to a sector's battle map editor and back to the
  menu) is V034-PLAN.md 5.7. **"or partially done, but this way it goes back to and or comes from the main menu warmap
  mini preview"**: noted there: the editors opened from the preview come back to it.
- **The owner: "make it so that there is a swap hq toggle button available in any place the warmap mini preview
  appears"**: a Swap HQs button under the bar (first "Swap homes"; **"you could make the button say "Swap HQ" instead
  of "Swap homes" it might make more sense at least for the English translation"**: "Swap HQs", both being traded, and
  the other languages their own short words for HQ), on every menu that shows the earth (a war map's or a Multiverse earth's;
  a one battle skirmish has no homes to swap); written as homes= like a drag.
- **The owner: "if you could also centre the preview of the mini warmap as per the height of the menu alongside it
  accordingly that would be great so that it isnt vertically misaligned"**: the earth's room is set about the middle of
  the menu's rows (from the first row's top to the last's bottom), as tall as fits both ways, so it's level whatever the
  menu's length.
- **The owner: "might need special rules that martians and or humans cant start on just the isle of man of whichever
  small single piece of land there is that exists because it is impossible to build up from there unless we eventually
  add sea faring units and more stuff like that"**: a made earth's homes go only on its largest land (warmap::Mainland,
  the largest group joined by land borders); before, another island counted as farthest of all, so a home could land on
  one. A home dragged on the menu's earth can't be dropped on a cut-off sector unless [Modern] "Homes on islands" (0,
  More choices). A homes= typed in the seed line is kept as written. Sea-going units would lift it (a later system).
- **The owner: "plus we could also try to make sure that if you choose the original british isles map and try to pump
  it up with more sectors it tries to subdivide the original sectors accordingly to sub sectors, retaining the overall
  original shape throughout the sectors, I think we already do this"**: not yet: an earth of the original's shape always
  has its 30 (the count asked is set back), and the drawing screen's Split cuts one sector by a line. **"splitting
  sectors into smaller sectors and completely customising sectors was possible through all the tools anyway or should
  be a new brush or button for breaking sectors down, we should try to make sure that battle map to war map scales and
  ratios all make sense unless otherwise specified"**: V034-PLAN.md 5.8 (the original's sectors broken into parts past
  30, a Break up button) and 5.9 (battle maps in proportion to their sectors).
- **The owner: "that rule should apply in general to single sector sea only accessible spaces, unless the rule ever
  needs disabling if units get made to resolve the issue such as more martian flying machines or lifting machines ...
  martian flying machines could get the option to carry units ... then they could carry a handler or digger
  construction unit"; "it could perhaps just not fire back while carrying those units"; "that limit could still exist if
  these new units arent enabled and or that limit is enabled"; "reuse the scaffolding from human blimps maybe"**: the
  rule is any sector no land border joins to the largest land (the original's Isle of Man, sector 5, among them);
  carrying flying machines are V034-PLAN.md 5.10, an option, with the island rule kept while it's off.
- **The owner: "we dont need the temp test mod I think I can delete that old folder now we have proper generation of
  warmaps sorted in engine"; "I will on the next commit delete the mods folder entry and maybe we can make a markdown for
  hosted mods made by users"**: agreed: nothing in the engine reads WoWEngine-Mods (HANDOFF.md says so); its world map
  plan lives on in V034-PLAN.md (Phase 3's real-world earth, the far future's world map). The owner deletes the folder;
  a list of hosted mods made by users fits 6.2 (a COMMUNITY-MODS.md, each a name, author, link and the build it needs).
- **The owner: "the ability to have a factions category for custom factions through the mods and more to make sure all
  factions can play all factions across all networks or substitute similar factions or something like that, a future
  system maybe"**: with 6.2 (F4, K2): a Factions category of mods; a network match checks both machines have each
  faction, and where one doesn't, a similar one stands in.
- **leans= never drawn from the seed** and only written when set, so every line plays as it did.

## Round 562

- **The owner: "At some point we need to run a multi agent semi informed review, where agents are given some
  understanding of the game and then allowed to try and play the game and try out all the new modes and options. From
  there they can make bug reports and suggestions for improvements, new modes or options for the project as a whole. I
  think after we are done with all of the phases we should do that, so plan that for the final phase."**: V034-PLAN.md
  8.1 is that review, at the end of Phase 8 once every other phase is done: agents given a short brief of the game
  (semi informed, not the code), each playing a share of the modes and options, reporting bugs, improvements and new
  modes or options in docs/review.
- **The owner: "Continue with the current phase work"**: round 562 is 5.5, a battle map as a game's opening.
- **An opening battle, not a new kind of game**: a war map game (random, Multiverse or custom) opens on one battle and
  its end goes back to the war map as any campaign battle's does, so everything after it is the campaign as it was.
  A random campaign's battle is made as a battle skirmish's in the sector (home attacked, or the front); a custom
  campaign's is fought with what its start file has in the sector, so the battle map editor makes its first level.
- **The owner: "also it seens the zip and the folder is now named _inmm instead of WoWEngine and its version
  number"**: make_release.py's loop over the two DLLs used the release's own variable for each DLL's name; fixed.
  **"both smack and inmm probably need swapping in accordingly alongside the exe when on a windows installed, not kept
  on non windows installs"**: already so: only the Windows release carries resources/original, and the launcher copies
  the exe and both DLLs into the game's folder before every start of the original (round 557).

## Round 561

- **The owner: "excellent work, repo updated, continue working through phase 5"**: round 561 is 5.6, the road,
  railway and bridge brushes (TASKLIST A6b), before 5.5.
- **The owner: "I mean like straight and curved line options for drawing roads or tracks by the way if not already
  obvious and various options around that if you already had some in mind"**: each line curves smoothly from the last
  piece's direction to the next point (a Hermite curve, its end turned as its start mirrored about the chord), or runs
  straight; Ctrl+L / Ctrl+K switches, [Editor] "Road brush curves" keeps it. The widths are options too.
- **The owner: "so they would also always be vector points so that you could easily make sure a train track goes a
  certain way you want it to and becomes part of the seed as always"**: a line is stored as its points, never as the
  paint it lays: the sector keeps the points (the save's PATH chunk), undo takes them back a point at a time, and a
  battle skirmish's seed line carries them (roads=), the ground laid again from them each time.
- **The picture is the map's own**: a straight stretch of the map's road or track picked up with Shift at its two
  ends; the brush maps each pixel of the band to that stretch by its distance along the line (repeating) and across
  it, so sleepers stay square to the track round a curve. Nothing is fetched or drawn new.
- **The owner: "I need you to try and make an actual train station building and implement the matter transfer
  station eventually as another default on toggle of wowengine/wowreviveds settings I hope"**: noted as TASKLIST A6c
  (a train station building) and A6d (the matter transfer station), each a default-on setting when it comes; not in
  this round.
- **The brushes' settings on the Editors list** (its own small menu, one row on the list): the list was full at
  640 x 480, so its help line became the list's tooltip.

## Round 560

- **The owner: "continue with 5.4 and U3"**: round 560 is 5.4 (Q2 the side swap's full swap, V5 the demo's own menu)
  and U3 (the Skirmish menus' earth beside the menu, as the earth editor's).
- **The owner: "if it isnt simple to integrate the community discord custom campaigns will just have to remain things
  people download and drop into the game accordingly if necessary to make it simpler but a live one would be cool in
  theory"**: 6.1 stays a live browse only if it can be done simply (a public index the game reads, no bot token
  shipped); otherwise custom campaigns stay downloads dropped into the Campaigns folder, as they are now.
- **The owner: "have the demo main menu on inactive periods with music as well default when the modern options are on
  but also something you can toggle off as always, the demos should show active battles if possible"**: [Modern] "Demo
  battle after" is 3 minutes by default with WoW Engine's options on (the original's preset 0, off); [Modern] "Demo
  battle music" (1) keeps the battle music playing in them; [Modern] "Demo battle quiet" (40 seconds) moves a battle
  where nothing has been hurt that long on to the next. All on the new Demo battles menu (Display Settings).
- **The owner: "and random procedural battles that is as well"**: with no lands= in "Demo battle settings" each demo's
  battle map is drawn from its seed: the original's or one made from the seed (with scenery, towns moved or new
  villages); the menu's Battle maps row fixes one.
- **The owner, of the Demo battles button: "it needs regular backing like the normal buttons ... not the bottom button
  with the corner edges"** and **"it doesnt need a slider like that other one, just the backing of a normal menu stack
  piece"**: the button is an ordinary item's plate (as Modern Gameplay's Computer player), no corners, no slider.
- **Side swap**: [Modern] "Side swap" is now 0 off, 1 H switches only whose side you order (as before), 2 the full
  swap: the computer takes the side you left on the war map (its AI.ojd sites that faction's, its plans begun again)
  and in a battle under way, and gives it back on the next H. Never in a network game. On the Computer player menu.

## Round 559

- **The owner: "start the menus ini system first, then 5.4 and then we try to finish up phase 5 and see what
  remains"**: round 559 is U2, the menus file; 5.4 next.
- **The owner: "I thought a lot of the mod system was already essentially built throughout the skirmish and campaign
  and seed system plus override system for all filetypes"**: it is; the menus' rows were the one part still in the
  code, and the file is that part.
- **The owner: "the menu layouts do still need constraining to pages according to resolution of course ... same
  limits apply unless the user overrides them I guess or moves things to sub menus"**: a laid-out menu taller than the
  lists' room (MenuRoom: Longer menu pages, [Menu pages] "Room" / "Menus file room") goes on pages; [Modern] "Menus
  file pages" = 0 is the override; an `add = ... | open <menu>` row is the sub menu.
- **The owner: "shouldn't the text all be text.ojd based? there should be enough space in them"** and **"and remain
  but I guess they can override too from the ini"**: the keys are TEXT.ojd string ids (the engine's own strings are
  TEXT.ojd's from 1400 on, written into the install's), a row with a value or a filled-in string found by its string;
  a caption in quotes in the file is the row's own text, the value kept after it.
- **The owner: "one of the menus in one of your screenshots was missing the top section of the menu layout"**: a
  layout's later pages carry the menu's heading too.
- **The owner (make_release.bat): "CMake isn't on the PATH ... instead of building as it did before"**: make_release.py
  looks for Visual Studio's own CMake (vswhere) and CMake's installer's folder before giving up.
- **The owner: "wasnt the other map more centred and spaced away from the menu in the middle? plus before or in the
  other display it was possible to double click the map etc to jump into the editor ... if we already have it I was
  thinking you just reuse it, no?"**: yes: the earth editor's preview (the menu moved aside, the earth in the room
  beside it, a double click into the drawing) is the one to reuse on the Skirmish menus; next round's (TASKLIST U3).
- **The owner: "plus if we build the new wowviewer which I think we half dont need as the game has it all already
  ... we can still make a new wowviewer which works like the old one, built it into wowrelay I think, moving wowrelay
  into wowtools or as wowviewer and we can make it mirror the old engine executable names and functionality a bit
  more with the window based viewer of assets and extraction capabilities, plus we can build in the ability to decode,
  re-encode and requantify etc as if I recall the custom and old c# implementation could re-encode the original files
  to make them smaller than the originals and better overall plus there were problems in files that remained to be
  fixed ... plus then we can allow for higher colour depth ... in the long run it can and should be able to do
  everything but I think some of this was already planned for later phases"**: noted under TASKLIST F5 (WoWTools).

- **The owner: "also could you note under sieve ideas a vector art dimension for the new potential sieve dimensions
  ... that would translate well into the system I think as well vector and images dimensions"**: noted in
  SIEVE-PROJECTS.md, "Sieve ideas", "Vector art and image dimensions". **And: "the vector art dimension can naturally
  translate to some extent into the 3D model dimension as shapes of equal proportions, the platonic solids and just
  shapes in general"**: noted there too, **"as well as the fractal dimension and all dimensions as per the cross
  dimensional filtering that sieve offers"** with it.

## Round 558

- **The owner: "I don't think we should keep the playlist in both resources and copy it to the main folder, that seems
  a bit redundant doesnt it, shouldnt we just create it instead in the installer as a fresh file"**, and **"may as
  well only do it if the music rip is successful as well"**: the install writes it (WritePlaylist), only the tracks on
  disk, none at all without music; the shipped copy is gone.
- **The owner: "I am also still not seeing smackw32 or _inmm in my locally installed version and packaged out/0.3.4
  build"**: only the workflow built them; make_release.py now builds them from WoWPatches on Windows when
  resources/original lacks them (the published zip had them), and refuses to make a release without them.
- **The owner: "it should always be 4 per disc trackwise but if thats how it works thats how it works, only the ripped
  tracks sounds like it could do different numbers which is cool in theory at least and maybe the code all becomes
  reusable amongst sieve/altengine/wowengine etc"**: the playlist lists the tracks found (four a disc on a good rip).
- **The owner: "we also still I believe need to make sure that the minimaps are shown on large screens for things like
  skirmish so players have something to look at when they are looking around the menus, something that changes as
  they change the settings, this should appear in all menus except for the main campaign original game start
  campaign menu first button etc ... I thought this was already done, maybe it partially is or is a toggle?"**: it is
  a toggle (round 510, [Modern] "Map preview", off by default) on the Skirmish and More choices pages only, at the 640 x
  480 margin's size. **The owner: "just make it an on by default I guess would be the simple solution"**: on by
  default (the Modern Gameplay pages are full; the ini and the Original preset turn it off).
- **The owner: "it should be on by default presuming the base wowengine extras have been enabled but again can be
  toggled off etc as per the all rules are settings and ini options type rules"**: on only with [Modern] "Modern
  options" on (whose switch sets it with the rest), its own key off as well.
- **The owner: "didnt we already have a more central one that linked to the editor and seed controls in a live way"**:
  the earth editor's (Skirmish, the Custom earth row; round 371, 452, 457): the same earth, made on its own thread
  (PumpEarthPreview), large and live with the seed and shape controls; the Skirmish menus' margin shows that earth
  small.
- **The owner: "it should be possible to remove menu options for the mods through an ini system and add them through
  the scripting system preferably, that way people can customise both the original and the mod releases as freely as
  they like ... comment them out in an ini and have menu options disappear or appear in the original wowengine as a
  user, just because why not and it showcases or demonstrates the modding system and scripting system for adding new
  ones, it can have a built in set of example files like all the other things"**: TASKLIST U2 (round 415's menus a mod
  lays out), taken up next. The owner: "it was essentially like all possible menu configs or layouts would become a part of the ini or a
  different ini file": every menu's layout written out in an ini of its own, the engine's own the default; **"like a
  WoWEngine.ini besides a WoWLauncher.ini for example"**: the game's menus in one file, the launcher's in another.

## Round 557

- **The owner on the release's resources folder: "at some point that and its language forks should become its own
  remote downloadable object ... I say leave it as it is for now, I guess one system to begin with is better but
  we'll make it flow later with full versions available as their own zips and eventually the whole state space and
  all git commits and flows or versions as a node graph or tree or whatever is best for displaying all the
  possibilities and crossovers that one could force to arise from that"**: resources stays as it is (the five
  TEXT-*.ojd for the launcher's Language row, the manuals, the original's files); later, content downloaded through
  the updater (C0b) with full versions still offered as their own zips, and the versions shown as a graph (C0c-C0d).
- **The owner: "doesnt the old exe need to be launched from the main folder as well?"**: yes: WoWRevived's DLLs find
  Human.cd, credits.png, their files and smackw32_original.dll beside the running executable, so it's copied into
  the game's folder and started there; starting it from resources\original would need the DLLs changed.
- **The owner: "it fails to find _inmm.dll for me when I try to launch original engine"**: the files were copied only
  when the Options row was switched to the original, never at a start; an ini that already chose it missed them. Now
  every start brings them up to date and checks them (the published Windows zip does carry all three).

## Round 556

- **The owner: "excellent work, repo updated, continue with phase 5"**: 5.3, each bot its own computer player.
- **An option, a battle skirmish's** (`bots=own`, More choices "Computer sides"), not a change to the default: without
  it one computer player commands every computer side as before, so every older line, record and seed plays as it
  did. It sits in the seed line, so a shared code or a network match brings it to every machine.
- **Each bot is the original's player in all but what it knows**: its own groups, its own sightings, holding the sector
  when it has buildings there; seeded with each other team's key building (its HQ, else its first construction) so it
  has bases to go for, and its attacks counted and chosen among the other teams' threats only (its own buildings it
  defends through the original's key-building branch). With the depths kept as they are, the original's waits for a
  lead before sending and the engine's sends at once.
- **The row only with more than two sides**, and at 640 x 480 it takes the strengths note's room (the page was full);
  the Sides row and the host's menu say "each bot its own".

## Round 555

- **The owner: "excellent work, repo updated, continue and as always make sure all the new options are thoroughly
  documents in the main readme section 15 and its settings easily accessible and customisable through the menus,
  such as setting up skirmishes with this many players or bots or network matches in advance, ie make sure we can
  host all possible variations etc"**: 5.2's network players, and every recent option on a menu.
- **A network skirmish is a Campaign kind** (Host Game's Campaign row: new campaign, civil war, custom campaigns,
  Skirmish), set up on the Skirmish menu itself rather than a copy of it, so every variation one player can set up
  (sides, bases, teams, forces, units, seeds typed or saved) can be hosted. The host makes it once (its war map and,
  for a battle, which side each war map object is on and where the bases stand) and sends it in the rules after a
  marker the ini overlay ignores; the joining player builds nothing from the seed, only reads the host's save.
- **The two players are sides 1 and 2; sides 3 and 4 are bots on both machines**: the computer player runs in step
  on each machine for the groups whose side is 2 or 3 only (its orders aren't either player's, so they aren't
  commands). The end is decided the same on both machines when no more than one team is left.
- **The sides follow the save's numbering**: the save writes each sector's lists in turn, so the objects' numbers
  change when the game is read again; the host sends the sides by the numbers the read game will have.
- **Effects in the order made** (the step's fix): smoke and sparks are the view's and exist only where each player can
  see, so the shells and blasts can't take their order from the effects' slots.
- **Round 551's options on menus**: Display Settings (they're how battles are shown), and the other sides' colours
  under Colours, More colours, so the Colours page still fits at 640 x 480.

## Round 554

- **The owner: "excellent work, repo updated, continue with the skirmishes having more complicated multiplayer
  maps"**: 5.2, the skirmish with several bases the owner asked for in round 453 ("the dual fortress version of
  skirmish ... two or more defending bases as per players or bots up to 4 on battlemap"), on round 552-553's sides
  and teams.
- **bases= in the seed line**: 0 (the original's one base, not written) or 2-4, a battle's only; the sides raised to
  at least as many. Side 0 the player's, 1-3 the computer's, every side a base (the faction's site plan for the
  sector, at the line's base= level) and an army (the attackers' budget, attack=, drawn on the war map in the
  sector as the stacked forces are, from its own stream "side-N"; the player's from the defending units' list, the
  computer's from the attacking units' list). With no attacker coming in, garrison= and the attack's way in (from=)
  don't apply. The computer's sides share the sector's room for war map objects (15, the original's) dealt out
  evenly; each object then stands for more units, as stacked forces do.
- **Where the bases stand**: a grid of places 160 world units apart, kept 320 in from the edges, where the player
  faction's command post stands on its own ground (the war map's SiteRoom: land, not too steep, nothing too near);
  of those the two farthest apart, then each next the one farthest from those taken (so on a map with sea, the
  bases spread along the land). Which side has which spot is the seed's (stream "bases"). With too few places the
  map's quarters stand in. Each plan is moved so its middle is on the spot and drawn together to under half the
  nearest two spots' distance (30-100% of its spread), every piece then fitted to its ground there. Measured on
  sector 11 (seed 4F2A-91C3-0004-1): 259 places; two fortresses of 80 and 65 buildings at opposite corners; four of
  83, 78, 73 and 73, the computer's in the land's three far corners and middle.
- **On the battle map**: each war map object made for a side is that side's (WarMap::SkirmishSideOf, by its table
  ref), and its units are deployed round their own base (BattleGroup::startX/startY, before the list's way in).
  teams= as round 553 (allies' fog, end, minimap).
- **A fix found on the way**: FitSite (round 511, a moved home's pieces on the nearest ground they fit) took the
  battle map's width as 16.16 (`WorldWidth() >> 16`, always 0 there), so every ring of places round a site was "off
  the map" and only the site itself was ever tried. Now the battle map's own measure (world units across, the rows'
  length down, as the deployment takes it). The configuration cases and seeds all still agree.
- **The menu**: one row on the More choices page, "Sides: ...", stepping through set layouts (2 sides; 3 or 4
  attacking, each against each or with an ally; a base each for 2, 3 or 4, with their teams), so the page keeps to
  640 x 480. The sides are numbered from the player's (1): "4, a base each, 1+3 v 2+4". Five languages.
- **Measured** (the arena, both sides the AI, 6000 ticks): every bases= battle still undecided at 6000, the AI
  holding its bases rather than going out to take another's: bases=2 131 to 158 units; bases=3 100 to 281;
  bases=3 teams=011 72 to 308; bases=4 73 to 309; bases=4 teams=0101 82 to 358; bases=2 with outposts (base=0)
  52 to 61. The computer's sides are still one AI; going out to attack another base by side is 5.3's bots.

## Round 553

- **The owner: "excellent work, repo updated, continue with phase 5"**: 5.1's second step, teams and the player's
  allies, the step round 552 named next ("each side's fog, minimap colour and end, the player's allies").
- **A team per side**: `Setup::teams[4]`, one number per side (0 the player's, 1-3 the computer's), each side its
  own team unless the line says otherwise. `Hostile` is now "a different team" (`TeamOf`), so with no `teams=` it's
  exactly round 552's "a different side", and with two sides the old `players !=`. The line's `teams=` is a digit
  per side, the player's first; it's taken only when the player's side and the first computer side differ (the
  player can't be on the invaders' main army's team: the battle would have no enemy and no end), otherwise logged
  as not taken and the sides stay apart. A side with no name of its own after a team change is numbered on (4+).
- **Allies, everywhere the player's side was asked**: a computer side on the player's team is the player's ally
  (`Allied`, never in a network game, where the other machine's units aren't the computer's). Its units are never
  fogged and reveal the fog like the player's own (the player sees what the ally sees, as in most games with
  allies); the battle ends counting them with the player's (an ally standing keeps the battle going, the player's
  side wins when no enemy is left); and what an ally's units are shot by isn't reported to the AI as its own
  threat list (the one computer AI runs every computer side, ally or not, so an ally's sightings would have told
  the enemy where the player's side is). The ally is still ordered by the computer's AI: the player doesn't
  command it.
- **Minimap colours**: an ally light blue (0x60A0FF), a third side magenta (0xFF40FF), a fourth cyan (0x40FFFF), so
  the sides stay apart on the small map whatever the colour wheel turns them. They're drawn as they are: the
  original's minimap colours go through its 16-bit packing, which turned cyan white and the ally's blue a green
  cyan, so the added sides' dots skip it (the player's and enemy's are unchanged, as the original drew them).
- **Measured** (seed 4F2A-91C3-0004-1, the player defending, the arena to 2400 ticks unless decided): sides=2
  123 of the player's units to 15; sides=3 155 to 7 (to 3600, still undecided, 141 to 2); sides=3 teams=010 decided
  at 2245, 179 to 15 (the ally side and the player against one side); sides=4 teams=0101 decided at 3100, 206 to 1.
  Records, seeds and configuration cases all agree.

## Round 552

- **The owner: "excellent work, repo updated, continue"**: Phase 5, 5.1, up to four sides on a battle map. Four
  sides reach into everything (whose units, whose orders, whose fog, whose AI, whose base, the war map's two lists),
  so it's built in steps, each one playable and each keeping every two-sided battle as it was.
- **The step this round, a side as a number**: a war map object (BattleGroup) has a side on the battle map, 0-3
  (`Side()`: its own, or by its list, 0 the player's and 1 the other's as before), and each battle unit carries its
  group's. Who's at war is `Hostile`: the player's side and the computer's always (`players`, as before), and among
  more than two sides, any two different ones. With two sides `Hostile` is exactly the old `players !=`, so nothing
  of a two-sided battle moves (the records, the seed sweep and the configuration cases agree). The places that ask
  "friend or foe" asked it as `players ==` / `!=` between two units: a unit's look round for a target, a group
  answering an attacker, the AI's task (move to a friend, attack a foe), the friendly vehicles' spacing, the hit
  sound, the editor's joining a group; those now ask `Hostile`. Who orders a unit (the player or the computer) is
  still `players`: every computer side is the one computer player's for now, its AI running all their groups (each
  side its own AI is 5.3's bots).
- **Played in a battle skirmish with `sides=3` or `4`** (in the seed line, 2-4, written only past 2): the computer's
  attacking unit objects (those that came from a sector) are dealt out in turn among sides 1 to sides-1. A base of
  the computer's isn't split (a side's own base is 5.2, "skirmishes with two to four bases"), so with the player
  attacking a computer base the line plays as two sides. Each added side comes in by another of the sector's entry
  points than the first side's (`deploy::EntriesInto`, the original's entry table), kept on the group as `enterFrom`
  so the war map's `previous` (its retreat) isn't touched.
- **Their colours**: a third or fourth side's units turned round the colour wheel on top of their faction's (the
  civil war's way of telling two sides apart): `[Colours] "Hue third side"` 120 and `"Hue fourth side"` 240.
- **Measured** (seed 4F2A-91C3-0004-1, medium, the player defending, the arena to tick 2400): two sides left the
  player 123 units and the attackers 15; three sides left the player 155 and the attackers 7, the two computer sides
  having fought each other on the way in.
- **Next for 5.1**: each side's own fog and minimap colour, the end of a battle by side (one side gone while the others
  fight on), the player's allies (a side on the player's team), then 5.2's bases per side.

## Round 551

- **The owner: "excellent work, repo updated, continue with phase 4"**: Phase 4's last item, 4.4, the demo battles
  and replays in watching.
- **Watch in 3D is an option, off by default**: `[Modern] "Watch in 3D"` 0 never, 1 the demo battles, 2 the replays,
  3 both (everything new an option). The battle opens in the 3D view from above (Shift+F8's), running, with watching
  on (C): the same camera that follows the fighting; Escape or F8 back to the battle's own view. The front end decides
  (a demo battle, or a replay file given), the battle map only starts it once (walk.watchStarted), never in a match.
- **The owner, mid-round: "can use the time progression clock from the warmap in the battlemap for the replay system
  I don't see why not, just make sure left and right click cancel time just like the regular warmap when in the video
  playback system I think"**: a replay has the war map's own speed slider (GType 0x97, hu_speed / ma_speed, its 11
  positions), drawn at the top right of the battle's panels, set by a press on it (the war map's Scrollbar sum, its
  margins) or by the digits 1-9 and 0 as the war map's are. Position n is n battle ticks an update (1 the battle's own,
  10 the fastest); the war map's 0 (stopped) isn't one, since cancelling a replay's time means its own speed, not a
  stop: a press of either button anywhere else sets it back to 1 (the war map's clicks stop its clock). The ticks are
  the same ticks the record's checksums are taken at, so a fast replay still agrees with its record (checked at 4 and
  5). Only in a replay; `[Modern] "Replay clock"` (on) turns it off.
- **The owner, on the first picture: "the top right graphic doesnt look right without the rest of the top right hud
  section graphics, it is just a slider without the rest of what it is part of as a graphic, as a heads up, so it
  needs the full clock and or earth display to look correct"**: the whole war map calendar is drawn (WarMap::
  DrawCalendar's pieces: GType 0x93 the backing; the Human clock face, am / pm, month, day and year wheels, pendulum
  and twirl; the Martian globe, the days gone by and the goo), at the war map's place (4 in from the top right) with
  the slider where the war map has it on it. Its time is the battle's: the war map's date and hour as the battle
  began (Setup.date, Setup.hours), on by the battle's own minutes; the wheels sit on their places (a replay jumps, so
  they aren't turned to them), and the pendulum or the goo goes faster with the speed. A press on the rest of the
  calendar is taken by it (nothing under it clicked) and, being a press off the slider, sets the speed back to 1.
- **The owner: "and maybe we could have the ability to turn off HUDs during playbacks and or in general/both"**: both.
  F9 hides or shows the battle's HUD (the group icons, the minimap, the replay clock: what the battle draws as its
  panels) in any battle, in the battle's own view and in 3D; what's hidden takes no clicks (the group icons and the
  minimap aren't there to hit). The popup menu, the Build List, the information pages and the end box still come up:
  they're asked for. `[Modern] "Hide the HUD"`: 0 never (the default), 1 hidden from the start in the replays and demo
  battles, 2 in every battle. F9 was free in the battle (the editors' Ctrl+F9 is Ctrl's).

## Round 550

- **The owner: "excellent work, repo updated, continue"**: the last part of 4.3, the right button's menu in the 3D
  view, with riding (the owner, round 549: "I guess you can right click menu as units as well so as a constructor you
  could right click build and place from first person").
- **The right button's menu is the battle's own, opened where the mouse is on the 3D view**: the battle is told the
  ground (or unit) under the mouse, as a left click is, so the menu is about what's there and the selection; but the
  menu is a panel, so it's laid out at the mouse's place on the screen, and while it (or the Build List under the
  mouse, an information page or the end box) is up, the mouse is the panels' as it is, not made the ground's. The
  placement tool follows the ground point under the mouse; its outline is drawn on the 3D ground as a footprint
  (green, red), not the battle's 2D hologram.
- **Riding, the sight places**: the right button's menu is about the ridden unit (it's made the selection), and the
  placement tool's point is the ground under the sight, so turning the unit aims the building; a click puts it there.
  Buildings and gun emplacements aren't ridden (a click had picked one: the Command Post's gun).
- **The 3D view's picks use the camera as it is now**, not the one last drawn: riding, the camera moves with the
  unit between the frames drawn, and the sight's ground point was taken through the old camera. The sight's point for
  placing is the ground's only (a unit near the sight no longer takes it).
- **The mirroring taken out** (the owner, seeing the Command Post: "I am also seeing two instances of the human hq in
  one location which is rendering incorrectly in your screenshots", then "turn off the mirroring altogether", "that is
  the problem, get rid of the mirroring as well in general"): it was round 548's mirrored backs. The Command Post is
  one unit (type 58: the bunker Cp_bunk.iob, its tower, its tin hut and four sandbag corners, all drawn by the
  battle as the original draws them); mirrored front to back, its bunker's roof stood in front of the bunker as a
  second roof, the hut doubled and the sandbag corners closed into squares. Mirroring is only right for buildings the
  same front and back, so it's gone, with its option ([Modern] "Walk about backs") and the closing walls: buildings
  are their picture's own faces, open behind, until a texture pack's model closes them (MODELS.md).

## Round 549

- **The owner: "work through as much of phase 4 and what remains in general next as we push through the remaining
  phases"**: this round, riding a unit (4.6, the last of Phase 4 not started) and the panels in the 3D view (4.3).
  Phase 4 now stands at: 4.1, 4.2, 4.5, 4.6 done; 4.3 and 4.4 each with one part left (the right button's menu in the
  3D view; the demo battles and replays in watching). Next: Phase 5, with those two kept open.
- **Riding is the battle's own orders, not a new way of driving**: R puts the view in a unit (the first selected of
  your own, else the one in the middle of the view). The arrows give the unit the orders the battle already has: on,
  a move order a little ahead the way the view faces, re-given while the key is held; back, a halt; left and right
  turn the view and the next move order follows it; Space fires at what's in the middle of the view (an attack order
  on an enemy, else fire at the ground there). So the unit drives as the game moves it, by its own route finder, and
  a network game or a record sees only orders (the lockstep and the records are untouched). The eye sits on top of
  the unit's model; the unit itself isn't drawn, so it doesn't fill the view.
- **The Martian HUD found and used** (the owner, round 456: "I think the game files have a martian hud that got used
  on the ps1 but are in the pc files and werent used"): HUD-UL, HUD-UM, HUD-UR, HUD-BL, HUD-BM and HUD-BR.SPR in
  Dat.wow (graphics 0x62-0x67, palette 5) are green curved frame pieces nothing in the PC game draws. Riding a
  Martian, they frame the view: the three top pieces at the top corners and middle, the three bottom ones at the
  bottom; the unit's health bar under the middle. A Human machine rides with no frame (none was found for them).
- **The HUD's arrangements** (the owner, seeing it: "something I notice is that the corners are different as are the
  two mid way part ones, almost as if the first person hud could have multiple arrangements and directions of the
  four corner pieces as all four look different"): the four corners are two pairs, the long sweeps (HUD-UL, HUD-BR,
  each other's half turned round) and the hooks (HUD-UR, HUD-BL). Then the owner: "for the hud variations you should
  use the same corner piece as all four corners for four possible main variants as they are all unique so they
  mirror to some extent but there are more possible variants such as rotation". So nine layouts: 0 each piece where
  its name puts it; 1-4 one corner piece (UL, UR, BL, BR) mirrored into all four corners; 5-8 the same, each piece
  turned a quarter across its corner's diagonal (its long side down the screen's side). H goes through them while
  riding; [Modern] "Martian HUD layout" is the one to start with. "There should be enough to go around and mix and
  match for the various different modes / views": the layouts are kept as numbers so each mode can take its own
  later. Which way the PlayStation game laid them isn't known here, so none is called the right one.
  Seeing them, the owner: "the first four look good" (one piece mirrored into all four corners); the turned ones
  (5-8) are kept as options, not the default.
- **The HUD's middle pieces as the sight** (the owner: "could also maybe duplicate the ones in the middle of the
  screen as cursors at the centre by doubling them"): taken as both readings: the top middle piece copied above the
  middle of the view and the bottom one below it, at their own size (1) or doubled (2); 0 keeps the small cross. G
  goes through them; [Modern] "Martian HUD sight" (1 by default). Then the owner: "you also have the reticle ones the
  wrong way around at the centre of the screen": swapped, the bottom piece (its arch) above the middle and the top
  piece (its bowl) below, so together they close into a ring round the centre.
- **Humans ride with the small cross** (the owner: "except for humans which dont need reticles realistically I think
  anyway or maybe a basic plus like you put in some of the screenshots temporarily, we have yet to see how human
  units control but it will work out"): a Human machine has no frame and keeps the plain cross.
- **The right button's menu while riding is next** (the owner: "I guess you can right click menu as units as well so
  as a constructor you could right click build and place from first person"): it goes with 4.3's last part (the right
  button's menu in the 3D view): riding, the right button opens the unit's menu and a building is placed where the
  sight is. Not this round.
- **First and third person a toggle; flying machines ridden as the game flies them** (the owner: "maybe we could
  make it possible to actually fly the martian flying machines and aim / shoot the heatray from it etc first and
  third person vehicle controls I think should be another toggle option"): [Modern] "Ride view" 0 first person, 1
  third person (behind and above the unit, the unit seen, looking down on it a little; Page Up / Down nearer and
  farther), V switching while riding. A flying machine is ridden like any unit: the view at its height in the air,
  Up flies it on where you look, Left / Right turn it, Space fires its heat ray at what's in the sight. Its height
  stays the game's own (the battle's simulation keeps it, so network games and records stay the same); flying it
  higher and lower by hand would be a change to the battle itself, noted for later as its own option.
- **The panels over the running 3D view; the minimap moves the 3D camera**: with the battle running in the 3D view,
  the group icons and the minimap are drawn over it as in the battle (the same LayPanels). A click on a group icon
  goes to the battle as it would there; a click on the minimap moves the 3D view's camera to that place (from above,
  the point it turns round; walking, where you stand), not the hidden 2D view only. Not while riding: the view is
  the unit's then, and the frame is the HUD.

## Round 548

- **The owner: "work through as much of phase 4 and what remains in general next as we push through the remaining
  phases"**: Phase 4 in order of what it stands on. Done this round: the backs (4.5), the level viewer's checklist
  (4.2), the battle running in the 3D view with clicks that select and order (4.3's first part), watching (4.4's
  camera); 4.1 counted done (Walk about is that view: an option, off by default, the battle paused, a free camera,
  the buildings in 3D, F8 straight back). Next: riding a unit (4.6), then Phase 5.
- **The backs mirrored, not walled, by default**: two ways were tried on the battle's buildings seen from behind.
  Mirroring each face the picture holds front to back about the building's middle closes nearly every building
  well (the HQ's tower textured all round, the dome whole). Walls dropped from the open edges to the ground close a
  plain box's sides, but an overhanging roof's edges drop walls outside what's under them (the tower became a grey
  column), so they're the option 2, off by default. Both are behind the picture's own faces where they meet.
- **The ground isn't lit again from its slopes and the trees stay pictures facing you** (both were on the list
  after round 547): the ground's colours are the battle's own drawing of it, already lit by the game from its
  slopes, so lighting it again would double the shading; a tree as two crossed pictures looks worse than one turned
  to face you (it shows its edges and its seam), so the trees stay as they are until they have models (a texture
  pack's OBJ for a tree's IOB already works, MODELS.md).
- **Clicks in the 3D view go to the battle's own handling**: the ground (or the unit) under the mouse is found
  (along the ray from the eye, or a unit within its size on the screen), the battle's view scrolled to it as a button
  is pressed, and the click given to the battle as if made there; so selecting, boxes and move orders are the
  game's own. The right button's menu and the panels aren't drawn in the 3D view yet, so the right button does
  nothing there; that and the panels are next for 4.3. Clicks only while the battle runs (P): paused, the view is
  a look, as before.
- **See-through effects**: the battle draws its bursts and smoke at 50% (the blitter's halving). The 3D view draws
  them last, half over what's there, their depth not kept (core/Raster3D: Texture::half).

## After round 547

- **The owner: "we should also at some point make sure we have a road drawing and train track drawing brush in the
  battle map editor, so that people can freely draw roads and tracks in a modular manner, as well as bridges and the
  like if we dont already have a straightforward system for these"**: planned (TASKLIST.md A6b). What there is now:
  the clone brush (Shift+C picks up the ground under the mouse, C lays it down, round 409) can carry a road or a
  track from the map's own painting, but there's no brush that draws one along a line; bridges (scenery types 445
  Country, 446 City, 447 Railway, one WOF part each laid in segments, BATTLEMAP.md "Bridges") can be dragged in the
  editor but not added from nothing; the Railway Platform (59) is left out of the editor's lists, as the original
  crashes on it. The plan: a road brush and a track brush that draw along the mouse's path from modular pieces of
  the original's own painted roads and rails (straights, bends, crossings and ends cut from the maps' ground, laid
  turned to the path and joined at their ends), kept with the sector and undone with Ctrl+Z as the other brushes;
  and a bridge tool that lays a Country, City or Railway bridge across water between two clicks (its segments
  counted as the game counts them), joined to a road or track that reaches it.
- **The owner: "yes fit it in as you go where makes the most sense"**: placed as V034-PLAN.md 5.6, in Phase 5 beside
  5.5 (a battle map crafted as a game's starting level), since the brushes are the tools for crafting one.

## Round 547

- **The owner: "the backs being missing is better than them being rendered as flat images when in 3D mode
  otherwise, make sure the transition is all seamless between walking, rotate and original view modes"**: the
  buildings are their IOB meshes in Walk about now, their backs left open (not filled), and every change of view
  glides: F8 starts from exactly the battle's own view (its angle, the game's straight-down projection as a narrow
  lens far off, its zoom) and eases into the view from above; V eases down to the ground and back up; Home eases back
  to the game's angle; F8 or Escape eases back into the battle's view and scrolls the battle to the point you were
  looking at. A glide is 18 updates, eased in and out, the turn the short way round, the lens and the size blended so
  the picture doesn't jump. "Walk about drawing" 3 (the default) is this; 2 keeps round 546's (units only).
- **The owner: "I think it should make for a better base representation at least and it is just for test viewing
  and we can also later implement an IOB OBJ replacement system so that we can eventually try to build out 3D models
  either from the BSP data or from scratch if necessary"**, then mid-round: **"if we make overridding IOBS with OBJS
  easy as the OBJ format is already supported for WOF replacements it should be simple, it will mean we can make and
  map proper models out of the BSP and textures that do exist / it should look much better this way, so yes to that
  all for this round"**: done this round. A building's OBJ (or glTF) beside its picture in a texture pack, named as
  the building (`human/buildings/BC_MAIN.obj`), replaces its fitted mesh in Walk about. It's the same reader as the
  units' (core/ObjModel), but a building has no pieces to keep: the whole file is the building, in world units, y up,
  from the ground point the game stands it on, its texture places across the building's own picture (or the pack's
  PNG of it). Faces are lit from their own slopes by the battle's sun. Checked with every exported building made 1.6
  times as tall: all 47 in a battle came from the pack and stood taller.
- **The owner: "I suppose that also mean the file dumping routines should dump the ISB OBJ references as well
  then"**: `wowdump --obj` writes every building whose points fit its picture (268 of 349) as `<name>.obj` and
  `<name>.mtl` (`map_Kd <name>.png`, the picture as `--textures` writes it) beside the units' OBJs: one point and
  one texture place each of the model's points, a triangle each patch, in the placement the engine uses, so an
  exported file dropped in a pack draws the same. `--objcheck` reads them back (all 268 the same); `--models` notes
  each building's fit. WoWViewer's C# ToObj writes the raw points (the model's own axes and scale, no texture);
  the engine's export is the fitted one, in the battle's space.
- **How it fits** (core/IobMesh): each patch's box in the picture gives an affine map of the points (least squares,
  then refined on the patches' edges); that map is the game's own view (x, 0.707 y - 0.691 height) after a turn and
  a scale, solved by a polar decomposition with the mirror along the view picked by the model's own height axis
  being upright; the lowest point is put on the ground. A model fits if its patches land within 6 pixels (rms):
  trees and the red weed (two-patch cards) and some of Parliament's and the Abbey's parts don't, and stay pictures.
- **On the transitions**: the exit's point of return is the pose being looked at, not the last frame drawn, so it's
  right even when no frame has been drawn (found in testing: it came back to 0,0).

## After round 546

- **The owner: "I wonder if there is any way to make it look better? Also does that mean the first person walk
  around mode will look better now there is a proper 3D renderer, the units should be capable of looking good, just
  not the buildings I believe"**: yes: walking (F8) and the view from above (Shift+F8) are one renderer, so on foot
  the ground is smooth and the units are their models too (round 546's walking picture). The buildings and scenery are
  still the game's pictures standing upright. Ways to make it look better, in order of what they give: the buildings
  as models (below); the ground lit by the sun from its own slopes rather than its painted colours alone; distance
  haze; a flat water surface; the trees as crossed pictures (seen from any side); the drawing on the graphics card
  (faster, sharper, any size), left for when the battle runs in the 3D view (4.3).
- **The owner: "at some point I had data coming out the C# version of WoWViewer which made obj forms of the BSP models
  and they looked like they could map to real space, maybe you can look at that as well?"**: looked at
  (WoWViewer/IOBDecoder.cs ToObj) and confirmed on the game's own files (tools/iob_fit.py): the IOB's points are a
  real 3D mesh, and each patch of the pre-drawn picture is one triangle of it (the patch's three "normal" indices name
  its points). One affine map of the points lands every patch where it's drawn (to 1-3 pixels for most buildings),
  and that map is the battle map's own view (screen x = x, y = 0.707 y - 0.691 height) after a rotation and a scale,
  so each building maps to real space. The picture can't tell the model from its mirror along the view; the
  models' own y axis is their height, which picks the right one (upright in every case tried: the factory, a
  Martian silo, a cottage, a church, a castle, the dock crane). Seen from the game's angle the rebuilt mesh is
  exactly the picture; turned, it's a solid building.
- **What that leaves for making them clean** (round 544's plan, now with the mesh in hand): only the faces the
  original camera saw have a picture (the backs are missing: to be filled, mirrored where the model is symmetric,
  else closed with the nearest face's colours); faces seen nearly edge-on smear when turned (their texels stretched:
  to be taken from a mirrored face where there is one); the flat-lit buildings' points are coarse (whole numbers a
  few units across), so they fit less closely (a church or castle 3-6 pixels) and want each axis scaled on its own.

## Round 546

- **The owner: "excellent work, repo updated, continue"** (after round 545's 3D drawing): so the next step as planned,
  the units as their own WOF models in it. Each unit's model parts (shadows left out) give their faces as the battle
  poses them (WofInstance::Faces: the same pieces, depth order, variants and lighting as Draw, the faces not culled so
  both sides are drawn), and the 3D renderer reads each face's 8-bit atlas through the very shade table the battle
  draws it with (ShadeFor, shared with DrawLand, so a side's hue turn carries over). So the models' colours and light
  are the original's, only smoothed: the texels sampled bilinearly inside the face's own texels (no neighbour's
  bleeding in), the light blended between the table's levels rather than stepped.
- **Its own value of the setting, 2 by default**: [Modern] "Walk about drawing" 2 the models, 1 the pictures (round
  545), 0 the cut-outs. Walk about itself stays off by default, so the original is untouched.
- **The cost**: about 0.13 s a new picture (0.10 s with pictures alone), drawn only when the camera moves.
- **Next**: the buildings and scenery (IOB) as models made clean, as round 544 decided.

## Round 545

- **The owner: "excellent work, repo updated, continue"**, after round 544's view from above and the owner's "just in
  your screenshots it look very jagged is all": so this round is the true 3D renderer for Walk about
  (src/core/Raster3D: triangles, a depth buffer, smooth texture sampling, drawn at twice the size and averaged down).
  The ground is a mesh from its heights (a corner every 16 world units, painted with the captured ground); each
  standing thing (each unit and prop, captured alone, its shadow left out) is a picture standing upright and turning
  to face the camera. No edge is jagged, on foot or from above.
- **Faced to the camera, not cut into columns**: a picture that turns with you never thins to a stick from the side;
  it always shows the game's own face, which is honest until the models come (the units next as their WOF meshes, the
  buildings after as their IOB models made clean, as round 544 decided).
- **Its own setting, [Modern] "Walk about drawing", 1 by default**: Walk about itself stays off by default, so the
  original is untouched; with it on the new drawing is the one to see, and 0 keeps rounds 326-544's cut-outs.
- **The cost**: a fresh picture takes about 0.1 s in software at any size measured (640 x 480 and 1280 x 960, headless);
  it's drawn only when the camera moves (the last picture kept by the camera's place), and the battle is paused, so
  it's fine for looking round. Faster drawing (the GPU) is left for when the battle runs in it (4.3).

## Round 544

- **The owner: "I think it really just needs pan with a key combo to rotate maybe or something like that"**: the
  view from above in Walk about (Shift+F8, or V while walking): pan with the arrows, turn with Ctrl+Left / Right (or Q
  / E), tilt with Ctrl+Up / Down, closer with + / - or the wheel. Walk about's own renderer, so it's cheap and needs
  nothing new to draw; the battle paused, as Walk about is.
- **Shift+F8, not Ctrl+F8**: Ctrl+F8 is the editors' switch (the TEXT editor) and the battle map editor is one of them.
- **Fixed on the way, for walking too**: a standing thing's columns each on their own foot (touching things had
  stood together on their lowest line: a base's trees floating, the HQ far off); nearer things' rows kept from the
  ground behind; the rays from above stepped finely enough not to miss a 2-unit cell.
- **Turned, the pictures thin**: the honest limit of cut-outs, and why the buildings as models (the IOBs' points made
  into faces) stay Phase 4's next step.
- **The owner, on that next step: "due to the way the bsp graphics are made they look terrible and jagged pieces all
  over the place, but I believe you could make it render properly still I think"**: so the buildings as models are
  to be made clean, not drawn raw: their faces joined and both sides drawn, the gaps filled and mirrored where the
  model is symmetric, each face textured from the building's own picture as the original's angle sees it, so from
  that angle it's exactly the original and from others as near as can be.
- **The owner, on round 544's pictures: "just in your screenshots it look very jagged is all"**: agreed: the view
  from above is Walk about's cut-outs (one-pixel columns of the game's own pictures) cast a screen column at a time
  over a 2-unit grid, unfiltered; no tuning makes that clean. Shipped as it is (an option: the pan and turn the owner
  asked for), and the next step is a true 3D renderer for it: triangles with a depth buffer, the ground smooth from
  its heights and colours, the units their own WOF models, the buildings their IOB models made clean.

## After round 543

- **The owner: "repo updated and should all be in sync now but check it over anyway"**: checked: origin/main's
  files are this branch's (only seven tool scripts' executable bits and two stray `__pycache__` files differ).
- **The owner: "part of the 3D should be done in some respects it was just the BSP rendering to models or trying
  to"**: agreed: the units are 3D models already, and Walk about is a 3D free camera; what's missing is the
  buildings (IOB) as meshes. Phase 4 begins there (V034-PLAN.md Phase 4's note).

## Round 543

- **The owner: "ok phase 3 it is finish and wrap up phase 3 if you can"**: Phase 3 ends as each phase does: full.sh,
  the five languages at 640 x 480 (a made earth painted from its relief beside the borrowed map, Humans and
  Martians, and the Earth editor), the docs. 3.5 ticked: the engine reads whatever a file gives (heights, depths,
  lakes, borders, any region at any scale); the files themselves are data a player or mod supplies (nothing
  fetched), the larger British Isles is TASKLIST G5.
- **Screenshot scripts wait on real time too (`sleep:n`)**: an earth is made on its own thread, so `wait:n` (n
  updates, as fast as the machine runs them headless) ran past it and caught "Making the earth...". A test tool
  only; the game is unchanged.
- **What the five languages showed, fixed**: the Battle maps row too wide at 640 x 480 in four languages (shorter
  label and a shorter word for experimental: still a trial, still said on the row); "Îles" drawn as "les" (the
  font has no Î; French leaves capitals unaccented often enough: "Iles"). The war maps, made and borrowed, each
  side, alike in every language.
- **Next: Phase 4** (3D, the camera and the cinema), as V034-PLAN.md orders it.

## Round 542

- **The owner: "ok phase 3 it is finish and wrap up phase 3 if you can"**: 3.5's last named step, "real lakes, the
  sectors following real borders or counties if a file gives them", is this round.
- **Lakes and borders as files beside the heights, the same kind (ESRI ASCII grid)**: `<name>.water.asc` and
  `<name>.regions.asc`, laid through the same projection (warmap::ProjectLayers, each pixel the value of the cell it
  falls in: no blending of region numbers). The same reader, the same folder, the same rule: nothing fetched, both
  optional, a file of the wrong size ignored. Why not shapes (shapefiles, GeoJSON): a grid is what the heights
  already are, any GIS tool exports one, and the engine reads it already.
- **Water by the file whatever its height**: real lakes sit above the sea (Loch Ness, Windermere), so the height
  alone can't say they're water. A lake of 20 pixels and more is kept as a painted lake is (round 451); smaller
  water in the file still marks its pixels, a made hollow's fill doesn't drown it.
- **Regions merged to the count, never split**: a sector is a whole region or several whole ones; smallest first
  into the neighbour with the longest shared border (so a county joins the county it lies along, not across a
  corner), islands to the nearest middle. Sectors asked for beyond the regions' count are not made up: the earth has
  as many sectors as regions (and any island no region reaches keeps its own). Sector points at the land nearest each sector's middle, so the war map's counters sit
  inside their county.

## Round 541

- **The owner: "ok phase 3 it is finish and wrap up phase 3 if you can"**: three rounds: 541 the rest of 3.4, 542
  3.5 (real lakes, real borders), 543 the phase's checks (full.sh, the five languages at 640 x 480, the docs).
- **Houses along roads and street lamps from the seed, as the original's: new villages copied (lands=4)**: the
  original's painting is the only road the battle maps have (round 539), so new villages are the original's own,
  copied whole (TownMove's copy: the square's painting through the drape's shift, its heights through MovedOriginal,
  its scenery added after the list's own, whatever stood where it goes given room). Half as many as the towns that
  could move (newTowns 50), villages of two built things or more first. A new choice, not a change to lands=3: its
  plans come out the same (the copies are planned after the moves, the seed's stream the same).
- **Not drawn: found and fixed**: sector 8's lands=4 showed a black square, a copied village on the original's crag
  (round 540's kept high ground), the two fixed grounds meeting in a cliff over 127 rows a half cell, which WriteCls
  leaves out. Towns now stay off the original's high ground (its top 12%, as KeepHighlands keeps, 3 cells round), and
  landmaker::FitDrawable lowers the highest corner of any cell spanning over 120 rows (after LimitSlopes, before
  JoinLand). The survey's new count (cells too steep to draw) found more: sector 29's original high ground by a lake
  the original holds above the sea (heights 30-80) and the made map at 0 (KeepHighlands now capped by the banks' 3 +
  5 a vertex from the water, as EaseShores), and a few of the original's own sheer crags (sectors 10, 16). Zero on all
  30 sectors on lands=1-4 after. The flat-map case (the high line on the commonest height) fixed by its test.
- **Roads between towns**: the original's country roads are its painting and stay where it drew them; a road made to
  join moved or new villages needs a road brush of the original's (TASKLIST M1 with the biomes), noted for later.
- **Checked**: lands=4's six arena seeds as the original's; reach as round 540's or better.

## Round 540

- **The owner: "should the white not be mountains in the top left of that map or was it not an original map?"**: it
  was sector 4 made (lands=2 and 3). The original draws pale rock and crags on a ridge in that corner; the made maps
  drape the original's painting where it drew it (round 535) over the seed's hills, so the rock lay on lower, gentler
  ground and looked off. Answered first, then fixed: landmaker::KeepHighlands, the original's highest 12% of dry
  vertices (and 2 round them) take its heights, blending into the made hills over 10, kept fixed through
  LimitSlopes (like the towns' ground, round 536). The painting and the relief agree where the original's relief
  matters most to the eye; the lowlands stay the seed's.
- **"make sure there is more mountains with snow and ice or it is a biome ... marsh, grass and desert, now plus ice
  biomes for sectors or parts of sectors"**: noted with M1 (made land's looks): ice and snow beside marsh, grass and
  desert, for a sector or parts of one (by height, noise or a mask), each a toggle. The original has no snow ground;
  its pale rock is what reads as white.
- **The owner (after the round): "I didn't think it had textures at all, I thought used colour and height maps? ... It
  should work out as looking icy, if not we can just add it via the lens and toggles"**: the battle maps' ground is
  both. The CLS holds the heights and, for every half cell, a small pre-drawn patch of palette pixels (the painting:
  fields, roads, rock); the game lights those pixels by height and slope through the shade tables (SHH) at draw time.
  There is no tiling texture set, but there is painted ground, and the made maps reuse that painting. So the icy look
  is a toggle for M1: above a height line (or by a mask), remap the painted pixels to the palette's palest greys and
  blue-greys (a table built from the palette by brightness), and water to its pale blues as ice, each a key of the
  seed line, the original's painting untouched by default.
- **Checked**: all 30 sectors' scenery kept as before (1,787 buildings); steep ground on the made maps still below
  the original's except sector 5 (1.9% to its 0.8%) and 22, 12 (0.1-0.2%); reach as before but for one-cell strips
  on sector 3's top edge behind the original's ridge (35 cells); the arena's six seeds on lands=2 decided as on the
  original's land, seed 5 now decided too.

## Round 539

- **The owner: "excellent note those ideas for along the way and continue, remind me where we are I believe finishing
  up phase 3 still?"**: yes, phase 3: 3.4 (made battle maps: roads, houses and lamps from the seed) then 3.5 (real
  lakes and borders), then the phase's checks. G2-G5 stay noted for along the way.
- **Roads, houses and lamps from the seed, first step: the original's own towns moved (lands=3)**: a made street
  needs its road painted, and the battle maps' ground is the original's painting (round 535); the original has no
  road brush to draw new streets with. So the first step moves what the original drew: each group of built things
  (within 6 cells of each other, 4 cells round it) is swapped with an empty dry square of the same size elsewhere,
  its scenery, its heights (MovedOriginal, for RestoreBuiltGround) and its painting (each cell's drape taken from the
  other square, TownShifts) together, so the town, its streets and the ground it stands on arrive as one, and the
  fields come back the other way. The squares' edges dithered (each pixel takes the shift of a cell up to 1.25
  cells away) so they don't meet the ground round them at a straight seam. A new option, not a change to lands=2,
  which is as it was.
- **What stays put**: a city (a third of the map or more: London), a town with water or impassable ground in its
  square (by a river: the watermills), a bridge's end in or by it, and a town with no free square left (400 tries).
  The new square keeps 6 cells from both sides' AI.ojd build sites and every entry point (deploy::EntryPoint, all
  neighbours, land and boats), 2 from every other town, and stays dry. Bridges never move. The largest first, so the
  big towns find room. The list's order is kept (the game's rand() goes by it).
- **Checked**: the survey (WOWENGINE_SURVEY_TOWNS=1 wowdump --scenery-survey) moves 291 groups across the 30
  sectors on seed 4F2A-91C3-0001-1, all 1,787 buildings kept; the arena's six seeds on lands=3 decide as on the
  original's land (seed 5 keeps lands=2's one idle survivor, seed 2 is undecided on the original's too).
- **Next**: new streets of the town's own kinds (lamps 4-7 cells apart, houses along them, CATALOGUE.md), painted
  with road taken from the original's own streets; then 3.5.

## Round 538

- **The owner: "if we properly catalogue the buildings, objects, units and more we could make things better"**:
  `wowdump --catalogue` writes docs/CATALOGUE.md from the game's own files (MAPS.WoW, the NSBs, OBJ.ojd's object
  names). The styles are a rule of thumb from the counts (300 buildings a city, 10 lamps a town, 15 buildings
  villages and farms), not a field the original keeps. It guides the made towns next (3.4).
- **The owner on the Constrictors** ("a tester reported that the martian constrictor unit ... in a 5 vs a human unit of
  5 they stun one then sit around, instead of split up and fight individually"): the original gives a group one
  target (GroupTarget, 0x482880); its Constrictors' hold is their weapon, with no special order (BattleMap::CanDo,
  0x47DA80). Noted as G2, a Modern option, off by default ("at least for the human player AI units when you order
  them to attack"), the original's rule the default.
- **The owner: "make the right click to menu system moddable ... you could add the black smoke ability to any unit
  ... it should be a layer or toggle or option as all things are"**: G3, specials.txt a mod ships, the original's table
  the default. G4: these and the scatter point listed in STATESPACE.md "The rules" as the original's limits made
  settings.
- **The owner on scale** ("you should be able to select scale which controls the overall size as well as individual
  battlemap size or warmap sector size as well as count ... UK with 100 generated sectors and try to retain the
  original if possible ... a general toggle for trying to fit the original maps in to the sector generation somewhere
  just for fun"): checked. A larger British Isles exists today (`real=` with `realscale=`, on a canvas up to
  4096x4096, made sectors laid over it); `sectors=` goes to 50 (SectorCapacity; the help text said 30, corrected).
  `shape=original` keeps the original's size and 30 sectors, nothing fits the original's sectors into more, and a
  battle map is its borrowed map's size: noted as G5 (a, b, c), each a toggle, the general "fit the original's
  sectors" toggle in place of UK-only options as the owner suggests.

## Round 537

- **The owner: "excellent work, continue with phase 3"**: the rest of 3.4 first (the standoff seed, walled plateaus),
  then roads, houses and lamps from the seed.
- **Slopes in world units, fitted to the original's own ATMs**: measured over all 30 original maps, a cell's slope
  nibble follows its corners' rise times the map's height scale (header 0x2C, 17,572 to 121,176), close to one step a
  doubling: under 1 is 0, 1 is 1, 2-3 2, 4-7 3, 8-20 4, 21-40 5, 41-74 6, 75-139 7 (each band where most of the
  original's cells of that slope fall). The made maps' rule (3 + a quarter of the raw rise, since round 372) ignored
  the scale, so the original's ground kept round towns (round 536) read as cliffs on low-scale maps and walled in
  pockets (sector 26: 58 cells; sectors 4, 11, 22, 27, 28 as well). LimitSlopes' step follows (ClimbableRise: 40 world
  units a cell, half that a vertex). An inference from the data, not from the executable's code; the original's own
  ATMs are never rewritten by it.
- **A solid thing in the water kept where the original has it in the water**: the original's water is the made map's,
  so its watermills and jetties stand as built (the two "left out" since round 534).
- **A land cell stays land when the original has it as land**, though its four corners all sit at the water's level
  (a bank in a river's bend): the made ATM had called it water, drawn by the fallback blocks as a dark square.
- **Seed 5's lone survivor**: an unhurt vehicle parked where the winning side never goes (round 536 found the same);
  the AI's, not the land's. The standoff seed BAK6-TB3X-VXT3-Y is now decided on made land (TASKLIST D2's last named
  case).

## Round 536

- **The owner: "make everything spawn semi-similar to the original game and how it was laid out even across the
  generated maps, ie street lamps and all the map types"**. Taken as: on every sector (all the map types: towns,
  London, countryside, coast, the Martians' ground) the original's built places stand as it laid them, and only the
  ground between them is new. New layouts of roads, houses and lamps from the seed come later, built on this.
- **Keep the ground under what was built, not the buildings off the new ground**: round 534 left out anything solid
  whose ground had changed, which lost a quarter of the houses and nearly a third of the lamps. Now the made heights
  give way to the original's round each solid thing (all of it within 3 cells, blended to the made heights by 12), so
  a solid thing is kept wherever its cell is dry. Trees aren't anchors: they still move or go.
- **The made hills shaped like the original's**: the made heights ranked and given the original's own heights in the
  same order (its lowlands and peaks), then no vertex more than 4 above or below its neighbour (a cell's climb within
  slope 5, what vehicles climb), the water and the ground kept round built places held. Before, the made land stood
  as a plateau (mean 88 against the original's 50) and its blend rings round towns were cliffs.
- **Unseen markers always kept** (types 686-693, 940, 994-996: sounds and weeds): they block nothing and carry the
  sector's sound.
- **Bridges kept while both ends stand on dry land**: the original's water is kept, so its bridges still span it.
- **The arena's two undecided seeds aren't the made land's**: one was a vehicle sent 400 away in a random direction by
  the "scatter when hit" rule (0x483880, stance 0, Weapons.cpp), its point past the top edge; the route finder keeps
  the route's ends on the map, but the last leg drives to the point itself, so it parks off the map where nothing
  reaches it. The original game does the same; on the original's land the dice fell elsewhere. Noted in TASKLIST.md
  as a possible Modern option (scatter kept on the map), not changed.

## Round 535

- **The owner asked why made battle maps looked patchy** ("the others look patchy with squares on the terrain"): the
  ground was the original's painting at an offset the seed picked, tiled where water and land didn't match, and the
  kept water's banks were one-cell cliffs. Not something added for testing; the state since round 372.
- **Drape, don't shift**: a made map's ground is the original's painting at the same place on the ground (through the
  original's heights to its picture, the new heights drawing it), so what the original placed (roads, towns, banks,
  the bases' ground) stays under what the game places there.
- **Banks eased**: no land higher than 3 + 5 a vertex of distance from the water (a cell's climb stays within what
  vehicles cross).
- **No made water**: with the original's water kept (round 439), the made lakes and coastal sea only covered the
  original's land, its towns and the bases' sites, and had no painting to drape; the made part of a battle map is now
  its hills (and, with lands=2, the scenery kept on them). Made water can come back later where it is painted for.

## Round 534

- **The borrowed map's own scenery, not new scenery**: a made battle map keeps the borrowed map's sea, sites and entry
  points (round 439), so its towns and woods belong there too; laying them where the new land allows keeps the
  original's look and density, and the computer player's sites still sit among buildings as it expects.
- **Trees may move, buildings may not**: a tree moved a few cells reads the same; a house moved away from its street
  would break a town, so it's left out instead.
- **Two cells clear of water for anything solid**: the causeways JoinLand makes are three cells wide, and a building
  kept on one would cut the land in two again.
- **A seed key, not an ini setting**: scenery stands in units' way, so it is part of the game (replays and network
  games must agree); lands=2 beside lands=1, still experimental and off by default.
- **Made again each battle from the made map's own files**, so it always matches the land (an edited sector's too).

## Round 533

- **Moving weather drawn over the shown map, not painted into it**: the still weather (round 531) is part of the
  earth's picture; the moving layer is laid over the pixels as the map is drawn each frame (WarMap::DrawMovingWeather),
  so nothing about the game, its saves or its records changes, and turning it off costs nothing.
- **A small tile that wraps, two layers**: a 256 x 256 cloud made once from the seed (value noise on lattices that wrap)
  read at two offsets and scales drifting different ways, so it never visibly repeats at the war map's speed and
  costs one lookup and one blend a pixel.
- **The sea full, the land two fifths**: as the painted weather's own split, so the cloud doesn't stop hard at the coast.
- **Its strength is the painted weather's**: one slider ("Martian map weather") for both; "moving" is just on or off.
- **Bool settings are numbers**: the ini reads 0 and 1 (a "true" reads as 0), so the new row's default is "0".

## Round 532

- **A middle and a scale, not a bounding box**: a region is said as the place at the map's middle and how large, so
  the canvas keeps its size (the war map's own, by default) and the scale stays comparable with the original's
  (100 is the original's British Isles, 274 pixels a degree); the same file can be played at several sizes.
- **Upright, without the British map's slant**: the shear and turn measured in round 529 belong to the original's
  drawing of the British Isles, so a region placed by realat= is drawn true (its middle meridian upright); without
  realat= the original's own projection is kept, so the British Isles still lie exactly over the original's picture.
- **The earth carries its projection**: the grid lines (and later real places, names, a real earth's own grid) go
  through Geography::projection, so whatever lies where on the globe is said once.
- **No seam at the file's edge**: past it the edge's sea depth carries on (land at the edge as shallow sea), rather
  than a fixed depth that drew the file's rectangle on the sea.

## Round 531

- **Made, not borrowed**: the original's weather is painted into MWM over the British Isles' own coasts, so cutting
  it out and laying it over another earth would carry the old coastline's shapes with it. The weather is made
  instead: noise warped by noise (so it streams), turned round a few vortices from the seed (so it swirls), a softer
  veil under it, and the orange haze strongest along the map's edges as the original's lies along its top and west.
- **Over the sea, thinner over the land**: as the original, whose wisps cross the land but don't hide it; the land's
  light kept under them.
- **The whole palette where it's thick**: as the colour brush (round 527), so the cloud's lavender and the haze's
  orange come out where the side's own sea and land colours have nothing near them.
- **A first match, tunable**: the original's wisps are bolder in places; 100 is a starting point and the setting
  goes to 200. Animated weather (the rest of 3.2c) moves the same field over time.

## Round 530

- **ESRI ASCII grids**: the simplest format every elevation source can export (GDAL's gdal_translate -of AAIGrid,
  QGIS, the public sets' own download pages), plain text, read with no library; a mod can ship one. Nothing is
  fetched: the game never goes online for an earth.
- **Through the measured projection**: a real place goes to the pixel the original's own map puts it at, so a real
  British Isles lies over the original's picture (checked against a public 1 km land mask: the coasts meet the
  original's all round, the far north a little short on the original as round 529 found). Another region is the
  same projection with its own middle, to come.
- **The heights as a square root**: the lowlands keep some relief beside the mountains (Ben Nevis would otherwise
  flatten England); the sea's depth in metres halved is the relief the painter's shallows read (Relief shallows 90
  is the continental shelf's 180 metres).
- **The seed still lays the sectors**: the land is the world's, the sectors over it the generator's, so every seed
  is another war on the same earth; the editors' moves, paints and cuts work on it as on any made earth.
- **The sea is anything at or below 0 metres**, so a real lake above the sea's level (Loch Ness, Lough Neagh) is land
  for now: lakes as water are with 3.3b's painting.
- **The projection uses sin and cos**, unlike the generator's own arithmetic, so a real earth is the same on two
  machines only as far as their maths libraries agree to the last bit (a pixel at a coast at most); a network game
  on one needs the same file on both machines anyway.

## Round 529

- **The angle and folds are a map projection**: the Human map's faint lines turned out to be a real graticule, so
  the "angle" was fitted as one (equal degrees of latitude, longitude by cos(latitude), a shear and a small turn)
  rather than as a picture tilt; it fits to 3.8 pixels and puts real places on the picture's coasts. That makes it
  the bridge to 3.5: a real map's coordinates go through the same projection and land at the original's scale.
- **No crease found, so the folds are per-line**: each parallel has its own small tilt and shift about the fit, as
  measured; a made earth's lines get the same from a hash of the seed (shifts up to 12 pixels, tilts up to 1 in 80;
  the meridians much less, as the original's are all but true). `"Human map grid folds"` scales them, 0 straight.
- **The sea only**, as the original: the lines stop at the coast.
- **A made earth uses the original's scale**: its upright meridian as far across its canvas, 50 north as far from the
  bottom, so a made earth of the original's size has the original's grid line for line.
- **Off by default**, as everything new; the Martian map has no grid (its weather is 3.2c).

## Round 528

- **The row is its own sample**: each slider's caption is drawn in the level it's set to, so the colour is seen
  where it's picked, with no swatch to explain. The levels are the font shade table's rows (30 in the menus' font),
  the same table the other screens' fonts use.
- **Groups, not one long page**: twenty rows don't fit a 640 x 480 menu, so four groups (menus, messages, briefing,
  research) on one "Showing" row, the way the state browser steps its sections.
- **The keys are the original's**: the page writes the `[Colours]` keys the engine already read (and the original
  game's ini had), so an ini edited by hand and the page agree; nothing new is stored.
- **The menus live, the rest on opening**: the menus' levels are read back into the front end's colours at once;
  the war map, research and briefing read theirs when they open, as before.
- **The relief look's rows here**, as round 526 said: the Colours page is where a player looks for how things look.
- **Presets fitted to each side's palette** (the rest of AX2) are left for later.

## Round 527

- **A brush of soft circles, not a pixel layer**: each stroke is a centre, a radius and a colour, so it is a few bytes
  in the seed line (tint=, beside paint=), survives the picture being painted again at any size, and undo is the
  editor's own. The weight falls off as (1-d²)², up to 0.9, so strokes blend into the land and each other.
- **The shading kept**: the tint changes the colour the light and shade are applied to, not the result, so a
  painted forest still has its hills.
- **The whole palette where the brush is strong**: inside a strong stroke the nearest of all 255 indices is taken,
  because the side's own land indices have nothing near snow or sand (found trying it); outside, the side's indices
  only, as before, so the sector tints stay as they were across most of the map.
- **Nine named colours** (forest, meadow, sand, rock, snow, marsh, red weed, shallows, deep) on one key cycling,
  rather than a colour picker; the seed line takes any RRGGBB, for a mod or a hand.
- **Lakes stay later**: a hollow kept as water belongs with the painter's relief, not the brush.

## Round 526

- **Key colours, not a ramp**: the file sets four colours (plains, hills, shallows, deeps) the painter mixes between,
  and which of the side's indices it may use; the nearest index is taken per pixel. So a player describes the look
  in colours they can see, and the picture still keeps to indices the 89-level table tints properly.
- **The palette is the limit, and said so**: a key colour far from every index the side uses comes out as the
  nearest it has; the way past that is adding indices to the land or sea line (the palette has 256), which the docs
  say rather than the game silently mixing in colours that might tint badly.
- **A file in Multiverse\Colours**, beside Multiverse\Drawn and \Chains: the same place a mod already ships earth
  pieces, read through the game's files so a mod's copy is found.
- **The Colours page waits for 3.3c**, where all the UI's colours get their rows together.

## Round 525

- **Rivers that always reach the sea**: the made relief has hollows everywhere, so plain downhill flow would end
  rivers in pits. The hollows are filled first (a priority flood from the coast), so every pixel drains out, the way
  a real lake fills and spills. A filled floor is flat, which drew ruled lines; a little of each pixel's own hash on
  it lets the rivers wander instead. The flow runs over the broad relief with a little grain, the same the light uses.
- **Rivers are picture only**: they're painted in the sea's own colours but stay land in the sector map, so
  movement, sectors and battles are unchanged; they're a look, as the original's rivers are.
- **Lakes left for later**: a hollow kept as water is a choice of the land's, so it goes with the painting brushes
  (3.3b) rather than being guessed here.
- **One count, the player's**: "Rivers on made earths" is the area a river needs (0 none), one number that says both
  whether and how many.

## Round 524

- **3.2a dropped** (the owner asked whether it was right): the war map's picture is palette indices and the sectors'
  tints come afterwards from the 89-level table, so what a made picture needs from the original is only which indices
  its land and sea use, and the painter already measured that (Earth.cpp's Ramp, since round 379). The original's
  pictures have no heights to fit a height-to-colour rule to. The angle and folds go to 3.2b, the colours as data to
  3.3a.
- **The goal** (the owner): "make map drawing more realistic looking, functional and lead to a real world map level
  being made to the same scale as the original games warmap". Phase 3 now ends with 3.5, the real world as an earth
  at HWM's own scale, first the British Isles from real heights so it can be laid beside the original and compared.
  Elevation data comes from a file the player supplies or a mod ships; the game never needs to fetch anything to play.
- **Colours first, indices last**: the painter works each pixel out as a colour (height, light, depth) and only then
  takes the nearest of the side's own indices, with an ordered dither, so the shading is smooth while the tints still
  work. Outlier colours (Ireland's orange under the Martian sector map's sea) are left out of the measuring.
- **Broad light**: the hills are lit from the relief blurred over about 10 pixels, with a fifth of its own grain, so
  they read as hills rather than a crinkled sheet.
- **A value of the existing setting**, not a new one: "Layered war map" already says how a made earth is painted for
  each side, so 2 is its third way; the defaults are unchanged (the Martians' 1 predates the off-by-default rule and
  only touches made earths).
- **The Martian weather is in the picture**: MWM.SPR has its swirling clouds and Ireland's orange painted into the sea,
  so 3.2c gives a made earth's Martian sea the same, rather than drawing a separate layer.

## Round 523

- **Phase 3's order** (the owner: "line up the phase 3 items next"): measure before painting. The original's two maps'
  colours are read first (3.2a), so a made earth's picture (3.1) starts from the original's own colours rather than
  guessed ones, and the colour settings (3.3) change numbers already there. The picture comes before what's made from
  it (the mini-map, the sector lights, the editors' views); the colours' settings before the painting brushes that
  use them; the folds, angle and weather (the look's finishing) after the picture they lie on; the battle maps (3.4)
  last, being the battle map's look rather than the war map's and the largest piece.
- **The Martian weather is found before it's drawn**: the plan says the original draws it behind the sectors, but the
  engine's notes (WARMAP.md) don't trace it yet; 3.2c starts by finding which file and which code, so it's matched,
  not invented.
- **Real weather stays far future**: O8 (a weather service, the Humans' grey shimmer) isn't in Phase 3; only the
  original's own Martian weather (O4) is.
- **The original earth untouched**: every Phase 3 step is for made earths, behind a setting off by default.

## Round 522

- **The screen hangs off the war map editor's sector menu**: the browser's values are the game's own and the sector's,
  so it opens where a sector is already chosen (E on a sector), shows the whole game's values and that sector's, and
  leaves the other sectors to their own menus: 465 rows for one sector instead of thousands for all.
- **By section first**: the rows (often 1000 and more with the research) are grouped by the first part of the path,
  each section with its count, so nothing needs paging through a hundred pages to reach.
- **The economy read live, shown only**: it's worked out by the war map from everything else (WARMAP.md "The
  economy"), so it's set by changing what it comes from (the buildings, the units, the owners), not by hand.
- **Steps, not typing**: a value is moved by -100 to +100 steps, each an ordinary save edit (undoable, the game
  opened again), which works with the mouse alone and in every menu size; text values stay with the save editor's
  own pages (the name) and the command line's --set.
- **Off by default** ([Editor] "State browser"=0), as everything new.

## Round 521

- **The research read without its tree**: the save's research block carries its own counts (plans, pages, items), so
  the browser walks it as Research::Load does (round 438's "read by the save's own counts") and names items by their
  place (plan, page, item) rather than by name: the names come from OBJ.ojd and a mod's tree can differ, the places are
  the save's own. A screen with the game's files open can add the names beside them.
- **Set in place**: a state or hours value is written over its own four bytes, so the block's shape never changes and
  the game reads it as before. Which states make sense together (a done item's prerequisites) is the research's own
  rule (TryMakeAvailable on load), left to it; the browser refuses only values outside 0-3.
- **Nothing hidden**: a block the walk can't finish reports its unread bytes rather than stopping quietly.
- **The economy next**: it isn't in the save; the war map works it out each turn from the sectors, their buildings and
  resources (WarMap::Economy). It belongs in the in-game screen, read from the running war map.

## Round 520

- **2.11 starts from the save**: the save is the one place every value of a game is kept, so the browser lays the
  save out as values first (core/StateBrowser), each named by a path anyone can type, its place in the save named as
  SaveFile.h names it, and the rule that moves it in play beside it, as the owner asked ("viewable and stored or
  editable somehow or somewhere always"). A path is plain text so the same list serves the command line, a screen,
  a record or a mod's script.
- **Set through the save's own setters only**: SetOwnType, SetPosition, SetValue, SetBattleHealth, SetBattlePlace,
  SetOwner, the date's fields; so an edit writes the game's own form. Values the game keeps for itself (object ids,
  an object's sector, the hours, a route's path) are shown but refused, with what moves them: changing those by hand
  breaks what else refers to them, and the editors already move objects between sectors properly.
- **Never over the save**: --set writes to --out, which mustn't exist; the save scan (round 518) then says whether the
  result is the original's.
- **Not yet**: the research (kept as its bytes in the save; the war map reads it into each side's Research) and each
  sector's economy (worked out each turn from the sectors and their buildings, not stored), and the in-game screen.

## Round 519

- **Sorting the Load lists is an option, off**: the game lists saves by slot and a player who numbers their saves
  keeps that; "Sort saves" 1 puts the newest game date first, 2 groups by campaign first (as the scan does) and then
  newest first. The date is the game's own calendar (SaveInfo), not the file's time, so a copied save keeps its place.
- **One reading of a save for every list**: the Load menus read just the start of each save (SaveInfo) to stay quick
  with 999 slots; the scan (round 518) reads it all. Both order by the same thing, the campaign and then the date.
- **The launcher**: WoW Engine's own launcher doesn't list saves; WoWRevived's C# launcher already calls the engine's
  --check-save, and --scan-saves gives it the grouped, sorted list with one call (SAVES.md "Next" item 1).
- Tested in the game (agent mode): four saves, the 2/9/1898 one listed first and loaded from the top entry.

## Round 518

- **2.15 in two parts**: the scan and the fix first (core/SaveSort, `--scan-saves`), as one function the launchers,
  the Load lists and the save editor can all call; the Load lists sorted by it next round.
- **What a save is, from what's in it**: the engine's tag (its campaign and flags) first, then the file's name
  (Human/Martian/CW/Custom/Network/Multiverse), then its objects (PlayerHumanIn) for the side; the files beside it
  for the rest (.campaign names a custom campaign, .multiverse a made earth, .homes moved homes). The game that loads
  it is hooks::CheckSave's verdict, so the scan and --check-save never disagree.
- **Repairs only where the right answer is certain**: two objects sharing an id (the later one given new ids, as the
  civil wars' objects are renumbered) and a sector held by an unknown side (made no one's). An object filed under one
  sector that says another, or a group past 5, is noted, not changed: which is right is the player's call (the
  latter has --convert-save's split). Id 0 is a real id (the game hands out the lowest first), not a missing one.
- **Nothing lost**: a fix always keeps the old file beside it (.old, .old2 ...) and never touches the game's own
  Human.000 / Martian.000. "Updated" is the save written again by the current SaveFile: an old form (a route written
  before update 137 ...) comes out in today's, and a second fix finds nothing to do.

## Round 517

- **2.16, each block its own version**: the original's save keeps every count as a u32 (WMOB lists, BMOL, MPAD,
  routes), so there's no narrow field to widen: the owner's "v1 a byte, v2 two bytes" is the width each block's
  counts need, and the save's shape is what says it. So the versions are computed from the save (core/SaveBlocks), not
  stored: a stored copy could disagree with the counts it describes, a computed one can't. The one block the engine
  adds itself ("SCTN") carries its own version as it already did.
- **v1 holds 256**: a count of 1-256 fits a byte stored less one, as the original's files store their counts (OBJ.ojd's
  record 61) and as the owner put it ("unit groups can only be 256 large, or if larger it uses v2"). v2 to 65,536, v3
  to 2^24, v4 past it.
- **Two questions a block answers**: its width (which form can hold it) and whether WoW.exe plays it (from
  core/OriginalLimits.h: 30 sectors, 5 battle units a group, 8 pods; the lists, messages and routes are the original's
  heap lists, no limit but memory). A save is the original's wherever every block is both v1 and the original's.
- Shown by --check-save now; the save editor and the launchers' scan (2.15, next) will read the same function.

## Round 516

- **2.19, the original's limits**: measured in WoW.exe itself (objdump of resources/original/WoW_patched.exe), with
  the survey's findings gathered beside them; ENGINE_LIMITS.md's round 461 "still to find" list answered: the unit
  table is 1009 records (0x51A0F0, cleared as 0xAD6C dwords), the AI table 696 (0x518B10 up to the Martian
  multiplier), text 1333 (0x29A8 / 8), sounds 450 (SoundDef[0x1C2]); none of the four loaders checks an id, so past
  them the original writes over what follows. The battle's view holds 4096 objects (maxObj 0x1000 through 0x49F240),
  its draw-list pool 40,960 nodes that run out rather than grow; object ids 32768; battle groups and a sector's
  objects are lists with no cap.
- **One place**: `core/OriginalLimits.h` holds them, with where each was found, and the editors' original level reads
  from it (OjdFile::ProblemOf, AiOjd::LimitsFor, TextTable::GameIds, the Build Lists' 1008). The owner's rule that
  every editor keeps a baseline aimed at the original's engine now has a single source; a bound corrected later is
  corrected once. A test checks each constant against the executable's own sizes.
- **What isn't proven stays unknown**: the GType table's size, the archives' counts, the research total. The ida
  notes' "20 mines / 12 turrets" turned out to be equality tests over types, not counts.
- Nothing about play changes: WoW Engine keeps none of these as its own limits (LENS.md: the frame the lens shows).

## Round 515

- **2.18 as settled in round 497**: not a recolouring system (every unit already has its picture in each side's
  colours) but the far-future tidy: the unused frames listed, for a mod or pack that wants to leave them out, nothing
  in the original's files removed. Done as a report (wowdump --icon-frames) from one tested function
  (icons::FrameUses), so the list follows OBJ.ojd rather than being kept by hand.
- **What each frame is for** (the same numbering in both files): a type of the file's own side points at its picture
  (counter frame, record 23) and its grey copy 150 on; the other side's types point at theirs. In the Human file
  those are proper Martian renders (round 472), drawn by the editor's and both sides' lists; in the Martian file they
  are the leftover Human renders, never drawn (round 472's filter draws the grey copies). Frame 134 is the made
  icons' backing (round 512); 135-149 and 284-299 the backing alone.
- **Counts, the English OBJ.ojd**: each file 65 + 65 of its own side (the Humans' include the rifleman's frame 0) or
  64 + 64 (the Martians'), as many of the other side's, 1 backing, 31 empty, and 10 that nothing points at (12, 24-26,
  95 and 162, 174-176, 245): dumped, they too are the backing alone, so 41 empty frames a file are room for new
  pictures (a mod's units) beside the made icons.
- **What a pack can leave out**: the Martian file's leftovers (65) can go with no change to anything drawn; the rest
  are drawn by one setting or another ([Editor] "Other side's icons", [Modern] "Both sides' Build Lists"). The engine
  never needs a frame a pack leaves out to exist: a missing frame draws nothing.
- The icon passes in the owner's order are done: 2.20 (made icons), 2.25 (both sides' lists), 2.21 (everything
  placeable), 2.18 (this listing).

## Round 514

- **2.21, where everything is offered**: in the battle map editor's Build Lists (a constructor's: a machine whose
  list holds buildings), after both sides' buildings, and in U's "every type" list, both from one list
  (WarMap::SceneryTypes) built from the records: every type no side owns (faction 2) with something to draw, not the
  bridges' ends, ordered by the record's category, then its number. So the menus follow OBJ.ojd's own organisation,
  not a list kept by hand (the owner's "flow through the ojd systems constraints"). Not in play: scenery isn't
  something a side builds; the editor is where a map is dressed.
- **The limits**: the editor's lists have none (round 462), so the records' max per sector isn't applied here; the
  category and faction fields decide what is listed and where.
- **Setting it down**: the placement tool, as a building's, with the type's own model as the hologram (made as its
  made icon is, BattleMap::CutOutScenery) and a looser test than a building's: its point on the map's ground, not
  water or impassable (London's ground is nearly all marked no-build, and the original's own maps have houses in
  its streets). The tool stays for the next until the right button puts it away. Each is the editor's U scenery
  (EditorPlaceScenery), kept with the sector.
- **Icons**: the made icon whatever [Modern] "Made icons" says (the editor's list is useless without pictures);
  where none was made, the empty frame and the type's number.
- Tested in the editor on London: a Construction Vehicle's list scrolled to the scenery, a house's hologram red on
  the strict test before the looser one, then the Martian dome (type 180) green and placed twice.

## Round 513

- **2.25, the pictures**: the owner's rule ("the grey ones for the human units and the green ones for the martian
  units") is round 472's filter: in the Martian file a Human type's coloured frame is a development leftover, so it
  is drawn from the grey set; the Martian types keep their green frames. The Human file's Martian types are proper
  renders (round 472's dump), so a Human list draws them coloured. In play this is fixed to that filter;
  the editor's lists keep [Editor] "Other side's icons" (0, 1 or 2).
- **The rules for building the other side's types outside the editor**: two levels, as an option. 1 shows them
  greyed (a look at what the other side makes; a greyed item draws its grey frame, as the game draws any item it can't
  build). 2 lets them be ordered: the sector's limits per type and the queue's 32 apply as to any type, but the other
  side's research and prerequisite buildings are not asked for, since neither can exist on the player's side.
  The made unit is the player's (the editor's lists have made the other side's types the player's since round 469).
- **Not the computer's builders, not a network match**: the AI's choices come from the same lists
  (WarMapAi), so they stay the original's; a match needs both players to agree on the lists, so it's off there
  until a match setting carries it.
- Tested in play: a Martian Constructor Level 1's list ends with the Human vehicles in grey, the Mark I Self
  Propelled Gun ordered and queued (273 days at that sector's supply). The order finishes through the same AddUnit as
  any; not played through to the end.

## Round 512

- **2.20, how the icons are made**: no new rendering. Each type is set down in a hidden battle (the one the Colours
  page's models come from: sector 12 at noon) and drawn as the battle draws it (BattleMap::CutOutScenery, beside
  round 364's CutOut), cut out from the ground, then taken away. The picture is cropped to what stands, made smaller
  to fit 40 of the frame's 48 pixels (never larger, so a lamp stays thin), centred and laid on the side's first empty
  frame. So an icon is the game's own model in the game's own light, and any texture pack or model a mod brings shows
  in the icons made with it.
- **Which types**: every type with no Build List picture of its own (its frame 0, which is the first rifleman's)
  that has something to draw (its graphics a WOF or IOB), but not the bridges (a pair of ends): 390 types, of which 349
  draw something; the other 41 (lights, markers and other pieces with no body of their own) are left without.
- **The empty frames**: each side's file has 300 frames (not more, as ARTWORK.md had it): 0-133 the coloured set's
  pictures (131-133 the Human mines), 134-149 the backing alone, 150-299 the grey set. Frame 134 is the backing used.
  The pod, which the owner remembered as having an icon in the packs, has none of its own in the English files: its
  made icon is the landed pod in its crater. If a pack holds one, a PNG at its file name takes its place.
- **Where they live**: files (Icons/Made/<the sprite's file>_type_NNNN.png), not frames added to the game's sprites,
  so a mod can bring or replace them and the game's files stay as they are; made once, by --make-icons, rather than at
  every start. Drawn in full colour with [Modern] "Made icons" (off by default).

## Round 511

- **2.17, how the original's maps are converted for a moved home** (the owner's note of round 510, "see what you can
  do to convert each map and make the pieces used fit the terrain"): the maps, borders and pictures stay the
  original's. The home's sector gets the capital's HQ (278 or 830) on its command post's site (or, with no such site,
  beside its plan's first piece); the old home's sector a command post (58 or 120) like any other; London's plan has
  two HQ sites, and as anyone's home only the first is the capital. Each of the home's pieces is checked against its
  new sector's ground (Landscape::CanBuildAt and what already stands, as the borrowed sites of round 295) and, where
  it doesn't fit, moved out in rings of 16 world units to the nearest place that does; a piece with no place is left
  out.
- **The Martians' capital (830)**: its footprint is about 512 world units across, drawn for the Grampians; tried on
  homes 30, 24, 28 and 9 it fit nowhere level. So a second, loose search ignores the ground's slope and no-build
  marks (still refusing water, impassable ground, the map's edge and what stands there), and with that it fit every
  pair tried (3:30, 7:24, 1:28, 16:9, 30:15, 12:20). If even that fails the sector's command post stands for the
  capital: the home is the sector (the war's end is its battle), whichever building stands. Reshaping the ground
  itself under a capital (flattening a site) is left for later, with the battle map editor's terrain brush.
- **Pods**: the eight sectors nearest the Martians' home by steps (then by number), never a home.
- **Kept with the save**: the save's homes in a `.homes` file beside it ("H:M"), read back when it loads; a campaign
  started with the original's homes writes none. Battles in a home take the other home from the war map, so a made
  earth's other home is right too (it was the original's before).
- Off by default as everything new: without `homes=` the original's earth and campaign are as they were.

## Round 510

- **One start, two users**: the leans and owners moved out of WarMap::MakeSkirmishCampaign into
  warmap::SkirmishOwners, which needs only the earth (its neighbours and homes) and the settings. The game and the
  preview both call it, so the preview can't drift from what Start makes; a test pins the game's own counts.
- **Where it goes**: in the menu's left margin (130 x 400 of the menu's own pixels), so it fits at 640 x 480 and grows
  with Menu scale, rather than needing a wider window. Off by default: the original's menus show no map.
- **Colours**: the classic green and red (the owner: "the classic red/green as that is the way the colours are for
  martian/human"), grey for no one, each changeable as RRGGBB, since "all things can, are and should be customisable".
- **A battle** has no start to show before the war map is made, so it shows what is known: its sector in the
  defenders' colour and the attackers' sector.
- **Made earths** are made on their own thread as in the earth editor; the preview appears when done (headless
  pictures use WOWENGINE_EARTH_SYNC=1).
- **2.17, the owner's note this round**: "the homes moved thing is also the ability to move the home base in general dont forget unless picking the home hq in generated maps is already a thing, but for the original maps I dont know exactly how it would work or look but see what you can do to convert each map and make the pieces used fit the terrain". Picking the homes on a made earth is already done (homes=H:M,
  round 453); for the original's own maps the homes' battle maps are to be converted, the HQ and its pieces fitted
  to the new sector's terrain.

## Round 509

- **A share, not a count**: `neutral=` is a percent of the sectors that aren't a home, so one line means the same on
  the original's 30 sectors and a made earth's 8 or 50. The two homes are never neutral (the players' minimum, as
  the owner put it).
- **Which go first**: those leaning least either way, the front between the two homes, so a neutral band forms where
  the sides meet, as in the original's campaign; at 100 only the homes are held. Ties keep the sectors' order.
- **As before by default**: absent (or -1) keeps the balance's own neutral sectors (under 0.15 either way). The leans
  are drawn in the same order as before, in a pass of their own, so every older line makes the same war map. Not
  drawn from the seed, like attack= and builders=.
- **0 means none**: every sector goes to the side it leans to; one leaning exactly neither way to the side whose home
  is nearer. Such a weakly held sector keeps the smallest garrison a 0.15 lean gives, not an empty one.
- **Later** (kept in 2.13): where the neutral sectors lie besides the front (the edges, islands), and their battle
  maps' look.

## Round 508

- **What a chain is**: games played one after another, each a seed line, kept as a plain text file (a line a game, or
  one line split by ` | ` to pass on in a message). Plain files, so a chain is made by hand, by a mod, or in the game
  (Add to my chain), and nothing about it is hidden in the ini.
- **Battles chain; campaigns start**: a skirmish battle has a result screen, so that is where a chain goes on. A line
  of a war map or Multiverse kind in a chain starts that game as the Skirmish menu would; it is a campaign of its own,
  so the chain doesn't go on past it.
- **Leaving and staying**: Again keeps the chain (a game retried counts once, its last result kept); Start and A new
  seed are the player's own games, so they end it. The tally is shown once the last game is played.
- 2.6 done: seeds load anywhere, copy and paste, and chain.

## Round 507

- **Neutral sectors (the owner, for 2.13)**: "I believe the original game has some sectors start neutral so
  technically the option exists, it just isn't a part of the generation or seed system and should be, allowing for
  full neutral sectors vs minimum players etc". So 2.13 isn't a new kind of sector: the original's starts already hold
  sectors for no one (owner 2); what's missing is the generator and the seed line choosing them, from none up to a
  map that is all neutral but the players' least (their homes), with the range between.
- **Saved seeds, one list for every box** (2.6): rather than each seed box knowing its own files, every place the game
  keeps a seed line is gathered once (history, record, the Multiverse saves' lines, the seed files of the game and the
  mods), newest first, a line once. A box loads what it can use: the Skirmish menu the whole line, the earth editor its
  earth (the player's own choices kept, as the earth editor's Seed file does), the campaign maker the code.
- **Ctrl+L rather than another row everywhere**: the Skirmish menu and a battle's More choices are full at 640 x 480,
  and a row pushed off the screen is worse than none. Ctrl+L works in every seed box, its tool tip says so, and the row
  is shown wherever there's room. The rest of 2.6, the chains, is next.

## Round 506

- **The editors on the window, not a scaled 640 x 480** (V034-PLAN.md 2.8's last part, an option as everything new
  is: `[Editor]` "Full window", off). The rows keep their size from the Menu scale and stay in the middle; what grows
  is the room around them: the earth editor's earth takes everything beside its menu (the menu at the window's side,
  the other side when mirrored), and the editors' lists take as many rows a page as fit. Scaling the rows themselves
  is the Menu scale's job already.
- Only the editors: the game's own menus stay the original's 640 x 480 (Longer menu pages and the Menu scale are
  theirs). The AI and OJD editors' fixed rows a page became `PageRows` lists so the window's room reaches them, kept
  at 10 and 7 unless Full window is on (Longer menu pages doesn't change them, so nothing moves for anyone with the
  option off). `[Menu pages]` "AI editor rows" / "OJD editor rows" cap them as the other lists.
- With this 2.8 is done: the drawing and every editor full screen, one key for the views, one for the editors, from a
  made earth to a sector's battle map editor and back without the main menu.

## Round 505

- **Moved by offsets, not placed absolutely**: each piece is moved from where the game (and the HUD layout) puts it,
  so a layout works at every window size and with every HUD scale and layout, and an empty file changes nothing.
  Every piece is kept wholly on the screen.
- **Two places, one form**: a mod's `layout.txt` (as units.txt and ai.txt are carried, round 486 / 488; the first mod
  listed wins) and the player's `[Layout]` section in WoWRevived.ini, which wins over the mods. The names are plain
  words (`war map panel`, `battle minimap`, ...), the values two numbers.
- Six pieces: the war map's panel (one block: its frame isn't cut up), calendar (with its speed slider), messages,
  status strip (with the editor's line), and the battle's minimap and group icons. The big map (M) stays centred.
- With this 2.9 is done: mirror and flip in every editor, the HUDs and the menus; the scales (HUD scale, Menu scale);
  each piece movable.

## Round 504

- **Menus mirrored and flipped by one setting**, `[Modern]` "Menu layout" 0-3, a slider at the foot of Modern
  Options, off by default; its four positions named as the HUD layout's (original, mirrored, flipped, both).
- **The rows are turned inside their own bounding box**, so the menu stays where the game centres it and only the
  rows change places; each row's plate and text are drawn as they are (the heading's plate is still the heading's,
  now at the foot), as the owner asked for the drawing (round 456).
- **Up and Down swap when flipped**, so the keys move the way the rows are seen. Left and Right stay the sliders'.
- Taken once, as each menu first shows (`Menu::Arrange`, from its first update), not at every centring: menus are
  centred more than once as they're built, and doing it once keeps it from undoing itself. A change shows from the
  next menu opened.
- The menu-built editors are menus, so they come with it; with this, 2.9's mirror and flip cover the drawing, the
  earth editor, Reshape by points, the maps' HUDs and the menus. Left in 2.9: each piece movable (a layout file a mod
  can carry).

## Round 503

- **The editors share one pair of switches**: the drawing's `[Editor]` "Mirror layout" and "Flip layout" (round 456)
  now also lay out the earth editor (menu and earth swap sides; the earth's line of text above it when flipped) and
  Reshape by points (its help line at the top when flipped; mirrored changes nothing there, the earth fills the
  width). No new settings: one choice for every hand-drawn editor, as the theme is one choice (round 498).
- The war map editor and the battle map editor are the game's own maps with the editor's items, so they follow the
  maps' HUD layout (round 502), not the editors' switches.
- The menu-built editors (save editor, AI, text, object and sound editors) are menus: they come with the menus'
  mirror and flip, next.

## Round 502

- **One HUD layout setting for both maps**, `[Modern]` "HUD layout" 0-3 (original, mirrored, flipped, both), a
  slider under HUD scale, taken at once, off by default, rather than two checkboxes per map: the war map and the
  battle map are laid out together so the player's habit carries over.
- **The panel moves as one piece**: its frame picture isn't turned round (the owner, round 456: "not the render /
  text but where everything is on the screen"), so the view buttons, Research and the minimap keep their places
  on the frame and the whole block goes to the other side / edge.
- The free corners are shared out: mirrored, the messages start beside the calendar (now on the left) and the
  status strip and the editor's line go to the bottom right; flipped, the messages come up from the foot and the
  strips go to the top. The Martian calendar's twirl, drawn to the calendar's left, is kept on the screen.
- In battle the group icons keep their order, laid from the right edge when mirrored and up from the foot when
  flipped; the minimap goes to the matching corner. The big map (M) stays centred.
- The scale part of 2.9 for the HUDs and the menus is already there (HUD scale, update 205; Menu scale, update
  231). Left in 2.9: mirror and flip for the menus and the other editors, then each piece movable (a layout file).

## Round 501

- **The loose pictures go on the Editors list**, themed only ([Editor] "Theme" 1): the sepia title picture SEPIATIT
  (GType 0x13, 640 x 480, the original never shows it) as the backdrop, RAGELOGO (0x14, 160 x 48) in the bottom left
  corner. Theme 0 keeps the menus' backdrop, so nothing changes for anyone who hasn't chosen the theme.
- **gtlogo (0x36C) is a whole 640 x 480 splash**, not a small corner logo as first thought, so it stays out of the
  list; it can be a backdrop of its own later if wanted. RAGELOGO is the only small logo in Dat.wow (ragelogo.spr 0x1B
  is the same file, GTLOGO 0x15 the same as gtlogo).
- Why the picture first came out black: each picture is drawn through its slot's colour table, and the menus' group
  (F6 / F7) doesn't load the title screens' tables (F2F2 in slot 13, F1F1 in slot 12). A screen can now name tables
  to borrow, loaded straight after its own group (Screen::LoadExtraShades, Resources::LoadExtraShade); loading them
  from the menu's own drawing was too late, as the backdrop is drawn before it.
- With this, 2.4 is done: the side's look in the three hand-drawn editors, the tool menus, and the loose pictures.

## Round 500

- The tool menu made one piece (PlateMenu in EarthEditor.cpp: the plates, the light, the name box, the keys) and used
  by both hand-drawn editors, so a third gets it by listing its plates.
- **Reshape by points' plates act where the menu was opened**, not where the mouse is when a plate is clicked (the
  plates cover the earth there): Add puts the sector at that point, Cut and Merge take the sector under it.
- The names are the [Keys] screen's for the same keys (Add a sector, Cut a sector, Merge a sector, Larger, A new
  seed, The other side's look, Reset the hand edits, Undo), so nothing new needed translating; Back the drawing's.
- Plates: the crane Add, the black X Cut, the gold mark (Pulse) Merge, the magnifier Larger, the compasses A new seed,
  the hills The other side's look, the retreating tank Reset, the return arrow Back; Cancel and Undo as the drawing's.
- **The battle map editor needs no menu of its own**: its right click is already the game's own popup, with the
  editor's items added to it. So 2.4's right-click tool menus are done; the loose logos are what's left of 2.4.
- (Screenshot note: `--then` opens its screen after the script's keys, so a script that needs Reshape by points goes
  there by the drawing's button.)

## Round 499

- 2.4's "right-click tool menus with the game's own right-click icons", begun in the drawing. **Shift + a right click
  (or the Menu key), not a plain right click**: a plain right click already takes a colour and a right drag moves the
  view, so nothing anyone uses changes; the menu is only added.
- **The game's own plates, chosen by what they show**, not by what they did in the game: the grey X is Cancel (as in
  every popup), the crossed-out arrow (Cancel move) is Undo, the crane (Build) is Add sector, the black X (Stop) is
  Remove, the magnifier is Whole map, the hills (View map) are View, the compasses (Research) are Reshape by points,
  the "i" (Information) is Editors, the tick (Resume) is Make this earth and the return arrow (Return to Warmap) is
  Back. They are the same GTypes the battle map's popup draws (0x1C on, 0x349 on), so a Martian game shows its own
  RBM pods, and a mod's or texture pack's plates show here too. The blank plates in this install (RBHmove, RBHhalt,
  ...) are left out.
- The plate's name shows in a small box beside the menu, the way the game's popup shows its item's tool tip, in the
  frame colour of the editor's look (brass or red themed, the plain grey-blue otherwise).
- The drawing's help line was not lengthened (it already fills its three lines at 640 x 480 in the Martian font);
  the menu is written up in MULTIVERSE.md and TESTING.md.

## Round 498

- 2.4 goes on with the two other screens that draw the earth by hand: Reshape by points and the earth editor's
  preview. **One setting, [Editor] "Theme"**, for all three, so the editors match each other; T switches it in the
  drawing and in Reshape by points (both drawn by hand, so T is free there); the earth editor itself is a menu and
  already wears the game's menus, so only its preview's ground and frame change.
- **The look is the game's backdrop, darkened, and a frame in the side's colour**, the same pieces as round 496's
  drawing (now shared helpers, DarkenRect and SideFrame). The backdrop is dark in most of the places the earth sits,
  so the frame carries most of the look there; nothing new is painted.
- The earth editor's red warning text found its pixels by the old flat ground's colour; on the themed ground the text
  is found by what drawing it changed (the ground kept first).
- **2.18 re-read with the owner** (round 497's message): "there are icons for each unit and each colour ... the build
  icons for human units have a grey background, the martian ones a green background ... both icon packs have both
  factions units, but with a slightly different recolour to the units which isnt seen in game ... so my thinking was
  to put that as a far future thing for removing unused files"; "I think it is all okay, just make sure its very
  carefully done and ordered for the icon passes". So 2.18 is no recolouring system: it is the far-future tidy of the
  unused frames, done last, and only by leaving them out (a list, and for a mod or pack that wants it), never by
  removing anything from the original's files. The icon passes go 2.20 (empty slots filled), 2.25 (each type's own
  side's frame in every list), 2.21 (everything placeable), then 2.18.

## Round 497

- 2.10 finished: play's placement gets the editor's hologram, **as an option, off by default**; the original's green or
  red footprint outline is still drawn, over the model, so the original's own cue is never lost and the test of where a
  building may go is unchanged (only the look).
- **The model comes from the map**, as the editor's does (CutOut: one of its kind standing on the map, cut out of the
  ground once as the placement starts). A building none of whose kind is there yet shows the outline alone rather than
  a guessed shape; drawing a type's sprite from its files alone is for later (the icon chain, 2.18 on, may give it).
- **Lines of posts** (fences, walls, the military bridge) keep the outline alone: their run is many posts, and one
  model under the mouse would say less than the run the outline already draws.
- The hologram's tint and model drawing are now one pair of helpers (HoloTint, HoloModel) used by both editor and play.
- A developer's hook, `WOWENGINE_PLACE=<tick>,<type>`, starts a placement in a headless run (not in a network game), as
  the screenshots for this round needed one without steering a builder by clicks.
- Seen in passing, not changed: in the Martian base looked at, every open spot came out red for the buildings tried;
  the Human base's open ground came out green for the smaller building. Worth a look later against the original's
  rule for the Martians' ground (noted in TASKLIST).

## Round 496

- 2.4, the editors themed, begun with the drawing, the editor drawn most by hand (the menu-built editors already wear the
  game's menus). **An option, off by default**: plain greys stay the default, as everything new is an option; T switches
  it in the drawing and it's kept.
- **The side's look is the game's own**: the menus' backdrop the front end already draws for the side, darkened behind
  the panels so the earth stays the brightest thing; button colours taken from each side's menus (the Humans' brass and
  wood, the Martians' red with green for Make); the side's font comes with the side.

## Round 495

- Phase 2 on (the owner, round 494's words). 2.3 and 2.8 together, as round 493's order put them.
- **The third view is the game's own painter**, the one the war map uses (FrontEnd::PaintedEarth, round 379), not a new
  look: what the drawing shows is what the war map will. It's painted only when chosen (about 165 ms), and only for a
  made earth; the original's earth keeps flat and relief.
- **Edits since the earth was made show flat** in the war map view: the painter needs a made earth, so the picture is
  of the last one made, and a pixel that's changed since is shown in its flat colour rather than a stale one.
- **Ctrl+Tab for the editors**, Ctrl+Shift+Tab back: Tab alone is already the drawing's More tools and the maps' panel;
  with Ctrl it's free everywhere. The order is Ctrl+F's.
- 2.8 stays open for the menu-built editors drawn at the window's size.

## Round 494

- The owner: "excellent work, repo updated, make a start on and work through phase 2 next". Phase 2 in the order of round 493, 2.7 first.
- **The hand checks are made from the code**: what each key and row is meant to do, in the editors' own words, so a
  tick means "does what it says" and a difference is a report. They're grouped by editor in Ctrl+F order, with a list
  for what all ten share.
- **Gaps found while listing are fixed when small**: Edit sector had no key (E now, a [Keys] action beside B); walk-about
  in the battle map editor lost W and Page Up / Down to the ground tools (the ground keys, Delete and Insert are off
  while walking). Larger finds are noted in TESTING.md: the [Keys] War map editor page is Reshape by points', and the
  battle map editor's Page Up / Down raise and lower ground rather than scroll.
- The editor's foot line was cut off behind the panel at 640 x 480; shortened in all five languages so it fits.

## Round 493

- The owner: "the original game export should always notify users if it will mak automatic changes to their files on export, but should be self explanitory with a simple warning".
- **Warn, then choose again**: the warning is one plain line naming what changes ("For the original game: ... Choose
  it again to go ahead."), shown where the choice was made; the same choice again goes ahead. Not a yes/no box: the
  menus have none, and choosing again is how the drawing's past-30 warning already works (round 492). The warning
  holds only for the same changes: if what would change differs, it warns again; another action in the AI or OJD
  editor, or opening the earth's Files menu afresh, forgets it.
- **What counts as a change by itself**: anything the export does that the user didn't do: sectors left out, a made
  earth's game played on the British Isles, groups split, the pod count lowered, scenery taken out of new water, a
  game file replaced. An export that changes nothing (a plain original-game save) goes straight ahead, so nothing new
  is in the way of the ordinary case.
- **A save of more than 30 sectors saved for the original** comes out as the original's 30 sectors alone and says so
  (before, the engine's block for 31 on was left on the end of the file): the units and buildings in sectors 31 on are
  counted in the warning.
- The owner: "now I believe all of phase 1 is done correct? so lay out what is to be done for Phase 2". Phase 1 is
  done; Phase 2's order is in V034-PLAN.md: hand checks first (2.7), then the flow and the look (2.8, 2.3, 2.4, 2.9,
  2.10), seeds (2.6), neutral sectors and previews (2.13, 2.12), the original earth with homes moved (2.17), the icon
  chain (2.18, 2.20, 2.25, 2.21), the original's limits (2.19), saves (2.16, 2.15) and the state browser (2.11) last.
- 2.2 was found done (the battle map editor takes Ctrl+F1-F10); a battle in play doesn't, since leaving it settles it.

## Round 492

- The owner: "continue with 1.10 next" (V034-PLAN.md 1.10; round 454's words: "if you try to draw twice at 30 sectors it can warn and then make a larger map than the original could handle").
- **50 is the engine's most for now**: the sector map stays a byte a pixel (the war map's drawing, its highlights and
  the resources' pictures are all a byte), with a value for each sector and each border. A flat map's borders stay
  under about 4 for each sector, so 50 sectors and their borders fit 255 (tests make earths of 45 and 50 and check
  it); past 50 the map's values need two bytes, the next widening when it's wanted. An earth of 30 or fewer keeps
  HWMHI's values (borders from 32: `borderBase` 31); one of more numbers its borders straight after its sectors.
- **Seeds stay as they were**: a seed drawing its own sector count still draws 2-30; only `sectors=` past 30 (typed,
  drawn, or Add) makes more.
- **"Warn, then go past"**: the drawing's tools stop at 30 the first time with the warning, and the next try goes
  past (the drawing's limit is raised by the warning itself); an earth already past 30 opens with the limit raised.
  The earth editor's Add the same.
- **The save, by SAVES.md's "each block's own width"**: the original's layout untouched for sectors 1-30 (a
  30-sector save is byte for byte what it was), then the engine's block: "SCTN", its version (1), the sectors in all,
  sectors 31 on as 1-30 are; the very end says where the block starts ("SCTN" after it), so it's found from the end
  and nothing in the original's part has to be searched past. The tag's flag WideSectors (0x4000) makes older engines
  refuse such a save rather than misread it.
- Sector names past 30 can't be TEXT.ojd's (ids 33 on are other texts): ids from 0x7000, set over by the earth's
  own names.
- Battle maps: a made earth borrows one of the original's 30 for each sector; past 30 they're dealt out again.
- Round 457's first part (an earth of 30 or fewer in the original's own save form): its body already is the
  original's; only the engine's tag is in front (the original's exe would still need the earth's tables, K4).

## Round 491

- The owner: "excellent work, repo updated, continue and as there are only four ojds, we may as well have them each work together but also have their own unique differences, text, ai, obj and sfx are the four that exist, text and sfx are mostly just lists but there are some unique properties amongst them all."
- Then: "having unique editors might make more sense, as they all serve unique purposes and have unique properties and we only have f9-12 left so there is space if that would make more sense, I think it would / but the behind the scenes stuff can be somewhat shared"
- So four editors, not one: Ctrl+F7 AI (round 490), Ctrl+F8 TEXT, Ctrl+F9 OBJ, Ctrl+F10 SFX; F11 and F12 stay free.
  Behind them, one core (core/OjdFile): the record form all four share (0xFF, line, opcode, body) with each file's
  opcode table (names, abouts, fields, what a field points at), its grouping and its original limits. The pages are
  shared too (lists, group pages, record pages, the check page); what differs is each file's groups and extras
  (a text's sound and Play, a sound's texts, a unit's name text and AI entry).
- Every record keeps its bytes; an edited one is written again from its fields, an unchanged float or string kept bit
  for bit. All four real files round-trip with every field set again (wowdump --ojdcheck, check_formats.py).
- The baseline level is the original's (TEXT ids 0-1332, sounds 1-449, units 0-1008, sectors 0-30, SFX groups 1-3 of
  at most 5 samples); the level is shared with the AI editor. *Put it in the game's folder* only with a clean check.
- Enter in a menu's text field moves to the next row, so a list's *Go to number* has a *Go to it* button.
- One back history (100) across the three editors; empty, Back returns where the editor was opened from (the AI
  editor when it was opened from there).
- Then: "make sure that changes and edits can flow through the replay and edit system accordingly, but also that the replay system is unable to save edits during a replay to prevent accidents"
- Flow: a skirmish record gets a `data` line (DataFingerprint without the update number and the models' count: OBJ.ojd's
  and AI.ojd's contents, the mods' folders and their units.txt and ai.txt), so the editors' saved changes are what
  the record says it was made with. A record made with other data logs it when played, and `--replay --verify`
  answers "not judged" (code 2), as for other rules. Older records without the line play and verify as before.
- No accidents: while a replay plays (skirmishReplay set) the central save writer (WriteSaveFile) writes nothing,
  and the editors' saves (the four .ojd editors' Save as a mod, Put it in the game's folder, the AI editor's Use it
  in this game now, the battle map editor's unit records, texts and AI tables) refuse with "A replay is playing:
  nothing is saved until it's over." Editing during a replay is still allowed (to look); only writing is refused.

## Round 490

- The owner: "the AI and general ojd editor should be intuitive and easy to use, if possible where we can we should
  explain what sections of the AI.ojd means, how its bytes convert to rules for the AI to state machine follow etc ...
  try to make it as intuitive and straightforward as it can, again applying the ruleset that every editor has a
  baseline default level constraint which is geared towards and aimed towards making edits work with the original
  games engine".
- The AI editor first (Ctrl+F7); the general OJD editor (Ctrl+F8) is the next round, on the same pattern.
- Explained in the editor itself, not only in the docs: six *How AI.ojd is read* pages, each class's line on what the
  computer does with it, a strength's worth in each kind of game, a site's line on how it's used, and every record's
  bytes beside its fields, so the bytes and the rules can be read side by side.
- The document keeps every record as it is (line numbers too, though the game skips them, and they aren't always in
  order on the disc), so an untouched file writes back byte for byte and an edit changes only its own record.
- The original's level (the default): types 1-695 (the table at 0x518B10 has 696 entries), classes 1-7 (the ones the
  AI reads), strength 0-16383 (twice it, a Martian game's multiplier, still fits the i16), sectors 1-30, sides 0/1,
  points 0-32767, op 6 only for fences 451-456 and fences only as op 6. The disc's file is clean at it. An entry past
  the level isn't taken; *Put it in the game's folder* is refused while the check isn't clean. The engine's level is
  marked as the other options past the original are.
- A new site goes where the editor's battle is looking when it's that sector's battle (else beside the sector's last
  site), so it can be seen at once with I; a fence's second point starts 200 to the right.
- A site's type is picked from that side's buildings that are their own base type (the game matches a site to a
  building's base type), keeping a fence a fence at the original's level. A new type starts as a combat unit of
  strength 10.
- *Use it in this game now* reads the edited bytes as the war map read the file at its start (one `ReadAi` for both),
  then lays the AI tables' changes (mods' and the session's) over it again, so the two editors don't undo each other.
- The game's font has no `|`, so bytes are shown split by `/`.

## Round 489

- The owner: "the games text editor you mean, excellent work, repo updated, continue". 1.7j's text: any of the game's
  texts retyped over the battle, T (free in the battle map editor).
- Edits are laid over everything, the Multiverse's sector names too, since the editor shows what's on screen; Put
  back returns to what the game would show without them (`GameString`).
- The list goes by number (ten numbers a page, empty ones left out), as WoW Viewer's text editor and TEXT.ojd do, with
  the selected type's texts as the quick way in. One line a text in the field, `\n` for a new line, so long texts
  can be typed without a box of their own.
- Texts are cosmetic: a network match doesn't compare a mod's texts.txt.

## Round 488

- The owner: "continue with the last items from phase 1". 1.7j's AI tables next, the way Unit records went.
- What "the AI's tables" are, over a battle: the battle AI reads no table of its own (its build sites come from AI.ojd
  and are already shown, I), so the panel holds the computer player's war map values: the fourteen [Tweak] AI values
  and AI.ojd's strength weights. They take effect when the war map's AI runs again, and the panel says so.
- A weight in ai.txt is the value the computer counts (after the side's multiplier), so a mod says what it means
  whichever faction is played. A weight's slider goes down to 0% (a type the computer ignores); the tweaks keep 10%
  as their floor, as the unit records do.
- Its key is A (free in the battle map editor; walk about's A only applies while walking).

## Round 487

- The owner: "continue finishing up phase 1". 1.9 (A3's "extra menu for everything else" and O1's path nodes) done
  in the battle map editor: scenery as U's last row rather than another key, since U is already "place a thing here".
- Placed scenery is kept as its own file beside the save (`<save>.sceneryNN`), like the ground edits, not in the
  .001 itself: the original's save has no room for it, and the original game still loads the save unchanged.
- Both lists are offered: the scenery this map already has (short, what fits the place) and every scenery type.
- A scenery object stands where its model's own anchor says, as the map's own scenery does (a silo's body sits off
  its point), so it can look a little off the mouse; Ctrl drags it where wanted.
- O shows the nodes the engine's route finder uses (the original's, from the assembly), not new ones; the better
  system of nodes stays O1's later Modern Gameplay option.

## Round 486

- The owner: "yes continue with that" (1.7j, editors over the battle without leaving it). Started with the unit
  records, the .ojd editor's most-asked part, as a menu over the held battle (U's place menu's way), since every
  value it shows is read by the battle as it runs.
- Conditions, as the owner presumed: only in the battle map editor's own battle; the changes are the edited game's
  (gone with another game, undone when the editor's turned off) unless saved as a mod, which then works for any
  game like any other mod. Sliders in tenths of the game's own value (10% to 300%) keep it in sensible bounds.
- A mod's units.txt counts in a network match's data check, as OBJ.ojd does.

## Round 485

- A player on 0.3.3: "Somehow the changes I try to add to the WoWRevived.ini file don't work, am I doing something
  wrong? ... Build Time and being able to build at the edges of the sector. As well as turning the Fog of War off".
  Their ini had the edits on commented lines (`; EnableFogOfWar=0`, `; No-build border width (vertices)=1`,
  `; Max Slope For Building On=16`, the four `; ...Manufacture Modifier=0.850000`). Every one of those is read by
  the engine; the `;` made them notes. The owner guessed "maybe a few old settings haven't been hooked up properly",
  then: "I think the old version generated them commented out, we should remove or update that so the inis come
  out usable from the get go".
- Decided: the ini is written with live lines. An old commented example becomes a live line with what's written in
  it, so a player's edit there is kept and starts working. The answer for the player: take the `;` off (or let the
  new build do it); build time is `[Tweak]` "...Manufacture Modifier" (lower is faster; Friend is your side), the
  edges are `[Tweak]` "No-build border width (vertices)", the steepness "Max Slope For Building On", the fog
  `[BattleMap]` EnableFogOfWar=0.
- Not written: `[Screen]` Size (the desktop's on the first start), the window's size and `[WoW Engine]` Started, so
  the first start still finds them unset. The first start's check reads a `[Modern]` holding only defaults as
  untouched, since the defaults are written now.

- 1.7j explained (the owner: "what do you mean by editing a battle without leaving it? I presume that still all falls
  under the right editors/conditions such that it makes sense"): yes. It is only for the battle map editor's own
  battle, never a campaign's battle, a skirmish's or a network game's. Today Ctrl+F1-F8 there leaves the battle
  (as Return to Warmap does) and then opens the other editor; 1.7j is the other editors (the AI's tables, the
  game's text, the .ojd unit records, WoW Viewer's AI and OJD editors brought into the engine) opened as a panel
  over that battle, held on the editor's pause, so a change is seen in the same battle when it runs on. The same
  undo as the editors', and the original game untouched.

## Round 484

- 1.5's list read against what's built: Smooth, Roughen (the generator's way), Coast (the sea brush with the ragged
  edge) and the line tool (Shift+click) came in round 456, so the one left was a whole sector's outline moved: Move.
- A moved sector lands only on land (the coast is the earth's, not the sector's) and not over locked sectors; where it
  was is filled by its neighbours a ring at a time, as the jelly would; a piece nothing else reaches stays its own.

## Round 483

- (The owner) "continue working on that and try to get phase 1 finished up".
- A home moved in the editor takes the side's base (its constructions in the old home) with it: the home sectors
  borrow London's and the Martians' landing's battle maps, so the base's places only fit the home's map; units stay
  where they are. Whatever stands in the new home already stays too.
- Only for Multiverse games, whose homes come from their settings line (homes=, as the earth editor's drawing places
  them, round 453); the original earth's homes are fixed by the original's tables until 2.17.
- Undone as every edit is: the editor's Undo keeps the line with the save, and puts both back.

## Round 482

- (The owner, on 1.8) "it would less be while it was running and more during the editor phases of the map, just to
  make sure that is understood": moving a home is an editor's job (the earth editor, the war map editor, a game opened
  in the save editor), not something done in the middle of play.

- Undo in play steps back to the game as it was before an order, kept as the save's bytes, rather than replaying a
  record from the last save: the war map has no record of its own in single player, and the save's form is the one
  the game already loads exactly, so stepping back is a load of that moment. What a save leaves out (routes still
  being worked out, the random state) starts again from there, as after any load.
- Only the orders that change the game make a point to step back to (moves, Build List orders, retreats, a factory
  held); the clock's speed, time on and off and research picks don't.
- (The owner, during the round) "just make sure undo cant do if units have started moving between sectors in the
  regular gameplay of course, I believe you can cancel units mid move but that is a right click option only available
  when they haven't started moving, so this undo feature meets the same spirit": each point keeps the counters its
  move sent (their first object's ref and the sector they left); Ctrl+Z is refused ("Too late") once any of them has
  an hour of its route gone (Retreat's own test, hoursOn), has arrived elsewhere, or is gone. A move sent with the
  clock stopped can be taken back until the clock runs it on.
- A battle fought clears what can be taken back: its result stands. Opening another game clears it too.
- An option, off (`[Modern] "Undo in play"`), single player only.

## Round 481

- The editors' buildings go where the rules would put them: a sector is green only when it has a free site of the
  AI's placement for that type (FreeSite, the sites the computer builds on), and the building stands on that site, so
  the battle map it's fought on agrees. A home sector whose site for a type is taken shows red for it; another
  sector takes it.
- The menu lists base types (each machine's later generations come from research), constructions and resources, of
  the faction of the side being viewed; the other faction's are a row away. Placing one is written to the save and
  undone with Ctrl+Z, as the counters' drag is.
- The play side of 1.7c was already built (update 294, [Modern] "Building from the war map": a constructor in the
  sector, the place found for it), so 1.7c is done with this round.

## Round 480

- The battle map editor's pause holds orders rather than carrying them out at once: they're applied on the first tick
  after it runs on, where every order is applied, so a record of an editor's battle stays the same played back and
  nothing about the battle's order of updates changes. The top line counts what's waiting.
- Space (free on the battle map) is the key, rebindable as the editor's others are; it does nothing outside the
  editor, nor in a network match (which has its own pause, P).
- Stepping orders back through the records is left to 1.7d (undo and redo in play), which is the same machinery.

## Round 479

- (The owner) "finish phase 1 then continue": V034-PLAN.md Phase 1 worked through in order, a round a piece, each
  with its zip.
- A counter dragged in the war map editor is moved on the map and then written to the save as every other edit is
  (the editor's promise: "each change is written to this game's save; while the game stays open, every change can be
  undone from this menu"), so it goes into the same Undo as the rest, not an undo of its own. Ctrl+Z on the war map
  is that Undo (it had no Ctrl+Z before), and stays on the map.
- Units only (constructions and resources are 1.7c's, buildings placed by the rules); a drop is refused where play
  would refuse the units: no room (the game's limit for land units or boats) or a boat inland. A drop into the other
  side's sector is allowed, as the editor allows both sides anywhere; the battle comes when time runs.

## Round 478

- (The owner) "each unit type should just have a toggle on or off and the amount of them as well, a full loadout
  potential for the invading or defending forces essentially, but not a requirement, just exposing the variables
  from the seeds in a more open way ... intuitive and user friendly": a page per side (attackers, defenders) and
  faction, each type a tick and beside it its number. A type left alone is the seed's, so nothing is required; the
  pages only open up what the seed draws.
- The lists are kept by each type's first generation (as the draws and the weapons row work), so one list holds for
  any weapons setting; the names on the page are shown without "Mark I" / "- 1st Gen" for the same reason (and so
  they fit their column).
- A fixed number is made first and costs its share of the budget; the rest is drawn against what's left. A fixed
  number past the sector's room is cut as any force is.
- Builders: a drawn builder kept builders% of the time (its own stream), the menu's 10%; 100 makes no extra draw, so
  lines and records from before are untouched. A builder fixed by number always comes ("if pushed that way").
- The battle map editor's U list (the owner's suggestion, round 477) gave the shape (one faction's types, a page at a
  time, the other faction a row away); the skirmish page has the tick and number columns the owner asked for.
- Random campaigns keep their own draws for now: the lists are a battle's.

## Round 477

- (The owner) "the research panel version is so that you can research it as a unit, I think I was wrong in that it
  would make sense to request it from the research menu": the research panel unlocks the pod; the Build List orders
  it. [Modern] "Pod requests": 0 none, 1 always in the tripod factories' lists, 2 once researched.
- The research item is WoW Engine's own (Research::AddOwnItem) on a page of WoW Engine's own (Research::AddOwnPage),
  "Landing Pods" (page 62), at the end of General Enhancements, after Surveillance. First placed on the Handling
  Machine's page; the owner moved it: "I think as a research option it should go under general enhancements". No
  prerequisite: it's open from the start. Its texts are the engine's own in five languages; page and item go at the
  end so a save's pages and items keep their places either way.
- (The owner) "there is also a research image that I believe has the pods in it", then "yeah there isnt a pod that is
  my bad": every Martian research picture (0x31A-0x33F) was checked; none shows a pod (0x31A-0x320 are empty).
- (The owner) "make a blank image tile that just uses the background image colour and has text saying IMAGE NOT
  FOUND this can tile out for new research options and remind me to make some or get you to make some ... make a
  default empty one for both factions from the current ones as examples": dat\research\image_not_found_human.png
  and _martian.png, each the side's picture size in the colour measured from its research screen (the papers
  #E1D5CA, the Martian panel #342551). A page with no picture of the game's takes <side>_page_<NN>.png, else the
  side's image_not_found, else one the engine draws in the same colours. Pictures for new research pages are on the
  task list (A49) for the owner or for us to make.
- (The owner) "make sure that pods can land in enemy sectors and kick off a battlemap battle like they can in the game
  already, it should just work": it did (LandPod sets the pod flag; DetectBattles raises "Pod landed in enemy sector"
  and the battle follows). Seen in play; the log line now names a landing among the Humans.
- Only the player's own Martian research has it, so a Martian computer player's choices are the original's.
- (The owner, round 477) Skirmish invasions should mostly leave out builder units ("they arent much use or any use in
  battle for the human units"), still possible when pushed that way, and the types a skirmish sends should be a list
  to choose from, re-using the battle map editor's unit list: V034-PLAN.md 2.26, next.

## Round 476

- The requested pod's first way in is the Build List: the player's Martian tripod factories (96-98), whose lists are
  the Martians' vehicles; the research panel's way in comes next, as a toggle beside it. [Modern] "Pod requests" 0 off
  (default), 1 the Build List; the research way will take another value, and both together a third.
- The sector is picked on the war map as soon as the pod is chosen, before it's queued (the owner: "then you might pick
  a sector on the warmap"); the right button leaves it to the pods' rules, as everything is a setting.
- (The owner, round 476: "the pod landing shouldn't be instant, it should also have a time delay as it is supposed to
  be coming from mars") It isn't: from the request it waits [Tweak] "Pod request hours" (72 game hours, 1 at the
  least), its flight from Mars, in the factory's queue, then lands. The round's test set 2 hours to see it land soon.
- A requested pod is its own: it doesn't use up one of the timer's pods ("Pods"), and it takes [Tweak] "Pod request
  hours" (72) rather than a build time, the pod having no build time of its own in OBJ.ojd.
- The pod's sector is kept in its queue entry's target (0x504F00nn), so it's in the save with the factory's queue.
- (The owner) The pods are the modding notes' example of one feature reached several ways, each a toggle: README-MODS.txt
  section 5, SYSTEMS.md "One feature, several ways in". Missile strikes and the like are the owner's guess at what else
  might fit, an example for mod makers, not a plan.

## Round 475

- The pods' landing sector and load (V034-PLAN.md 2.23) start as rules of the game, not yet a request in play: the
  owner asked for "a way to request or specify ... where it will land and what units it will contain or if it gets a
  random assortment like the original". No research item or Build List entry asks for a pod in play yet, so the
  choice is made where the pods' other rules are (Modern Gameplay, [Tweak], a mod's mod.txt), all defaulting to
  drawn, as the original. The research item, when it's made, carries the same three choices for its own pod.
- Both draws (the sector's and the load's) are made whatever is chosen, so a chosen pod doesn't change any random
  number after it: the same seed plays the same elsewhere.
- In a network game the original's draws are kept (the choices are a single-player rule until the match carries them).
- (The owner, round 475) A requested pod is asked for in the research panel or as a Build List item ("it could work as
  either and this could be a toggle"), then its landing sector is picked on the war map ("as per always, everything is
  a setting or an option"; "that would be more intuitive for gameplay as well"). The settings of this round are the
  rules for every pod until then, and the request's defaults after.
- (The owner, round 475) A custom campaign's pod rules stand: "some of those settings like pods and pods waiting period
  etc can all be settings that can be strictly set in custom campaigns setup files so that it follows what the creator
  sets and isnt overridden by these". Its pod count, hours, sector, load and units are over a mod's and the player's;
  what it leaves out is the player's to set.
- (The owner, round 475) A port to the PS1 through the new homebrew dev kits and engines, "a super far future idea",
  at the very end of the list with the other very lasts (V034-PLAN.md "Far future", TASKLIST K7).
- The menu's rows step through the original's eight pod sectors and its three different loads (its fourth repeats the
  second); any sector and any list of units is set in the ini or a mod.

## Round 474

- Build List tips are an option, `[Modern] "Build List tips"`, and on by default at 1, an exception to "new options
  off by default" that the owner made: "the first with the name and description in the tooltip is the best of the two
  I think so that should be default, it should help players understand the game better". 0 is the name, as the original;
  1 is the name and description; 2 is the description alone. The description is the type's information-page text
  (unitData infoPage), the same text the war map's information page shows, so mods that change that text change the
  tip too. It is wrapped to 240 pixels because the tooltip box only breaks lines at '\n'.

## Round 473

- **An editor's pod harms nothing**: its landing blasts are heard and scorch the ground as the original's do, but their
  damage is left out in the editor, as a placement tool shouldn't destroy what's being laid out. In play a pod's
  blasts are as the original's.
- **A pod request carries its sector and load** (the owner's ask, V034-PLAN.md 2.23): random as the original where not
  chosen, so the original's behaviour is the default of the new one.
- **Both factions in a Build List only with each type's own half of the icons** (the owner, V034-PLAN.md 2.25): Human
  types grey, Martian types green, whichever list they're in.

## Round 472

- **The leftovers are the Martian file's Human types only**: dumped, the Human file's Martian pictures are proper
  Martian renders, so only the Martian file's Human pictures are filtered.
- **Filtered by default when coloured, unfiltered on request**: "Other side's icons"=1 filters them, and a new 2 shows
  them as they are (the owner: "there might be use cases for them all").

## Round 471

- **The grey icons are the Human side's; the Human units among the Martian green ones are leftovers** (the owner's
  reading): kept in the files, noted to be filtered out of anything that offers icons (V034-PLAN.md 2.22). Until then
  the editor's default for the other side's types stays the grey set, which never shows them.

## Round 470

- **Every icon set kept for a use** (the owner: "there are also some unit icons like the first set you showed which
  are greyed out rather than active, there might be use cases for them all"): grey for "can't build" and, by default,
  the other side's types in the editor; the coloured set's other-side pictures as a choice; the empty placeholder
  frames as room for new icons. None is dropped.

## Round 469

- **No large mini-map on the war map** (the owner: "no large minimap on the warmap, we only needed that on the battle
  map"): M's large map is the battle map's only; a start on the war map's (V) was taken out before it was committed.
- **The other side's types go by the builder's kind**: a factory lists the other side's factories' types and a
  construction vehicle the other side's builders', so each list stays the kind of list it is, and its own side's types
  come first, as the game has them.
- **The other side's icons are the grey ones** (the owner: "I believe there are grey ones for everything as well, not
  sure why the green building icons exist, just development leftovers"): the green-backed frames are left unused.
  Noted: the queue's slot pictures for the other side's types (a second sprite set) to be checked the same way.

## Round 468

- **A screen's room goes by its list's name, not the screen's id** ("Keys room", like "Keys rows"): the names are
  already in [Menu pages] and README-MODS.txt, and a player can read them; screen ids are hex numbers from the
  original's tables.
- **The more particular value wins**: a list's own room (the player's, then a mod's) before Room (the player's, then
  a mod's), the same order as the rows caps.

## Round 467

- **A mod's page limits sit under the player's**: a mod knows its own backdrop, so it may say how tall the menus grow
  over it, but the player's own [Menu pages] values win, as their screen and taste are theirs. (Pods are the other
  way round, a mod's over the player's, since they're the mod's rules of play; menu room is presentation.)
- **The keys live in mod.txt**, beside the mod's colours and pods, not a second ini in the mod's folder: one plain file
  a mod maker already writes.

## Round 466

- **Caps only shorten** (the owner: "if the cap doesnt fit the resolution, it gets ignored"): rows a page are the
  fewer of what fits and the cap, never more than fits, so no setting can run a page off the screen.
- **Room is the menus' height in their own pixels**, the same measure the scaled menus use, so one value means the
  same at every menu scale; the lamp is avoided by setting it, not by the engine guessing at each backdrop's picture.
- **Each list has its own cap by name**, beside one for all, so a mod or a player can shorten one list alone.

## Round 465

- **One page system, not each list's own** (the owner: "push the page system into a menu system that can scale with all
  of that"): every list asks FrontEnd::PageRows for its rows, from its own count at 480.
- **The menus' layout stays 640 x 480 and centred**: the extra rows go above and below it, so nothing about a menu at
  640 x 480 changes and every hand-placed menu stays where it was; only the room grows.
- **An option, off by default**, as everything new is; on a 640 x 480 picture it changes nothing either way.
- **Every UI scale counted** (the owner: "make sure it all also accounts for the ability to scale the UI up or down"):
  the menus' room is the picture's height at "Menu scale"'s size; the maps' panels have "HUD scale" and their own
  space, which the Build List already fills. Menus below 100% wait for a menu scale that goes down (V034-PLAN.md 1.7l).
- **The extra rows are counted at the tallest row's height**, so a page never runs past the room, whatever the menu's
  style.

## Round 464

- **The editors' hand on a travelling counter is direct, not a command** (as the editors' other changes are): it never
  reaches a network game or a record.
- **Called back means the last sector reached**, not the route's start: a counter part way along a long route goes
  back one step, which is what a campaign maker leaving units on the way most likely wants; a second right click on
  nothing more to do does nothing.
- **The wheel keeps the counter's speed**: its hours to go are worked out again from the way left, so the arrival time
  a save shows stays true to the unit.
- **Ctrl+wheel grows the sector under the mouse on the drawing screen** (the owner: "have the draw mode accept mouse
  wheel to increase the overall size or volume of a sector"): the Wheel button's grow mode already did it, so Ctrl is
  the shortcut that needs no switching, and the plain wheel keeps zooming.

## Round 463

- **B opens the game's own Build List by the popup's rules**, in play as well as the editor: it is the same order,
  only quicker, so it is not an option. N and M are new keys with nothing to change in play, so they aren't either.
- **M keeps the minimap's shape** (the owner: "keeps its scale"): scaled up evenly to fit the screen, never stretched.
- **The right button cancels, Escape still sets down** (round 458's Escape kept): a U hologram cancelled takes its
  war map object away too, so nothing is left half made.
- **Longer menu pages wait for a taller layout space** (1.7l): the counts are constants, but the menus are drawn in
  640 x 480 and scaled, so more rows need the space itself to grow first; then one page system in the Menu class
  serves every list, and 640 x 480 keeps today's pages.
- **Travelling units in the editors** (1.7n) are an editor-only control, never play's: double click arrives, right
  button calls back, the wheel moves along the route.

## Round 462

- **The game's own Build Lists in the editor are an option beside U, not in its place** (the owner: "the old manual
  one could remain or be optional"): `[Editor] "Build lists in the editor"`, off by default.
- **What they make is finished at once**, as the war map editor's factories already make vehicles at once (round 373):
  the editor sets up a battle, it doesn't play one. A vehicle goes onto the battle map beside its factory and is
  saved as a moved unit; a building's war map object is made with its work done.
- **Every type the builder makes**, research and the sector's limits aside, only the queue's 32 entries kept: the
  limits are play's, and the editor is where a player sets up what play then starts from.
- **Icons for things with none are made, not drawn by hand** (V034-PLAN.md 2.20): an automated pass, a render into an
  empty slot or over a stock frame.

## Round 461

- **Every element on the battle map moves with the same Ctrl drag** (the owner: "make sure pods and buildings and all
  map elements are placeable or draggable"): vehicles, buildings, scenery and pods; a building is started again where
  it's set down (as the original starts one), so its parts, lights and ground come out right.
- **Taking a unit out of its group is Ctrl+Shift**, so the plain Ctrl drag keeps carrying the whole selection; a unit
  dropped on another group's vehicle joins it, any type with any (SAVES.md mixed groups). The save's war map objects
  stay as they were until the save's side of it is built.
- **Both place menus, as options** (the owner: "repurpose and re-use the construction vehicle and factorys building
  menus rather than a new one like that, perhaps we can offer both as options"): the game's own Build Lists with
  their icons to come as a choice beside U's text menu (V034-PLAN.md 1.7k); the text menu stays until then.
- **The pod sits in the place menu** (the owner: "we can find it in a menu somewhere, like the build menu alongside
  everything else"), first among the Martian units, a row of each page so the menu still fits 640x480.
- **Editors from everywhere** (the owner): Ctrl+F1-F8 work in the battle map editor, leaving it the way Return to
  Warmap does so nothing edited is lost; editors over the battle without leaving it (the AI's, a text editor) next.
- **The original stays the lens** (the owner): its earth with its homes moved, its artwork and borders untouched
  (2.17); its limits measured from its own files (ENGINE_LIMITS.md); duplicate per-faction icons one render recoloured
  in time (2.18); its files cleaned of padding and laid out for both executables in the far future.

- **Other games, in the far future, bring the engine's own factions** (the owner): the simplest possible, standing in
  where no game's files are there (V034-PLAN.md far future).

## Round 460

- **Notes go where their subject is** (the owner: "properly split notes between markdown documents like sieve ideas or
  battlemap ideas"): Sieve's in SIEVE-PROJECTS.md, the battle map's in BATTLEMAP.md, earths in MULTIVERSE.md, saves in
  SAVES.md, every idea marked noted, done or built. Each round's changes in three places: PATCHNOTES.md (thorough),
  DISCORD.md (short, for players) and README section 15 (the guide), kept agreeing.

- **Placed groups stand in formation** (the owner): a triangle up to ten, a grid past that, the hologram showing it;
  the original's own placing (Place) is left to the battle, the editor sets its units itself.
- **Orders in the battle map editor already work** (the owner: "sort of already is"): both sides orderable; the
  editor's pause and replay come next.
- **A battle map can come first** (the owner): a game opening on a battle map, the war map after it, is planned as a
  custom campaign's choice (V034-PLAN.md 5.5).
- **Ctrl + drag moves, a plain drag still selects**: the editor's drag needs Ctrl so the battle's own box selection
  and orders stay as they are; it takes the selection the unit is in, else its group, as Insert does.
- **A drag's undo shares Ctrl+Z with the ground's**, each undone in the order made.
- **War map buildings in play find their own place** (the owner): a constructor in the sector, the battle's AI
  placement rules choosing where; the editors drag them where they like.
- **Undo in play is single-player only** (the owner: "provided it isnt online"), built on the records' replay.

## Round 459

- **+ and - go through the save's own form** (as the save editor's rows): found by the lead's id, so the war map's
  counter and the save's object always agree; the counter stays selected so the keys can be pressed again. 1 to 256.
- **Mixed groups are the original's own** (the owner's hex editor test): each unit's type is its own in the save.
- **Addresses as scales is Sieve's** (the owner: "this has to be noted in sieve ideas for when I boot up sieve"): kept
  in SIEVE-PROJECTS.md in his words; WoWEngine's per-block widths are its first case.
- **The extended save is versioned a block at a time** (the owner): each block's counts as wide as it needs, the
  original's widths kept wherever they suffice (SAVES.md).

## Round 458

- **The hologram is the unit's own model, cut out once** (CutOut, as the Colours page's models): a held unit isn't
  added to the battle until it's set down, so nothing fights or is counted meanwhile; when none of its kind is on the
  map to cut out, the space it takes is shown instead. Escape sets it down where U was pressed rather than cancelling,
  since the war map's counter is already made (cancelling would need the counter taken off again: later, with 1.7).
- **An option, off by default** ([Editor] "Place by hologram"): U places at once as before unless it's on.

## Round 457

- **A view setting has three layers** (the owner: "different settings and general settings as well as default
  settings, all settings can be restored"): the general one ([Editor] "Earth view", kept by the drawing's View), a
  screen's own if set ([Editor] "Preview view", -1 to follow the general), and the default (the settings table), which
  Restore every setting goes back to. Other screens' views follow the same pattern.
- **The zoom into the drawing is an option, off by default** (new things off by default): its length in milliseconds.
- **The map read as a health bar** (the owner: "I always viewed the map as a sort of health bar between 2 players with
  potential neutral sectors too"): the skirmish previews colour sectors by side, the classic green for the Humans and
  red for the Martians, customisable; neutral grey. Only where the window has room (V034-PLAN.md 2.12).
- **The original's 30-sector save form is the bridge** (the owner: "what we can plug in to it at most, that is our
  goal, from there everything else is our engine and beyond"): as much as fits the original's form is written in it;
  only past that does the engine's own form take over.
- **Saves are always repaired, updated and sorted** (the owner): no save left unreadable; old ones brought up to date
  with the original kept; each detected for its game, campaign, mod and earth (V034-PLAN.md 2.15).
- **Neutral sectors are a factor for generation** (V034-PLAN.md 2.13): not yet in the generator; the game itself has
  them (owner 2, "no one").

## Round 456

- **Taking a unit in hand first person is end game, not far future** (the owner's word): V034-PLAN.md 4.6, after Walk
  about and the free camera; the PC files' unused Martian HUD looked for first; the PlayStation game only an example.
- **Placing shows a hologram** (V034-PLAN.md 2.10): the editor first; in play an option, the original's outline kept by
  default.
- **Mirror and flip move places, never the picture or the text** (the owner: "not the render / text but where everything
  is on the screen"): the drawing's bar, colours and status swap sides; the map stays as drawn. Ini options, off by
  default; the drawing first, every screen's in time (V034-PLAN.md 2.9).
- **The size slider replaced Brush - and Brush +** so page one keeps its width; [ and ] still step it. Switching
  map / screen keeps the brush the same size on screen.
- **Mirror copies left onto right** (Shift: top onto bottom): the copies get new numbers, sectors across the middle stay
  one, and the homes are mirrored so neither side starts better placed.
- **Ctrl+F4 from the drawing asks for a made drawing**: an unmade drawing's numbers aren't the earth's yet, so it says
  to make it first rather than open a battle map of the wrong sector.
- **Moving a home in a running game waits** (V034-PLAN.md 1.8): the homes decide the end of the game, the AI's target
  and two borrowed battle maps, so it needs the earth made again under the running game; it's done after the editors'
  flow, not squeezed in.

## Round 455

- **v0.3.4 isn't cut at Phase 8** (the owner: "we wont be ready for the next release until we are thinking of looking
  at the far far future ideas"): the plan is worked through until its far future section is next.
- **Every tool a function first** (the owner: "everything can always hook into and or call everything freely"): the
  tool lives in the core without SDL, takes a picture and gives back an undoable stroke; the screen, a text script,
  the command line and the tests are its callers. The drawing is the first; each editor follows as it's reached.
- **Scripts are plain lines, not a language yet**: a word and its numbers, `repeat` the only control; the scripting
  language of SCRIPTING.md can call the same functions later. Shares (`40%`) so a script fits any earth's size.
- **The bar has two pages, not more rows**: at 640 x 480 in German the bar already took four rows; More tools (or
  Tab) swaps the painting tools for the sector tools, the earth's own buttons on both.
- **The wheel's toggles are three buttons** (the owner: "all these binary toggles add up to simple tool
  combinations"): Wheel (zoom / add / grow), Random (on / off), At (mouse / selected); taking out and shrinking are the
  wheel down. Zoom stays on + and - whatever the wheel does.
- **The editors are one full-screen flow** (the owner, round 455): generate, click a sector, its battle map, its
  editor, and back, with view and editor modes cycled by key (V034-PLAN.md 2.8); agents test the whole flow at the end
  of the phases (8.1).
- **Lock is not an undo step**: it changes no pixel, only what the other tools may touch.
- **One engine to every engine is far future (K5), codename Game Hook** (the owner's name; it grows from HOOKS.md's Game
  Hooks files): possible in pieces (a role list, each game's map made by hand,
  rules translated, chains through the Sieve); the maps hold no game's data, so they can be shared where the games
  can't.

## Round 454

- **Add sector is the default tool, Place sector a second one** (the owner: "the way you have it now can be one tool
  and this which is what I meant first, another, the default tool").
- **The jelly keeps areas, not pixels**: each sector is a weighted point whose weight grows or shrinks until its area
  is its target (its old area less its share of the new sector), the points springing to their middles, so the
  sectors bounce and settle, each one piece; the land's outline is never moved. Keep shape (0-100%, the owner: "a
  tool slider 0 - 1 etc or toggle") is a pull towards each pixel's old sector; it's a button that cycles five steps,
  as the bar has no sliders yet.
- **The animation is not a stroke until it ends**: the mouse is ignored while it runs, and the end writes one stroke,
  so one Ctrl+Z undoes it.
- **30 sectors stays the most for now** (the owner: "if you try to draw twice at 30 sectors it can warn and then make
  a larger map than the original could handle"): the original's save form and the war map's tables hold 30, so the
  warning is in and the larger earth is planned (A12, V034-PLAN.md 1.10) with a save form of the engine's own;
  hooking the original for more is K4, far future.
- **The Discord campaigns forum needs a relay or a public index**: a bot token can't ship in the game, so the owner
  runs a small read-only bot or mirrors the posts to a public file; authors agree to be listed (A13).
- **The drawing's tools become toggles that add up** (the owner: "all these binary toggles add up to simple tool
  combinations"): planned as V034-PLAN.md 1.11, with Claude's ideas listed there for the owner to choose.
- **v0.3.4's order of work is V034-PLAN.md**: eight phases, a task list each; TASKLIST keeps the history.

## Round 453

- **The editors' keys are Ctrl+F1-F8, not F1-F3 alone** (the owner suggested F1/F2/F3 "like the economies"): the war
  map's F1-F5 are its views, and the war map editor is the war map, so Ctrl keeps both. The list is always one
  button away, so the keys needn't be remembered.
- **A game being edited stays open behind the other editors**, as a briefing keeps the war map: Ctrl+F3 brings it
  back. Starting the earth as a game for the editor goes through Start New Campaign (its slot chosen as any), so
  nothing is overwritten unasked.
- **Homes are numbers of the earth as made**: a drawn earth's numbers close up where one isn't drawn, so the drawing
  maps its homes the same way when it's made. A home on a number the earth hasn't is the generator's choice again.
- **New seed asks once if the drawing isn't made yet**, as Esc does, and is undone through the earth's own history.
- **v0.3.4 aims to be much stronger than v0.3.3** (the owner: "the release was a lot more weak than it could have
  been given all the new systems"): TASKLIST "v0.3.4: check everything over" lists every system the owner asked
  about, as built or not yet, to check and finish before the owner's testing.
- **The owner's new ideas are noted, not built this round** (as asked: "you note the new ideas and we implement them
  afterwards"): the seam brush (A8), the editors' look and right-click tools (A9), the render style button (A10),
  dragging in the editors (A11), war map pictures from the relief (O3), the BSP view as an option with a free camera
  on the pause (H1), the flythrough (V9, noted since round 411), several bases in a skirmish (28b, needs 4 sides).

## Round 452

- **The earth editor's preview draws thick lines** (the owner: scaled down they "fade or blend together"): borders
  found at the preview's size, not the earth's, and the drawing's colours.
- **Factions as plug-ins is a far-future direction, noted, not started** (TASKLIST K2): the engine apart from its
  factions, any faction in any slot unless a scripted campaign needs particular ones, factions converted from games
  the player owns, the state space counting them. Selling it as a tool is the owner's thought only; the rights come
  first.
- **3D rotation of the battle map and the BSP buildings drawn are not built yet** (the owner asked, round 452):
  Walk about (F8) is the 3D view there is, of flat cut-outs; TASKLIST H1 and Phase 6c hold the rest.

## Round 451

- **The war map editor is a simple drawing program** (the owner: "I can't make heads nor tails of the war map
  editor"): the sector map in flat colours with thick basic lines, over the whole window, not the 640 x 480 in the
  middle. The old point-moving editor stays, as "Reshape by points" on it.
- **Nothing is made again while drawing**: the earth is made only on Make this earth, so a stroke never turns into
  a new world (the old editor's N, a new seed, and R, its edits reset, were what did that).
- **A drawn earth is a picture beside its line** (`drawn=`, Multiverse\Drawn): exactly as drawn, the seed making
  only what a picture can't (relief, names, homes, borrowed battle maps). It can be painted in any paint program;
  it travels in its mod. Without the picture the line makes the seed's earth.

## Round 450

- **The Skirmish menu says "Faction: Humans", "Enemy: Martians", "Role: defend the base"**: three short rows, not
  one long one (the owner: "just Faction : Human etc works better").
- **Same-faction battles are requested, never drawn**: the Enemy row (or `civil=1`) asks for one; left random the
  enemy is the other faction, so the seeds and records made before play exactly as they did.
- **A battle's hour moves to More choices** to keep the menu inside 640 x 480.
- **Random campaigns stay regular** (`civil=0`); a civil war's random campaign is still to come.

## Round 449

- **The v0.3.3 trailer is made from the engine's own footage**, by the first trailer's tools and rules (TRAILER-033.md).
- **Made battle maps are left out of it**: still experimental, they don't look finished yet; a later trailer shows
  them once their ground and scenery are done.
- **Battles are shown in daylight, at a Human-held sector**: the night's green shading and a Martian base's red weed
  are the original's own, but the land's own colours show the game best.

## Round 448

- **v0.3.3 released** (being published as round 448 began) by the owner from run 46839578473 (commit 5ddc666: Windows, Linux and macOS all green), the
  Discord and Steam notes made by the release. The version is now 0.3.4.
- **No updater to turn off**: v0.3.3 has none. The one coming in v0.3.4 is off by default (round 446).
- **The workflow's Node.js 20 warning is harmless**: GitHub runs actions/checkout@v4, upload-artifact@v4 and
  msvc-dev-cmd@v1 on Node.js 24 already; moving to their newer versions comes after the release, not before it.
- **All systems joined, for reference**: docs/SYSTEMS.md says how each system connects to the others and to the
  original game's files (the .nsb scenery and the generators among them).

## Round 447

- **Every conversation's notes go into the docs.** Ideas into TASKLIST.md (or the design doc they belong to:
  SCRIPTING.md, STATESPACE.md, TRAILER.md, MULTIVERSE.md), decisions into this file, each round, with the zip.

## Round 446

- **Release 446 as it is (v0.3.3).** Recommended and agreed: fully checked, everything new off by default; the
  repair guidance and the rest wait for the rounds after it. Once it's out, the version goes to 0.3.4 so later
  builds can't be taken for the release.
- **Everything new off by default: checked.** A first start (an ini with nothing of WoW Engine's, a new install or a
  WoWRevived one taken over) applies Presets' "As the original game" to every setting and turns "Modern options"
  off (src/main.cpp); the switches whose table default is on (selection keys, more save slots, battle zoom, upgraded
  buildings in battle) are off until the one button in Game Options. Tools' runs are left alone. Nothing goes online
  unasked: there's no updater in v0.3.3, the HD movies download only from the launcher's button (in the game only
  with "Downloads in the game", off), and multiplayer connects only when a player hosts or joins.
- **Discord rich presence stays on by default.** The one exception, kept by the owner: it's WoWRevived's own (the
  same application id and texts), talks only to the Discord app on the player's own computer, does nothing without
  it or off Windows, and is switched in Game Options or `[Modern] "Discord rich presence" = 0`. Optional always,
  as the principle asks.
- **The updater (v0.3.4) will be off by default**, as every new thing is.
- **Disc images are never downloaded for the player.** Asked about fetching the game's BIN/CUE images from
  archive.org as a last resort for broken installs: not done. The game is still under copyright, and the launcher
  fetching it would be handing out the game. Repairs use the player's own discs or images; the release notes and
  README say the game's files aren't included.
- **Repair guidance for broken installs: after the release.** The launcher's Install again or repair already works
  from discs or images; a clearer path when files are missing ("insert your disc, or choose an image") comes in the
  first rounds after it (TASKLIST R6's neighbour).
- **Patch notes for Discord and Steam are made with every release** (tools/make_release.py, the store-notes
  artifact), from docs/RELEASE-NOTES.md.

## Rounds 438-445

- **New big systems wait for after the release.** The scripting language, new looks and worlds, the Tour and eras
  are designed and noted (SCRIPTING.md, TASKLIST M1-M2, O7-O8, E3b-E3c) but not built before v0.3.3: each needs
  several rounds of making and proving, and the checks of rounds 439-441 showed how much proving such systems need.
- **The game stays the same in essence.** The same sides, units and aims; the variety is in where and how it's
  played, every bit of it an option a seed or preset can reach.
- **No Human pod equivalent for now** (round 438): only the Martians' pod as it is, until the sides are balanced or
  the frame holds more.
- **The red battle maps are the original's rule** (round 439): a sector's shading follows its Martian infestation;
  checked against the original executable on Windows (TASKLIST C9).
- **Made battle maps stay experimental and off by default** (round 439): they keep the original's sea and are
  joined for vehicles; scenery, ground painting and one standoff seed are still open (TASKLIST D2).

## Round 568

- **The owner: "each and every boolean option, mod or ability crossover, toggle or anything is like another 2 to the
  multiplication"; "counting every setting vs not counting settings can be an option / toggle, off by default, just
  keep the base game setups, but another cycle to that toggle would be the amount of game setups, amount of
  playthrough combinations which would be an absurd absurd number"**: Data Analysis' Counting row, off (the base
  game's setups) by default, then every option (each [Modern] on/off a factor of 2), then every playthrough. The
  README's banner keeps the base count.
- **The owner: "the name of the button ... should be words not numbers for the graphs button, data analysis or
  something like that, something that applies to both factions and general UI in the text ojd as the type"**: Data
  Analysis, an engine text (five languages), for both sides; the screen's heading the same.
- **The owner: "I wonder if we could make a menu editor like the other editors, do we have a function key number
  spare to use? ... That would complete the circle and give everything an editor"**: Ctrl+F11 is spare (the switcher
  has Ctrl+F1-F10); the menu editor planned there, on WoWEngine.ini's menus (V034-PLAN 5.11).
- **The owner: "f11 and f12 should be free and maybe we should explicitly use them ... make sure it is easy to add new
  function keys as mods or macros"; "We can find a use for F12 eventually"; "the F1-5 keys can serve purposes in the
  editors as the viewer as well"**: noted as 5.11: on the war map F6, F7, F10, F11 and F12 are free; new views on
  them, all rebindable, and keys a mod or script can bind; the views' economy adjustable in the war map editor.
- **The owner: "windows and mac keep failing their build chains ... something you could look at after the rest of
  this phase"**: 5.12, after Phase 5.
- **The owner: "we also have room to prepare an android and iphone port"; "we could make the launcher download the
  different bins/cues if you dont have them, as a maybe at least"**: the mobile build noted for later. The download
  stays out, as decided before ("Disc images are never downloaded for the player"): the game is still under
  copyright, whatever its abandonware standing, and the launcher fetching it would be handing it out.
- **The owner: "at some point need to look at using the vox folders ... to train an AI model ... to reproduce martian
  and human voices if possible through AI voice systems, but that is a far future idea"; "fix that missing vo line
  noted in the main readme"**: noted in V034-PLAN as far future. A cloned voice is the voice actors' own: it waits on
  their or the rights holders' leave, and anything made would run on the player's own files, not ship.

## Round 569

- **The owner: "continue and try to finish up phase 5"**: 5.7's last piece, the homes' own strength (homestrength=,
  the wheel over a home), then 5.9 and 5.5's battle maps at other sizes.
- **The owner: "that is also a good point homes strength, can regular buildings and things like pods be destroyed if
  you attack them long enough"**: they can, as in the original (scenery takes damage and falls), but come back at the
  next battle; keeping them fallen with the save, building the map's own buildings and rebuilding a sector's from the
  economy are planned as options, each off by default (V034-PLAN 5.13, in the extra step after Phase 5).
- **The ground patch check** (Package's BeyondTheOriginal) read the CLS's vertex count as its patch count, so a
  301 x 301 map was wrongly reported as past the 65,535 patches; it counts the patch offset table now.

## Round 570

- **The owner: "continue and try to finish up phase 5"**: 5.5's and 5.9's larger battle maps. A made battle map
  (lands=1-4) can be made larger than the map it borrows, mapgrow=100-200 (the earth editor's "Made battle maps'
  size", 25% a step; 100, the default, as before). Only larger, never smaller: the war map and everything it keeps
  (each side's sites, the entry points, the units' places, broken bridges) stays on the borrowed map's scale, and the
  battle map scales it in when it opens and back out when it hands the battle back, so a place taken there and back is
  the same place and every save reads as before. With Battle map sizes: by sector size (mapscale=1) a map grows only
  up to its sector's share of the land, so a large sector gets a larger map and a small one stays as it was.
- **A larger map is painted by blocks** of the borrowed map's ground, not draped with its picture (the picture is the
  borrowed map's size), and the original's towns aren't moved on it (lands=3 and 4's town moves are for maps of the
  borrowed size); its scenery is moved out with it, every object and each bridge's two ends.
- **Left of Phase 5**: 5.5's groups for large multiplayer games (5.5's last piece), and 5.1's note (the computer's sides
  as one AI) is covered by 5.3's bots=own, so 5.1 is done.

## Round 571

- **The owner: "continue and try to finish up phase 5"**: 5.5's last piece, groups for large multiplayer games. The
  battle's grouping already has the group keys (round 198), groups up to 256 units (round 459) and teams (round 553);
  what grows unmanageable with many players' groups is the group icons, one per group, filling rows of the screen.
  [Modern] "Group icons" (0 off, the original's; 1 by type when they'd take more than a row; 2 always) puts each unit
  type's groups under one icon with their count; a click selects all of them, Shift adds them, a second click looks at
  them. On Display Settings beside the HUD's other rows. Phase 5 is done but 5.10's carrying on the battle map, 5.11 and
  5.13, the extra step after it, and 5.12.
- **The owner: "towards the end automate the process during installtion to extract and re-encode everything with
  better RLE plus huffman encoding to ensure that the filesize of the overall installation is smaller than the original
  files"**, "because early tests of the C# WoWViewer RLE encoder ... encoded more efficiently than whatever they used to
  use"; "we might also want to end up leaving the files loose rather than repacking them into the .wow archives, plus
  stripping the .wow archives down to just containing the names and header data"; "or we could repack the .wow archive
  in the case of the original executable, but if I recall the original executable definitely accepts loose dat files,
  but for the sfx or vox folder it needs an audio or music folder instead of sfx or vox ... it should be noted or we can
  check"; "repacking after re encoding might be the best choice there by the way". Planned as V034-PLAN 7.9 (Phase 7,
  towards the end): an installer option, every file checked to decode the same and the total checked smaller before
  anything is replaced; loose files or the archives packed again, the original WoW.exe's folder names checked in its
  listing first. Only the player's own files.

## Round 572

- **The owner: "we should make it record all states too so that you could replay or join and control and swap
  factions in a demo state, ie press a key and take control of a demo idle game then swap to th side you want to
  control, just once or twice then it gets set I reckon, thoughts?"**; "so that if you watch a match you can replay it
  quickly or join it with a favourite seeds system and recent seeds system similar to sieves"; "plus one could pause an
  idle demo as why not the control exists already". Then: "you can even randomly pause an idle screen battle, or any
  old battle, or jump in and play the idle screen battle, plus the seeds for the battles are logged so you could have
  favourite seeds or recent seeds the system has seen"; "we have all the features already, just need to make sure they
  are hooked up properly and log the seeds accordingly, ie recently seen seeds and favourites".
- **Done as**: [Modern] "Demo battle keys" (on; the Demo battles menu): Space pauses a demo, Enter takes it over (Enter
  again for the other side until the player's first order, then it's set), R plays it again from its start, F keeps it
  in SaveGame\Favourites.txt. Every demo's line goes in SaveGame\Demos.txt (the last 50), and the seed book reads
  favourites first, the games played, then the demos seen. [Modern] "Pause key" (on; Display Settings): the Pause key
  holds any battle that isn't a network match's.
- **The take is an order** (BattleTakeSide, carried out at the start of a tick as every order is), so it's in the
  record; the record says the battle began with the computer on both sides ("ai both"), and a replay begins so and takes
  the side at the same tick: a taken-over demo's record replays with every checksum agreeing (added to tests/records).
  The war map's view goes with a swap (as Side swap's H), so the debriefing and result are the side played; the group
  icons follow the side viewed (Side swap's H had none for the other side).
- **Not yet**: joining a replay part way through (watching a record and taking over from where it is) needs the
  playback handed over to live orders; noted as V034-PLAN 5.14's next step.

## Round 573

- **Battle map carrying** (the rest of 5.10, as the owner set it out in rounds 563-565: "a flying machine can carry 2
  handlers or individual units, but it would look like one, the latest one"; "use existing controls like the right
  click menu to unload on land for boats that have to get close to land or for the martians that also equally have to
  be flying over land"; "it could perhaps just not fire back while carrying those units"). Done as: an attack's carried
  groups start the battle aboard their own route's carriers, whole groups, up to each carrier's load; the last one taken
  on drawn over the carrier as its group icon with the count (a picture over it rather than hung under it: the models
  aren't joined yet); Unload on the right button's menu and U, only over land (a flier) or within four cells of land (a
  boat); riders die with their carrier and leave with it; the carrier holds its fire loaded. Each an option: [Modern]
  "Carried in battle" and "Loaded carriers hold fire" (both on), on the Carrying menu.
- **Not in skirmish battles yet**: a skirmish's record replays the battle from its seed, and the record doesn't hold the
  carriers' rules, so carrying in a skirmish battle would replay differently; kept off there until the record carries them.
- **The owner, this round: "when all the work is done and in with the next zip, make sure the readme section 15 and
  general patch notes are up to date and give me an overview of what ramains / that way we can make sure everything
  stays up to date documentation wise everywhere".** Done with this zip: section 15, the patch notes and the round's
  other notes checked against what's in, and docs/REMAINING.md given a current overview at its top (what's left of
  V034-PLAN, phase by phase), to be kept with each round from now on.
- **The owner: "make sure the text in that menu has the same backing as most options so that it always looks right,
  this is done in other menus around text at points and should be done in general, the carrying menu"; then "that is
  too wide and isnt the same behind image as all the other buttons"; "you don't need a stretched toggle red cross but
  yes on the backing described as glass".** Done in general (Menu::RowBacking): a text block takes the menu heading's
  glass (the backing the rows sit on), as wide as the heading, the rows and the bottom button, and where it is, made as
  tall as the text over the darkening it already had; no plate or frame of its own. Wrapped to that width.
- **The owner: "they dont need top and bottom sections or they could use bottom and mid sections look whole ... it
  should always connect the white at the edge properly ... you keep messing up the menu edges by using top and bottom
  sections at the wrong places, most if not all of the new stuff should be a regular back".** Done: a text block's glass
  is its middle section only, repeated down its height (Canvas::DrawSpriteMiddle), with no top or bottom edge, so its
  white side edges join the heading's and the rows' above and below. To keep to from now on: new menu pieces between
  rows take a regular (middle) back; only a menu's own first and last pieces have edges.
- **The owner: "there is a standard for menus that should be followed and is set somewhere I believe ... in a markdown
  file I think".** It's MODERN.md "The menus' backings" (update 347): the square see-through backing for every row but
  a menu's last, the rounded one only on the bottom button. The text blocks now keep to it (MODERN.md has round 573's
  note under it), and README's Menus paragraph says the same.

## Round 574

- **Carrying in skirmish battles** (5.10, round 573's note "not in skirmish battles yet"): the seed line holds it,
  carry=F:B (the Flying Machine's and the Ironclad's loads, 0-5 each; 0 that carrier doesn't carry), so a skirmish's
  record replays the same. The attackers' land units ride the attacking carriers as in a campaign attack (one route
  for the lot). More choices' Attackers carried row sets it from the ini's loads. In a skirmish, "Loaded carriers hold
  fire" is always on (the record doesn't hold the ini's setting).
- **Set down beside the carrier**: the riding groups left `units` before SetUpGrounds, so they had no ground costs
  (every cell refused, and taken as airborne) and Place put them wherever its last fallback found; SetUpGrounds now
  counts the units aboard too. At 640 x 480 a battle's More choices drops its description for the new row, as it
  already did with more sides or bots.
- **The owner, this round: "continue and lets see if we can get phase 5 finished up and discord integration for custom
  campaigns might end up moving further down the phases in the end we will see, take note of that".** Noted: 6.1
  (custom campaigns from the Discord forum) may move to a later phase; it stays 6.1 in V034-PLAN.md for now, marked as
  possibly moving. The work goes on with the rest of Phase 5.

## Round 608

(The owner: "excellent work, repo updated, go ahead with step 3, both bonuses as options."; earlier: "having a station on both sides of every track could offer its own bonus to the economy as well" and "both bonuses as options".)

- **Two options, both off by default** (they change the game's balance, as the other Modern Gameplay rules that do),
  on The map's buildings page with Railway stations, and only with it on.
- **Station production**: a sector's production (its factories' and construction vehicles' building, as the
  resource ratios speed it) goes 10% faster for each station standing there and 10% more for each pair, two
  stations facing each other across one pair of tracks ("a pair more"). One station: 1.1 times; a pair: 1.3.
- **Reinforcements by rail**: on the war map, a land unit's leg from or to a sector its side holds with a station
  goes half again as fast for each end so served, twice as fast between two such sectors (sectors 8 and 10, 16 and
  19 on the game's own map). The route's time is set as it starts, the attack label's hours with it.
- **The Humans only** (the engine's reading, open to change): the Martians run no trains, so neither bonus is
  theirs, nor a Martian-held sector's; a civil war's two Human sides both have them.
- **Which stations count**: the battle map's own (the game's four sectors, one each) until a battle there with
  "Scenery stays destroyed" counts what stands at its end, stations built or knocked down in it included; kept
  beside the save (SaveGame\<save>.stations). Without "Scenery stays destroyed" every battle sets the map's own out
  again, so those are what count. A made land (a Multiverse earth's lands=) has none yet, and a network match none.

## Round 607

(The owner: "my thinking was that its rotation should snap to the railway track itself ... If they are placeable, detectable and we can determine their rotation, then snapping the model to them at a fixed distance to ensure the platform sits next to the pair of tracks should be easy enough."; then "that also means stations can't be built away from a railway track, so it should show red everywhere except a point it can snap to / users should also be able to rotate it to place it on either side of the tracks"; "having a station on both sides of every track could offer its own bonus to the economy as well / Yes I believe they are all always double and I don't know if they can be drawn as single? But if they can we can just take note of it for now. / Yes generated railways will become a part of the seed, we should also ensure they actually flow from battlemap to battlemap as if they were connected rather than separate pieces, ie : the tracks all connect to each other as best as they can as it can't be absolute the way things are currently due to the square/rectangle nature of the battlemap vs the whatever shape of the warmaps sectors."; then "so for a single track system the given painted track would have to be reused or cut in half accordingly / both bonuses as options, go ahead with steps 1 and 2".)

- **Railways are data, read from the ground**: every map's ground cells say what they are (the .ATM's low nibble),
  and the railway bed is its own kind, 11, a band about 5-6 cells wide under each double track (up to about 10 in
  sector 12). core/Railways traces each band's middle as a line of world points (following the band across its
  width a step at a time, through road crossings and short gaps, extended to the map's edge where it nearly reaches
  it), checked by eye on all 30 maps. A made map with ground cells has its railways the same way; the editor's
  railway brush adds its own lines (the brush paints only the picture).
- **Snapping** (the owner's own plan): a station is placed only beside a railway, at a fixed distance from the
  pair of tracks' middle (100 world units, so the platform's edge comes beside the outer rail), turned to the track,
  where the track is straight for the station's length and its ground is clear (no water, roads, river banks or
  another railway under it). Anywhere else the placement is red. **Either side**: X or the mouse wheel while placing
  puts it on the track's other side.
- **Every degree**: the station's picture is made for each of the 360 headings, each the first time it's shown
  (round 606 made 72), so a station faces its track exactly on any map, made or edited.
- **The four sectors' stations** are now given as rough points and snapped as a placed one is, so they follow the
  traced line rather than hand-measured places.
- **Single track** (the owner: "for a single track system the given painted track would have to be reused or cut in
  half accordingly"): the original's railways are all double; a single track, if one comes, would reuse the painted
  track or cut it in half. Noted only.
- **Both bonuses as options** (the owner: "both bonuses as options"): more production for each station (a pair,
  one each side of a line, more again), and faster reinforcements over the railway; each its own setting, to come
  in the next steps with railways made from the seed and running on from sector to sector "as best as they can".

## Round 606

(The owner: "I was thinking to begin with you could create the railway station and see if you can make it look good in the world. Question first, does it render as the original does when 3D is off? If so we will need a version to support that format as well."; then "go ahead, as it is the 1900s I would expect a fairly small rail platform with a roof, platform and building. try to match the original style as best as possible.")

- **Both pictures from one model**: the original draws buildings as IOBs, pictures made beforehand from a fixed
  angle with a few points for lighting and sorting, not as 3D models; so a station that looks right with 3D off has
  to be an IOB. Rather than drawing one by hand, the engine makes it from a model of flat painted faces
  (core/IobMaker): the faces seen from the game's angle are drawn into the picture at a pixel a world unit, each its
  own patches lit flat by its own normal, as the game lights its buildings; and every face, the unseen ones too,
  becomes the Walk about mesh. One model, both views, the same building.
- **Every heading**: a railway runs at any angle, so the station is made for 72 headings (5 degrees apart), each its
  own gtype (0x7E00 on) and file name, made in memory the first time it's asked for. Nothing is written to the game's
  folder.
- **The style**: a small country station as the owner asked, the size of the game's cottages beside it: a platform of
  brick with a white edge, a canopy on four posts with a fretted valance, a booking office of red brick with a slate
  roof, quoins, sash windows, a chimney; lamps, a paling fence and a name board. Its colours are the game's own
  buildings' indices (the terrace's bricks 4, 12, 21 and 15; its slate 193; its glass 169 and 49), checked in game at
  noon beside sector 8's town; the slates streaked as the originals' are.
- **Which object**: OBJ.ojd's type 59, "OTYPE_RailwayPlatform", is in the game's tables but never used. The station is
  that type, given a cottage's armour and parts so it fights and burns as a house does, with one more number, its
  heading, in the .nsb and the editor's scenery files.
- **Where**: by hand, one a sector with a railway where a stretch is clear of roads, rivers, bridges and towns
  (sectors 8, 10, 16 and 19), each set from the ballast's edge in the ground picture (its world point found by
  searching heights, since Landscape::ScreenYToWorldY is only near) so the platform comes to the track on its own
  side of a double line. Checked in game, each one.

## Round 605

(The owner: "v0.3.4 is out, raise the version to 0.3.5" ... "so we need to make sure users can shift click multiple turrets / as well as check the mined wire walls and the cheat time values display"; the players' reports: "I can't seem to select multiple defence guns at once, which makes my preferred tactic of selecting a load of emplacement guns and manually firing in front of advancing martians impossible to do"; "Mined wire walls seem really buggy, they don't trigger half the time, and when they do, the whole of the wire blows up rather than breaking up piecemeal like in the original"; "Using the "youlikeit" cheat to get maximum efficiency doesn't display the correct build time values when on the battle map, i.e. a small defence turret will say 4.6 days to complete when in battle, but then on the war map will correctly say 4.0 days to complete".)

- **The version**: 0.3.5 (CMakeLists.txt), the update number 605. RELEASE-STEPS.md's step 8 done.
- **Several guns at once, by Shift**: Group keys and Shift select already had Shift adding to a selection, but only
  vehicles to vehicles. It now adds defence guns (constructions of category 2 or 3 with a weapon, BattleMap::Armed) to
  defence guns too, as part of the same option rather than a new one, since it's what Shift was already for. Guns
  are not merged into a battle group as vehicles are (a group of buildings would be the engine's invention): each
  gun's own group is selected, and the orders already go to every selected group. Vehicles and guns are not mixed,
  so a Move never reaches a gun by surprise; a drag box prefers vehicles, and takes guns only when it holds none.
- **Mined wire, from the assembly**: 0x48A8B0 makes the posts (0x1D0-0x1D3, 0x2B6, 0x2B7) crushable as mines are,
  and 0x48B630 clears it when a post's wires back are cut; the engine had left them out ("aren't in the engine yet"),
  so walkers stepped over a wire. And the death message's explosion (0x48A28E) is fired by the object's parent
  (+0x44's id), which for a post is its fence (0x48D945 adds each post to the fence's children): the blast (0x488200)
  spares the firer's group, so a post going off doesn't take the next. The engine passed no firer, so each post's
  blast (explosion 487, radius 80, posts at most 64 apart) set off the next. The fence object itself can still be hit
  and take every post with it, as in the original (its damage is the generic 0x4958B0).
- **The cheat's days**: the Build List (0x462A40) divides by the supply ratios' product, which the cheat makes 1 for
  the queue (0x4606D0) but the engine's list didn't; in battle the sector's supply was lower, hence 4.6 against 4.0.

## Round 604

(The owner: "excellent work, it is running on github now, it has passed, just the mac one has to finish next and then I can push the next release. / Please prepare the release markdown and instructions along with patch notes.")

- **Where the notes go**: the workflow's Draft release job takes its text from docs/RELEASE-NOTES.md (then
  sieve_notes.py's versions and commits), and make_release.py --notes makes the Discord and Steam text from the same
  file, so one file is the release's account. It's rewritten for v0.3.4 from DISCORD.md's lines since "v0.3.3 is out"
  (rounds 449-603), grouped as v0.3.3's were, each claim checked against the defaults (the Modern Gameplay options
  said to be off by default, as they are). The Discord split was run here: four messages, 1,170 to 1,887 characters.
- **The patch notes**: PATCHNOTES.md already holds every update's entry and ships beside the programs; the release's
  own text points to it rather than repeating 150 rounds.
- **The steps** are a file (docs/RELEASE-STEPS.md) as well as the answer, since the same steps come round each
  release. A docs-only push starts no build (the workflow's paths leave out docs and .md files), so the release run is
  started by hand with "release" ticked, which always builds.
- **The updater**: TASKLIST R6 asks that the automatic updater be off by default in any release that carries it; no
  updater is in this build, so there is nothing to turn off.

- **Noted after the round** (the owner: "note for the future that it might make sense to remove the Ctrl requirement from the function keys throughout the editor / the original warmap function keys dont use it for example"): kept for after the release as TASKLIST R13, not done now so the
  release's build stays as checked. The plain F keys are the original war map's views (F1-F5) and WoW Engine's own
  (F6, F7, F10-F12) there, so the editors' Ctrl+F keys can go plain only where nothing else uses them, or by an option.

## Round 603

(The owner: "of note the windows build failed on git and has been for a while, it doesn't fail when built locally but I figured it is worth looking at so that I can grab the release artifacts from there for the next release"; and "real disc install/ripping works fine, tested many times now. Even 3 times since the FLAC implementation. / I am actually thinking about putting out the next release sooner rather than later / Then we can get some actual bug reports from users to work with as well")

- **What failed**: the Windows job's Unit tests step, three checks, the same in every failing run since 3 December
  (the builds themselves passed). Two were CHECK_EQ(skirmish::Parse(line)->field, ...): the macro bound `const auto&`
  to the field of the temporary std::optional Parse returns, which is destroyed at the end of that declaration, so the
  comparison read freed memory. GCC and Clang's release-ish builds happened to leave the bytes; MSVC's debug heap
  doesn't. The macro now copies both sides (every value it compares is copyable; built and run here). The third:
  the save-sorting test read the fixed save through an ifstream still open at its fs::remove_all, which Windows
  refuses ("being used by another process"); the read is now in its own scope. A search of the other tests found no
  stream left open over a removal.
- **Not done**: no change to the workflow; the Linux and macOS jobs already passed. The fix can only be seen green
  once the owner pushes it.

## Round 602

(The owner: "the page system for the main menus / I thought it was supposed to only split them into pages if it was required for the given resolution? / For example Game Options has 2 pages, but doesn't need that on 1920x1080, it could quite happily have the extra 2 options in a single page at that resolution.")

- **Why it paged**: round 592 split any menu taller than MenuRoom, and MenuRoom gave the screen's room only with
  [Modern] "Longer menu pages" on (off by default; round 465 made it for the lists), else 480. So every menu paged as
  at 640 x 480, whatever the screen.
- **The fix**: MenuRoom takes a "menu" flag for a menu's own rows: the Menus file's pages and the area the menu is
  drawn in (MenuArea). With [Menu pages] "Only when needed" (1) those take the screen's room at its size and Menu scale
  without Longer menu pages; the lists, and the extras that appear "where the menu has room" (Skirmish's saved seeds,
  Carrying's help text), stay on Longer menu pages, so nothing else on the menus changes by default. [Menu pages]
  "Room" and a mod's "menu room" still cap it, for a backdrop with a lamp to keep clear of.
- **The scale counts**: the room is in the menu's own pixels, so at 1920 x 1080 the menus at 100% have 1080 and at 225%
  (the largest) 480: there it pages, since the rows really wouldn't fit. Tried: Game Options, Modern Gameplay and
  Display Settings whole at 100%; Game Options paged at 225% and with the option off.

## Round 601

(The owner: "if all tidy operations are complete, we shouldn't show the "Tidy the install" button at all / if we ever add new tidy options, it can be gated behind a version number check and then it can check again at startup / otherwise it is just a button that does nothing 99% of the time other than tell users it is done")

- **What "complete" means**: nothing left to shrink (round 598's LeftToShrink) and no half-written file (.part, .tmp)
  in the install's folders. The log and skirmish record before last are left out of the check, though Tidy still
  removes them: the programs keep one of each by design and write it again each run, so counting them would show the
  row after every game, the "does nothing 99% of the time" button again.
- **The version gate**: core/Tidy's `tidy::Version` (1), raised whenever a new kind of leftover is added to Tidy.
  `[Install] "Tidied"` keeps the version an install was found tidy at, so the folders are scanned at the launcher's
  start only while it's older; a click on Tidy writes it too. A new install starts with none, so its first start scans
  once (finding nothing) and the row never shows.
- **Shrink stays on its own check**: LeftToShrink is a file size and a folder listing, cheap enough each start, and a
  Dat.wow copied again or WAVs from an older install's rip are worth offering whatever the version.

## Round 600

(The owner: "there is a slight gap between "data analysis" and "next page" on the "game options" menu / next page on the modern gameplay also has the same issue, but it also doesn't have the right images behind it ... none of them return to page 1 after being exited, they all should ... it seems it always keeps the stored page, even when transitioning between two different menus that have multiple pages"; mid-round: "wrong backing again, now it has the one with the notches at the bottom, it should use the same backing as the sliders but no front slider."; and "pressing "see them" on models colours causes the music to stop playing"; and "dump the game for reskinning also lags, we should give some sort of in progress message for that / it also only dumps the original game files, it should dump them in a readable format where possible which I thought it already did, otherwise they are of very little practical quick use to the end user")

- **The gap**: LayPage put the Next Page row 8 pixels under the last row; it now goes where the next row would. Its
  backing was the row it replaced's (sometimes a list's, sometimes the way back's notched one); it is now always the
  slider's glass (0x346, 0x348 in style 2) with no plate, since a slider's plate is its knob, widened to the way
  back's width when that's pinned at the foot. Lit or pressed it shows the glass's second frame, as a slider does.
- **Page 1 on entry**: FrontEnd's menuFilePage kept a page per menu id for good. Now, when a different menu is shown,
  the page of the one being entered is dropped, unless it's the one we're going back to (the menu we leave names it as
  its Previous), in which case the page of the one we leave is dropped. So a menu always opens on page 1 from outside,
  comes back to its page from its own sub-menu, and no page outlives leaving.
- **The music**: the models page borrows the war map (SwitchSide, StartWarMap), whose start stops the music and resets
  its timer. A borrowing flag skips those, and the timer is put back after.
- **The dump**: it was one call in the click, so the game stood still for half a minute. It is now a list of steps,
  one run every other frame with the progress page shown in between. "Readable where possible": the models through
  the existing OBJ exporters, the sprites and land through the existing PNG writer, the tables through OjdFile's
  labelled records; a model the texture pack has no picture for (17, none used by the game) gets a plain material.
  The game's own files stay, apart, in "original files".
- **Cancel** (the owner, after the first try: "in your screenshot the dump progress isn't centred, may as well add a
  cancel button at the bottom as well to make the UI look complete"): a menu is centred by its bottom button, which the
  progress page lacked; Cancel is that button. A step runs whole within an update, so a click lands between steps:
  the parts done stay and the page says how many files. Leaving the page by Escape stops it the same way.

## Round 599

(The owner: "a brand new installation shouldn't tell me the 8 flac files were replaced".) The list is round 422's
"what another language's release replaced", and the WAV rip only ever added to it through ChangedOnly, when a file of
the same size was there and differed. The FLAC rip now does the same by the music itself: a FLAC there already is
decoded and compared with the disc's samples (a WAV there is read and compared), and only a difference counts, so a
fresh install lists nothing and installing the same release again rewrites nothing. A FLAC file's bytes aren't
compared, since the same music can be packed differently; the samples are what matter.

## Round 598

(The owner, after round 597: "a thought, can't the music be ripped as flac rather than converted during the
installation? / also of note the tidy or shrink install opens up a message box that is so large I can't see all of the
text or even the buttons even on 1080p / I don't think we should show tidy or shrink if it has been done as well")

- **Ripped as FLAC**: yes; a track is at most about 55 MB of samples, so it's read whole into memory, encoded and
  checked (decoded from memory, then read back from the disk) and only the FLAC is written. Nothing is lost if the
  check fails: the same samples are written as a WAV, which the shrinking at the end tries again. With "Music as
  FLAC" off the rip writes WAVs as before. The rip couldn't be run here (no disc or .bin/.cue images in this
  container); WriteCheckedFlac, the step it adds, is the one Shrink already used, and the test covers it.
- **A page, not a box**: SDL's message box on Windows sizes itself to its longest unwrapped line, so the paragraph
  made it wider than the screen. The choice is now rows in the launcher's own 640x480 window (as Options, Guides and
  Patch notes are), the explanation wrapped under them; the result is one line, the detail in the log.
- **"If it has been done"**: done means Dat.wow is the size Shrink left it (kept as [Install] "Packed Dat.wow", also
  when it was already as small as it packs; an install that copies Dat.wow again changes the size, so it's offered
  again) and no WAV tracks are left. Then the row is plain "Tidy the install" and tidies at once; the archives-only
  row shows only while there's both something to pack and music to keep as WAV.

## Round 597

(The owner: "7.9 would be best to handle next I think / 7.8 is a two parter, full 3D buildings likely need doing
naturally, but adding a base railway station should be easy enough / re-explain 7.4 please"; then, asked which way
7.9 should go: "Both, then we can just update _inmm.dll for the vanilla build to run the FLAC music."; and of 7.4's
manuals: "Leave them to me".)

- **Measured before building**: on the English install, re-encoding every sprite with the tightest runs and packing
  it again gains 2% of the sprites (12.83 to 12.59 MB); packing the files the game left unpacked 0.1 MB; the battle
  maps (MAPS.WoW's .cls, 115 MB) nothing, and a delta before the Huffman makes them bigger. The game's own encoders
  were nearly as good as these formats allow. What did gain: Dat.wow's 175 entries that are copies of others (2.26
  MB), and the ripped music, 415 MB of WAV. The owner was asked and chose both.
- **Within the formats, so the original still reads them**: the sprites keep their layout (only the runs and which
  bytes a row's offset points at change), the archive its table; WoW.exe's FILE_Load (0x415200) seeks to an entry's
  offset and reads its length, and nothing in 0x414DE0 / 0x415030 looks at where the bytes are, so entries sharing
  bytes read as before. Loose files and a re-packed MAPS.WoW (the plan's other choices) save nothing on these
  numbers, so they weren't made.
- **Nothing replaced unchecked**: each archive written beside the old, every entry read back (the same bytes, or a
  sprite's same pixels in every frame) before the swap; each track encoded, decoded by dr_flac and compared, written,
  read back from the disk and compared again before its WAV is taken away. Only a saving of 64 KB or more is worth
  swapping a file for (MAPS.WoW's 340 bytes isn't).
- **Our own FLAC encoder**: dr_flac (already in third_party) only decodes, and nothing is fetched; a plain encoder
  (fixed and LPC predictors, Rice partitions, the stereo forms) came out as small as ffmpeg's on the game's music
  (34.6 MB against 34.8 MB on one track) at a few seconds a track, two tracks at once.
- **On by default, as the install ends**: both settings start on, since nothing is lost and both executables play
  the result; the launcher's row does it for an install already there, its choice kept as the two settings, and
  with archives only, Install again or repair rips the WAVs back.
- **_inmm.dll** reads a track's .flac (dr_flac, the same copy) when there's no .wav; only checked to compile here
  (it builds with MSVC in the Windows job), so the original's music from FLAC is for the owner's pass (8.2).
- **7.8 is two parts** (the owner): the railway station first, then the rest of the buildings in full 3D.
- **7.4's manuals stay the owner's** ("Leave them to me"); its menus half is done (round 592).

## Round 596

(The owner: "ah yes, make sure the warmap health boxes function the same way and then we can look at the remaining
items on the list".)

- **One setting for both maps**: the war map's counters read Display Settings' Health boxes a row, the same as the
  battle's group icons, rather than a second slider; the rows are laid out by the same hud::PipAt, so the two agree.
- **The war map keeps its own order**: the original sorts a counter's boxes strongest first there (0x449150), and the
  battle map doesn't, so each keeps its own and only the rows are new.
- **The counters stay where they are**: the battle map's icons are spaced to the deepest group; the war map's
  counters sit in their sectors as the original places them, so a larger group's extra rows hang below its counter.
  The base game's groups are at most 5, one row at the default, so only a mod's or an edited game's larger groups get
  a second row.
- **5.10 ticked**: its line was still open though all of it is done but the Lander as a unit type and a faction's own
  research layout, both already noted as 6.2's.

## Round 595

(The owner: "lets do the contested-battles queue for custom campaigns next / then we can look at the remaining items
next"; from round 593: "being able to set up a series of conflicts that could play out one after the other could be
useful for custom campaigns. IE : If you make a sector contested, it is added to the first of a list of battles to
play out when you actually play the campaign.")

- **What was there already**: with round 594's fix, a game loaded with several contested sectors already fights them
  one after another (the war map takes one battle, then the next once it's over), but always by sector number, the
  original's DetectBattles walk. So the new part is the order, and keeping it.
- **The order is made by the editor as it goes**: the editor writes the game after every edit, so each write adds the
  sectors that edit made contested at the end of the list (SaveFile::AddNewBattles, and WarMap::BattleOrder for the
  counters' own moves). No list to manage by hand; the sector menu's row moves one sooner for the odd change. A sector
  no longer contested drops out, in play and in the editor alike.
- **Kept in the save, not the campaign file**: the campaign file is only read at the start, and the order has to last
  through saves and loads mid-campaign; in the save it also goes into a start file with Save as a campaign. The same
  end-of-file block form as RTSD (round 594), only written when there's an order.
- **On by default, the original's walk as the option**: without an editor-made list nothing changes (an empty list is
  the sector-number walk), so the option only matters for edited games. In a network match it's always on, so a
  setting that differs between the machines can't split them.
- **Checked in the game**: Liverpool (15) and Edinburgh (8) both contested in a Human start: by number Edinburgh's
  battle comes first; with the order 15, 8 Liverpool's comes first (there, undefended, it falls as the original's rules
  have it) and then Edinburgh's.

## Round 594

(The owner: "excellent work, repo updated / next lets look at the bug report and health boxes".)

- **B1's cause, found by a reader and reproduced on a copy of the install**: not the editor's counter drag (that keeps
  each object's list) but the routes. The original's save gives a route's units no side: its computer player never
  uses routes (it moves its units straight there), so only the player's travelled, and on loading every route unit is
  made the player's. The engine lets the other side travel too (the editor ordering both sides, Side swap, a network
  match's other player), and the editor writes the save after every edit, so a Martian unit sent on its way there came
  back Human, and once arrived was written in the Human lists for good.
- **Kept in the save's own way**: the original's layout untouched, and an engine block at the very end ("RTSD", as
  SCTN is found from the end) naming the other side's route units by their route and place in it. Not by id: a start
  file's ids are all 0, so ids would have named the player's units too. Not by putting those units down in a sector
  either (what the original could hold): that would lose a network match's other player's moves at every resync. A
  save with none of them is byte for byte as before, so the original still plays every save it did.
- **The Repair Workshops and the editor's battles**: the same cause (the workshop mends its own side's units, as the
  original's 0x4297C0 does; the Martians had become the player's). No change of their own.
- **Saves already hit aren't guessed at**: telling a wrongly owned unit from a rightly owned one by its type fails in
  civil wars and custom campaigns, where both sides share types; the editor's owner change puts them back.
- **Health boxes in rows, on by default**: a group of 5 or fewer looks exactly as before, and past 5 the original's
  row already runs into the next icon (it was made for groups of at most 5), so the rows are a fix more than a new
  look. 0 keeps the original's row for anyone who wants it. Every icon gets the same room, the largest group's, so
  the icons stay in even rows (the owner: "scale vertically and horizontally according to which unit has the most
  health bar boxes"). The war map's counters keep their one row of 8 for now: their boxes sit inside the sector's
  layout, not in rows of icons.

## Round 593

(The owner: "excellent work, repo updated / user added "Human Repair Workshops actually repair the Martian units too."
Which I believe is just a natural side effect of the way everything works / I believe that also means that if you set
up multiple battles in sectors during editing, none of them will actually play out when you load from the game, they
will just belong to the wrong side. All of this stems from the same faction issue for the most part, but being able to
set up a series of conflicts that could play out one after the other could be useful for custom campaigns. IE : If you
make a sector contested, it is added to the first of a list of battles to play out when you actually play the campaign.
So link that to B1 then we can look at the rest after you have given the docs a once over.")

- **Linked to B1**: the Repair Workshop report and the queue of contested sectors are in TASKLIST B1 beside the
  player's first report, to look at together after this round: the units' side after an edit, which side a
  building helps, and battles set up in the editor playing out one after another.
- **The docs read through (7.5)**: three readers, one each for README section 15, the engine's README and guides, and
  the readmes shipped; each finding checked in the code before it was changed (some weren't wrong). Where a readme and
  the main README disagreed, the code decided.
- **A mod's icons win**: Icons\README.txt said a mod's icon replaces the game folder's; the code read the game folder
  last. The code was the one wrong (mods override the game everywhere else), so it changed, not the readme.
- **UI-ICONS.txt isn't read**: the docs said it was; no code reads it. The docs now say so rather than the file being
  wired in at the end of a docs round; the PNG override already covers the interface's icons.
- **No round numbers or docs\ links in the player readmes**: the docs folder isn't in the release, so a readme
  pointing there leads nowhere.

## Round 592

- **7.4's menus, from the owner**: "do the remainder of what you can before we get to the parts that need my input".
  The manuals are the owner's (they come from the game's own); the menus are checked by the engine itself: a check
  behind WOWENGINE_MENU_CHECK logs a row wider than its row, or text off the screen, and every 0x90 menu was opened in
  each language at 640x480 (the menu standard: "everything fits 640x480").
- **General fixes, not menu by menu**: three causes covered all 125 findings: menus taller than the screen (paged the way
  WoWEngine.ini's layouts already were, now for any menu), rows wider than the menu (the menu widened, its backings
  drawn out from the middle column so a check box isn't repeated; "..." and the whole caption as the tool tip only
  where it can't widen) and long one-line notes (war map messages wrapped, a status line shortened, a path shown from
  the game folder).
- **The check on a copy**: the first sweep ran on the test install and opened 0x9078 (the HD movies), which starts the
  launcher: it fetched the HD movies and wrote the install's language's TEXT.ojd, and other rows saved mods and seeds.
  All of it was taken out again; tools/menu-check.sh now works on a copy (the large folders linked, hard-linked files
  copied) and leaves 0x9078 out, and the install was compared before and after.
- **Queued after Phase 7, from the owner**: the health boxes in rows of five ("stacking them in rows of 5 below the unit
  itself, ensuring that every health bar box is shown", TASKLIST H1) and a player's report: "when I was using the
  editor to move Martian units about, exited the campaign and reloaded it, I suddenly somehow, gained control of those
  Martian units while still playing the Human campaign" (TASKLIST B1).

## Round 591

- **The rest of Phase 7 first, from the owner**: "excellent work, repo updated, do the remainder of what you can before
  we get to the parts that need my input". 7.2, 7.4 and 7.5 are what's left that needs no input; 7.2 first, as it
  touches play and needs the full checks.
- **Measured, not guessed**: callgrind on a crowded skirmish found what the 424 review listed in a different order: the
  view list's sorting (a third), the per-effect and per-light walks, then the steering's search. Those were done; the
  units' grid and the models' posing were left (P2b) because units move inside an update and a model's pose depends on
  the ground, its frame and its hidden pieces, so a cache there risks the exact replays for a smaller gain.
- **Exactness kept**: each change gives the same battle: InsertView puts an object where a stable sort would; the
  scenery grid keeps each bucket's props in the list's order so the nearest found is the same one. Only ties in the
  drawing order can fall differently, and nothing in play reads that order (it's looked up by unit, light or effect).
  Records, sweeps and the arena's lines confirm it.

## Round 590

- **7.3, from the owner**: "work through what you can of phase 7 next". R10b ("Logs that are always useful, the rest:
  each touch and option in play and what was loaded from where") and F8b ("One place for the install's tidying: the
  kept .previous files, what a mod or an update left behind, from the launcher too"), with round 426's words behind
  both: "log files are always useful".
- **Each touch as a setting changed**: every option the player changes goes through Settings::SetString, so one line
  there logs them all, menus, keys and editors alike, only when the value changes; [Multiplayer] is left out as the
  start's list leaves it out (names and relay addresses). The options in play at the start were logged since round 426.
- **Tidying by name, not by ".previous"**: the launcher keeps the original game's own files aside as .previous (its
  smackw32.dll, the DAT backgrounds); round 398's clean-up took every .previous in the programs' folder, which in a
  release is the game's, so it could take the disc's smackw32.dll. Now only what the programs make and can make again
  goes (the logs and records before last, half-written .part and .tmp); a paused download, a save's .old copy and the
  original's files stay, said in the log, and DAT isn't looked in. The launcher's row and the game's button call the
  same core/Tidy, so the two can't drift.

## Round 589

- **Phase 7's rest, from the owner after round 588**: "excellent work, repo updated, work through the remaining options next

7.6, 7.8 and 7.9 I believe will need my input so work through what you can of phase 7 next" 7.6 (the cut units), 7.8 (full 3D buildings)
  and 7.9 (the install's re-encoding) wait for the owner; 7.2, 7.3, 7.4, 7.5 and 7.7 are worked through, a round each
  where they're big enough. 7.7 first, as the smallest whole one.
- **The Modern preset as a file, not code**: round 587's ride cameras set the pattern the owner asked for ("a modular
  ini based system where we can simply update ... without having to rebuild everything"), so a preset is a text file in
  Presets, the Modern game one of them, and the owner can tune its list after the fact. The built-in three stay as they
  are (they go by the settings' kinds, so new options find their place in them); a file names its settings outright.
- **What the Modern game turns on**: round 564's words, "a base absolute improvement to the main game with the most
  things possible", read as the gameplay additions that keep the game's rules and challenge (carrying and its
  research, bridges, scenery, pods by research, upgrades in battle) and the conveniences (icons, strip, saves). Left
  off: what makes it easier (Unlimited building, Undo in play), changes how it's won (Enemy bases outlast their HQ) or
  is a way of playing rather than an improvement (Side swap, Skip briefings, Walk about); the difficulty stays the
  player's. Base = defaults, so a player on As the original game gets the whole modern game in one click.
- **No About under the menu**: the line under the Presets menu once chosen took the menu past 640 x 480; the About is
  the row's tool tip instead.

## Round 588

- **Phase 7, from the owner**: "excellent, continue with phase 7 next" 7.1 first, as the phase lists it: every [~] in TASKLIST finished or
  split. Split means the [~] becomes [x] for what's done, with a note naming the round, and whatever is left becomes
  an item of its own (the same id with b) saying where it now belongs: a Phase 7 item (7.3 logs and tidying, 7.4
  manuals, 7.5 the docs), Phase 8 (8.1 the review, 8.2 the owner's Windows checks), or after the release. Nothing is
  left half-ticked, so what remains is read off the [ ] items alone.
- **Finished rather than split where small**: S5's seed-line pods (pods=, podhours=) were the one engine part of a [~]
  small enough to do in the round. Never drawn from the seed (as neutral= isn't), so every older seed plays as before;
  kept beside the save as .pods, as .homes is, since the save itself stays the original's; applied last in PodRules,
  over the ini, a mod and a custom campaign, as the game's own choice. A made earth with pods= above 0 has its pods on,
  since asking for pods and getting none would be a surprise.

## Round 587

- **The phases' order, after round 587's zip**: "I think we should swap phase 6 and 7 so that we do the clean up and refining next, that way I can push for a new release. But we should also move phase 8 back one, so the new order would be 786" Phase 7 (clean up and
  refine) next, then Phase 8 (testing and the release, v0.3.4), then Phase 6 (the community: Discord campaigns, mods
  and factions shared, rich presence). The numbers stay as they were, so every reference to 6.x, 7.x and 8.x still
  holds; V034-PLAN.md lists them in the new order and the release is cut at 8.3, no longer held for Phase 6. Round
  455's "not ready until the far future ideas are next" gives way to this, as the owner's latest word.

- **4.6's camera, from the owner after round 586**: "riding a unit in first person might take some planning or thought, as the viewer height won't be the same for every model. so we are going to need to look at that or make it so that it is easily adjustable for each unit so that we can work out the best coordinates after the fact. so make that in a modular ini based system where we can simply update the position of the camera without having to rebuild everything. it *might* be possible to figure out where the camera should be from the models layout but I am not certain." Both: a file (RideCameras.ini) a section a unit type,
  read again whenever it changes, and "auto" worked out from the model, so the file starts from a guess and the owner
  corrects it. A number or an offset from auto (auto+6) per line, so a correction survives a better auto later.
- **Auto from the model**: the model's points turned into the unit's own frame (along its heading, across, up); the
  topmost part is the points within the top seventh of its height (at least 4 units), and the eye sits at their middle
  height, 2 units ahead of their front. A tripod's head and a tank's turret top come out where a driver would be; when
  it's wrong for a type, its section says so once and for all.
- **Written on first ride, tuned in place**: the engine writes a type's section the first time it's ridden, with what
  auto found as a comment, so every unit ridden leaves a line to edit; the Ctrl keys while riding change and write it,
  and the file is checked every 30 updates, so an outside edit lands within half a second. A mod's file is read only,
  as the menus file's is (round 559). [Modern] "Ride cameras" (on) turns it off for round 549's eye.

## Round 586

- **5.11's last part, from round 568**: "I wonder if we could make a menu editor like the other editors, do we have a
  function key number spare to use? ... That would complete the circle and give everything an editor". Ctrl+F11, the
  switcher's eleventh, on whichever menu is shown, rather than a screen of its own listing menus: a menu is edited
  where the player sees it, as the other editors work on the thing itself.
- **The file is the editor's store**: every change writes WoWEngine.ini's section for the menu and lays the menu out
  again from the file, the same path the file's own reader takes, so what the editor shows is what a restart shows and
  a hand edit and the editor never disagree. Reset takes the section out and the engine writes it again, as deleting
  a section by hand always did.
- **Plain Up / Down pick, Shift moves**: the plan said Up / Down move the row; picking by keys as well as the mouse
  needs the plain keys, so moving takes Shift (and a drag). The menu's way back can't be hidden, so no menu is left
  without a way out; Insert brings back every hidden row, the one place the hidden rows can't be clicked.
- **An option like the rest**: [Editor] "Menu editor" (on), and the Editors list's row, so it's reachable from the
  menus too; it edits only the player's own file ([Modern] "Menus file" 1), never a mod's.

## Round 585

- **5.11's second part, from round 568**: "f11 and f12 should be free and maybe we should explicitly use them ... make
  sure it is easy to add new function keys as mods or macros"; "We can find a use for F12 eventually". On the war map
  F6 and F7 become views; F10, F11 and F12 are left to macros, as the owner asked, so the game takes no more of them.
- **F6, Holdings**: the plan's "each side's holdings". The original's views each colour your sectors by one measure
  (units, the economy's strain, a resource) and leave the enemy's plain or dark; this one colours by the holder alone,
  so the front line reads at a glance. A toggle over the current view, not a fourth view, so the save's view number
  (the original's 1-3) never holds one the original doesn't know.
- **F7, the tally**: the plan's "the Data Analysis numbers of the earth in play". Game Options' Data Analysis counts
  the state space, what could be made; this counts the game being played: sectors, units, buildings and output an
  hour, the figures the economy already works out. The enemy's units and buildings are hidden outside the editor, as
  the map hides them.
- **Macros as keys, not as the scripting language**: SCRIPTING.md's language isn't built yet; a macro is the same key
  list the screenshot scripts and the agents already use, so it presses keys as the player would (through [Keys]) and
  can't do what the player couldn't. A mod's macros live in Multiverse\Macros, beside its drawing scripts' folder.
  When the scripting language comes, a macro line can name a script the same way.

## Round 584

- **The owner: "repo updated, continue with 5.11"**, and from round 568: "the F1-5 keys can serve purposes in the
  editors as the viewer as well, ie you can cycle to and adjust the economy in the warmap editor". 5.11 in three
  rounds: the views' economy in the editor now, the free function keys and macros next, the menu editor last.
- **What the wheel changes**: the Resource views show what each sector's ground gives (its deposit of the kind, less
  for each facility already there), so the wheel changes the deposit, and the view and the economy are the same
  number. Not a sector's stock of a resource (the save's own resource objects), which the Edit sector menu already adds.
- **Kept beside the save**: the deposits are OBJ.ojd's, a land's, shared by every game; one game's changes go in a file
  beside its save, as the bridges and the scenery do, so the save stays the original's and a mod's OBJ.ojd is untouched.
  The game played on from that save has them: the editor makes the game.
- **5 a step**: the original's deposits run from 0 to some tens; 5 moves the shading visibly a notch at a time, Shift
  for 1. 999 is a ceiling only so a typo in the file can't make a number the economy wasn't built for.
- **Undo**: a turn of the wheel on one sector's one resource is one undo point (the editor keeps the save before each
  edit; the deposits are kept with it), not one per notch.
- **The line at the foot**: the editor's line in a Resource view says what the wheel does, in place of the usual one,
  so it fits 640 x 480.

## Round 583

- **The owner: "just to make sure, 5.13 would be a modern option, off by default, correct?"** Yes: [Modern] "Build
  the map's own buildings", off, beside the other two; with it off the Build List is the original's.
- **The round 569 ask, as built**: "people could turn off and on through boolean extra layer settings for mods to see
  what obj,ojd or buildings can be built, even the ones you couldnt normally". The switch layer is one [Mods] key, a
  list of the types turned off ("Buildable scenery off"), with its own page to tick them; a list rather than a key a
  type, so the ini doesn't grow a hundred lines and a mod's choice is one line to share.
- **Which types**: every drawable object in the tables is far too many (the Martians' parts, the effects, 24 pages);
  the ones offered are those the original's own battle maps stand (dat\1-30.nsb), less the pod, which lands, not
  builds. A mod's .nsb files bring theirs with them.
- **How it's built**: at once and free, where a building of its size could stand (the original's own ground test, its
  footprint from the scenery's own ground). Scenery has no build time, cost or hit points of a building's kind in the
  tables, and making them up would be a rule of our own; free and instant is the plainest reading of "can be built".
- **The original's rule kept**: its Build List in a battle opens only while no enemy is on the map; so does this one.
- **An order like the rest** (BattlePlaceScenery), so a replay puts it up again; not in network matches, like the
  other two of the menu (round 581).

## Round 582

- **The owner, this round: "excellent work, repo updated, continue with finishing up phase 5".** 5.13's rest, in two
  rounds: the pods' craters and the hooks' scenery events now, the map's own buildings in the Build List next.
- **A pod's crater is two things**: the scorch, which the save's Damage Layer already keeps but fades a little each
  battle ([BattleMap] "Damage reduction divisor"), and the pod itself, which the original makes again only for the
  battle it lands in. With Scenery stays destroyed both stay: the fade is skipped, and a pod still standing at a
  battle's end is kept in the sector's list (type -179, so it can't be taken for a .nsb's own pod, type 179) and set
  down again, without its blasts, before the battle's own pod lands, which stays the Martians' deployment centre.
- **Only the Humans clear a wreck**: a pod in a Martian sector is theirs; the Humans' economy clears it as it rebuilds
  a piece, the pieces the holder can put right taken first in their order.
- **"Hookable" made concrete**: the game already raises its events in one place (WarMap::RaiseEvent, the original's
  table), which is what SCRIPTING.md's `when <event> then <action>` will listen to; scenery down, rebuilt and a wreck
  cleared are three more there, after the original's twenty so none of its numbers move. Each says itself in the war
  map's messages; a box only with the new [Event] option, as the original's events have theirs. An agent sees the
  sectors' scenery down in its state.
- **Not in the seed line**: a seed line is how a game starts, and what fell is the game's state, kept beside the save
  as the bridges' is. The settings stay out of network matches (round 581).

## Round 581

- **The owner, this round: "excellent work, repo updated, continue, lets get phase 5 finished up".** 5.13 first (round
  569: "can regular buildings and things like pods be destroyed if you attack them long enough, if not this should also
  become possible through a toggle ... destroyable and stored in the saves"; "a toggle and or system that uses the
  economy to restore local building infrastructure"): its first and third options this round, the Build List's next.
- **What the original already does**: a battle's scenery on ground its earlier battles scorched isn't put back (the
  Damage Layer, which the save keeps); so the scenery near the fighting mostly stays down already. What came back was
  what fell anywhere else; "Scenery stays destroyed" keeps all of it.
- **Known again by its type and place in the .nsb's loading** (as Bridges stay broken knows a bridge by its place), not
  by an index, so a mod's or an edited map's extra pieces don't shift the rest. A wood falls as one (its circle).
- **Kept beside the save** (SaveGame\<save>.scenery), so the save stays the original's, as the bridges' file.
- **Rebuilt from the holder's economy** as the owner put it: a piece every 48 game hours (*provisional*) at the speed
  the holder builds in that sector (its three resource ratios, as Produce takes them), so a starved sector rebuilds
  slowly and nobody's sector not at all.
- **Not in network matches**: the other machine has no file of them, and both must build the same battle.
- **The bridges' two rows moved** from Modern Gameplay to the new menu, The map's buildings, with the two new ones; so
  Modern Gameplay is a row shorter and both fit 640 x 480.

## Round 580

- **The owner, this round: "excellent work, repo updated, continue".** The last of 5.10's rest (round 563: "reuse the
  scaffolding from human blimps maybe or just make it look like the flying machines are carrying the other units";
  round 564: "it should be simple and look good"): the carried unit drawn as its model with its carrier, and a save to
  try carrying with each side.
- **The model, smaller and low**: drawn full size it sat over the Flying Machine and hid it, two machines in one place.
  At six tenths of its size and slung low under a flier (on the deck of an Ironclad) it reads as a load, with the
  count beside it. It is drawn after the land's objects, as the labels are, so it can't fall behind its carrier.
- **One row for two settings**: the Carrying menu was full at 640 x 480, so Carried in battle and Riders drawn share
  a three-way row (off; aboard with the icon; aboard with the model) rather than a row taken away.
- **The Humans couldn't carry in a skirmish battle**: the skirmish draws leave boats out (they need a coast), and the
  Ironclad is the Humans' only carrier, so carry=0:N did nothing. An Ironclad named in attackunits= now comes in when
  carry= gives boats a load and the sector has a coast; a line that names none makes its forces as before, so every
  kept record and seed plays the same.
- **The save is two seed lines**, not campaign saves: a seed line is what the game keeps for a battle and plays from
  the seed book, and it doesn't hang on a campaign's progress. Multiverse\Seeds\Carrying - Humans.txt (two Ironclads,
  three aboard each, sector 1) and Carrying - Martians.txt (two Flying Machines, two Handling Machines each, sector 10).

## Round 579

- **The owner, still: "see if you can wrap up what remains before phase 6 next".** 5.14's rest (round 572: "replay
  it quickly or join it with a favourite seeds system and recent seeds system"; "randomly pause an idle screen
  battle, or any old battle"): joining a replay part way and a favourite from any battle.
- **Joining keeps one record**: the replay's orders up to the moment, then the player's, with the replay's checksums
  up to then; so the joined game's record replays the whole and checks itself (tried: every checksum agrees, across
  the join). A replay begun with the computer on both sides has the player's side taken at the join, as a demo's
  Enter does.
- **A campaign battle's favourite is a battle skirmish's line**, not a copy of the save: a seed line is what the
  seed book holds and plays. It keeps what the battle is (the sector it's fought on, the side, attacking or holding,
  the hour) and leaves the forces to a fresh seed, which the note on screen says.
- **F12**, as the owner asked for F11 and F12 to be put to use (round 568), in [Keys] so it can be moved; F still
  keeps a demo's, as before.
- **The Demo battles menu was over 640 x 480** before this round's row; its seven battle choices are moved to a page
  of their own rather than any row taken away.

## Round 578

- **The owner, this round: "excellent work, repo updated, see if you can wrap up what remains before phase 6
  next".** The extra step after Phase 5 taken a round at a time; first 5.12, the Windows and macOS CI (round 568:
  "windows and mac keep failing their build chains ... something you could look at after the rest of this phase").
- **What failed, from the runners' own logs** (the latest pushed commit and the six before it): Windows the same
  error every time, `const auto far = ...` in wowdump (windows.h defines `far` and `near` empty); macOS one test,
  `back.Types()[1].type` read through a reference into a temporary (clang warned, -Wdangling-gsl), and a build of two
  hours from an unlimited `make -j`.
- **Every `far` and `near` renamed**, not just the failing one: the others compile only because their files don't
  pull windows.h in today.
- **Checked here before a push**: `tools/platform-check.sh` compiles every file with MinGW as Windows and with clang
  for dangling references. It reproduced the Windows error on the old wowdump, so it finds what the runner found.
  It can't stand in for MSVC or Apple's linker: the next push's CI is the last word.
- **The editor's fractal undo** was found through a warning (an undo entry without its paths) and fixed.

## Round 577

- **The owner, this round: "excellent work, repo updated, continue".** Next of 5.10's rest: the research screen in
  pages (round 566: "make sure that the research options and pages all get sub pages so that as many research
  options as can exist can be displayed properly, similar to the UI scaling for the menu and hud"). Done as paging
  only where something doesn't fit, so the original's screen is untouched ("the original's own page unchanged while
  it has no more than the original's"): a folder's tabs in a window with a tab more, "Tabs n of m >>", to the next
  ones; a page's text and proposals with "More (n of m) >>". An option, [Modern] "Research in pages", on.
- **The way between the tabs is a tab of its own**, under the folder's last: first tried beside the folder's name,
  but the page's blueprint covers that part of the folder, so it couldn't be reached with a page open.
- **A faction's own research layout** (its picture and places from a file) is left for 6.2, where factions come.
- **Modern Gameplay at 640 x 480**: it had run off the screen's foot since the pods' rows (round 476), against the
  menu standard. The pods' rows go to a menu of their own, **Pods and research**, with the two research hours
  (which were ini-only, against "everything new is an option reachable from the menus") and Research in pages.
  Display Settings had no room for the row either (with it, Previous Menu was cut).

## Round 576

- **The owner, this round: "excellent work, repo upated, continue".** Next of 5.10's rest: the Landers' and Handling
  research (round 565: "the requirement to research or improve handling strength so that flying machines dont drop
  machines when shot at, anything dropped might make it if land is below it"; "they would just be simple cheap
  research options for both factions, extra research options outside the original save format unless it has room
  for it"). Done as an option, [Modern] "Carrying research" (off): three grades each, on their own pages beside the
  Ironclad's and the Flying Machine's, drawn with those pages' pictures and written as the owner asked ("correctly
  repurposing turret space for human factions and training flying machine pilots to carry other units").
- **What the grades do**: carrying waits for grade I; the Landers' grades add one to the Ironclad's load each (to 5);
  Handling's lower the chance a hit Flying Machine drops its last rider (30, 15, 5 in 100). A dropped rider lives at
  half health on dry ground and is lost over water. Only the Flying Machine drops: an Ironclad's riders are in its
  hull.
- **The Lander as a unit type of its own** (the Ironclad's hull without turrets, stronger with each grade) is left for
  6.2: it needs new unit records (and their pictures and models), which is what factions' unit tables bring. Until
  then the grades are on the Ironclad itself.
- **Kept as the pod's item is**: the grades are the player's own research added before the save is read, so a save
  holds them in its research block and an older save reads by its own counts. The computer player isn't given them
  (its side counts as grade III), as with the pod. Skirmish research generations skip them.
- **The roll only when the option is on**: no random number is drawn for drops otherwise, so every record and seed
  replays the same as before. [Tweak] "Carrying research hours" counts in the rules fingerprint only when it isn't 48
  (as the pods' hours do), so records made before this round are still judged.

## Round 575

- **The owner, this round: "excellen work, repo update, continue with phase 5".** Next of 5.10's rest: carriers as
  table entries (round 565, the owner: "all and multiple of the same types would be possible ie sea and sky and land
  units such as boat and blimp or more each for the game through the moddable system"; "humans could have air units
  that carry too a single unit each ... I think this would be a non default"). Done as: a carrier entry is a base type,
  its load and where it sets down (land: its own cell dry; shore and any: dry ground within 4 cells); the base game's
  three (Flying Machine, Ironclad, and now the Observation Balloon, off by default, 1 each) from the Carrying menu, and
  [Modern] "Carriers" for a mod's own (type:load:where), which can also replace or take out the base game's. The table
  is read in an ini line rather than units.txt for now: a units.txt column would need the unit record editor's
  columns too (a later step with 6.2's factions).
- **Land carriers**: their riders keep to land links on the war map (only a carrier with move class 3 or more lifts
  them over the sea), but ride aboard in battle and set down anywhere with land near. A carrier type never rides.
- **Skirmish battles keep only the Flying Machines' and Ironclads' loads** (the seed line's carry=F:B); the Balloon
  and the ini's entries aren't in a skirmish, so its record still replays the same anywhere.
- **The Carrying menu at 640 x 480**: with two more rows its three descriptions no longer fit, so they're the rows' tips,
  and text under the rows only where Longer menu pages gives the room (the menu standard: everything fits 640 x 480).
- A pointer into a temporary table (FindCarrier of CarrierTable(...)) caught by the tests; the temporary overload is
  now deleted, so it can't come back.
