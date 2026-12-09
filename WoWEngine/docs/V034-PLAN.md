# v0.3.4: the plan, phase by phase (round 454)

The owner (round 454): "lets try and work through all of the ideas, try and line absolutely everything up as a
series of tasklists and phases, a task list per phase, implementing all the new ideas as we go and cleaning
everything up, refining everything etc". And (round 453): "I actually think the release was a lot more weak than it
could have been given all the new systems, so we will aim for [v0.3.4] to be much better. I need to do more testing
once all of this is ready."

This file is the order of work. TASKLIST.md keeps each item's whole history (the IDs here are its), and the
"v0.3.4: check everything over" list there is the owner's checklist of what was asked. Every phase ends with the
checks (`full.sh`: the tests, the records, the seeds, the configuration cases, the formats), screenshots in all five
languages at 640 x 480, and the docs. Everything new is an option, off by default, the original game untouched.
Ticks are kept here as each lands; a round's PATCHNOTES say what moved.

**When it's ready** (round 455, the owner): "we wont be ready for the next release until we are thinking of looking at
the far far future ideas, okay? So aim for that next and we will see what we can do". (Round 587, the owner: the order is now 7, 8, 6: clean up, then the release, then the community; "that way I can
push for a new release". So v0.3.4 is cut at Phase 8, before Phase 6. Earlier:) So v0.3.4 isn't cut when Phase 8
is reached: the phases are worked through until the far future section below is what's next, and the owner decides
then. **How it's built** (round 455, the owner: "doing as much along the same utility lines as possible, making sure
everything can always hook into and or call everything freely for the moddability"): each tool a function of its own
in the core (no screen, no SDL), a word in a text script, a command line and a test, the screen only one caller of it;
the drawing's tools are the first so made (warmap/Drawing.h, warmap/DrawScript.h, --draw-script).

## Phase 1: the editors' tools (drawing, placing, homes)

The war map drawing first, as the owner asked ("we especially need new drawing tools").

(Round 485, between 1.5 and the rest: a player's report on 0.3.3, the ini's settings written as live lines so edits
work; DECISIONS.md round 485.)

- [x] 1.1 A new sector by default: each brush stroke or fill a new sector until a colour is picked; New sector turns
  it back on (round 454)
