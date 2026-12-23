# Modern options and ideas

Things the engine offers beyond the original game, gathered from the project's notes. Most are in now, each marked
with the update that brought it; what isn't marked is still an idea. The original's behaviour stays the default; each option here is opt-in, and set in the
engine's `.ini` where it says so. This is a list to come back to once the original is complete (milestones 1-5),
not a plan with dates.

## Modern fixes (on by default; do not "correct" these back)

These depart from the original's code on purpose, because the original's behaviour is a fault. The owner fixed each
in WoWRevived's patches to the original game (the repository readme's list), and the engine keeps the fix. In the
code each is to be marked `MODERN FIX`. A parity pass must leave them alone. They are the last stage of the work
(docs/PLAN.md, Stage 6), after the original is complete; the table says how the engine stands until then.

| Fix | The original | The engine |
|---|---|---|
| Volume sliders saved | The Sound Control sliders never write the registry, so the volumes are lost | **In** (marked, 191): Master as it moves, Ambient and Speech as the menu closes, written to `WoWRevived.ini` |
| Music toggle | The Sound Control check box only saves the setting; the music steps read it when they next come round | **In** (191): off stops the track at once, and either way the music step of the map behind the menu is brought forward |
| Master volume on the music | Master doesn't reach the music's playback | **In** (marked, 191): Master scales the music |
| CD Music Volume | No control of the CD music's volume | **In** (268): Sound Control's slider under Master, `[Sound\Volume]` "CD Music"; the music plays at Master x it |
| Resolution applied at once | The slider only takes effect after a restart | **In** (192-195): the menus, the other 640 x 480 screens and both maps take the view size at once; the movies are scaled up. See "Resolution" below |
| Desktop resolution on the first start | (no such thing) | **In** (192): with no `[Screen] Size` yet, the view size is worked out from the desktop's and kept; afterwards the player's choice stands |
| No 8 / 16-bit colour choice | Two radios in Display Settings; 8-bit doesn't work on modern systems | **In** (191): not offered; `[Modern]` "Original Display Settings" = 1 puts them and the lights toggle back |
| Loose map files | The game marks MAPS.WoW's entries by looking for `Map\<name>` (0x414FAB), a folder it doesn't have, then reads `maps\<name>`: a loose map file is never used | **In** (update 140): `core/Vfs` looks in `maps\`, so a loose file in `MAPS` replaces the archive's, as in `DAT` |
| No "Lights" toggle, lights always on | With lights off, Infiltrate, which makes a light, crashes the game | **In** (191): the toggle not offered and the lights always on, unless `[Modern]` "Original Display Settings" = 1 |

Other changes WoWRevived made to the executable, for reference when reading the listing (`IDA-Output.txt` was made
from `WoW_patched.exe`): the CD Player's "no CD" check skipped, the .smk file check skipped, winmm redirected to
`_inmm.dll`, the resolution slider's creation skipped, and the battle map's drag select border widened from 640 to
2048. Where the listing shows one of these, the retail behaviour is what the docs should describe.

The **Modern Options** menu (update 196, below) holds the opt-in toggles; Modern Gameplay the ones that change play.

- **The start files are never saved over**: the game's save writes slot 0 to `Human.000` / `Martian.000`, the
  files every new campaign starts from, so a campaign that reached the war map without a slot replaced them with
  its own state (0x4042D0; docs/ODDITIES.md): what happens in the original whenever a new campaign is started
  with the network version enabled. The engine doesn't save a campaign that has no slot from 1 to 5.

- **Upgraded buildings fight as their new level** (update 186; `[Modern]` "Upgraded buildings in battle", on;
  `WarMap::FightType`). The game upgrades a building's war map object and leaves its battle object the first
  level's (docs/ODDITIES.md), so a Vehicle Factory Level 3 stands on the battle map as a Level 1. Every level
  has data of its own, checked for all of them: the factories, ship yards, hangars, constructors, suspension
  field sites and training centres add parts and armour by level (the Martian training centre a new main
  model too); each gun post, emplacement, anti-aircraft array, heat ray, turret and launcher level has its
  own model, gun and armour; the fences and mines their own part or marker. The fix uses the war map type in
  a battle when it is the battle type's upgrade, with the saved health scaled to the new level's and back.
  The save is still written the game's way (the battle object's type untouched), so it loads in the original.
  Off, a building fights as the level it was built as, as the original has it.
- **Units stay where the battle left them** (update 302, a tester: "everytime i get into a combat of my own
  sector my units are at the spawnpoint of the area rather than the position they were last"; the owner: "units
  not being stored or saved at the same location as they were when you leave the battlemap"). The game's battle
  objects are its war map objects' own, so a vehicle stands where the last battle (or look at the sector) left it,
  and the save keeps that place (each battle unit's BAMO), which the deployment keeps for the player's vehicles
  (0x4222C0: unless at 0,0 or inside the no-build border). The engine's battle map works on copies, and only the
  health went back. Now each vehicle's place goes back too (`WarMap::SetUnitPlace`), and a vehicle that goes to
  another sector has its place cleared (`SaveObject::ClearVehiclePlaces`, in `WarMap::Arrive`), so it comes in at
  the way in or the command building there, not at the old map's point. A network match's look at a sector runs
  on the visiting player's machine alone, so its places are ordered for both machines as the visit ends (`MapPlaces`,
  update 303, the owner: "unit positions should always save on a map"), and the match is saved once the visit has
  ended, as leaving a battle saves it. Tried: in Oxford, the construction vehicle driven off, the war map (saved),
  loaded again in a new run, View map: where it was left; in a match, the host's visit, the same, in step and saved.
- **Boats placed on water** (update 297, a tester's report and screenshot: "the bigger Ironclads spawn ON LAND
  during offensives in a small coastal sector"; `BattleMap::Place`). The deployment's search wants open ground for
  a whole group's block, k x the type's +0x46 either way, and with none anywhere puts the group at the map's
  middle whatever the ground there (0x4222C0, BATTLEMAP.md "Placing"). The ironclads' +0x46 is 161, 210 and 251,
  so one ironclad wants a square of water some 500 across; a coastal sector's strip of sea hasn't one, and the
  ships stood on land in the middle. Now a group of vehicles that fits nowhere is placed one by one; a vehicle
  that still fits nowhere is placed by the ground at its centre (the same rings, inside the no-build border); and
  a boat with no water it may sail at all (a river too shallow for it) goes to the nearest water. Only with none
  of these is it the middle, as before. Tried with an enemy ironclad in each of the new Human campaign's sectors:
  eight needed the fallbacks, and every ship came out on water. The game's own placing is unchanged wherever the
  block fits. (Z-Fighter's "Warrior and Invincible-class Ironclads simply vanish" in Southampton, below, may be
  this: on land in the middle, out of sight.)
  *Found* (update 306; the owner, update 298: of five ironclads sent to some sectors, Southampton among them, only
  two or three appear): they're deployed, and lost. With no room for the block, the game puts them in the map's
  middle, on land, and an ironclad off water takes 10 damage every other update or so (0x80C1, `Sinking.cpp`), so
  they're gone within moments. Since update 297 they're placed on water; tried with five in Southampton, they were
  then all put on one spot (the single-spot search didn't see the ships placed already) and pushed each other
  ashore, two sinking. Now each keeps clear of the vehicles placed before it by their two drive radii, the last
  resort's nearest water too: all five came in on water, spread out. (A computer ship's roam to a random point it
  can't reach still drives straight at it, the game's "GOING STRAIGHT THERE", and can run aground: the original's.)

### The Modern Options menu (update 196)

The engine's own menu, command 0x9001 (no such command in the game), opened by a "Modern Options" button in
Game Options, in the war map's Campaign Options and (update 262) in the battle map's Battle Options. It is laid out as the critical event menu is, two columns of
check boxes, and each box is a setting in WoWRevived.ini that can be set there as well:

| Box | Setting | Default | Takes effect |
|---|---|---|---|
| Upgraded buildings in battle | `[Modern]` "Upgraded buildings in battle" | on | at once (the next battle) |
| Popup menus stay open | `[Modern]` "Sticky popup menus" | off | at once on the war map, the next battle |
| War map status strip | `[Modern]` "War map status strip" | off | at once |
| Group keys and Shift select | `[Modern]` "Selection keys" | on | the next battle |
| More save slots | `[Modern]` "More save slots" | on | the next time the Load or Save menu opens |
| Sort saves | `[Modern]` "Sort saves" (0 by slot, 1 newest first, 2 by campaign then newest) | 0 | the next time a Load menu opens (round 519) |
| Battle zoom (+, -, wheel, R) | `[Modern]` "Battle zoom" | on | at once |
| HUD scale (a slider) | `[Modern]` "HUD scale" | 100 | at once |
| HUD layout (a slider, round 502) | `[Modern]` "HUD layout" | 0 | at once |
| Menu layout (a slider, round 504) | `[Modern]` "Menu layout" | 0 | as each menu opens |
| Menu scale (a slider, 231) | `[Modern]` "Menu scale" | 100 | at once |
| Fade between menus | `[Modern]` "Menu fade" | off | at once |
| Discord rich presence | `[Modern]` "Discord rich presence" | on | the next start |
| Enhanced assets | `[Modern]` "Enhanced assets" | off | at once (since 231; the next start before) |
| Original display settings | `[Modern]` "Original Display Settings" | off | the next time Display Settings opens |
| Play in a window | `[WoW Engine]` "Windowed" | off | at once |
| Stretch the picture | `[WoW Engine]` "Stretch" | off | at once |
| System mouse pointer | `[WoW Engine]` "System Cursor" | off | at once |
| Music playback | `[Sound\Volume]` "CD-Focus" (WoWRevived's own setting) | off | at once |

Two more boxes aren't settings: **Record input** and **Play a recording** switch the game's playback recordings
(below) on and off while playing.

**Music playback** (update 218) is WoWRevived's launcher's option of that name, with its setting and its tool
tip: on, the music plays on while the window is out of focus or minimised (the game pauses it, and the engine
does unless this is on). Since update 260 that takes in the menus' music too: the main menu's (and Game
Options' and the menus' from them) is a sound, 0x18C, not a track, and the sounds pause with the window, so with
this on they go on while it plays (`FrontEnd::SetPaused`); in the game they still stop. Until 218 the box in its place was "CD player music continues" (`[WoW Engine]` "CD
Player Music Continues": the music carrying on after the CD player's menu is left), which is not what was
asked for; that setting still works from the ini but has no box.

Every row has a tool tip (`Button::tipText`, the engine's own English; to go into TEXT.ojd with the captions).

The captions have two spaces before them, as WoWRevived's TEXT.ojd has before the game's own check box
captions, so they clear the tick or cross. They are the engine's own English text (there are no strings for them in TEXT.ojd).

### Modern Gameplay (update 246)

A menu of the rules of play the engine can change, under Modern Options in Game Options and in the war map's
menu (command 0x9004, `FrontEnd::ModernGameplay`), laid out as Display Settings' boxes are. Its rows:

| Box | Setting | Default | Takes effect |
|---|---|---|---|
| Upgraded buildings in battle | `[Modern]` "Upgraded buildings in battle" | on | the next battle (also in Modern Options) |
| Unlimited building | `[Modern]` "Unlimited building" | off | at once |
| Full control on bridges | `[Modern]` "Bridge control" (246-248: "Bridges fire back") | off | the next battle |
| Bridges stay broken | `[Modern]` "Bridges stay broken" (249) | off | the next battle |
| Enemy bases outlast their HQ | `[Modern]` "Enemy bases outlast their HQ" (266) | off | the next battle |
| Skip briefings | `[Modern]` "Skip briefings" (266) | off | the next battle |
| Building from the war map | `[Modern]` "Building from the war map" (294) | off | at once |
| Losing the capital ends the game | `[Modern]` "Losing the capital ends the game" (654) | on | at once (a network game: the host's) |

Below the boxes: Difficulty, Computer player, Carrying (round 564) and **Pods and research** (round 577, command
0x90C1, `FrontEnd::PodsMenu`), then The default settings. Pods and research holds the pods' rows (before a game:
Pods, A pod every ... hours, Pods land, Pods carry, Pod requests; on Modern Gameplay itself from round 437 until
they ran it off the screen's foot at 640 x 480), the hours of the Pods from Mars and the carriers' research
(`[Tweak]` "Pod research hours" 240, "Carrying research hours" 48), and **Research in pages** (`[Modern]`
"Research in pages", on: a folder's tabs past the drawer, a page's text or proposals past their picture, on
further pages; the original's own fit, so they're unchanged).

**Building from the war map** (update 294, the owner's idea). In the original a construction vehicle's buildings
are greyed in the war map's Build List ("This item can only be constructed on the BattleMap", 0x494) and are
placed by hand on the battle map; only the computer player builds from the war map, each building put on the first
free site of its type in AI.ojd's list for the sector (0x441420). With the option on, the player's construction
vehicles can order them from the war map too (`WarMap::OrderFromMap`): each goes on the first site in AI.ojd's list
for the building's faction and the sector, of its base type, that no object of that type (either side's) stands on;
a command building's site is taken by any command building in the sector, as the computer player's are
(0x440F80). The lists are the computer player's plans, so a sector offers only the types the computer would build
there (a new Human game's Oxford has three Steel Refinery sites and none for a Vehicle Factory).

*Borrowed sites* (update 295, the owner): for a type the faction's list for the sector has no site for at all, the
other faction's sites of the same kind are tried, in their order: the same AI.ojd class (3 command buildings, 4
factories, 5 other buildings, 6 resource buildings, 7 defences; never the fences), a site nothing of its own type
stands on, and room for this type (`WarMap::SiteRoom`). Room is the battle map's placement test for the type's
footprint, ((2 x its +0x46) + 14) & ~15 square (`BattleMap::PostOk`, 0x47B610, on the sector's landscape, loaded
from maps\<sector's map>.cls and .atm as the battle map loads it, the last one kept), with none of the vertices it
covers within an object's +0x46 of any building or defence already in the sector. The game's own sites aren't
held to that test: its plans put defences closer together than it allows, and some of its sites are on ground too
steep for a player to build on (the computer player places without it). In Oxford the Vehicle Factory takes the
Martian factory site at 2634,2410 and the Training Centre the Martian one at 1654,2610; a second of either finds
the borrowed site taken by the first. With no free site
nothing is ordered and the box at the bottom of the screen says "No free preset slots available, they have to be
placed manually." (EngineText 1576); View map and the battle map's Build List place it as before. In a network match
the option is the host's, like the other gameplay options; both games place the building alike, and only the
player who ordered it sees the box.

**Unlimited building.** The game keeps a sector to so many of each type (OBJ.ojd record 52, "max per sector":
20, the turret emplacements 12, the command buildings 1). An item is offered in a factory's or construction
vehicle's list only while the side's objects of that type in the sector (and, for a vehicle, those queued in the
sector's factories) are fewer (0x43C7F0, `WarMap::ItemEnabled`). A factory also won't start or finish a vehicle
while the sector has no room for it: "Max units in sector" or "Max boats in sector" (`[Tweak]`, 15 and 5) of the
player's units there or on their way (0x43AC10, 0x45FF00, 0x45FE60, 0x4604B0). With the option on, for the
player's factories and construction vehicles, on the war map and the battle map:

- the per-sector limit isn't applied, except the command buildings' (58 and 120, limit 1: the war map takes a
  sector's command building as its only one, 0x80AC); turrets, mines, fences, every building and vehicle can be
  built without limit;
- a factory makes vehicles whatever the sector's room.

Still kept: a queue holds 32 entries (0x4604B0), and moving a group into a sector keeps to "Max units in sector"
and "Max boats in sector" (0x42ABD0's refusals 7 and 8; they can be raised in `[Tweak]`). A sector that has more
units than that from its factories keeps them; others can't join it until there are fewer. The computer player's
factories keep every limit. (The setting is `WarMap::unlimitedBuilding`, read at the war map's start and when
the box changes.)

**Full control on bridges** (`[Modern]` "Bridge control"; update 246 as "Bridges fire back", which is still read
when "Bridge control" isn't set; the orders since 249, a player's report). A vehicle's bridge link (+0x18C) is set
as soon as its route's next waypoint is a bridge's node (0x493374), so from heading for a bridge until it's off the
other end. While it's set, the original:
- doesn't aim: the aim (vt+0xC8, 0x491110 for the vehicles) returns at once (0x491123), so the unit neither returns
  fire nor takes Force Fire, whatever hits it;
- doesn't take a move order: the group's move (0x482E60) leaves out every member with the link (0x482F37: their
  distance to the point isn't counted), and with all of them on it, as a group crossing is, nothing is counted and
  the order is dropped (0x482F98).

With the option on, both tests are left out (`BattleMap::Aim`, `OrderGroupMove`; `BattleMap::Setup::bridgeControl`):
the unit aims and fires from the deck, and a new order is taken where it is. The other aim test, a unit under the
ground (+0x84 under 0), stays; on a bridge the height is the deck's, never under 0 (`OnBridge`). *Seen (249)*: the
London battle's lorries sent to the south bank over Westminster Bridge and ordered back to Big Ben's lawn while
crossing: with the option off the second order is dropped and they go on south (one route found); with it on they
turn back (a second route) and stop on the lawn. The firing hasn't been seen with an enemy in range.

**Enemy bases outlast their HQ** (update 266, the owner's idea). In the original a side whose command building
is destroyed loses its other buildings and resources there too, each exploding 30-60 updates after the last
(KeyBuildingLost, 0x48AC50 -> 0x80AA), and in a home sector its units as well (0x8136). With the box ticked the
computer's side keeps them, so they have to be fought; the player's side is as in the game. The sector stays the
computer's until they're gone (a sector holding both sides is its holder's, 0x43CA40), and a home sector's battle
still ends the campaign when the war map settles it.

**Auto Resolve Battle** (update 270, the owner's idea): the battle map's Battle Options end with it, as their bottom
button (Modern Gameplay a row like the others again). It leaves the battle as Return to Warmap does, with the losses
so far, and then, with both sides still in the sector, settles the rest as the engine settles a battle that isn't
fought on the battle map: (round 634) the stronger side by the original's own measure (0x441E70, the war map AI's:
each object's battle units left times its type's AI.ojd weight, over each side's units and constructions there;
`WarMap::ResolveWinner`) wins, the head count and then the holder on a tie, and the other side's objects there go
(`WarMap::FightBattle`'s `resolve`). Until round 634 it was the head count alone (`CrewOf`), which let a lorry group
beat two ironclads. The debriefing counts them as lost or killed.

**Skip briefings** (update 266, the owner's idea). The war map goes straight to the battle map (0x8019's Briefing
skipped, 0x71 at once), and after the battle straight back (the Debriefing skipped, its 0x99 at once): the battle's
result is still announced on the war map.

**Bridges stay broken** (update 249, the owner's idea). In the original a bridge destroyed in a battle is whole
again at the sector's next battle: the bridges are the sector's scenery, loaded from `dat\<sector>.nsb` by each
battle (EnterBattleMap, with `[Debug] Load scenery` on, the default), and the scenery isn't saved (the scorch is:
the Damage Layer). Nothing in the original repairs on the battle map; the war map's repair is the Mobile Repair
Vehicles' and workshops' (WARMAP.md "Repair": the most damaged unit, each hour, no rand()), and construction
vehicles only build. With the option on:
- **Kept**: a battle's end gives the war map the places of its sector's bridges down (`BattleMap::BrokenBridges`:
  those not built because they were down, and those destroyed in it); the war map keeps them by sector
  (`WarMap::SetBrokenBridges`), with the hours of rebuilding each has had.
- **Rebuilt**: each hour of a sector (after its factories' production), every construction vehicle there (a unit
  with a factory, either side's, not travelling) with nothing queued puts its hours into the sector's first broken
  bridge (`RebuildBridges`); at 96 hours (the Military Bridge's, type 444, 4 days; *provisional*, the scenery
  bridges have no build time of their own) it's taken off the list, so the next battle builds it. A vehicle with
  anything to build does that first: the bridges are its last job.
- **In battle**: a broken bridge isn't built at all (no segments, no route nodes: units go round, or can't cross);
  one with rebuilding hours has the building site's corner flags (0x17B, the marker a construction shows) at its
  two ends (`PlaceBridge`).
- **Saved** beside the save, not in it: `SaveGame\<save>.bridges` (`Human.001.bridges`, `Custom.003.bridges`), one
  line a bridge, `sector x y hours`, written with the save and removed when there are none, read as the campaign
  loads; a new campaign in a slot removes the slot's. So the save stays the original's form, and the original game
  (which doesn't read the file) simply has its bridges back.
- *Seen (249)*: London's Westminster Bridge given as broken: not built, the flags at its north end when it has
  hours (the one difference from no hours); a broken bridge in Oxford rebuilt by its construction vehicle on the
  war map ("Bridge at ... rebuilt" in the log) and the `.bridges` file written again at the save without it.
  *Not yet*: a bridge destroyed in a real battle and seen down at the next one.

### Group keys and Shift select (update 198)

In battle, with `[Modern]` "Selection keys" on (it is unless turned off):

- **Ctrl + a digit** keeps the selection under that digit. **The digit** alone selects what was kept (those
  still on the map), and pressed again with them already selected moves the view to them. In the game the
  digits build a "select group n" packet (0x12) that nothing acts on, so they do nothing there; Ctrl with
  the arrow keys is untouched.
- **Shift** held while picking adds to the selection instead of replacing it: a drag box, a click on one of
  the player's vehicles, or a click on a group icon. It adds vehicles to vehicles, and (round 605) defence guns to
  defence guns: any of the player's constructions with a weapon (the turrets, gun emplacements and the like), so a
  row of them can be given Force Fire (Ctrl + click on the ground) or an attack together. Shift + click on a gun
  already selected takes it out again. Other buildings are still selected on their own, and vehicles and guns
  aren't mixed. Shift has no meaning in the game's battles (on the war map it has, and that is as it was).
- (Round 605) **A drag box** with none of the player's vehicles in it takes the defence guns in it instead (the
  game's box takes only vehicles, so a box over guns did nothing).

Both work through the game's own selection (0x439000): the vehicles picked become one battle group, as a drag box
over several makes them. Guns are never put into one group: each keeps its own and all their groups are selected,
which the orders already take (a kept selection of guns, Ctrl + digit, comes back the same way).

### Battle zoom and HUD scale (updates 202 and 205)

In battle, with `[Modern]` "Battle zoom" on (it is unless turned off): `+` (or `=`) and the wheel forward go
closer, `-` and the wheel back go further, `R` puts it back. Each step is 1.25 times, about the view's middle.
The zoom is the land's only. The panels (the group icons, the minimap, the popup menu, the information page,
the end box) keep their size, which is the **HUD scale**: a slider in Modern Options, 50% to 300% in quarters
(`[Modern]` "HUD scale", a percentage, 100 unless set), taken at once.

How it is done (`FrontEnd::BattleView`, `BattleMap::SetView`, `BattleMap::Draw`): the picture stays the view
size. The battle map has three sizes: the picture's, the land's view (the picture's over the zoom) and the
panels' space (the picture's over the HUD scale). The land is drawn at its view's size and scaled to the
picture; the panels are drawn in their space and laid on it (below). The mouse comes in the
picture's pixels and is turned into the land's or the panels' as each is hit. With no zoom and the HUD at
100% it is the game's one pass straight onto the picture, the same picture as before.

The limits: the land's view is never less than half the picture nor more than twice it, nor more than the
land; the panels' space is never less than 640 x 480, which they are made for (so at a 640 x 480 view size the
HUD can be made smaller but not larger; at 1920 x 1080 it goes up to 225%). A new battle starts unzoomed.

**HUD layout** (round 502, V034-PLAN.md 2.9; `[Modern]` "HUD layout", the slider under HUD scale): 0 the
original's, 1 mirrored, 2 flipped, 3 both. Mirrored puts the war map's panel (frame, view buttons, Research,
minimap) and its calendar on the left, the messages beside the calendar, the status strip and the editor's line
on the right; flipped puts the panel at the top and the calendar, messages and strips at the foot. The battle
map's minimap goes to the other corner and its group icons are laid from the right and / or up from the foot.
Only where the pieces sit changes: each picture and all the text are drawn as they are, and the panel's pieces
keep their places on it. The clicks follow (they use the same rectangles). Off by default.

**Menu layout** (round 504, V034-PLAN.md 2.9; `[Modern]` "Menu layout", the last slider in Modern Options): 0 the
original's, 1 mirrored (the rows mirrored across the menu: Modern Options' two columns swap sides), 2 flipped (the
heading at the foot, the last row at the top; Up and Down follow what's on the screen), 3 both. Each row keeps its
plate and its text as drawn; the menu stays where it was on the screen (the rows are turned inside their own
bounding box). It is taken as each menu first shows (`Menu::Arrange`), so a change shows from the next menu opened.
Every menu, the menu-built editors included (the save, AI, text, object and sound editors, the earth editor's rows).

**The editors filling the window** (round 506, V034-PLAN.md 2.8; `[Editor]` "Full window", off): the menu-built
editors (the earth editor, the save editor and its menus, the AI and OJD editors, Unit records, AI tables, Texts, the
Editors list) are laid on a layer the size of the whole window in the menu's own pixels (`FrontEnd::MenuLayer`; the
Menu scale still sets their size) instead of a 640 x 480 one scaled up, the 640 x 480 rows in its middle.
`Screen::room` tells the screen the part of the window it has: the earth editor puts its menu at the window's side and
its earth in the rest; the editors' lists ("Save editor", "Units", "Research", "Seed keys", "AI editor", "OJD editor")
take as many rows a page as the window holds, `[Menu pages]` caps still applying. The game's own menus are untouched.

**Moving the HUD's pieces** (round 505, V034-PLAN.md 2.9, `core/HudPieces.h`): each piece of the maps' HUD can be
moved by a number of pixels (in the panels' space, after the HUD layout has mirrored and flipped it), and is always
kept on the screen. A mod carries them in a `layout.txt` beside its other files, a line a piece (its name, then how
far right and how far down; negative is left and up; `#` starts a note):

    war map panel -40 0
    battle minimap 0 -20

