# Walk about: the battle map in first person (begun in update 326)

The owner (after update 325): "some fun little renders and some trickery and first person exploration ... a pause to
video record mode, and a Doom-like gameplay enabler to unit control, in theory a mod layer ... at first just a fun
pause and walk about the battle map, then more complicated steps." This is the first step: a Modern option,
`[Modern] "Walk about"` (off by default, so the game stays 1:1), single player only.

## Using it

On the battle map, **F8** pauses the battle and puts you on the ground in the middle of the view. **Arrows** or
**W / S** walk and turn, **A / D** (or , and .) step aside, **Page Up / Page Down** rise and fall, **+ / -** look up
and down, **Home** levels the view, **O** flies (on and slowly round: for filming), **Shift** goes faster, **F8** or
**Escape** goes back to the battle exactly where it was. Nothing in the battle moves or changes while you walk.

For renders and films: `WOWENGINE_WALK="x,y,eye,angle,pitch,fly"` in the environment starts the walk there (world
units; degrees, 270 looking up the map; screen rows; 1 to fly), and `--frames <folder>` saves every update's
picture (docs/TRAILER.md), so

    WOWENGINE_WALK="2584,3200,140,270,-30,1" WoWEngine <game> --skirmish "v1 seed=4F2A-91C3-0000-2 kind=battle hour=12" \
        --screenshot last.bmp "wait:120,f8" --ticks 300 --frames frames/

films the battle's own view for four seconds, then ten seconds of flying over it (update 326's film was made so).

(Round 632) Every key above can be changed on Game Options, Keys, "Walk about's keys" (the [Keys] rows "Walk forward",
"Walk turn left" and so on); F8 is the battle map's "Battle walk about" and F9 its "Battle hide the HUD". (Round 633) Escape, Shift
and Ctrl move with the Keys menu's Every key pages, as every other key does.

## How it works (the trick)

The battle map has no 3D scene: the land is height cells drawn from one angle, buildings are pictures drawn from that
angle, vehicles are models seen from it (BATTLEMAP.md). So the engine's own renderer draws the whole battlefield
twice from its usual angle, into pictures the size of the map: once with only the ground, once with everything (fog
and lights left out of both). Then:

- **the ground**: every 2 world units, the land's height (the landscape's own) and its colour where the ground
  picture shows that point (the iso projection: screen y = 0.707 y - 0.691 height);
- **what stands**: the pixels where the two pictures differ, in connected pieces; each piece stands on one line of
  the ground, where its lowest pixel meets the land, and each of its columns is stacked upward from there, a screen
  row being 1 / 0.691 of a world unit of height. So every building, tree, tripod and vehicle becomes a flat cut-out
  facing the way the original camera looked: the trick the sprite games of the early 1990s used;
- **the view**: each screen column a ray over that height map, front to back, filling each column upward from the
  last row drawn (the landscape renderers of the same years), the cut-outs drawn where they rise above the ground,
  a haze toward the distance and a sky by the hour's light.

`src/battlemap/Walk.cpp`; the pictures are made once, when F8 is pressed (a second or so for a large map).

**From above (round 544, the owner: "I think it really just needs pan with a key combo to rotate maybe or something
like that")**: Shift+F8, or V while walking, puts the same camera round a point of the ground (`Walk::orbit`: the
point, a distance along the ground, a tilt, 44 degrees the original's own, and a turn, 270 its own way): arrows or
W A S D pan, Ctrl+Left / Right or Q / E turn round the point, Ctrl+Up / Down tilt, + / -, the wheel or Page Up / Down
come closer, Home the original's way, V back on foot. The horizon is put so the point is the screen's middle (the
eye as far over it as the tilt says); the rays step 1.5 units from above (2-unit cells: none stepped over) and keep
a column's rows drawn by nearer things (from above the ground behind used to paint over a standing thing's foot).
Round 544 also stands each column of a standing thing where it meets the ground (its own lowest pixel), not on the
lowest line of all the touching things it belongs to: a base and its trees no longer stand far off or float, and a
building's two faces stand along its footprint. Seen the original's way it looks as the battle does; turned, the
cut-outs thin, until the buildings are models (V034-PLAN.md Phase 4).