- [x] 1.2 Add sector, the default tool (round 454, the owner: "generate a whole new sector similar size to the others
  and bounce the others around their existing volume ... like jelly, still attached, but one piece maintaining
  volume"; "try to maintain shape too ... a tool slider 0 - 1 etc or toggle"): a click drops in a sector the size of
  the others; for about a second every sector wobbles to make room, each keeping its area (its share shrunk by one
  sector's worth) and staying one piece, the land's outline untouched. Keep shape (0, 25, 50, 75, 100%) holds each
  sector to the pixels it had. One undo takes it out
- [x] 1.2b Place sector, a second tool: a click plugs a new sector in, its neighbours pushed aside into a ring, its
  outline a few smooth waves (round 454)
- [x] 1.3 Border brush: dragged from inside a sector it pulls that sector's border along, land only, its edge ragged
  (round 454; the seam brush of A8, first form)
- [x] 1.4 Homes put by hand (A7a, round 453); the drawing's New seed (round 453)
- [x] 1.5 More brushes (A8; round 455: Split, Merge, Take out, Even out, Shake, Lock and Renumber in, below 1.11; round
  456: Smooth, Roughen, Coast (the sea brush, ragged), Mirror (left onto right, Shift top onto bottom, homes mirrored)
  and Shift+click lines in; left: smooth a border, roughen it the generator's way, a line tool, a whole sector's outline
  moved, the sea brush with the same edge). Round 484: Move (More tools), a sector dragged and its whole outline moved
  onto the land there, the sectors round it filling its old place (draw::MoveSector; the script's "move S DX DY");
  with Smooth, Roughen, Coast and Shift+click lines from 456, the list is done
- [x] 1.6 The drawing's brush sizes in screen pixels as well as the earth's, and a size slider on the bar (round 456: the
  Brush slider in place of Brush - and +, Size: map / screen)
- [x] 1.7 Dragging in the editors (A11; round 479 the last of it, the war map's counters: Ctrl + the left button, the
  hologram green or red, the drop written to the save, Ctrl+Z; what's left of the battle map's is noted under 1.7g and
  1.7h): a unit or group dragged on the battle map editor; a counter dragged between
  sectors on the war map editor; the drop instant and undoable. (Round 459, the owner: "you could and should also be
  able to drag and drop any old map element around the map within reason as per the red/green viewing rules, as well as
  drag units in or out of groups easily": every element, units, buildings, scenery, pods, dragged with the round 458
  hologram, green where play would take it and red where not; a unit dragged off its group makes a group of its own,
  dropped on another joins it, any mix of types: SAVES.md "Groups up to 256")
- [x] 1.7b (Round 460) The battle map editor's drag: Ctrl + the left button on a vehicle picks it up (with the
  selection it's in, or its group), carried as the hologram (green or red), set down where the button is let go;
  Ctrl+Z puts them back (after the ground edits since, as they were made). Next: buildings, scenery and pods dragged;
  a unit dragged out of its group or onto another; the war map's counters dragged between sectors
- [x] 1.7e (Round 460, the owner: "a triangle pathing or grid arrangement of units as per how many there are in the
  group when you place them with the holographic preview") a group placed or dragged in the battle map editor stands in
  a triangle (rows of 1, 2, 3 ... up to ten), a square grid past that, spaced by the type's size; the hologram shows
  each unit where it will stand. A dragged selection already spread keeps its own arrangement
- [x] 1.7f (Round 480: Space pauses the editor's battle, orders wait and are carried out as it runs on; the records'
  stepping back goes with 1.7d) Orders in the battle map editor (round 460, the owner: "units could be ordered around in the battlemap
  editor as well, if this isnt already possible it should be, can be and sort of already is"): it is: the editor's
  battle runs, both sides are the player's (H switches), and every order works; next, the editor's pause (the battle
  held while the map is edited) with orders given while paused, and the records' replay to step them back
- [x] 1.7c Buildings placed on the war map (round 460, the owner: "as per placement rules in the battlemaps, especially
  the original ai placement rules that we used for auto placement, could be extended to make buildings placeable in
  the warmap in this way too which may need some refinement for the overall found location but we did try to tune the
  level generation to building placement already so it should just fit ... at least in the editors, draggable
  buildings from a build menu that gives all buildings, but in the warmap play menu it would require a constructor and
  would just auto find its place on the buildmap"): in the editors, every building in a menu, dragged onto a sector of
  the war map; in play, a building ordered on the war map needs a constructor there and finds its own place on the
  sector's battle map by the AI's placement rules (the ones the battle uses for auto placement). Round 481: the editors' side (B, a
  menu of all, green/red over sectors by free site); the play side was update 294's "Building from the war map"
- [x] 1.7d Undo and redo in play (round 460, the owner: "with the replay system anyone could undo build or warmap moves
  easily as well, so we can implement undo/redo there as well, during gameplay that is, provided it isnt online"): the
  records already hold every order; a single-player game steps back through them (the state rebuilt from the last save
  and the orders replayed short of the last), an option, off by default, never in a network match.
  Round 482: `[Modern] "Undo in play"`, Ctrl+Z / Ctrl+Y on the war map, the game kept before each order (the last 50)
- [x] 1.7a (Round 459) + and - on a selected counter in the war map editor: its group one unit larger or smaller, up to
  the save's 256 (SAVES.md "Groups up to 256, mixed groups, and each block's own width")
- [x] 1.7g (Round 461) Buildings, scenery and pods dragged in the battle map editor (Ctrl + the left button on the ground
  they stand on), the hologram green or red, Ctrl+Z undoing; a building's new place kept in the save (BATTLEMAP.md
  "Every element dragged"). Next: bridges and fences; scenery's shadows laid again where it's set down
- [x] 1.7h (Round 461) A vehicle dragged alone (Ctrl+Shift) out of its group into one of its own, or onto another group's
  vehicle into that group, any mix of types. Next: the new grouping carried into the save as war map objects
- [x] 1.7i (Round 461, the owner: "for the pod I mostly meant that we can find it in a menu somewhere, like the build
  menu") the pod in the battle map editor's place menu (U), first among the Martian units
- [x] 1.7k (Done in round 462: `[Editor] "Build lists in the editor"`, U's menu kept; the vehicles stand beside their
  factory, buildings placed finished. Round 469: the other side's types of the builder's kind after its own (a factory's the other side's
  factories', a builder's the other side's builders'). Round 473: the pod at the end of a Martian builder's list, landed below the builder, harmless in the editor.) The game's own build menus as the editor's place menu (round 461, the owner: "I was thinking we could
  repurpose and re-use the construction vehicle and factorys building menus rather than a new one like that, perhaps
  we can offer both as options"): in the battle map editor, the construction vehicle's and the factory's Build Lists
  (their icons, a pod's among the Martians') opening with every type of either side, a pick held as the hologram; an
  [Editor] setting choosing them or U's text menu, the text menu kept as the default
- [x] 1.7m (Round 463, the owner: "with both menus possible it will just be easy for users I think to bring up one or
  the other with the press of a key, maybe both should get their own key as well B and N maybe, then M can be reserved
  for the full screen map ... that zooms the minimap in the battlemap to a larger almost full screen view but keeps
  its scale"; "make sure that drag release has a right click potential to cancel unit placement rather than drop the
  unit or building"): B the selected builder's Build List, N U's place menu, M the minimap large with its shape kept;
  the right button cancels a drag or a U hologram. (A large war map minimap: not wanted, the owner, round 469: "we
  only needed that on the battle map".)
- [x] 1.7o (Round 466, the owner: "set limits to menu lengths as well, such that we dont run over the backdrop lamp for
  example, that way it can flow freely for all systems, menus, mods and more, plus have a limit per page or cap set if
  required, for per page"; "the cap should also be constrained by resolution, so that if the cap doesnt fit the
  resolution, it gets ignored"): [Menu pages] Room, Rows and each list's own; a cap only shortens. Round 467: a mod's own
  in its mod.txt (`menu room`, `menu rows`, `<list> rows`, the player's [Menu pages] first): a mod with its own
  backdrop gives that backdrop's clear band as its `menu room`. Round 468: a room per list
  (`[Menu pages]` "Keys room" and the rest, a mod's "keys room"), done by the list's name rather than a screen id, as
  the lists are what the pages are of and their names are already the caps'. Next (noted): the room read from the
  backdrop picture itself (its clear band found from a PNG's transparency or a marker colour)
- [x] 1.7l (Done in round 465: `[Modern] "Longer menu pages"`, FrontEnd::PageRows and MenuRoom. Menu scale counted; HUD scale
  is the panels'. Next: the options pages in more columns where there's width; "Menu scale" below 100 (smaller menus,
  more rows still) where the lettering stays readable.) Longer pages where the screen has room (round 463, the owner: "where resolution allows, we could also scale
  all the various menus to allow for larger lists instead of pages, such as the saves or campaign menus, but they could
  still have pages, just more on screen per page ... even some settings pages have multiple pages but could show more
  on larger resolutions"): each list's rows a page (SaveSlot::PerPage 5, Mods 6, Editor 5 and 8, Keys 9, EarthEditor
  4) worked out from the room the menu has instead of fixed. The menus are laid out in the original's 640 x 480 space
  and scaled up ([Modern] "Menu scale"), so first that space grows taller with the picture (the frame's middle
  stretched, as DrawSpriteTaller does for panels), then the counts follow it; at 640 x 480 every page stays as now.
  (The owner, round 463: "it organises lists into pages as per the current resolution, so that in some cases for larger
  resolutions you would get less pages to sift through ... all the original resolutions would remain supported";
  "it is half built already with resolution scaling menu scaling hud scaling ui scaling and the general sizing of the
  menus, we just need to push the page system into a menu system that can scale with all of that": one page system in
  the Menu class, rows a page from the menu's room under every scaling, used by every list in place of its constant)
- [x] 1.7n (Done in round 464: WarMap::EditorTravel and EditorWheel.) Units between sectors in the editors (round 463, the owner: "a double click or right click and speed up or
  cancel to the unit transfers between sectors to the various editing modes, so that if you move units between sectors
  you can speed it up to instant, or scroll across the route incase you want to leave some units mid transition in a
  save state for a campaign or something"): on a travelling counter in the war map and save editors, a double click
  makes it arrive at once, the right button calls it back (cancelled), and the wheel moves it along its route, so a
  save can hold units part way between sectors, as the save's own travel fields already allow
- [x] 1.7j Every editor and tool reachable from everywhere (round 461, the owner: "make sure it all flows evenly and
  freely between the tools and editors, for example the AI editor could be accessible while in the battlemap editor, it
  could in theory handle other things too like text editor etc, they could all be launchable from anywhere in the
  warmap or battlemap in their own way"): done, Ctrl+F1-F8 from the battle map editor (it's left as Return to Warmap
  leaves it, then the editor opens); next, editors over the battle without leaving it (the AI's tables, the game's
  text, the .ojd's records), the AI and OJD editors brought into the engine from WoW Viewer. Round 486: the .ojd's
  unit records (E, Unit records, docs/MODERN.md); round 488: the AI's tables (A, AI tables: the war map AI's tweaks,
  a type's strength); round 489: the game's texts (T, Texts); round 490: the AI editor (Ctrl+F7, AI.ojd explained and edited, kept to
  the original by default); round 491: the TEXT, OBJ and SFX editors (Ctrl+F8-F10, one shared .ojd core; replays keep
  their data and save nothing while playing). 1.7j done
- [x] 1.8 A home moved in a running game (A7b; round 456 looked: a game's homes come from its earth (the end of the game,
  the AI's target and the London and Grampian battle maps follow them), so moving one is the line's homes= changed, the
  earth made again under a running game, and the HQ buildings moved; next after Phase 2's flow): Edit sector moving a side's HQ, undone, recorded as replays record moves.
  (Round 482, the owner: "it would less be while it was running and more during the editor phases of the map, just to
  make sure that is understood"): a home moved in the editors (the earth editor, the war map editor, the save
  editor's game), not in the middle of play. Round 483: a Multiverse game opened in the editor, Edit sector, "Make it
  the Humans' / Martians' home": the line's homes= written beside the save, the side's base moved with it, the earth
  made again on the reload, Ctrl+Z (the editor's Undo) putting both back. The original earth's homes are 2.17's
- [x] 1.10 More than 30 sectors (round 454, the owner: "if you try to draw twice at 30 sectors it can warn and then
  make a larger map than the original could handle"): the warning is in (all 30 drawn says so); past 30 needs the
  war map's sector tables, the saves (the original's form holds 30) and the counters widened, a save form of the
  engine's own for such earths, the original's left alone. (Round 457, the owner: "the 30 sector saves in theory can
  translate between any map arrangement within the confines or the original games transform, so what we can plug in
  to it at most, that is our goal, from there everything else is our engine and beyond": first, every earth of 30 or
  fewer sectors written in the original's own save form, whatever its shape, so the original game could load it as far
  as its transform allows; past that, the engine's own form)
  (Done in round 492: up to 50 sectors, warned once at 30 then drawn past it (the drawing and Add); the war map's
  tables hold 50, the sector map's borders numbered after the sectors past 30; the save's sectors 31 on in the
  engine's versioned SCTN block after the original's 30; DECISIONS.md round 492. Past 50: the sector map's values
  two bytes.)
- [x] 1.11 Tools from toggles (round 454, the owner: "cycle mouse wheel to add new sectors and it could have another
  toggle to randomly add them or add them all from a point, either selected or hovered, another toggle, all these
  binary toggles add up to simple tool combinations for the warmap painting"): the wheel adds (and takes out) sectors
  one at a time with the jelly; toggles for where (random places / one point), which point (the selected sector /
  the one under the mouse); each toggle a button on the bar, the tool what they add up to. Ideas to go with them
  (Claude's, for the owner to pick from): Split (a line across a sector cuts it in two, the halves jellied to equal
  sizes), Merge (a sector dragged onto a neighbour), Grow / shrink (the wheel over a sector, the others jellying
  round it), Even out (every sector jellied to the same area), Lock (a sector the jelly leaves alone), Mirror (a
  symmetry toggle for fair skirmish earths), Shake (the borders roughened afresh, areas kept), Renumber (numbers by
  position, top left first), and the land's own jelly (land added or cut at the coast, the sectors keeping shares).
  Round 455: a second page of the bar (More tools, or Tab): Split, Merge (drag one onto another), Take out (the jelly
  filling its place), Even out, Shake, Lock (a yellow frame; the jelly and the sector tools leave it alone), Renumber;
  Wheel: zoom / add (up adds, down takes out) / grow (up grows, down shrinks); Random on/off; At: mouse / selected;
  what's wheeled during the jelly queued (up to 12, each at half the frames). Left of the list: Mirror, the land's
  own jelly, a line split
- [x] 1.12 The drawing's tools callable from anything (round 455): warmap/Drawing.h (every tool a function on a picture,
  its change an undoable stroke), warmap/DrawScript.h (a text script, a tool a line: add, remove, grow, even, shake,
  keep, split, merge, renumber, lock, brush, sea, line, border, fill, place, home, seed, repeat), the drawing's
  Scripts button (Multiverse\Scripts, the game's and each mod's; four examples shipped), `--draw-script` on the
  command line, and five tests
- [x] 1.9 Placing anything on the battle map, finished (A3): the extra menu for every other unit, building and
  custom thing; the AI's path nodes (O1). Round 487: U's Everything else (scenery, kept as `<save>.sceneryNN`),
  resource buildings on U, O showing the path nodes; custom things wait on Phase 4's custom units

- Round 493, the owner: "the original game export should always notify users if it will mak automatic changes to their files on export, but should be self explanitory with a simple warning". Every export for the original that changes something by itself says what, in
  one plain line, and goes ahead only when it's chosen again: the save editor's *Save a copy for the original* (sectors
  past 30 left out, a made earth played on the British Isles, groups past five split, the pods still to come), the
  earth editor's *Pack for the original game* (the war map stays the original's, scenery in the new water taken out,
  written to a folder of its own) and the AI and OJD editors' putting a file in the game's folder (the file it
  replaces, and where the first is kept).

## Phase 2: the editors together and in the game's own look

(Round 493, the owner: "now I believe all of phase 1 is done correct? so lay out what is to be done for Phase 2".)
Phase 1 is done (every item ticked, 1.10 last in round 492). What's left of Phase 2, in the order suggested for it:

1. 2.7 the editors' hand checks in TESTING.md, so Phase 1's work is held down before more is built on it
2. 2.8 one full-screen flow (the war map's own look as a third view, an editor-mode key, back from the battle map
   editor to the drawing in one step), with 2.3's render style button, the same view key in every editor
3. 2.4 the editors themed, then 2.9's rest (the other editors, the menus and the HUDs mirrored, flipped and scaled)
4. 2.10 play's own hologram (an option; the outline stays the original's)
5. 2.6 seeds everywhere (any saved seed in every seed box, Ctrl+C / Ctrl+V, chains)
6. 2.13 neutral sectors in the generator, then 2.12 the war map previews on the skirmish menus (both need the
   start's owners known before the game is made)
7. 2.17 the original earth itself with its homes moved
8. the icons, one building on the next, done carefully and in this order (round 497, the owner: "just make sure its
   very carefully done and ordered for the icon passes"): 2.20 icons made for the empty slots, 2.25 both sides in
   every Build List (each type's own side's frame), 2.21 everything with an icon and placeable; 2.18 last, and only as
   the far-future tidy of unused frames (below)
9. 2.19 the original's limits measured (the editors' baseline level comes from them)
10. 2.16 each save block its own version and width, then 2.15 every save fixed, updated and sorted
11. 2.11 every value of a game's state viewable and editable, last, as it gathers all of the above

- [x] 2.1 Ctrl+F1-F8 between the editors and their list (A4, round 453)
- [x] 2.2 The keys from inside a battle map too (it leaves by its own way first, then goes on) (found done in round
  493: the battle map editor takes Ctrl+F1-F10, rounds 461, 490 and 491: left as Return to Warmap leaves it, or the AI
  and OJD editors over it; a battle in play doesn't take them, since leaving it would settle the battle)
- [x] 2.3 A render style button in every editor (A10): plain shapes and colours (default), the war map's real colours,
  shaded relief once Phase 3 makes it (round 495: the drawing's View and the earth editor's V go flat, relief, war map,
  [Editor] "Earth view" / "Preview view" 0-2; the war map, battle map and Reshape by points editors are the game's own
  look already; Phase 3's relief joins the same cycle)
- [x] 2.4 The editors themed (A9): each side's look, the main menu's backdrop behind them, right-click tool menus
  with the game's own right-click icons, the loose logos and pictures (F10, J1's unused menus and editor boxes).
  Round 496: the drawing's [Editor] "Theme" 1 (T switches it): the menus' backdrop of the side behind it, its panels
  darkened over it, the buttons in the side's colours (brass and wood for the Humans, red and green for the Martians),
  the side's own font. Round 498: Reshape by points (T there too) and the earth editor's preview the same, one
  setting for all three (the backdrop darkened behind the earth, framed in the side's brass or red). Round 499: the
  drawing's right-click tool menu, the battle map's own popup plates (Shift + a right click, or the Menu key). Round
  500: the same menu in Reshape by points (one shared piece, PlateMenu); the battle map editor's right click is already
  the game's own popup (its orders and the editor's items), so the tool menus are done. Round 501: the loose pictures, the themed Editors list on the game's sepia title
  picture (SEPIATIT) with the Rage logo in its corner (gtlogo is a whole-screen splash, kept for later); 2.4 done
- [x] 2.5 The AI editor and the OJD editor in the engine (F2, F1; WoW Viewer's now), a TEXT.ojd editor that adds
  strings (FORMATS.md gap 1) (done with 1.7j: the AI editor round 490, Ctrl+F7; the TEXT, OBJ and SFX editors round
  491, Ctrl+F8-F10, the TEXT editor's *Add a record* adding strings within the original's ids 0-1332)
- [x] 2.6 Seeds everywhere finished (A5): every seed box loads any saved seed, Ctrl+C / Ctrl+V, chains (round 507:
  every kept seed in one list, core/SeedBook.h, Ctrl+L or a Saved seeds row in every seed box; Ctrl+C / Ctrl+V since
  round 373. Round 508: seed chains, SaveGame\Chains and Multiverse\Chains, Next in the chain on each result, Add to my
  chain; 2.6 done)
- [x] 2.8 One full-screen flow through everything (round 455, the owner: "for the editor flow I meant for essentially
  the thing to be full screen and for you to be able to cycle through all view modes and all editor modes would flow
  such that you could generate, click a sector, go into battle map, go into battlemap editor etc"): the drawing and
  the editors full screen at any window size; one key cycling the view modes (the drawing's flat colours, the war
  map's own look, relief once 3.1 is in) and one the editor modes; from a made earth straight to a sector's battle
  map and its editor and back, never through the main menu. What's in: Ctrl+F1-F8 (2.1), the drawing filling the
  window. Round 456: Ctrl+F4 from the drawing starts the earth for the editor and opens the selected (or hovered)
  sector's battle map in its editor; the drawing's View (V): flat or shaded by the earth's relief. Left: the war map's
  own look as a third view, an editor-mode key, and back from the battle map editor to the drawing in one step.
  Round 495: the war map's own look is the third view (2.3); Ctrl+Tab and Ctrl+Shift+Tab cycle the ten editors; back
  from the battle map editor to the drawing is Ctrl+F2 (one press, since round 461). Left: the menu-built editors (the
  earth editor, the save editor, the AI and OJD editors) drawn at the window's size rather than the 640 x 480 scaled
  (round 506: [Editor] "Full window", the menu-built editors laid on the whole window, the earth editor's earth in the
  room beside its menu and the lists longer; 2.8 done)
- [x] 2.9 Every interface scalable, customisable, mirrored and flipped (round 456, the owner: "the ui and hud should all
  be scaleable and customisable as well, perhaps a simple mirror and flip option to the x and y of the painting ui and
  even all other uis at least for the vertical flip on game ones ... It would flip the layout and or arrangement of
  buttons, not the render / text but where everything is on the screen"): options, off by default. In (round 456): the
  war map drawing's [Editor] "Mirror layout" and "Flip layout". Round 502: [Modern] "HUD layout" (0-3), the war map's and
  the battle map's panels mirrored and / or flipped (the HUD scale and the Menu scale were already in). Round 503: the
  drawing's Mirror / Flip layout in the earth editor and Reshape by points (the map editors follow the HUD layout). Round
  504: [Modern] "Menu layout" (0-3), every menu's rows mirrored and / or flipped (the menu-built editors with them). Mirror, flip
  and scale done everywhere (the scales: HUD scale, update 205; Menu scale, update 231). Round 505: each piece movable,
  a mod's layout.txt and [Layout] (core/HudPieces.h); 2.9 done
- [x] 2.10 (round 458: the editor's, [Editor] "Place by hologram"; round 497: play's own, [Modern] "Placement hologram", off by default) A light green hologram of what's being placed (round 456, the owner: "we can and or should if we dont
  already use a holographic light green theoretical model of units and buildings when we drag them off the build menu in
  the build map editing mode for unit placement"): we don't yet. The battle map editor places at the point U was pressed
  (the war map's add menu, round 395), and play's placement draws the original's green or red footprint outline
  (battlemap/Building.cpp). Next: in the editor, the chosen unit's or building's own sprite drawn see-through and tinted
  light green under the mouse, following it until a click sets it down (red-tinted where play wouldn't take it); the
  same hologram an option for play's placement, off by default (the outline as the original's). Round 497: done; the
  building's own model drawn see-through, green or red as the outline is, inside the original's outline, which stays
  drawn over it. No model where none of its kind stands on the map (the cut-out needs one), nor for the lines of posts
  (fences, walls, the military bridge): the outline alone there, as the original's.
- [x] 2.11 (done round 522. Round 520: the save's values, core/StateBrowser, --state [--set ... --out]; round 521
  the research; round 522 the screen in the game, [Editor] "State browser": the war map editor's sector menu's Game
  state, by section, with the sector's live economy and each settable value stepped through the save editor) Every value of a game's state viewable, kept and editable (round 456, the owner: "the economy arrangements
  factor in to the games potential states as well as research, unit position, building arrangement and health, all
  things, so it is almost incalculable, but these algorithms and values should all be viewable and stored or editable
  somehow or somewhere always"): the save editor, Edit the game (date, research) and the editors cover part; next a
  state browser listing every value (each side's economy, research, every unit's place and health, every building's
  arrangement) with where it's kept, each editable, and the rules that move them (HOOKS.md) shown beside them
- [x] 2.12 A war map preview on the skirmish menus and others (round 457, the owner: "we can give warmap previews on the
  skirmishes and things like that, but with a red/green combo for the colours instead so that it shows the strength or
  whatever else if there is only 2 players or 2 factions, but this might or I think would only work on larger
  resolutions so that has to be accounted for, this way most menus other than the main campaign menu which doesnt need
  it, offer a preview of the map you are playing in some form ... the classic red/green as that is the way the colours
  are for martian/human, plus all things can, are and should be customisable, I always viewed the map as a sort of
  health bar between 2 players with potential neutral sectors too"): the earth editor's preview code (EarthMenu) made
  a piece any menu can hold; a Sides view (each sector green for the Humans, red for the Martians, grey for no one,
  the colours in [Colours]); shown only where the window is past 640 x 480 or the menu has room; a bar of the two
  sides' shares under it. Needs the start's owners known before the game is made (the generator's homes and the
  start file's owners). Done in round 510: [Modern] "Map preview" (off by default) on the Skirmish menu and its More
  choices, the start from warmap::SkirmishOwners (the same the game makes it from), [Colours] "Map Humans", "Map
  Martians", "Map no one"; a battle shows its sector and where the attack comes from (SKIRMISH.md "Map preview").
  Still to come: the campaign maker's and the Load menu's (a save's owners as they are).
- [x] 2.13 Neutral sectors as a factor for generating earths and sectors (round 457, the owner: "neutral can be a factor
  for map and sector generation too by the way if it isnt already"): it isn't yet. A seed line word for how many start
  held by no one (owner 2), where (between the homes, the edges, islands), and their battle maps' look. (Round 507, the
  owner: "I believe the original game has some sectors start neutral so technically the option exists, it just isn't a
  part of the generation or seed system and should be, allowing for full neutral sectors vs minimum players etc": the
  seed line's word ranges from no neutral sectors to all of them but the players' least.) Done in round 509:
  `neutral=` 0-100, the share of the sectors that aren't a home left to no one, the front first; More choices'
  *Neutral sectors* row (SKIRMISH.md "Neutral sectors"). Where else (the edges, islands) and the battle maps' look
  stay for later.
- [x] 2.14 The preview's view kept and shared (round 457, the owner: "your general setting for the preview type stays
  recorded, so that if you set it to preview with the terrain rather than as just colours, it does in the menu preview
  as well"): [Editor] "Earth view", "Preview view", V on the earth editor; a double click on the preview opens the
  drawing (since round 380/451), growing out of it with [Editor] "Zoom into the drawing"
- [x] 2.17 The original earth as it is with its homes moved (round 461, the owner: "generate the original maps in
  different ways such as the human main base being the grampian mountains, but not altering the general topology or
  artwork, such that the original is always acting like a lens on all implementations and generations between all
  scales and faction combinations"): already, shape=original with homes=3:30 puts the Humans at the Grampians on the
  made copy of the original's shape (its borders made); next, the original's own map, borders and pictures untouched,
  with the homes (and the start's HQs, pods and garrisons) put by the line, every faction pairing
  (Round 510, the owner: "the homes moved thing is also the ability to move the home base in general dont forget unless picking the home hq in generated maps is already a thing, but for the original maps I dont know exactly how it would work or look but see what you can do to convert each map and make the pieces used fit the terrain". So 2.17 is also moving a home base in general. Picking the homes on a made earth
  is already a thing (homes=H:M, round 453, placeable per sector in the earth editor); for the original's own maps
  each home's battle map has to be converted: the HQ and its base pieces laid to fit the new sector's terrain.)
  Done round 511: More choices' Humans' home / Martians' home rows (homes=H:M on the original's earth), the capital's
  HQ and the home's pieces fitted to the new ground (a loose second search for the Martians' 830), the old home a
  command post, pods nearest the Martians' home, kept with the save (.homes); DECISIONS.md round 511.
- [x] 2.18 One icon a unit, recoloured for each side (done round 515 as settled: wowdump --icon-frames, each frame's use
  from icons::FrameUses; the 65 leftovers a pack can drop; 41 empty frames a file; DECISIONS.md round 515) (round 461, the owner: "there are duplicate icons per both factions
  ... icons could be given recolours in the long run, they are just renders mostly"): the sprite files hold each icon
  twice, a copy per faction in its colours; one render, recoloured by the side's colours as the models are
  Round 497, the owner, on what the duplicates are: "there are icons for each unit and each colour ... the build icons
  for human units have a grey background, the martian ones a green background, not a problem until the fact that both
  icon packs have both factions units, but with a slightly different recolour to the units which isnt seen in game ...
  so my thinking was to put that as a far future thing for removing unused files"; then "I think it is all okay, just
  make sure its very carefully done and ordered for the icon passes". So 2.18 is **not** a recolouring system needed
  now: every unit already has its icon in each side's colours (ARTWORK.md "The Build List's icon sets"). The only
  extra is the leftover frames (each pack's other-side units in a slightly different render, never seen in the game),
  already kept out of the pickers by 2.22's filter. 2.18 stays as the last icon step, a far-future tidy: those unused
  frames listed and, for a mod or pack that wants it, left out, nothing in the original's files removed.
- [x] 2.19 (Done round 516: ENGINE_LIMITS.md's full table, core/OriginalLimits.h read by the editors' baseline,
  wowdump --limits; DECISIONS.md round 516) The original's limits measured (round 461, the owner: "learning the limits of the original ojd format and
  executable, such as in how many units and types and ai things it can handle"): begun in ENGINE_LIMITS.md "The .ojd
  files and the executable's counts" (538 unit records up to 1008, 130 AI entries); next, the executable's own bounds
- [x] 2.25 (Done round 513: [Modern] "Both sides' Build Lists", 1 seen, 2 ordered, each type in its own side's
  picture by round 472's filter; the player's builders only, not in a match; DECISIONS.md round 513. Noted round 473, the owner: "my thinking is eventually the human and martian build lists can show both
  factions, but only when we have made it so that it shows the grey ones for the human units and the green ones for
  the martian units, this should be easy to figure out as it will be one half of them as per the ones used or not used
  in the build list for each faction currently") Both factions in every Build List, in play as well as the editor (an
  option): each type's picture from the half of the sprite its own side uses, the Human types' grey frames and the
  Martian types' green ones, so neither side's list shows the leftovers. Built on round 469's other-side lists and
  round 472's filter (2.22): what's left is the choice of frame by the type's side rather than the list's, and the
  rules for building the other side's types outside the editor.
- [x] 2.26 (Round 478: builders= (the menu's 10%), attackunits= / defendunits=, each type a tick and a number on More choices' Attacking units and Defending units pages, SKIRMISH.md. Noted round 477, the owner: "we should adjust the skirmish defaults and randoms so that they try to avoid
  builder units in the invading forces, they can still spawn if pushed that way but should be very uncommon as they
  arent much use or any use in battle for the human units"; "types of units to spawn etc could be a customisable list
  so you can only spawn one type of unit or another type of unit, it can re-use the menu list you made for the
  buildmap editor units before it got the proper build menus") Skirmish forces: builders rare by default (a setting
  showing how rare), and a list of the unit types a skirmish may send, chosen from the battle map editor's U list.
- [x] 2.24 (Done round 474: [Modern] "Build List tips" 0 name, 1 both (the default, the owner's choice), 2 description; noted round 473, the owner: "we can also add a hover over tooltip to the build list items throughout the
  game that describes or states what it is you are hovering over by name or description or both, most or all
  buildings and units already have a name and description for example to pull from") A tooltip on each Build List item,
  war map and battle map, its type's name (the unit table's nameText, record 21), its description, or both (an
  option choosing which), in the tooltip style the battle map's right-click menu has (round 238).
- [x] 2.23 (Round 477: the research way in, [Modern] "Pod requests" 2, "Pods from Mars" on its own page "Landing Pods" at the end of General Enhancements (the "IMAGE NOT FOUND" picture until one is made), [Tweak] "Pod research hours". Round 476: the request from a Martian tripod factory's Build List, [Modern] "Pod requests", the sector clicked on the war map, [Tweak] "Pod request hours"; next the research panel's way in. Round 475, the first half: every pod's sector and load chosen or drawn, [Tweak] "Pod sector", "Pod load", "Pod units", a mod's "pod sector", "pod load", "pod units", two Modern Gameplay rows; a custom campaign's own "pod sector", "pod load", "pod units" over them; still to do (the owner's design, round 475: "the setting should be something you can set in the research panel or if it is a build option rather than a research option as it could work as either and this could be a toggle, then you might pick a sector on the warmap"): the request in play, from the research panel or a Build List (an option which), then its sector picked on the war map, its own choices kept in the save. Noted round 473, the owner: "for the custom pod research option there is a way to request or specificy
  when you start researching one or building one, where it will land and what units it will contain or if it gets a
  random assortment like the original"; "I believe we implemented that somewhere along the lines already but access to
  those options for it would be good") Not built yet: today DropPod always draws the sector (podSectors[rand() & 7])
  and the load (one of the original's four) at random; the count and interval are the only rules (pod count, pod
  hours). To build: a requested pod (the "Request a pod from Mars" research item, TASKLIST's notes of rounds 424 and
  438, and the editor's Build List pod) carrying its own landing sector (chosen, or random among the pod sectors as the
  original) and its own load (chosen types and counts, or one of the original's four at random), kept in the save,
  shown when it's asked for; the same keys for a campaign or mod's own pods (pod sectors, pod loads).
- [x] 2.22 (Done round 472 for the editor's Build Lists: "Other side's icons"=1 filters, 2 doesn't; the Human file
  dumped, its Martian pictures proper renders. Next: the same filter in any later icon picker.) (Noted round 471, the owner: "the grey ones I belive are the human side ones which is worth noting as the
  martian green ones have human units on some of them with slightly different colour renders, as mentioned they look
  to be development left overs ... make note of that somewhere so we can eventually filter them out") The leftover
  icons filtered out: the Human types' frames in the Martian Build List sprite's coloured set (ARTWORK.md "The Build
  List's icon sets"), listed from the unit table and skipped wherever icons are offered, the grey frame in their place;
  the Human file dumped to check for the same the other way round
- [x] 2.20 (Round 470: the Build List sprite mapped, ARTWORK.md "The Build List's icon sets": frames 300 on are the
  empty placeholders to fill; the coloured and grey sets each kept for a use.) Icons made where the files have none (round 462, the owner: "there are luckily some empty icons throughout
  the games files that have no unit or building on them, so we could render or construct any of them possible through
  an automated layer or system"; "for units that dont exist or have a proper icon which even the matter transfer
  station or cut unit does, say for example a street lamp, could just render as icon + the street lamp ... I think the
  martian pod already has one of those icons for the build menu for some reason, so that will also be worth looking at
  in the hd, non hd and general icon packs"): an automated pass that renders a type's model into an empty icon slot,
  or lays its render over a stock icon frame; the pod's existing build-menu icon found in each pack and used
  Done round 512: --make-icons draws every type without a picture (349 a side) from its model on the side's empty
  frame (134) into Icons/Made; [Modern] "Made icons" draws them; the pod has no icon of its own in the English files,
  so it has a made one (DECISIONS.md round 512).
- [x] 2.21 Everything with an icon and placeable (done round 514: [Editor] "Scenery in the Build Lists", the editor's
  constructors' lists and U both from WarMap::SceneryTypes, by category and number, the placement tool with the type's
  own hologram; DECISIONS.md round 514) (round 463, the owner: "make sure icons and building placement and all
  things flow naturally, such so that even units or building or natural world elements have icons and can be placed,
  because why not, it can also in the long run hook up and flow through the ojd systems constraints in a way that just
  help organise everything"): every OBJ.ojd record, scenery and trees included, given an icon (2.20) and offered by the
  Build Lists and U alike, sorted and limited by the records' own fields (category, faction, builders, max per
  sector), so the menus are the .ojd's organisation rather than lists kept by hand
- [x] 2.16 (Done round 517: core/SaveBlocks, each block's version from its largest count, --check-save; DECISIONS.md
  round 517) Each block of a save with its own version and width (round 459, the owner: SAVES.md "Each block's own
  width"): the extended form a block at a time, v1 the original's widths, v2 two bytes, only where needed
- [x] 2.15 (Done round 519: round 518's scan and fix, core/SaveSort, --scan-saves [--fix]; round 519 the Load
  lists, [Modern] "Sort saves"; DECISIONS.md rounds 518-519) Saves always fixed, updated and sorted (round 457, the owner: "with all the save fixing stuff and save scaling
  stuff for the launcher, it should always work and be able to fix or update saves, even old game ones etc ... plus the
  detection system can try to make sure it always knows what game or campaign it is for and keep things organised"):
  every save, the original game's and every engine version's, read, repaired where it can be and brought up to the
  current form (the old kept beside it); each save's game, campaign, mod and earth detected from what's in it and its
  name, and the Load lists and the launcher sorting them by those
- [x] 2.7 The editors' hand checks (Phase 1 item 1 of TASKLIST): every key of every editor in TESTING.md (round 494:
  TESTING.md "The editors' hand checks", a tick-box a key or row for all ten editors; two finds fixed on the way: E opens
  the selected sector's Edit sector, and walk-about's keys no longer edit the battle map's ground)

## Phase 3: how the war map looks

**Phase 3 done (round 543)**: every item ticked (3.1a-3.5); the checks (`full.sh`), the war maps in all five
languages at 640 x 480 (a made earth painted from its relief beside the borrowed map, each side; the Earth editor),
and the docs. Next: Phase 4.

(Round 523, the owner: "line up the phase 3 items next"; round 524, the owner, on 3.2a: "Remind me the justification
of 3.2a? The colour ramping is applied afterwards to sectors, no? ... I just want to make sure that it is right", then
"make a start on everything you can through phase 3 next then, I believe the overall goal is to make map drawing more
realistic looking, functional and lead to a real world map level being made to the same scale as the original games
warmap".)

**The goal**: a made earth's war map drawn realistically (its own hills, coasts and seas, no seams), working in play
as the original's does (every tint, highlight and frontier), and leading to the real world as an earth (O6) at the
original war map's own scale, the British Isles' size per pixel. Every step an option, off by default: the original's
earth keeps HWM / MWM untouched.

**How the colours work** (round 524, checked in the code): the war map's picture is palette indices; the game lights
each sector afterwards through the map's 89-level table (WARMAP.md "Pictures and colours"). So a made picture keeps to
the indices the side's own map uses for its land and sea, and the tints follow by themselves. Those indices were
already measured from HWM / MWM every time a made earth is painted (Earth.cpp's Ramp), so the old 3.2a ("measure the
original's colours") was dropped; the original's pictures have no heights, so no height-to-colour rule can be measured
from them either. The Human map's angle and folds go with 3.2b; the colours as data with 3.3a.

The order (round 524):

- [x] 3.1a **A made earth's picture from its own relief** (O3; done round 524): warmap/EarthPaint (core, no SDL):
  MeasureColours (the side's land and sea indices from its map over its sector map, outliers left out: Ireland's
  orange, which the Martian sector map calls sea) and PaintRelief (each pixel worked out as a colour, the land by its
  height from the plains' commonest colour to the hills' darker ones and lit from the north west by the slope of the
  broad relief with a little of its grain, the sea from the shallows to the deeps, then the nearest of the side's
  indices with an ordered dither). `[Modern] "Layered war map, Humans" / "... Martians"` = 2;
  `wowdump --earth-picture <Dat.wow> <line> <H|M> <out.bmp>`; a test
- [x] 3.1b **Everything made from that picture, and the editors' views** (done round 525): the mini-map comes from
  it; the drawing's war map view and the earth editor's preview show it (both paint through PaintedEarth, which
  follows Layered war map); the coastlines are the sector map's own (tinted as the original's); rivers from the
  relief: `warmap::Drainage` (a priority flood from the coast fills the hollows, a little of each pixel's own hash on
  their floors so a river wanders across, then every pixel's count of the land draining through it), a river where
  more than `[Modern] "Rivers on made earths"` pixels drain (0 none, 3000 a good start), wider downstream; a test.
  Lakes (a hollow kept as water rather than filled) are left for 3.3b's painting
- [x] 3.3a **Each side's colours a setting** (done round 526): `[Modern] "Relief light"`, `"Relief height colours"`,
  `"Relief dither"` (hundredths, 100 as made) and `"Relief shallows"` (90); the side's colours as a text file, a
  player's or a mod's, `Multiverse\Colours\Humans.txt` / `Martians.txt` (land / sea indices, plains / hills /
  shallow / deep key colours; warmap::ApplyColoursText / ColoursText, `WOWENGINE_COLOURS_OUT` writes the measured to
  start from); a test. The Colours page's row for them goes with 3.3c's UI colours
- [x] 3.3b **Painting the land's and water's colours** (O8b): the drawing's and earth editor's brushes given a colour,
  kept in the seed line beside paint=. Round 527: the war map editor's T paints a soft circle (Shift+T the colour:
  forest, meadow, sand, rock, snow, marsh, red weed, shallows, deep), `tint=x:y:radius:RRGGBB,...` in the seed line;
  the shading kept; strong strokes may use the whole palette; a test
- [x] 3.3c **The rest of the UI's colours** (AX2): the text colour anywhere, every UI colour a setting. Round 528:
  Colours, Text colours (every [Colours] text level as a slider, four groups, each row drawn in its own level) and
  Colours, Made earths' look (the relief settings); presets fitted to each side's palette left for later
- [x] 3.2b **The Human map's folds and angle** (O3, second half): measured from HWM, drawn over a made earth's Human
  picture as parameters (0 none); the closeness to the original's pictures written down (O2). Round 529: the faint
  lines are a real graticule; fitted (warmap/Graticule, WARMAP.md "The Human map's grid") as 274 pixels a degree of
  latitude, longitude by cos(latitude), the meridian of 1.02 W upright, a 1 in 38 shear, to 3.8 pixels; the folds
  are each line's own tilt and shift (no crease). [Modern] "Human map grid", "... folds", "Human map paper rows"
- [x] 3.2c **The Martian war map's weather** (O4): found in round 524 to be painted into MWM.SPR itself (the swirling
  clouds over its sea, and the orange over Ireland), not a layer of its own: first a made earth's Martian sea given
  the same swirls (the original's cloud pieces laid over the sea, or made), then, as an option, animated. Round 531: the still half, made
  (not borrowed, which would carry the British Isles' coasts): ReliefLook::weather, [Modern] "Martian map weather";
  round 533 the animated half: [Modern] "Martian map weather moving", WarMap::DrawMovingWeather
- [x] 3.4 **Made battle maps that look made** (D2): what round 439 left (scenery on made land, the ground painted to
  follow the new hills, ramps into walled plateaus, the standoff seed BAK6-TB3X-VXT3-Y sector 17), then roads, houses
  along them and street lamps, each in the seed; the cliffs smoothed. Experimental and off by default. Round 534: scenery
  on made land, lands=2 (the borrowed map's own, kept where the new ground lets it stand: landmaker::KeepScenery).
  Round 535: the ground painted to follow the hills (the original's draped, WriteClsDraped), the cliffs smoothed
  (EaseShores), no made water (it covered the original's towns and sites). Round 536: laid out as
  the original's: its towns, lamps, fences and bridges kept on their own ground (RestoreBuiltGround), the hills shaped
  like its own (MatchHeights) and no steeper than vehicles climb (LimitSlopes). Round 537: slopes
  measured as the original's (in world units, at each map's height scale), so no walled pockets; every building kept;
  the standoff seed decided. Round 538: the original's maps catalogued (docs/CATALOGUE.md), the pattern for the made towns. Round 539: lands=3, the original's towns moved by the seed (whole: scenery, ground and painting). Round 540: the original's high ground kept, its crags on ridges. Round 541: lands=4, new villages of the original's own kinds; no cell left undrawn. Done (roads joining towns noted with M1's road brush). Was left:, houses along them and street lamps from the seed
- [x] 3.5 **The real world as an earth at the original's scale** (O6, the goal's end, round 524): a real map's land,
  heights and depths (public elevation data, read from a file the player supplies or a mod ships; nothing fetched to
  play) taken as an earth's relief and land at the original war map's scale, the British Isles as many pixels as on
  HWM, the generator laying its sectors over it, 3.1's painter drawing it; its own seed key (the region, the sectors'
  count, the scale). (Round 529: the scale and projection are now known, warmap::OriginalProjection: a real place's
  latitude and longitude go straight to the original's pixels.) Round 530, the first step: real=<name>,
  Multiverse\Real\<name>.asc (ESRI ASCII grid) laid through the projection (warmap/RealEarth), its land, relief and
  depths the earth's, the seed's sectors over it; checked against a public 1 km land mask (the coasts meet the
  original's). Round 532: another region by realat=lon:lat and realscale= (warmap::ProjectionAt; the earth keeps its
  projection, the grid follows it). Round 542: real lakes (<name>.water.asc) and
  the sectors following real borders or counties (<name>.regions.asc). First the British Isles themselves from real heights (so it can be laid beside the original's
  picture and compared), then a region, then the world in pieces. Done round 542 for what a file gives (heights,
  depths, lakes, borders, any region at any scale); the real files themselves (the British Isles' heights at the
  original's scale, a whole world cut into earths) are data a player or a mod supplies, and the larger British Isles
  is TASKLIST G5

Phase 3 ends as each phase does: `full.sh`, screenshots in all five languages at 640 x 480 (a made earth's picture
beside the borrowed one, each side), and the docs.

## Phase 4: 3D, the camera and the cinema

(After round 543, the owner: "part of the 3D should be done in some respects it was just the BSP rendering to models
or trying to".) **Already there**: the units are real 3D models (WOF meshes, drawn by the engine's own renderer at
any zoom, exported to OBJ and replaced from OBJ / glTF, docs/MODELS.md); zoom (+, -, the wheel, R); Walk about (F8,
docs/WALKABOUT.md), a paused free camera flying through the battle in 3D, the buildings and units in it as flat
cut-outs; the buildings' IOB points and normals read for their lighting (core/IsoObject). **What's left is mostly
the buildings**: the IOBs drawn as meshes (their points joined into faces, textured from their own pictures, both
sides drawn), which 4.1, 4.2 and 4.5 all stand on; then the view turned in a running battle (4.3) and the camera
work (4.4, 4.6). So Phase 4 starts with the buildings as models.
Round 544 (the owner: "I think it really just needs pan with a key combo to rotate maybe or something like that"):
the view from above in Walk about, panned and turned by keys on the pause (Shift+F8; WALKABOUT.md), the first of
4.1's free camera; turned, the buildings are cut-outs until they're models. (The owner: "due to the way the bsp
graphics are made they look terrible and jagged pieces all over the place, but I believe you could make it render
properly still": the models made clean, not drawn raw; DECISIONS.md round 544.)

Round 545 (the owner: "excellent work, repo updated, continue", after "just in your screenshots it look very jagged
is all"): a true 3D renderer for Walk about (core/Raster3D: triangles, a depth buffer, smooth textures, drawn at
twice the size): the ground smooth from its heights, the standing things clean pictures facing the camera ([Modern]
"Walk about drawing", 1). Next: the units as their WOF models in it, then the buildings' IOB models made clean.

Round 546 (the owner: "excellent work, repo updated, continue"): the units as their WOF models in the 3D view, posed,
lit and coloured as the battle draws them, both sides of each face ("Walk about drawing" 2). Next: the buildings and
scenery's IOB models made clean.

After round 546 (the owner, on WoWViewer's OBJ export: "they looked like they could map to real space"): confirmed,
the IOB points are a real 3D mesh and each patch of the picture is a triangle of it, at the game's own view
(DECISIONS.md "After round 546", tools/iob_fit.py). The buildings as models in the 3D view are next: the mesh placed
by that fit, textured from its own picture, the backs filled and mirrored.

Round 547: done. The buildings and scenery are their IOB meshes in the 3D view (268 of 349 fit; their backs left
open, the owner's choice), the views glide into each other, and a texture pack's OBJ replaces a building's mesh
(MODELS.md "Buildings"). Next: the backs filled, the trees as crossed pictures, the ground lit from its slopes.

Round 548 (the owner: "work through as much of phase 4 and what remains in general next"): the backs mirrored
(4.5), what's missing shown (4.2), the battle running in the 3D view with clicks that select and order (4.3), the
camera following the fighting (4.4); the ground and trees left as they are (DECISIONS.md round 548). Next: riding a
unit (4.6), the right button's menu and the panels in the 3D view (4.3), the demo battles in it (4.4).

Round 549 (the same): riding a unit (4.6) through the battle's own orders, the unused Martian HUD found and drawn
round a ridden Martian, the group icons and minimap over the running 3D view (4.3). Left in Phase 4: the right
button's menu in the 3D view (4.3), the demo battles and replays in watching (4.4). Next: Phase 5.

Round 550 (the owner: "continue"): the right button's menu in the 3D view and building from it, riding too (4.3
done); round 548's mirrored backs taken out (they doubled the Command Post; the owner: "get rid of the mirroring").
Left in Phase 4: the demo battles and replays in watching (4.4).

Round 551 (the owner: "continue with phase 4"): the demo battles and replays in watching, [Modern] "Watch in 3D" (4.4
done, Phase 4 done); mid-round, the owner: the war map's clock for replays (its slider and digits, a click of either
button back to the battle's own speed) and the HUD hidden (F9, [Modern] "Hide the HUD"). Next: Phase 5.

Round 552 (the owner: "continue"): Phase 5 begun, 5.1's first step: a side on the battle map as a number, 0-3, and
Hostile between two units in place of players != (two-sided battles unchanged); a battle skirmish's sides=3 or 4
deals the computer's attackers among two or three sides, each by its own entry point and in its own colour. Next in
5.1: each side's fog, minimap colour and end, the player's allies.

Round 553 (the owner: "continue with phase 5"): 5.1's second step: teams (teams= in a battle skirmish, a digit per
side; Hostile now a different team) and the player's allies (never fogged, lighting the fog, counted with the
player at the end, their sightings kept from the enemy AI), the minimap's colours for an ally and the third and
fourth sides. Next: 5.2, a base per side.

Round 554 (the owner: "continue with the skirmishes having more complicated multiplayer maps"): 5.2: bases=2-4 in a
battle skirmish, every side a base and its army on one battle map, the bases as far apart as the land lets them;
the More page's Sides row; FitSite's width fixed. Next in 5.2: players on more than one base over the network; then
5.3, each computer side its own AI that goes out to take the others' bases.

Round 555 (the owner: "make sure we can host all possible variations"): 5.2's network players: Host Game, Campaign:
Skirmish, set up on the Skirmish menu; the host side 1, the joining player side 2, sides 3-4 bots run on both
machines; bases= and teams= in matches; the match ends with the battle. Effects set off in the order made (the
step). Round 551's options and the other sides' colours on menus. Next: 5.3, each bot its own computer player.

Round 556 (5.3): each bot its own computer player, an option: `bots=own` in a battle skirmish's line (More choices,
"Computer sides", shown with more than two sides). Every computer side (a network match's bots too) gets its own
computer player: its own groups, sightings and plans, holding when it has buildings, seeded with the other teams'
key buildings and attacking only the other teams' (BattleMap::AiStartOwn, aiSide[4]). The default, one player for
every computer side, is unchanged. Checked in the arena (each plans for itself, at depth 0 and 5) and over the
network (3000 ticks in step). Next: 5.4, the side swap's full swap and the demo's own menu.

Round 557 (between 5.3 and 5.4): the original game's files brought into the game's folder before every start from
the launcher (an ini that had already chosen it never copied _inmm.dll); the owner's plan for resources, downloads
and versions noted under TASKLIST C0b. Next: 5.4.

Round 558: the playlist written by the install (only the ripped tracks), not shipped; make_release.py builds the
original game's two DLLs on Windows. Next: 5.4.

(Round 559) TASKLIST U2, before 5.4 as the owner asked: WoWEngine.ini lays out every menu (rows hidden, moved,
renamed, added; past the screen's room on pages, as the lists; a mod's own), the menus' own state space beside the
settings'. Next: 5.4.

(Round 560) 5.4: the side swap's full swap ([Modern] "Side swap" = 2: the war map's computer player parametrised by
side, WarMap::AiSetSide, its sites the faction's; a battle's aiSides swapped and its AI begun again) and the demo's own
menu (Display Settings, Demo battles: every "Demo battle ..." setting a row, plus its music, a quiet battle moving on,
random procedural maps). TASKLIST U3: the Skirmish menus' earth as the earth editor's. Next: 5.6 brushes, 5.5.

(Round 561) 5.6: the road, railway and bridge brushes (TASKLIST A6b). Lines of points (L, K), each laid from a
stretch of the map's own picture picked up with Shift, curved or straight; kept as points (PATH chunk), in the seed
line as roads=; J's bridge between two clicks. The owner's train station building and matter transfer station noted
as TASKLIST A6c and A6d. Next: 5.5.

(Round 562) 5.5: the opening battle, a war map game opening on a battle map and going on to the war map (opening= in a
random campaign's line, More choices' Opening battle; a custom campaign's "opening battle ="). Left of 5.5: the larger
battle maps and groups for large multiplayer games. 8.1 now the owner's multi-agent semi-informed review.

(Round 563) 5.7 begun: the Skirmish menus' earth as a small war map editor: the homes dragged, each sector's hold set by
the mouse wheel (leans=), every sector's by the bar. 6.2: the owner's factions category noted.

- [x] 4.1 (round 548: Walk about is it, [Modern] "Walk about", F8 / Shift+F8, F8 back) The BSP view as an option, off by default (H1, round 453): the battle paused, a free camera, the buildings
  in 3D at the game's own scale, a key straight back to play
- [x] 4.2 (round 548: L, what's missing tinted and listed) The same view as a level viewer: what's missing shown (faces, walls, models), a checklist for H3
- [x] 4.3 (round 548: P runs the battle in the 3D view, clicks select and order; round 549: the group icons and minimap over it; round 550: the right button's menu, Build placed on the 3D ground, riding too at the sight) The battle map's view turned in a running battle (H1), the 3D toggle among the original's ways
- [x] 4.4 (round 548: C, watching, the camera following the fighting; round 551: [Modern] "Watch in 3D", the demo battles and replays opened in it; the replay clock, F9 the HUD hidden) A cinematic flythrough (V9): a key or button in a battle to sit back and watch, the demo battles, replays
- [x] 4.5 (rounds 546-548: units, buildings; round 550: the mirrored backs taken out, open behind) Walk about's models seen from any side (WALKABOUT.md step 4)
- [x] 4.6 (round 549: R rides a unit, arrows and Space through the battle's orders, the Martian HUD round a Martian; round 587: RideCameras.ini, each unit type's camera, auto from its model, read again when it changes, tuned by Ctrl keys while riding) A lead unit taken in hand, first person (round 456, the owner, an end-game idea, not a far-future one: "making
  it so that you can take control of individual or lead units in a first person way, such as martian tripods, there is
  the ps1 game to take example from ... though it has most of the same stuff but also some of its own stuff, but we
  could do it without, I think the game files have a martian hud that got used on the ps1 but are in the pc files and
  werent used"): grows from Walk about (WALKABOUT.md) and 4.1's free camera: a key on a selected unit puts the view in
  it, the mouse aims, its weapons fire, the battle runs on round it; an option, off by default. First: find the unused
  Martian HUD in the PC files (WoWViewer over the .spr and the data) and use it; the PlayStation game only as an example
  to look at, an import from it later and only from the player's own copy (no disc images fetched)

## Phase 5: skirmishes and sides

- [x] 5.1 (round 552: sides 0-3 as a number, Hostile, sides=3/4 in a battle skirmish dealing out the computer's attackers, their entry points and colours; round 553: teams=, allies (fog, end, minimap colours); the computer's sides still one AI, 5.3's bots; round 570: done, bots=own gives each its own) Up to four sides on a battle map (28, E4)
- [x] 5.2 (round 554: bases=2-4, every side a base and army, spots spread over the land, teams=, the More page's Sides row; round 555: network players, Host Game's Campaign: Skirmish, bots on both machines) Skirmishes with two to four bases, players or bots (28b, round 453), sides and bases in the seed line
- [x] 5.3 Bots by count and hookable (27, 27a, E2) (round 556: bots=own, each computer side its own player)
- [x] 5.4 (round 560: [Modern] "Side swap" = 2; Display Settings' Demo battles) Side swap's full swap (Q2); the demo's own menu (V5)
- [x] 5.5 A battle map as a game's starting level (round 460, the owner: "in theory you could craft a battle map for
  specific conditions and use scripts to craft it as well, then use that as the starting level for specially crafted
  custom campaigns, note that somewhere the ability to use a battle map as the starting level or entry point to a game
  rather than the warmap, then return to the warmap, along with super larger battlemaps and all the other before
  scaled systems and ideas, IE : live battlemap to warmap level transition and groups to aid with making large
  multiplayer more viable"): a custom campaign (or a skirmish) that opens on a battle map made by hand or by a script
  (as the drawing scripts make earths), the war map coming after it; the live move between the two (a battle's end
  handing straight on to the war map and back) and groups as the way large multiplayer games stay manageable; with
  larger battle maps (the scales noted before) (Round 562: the opening battle: a random campaign's opening=home/front/N, More choices' Opening battle; a custom
  campaign's "opening battle =", fought with its start file's own forces, the war map after. Left: the larger battle
  maps, and groups for large multiplayer games.) (Round 570: the larger battle maps, mapgrow=100-200, a made map enlarged
  from the one it borrows, the war map kept on the borrowed map's scale and the battle map scaling in and out at its
  edges (5.9). Left: groups for large multiplayer games.) (Round 571: done. The groups for large multiplayer games:
  [Modern] "Group icons", each unit type's groups under one icon with their count (by type when crowded, or always),
  beside the group keys, 256-unit groups and teams already there.)
- [x] 5.7 (round 563, the owner: "a mini window of the real warmap editor and can double click through to a full screen
  battlemap editor really easy from double clicking onto sectors"; "this way it goes back to and or comes from the main
  menu warmap mini preview") The Skirmish menus' earth as a small war map editor. Round 563: the homes dragged (homes=),
  each sector's hold by the wheel and every sector's by the bar (leans=), shaded by their hold. Left: more of the war map
  editor's controls there by key (the neutral share, the balance, pods, the hour, each side's weapons on the bar's
  ends), the homes' own strength, a double click on a sector through to its battle map editor (the earth started for
  the editor, as the drawing's Ctrl+F4) and Return coming back to the menu and its earth, not the war map. Round 565: a double click on a sector of the menus'
  earth opens that sector's battle map in the editor (the menu's earth started as a campaign for the editor, its slot
  taken without asking: the one this seed's campaign has, else the first empty), and Leave area brings back the menu
  it came from, the earth as it was; a double click on the sea still opens the drawing. Round 563
  Round 568: the controls by key, done by the wheel with Shift and Ctrl (Shift over the bar the neutral share, Ctrl
  the balance, the bar's ends each side's weapons, Shift over the earth the hour, Ctrl pods). Round 563
  also: Swap HQs under the bar wherever the earth shows, the earth centred on the menu's rows, and no home on a sector
  only the sea reaches ([Modern] "Homes on islands", warmap::Mainland). Round 569: the homes' own strength, the wheel
  over a home (homestrength=H:M, 25-300%: the garrison scaled, a base under 60%, an outpost under 35%). Done.
- [x] 5.8 (round 563, the owner: "if you choose the original british isles map and try to pump it up with more sectors
  it tries to subdivide the original sectors accordingly to sub sectors, retaining the overall original shape"; "should
  be a new brush or button for breaking sectors down") The original's shape with more than 30 sectors: today an
  originalShape earth always has the original's 30 (the sector count asked is set back to 30), and the drawing
  screen's Split cuts one sector by a line. To do: past 30, the original's sectors broken into parts (the biggest first,
  each part inside its sector, so the original's borders all stay), numbered past 30, each part borrowing its sector's
  battle map; and a Break up button on the drawing screen (a sector clicked made into 2-4 parts, the wheel the count)
  (Round 566: done. shape=original with sectors= past 30 breaks the original's sectors up, the largest cut first with
  the drawing's Split, each part inside its sector; the original's 30 keep their numbers, names, homes (London 30, the
  Grampians 3), pods and battle maps, and the parts 31 and on borrow their sector's battle map and get made names. The
  drawing's More tools has Break up: 2-4 (a click on the button or the wheel the count), draw::BreakUp.)
- [x] 5.9 (round 563, the owner: "make sure that battle map to war map scales and ratios all make sense unless
  otherwise specified") Scales: a sector's battle map in proportion to its size on the war map (a split sector's parts
  smaller maps, a big made sector a larger one, 5.5's larger battle maps), a check that lists any sector whose map is
  far from its share, and a setting to keep the borrowed maps as they are
  (Round 567: the borrowed maps dealt by size, mapscale=1 (the earth editor's Battle map sizes: by sector size), each
  sector, the largest first, the map whose share of the maps' area is nearest its share of the land, coast or inland
  as before; off (the default) they're dealt as before, so every seed's earth is as it was. warmap::OriginalMapSizes
  (the 30 LANDnn.CLS sizes), MapScales and FarFromScale: the earth editor says under the preview how many sectors'
  maps are more than twice or under half their share, and wowdump --earth lists them. Left: made maps (lands=1-4)
  made at their sector's size rather than the borrowed map's, and 5.5's larger battle maps, which need the battle map
  past the original's sizes.) (Round 570: done. mapgrow=100-200 (the earth editor's Made battle maps' size) makes a made
  map larger than the one it borrows (landmaker::Enlarged, its scenery by ScaledScenery); with mapscale=1 it grows only
  to its sector's share, so a big sector's map is larger and a small one's as before. Only larger: the war map keeps
  every place on the borrowed map's scale and BattleMap scales them in and out (Setup's scaleX/scaleY), so saves read
  the same. A larger map is painted by blocks, not draped, and its towns aren't moved.)
- [x] 5.10 (round 596: done but the Lander as its own unit type and a faction's research layout, both with 6.2) (round 563, the owner: "martian flying machines could get the option to carry units ... then they could carry
  a handler or digger construction unit ... it could perhaps just not fire back while carrying those units"; "that
  limit could still exist if these new units arent enabled and or that limit is enabled"; "reuse the scaffolding from
  human blimps maybe or just make it look like the flying machines are carrying the other units"; picking up Human
  units as an attack "a future ability maybe") Flying machines that carry: [Modern] "Flying machines carry" (0), a
  Martian flying machine lifting one unit (a handling machine, a digger first) across the sea or anywhere, holding its
  fire while it carries, the unit drawn hung under it (the blimp's scaffolding as the frame); on the war map a counter
  with one goes over the sea. With it on, a sector only the sea reaches can be reached by both sides, so Homes on
  islands is offered on with it; off, the island rule stays. Later: picking up a Human unit as an attack.
  Round 564, the owner: "an option for human battleships without turrets that function as landers that carry a unit or
  two, or customisable amount as per all variables"; "the default would be one individual unit from within a group per
  one vehicle"; "the human boat can carry 2 by default"; "it should be simple and look good, plus make it really easy to
  land units in the expected manner". The game's groups (OBJ.ojd record 55, checked): a Flying Machine counter is 3
  machines (not 5), Martian fighting groups 3 (Scout, Fighting, Bombarding, Electric, Constrictor), the Handling
  Machine, Digging Mechanism, Tempest, Scanning Machine, Xeno Telepath and Drone 1; Human lorries, track layers, guns and
  anti-aircraft 5, the Ironclad, Submersible, Balloon, Sappers Lorry, Construction Vehicle, Repair Vehicle and Mortar
  Bike 1. So the defaults: each Flying Machine carries 1 (a counter of 3 lifts a Martian group of 3, or a Handling
  Machine and a Digging Mechanism with one to spare); a Human Lander (the Ironclad's hull, no turrets) carries 2 (a group
  of 5 lorries needs 3). Settings: [Modern] "Flying machines carry" (0/1), "Flying machine load" (1), "Human landers"
  (0/1), "Lander load" (2), on a Carrying menu under Modern Gameplay. The look and the handling: a carried unit hangs
  under the flying machine (the blimp's scaffold as its frame) or rides on the lander's deck; on the war map a carrier
  counter takes ground counters with it over sea links (drop one on the other, or the Move order's sea route offers
  it), and lands them on arrival; on the battle map a carrier set down at a coast or clear ground unloads with one
  order (U), the units stepping off beside it.
  Then, the owner: "a flying machine can carry 2 handlers or individual units, but it would look like one, the latest
  one"; "use existing controls like the right click menu to unload on land for boats that have to get close to land or
  for the martians that also equally have to be flying over land"; "room for a land type lander that neither faction has
  or needs but it is a type that could theoretically exist for all factions in the future, for example a pod is sort of
  this already". So: the load is a count per carrier of any loadable type, the carrier drawn with only the last unit
  taken on hanging under it (or on its deck), a small number beside it when it holds more. Unload is a row on the right
  button's menu (with U as its key), offered only where the carrier can set its load down: a lander within reach of the
  shore, a flying machine over land. Carrying is a property of a unit type (carrier, load, where it may unload: shore,
  land, anywhere), not of the two units, so a land lander for any faction later is a table entry; the pod stays its own
  thing but is noted as the nearest one already there. The owner: "the default would be martian flying machines carry 1
  unit each and human boats carry 2 units, land units, not sea units like boats or flying machines or loaders in general
  carrying themselves ... that cant be allowed": only land units are loaded (move class 0-2); never a boat, a flying or
  air unit, or a carrier, so nothing carries a carrier.
  Round 564 done: the war map's half. warmap/Carrying.h (the rules, tested), WarMap::GroupCarried: land units selected
  with carriers with room for them all join the carriers' group and route (the carriers' links, a boat's sea curve);
  Modern Gameplay's Carrying menu ([Modern] "Flying machines carry", "Flying machine load", "Boats carry", "Boat
  load"); off in network matches until the host's rules carry them. Left:
  - [x] the battle map's half (round 573): the last unit loaded drawn on its carrier with a count, Unload on the right
    button's menu (U) where the carrier can set down, the carrier holding its fire while loaded ([Modern] "Carried in
    battle", "Loaded carriers hold fire"); riders die with their carrier and leave with it. Skirmish battles too (round
    574): carry=F:B in the seed line, More choices' Attackers carried row. Left of it: the rider hung under the carrier as a model
  - (the owner: "make sure there are naturally three versions of the boat and its strength that has no turrets, the
    research equivalents as well"; "the requirement to research or improve handling strength so that flying machines
    dont drop machines when shot at, anything dropped might make it if land is below it"; "as one faction gets a new
    unit the other gets an ability, or it could be a custom unit ... maybe that can all be flexible as per the
    moddability"; "they would just be simple cheap research options for both factions, extra research options outside
    the original save format unless it has room for it ... make sure that all conforms if specified to original vs new
    engine rules and limits") the Human Lander in three generations (the Ironclad's hull without turrets, its strength
    rising with each, carrying in place of firing) and their research; the Martians' Handling research in three steps,
    each lowering the chance a hit Flying Machine drops what it carries (a dropped unit lives if land is below it,
    hurt by the fall). Cheap research for both sides. Kept in the original's save where it has room (an unused
    research slot or unit type the original reads as nothing; checked against core/OriginalLimits.h and the save
    check), else in the engine's own block, so an original-rules game is never given them. As a unit table entry and
    research pages a mod can change or add to (6.2's factions). (The owner: "there should be research options that
    look right ... images to reuse from the games existing research options ... the martian see through transparent
    image which would be the same as the flying machine, but this would be an enhancement, as would the others for
    the human and an image of a boat that likely already exists") Their pages drawn with the game's own research
    pictures: the Martians' Handling steps with the Flying Machine's see-through picture, as an enhancement; the
    Lander's three with the Ironclad's; titled and placed as the game's own enhancements are. (Round 565, the owner:
    "correctly repurposing turret space for human factions and training flying machine pilots to carry other units, as
    the research description or notes for those cheap research grades 3 per faction") Their texts: the Humans' three
    grades the Ironclad's turret space turned over to carrying troops and machines (the Lander, then its stronger
    hulls), the Martians' three the Flying Machines' pilots trained to carry other machines (each grade a surer grip).
    Done (round 576) as research that gates carrying, [Modern] "Carrying research" (off by default): the Humans'
    Landers I-III on a page beside the Ironclad's (its picture), the Martians' Handling I-III beside the Flying
    Machine's (its see-through picture), each grade an enhancement after the last ([Tweak] "Carrying research hours",
    48, 96, 144). A side carries only with grade I; each Lander grade adds one to the Ironclad's load (up to 5); a hit
    Flying Machine with riders drops its last one 30% of the time at grade I, 15% at II, 5% at III (it lives at half
    health over dry ground, is lost over water). Kept in the save's research block as the pod's own item is (the
    original's tree read by its counts). The computer player counts as grade III. A separate Lander unit type (the
    Ironclad's hull without turrets, its own strength) needs new unit records: with 6.2's factions
  - (round 565, the owner: "maybe humans could have air units that carry too a single unit each, but it can all be
    optional, I think this would be a non default ... the default would be as specified the human boat and martian
    flying machine as the default loaders, but all and multiple of the same types would be possible ie sea and sky and
    land units such as boat and blimp or more each for the game through the moddable system") Carriers as table
    entries: any unit type marked a carrier (sea, sky or land), its load and where it sets down, so a mod can add more
    of either kind or the same kind several times; the base game's the Ironclad (or the Lander) and the Flying Machine,
    on as described, and the Humans' Observation Balloon carrying 1 an option off by default. Done (round 575):
    warmap::CarrierTable, the Balloon's rows ([Modern] "Balloons carry", "Balloon load"), [Modern] "Carriers"
    (type:load:where) for a mod's own; a column in units.txt with 6.2
  - (round 565) this rest of 5.10 is an extra step after Phase 5, before Phase 6 (the owner: "we will do that after this
    phase as an extra step before the next phase because it should fit simple and make the game much better")
  - Done (round 580): the carried unit drawn as its model with its carrier ([Modern] "Riders drawn", the Carrying
    menu's three-step Carried units in battle row); Ironclads named in a skirmish battle's attackunits= with carry=;
    Multiverse\Seeds\Carrying - Humans.txt and Carrying - Martians.txt, a battle to try carrying as each side. 5.10's
    rest is done but the Lander as a unit type of its own and a faction's own research layout, both with 6.2.
  - (round 566, the owner: "make sure that the research options and pages all get sub pages so that as many research
    options as can exist can be displayed properly, similar to the UI scaling for the menu and hud"; "custom factions
    research menus could be completely custom as per the engines system") In the same extra step, with the three new
    grades: the research screen in pages, each side's options laid over its own artwork where they fit and look right
    (as many to a page as the picture holds, the rest on further pages, a way between them), the original's own page
    unchanged while it has no more than the original's; a faction's research layout read from a file of its own, so a
    modded faction's research menu can be its own picture and places. Done (round 577), the paging: [Modern] "Research
    in pages" (1); each folder shows as many tabs as fit (above the Human drawer's front, the Martian screen's foot)
    and a tab more, "Tabs n of m >>", to the next ones (Research::SetPageWindow, the folders' unrolling kept to the
    window); a page's text and its proposals past their picture end in "More (n of m) >>"; nothing changes while they
    fit, so the original's are as they were. A faction's own layout file is left for 6.2 with its factions. And a save made for the purpose, with the
    research and the units, to try carrying with each side (the owner: "you may have to specially craft a save with
    the right research and units to properly test carrying or loading units for each faction accordingly")
- [x] 5.6 Road, train track and bridge brushes in the battle map editor (after round 547, the owner: "so that people
  can freely draw roads and tracks in a modular manner, as well as bridges and the like"; "fit it in as you go where
  makes the most sense"): TASKLIST.md A6b. Here beside 5.5, as the tools for crafting a battle map by hand; the
  bridge tool also leans on Phase 4's models (the bridges are WOFs, seen in the 3D view)
- [x] 5.11 (round 568) The editors' circle and the function keys (the owner: "I wonder if we could make a menu editor
  like the other editors, do we have a function key number spare to use? ... That would complete the circle and give
  everything an editor"; "f11 and f12 should be free and maybe we should explicitly use them"; "the F1-5 keys can
  serve purposes in the editors as the viewer as well, ie you can cycle to and adjust the economy in the warmap
  editor"). In the same extra step as 5.10's rest, after Phase 5:
  - the menu editor on Ctrl+F11 (the switcher's eleventh; Ctrl+F1-F10 are taken): any menu's rows rearranged, hidden
    or renamed by drag, kept in WoWEngine.ini's sections (round 559's menus file), Reset per menu
  - the war map's F1-F5 views in the war map editor too (they switch there already): in the resource view (F3-F5) the
    wheel over a sector adds or takes that kind of resource, so the editor and the game's views are one
  - the free function keys: on the war map F6, F7, F10, F11, F12 are unused (F1-F5 the views; the battle map has F8
    Walk about, F9); a new war map view or two on them (each side's holdings, the Data Analysis numbers of the earth
    in play), every one in [Keys] so it can be moved; and keys a mod or a drawing script can bind (a [Keys] line to a
    script in Multiverse\Scripts, as a macro), so new function keys come from the modding and scripting systems
  - Done (round 584): the war map editor's Resource views (F1-F5 there as in play; in F3-F5 the wheel over a sector,
    5 a step or Shift 1, changes its deposit of that resource, kept in SaveGame\<save>.deposits and played from, one
    undo a turn of the wheel). Not yet: the free function keys' views, the macros, the menu editor.
  - Done (round 585): F6 the Holdings view, F7 the tally ([Keys] both), F10-F12 left to [Macros] (a function key's
    list of keys, wait:n, the wheel, file:<name> from Multiverse\Macros). Not yet: the menu editor.
  - Done (round 586): the menu editor on Ctrl+F11 (and the Editors list's row): click, drag or Shift+Up / Down, Delete,
    Insert, F2, R, each change written to WoWEngine.ini's section and the menu laid out again ([Editor] "Menu editor").
- [x] 5.14 (round 572, the owner: "press a key and take control of a demo idle game then swap to th side you want to
  control, just once or twice then it gets set"; "replay it quickly or join it with a favourite seeds system and recent
  seeds system"; "randomly pause an idle screen battle, or any old battle") Demo battles paused (Space), taken over
  (Enter, again for the other side until the first order), played again (R), kept as favourites (F); Demos.txt and
  Favourites.txt in the seed book; the Pause key in any battle but a network match's; the take an order, so the record
  replays it. Done (round 579): joining a replay part way (Enter, [Modern]
  "Join replays": the playback handed to live orders, one record), a favourite kept from any battle (F12, [Keys]
  "Battle keep favourite").
- [x] 5.13 (round 569, the owner: "can regular buildings and things like pods be destroyed if you attack them long
  enough, if not this should also become possible through a toggle ... destroyable and stored in the saves"; "people
  could turn off and on through boolean extra layer settings for mods to see what obj,ojd or buildings can be built,
  even the ones you couldnt normally"; "a toggle and or system that uses the economy to restore local building
  infrastructure so that instead of rebuilding it yourself, it rebuilds what was originally there or was generated")
  The map's own buildings. Today a battle map's scenery (houses, farms, the key buildings) takes damage and falls as
  the original's does (BattleMap::DamageProp, PropDies), but comes back whole at the next battle. In the extra step:
  - [Modern] "Scenery stays destroyed" (0): what falls is kept fallen with the save, per sector (its place in the
    sector's .nsb), and the pods' craters with it
  - [Modern] "Build the map's own buildings" (0): the scenery types listed in the Build List beside the side's own
    (the editors' lists, in play), each a [Mods] switch so a mod says which can be built
  - [Modern] "Rebuild the sector's buildings" (0): a sector's own fallen scenery rebuilt over the hours from the
    holder's economy, what was there (or what the seed made) coming back, as Bridges stay broken's are rebuilt
  - every one hookable (the hooks' scenery events) and in the seed line where it changes the game
  - Done (round 581): "Scenery stays destroyed" and "Rebuild the sector's buildings" (SaveGame\<save>.scenery; 48
    hours a piece at the holder's building speed), on a new menu, The map's buildings, with the bridges' two rows. Not
    yet: the pods' craters, the scenery in the Build List, the hooks' scenery events.
  - Done (round 582): the pods' craters (a standing pod kept, type -179, set down again without its blasts; the
    scorch unfaded; a wreck cleared only by the Humans' economy) and the hooks' scenery events (WarMap's SceneryFell,
    SceneryRebuilt, PodCleared, in the messages, a box with [Event] "Scenery Rebuilt", the agent's state). Not in the
    seed line: what fell is the game's state, kept beside the save. Not yet: the scenery in the Build List.
  - Done (round 583): the scenery in the Build List ([Modern] "Build the map's own buildings"; the types the
    original's maps stand, each a [Mods] switch on the Buildable scenery page; put up at once and free where a
    building could stand, an order like the rest, kept with Scenery stays destroyed). 5.13 done.
- [x] 5.12 (round 568, the owner: "windows and mac keep failing their build chains ... something you could look at after
  the rest of this phase") the Windows and macOS builds' CI looked at after Phase 5, each failure found and fixed. Done (round
  578): Windows' `far` (windows.h's empty macro) in wowdump, every far/near renamed; macOS's dangling check in the AI
  editor's test and its unlimited make -j (a job count per runner); tools/platform-check.sh (MinGW and clang on Linux)
- (round 568, noted for later, the owner: "we also have room to prepare an android and iphone port ... a way to package
  a mobile phone build would be cool at least, future idea") an Android and iOS build (SDL3 runs on both): the touch
  controls, the screen sizes the menus already scale to, the game's files copied onto the phone by the player. The
  launcher fetching the disc images stays out (DECISIONS "Disc images are never downloaded for the player").
- (round 568, far future, the owner: "using the vox folders ... and the epilogues maybe from both games and all regions
  to train an AI model ... to reproduce martian and human voices"; "make it hopefully easy or easier to fix that missing
  vo line ... from the spanish or italian voice over") a voice model from the VOX folders and the epilogues, each line
  matched to its text in TEXT.ojd, to fill the missing line in the README's known problems and to voice new languages
  through TEXT.ojd's translations. Only with the voice actors' or rights holders' leave, and never shipped with the
  game; a tool the player runs on their own files.

## Phase 7: clean up and refine

(Round 587, the owner: "I think we should swap phase 6 and 7 so that we do the clean up and refining next, that way I can push for a new release. But we should also move phase 8 back one, so the new order would be 786".) The order from here is Phase 7, Phase 8 (the release), then Phase 6; the numbers stay.


- [x] 7.1 (round 588: 26 items, each ticked for what's done and its rest an item of its own; S5's seed-line pods finished) Every TASKLIST [~] item finished or split into what's left
- [x] 7.2 The performance review's simulation findings (P2), crowded battles (29) (round 591: a crowded battle 53.0 to 22.1 billion instructions, an ordinary one about four times faster; the rest is TASKLIST P2b)
- [x] 7.3 Logs that are always useful (R10), clean-up routines (F8) (round 590: each setting changed and the folders in the log; core/Tidy for the game and the launcher)
- [~] 7.4 Every menu in five languages at 640 x 480 (screenshots), the manuals (R8) (round 592: the menus done, every 0x90 menu in each language fits, tools/menu-check.sh; the manuals are the owner's)
- [x] 7.5 The docs read through (R7) (round 593: README section 15, the guides and the eleven readmes checked against the code, about fifty lines put right; a mod's icons now win over the game folder's): README section 15, each guide, the readmes shipped
- [ ] 7.6 (round 564, the owner: "we could also restore old and cut abilities like human gas grenades could use the black
  smoke but make it green ... or whatever abilities or units make most sense to make from the cut units which I think
  we have listed somewhere from the original text.ojd entries which we should go over at some point and make options to
  have on or off, not all by default, but some will be easy to recreate abilities for") The cut units and abilities:
  every cut entry TEXT.ojd and the data keep (MULTIVERSE.md's list) gone through, each judged easy, hard or not worth
  it; the easy ones made, each its own option (gas grenades with the black smoke tinted green, or a better smoke and
  mist), not all on by default
- [x] 7.7 (round 589: Presets\Modern.txt, "Modern game" on the Presets menu; preset files, each a row) (round 564, the owner: "these would all as always be extra options toggleable as all defaults or ojd additions
  would be ... we can have handlers and loading units like this as the default for the modern options on as always to
  try and aim for a base absolute improvement to the main game with the most things possible") A Modern preset: one
  choice that turns on the improvements meant as the modern game (carrying, the Lander, the Handling research and the
  like) beside Default settings' original; every addition still its own setting and OBJ.ojd entry, off or on by
  itself
- [ ] 7.8 (round 597, the owner: "7.8 is a two parter, full 3D buildings likely need doing naturally, but adding a base railway station should be easy enough": first the railway station, then the full 3D buildings) (round 564, the owner: "towards the end of all this you can make the railway station as a full 3D and maybe we (Round 607: railways read from every map's ground; a station snaps beside the pair of tracks at their heading, red elsewhere, X or the wheel for the other side, 360 headings. Round 608: the two bonuses as options, Station production and Reinforcements by rail. Next, the railway plan's steps 4-5: railways from the seed running on between sectors, stations by rule.)
  can look at figuring out fixing and remapping the missing BSP data to full 3D models and reusing the existing
  textures ... there is BSP data and there is missing data ... it might have to be manually crafted OBJs ... a custom obj
  pack that overrides the originals and ships, we will go through buildings and stuff one at a time") Full 3D buildings:
  the railway station (TASKLIST A6c) as a model of its own, then each building's missing BSP faces made up as OBJs
  with the game's own textures, shipped as an OBJ pack that overrides the originals (round 547's IOB OBJ
  replacement), one building at a time with the owner
  Round 606: the first part done, the railway station (core/Station, core/IobMaker; TASKLIST A6c): an IOB made from
  a model for the normal view and the same model as a mesh in Walk about; the second part, full 3D buildings, is next.
- [x] 7.9 (round 597: core/Repack, core/Flac, install/Shrink; Dat.wow 25.3 to 22.8 MB, the music as FLAC about 160 MB less, _inmm.dll plays FLAC; [Install] "Smaller archives" / "Music as FLAC", the launcher's Tidy or shrink the install. Measured: the game's RLE and Huffman are near their best, so loose files and re-packed maps gain nothing) (round 571, the owner: "towards the end automate the process during installtion to extract and re-encode
  everything with better RLE plus huffman encoding to ensure that the filesize of the overall installation is smaller
  than the original files"; "we might also want to end up leaving the files loose rather than repacking them into the
  .wow archives, plus stripping the .wow archives down to just containing the names and header data"; "or we could
  repack the .wow archive in the case of the original executable"; "repacking after re encoding might be the best choice
  there") The install's re-encoding, an option of the installer: every .spr and packed file taken out of Dat.wow and
  MAPS.WoW, re-encoded with WoWViewer's tighter RLE (the same pictures, smaller, as its early tests showed) and FFUH's
  Huffman, the total checked smaller than the original's before anything is replaced, each file checked to decode to
  the same bytes. Then either loose files with the archives cut to their names and headers (WoW Engine reads loose
  files in DAT and MAPS already, core/Vfs; modding easier, loading quicker) or the archives packed again with the
  re-encoded files (for the original WoW.exe, and smaller per sector). To check first, against WoW.exe: it takes loose
  files from DAT only (FRONTEND.md; MODERN.md "Loose map files": maps look in a Map\ folder it doesn't have); the
  owner recalls the SFX and VOX folders need to be named AUDIO or MUSIC for their loose files to be read, which is to be
  found in the listing and, if so, the install's folders named to suit (a hook for it). Nothing is fetched: only the
  player's own files are re-encoded.

## Phase 8: testing and the release

- [ ] 8.1 TESTING.md brought up to date with everything new; the agents' sweep of every mode (I2). Round 455, the
  owner: "super double triple check everything gets done for the end of these rounds and tested by agents to see if
  they can figure it all out or have any suggestions"; "when we are done with everything and looking at the release /
  far future stuff": at the very end, once every phase is done, agents given only the game and its readmes, asked to do each
  thing a player would (draw an earth, play it, edit a battle map), reporting what they couldn't find and what they'd
  change; their reports kept in docs/review
  (Round 562, the owner: "a multi agent semi informed review, where agents are given some understanding of the game and
  then allowed to try and play the game and try out all the new modes and options ... make bug reports and suggestions
  for improvements, new modes or options for the project as a whole ... after we are done with all of the phases"):
  the final phase's review. Each agent gets a short brief (what the game is, the readmes, how to drive it headless:
  --skirmish, --open, the screenshot scripts) but not the code; the modes and options are shared out among them (the
  campaigns and civil wars, skirmishes with every sides / bases / teams / bots choice, random campaigns and the
  Multiverse, the earth and battle map editors and their brushes, Walk about and the 3D view, network matches, the
  demo battles, mods and texture packs, every menu's options); each plays its share, reporting bugs (steps, the log,
  screenshots), what it couldn't find or understand, improvements, and new modes or options it would want; a last
  pass merges them into one list in docs/review, ranked, for the owner to choose from
- [ ] 8.2 The owner's testing pass (TASKLIST "v0.3.4: check everything over", V34-13)
- [x] 8.3 The release: version 0.3.4, the workflow's files, the notes, the Discord post, the trailer's pieces (I3) (round 604: the notes and docs/RELEASE-STEPS.md ready; the owner releases; round 605: v0.3.4 published, the version 0.3.5)


## Phase 6: the community (after the release: round 587, the order 7, 8, 6)

(Round 587, the owner: "I think we should swap phase 6 and 7 so that we do the clean up and refining next, that way I can push for a new release. But we should also move phase 8 back one, so the new order would be 786".) Phase 6 keeps its number and comes after Phase 8's release, in the next version's
work.


- [ ] 6.1 (round 574, the owner: "discord integration for custom campaigns might end up moving further down the phases
  in the end we will see, take note of that": may move to a later phase) Custom campaigns from the Discord (round 454, the owner: "hook into discord as I have a custom campaigns forum
  where people post custom campaigns and we could access them all"): a Browse row on Custom Campaigns listing the
  forum's posts (title, author, picture) and fetching a post's attached campaign into Campaigns, checked as a
  campaign before it's offered. Needs: a read-only Discord bot in the owner's server (its token never shipped: a
  small relay the owner runs, or the posts mirrored to a public index such as a GitHub release or Pages file the
  game reads), each author's consent to be listed, and the files scanned (zip contents only, no executables).
  (Round 560, the owner: "if it isnt simple to integrate the community discord custom campaigns will just have to
  remain things people download and drop into the game accordingly if necessary to make it simpler but a live one
  would be cool in theory": only if simple; otherwise downloads dropped into Campaigns, as now.)
- [ ] 6.2 Mods packaged and shared (F3), customisable factions downloaded (F4). (Round 563, the owner: "a factions
  category for custom factions through the mods and more to make sure all factions can play all factions across all
  networks or substitute similar factions"): a Factions category among the mods; a network match checks each machine has
  the factions played, and one missing has a similar faction stand in (its kind, side and units by role), said before it
  starts (K2's factions as plug-ins)
- [ ] 6.3 Discord's state of play (R12): rich presence's images per mode

## Far future (noted, not for v0.3.4)

- Factions as plug-ins (TASKLIST K2).
- The game scaled through every way of drawing (round 454, the owner: "extend this all through the sieve engine or in a
  similar fashion such that the game can scale through pixels, voxels, tris, quads, nurbs and more, plus dlss5"):
  TASKLIST K3.
- The original executable hooked to take more than 30 sectors (round 454, the owner: "eventually maybe the original
  engine can be hooked to accept more sectors anyway"): with J's hooks, TASKLIST K4.
- One engine to every engine, codename Game Hook (round 455, the owner: "Game Engine : Game Engine Translation Database for all engines
  and modes and menus and settings to freely flow between all game engines"): TASKLIST K5.
- Its own factions for other games (round 461, the owner: "in the long run if we convert this out and let it install
  other games it will need its own factions, the simplest things possible I guess but that is also far future"): the
  engine made general enough to install and play other games, so it carries a faction set of its own, as simple as can
  be (a side, its colours, a unit or two, a building), standing in where no game's files are there
- The game's files cleaned (round 461, the owner: "in the very long run we will strip out all padding bytes and junk
  data such as the duplicate icons from all the games formats and files as much as possible, even re-encoding and
  extracting all the loose game files and maybe even organising the other folders such that they load for the original
  executable, as I recall it just not using the SFX or VOX folder names but expecting something else for some
  reason"): every format's padding and duplicates (the per-faction icons, 2.18) taken out where WoW Engine reads them,
  the archives' entries as loose files, re-encoded; and the loose folders laid out so the original executable finds
  them too (which names it expects in place of SFX and VOX to be found, ENGINE_LIMITS.md / OVERRIDE.md)
- Every scale on one ladder (round 456, the owner: "with the sector to factor to economy to era to multiverse scales we
  will have a true infinite of sorts, plus a way to simulate all things within this and in theory other engines"): each
  scale a layer the next one up holds (a sector's battle, a faction, its economy, an era, the multiverse), each
  simulated or summed up as the player's view needs; with Game Hook (K5) the same layers for other engines. TASKLIST K6.
- A port to the PS1 (round 475, the owner: "a super far future idea for noting could be porting this to the PS1 through
  the various new PS1 dev kits and engines if possible, the kind of thing at the very end of the list alongside a few
  other very lasts"): through the homebrew PS1 SDKs and engines, the engine cut down to the console's 2 MB, its
  GPU's own drawing and the CD's streaming, as one of the very last things. TASKLIST K7.
- The rest of TASKLIST's later sections (Mars, eras, the real world as an earth, the injection DLL, railways).
