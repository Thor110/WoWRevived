WALK ABOUT (WoWEngine)

Walk about the battle map in first person, with the battle paused.

Turn it on: [Modern] "Walk about" = 1 in WoWRevived.ini. Single player only (never in a network match).

On the battle map:
  F8 ............... pause and walk about; F8 or Escape again to go back
  Arrows, W / S .... walk forward and back, turn
  A / D (or , .) ... step aside
  Page Up / Down ... rise and fall
  + / - ............ look up and down; Home levels the view
  O ................ fly slowly on and round (for filming)
  Shift ............ faster
  V ................ look down from above instead (below)
  P ................ let the battle run on round you (again: pause it); while it runs, click to select and order
  C ................ watch: up above, the camera following the fighting
  L ................ show what's still a picture (red) and a texture pack's models (green)
  R ................ ride the selected unit (or the one in the middle): Up / W on, Down / S stop,
                     Left / Right turn, Space fire, + / - look, R out, Escape out and back to the battle,
                     V first / third person (Page Up / Down: the camera nearer, farther),
                     H the Martian HUD's layout (9 ways), G its sight (cross, the HUD's pieces, doubled)
                     Ctrl+arrows, Ctrl+Page Up / Down, Ctrl+Home / End, Ctrl+M: this kind of unit's camera
                     (below, Ride cameras)
  F9 ............... hide or show the HUD (group icons, minimap), here and in the battle's own view

Watching the demo battles and replays: [Modern] "Watch in 3D" = 1 (the demo battles), 2 (the replays) or 3 (both)
opens them in the 3D view from above, following the fighting. In a replay the war map's calendar (clock or globe) is at the top
right: its slider, the digits 1-9 and 0 speed it up, a left or right click elsewhere back to normal ([Modern] "Replay clock").
[Modern] "Hide the HUD" = 1 starts the replays and demo battles with the HUD hidden, 2 every battle.

From above (Shift+F8 on the battle map, or V while walking): the battle seen from the game's own angle, round the
middle of the view, and turned to any side.
  Arrows, W A S D .. pan
  Ctrl+Left / Right, or Q / E ... turn round the middle
  Ctrl+Up / Down ... tilt (steeper or flatter)
  + / -, the wheel, Page Up / Down ... closer and farther
  Home ............. back to the game's own way and angle
  V ................ down onto the ground, walking

The view is drawn in 3D: smooth ground from the battle map's heights, and every building, tree and machine a clean
picture of itself standing up and turning to face you. [Modern] "Walk about drawing" = 0 brings back the older
column drawing.

The machines, guns and tripods are their own 3D models, solid from every side ("Walk about drawing" = 2, the
default; 1 shows them as upright pictures like the buildings).

The buildings and houses are their own 3D models too ("Walk about drawing" = 3, the default), wrapped in the
game's own pictures: from the game's angle they look as they always do, turned they're solid, open at the back
where the game never drew them. Trees stay pictures. Every change of view glides: F8 eases out of the battle's
view and back into it (centred on what you were looking at), V eases down and up, Home back to the game's angle.

Turned round, a building's back is open: the game never drew it (a texture pack's model can close it).

Unless you press P, nothing in the battle moves or changes while you walk. The view is made from the game's own pictures: buildings,
trees, tripods and vehicles stand as flat cut-outs facing the way the battle map's camera looks, as in the sprite
games of the early 1990s; each stands where it meets the ground, so from the game's own way they look right and,
turned to a side, thin. The buildings as true 3D models are next (docs/V034-PLAN.md Phase 4). More is planned (riding and driving a unit): docs/WALKABOUT.md.

Ride cameras (RideCameras.ini, beside WoWRevived.ini): where the camera sits when you ride each kind of unit. A
[Default] section and one for each unit type (its 0x number counts, the words are for reading), with the lines
Height, Forward, Side, Pitch, Model, Behind and Above. Height and Forward can be "auto" (worked out from the unit's
model: the front of its topmost part, the eye just ahead), "auto+6" / "auto-4", or a number. The file is read again
whenever it changes: edit it while you ride, save, and the camera moves. A unit type's section is written the first
time you ride one. While riding, Ctrl with Up / Down moves the camera forward or back, Page Up / Down up or down,
Left / Right sideways, Home / End tilts it, M shows the unit's own model round you, Backspace puts back [Default]'s
(Shift: bigger steps); each is written to the file, and a line at the top shows the values. A mod's own
RideCameras.ini is used while the mod is on. Display Settings, "Ride cameras: off" (or [Modern] "Ride cameras" = 0)
rides with the old camera, a little over the unit's picture.
