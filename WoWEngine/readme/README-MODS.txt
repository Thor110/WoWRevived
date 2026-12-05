WoW Engine - mods
=================

A mod is a folder that changes the game's own files: its pictures, the battle map's units and buildings, the
sounds, voices and music, the movies, the battlefields' land. Any number can sit in the Mods folder; Game
Options, Mods turns each on or off.


1. WHERE THEY GO
----------------

A folder called Mods in the main folder (the one with Human.000 and Martian.000 in it), and each mod a folder in
it:

    <game folder>\Mods\Red Skies\           a mod
    <game folder>\Mods\Red Skies\mod.txt    its name, author and a line about it (optional)

Inside, the mod is laid out as the game's own files are, the same way Game Options, Colours, See them on their
models, Dump the game for reskinning writes the whole game (README-RESKIN.txt in that dump):

    dat\         files that replace the game's DAT ones (a .spr, a table), and the sprites' pictures as PNG
                 (README-OVERRIDE.txt: <name>.png, or <name>_frame_NN.png for a sprite of several frames)
    MAPS\        files that replace the game's MAPS ones (a battlefield's LANDnn.CLS heights and .ATM ground)
    SFX\         sounds, as WAV, OGG, MP3 or FLAC (README-SOUNDS.txt)
    VOX\HUMAN\, VOX\MARTIAN\   voices, the same way
    Music-Human\, Music-Martian\   the music, each track named as the game's ("02 Track02"), as WAV, OGG, MP3
                 or FLAC: tracks 2 and 3 play on the war map, 4 and 5 in battle, and the CD Player has them all
    FMV\, FMV-Human\, FMV-Martian\   the movies, named as the game's (RAGELOGO, TITLE, the briefings ...), as
                 MP4 (H.264 video, AAC sound) or SMK
    TEXTURES\    the battle map's units, buildings and scenery: a texture pack, and new 3D shapes
                 (README-TEXTURE-PACKS.txt)

The pictures shown as the game starts (legal1, legal2) and the menus' backdrops (humanbd, martbd) are sprites
like the rest: a PNG of the same name in the mod's dat folder, where the dump puts it, replaces each.

Where a mod has a sound, a track or a movie in more than one format, the first of these is used: WAV, OGG, MP3,
FLAC for sounds and music (MP4 before SMK for movies). A mod's music track is used before the game's whatever
its format: a mod's "04 Track04.flac" plays in place of the game's "04 Track04.wav". FLAC is lossless and about
half a WAV's size: the best choice for music kept exactly as made; OGG and MP3 are smaller still.

A mod needs only the files it changes. The quickest way to make one: dump the game, copy the files you mean to
change into a new folder in Mods with the same folders around them, and change them there.

mod.txt is plain text, a setting a line:

    name = Red Skies
    author = Someone
    about = The Martians' machines in red, and a darker sky

Without it the folder's name is shown.

A mod can bring its own colours too, in mod.txt, the same lines a save's .colours file has (each a turn of the
side's colours in degrees, 0-359):

    hue humans = 180
    hue martians = 90
    hue civil war other side = 150

And its own pods: how many the Martians get in all (0-999; the original's 8) and the hours between them (1-720;
the original's 24), over the player's own (a custom campaign's own over both; never in a network game, where the
host's rules count):

    pod count = 16
    pod hours = 12

And where they land and what they carry (round 475), over the player's own [Tweak] "Pod sector", "Pod load" and
"Pod units": a sector's number (0, or none given, one of the eight near the Martians' home drawn, as the original),
one of the original's loads (0 drawn; 1 a Scout Machine, 2 Scout and Handling Machines, 3 Scout Machine and Digging
Mechanism), or the unit types each pod carries, over the load (at most 16):

    pod sector = 7
    pod load = 2
    pod units = 62, 62, 91

And how its menus' pages fit its own backdrop, with Longer menu pages on (Game Options, Modern Gameplay): the
tallest the menus grow, in their own pixels (480 is a 640 x 480 menu's), the most rows a page any list shows, and
one list's own (saves, campaigns, mods, keys, save editor, units, research, seed keys). The player's own [Menu pages]
settings come first, and a limit only shortens a page, never past what fits the screen:

    menu room = 560
    menu rows = 10
    keys rows = 6

One list's own room comes before menu room, for a screen whose backdrop differs (saves room, campaigns room, mods
room, keys room, save editor room, units room, research room, seed keys room):

    keys room = 600

