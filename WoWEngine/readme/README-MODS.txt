WoW Engine - mods
=================

A mod is a folder that changes the game's own files: its pictures, the battle map's units and buildings, the
sounds and voices, the battlefields' land. Any number can sit in the Mods folder; Game Options, Mods turns each
on or off.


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
    SFX\         sounds, as WAV, OGG or MP3 (README-SOUNDS.txt)
    VOX\HUMAN\, VOX\MARTIAN\   voices, the same way
    TEXTURES\    the battle map's units, buildings and scenery: a texture pack, and new 3D shapes
                 (README-TEXTURE-PACKS.txt)

A mod needs only the files it changes. The quickest way to make one: dump the game, copy the files you mean to
change into a new folder in Mods with the same folders around them, and change them there.

mod.txt is plain text, a setting a line:

    name = Red Skies
    author = Someone
    about = The Martians' machines in red, and a darker sky

Without it the folder's name is shown.


2. TURNING THEM ON
------------------

Game Options (from the main menu), Mods: each mod with on or off; press one to change it. The change is used from
the next start of the game. A mod's pictures and textures are used whether or not Enhanced assets is on: turning
a mod on is asking for them.

Where two mods change the same file, the one higher in the list wins: a mod turned on goes below the ones already
on. The list is kept in WoWRevived.ini as [Mods] Enabled=<folder>|<folder>|...

WoWEngine.log names each mod it uses as the game starts ("Mod: ...") and each picture it uses ("Override: ...").


3. FOR ONE CUSTOM CAMPAIGN ONLY
-------------------------------

A reskin meant for one custom campaign doesn't need to be a mod: put its textures in a folder named as the
campaign's file, beside it in Campaigns (README-CUSTOM-CAMPAIGNS.txt, section 3b). They're used in that
campaign's battles and nowhere else.


4. SHARING
----------

Share your own changed files only, never the game's (a dump, or files copied from it unchanged). A network match
plays by the host's rules; each player's mods are only their own look and sound.
