# Plan (begun after update 136; kept up to date to update 310)

## Where things stand (update 249) and what remains

Stages 1 to 3 are done but for the few items below. The game plays through: campaigns start, load and save (the
owner's 24 saves read and write back true), the war map runs, battles are fought and settled, building on the
battle map, fences, breakable bridges and the stateful route finder are in, and every setting the original reads
that changes play is read (docs/review/SETTINGS.md). Since update 236 the owner's ideas have added the civil wars,
custom campaigns, the Modern Gameplay options, and modding in common formats (H, below). What follows is
everything left; the stages further down stay the full inventory with the history. Tick here and there as each is
done. What still needs seeing in play is listed in docs/TESTING.md.

**Version 0.3.5** now (from update 605; 0.3.4 from update 448, 0.3.3 before it, 0.3.2 from update 291, 0.3.1 from 283, 0.3.0 from 269); **0.2.6** from update 247 (0.2.5 from update 238, 0.2.2 from update 224; 0.0.1 until then, which as of update 222 went to the testers on Discord).

**The order suggested for what is left** (update 249): 1. whatever the owner's and testers' play turns up
(TESTING.md, A7), first as it comes; 2. A5, A6 and A10's provisional points as frames of the original arrive;
3. F1's last items (CivilWar.txt `add` / `remove` lines, the civil wars' balance and voice lines); 4. E1 / E2, the
two unused buildings; 5. D5's last (AVFoundation for Macs without ffmpeg, full-colour textures lit by the engine);
6. F2, the editors; 7. A9 with A2, the network game, last (agreed), as a menu option. (Update 307: A2 and A9 are
in; the battle AI and the war map AI were reviewed against the listing again in update 306.)

### A. The original, finished (parity first, as always)

- [x] **A1 Constructions and resources written whole** (189). Every new war map object is now made from
      nothing in the game's layout (`SaveObject::MakeUnit` / `MakeBuilding`), checked against every object in
      the owner's saves; nothing is copied any more. The "extra value" on some resources was the sector's
      owner, which follows the last list. Left for later: a fence's two ends are written as 0 (the war map
      can't place one); a new building has no battle place until the deployment or the computer player's site
      gives it one, as in the game.
- [x] **A2 The players and their commands** (4.5; done with the network game, update 280: docs/NETWORK.md Phase 1): the local, computer and network player objects; the command
      records (0x4460A0); the commands the world handles one queue pass later (0x95, 0x419A24; was 3.7).
      In a one-player game these change nothing that is seen (the engine's orders go straight to what they
      order), so this is done with the network game, A9, which is what needs it.
- [x] **A3 The wait cursor** (closed, 190). The busy object (0x40E680) sets cursor 13 round a save (0x4042D0),
      a load (0x408B70) and the war map's reading (0x418500), and nothing is drawn in between by the game's
      own thread; it shows only because the window's thread draws the cursor when the mouse moves
      (0x42D0FC) while the game's is busy for seconds. The engine does each inside one frame, so there is no
      moment to show it in. The cursor's animation is in (177).
- [x] **A4 Stage 3's last boxes** (closed, 190). 3.2: the context buttons, Suspend / Resume and
      CommandCentreBuilt were found in or not the game's in 153 to 156; "construction's remaining fields" is
      A1's, done. 3.5: the popup's Information item and page (156, with its speech 176), the items on a unit
      in transit (157), the tool tips (154, 155). Nothing is left under either.
