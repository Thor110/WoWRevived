# The network game: what the original did, and the plan

PLAN.md A2 (the players and their commands) and A9 (the network game), planned at update 277; the owner's answers
added and the task list drawn out in full at update 278. What the original
does is read out in two notes beside this one, with addresses: `network/ORIGINAL-NETWORK.md` (DeePlay, the player
objects, the command records, the menus) and `network/ORIGINAL-CLOCK.md` (the timer, the war map's clock, time in a
network game). Both were read from the retail listing; *provisional* marks what wasn't traced to the end.

## What the original does, in short

- **Two players, lockstep.** One Human install hosts, one Martian install joins (DirectPlay 3A, at most two
  players). Both machines run the whole game; only the players' **command records** travel, one packet a game tick
  each way. Nothing else is sent: no world, no start file, no checksum, no cycle number that's checked.
- **The players** (WPlayer 0x438B20): the local player, the computer player (0x442890) and the network player
  (0x445EA0). The opponent (dword_4E9B78) is the computer player in a single-player game and the network player in a
  network game. Each has a 1 KB buffer of records for the tick.
- **The records**: a four-byte header (kind, kind, code, length) and up to 28 bytes. Selection (clear, select,
  deselect), cancel, the war map's send / move (8, 0x18), time on / off (0xA / 0xB, 0xC / 0xD), build orders (0x16 /
  0x17), and the battle map's orders through the selected group (move, force fire, keys, group orders). They're
  carried out by one routine (0x438C90) on every machine.
- **The tick** (0x403680): frame counter up; the opponent's packet in; **if it hasn't come and ours is sent, the
  tick stops there** (the wait); else ours goes out, ours is carried out, then the opponent's, then the game's
  message queue and the screen.
- **Time**: 33 ms updates from a multimedia timer, one update per tick, none made up after a stall. The war map's
  clock moves the speed table's hours (0x4BA470: 0-4, then 6-16; round 631) / Game Frequency an update (slider 0 to 10: up to 16 game hours a real second), and
  only while its calendar is in the world's ticker list. **Time on / off are records**: the world counts the "on"s,
  and it runs only when both players have it on (one on: the calendar flashes, waiting for the other). In a network
  game both on forces speed 10. The speed slider, the digits and Advance Time act on the local clock only and aren't
  sent. The clock is stopped for a battle and isn't restarted by coming back: a player turns it on again.
- **Why it didn't work** (from the listing): the two machines pair the ticks one apart and carry out the two
  players' records in opposite orders; each loads its own side's start file; the random table is seeded from the
  clock on each machine; the speed isn't shared; delayed messages fall due in raw ticks, which count the waits; the
  buffers have no bounds (a large box select overflows); one Receive a wake can leave a packet waiting for good; a
  lost connection is never noticed; and "Load Network Campaign" never opens a session.

## The plan's principles

1. **One path for every game.** Every player action that changes the game becomes a command record, carried out
   by one executor at a known tick, in single player as in a network game. The single-player game is the network
   game with the opponent played by the computer and no wait. A replay is the same stream read from a file. Nothing
   in the war map or the battle map acts on a mouse click directly any more.
2. **The original's model, its faults fixed.** Lockstep with the original's records and codes; the fixes are marked
   MODERN FIX as elsewhere: every tick carries both players' records for that tick, carried out Human first (the
   host's side first in a civil war); both machines start from the same bytes (the host's start file or save); one
   seed for everything that plays; the speed and pause are records; delayed work counts game ticks, not frames;
   bounded buffers; a tick number and a checksum in every packet; a lost connection noticed and reported.
3. **The code kept together.** `src/net/` holds the transport (direct and relayed), the session and the lockstep;
   `src/game/` (new) the player objects, the records, the executor and the match rules, shared by the war map, the
   battle map and the front end. The maps gain no `if (network)` branches: they take commands and run ticks. The
   relay server is its own small program in `src/relay/`, sharing `src/net/`'s message code.
4. **Plain sockets, no DirectPlay, no new library.** TCP for the game (in order and reliable, which lockstep needs),
   UDP broadcast to find games on a LAN; the few socket calls for Windows, Linux and macOS in one file.

## The match options (the owner, update 278)

Set by the host before the match, shown to the joining player before they accept, and kept in the campaign's save
so a loaded match plays by them. Each also stands in the ini as the host's default.

**Speed control** (the war map's speed slider and Advance Time):
- *Original*: as the retail game: time runs only when both have it on, then at speed 10; the slider does nothing.
- *Host*: the host's slider sets both games' speed; the joiner's slider is shown but locked.
- *Either*: either player's change takes effect on both at once.
- *Constant* (round 361, the owner: "time progress at a prespecified rate ... an option for the host"): the clock
  runs at the host's Constant speed (1-10, `[Multiplayer] "Constant speed"`, in the start message after the three
  option bytes, read only with this rule so older records read as before) for the whole match: `Match::Process`
  sets the speed and time on for both at the first tick and again each second while the match runs (not paused, no
  one on a battle map), and drops every player's speed, time and Advance Time order. Checked with two engines: in
  step, and at speed 2 and 10 the same ticks reached 2 and 9 September whatever the joining player pressed.