A mod can also give WoW Engine's own interface icons other pictures: UI-ICONS.txt beside the programs names each
icon by its role (cancel, repair, pause, play, download, ...) and the sprite and frame it's drawn from; a
UI-ICONS.txt in the mod's folder, with only the lines it changes, points any role at another sprite, the game's or
one the mod brings in its dat folder (docs/ARTWORK.md "Interface icons by role").

They're used in every game and editor started with the mod on (WoWEngine --map-editor opens the editors in them
too), under a game's own colours (a save's, a custom campaign's) and over yours from Game Options, Colours. The
first mod in the list that gives a side's colour wins.


2. TURNING THEM ON
------------------

Game Options (from the main menu), Mods: each mod with on or off; press one to change it. The change is used from
the next start of the game. A mod's pictures and textures are used whether or not Enhanced assets is on: turning
a mod on is asking for them.

Where two mods change the same file, the one higher in the list wins: a mod turned on goes below the ones already
on. The list is kept in WoWRevived.ini as [Mods] Enabled=<folder>|<folder>|...

WoWEngine.log names each mod it uses as the game starts ("Mod: ...") and each picture it uses ("Override: ...").


2b. STARTING WITH A MOD, FROM A SHORTCUT
----------------------------------------

WoWEngine.exe takes a mod on its command line, in place of the ones turned on in Game Options:

    WoWEngine.exe --mod "Red Skies"
    WoWEngine.exe --martian --mod "Red Skies" --mod "Loud Guns"

(the mod's folder name in Mods; --human or --martian picks the side as WoWLauncher does, the Humans without
either). Give --mod more than once for more than one mod, the first winning. A shortcut with this in its Target
starts the game with those mods and no others; the settings in Game Options, Mods are left as they were. A
name that isn't a folder in Mods is noted in WoWEngine.log and left out.


3. FOR ONE CUSTOM CAMPAIGN ONLY
-------------------------------

A reskin meant for one custom campaign doesn't need to be a mod: put its textures in a folder named as the
campaign's file, beside it in Campaigns (README-CUSTOM-CAMPAIGNS.txt, section 3b). They're used in that
campaign's battles and nowhere else.


4. SHARING
----------

Share your own changed files only, never the game's (a dump, or files copied from it unchanged). A network match
plays by the host's rules; each player's mods are only their own look and sound.


5. ONE FEATURE, TWO WAYS IN (AN EXAMPLE TO FOLLOW)
--------------------------------------------------

A good feature in WoW Engine is one rule with settings, reached in more than one way, each way a toggle. The
Martians' pods show it:

    the rule        A pod lands somewhere, carrying something: [Tweak] "Pod sector", "Pod load", "Pod units"
                    (a mod's "pod sector", "pod load", "pod units"; a custom campaign's own over both).
    on a timer      The original's: [Tweak] "Pods" and "Pod Interval (hours)".
    built           [Modern] "Pod requests" = 1: the pod at the end of a Martian vehicle factory's Build List,
                    a sector clicked on the war map for it, landing [Tweak] "Pod request hours" later.
    researched      [Modern] "Pod requests" = 2: "Pods from Mars" researched first (General Enhancements,
                    its own page "Landing Pods"), then built as above.

Every way in uses the same rule, so whoever sets it (the player, a mod, a campaign) sets it once for all of
them, and each way can be turned on or off without the others. When you make something new, ask whether it fits
the same shape: a missile strike, reinforcements, a supply drop or a scouting flight might be researched once
and then always there, or built each time it's wanted, with a target picked on the war map either way. Make the
thing itself one rule with its settings, then let each way in be a toggle over it, off by default, so the game
plays as the original until someone turns it on.

MENUS (round 559)

A mod can lay out the game's menus: put a WoWEngine.ini in the mod's folder (the game folder's own is the
model: the engine writes each menu's section into it the first time the menu is shown). While the mod is on, its
file is used in place of the player's, and never written to. A line a row; comment a line out to hide the row,
move lines to move rows, add = Caption | action for rows of the mod's own (open a menu, start a skirmish from a
settings line, switch or set a setting). The Menus folder has examples (Menus\README.txt).