The player's own go in WoWRevived.ini's `[Layout]` section, the same names as keys (`battle icons=0,40` or
`battle icons=0 40`), and win over the mods' (the first mod listed wins over the others); `0 0`, the value written by default, is no
move and leaves a mod's as it is. The pieces: `war map
panel` (the frame, the view buttons, Research and the minimap, as one), `war map calendar` (with its speed
slider), `war map messages`, `war map strip` (the status strip and the editor's line), `battle minimap` (not the
big map, M) and `battle icons` (the group icons together). Clicks follow the pieces. Nothing moves unless set.

*Waiting on the testers* (the owner, update 206): the selection's brackets over a unit are drawn with the land,
so they grow and shrink with the zoom and look a little smudged when scaled. That is probably right (kept
small they would sit on top of a zoomed unit); to be decided when a build has been tried.

**The war map** (update 207) follows the HUD scale too: its panels (the calendar, the view buttons and
mini-map, the messages, the Build List, the popup menu, the information page, the boxes) are laid out in the
panels' space (`WarMap::SetHudSize`) and the map, its counters, routes and rubber band stay at the picture's
size. The war map keeps the mouse in the panels' space and turns it into the picture's pixels where it meets
the map (`MapX` / `MapY`: the sector and the counter under it, the rubber band, edge scrolling).

**How the panels are laid on** (`frontend/PanelLayer.h`, both maps): the picture under them is scaled into a
buffer of the panels' size, the panels are drawn on that as the game draws them (so their see-through parts mix
with what is under), and only the pixels the panels changed are put back on the picture, scaled. The rest of
the picture is untouched, so the map or the land is not softened by the HUD scale.

**The maps' tool tips** (update 232; the owner's question at 231) follow the HUD scale too: a sector's name, a
counter's, the panels' buttons' and the Build List's, on both maps, are laid on with the panels (`FrontEnd::Draw`,
`LayPanels`) where the mouse is in the panels' space. Until 232 they were drawn at the original size whatever the
HUD scale. A menu's tool tips go with the menu, at the menu scale.

What it doesn't do yet: the battle's drag box is drawn with the land, so it thickens and thins with the zoom.
The wheel isn't written to a playback recording (the keys are).

### War map zoom (round 631)

The owner (round 628): "5 worthwhile adding a zoom there as well". The war map zooms as the battle does: + and -, the
mouse wheel (`FrontEnd::OnWheel`, after the editor's wheel), Z to reset (R is the research screen there). Each step is
1.25 times; the map's view (`WarMap::viewW` / `viewH`, in the map's pixels) is from half the picture to twice it and
never more than the map's picture, so there's no black past its edge (`FrontEnd::WarView`). `WarMap::Draw` draws the
map and the editor's carried counters at that size into `landPixels` and scales them to the picture (`ScaleInto`);
the panels are laid on at the HUD scale as before. The mouse stays in the panels' space (`MapX` / `MapY` turn it into
the map's view); the edge scroll's border and the tool tips' anchors are in the picture's pixels. While the war map
editor has units picked, + and - are its groups' size. [Modern] "War map zoom" (on); [Keys] "War map zoom in" (=),
"War map zoom out" (-), "War map zoom reset" (Z). The zoom is kept while the game runs, not in saves.

### Colours (update 332)

**The menus' backings** (update 347, the owner): every row but a menu's last has the square see-through backing,
as the main menu's and the custom campaign's briefing's rows do; only the last (the bottom button) has the rounded
one. Modern Gameplay's Difficulty, Computer player and The default settings rows had the rounded one (fixed); the
Computer player and Difficulty menus take the main menu's look (style 0), their descriptions on its square backing.
The original's own menus (Display Settings among them) keep their own. Checked by a sheet of every menu the engine
adds (0x9001-0x9036) and the original's: every menu ends on a bottom button, none has a row after it.

**The save editor's new save** (update 347, the owner): its list starts with *A new save from the start*, so the
first time in there's something to open: the side's start file made into the first free campaign slot, named
"Editor", and opened in the editor at once (as New Campaign makes one); if no slot is free it says so.

**Game strings a copy lacks** (update 347): a TEXT.ojd string the game's file hasn't got takes the engine's own in
its place (`enginetext::GameFallback`): 0x534, Options' Credits, missing from an older Italian Text.ojd (WoWRevived's
own TEXT-IT.ojd has it, "Crediti").

**Descriptions in the menus** (update 346, the owner): every block of text in a menu (a custom campaign's
briefing, the Colours, Computer player and Difficulty menus' descriptions) has a darkened panel behind it, under the
rows' see-through backing, as the briefing's text frame had over the menus' backdrop, so its words read the same over
the war map or a battle (where the menu is opened from the map's own menu).
(Round 573, the owner: "it should always connect the white at the edge properly ... most if not all of the new stuff
should be a regular back".) A description's backing is the square one, as the standard above says of every row but
the last: the menu heading's glass, its middle section only repeated down the text (Canvas::DrawSpriteMiddle), so it
has no top or bottom edge and its white side edges join the rows above and below; as wide as the heading, the rows and
the bottom button (Menu::RowBacking), never wider. Anything new between a menu's rows follows the same: a regular back,
the rounded edges only on the bottom button.

Modern Gameplay, **Difficulty** (update 345, PLAN I37): the one base difficulty for every single-player game,
campaigns, civil wars, custom campaigns and skirmishes alike: a slider of five steps, the easiest, easier, the
original's (the middle and the default), harder and the hardest (`[Modern] "Difficulty"`, -2 to 2). It scales the
original's own difficulty knobs, the computer's side's Enemy modifiers in [Tweak] (its units' armour, its
manufacture and its research), by 0.7, 0.85, 1, 1.15 or 1.3; the player's side's Friend modifiers are left alone.
At the original's nothing changes (records, sweeps and saves the same). Part of the rules: in the rules text and so
the fingerprint only when it isn't 0, so a skirmish's record says it was played harder, and its replay plays the same;
a network match has none (both sides are players). The default settings put it back to the original's. The trained
computer players to come (Easy, Medium, Hard, PLAN I31) sit beside it, not in place of it.

Modern Gameplay, **Computer player** (update 342): the battle's computer player, the original's at the bottom of
the scale and WoWEngine's own after it (docs/ARENA.md): a toggle, *The original's computer player*, and a slider,
*Depth*, from the original's (0) to 10; the two are one setting (`[Modern] "Computer player depth"`), so ticking the
toggle puts the slider at the bottom and unticking it goes back to the depth last chosen. Its own menu, a row of
Modern Gameplay, so every menu keeps to a size that fits at 640 x 480 and above (checked at 640 x 480 and
1024 x 768). Part of the rules: a network match plays the original's. Below it, **The default settings** puts
every Modern Gameplay row and the computer player back to their defaults (the settings table's, the original's
computer player among them).

Game Options (and the war map's menu), **Colours**: a slider for each kind of side, the Humans, the Martians and a
civil war's rivals, turning its battle map colours round the colour wheel, a degree a step (15 until update 341;
the arrow keys move five, a drag any), with four of its colours shown beside it as they'll look; **The original
colours** puts them back; **Every side alike** (update 341) turns every side as the Humans are, so a civil war's two
sides look the same (a look only: no one becomes anyone's ally). A battle under way takes the new
colours at once. Kept as `[Colours] "Hue Humans"`, `"Hue Martians"`, `"Hue civil war other side"` (0, 0 and 150 by
default). Only the look: not part of the rules, so each player of a network match chooses their own. (Update 336) In
a single-player game the picker sets **that game's** colours, kept beside its saves (`<save>.colours`), a custom
campaign's starting from its own file; from the main menu it sets the player's own, used by every game without its
own. **Random colours** turns each side by a random step (the engine's own random numbers, never the game's).

### The music plays throughout (update 328, a MODERN FIX)

The original's music steps stop a track they find playing and then hold the music off until the map changes (the
CD's position left part way: update 265); in a skirmish this stopped the battle's music as the battle began. Now a
map's own track plays on and its step comes back as it ends, and a battle moves on to the battle's tracks at once.
`[Modern] "Music holds as the original" = 1` keeps the original's way. The music can always be turned off: Sound, the
music box. (docs/FINAL.md M1.) Closing the war map's or battle map's menu leaves any track playing whatever that
setting says (round 616): `[WoW Engine] "Music plays on past the menus"` = 0 (Sound Control) brings back the menu's stop.

### Placement hologram (round 497)

`[Modern] "Placement hologram"` (off by default): a building chosen from the battle map's Build List is shown under
the mouse as its own model, see-through, light green where it can go and red where it can't, with the original's
outline still drawn round it. The model is cut out of one of its kind standing on the map (the battle map editor's
hologram, [Editor] "Place by hologram", round 458, is the same); where none stands there, and for the lines of posts
(fences, walls, the military bridge), the outline alone is drawn, as the original's. Only the look: where a building
may go is the original's test either way. (V034-PLAN.md 2.10.)

### Walk about (update 326)

`[Modern] "Walk about"` (off by default): on the battle map F8 pauses the battle and walks it in first person, the
objects as cut-outs made from the game's own pictures. Single player only. docs/WALKABOUT.md, README-WALKABOUT.txt.

### The original game only (round 387)

`[Modern] "Modern options"` (1 by default) is WoW Engine's master switch. Game Options, Presets, **The original game
only** turns it off: every setting the presets set takes the original game's value, and the menus show the original's
entries alone (the main menu without the civil war, custom campaigns, skirmish and the engine's network game; Game
Options, the war map's and the battle map's menus without Modern Options, Modern Gameplay, Colours, Keys, Mods,
Presets and the editor). Game Options then has one extra button, **WoW Engine's options: turn them on**. The presets
never change the switch (`PresetValue` leaves it out), so As the original game doesn't hide the menus. (Round 390,
the owner) **A first start begins with it off**: the ini holding nothing of WoW Engine's own yet (no `[WoW Engine]
Started`, no `[Modern]` value), the original's values are set and the menus are the original's, with H on the main
menu and the one button in Game Options; turning WoW Engine's options on sets its own defaults and makes the main menu
again so every new entry shows; after that the switch stays in Presets. An install played before keeps what it has.
The tools' runs (screenshots, agents, the arena, records, matches, `--open`) never count as a first start.

### Units to a built group (round 406)

`[Modern] "Units to a built group"` (0, the type's own): a factory's new group has that many battle units, 1-256,
instead of its type's own number (5 armoured cars, 3 fighting machines...). Past 8 the original game would crash on
the save (the save editor's red). Never in a network game.

### Sound borders scaled (round 405)

`[Modern] "Sound borders scaled"` (off): on a screen larger than 640 x 480 all four sides of the sound borders are
scaled, not only the two the original scales (ODDITIES.md), so a sound off the right of a wide screen fades as one off
the left does.

### Colour vision (round 403)

`[Modern] "Colour vision"`: Normal (the default), Protanopia, Deuteranopia or Tritanopia. The whole picture is
corrected for that kind of colour blindness after everything is drawn (daltonised: the differences a viewer can't
see moved into colours they can), so every screen, map, palette, mod and overlay is reached.

### The demo battle (round 400)

`[Modern] "Demo battle after"` (minutes, 0 never, the default): left that long with nothing pressed on the main menu
(or any menu on its backdrop or the CD Player's; in the editors only with `[Modern] "Demo battle in editors"`), the
game plays a demo battle: a battle skirmish from a fresh seed, the computer on both sides, a large invading army
(attack 600%) against a small garrison (30%) in a fortress, so the turrets and defences hold as they would. Two lines
over it say its seed and how many battles a seed holds (`[Modern] "Demo battle side"`: Both, the default, takes the
Humans' side and the Martians' in turn, half each, or Humans or Martians only; `[Modern] "Demo battle settings"`:
any keys of a skirmish line, `size=2 attack=600 garrison=30 base=2` by default; each battle is recorded as a
skirmish is, so a good one can be played back: the demos, their seeds, their lengths and their records are one more
corner of the state space, and like every Modern option the demo and its settings are off with the original game
only and on with the rest) against the earths and maps in all. When it's decided, the
next starts five seconds later; a key or a click goes back to the menu, the player's own skirmish choices and side as
they were. Never in a game or a match.

### Watching, the replay clock and the HUD hidden (round 551)

`[Modern] "Watch in 3D"` (0 never, the default; 1 the demo battles; 2 the replays; 3 both) opens those battles in
Walk about's 3D view from above, running, the camera following the fighting (WALKABOUT.md). `[Modern] "Replay clock"`
(on): a replay has the war map's whole calendar at the top right (the Human clock or the Martian globe, the date or
the days gone by), its speed slider and its digits (1-9, 0 being 10), 1 to 10 battle ticks
an update; a press of either button anywhere else back to the battle's own speed, as a click stops the war map's
clock. F9 hides or shows the battle's HUD (the group icons, the minimap, the clock) in any battle; `[Modern] "Hide
the HUD"` 1 starts the replays and demo battles with it hidden, 2 every battle.

