# WoWEngine task list

**This list is no longer the one to work from.** `docs/PLAN.md` ("Where things stand") is, with the parity detail
in `docs/review/PARITY.md`. The list below was kept from update 136 to about 228 and its boxes stopped being ticked
when the parity review took over; it stays for its addresses and history. Update 234 went through every box
that was still open or partly done and says here where each now stands.

## Where the open boxes stand (update 234)

**Done since the box was last ticked:**

| Box | Done |
|---|---|
| Route progress (a unit on its way carries on after a load) | 137, 178 (PARITY.md Deferred, warmap 14) |
| Sector flags kept (the battle and pod flags) | read and written as fields (PLAN.md 4.4) |
| Repair (Mobile Repair Vehicles, workshops) | WARMAP.md "Repair" |
| Construction, the Build List, CommandCentreBuilt, the context buttons | 153-156, 189, 190 (PLAN.md A1, A4) |
| The popup's rows | PARITY.md (battle-ui D / warmap) |
| Tool tips: the task lines, the resource facilities' and the Resource view's | 154, 155 (PARITY.md, WARMAP.md "Counter pips and task lines") |
| Speech attached to text ids (0x414700) | in (WARMAP.md "Messages and events", BATTLEMAP.md) |
| `[Sound]` Search Libraries First, Unload Limit | looked at in 181 and left: nothing a player hears changes (PLAN.md 4.3) |
| CD player seek (transports 4 and 6) | in (`Music::Seek`); no button sends them, as in the game (FRONTEND.md) |
| Animated cursors, the wait cursor | 177, 190 (PLAN.md A3) |
| Display Settings | the resolution taken at once (191-195, PLAN.md B5) |
| Playback recordings | 183, 197 (MODERN.md "Playback recordings") |
| Debug log | WoWEngine.log, with Dave's lines (228, PLAN.md A8) |
| The units' headlights; the scenery's and bridges' object scale | in (PLAN.md 2.5) |
| `.mp4` movies | the owner, 218: they play at their own size (PLAN.md G1) |
| Release scripts tried from a clean checkout | 234 (`make_release.py --build` from a fresh clone, on Linux; README "Release") |
| Tests: unit tests for the decoders, the save, the war map's rules | 235 (`tests/`, and the GitHub workflow) |

