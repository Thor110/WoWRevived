// MODERN (update 248, docs/MODERN.md "The documented WoWRevived.ini"): every setting the engine reads from
// WoWRevived.ini, with its default and what it does, so the file can document itself. The launcher (and wowdump
// --default-ini, for the release's WoWRevived.default.ini) adds to the ini each setting's description and, where
// it isn't set, its default as a live line ("Name=default", round 485: the commented examples confused players,
// whose edits to "; Name=..." lines did nothing). An old ini's commented example becomes a live line with the
// example's value, so what a player wrote there is kept. The window's and screen's sizes and the first start
// stay unwritten (they're taken from the desktop the first time). The settings the
// original game reads that the engine doesn't (the platform's, the network game's, the developers' logging:
// docs/review/SETTINGS.md) aren't listed: the engine ignores them.
//
// The list was made from what the engine reads (WOWENGINE_SETTINGS_LOG, frontend/Settings.cpp, and the reads
// outside it), and the defaults are the engine's, which are the original's (docs/survey/part14.md section 4) where
// the original has the setting. Kept in the order the file is written: the engine's own sections, then the
// player's, then the original's tuning.
#pragma once
#include <cctype>
#include <cstring>
#include <string>
#include <string_view>
#include <string>
#include <vector>

namespace wow::settingstable
{
    struct SectionInfo { const char* name; const char* description; };
    struct Setting { const char* section; const char* name; const char* example; const char* description; };

    // a description's lines are split at '\n'
    inline constexpr SectionInfo Sections[] = {
        { "Modern", "WoWEngine's own options (the Modern Options and Modern Gameplay menus). 1 on, 0 off." },
        { "WoW Engine", "WoWEngine's window and language." },
        { "Layout", "The maps' HUD pieces moved by hand (round 505, docs/MODERN.md): each piece's \"right down\" in pixels after\n[Modern] HUD layout, kept on the screen. 0 0 is no move (a mod's layout.txt then stands)." },
        { "Menu pages", "Limits for the menus' pages (round 466): how tall the menus grow with Longer menu pages, and how many rows a\npage each list shows. A limit only shortens a page; one past what fits the screen is ignored. 0 for none (then a mod's\nmod.txt may give its own, round 467)." },
        { "Launcher", "WoWLauncher's own options (its Options pages, round 399)." },
        { "Install", "What the install does as it ends (round 597, V034-PLAN.md 7.9): the install made smaller, every file checked first.\nThe launcher's Options, Tidy or shrink the install, does the same for an install already there. 1 on, 0 off." },
        { "Multiplayer", "The multiplayer menus' choices (README-MULTIPLAYER.txt). The host's game-changing settings are both players'\nfor a match; these are only this machine's." },
        { "Keys", "Key bindings: a key's name as SDL names it (Up, Down, F1, Space, Backspace, R, ...).\nEmpty or left out: the game's own key." },
        { "Macros", "Macros (round 585, V034-PLAN.md 5.11): a function key (F1-F12, Shift+ or Alt+ before it as wanted) that presses\nother keys: a comma list of keys as [Keys] names them, wait:n for n updates (30 a second), WheelUp and WheelDown;\nor file:<name> for Multiverse\\Macros\\<name>.txt (the game's or a mod's), the same list. A macro's key is taken\nbefore the game's own; empty, the key is the game's. Ctrl+F keys stay the editors'." },
        { "Main", "The game's main key (the registry's 1.00.000)." },
        { "Screen", "The screen and the tool tips (the delays are in updates, 30 a second)." },
        { "Options", "Display Settings' boxes. 1 on, 0 off." },
        { "Sound\\Volume", "Sound Control's volumes, 0.0 to 1.0, and the CD music." },
        { "Sound", "Where sounds can be heard, and the sound files." },
        { "Event", "Critical event options: which events stop the war map's clock. 1 on, 0 off." },
        { "Colours", "Text colours: an index into the screen's palette." },
        { "Mods", "The mods in the Mods folder that are turned on (README-MODS.txt)." },
        { "Editor", "The save editor's limits for the original game." },
        { "Restore", "What Game Options, Presets, Restore every setting keeps (round 382): the sections listed, split by |." },
        { "Game", "The battle map's light." },
        { "Briefing", "" },
        { "Debriefing", "" },
        { "BuildList", "Where the Build List opens on the war map, in pixels." },
        { "Research", "" },
        { "BattleMap", "The battle map's fog of war and damage. (As everywhere in this file, a line starting with ; is a note\nonly: the settings are the lines without one.)" },
        { "Demo", "" },
        { "System", "" },
        { "Debug", "The developers' switches. Leave them off to play." },
        { "Tweak", "The original's tuning values: the economy, the computer player, the sides' modifiers and more.\nChanging them changes the game; the defaults are the original's." },
        { "Vehicles", "The original's tuning for how vehicles steer and keep apart on the battle map." },
    };