**Drawn in 3D (round 545, after the owner's "just in your screenshots it look very jagged is all")**: [Modern]
"Walk about drawing" (1; 2, the default since round 546, the same with the units as models below; 0 the cut-outs above) draws the same scene with a real 3D renderer
(src/core/Raster3D: triangles with a depth buffer, textures sampled smoothly, the picture drawn at twice its size
and averaged down). The ground is a mesh with a corner every 16 world units at the land's own height, painted with
the captured ground picture; each unit and prop is captured alone as F8 is pressed (its shadow left out), cropped,
and drawn as a picture standing on its foot and turned to face the camera, one pixel a world unit. Nearer things hide
further ones by depth, so nothing paints over what's in front, and nothing is jagged. A new picture is drawn only when
the camera moves (about 0.1 s in software); the battle is paused while you look. The pictures face you, so from any
side they show the game's own face: the vehicles and tripods as their WOF models come next, then the buildings as
their IOB models made clean.

**The units as models (round 546)**: with "Walk about drawing" 2 (the default) every unit with a 3D model (the
machines, guns, tripods, the HQ's model parts) is drawn as that model instead of a picture: its pieces as the battle
last posed them, each face lit as the battle lights it (WofInstance::Faces) and its 8-bit texture read through the
battle's own shade table for it (each side's tint included), sampled smoothly inside the face's own texels and its
light blended between the table's levels. Faces aren't culled, so a model is solid from any side. Buildings, trees
and the rest of the scenery are still upright pictures; they're next, as their IOB models made clean.

**The buildings as models (round 547)**: with "Walk about drawing" 3 (the default) every building and piece of
scenery whose IOB model fits its picture is drawn as that model: its points placed by the fit (core/IobMesh) so
that from the game's angle it's exactly the picture, each patch a triangle textured from the picture and lit with
the game's own light for it. The backs, which the game never drew, are open. A texture pack's OBJ of the building
replaces it (MODELS.md "Buildings"). Trees, the red weed and some of Parliament's and the Abbey's parts stay
pictures.

**Glides (round 547)**: every change of view eases over 18 updates: F8 from the battle's own view (the game's
projection matched by a narrow lens from far off, at its zoom) into the view from above, V down to walking and back
up, Home back to the game's angle, and F8 or Escape back to the battle's view, which is scrolled to the point you
were looking at.

