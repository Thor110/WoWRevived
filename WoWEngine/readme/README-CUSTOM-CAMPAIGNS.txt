WoW Engine - custom campaigns
=============================

A custom campaign is a small text file that says what kind of campaign it is and how it starts: a Human
or Martian campaign, or a Human or Martian Civil War, from the game's own start or from a start file of
your own, with or without the Martians' pods.


1. PLAYING ONE
--------------

Main Menu > Custom Campaigns (under the Civil War entry). (The Civil War entry itself asks which side to play;
a custom civil war's file says which sectors are yours, so it doesn't ask.)

The menu lists the custom campaigns for the side you started the game as: a Human game shows the Human
campaigns and Human Civil Wars, a Martian game the Martian ones. Pick one, choose a slot and a name as for
any new campaign, and it starts on the war map (with its own intro movie if it has one: section 3b).

"Resume Custom Campaign" at the top of the menu lists your custom campaigns' saves. The main menu's own
Resume Campaign lists the regular and Civil War saves only.

Seventeen come with the engine: three examples of its own,

    Quiet Skies (no pods)                  the Human campaign without the Martians' pods
    Human Civil War: The Highlands Alone   a harder Human Civil War: only the far north is yours
    Stranded (no pods)                     the Martian campaign without the pods

and WoWRevived's 14 custom campaigns converted to the engine's format (Dead London, The War in the Air, US to the
Rescue and the rest), each with its own briefing.


2. WHERE THE FILES GO
---------------------

In a folder called Campaigns in the main folder, the one with Human.000 and Martian.000 in it:

    <game folder>\Campaigns\Highlands Alone.txt     a campaign (it must end in .txt)
    <game folder>\Campaigns\Highlands.000           a start file it uses (optional, any name)

The files are read each time the Custom Campaigns menu opens, so you can change one, go back to the main
menu and open Custom Campaigns again to see the change; there's no need to restart. A change is used by
campaigns started after it: campaigns already begun keep what they started with.


3. WRITING ONE
--------------

A campaign file is plain text, one setting per line, as "key = value". Anything after a # is a comment.

    name = Quiet Skies (no pods)     # what the menu shows
    kind = human
    pods = off

The settings:

    name    What the menu shows. Without it, the file's name (without .txt).
    author  Who made it: "Designed by <author>" heads its briefing (a campaign with an author and no
            briefing text gets a briefing of that line alone). Optional.

    kind    One of:   human   martian   human civil war   martian civil war
            Required: a file without a kind isn't shown.

    start   A start file in the same Campaigns folder, by its name only (no folder), for example
                start = Highlands.000
            Without it the campaign starts from the game's own Human.000 or Martian.000.

    pods    on or off: whether the Martians' pods land (human and martian kinds only).
            Optional: without it they're on. A civil war never has pods.

    pod count, pod hours
            How many pods land in all (0-999; the original's 8) and the hours between them (1-720; the
            original's 24). Optional: without them the player's own (Game Options, Modern Gameplay, Pods and research), or a
            mod's (its mod.txt, the same keys).

    pod sector, pod load, pod units
            Where the pods land and what they carry: a sector's number (0 drawn, as the original), one of
            the original's loads (0 drawn; 1 a Scout Machine, 2 Scout and Handling Machines, 3 Scout Machine
            and Digging Mechanism), or the unit types each pod carries (pod units = 62, 89, 91). Optional:
            without them the player's own or a mod's. Like the count and hours, the campaign's own always
            stand over the player's settings, so it plays as its maker set it.

    opening battle
            A sector's number (1-50): the campaign opens on that sector's battle rather than the war map,
            fought at once with what the start file has there (both sides need something in it), and the war
            map carries on when it's over. Make the sector's battle map by hand in the battle map editor (its
            ground, roads, scenery and forces kept with the start file) and it's the campaign's first level.
            Optional: without it the campaign opens on the war map, as the original's.

    hue humans, hue martians, hue civil war other side
            The campaign's own battle colours: each side's turned round the colour wheel, in degrees
            (0 to 359), as Game Options > Colours turns them. For example
                hue martians = 200
            Optional: without them the player's own colours are used.

A civil war also takes the same layout lines as DAT\CivilWar.txt (that file explains them), which say
how the start is split between the two sides:

    player  = 1 2 3 4    # these sectors' objects stay yours
    other   = rest       # these go to the other side ("rest": every sector not named elsewhere)
    neutral =            # these are emptied and belong to no one
    copy    = 30         # your home is given a copy of this sector's base (or: none)
    copy at = 468 540    # where on the war map the copy goes

Lines left out take the standard Civil War layout built into the engine. If you give any of player,
other or neutral, they replace the standard split together, so give every one you need. Your home is
always the Grampian Mountains (3) in a Human Civil War and London (30) in a Martian one. Sectors the other
faction held in the start file are always emptied.