- *Agreed*: a change is a proposal: the other player is asked ("Martian Player asks: speed 5. Accept / Decline"),
  and it takes effect on both only when accepted. Time on / off is agreed the same way: one side turning time off
  asks the other, and so does turning it back on (the original's vote, made into a question with an answer).

**Pause** (the war map's and the battle map's menus, and a pause key):
- *Off*: opening a menu doesn't pause a network game; the game goes on underneath (the usual for network games).
- *Either*: either player can pause both; either can resume.
- *Agreed*: pausing is asked and answered as above, and resuming too: both must agree to pause, and both to
  resume. While a request waits, the game goes on; a request not answered in 30 seconds lapses.

The agreement works the same for every option it covers: a *proposal* record from one player; the other's screen
shows the question with Accept and Decline (a key for each); an *answer* record back; on acceptance the change is
carried out by both at the same tick (the answer's tick + the input delay), on a decline the asker is told. One
proposal at a time per kind; a new one replaces the player's own earlier one.

**Balance** (round 609, `[Multiplayer] "Sides"`, a player's report: "martians can steamroll through the humans"):
how each faction builds, researches and is armoured, on the [Tweak] modifiers. *As the original* (0): the host's
faction by the Friend figures, the other by the Enemy ones (the computer player's help, 15% faster building, which
went to the joining player's side). *Even* (1, the default): both by the Friend figures. *Humans +10/20/30%* (2-4)
and *Martians +10/20%* (5-6): even, then that faction's build and research times divided by 1.1-1.3 and its armour
times as much. In the start message's briefings byte (bit 0 Skip briefings, bits 1-4 the balance), so a match
saved before reads as 0 and plays as it did.

Other match options, from the same screen: the campaign (regular, a civil war and its sides, a custom campaign, or
a save), the host's side, the Modern Gameplay rules (the host's, for both), Skip briefings (both or neither), and
the connection (below).

## Connecting: direct and relayed (the owner, update 278)

**Direct connect** is always offered: the host listens on a port (default 29898, settable), the joiner types the
host's address or picks it from the LAN list. Over the internet the host forwards that port on their router.

**Relayed**: both players connect out to a relay server, so neither forwards a port. The relay:
- is a small separate program (`wowrelay`), headless, for a Linux server, Windows or a Mac; anyone can run one, and
  the project can run a public one; the engine's relay address is a setting (`[Network] Relay`), with the project's
  as the default once there is one;
- keeps a list of open games (name, host's side, campaign, engine version, whether it's full); a host registers its
  game and gets a short code (e.g. `K7QX`) to give the other player, or the game is listed for anyone;
- forwards the two players' messages unchanged, with size and rate limits; it runs no game logic and never sees
  inside a tick's records;
- notices a player gone (closed connection or no message in 15 seconds) and tells the other.

The two are one code path in the engine: a `net::Link` that's either a direct TCP connection or a relayed one;
the session and the lockstep above it don't know which.

**Mixed systems.** Lockstep needs both machines to compute exactly the same results. The same build of the engine
on the same system will; Windows, Linux and macOS builds are made by different compilers, whose floating-point sums
can differ in the last place, and in lockstep a difference grows until the games disagree. Phase 0 checks this and
fixes what it can (the same operation order, no fused multiply-add). What can't be fixed is **documented as a known
limit**: play between different systems may go out of step. A relay doesn't change that (it only passes messages
on), but the out-of-step handling below lets a game carry on from the host's state when it happens:
- on the war map, the host's state is sent and the joiner's game rebuilt from it (the war map's save form), and
  play goes on;
- in a battle, the battle is ended and settled from the host's result (its losses, as the war map takes them).
Each machine's system and build are exchanged in the hello, and the menu warns when they differ.

## Skirmishes in a match (round 555)

Host Game's Campaign row has **Skirmish**: the Skirmish menu's settings, set up on that menu ("Set up the skirmish",
"Use for the match"). The host makes the skirmish into its slot (the war map, and for a battle each object's side and
each side's base) and sends it after the rules behind a `[[skirmish]]` marker that the ini overlay never reads. Both
machines then read the host's save as for any match. In a battle the host's side is 0 and the joining player's 1;
sides 2-3 are bots: the battle AI runs on both machines for their groups only, from the game's random numbers, so
nothing of theirs is a command. Their sightings alone go to it (AiThreatSeen), and the end is decided on both
machines by teams. The battle's effects are walked in the order made (their serials), not by slot: smoke and sparks
exist only where each player can see, and took slots on one machine only.

## The task list

Each item is an update or a few. Every update leaves the single-player game as it was to the player.

### Phase 0: determinism (nothing seen changes) — done in update 279

What was found and done:
- N0.1: the simulation's periodic work already counts each map's own ticks (the battle's `ticks`); the frame counter
  (`Frame()`, dword_4D2558) is read only for what's seen: the smoke's every 15th tick, the fog's drawing and a
  double-click. Nothing to change.
- N0.2: `random::ViewRand()` / `ViewRandom(n)` (core/Random.h), a stream of its own for what a local setting or the
  local view can skip: the war map's ambient sound and counter blink, a building's sound, water glints, emitters,
  smoke, the ground's dither. Everything else stays on the game's stream as the game has it.
- N0.3: `random::StartMatch(seed)`, for a match to seed the stream and fill the table alike on both machines.
- N0.4: the settings the game itself reads, which a match takes from the host: [BattleMap] "Damage reduction
  divisor", [Tweak] "Quick Cancel Timeout", "Audible radius multiplier" (the look round's sight), "No-build border
  width (vertices)", "Pod Interval (hours)", the AI tweaks, [Vehicles] (all), [Debug] "Load scenery", "Game
  Frequency", the Modern Gameplay rules and Mat. Only seen, each player's own: the fog's settings, shadows, lights,
  brightness, smoke, glints, the zoomer, sticky popups, selection keys. (Taken from the host in Phase 4.)
- N0.5: `WarMap::Checksum()` and `BattleMap::Checksum()` (core/Hash.h, FNV-1a 64).
- N0.6: the text dump is left until a desync needs one (the checksum log, below, finds the tick).
- N0.7: `--checksums <file>` writes each update's checksum; the same script run twice gives the same file, and with
  smoke and glints off the same again (the Oxford battle, 795 updates; the Martian battle with a box select and a
  move, 673 updates, 638 different states).
- N0.8: built with no fused multiply-add (`-ffp-contract=off`, MSVC `/fp:precise`, which contracts nothing since
  Visual Studio 2022; `/fp:contract-` was dropped in update 287, unknown to some of its compilers); the game's sine
  and cosine are the engine's own (core/DetMath.h, within 1.1e-16 of the library's), for the steering, the shells,
  the placing, the units' parts and the models' poses; GCC Debug, GCC Release and Clang give the same checksums
  for the Martian battle. A unit test hashes the 4096 headings' sines and cosines: GitHub runs it on Windows,
  Linux and macOS, so a system that differs shows there.
- N0.1 A game tick counter (the simulation's), apart from the frame counter (dword_4D2558): the periodic work of
  both maps and the delayed messages counted in game ticks, which don't move while waiting or paused.
- N0.2 Every `random::Rand()` and `Random(n)` call read against the listing and sorted: the game's stream (what
  plays) or a new presentation stream (what's only seen or heard: the music step 0x41B070, water twinkles
  0x43A670, emitters 0x47F050, the counter blink 0x42B2F0, the drawing's jitter, the UI). 60 calls in 12 files.
- N0.3 The random table (0x402630) filled from the game's seed, not the start-up clock; its index reset with it.
- N0.4 The other inputs to the game found and fenced off: the screen size, the zoom, the HUD scale, sound on or
  off, smoke and lights on or off, the fog's drawing, anything read from the ini during play. Settings that change
  the game itself (the Modern Gameplay rules, Game Frequency) become match settings (Phase 4).
- N0.5 A state checksum: the war map (counters, sectors, owners, research, factories' queues, the clock, the rand
  state) and the battle map (units' places, headings, health, orders, targets, the groups, the rand state and
  table index), a 64-bit hash cheap enough for every tick.
- N0.6 A debug dump beside the checksum: the state as text, for comparing two games tick by tick.
- N0.7 The determinism test: a campaign and a battle run twice from the same input, headless, the checksums
  compared every tick; then with different presentation settings to show they don't matter.
- N0.8 Floats across builds: the same run on Windows (MSVC) and Linux (GCC, Clang) compared; the compilers told to
  keep to the written order (`-ffp-contract=off`, MSVC `/fp:precise`); sums that still differ found and made exact
  where it can be done. What remains is written up (above, "Mixed systems").

### Phase 1: the players and their commands (A2; single player through the new path) — update 280

Done: `game::Command` (src/game/Command.h: a code, the player, the ids it names, six values; written and read
little-endian, bounded); the battle map's orders (move, force fire, attack, halt, stance, retreat, abandon, Force
Fire and the specials, a reinforcement point, placing, the Build List) and the war map's (a send, a retreat,
suspend / resume, the Build List, time on / off, the speed, an hour on) issued where the click is and carried out
at the start of the map's next update (`Issue`, `Apply`; battlemap/Orders.cpp, warmap/WarMapOrders.cpp). An order
names its groups or counters (the selection stays the player's own); one for groups or counters that aren't the
ordering player's is refused. Time: a vote each (`ApplyTime`), in single player the computer answering the same.
Placing names its builder, so it's carried out where the Build List isn't open. Changed from the list: the computer
player needn't go through commands (both machines run it alike, and no match has one), so N1.6 is dropped; playback
keeps the original's raw input (N1.8 left). Left for Phase 5: the research screen's choice (made while the war map
isn't updating in single player).

- N1.1 `game::Command`: the original's record (header, code, length, up to 28 bytes) and its codes
  (ORIGINAL-NETWORK.md), serialised little-endian; bounded buffers (the original's overflow fixed).
- N1.2 The player objects: local, computer and remote; each tick's records; the executor (0x438C90) and the tick's
  order (0x403680) in `game::Tick`. Per-player selection (the original's +0x430 / +0x434) kept in the player.
- N1.3 New codes for what the original didn't send, each documented with its fields: speed, Advance Time, pause /
  resume, proposals and answers, research pick, production (Build List add, remove, promote, repeat, suspend /
  resume), repairs, retreat, cancel move, information pages (local only, not sent), Return to Warmap, Auto Resolve,
  chat.
- N1.4 The war map moved onto commands, one action at a time with a screenshot check each: selection; send and
  move (8, 0x18); attack; retreat; cancel move; time on / off; speed and Advance Time; the Build List; research;
  repairs; the popup's items. What's only looking (view modes, the minimap, scrolling, information pages, the
  research screen's browsing) stays local.
- N1.5 The battle map moved onto commands: selection by object id (box select as a list); move and waypoints;
  attack and force fire; stances; the group keys; build and place (and fence lines); the specials; retreat through a
  reinforcement point; Return to Warmap; Auto Resolve. Camera, zoom, group icons and info pages stay local.
- N1.6 The computer player as a player object: the war map AI (WarMapAi) and the battle AI (BattleAi) give their
  orders as commands, as the original's 0x442890 does.
- N1.7 The front end's game-changing actions (start a battle, leave it, the debriefing's return, the briefing's
  begin) on the same path where they change the game.
- N1.8 Playback recording the command stream (the original's raw-input demo files still read); the determinism
  test runs from recordings.
- N1.9 The whole single-player game checked: the regression screenshots, a campaign played through a few battles,
  the tests.

### Phase 2: lockstep in one process — update 281

Done: `game::Lockstep` and `game::Packet` (src/game/Lockstep.h: what's ordered in tick k is sent for k + delay; a
tick runs when both packets are in, the host's commands first; each packet carries the sender's checksum after its
last tick, a mismatch reported as the first tick out of step) and `game::Match` (src/game/Match.h: the speed and
pause options carried out on the tick's commands, requests and answers, a request lapsing after 30 seconds). Unit
tests: two made-up machines through a slow, reordering link run the same commands on the same ticks; a machine that
changes on its own is found; the rules each way. N2.3's two games in one process are left to the two-engine test
(Phase 7), which tests the same with the real maps.

- N2.1 The scheduler: tick k carries both players' records for k; a player's records are sent for tick k + d (d,
  the input delay, from the measured round trip, 2 to 8 ticks); a tick runs only when both are in, the host's side
  first. While waiting the screen goes on drawing and nothing moves (the original's wait).
- N2.2 The match options' rules (speed, pause, proposals and answers) in `game::MatchRules`, used by the executor.
- N2.3 A loopback session: two games in one process, each with its own world, joined by an in-memory link with
  delay and jitter; commands from a script; checksums compared each tick.
- N2.4 Out of step: a checksum in each packet; on a mismatch, a report (the tick, both checksums, both dumps, the
  last records) in the log, then the recovery above (the host's war map state, or the battle settled from the
  host's result).
- N2.5 Tests: the scheduler, the proposals, a desync forced and recovered, all in `tests/`.

### Phase 3: transport, session and relay — update 281

Done: `net::TcpSocket`, `TcpListener`, `UdpSocket` (src/net/Socket.h: Winsock and POSIX, non-blocking, pumped each
update); `net::Link` (src/net/Link.h: framed messages, direct or through a relay, a keep-alive each second, the
relay's last word read before its close); `net::Session` (src/net/Session.h: hello with the versions and systems, the
host's MatchSetup with the start file's bytes and the seed, ready, ticks, chat, leave); `wowrelay` (src/relay: codes,
the open games list, pairing, forwarding, a client silent 15 seconds dropped and its partner told; README-RELAY.txt;
shipped by the release script). Tests: a direct link over this machine, a whole session (a 250 KB start file, ticks
through two schedulers, chat, leave); the relay tried with its program (code, pairing, forwarding both ways, a wrong
code refused, the partner told when the host leaves). Left: the LAN announcement (UdpSocket is there) and the
engine's use of all of it (Phase 4).

The battle map's side of one simulation order (task "one simulation order on both machines"): `SetViewOther`,
`Own(players)` for what's shown and picked (the fog, selection, the cursor, the minimap, group icons, popups,
speech, markers, the civil war's look), `orderSide` for the order functions under a command; in a match
(`Setup::network`) no battle AI, both sides' reinforcement points (each its side's, only the local player's
marked), both sides' building sites marked, and Enemy bases outlast their HQ for both. Speech and the building-hit
alert take their chances from the view's stream.

- N3.1 `net::Socket`: TCP listen / connect / send / receive, non-blocking, IPv4 and IPv6, Windows and POSIX; UDP
  broadcast for the LAN list.
- N3.2 `net::Link`: direct (a TCP connection) or relayed (a connection to the relay with a game code); one
  interface for the session.
- N3.3 The protocol: length-prefixed messages with a type; hello (engine version, protocol version, system and
  build, a check of the game data), the host's setup (match options, side, campaign, the start bytes, seed, Game
  Frequency, Modern Gameplay rules), ready, tick packets (tick, records, checksum), proposals and answers as
  records, chat, leave; every size checked; a version mismatch refused with a message.
- N3.4 Keeping alive and connection loss: a message at least every second; "Waiting for <player>..." after 3
  seconds of silence, with Wait and Leave; after 60 seconds the game is saved and the menu shown with a message.
- N3.5 The relay server `wowrelay` (`src/relay/`, its own CMake target, no SDL): registering a game, the open games
  list, joining by code or from the list, forwarding, limits, logging; a `--port` and a config file.
- N3.6 The engine's relay client: the address setting, the list and codes, falling back to direct connect.
- N3.7 Release: `wowrelay` built for Windows, Linux and macOS with the engine; how to run one (README-RELAY.txt).

### Phases 4 to 7 as built — update 282

The front end's side is `src/frontend/Multiplayer.cpp`; players' guide `readme/README-MULTIPLAYER.txt`.

**Setting up.** Multiplayer (under Custom Campaigns) has Host Game, Join Game and Load Multiplayer Campaign. Host
Game's options are kept in `[Multiplayer]` (the campaign, the speed and pause controls, skipping briefings, direct
or relayed, the port, the relay's address). Hosting writes the start (`NewCampaignFile`, or the save picked) to the
host's slot `SaveGame\Network.nnn`, and the session sends its bytes whole with the options, the host's side, a seed,
Game Frequency, the campaign word and the rules (below). A direct host listens on TCP 29898 and announces itself on
UDP 29897 each second (Join Game lists what it hears); a relayed host shows the relay's code. The joining player is
checked (their side the other one, or the same in a civil war; the same Game Frequency) and shown the host's match
with Accept; accepting writes the bytes to their own `Network.nnn`, and both build the war map from them, each
saying it's ready; the first tick runs when both are. `Network.nnn.match` beside each save holds the options, the
host's side and whether this machine hosted; Load Multiplayer Campaign lists the saves this machine hosted as this
side.

**The rules.** The host's values of every setting in [Tweak], [Vehicles], [BattleMap] and [Game], the Modern
Gameplay rules, and [Debug] off (but Load scenery), as "section|name=value" lines, read by both machines through
`Settings::SetOverlay` for the match (never written to the file; cleared when it ends). The host's broken bridges
(Bridges stay broken) follow the rules after a marker.

**Stages.** A match is a run of stages, each one map's: the war map's (odd numbers) and a battle's (even). Each
stage has its own lockstep counted from 1 and its packets carry the stage's number (the session keeps a later
stage's until it's reached and drops an earlier one's). A stage ends on the tick its map sends the command that
leaves it (the war map's battle, 0x8133; the battle map's Return to Warmap, its end, or Auto Resolve), which is the
same tick on both machines; the lockstep stops there. Then each player has their own briefing or debriefing (or
none, with the option), says they're through (`MsgBattleReady` with the next stage's number) and waits ("Waiting for
the other player..."); when both are, the game's random stream is seeded again from the match's seed and the
stage's number (so nothing on either player's screens in between can move it), and the next map starts. The
battle map is built then (not behind the briefing as in single player) from the shared state.

**Each tick.** `FrontEnd::NetUpdate` takes the live map's issued commands (and the player's answers and pause
requests), sends them for the tick 3 ahead (100 ms), passes on what's come, and when both players' commands for
the next tick are in, puts them through `game::Match` (the options' rules) and runs the map's update; paused, the
commands only. The maps run only this way in a match, whether they're showing or under a menu, the research
screen or an information page. Every 10th tick's checksum is compared; out of step, the log says so with the tick
and a note shows ("The two games are out of step"). With no tick for 3 seconds, "Waiting for the other player...";
with nothing heard for a minute, the match ends, saved.

**What's each player's own.** The menus, the research screen, the information pages, the event boxes (which in a
match don't stop the clock), the briefings, the end box's text, the messages. The research pick is a command
(MapResearch); the battle box's Attack / Defend is a command (MapBattle) that starts the battle for both; "View map"
isn't offered in a match. Questions (an Agreed speed or pause, Return to Warmap, Auto Resolve) show over the game:
Y or N answers. Enter on a map with no box up opens the chat line.

**One simulation order.** The war map: no computer player (AiTurn off), each machine's own research telling its
player (the other side's tells no one), the sectors' owners and the resource slots by the host's faction
(`SlotBase`, `FactionBase`, `PlayerHome`, the battle report's winner), set before the research is made
(`SetMatchView` turns the owners round on the joining machine). The battle map: `Setup::human` the host's faction
(armour, deployment, the owner's faction), its own tick count in place of the frame counter (`setup.frame` none:
the fog's period), the minimap, colours and end box by the screen's faction, the end check counting the screen's
side as "ours". The checksum leaves out what's each player's own (the war map's view, selection and messages; the
research screen's plan, page and new marks).

**Tested** (docs/TESTING.md "Multiplayer"): two engine processes on one machine, a Human host and a Martian player
and the other way round, directly and through `wowrelay`: 1,500 war map ticks with the clock running and pods
landing; a Martian campaign's first battle entered from the pod's box, 3,046 battle ticks; a battle left by an
Auto Resolve asked and accepted, and the war map again; every checksum the same on both. The menus seen at 640 x
480.

**Not yet** (the owner's decisions or later work): the desync recovery (the host's state sent again); a mid-match save on demand (the saves are after each battle and when the match is left);
the war map's Advance Time and the original speed's calendar flash checked by eye in a real two-player game;
mixed systems (Windows with Linux) not yet tried; the texts' translations are the engine's own (the owner may
want them checked).

### Round 624: a password (protocol 5)

(TASKLIST N5, the owner, round 613: "we should add a password field to the network campaign mode, it should be starred out when typing with the V key noted for viewing the password or hiding it in the tooltip for that field, it should be optional to have a password of course, this would be for general protection, functionality and for when we have multiplayer fully tested and working with more than 2 players to a battlemap".)
Start Network Game and Join Network Campaign each have an optional Password line (an Edit row drawn as stars,
`Button::secret`; Alt+V shows or hides it, a plain V being a letter a password may hold and Ctrl+V the paste every
box has; a hidden one isn't copied by Ctrl+C or Ctrl+X). The hello now carries a `challenge`: the host's is 16 random
bytes made for each player who connects (`std::random_device`, nothing to do with the match's seed), the joining
player's is empty. On the host's hello the joining game answers with `MsgPassword` (10): SHA-256 (core/Sha256.h) of
the challenge followed by the password, or an empty body when none was typed. A host with no password sends its
setup on the hello as before and ignores the answer; a host with one sends it only for the right answer, and
otherwise leaves with "this match needs a password" or "the password is wrong" (`Session::Refused()`). A direct
host then listens on its port again and its waiting screen says a player was turned away; a relayed one ends, the
relay's code being spent. The password is held only in `FrontEnd::mpHostPassword` / `mpJoinPassword` while the
engine runs: no ini key, nothing in a save, a record, the seed line, or the log (`--match-password`'s value is
written as "(hidden)" on the log's command line). It keeps a match to the players told; the match itself isn't
encrypted. The protocol is version 5. Test: "session: (round 624) a password ...", SHA-256's known answers and the
five cases.

### Update 303: a visit's places, and its save

A paused match's look at a sector (update 283) runs on the visiting player's machine alone. Where it leaves their
vehicles goes to both machines as it ends: `MapPlaces` (0x226), the vehicles' war map object refs, slots and places
by fours, each machine writing them into the objects (`WarMap::SetUnitPlace`) at its tick, before the `MatchVisit`
that ends the visit. Then the match is saved (`NetMatch::saveAfterVisit`), as leaving a battle saves it. A click
still doesn't stop a match's clock (the clock is both players'), except under "as the original", where a player's
switch is their vote; single player stops it on a press of either button, as the game does.

### Update 300: a battle's selection, and the questions

The agents' review (TESTING.md) put every battle of one match out of step. The battle map's selection follows the
original (0x4480F0): selecting what isn't one whole group (Shift adding a group, one unit picked out of its group)
makes it a group of its own there and then, units moved, the groups' ground costs worked out again. That's game
state, and only the selecting player's machine did it; the orders after it name group numbers (Phase 1), which the
other machine then didn't have. In a match (`BattleMap::lockstep`):
- the regrouping is a command, `BattleGroup` (0x12C, the units' ids), carried out on both machines at its tick
  (`BattleMap::Regroup`); the selecting player sees the units' groups selected meanwhile;
- the orders name the selected units (their ids after `UnitIdsMark`), not group numbers, and each machine finds
  their groups as it carries the order out, so an order given before the `BattleGroup` is carried out reaches the
  new group (the commands keep their order);
- single player regroups at once, as the original.

The questions (`game::Match`): one at a time. A question while another waits is refused, its asker told whose
waits (EngineText 1577 the other's, 1578 one's own; before, a second question replaced the first, the other
player's box went on showing the first, and its answer answered the second). Every question asked gets its "Asked
the other player." from the match (it was the front end's, said even when the match refused). Y and N answer the
question's box at the bottom too.

A recovery builds the joining player's war map from the host's save: they now keep their own view's place and
kind and their messages (`WarMap::OwnView`), not the host's.

### Update 293: switching sides (H, and on joining)

The owner's suggestion: one copy of WoWEngine plays either side without a restart. `FrontEnd::SwitchSide` reloads
the side's strings (TEXT.ojd keeps one side's), graphics table, sprites, fonts and sound table
(`Resources::SetHuman`, `Sound::SetHuman`), stops the music and has the next screen load its palette group again.
The images and fonts already in use are kept for the rest of the run (the "retired" lists), as the palette
changes already did.
- **H on the main menu** switches, unless it's part of a cheat code being typed ("englishrose"). Not while a war
  map, battle or match is in progress (the main menu doesn't show then anyway). Update 308 (the owner): H works
  the same on the CD Player, the Multiplayer menu, Load Game (also as Load Multiplayer Campaign and the custom
  saves' Load) and Custom Campaigns, each made again for the other side where it is (its tracks, its saves, its
  campaigns). Not on the options menus, which the war map opens too, nor on the slot pickers of a campaign being
  started, nor Host Game or Join Game (one sets the side, the other takes typing).
- **Joining:** where the join check said "this match needs the other side", the joining game now switches to it
  (`NetMatch::switchedSide`) and the Accept screen's first line says so (EngineText 1574, MpSwitchedSide). The
  faction error is left for a game that can't switch (a war map or battle still loaded).
- Tested: H twice on the main menu (Martians and back); a regular campaign hosted and joined with both started as
  `--martian`: the joining game switched to the Humans, and 300 ticks' checksums matched.

### Update 292: after building on a visit

The owner's two-computer test: both players went into their sectors' maps, built an HQ, came back, and the match
stayed paused. Not reproduced here (both in, building with the digger, both out, resumed: in step), but these could
do it and are fixed:
- **This player's visit, as the match has it, kept right:** `MatchVisit` is a command; if it's lost (a recovery
  clears the commands waiting to be sent), the other machine goes on thinking this player is on a battle map and
  refuses every resume. Each machine now sends its own state again when the match's has differed for half a
  second (`NetMatch::visitMismatch`).
- **P pauses and resumes** in a match, as the Pause key does (many keyboards have none), and the "Paused" line says
  so ("Paused. P (or Pause) asks to resume.").
- The joining player's constructions went where the computer player would have put them (`AiPlaceAtSite`, for
  every construction of the side that isn't the players'): not in a match. The Build List's limits count the
  factory's own side's objects in a match.
- The battle's Build List is closed on leaving a visit.

### Update 291: View map from an unpaused match

View map is on the own sectors' menus in a match whether it's paused or not. Clicked unpaused, it asks for the
pause (under "either player", pauses at once), notes "Asked the other player to pause: the sector's map opens once
the match is paused", and opens the sector's map as soon as the match is paused (`NetMatch::visitPending`);
declined or lapsed, nothing opens; a match with pause off says going into a sector needs the pause. What the
owner met (update 290's report, two copies on one machine): the default pause is agreed, its question opened in the
other window, the match wasn't paused, and unpaused the menu had no View map. Tested with two processes: accepted
(London's map opens) and declined (nothing opens), in step both times; the joining player's home too.

### Update 290: agreed speed by default; View map in a paused match

- The speed option's default is **agreed** (the owner): a speed change, the clock and Advance Time are asked of the
  other player ([Multiplayer] "Speed control" 3, and from round 365 the default 4, Constant; `MatchOptions::speed`).
- View map in a paused match: the popup adds it for **your own sector under the mouse** even with units selected or
  the mouse on one of them (`WarMap::OpenWarmapMenu`). The original offers it only for the selected sector, and a
  sector is only selected with no counters selected and none under the mouse, so after sending units there (they
  stay selected) a right-click on the sector, or on them, showed no View map: what the owner's test of a Martian
  civil war met ("can't enter the sector to build, even paused"). Single player is as the original.

### Update 289: the first two-computer match's reports

The testers' match (a Human host, a Martian player) went out of step each time the joining player sent units, and
the recovery ran twice each time; the joining player couldn't select their own sectors; arrivals and route arrows
showed on the wrong side. Reproduced with two processes (the joining player's move, which no test had made), and:
- **A false alarm:** the checksum hashed the save's object places, and a moving counter's place is where the
  screen's layout put it, which goes by what that player can see. Left out of the checksum (`SaveData(true)`).
  Each false alarm rebuilt both war maps mid-route, which is what the reports' vanishing counters were.
- **One request, one recovery:** a recovery request from a stage already sent again is spent (the host's resync
  answered it); the host acted on it a second time.
- **The other side's sectors, by the counter's side:** the route's progress (interrupted passing the other side's
  sector), its attack flag, the route finder (its own sectors, its own units in the goal), "an attack only on a
  neighbour", the retreat's room, and in a match the factories' room, all took "the player's" as the host's: for
  the joining player's units their own sectors were the other side's, so their routes were interrupted and
  refused (`SideOwner`).
- **The screen's side:** selecting a sector (so the joining player's popup, Build List and View map work), the
  cursor, the sectors' shading and the unit counts behind it, the battle box's text, the briefing's heading, the
  resource warnings went by the host's side on both machines (`Mine`, `Theirs`; in single player the same as
  before).
- **What's each player's own:** ArrivedInSector and TravelInterrupted only for the counter's own player, and the
  other side's route arrows only where the player has intel on them.

Tested with two processes: both players sending units at once (the host London to Oxford, the joining player
Grampians to sector 4), arriving, each told of their own; pods landing; 1,500 ticks in step; the battle, Auto
Resolve and the war map again in step; single player unchanged (the Martian battle twice the same, its route found).

### Update 286: the original's captions

The main menu's entry and its menu use the game's own strings from TEXT.ojd, so they're in the install's language
with no new text: "Network Campaign" (0x3FF) for the entry and the heading, "Start Network Game" (0x40D) for hosting,
"Join Network Campaign" (0x400) and "Load Network Campaign" (0x40E) (`enginetext::gametext`). The engine's own
"Multiplayer", "Host Game", "Join Game", "Load Multiplayer Campaign" and "not built yet" texts (1499-1503) are gone.
The settings' section is still `[Multiplayer]` and the saves `SaveGame\Network.nnn`; a new match's name is
"Network Campaign n". Elsewhere in this file "Host Game" means Start Network Game, and "Join Game" Join Network
Campaign.

### Update 285: answering a question

A question from the other player (an Agreed speed, clock, Advance Time or pause; Return to Warmap; Auto Resolve)
opens in the game's own box at the bottom of the screen (the owner's): on the war map the event box, on a battle map
the battle's box ("The other player asks to pause the game."). It has the box's one button: **the button, Enter or
Space accepts**; **Escape declines** (the box is cancellable, its tip "... ESC to cancel"). Events raised while it's
up wait behind it as behind any event box, and come once it's answered (`WarMap::ShowQuestion`, `BoxCommand`;
`BattleMap::ShowQuestion`, `EndBoxCommand`; `FrontEnd::NetQuestion`). While a menu or another box is up the question
is a line at the top of the screen instead, answered with **Y** (accept) or **N** or **Escape** (decline)
(`FrontEnd::NetKey`, before the screen has the key, so Escape doesn't open the menu as well). Left unanswered it
lapses after 30 seconds (`Match::RequestTicks`), as if declined, its box closing, and the asker is told ("No answer
came."). The asker can't take a question back; a new one of theirs replaces it. A battle ending while a question is
in its box puts the end box in its place, and the question goes to the line.

### Update 284: civil war sides and custom campaigns in a match

Host Game's Campaign cycles a new campaign, the side's civil war, and each of this side's custom campaigns
(`[Multiplayer]` "Campaign" 0 / 1 / 2, "Custom campaign" the file); a civil war has a Side row below it ("Civil
side": the first side, the Rebels or the Resistance, or the second), made as the single-player civil war makes it
(`PlayOtherSide`, the campaign word's OtherSide flag). The joining player's Accept screen names the two sides. A
custom campaign's file goes with the match (`MatchSetup::customFile`, protocol 3), written beside the joining
player's save as `.campaign` so its own files (movies, reskins) are used where it's installed; the lookup now takes
either faction's campaigns. The joining player's war map is laid out again for its side (`SetMatchView`:
`LayoutAll`) and its view starts where most of its counters are (`OwnHeartland`): before, it opened on the host's
home and its own counters weren't shown until a view change. Tested with two processes: a Martian civil war with
the host on the second side, and Dead London (a Human custom campaign) with a Martian player, in step.

### Update 283: paused visits, the recovery, and what could put two games out of step

**A look at a sector while paused** (the owner's): in a paused match, "View map" in a sector's popup takes the
player to that sector's battle map on their own machine, to build there. Nothing of it is the other player's: it's
built and run with a random stream of its own (`random::Save` / `Restore` around it), takes nothing from the war
map (no pod), and settles nothing when it's left. Its building orders (BattlePlace, BattleBuild, BattleSuspend)
aren't carried out on the battle map: they're passed to the war map's lockstep (`BattleMap::TakeForwarded`), carried
out by the war map on both machines, and the constructions this player placed come back to the battle map they're
on (`TakeVisitPlaced`, `AddPlaced`). `MatchVisit` tells the other player: while either player is on a battle map
the match stays paused (entering pauses it, should a resume have crossed it), and a resume, a speed or clock change,
Advance Time or a battle's start are refused with a note ("Not while a player is on a battle map..."); the other
player sees "The other player is on a battle map." Leaving (Return to Warmap, or Battle Options' bottom button)
goes straight back to the war map. While paused, the maps' view goes on (`WarMap::PausedUpdate`,
`BattleMap::PausedUpdate`: the popup, scrolling, the placement tool) and the commands are carried out.

**The clock in a match**: the time switch turned off by what a player does (a press on the map, the popup, the
research screen, an event box) only counts under the "as the original" speed option, where it's that player's own
vote (`WarMap::AutoStop`); with the other options it would have stopped both players' clocks at every click.
Backspace, the slider, the digits and the calendar are the clock's controls.

**Out of step: the recovery.** When the checksums differ, the host's game is taken for both: the host sends its war
map as a save (`MsgResync`, with the broken bridges), both build the war map again from those bytes (the clock
stopped: the save doesn't keep it running), and the match goes on from the next war map stage. In a battle the
host's battle is settled first (as Auto Resolve, from the host's battle map) and the joining player's battle left.
The joining player's game, finding it first, stops and asks (`MsgResyncAsk`). A note says so on both. The protocol
is version 2.

**What could put them out of step, found and fixed** (each tested with two processes, the joining player's screen at
1920 x 1080):
- An event raised while a box was up waited for the player to close the box, and some change the game when they
  run (a battle marked in its sector, a pod's mark, the ending): in a match those effects happen as the event is
  raised (`WarMap::EventEffects`), the box, message and sound waiting as before. The pod's event also took "a
  Martian sector" by the screen's faction; now by the simulation's.
- The battle popup's Suspend / Resume changed the war map at once: now a command (BattleSuspend).
- The war map's route curves (where a travelling counter stands), the bridges' slopes and the scenery's circles
  used the C library's arctangent, arcsine, tangent, hypot, sine and cosine, which can differ in the last place
  between systems: now core/DetMath.h's (fdlibm's arctangent; the arcsine and tangent from it and the sine and
  cosine; the length by a square root, which IEEE makes the same everywhere). A unit test pins their bits, so
  GitHub's Windows and macOS runs show any system that differs.
- Checked and clean: no unordered containers in the game, the one sort in the game has a full ordering, no other
  library maths in what the game computes, rand() only the engine's own.

Not reproduced here: a desync on two real computers. If one shows, both players' WoWEngine.log (the stage and tick)
and saves are what's needed; the recovery should carry the match on meanwhile.

### Phase 4: menus and setting up a match
- (The menus are named with the original's own captions since update 286: Network Campaign, Start Network Game, Join
  Network Campaign, Load Network Campaign; the names below are the plan's.)
- N4.1 **Multiplayer** on the main menu (no "Enable Network Version" needed; MODERN.md "Game modes"): Host Game,
  Join Game, Load Multiplayer Campaign.
- N4.2 Host Game: the match options screen (campaign, side, speed control, pause, Modern Gameplay rules, Skip
  briefings, direct or relayed, the port or the game's name), then Waiting for Player (the original's 0x406B30),
  showing the address and port or the relay code.
- N4.3 Join Game: the LAN list (the original's session list, 0x407110, refreshed every second), the relay's list,
  and a field for an address or a code; then the host's options shown with Accept and Back.
- N4.4 The start: the host's start file or save sent whole and both games built from those bytes; a civil war's
  two sides as the two players; each player's side's screens, sounds and texts on their own machine.
- N4.5 Saving: both games save the match in a slot of their own, in the engine's save form with a multiplayer tag
  and the match options; the war map's saves and the save after a battle as in single player.
- N4.6 Load Multiplayer Campaign: the host picks a multiplayer save, hosts it, and sends it; the joiner plays the
  side the save says.
- N4.7 The new texts in the five languages (menus, options, questions, messages).

### Phase 5: the war map in a network game
- N5.1 The clock by the speed option (Original, Host, Either, Agreed), with the calendar's flash while waiting and
  the question box for proposals.
- N5.2 Pause by the pause option; the war map's menus, the research screen and the information pages local.
- N5.3 Each side's own view: the fog and intel, its research, its messages and critical events, its counters.
- N5.4 Cheats off (byte_4D256C), the developers' switches off; the Modern Gameplay rules the host's for both.
- N5.5 The campaign's rules as in single player from the shared seed: the pods, the endings (the winner's and
  loser's movies on each machine), a civil war's research rules.

### Phase 6: battles in a network game
- N6.1 Entering together: the briefing on each screen (or both skipped); the battle map starting on the same tick
  once both have left the briefing.
- N6.2 Each player commands their own side; the battle AI plays neither side; the reinforcements and retreats as
  commands.
- N6.3 Pause in battle by the pause option; the Battle Options menu local otherwise.
- N6.4 Return to Warmap: one player leaving asks the other (or both leave, as the original's battle end);
  Auto Resolve by agreement in a network game.
- N6.5 Leaving together: the debriefing on each screen, back to the war map on the same tick, the save.

### Phase 7: finishing
- N7.1 Chat: a line typed after Enter (T in battle), shown with the messages on both maps.
- N7.2 The headless two-player test: two engine processes and a relay on one machine, host and join by script, a
  campaign started, the clock run, a battle fought, checksums compared to the end.
- N7.3 Docs: NETWORK.md as built; README-MULTIPLAYER.txt for players (direct connect and ports, the relay and codes,
  the match options, mixed systems); TESTING.md.
- N7.4 Later, if wanted: more than two players (a civil war's sides shared, or a third side), joining from a save
  mid-match, spectators.

## Order and size

Phases 0 and 1 are the bulk (every action in both maps moved onto commands) and change nothing that's seen; they
make the single-player game, replays and the network game one thing. Phase 2 is tested inside one process before
any socket exists. Phases 3 and 4 are the visible network game, the relay among them; 5 and 6 make a campaign and a
battle playable; 7 finishes it.