**The battle running (round 548)**: P lets the battle go on in the 3D view. Each update the units are made again
(their models posed where they've got to, a picture for what has none) and the flying effects added as pictures in
the air at their place and height, each its sprite's frame in the battle's colours; the bursts and smoke, which the
battle draws at 50%, drawn last and half over what's there (r3d Texture::half). The buildings and scenery are kept,
and made again only when one goes. While it runs the picture is drawn at its own size (not twice over) to keep up.
A click there goes to the battle's own handling: the unit under the mouse (within its size on the screen), or the
ground under it along the ray from the eye, is where the battle is told the click was, its view scrolled there as a
button's pressed; so a click selects, a drag boxes, a click on the ground orders the selected there. The selected
are marked with their corners and health bars as the battle marks them (DrawWalkMarks). The right button and the
panels aren't in the 3D view yet.

**Watching (round 548)**: C, from above, follows the fighting: the point looked at drifts to the middle of the
flying effects (else of the units) and the view slowly turns round it, the battle running. From walking, C goes up
first. Home, V or C again stop it.

**Backs (round 548, taken out in round 550)**: every face a building's picture holds was also
mirrored front to back about the building's middle (gone: on a building not the same front and back, such as the
Command Post, the mirror stood in front as a second roof and closed its sandbag corners into squares; the owner: "get
rid of the mirroring as well in general"). It was, which closes its back; 2 also drops each open edge facing away
from the game's camera to the ground as a wall (good for plain boxes, wrong under overhangs); 0 leaves them open
(core/IobMesh CloseIobMesh).

**What's missing (round 548)**: L tints the standing pictures red and the
texture pack's models green, and writes the list of what's a picture (by its IOB's name, or the unit's type) to
WoWEngine.log: the models still to make.

**Panels (round 549)**: with the battle running, the group icons and the minimap are drawn over the 3D view. A click
on a group icon works as in the battle; a click on the minimap takes the 3D camera there.

**Riding (round 549)**: R puts the view in a unit, the first of your own selected, else the one in the middle of the
view, the battle running. Up or W drives on (a move order a little ahead the way you face, given again while held),
Down or S halts, Left and Right turn, Space fires at the middle of the view (an attack order on an enemy, else fire
at the ground there), + and - look. R gets out to the view from above; Escape gets out and goes back. The eye is on
top of the unit's model and the unit isn't drawn. A Martian is ridden inside the Martian HUD (HUD-UL ... HUD-BR.SPR,
graphics 0x62-0x67 in Dat.wow, unused by the PC game), its health bar under it. The ride ends if the unit dies.
H lays the HUD's corners out nine ways: 0 each by its name; 1-4 one piece (UL, UR, BL, BR) mirrored into all four
corners; 5-8 the same turned a quarter. [Modern] "Martian HUD layout". G: the sight, the two middle pieces closing
into a ring round the middle (HUD-BM above, HUD-UM below) at their size (1, the default), doubled (2) or the small
cross (0), [Modern]
"Martian HUD sight". V: first or third person (behind and above it; Page Up / Down nearer and farther), [Modern]
"Ride view". A flying machine rides at its own height; its height isn't flown by hand (the battle's own).

**The right button (round 550)**: with the battle running in the 3D view, the right button held opens the battle's
menu where the mouse is, about the unit under it (or the selection), and its items work as in the battle. Build opens
the Build List over the 3D view; the building to place is a footprint on the 3D ground, green where it can go and red
where not (a fence or wall's line from its anchor), following the mouse; a click puts it there. Riding, the right
button's menu is about the unit ridden, and the footprint sits where the sight is (a click places it), so a
construction machine can build from inside. Only machines are ridden (not a building or a gun emplacement).

**Watching the demo battles and replays (round 551)**: `[Modern] "Watch in 3D"` (0 never, the default; 1 the demo
battles; 2 the replays; 3 both) opens those battles in the 3D view from above, the battle running and watching on
(C), the camera following the fighting by itself; Escape or F8 back to the battle's own view. A replay's speed is set
by the war map's calendar (the clock or the globe at the top right, its slider, the digits 1-9 and 0, a click elsewhere back to normal), in 3D
too, and F9 hides the HUD (`[Modern] "Hide the HUD"`), for a clean picture to film.

## What it isn't yet, and the next steps

Cut-outs are flat (seen from the side they are thin), objects whose pieces touch become one cut-out, flying things
stand where their shadow-less picture is, and the field is as it was when F8 was pressed. The steps after, each a
Modern option of its own, in order:

1. **Pictures kept fresh**: the walk with the battle running, the moving units drawn each frame as cut-outs of
   their own (their own sprite or model drawn into a small picture) over the captured ground.
2. **Riding a unit**: the camera on a selected unit, looking where it faces, as it moves under the player's orders.
3. **Driving a unit** (the "Doom-like" control): the keys steer the unit ridden, its orders made from them, so a
   record keeps them and replays them as any other orders (the record is the game's state: SKIRMISH.md "One state,
   three forms").
4. **Models seen from any side**: the vehicles' WOF models drawn at the view's own angle rather than as cut-outs,
   and the buildings rebuilt from their IOB pictures where they can be (PLAN I17's rotation options).
5. **A mod layer**: what is drawn, and how, as settings of their own (render styles, colours, sprite sets), each a
   dimension of the engine's own state space (docs/STATESPACE.md).
