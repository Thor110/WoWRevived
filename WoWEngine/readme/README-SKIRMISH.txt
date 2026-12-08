WoWEngine: Skirmishes
=====================

Skirmish is on the main menu, under Custom Campaigns. A skirmish is made from a seed: the same seed and settings
always make the same skirmish, on any computer, so a seed can be shared ("try 4F2A-91C3-0000-1").

Three kinds (the first row of the menu):

  One battle       a built-up base and the force sent against it, in one sector. Fight it, then see the result.
                   Nothing is saved and no campaign is changed.
  Random campaign  all thirty sectors of Britain made from the seed. It goes through Start New Campaign (pick a
                   save slot; its name is its seed's) and then plays and saves as any campaign.
  Experimental: Multiverse
                   a whole new earth made from the seed: its land, coasts, sectors, borders and names, and the
                   two homes, with as many sectors as the Sectors row says (2 to 50, or random). Then a random
                   campaign on it, as above. Its battles are fought on the original game's battle maps for now,
                   each sector borrowing one (the homes London's and the Martians' landing). Its saves go in
                   GameSave, beside SaveGame (only WoW Engine loads them; the README.txt there says so), with its
                   settings beside each save, so loading it makes the same earth again; "Resume a Multiverse
                   game" on the Skirmish menu lists them. Martian pods land on it only with
                   [Modern] "Pods on made earths" = 1, or pods= in its line (Ctrl and the wheel over the earth).
                   Its Earth row (marked Custom: in red) opens the earth editor: the earth drawn beside its settings
                   (seed, sectors, size, land, islands, roughness), made again as you change them (click a row, roll the mouse
                   wheel over it, or left and right; on the seed's row the wheel runs through earth after earth).
                   Fractal picks one of the fractal templates (the wheel runs through them; Fractals folder;
                   chart.txt there lists them) and the row under it what it does to the earth (raises the land, cuts the
                   sea or bends the borders) and how strongly. Files holds the rest: the seed files, the dumps and
                   the pack for the original game.
                   War map editor (or a double click on the earth) shows the earth as the war map does: drag a
                   sector to move it, A adds one, Delete cuts one, + and - size it, [ and ] change its shape,
                   a border line dragged moves it, M merges a sector into its neighbour,
                   the wheel over a sector grows or shrinks it (Shift: its whole side), neighbours follow a
                   dragged sector like jelly (J off), one dragged to sea becomes an island, L the land's pull,
                   R resets the hand edits, N a new seed,
                   H the other side's look,
                   Backspace steps back through every change, Escape back to the earth editor.
                   From there: play it, dump its seed to Multiverse\Seeds\<seed>.txt, or dump it as a mod
                   (Mods\Multiverse <seed>\, with its seed and its war map as pictures). Seed file reads back the
                   seeds in Multiverse\Seeds, yours and any mod's. Pack for the original game makes the earth's
                   30 battle maps (with their mini-maps, and each sector's scenery kept off the new water) into
                   Multiverse\For the original game\<seed>\: keep a copy of the original game's MAPS and DAT folders,
                   then copy its MAPS and DAT over them (about a minute to make; only the battle maps, as the
                   original's war map is part of WoW.exe; anything past its limits is noted in red). With islands, remember the Martians have no
                   boats: only their fliers cross the sea. The British Isles (Translate) with Sectors past 30
                   break the original's sectors into smaller ones inside their own borders; the drawing's Break up
                   (More tools) cuts one sector into 2-4 parts. Battle map sizes: by sector size gives each
                   sector the original map nearest its size (mapscale=1); the note under the earth says how many
                   are far off. Battle maps: made (experimental) gives each sector a
                   battle map of its own, made the first time it's fought on: new hills and water, painted with an
                   original map's ground; no trees or buildings of its own yet. Made battle maps' size (100-200%,
                   mapgrow=) makes them larger than the map they borrow, everything on them spread out to match.

Each row steps through its values when clicked; "random" leaves it to the seed:

  You              your side, and whether you defend the base or attack it (one battle, one row); in a random
                   campaign, just your side. The game switches to that side, as H on the main menu does
  Sector           which of the thirty (one battle)
  Sectors          how many the earth has (Multiverse)
  Time             the hour of the day: night battles are dark, and lit by the vehicles' lights
  Forces           small, medium or large armies
  Base             an outpost, a base or a fortress: how much of the sector's own building plan stands (one battle)
  Britain          evenly held, you ahead, you behind, or the enemy holding only a foothold (random campaign)
  The earth        (random campaign, beside the menu) drag a dotted home to another sector; the mouse
                   wheel over a sector makes it more yours or theirs, 25% a step (green, grey, red;
                   darker is weaker), over the bar under it every sector at once (homes=, leans=);
                   Swap HQs under the bar trades the two homes; a double click on a sector opens its
                   battle map in the editor, Leave area comes back here; with Shift the wheel over the
                   bar sets the neutral share, with Ctrl the balance, over the bar's ends each side's
                   weapons; Shift over the earth the hour, Ctrl pods (a made earth); over a home the wheel
                   sets its own strength, 25% to 300% (homestrength=); a home can't go on a lone island
                   unless More choices, Homes on islands: on
  Opening battle   (random campaign, More choices) none, your home attacked, or the front (one of the
                   enemy's sectors beside yours, for you to take): the game opens on that battle, then the
                   war map carries on. opening=home, opening=front or a sector's number in the line
  Pods             (random campaign, More choices) the Martians' pods in this game: how many in all
                   and a pod every so many hours, or as the settings (Modern Gameplay's rows); kept
                   with the save. pods= and podhours= in the line
  Weapons          each side's generation, 1, 2 or 3: its machines and research ("yours 2, theirs 3")
  More choices     (one battle) a page of its own:
                     Attackers' strength  100% to 400% of the forces' size (200% unless you change it: the
                                          defenders have their base as well); past the sector's room for
                                          counters, each counter stands for more machines (up to 6,
                                          9 at 300%, 12 at 400%: those are slower)
                     Defenders' units     none, 30%, 60% (the first skirmishes'), 100% or 150%
                     Attackers come from  random, or one of the chosen sector's neighbours
                     Attacking units,     a page for each side's force, one faction at a time (Show the
                     Defending units      Humans / Martians for the other): each unit type with a tick
                                          (untick it and it never comes) and beside it its number,
                                          from the seed or exactly 1 to 20 counters (click to step it;
                                          a number set comes first, the rest is drawn). Builders are in
                                          red. "All from the seed again" clears the page. In the line:
                                          attackunits=65:3,62:0 (type:count, by first generation)
                     Builders drawn       how often a builder the seed draws is kept: 0% to 100%, 10%
                                          unless you change it, so they rarely invade (builders=)
                     Units per counter    the game's own, or 2 to 256 machines to every unit (very large
                                          numbers are slow)
                     sides=3 or sides=4: the computer's attackers split into two or
                                          three sides, each coming in its own way and in its own colour,
                                          fighting you and each other (a battle where you defend)
                     teams=010 or teams=0101 after sides=: a digit per side, yours first;
                                          sides with the same digit fight together (light blue on the
                                          minimap when on your side)
                     Sides (More choices)  2 to 4 sides: attacking you, or a base each ("dual fortress": every
                                          side a base and an army on one battle map), with their teams
                                          (1 is yours: "1+3 v 2+4" two against two); in the line sides=,
                                          bases= and teams=
  Seed             the seed's code: type one to play it, or New seed for another; then Start

After a battle: Again plays the same seed, A new seed plays another with the same choices, and Watch it again
replays the battle you just fought, order for order. The menu's "Watch the last skirmish again" does the same.

Network skirmishes: Network Campaign, Start Network Game, Campaign: Skirmish. "Set up the skirmish" opens this menu; set it up
as you like (sides, bases, teams, forces, units, a typed or saved seed) and press "Use for the match", then Host. The
other player joins as for any match and sees the skirmish's line before accepting. You are side 1 and they are side 2;
sides 3 and 4 are bots, played by the computer on both machines. sides=4 teams=0011 is you two against two bots,
sides=4 teams=0101 each of you with a bot, bases=2 a base each. Either player starts the battle from the battle box;
when one team is left the match ends for both.

Bots: with more than two sides, More choices has Computer sides. "One player for all" is the original's way, one
computer player for every computer side; "each its own player" (bots=own in the seed line) gives every computer side
its own, defending its own base and going out for the other teams' bases, so rival bots fight each other too and an
allied bot attacks your enemies. In a network match each bot has its own as well. Modern Gameplay's Computer player
depth (1-10) makes each bot attack at once rather than wait for a lead.

Watching: Options, Display Settings has Watch in 3D (the demo battles and replays in the 3D view), Replay clock (a
replay at the war map clock's speeds) and Hide the HUD (F9 in any battle). The third and fourth sides' colours are
under Colours, More colours.

Files (in SaveGame):
  Skirmish.txt            one line for every skirmish played: the date, the seed and settings, the result, and
                          the rules it was played with (rules=, the same code as a save's .rules)
  Skirmish.rec            the last battle's record (its settings and every order), for the replay
  Skirmish.previous.rec   the one before

The editor
----------

Any single-player game can be opened so that both sides are yours, as people once did by renaming a save from Human
to Martian and back. In a game, press Escape: "Editor" is below Modern Gameplay. With it on, H switches the side you
order and see, on the war map and in battles, and "The other side" chooses whether the computer still plays its side
or not at all. From the main menu, Options, "Save editor" opens any of your saves straight into the editor, a
multiplayer save among them (not while it's being played). H does nothing on the maps outside the editor, unless Side swap is on (Game Options, Modern Gameplay, Computer player; [Modern] "Side swap" 1 or 2) in
WoWRevived.ini. A network
match never offers it.

Making a campaign: the save editor's first row, "Make a campaign", explains the steps and offers a start: the
Humans' or the Martians' start, or a random map from a seed (the same seed and side always make the same map, as
the Skirmish menu's Random campaign does). It opens in the editor; change what you like, then in the war map's menu
(Escape) choose "Save as a campaign", type its name and author, and "Save it". Two files are written in the
Campaigns folder of the main folder, <name>.000 and <name>.txt, and the campaign is offered under Custom Campaigns
straight away. In a Multiverse game in the editor, a sector's Edit sector menu can make it either side's home: its
base moves with it, the earth is made again, and Undo (Ctrl+Z on the map) puts it back. README-CUSTOM-CAMPAIGNS.txt says what else it can have: a briefing, movies, its own colours. (A civil
war's save can't be made a campaign yet.)

Each save gets a small file beside it, <save>.rules, with a code for the rules it was played with (the settings
that change play). The same code means the same rules. It is a way to tell, not a lock: your files are yours to
change.