**Still open** (PLAN.md's letters):

- (The players and their commands, A2, and the network game, A9: in, updates 279-301.)
- **Combat checked by eye** (A7): the owner's and the testers' reports.
- **Deployment's leftovers** and **the provisional renderers** (A5, A6): waiting on frames of the original.
- (Battle AI: all in, and reviewed against the listing again in update 306, BATTLEMAP.md.)
- (The route finder over updates and the tree circles' lifetime: done, PLAN 2.1 and update 244.)
- The level and war map editors (F2; the editor and save editor are in since 310, SKIRMISH.md "The editor").
  (Auto-resolving a battle: in, update 270.)
- **The two buildings the game names and never offers** (E1, E2).
- (The settings: audited in update 244, docs/review/SETTINGS.md: every one the original reads that changes play
  is read.)

---

Built from a survey of the whole game executable (0x401000-0x4A8A92) in 14 pieces; the detailed reports, with every
function, structure, message and setting, are in [`docs/survey/`](survey/) (`partNN.md`; section 6 of each lists the
tasks for that piece with the addresses needed). The aim is a 1:1 match with the original first.

Everything still to do is below, grouped into milestones in the order they depend on each other: each milestone
needs the ones before it, and within one the tasks are roughly in the order to do them. `[~]` marks a task that is
partly done (what's left is said). The part number after each task points to the survey report. What's finished is
listed at the end.

## Milestone 1: a campaign you can save, load and carry on (war map, no battles yet)

The war map runs from a save but nothing is kept: these make it a real game state.

- [x] **Saves read and written exactly** (`core/SaveFile`): the war map's chunks field by field, the rest carried
      as it was; Human.000 and Martian.000 round-trip byte for byte (`wowdump --resave`) — 01, 03, 04, 08
- [~] **WMOB object model**: the war map keeps every saved object (its record, battle map units and all) and the
      counters point at them; units added on the map (pods) get a copy of a saved unit of their type with new ids,
      the lowest free (object ids, 32768). Still to come: the objects' own fields (hit points, orders, construction
      progress) read and used, which the systems that use them (Milestone 2) will bring (0x428BB0, 0x42A190) — 04, 14
- [x] **Save the war map**: WMAP, CALN / DtTm, MPAD, routes (units on their way), the pods, owners and every object
      in its sector, in 0x41AD80's order — 03, 04, 07
- [x] **New campaign in its save slot**: the start file under the campaign's name in `SaveGame\<side>.00N`
      (0x404660), played from there — 01
- [x] **Saving and loading**: Return to Main Menu and Save & Exit save to the slot (0x80B4 → 0x4042D0); a loaded
      slot plays with "Game Loaded" (0x465) in the message list — 01, 02, 03
- [x] **War map menu**: the original's items (Resume, Return to Main Menu, Critical event options, Sound Control,
      Save & Exit), the war map paused while it's open (0x49B980, 0x41CD50) — 03, 13
- [x] **"Skip" setting**: `[Main] Skip=1` goes straight to Start New Campaign (0x402A30) — 01
- [x] **Route progress**: a unit on its way is saved with the route but sent on again from where it set out; the
      route's progress (+0x34) and the units' places along it, as the game keeps them (0x425080, 0x4257C0) — 04
      (done, checked in update 324's wave 1: WarMap.cpp puts each unit back on its route from the save; saves from before update 137 start from the beginning)
- [~] **Sector flags kept**: the battle (+0x124) and pod (+0x64) flags, which live in the sector's part of the save
      the engine carries unchanged (0x43C5E0); the economy is written — 03, 04
- [ ] **Commands one queue pass later** (0x95) where the order matters (comes with the research screen, battles and
      the debriefing it defers) — 01

## Milestone 2: the war map plays like the original

- [x] **Economy**: the five phases, one an update, all five at the start (0x41A760); supply from finished
      facilities, demand from unit upkeep, spread by the sector paths, the ratios; saved with each sector — 03, 04
- [ ] **Hourly step**: what's left of it, the work demand of an object being repaired (+0x50) in the economy — 03, 04 (update 324's wave 1: WarMap::Hourly covers routes, the AI, both sides' research, pods, repairs and production)
- [x] **View shading**: the Construction view from the economy (table 1, levels 67-77) (0x4192F0) — 03
- [x] **Resource warnings / alerts**: thresholds 0.3 / 0.8, counters 336 / 504, events 13 / 14 with their sounds
      (0x4198C0 at 0x419EFB); the event box for critical events comes with Milestone 3 — 03
- [x] **Travel as the game does it**: formation offsets, per-hour movement along segment lengths, attacks arriving
      together (0x41FCF0), the arrow trimmed behind the units, TravelInterrupted, sea waypoints (0x425080, 0x42AFE0,
      0x4373A0); still to come: several units sent as one route, the world's 0x802C when no routes are left — 03, 04
- [x] **A\* details**: the cost as its own estimate, newest-first ties, no re-sort on improvement, the neighbour
      order, the 1000 limit (0x44EE70 / 0x44EFA0 / 0x44F120); the goal's limit counts routes heading there — 08
- [x] **Sector paths cache** (WM_COMMAND 0xB7, WSectorPath 0x4A39E0) for the economy; the AI will use it too — 14
- [x] **Counter cells**: the sector grids with their spiral place kept, shrinking by "WM clunting adj" (4) from
      "WM clunting res" (36) when a sector is full with the counters sliding at 5 pixels a tick, mode 3 / mode 2
      (with its row test), re-laid out on a view change and on arrival (0x4205F0, 0x4208B0, 0x4209E0, 0x43CB60) — 03
- [~] **Counter decorations** (0x42B850): done: the class-7 counts ("%d" / "%d/%d") at the bottom right, the
      picked counter drawn on top, own unfinished buildings at 50%; with their systems: the power bar, production
      blink, idle and repair icons, old enemy intel at 50% — 04
- [x] **Mouse**: rubber-band selection (sectors 0x8010 / 0x8011), the sector selection rules, the hover route
      preview with cursor mode 2 and the click that sends (0x41D300-0x41D590, 0x43C3F0), the quick cancel, the
      right-hold "Warmap menu" with Cancel (0x41D120); the rubber band's look isn't traced — 03
- [x] **Selection**: click, Shift-click, box select, the cursors (0x42BEB0, 0x42C160, 0x43ADA0 0x20) — 04
- [~] **Right-click popup menu** widget (0x432C60): placement, sounds 0x193 / 0x196, closing, commands; to do: rows
      of several items opening out on hover, the flip at the right edge, the hot button's own look, and the
      sector's and objects' items (0x805C: Build, Resume building tasks, Cancel Move, Information) — 05
- [x] **Keyboard / time running**: Backspace, map clicks and speed 0 turning time off and stopping the clock, the
      digits turning it on, the two sides' votes (world +0x64 / +0x68, 0x8050-0x8055, 0x41A6C0, 0x41F640); the clock
      starts stopped; the command records themselves come with the players — 03
- [x] **Calendar**: flashing while one side waits (calendar +0x38, 0x4271E0), a sector with both sides in it refusing
      a speed change (0x41AEA0 → 0x43D010) — 03, 04
- [~] **Tool tips**: done: units (0x428D70) and constructions (0x42A4B0) with their levels; to do: the task lines
      (with construction), resource facilities (0x426430 / 0x426AE0), the owner position query 0x80D0 — 04, 05
- [x] **Repair** (MRV / workshops) and **construction** progress and completion, CommandCentreBuilt (0x4297C0,
      0x42A4B0) — 04
      (done, checked in update 324: RepairStep (0x4297C0), Produce, CommandCentreBuilt)
- [x] **Context buttons**: factory panel, Suspend / Resume, Retreat (0x429A70) — 04
      (done, checked in update 324: as the popup's items (BuildWindow, ToggleSuspend, Retreat))
- [x] **Intel ageing and war map fog**: the other side's objects shown only with intel, ageing every hour, 50% under
      168 h, the post-battle reveal of the sector and 1-3 neighbours by research (0x421630, 0x429B80, 0x418E17;
      the reveal waits for battles, the research count for research, the network case for the network) — 03, 04
- [x] **Research button**: its tool tip shows the current research and its time (0x45BEB0, 0x45B750); the screen
      it opens is Milestone 4
- [x] **Players**: local / AI / network player objects and the command recording `{01,01,code,04}` (0x4460A0) for
      playback and the network — 03, 07
      (done in the engine's own form, checked in update 324: game/Command.h, the computer player, net/Session and the lockstep; the original's byte format replaced on purpose (MODERN))

## Milestone 3: events, battles announced, the game won and lost

- [x] **InfoBox dialog** (0x432520): the critical-event box with its button, both sides' layouts — 05, 03
- [x] **Critical events**: the queue (0x41E5B0 / 0x41E730, command 0x8122), the tests and `[Event]` options, every
      handler (0x41E850-0x41F4B0; 7, 8 and 16 are empty in the game); events 1, 2, 4-6, 9, 10 and 15 are raised by
      construction, production and research (Milestone 4) — 03
- [x] **Battle detection** (0x41AB00): both sides in a sector → BattleInSector, UndefendedSectorLost (0x43C8D0,
      0x43A250) or PodLanded, the pending battle; sectors held by presence (0x43CA40) — 03
- [x] **Briefing**: the transition (0x41B210: sound 0x18E, the Insert CD check) and the screen (0x499930 /
      0x4999E0): VIEWING / ATTACKING / DEFENDING, the date, Forces Present, the mini battle map (`maps\hmin%02d.spr`),
      key or click → 0x98, `[Briefing] Delay` 30 → 0x71; palette group hb (0x40BE05) — 03, 13
- [~] **Auto-resolve** of a battle (a stand-in until the battle map exists): more men wins, the loser's objects go,
      the result announced (0x41AED0), the Debriefing's losses; to do: the battle report's own counters (0x421210,
      0x4212F0) once the battle map fills them — 03
- [x] **Debriefing** (0x49A7B0 / 0x49A820): VICTORY / DEFEAT / RETURNING TO WAR ROOMS, sounds 0x18F / 0x190 /
      0x18E, Forces lost and Enemy forces destroyed, `[Debriefing] Delay` 300 → 0x8017, and the way back to the war
      map (0x419AA2: sounds, music after 30 ticks, the announcement and the queued events) — 13, 03
- [x] **Viewing a sector** (0x805C "View map", 0x8133 / 0x8019 from the sector's own button in the Warmap menu,
      0x41D120 / 0x43B9F0): the Briefing's VIEWING case and the Debriefing's RETURNING TO WAR ROOMS without a
      battle — 06, 03
- [x] **End of game**: events 18 / 19, codes 0x80FA-0x80FD sent as 0x80FE (0x41AED0, 0x4212A0) — 03
- [x] **Game over flow**: the VICTORY / DEFEAT movie for the code, then the credits, then the main menu (0x402B80)
      — 01

## Milestone 4: research, production and the opponent

- [x] **Research data** (`core/Research`, docs/RESEARCH.md): the hard-coded trees (6 Human plans, 78 items and 8
      triggers; 6 Martian, 84 and 6) generated from the constructors, states, obsolescence, triggers, the 17 `[Tweak]`
      multipliers, the hourly advance and its events 4 / 5 / 6, HRSH / MRSH read and written exactly (a new tree
      matches Human.000 / Martian.000); `[Research] Open Rate` comes with the screen (0x457F20-0x45BCB0) — 08, 09
- [x] **Research screen** (`frontend/ResearchScreen`, RESEARCH.md "The screen"): the backdrop and overlays, the
      folders and pages laid out, coloured and animated as the game does them, opened by R and the Research button,
      pages turned, research chosen, the exit button, the detail panel and proposals list of both sides (0x45D3F0,
      0x45DD50, 0x45F140), the keyboard (0x45ECB0), the "Makes Available:" tool tips (0x8114), the speech's delay
      and fade (0x45E4A0) and the focused proposal's glow (0x45F3D0) — 09
- [x] **Durations text**: day / days / hr / hrs (0x41BDA0, `Research::Duration`) and the Human / Martian date
      formats (0x41B440, the Briefing) — 03
- [x] **What can be built** (`WarMap::BuildOptions`, WARMAP.md "Production"): builders, research, the command
      building rules, type 39 and byte_4BD2E0 (0x45F970, 0x442460, 0x42A410) — 09
- [x] **Build list / production** (`core/BuildList`, `warmap/Production.cpp`, WARMAP.md "Production"): each
      object's factory read from and written back into its save bytes exactly, the hourly progress with the
      resource slowdown, repeats, vehicles made, constructions started / advanced / finished (0x80AE / 0x80AD /
      0x80AC, event 15), events 1 / 2 / 9 / 10, the room check, ordering, suspend / resume, slot clicks and
      promote, the "can it be ordered" rules, route refusal 0 (0x45FC90, 0x461D60, 0x45FF00, 0x4603B0, 0x460240,
      0x462DC0); left for the battle map: placement modes, 0x80A0, 0x8131 — 09
- [x] **Build List window** (`warmap/BuildWindow.cpp`, WARMAP.md "The Build List window"): Build / Suspend /
      Resume in the popup, both panels, items, slots, repeat badges, promote, TTC, tool tips, both sides
      (0x460B00-0x462E50); to do: cursors, the promote button's exact place — 09, 03
- [x] **Unit table** (`core/ObjOjd`, docs/UNITS.md): every record the unit loader takes (0x437750), the defaults,
      the running scale, parts and emitters, hit points, vision and armour with their `[Tweak]` modifiers, and the
      per-id / per-type tables (records 6, 10-13); `wowdump --units` / `--tables` — 06
- [x] **War map AI** (`warmap/WarMapAi.cpp`, WARMAP.md "The computer player"): the 10-phase cycle every game hour,
      the 14 `[Tweak]` values and the strength weights, all ten phases (gathering, moves, the economy and
      networks, constructors, the front line and defences, invasions, factory orders), AI.ojd's build sites, its
      research choice (0x458A60), the world's hourly order (0x419E9D) and the sectors' invasion cool-downs
      (0x442890-0x444FDA, 0x440DD0-0x441420); provisional points listed there — 06, 07

## Milestone 5: the battle map

A review of every routine against the engine (update 101) gives the task list to work through next, bugs first:
docs/REVIEW.md, with the full per-range reports in docs/review/.

- [x] **Terrain**: `core/Models` takes the height scale from CLS +0x2C; `core/Landscape` keeps the heights × √2
      (docs/BATTLEMAP.md) — 10
- [~] **Landscape**: done in `core/Landscape` (0x47AF10-0x47CCF0): vertInf, heights and normals, the placement and
      passability rules, occupancy, scorch marks, point lights and headlight masks, the time of day (OBJ.ojd
      record 9, 0x40B030), the shade table level (0x40B570) and LightTheMap with its shadows; checked over the 30
      maps with `wowdump --landscape`. The LANDR digit is `Landscape::ShadeClass` (the enemy count from the battle
      before). Still to do: the rest of the bm shade group's slots in `ShadeGroups.h` (0x40C08D) and hooking it
      to the battle map screen — 01, 10
- [~] **Renderers**: WOF models (`core/WofView`: WOFLib's posing, piece order and face light exactly, the triangle
      filler provisional; `wowdump --wof`; their animation keys and the vehicles' frame advance in update 113). The terrain view is done (`core/TerrainView`: the CLS patches, the 16-bit terrain spans
      0x4579A4 / 0x45702D, the ISOLib dither 0x410F80, the per-frame vertex levels 0x49FDA0; docs/BATTLEMAP.md).
      Still to do: the blitter modes, WOFLib, RTypeISO, objects between the terrain rows (0x44F890-0x457F14,
      0x49DA50) — 08, 13
- [~] **Battle map screen**: `src/battlemap/BattleMap` opens after the Briefing with the sector's ground (OBJ.ojd
      record 8, the calendar's hour), with the game's edge scrolling (0x484DF0), scroll keys (0x485610), the battle
      map menu (0x49BD50), the popup's Return to Warmap (0x485DE0), the start view on the HQ and the minimap
      (0x4868B0: picture, dots, view rectangle, click and drag, Tab), and selecting by box and by click with the
      brackets and power bars (0x485930, 0x49C080, 0x497110), the cursor modes and cursors, Cancel and Home.
      Still to do: the group keys, the mouse's orders,
      the panel (0x484A30); fog of war is in (update 107, 0x4346C0) —
      05, 11, 13, 14
- [~] **Enter / leave a sector**: the landscape, shade tables, briefing sound and enemy count of 0x439770 are in;
      the fog (update 107), the Damage Layer (107) and 0x439ED0's cancel and fade (105) too; the zoomer, battle
      info and the battle-end dialogs aren't — 03, 06
- [~] **Deployment**: each sector object's battle units from the save, the centres (HQ, entry points from the
      sector they came from, middle), ring placement and headings, the start view (0x421FE0, 0x4222C0, 0x436050,
      0x439B7E; docs/BATTLEMAP.md); the units are drawn standing. Still to do: pods, the exact ground and object
      checks, the 0x80C3 rally — 03
- [~] **Objects**: the scenery (`dat\<sector>.nsb`: the tree circles, burnt trees, buildings) is placed and its
      IOB models drawn with the ground (RTypeISO 0x49DDA0, ISOLib 0x4113F0 / 0x457C60; docs/BATTLEMAP.md); the
      bridges are built from their joints and drawn as WOF segments (`core/Bridge`, WBridge 0x497890); the street
      lamps are drawn as sprites with their lights (0x48DD50, RTypeLight 0x4A27A0, the terrain view's 0x4A0140),
      and each object's spot (0x4896D0) is set. Still to do: the fading lights (0x48E100), other WOF models,
      child parts; the factory map, units (WPuppet), vehicles with steering (`[Vehicles]`, 23 settings), tripods,
      fliers, boats, buildings, fences, mines, pods (0x446B30, 0x48A4C0-, 0x4956D0-) — 07, 12, 13
- [~] **Vehicles driving** (`battlemap/Driving.cpp`): the move order straight to a point (0x482E60, 0x80C2), the
      stopped / arrived flags, the target behaviour and the acceleration budget, speed control, the turn limit and
      reversing, arrival and the delayed stop, Backspace's halt, the neighbours (0x492C00 on the ZMapRes bucket
      grid) with separation and velocity matching, the collision lookahead (0x492350) with avoidance and braking
      the groups' ground (0x4802E0, 0x480680: OBJ.ojd records 10 and 11) for the speed, the lookahead's ground check
      and the destination's nearest passable node (0x482B00), the route finder (0x493DF0-0x494960, the BatRoute cost
      0x499420-, the shared A* in core/AStar.h) with route following, arrival and cohesion (docs/BATTLEMAP.md
      "Driving", "Routes"), the bridges' route nodes and links with the deck height (0x4983D0, 0x494220, 0x4984E0),
      and the objects' footprints (0x48A950 -> 0x47C280), the "_ACK" flag (0x483590, a WAnimEffect), the order
      speech 0x10A / 0x10B in the group's voice and the engine sounds on the start / stop edges (0x4913B0, 0x491450).
      Still to do: the search spread over updates, footprints taken off (vt+0xE8) and node removal, broken bridges,
      crushing (the selection voice 0x109, 0x439000, is in)
- [~] **Unit groups, orders, stances, specials** (Black Dust ... Scan) and the order panel (0x480190, 0x47CCF0-;
      the 0x80A0 stagger 0x47CEE0): the popup's order items as the first selected member gives them (0x47E1E0,
      armed / moving, the special orders' types and research 0x47DA80), the stances (0x80B2) and Abandon; the digits do
      nothing in the game (packet 0x12 has no handler); Retreat (0x480EF0); the specials' modes and the special
      weapons' firing (0x4817C0, 0x496920). The members' 0x80E1-0x80E3 / 0x80F0 (0x80F8 / 0x80F9 sent round, 0x495C10) are in; 0x80F9 detects mines
      (vt+0x6C, the marker 0x359); hits tell the group (0x491020 -> 0x483880: Avoid runs, stances 1-3 retaliate).
      Tunnel and Submerge (0x498D40's class: going under and up, the marker, the hit filter) are in. Still to do:
      nothing of this item (update 150: the label is in, font 0x6F; the cursor doesn't ask vt+0x6C; the combined
      panel is PARITY's battle-ui 7)
      — 07, 10, 11
- [~] **Weapons and effects**: shots, explosions, gas, area effects; smoke and particle emitters (0x4949A0,
      0x47F050). In: health (0x47DA20), damage and death (0x48AB20, 0x80A0), WExplosion with its parts, splash
      damage and scorch (0x488180, 0x488350, 0x488200, 0x48A5A0), Abandon; the guns' fire cycle, aim and landing
      (0x494DB0, 0x494FD0, 0x4886A0, 0x488830, 0x487F50, record 12) and force fire at a point through the group's
      target (0x4826D0, 0x496200); attacking an object (packet 0x10, 0x481F70, Approach 0x496300) and looking round
      by stance (0x4967E0, 0x496570; its scale flt_59E44C is never written, so it finds nothing); the mortars and
      their shells in flight (0x4889D0, 0x488F00, 0x47F770); the flying objects' update, emitters (debris, smoke
      trails) and damage smoke (0x487890, 0x47F050, 0x48AEF0, 0x48ADD0). Turrets turning and drawn, and the guns' arcs
      (0x489B40, 0x494FD0). Still to do:
      the reinforcements arriving (Infiltrate's 0x80F4, intel for the war map, and the room checks 0x43AC40 for the
      points and Retreat, are in) — 10, 11, 12. (Reinforcement
      points and Retreat, 0x43D150 / 0x480EF0, are in.) (The battle's end, 0x43A980 / 0x43A800, with the
      losses taken back to the war map, is in.) (The scenery's damage and death, 0x489E20 / 0x48AB20 / 0x48A9A0,
      lights, 0x48DDC0 / 0x48E100, area blasts
      and the timed statuses with what they do (frozen, stance 0, turned), 0x487B50 / 0x495CB0 / 0x496100, are in.)
- [x] **Battle AI** (0x445010): the computer player's battle part (threats, own list, the planner 0x4456B0, tasks,
      objects gone) and the groups' periodic stance work (0x483B70: roaming, going home) are in; the computer's
      specials (0x482570) are in too; compared again with the listing line by line in update 306 (BATTLEMAP.md) — 07
- [x] **Battle map music**: CD tracks 4 / 5 in turn (0x4861E0, update 142) — 11
- [x] **Reported**: the power bars' colour (frame 0 at full health), the units' size (the object's scale,
      +0xA4 from record 25), the briefing sound's 120-tick fade into the battle map, the popup items' hover and click sounds (0x194 / 0x195,
      the click into the battle map), the popup held open by the right button as the game's (the old way kept as
      `[Modern] "Sticky popup menus"`) and "Save & Exit Game" over the
      war map are fixed (update 98). The units' headlights (their light parts, 334-346, and the masks they lay on
      the ground, 0x47C900 / 0x47CAB0) and the scenery's and bridges' object scale (+0xA4 from the type's +0xA8,
      0x47EE24) are in too (PLAN.md 2.5; this line was out of date until update 307). Ideas and modern options are in
      docs/MODERN.md