### 12 o'clock (round 398)

`[Modern] "12 o'clock"` (off): the war map's finishing times show noon and midnight as 12pm and 12am, where the
original prints 00pm and 00am (ODDITIES.md "Midnight and noon show as 00"); the briefing's calendar already shows 12.

### Clean up the kept copies (round 398)

Game Options, Presets, **Clean up the kept copies**, pressed twice: every `.previous` file beside the game and in
SaveGame (the log and the skirmish record from the run before) removed, the count said. Saves and the latest files
are never touched.

### Side swap (round 387)

`[Modern] "Side swap"` (off): H in a single-player game switches the side you order on the war map and the battle
map, as it does in the editor; never in a network match. The computer goes on playing its own side.

### Undo in play (round 482)

`[Modern] "Undo in play"` (off; V034-PLAN.md 1.7d, the owner: "with the replay system anyone could undo build or warmap
moves easily as well ... during gameplay that is, provided it isnt online"): on the war map of a single-player game,
Ctrl+Z takes the last order back (a move sent, a Build List's order, a retreat, a factory held or let go) and Ctrl+Y
makes it again. A move can only be taken back while its units haven't set off (no hour of the route gone), as the
right button's cancel only calls back a route that hasn't started (the owner: "make sure undo cant do if units have
started moving between sectors ... this undo feature meets the same spirit"); after that it says it's too late. The game as it was just before each such order is kept (the last 50, in memory), and stepping back
opens the war map from it as a load does: the clock, the computer's side and everything else go back with it. A
battle fought clears them (its result isn't taken back), as does opening another game. Never in a network match;
the save's slot isn't written until the game is saved, as always.

### Key bindings (update 209)

The two maps' keys can be changed in WoWRevived.ini, section `[Keys]`: an entry for an action with the key's
name (SDL's names: `Up`, `Backspace`, `F1`, `R`, `=`, `Keypad +` ...). An action with no entry keeps the
game's key. The game's key for an action that has been given another does nothing, unless another action is
given it. `FrontEnd::BoundKey`. (Update 350, PLAN I9) **Game Options, Keys** shows and changes them: five pages
(each map's actions in two halves so every page fits at 640 x 480, and the keys that don't move), each row an action
and its key; a row pressed waits for the next key and keeps it in `[Keys]` (Escape keeps the old one; the game's own
key is kept as no entry); More keys steps through the pages; The game's own keys clears the page's map
(`frontend/Keys.cpp`).

(Round 385) The screen is built from groups (`FrontEnd::KeyActions(group)`): the war map, the battle map, the battle
map editor and the war map editor, each cut into pages of nine rows, as many as its keys need, then the keys that
don't move; the heading counts the pages ("(5/8)"). A new key is a row in its group's table and gets its page by
itself. The battle map editor's keys are translated only while its editor is on (its own bindings first, then the
battle map's); the war map editor's on its screen. A binding can be a keyboard key (SDL's name), the mouse's middle
or side buttons (`Mouse Middle`, `Mouse 4`, `Mouse 5`) or a game pad's button (`Pad A`, `Pad D-pad Up`...): they reach
the game as keys of their own (`core/InputNames.h`; main.cpp opens game pads as they're plugged in) and records keep
them as they keep keys.

(Round 629, the owner: "in the long run every key should be rebindable") The war map's clock speeds are actions too,
`War map speed 1` to `War map speed 10` (the game's `1`-`9` and `0`, 0x41F640), one row each ("Clock speed n",
`KeyAction::arg` filling the row's number). [Modern] `Smooth key scrolling` takes the four scroll actions after
binding: a keyboard key held glides the view (`FrontEnd::SmoothScrollKey`, `GlideUpdate`, `Screen::ScrollBy`); a
mouse or pad button bound to one keeps the jump. [Modern] `Lock mouse` (0 off, 1 the maps, 2 always) keeps the pointer
in the window (`SDL_SetWindowMouseGrab`).

(Round 632) Two more groups: `KeysWalk` ("Walk ..." rows, 27) and `KeysDrawing` ("Drawing ...", 17, the earth drawing,
screen 0x907B, keys with Ctrl left alone). While walking about the battle map's bindings are skipped except `Battle
walk about`, `Battle hide the HUD` and `Battle keep favourite` (`BoundKey(key, group, only)`), then the walk group's.
Walk.cpp reads its held keys through `BattleMap::Setup::walkKeyHeld` (`FrontEnd::WalkKeyHeld`: the game's key if it
isn't freed, or any key bound to the action, mouse buttons included). The battle map's F8, F9 and X and the editor's
Delete and Insert are rows of their groups.

(Round 633, the owner: "everything should always be rebindable because of accessibility generally") `KeysEvery`: 86 rows `Key <SDL name>` (the signs, which an ini's names can't hold, in words: `Key Equals`, `Key Semicolon`, `Key Full Stop`...) (and `Key Left click`, `Key Right click`,
`input::ClickLeft` / `ClickRight`). main.cpp passes every keyboard, mouse middle / side and pad press through
`FrontEnd::RemapKey` (BoundKey over the group; not while a Keys row waits, `CapturingKey`) before the window's own keys
(Alt+Enter, Pause, playback's Escape) and before recording; a moved Ctrl / Shift / Alt is set or cleared in SDL's mod
state as it goes down and up, so the game's `SDL_GetModState` reads follow it; a key moved to a click sends 0x201 /
0x204 at the pointer. `FrontEnd::NoteHeld` keeps the keys and buttons held (cleared when the window loses focus) and
`KeyHeld(gameKey)` answers through Every key, under `WalkKeyHeld`. Screenshot and agent keys go through RemapKey too;
`hold:<name>` / `let:<name>` press and let go a key as held.

| Battle map editor action | Game's key | War map editor action | Game's key |
|---|---|---|---|
| Raise / lower the ground | Page Up / Page Down | Add a sector / cut a sector | A / Delete |
| Flatten the ground | End | Larger / smaller | `=` / `-` |
| Water or land | W | Wider / narrower | `]` / `[` |
| Land a pod | P | Reset the hand edits / a new seed | R / N |
| Stamp the fractal / next fractal | F / G | The other side's look | H |
| | | Jelly drag on or off / the land's pull | J / L |
| | | Undo | Backspace |
| | | Merge a sector | M |
| | | Roughen a border (Shift: smooth) | E |
| | | Fractal along a border (Shift: none) | F |

| War map action | Game's key | Battle action | Game's key |
|---|---|---|---|
| War map scroll up / down / left / right | the arrows | Battle scroll up / down / left / right | the arrows |
| War map top / bottom | Page Up / Page Down | Battle top / bottom | Page Up / Page Down |
| War map centre on sector | Home | Battle centre on selection | Home |
| War map unit view / construction view | F1 / F2 | Battle previous unit / next unit | `,` / `.` |
| War map resource view 1 / 2 / 3 | F3 / F4 / F5 | Battle halt | Backspace |
| War map next view | Space | Battle minimap | Tab |
| War map research | R | Battle zoom in / zoom out / zoom reset | `=` / `-` / R |
| War map stop time | Backspace | | |
| War map message history | M | | |
| War map panel | Tab | | |

Not bindable: Escape, Enter, the digits (the war map's speeds, the battle's group keys), Ctrl and Shift, and
the menus' keys.

### The engine's own files (update 209)

The engine's loose files (`WoWEngine/dat` and `WoWEngine/maps`: the owner's fixed and enhanced files, the
backgrounds for each view size in `dat/extra`, the wider war map in `dat/warmap`, the larger minimaps) are
found without being copied by hand:

- **A release** (`tools/make_release.py`) has them as `DAT` and `MAPS` in the release folder. The game is
  installed into that same folder, so they sit beside the game's own files and are read as the game's loose
  files are (a loose file replaces the archive's copy; in MAPS too, the engine's fix).
- **A build run where it was made** looks in the source folder it was built from (`WOWENGINE_SOURCE_DIR`),
  and any build looks in `dat` / `maps` beside the program, when the game is installed somewhere else
  (`GameFiles::AddOverlay`: paths beginning DAT or MAPS look there first).
- **Which background for which view size** needs no swapping of files (WoWRevived's launcher copies the
  size's files over the ones in `DAT`; the engine doesn't): for the view size in use the engine reads
  `DAT\extra\<width>x<height>\<name>` when it is there, and the plain `DAT\<name>` otherwise
  (`Resources::FileFor`), and changes over at once when the size is changed in Display Settings. So the
  files in `DAT` itself can stay the 640 x 480 ones. Repacking them into Dat.wow is for later (the owner).
- `--no-loose` on the command line leaves them out (the game's files only), which is what the parity checks
  use. The log says which folder is used ("Loose files:") and, for each view size, which of its backgrounds
  were found ("View size ...: backgrounds in ...").

### Discord rich presence (update 212)

As WoWRevived has it (`WoWPatches/_inmm/winmm_driver9x.cpp`), in `platform/Discord.*`: `discord-rpc.dll` is
loaded if it is next to the program (or anywhere Windows finds it), and the presence says where the player
is, in the game's language (`[WoW Engine]` "Language"), with the time the session began:

| Where | State / details (English) | Image |
|---|---|---|
| The menus | Deciding the Fate of Earth / Main Menu | `cover` |
| A Human campaign (its war map exists, whatever is over it) | Defending Earth / Human Campaign | `human` |
| A Martian campaign | Invading Earth / Martian Campaign | `martian` |
| The CD player | Listening to the Score / CD Player, the track's name | the track's (`cd_bd1`-`cd_bd7`) |
| A network game (when there is one) | Battling for Dominance / Multiplayer Skirmish, the side as the small image | `network` |

The same application id (1527400154154402022), texts (five languages) and image keys as WoWRevived, and the
same rule for sending: when the state changes, when the CD player's track changes, when Discord (re)connects,
and every 16 seconds otherwise. `[Modern]` "Discord rich presence" = 0 turns it off. The log says whether it
started ("Discord: ...").

- **The DLL must be the 64-bit `discord-rpc.dll`** (the `win64-dynamic` one of discord-rpc's release). The engine
  is a 64-bit program; WoWRevived's copy is 32-bit, for the 32-bit game, and won't load. The DLL is
  `resources/discord-rpc.dll`, with discord-rpc's licence (MIT, Discord, Inc. 2017) beside it as
  `resources/discord-rpc-LICENSE.txt`; the build copies both next to WoWEngine.exe and the release script puts
  them in the release (update 217). The one in the repository is the 64-bit one since update 218 (the owner
  replaced the 32-bit one first added), and the owner has seen it working.
- Windows only. Not tried: there is no Discord here to try it against; the code builds and does nothing
  without the DLL.

### Menu scale (update 231)

The menus are 640 x 480 and the original never scales them: at 1920 x 1080 they sit small in the middle of the
picture. `[Modern]` "Menu scale" (a percentage, a quarter a step, a slider in Modern Options under the HUD
scale's) draws them larger. The slider goes from 100% up to the largest the view size takes (update 233: 225% at
1920 x 1080, the largest of the sizes; 200% at 1600 x 900 to 1680 x 1050; 150% at 1024 x 768 to 1366 x 768;
125% at 800 x 600; at 640 x 480 it can't move), and a larger value in the ini is drawn at that largest. 200%
doubles every pixel; the others mix the four pixels round each point, as the HUD scale does.

- **What is scaled**: the menus (every `Menu`: the main menu and its sub-menus, Load and Save, the war map's and
  the battle map's menus). Not the briefing, debriefing, research and CD player, which are laid out against
  backgrounds made for each view size (MODERN.md "Resolution"), nor the movies.
- **How** (`FrontEnd::Draw`, `FrontEnd::MenuArea`): the part of the picture the menu will cover is taken out, the
  menu is laid on it at 640 x 480 with the HUD's `LayPanels` (frontend/PanelLayer.h: the picture under it scaled
  down, the menu drawn on that so its see-through parts mix with what is under them, and only the pixels the menu
  changed scaled back up), and it is put back. The background behind a menu (the main menu's room, the war map)
  stays at the view size, unscaled.
- **The mouse** (`FrontEnd::ToScreen`): a point on the picture is taken back into the menu's 640 x 480 for the
  controls; the pointer itself is drawn where the mouse is, at its own size.

### The Modern Options menu's slider row (updates 210-214)

The two-column menus' slider is two sprites, both 520 x 32: `hugeslda.spr` (the see-through backing, 2 frames:
plain, lit) and `hugesld.spr` on top of it (the row's outline and the knob, 22 frames: the knob's eleven places
plain, then lit). Their full rows (`hugebut.spr` / `hugebutb.spr`) are 540 wide. The HUD scale row is drawn
540 wide from those same two sprites, both widened the same way (`Canvas::DrawSpriteWidened`, asked for by
`Menu::WidenLast`): a run of 20 columns is put in twice, and the run chosen is the nearest to the middle
where that leaves no seam (the columns after the run are the same as the run's own). So the ends, the
outline, the knob and the dithering are the sprites' own, with nothing stretched and no file to make.

The backing is the owner's own `hugeslda.spr` (update 215), a loose file in the engine's `dat` folder that
replaces the one in Dat.wow: the same size and two frames, made from the owner's pictures (frame 0 the dark
middle with dithered ends, frame 1 the even grey), with the palette entries the game's file uses (10, 12, 14,
17, 52). With `--no-loose` the game's own is used.

(A backing sprite that is itself wider than the control on it is centred under it, should one ever be made.)

### Enhanced assets (update 225)

WoWRevived's Enhanced Assets: the interface's sprites (the war map's panels, calendar and buttons, the popup
menus' icons, the research pictures, the CD player's pictures, the unit counters: 129 files) upscaled,
brought back to their size and re-encoded, which gives them a little more colour depth. They have the game's
file names and sizes and are in `dat/extra/HD`. With `[Modern]` "Enhanced assets" on (a box in Modern Options,
WoWRevived's launcher's name and tool tip; off unless turned on, as WoWRevived ships), a sprite is read from
`dat\extra\HD\<name>` when it is there (`Resources::FileFor`: a named override, the view size's folder,
then this, then the game's). Taken at once since update 231: the box calls `Resources::SetEnhancedAssets`, which
lets go of each sprite whose file changes (`Refresh`), so it is read again from the other place on its next use;
nothing that holds a sprite past a frame (the war map's picture and sector map, the battle's mini picture) is
among the 129 files. Not with `--no-loose` (`Resources::AllowEnhancedAssets(false)`).

WoWRevived's other asset option, **Larger Minimaps**, is not wanted in the engine (the owner, update 226): it
was the only way to a bigger minimap in the original, and the HUD scale does that here. `WoWEngine/maps` has
the regular minimaps; `dat/extra/UNITS` (the 32 x 32 battle unit counters that went with the larger ones)
is unused.

### The game's text (updates 219 and 220)

WoWRevived's updated TEXT.ojd files, one for each language and each tested in WoWRevived, are in `resources`
(`TEXT-EN.ojd`, `TEXT-FR.ojd`, `TEXT-DE.ojd`, `TEXT-IT.ojd`, `TEXT-ES.ojd`); a build and a release have them in
a `resources` folder beside the programs. **WoWLauncher** copies the one for the install's language in as the
game's `TEXT.ojd` (`install::CopyLanguageText`): at the end of an install, by the language the discs' marker
gave, and at its start when the game is installed already. Only that one file is copied, over the disc's;
no copy of the disc's is kept (the owner's decision, update 220). Nothing is copied when the language isn't
known. Once the copy is in, the launcher deletes the five files and their `resources` folder beside the
programs (update 227; the owner: less clutter), so they are only there until the first install or start.
A later reinstall from the discs therefore has no updated text to copy and leaves the disc's (put the
`resources` folder back from the release to get it again). The source's `resources`, which a build run
where it was made uses, is never deleted. The copy goes over the game's file under whatever case its name has (the Italian disc's is
`Text.ojd`); nothing is renamed (the renaming of updates 221 and 222 was taken out again in 223).
The engine itself reads whatever `TEXT.ojd` the install has and copies nothing (update 219 had it do
the copying, with a backup; both taken out).

### The engine's own text (update 226)

The strings the engine adds (the Modern Options menu's title, rows and tool tips, "Next Saves" and "Previous
Saves": 37 of them) are TEXT.ojd strings like the game's own, with ids 1400 to 1437, past the game's last
(1332). `core/EngineText.h` has them in English, French, German, Italian and Spanish.

- **WoWLauncher** copies WoWRevived's file for the install's language in as the game's `TEXT.ojd`
  (`install::CopyLanguageText`), adding only the game's own ids the file lacks (round 425: never the engine's,
  1400 up, which would overflow the original's 1333-id table, and the launcher can start WoW.exe on the same file;
  docs/FORMATS.md). The files in `resources` are not touched.
- **The engine** reads them from the install's `TEXT.ojd` if it has them (`Resources::String`), and otherwise uses
  its built-in strings in the install's language ([WoW Engine] "Language"), English for any not translated (an install whose text the launcher hasn't been over, or `--no-loose`'s plain
  disc text).
- A row's tool tip is its caption's id + 20. Tool tips have no line breaks in the file: the menu wraps them
  at 46 characters (`Menu::SetLastTip`). The captions keep to about 30 characters, the width of a column.
- **Not for the original game**: it has room for 1333 ids (0x414410) and would write past its table on these.
  Only the engine's install gets them; WoWRevived's own files stay as they are.
- "Music playback", "Enhanced assets" and their tool tips are WoWRevived's launcher's in every language. The
  rest of the French, German, Italian and Spanish is the engine's own translation and should be read over by
  someone who speaks each.

### The install's language (update 216)

The installer writes the language of the discs into WoWRevived.ini, `[WoW Engine]` "Language" ("English",
"French", "German", "Italian", "Spanish"), with the other settings. It used to be a file of its own,
`language.txt`: an install that has one has it taken into the ini and removed, by the installer or by the
engine's next start.

### Resolution (agreed with the owner, update 192)

- **The view size** (`[Screen]` "Size") is one of the thirteen sizes WoWRevived has menu backgrounds for, 640 x
  480 to 1920 x 1080. Nothing is drawn larger: past 1920 x 1080 everything would be too small to play, so a
  bigger screen gets the finished picture scaled up.
- **The first start** (no "Size" yet): the desktop's own size if it is one of the thirteen; past 1920 x 1080 the
  size nearest the desktop's shape (a 4K screen gets 1920 x 1080 at twice the size); any other, the largest
  that fits, of the desktop's shape if there is one. `FrontEnd::ViewSizeFor`.
- **The picture on the screen**: its shape kept, with bars where it doesn't fill (`[WoW Engine]` "Stretch" = 1
  fills instead); sharp pixels when it goes in a whole number of times, smoothed when it doesn't. Full screen
  unless `[WoW Engine]` "Windowed" = 1; Alt + Enter changes it while playing.
- **The window's size** (update 208): in a window, the size the player last dragged it to (`[WoW Engine]`
  "Window Size", width,height, written as the window is resized, not while it is maximised or fills the
  screen). With none kept yet the window opens at the view size, or as much of it as the desktop has room
  for at the same shape, in the middle of the screen. The picture is scaled to whatever size the window has.
  A new resolution chosen in Game Options while in a window (update 254, the owner's report) sizes the window
  as a start would: the kept size is dropped and the window takes the new view size (`main.cpp` `fitPicture`);
  while filling the screen, it's sized so the next time it goes into a window.
- **Backgrounds are never scaled.** The main menu's and the legal screens' (`humanbd`, `martbd`, `legal1`,
  `legal2`) are read from `DAT\extra\<width>x<height>\` in the game folder when the size has them there
  (`Resources::SetViewSize`), and drawn from the top left at their own size. The briefing, research and CD
  player backgrounds are the owner's 1920 x 1080 ones, loose in `DAT`, drawn from the top left and cut off by
  the picture's edges.
- **The controls are centred** both ways: a 640 x 480 screen is drawn from the middle 640 x 480 of the picture
  (`Canvas::SetOrigin`, `FrontEnd::Origin`), and the mouse is taken from there.
- **The war map** (193) is drawn at the view size: its panels keep to the picture's edges as they do in the
  original, the menus that open over it are centred, and a 640 x 480 screen over it (a briefing box, a movie)
  is drawn in the middle. `WarMap::SetViewSize`, called when the setting changes; the view's middle stays
  where it was. A save holds the camera as the original's 640 x 480 view would (the same middle), so a save
  made at any size opens in the original at the same place.
- **The war map's background**: the original picture (1498 wide) while the view is no wider than it, so there
  is no empty map to scroll into; the extended ones (1921 wide, with the Martians' coast of Europe, and their
  mini-map) only for a view wider than that. Both are 2544 high. The extended ones are read from
  `DAT\warmap\` in the game folder (`TEMP-HWM.SPR`, `TEMP-MWM.SPR`, the two `HI` sector maps, `mmini.spr`;
  `Resources::SetFileOverrides`). They hold the original picture at the left with 423 more columns of sea on
  the right, so sectors, counters and saves need no shifting. If they aren't there, the original picture is
  drawn in the middle of the view with black at its sides.
- **The battle map** (194) is drawn at the view size (`BattleMap::Setup` viewW / viewH, `SetViewSize` for a
  change while it is on): more of the land is seen, nothing is larger. The minimap keeps to the bottom right
  corner and its rectangle is the view's share of the land; the edge scrolling's speed goes by the view's
  width as the original's does (0x484DF0); the group icons wrap at the view's width; the end box is at the
  bottom middle; the Battle Options menu is in the middle. The sound's listener is the view's middle, and the
  borders are scaled as the original scales them for a larger screen (0x464B10, ODDITIES.md).
- **The briefing, debriefing, research and CD player** (195) are the exception to the centring: they are drawn
  at the top left. The owner's 1920 x 1080 backgrounds for them have the original picture's frames there (the
  briefing's two panels, the CD player's boxes, the empty drawer the research cabinet goes in), with the rest
  of the room drawn around them, so any view size shows the right part. `FrontEnd::Origin`.
- **The movies**: the game's own are drawn in a 640 x 480 picture and scaled up to fill the screen, their shape
  kept. A larger movie (WoWRevived's 1920 x 1080 `.mp4`s) is decoded at its own size, up to 1920 x 1080, and
  shown in a picture of that size (updates 203 and 204), so it reaches the screen at its own shape and
  detail. Before, the decoder shrank it to fit 640 x 480 and it played as a small strip.
  `Mp4Movie` (the size it decodes to), `MovieScreen::PictureW` / `PictureH`.
  - **Where the `.mp4`s come from** (the owner, update 248): they ship separately from the engine (about 1 GB),
    and the game's `.smk` movies (about 384 MB: FMV 41, FMV-Human 152, FMV-Martian 191) are kept and installed as
    now. The engine plays an `.mp4` where there is one and the `.smk` otherwise (`Movie::Open`).
  - **On macOS and Linux** (update 249; `src/platform/FfmpegMovie.cpp`): through the `ffmpeg` program where it's
    installed (on the PATH, or in /opt/homebrew/bin, /usr/local/bin or /opt/local/bin, where a Mac app started from
    the Finder doesn't look). `ffprobe` is asked first for the picture's size and frame rate and the sound's; if
    it isn't there or can't read the file, the `.smk` is played (logged: "... ffprobe isn't installed or can't read
    it; trying the .smk"). The picture comes from one ffmpeg process (decoded and scaled to the size shown, up to
    1920 x 1080, as BGRA down a pipe) and the sound from another (16-bit, the file's rate and channels), read on
    their own as Media Foundation's are. Nothing of FFmpeg is linked or shipped, so the engine starts without it.
    *Seen*: a 1920 x 1080 H.264 / AAC test movie as `FMV\TITLE.mp4` played on Linux, colours right; without
    ffprobe on the PATH, the `.smk` played instead. *Not yet*: the owner's own `.mp4`s, a Mac. AVFoundation (every
    Mac has it, as Windows has Media Foundation) would serve Macs without ffmpeg: a later step, needing a Mac to
    build on.
  - **Removing the `.smk`s** (the owner, 248-249): later, and only where the engine checks first that it can play
    the matching `.mp4` (on Windows, or with ffmpeg); until then the `.mp4`s ship separately and the `.smk`s stay.
- **The menus' fade** is off (MODERN FIX, update 204; `[Modern]` "Menu fade" = 1 puts it back). The game
  covers the view with bigBlack for a few ticks at each change of menu and holds a control's command for five
  ticks meanwhile (0x4065E0). bigBlack comes out dark red in the Human menus' palette and another colour in the
  Martians', and on a modern display the change reads as a flash of colour between menus. Without it a
  control's command is carried out at once. With it on, bigBlack (640 x 480) is laid side by side to cover a
  larger picture (update 203).
- **Where the files go**: the engine looks for `extra\<size>\` and `warmap\` inside the game's `DAT` folder,
  so the installer has to put `WoWEngine/dat/extra` and `WoWEngine/dat/warmap` there (PLAN.md D2).

## Options

### Graphics

- **HUD scaling**: a slider, 1x / 2x / 3x / 4x, for the war map's and battle map's panels, menus and cursors. The
  upper limit is an `.ini` setting, so larger steps can be allowed later for bigger screens.
- **Resolution scaling**: render at the original's resolution and scale the picture up, or render the views at a
  larger size (more of the map shown).
- **Windowed mode** and **fullscreen** (with the window's size remembered).
- **Scroll-wheel zoom** on the war map and the battle map: the mouse wheel zooms in and out, by 1x a step by
  default (`.ini` sets the step and the limits).

### Files

- **Every data folder overridable**: a loose file in `DAT`, `MAPS`, `SFX` or `VOX` replacing the copy in that
  folder's archive. The original does this for `DAT` only (a loose `dat\<name>` replaces Dat.wow's entry,
  0x414DE0). For `MAPS` it looks in a folder `Map` that doesn't exist (0x414FAB), so loose map files are ignored;
  the engine has that one fixed already (a modern fix, above). *SFX and VOX in (update 247)*: "Loose sound files"
  below.
- **Modern formats** accepted for the overriding files (PNG for sprites, WAV / OGG for sounds, and so on), so a
  fix or a mod needn't be encoded in the game's own formats. *In*: PNG for sprites (246, OVERRIDE.md) and the
  battle map's textures (240, TEXTURES.md), WAV for sounds (247), OGG (248, with stb_vorbis), MP3 and FLAC (363, dr_mp3, dr_flac), units' models from
  OBJ, glTF and GLB (248, docs/MODELS.md; glTF with cgltf). **Buildings stay as they are** (the owner, 248): an IOB isn't a model the game draws
  but a picture rendered beforehand from the game's one view of the battle map, cut into run-length patches (one
  for each lit triangle of a model the developers had) and lit by those triangles' normals. Replacing one with a
  3D model would need the engine to render buildings, which the game never did; their look is reworked with
  texture packs and PNGs instead (TEXTURES.md), whose pictures are cut back into the game's own patches, so a
  building keeps its outline.

### The documented WoWRevived.ini (update 248)

The owner (247): the ini should document itself, with every option in it. Every setting the engine reads (209 of
them: the original's it uses and the engine's own) has its default and a description in `core/SettingsTable.h`.

- **What's written**: under each section a line on what the section is, and for each setting its description
  (where one helps; a list such as `[Keys]` or `[Colours]` only has its section's) and, while it isn't set, its
  default as a live line: `Battle zoom=1`. (Round 485: until then it was a commented example, `; Battle zoom=1`,
  which did nothing; a player edited `; EnableFogOfWar=0` and the manufacture modifiers and wondered why nothing
  changed, and the owner: "I think the old version generated them commented out, we should remove or update that
  so the inis come out usable from the get go".) An old ini's commented example becomes a live line with what was
  written in it, so an edit made there now works. Only lines starting with `;` are notes. Some defaults aren't
  fixed values but worked out at run time, and stay unwritten: no `[Screen] Size` means the desktop's resolution
  on the first start, and the window's size and the first-start mark likewise. The first start is now told by
  `[Modern]` holding only defaults (`Settings::OnlyDefaults`), since the table writes them.
- **Who writes it**: WoWLauncher, at the end of an install and each time it starts on an installed game
  (`DocumentSettings`, `settingstable::Document`). A setting already set keeps its value and gets its description
  above it; nothing is added twice. (Round 381) The engine does the same as it starts (`Settings::Document`; not in
  a screenshot or agent run, which leave the ini as it is), so a missing WoWRevived.ini is made whole whichever
  program starts first, and deleting it gives every setting its default again. No default copy is shipped any more
  (the release's `WoWRevived.default.ini` is gone; `wowdump --default-ini` still writes one, for reference).
- **Keeping it**: `IniStore.h` (WoWPatches/Common, shared by the engine, WoWLauncher and the patch DLLs) and
  WoWRevived's C# launcher's `Shared/GameSettings.cs` now keep the file as written: comments and blank lines where
  they are, a changed value changed in its own line, a new value in place of its commented example, or after its
  section's last value. A file in the old form (no comments) is written back byte for byte (a unit test). Before,
  every save rewrote the file without its comments. *The C# side wasn't built here* (no .NET in the container).
- **The list** was made from what the engine reads in headless runs (`WOWENGINE_SETTINGS_LOG=<file>` writes every
  setting read and its default as the program ends; `frontend/Settings.cpp`) and the reads outside `Settings`, and
  checked against the source: every setting the engine reads is in the table and nothing else is. The original's
  settings the engine doesn't read (docs/review/SETTINGS.md: the platform's, the network game's, the developers'
  logging) aren't listed; a new setting the engine reads goes in the table too.

### Unit records (round 486; V034-PLAN.md 1.7j)

The owner (round 461): "make sure it all flows evenly and freely between the tools and editors, for example the AI
editor could be accessible while in the battlemap editor ... they could all be launchable from anywhere in the
warmap or battlemap in their own way". And (round 485, asked what "editing a battle without leaving it" meant): "I
presume that still all falls under the right editors/conditions such that it makes sense". It does: the first of
the editors over a battle, only in the battle map editor's own battle (never a campaign's, a skirmish's or a
network game's).

- **E** in the battle map editor (Keys: "Battle editor unit records") opens the panel as a menu over the battle,
  which is held while it's open, as U's place menu holds it. The selected unit's type is shown; with nothing
  selected, a list of the types on the map (a page at a time).
- **The records**: health (OBJ.ojd record 34, before the armour modifiers), sight (32), speed (37, the war map speed,
  which the battle map's driving goes by), build days (43), research days (39) and most in a sector (52). Each is a
  slider from 10% to 300% of the game's own value, in tenths; a record the type doesn't have (a building's speed) is
  left out.
- **Live**: a change is made in the war map's two tables (the player's side's and the other's), which the battle
  reads as it runs, so it shows at once; the type's units on the map keep their health in proportion. It lasts while
  that game is edited (the war map made again from its save takes it again) and goes with another game. *Put back as
  the game's* undoes the type's; turning the editor off undoes them all.
- **Save as a mod** writes the session's changes to `Mods\Unit records\units.txt` (with a mod.txt), which Game Options,
  Mods turns on for any game.
- **units.txt** in any mod: `<type> <name> <value>` a line (`1 health 135`), `;` or `#` a note; unknown types and names
  are left out (`ObjOjd::ApplyUnitEdits`, a unit test). With several mods the first one's line stays. A network match
  compares the mods' units.txt as well as their names, so two machines can't play with different records.
- *Next for 1.7j*: the AI's tables (round 488, below), the game's text, and WoW Viewer's AI and OJD editors brought
  in, the same way.

### AI tables (round 488; V034-PLAN.md 1.7j)

The second editor over the battle, on the same conditions as Unit records (the battle map editor's own battle only).

- **A** in the battle map editor (Keys: "Battle editor AI tables") opens the panel over the held battle. With nothing
  selected it shows the war map AI's fourteen [Tweak] values, seven a page (*The other tweaks* turns the page); with a
  unit selected, that type's strength. *A type's strength* lists the types on the map.
- **The tweaks** are the computer player's war map values the engine reads from the ini's [Tweak] section (AI Eff
  Threshold, AI Move Threshold, AI Frontline Attractor and the rest, `WarMap::AiTweaks`, traced at 0x4424D0-0x442850),
  each a slider from 10% to 300% of the loaded value. A tweak that's 0 is left out.
- **A type's strength** is the value the computer counts the type at when it weighs its forces against the player's
  (AI.ojd's weight for the type times the side's "AI strength table" multiplier, as the game reads it), a slider from
  0% to 300%.
- **Live**: each change is made in the running war map, whose AI reads them the next time it runs (the battle itself
  doesn't read these tables; the battle AI has none of its own to edit), and lasts while that game is edited.
  *Put all back as the game's* undoes them all; turning the editor off does too.
- **Save as a mod** writes `Mods\AI tables\ai.txt` (with a mod.txt). **ai.txt** in any mod: `tweak <[Tweak] key> =
  <value>` and `weight <type> <value>` lines, `;` a note (`ParseAiEdits`, a unit test); the first mod's line stays, and
  they're laid over the ini's tweaks and AI.ojd's weights. A network match compares the mods' ai.txt too.
- *Next for 1.7j*: the game's text over the battle (round 489, below).

### Texts (round 489; V034-PLAN.md 1.7j)

The owner (round 488's answer, "the games text editor you mean"): the game's own texts retyped over the battle, the
third editor on Unit records' conditions (the battle map editor's own battle only).

- **T** in the battle map editor (Keys: "Battle editor texts") opens the panel over the held battle. With a unit
  selected: its type's texts (its name, its name in research, what research says while and once it's done); with
  nothing selected, or *Every text*, the list of every text by its number, ten numbers a page (*More of them*, *Ten
  pages on*), TEXT.ojd's and the engine's own (a Multiverse earth's sector names among the first).
- **Picking one** shows the game's text and a field holding the text as it is now, the caret at its end. What's typed
  shows at once wherever that text is used and lasts while that game is edited; `\n` in the field is a new line, `\t`
  a tab. *Put back as the game's* undoes that text; turning the editor off undoes them all.
- **Save as a mod** writes `Mods\Texts\texts.txt` (with a mod.txt). **texts.txt** in any mod: `<id> <text>` a line,
  Latin-1 as TEXT.ojd is, `\n` a new line, `;` at a line's start a note (`ParseTextEdits`, a unit test); the first mod's
  line stays. The mods' texts are laid over everything else (`Resources::SetTextEdits`; `GameString` is a text
  without them), from the moment the mods are chosen, the front end's menus included. Texts don't change play, so a
  network match doesn't compare them.
- *Next for 1.7j*: WoW Viewer's AI and OJD editors brought into the engine (the AI editor round 490, below).

### AI editor (round 490; V034-PLAN.md 1.7j)

The owner: "the AI and general ojd editor should be intuitive and easy to use, if possible where we can we should
explain what sections of the AI.ojd means, how its bytes convert to rules for the AI to state machine follow etc ...
every editor has a baseline default level constraint which is geared towards and aimed towards making edits work with
the original games engine".

- **Ctrl+F7** from any editor (the Editors list's seventh row), or from the battle map editor over its held battle
  (also the last row of the A panel, AI tables). It opens the AI.ojd the game reads: a mod's, or the game's own.
- **What AI.ojd is.** A list of records. Each is `FF`, a line number (two bytes, low first; the game skips it), an
  opcode (two bytes) and the opcode's numbers (two bytes each):

  | opcode | numbers | what it says | what the computer does with it |
  |---|---|---|---|
  | 0 | type | a unit type's entry starts | (the table at 0x518B10, 696 entries) |
  | 1 | class | the type's AI class | see the classes below |
  | 2 | strength | what one counts for | times 1.0 in a Human game, 2.0 in a Martian one ([Tweak] multipliers), as it's read |
  | 3 | side | 0 Humans, 1 Martians | the sites after it are that side's |
  | 4 | sector | 1-30 | the sites after it are that sector's |
  | 5 | type, x, y | a build site | the first free site of a wanted type is where it's built |
  | 6 | type, x, y, x2, y2 | a site with a run | a fence's two ends (451-456 only) |

  The classes: **1** combat unit (counted in its sector's strength, moved and sent to invade), **2** constructor (what
  an idle factory makes first when none is free), **3** command building (one site a sector), **4** factory (kept
  busy), **5** other building (built at its sites), **6** resource facility (built as Build Resfac Eagerness says),
  **7** defence (counted in its sector's defence; one war map counter for a kind).
- **The AI's turn** (every 5 game hours, survey part07.md 2.1): it gathers its groups and weighs them (count times
  strength, class 1); scores its frontline sectors by the enemy's strength against its own defences (class 7);
  invades where its strength beats the enemy's by the Outnumber Force; builds, each at the sector's first free site
  of the class it wants; then gives each idle factory (4) a constructor (2) to make if none is free, else a combat
  unit. The editor says all this on six *How AI.ojd is read* pages, the first showing the file's first record's
  bytes and what they say.
- **Unit types**: each type with its class's name and strength, ten a page. A type's page: *Class* cycles 1-7, with
  the line on what the computer does with that class; *Strength* takes a number, with what one counts for in each
  kind of game; the bytes of its three records (opcodes 0, 1, 2), shown as they change. *Take this type out*; *Add a
  type the file hasn't* (from OBJ.ojd's types within the table; it starts as a combat unit of strength 10).
- **Build sites**: the Humans' or the Martians', then a sector (ten a page, with its count), then its sites (type and
  point, a fence's two points). A site's page: its type (picked from that side's buildings that are their own base
  type), x and y (and x2, y2), what the site does, and its record's bytes. *Add a site* puts the new one where the
  battle is looking when it's that sector's battle (else beside the sector's last site); I in the battle map editor
  shows it once it's in use.
- **Level: kept to what the original game loads** (the default): types 1-695, classes 1-7, strength 0-16383 (twice it
  still fits), sectors 1-30, sides 0 and 1, points 0-32767, two points only for fences and fences always with two.
  A number past these isn't taken (a note says so). **The engine's own level** (marked) lifts them for the engine.
  **Check it** lists every record past the level chosen, by line and opcode; the disc's file is clean.
- **Use it in this game now** (with a game being edited): the war map's classes, strengths and sites read again from
  the edited bytes, the AI tables' changes laid over them again, the battle's site marks too. **Save as a mod**:
  Mods\AI editor\AI.ojd (with a mod.txt). **Put it in the game's folder**: the game's own AI.ojd, which the original
  reads too, only while the check at the original's level is clean; the first time it keeps the old one as
  AI.ojd.original. **Undo** (50 steps), **Start again from the file**.
- Underneath: `AiOjd` (core/AiOjd.h) keeps every record as it is, line numbers too, so an untouched file writes back
  byte for byte (a test; `wowdump --aicheck`, in check_formats.py).
- *Next for 1.7j*: the TEXT, OBJ and SFX editors (round 491, below).

### TEXT, OBJ and SFX editors (round 491; V034-PLAN.md 1.7j)

- The owner: "excellent work, repo updated, continue and as there are only four ojds, we may as well have them each work together but also have their own unique differences, text, ai, obj and sfx are the four that exist, text and sfx are mostly just lists but there are some unique properties amongst them all." Then: "having unique editors might make more sense, as they all serve unique purposes and have unique properties and we only have f9-12 left so there is space if that would make more sense, I think it would / but the behind the scenes stuff can be somewhat shared"
- **Ctrl+F8 TEXT**, **Ctrl+F9 OBJ**, **Ctrl+F10 SFX**, each its own editor (its home, its *How it's read* pages, its
  lists), all on one core: core/OjdFile (the record form, each file's opcode table, groups and limits) and
  frontend/OjdEditors.cpp (the pages).
- Lists, 7 a page, with *Go to number* and *Go to it*: TEXT by id; OBJ by unit (op 15 and its 12, 13, 16, 18-64),
  graphics id (op 0 and its 1-7, 10, 11), sector (8), time of day (9), arrow (14), setting (17); SFX by sound (op 1
  and what follows) and setting (0, 14).
- A group's page lists its records; a record's page names its opcode and what it does, its fields 4 a page (each
  typed in and checked as typed; a bad value says so and isn't kept), what a field points at (a text, a sound, a
  unit: a link), its bytes, *Copy* and *Take out*. *Add a record* picks an opcode from the file's list.
- Together: a text shows the sound that speaks it (*Play*) and the units that use it; a sound lists its texts; a unit
  links to its name's text and its AI entry (the AI editor's type page); the AI editor's type page links back.
- The level: the original's by default (TEXT ids 0-1332, sounds 1-449, units 0-1008, sectors 0-30, text references
  0-1332, factions 0-2, SFX groups 1-3 of at most 5 samples, SFX types 0-5); the engine's (shared with the AI editor)
  lifts them to the engine's tables.
- *Check it and save it*: the level, the problems, *Save as a mod* (Mods\TEXT editor, OBJ editor, SFX editor),
  *Put it in the game's folder* (a clean original-level check only; X.ojd.original kept), *Undo* (50), *Start
  again from the file*. The game reads its changes at its next start.
- Replays (the owner: "make sure that changes and edits can flow through the replay and edit system accordingly, but also that the replay system is unable to save edits during a replay to prevent accidents"): a skirmish record keeps a `data` line (OBJ.ojd's and AI.ojd's contents, the mods and their
  units.txt and ai.txt); played with other data it logs so, and `--replay --verify` doesn't judge it (code 2).
  While a replay plays nothing is saved: the save slots (WriteSaveFile), every editor's save, put-in-the-game and
  use-it-now refuse with a note.

### Loose sound files (update 247; PLAN D1)

A sound sample can be replaced by a loose file, as a DAT file can (README-SOUNDS.txt is the players' version):

- **Where**: `SFX\<name>.wav` for an effect; `VOX\HUMAN\<name>.wav` (`VOX\MARTIAN\` in a Martian game), then
  `VOX\<name>.wav`, for a voice. `.snd` is read too: the libraries' own form, 16-bit mono PCM at the sample's rate
  (the engine read `SFX\<name>.snd` / `VOX\<name>.snd` before). In the game's folders and the engine's own `sfx` /
  `vox` beside the program or in the source folder (`GameFiles` overlays, which now take SFX and VOX paths as
  well as DAT and MAPS; a release copies them as `SFX` / `VOX`). No name is in more than one library (checked:
  SFX.WoW's 202, HUMAN.WoW's 153 and MARTIAN.WoW's entries share none), so the name alone picks the sample.
- **The name** is the sample's in SFX.ojd, as `wowdump --sfx` prints it (`[waroom1@22050]`) or WoWViewer lists
  the libraries' entries. `[Debug] Dave=1` puts "Dave: sound <name>" in the log as each is first used (0x466029),
  which is the easy way to find what a sound is called.
- **OGG** (update 248): `<name>.ogg` in the same places, after the `.wav` and before the `.snd`; Ogg Vorbis,
  decoded by stb_vorbis (`third_party/stb_vorbis.c`, public domain, unchanged; `DecodeOgg`) and then made the
  sample's form as a WAV is. Seen used in a battle headless (every SFX entry as an OGG).
- **MP3 and FLAC** (update 363): `<name>.mp3` and `<name>.flac` after the `.ogg`, before the `.snd`; every format
  but `.snd` goes through `DecodeAudio`, which tells WAV, Ogg, MP3 and FLAC from the file's first bytes (dr_mp3 and
  dr_flac, `third_party`, public domain, unchanged). The music (Music-Human, Music-Martian: `Music::Find`, a mod's
  folders first in every format) and a custom campaign's narration take the same four. Tested: wowtests' FLAC
  decode and a loose FLAC through `SoundLibrary` from a mod's folder; a mod's FLAC battle track played headless.
- **WAV** (`core/Wav`): 8, 16, 24 or 32-bit PCM or 32-bit float, any channels and rate; made the sample's rate
  (every sample in the game is 22050 Hz) by straight-line interpolation, and mono, or interleaved stereo for the
  sounds the table marks stereo (opcode 15; 0x465D10 gives those a two-channel buffer: 18 samples, the war room's
  ambients, the briefings, the title, victory and defeat music, the epilogues and OPTION), a mono file doubled.
  For a stereo sound a mono WAV at exactly twice its rate is read as the interleaved stereo it is (248: how
  WoWViewer exported the long ones). A 16-bit WAV at 22050 Hz of the right channels is read exactly.
  The log names each loose file as it's used ("Sound file: ...") or why one isn't.
- **The order**: the loose file first, the library's entry when there's none, as the original does with its
  developers' flag on. `[Sound]` "Search Libraries First" (0x465EB0, byte_58FE78; off unless set) puts the library
  first, the loose file only for a sample no library has (0x4660D4).
- **The original's own loose sounds** (0x466910) are looked for only with a developers' command-line flag
  (byte_4D12F4, from WinMain) and in other places (the name as given, `SFX\HUMAN\` / `SFX\MARTIAN\`,
  `VOX\English\` and `VOX\English\HUMAN\` / `MARTIAN\`, each `<name>.snd`); not copied, as nothing ships in them.
- *Seen working*: effects replaced in a battle headless (every SFX entry as a WAV, each logged as used). *Not yet
  seen*: a voice line (none played in the short test battle); it's the same code.
- **WoWViewer's export** (fixed in 248): it wrote each entry as `NAME.wav` with a mono header and a rate guessed
  from the length (44100 for over 30 s at 22050). Every entry that long is one of the stereo samples, so those came
  out the right length (stereo at 22050 is 44100 samples a second) and the engine reads them back exactly (above).
  The short stereo ones (the briefings, victory and defeat, OPTION) came out as mono at 22050, half speed. Since
  248 WoWViewer reads SFX.ojd (`WoWViewer/SfxTable.cs`, a port of `SoundTable::Load`'s opcodes) and writes, plays
  and draws each entry at its own rate and channels, and its Replace checks a WAV against them. *Not built here*
  (no .NET in the container): to be built and tried on Windows.
  *PNG for sprites is in (update 246)*: with Enhanced assets on, any `.spr` frame is replaced by a PNG beside it,
  named as WoWViewer exports the frames (`<name>_frame_NN.png`, or `<name>.png` for a one-frame sprite), at the
  frame's size or 2, 4 or 8 times it; drawn in full colour where the game draws the sprite as it is, and matched to
  its colour table elsewhere (`Resources::ApplyPngOverride`, `Canvas::DrawColour`). The rules are in docs/OVERRIDE.md.
- **Enhanced Assets** (an option of the earlier patched game, WoWRevived): every sprite extracted, scaled up and
  back down, which gives cleaner, more vivid colours. Off for parity work: a frame taken with it on doesn't match
  the discs' sprites pixel for pixel (update 158 ran into this on the war map's panel). To offer as an option.
- **Re-encoded sprites** (the owner's idea, a general enhancement): run every `.spr` through WoWViewer's RLE
  encoder (`SprEncoder.cs`), which packs tighter than whatever the game's files were made with and decodes to
  identical pictures, so the data gets smaller at no cost. Measured in round 597 (V034-PLAN 7.9): the gain is about
  2% of the sprites once packed (the game's runs were nearly as tight already); with rows shared and Dat.wow's copies
  stored once, core/Repack takes Dat.wow from 25.3 MB to 22.8 MB, and the install does it as it ends
  (install/Shrink, `[Install] "Smaller archives"`).
- **The owner's fixed files** (`WoWEngine/dat`, `WoWEngine/maps`: the WoWRevived patches for this version of the
  game), as laid out since update 166:
  - `dat` (loose): re-encoded sprites (the owner's RLE encoder packs them better than the original tool did) and
    the Cotton Factory and Airship model fixes. They work today as loose files in the game's `DAT` folder.
  - `dat/warmap`: the alternative war map backgrounds (`MWM`, `TEMP-HWM` / `TEMP-MWM` and their `HI` sector maps,
    `mmini`), to be chosen between by resolution.
  - `dat/extra/<width>x<height>` (640x480 up to 1920x1080): WoWRevived's menu backgrounds for each resolution
    (`humanbd`, `martbd`, `legal1`, `legal2`), the files its resolution switch swaps in.
  - `dat/extra/HD`: the Enhanced Assets set (129 sprites: the war map's panels, buttons, counters, calendar and
    so on, scaled up and back down; docs/ODDITIES.md, update 158).
  - `dat/extra/UNITS`: the 24 pixel counter sheets.
  - `maps`: until round 623, the sector 22 terrain fix (`LAND22.CLS`, which core/MapRepairs puts in MAPS.WoW
    since round 621) and the 60 regular minimaps, the disc's own bytes (not re-encoded, as this line said until
    round 622); the owner took them away in round 623. `maps/extra/larger`: the original game's Larger Minimaps, made
    from them at twice the size (round 622), which only WoWLauncher reads.
  How the engine should offer these (repacked into the archives by the installer, or picked at run time by an
  option) is for this stage; the owner: "we will look into it when we get that far". Nothing in the engine reads
  the `extra` or `warmap` folders yet.

### Controls

- **Keyboard bindings**: every key the game uses can be rebound (the scroll keys, Tab for the minimap, Home,
  Backspace's halt, the menus, the cheats' entry), saved in the `.ini`.
- **War map status strip** (in, off by default): `[Modern] "War map status strip"` = 1. A darkened strip at the war
  map's bottom left with the name of the sector or panel button under the mouse, and the engine's notes (a refused
  route). The original has no such strip (its names are tool tips); before update 133 the engine always drew it.
- **Sticky popup menus** (in, off by default): `[Modern] "Sticky popup menus"` = 1. The original's right-click
  popup (war map and battle map) stays open only while the right button is held, and an item acts as a button is
  let go on it. With the option on, the popup stays open after the right button's let go, an item acts as it's
  clicked, and a click anywhere else closes it. To go on the modern options screen as a toggle
  (`WarMap::SetStickyPopup`, `BattleMap::Setup::stickyPopup`).

- **Group keys** (to do; off by default): Ctrl + a digit keeps the selected groups under that number and the digit
  alone selects them again, a second press centring the view on them, as other strategy games have it. The
  original has nothing of the kind: its digit keys send packet 0x12, which no routine handles (checked in update
  150). Earlier notes listed "the group keys" as a missing parity item; they were an assumption from the genre,
  not something found in the game. Not to be added as parity work.
- **Shift adds to the selection** (to do; off by default): a click or a box with Shift held adds the groups to
  the selection, and Shift-clicking a selected one takes it out. The original clears the selection on every
  click and box (packet 4, 0x4976DA); its Shift path (packet 5, 0x497730) only runs with the debug flag
  byte_4D1279 set (update 150). The same goes for it: a modern option, not parity.

### Sound

- **Working sound controls**: now a modern fix, on by default; see "Modern fixes" above.

### Lights

- Decided: the lights toggle goes and the lights are always on; see "Modern fixes" above.

### Playback recordings (the owner, update 183)

The original's self-running demo (docs/PLAN.md 4.6, `core/Playback.h`) can't be switched on in the retail game.
The engine has it as the game does, the files and their format the game's own, and for now switches it from the
command line: `--record` writes the session's input to `Playback.1` in the game folder, `--playback` plays
`playback.1` to `playback.N` (`[Demo]` "Playback Files", 4), one file each time, and drops real input until the
file ends. Since update 197 both can also be switched from the Modern Options menu: "Record input" starts
writing `Playback.1` with the next input and stops when unticked; "Play a recording" plays the next file. A
recording made from the menu begins with the menu open, so it plays right when started from the same menu in
the same place. Escape ends a playback (the engine's own; the game drops every key until the file ends). Two things the engine adds, because a
recording is only raw input by frame number: with either switch the random numbers start from 1, so a recording
meets the same game it was made in; and a key the game has no virtual key for is kept as its own code with the
top bit set. A recording is only good from the state it was made from (the same start, the same save).

### Buildings the game names and never offers (the owner, update 186)

To be restored as options once the rest is done. What the data holds:

- **Matter Transfer Station** (type 122, Martian). A whole building in the data, never offered:
  - *It has*: its model `dat\MT_Main.iob` (GType 499) and six more parts (`MT_leg1`-`4`, `MT_mainb`,
    `MT_maint`, all in Dat.wow); armour 1500; 30 days to build; 80 days of research; its own war map counter
    (frame 124); its own standing sound (the type's +0xA2, sound 50, as the Repair Facility beside it has 49);
    an information page (text 600: "Matter transfer stations allow the rapid distribution of materials over
    great distances.") with its spoken version (sound 390); its name on the research screen (521) and
    "Researching Matter Transfer Station" (522).
  - *It lacks*: a builder (records 49 to 51), so nothing can be told to make it; and its "research done" text
    is string 523, which reads "Unused": the developers' own mark that it was dropped.
  - *From the owner* (update 187): it can't be made buildable in the original, but hex-edited into a save it
    exists; it doesn't seem to do anything. Their understanding of what it was for: helping the economy by
    evening out or linking resources between sectors, which is what the page's text says.
  - *Not yet looked at*: whether it is anywhere in the research tree's data; whether any code names type
    122; what the economy's distance cost (`[Tweak]` Distance Crippler VX / VY, the spread of supply between
    sectors) would have to do for a station to "distribute over great distances".
  - *To do, after everything regular works*: the constructors as its builders behind an option; its research
    item; an effect on the economy designed and agreed with the owner; its "research done" line written.
  - *Done, round 610*: [Modern] "Matter Transfer Station" (on): its research item at the end of the Repair
    Facility's page (80 days), built by the Repair Facility's builders, the player's side only (both in a network
    match); "Research done lines" shows its page's text (600) where 523 says "Unused". Its bonuses, agreed with the
    owner ("general organisation and it improving the economy ... though it doesn't need 2"), each an option, off:
    "Matter transfer" (station sectors pool their supply, no Distance Crippler) and "Organisation" (half the time
    from one station sector to another).
- **Railway Platform** (type 59, Human). Little more than a name: the strings 404 to 407 (its name twice,
  "Researching Railway Platform", "Completed research for Railway Platform"), a war map counter frame (95),
  and a page's text that nothing points to (567: "Construction of a temporary rail depot helps to speed up
  transportation."; the type's own page is 0, so no spoken version is tied to it). In the unit table it has
  no side, no model, no armour, no building or research time and no builder, and there are no railway tracks
  in the data. It needs a model made before it can be anything; until then it stays behind a testing option.
  By its text it would have sped up the Humans' movement between sectors, as the station was to speed up the
  Martians' materials.

## Game modes

- **Campaign extras**: Martian against Martian, and Human against Human. *Designed with the owner (update 236)*:
  "The civil wars" below.
- **Multiplayer** (the original's network game is in docs/TASKS.md; this would be a modern take on it). The owner
  (update 238): in the long run the network game should be just another menu option, not something that needs
  the game started with the network version enabled (and the menus that changes, such as Single Player Options).
- **Auto-resolve a battle**: settle a battle on the war map without playing it on the battle map (the engine
  already does this when a sector's map files are missing).


### The civil wars (designed with the owner, built in update 236)

Two new campaigns, each one faction against itself (PLAN.md F1).

- **Human Civil War**: the Humans divided, on the Human war map. **Martian Civil War**: set after the Humans have
  lost the Earth, the Martians divided, on the Martian war map. **No pods** in either (`WarMap::DropPod`): both
  sides grow by their own construction and production. Tried headless for a fortnight of game time each: the
  Martian computer player builds a Communications Centre, makes units and invades its neighbours without pods.
- **Where they are chosen**: the main menu has "Human Civil War" (under Start Human Game) or "Martian Civil War"
  (under Start Martian Game) under Start New Campaign (command 0x9003), then **Choose Side** (update 261, the
  owner), then the slots and the name as for a new campaign, and straight to the war map (no intro: the faction's
  tells of the Martians' coming).
- **Research** (update 276, a tester and the owner): every research trigger counts as met for both sides
  (`Research::UpdateTriggers` with `allMet`). In the campaigns some items wait on meeting the other faction's machines
  (Hover Bombs on the Ironclads); in a war within one faction those are never met, so the items opened only by
  encounters are open from the start, each still after its own prerequisites.
- **The sides** (update 261): the Human Civil War's **Rebels** (Scotland, home the Grampian Mountains; the side it
  had before the choice) and **Loyalists** (London's); the Martian Civil War's **Resistance** (home London, the
  Martians who would spare the Earth; the side before the choice) and **Imperialists** (the base in the
  Grampians). The second side is the start with the two sides changed places (`PlayOtherSide`: each sector's H and
  A lists and owner, the view on the new home), and the save's campaign word keeps it
  (`CampaignFlags::OtherSide`, 0x800); the homes follow it (`CivilWarPlayerHome`, `WarMap::PlayerHome`, the battle
  map's end check). A custom civil war has no choice (its file says which sectors are the player's). The names are
  the owner's for the Martians; the Humans' were picked here (`enginetext` 1467-1471, tips 1488-1491).
- **The weed** (update 261): in the Martian Civil War a battle in a sector the Resistance holds draws its land and
  nature as unspoilt (shade digit 0): its weed grows green, like any plant. The Imperialists' sectors have the red
  weed as the regular game has (BATTLEMAP.md, the digit).
- **The start** is made when a civil war begins, from the side's own start file (`core/CivilWar`,
  `MakeCivilWarStart`), so no start files of the engine's are shipped. The split mirrors the regular game's, the
  player starting from the opposite side to the regular game's. *A first draft, to be evened out with the owner*:
  - Human Civil War, from Human.000: the Martians taken out; the Human objects and sectors in Scotland (sectors 1-4
    and 6-9) stay the player's, every other one goes to the other side (London's: 17 sectors to the player's 3);
    the player gets a copy of London's objects in the Grampian Mountains (3), and a Construction Vehicle (28)
    there for each the other side starts with (update 265: Human.000 keeps its two in the Lake District and
    Oxford, both London's, so the Rebels had none; `mirror` in CivilWar.txt).
  - Martian Civil War, from Martian.000: the Humans taken out; the Martians' base in the Grampians becomes the
    other side's, and the player gets a copy of it in London. Every other sector is no one's.
  - A copied HQ takes its new sector's form (London's Command Post 278 is a 58 elsewhere, the Grampians'
    Communications Centre 830 a 120); `WarMap::HasCommandPost` takes either form in a civil war.
  - **The layout is a text file** (update 237): `dat\CivilWar.txt`, shipped in the engine's `dat` folder (DAT in a
    release), says for each civil war which sectors' objects stay the player's, go to the other side or are taken
    out, which sector's objects the player's home gets a copy of, and where they go (`CivilWarLayout`). It's read
    when a civil war begins, so a change is tried with a new campaign and no rebuild; lines it can't read are noted
    in WoWEngine.log ("CivilWar.txt line n: ..."). Without the file (or with `--no-loose`) the same draft is built
    in (`CivilWarLayout::Default`; a unit test checks the two agree). (Round 408) `remove = sector type [count]` takes
    objects of a type out of a sector and `add = sector player|other type [count]` puts copies of one in, for either
    side, so a civil war's start can be laid out object by object. The homes can't be moved by it: the war map,
    the battle map and the endings know them as the Grampians (3) and London (30) by the campaign.
- **Sides and factions** (`core/Campaign.h`): the save's H lists are always the player's side and the A lists the
  other's, whatever their factions, so the engine already thought in sides. What changed is every place that took
  the other side to be the other faction, which now asks the campaign (`WarMap::OtherIsHuman`): the other side's
  research tree, command building, the computer player's rules (AI.ojd's sites for its faction), its facilities, the
  Martian "infestation" count, the research and build times' Friend / Enemy modifiers (`WarMap::ModifierHuman`),
  the battle's research (asked by side in a civil war: `BattleMap::ResearchDone` / `ResearchMultiplier`), and the
  homes and endings (`WarMap::EndsCampaign`, `PlayerHome`, the battle's end box). In the regular game each gives
  what it gave before; the two parity battles are unchanged.
- **The economy**: each sector's six stock slots were the Humans' 0-2 and the Martians' 3-5. In a civil war the
  player keeps its faction's slots and the other side has the other three (`WarMap::SlotBase`), while its facility
  types and deposits stay its faction's (`FactionBase`, `FactionKind`), so the two sides never share a stock.
- **Each side's unit table** (update 237): the war map keeps a second copy of the unit table for the other side
  (`ObjOjd::OtherSideUnits`, `WarMap::Units(players)`, the battle setup's `otherUnits`), each type marked as the
  other side's, which takes its faction's Enemy armour modifier ([Tweak] "HumanEnemy / MartianEnemy Armour
  Modifier") whatever the side played. Only the full-health lookups choose the table, by the object's side
  (`WarMap::UnitMaxHealth`, `BattleMap::MaxHealth`); everything else reads the one table as before. In the regular
  game the copy gives the same numbers (the other side's types are the other faction's, which take the Enemy
  modifiers already); in a civil war the other side's units now take the Enemy ones where they took Friend. The
  copy is also where per-side data would go: the other side's textures for a texture pack, say.
- **Damage**: the game gives a hit the target's armour from the target's faction and the attacker's improvements
  from the other faction's tree. In a civil war the attacker is the same faction, so there: the target's armour
  from the target's side and the attacker's faction's improvement from the attacker's side.
- **Colours**: the war map's borders and mini-map already go by side (the player's and the other's), so they tell
  the two apart unchanged. On the battle map the other side's units are drawn through their shade tables with the
  hue turned 150 degrees (`ShadeTable::HueRotated`, `BattleMap::OtherSideHue`): blue-violet against the player's.
- **Saves**: `HumanCW.00n` / `MartianCW.00n` in SaveGame, with the engine's tag at the start (`WOWE`, the tag's
  version, the campaign; core/Campaign.h) and then the original's layout, the research holding the player's side's
  block and then the other's. The original game lists only `Human.00n` / `Martian.00n`, so it never meets one. The
  Load menu lists the regular saves and then the civil war's, shown with "(Human Civil War)" / "(Martian Civil
  War)" after the name (the stored name is the player's); Save and Select Campaign to Replace list the kind being
  played or started.
- **Endings** (update 237): no movie. The regular victory and defeat movies are about London falling or the
  Martians being driven from Scotland, so a civil war's end goes straight to the credits (FrontEnd, 0x80FE).
- **Texts**: the debriefing's "The Martians / Humans in this sector were eliminated" and "... are occupying this
  sector" say "the enemy" in a civil war (engine strings 1454, 1455). The menu entries and tags are 1450-1453.
  The French, German, Italian and Spanish are the engine's own wording.

**Not done yet, or to decide with the owner:**
- The start layouts' balance (the Human Civil War's draft gives London's side 17 sectors to the player's 3).
- No movies at either end (the owner: none for now).
- The other side looks the same on the war map's counters (the owner: maybe retextured later) and is told apart
  on the battle map only by the hue turn, until a texture pack gives each side its own textures (below).
- Voice lines that name the other faction ("Martians sighted" and the like) are the regular game's: to be reworked
  for the civil wars later (the owner).
- The Single Player Options menu (with the network version enabled) has no civil war entry yet (moot once network
  play is a menu option, above).
- `CivilWar.txt` says only which sectors' objects go where and where the player's copied base goes. It can't yet
  set how many units or buildings a sector has, or add any: `add` / `remove` lines are the obvious next step.
- `ReceiveSpecial`'s Martian research (items 132 / 133) is asked of the receiving unit's side: *provisional*.
- A battle between the two sides hasn't been played through headless (their forces start far apart); the colours
  were checked on the regular pod battle made to count as a civil war.

## Tools

- **Level editor**: the battle maps' ground and scenery, and the war map's sectors.
- **War map creator and new campaigns** (the owner's idea): with the level editor, a tool to make a war map
  (the map, its sectors, links and starting forces), so whole new campaigns can be built and played.
- **Save editor**: the war map's objects, research and resources in a save. (Begun in update 310 as the editor:
  both sides of a game to order, and Options' Save editor to open any save in it; docs/SKIRMISH.md "The editor".)
- **Texture packs** (the owner, update 237; in since 240; the folders and the rules for the files are in docs/TEXTURES.md,
  update 238): new textures for both sides' units and buildings, which would
  also give the civil wars' two sides looks of their own (the other side's from its unit table, above). The first
  step is done: `wowdump --textures <game folder> <outdir> [level]` writes every unit's and building's texture as
  an 8-bit BMP into human/units, human/buildings, martian/units, martian/buildings and scenery, keeping the
  game's colour indices, with the battle map's midday shade table at a level (44 of 64 unless given) as the
  palette. Which side a model is on comes from the unit table (each type's model, +0x28, and its parts', which
  are unit types of their own); a model no type names goes by its shade slot (1 Human buildings, 2 Human
  vehicles, 3 Martian vehicles, 4 Martian buildings, 10 nature).
  - A unit (WOF) has one texture atlas 256 pixels wide that its faces map into: repainted in place, its layout
    kept.
  - A building (IOB) isn't textured. It's a picture rendered beforehand from the game's one view, cut into
    run-length patches, one per lit triangle of its model, each placed from the building's anchor and lit by its
    triangle's normals. `IobModel::Picture` puts them back together; the export writes each building's
    `<name>.patches.txt` beside it, with each patch's pixel bounds in the picture, so a reworked picture can be cut
    back into the same patches as long as the outline stays. Patches can overlap (the later drawn over the
    earlier), which is a likely reason building edits have gone wrong in other tools.
  - For now (the owner, after 237): the pack is made in any colours and quantised back to the game's indices and
    shade tables on the way in, so it works with the engine as it is (and the original). The export's palettes
    are what to quantise against: each side's midday table at the level the export used.
  - **Read since update 240** (with Enhanced assets on): PNGs in `TEXTURES` beside the program, laid out as the
    export, quantised on the way in; a unit's atlas replaced in its WOF and a building's picture painted back into
    its IOB's patches (`IobModel::Repainted`); the civil war's other side from `civilwar/<faction>/` without the
    hue turn. The rules for the files are in docs/TEXTURES.md. The engine reads PNG itself (`core/Png`: inflate and
    the PNG format, no library). This is the first of the common-format overrides below, for the textures only.
  - Later (the owner's plan): **overrides in common formats**. Game files overridden by loose files in ordinary
    formats (PNG / BMP for sprites and textures, OBJ for models, and the like) read in place of the archive's,
    so packs and mods need no conversion. Not designed yet; the engine's loose-file overlay (`GameFiles`,
    "The engine's own files" above) is where it would hang. Full-colour textures lit by the engine would come
    with it. *Sprites since update 246*: docs/OVERRIDE.md.

## From the earlier patched game

**The credits' hidden end must be kept** (the owner, update 181; they rate it near the top of this list). The
credits picture (GType 0x2F3, credits.spr) ends with a screen the scroll normally stops short of: the team
outside the St Martins Tavern (Dave, James, Mat, Dobbin, Craig, Charlie, Andy; three of the `[Debug]` flags
are named after them, docs/ODDITIES.md). The scroll ends 960 rows from the picture's bottom, and with the
`englishrose` cheat 480 rows from it, holding there 300 ticks (0x40574C, 0x40577C; `Credits`). The engine shows
it from the original file (seen in update 181). WoWRevived's edited credits picture took that screen off and
put "WoWRevived - Thor110" at the end, not knowing it could be reached. For any edited or enhanced credits
picture: keep the team's screen as the last 480 rows, and put added lines above it, where the normal scroll
ends, so both the line and the hidden end are seen.


The repository's earlier work on the original executable (unit fixes, asset updates and so on; see the readme
and the repository) has much that can be carried over: fixes to units' data and updated assets. To go through
once the engine is complete.

## Ideas from the owner (noted at update 199; not planned in detail yet)

- **Unlimited building** (the owner, update 245). *In (update 246)*: "Modern Gameplay", below.
- **Custom campaigns** (the owner, update 245). *In (update 246)*: docs/CUSTOM.md. A text file each in
  `Campaigns` in the main folder (update 247; `dat\Campaigns` in 246) (kind, name, start file, pods, a civil war's layout lines), the main menu's "Custom Campaigns"
  under the civil war, saves `SaveGame\Custom.001` on with the engine's tag and its flags, and a Load menu of
  their own ("Resume Custom Campaign").
- **Human units fire back from bridges** (the owner, update 238). *In (update 246)*: "Modern Gameplay", above
  (0x491123: the aim's bridge link test).

- **More save slots.** *In (updates 200 and 201), as pages*: the game has five slots; the Load and Save menus
  keep their five rows and get "Next Saves" and "Previous Saves" rows, up to slot 999 (the three digits of
  `Human.001`), so the menu is the same at every view size. The pages go by what there is, not by the slots'
  numbers (the owner, update 201: a save dropped in as `.999` beside a `.001` must not be 199 pages away):
  - *Load* lists the slots that have saves, lowest first, five to a page. With no more than five saves it is
    the game's menu as it was.
  - *Save* (the slot for a new campaign) lists the game's five, empty or not, then the slots past them that
    have saves, and one "Empty": the lowest free slot past the five. So there is always room for one more
    campaign, and its first page is the game's with a "Next Saves" row.
  The files are the game's own, numbered on: the original game only lists the first five.
  `FrontEnd::MenuSlots`, `AddSlotPageButtons`, command 0x9002.
- **New strings added to TEXT.ojd by the installer.** "Modern Options" and every other caption the engine adds
  are plain English text in the code now. Better: the install routine appends them to the end of each
  language's TEXT.ojd, so each language can have its own. To settle when it is done: the ids they get (past
  the last the game uses, so nothing of the game's moves), the engine falling back to its built-in English
  when a TEXT.ojd doesn't have them, and who supplies the other languages' wording.
- **Zoom controls.** *In (update 202)*: `+` and `-` or the mouse wheel to zoom the battle map, `R` to reset
  ("Battle zoom" above).
- **A trailer for the project.** The very last thing: once the engine is at 1:1 parity and the modern options
  are in, and everything else is done.
- **The log.** Whether WoWEngine.log should only be written when there is a crash. *Decided for now*: it stays
  on always. A log written only at the crash would hold the fault's address and nothing of what led to it,
  and the lead-up (which screen, which commands, the last battle or save) is what makes a report usable; a
  stall (the watchdog's STALL line) isn't a crash at all and would leave nothing. It costs little: a few
  kilobytes, started afresh each run. Since update 199 the run before's log is kept as
  `WoWEngine.previous.log`, so starting the game again after a crash doesn't lose it.
- **A separate UI scale for the menus** (noted at update 230). *In (update 231)*: "Menu scale" below.
  The note as it was: The HUD scale slider sizes the two maps' panels;
  the menus (and the other 640 x 480 screens) are drawn at their own size, centred in the view and never scaled
  (MODERN.md "Resolution"), so at 1920 x 1080 they are small. A second slider in Modern Options would scale them
  (say 100% to 225%, as the HUD's, or whole steps for sharp pixels), with the mouse turned into the menus' space as
  the HUD's is. To settle: whether the menus' backgrounds scale with them or stay the view size's own.
- **Enhanced assets without a restart** (noted at update 230). *In (update 231)*: "Enhanced assets" above.
  The note as it was: The box takes effect at the next start now. The
  pieces are mostly there: `Resources::SetEnhancedAssets` already empties the sprite cache (`Refresh`), so the
  next frame reads each sprite again, from `dat\extra\HD` where a file of that name is there and the game's
  otherwise (`Resources::FileFor` checks which files exist); only `main.cpp` reads the setting, once, at the
  start. Calling it when the Modern Options box changes may be all it takes; to check, the sprites something holds
  on to past a frame (the war map's and battle map's own copies, if any).

- **Skirmish** (the owner, update 284; built as seeded skirmishes on the game's own sectors in update 309,
  docs/SKIRMISH.md; the custom-map version below is still open). A multiplayer (and later single player) mode on one battle map: a "Map"
  option below Campaign in Host Game picks a custom map, and the match is that one battle, with no war map. Waits
  for custom maps to be set up, which wants a map editor (F2) and some other pieces first: a map format of its own
  (the land, the scenery, each side's starting groups and reinforcement points), how a skirmish is won, and the
  starting resources and build lists without a war map behind them.
- **Improved AI** (the owner, update 296). A Modern Gameplay option for a stronger computer player, on the war map
  and in battle, with the original's kept as the default. Waits for the computer player to be at parity first (the
  battle AI's untraced parts, TASKS.md "Battle AI"), so the improved one is measured against the real original. To
  settle: what "improved" means (better building and research choices, attacking where the player is weak, using
  reinforcements and retreats, not wasting units on hopeless battles), whether it plays by the same rules and
  information as the player (no seeing through the fog), whether it has levels, and how it's tried out (the
  engine playing itself, with the results compared).

- **Pre-made civil war starts** (the owner, update 297, after a tester's "the Loyalist Campaign was shockingly the
  SHORTEST campaign I've ever had"; they suggested the capital sectors start with a few defences built). The civil
  wars start from the layout text files (MODERN.md "The civil wars"), which place the sides' sectors and units but
  build nothing more. Better: a start save made by hand for each civil war side, with defences, buildings and
  forces placed in each capital as the original's own start saves place the computer player's, so both sides
  begin with something to break through. To settle: who makes them (an editor, F2, or the game itself with a
  tool that adds buildings, as `wowdump --addunit` adds units), and whether the layout files stay for custom
  campaigns.

- **An auto-updater** (the owner, update 300). WoWLauncher checks for a newer release when it starts (the
  project's GitHub releases), says what's new, and on the player's word downloads it and puts it in place, so a
  player stays up to date as options and fixes keep coming, without extracting zips by hand. To settle: where it
  looks (GitHub's releases API, the build for the player's system: Windows, Linux, macOS universal), checking
  what it downloads (the release's checksums, published with it), replacing the running programs (the launcher
  can't overwrite itself while running: a small helper, or the new launcher put beside and swapped at the next
  start), keeping the player's own files (WoWRevived.ini, SaveGame, Campaigns, textures and overrides: only the
  release's own files replaced, with the ini's new settings added as `wowdump --default-ini` documents them),
  the files the install step copies (TEXT.ojd, the manual, the playlist: README "Installing"), macOS's
  quarantine flag on what it downloads, and an "off" switch and a "check now" button for players who'd rather
  not. A network match already refuses players on different versions, which an updater makes rarer.

## Ideas from players

### Z-Fighter

1. **The Isle of Man (sector 5)**: let the player send construction vehicles there. Today only the Human AI ever
   gets one there; the island could be a base for Ironclads or Flying Machines. As it is it's worth nothing to
   the Martians, and only to a Human player sending Ironclads there before an attack.
2. **Building and room**:
   - an adjustable turret build limit (12 to 50);
   - more ground the AI may build on (its build places are fixed), if possible;
   - larger coastal sectors: in Southampton (sector 28) only one or a few Formidable-class Ironclads find room,
     and Warrior and Invincible-class Ironclads simply vanish;
   - some of the upgrades that were cut from the game, or new ones, or upgrades also helping turrets (Hover Bombs
     also lengthening the Projectile Launcher turret's range, say).
3. **Scenarios and difficulty**:
   - some sectors starting with turrets already built, as the enemy AI's do at a campaign's start (a central
     sector, or the one nearest London, with six Medium Gun posts: "the six guns we had seen", from the musical);
   - pods sometimes bringing Fighting Machines instead of Scout Machines, for a Hard setting (the Human campaign
     is the easier of the two);
   - on Hard, no cheats (so the player can't clear resource shortages or wipe out enemy units in an attack), and
     the enemy feeling its resource shortages too, so hit-and-run raids on its resource buildings pay off.
4. **The Martian Handling Machine repairing Martian buildings and emplacements**, as the Humans' (Modified) Mobile
   Repair Vehicles do theirs.

### Doom Slug (update 305)

1. **Custom unit formations and squad sizes.** Screenshots were posted a while back of formations and squad sizes
   changed from the game's; something of that kind in the engine, for experimenting (a sandbox element). What the
   game has to work with: a battle group's units take their places in a block (the deployment's k x k, 0x4222C0)
   and its move's formation (0x4808A0's spacing, `[Tweak]` "Route clunting width" / "spacing" on the war map);
   how many units a counter brings to a battle is each type's battle units (OBJ.ojd record 23, "x5" for a lorry).
   To settle: whether it's settings (a formation per group, the battle units per type in OBJ.ojd or an override
   file), a menu, or orders on the battle map (line, column, wedge); and what it does to the game's balance (a
   Modern Gameplay option, off by default).
2. **A creative mode menu: any unit spawned at will, on either side.** Pick a unit type and the side it fights for
   (Martian machines for the Humans and the other way round included) and put it on the battle map or in a war
   map sector. The pieces are there: `wowdump --addunit` adds units to a save, and a civil war already gives a
   faction's units to both sides. To settle: where it lives (the battle map's popup, a menu under Modern Options,
   or a key), whether it's a cheat (off in a network match, as the cheats are) or a game mode of its own (a
   "sandbox" start with no AI), and how the other side's units are drawn and voiced for the wrong side (their
   colours are by side; their speech and sounds are their own faction's files).