    inline constexpr Setting Settings[] = {
        // [Modern]
        { "Modern", "Upgraded buildings in battle", "1", "Buildings upgraded on the war map fight at their new level in battle (the original keeps the level they were built at)." },
        { "Modern", "Unlimited building", "0", "Your factories and construction vehicles ignore the per-sector limits (OBJ.ojd), except one command building per sector." },
        { "Modern", "Bridges stay broken", "0", "A destroyed bridge stays down until a construction vehicle in its sector, with nothing else to build,\nrebuilds it (4 days' work); kept beside the save as <save>.bridges. The original builds every bridge again at\neach battle." },
        { "Modern", "Scenery stays destroyed", "0", "(round 581) The battle maps' own scenery (houses, farms, woods, the key buildings) destroyed in a sector's battles\nstays down at its next battles, kept beside the save (SaveGame\\<save>.scenery: sector type x y work; type -179 a landed pod still standing, round 582),\nthe craters unfaded. Not in network matches. Modern Gameplay, The map's buildings." },
        { "Modern", "Build the map's own buildings", "0", "(round 583) In a battle the player's construction vehicles' Build Lists end with the battle maps' own scenery (the\nediting Build Lists' scenery: houses, farms, lamps, trees, rocks; not the pod), set down at once by the placement tool\nwhere a building could stand, as a recorded order. With Scenery stays destroyed what's built stays at the sector's\nnext battles (its .scenery as -type). [Mods] \"Buildable scenery off\" leaves types out. Not in network matches.\nModern Gameplay, The map's buildings." },
        { "Modern", "Railway stations", "1", "(round 606) A small railway station (platform, canopy, booking office) stands by the line in the sectors\nwith a railway: 8, 10, 16 and 19. Drawn in the original's style from a model made in the engine, so the normal\nview and Walk about show the same building. Not with a map's own scenery file, nor in network matches.\n(round 607) The railways are read from each map's ground (its railway cells) and a station snaps beside the\npair of tracks at their heading, to the degree; its placement shows red everywhere else. X or the mouse wheel\nputs it on the track's other side. Modern Gameplay, The map's buildings." },
        { "Modern", "Stations on every railway", "0", "(round 611) Railway stations placed by a rule on any battle map with a railway, a made earth's\nrailways (rails=) too: one on each line at least 1500 world units long, at the straight stretch nearest its\nmiddle with room beside it, none within 900 of another. Instead of Railway stations' four sectors. Not in network\nmatches. Modern Gameplay, The map's buildings." },
        { "Modern", "Level made railways", "1", "(round 614) On a made battle map (Multiverse, made battle maps) the ground under a railway is graded as the\noriginal maps' railway beds are (their cells' corners within 0.1 to 4 height steps of each other, where grass is\n2 to 7): the borrowed railway's bed smoothed along itself and held while the hills round it are eased, and a\nseed's railways (rails=) laid on a bed levelled across, its height along the line a long running mean, eased back\nto the ground's own beside it, its cells the railway class. 0 the ground as made. Always on in network matches.\nModern Gameplay, The map's buildings." },
        { "Modern", "Station production", "0", "(round 608) With Railway stations: a sector held by a Human side builds 10% faster for each railway station\nstanding in it, and 10% more for each pair (two facing each other across one line). Its stations are the battle\nmap's own until a battle there with Scenery stays destroyed counts what stands (SaveGame\\<save>.stations).\nNot in network matches. Modern Gameplay, The map's buildings." },
        { "Modern", "Reinforcements by rail", "0", "(round 608) With Railway stations: a Human side's land units go half again as fast on the war map along a\nleg from or to a sector their side holds with a railway station, twice as fast between two such sectors (the\nattack label's hours too). Not in network matches. Modern Gameplay, The map's buildings." },
        { "Modern", "Matter Transfer Station", "1", "(round 610) The Martians' Matter Transfer Station (type 122), which the original names, draws and never\noffers: a research item at the end of the Repair Facility's page (80 days, its own texts, its information page\nunder Specifications once done), then the Martian constructors (the Repair Facility's builders) build it (30\ndays). The player's own research and Build Lists; a computer player's stay the original's. In a network match the\nhost's, for both. Modern Gameplay, The map's buildings." },
        { "Modern", "Matter transfer", "0", "(round 611) With Matter Transfer Station: every sector a Martian side holds with a finished Matter Transfer\nStation adds its whole supply to each of the others' (no [Tweak] Distance Crippler between them, joined or not),\nso their production runs on the pooled supply. One station a sector is enough. In a network match the host's,\nfor both. Modern Gameplay, The map's buildings." },
        { "Modern", "Organisation", "0", "(round 611) With Matter Transfer Station: a unit of a Martian side sent from a sector its side holds with a\nfinished Matter Transfer Station to another such sector gets there in half the time (the attack label's hours\ntoo). One station a sector is enough. In a network match the host's, for both. Modern Gameplay, The map's\nbuildings." },
        { "Modern", "Rebuild the sector's buildings", "0", "(round 581) With Scenery stays destroyed: a held sector's fallen scenery is rebuilt one piece at a time, 48 hours each\nat its holder's building speed there (the sector's resource ratios); nobody's sector, not at all. Modern Gameplay,\nThe map's buildings." },
        { "Modern", "Bridge control", "0", "Units crossing a bridge aim, return fire and take new orders (the original makes them wait until they're\noff it). Before update 249 this was \"Bridges fire back\", which is still read when this isn't set." },
        { "Modern", "Building from the war map", "0", "A construction vehicle's buildings can be ordered from the war map's Build List, each put on the first\nfree preset site (the computer player's, from AI.ojd) in the sector; for a type the sector's list has no site\nfor, the other side's site of the same kind, where the building fits. With none free you're told to place it\non the battle map." },
        { "Modern", "Enemy bases outlast their HQ", "0", "When the enemy's command building is destroyed, its other buildings (and, in the home sectors, its units)\nstay to be fought instead of exploding. The sector is yours once they're gone." },
        { "Modern", "Skip briefings", "0", "Straight from the war map into a battle and straight back, with no briefing or debriefing screen." },
        { "Modern", "Sticky popup menus", "0", "Popup menus stay open once the right button is let go." },
        { "Modern", "War map status strip", "0", "A strip on the war map with the sector under the pointer." },
        { "Modern", "Selection keys", "1", "In battle: Ctrl + a digit keeps a selection, the digit brings it back, Shift adds to a selection." },
        { "Modern", "Sort saves", "0", "The Load menus' order: 0 by slot (the game's), 1 the newest game date first, 2 by campaign and then the newest first." },
        { "Modern", "More save slots", "1", "The Load and Save menus go past the game's five slots, in pages of five, up to 999." },
        { "Modern", "Battle zoom", "1", "Zoom on the battle map: +, -, the mouse wheel, R to reset." },
        { "Modern", "War map zoom", "1", "Zoom on the war map: +, -, the mouse wheel, Z to reset (round 631)." },
        { "Modern", "Music holds as the original", "0", "1: the original's music: a step that finds a track playing stops it, and from then on the music holds\noff until the map changes (a resume from the menu does it, with [WoW Engine] \"Music plays on past the menus\" = 0). 0 (the default): the maps' music plays on throughout.\nThe music can always be turned off in Sound." },
        { "Modern", "Computer player depth", "0", "The battle's computer player: 0 the original's (the default, the bottom of the scale); 1 to 10 WoWEngine's\nown, choosing its targets and re-planning more the deeper it is (docs/ARENA.md). In Modern Gameplay, Computer\nplayer: a toggle for the original's and a slider for the depth. Part of the rules: a network match has none." },
        { "Modern", "Difficulty", "0", "The one base difficulty for every single-player game, skirmishes too: -2 the easiest, 0 the original's\n(the default), 2 the hardest. The computer's side's Enemy modifiers ([Tweak]: its armour, manufacture and research)\ntimes 0.7, 0.85, 1, 1.15 or 1.3. In Modern Gameplay, Difficulty. Part of the rules: a network match has none." },
        { "Modern", "Placement hologram", "0", "1: a building placed from the battle map's Build List is shown as its own model in light green (red\nwhere it can't go) inside the original's outline (round 497); the model when one of its kind is on the map, else\nthe outline alone, as the original's." },
        { "Modern", "Ride cameras", "1", "RideCameras.ini (round 587, README section 15 \"Ride cameras\"): where the camera sits on each unit type\nridden in the 3D view (its height, how far forward and to the side, its pitch, the model drawn round it or not), auto\nfrom the model's topmost part unless the file gives numbers; read again whenever it changes, and written by Ctrl with\nthe riding keys. 0: the round 549 eye (over the unit's middle, at its model's top), the file not read." },
        { "Modern", "Ride view", "0", "Riding a unit in Walk about (R, round 549, docs/WALKABOUT.md): 0 first person, the view from the top of the\nunit; 1 third person, behind and above it with the unit seen (V while riding switches; Page Up / Down move\nthe camera nearer and farther)." },
        { "Modern", "Martian HUD layout", "0", "The Martian HUD round a ridden Martian (round 549): 0 each corner piece where its name puts it (HUD-UL\ntop left ... HUD-BR bottom right); 1-4 one corner piece (UL, UR, BL, BR) mirrored into all four corners; 5-8\nthe same turned a quarter. H while riding goes through them." },
        { "Modern", "Martian HUD sight", "1", "The sight in the middle when riding a Martian (round 549): 0 the small cross; 1 the HUD's two middle pieces\n(HUD-BM above, HUD-UM below) closing into a ring round the middle as the sight; 2 the same at twice the size." },
        { "Modern", "Watch in 3D", "0", "The demo battles and the replays watched in Walk about's 3D view (round 551): from above, the battle\nrunning and the camera following the fighting by itself (C), slowly turning. 0 never, 1 the demo battles,\n2 the replays (--replay), 3 both. Escape or F8 goes back to the battle's own view." },
        { "Modern", "Replay clock", "1", "A replay (--replay) played at the war map clock's speeds (round 551): the war map's calendar at the top right,\nits speed slider,\nthe digits 1-9 and 0 (10) as on the war map, 1 to 10 battle ticks an update; a press of either button\nanywhere else goes back to the battle's own speed, as a click stops the war map's clock." },
        { "Modern", "Hide the HUD", "0", "The battle's HUD (the group icons, the minimap, the replay clock) hidden (round 551): 0 never, 1 in the\nreplays and the demo battles, 2 in every battle. F9 hides or shows it in any battle either way." },
        { "Modern", "Battle order", "1", "(round 595, TASKLIST B1, the owner: \"If you make a sector contested, it is added to the first of a list of\nbattles to play out when you actually play the campaign\") 1: sectors where both sides stand, set up in the\neditor, have their battles one after another in the order they were made (the save's BTLQ block; the editor's\nsector menu moves one sooner); 0 by sector number, as the original. Always 1 in a network match." },
        { "Modern", "Health boxes a row", "5", "(round 594, TASKLIST H1, the owner: \"stacking them in rows of 5 below the unit itself, ensuring that every\nhealth bar box is shown\") The health boxes under the battle's group icons (and, round 596, the war map's\ncounters): in rows of this many (1 to 10), every unit's shown, the icons spaced to the group with the most; 0 the original's one row (at most 8, wider than the icon\npast 5, so running into the next)." },
        { "Modern", "Group icons", "0", "(round 571, V034-PLAN.md 5.5, groups for large multiplayer games) The battle's group icons: 0 one for each\ngroup (the original's), 1 each unit type's groups under one icon with their count when they'd take more than a\nrow, 2 always so. A click selects all of that icon's groups, Shift adds them, a second click looks at them." },
        { "Modern", "Walk about drawing", "3", "How Walk about draws the battle (rounds 545-547, docs/WALKABOUT.md): 3 in 3D with the machines and\ntripods as their own 3D models and the buildings as theirs (each building's points fitted to its picture,\nor the texture pack's OBJ for it; the sides the game never drew left open), trees and what doesn't fit\nstanding pictures; 2 the machines and tripods as models, the buildings pictures; 1 in 3D with everything a\npicture standing on its ground, facing you; 0 the first way (round 326), every column of the battle's\npicture stood up as a cut-out." },
        { "Modern", "Walk about", "0", "On the battle map, F8 pauses the battle and walks about it in first person (single player only;\nREADME-WALKABOUT.txt): arrows or W/S to walk and turn, A/D aside, Page Up/Down to rise, +/- to look, O to fly.\nShift+F8 (or V while walking) looks down from above instead (round 544): arrows pan, Ctrl+Left/Right or Q/E\nturn round, Ctrl+Up/Down tilt, +/- or the wheel come closer, Home the original's way." },
        { "Modern", "HUD scale", "100", "The size of the maps' panels, in percent: 50 to 300." },
        { "Modern", "Both sides' Build Lists", "0", "The player's Build Lists, war map and battle map, also list the other side's types of their kind (a\nfactory's the other side's factories', a constructor's the other side's constructors'), each in its own side's\npicture (round 513, V034-PLAN.md 2.25): 1 to be seen, greyed, never ordered; 2 to be ordered too, with the limits per\nsector as any but no research or prerequisite building of the other side's. Never the computer's lists, never in a\nnetwork match. 0 none, as the original." },
        { "Modern", "Made icons", "0", "1: a type with no Build List picture of its own (scenery, houses, lamps, trees) is drawn with its made icon,\nIcons/Made/<the side's Build List sprite>_type_NNNN.png, made by running WoWEngine with --make-icons (round 512,\nV034-PLAN.md 2.20): its model cut out of a battle and laid over the side's empty icon frame. 0 none, as the original." },
        { "Modern", "Flying machines carry", "0", "1: a Martian Flying Machine carries land units sent with it, anywhere it flies (round 564, V034-PLAN.md\n5.10). Only land units ride, never a boat, a flier or another carrier. Not in network matches yet. Modern\nGameplay, Carrying." },
        { "Modern", "Flying machine load", "1", "Battle units each Flying Machine carries, 1-5 (a group is 3 machines, so 1 carries a Martian group of 3).\nModern Gameplay, Carrying." },
        { "Modern", "Boats carry", "0", "1: a Human Ironclad carries land units sent with it over the sea (round 564). Modern Gameplay, Carrying." },
        { "Modern", "Boat load", "2", "Battle units each Ironclad carries, 1-5 (a group of 5 lorries needs 3 at 2 each). Modern Gameplay, Carrying." },
        { "Modern", "Balloons carry", "0", "1: the Humans' Observation Balloon carries land units too, setting them down over land (round 575). Modern Gameplay, Carrying." },
        { "Modern", "Balloon load", "1", "Battle units each Observation Balloon carries, 1-5. Modern Gameplay, Carrying." },
        { "Modern", "Carrying research", "0", "1: Ironclads carry only once the Humans research Landers, Flying Machines once the Martians research Handling\n(round 576): three cheap grades each on a page beside the carrier's own; each Lander grade past the first carries one\nmore, each Handling grade lowers the chance (30, 15, 5 in 100) that a hit Flying Machine drops its last rider (it lives\nover land, at half health). From a new game or a loaded save; not in network or skirmish battles. Modern Gameplay, Carrying." },
        { "Modern", "Carriers", "", "A mod's own carriers (round 575): entries type:load:where, apart by commas, where land (sets down over dry\nground), shore (land within reach) or any; e.g. 28:2:any makes the Construction Vehicle a land lander carrying 2.\nAn entry for 77 (Flying Machine), 19 (Ironclad) or 25 (Balloon) replaces the menu's; load 0 takes it out.\nThe type is the base (first grade) type. Only land units ever ride. Not in skirmish battles (their seed holds\nthe Flying Machines' and Ironclads' loads)." },
        { "Modern", "Carried in battle", "1", "1: land units that came into a battle on carriers start it aboard them, off the map, until the carrier is\ntold Unload (its right-click menu, or U) where it can set down: a Flying Machine over land, an Ironclad by the\nshore (round 573). A carrier destroyed takes its riders with it. 0: they deploy as any other units. Modern\nGameplay, Carrying." },
        { "Modern", "Riders drawn", "1", "(round 580) With Carried in battle: 1, the last unit aboard a carrier drawn as its own model, slung under a\nFlying Machine or Balloon, on an Ironclad's deck, with the count; 0, round 573's counter icon over the carrier.\nModern Gameplay, Carrying (the Carried units in battle row's third place)." },
        { "Modern", "Loaded carriers hold fire", "1", "1: a carrier with units aboard doesn't fire until it has set them down (round 573). 0: it fires as ever.\nModern Gameplay, Carrying." },
        { "Modern", "Losing the capital ends the game", "1", "(round 654) 1: a side whose home sector is taken loses at once, as in the original, the ending coming before anything\nthat waited (no battle can be fought after it, which the original let slip). 0: the war goes on until a side holds\nno sector. Modern Gameplay; a network match plays by the host's." },
        { "Modern", "Homes on islands", "0", "0: a home dragged on the Skirmish menus' earth can't be dropped on a sector no land border joins to the\nlargest land (a lone island, the Isle of Man), where neither side could build up; a made earth always puts its\nhomes on its largest land (round 563). 1: any sector. On More choices of a war map." },
        { "Modern", "Drag homes on the map", "1", "1: on the Skirmish menus' earth (Map preview), a war map's dotted home sectors can be dragged to any\nother sector, the Humans' or the Martians' home moved (homes= in the seed line); dropped on the other side's home the\ntwo swap (round 563). 0: moved only by the More choices rows. On More choices of a war map." },
        { "Modern", "Map preview", "1", "1 (the default since round 558): the Skirmish menu and its More choices show the earth the game will play on in the menu's left margin\n(round 510, V034-PLAN.md 2.12): each sector in its side's colour at the start, a bar of the shares under it; a\nbattle its sector and where the attack comes from. Made earths appear once made. 0 none, as the original. (Round 560,\nTASKLIST U3) 1 laid out as the earth editor's: the menu moved aside, the earth larger in the room beside it, a double\nclick on a war map's earth opening its drawing; 2 the left margin, as round 510 had it (Display Settings)." },
        { "Modern", "Menus file", "1", "WoWEngine.ini (round 559, README section 15 \"Menus file\"): every menu's rows laid out in a file of its own,\nbeside this one: comment out a row's line to hide the row, move lines to move rows, add = lines for rows of your\nown (open a menu, start a skirmish, switch or set a setting). A mod's own WoWEngine.ini is used while the mod is on.\n0 the file not read (the engine's menus), 1 read and each menu's section written the first time it is shown, 2 read\nonly. Not one of the presets': the file is the player's." },
        { "Modern", "Menus file pages", "1", "A menu WoWEngine.ini lays out taller than the room the screen gives the menus (the lists' room: Longer menu\npages, [Menu pages] \"Room\" or \"Menus file room\") goes on pages, a Next Page row cycling them, the menu's way back on\nevery page (round 559). 0: the rows run on past the room, as laid out." },
        { "Modern", "Menu layout", "0", "Where the menus' rows sit (round 504, V034-PLAN.md 2.9): 0 the original's, 1 mirrored (the columns\nswapped), 2 flipped (the heading at the foot, the last row at the top; Up and Down follow), 3 both. The plates and\ntext as they are; taken as each menu opens." },
        { "Modern", "HUD layout", "0", "Where the maps' panels sit (round 502, V034-PLAN.md 2.9): 0 the original's, 1 mirrored (the war map's\npanel and calendar and the battle map's minimap and group icons on the other side), 2 flipped (top for bottom),\n3 both. Only where things are: the pictures and the text are drawn as they are." },
        { "Layout", "war map panel", "0 0", "(round 505) The war map's panel (frame, view buttons, Research, minimap) moved this many pixels right and\ndown (negative: left, up), after HUD layout; kept on the screen. Wins over a mod's layout.txt." },
        { "Layout", "war map calendar", "0 0", "(round 505) The war map's calendar and speed slider moved right and down, as war map panel." },
        { "Layout", "war map messages", "0 0", "(round 505) The war map's message list moved right and down, as war map panel." },
        { "Layout", "war map strip", "0 0", "(round 505) The war map's status strip and the editor's line moved right and down, as war map panel." },
        { "Layout", "battle minimap", "0 0", "(round 505) The battle map's minimap moved right and down (not the big map, M), as war map panel." },
        { "Layout", "battle icons", "0 0", "(round 505) The battle map's group icons moved right and down together, as war map panel." },
        { "Modern", "Downloads in the game", "0", "1: the game's own menus offer the downloads the launcher's Options does (the HD movies on the Mods\npage, while they aren't in); 0: only the launcher offers them (round 432)." },
        { "Modern", "Pods on made earths", "0", "1: the Martians' pods land on a Multiverse earth too, in the sectors nearest the Martians' home, as [Tweak] \"Pods\" and \"Pod Interval (hours)\" say (round 437); 0 none, as before." },
        { "Modern", "Menu scale", "100", "The size of the menus, in percent: 100 up to what the screen holds." },
        { "Modern", "Enhanced assets", "0", "WoWRevived's enhanced sprites (DAT\\extra\\HD), texture packs (TEXTURES) and PNG sprite overrides\n(README-OVERRIDE.txt, README-TEXTURE-PACKS.txt)." },
        { "Modern", "Original Display Settings", "0", "Display Settings with the original's 8 / 16-bit and Lights boxes (Lights can crash infiltration)." },
        { "Modern", "Longer menu pages", "0", "1: where the screen is taller than the menus need (480 rows of their own pixels at the menu scale), the lists in them (saves, campaigns, mods, keys, the editors' lists) show more rows a page and so have fewer pages (round 465); 640 x 480 keeps the original's pages." },
        { "Menu pages", "Only when needed", "1", "1: a menu goes on pages only when it's taller than the screen gives it at this size and Menu scale (round 602;\nDisplay Settings' row Menus paged only when needed), so at 1920 x 1080 with the menus at 100% Game Options and the\nlike are whole; 0: every menu pages as at 640 x 480. Lists' pages keep to Longer menu pages." },
        { "Menu pages", "Room", "0", "With Longer menu pages: the tallest the menus grow, in their own pixels (480 a 640 x 480 menu's height); 0 for as tall as the screen allows. Keeps a menu clear of a backdrop's lamp or picture (round 466)." },
        { "Menu pages", "Rows", "0", "The most rows a page any list shows (saves, campaigns, mods, keys, the editors' lists), longer pages or not; 0 for no cap (round 466)." },
        { "Menu pages", "Saves rows", "0", "The most rows a page of this list shows, before Rows; 0 for no cap of its own (round 466)." },
        { "Menu pages", "Campaigns rows", "0", "The most rows a page of this list shows, before Rows; 0 for no cap of its own (round 466)." },
        { "Menu pages", "Mods rows", "0", "The most rows a page of this list shows, before Rows; 0 for no cap of its own (round 466)." },
        { "Menu pages", "Keys rows", "0", "The most rows a page of this list shows, before Rows; 0 for no cap of its own (round 466)." },
        { "Menu pages", "Save editor rows", "0", "The most rows a page of this list shows, before Rows; 0 for no cap of its own (round 466)." },
        { "Menu pages", "Units rows", "0", "The most rows a page of this list shows, before Rows; 0 for no cap of its own (round 466)." },
        { "Menu pages", "Research rows", "0", "The most rows a page of this list shows, before Rows; 0 for no cap of its own (round 466)." },
        { "Menu pages", "Seed keys rows", "0", "The most rows a page of this list shows, before Rows; 0 for no cap of its own (round 466)." },
        { "Menu pages", "Seeds rows", "0", "The most rows a page of the Saved seeds list (Ctrl+L in a seed box) shows, before Rows; 0 for no cap of its own (round 507)." },
        { "Menu pages", "AI editor rows", "0", "The most rows a page of the AI editor's lists show, before Rows (10 unless [Editor] Full window gives more); 0 for no cap of its own (round 506)." },
        { "Menu pages", "OJD editor rows", "0", "The most rows a page of the OJD editors' lists show, before Rows (7 unless [Editor] Full window gives more); 0 for no cap of its own (round 506)." },
        { "Menu pages", "Skirmish units rows", "0", "The most unit types a page of a skirmish's Attacking or Defending units shows (round 478), before Rows; 0 for no cap of its own." },
        { "Menu pages", "Saves room", "0", "With Longer menu pages: this list's own Room, before Room, for its screen's backdrop; 0 for none of its own (round 468)." },
        { "Menu pages", "Campaigns room", "0", "With Longer menu pages: this list's own Room, before Room, for its screen's backdrop; 0 for none of its own (round 468)." },
        { "Menu pages", "Mods room", "0", "With Longer menu pages: this list's own Room, before Room, for its screen's backdrop; 0 for none of its own (round 468)." },
        { "Menu pages", "Keys room", "0", "With Longer menu pages: this list's own Room, before Room, for its screen's backdrop; 0 for none of its own (round 468)." },
        { "Menu pages", "Save editor room", "0", "With Longer menu pages: this list's own Room, before Room, for its screen's backdrop; 0 for none of its own (round 468)." },
        { "Menu pages", "Units room", "0", "With Longer menu pages: this list's own Room, before Room, for its screen's backdrop; 0 for none of its own (round 468)." },
        { "Menu pages", "Research room", "0", "With Longer menu pages: this list's own Room, before Room, for its screen's backdrop; 0 for none of its own (round 468)." },
        { "Menu pages", "Seed keys room", "0", "With Longer menu pages: this list's own Room, before Room, for its screen's backdrop; 0 for none of its own (round 468)." },
        { "Modern", "Menu fade", "0", "The original's fade to black between menus." },
        { "Modern", "Discord rich presence", "1", "Show what you're playing on Discord." },
        { "Modern", "Modern options", "1", "WoW Engine's options shown and on (round 387). 0: the original game only, its menus as they were and its\nvalues (Game Options, Presets, The original game only); Game Options then has one button to turn them on again.\nA first start (round 390) begins with it off." },
        { "Modern", "Units to a built group", "0", "How many battle units a factory's new group has (round 406): 0 the type's own (the original's), else\n1-256 (past 8 the original game crashes on the save). Not in a network game." },
        { "Modern", "Sound borders scaled", "0", "On a screen larger than 640 x 480, all four sides of the sound borders scaled with it (round 405); off, as\nthe original, only the inner left and top and the outer right and bottom (ODDITIES.md)." },
        { "Modern", "Colour vision", "Normal", "The whole picture corrected for colour blindness (round 403): Normal, Protanopia, Deuteranopia or\nTritanopia; applied last, to every screen." },
        { "Modern", "Demo battle after", "3", "Minutes on the main menu with nothing pressed before a demo battle plays (round 400): a battle\nskirmish from a fresh seed, the computer on both sides, a large invading army; any key or click goes back. 0 never. (round 560: 3 by default with WoW Engine's options on, the original's preset 0; the Demo battles menu, Display Settings)." },
        { "Modern", "Demo battle side", "Both", "Whose side the demo battles are seen from: Both (in turn, half each), Humans or Martians (round 400)." },
        { "Modern", "Demo battle settings", "size=2 attack=600 garrison=30 base=2", "The demo battles' skirmish settings, any keys of a seed line (README-SKIRMISH.txt): the forces' size,\nthe attackers' and defenders' strength, the base, the hour, the weapons (round 400). Each is recorded as a\nskirmish is (Skirmish.rec)." },
        { "Modern", "Demo battle in editors", "0", "The demo battle may start in the editors' menus too (round 400); off, only the main menu and the\nmenus on its backdrop or the CD Player's." },
        { "Modern", "Demo battle keys", "1", "(round 572, the owner) A demo battle's own keys: Space pauses it, Enter takes control (Enter again, until\nyour first order, the other side), R plays it again from its start, F keeps its seed line in\nSaveGame\\Favourites.txt; every demo's line goes in SaveGame\\Demos.txt (the last 50) and the seed book. Off, any\nkey ends it, as before." },
        { "Modern", "Research in pages", "1", "1: what doesn't fit on the research screen goes on further pages: a folder's tabs (\"Tabs 1 of 2 >>\" beside its\nname), a page's text and its proposals (\"More >>\" under them); the original's own fit, so they're as they were\n(round 577). 0: everything at once, as the original. Display Settings." },
        { "Modern", "Research done lines", "1", "(round 610) On the research screen, under Specifications: a finished item whose own line in TEXT.ojd is\nmissing, \"Unused\" or one of the 175 \"not used ...\" placeholders shows its information page's text instead, else\n\"Research finished for\" and its name; 0 the line as the original shows it. Research and Pods." },
        { "Modern", "Join replays", "1", "(round 578, V034-PLAN.md 5.14) Enter while a skirmish's replay plays takes it over from that moment: the\nrecord's orders so far stand, you play on, and the record goes on from there (Watch it again plays the\nwhole, joined). Off, a replay only plays." },
        { "Modern", "Pause key", "1", "(round 572, the owner: \"randomly pause an idle screen battle, or any old battle\") The Pause key holds any battle\nthat isn't a network match's (single player, a replay, a demo) and lets it go on; orders given meanwhile are\ncarried out when it goes on. Off, the key does nothing." },
        { "Modern", "Lock mouse", "0", "(round 629, a player's notes) The pointer kept inside the game's window, so the edge of the screen scrolls the maps\nin a window or with a second screen: 0 never (the default), 1 while the war map or a battle map is up, 2 always." },
        { "Modern", "Smooth key scrolling", "0", "(round 629, a player's notes: camera keys with inertia) 1: a scroll key held glides the war map and the battle\nmap, up to [Screen] \"Scroll Speed\" pixels an update (twice with Ctrl), easing to a stop when let go. 0 (the default):\neach press jumps, as the original." },
        { "Modern", "Demo battle music", "1", "The battle music plays in the demo battles, as in any battle (round 560); 0 they play without it." },
        { "Modern", "Demo battle quiet", "40", "Seconds a demo battle may go on with nothing hurt before the next one starts, so the demos show battles\nbeing fought (round 560); 0 each plays to its end." },
        { "Modern", "12 o'clock", "0", "The war map's finishing times show noon and midnight as 12pm and 12am (round 398); off, as the original,\n00pm and 00am." },
        { "Modern", "Undo in play", "0", "Ctrl+Z on the war map takes your last order back (a move, a Build List's order, a retreat, a factory\nheld), Ctrl+Y makes it again, the game as it was before it opened as a load is; the last 50, until a battle\nis fought; a move only until its units set off (round 482; single player only, never in a network match)." },
        { "Modern", "Side swap", "0", "H switches the side you play in a single-player game, on the war map and the battle map, as the editor\ndoes (round 387; never in a network match; off so it can't be pressed by chance). 1: the computer goes on playing\nits own side; 2 the full swap (round 560): the computer takes the side you left, on the war map (its AI.ojd sites\nthat faction's) and in a battle under way, and gives it back when you press H again." },
        { "Modern", "Layered war map, Humans", "2", "A Multiverse earth's war map, as the Humans see it, painted in layers by height (1) or from blocks of\ntheir own map's fields and hills (0); 2 painted from the earth's relief in one piece, the Humans' own colours\nshaded by the hills and the sea by its depth, no seams (round 524, V034-PLAN.md 3.1a; wowdump --earth-picture). Colours, More colours, Made earths' look; 2 the default (round 613)." },
        { "Modern", "Pod requests", "0", "A pod asked for in play (round 476; V034-PLAN.md 2.23): 0 none, as the original; 1 the pod at the end of a\nMartian vehicle factory's Build List (2: only once researched, \"Pods from Mars\" on its own page, \"Landing Pods\", at the\nend of General Enhancements, [Tweak] \"Pod research hours\", round 477), then a sector clicked on the war map for it to land in (the right button: drawn\nas the pods' rules say); it lands [Tweak] \"Pod request hours\" later with the pods' load. Not in a network game." },
        { "Modern", "Build List tips", "1", "The tool tip over a Build List's item or queue slot: 0 the name, as the original (with what it needs),\n1 the name and the type's description (the text of its information page; the default, the owner's choice, to help\nplayers learn the game), 2 the description alone (round 474)." },
        { "Modern", "Layered war map, Martians", "2", "A Multiverse earth's war map, as the Martians see it, painted in layers by height (1) or from blocks of\ntheir own map's red rock (0); 2 painted from the earth's relief in one piece, the Martians' own colours\nshaded by the hills and the sea by its depth, no seams (round 524, V034-PLAN.md 3.1a; wowdump --earth-picture). Colours, More colours, Made earths' look; 2 the default (round 613)." },
        { "Modern", "Rivers on made earths", "0", "With Layered war map 2 (a made earth painted from its relief): its rivers, worked out from the relief (the\nhollows filled so every river reaches the sea): a pixel is a river where more than this many pixels of land drain\nthrough it, wider downstream; 3000 a good start, less for more rivers (round 525, V034-PLAN.md 3.1b). 0 none, but on\nan earth whose procedural battle maps carry its rivers (lands=5, landmatch=1, mapgen=5 or later; round 644) 0 shows\nthose rivers." },
        { "Modern", "Relief light", "100", "With Layered war map 2: how strongly the hills are lit and shaded, in hundredths (100 as made; 0 flat,\n200 twice as strong) (round 526, V034-PLAN.md 3.3a). The side's colours come from its own map, or from\nMultiverse\\Colours\\Humans.txt / Martians.txt (land / sea indices, plains / hills / shallow / deep colours;\nwowdump --earth-picture with WOWENGINE_COLOURS_OUT writes the measured ones to start from)." },
        { "Modern", "Relief height colours", "100", "With Layered war map 2: how far the high ground moves from the plains' colour to the hills', in hundredths\n(100 as made; 0 the plains' colour everywhere, shaded only) (round 526)." },
        { "Modern", "Relief dither", "100", "With Layered war map 2: the fine pattern that blends one of the side's colours into the next, in hundredths\n(100 as made; 0 none, the colours in steps) (round 526)." },
        { "Modern", "Relief shallows", "90", "With Layered war map 2: how far out from the coast the sea goes from its shallows' colour to its deeps', in\nthe earth's depth (1-255; 90 as made, more for wider shallows) (round 526)." },
        { "Modern", "Human map grid", "0", "With Layered war map 2, the Humans' map of a made earth: lines of latitude and longitude over its sea, as\nthe original's map has them (a line every this many degrees, 1 as the original; 0 none), at the original's scale\nand angle, measured from its picture (round 529)." },
        { "Modern", "Human map grid folds", "100", "How far each grid line has a tilt and shift of its own, as the original's lines have (hundredths of the\noriginal's; 0 straight) (round 529)." },
        { "Modern", "Human map paper rows", "0", "With Layered war map 2, the Humans' map of a made earth: every other row of the sea a little lighter, as the\noriginal's picture is (0 off, 1 on) (round 529)." },
        { "Modern", "Martian map weather", "0", "With Layered war map 2, the Martians' map of a made earth: swirling cloud over its sea and wisps over its land,\nand an orange haze, as the original's Martian map has painted in; made from the seed (percent: 100 as the\noriginal's, up to 200; 0 none) (round 531)." },
        { "Modern", "Martian map weather moving", "0", "With Martian map weather on, its cloud also drifts over the sea (wisps over the land) as the map is shown: two thin\nlayers moving their own ways (1 on, 0 off) (round 533)." },
        // [Multiplayer] (update 282)
        { "Multiplayer", "Campaign", "0", "Host Game's campaign: 0 a new campaign, 1 the side's civil war, 2 a custom campaign (below)." },
        { "Multiplayer", "Civil side", "0", "The civil war's side the host plays: 0 the first (the Rebels, the Resistance), 1 the second." },
        { "Multiplayer", "Custom campaign", "", "The custom campaign's file (in Campaigns) Host Game has picked." },
        { "Multiplayer", "Sides", "1", "(round 609) Host Game's sides: how each faction is built, researched and armoured in the match. 0 as the\noriginal (the host's faction by the [Tweak] Friend modifiers, the other by the Enemy ones: the computer player's\nhelp, 15% faster building, went to the joining player's side); 1 even (both by the Friend ones; the default);\n2-4 even with the Humans 10, 20, 30% ahead (build and research times divided by 1.1-1.3, armour times as much);\n5-6 the Martians 10, 20% ahead. A match saved before round 609 plays on as 0." },
        { "Multiplayer", "Speed control", "4", "Who sets the war map's clock: 0 as the original (both switches, speed 10), 1 the host, 2 either player,\n3 agreed (a change is asked of the other player), 4 constant (the clock at Constant speed for the whole match;\nthe default from round 365)." },
        { "Multiplayer", "Constant speed", "5", "The clock's speed under Speed control 4, 1 to 10 (the war map's slider steps)." },
        { "Multiplayer", "Pause control", "2", "Pausing a match: 0 off, 1 either player, 2 agreed (pausing and resuming are asked of the other player)." },
        { "Multiplayer", "Skip briefings", "0", "A match's briefings and debriefings skipped." },
        { "Multiplayer", "Relay", "0", "Host and join through a relay server (wowrelay, README-RELAY.txt) rather than directly." },
        { "Multiplayer", "Relay server", "", "The relay's address (host or host:port, port 29899 if none)." },
        { "Multiplayer", "Player icon", "", "The player's icon: an .ico of the Icons folder, by name (Colours, Your icon). Empty: none." },
        { "Multiplayer", "Port", "29898", "The port a directly hosted match listens on (TCP). The LAN announcements use UDP 29897." },
        { "Multiplayer", "Join", "", "The address (host or host:port) or the relay's game code last joined." },
        // [WoW Engine]
        { "Install", "Smaller archives", "1", "DAT\\Dat.wow (and MAPS\\MAPS.WoW where it gains) written again smaller: each sprite's runs packed\ntighter and a row the same as one before it shared, the same entries stored once (about 2.5 MB of Dat.wow's 25).\nEvery entry checked to read the same; the original game reads it as before." },
        { "Install", "Music as FLAC", "1", "The ripped music (Music-Human, Music-Martian) made FLAC: lossless, about half the size of the WAVs\n(some 160 MB less), ripped straight to FLAC from round 598. Each track decoded again and compared before it's kept.\nWoW Engine plays FLAC, and the original game does with WoWRevived's _inmm.dll from round 597." },
        { "Install", "Packed Dat.wow", "", "(Kept by the install, round 598) Dat.wow's size once it was made smaller, so the launcher's Tidy or shrink\nthe install doesn't offer it again; a Dat.wow copied again (another size) is offered again." },
        { "Install", "Tidied", "", "(Kept by the launcher, round 601) the tidy version the install was last found tidy at: while it's the\nlauncher's own (now 1), Options has no Tidy row unless there's something to shrink; a release adding a new kind\nof leftover raises its version, and the launcher looks again at its next start." },
        { "Launcher", "Play with", "WoW Engine", "What the launcher's Start buttons start (round 399; its Options): WoW Engine, or The original game\n(WoWRevived's WoW_patched.exe in the game's folder, reading this same file)." },
        { "Launcher", "Larger minimaps", "0", "(round 622) The original game's Larger Minimaps, as WoWRevived's old launcher had them: 1, its battle map's\nmini-maps at twice the size (MAPS\\extra\\larger, made from the regular ones) and the 24 pixel unit counters, put in as\nit starts and never seen by WoW Engine (WoWLauncher, Options, The original game's options)." },
        { "WoW Engine", "Started", "", "Set at the first start (round 390): before it, the game starts as the original game only." },
        { "WoW Engine", "Data analysis counts", "0", "What the Data Analysis screen (Game Options) counts (round 568): 0 the base game's setups, as\nbefore (the earths, the maps, a skirmish's settings); 1 every WoW Engine option as well, each on/off doubling the\ncount; 2 every playthrough as well (each counter's war map order hour by hour, a campaign's year long): an absurd\nnumber. The earth editor's count is always the base game's." },
        { "WoW Engine", "Windowed", "0", "Play in a window (Alt + Enter switches)." },
        { "WoW Engine", "Stretch", "0", "Stretch the picture to fill the screen instead of keeping its shape." },
        { "WoW Engine", "System Cursor", "0", "Use the system's mouse pointer instead of the game's." },
        { "WoW Engine", "Window Size", "1280,720", "The window's size, kept as it's resized (width,height). Left out: the screen size, as far as the desktop allows." },
        { "WoW Engine", "Language", "English", "The install's language (WoWLauncher sets it from the discs)." },
        { "WoW Engine", "Music plays on past the menus", "1", "1 (the default): closing the war map's or battle map's menu leaves the track playing, whatever\n[Modern] \"Music holds as the original\" says. 0: the menu's close runs the map's music step, as the original's does." },
        { "WoW Engine", "CD Player Music Continues", "0", "The CD player's track goes on playing after its menu is left." },
        // [Keys]
        { "Keys", "War map scroll up", "Up", "" }, { "Keys", "War map scroll down", "Down", "" },
        { "Keys", "War map scroll left", "Left", "" }, { "Keys", "War map scroll right", "Right", "" },
        { "Keys", "War map top", "PageUp", "" }, { "Keys", "War map bottom", "PageDown", "" },
        { "Keys", "War map centre on sector", "Home", "" }, { "Keys", "War map unit view", "F1", "" },
        { "Keys", "War map construction view", "F2", "" }, { "Keys", "War map resource view 1", "F3", "" },
        { "Keys", "War map resource view 2", "F4", "" }, { "Keys", "War map resource view 3", "F5", "" },
        { "Keys", "War map next view", "Space", "" }, { "Keys", "War map research", "R", "" },
        { "Keys", "War map stop time", "Backspace", "" }, { "Keys", "War map message history", "M", "" },
        { "Keys", "War map panel", "Tab", "" },
        { "Keys", "War map holdings view", "F6", "" }, { "Keys", "War map tally", "F7", "" },     // (round 585)
        { "Keys", "War map speed 1", "1", "" }, { "Keys", "War map speed 2", "2", "" }, { "Keys", "War map speed 3", "3", "" },   // (round 629)
        { "Keys", "War map speed 4", "4", "" }, { "Keys", "War map speed 5", "5", "" }, { "Keys", "War map speed 6", "6", "" },
        { "Keys", "War map speed 7", "7", "" }, { "Keys", "War map speed 8", "8", "" }, { "Keys", "War map speed 9", "9", "" },
        { "Keys", "War map speed 10", "0", "" },
        { "Keys", "War map zoom in", "=", "" }, { "Keys", "War map zoom out", "-", "" }, { "Keys", "War map zoom reset", "Z", "" },   // (round 631)
        { "Keys", "Battle scroll up", "Up", "" }, { "Keys", "Battle scroll down", "Down", "" },
        { "Keys", "Battle scroll left", "Left", "" }, { "Keys", "Battle scroll right", "Right", "" },
        { "Keys", "Battle top", "PageUp", "" }, { "Keys", "Battle bottom", "PageDown", "" },
        { "Keys", "Battle centre on selection", "Home", "" }, { "Keys", "Battle previous unit", ",", "" },
        { "Keys", "Battle next unit", ".", "" }, { "Keys", "Battle halt", "Backspace", "" },
        { "Keys", "Battle minimap", "Tab", "" }, { "Keys", "Battle zoom in", "=", "" },
        { "Keys", "Battle zoom out", "-", "" }, { "Keys", "Battle zoom reset", "R", "" },
        { "Keys", "Battle build list", "B", "" }, { "Keys", "Battle large map", "M", "" },
        { "Keys", "Battle keep favourite", "F12", "" },
        // (round 385) the battle map editor's and the war map editor's keys; a key's name may also be Mouse Middle,
        // Mouse 4, Mouse 5 or a game pad's button (Pad A, Pad D-pad Up...)
        { "Keys", "Battle editor raise", "PageUp", "" }, { "Keys", "Battle editor lower", "PageDown", "" },
        { "Keys", "Battle editor flatten", "End", "" }, { "Keys", "Battle editor water", "W", "" },
        { "Keys", "Battle editor pod", "P", "" }, { "Keys", "Battle editor fractal", "F", "" },
        { "Keys", "Battle editor next fractal", "G", "" }, { "Keys", "War map editor add sector", "A", "" },
        { "Keys", "War map editor cut sector", "Delete", "" }, { "Keys", "War map editor larger", "=", "" },
        { "Keys", "War map editor smaller", "-", "" }, { "Keys", "War map editor wider", "]", "" },
        { "Keys", "War map editor narrower", "[", "" }, { "Keys", "War map editor reset", "R", "" },
        { "Keys", "War map editor new seed", "N", "" }, { "Keys", "War map editor other side", "H", "" },
        { "Keys", "War map editor jelly", "J", "" }, { "Keys", "War map editor land pull", "L", "" },
        { "Keys", "War map editor undo", "Backspace", "" },
        { "Keys", "Battle editor place a unit", "U", "" },
        { "Keys", "Battle editor clone brush", "C", "" },
        { "Keys", "Battle editor build sites", "I", "" },
        { "Keys", "Battle editor place menu", "N", "" },
        { "Keys", "War map editor merge", "M", "" },
        { "Keys", "War map editor border roughness", "E", "" },
        { "Keys", "War map editor border fractal", "F", "" },
        { "Keys", "War map editor paint sea", "W", "" },
        // (round 632) walk about, the battle map's F8/F9/X, the editor's Delete/Insert, the earth drawing
        { "Keys", "Battle walk about", "F8", "" },
        { "Keys", "Battle hide the HUD", "F9", "" },
        { "Keys", "Battle station's other side", "X", "" },
        { "Keys", "Battle editor take off", "Delete", "" },
        { "Keys", "Battle editor move here", "Insert", "" },
        { "Keys", "Walk forward", "W", "" },
        { "Keys", "Walk back", "S", "" },
        { "Keys", "Walk aside left", "A", "" },
        { "Keys", "Walk aside right", "D", "" },
        { "Keys", "Walk forward 2", "Up", "" },
        { "Keys", "Walk back 2", "Down", "" },
        { "Keys", "Walk turn left", "Left", "" },
        { "Keys", "Walk turn right", "Right", "" },
        { "Keys", "Walk round left", "Q", "" },
        { "Keys", "Walk round right", "E", "" },
        { "Keys", "Walk aside left 2", ",", "" },
        { "Keys", "Walk aside right 2", ".", "" },
        { "Keys", "Walk rise", "PageUp", "" },
        { "Keys", "Walk sink", "PageDown", "" },
        { "Keys", "Walk look up", "=", "" },
        { "Keys", "Walk look down", "-", "" },
        { "Keys", "Walk level", "Home", "" },
        { "Keys", "Walk seat pitch down", "End", "" },
        { "Keys", "Walk switch view", "V", "" },
        { "Keys", "Walk run the battle", "P", "" },
        { "Keys", "Walk follow the fighting", "C", "" },
        { "Keys", "Walk show what's missing", "L", "" },
        { "Keys", "Walk ride", "R", "" },
        { "Keys", "Walk fly round", "O", "" },
        { "Keys", "Walk fire", "Space", "" },
        { "Keys", "Walk HUD layout", "H", "" },
        { "Keys", "Walk HUD sight", "G", "" },
        { "Keys", "Drawing brush", "B", "" },
        { "Keys", "Drawing fill", "F", "" },
        { "Keys", "Drawing brush smaller", "[", "" },
        { "Keys", "Drawing brush larger", "]", "" },
        { "Keys", "Drawing view", "V", "" },
        { "Keys", "Drawing look", "T", "" },
        { "Keys", "Drawing whole map", "Home", "" },
        { "Keys", "Drawing whole map 2", "W", "" },
        { "Keys", "Drawing new seed", "N", "" },
        { "Keys", "Drawing zoom in", "=", "" },
        { "Keys", "Drawing zoom out", "-", "" },
        { "Keys", "Drawing pan left", "Left", "" },
        { "Keys", "Drawing pan right", "Right", "" },
        { "Keys", "Drawing pan up", "Up", "" },
        { "Keys", "Drawing pan down", "Down", "" },
        { "Keys", "Drawing make this earth", "Return", "" },
        { "Keys", "Drawing more tools", "Tab", "" },
        // (round 633) every key the game reads: empty, the key itself; set, another key, button or pad button acts as it
        { "Keys", "Key Escape", "", "" },
        { "Keys", "Key Return", "", "" },
        { "Keys", "Key Space", "", "" },
        { "Keys", "Key Tab", "", "" },
        { "Keys", "Key Backspace", "", "" },
        { "Keys", "Key Delete", "", "" },
        { "Keys", "Key Insert", "", "" },
        { "Keys", "Key Home", "", "" },
        { "Keys", "Key End", "", "" },
        { "Keys", "Key PageUp", "", "" },
        { "Keys", "Key PageDown", "", "" },
        { "Keys", "Key Up", "", "" },
        { "Keys", "Key Down", "", "" },
        { "Keys", "Key Left", "", "" },
        { "Keys", "Key Right", "", "" },
        { "Keys", "Key Left click", "", "" },
        { "Keys", "Key Right click", "", "" },
        { "Keys", "Key Left Ctrl", "", "" },
        { "Keys", "Key Right Ctrl", "", "" },
        { "Keys", "Key Left Shift", "", "" },
        { "Keys", "Key Right Shift", "", "" },
        { "Keys", "Key Left Alt", "", "" },
        { "Keys", "Key Right Alt", "", "" },
        { "Keys", "Key Pause", "", "" },
        { "Keys", "Key F1", "", "" },
        { "Keys", "Key F2", "", "" },
        { "Keys", "Key F3", "", "" },
        { "Keys", "Key F4", "", "" },
        { "Keys", "Key F5", "", "" },
        { "Keys", "Key F6", "", "" },
        { "Keys", "Key F7", "", "" },
        { "Keys", "Key F8", "", "" },
        { "Keys", "Key F9", "", "" },
        { "Keys", "Key F10", "", "" },
        { "Keys", "Key F11", "", "" },
        { "Keys", "Key F12", "", "" },
        { "Keys", "Key 1", "", "" },
        { "Keys", "Key 2", "", "" },
        { "Keys", "Key 3", "", "" },
        { "Keys", "Key 4", "", "" },
        { "Keys", "Key 5", "", "" },
        { "Keys", "Key 6", "", "" },
        { "Keys", "Key 7", "", "" },
        { "Keys", "Key 8", "", "" },
        { "Keys", "Key 9", "", "" },
        { "Keys", "Key 0", "", "" },
        { "Keys", "Key A", "", "" },
        { "Keys", "Key B", "", "" },
        { "Keys", "Key C", "", "" },
        { "Keys", "Key D", "", "" },
        { "Keys", "Key E", "", "" },
        { "Keys", "Key F", "", "" },
        { "Keys", "Key G", "", "" },
        { "Keys", "Key H", "", "" },
        { "Keys", "Key I", "", "" },
        { "Keys", "Key J", "", "" },
        { "Keys", "Key K", "", "" },
        { "Keys", "Key L", "", "" },
        { "Keys", "Key M", "", "" },
        { "Keys", "Key N", "", "" },
        { "Keys", "Key O", "", "" },
        { "Keys", "Key P", "", "" },
        { "Keys", "Key Q", "", "" },
        { "Keys", "Key R", "", "" },
        { "Keys", "Key S", "", "" },
        { "Keys", "Key T", "", "" },
        { "Keys", "Key U", "", "" },
        { "Keys", "Key V", "", "" },
        { "Keys", "Key W", "", "" },
        { "Keys", "Key X", "", "" },
        { "Keys", "Key Y", "", "" },
        { "Keys", "Key Z", "", "" },
        { "Keys", "Key Equals", "", "" },
        { "Keys", "Key Minus", "", "" },
        { "Keys", "Key Left Bracket", "", "" },
        { "Keys", "Key Right Bracket", "", "" },
        { "Keys", "Key Comma", "", "" },
        { "Keys", "Key Full Stop", "", "" },
        { "Keys", "Key Slash", "", "" },
        { "Keys", "Key Semicolon", "", "" },
        { "Keys", "Key Apostrophe", "", "" },
        { "Keys", "Key Grave", "", "" },
        { "Keys", "Key Backslash", "", "" },
        { "Keys", "Key Keypad Plus", "", "" },
        { "Keys", "Key Keypad Minus", "", "" },
        { "Keys", "Key Keypad Enter", "", "" },
        // [Main]
        { "Main", "Game Frequency", "30", "Updates a second. The game is made for 30." },
        { "Main", "Enable Network Version", "0", "The network version's menus (network play isn't in the engine yet)." },
        { "Main", "Skip", "0", "Start straight at Start New Campaign." },
        // [Screen]
        { "Screen", "Size", "1920,1080", "The screen size (width,height), from Display Settings. Left out: the desktop's resolution on the first start." },
        { "Screen", "Support screen size", "640,480", "(round 623) The original game's menus' size, written with Size by WoWLauncher's original game options." },
        { "Screen", "Scroll Border", "4", "How near the screen's edge (in pixels) the mouse scrolls the maps, full screen (32 in a window)." },
        { "Screen", "BPP", "16", "The original's colour depth box (only with Original Display Settings; the engine always draws in full colour)." },
        { "Screen", "Scroll Speed", "40", "How fast the maps scroll." },
        { "Screen", "Tool Tip Enable", "1", "Tool tips. 1 on, 0 off." },
        { "Screen", "Tool Tip Delay", "70", "How long the pointer rests before a tool tip shows." },
        { "Screen", "Quick Tool Tip Delay", "15", "The same, when a tool tip was shown just before." },
        { "Screen", "Slow Tool Tip Delay", "150", "The delay for the slower tool tips." },
        { "Screen", "Tool Tip Offset", "16", "How far from the pointer a tool tip shows, in pixels." },
        // [Options]
        { "Options", "Show Smoke & particles", "1", "" },
        { "Options", "Show gouraud shading", "1", "" },
        { "Options", "Show vehicle shadows", "1", "" },
        { "Options", "Show lights", "1", "" },
        // [Sound\Volume]
        { "Sound\\Volume", "Master", "1.000000", "" },
        { "Sound\\Volume", "CD Music", "1.000000", "The CD music's volume, under Master (the engine's own, update 268: the game had no control for it)." },
        { "Sound\\Volume", "Ambient", "1.000000", "" },
        { "Sound\\Volume", "Engine", "1.000000", "" },
        { "Sound\\Volume", "Explosions", "1.000000", "" },
        { "Sound\\Volume", "Weapons", "1.000000", "" },
        { "Sound\\Volume", "Special", "1.000000", "" },
        { "Sound\\Volume", "Speech", "1.000000", "" },
        { "Sound\\Volume", "CD", "1", "The CD music. 1 on, 0 off." },
        { "Sound\\Volume", "CD-Focus", "0", "Music playback: the music goes on while the window is out of focus or minimised." },
        // [Sound]
        { "Sound", "Minimum Audible Volume", "0.050000", "Sounds quieter than this aren't played." },
        { "Sound", "Inner border", "-320,-200,320,200", "Where a sound is heard at full volume, around the middle of the view (left,top,right,bottom at 640 x 480;\nscaled to the view). Left out: these." },
        { "Sound", "Outer border", "-640,-400,640,400", "Where a sound fades to nothing." },
        { "Sound", "Inner Ambient border", "-640,-400,640,400", "The same for background sounds." },
        { "Sound", "Outer Ambient border", "-960,-600,960,600", "" },
        { "Sound", "Search Libraries First", "0", "1: the game's sound libraries before loose sound files (README-SOUNDS.txt), which are then only used for\nsounds the libraries don't have." },
        // [Event]
        { "Event", "Command Centre Built", "0", "" },
        { "Event", "Construction Completed", "0", "" },
        { "Event", "Constructor Idle", "1", "" },
        { "Event", "Facility Idle", "1", "" },
        { "Event", "Research Completed", "1", "" },
        { "Event", "Resource Alert", "1", "" },
        { "Event", "Resource Warning", "0", "" },
        { "Event", "Scenery Rebuilt", "0", "(round 582) WoWEngine's own: with Rebuild the sector's buildings, a box each time a sector's fallen scenery stands\nagain or a landed pod's wreck is cleared (the messages say it either way). Modern Gameplay, The map's buildings." },
        { "Event", "Travel Interrupted", "1", "" },
        { "Event", "Unit Arrived At Destination", "0", "" },
        { "Event", "Unit Manufactured", "0", "" },
        // [Colours]
        { "Colours", "Hue Humans", "0", "The battle map's Human units' colours turned round the colour wheel, in degrees (0 as the original;\nGame Options, Colours sets it)." },
        { "Colours", "Hue Martians", "0", "The same for the Martians' units." },
        { "Colours", "Map Humans", "2E9A3C", "With Map preview: the Humans' sectors' colour, RRGGBB in hex (round 510; the classic green)." },
        { "Colours", "Map Martians", "C83030", "With Map preview: the Martians' sectors' colour, RRGGBB in hex (round 510; the classic red)." },
        { "Colours", "Map no one", "7C7C7C", "With Map preview: the colour of sectors no one holds, RRGGBB in hex (round 510)." },
        { "Colours", "Hue civil war other side", "150", "A civil war's other side's units turned, in degrees, so the two sides of one faction can be told apart." },
        { "Colours", "Hue third side", "120", "A battle's third side's units turned round the colour wheel on top of their faction's, in degrees\n(round 552: a battle skirmish's sides=3 or 4)." },
        { "Colours", "Hue fourth side", "240", "The same for a fourth side." },
        { "Macros", "F10", "", "(round 585) e.g. F3,wait:60,F4,wait:60,F5: each resource in turn" },
        { "Macros", "F11", "", "" }, { "Macros", "Shift+F12", "", "" },
        { "Mods", "Buildable scenery off", "", "(round 583) The scenery types Build the map's own buildings leaves out of the Build Lists, a \"|\" apart\n(\"215|301\"); empty, every one. The map's buildings, Buildable scenery sets them, a switch each." },
        { "Mods", "Enabled", "", "The mods turned on: their folders in Mods (the main folder's), a \"|\" apart, the first winning where two change\none file (Game Options, Mods sets it; used from the next start; README-MODS.txt)." },
        { "Editor", "Road brush width", "16", "The battle map editor's road brush (L; Shift+L at both ends of a straight stretch of the map's own road picks it\nup): how wide its band is laid, in the ground picture's pixels, 4-64 (round 561, TASKLIST A6b)." },
        { "Editor", "Railway brush width", "14", "The railway brush's (K; Shift+K picks up a stretch of the map's own track) band, 4-64 (round 561)." },
        { "Editor", "Road brush curves", "1", "1: the road and railway brushes bend from the last piece's direction to each new point, a smooth curve; 0\nstraight lines from point to point (Ctrl+L or Ctrl+K switches; round 561)." },
        { "Editor", "Most to a group", "8", "The save editor's most units to a group for the original game (round 387): a group past it shows in red,\nwith the warning that the original would crash on it; still saved as asked, up to the save's own 256." },
        { "Editor", "Mirror layout", "0", "1: the war map drawing's layout mirrored left to right: the colours on the right, the buttons laid from the\nright (round 456; the text and the map as they are). Round 503: the earth editor too, its menu on the left and\nthe earth on the right (V034-PLAN.md 2.9)." },
        { "Editor", "Flip layout", "0", "1: the war map drawing's layout flipped top to bottom: the buttons at the bottom, the status and the keys at\nthe top (round 456; the text and the map as they are). Round 503: the earth editor's text above its earth, and\nReshape by points' help line at the top." },
        { "Editor", "Scenery in the Build Lists", "0", "With Build lists in the editor: in the battle map editor, a constructor's Build List ends with every\ntype of the scenery (houses, lamps, trees, rocks, the pod, the original's unnamed objects), by category and number,\neach in its made icon (--make-icons; the empty frame and its number without one); one picked is set down by the\nplacement tool where the ground is clicked, as many as wanted, the right button putting it away (round 514,\nV034-PLAN.md 2.21). 0 none, as before." },
        { "Editor", "State browser", "0", "1: the war map editor's sector menu has Game state: every value of the running game that is the whole\ngame's or the sector's (the date, the view, the pods, the research, the sector's holder and objects), each with\nwhere the save keeps it and what moves it in play, and the sector's live economy (each kind's demand, supply and\nratio, and the efficiency); a value that can be set is stepped by -100 to +100 through the save editor, undoable\n(round 522, V034-PLAN.md 2.11; wowdump --state does the same from the command line). 0 none, as before." },
        { "Editor", "Other side's icons", "0", "With Build lists in the editor: the icons the other side's types are drawn with, 0 the grey set (frames\n150-299 of the list's sprite, taken as the Human side's own icons), 1 the coloured set, the leftover renders from the game's\ndevelopment (the Human types in the Martian file) filtered out to grey, 2 the coloured set unfiltered (round 470,\n472; ARTWORK.md)." },
        { "Editor", "Build lists in the editor", "0", "1: in the editor, a construction vehicle's or a factory's own Build List (selected on the battle map or\nthe war map) offers every type it makes, research and the sector's limits aside, and what it builds stands\nfinished at once (round 462), the other side's types of its kind after its own (round 469); U's place menu\nstays as it is." },
        { "Editor", "Place by hologram", "0", "1: a unit or building chosen in the battle map editor's place menu (U) is held under the mouse as a\nlight green hologram (red where play wouldn't take it) until a click sets it down; Escape sets it down where\nU was pressed (round 458). Its own model when one of its kind is on the map, else the space it takes." },
        { "Editor", "Earth view", "0", "How the war map drawing shows the earth (round 457): 0 flat colours, 1 shaded by its relief, 2 the war map's own look\n(round 495, a made earth's). Kept when the drawing's View button is pressed; the earth editor's preview follows it unless Preview view says otherwise." },
        { "Editor", "Menu editor", "1", "Ctrl+F11 on any menu (round 586, README section 15 \"Menu editor\"): the menu edited where it is shown. A click\npicks a row, a drag onto another (or Shift+Up / Down) moves it, Delete hides it, Insert shows the hidden again, F2\nrenames it, R puts the engine's menu back, Escape ends. Each change is written to WoWEngine.ini's section for the\nmenu ([Modern] \"Menus file\" must be 1). Also the Editors list's Menu editor row. 0: Ctrl+F11 does nothing." },
        { "Editor", "Theme", "0", "How the editors look (round 496): 0 plain (flat greys), 1 the side's own look: the menus' backdrop\nbehind the war map drawing, its panels darkened over it, its buttons in the side's colours (brass for the\nHumans, red and green for the Martians). Round 498: Reshape by points (T there too) and the earth editor's\npreview the same: the backdrop darkened behind the earth, framed in brass or red. Round 501: the Editors list on the game's sepia\ntitle picture with the Rage logo." },
        { "Editor", "Full window", "0", "1: the menu-built editors (the earth editor, the save editor and its menus, the AI and OJD editors, Unit\nrecords, AI tables, Texts, the Editors list) laid on the whole window rather than a 640 x 480 picture scaled up:\nthe rows in the middle at the Menu scale, the earth editor's earth taking the room beside its menu, the editors'\nlists as many rows a page as the window holds ([Menu pages] caps still apply) (round 506, V034-PLAN.md 2.8)." },
        { "Editor", "Preview view", "-1", "The earth editor's preview (round 457): -1 as the drawing's (Earth view), 0 flat colours, 1 shaded by the\nrelief, 2 the war map's own look (round 495). V on the earth editor changes this one when it's set, else Earth view." },
        { "Editor", "Zoom into the drawing", "0", "Milliseconds the war map drawing takes to grow out of the earth editor's preview when it's opened from it\n(a double click on the preview; round 457). 0: no zoom, at once; 300 or so a quick one." },
        { "Editor", "Most to a group of singles", "4", "The most for the kinds the original fields one at a time (the handling and digging machines among them),\npast which the save editor shows red (round 405)." },
        { "Restore", "Keep", "Screen|WoW Engine|Keys|Colours|Mods|Skirmish|Restore", "The sections Restore every setting keeps as they are, a \"|\" apart: take one away and it goes back to its\ndefaults with the rest; add one (Sound\\Volume, Modern...) and it's kept too." },
        { "Colours", "In campaigns", "0", "1: these colours in the Human and Martian campaigns too; 0: the original colours there (a game's own colours,\nset in that game or by its custom campaign, still apply). The civil wars, skirmishes and network matches always use them." },
        { "Colours", "Menu Heading", "7", "" }, { "Colours", "Menu Items", "4", "" }, { "Colours", "Menu Static Text", "4", "" },
        { "Colours", "Menu Glow First", "4", "" }, { "Colours", "Menu Glow Last", "9", "" }, { "Colours", "Message Text", "19", "" },
        { "Colours", "Messagebox Command", "22", "" }, { "Colours", "Messagebox Detail", "21", "" }, { "Colours", "Info Page Text", "15", "" },
        { "Colours", "Briefing Heading", "17", "" }, { "Colours", "Briefing Detail", "18", "" }, { "Colours", "Briefing Sector Name", "17", "" },
        { "Colours", "Research Current", "25", "" }, { "Colours", "Research Normal", "26", "" }, { "Colours", "Research New", "27", "" },
        { "Colours", "Research Heading", "17", "" }, { "Colours", "Research Proposal", "26", "" }, { "Colours", "Research Detail", "26", "" },
        { "Colours", "Research Specification", "26", "" }, { "Colours", "Research Enhancement", "26", "" },
        // [Game]
        { "Game", "Time Of Day", "0", "With the curtains cheat (or [Debug] Mat) on, this hour (1 to 23) lights every battle map, 12 noon; 0: the\nwar map's clock (a new campaign starts at midnight)." },
        { "Game", "ISO Brightness", "0.500000", "How brightly lights light the buildings and scenery." },
        { "Game", "WOF Brightness", "2.500000", "How brightly lights light the units." },
        // the rest
        { "Briefing", "Delay", "30", "How long the briefing shows before the battle map, in updates (30 a second)." },
        { "Debriefing", "Delay", "300", "How long the debriefing shows before the war map, in updates." },
        { "BuildList", "Top", "70", "" },
        { "BuildList", "Left", "0", "" },
        { "Research", "Human Open Rate", "20", "How fast a research plan opens in a Human game." },
        { "Research", "Martian Open Rate", "10", "The same in a Martian game." },
        { "BattleMap", "EnableFogOfWar", "1", "1: the fog of war over the battle map beyond your units' sight; 0: none (the datsun cheat takes it\noff too). The dark of a night battle is the hour's light, not the fog: see [Game] Time Of Day." },
        { "BattleMap", "Fog darkness", "0.700000", "" },
        { "BattleMap", "Fog return rate", "5", "" },
        { "BattleMap", "Fog update freq", "15", "" },
        { "BattleMap", "Fog smooth index", "128", "" },
        { "BattleMap", "Fog vert dropoff", "3", "" },
        { "BattleMap", "Fog damage delta", "0", "" },
        { "BattleMap", "Fog vert damage radius", "16", "" },
        { "BattleMap", "Damage reduction divisor", "500", "How fast a sector's scorch marks fade: 1000 / this off each point at each battle." },
        { "Demo", "Playback Files", "4", "How many input recordings are kept (playback.1 to playback.4, used in turn)." },
        { "System", "ZMapRes", "400", "The size of the battle map's depth grid's cells." },
        { "Debug", "Load scenery", "1", "Load each battle map's scenery." },
        { "Debug", "Dave", "0", "Developers' notes in WoWEngine.log (each sound's name as it's first played, and more)." },
        { "Debug", "Mat", "0", "A developers' switch: [Game] Time Of Day, and the other side's units can be ordered." },
        { "Debug", "Charlie", "0", "A developers' switch on the war map." },
        { "Debug", "Edit functionality", "0", "The developers' war map editing." },
        // [Tweak]
        { "Tweak", "Max units in sector", "15", "How many of a side's units a sector holds." },
        { "Tweak", "Max boats in sector", "5", "How many boats a sector holds." },
        { "Tweak", "Pod Interval (hours)", "24", "Hours between the Martians' pods." },
        { "Tweak", "Pods", "8", "How many pods the Martians get in all (the original: 8; 0 none)." },
        { "Tweak", "Pod sector", "0", "Where the Martians' pods land: 0 drawn from the eight pod sectors near their home, as the original; a\nsector's number (1-30, one the earth has), every pod there; a mod's \"pod sector\" over it (round 475)." },
        { "Tweak", "Pod load", "0", "What each pod carries: 0 one of the original's four loads drawn; 1 a Scout Machine, 2 Scout and Handling\nMachines, 3 Scout Machine and Digging Mechanism (4 as 2, the original's fourth); a mod's \"pod load\" over it (round 475)." },
        { "Tweak", "Pod research hours", "240", "With [Modern] \"Pod requests\" 2: the hours the Martians' research takes for Pods from Mars (round 477)." },
        { "Tweak", "Carrying research hours", "48", "With [Modern] \"Carrying research\": the hours of a Landers or Handling grade, times the grade (48: 2, 4 and 6 days)\n(round 576)." },
        { "Tweak", "Pod request hours", "72", "With [Modern] \"Pod requests\": the hours from asking for a pod to its landing, its flight from Mars (round 476;\nnever at once, 1 at least)." },
        { "Tweak", "Pod units", "", "The types a pod carries, over Pod load: numbers apart by commas, as \"62, 89, 91\" (at most 16; ones the unit\ntable doesn't know left out); a mod's \"pod units\" over it (round 475)." },
        { "Tweak", "HumanFriend Armour Modifier", "1.800000", "" }, { "Tweak", "HumanEnemy Armour Modifier", "1.800000", "" },
        { "Tweak", "MartianFriend Armour Modifier", "1.800000", "" }, { "Tweak", "MartianEnemy Armour Modifier", "1.800000", "" },
        { "Tweak", "HumanFriend Manufacture Modifier", "1.000000", "How long building takes: a building's or unit's days times this, so lower is faster (0.5 twice as fast).\nFriend is the side you play, Enemy the computer's (its times by the difficulty too)." }, { "Tweak", "HumanEnemy Manufacture Modifier", "0.850000", "" },
        { "Tweak", "MartianFriend Manufacture Modifier", "1.000000", "" }, { "Tweak", "MartianEnemy Manufacture Modifier", "0.850000", "" },
        { "Tweak", "HumanFriend Research Modifier", "0.750000", "How long research takes, as the Manufacture Modifiers: lower is faster." }, { "Tweak", "HumanEnemy Research Modifier", "0.750000", "" },
        { "Tweak", "MartianFriend Research Modifier", "0.750000", "" }, { "Tweak", "MartianEnemy Research Modifier", "0.750000", "" },
        { "Tweak", "Scenery Armour Modifier", "1.200000", "" },
        { "Tweak", "Resource Buffer", "30.000000", "" },
        { "Tweak", "Resource Drop Off Rate", "3.000000", "" },
        { "Tweak", "Distance Crippler VX", "0.500000", "" },
        { "Tweak", "Distance Crippler VY", "0.500000", "" },
        { "Tweak", "AI Aggression Value", "0.500000", "The computer player's war map tuning (the AI values below)." },
        { "Tweak", "AI Build Resfac Eagerness", "50.000000", "" }, { "Tweak", "AI Eff Threshold", "0.600000", "" },
        { "Tweak", "AI Frontline Attractor", "2.000000", "" }, { "Tweak", "AI Frontline Attractor for Defences", "2.000000", "" },
        { "Tweak", "AI Invader NFriend Mul", "3000.000000", "" }, { "Tweak", "AI Invasion Threshold PC", "150.000000", "" },
        { "Tweak", "AI Minimum Rr", "8.000000", "" }, { "Tweak", "AI Move Threshold", "1.050000", "" },
        { "Tweak", "AI Movement Temperature", "0.250000", "" }, { "Tweak", "AI Outnumber Force", "1.100000", "" },
        { "Tweak", "AI Panic Build Threshold", "500.000000", "" }, { "Tweak", "AI Retain Force", "0.200000", "" },
        { "Tweak", "AI safe sector repeller Mul", "2.000000", "" },
        { "Tweak", "AI strength table Human multiplier", "1.000000", "" }, { "Tweak", "AI strength table Martian multiplier", "2.000000", "" },
        { "Tweak", "VisRadMul", "1.500000", "How far units see, as a multiple of their vision." },
        { "Tweak", "Audible radius multiplier", "1.000000", "" },
        { "Tweak", "Quick Cancel Timeout", "5", "How long the right button is held for the popup menu's quick cancel, in updates." },
        { "Tweak", "No-build border width (vertices)", "16", "How far from the battle map's edge nothing can be built." },
        { "Tweak", "Max Slope For Building On", "6", "The steepest ground a building can be placed on (1 to 16, the land's slope steps; higher lets\nyou build on steeper slopes)." },
        { "Tweak", "ISO obj col rad mul", "0.660000", "A building's or scenery object's collision radius as a share of its model's size." },
        { "Tweak", "Warmap Zoomer Speed", "1.500000", "" },
        { "Tweak", "Battlemap Zoomer Speed", "2.500000", "" },
        { "Tweak", "Clunting Speed", "7.000000", "How fast the war map's counters slide into place." },
        { "Tweak", "WM clunting res", "36", "" }, { "Tweak", "WM clunting adj", "4", "" },
        { "Tweak", "Route clunting width", "4", "" }, { "Tweak", "Route clunting spacing", "4", "" },
        { "Tweak", "Res Stack XO", "4", "" }, { "Tweak", "Res Stack YO", "16", "" },
        { "Tweak", "Text Line Spacing", "4", "" },
        { "Tweak", "Water twinkles per frame", "20", "" },
        // [Vehicles]
        { "Vehicles", "maxAcc", "1.000000", "" },
        { "Vehicles", "arrivalAccMax", "0.200000", "" }, { "Vehicles", "arrivalAccWeight", "0.330000", "" }, { "Vehicles", "arrivalRadius", "1.500000", "" },
        { "Vehicles", "attractAccMax", "0.100000", "" }, { "Vehicles", "attractAccWeight", "0.001000", "" },
        { "Vehicles", "attributeAccMax", "0.200000", "" }, { "Vehicles", "attributeAccWeight", "0.300000", "" },
        { "Vehicles", "avoidanceAccMax", "0.100000", "" }, { "Vehicles", "avoidanceAccWeight", "0.150000", "" },
        { "Vehicles", "brakingAccMax", "0.200000", "" }, { "Vehicles", "brakingAccWeight", "0.100000", "" },
        { "Vehicles", "separationAccMax", "0.100000", "" }, { "Vehicles", "separationAccWeight", "0.200000", "" },
        { "Vehicles", "targAccMax", "0.150000", "" }, { "Vehicles", "targAccWeight", "0.003000", "" },
        { "Vehicles", "velMatchAccMax", "0.030000", "" }, { "Vehicles", "velMatchAccWeight", "0.080000", "" },
        { "Vehicles", "collisionCheckDist", "0.500000", "" },
        { "Vehicles", "speedCostDivisor", "25.000000", "" },
        { "Vehicles", "startTurnRate", "12", "" },
        { "Vehicles", "turnAnimRate", "0.020000", "" },
    };

