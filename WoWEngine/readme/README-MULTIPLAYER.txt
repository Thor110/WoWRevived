WoWRevived multiplayer
======================

Two players, one on each side: the Humans and the Martians, over the war map and every battle. (A civil war is
played by two players of the same faction.) Each player runs WoWEngine on their own computer, as their own side:
the host plays the side WoWEngine is on (started from WoWLauncher as that side, or switched with H on the main
menu), and the joining player's game switches itself to the side the match needs: the other side, or the same one
in a civil war. The Accept screen says when it has. H on the main menu switches back afterwards (H also works
on the Network Campaign menu, the CD Player, Resume Campaign and Custom Campaigns).

Network Campaign is on the main menu, below Skirmish (the original game's own captions: Network
Campaign, Start Network Game, Join Network Campaign, Load Network Campaign).

Hosting a match
---------------

Network Campaign, Start Network Game. Click an option to change it:

  Campaign       a new campaign, your side's civil war, a skirmish (Set up the skirmish: README-SKIRMISH.txt)
                 or one of your side's custom campaigns (in the
                 Campaigns folder; the other player needs it there too for its own movies and looks, but
                 the match plays without it)
  Side           (a civil war) the side you play: the other player plays the other
  Speed          who sets the war map's clock:
                   as the original - each player's time switch is a vote, and the clock runs at speed 10 when
                                     both are on (the calendar flashes while one player waits for the other)
                   the host's      - only the host's switch and speed count
                   either player's - either player's change goes for both
                   agreed          - a change is asked of the other player, and made when they accept
                   constant        - the clock runs at the speed the host picks (Constant speed, 1 to 10)
                                     for the whole match: nobody's slider, time switch or Advance Time
                                     changes it, so there's no stopping and starting (pausing follows Pause;
                                     the default)
  Pause          off, either player, or agreed (pausing and resuming are asked of the other player)
  Briefings      shown, or skipped (straight into the battle and back)
  Connection     direct, or through a relay server (see below)

Then Host. The waiting screen shows what the other player needs: your address and port for a direct match, or a
four-character code for a relayed one. When they've joined and accepted, the match begins on both computers.

Your settings that change the game (the [Tweak], [Vehicles], [BattleMap] and [Game] sections, and the Modern
Gameplay options) are used by both games for the whole match. The other player's own settings are left alone
and come back afterwards.

Joining a match
---------------

Network Campaign, Join Network Campaign. Type the host's address (with :port if it isn't 29898), or the relay's
code, and click Join. A match hosted on your own network is listed there by itself. You're shown the host's
match (the campaign, the sides, the options); Accept to play it.

Direct or relayed
-----------------

Direct: the host's computer must be reachable on TCP port 29898 (the Port line in Start Network Game changes it). On the
same network that's usually so; over the internet the host forwards the port on their router. Matches on the
same network are announced on UDP port 29897.

Relayed: both players connect out to a relay server, so neither forwards anything. Set Connection to "through a
relay" and type the relay's address in Start Network Game or Join Network Campaign (both players the same one).
Anyone can run a relay: see README-RELAY.txt.

Playing
-------

Both computers run the whole match, step by step, and pass each other only the players' orders, so an order is
carried out a tenth of a second after it's given, on both computers together.

  - Your menus, the research screen and the information pages are your own: the match goes on behind them
    (unless it's paused). P or the Pause key, or Pause Match in the war map's menu or in Battle Options, pauses it as
    the Pause option allows.
  - The event boxes are your own too, and don't stop the clock in a match. Nor does a click on the map, the
    popup or the research screen, unless Speed is "as the original" (where your switch is your own vote).
  - "View map" in one of your own sectors' menus (hold the right button on the sector, or on your units there)
    takes you to its battle map to build there. It needs the match paused: if it isn't, it asks the other player
    for the pause (or pauses, if either player may), and the map opens once the match is paused. What you place
    is ordered for both games. The match can't be resumed, the clock run or a battle started until both players
    are back on the war map (you're told if you try); the other player sees that you're there.
  - Two copies on one computer (for trying it out): a question opens in the other copy's window, so look there to
    answer it.
  - A question from the other player (a speed change, a pause, leaving a battle) opens in the box at the bottom
    of the screen, as the game's messages do: its button (or Enter) accepts, Escape declines. With a menu or
    another box up it shows at the top of the screen instead: Y to accept, N or Escape to decline. Unanswered,
    it lapses after 30 seconds (as if declined).
  - Enter on the war map or in a battle (with no box up) opens a line to say something to the other player;
    Enter sends it, Escape drops it.
  - A battle box's Attack or Defend, from either player, starts the battle for both. Each player has their own
    briefing; the battle starts when both have left it.
  - In a battle, Return to Warmap and Auto Resolve Battle are asked of the other player. Once the battle is
    decided, Return to Warmap leaves it at once.
  - "Waiting for the other player..." shows when their computer has fallen behind. A minute with nothing from
    it ends the match.

Saving
------

Each computer keeps its own copy of the match in SaveGame\Network.001 on, saved as in single player (after each
battle, and when the match is left), with the match's options beside it (Network.nnn.match). The host can carry
on a match later: Network Campaign, Load Network Campaign lists the matches this computer hosted as this side.

Known limits
------------

  - Both players need the same release of WoWEngine, the same game data (OBJ.ojd, AI.ojd), the same mods and the
    same texture packs' models: the two games compare these before a match and refuse it, saying which part
    differs, if they don't match. The host's rules (the tuning, the Modern Gameplay rules, the battle grid, the game's
    updates a second) are used by both.
  - The two games must compute exactly the same things. Built from the same source with the same settings they
    do. Between different systems (Windows, Linux, macOS) they should, but that hasn't been shown for every case
    yet. If the two ever differ, "The two games are out of step" shows, the host's war map is sent to the other
    player, and both go on from it (a battle under way is settled first, as Auto Resolve, from the host's).
    WoWEngine.log has the tick: please send both players' logs.
  - Cheats are off in a match.
  - A match is a new campaign, a civil war, a skirmish, a custom campaign, or a match carried on.