Sector numbers:

     1 North Western Highlands    2 Isle of Skye               3 Grampian Mountains
     4 Strathmore                 5 Isle of Man                6 Argyll
     7 Southern Uplands           8 Edinburgh                  9 Galloway
    10 Northumberland            11 Newcastle                 12 Lake District
    13 Pennines                  14 Whitby                    15 Liverpool
    16 Nottingham                17 The Wolds                 18 North Wales
    19 Cotswolds                 20 Northampton               21 Fens
    22 South Wales               23 Bristol                   24 Oxford
    25 Essex                     26 Norfolk                   27 Cornwall
    28 Southampton               29 Dover                     30 London


3b. ITS OWN MOVIES, BRIEFING AND LOOK
-------------------------------------

A campaign can bring its own files, put beside its .txt in the Campaigns folder and named as it is. All are
optional. For a campaign file called "My War.txt":

    My War.intro.mp4     (or .smk)   played as the campaign starts
    My War.briefing.txt              its briefing: shown after the intro, before the war map, a page at a time
    My War.briefing.mp3  (or .ogg, .flac, .wav)  the briefing read out while it's shown (stops when the campaign
                                     begins); at the Master x Speech volume
    My War.outro.mp4     (or .smk)   played when the campaign is won, in place of the game's victory movie
    My War\                          new looks for its units and buildings, laid out as the TEXTURES folder
                                     (human\units, martian\buildings ...; see README-TEXTURE-PACKS.txt), used in
                                     its battles whether or not Enhanced assets is on

The briefing is plain text (UTF-8 or Latin-1). A blank line starts a new paragraph; long lines are wrapped.


4. START FILES
--------------

A start file is a saved campaign in the game's own form, so you can make one with a save editor
(WoWViewer's) from a copy of Human.000 or Martian.000, or copy one of your own saves (SaveGame\Human.003,
say) to begin from where it stood. Any name and extension will do. The engine's own editor helps here too:
Options, Save editor opens a save with both sides yours to move, build and fight with (README-SKIRMISH.txt,
"The editor"), and a custom campaign can be hosted as a network match (README-MULTIPLAYER.txt).

The quickest way: Options, Save editor, "Make a campaign". It starts from the Humans' or Martians' start, or from
a random map made from a seed, opens it in the editor, and the war map's menu then has "Save as a campaign": type
a name and an author and it writes <name>.000 (the start file) and <name>.txt (the campaign file, with comments
for the colour lines and the briefing) into the Campaigns folder. Edit the .txt afterwards as section 3 says, and
add a briefing or movies as section 3b says. (A civil war's save can't be made a campaign this way yet.)

It must be your side's: a Human start file for a Human campaign or Human Civil War, a Martian one for the
Martians'. For a civil war, the layout lines above are applied to it as the campaign starts.

Battles one after another: in the editor, put both sides' units in a sector and it joins a list of battles,
fought in that order when the campaign is played (the first made, first), rather than by sector number. The
sector's menu in the editor says its place ("Battle: 2 of 3 when played"); a click moves it one sooner. The
list goes with the start file. (Game Options, Modern Gameplay, "Battles in the editor's order"; off, by
sector number as the original game.)


5. SAVES
--------

Custom campaigns are saved as SaveGame\Custom.001, Custom.002 and so on, up to Custom.999. Human and
Martian custom saves share the numbers, and neither side is ever offered the other's slot to replace.

A save carries its whole campaign. Everything a campaign is (the war map, the research, its kind and
whether the pods land) is in the save. The campaign file and start file are only read when a campaign
starts. So:

- you can pass a Custom.nnn save to someone else and they can play it without the campaign file that
  made it: they put it in their SaveGame folder as Custom.nnn, with a number they aren't using;
- a save made by the original game or a save editor can be played as a custom campaign the same way:
  rename it Custom.nnn and put it in SaveGame. It's listed under Custom Campaigns > Resume Custom Campaign
  for its side (not in Resume Campaign), and only in that side's game. Better still, make it a campaign's start
  file (section 4), so it gets a name, a briefing and its own files;
- a save copied through a text-mode transfer (an old FTP or e-mail program) has every line feed byte made
  two and won't load; copy it again as a binary file;
- Custom.nnn.campaign beside a save names the campaign file it came from, so its movies, briefing and new
  looks are found when it's resumed (when that campaign is in the Campaigns folder). Pass it on too;
- changing or deleting a campaign file doesn't change campaigns already begun.
- with the Modern Gameplay option "Bridges stay broken", the bridges destroyed so far are kept beside the save
  as Custom.nnn.bridges: pass that on with the save to keep them down.

Custom saves need this engine (version 0.2.5 from update 246, or later). The original game doesn't list
them and leaves them alone.


6. IF A CAMPAIGN DOESN'T APPEAR
-------------------------------

WoWEngine.log (beside the program) has a line for anything in a campaign file the engine couldn't read:

    Custom campaign Mine.txt: line 3: kind is human, martian, human civil war or martian civil war, not 'humans'
    Custom campaign Mine.txt: no kind: the file isn't offered

Check that:
- the file is in the Campaigns folder of the main folder and its name ends in .txt;
- it has a kind line;
- you started the game as the side it's for (a Martian campaign only shows in a Martian game).

When a campaign starts from its own start file, the log names the file it used:

    Custom campaign's start file: ...\Campaigns\Highlands.000