    inline std::vector<std::string> Lines(const char* text)
    {
        std::vector<std::string> out;
        std::string t = text;
        if (t.empty()) return out;
        size_t start = 0;
        for (size_t nl; (nl = t.find('\n', start)) != std::string::npos; start = nl + 1) out.push_back(t.substr(start, nl - start));
        out.push_back(t.substr(start));
        return out;
    }

    // Every setting documented in an ini (IniStore, WoWPatches/Common: its Document, which adds nothing twice).
    // True if anything was added (then the caller saves it).
    // (round 485) whether Document writes the setting as a live line (see there)
    inline bool Written(const Setting& s)
    {
        auto is = [](const char* a, const char* b) { return std::string_view(a) == b; };
        if (!*s.example) return false;
        if (is(s.section, "WoW Engine") && (is(s.name, "Window Size") || is(s.name, "Started") || is(s.name, "Language"))) return false;
        if (is(s.section, "Screen") && is(s.name, "Size")) return false;
        return true;
    }

    // (round 627) settings taken out of the game: Document takes their lines out of an ini that still has them (each
    // start, an install or reinstall, Reset settings), so nothing is left that no longer does anything
    struct RetiredSetting { const char* section; const char* name; };
    inline constexpr RetiredSetting Retired[] = {
        // (round 627, the owner: "just strip that ini option altogether, heck its one day a year, it doesnt need to be an
        // ini option") the seasonal touches are always on (frontend/FrontEnd.cpp SeasonToday)
        { "Modern", "Seasonal touches" },
    };
    inline bool IsRetired(const std::string& section, const std::string& name)
    {
        auto same = [](const std::string& a, const char* b) {
            if (a.size() != std::strlen(b)) return false;
            for (size_t i = 0; i < a.size(); i++) if (std::tolower((unsigned char)a[i]) != std::tolower((unsigned char)b[i])) return false;
            return true;
        };
        for (const RetiredSetting& r : Retired) if (same(section, r.section) && same(name, r.name)) return true;
        return false;
    }

