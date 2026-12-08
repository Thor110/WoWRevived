PRESETS (WoW Engine)

Each .txt file in this folder is a preset: a row of its own on Game Options, Presets, beside As the original game,
WoW Engine's defaults and Every modern option on. Choosing it sets WoWRevived.ini's settings as the file says; the
file is read again each time the menu is shown, so a change here shows at once, without a restart.

  [Preset]
  Name = Modern game            the row's caption (Name.fr, Name.de, Name.it, Name.es in those languages)
  About = ...                   its tool tip on the menu (About.fr ... too)
  Base = defaults               what's set first: defaults (WoW Engine's own), original (as the original game),
                                or none (the settings as they are, only the lines below changed)

  [Modern]                      then any section of WoWRevived.ini, a line a setting, as it's written there
  Bridge control = 1

Modern.txt is the Modern game: the improvements meant as the modern game turned on. Copy it under another name to
make your own. A mod can carry presets of its own in its own Presets folder; they're listed after these.
