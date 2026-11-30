WoWEngine: Skirmishes
=====================

Skirmish is on the main menu, under Custom Campaigns. A skirmish is made from a seed: the same seed and settings
always make the same skirmish, on any computer, so a seed can be shared ("try 4F2A-91C3-0000-1").

Two kinds (the first row of the menu):

  One battle       a built-up base and the force sent against it, in one sector. Fight it, then see the result.
                   Nothing is saved and no campaign is changed.
  Random campaign  all thirty sectors of Britain made from the seed. It goes through Start New Campaign (pick a
                   save slot; its name is its seed's) and then plays and saves as any campaign.

Each row steps through its values when clicked; "random" leaves it to the seed:

  You              your side, and whether you defend the base or attack it (one battle, one row); in a random
                   campaign, just your side. The game switches to that side, as H on the main menu does
  Sector           which of the thirty (one battle)
  Time             the hour of the day: night battles are dark, and lit by the vehicles' lights
  Forces           small, medium or large armies
  Base             an outpost, a base or a fortress: how much of the sector's own building plan stands (one battle)
  Britain          evenly held, you ahead, you behind, or the enemy holding only a foothold (random campaign)
  Weapons          each side's generation, 1, 2 or 3: its machines and research ("yours 2, theirs 3")
  Units per counter  the game's own, or 2 to 256 machines to every unit (very large numbers are slow)
  Seed             the seed's code: type one to play it, or New seed for another; then Start

After a battle: Again plays the same seed, A new seed plays another with the same choices, and Watch it again
replays the battle you just fought, order for order. The menu's "Watch the last skirmish again" does the same.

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
multiplayer save among them (not while it's being played). H does nothing on the maps outside the editor. A network
match never offers it.

Each save gets a small file beside it, <save>.rules, with a code for the rules it was played with (the settings
that change play). The same code means the same rules. It is a way to tell, not a lock: your files are yours to
change.
