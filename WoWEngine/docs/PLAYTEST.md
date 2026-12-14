# Playtesting by agents

How an agent plays WoWEngine headless, in turns, and how two agents play a network match against each other to
find bugs (the owner's idea, update 298). Written for the agent that plays: read all of it before the first turn.

## The game in brief

Jeff Wayne's The War of the Worlds (1998), rebuilt. Two sides, the Humans and the Martians, fight for the 30
sectors of Britain in 1898. Two maps:

- **The war map**: Britain in sectors, each held by a side or nobody. Your units are *counters* (small round
  icons, several to a sector). You move counters between neighbouring sectors, build in your sectors, research
  new weapons, and the calendar (top right) runs the time. Resources (coal, oil, steel for the Humans; the
  Martians' are their own) come from resource buildings in your sectors.
- **The battle map**: one sector's land, seen from above at an angle. When both sides' units are in one sector, a
  battle is fought there: you select units and order them to move and attack. A battle ends when one side has
  nothing left there, or retreats, or the players agree on Auto Resolve.

In a **network match** both players run the whole game, step by step, and only pass each other their orders, so
every order is carried out on both computers at the same tick. The host plays the side it chose; the joining
player's game switches to the other side by itself (or the same, in a civil war). Some things are asked of the
other player (by default: changing the clock's speed, pausing and resuming, leaving a battle): a question opens
in a box at the bottom of their screen, which they accept (Enter, or its button) or decline (Escape). Unanswered,
it lapses after 30 seconds of the match's time.

The player's guide is `readme/README-MULTIPLAYER.txt`: read its "Playing" section.

## Playing in turns

The engine is started with `--agent <folder>`. Every turn it writes, in that folder:

- `step-NNNN.png`: the screen (640 x 480). Look at it every turn.
- `step-NNNN.txt`: the state as text (below). Read it every turn: it has the screen points to click.

then waits for `keys-NNNN.txt` (the same NNNN). Write the turn's keys there, comma separated (or one to a line).
The engine carries them out, lets the game run on (30 updates, a second of game time; in a match, until the match
reaches the next multiple of 30 ticks), and writes turn NNNN+1. `quit` ends the session.

**Keep your own helper scripts in your own folder** (beside your `turns` folder): several agents may be playing
at once, and a script left in a shared place gets overwritten by another's.

Wait for a turn's files like this (both engines are slow to start; a turn can take a while when the other player
is thinking, since the match only goes on when both have played their turn):

    until [ -f turns/step-0003.txt ]; do sleep 1; done

**In a match, keep playing turns**, even empty ones (an empty keys file is a valid turn): the other player's game
can't go on while yours waits.

### The keys

| Key | What it does |
|---|---|
| `click:x:y` | moves the mouse to x,y and clicks the left button |
| `move:x:y` | moves the mouse (some things only react to the mouse being over them: the war map's route preview) |
| `down:x:y`, `up:x:y` | the left button pressed or let go at x,y (a drag: `down`, then `move`s, then `up`) |
| `rdown:x:y`, `rup:x:y` | the right button pressed or let go (popup menus: below) |
| `wait:n` | n updates (30 a second) in the middle of a turn: a popup needs `wait:10` after `rdown` to open |
| `sleep:n` | (round 543) updates for n milliseconds of real time: for work done on another thread (an earth being made in the Earth editor or a Multiverse game's start), which `wait:n` alone runs past |
| `enter`, `escape`, `space`, `tab`, `backspace`, `up`, `down`, `left`, `right`, `home`, `pageup`, `pagedown`, `insert`, `delete` | keys |
| `a` ... `z`, `0` ... `9` | letter and digit keys; `=text` types text (spaces and capitals too: `=Hello there`) |
| `pause` | the Pause key (P does the same in a match) |
| `f1` ... `f9` | function keys |
| `shift`, `ctrl` | hold that key for the keys after it; `nomods` lets go |
| `hold:name`, `let:name` | (round 633) a key by SDL's name (`hold:W`, `hold:Left Ctrl` is not a modifier here: use `ctrl`) pressed and kept down, then let go: walk about's walking reads keys held |
| `netwait` | waits until the match is playing (the first turn, only) |
| `quit` | ends the session |

Coordinates are the picture's (0,0 top left, 640 x 480). **In keys they're written `x:y`** (`click:313:211`);
the state file prints them `x,y`, and a comma in a key splits it in two (`click:313,211` clicks at 313,0). Words
the engine didn't understand are listed at the top of the next state file.

Keep the mouse away from the picture's edges at the end of a turn: within a few pixels of an edge the map
scrolls, for the whole of the turn's ticks.

### The state file

    step: 4
    screen: 0x8A                      the screen: 0x8A war map, 0x71 battle map, 0x90 main menu, others are menus
    side: Martians
    match: joined, playing, stage 1 (war map), 123 ticks run[, paused][, you are visiting a sector]
    note: The other player agreed.    the match's notes since your last turn (answers, chat, warnings)
    question from the other player: "..." (Enter or Y accepts, Escape or N declines)
    date: 01/09/1898 04:00, clock running, speed 5   (the calendar's switch: while the match is paused, the
                                      match line says so and nothing moves, whatever this says)
    view: units (camera 150,324; picture 640 x 480)
    box: "The other player asks to set the speed to 5." / "" (its button at 298,439; Enter presses it, Escape cancels)
    popup (...): each item and where it is
    build list (...): each item, where it is, and whether it's greyed
    messages (newest last): the war map's message lines
    your sectors: 3 Sector 3,         (the Martians' text names sectors by number)
    the other side's: 5 Isle of Man, ...
    your counters on screen (x,y the counter's middle, to click; * selected):
      *Scout Machine - 1st Gen x1 at 407,168 in 3 Sector 3 (travelling)

On the battle map instead: the sector, whether the battle is on, your groups (with screen points, * selected,
"off screen" if not in view), the other side's groups in view, its popup and the Build List. On a menu, its
buttons and where to click them (`buttons:`). Whether a building's place is good (green) or not (red) shows only
in the picture.

## The war map

- **Select** a counter: click it (its point in the state file). Several: drag a box round them (`down`, `move`,
  `up`). The selected have a gold ring.
- **Move**: with counters selected, `move:` the mouse onto a neighbouring sector (an arrow shows the route), then
  `click:` there. The counter travels while the clock runs; with the clock stopped it doesn't move. As in the
  original, a move needs a command building (Command Post, the Martians' Communications Centre) at one end of
  the route: from a sector without one there's no arrow and the click does nothing. Give one move order a turn.
- **The clock**: a digit 1-9 sets the speed (0 is 10) and runs it; Backspace stops it. In a match with "agreed"
  speed (the default) a speed change is asked of the other player first.
- **The popup**: `rdown` on one of your counters or sectors, `wait:10`: it opens, and the state file lists its
  items. In the next turn `move:` onto an item and `rup:` there. Items: Cancel; on a construction vehicle or a
  factory, Build (the Build List); Information; Retreat (on a travelling counter); and in a match, on your own
  sector, "View map (sector)" (below).
- **The Build List** (from the popup's Build): the state file lists the items. A factory's units can be ordered
  here; a construction vehicle's buildings are greyed here (they're placed on the battle map, through View map),
  unless the Modern Gameplay option "Building from the war map" is on. A click on the map closes it (Escape opens
  the war map's menu instead).
- **Event boxes** ("Pod landed", "Unit/s arrived", "Defend"/"Attack"): while one is up it has the keyboard and
  the mouse (as in the original): digits, the popup and clicks on the map do nothing, Enter presses its button
  (a battle box's starts the battle) and Escape closes only those that can be cancelled. A box can move the view
  to its sector, before or after Enter, so the next turn's points are different: read the state file again
  before clicking. At a high speed they come often.
- **The minimap** (bottom right of the war map): a plain click doesn't move the view; press, `wait:3`, let go
  (`down:x:y,wait:3,up:x:y`).
- **Views**: F1 units, F2 constructions, F3-F5 resources (Space steps through them). The counters listed are the
  view's.
- **Research**: R opens the research screen (Escape back).
- **Escape** opens the war map's menu (Escape again closes it); its options include Pause Match in a match.
- **Battles**: when your units and the other side's meet in a sector, a box asks you to Attack or Defend (Enter).
  Either player's answer starts the battle for both. Each player has a briefing screen first, which goes by
  itself after a second (`[Briefing] Delay`, as in the original), so a turn usually passes it without you.

## View map (a match: building in your sector)

In a match, "View map (sector)" on the popup of one of your sectors takes you to its battle map to build. It needs
the match paused: unpaused, it asks the other player for the pause (or pauses, if either player may), and the map
opens once the match is paused. While you're there, the match can't be resumed (you're told so). On the battle
map, select your construction vehicle (Humans) or Handling Machine / Digging Mechanism (Martians), right-button
popup on it, Build, pick a building in the list (listed in the state file), then click the ground where it shows
green. Return to the war map with the popup's Return to Warmap (with nothing selected) or the bottom button of
Escape's menu (Battle Options), which reads Return to Warmap on a visit.

## The battle map

- **Select**: click a unit, or drag a box. The icons along the top are your groups: click one to select it.
- **Deselect**: a quick right click (`rdown` and `rup` at once, no wait) cancels the selection; a left click on
  the ground with something selected is a move order, not a deselect.
- **Move**: with units selected, click the ground. **Attack**: click an enemy unit.
- **Scroll**: the arrow keys, or click the minimap (bottom right).
- **The popup**: `rdown` + `wait:10` (on a unit: its orders and specials), then `move` and `rup` on an item. With
  nothing selected it offers Return to Warmap only once one side has no units left on the map, as in the
  original; otherwise just Cancel.
- **Leaving**: Escape opens Battle Options; its bottom button is Auto Resolve Battle. In a match, Return to Warmap
  and Auto Resolve Battle are asked of the other player.
- The Martians' text names some of their weapons in their own way ("KrK Rapid Heat Ray"): that's the game's.

## What to look for, and how to report it

You're testing, not trying to win. Play sensibly, try the features your brief names, and note anything wrong:

- the game stopped going on (the match says playing but the date or ticks don't move, or "Waiting for the other
  player" for many turns while the other agent is playing);
- "The two games are out of step" (a note), or the match ended;
- something you were told you can do that didn't work (an item greyed, a click that did nothing, a question that
  never reached the other player);
- things on the screen that look wrong (units on land that should be on water, things in the wrong place, broken
  pictures, text missing);
- a box or popup you couldn't get out of.

Only one question is open at a time: asking while the other player's question waits for your answer, or while
your own still waits for theirs, is refused (you're told which); answer it, or wait for the answer, first.
Y and N answer a question in the box at the bottom as well as on the line at the top.

For each: the turn number, what you did (the keys), what you expected, what happened, and the step files that
show it. Your engine's log is `engine.log` beside your `turns` folder; `checksums.txt` there is the match's state,
tick by tick, which the two games' must agree on.

## Running a match (for whoever sets one up)

    WoWEngine/tools/playtest.sh <engine> <game folder> <work folder> <port> [human|martian] [0 new campaign | 1 civil war]

makes `<work>/host` and `<work>/join` (each a copy of the game, hard-linked, with its own ini and SaveGame) and
starts both engines; each player's turns are in `<work>/<player>/turns`. Give each agent its folder and this file.
`SPEED_CONTROL` and `PAUSE_CONTROL` in the environment set the match's rules (README-MULTIPLAYER.txt "Hosting a
match"); `WOWENGINE_MATCH_SEED` fixes its seed. Afterwards, compare the two `checksums.txt` (each line: N, the
stage, the tick, the state's hash): a line that differs is where the games went out of step.

The engine's side of this: `--agent`, `--agent-step` (main.cpp), `FrontEnd::AgentState`, `WarMap::AgentSummary`,
`BattleMap::AgentSummary`; a match in agent mode waits half an hour for a quiet player (`SetPatientMatch`)
rather than a minute.