- [x] **Positional sound**: listener at the view centre, inner / outer rects, pan 4·dx (0x464FF0), opcode 18's cull,
      variation groups as voices (platform/Sound); to do: quiet voices let go and taken back, alternate-update volume
      and pan — 09

## Milestone 6: the rest of the original

- [x] **Cheats** (update 110; `curtains`'s flag isn't traced): youlikeit, shym, datsun, curtains, icomeback, punyhumans, atchooo (englishrose is in) and their
      flags (0x401000, 0x401320; `byte_4D1249` / `4D1261` / `4D1279`, `byte_58913C`) — 01, 03
- [x] **Speech queue** (update 111): opcode-6 sounds one at a time, no duplicates (0x4652B0) — 09
- [x] **Virtual voices** (update 111) that resume at the right place when they get a voice back (0x4654E0) — 09
- [x] **Speech attached to text ids** (0x414700) — 02
      (done, checked in update 324: Text().Extra(textId) played with its text)
- [ ] **`[Sound]` Unload Limit** (the rest of the [Sound] settings are read) — 09, 10 (update 324's wave 1: Minimum Audible Volume and Search Libraries First are read)
- [x] **CD player seek** ±5 s (transport 4 / 6) (0x4081D0, 0x412660-) — 01, 02
      (done, checked in update 324: CdPlayer's ±5 s seek; no button sends it, as in the original)
- [ ] **The busy icon while loading** (0x44E4B0) — 01, 08 (update 324's wave 1: the wait cursor animates)
- [x] **Display Settings** as the original: the resolution list (512×384 to 1280×1024, only available modes) and the
      colour depth (0x409AD0); the engine still draws at 640 × 480 — 01
      (done in the engine's form, checked in update 324: the view sizes 640 × 480 to 1920 × 1080, the colour depth behind [Modern] Original Display Settings)
- [ ] **The settings the engine ignores** (docs/review/SETTINGS.md): decide each — 14 (update 324's wave 1: 196 settings read (core/SettingsTable.h))
- [x] **Network game**: the network menus (0xA0 / 0xA4), the lockstep order packets and player command queue
      (0x438C90, 0x4460A0), "Messages Guaranteed" — 01, 06, 07
      (done in the engine's form, checked in update 324: Multiplayer.cpp, net/Session, the lockstep; not the original's 0xA0/0xA4 menus or "Messages Guaranteed")
- [x] **Playback recordings** (`playback.%d`, 0x42D290) — 04, 10
      (done, checked in update 324: core/Playback.h, --record / --playback, [Demo] Playback Files)
- [ ] **Debug log** (`[Debug] "Log Debug Output"`, 0x417C30); optional, WoWEngine.log covers it for now — 03

## Engine and tooling

- [ ] **Tests** still missing: the SMK, NV12 and OBJ.ojd record decoders, pods, shading and the menus' input (update 324: 97 tests, run in CI)
- [x] **Release scripts**: `make_release.bat` and `install-wowrevived.bat` tested from a clean checkout; the
      WoWRevived version in the default movie path taken from the folder instead of fixed at v1.1.2
      (update 324's wave 1: make_release.py runs in CI from a clean checkout; install-wowrevived.bat no longer exists and v1.1.2 is no longer fixed in the code)
- [ ] **.mp4 movies**: scale large movies in the decoder (Media Foundation's advanced video processing) if a slow
      machine can't keep up; drop the per-piece sound logging once it has been confirmed on more files
- [ ] **Docs**: keep FRONTEND.md, WARMAP.md and this list up to date with each update

## Done

- Front end: legal splash screens; fades and the 5-tick command delay; menu glow; button frames; movies (Smacker and
  WoWRevived's .mp4, with the sound on its own reader, NV12 decoding and the formats taken after the first sample);
  CD player pause / play; options sliders' formula; the text field; Shift+Tab and right-button push buttons; tool
  tips (manager, BoxedText tip, front end, war map panel and calendar); Sound Control's live preview; pause on focus
  loss and the Pause key; WoWEngine.log.
- Sound: stereo samples; the volume curve, voice limits and stealing, ducking, variations in turn; the war map's
  music and clock sounds.
- War map: map, borders, ownership, panel, calendar (month names, odometer, "Advance time"), slider; routes with the
  game's A\* rules; arrows (curve, head, styles) and arrival labels; the message list and history; the original keys
  (but Backspace); quick right-click cancel; view shading (Unit and Resource views) and pulsing battle sectors;
  Martian pods; border pixels; the Research button (placeholder screen).
- Data and platform: the game's random numbers (MSVC rand(), srand(1), the 1024-value table); sector deposits from
  OBJ.ojd.
