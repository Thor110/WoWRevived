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
