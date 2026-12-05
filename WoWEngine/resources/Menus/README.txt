WoWEngine.ini examples (round 559, README section 15 "Menus file")

WoWEngine.ini, in the game folder beside WoWRevived.ini, lays out the menus. The engine writes each menu's section
into it the first time the menu is shown, every row active, so the file comes to list every menu you have opened.

  - Comment a row's line out (; at the start) and the row is gone; take the ; away and it's back.
  - Move a line up or down and the row moves.
  - add = Caption | action   a row of your own:
        open 0x9020                    a menu (or any command id)
        skirmish kind=battle seed=7    a skirmish started from its settings line (docs/SKIRMISH.md)
        toggle Modern/Walk about       a setting switched on and off (WoWRevived.ini)
        set Modern/Difficulty 2        a setting set
  - A caption in quotes ("...") replaces the row's own text (a row showing a value keeps it: "Saves: 12").
  - A row the file doesn't name stays where the engine put it; a menu with no section is the engine's own.
  - Delete a menu's section to have it written again.
  - Longer than the room the screen gives the menus, a menu goes on pages (Next Page), as the lists do.

A mod's own WoWEngine.ini (in its folder) is used in place of the game's while the mod is on, so a mod lays out its
own menus. [Modern] "Menus file" (the Mods menu's row, "Menus file"): 0 the file not read, 1 read and written, 2 read only.

The examples here:
  Original-only.ini      the main menu and Game Options with only the original game's rows
  Quick-play.ini         Skirmish first, skirmishes started at once, Walk about on and off
  Renamed-options.ini    Game Options reordered and renamed, the difficulty set from a row
  Pages.ini              a main menu too long for the screen, on pages

Copy one into the game folder as WoWEngine.ini (keeping your own somewhere if you have one).
