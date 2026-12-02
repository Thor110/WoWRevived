#!/usr/bin/env python3
"""The v0.3.3 trailer's cut (docs/TRAILER-033.md). python3 timeline033.py [out.mp4] [segment numbers to preview...]
The clips are shots033.py's, the launcher's pictures stills.sh's; the rules for text on screen are TRAILER.md's."""
import sys
from compose import *

R = f"{T}/stills"
REPO = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", ".."))
GAME = os.environ.get("WOW_GAME", "")
MUSIC = [f"{GAME}/Music-Human/05 Track05.wav",  # The Eve of the War
         f"{GAME}/Music-Human/04 Track04.wav"]


def card(text, size=72, extra=0.0, **kw):
    s = Seg(Card(), card=text, card_size=size, **kw)
    s.dur += extra
    return s


def cap(src, text, dur=None, **kw):
    s = Seg(src, caption=text, **kw)
    if dur and dur > s.dur:
        s.dur = dur
    return s


TL = [
    # 1. The launcher that replaces WoWRevived's (a few seconds, first: the owner, round 438)
    Seg(Wipe(Still("launcher.png", 1.0, 1.0), Still(f"{R}/launch-main.png", 1.0, 1.0), 2.2),
        caption="WoWRevived's launcher, replaced", labels=("WoWRevived", "WoW Engine"), dur=6),
    cap(Still(f"{R}/launch-inst.png"), "Install from your discs or disc images, in five languages, the HD movies a click away"),

    # 2. The title
    Seg(Clip("credits", 2.0), card="WoW Engine v0.3.3", card_size=150, sc=True, dur=5, dim=0.45, fade=(0.8, 0.4)),
    card("Jeff Wayne's The War Of The Worlds, rebuilt from the original.\nWindows. macOS. Linux."),

    # 3. The original first, everything new an option
    cap(Clip("first-start"), "A first start plays the original game, nothing new showing", dur=6),
    cap(Clip("modern-on"), "One button turns WoW Engine's options on", dur=5),
    cap(Clip("gameplay"), "Every new feature is an option: the Martians' pods, how many and how often", dur=8),
    cap(Clip("presets"), "Presets: as the original game, the defaults, or every modern option on", dur=6.5),

    # 4. Seeds and the computer against itself
    cap(Clip("skirmish"), "Skirmishes from a 13-character seed you can share", dur=6),
    card("Every battle a seed. Let it play itself."),
    cap(Clip("arena", 12.0), "The computer on both sides: a Human base under Martian attack", dur=10),
    # (made land, arena-made, is left for a later trailer: still experimental, its ground and scenery to come)

    # 5. Worlds
    cap(Clip("multiverse", 6.0), "Multiverse: whole new earths from a seed, 2 to 30 sectors", dur=8),
    cap(Clip("isles-made", 6.0), "The British Isles, made again by the generator", dur=7),
    cap(Clip("earth-editor"), "The earth editor: every seed a new world", dur=8),
    cap(Clip("save-editor"), "Editors for earths, war maps, battle maps and saves", dur=5.5),

    # 6. Playing it your way
    cap(Clip("colours"), "Each side's colours, presets, a player icon, and colour-vision correction", dur=6.5),
    # (walk about, recorded as walkabout, is left out: its first-person view isn't ready to be shown; named on a card)
    Seg(Clip("lang-english"), caption="Five languages", dur=3.5, labels=("English", None)),
    Seg(Clip("lang-french"), dur=2, labels=("Français", None), fade=(0.2, 0.2)),
    Seg(Clip("lang-german"), dur=2, labels=("Deutsch", None), fade=(0.2, 0.2)),
    Seg(Clip("lang-italian"), dur=2, labels=("Italiano", None), fade=(0.2, 0.2)),
    Seg(Clip("lang-spanish"), dur=2, labels=("Español", None), fade=(0.2, 0.2)),
    card("Network campaigns. Mods. Custom campaigns. Records and replays. Walk about. HD movies."),

    # 7. The state space
    cap(Clip("statespace"), "The state space, counted: every earth and map there is to make", dur=8),
    cap(Still(f"{REPO}/WoWEngine/docs/statespace/chart.png", 1.0, 1.05),
        "About 10^218,221 within the original's limits. About 10^218,568 within WoW Engine's.", dur=7),

    # 8. The war
    Seg(Clip("arena", 30.0), dur=12, fade=(0.6, 0.8)),

    # 9. End
    card("Requires the original Human and Martian discs, or images of them.\nNo game files are included."),
    Seg(Clip("credits", 4.0), card="WoW Engine", card_size=170, sc=True, dur=5, dim=0.5, fade=(0.8, 0.4)),
    card("github.com/Thor110/WoWRevived/releases\n\nDiscord: discord.gg/bwG6Z3RK8b", size=64, dur=8, fade=(0.4, 1.5)),
]

if __name__ == "__main__":
    out = sys.argv[1] if len(sys.argv) > 1 else f"{T}/WoWEngine-v0.3.3-trailer.mp4"
    preview = set(int(a) for a in sys.argv[2:]) or None
    render(TL, out, MUSIC, preview)