    template <class Ini> bool Document(Ini& ini)
    {
        bool changed = false;
        for (const RetiredSetting& r : Retired) changed |= ini.Retire(r.section, r.name);
        for (const Setting& s : Settings)
        {
            std::vector<std::string> sectionComment;
            for (const SectionInfo& info : Sections)
                if (std::string(info.name) == s.section) sectionComment = Lines(info.description);
            changed |= ini.Document(s.section, sectionComment, s.name, s.example, Lines(s.description));
            // (round 485, the owner: "the old version generated them commented out, we should remove or update that so
            // the inis come out usable from the get go"; a player's 0.3.3 report: edits behind the ; did nothing) each
            // setting written as a live line, at the value its example shows (a player's edit kept, the default
            // otherwise), but those whose example isn't a default (the window's and the screen's size: left out,
            // the desktop's), the empty ones and the first start's mark
            std::string set;
            if (Written(s) && !ini.Get(s.section, s.name, set))
            {
                std::string value = s.example;
                ini.ExampleValue(s.section, s.name, value);
                ini.Set(s.section, s.name, value);
                changed = true;
            }
        }
        return changed;
    }

    // (round 369, frontend/Presets.cpp) what Game Options, Presets sets a setting to (nothing: left as it is), by its
    // type, so a setting added to the table takes its place with no line of its own: preset 0 as the original game
    // (every [Modern] switch off but those whose names say "original", on; the multiplayer clock the original's; the
    // colours the original's; no mods), 1 the engine's defaults (the table's own), 2 every modern option on (every
    // [Modern] switch on but the "original" ones). A [Modern] number keeps the table's; "Discord rich presence" is
    // the player's own.
    inline const char* PresetValue(int preset, const Setting& s)
    {
        auto is = [](const char* a, const char* b) { return std::string_view(a) == b; };
        const bool switchType = is(s.example, "0") || is(s.example, "1");
        std::string lower = s.name;
        for (char& c : lower) c = char(c >= 'A' && c <= 'Z' ? c + 32 : c);
        const bool saysOriginal = lower.find("original") != std::string::npos;
        // (round 387) the master switch isn't a preset's: it's set by its own button, so the presets never hide the menus
        if (is(s.section, "Modern") && is(s.name, "Modern options")) return nullptr;
        if (is(s.section, "Modern"))
        {
            if (is(s.name, "Discord rich presence") || is(s.name, "Menus file") || is(s.name, "Menus file pages")) return nullptr;
            if (is(s.name, "Demo battle after")) return preset == 0 ? "0" : s.example;     // (round 560: on with WoW Engine's options)
            if (!switchType || preset == 1) return s.example;
            const bool on = preset == 2;
            return (saysOriginal ? !on : on) ? "1" : "0";
        }
        if (is(s.section, "Multiplayer") && is(s.name, "Speed control")) return preset == 0 ? "0" : s.example;
        if (is(s.section, "Multiplayer") && (is(s.name, "Constant speed") || is(s.name, "Pause control"))) return s.example;
        if (is(s.section, "Colours") && (std::string_view(s.name).substr(0, 3) == "Hue" || is(s.name, "In campaigns"))) return preset == 2 ? nullptr : s.example;
        if (is(s.section, "Mods") && (is(s.name, "Enabled") || is(s.name, "Buildable scenery off"))) return preset == 2 ? nullptr : "";   // (round 583: the second)
        // (round 437, the owner: the pods "a customisable control via the presets") the original's and the defaults'
        // 8 pods, one every 24 hours; every modern option on keeps the player's own
        if (is(s.section, "Tweak") && (is(s.name, "Pods") || is(s.name, "Pod Interval (hours)"))) return preset == 2 ? nullptr : s.example;
        if (is(s.section, "Tweak") && (is(s.name, "Pod sector") || is(s.name, "Pod load") || is(s.name, "Pod units"))) return preset == 2 ? nullptr : s.example;   // (round 475)
        return nullptr;
    }
}