- [ ] **A5 Deployment's leftovers** (1.2): London's deployment spot (the lorries at ring 95's 288 degree spot in
      the original, 72 in the engine); the update order of the start lists. *Needs the owner's frame* (below).
      **The owner's long-noted bug, kept prominent** (FINAL.md, HANDOFF.md): a new Human campaign's lorries start
      south of Big Ben in the engine, north-east of it in the original. **Narrowed in update 341** by the deployment
      trace (`WOWENGINE_DEPLOY_TRACE=2`, the configuration tests' parity case): on ring 95 the engine refuses 0, 144
      and 216 degrees for the ground (the river), as the original must, so **the original refuses exactly one spot
      the engine takes: 72 degrees**, and the only thing near it is Westminster Bridge's last segment (type 462,
      radius 48, at 4407,2978), which misses the block's fourth lorry by 3 (65 against 62, update 144). So the
      cause is one check: the segment a little wider or placed a little nearer in the original, or the distance
      measured a little shorter. In a London skirmish (a fortress, ring 145) the same segment does refuse 72 and the
      lorries take 288, the original's side. Ruled out: the angles running the other way
      (`WOWENGINE_DEPLOY_ANGLES=reverse` puts London's block exactly on the original's 4331,2789 but moves
      Southampton's, sector 28, off the owner's frame, which the forward order matches).
      **Round 357: the owner's new frame** (a new Human campaign's London in the original, night): the lorries
      stand beside Big Ben on its north-east, their headlights on its face, so the 288 degree spot is settled as
      the original's on the discs' start files (not a saved state). The whole path read again against the listing,
      each the same as the engine's: the spot's search (0x4222C0: k = ftol(sqrt(n) + 0.5), the area e rounded
      ((span << 16) + cell / 2) / cell, the spot's vertex not rounded, the rings ftol(span x 0.7075) apart, each
      angle's point ftol(cos x r + cx)), the block's places (size + spot - span, 2 x size apart, each member asked
      with the reach = its +0x46), the bucket search (0x47FE10 -> 0x47FD40: the octagonal distance
      dx + dy - min / 2 against the object's +0xAC + the reach), and +0xAC (set only by the base constructor
      0x47D7A2 from the table's +0x44, by 0x47EC29 for IOB models, and by 0x48839E for another class), the
      table's +0x44 being record 30 scaled (0x438159: 48 for the segment type 462). So the 3 units are not in the
      check's arithmetic: what remains is what the grid holds when the lorries look (an object started before them
      near the 72 degree spot, the start lists' order, A5's other half) or the segment's point as the original
      keeps it at that moment (`Bridge::SegmentAt` puts it at the segment's middle, from 0x497900). Either needs
      the original running (a debugger's look at the grid during 0x4222C0), not more reading.
- [ ] **A6 The provisional renderers** (2.9): the WOF triangle filler, the blitter modes, the bm shade group's
      other slots. The owner's frames match closely, so each waits for a frame that shows a difference.
- [ ] **A7 Combat checked by eye** (5.2, 5.3): quiet kills, damage rounding, the firer's sparing, retaliation,
      deaths, the pod's landing, the forfeit's return; Force Fire and the specials ending after one shot (173).
      A standing item: the owner's reports from play have found more than reading has.
- [x] **A8 The developers' switches, for the record** (4.8, 4.9; closed, 228). Charlie (190); Mat as a setting
      and the cheat, on the war map (190) and in battle (228: the other side's units picked one at a time, the
      reinforcement points with no battle on); Mat's time of day (179); Edit functionality's war map half
      (190); Dave as lines in the log (228). Not built, with the reasons in ODDITIES.md: Edit functionality's
      battle half (it only serves the editor), the loose-sound flag (with D1).
- [x] **A9 The network game** (4.7; in, updates 279-301: docs/NETWORK.md, README-MULTIPLAYER.txt; what play turns up is in TESTING.md), last of the original (planned in update 277: docs/NETWORK.md, with what the
      original does in docs/network/; A2 is its Phase 1): the menus' lists, the lockstep packets. The owner's
      reading of what the network build needs: its timer out, network play itself, the start files not saved
      over (already so). In the long run (the owner, update 238) network play is another entry in the menus,
      not something the game has to be started with the network version enabled for (MODERN.md "Game modes").
- [~] **A10 Building on the battle map** (found missing in update 238, the owner's report; built in 239,
      BATTLEMAP.md "Building on the battle map"). In: Build / Suspend / Resume in the battle popup (0x47E1E0);
      the Build List opened in battle mode, its constructions placed with the footprint tool (green / red, the
      ground's outline) or the fence tool (two presses); the construction made at once where it was put,
      unfinished with its markers, growing with the war map's clock; cancelling from the queue kills it; the war
      map's Build List cancel-only for a constructor vehicle (0x494); fences laid as their line of posts (243);
      vehicles ordered from the battle map finished on the war map as in the original (the clock doesn't run
      with a battle on, so they're always finished there and deployed with the sector's units next time; 251
      corrected 243's note of a "(0, 0)" difference, which can't happen); Force Fire's armed test fixed (240). Everything the original does here is in;
      what's left is checking it against the original and in play:
      - *provisional, wants a frame of the original*: the placement outline and the fences' wires drawn over the
        land's objects, where the game puts each piece in the view's list at its own depth; the posts' heading
        (not set); the plasma fence's fourth wire (not read);
      - traced (update 307): whether the popup's Build is offered (0x43D010, one side's unit and construction
        lists both empty) is asked of the battle's objects, which are those lists in a battle (a unit's war map
        object goes as it dies);
      - fixed (update 307): a construction cancelled from the Build List on a match's look at a sector went on
        counting (TESTING.md);
      - *not looked at*: the Build List and the information page on a large battle view (above 640 x 480);
      - *in play* (TESTING.md): each kind of building, turret, mine and fence placed and finished; the specials
        each seen working with enemies present (they're in the popup and fire through the guns' modes; begun
        in 245).
### B. Modern fixes (Stage 6.1 to 6.6; on by default, each marked MODERN FIX)

- [x] **B1** (191) The two sound fixes marked where they are (the sliders saved; Master reaching the music);
      Ambient and Speech were already saved as the menu closes.
- [x] **B2** (191) The music toggle acts at once.
- [x] **B3** (191) Display Settings without the colour radios and the lights toggle; the lights always on.
      `[Modern]` "Original Display Settings" = 1 gives the original's menu.
- [x] **B4** (192) The first start takes the desktop's resolution, by the rule agreed with the owner
      (MODERN.md "Resolution").
- [x] **B5** The resolution applied (6.5), in three steps:
      - [x] (a, 192) the picture is the view size; the menus and the other 640 x 480 screens are centred in it
        over the backgrounds made for the size, never scaled; the slider acts at once; the picture is scaled
        to the screen with its shape kept;
      - [x] (b, 193-194) the maps' views at the view size: the war map's (its view, edge scrolling, panels'
        and mini-map's anchors, its background chosen by the view's width) and the battle map's (the view,
        scroll and zoom limits, edge scrolling, the minimap, popups, the end box, the group icons, the sound's
        listener and borders, 0x464B10); the menus over both centred. Not looked at yet: the Build List and
        the information page on a large battle view;
      - [x] (c, 195) the briefing, debriefing, research and CD player drawn at the top left of a large
        view, where their large backgrounds have the original picture's frames; the movies stay 640 x 480,
        scaled up to fill the screen. Putting `dat/extra` and `dat/warmap` in the game's `DAT` is with D2.
- [x] Already in: the start files never saved over (160); upgraded buildings fight as their level (186).

### C. Modern options (Stage 6.7, 6.8)

- [x] **C1** (196) A Modern Options menu (from Game Options and the war map's Campaign Options), holding what is
      in already: upgraded buildings in battle, sticky popup menus, the war map status strip, the original
      Display Settings, playing in a window, stretching the picture, the system pointer, the CD player's music
      carrying on. What follows is added to it.
- [x] **C2** (197) Playback recordings started and stopped from the Modern Options menu ("Record input", "Play a
      recording"; Escape ends a playback). Not tried by hand yet.
- [x] **C3** (198) Group keys (Ctrl + digit keeps, the digit brings back, again looks at them) and Shift adding to
      the selection in battle, `[Modern]` "Selection keys", on unless turned off.
- [x] **C6** (200) More save slots: the Load and Save menus turn pages of five, up to slot 999 (the owner's
      idea, update 199). `[Modern]` "More save slots", on unless turned off.
- [~] **C4** The battle's zoom (202) and the HUD scale (205 the battle's panels, 207 the war map's) are in:
      `+` / `-` or the wheel, `R` to put it back, zoom the land only; the panels of both maps go by the "HUD
      scale" slider in Modern Options. The window keeps its size (208). Key bindings in `[Keys]` (209). Done but for
      what the testers say about the zoomed brackets.
- [x] **C5** The log kept for players' reports (CRASH and STALL lines; the run before's kept as
      WoWEngine.previous.log, 199).
- [x] **C7** (212) Discord rich presence, as WoWRevived's. The DLL and its licence are in `resources` and go beside
      the programs in a build and a release (217). The owner has it working (218).
- [x] **C9** (231) Enhanced assets taken at once, without a restart (the owner's idea, 230; MODERN.md
      "Enhanced assets").
- [x] **C10** (231) A menu scale, a slider of its own (the owner's idea, 230; MODERN.md "Menu scale"); its top end
      the view size's largest (233).
- [x] **C11** (232) The maps' tool tips at the HUD scale (the owner, 231; MODERN.md "Battle zoom and HUD scale").
- [x] **D5** (219, 220) WoWRevived's updated TEXT.ojd for the install's language copied in as the game's by
      WoWLauncher (the five files in `resources`).
- [x] **C8** (226) The engine's own captions and tool tips (the Modern Options menu, the save menus' page rows)
      are TEXT.ojd strings, ids 1400 to 1437, in the five languages (`core/EngineText.h`); WoWLauncher appends
      the install's language's to its TEXT.ojd, and the engine falls back to its built-in English. The French,
      German, Italian and Spanish are the engine's own and want a native speaker's eye.

### D. Files and assets (Stage 6.9, 6.11)

- [x] **D1** Loose files: DAT and MAPS are overridable, from the game's folder and from the engine's own `dat` /
      `maps` (209); the sounds since 247 (SFX and VOX, WAV or .snd, `[Sound]` Search Libraries First: MODERN.md
      "Loose sound files"). Modern formats: PNG (240, 246), WAV (247), OGG and unit models (248).
- [x] **D2** The data folder layout (209): the engine's `dat` and `maps` are used where they lie and go into a
      release's DAT and MAPS; `dat/extra/<res>` by view size, `dat/warmap` by the view's width. The owner's
      fixed files in them (the Cotton Factory's smokestacks, the Airship model's name, sector 22's hole, the
      restored sprite pixels) are WoWRevived's, tested there at length, and are taken as right (the owner, 226).
- [x] **D3** (225) Enhanced Assets as an option: `dat/extra/HD` read in place of the game's sprites of the same
      names, `[Modern]` "Enhanced assets", off unless turned on. WoWRevived's Larger Minimaps is not wanted
      (the owner, 226: the HUD scale does its job); `dat/extra/UNITS`, which went with it, is unused.
- [x] **D4** (closed, 225) The credits' hidden screen. It is the last 480 rows of credits.spr and is only ever
      reached with the `englishrose` cheat, as in the game (the scroll's two ends are worked out from the
      picture's height: 960 rows from the bottom, or 480 with the cheat). Nothing to build: a credits picture
      edited later (WoWRevived / Thor110, Opus 5.5, Fable 5.2 to be added by the owner) works the same as long
      as the team's screen stays its last 480 rows and the new lines go above it.

- [~] **D5** Overrides in common formats (the owner, updates 237-249). In: the battle map's model textures from a
      texture pack of PNGs (240; docs/TEXTURES.md), at 2, 4 or 8 times the size (242); any `.spr`'s frames as PNGs,
      kept in full colour (246; docs/OVERRIDE.md); sounds as WAV (247) and OGG (248); units' models from OBJ, glTF
      and GLB (248; docs/MODELS.md); the players' guides shipped as README-*.txt (247); the `.mp4` movies on Linux
      and macOS through ffmpeg (249). Buildings stay as they are (pictures, not models; the owner, 248). Left:
      AVFoundation for Macs without ffmpeg; full-colour model textures lit by the engine; removing the `.smk`s
      where the `.mp4` is checked playable (later, the owner).

### E. Content the game names and never offers (after everything regular works)

- [ ] **E1 Matter Transfer Station** (Martian, type 122: model, counter, sound, spoken page, research strings; no
      builder; "Unused" for its research-done line). First: is it in the research tree's data, does any code
      name it. Then builders behind an option, and an effect on the economy designed with the owner.
- [ ] **E2 Railway Platform** (Human, type 59: a name, a counter frame, a page's text). Needs a model made;
      behind a testing option until then.

### F. Modes and tools (Stage 6.10)

- [~] **F1** Campaign extras: the civil wars (Human against Human, Martian against Martian; designed with the owner
      and built in 236, MODERN.md "The civil wars"): (a) side and faction told apart, the regular game unchanged;
      (b) the other side's units' colours on the battle map; (c) the starts, made from the side's own start file
      (a first draft: to be evened out with the owner); (d) the computer player on its own faction, no pods; (e) the
      main menu's entries, the debriefing's texts, the engine's save form with its tag and file names; (f) 237:
      a unit table per side (the other side's armour from the Enemy modifiers), the start layout read from
      dat\CivilWar.txt, no ending movies; (g) 246-247: custom campaigns (docs/CUSTOM.md: a text file each in the
      main folder's Campaigns, Custom.nnn saves). Left: the balance (the owner trials layouts with the file), the
      voice lines that name the other faction, `add` / `remove` lines for CivilWar.txt and custom campaigns, the
      list in MODERN.md. Then network play (A9) on the same ground. Also: auto-resolving a battle (in, 270).
- [~] **F2** Level editor; war map creator and new campaigns; save editor. (The editor and save editor are in,
      update 310, I8; random campaigns, 309; the level editor and war map creator are left. The owner, after 318: an
      editor is a view of the game's state space, so one editor could write a map for every engine and version that
      can hold it, the original's among them; Alien Trilogy's cell-based levels are the first case, Potentia IDEAS
      19.283.)

### H. The owner's later ideas (updates 245-249; all in, each behind its option)

- [x] **H1** (246) Modern Gameplay menu: Upgraded buildings in battle, **Unlimited building**, **Full control on
      bridges** (249: also new orders; `[Modern]` "Bridge control"), **Bridges stay broken** (249: kept beside the
      save, rebuilt by idle construction vehicles).
- [x] **H2** (246-247) Custom campaigns (F1 g).
- [x] **H3** (248) The documented WoWRevived.ini: every setting's description and default, IniStore and the
      launcher's GameSettings.cs keeping comments; WoWRevived.default.ini shipped.
- [x] **H4** (248) WoWViewer's sound export at SFX.ojd's rates and channels (not built here: Windows).
- [ ] **H5** Left of the owner's ideas, noted in MODERN.md: separate war map counters for a civil war's other side
      (not needed, the owner, 246); bridges rebuilt during a battle as well as between them.

### I. Skirmishes and seeds (update 309, docs/SKIRMISH.md)

- [x] **I1** The lens: the battle's inputs from the war map and what it gives back, as one table (BATTLEMAP.md);
      0x43D4F0 / 0x4411B0 / 0x440EA0 traced (a construction made outside a battle goes on its faction's first free
      site); units per object any number (up to 256 tried).
- [x] **I2** Seeds and settings (`core/Skirmish`): each setting fixed or drawn from its own stream; codes; the
      settings' line; the game's random numbers from the seed. Tests.
- [x] **I3** One battle: the base on the sector's site plan, both forces, research, the hour; the result; the history.
- [x] **I4** Random campaigns: 30 sectors from the seed's balance, saved as any campaign.
- [x] **I5** Records and replays of a battle skirmish; the battle checksums in the log (`WOWENGINE_BATTLE_CHECKSUMS`).
- [x] **I8** (310) The editor: both sides of a single-player game, hotseat or with the computer, H in the editor only;
      the save editor (multiplayer saves while not played); the rules fingerprint beside saves and in records; each
      side's research by side (a civil war match fault put right).
- [ ] **I6** Network skirmishes; civil war pairings; boats; war map records (SKIRMISH.md "Still to do").
- [ ] **I9** (after this round, the owner's idea) A keyboard shortcuts screen: every key of both maps changeable
      in a menu, laid out by the Modern pages' rules and the resolution and HUD scale limits (the HUD never scaled
      past what the resolution allows, so at 640 x 480 it stays as it is), locked only during live play; then the
      same "change anything from anywhere, unless you shouldn't" for the other settings, tied to the rules
      fingerprint.
- [ ] **I10** (the owner, after 311: the colour dimension) Each side's colours free to set: today the other side
      of a civil war is its shade tables turned 150 degrees (`BattleMap::OtherSideHue`, `ShadeTable::HueRotated`, a
      constant). First step: that turn, and one for the player's side, as settings (`[Modern]`) and as keys of a
      custom campaign, so any colours go to either side, in any war; then the war map's side colours from the same
      keys, and glows or shade changes as further palette and shade table rules. Kept in the rules fingerprint.
      (Update 329, the owner: the multiplayer colour glow picker is **not built yet**; the one colour rule is still
      the 150 degree turn. The picker is to work through the game's own shade tables and palettes, take colours from
      texture packs, and reach wider palettes, with their values converted, for displays that show more colours.)
      (Update 331: the first step built: `[Colours] "Hue Humans"`, `"Hue Martians"` and `"Hue civil war other side"`
      (150, as before) turn each side's battle map colours; only the look, so not in the rules fingerprint. The
      owner's design for the picker: for custom campaigns and online play, every kind of side there is (the Humans,
      the Martians, and each civil war's two sides), its panel made from the war map's minimap panel, the Human one
      in a Human game and the Martian in a Martian one; a menu finished to the menus' specs, its heading at the top.
      Or (the owner, the same day) a central section for the player's own settings, on the CD player's background
      or the research screen's, whichever suits the side (the H switch's side in the editor): what makes most sense
      once it's tried. The same picker suits ALTEngine's multiplayer profiles (its Notes/game-hooks.md).)
      (Update 332: **the picker built**, frontend/Colours.cpp: Game Options and the war map's menu, Colours; a slider
      for each kind of side, 15 degrees a step, with four of that side's colours shown as they'll look; "The original
      colours" puts them back; a battle under way takes them at once. A menu in the game's own look for now; the
      minimap panel's or the research screen's look, the war map's colours and texture packs' are its next steps.)
      (Update 336: **each game's own colours**: in a single-player game the picker sets that game's colours, kept in
      `<save>.colours` beside its saves; a custom campaign's start from its file's keys; from the main menu it sets the
      player's own for every game. **Random colours** draws each side's turn. The owner's further ideas: colour
      presets and ranges (as Potentia's menus keep theirs), random colours in skirmishes' Random, and a depth of
      detail for the AI to pick colours by.)
- [ ] **I11** (the owner, after 311: version manifests) A version of the settings line, the record and the hooks
      that says how many bytes each count takes, so a version 2 can carry more than 256 units to an object (the save's
      own BMOL count is already 32 bits; the 256 is only the skirmish setting's), and so on for map sizes and the
      rest; a game asked for more than its version can hold refuses it as gracefully as it can, and says so.
- [ ] **I12** (the owner, after 311) The manuals in the game: the three PDF manuals the installer copies
      (`wotw-man-*-v1.pdf`, English, French, Italian) readable from the menus, as pages; later, the box, the discs and
      the machines it ran on as models to look at (Potentia's Sieve, "Every view a lens"). (The owner, update 336:
      a help system that opens the docs and readmes from the game, a PDF reader for the manuals if it can be done,
      and in time a 3D model of the big box, the jewel cases or a cassette to look at.)
- [ ] **I13** (update 324: the AI is WoWEngine's own and needs no Sieve; HANDOFF.md "Sieve is optional") (the owner, after 312; after 316: a series of Sieve AIs, scaled through the AI dimensions, Potentia
      IDEAS 19.278) A modern AI option: a computer player trained, stored and published through the
      seeds and records (SKIRMISH.md, HOOKS.md): skirmishes as its games, records as what it learns from, the rules
      fingerprint saying what it was trained under; the original's AI stays the default (`[Modern]` would choose).
      The same for ALTEngine. Agents already play the game headless (PLAYTEST.md), which is where it starts.
- [ ] **I14** (the owner) Scaling every way: resolution and frame rate from the largest screens down to the fewest
      lines drawn (as the vector consoles of the early 1980s drew them: which one the owner means isn't settled),
      and player counts, map sizes and networking likewise, across WoWEngine, ALTEngine and Sieve, each a range in
      a state space rather than a fixed number (I11's version manifests say how far each reaches).
- [ ] **I15** (the owner) Sieving bugs as a layer of the game: a menu over the records and checksums (SKIRMISH.md
      "Sieving out bugs") to replay a record, find the first tick that differs, keep it as a test, and from bugs to
      features: the same records showing what a change does to play.
- [ ] **I16** (the owner, after 314) Trimming every padding byte: the saves' and archives' padding maps (HOOKS.md),
      the engine reading the trimmed forms directly, and finding out what the original game accepts (untried: it
      reads its tables by fixed sizes). The same for every game, and in the long run across systems: 32 to 64 bit,
      and digital to analog (oscilloscope Pong at one end) as designs in the state space.
- [ ] **I17** (update 326: a first step, *walk about*, docs/WALKABOUT.md: the battle paused and walked in first person, the objects as cut-outs) (the owner) Rotation: the battle map is 2.5D (models seen from one angle, buildings pre-rendered);
      the idea is to use the models' unused BSP data, their triangles and mirroring to let the view turn; and sprite
      generation at any scale for modding (a Doom-like sprite set as the example). Two Modern Gameplay options (the
      owner, after 316), each with its parameters:
      - *Top-down rotation*: the view turned all the way round, a degree at a time, with its own controls (the
        models turn as they are; the pre-rendered buildings and scenery need views from other angles: mirrored,
        rebuilt from the models' data, or generated);
      - *First person*: the view down among the units in the Doom manner, "with some trickery and testing", as other
        games and AI projects have done with sprites made for other systems.
      Every option, retro or modern (controls, rendering, art styles, mods), as one graph of nodes (Potentia IDEAS
      19.279).
- [ ] **I18** (the owner) Leaderboards across the seeds: a skirmish's seed, rules fingerprint and result as an entry,
      comparable wherever the same seed and rules were played; in time across every game that joins the sieve, and
      kept in Sieve's infinite RAID (whether it can be turned on for this is a question for Potentia).
- [x] **I19** (316) The four after 315: the version manifest a file (`--hooks`, `--check-manifest`), the save check
      (`--check-save`), padding maps and the canonical export, seed sweeps (`tools/seed_sweep.py`); HOOKS.md steps 3-5.
- [ ] **I20** (the owner, after 315) The briefings, the descriptions and the movies (intros and outros) scaled with
      the resolution, and addressed as dimensions too: each movie's frames and lines as a range, down to interlacing
      and the analog or digital limits of a picture (a note for the dimensional potential, not a plan).
- [ ] **I21** (the owner: the next round, after this one) Look everything over: a review of updates 309-316 and their
      systems (skirmishes, the editor, records and replays, the hooks' commands), and the owner's tests of them in
      play (TESTING.md). Then link the three games through one Sieve program that finds each installed game, starts
      its engine, and reads its hooks (the manifest, the save check, records), from installing a game to reading the
      original's files; and the owner's "mad series of ratios": the original's files read against the code
      rebuilt, decompilation in play against static decompilation, the open-source rebuild against the commercial
      original, each a dimension to measure. Potentia's Sieve/engine/hooks.md keeps the shared order.
- [ ] **I22** (the owner, after 316) Menus split and ordered as each player prefers, reorderable by a word to a
      trained AI: a menu's order as one more setting (Potentia IDEAS 19.277); and Sieve's pages as a game's content
      (campaign text, TEXT.ojd strings, sound libraries: IDEAS 19.276).
- [ ] **I23** (the owner) Rounds of waves: multi-wave, multi-agent testing and sieving of the engine, then of Sieve
      and ALTEngine (docs/WAVES.md); the next round starts here, with I21's look over everything.
- [ ] **I24** (the owner, after 317) Every editor, control, option, save and store catalogued as a dimension, named by
      the manifest (docs/STATESPACE.md is the first inventory); and pre-rendering at the finest, scaled down to the
      plainest platform, through the same file formats and dimensions (Potentia IDEAS 19.281-19.282).
- [ ] **I25** (the owner, after 319) The editing suite: the colour picker (I10), placing and removing any unit on
      either side in the editor, making a custom campaign from the menus, a map's objects edited, all checked by the
      save check and the manifest (SIEVE-PROJECTS.md "The editing suite"); and crossovers with ALTEngine: an automated
      harness mapping one game's systems onto the other's (first person here, a strategy view of its levels there),
      every game held in its bounds like a shell (Potentia IDEAS 19.284-19.286).
- [ ] **I26** (the owner, round 321) Developer options as personal options: an overlay (or the editor grown) in which a
      player picks up, places, transforms and rebuilds any element of the game (units, buildings, scenery, the land,
      the menus), built on the editor and the creative mode (I25); and the version lattice: each update's number in
      the manifest and the shared log (SIEVE-UPDATES.md), so saves and builds are traced across versions.
- [ ] **I29** (the owner, update 329) Limits as a slider: the build limits (OBJ.ojd's per-sector counts, the turrets'
      and the rest) from the original's and the recommended values up through larger ones toward none, with the
      original the default and the higher settings marked not advised; the launchers correct a save or setting that a
      chosen game can't take (docs/SAVES.md). The same for a save's version: WoWEngine's save form can be raised past
      the original's (more units and buildings), never by default, and the cheats, options, modes and their menus
      held to what each setting can carry, so no combination breaks the game; what slips through is caught by the
      records and sweeps. (Update 330: skirmishes past six units to an object now ask first, the original's
      numbers advised. The owner's further idea: limits past the original's saves, more than 256 units or
      buildings, locked behind a warning, and a map at twice the scale with the units as they are, as another test
      platform for the engine's state space. (Update 338: the counts' widths, a byte to two bytes and on, as I11's
      manifest names them, are where such a scale-up is said; the "overkill" scales kept as notes, the original's
      always the default.) And (update 331) all of it behind a **Depth** menu of its own in Modern
      Gameplay: the sliders, levels, scales and resolutions of the deeper settings (map scale, unit scale, limits,
      save version), each able to come in as a mod.)
- [ ] **I34** (the owner, update 330) Saves chained: a series of saves strung together as deltas (as a version history
      keeps changes), and between two saves the moves that were, or could have been, made, found to some depth. In
      WoWEngine the record already keeps the moves (one state, three forms: SKIRMISH.md), so the chain is a counter
      the engine can keep itself; finding the moves between two saves without a record is the deeper part.
- [ ] **I35** (the owner, update 330) Scaling the pictures without limit: the game's pictures rebuilt at any
      resolution by working back from the projection (walk about's trick is a first step: WALKABOUT.md), with work by
      hand where the gaps need it; and both the original game and WoWEngine installed in one folder safely, the
      launchers keeping each to what it can load (SAVES.md).
- [ ] **I30** (the owner, update 329) Save scanning and correction as an option (on or off): saves scanned as they
      load and, where a fault of the original's save structure is found (one is suspected, not yet confirmed), put
      right, with the change said.
- [ ] **I31** (the owner, update 329) The AI's difficulty: a Modern slider, Easy, Medium and Hard, each a trained model
      (FINAL.md stage 4), and a Difficulties folder from which more can be added; the original's AI stays the
      default.
- [ ] **I32** (the owner, update 329) Formations and build presets: units' formations and patterns as settings, and
      preset build orders from factories (a sideways strip beside the Build List: preset groups, the first to the
      last, kept as states the original's game holds, and scaled for the engine's), keeping to what the original's
      maps and unit counts hold.
- [ ] **I33** (the owner, update 329) Releases made by the builds: the workflow's artifacts gathered and a release
      made when one is asked for (for every platform and architecture), and the launchers' automatic update: files
      checked, saves checked, the region and language switched, the enhancements, mods and texture packs reached from
      them; in time menus that are settings, made to look and work as the original's. (The owner still makes the
      releases by hand for now.)
- [ ] **I38** (the owner, update 333) A save's scale in its header: an expanded form (past the original's numbers)
      names its scale in the engine's header, so every reader knows what it holds and keeps it safe (SAVES.md
      "When a new form comes"). The original's form stays the default; there is little need to go past its scale.
- [ ] **I39** (the owner, update 333) A testing platform of its own: the original game, WoWRevived (the patched
      original) and WoWEngine installed side by side, run in windows by a script, the same play given to each and
      their pictures and films compared, original against new; on Linux and macOS through a plug-in (a Windows layer
      such as Wine for the original's executable), or a hook left for one; plug-ins and modules generally.
- [ ] **I40** (the owner, update 333) Languages: the engine's own text is in five languages (core/EngineText.h) beside
      the game's TEXT.ojd; the layers to add any language, real or generated, a file each, so every string of the
      game and the engine can be translated and chosen (PLAN I7's translations, made a layer).
- [ ] **I41** (the owner, update 337) Campaigns' versions: room for custom campaigns' authors to send updates (the
      Discord, or the launcher one day), every version kept with the changes between them, any version fetched and
      tried from the launcher, saves kept with the version they were made in (CUSTOM.md).
- [ ] **I44** (the owner, round 341) A group's specials shared: when a selected group holds one unit that can do a
      special (a factory's, a handling machine's, a construction's), the group's orders offer it as if the group
      could, and that one unit is sent to do it while the rest carry on; the skirmish's own specials offered the same
      way. And in first person (WALKABOUT.md's steps 2-3, I17): a unit taken in hand with its own controls (aim, fire),
      the order panel shown large over the view (as the Martians' eye or the map), the pointer's right click giving
      the group's orders.
- [ ] **I45** (the owner, round 342) Matches of many sides, and how they look: skirmishes from one against one up to
      four against four and on, on the battle map alone or the war map, up to 30 on each (on the battle map single
      or paired units a side, to keep it safe); a battle-map-only skirmish needs no save at all, so it touches no save
      format. A host with, say, two players and 28 bots, the rules and research agreed as one ruleset for both maps.
      The look: every side its own colour (red, green, orange, blue, purple and on), or all 30 alike, or a grey or
      black "dark" look; all Humans, all Martians or mixed. Each match's record names what it was played with (the
      factions, the mods, the files it asked for, the colours) and says where it fell back to the base files or
      colours because something wasn't there.
- [ ] **I46** (the owner, round 342) A new kind of setting: named presets on a slider. A row whose steps are named
      combinations (research presets such as "early", "mid", "late", each setting many values at once), stepped like a
      slider and opened by a double click to show and change what each preset sets; for Modern Gameplay and for the
      single player to multiplayer settings alike.
- [ ] **I47** (the owner, update 341) Colours as every player's own, for every kind of game. Any colour, flowing
      freely (update 341: the picker turns a degree at a time); none, the original colours, as a plain preset; the
      same colours as anyone else without being their ally (a look, never a side); "Every side alike" (update 341) the
      first preset of that kind. A lobby's default each player a random colour; each player able to keep a colour, or
      a rule for choosing one, for any setup or configuration (by faction, by mode, by number of sides, a civil war,
      a crossover), almost a small language of colour preferences kept in the ini like any other preference. Not all
      written at once: each one kept as it's met, so the catalogue grows from play (the saves', records' and players'
      state space) rather than being listed ahead. The general rule beside it: every setting freely controllable
      where it can be, and where it can't yet, look for a way to make it so.
- [ ] **I48** (the owner, update 341) The trailer's colour blend: from a record, a battle of a minute or so (two
      Martian sides, two Human, both, or a crossover) played back while the colours turn from white to black through
      every colour (the picker's turn changed a little each frame; the record keeps play the same whatever the
      look), then shots showing a player with no colours of their own (the original's), and two players with the
      same colours who aren't allied (MODES.md "Filming", TRAILER.md).
- [ ] **I49** (the owner, update 341) Time control. A server's host could have complete control of time (the speed
      of the war map and the battles, for both); first, for the fun of it, the host's control of the battle map's
      speed, which also serves as a gauge for moving from 30 updates a second to 60 and beyond (what changes, what
      holds, each finding catalogued). The rules' tick stays the record's (`tick-hz` in every record already names
      it), so a record made at one rate says which it was.
- [ ] **I50** (the owner, update 342) Menus as categories. The computer player is the first: the original's at the
      bottom of the scale and every modern variant after it, as a toggle and a slider, in a menu of its own under
      Modern Gameplay (done, update 342). The rule beside it: every menu has to fit and scale with the interface at
      every supported resolution, so as options grow they go into categories and sub-categories rather than longer
      menus (Easy, Medium and Hard as named steps when the trained models come, I31, I46).
- [ ] **I51** (the owner, update 342) Presets and defaults as a series. A reset to the default settings wherever
      settings are set (the first: Modern Gameplay's **The default settings**, update 342: its rows and the computer
      player back to the settings table's defaults; the colours' **The original colours** is the same kind), and a
      series of named presets beside it (the original game, the defaults, WoWEngine's recommended, the player's own
      saved ones), growing into I46's preset sliders; a full reset of every setting kept behind a question, since it
      reaches the screen and sound too.
- [ ] **I36** (the owner, update 332) Up to 30 players, one to a sector ("ultimate WoWEngine risk"): the network game
      grown from two to as many as the war map has sectors, each a side of its own; every player's units and
      characters recordable, so a game's playthrough is its record. (Update 333: and joining a game at random, as
      well as by address, the local network's search or the relay's code, the ways there are now.) (Update 339, the
      owner: up to 30 sides need up to 30 colours, beside the classic red and green (orange and blue the first),
      each a choice of the colour picker's kind (I10); a lobby that grows with its players; handicaps, agreed for a
      group or set for each player, as plain choices that go into the match's settings, its seed and its record; and
      what the war map shows (WARMAP.md's ownership colours) made ready for more than two sides.) (Round 341, the
      owner: bots filling any sector's place a player doesn't take; and with all 30 sectors taken, handicaps that
      apply to buildings and starting units alone.) (Update 342, the owner: "30 players wouldn't be able to all win but maybe they could join
      forces or refuse, like the save system allows for": alliances offered, accepted or refused in play, kept in the
      save as sides already are, so a game of many sides can end with an alliance winning together; colours stay a
      look and never make an alliance, I47.) (Round 360, the owner: "could it not work easily with 28 bots and 2
      players? or have 30 players be at a steady progressing time? or an option for a constant time game through
      relay": a match's clock that runs on at a set pace whoever is busy, the host's or the relay's, as a fourth
      Speed control beside Original, Host, Either and Agreed; the first step toward many sides being two players and
      bots holding the other sectors' sides.) (Round 361: Constant speed done, NETWORK.md; the look previewed,
      `--sides-preview`. The battle map and war map cycle with many players: a battle run on every machine in the
      lockstep while the players not in it go on on the war map, the battle's players alone on its map, as the
      engine already runs battles headless for the arena; the clock constant, so no battle stops everyone.)
      (Round 362, the owner: real time as a toggle, battles as places that go on while the war map does; up to four
      sides on one battle map, entering a battle under way as reinforcements do; peace between players, so units may
      share or pass through a sector; a mark on a sector where a battle is on. And skirmishes online through the relay
      and direct, up to four. Each a new option, the defaults as now, and a skirmish's Random drawing them too.
      Order: battles in the background of a two-player match; joining a battle under way; the war map's mark; side
      numbers in place of "the player's or the computer's" on both maps; peace; three and four sides to a battle;
      network skirmishes of two, then four; then the war map's 30.)
      (Round 363, the task list after the colours' preview battle: C1 the Colours menu's model page (the Human Command
      Post 58 and construction vehicle 28, the Martian Communications Centre 120 and construction unit 89, rendered
      once in a hidden scene as the skirmish builds one, cut out from the ground as walk about does, and turned live
      per pixel with ShadeTable::HueTurned, the same as the battle's turned tables); M1 background battles in a
      two-player match; M2 joining a battle under way and the war map's mark; M3 side numbers on both maps; M4 peace
      and up to four sides to a battle; M5 network skirmishes, two then four; M6 single player with up to 29 bots,
      then 30 online.) (Round 364, the owner: "the whole 30 player thing can just be a one off option, not entirely
      recommended ... "Experimental:" in the game mode name": its menu entries named "Experimental: ...", off the
      regular paths, its defaults the game as now.) (Round 364: C1 done. M1 looked at: in a two-player match every battle has both
      players (NETWORK.md: no battle AI in a match, both sides' players), and a match runs one map at a time (its
      stages), so a battle in the background only means something once there are three or more sides: M1 goes with
      M3-M4. Next: M5's two-player network skirmish, then M2's war map mark.)
- [ ] **I42** (the owner, update 339) The war map's red-to-green as a slider: each sector's colour (WARMAP.md: the
      table's 63 and 64, each side's own) is a scale from one side's to the other's, like a health bar; in the
      editor and a skirmish's controls it could be set by dragging on the minimap's picture, a sector's hold or
      strength given by its shade. And so a control and a picture for every value the game keeps.
- [ ] **I43** (the owner, round 340) New factions, one day: everything about a side (its units' looks, models and
      textures, its arrows and markers, its colours, its backgrounds, its theme tracks and CD music, its sounds) can be
      recoloured or replaced already, so a new faction is in reach as a mod, a set of files beside the game's. An idea
      only: the factions stay the two (and the civil wars' sides) for now. The owner's example: the Martians' Human
      worshippers (whose opposite isn't settled). Handicaps (I36) would reach skirmishes too: "Risk for The War of the
      Worlds".
- [x] **I37** (the owner, update 332) One base difficulty for the original campaign and the game overall, easy to find
      (FINAL.md "Now, in order" 2). *Done in update 345*: [Modern] "Difficulty", -2 to 2, the original's in the middle,
      the first row under Modern Gameplay's switches; the computer's side's Enemy modifiers (the original's own
      difficulty knobs) scaled; skirmishes take it, their records carry it in the rules (MODERN.md "Difficulty").
- [ ] **I28** (update 323) The final task list: docs/FINAL.md orders everything open here and in TASKS.md into eight
      stages before the big handoff; work from it.
- [ ] **I27** (the owner, round 322) Releases: patch notes are made by every build now (`sieve_notes.py` at the top of
      the repository, the "Patch notes" step); next, heavy tests (waves, sweeps) run now and then, releases drawn from
      the builds' kept files with their notes, a release manifest naming every number, and the manuals and docs
      unpacked into the game's help pages and languages (Potentia IDEAS 19.290).
- [ ] **I7** Later (SKIRMISH.md "Later"): the editors as views of the seed system, translations, the auto-updater,
      the Sieve harness.

### G. Release

- [~] **G1** The Windows-only code built and tried on Windows: the owner builds and runs each update there. Not
      yet reported on: the crash filter and watchdog doing their job, the release script's DAT / MAPS (209),
      the window's kept size (208). Reported working by the owner (218): the `.mp4`s at their own size, the
      icon, Discord.
- [x] **G4** A trailer for the project (the owner, 199). Done (230, 231): the trailer, a Shorts version and the
      title cards (TRAILER.md, `tools/trailer`, the engine's footage recorded with `--frames`). Can be cut again
      when the engine changes.
- [x] **G2** (235) Unit tests for the decoders, the save's round trip and the war map's rules (`tests/`, 32 of
      them then, 66 at update 249 with the ini, the settings table, WAV / OGG, models, custom campaigns; `ctest`),
      run on Windows, Linux and macOS by a GitHub workflow on every push (README "GitHub").
- [x] **G3** (234) The release scripts tried from a clean checkout (README "Release"; the Linux programs now find
      SDL3 beside them); the docs brought level: TASKS.md's open boxes redrawn, WARMAP.md's and the README's
      road map brought up to date.

### Waiting on the owner

- Play-testing what TESTING.md lists (updates 240-249: the overrides and packs, the Modern Gameplay options,
  custom campaigns, the documented ini, the models, the movies through ffmpeg), and the C# changes built on
  Windows (WoWViewer's sounds, GameSettings.cs keeping the ini's comments).

- A frame of the original: a new Human campaign's first look at London, on the discs' start files, Enhanced
  Assets off (A5).
- The testers' word on the selection brackets scaling with the battle's zoom (C4).
- Tried by hand and reported: a recording made and played from the Modern Options menu (C2); the wheel's zoom;
  an engine save loaded in the original game.
- The 64-bit `discord-rpc.dll` (C7).
- A frame of the original with a building that was upgraded where it stood, on the battle map (confirms 185).
- A recording made at the keyboard with `--record` and played with `--playback` (183); whether ordinary input
  still feels right since it all goes that way now.
- An engine-written save loaded in the original (178).
- `WoWEngine.log` if the crash after a battle comes back (172, 175).
- Whether main.cpp builds on Windows (G1).

**The owner's saves** (update 178): 24 saves of the original's, early to end game, some hex-edited for larger
groups, are the test set for anything that reads or writes a save. In the scratchpad they are under `saves/`;
ask the owner for the folder again in a new session (`SaveGame.zip`). The check: load each, save it at once,
and compare with the original section by section.

**Open questions to keep track of** (each has its notes in PARITY.md; don't re-trace what is ruled out there)

- **A crash after coming back from a battle** (the owner, update 172: a Martian campaign, the war map shown, a
  stall, the window gone, nothing in the log). Not reproduced in updates 172 or 175: wins, losses, the forfeit,
  the player's objects losing some or all of their units, the clock left running across the battle, twelve
  whole games on different seeds, most of it under the address and undefined-behaviour checkers. What the
  owner's log does say: it ends at the war map's return with no line after it, so before the war map's music
  step (30 updates on) had started its track, and before any hour had passed. Everything that runs in that
  second runs here without fault, so it is likely something only Windows does (the audio device, the file
  calls). The log now names a fault (172) and a hang (175: a STALL line after 5 s with what the engine was
  doing), and the music file's reader can no longer loop on a bad chunk length. Wait for the next log.
  The owner tried again (update 176) and it didn't happen; they are keeping an eye out. The log's CRASH and
  STALL lines stay in for release, by the owner's wish, for players' reports.
- **London's deployment spot** (updates 143, 144; narrowed to one check in update 341, A5 above). The original puts the lorries at ring 95's 288 degree spot,
  the engine at its 72 degree one. N2 (148) didn't settle it: with the parts and segments in the grid the engine
  still takes the 72 degree spot. Worth a fresh frame from the owner on the discs' start files, a new Human
  campaign's first look at London: the Martian frame of the same day turned out to be of a saved state (update
  171), and this one may be too.
- **Lighting in London** (update 143): Big Ben and Parliament are brighter in the original because its lorries
  stand beside them with their headlights on; the engine's stand to the south. It goes with the deployment
  spot above, not a lighting fault (update 151).
- **The route save layout** against a real save of the original with units in transit (asked of the owner).

Ask the owner for a frame of the original whenever a change is visible: a fresh game, the battle opened,
nothing moved.


What is left, in stages, each stage a run of updates (a zip each). It gathers the open items of
[review/PARITY.md](review/PARITY.md) (Deferred), [TASKS.md](TASKS.md) (the `[ ]` and `[~]` items) and
[MODERN.md](MODERN.md), and the owner's notes of update 136. PARITY.md and TASKS.md stay the detailed lists; tick
the item there and here as each is done.

The rule is unchanged: the original's behaviour first, routine by routine, with its addresses. Stages 1 to 5 are
that work, and the owner's decision (after update 136) is that it all comes first: there is still a lot of it.
The last stage, Stage 6, is where the engine departs from the original on purpose: the *modern fixes* (the
original's own faults, which the owner already fixed in WoWRevived; on by default) and the modern options. Each
fix is to be marked `MODERN FIX` in the code and is listed in MODERN.md, so a later parity pass doesn't undo it.
Until Stage 6 the settings menus stay as they are; nothing there is to be changed early.

## Stage 1: the open parity items (done but for what's noted, updates 137-140)

Small and independent; most need one routine traced.

- [x] 1.0 Check the listing at WoWRevived's seven executable edits (the readme's list: the CD Player's check,
      the colour radios, the lights toggle, the .smk check, the winmm redirect, the resolution slider, the drag
      select border). `IDA-Output.txt` was made from `WoW_patched.exe`; where an edit is in it, the docs must
      describe the retail bytes, not the patched ones. The drag select border (640 to 2048) is the one that could
      have been ported as the original's.
      Do this first.
- [x] 1.1 Units on a route after a load (warmap 14; TASKS "Route progress"): the route's entry list reader (the
      route's +0x64 list, vt+8) traced to find each entry's +0x24 / +0x38 / +0x3C in the save, then saved and
      restored without planning again.
- [ ] 1.2 Deployment's leftovers (update 136's provisional points). Done in 137: what ActivateAll takes out again
      (scenery on scorched ground) and the grid 0x47FE10 searches (the scenery counts). Done in 140: a building's parts aren't in
      the grid. Done in 141: a bridge under a starting building goes too. Left:
      the start order kept for the update order (the world list is HUNI, HCON, HRES, AUNI, ACON, ARES). Done
      in 145: the order of the rand() calls inside one start. Open (PARITY.md, update 145): how the deployed
      units end up facing.
- [x] 1.3 Tree circles hit by weapons (S6's last open point).
- [x] 1.4 Muster's first step and the start order of 0x495740 (movement 20).
- [x] 1.5 The fog's timing by the global frame counter, dword_4D2558 (battle-setup 12).
- [x] 1.6 The end-of-battle counts' lists (battle-setup 18).
- [x] 1.7 The second target, +0xC8 / +0xCC (movement 19).
- [x] 1.8 The window's 32-pixel scroll border and the game's windowed flag, dword_4EA364 (battle-ui 9); the
      resolution itself is Stage 6.
- [x] 1.9 Front end: what 0x80CF answers per control; the CD Player's live time and starting track, and its
      +/- 5 s seek; Debriefing's delay from its second draw.
- [x] 1.10 The war map battle pulse's own draw counter (warmap 20).
- [x] 1.11 The latent data items (data 6, 8, 13).


## Stage 2: the battle map's missing pieces

- [x] 2.1 The route finder as a stateful object, its search spread over updates, a second group's held off 10
      updates (movement A3, 17).
- [x] 2.2 Bridges as objects that break; broken links; the ground under them redone (movement A5, 21).
- [x] 2.3 Footprints taken off and route nodes removed as objects go; crushing.
- [x] 2.4 The walker subclass: the leg animation's rate, footprints (0x48FDD0, 0x490070).
- [x] 2.5 Fliers and boats checked against their classes; the units' headlights; the scenery's and bridges' object
      scale.
- [x] 2.6 The group panel (0x483DF0 / 0x484120), the label on a unit gone under (font 0x6F, 0x4991D0), the
      combined panel (0x448500, PARITY battle-ui 7). The group keys and Shift-select aren't in the game. Left:
      cursor modes 2-7 where the game (not the editor) uses them.
- [x] 2.7 The zoomer and the battle-end box (both in). Reinforcements arriving mid-battle aren't a routine of
      the game's (update 151).
- [x] 2.8 The rest of the computer player in battle (0x80B1's threat seen, update 152; the rest was in).
- [ ] 2.9 Renderers still provisional: the WOF triangle filler, the blitter modes, the rest of the bm shade
      group's slots.
- [x] 2.10 Battle music (CD tracks 4 / 5).

## Stage 3: the war map's missing pieces

- [x] 3.1 Repair (Mobile Repair Vehicles, workshops), with the repair icon (update 153). Left: the power bar,
      what 0x8124 asks of a workshop, and a counter's pips.
- [x] 3.2 (closed, 190: see A4) Construction's remaining fields, CommandCentreBuilt, the context buttons (factory panel, Suspend /
      Resume, Retreat).
- [x] 3.3 The hourly step's fan-out, checked against 0x419E9D in update 165: the routes, the players, both
      sides' research, the pods, each sector and the resource warnings are all in, in that order. Damaged
      facilities: 155. (Work demand in the economy: not looked at again.)
- [x] 3.4 Several units sent as one route (update 166: one arrow, one interruption, one arrival); the world's
      0x802C when no routes are left has no handler (traced, nothing to do).
- [x] 3.5 (closed, 190: see A4) The popup as child windows; the sector's and objects' remaining items; the remaining tool tips.
- [x] 3.6 The battle report's own counters (update 167): 0x439C88 / 0x43A800 / 0x4212F0 traced; vehicles lost
      are every vehicle destroyed, and a destroyed vehicle leaves its war map object.
- [x] 3.7 (with A2 / A9, update 280) Commands one queue pass later (0x95) where the order matters: every order is a
      command, carried out at the start of the next update on every machine (NETWORK.md Phase 1).

## Stage 4: the rest of the original (laid out afresh in update 177)

Stage 3's open boxes were checked in updates 174 to 176 and are stale but for 3.7, which moves here as 4.5.
A battle is never saved part way (the battle map's menu has no save, 0x49BD50), so "saving a battle" was the
wrong name: what is left of it is what the war map's save keeps of a battle's objects (4.4).

- [x] 4.1 **The settings, all of them** (closed in 181: what is left unread is never read by the game, or is
      the window's, the developers' or another stage's). The listing defines 225 (found by their constructors' section and key
      strings); 62 weren't named anywhere in the engine at update 176. By what they are:
      - *Defined and never read* (181: neither the value nor the setting's object is referenced again):
        `[Colours]` Credits Heading, Credits Detail; `[Options]` Show simple tooltips; `[Tweak]` AI Oracle;
        `[Fun]` Veh Speed, Veh Rot Speed; `[English]` Language.
      - *Done in 179*: `[Colours]` Messagebox Command (22); `[Game]` Time Of Day (the battle's light forced to
        that hour with the curtains cheat on, 0x40B030); `[Sound]` the four borders. Not missing after all:
        InsulatedHighEnergyResistantArmourMultiplier (the listing's comment cuts the name short).
      - *Done in 177*: `[Colours]` Info Page Text (15) and Messagebox Detail (21); `[Tweak]` Res Stack XO / YO
        (4 / 16).
      - *With 4.3*: `[Sound]` Search Libraries First, Unload Limit; the borders scaled by the screen's size
        (0x464B10), which only matters past 640 x 480 (Stage 6.5).
      - *No reader found in the listing* (confirmed the same way, 181): `[Tweak]` AI Hours Per Turn, IMap Iteration
        Count; `[Vehicles]` stopTurnRate.
      - *The window and DirectDraw* (Stage 6's, or nothing): `[Screen]` Use DDraw surfaces, BLIT instead of
        FLIP, Damage map VRAM, Top left, Support screen size, Support screen BPP, AllowResize, FixedAspect,
        Use Reaper; `[System]` the six memory and frame-time ones.
      - *The developers' own* (4.8, optional): `[Debug]` the twelve, `[Stats]` the eight.
      - *With their stages*: `[Network]` the three (4.7), `[Demo]` Playback Files (4.6).
- [x] 4.2 **Cursors** (closed, 190: see A3). Done in 177: the cursor's sprite animates (0x40CDC0, half a frame a tick). Left: the wait
      cursor (cursor 13) shown by the busy object (0x40E680) while a game is saved (0x4042D0), loaded
      (0x408B70) and the war map built (0x418500); the engine does these inside one frame, so it is a question
      of whether anything would be seen.
- [x] 4.3 **Sound's leftovers** (the borders are settings, 179; Minimum Audible Volume was read already.
      Looked at in 181 and left: Search Libraries First only chooses between the library and a loose file,
      and the loose file is only looked for with a developers' flag on, 0x4660D4 / 0x466910, so it goes
      with Stage 6's loose files; Unload Limit frees a sample not used for that long, 0x4666DC, which
      nothing shows): the borders as settings and by screen size (above), the library before loose
      files, the unload limit, Minimum Audible Volume.
- [x] 4.4 **War map objects written field by field** (closed in 189; see A1) (was 4.0 and 4.1; begun in 178 with the owner's 24 saves:
      a save read and written straight back now matches the game's but for the view, the message list and a
      few rounded numbers; the routes' layout is confirmed and the Damage Layer's corrected): a new object made as the game makes it
      (0x43CD10 / 0x42A030) and not copied from a saved one of its type; each battle unit's BAMO / BATP and
      class tags read and written as fields, not carried as bytes; the sector's battle and pod flags; a route's
      progress in the save (done, 178: five of the owner's saves have a route; they read as the engine wrote
      them, and the route's +0x34 is a count, not a float).
      Done in 182 for a new unit's vehicles: the type's own number of them, each at full health and with no
      battle place (what the owner's saves hold for a unit that has never fought). Done in 184: a new unit
      is written whole, from nothing (`SaveObject::MakeUnit`), so any unit type can be made whether or not
      the save has one; the layout matches every unit in the owner's saves. Left: a construction or a
      resource is still a copy of a saved one, so one whose kind and category the save lacks can't be made.
      What their records are, from the saves (185), for when they are written whole: the type, two floats,
      SELO (id, place), WMOB (sector), BMOL 1, then one battle object (type, SELO, BAMO's five values, BATP)
      and the tail: for a building, whether it has a factory, its queue, its +0x3C (100 bytes with no
      factory, 104 with an empty one, 33 more for each thing queued); a gun emplacement's has VEHI before
      that; types 451 to 456 have four more values first, two points (they run between two places); some
      resources have one more value that isn't understood (0 or 1).
- [ ] 4.5 **The players and their commands**: the local, computer and network player objects, the command
      records (0x4460A0), and the commands the world handles one queue pass later (0x95, 0x419A24; was 3.7).
- [x] 4.6 **Playback recordings** (in, update 183: `core/Playback.h`, with the switches `--record` and
      `--playback` until Stage 6 gives them a place in the modern options): the game's self-running demo. Every input message goes through one routine
      (0x42D520) that can append it, with its tick, to `Playback.1`; another (0x42D2D0, each frame) reads
      `playback.1` to `playback.N` (`[Demo]` Playback Files, 4) and posts the messages back on their ticks.
      Playback is turned on by the world's command 0x808F (0x419C22); nothing in the retail listing turns
      recording on (byte_4EA3F4 has no writer). They are raw input, not the players' command records, so
      they don't wait for 4.5. Neither switch can be reached in the retail game (update 183): the only
      sender of 0x808F is the research screen's blueprint (0x45F73B), whose click the research screen takes
      itself to say the speech again (0x45D29D) and doesn't pass on. So the system is whole but dormant.
      The owner: implement it as the original has it, with the way in under the modern options (Stage 6).
- [ ] 4.7 **The network game**: the menus' lists and the lockstep packets. The owner wants it tried, last or
      nearly last (update 178). Their reading of what the network build needs to play a campaign: its timer
      taken out, network play itself, and the start files no longer saved over (the engine already doesn't,
      docs/ODDITIES.md). The retail network code doesn't work; WoWRevived ships another build for it.
- [x] 4.9 (closed with A8, 228) **The curtains cheat** (byte_4D1279, found used in 179; the engine set the flag and did nothing with
      it but the time of day): enemy units can be picked in a battle and Shift adds to the selection
      (0x497680, 0x4976F5), a sector that isn't the player's can be selected on the war map (0x41D24A,
      0x41D430), and the reinforcement points are made without a battle on (0x43D171).
- [x] 4.8 (closed with A8, 228: Dave as log lines; the overlays and `[Stats]` not built, ODDITIES.md) **The developers' aids** (optional; Charlie, Dave and Edit functionality are read out in
      docs/ODDITIES.md, update 180): the debug log (`[Debug]` Log Debug Output, 0x417C30; WoWEngine.log
      stands in), the overlays (Show Radii, Show Arrival, Show Orders, Show Accelerations), `[Stats]`.

Done before this list was redrawn: speech attached to text ids (176).

## Stage 5: combat seen running

Not a block of work but a standing need: neither test battle has an enemy in range, and combat only comes by
playing or waiting until the sides meet.

- [x] 5.1 A headless script that runs a campaign's clock on the war map until a battle is announced, opens it and
      saves the screenshots and the log; kept as a recipe in HANDOFF.md. Done in update 168: a new Martian
      campaign's first pod, fought through to the Debriefing and back to the war map.
- [ ] 5.2 (begun, update 169: frames of the fight sent to the owner to say what looks wrong; no fault seen
      in them here, but there is no frame of the original's to set beside them) With it, the items only checked by reading: quiet vanishing kills, damage rounding, the firer's sparing,
      retaliation, the look round, deaths, the pod's landing, the forfeit's return.
- [ ] 5.3 The owner's reports from play, checked against the disassembly first as before.

## Stage 6: modern fixes and modern options (last, once Stages 1-5 give 1:1 parity and the whole game)

The original's faults, as the owner found them while patching the game (the readme's list), and what the engine
does today:

| | The original | The engine today | To do |
|---|---|---|---|
| 1 | The Sound Control sliders never write the registry | Each slider writes `WoWRevived.ini` as it moves (unmarked) | Keep; mark as a modern fix; Ambient and Speech, which only apply as the menu closes, to be saved then too |
| 2 | The music toggle does nothing | `[Sound\Volume] CD` is saved and read once when music starts | Make it stop and start the music at once; mark |
| 3 | Master doesn't reach the music | `ApplyVolumes` passes Master to the music (unmarked) | Keep; mark |
| 4 | The resolution slider only takes effect after a restart | `[Screen] Size` is saved and never used: the engine always draws 640 x 480 | Apply at once (see below) |
| 5 | 8 / 16-bit colour radios (8-bit doesn't work on modern systems) | Both radios are in Display Settings | Remove them, as WoWRevived does; the engine has one depth |
| 6 | "Lights" off crashes when Infiltrate makes its light | The toggle is in Display Settings; the engine doesn't crash, but the option is wrong to offer | Remove the toggle and force `[Options] "Show lights"` on at start-up, as WoWRevived does |
| 7 | (none) | (none) | On the first start (no `[Screen] Size` in the ini) take the desktop's resolution; after that the setting is the player's |

- [x] 6.1 (191) Mark 1 and 3 where they are (`FrontEnd::SoundControl`, `ApplyVolumes`), with what the original does
      (the menu's 0x4059A0 / 0x464490 path, traced so the comment can name where the write is missing).
- [x] 6.2 (191) The music toggle (2): `Music` started and stopped by the check box, and by the setting at start-up.
- [x] 6.3 (191) Display Settings without the colour radios (5) and the lights toggle (6); "Show lights" forced on when
      the settings load. FRONTEND.md's Display Settings row updated to say what the original has and what was
      taken out.
- [x] 6.4 First-start resolution (7): the desktop's size written to `[Screen] Size` when it's absent (192, B4).
- [x] 6.5 The resolution applied (4) (192-195, B5). This is the large one, in three steps:
      a. the window and the back buffer take `[Screen] Size`, the 640 x 480 screens (menus, Briefing, research)
         centred or scaled, changed at once by the slider;
      b. the war map's and battle map's views drawn at the chosen size (the original supports 512 x 384 to
         1280 x 1024, 0x409AD0; the view rectangles, edge scrolling, minimap and panel anchors all take the size);
      c. the larger sizes WoWRevived added (to 1920 x 1080 and the monitor's own), with the launcher's per-resolution
         values (the Build List's place, the sound's inner and outer borders).
- [x] 6.6 MODERN.md's "Modern fixes" section kept in step (it is written with this plan; kept since).

The modern options, after the fixes:

- [x] 6.7 (196, C1) A "Modern Options" menu (where it hangs is to be decided), holding the `[Modern]` toggles already in
      (the war map status strip, sticky popup menus) and the ones to come.
- [x] 6.8 MODERN.md's options: HUD scaling, windowed mode, wheel zoom, key bindings (202-209, C1-C4).
- [x] 6.9 (209, 226; D2) What WoWRevived fixed in the game's files (the readme's list: the text changes, the Cotton Factory's
      smokestacks, the Airship model's name, the hole in sector 22, the restored sprite pixels), offered from
      the owner's edited files.
- [~] 6.10 Game modes, the editors, the players' ideas (MODERN.md): the civil wars and custom campaigns are in (F1,
      H2); the editors (F2) and network play (A9) are left.
- [~] 6.11 Files (MODERN.md "Files"): every data folder overridable by loose files (D1: DAT, MAPS, SFX, VOX), modern
      formats for them (D5), the war map background chosen by resolution (209) are in; the owner's `dat` / `maps`
      fixes repacked into the archives by the installer is left (they're loose files in a release's DAT and MAPS).

## Tooling

- [x] Unit tests for the decoders, the war map rules and the menus (TASKS "Tests"): G2 (235), in the update zips
      since 235 at the owner's asking, 66 at 249.
- [x] Release scripts tested from a clean checkout: G3 (234); the release script run on Linux each update since
      247 (the readmes, Campaigns, WoWRevived.default.ini, THIRD-PARTY.txt in the package).
