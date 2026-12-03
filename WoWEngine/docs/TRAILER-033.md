# The v0.3.3 trailer (round 449: planned, recorded and cut)

The owner (round 449): "prepare, record and plan everything for the new trailer of the v0.3.3 release as discussed
up until now". Everything TRAILER.md gathered since round 396 (the shape, the talking points, the release and its
links), made the same way as the first trailer (TRAILER.md "How it was made": engine footage recorded headless,
cut by `tools/trailer/compose.py`, the same rules for text on screen, IM Fell English, the Human disc's music).

## The files

- `tools/trailer/shots033.py`: every shot as a scripted run (`cap.sh`, the menus at 640 x 480 scaled up with whole
  pixels so they read at 1080p; the maps, battles and editors at 1920 x 1080).
- `tools/trailer/timeline033.py`: the cut, segment by segment.
- `tools/trailer/stills.sh` (the first trailer's): the new launcher's pictures; `images/launcher.png` is
  WoWRevived's old one.

Made again with the first trailer's setup (TRAILER.md "Cutting it again"):

    export WOW_GAME=/path/to/english/install WOW_ENGINE=/path/to/WoWEngine TRAILER_DIR=/path/to/work
    python3 WoWEngine/tools/trailer/shots033.py all
    WoWEngine/tools/trailer/stills.sh
    python3 WoWEngine/tools/trailer/timeline033.py

## The cut (3 minutes)

| Part | What's shown | On screen |
|---|---|---|
| 1. The launcher | WoWRevived's launcher wiping to WoW Engine's; the install page | "WoWRevived's launcher, replaced"; "Install from your discs or disc images, in five languages, the HD movies a click away" |
| 2. The title | The credits behind "WoW Engine v0.3.3" | "Jeff Wayne's The War Of The Worlds, rebuilt from the original. Windows. macOS. Linux." |
| 3. The original first | The first start's main menu (original only), then the full one; Modern Gameplay with the pods' rows stepped; Presets | "A first start plays the original game, nothing new showing"; "One button turns WoW Engine's options on"; "Every new feature is an option: the Martians' pods, how many and how often"; "Presets: as the original game, the defaults, or every modern option on" |
| 4. Seeds and the arena | The Skirmish menu and its seed; the computer on both sides, a Human base under Martian attack | "Skirmishes from a 13-character seed you can share"; card "Every battle a seed. Let it play itself."; "The computer on both sides: a Human base under Martian attack" |
| 5. Worlds | A Multiverse earth of 12 sectors played; the British Isles made again; the earth editor stepping seeds; the save editor | "Multiverse: whole new earths from a seed, 2 to 30 sectors"; "The British Isles, made again by the generator"; "The earth editor: every seed a new world"; "Editors for earths, war maps, battle maps and saves" |
| 6. Your way | Colours; Modern Gameplay in each of the five languages | "Each side's colours, presets, a player icon, and colour-vision correction"; "Five languages" (each labelled); card "Network campaigns. Mods. Custom campaigns. Records and replays. Walk about. HD movies." |
| 7. The state space | The viewer's five charts; the chart | "The state space, counted: every earth and map there is to make"; "About 10^218,221 within the original's limits. About 10^218,568 within WoW Engine's." |
| 8. The war | The arena's battle, later on: the Martians at the Human base's walls | (no text) |
| 9. The end | Cards | "Requires the original Human and Martian discs, or images of them. No game files are included."; "WoW Engine" over the credits; "github.com/Thor110/WoWRevived/releases" and the Discord |

Every card and caption is held for TRAILER.md's reading time (1.5 s and 0.4 s a word, at least 3 s).

## The Short (about 70 seconds, 1080 x 1920)

Its segments: the title, the first start and one button, the arena's card and battle, a Multiverse earth, the
British Isles made again, the state space's number, the battle, the link.

Made from the long cut (`tools/trailer/short033.sh`): its strongest moments in order, each 1920 x 1080 frame set in
the middle of a 1080 x 1920 one on a blurred copy of itself, the captions kept: the title, the first start against
one button, the arena's card and battle, a Multiverse earth, the British Isles made again, the state space's number, the
pod's battle, the release link.

## The title cards (round 449, the owner: "title cards please for when I upload them")

`tools/trailer/titlecard033.py` makes the videos' thumbnails from the clips' own frames, in the trailer's typeface:
the trailer's at 1920 x 1080 and YouTube's 1280 x 720 (the battle at the Human base, "WoW Engine", "v0.3.3", "The War
Of The Worlds, rebuilt", "Windows · macOS · Linux"), the Short's at 1080 x 1920 (the same battle upright), and each
without the version for later use. In `$TRAILER_DIR/titlecards/`.

## Where it goes (TRAILER.md, round 440)

- The release: github.com/Thor110/WoWRevived/releases (v0.3.3, the workflow's files), linked in the description of
  the new video and its Short, and added to the old video and Short.
- The description, ready to paste:

      WoW Engine v0.3.3: Jeff Wayne's The War Of The Worlds (1998), rebuilt from the original for Windows, macOS
      and Linux. A fresh install plays the original game; everything new is an option: skirmishes and seeds, the
      computer on both sides, Multiverse earths, editors, mods, network campaigns, five languages and more.
      Requires the original discs or images of them; no game files are included.
      Download: https://github.com/Thor110/WoWRevived/releases
      Discord: https://discord.gg/bwG6Z3RK8b

## Notes from recording (round 449)

- The menus read well at 640 x 480 scaled up; the clips are in the work folder's `clips/`, each with a contact
  sheet for checking.
- `cap.sh` now takes its engine arguments as the shell would (a quoted skirmish line stays one argument), and
  `shots033.py` runs it through `bash`, since the flag that makes it a program can be lost on upload.
- The music is the game's licensed music (Jeff Wayne's and Sony's): a video site may claim it; `MUSIC` in
  `timeline033.py` changes it.

- The arena is filmed by `--arena` with `--frames` (round 449, main.cpp: with frames the battle is drawn and played
  by the computer on both sides, not run headless); the seed's battle at 13:00 in a Human-held sector (sector 24),
  so the land shows its own colours: at midnight a battle is drawn in the game's green night shading, and at a
  Martian base in the red weed's.
- Made land (`arena-made` in shots033.py) is recorded but left out of this cut: still experimental, its ground
  cliffs stepped and its scenery missing (TASKLIST D2). It's kept for a later trailer.
- Walk about (`walkabout`) and a Martian pod's battle (`pod`) are recorded but left out: walk about's
  first-person view isn't ready to be shown (named on a card instead), and the pod lands at night, in the green
  night shading.
- The earth editor is filmed at 640 x 480 and scaled up: at 1920 x 1080 it's drawn its own size in the middle.

- The Short's captions are the long cut's, made smaller to fit the phone's width; captions sized for the Short's
  own frame are a refinement for its next cut.

## Still the owner's

- Footage only the owner's machines can give: the game in a window on Windows and macOS, the real HD movies, the
  launcher downloading them.
- The owner's opinion of the cut: the order, the wording, the length, the music.
- Later trailers (TRAILER.md's list): new looks and worlds, scripted battles, the Tour, the weather, the eras, as
  each arrives.
