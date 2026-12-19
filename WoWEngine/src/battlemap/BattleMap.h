// The battle map (EnterBattleMap 0x439770, WBattleMap 0x484A30, WLandscapeView 0x49F240): so far its ground. It
// builds the sector's landscape (WLandscape 0x47AF10: the map OBJ.ojd record 8 names, lit for the hour of the
// game's clock) and draws it with the terrain view, scrolled by the view's keys (0x485610) and its edges (0x484DF0).
// Escape opens the battle map menu (0x80B8); the right button held opens the popup with Return to Warmap (0x76).
// See docs/BATTLEMAP.md.
#pragma once
#include "core/HudPieces.h"
#include "game/Command.h"
#include <array>
#include <functional>
#include "core/AStar.h"
#include "core/Bridge.h"
#include "core/Landscape.h"
#include "core/ObjOjd.h"
#include "core/TerrainView.h"
#include "core/IsoObject.h"
#include "core/Scenery.h"
#include "core/Station.h"
#include "core/WofView.h"
#include "core/Raster3D.h"
#include "core/IobMesh.h"
#include "core/RideCamera.h"
#include <filesystem>
#include <set>
#include "core/Deployment.h"
#include "warmap/Carrying.h"
#include "battlemap/BuildHost.h"
#include "core/TexturePack.h"
#include "core/LandMaker.h"
#include <algorithm>
#include <map>
#include <set>
#include "frontend/Screen.h"
#include <memory>
#include <optional>
#include <string>

namespace wow
{
    class Sound;

    class BattleMap : public Screen
    {
    public:
        static constexpr int Id = 0x71;
        using Record = std::vector<std::pair<int, game::Command>>;     // (update 309) a skirmish's orders by tick
        using Sums = std::vector<std::pair<int, uint64_t>>;            // (update 310) its state checksums by tick
        // The command that ends the battle map (0x97, the battle's end, 0x41A0DC)
        static constexpr int EndCommand = 0x97;
        static constexpr int MenuCommand = 0x80B8;      // the battle map menu (0x49BD50)
        static constexpr int UnitRecordsCommand = 0x908C;   // (round 486) the editor's E: param the selected type (0: none)
        static constexpr int AiTablesCommand = 0x9091;      // (round 488) the editor's A: param the selected type (0: none)
        static constexpr int TextsCommand = 0x9095;         // (round 489) the editor's T: param the selected type (0: none)
        static constexpr int PlaceCommand = 0x9070;     // (round 395) the editor's U: a unit of either faction placed
        static constexpr int ReturnCommand = 0x76;      // Return to Warmap: to the world, which ends the battle map
        static constexpr int ResolveCommand = 0x900D;   // (MODERN, update 270) Battle Options' Auto Resolve Battle

        struct Setup
        {
            int sector = 0;
            std::string mapName;        // OBJ.ojd record 8, "land03.cls"
            float hours = 0;            // the game clock (calendar +0x28)
            int shadeClass = 0;         // Landscape::ShadeClass
            const ObjOjd::BattleTables::DayTime* dayTime = nullptr;
            bool human = true;
            int quickCancelTimeout = 5; // [Tweak] "Quick Cancel Timeout": updates the right button is held for the popup
            int enemyCount = 0;         // dword_4F7430 for this battle (the scenery's burnt trees)
            bool loadScenery = true;    // [Debug] "Load scenery" (0x4F73F1)
            std::string sceneryFile;    // (round 534) the list loaded in place of dat\<sector>.nsb (a made land's own)
            // (round 570, V034-PLAN.md 5.5 / 5.9) a made map larger than the borrowed one it stands for: its world over
            // the borrowed map's, each way (1 as before). The war map keeps every place on the borrowed map's scale (its
            // sites, entry points, saved places): they're taken out by this as the battle starts and back as it ends
            double scaleX = 1.0, scaleY = 1.0;
            bool pod = false;           // the sector's +0x64: a pod landed here since the last battle (0x41A3BC)
            const std::map<int, ObjOjd::UnitData>* units = nullptr;
            // the war map's factories, for building on the battle map (BuildHost); none: no Build
            BuildHost* build = nullptr;
            // MODERN (docs/TEXTURES.md): a texture pack (none: the game's own), and each model GType's folder in it
            const TexturePack* textures = nullptr;
            std::map<int, std::string> textureFolders;
            // MODERN (docs/MODERN.md "The civil wars"): the other side's copy of the table (ObjOjd::OtherSideUnits),
            // which its units' full health is read from; the one table when not given
            const std::map<int, ObjOjd::UnitData>* otherUnits = nullptr;
            const std::map<int, ObjOjd::BattleTables::Six>* six = nullptr;  // OBJ.ojd record 6 (the WOF GTypes)
            const std::map<int, ObjOjd::BattleTables::Thirteen>* lights = nullptr; // record 13 (the light parts)
            bool showLights = true;     // [Options] "Show lights" (byte_4B8808)
            bool showShadows = true;    // [Options] "Show vehicle shadows" (byte_4B8814)
            float wofBrightness = 2.5f; // [Game] "WOF Brightness" (flt_59F364): the point lights on the models
            float isoBrightness = 0.5f; // [Game] "ISO Brightness" (flt_4E8C04): the point lights on the IOB objects
            float zoomerSpeed = 2.5f;   // [Tweak] "Battlemap Zoomer Speed" (dword_4F744C, 0x43A440): Home's and '.''s glide
            float lookScale = 1.0f;     // [Tweak] "Audible radius multiplier" (flt_59E44C): the look round's sight x it
            int gameFrequency = 30;     // "Game Frequency" (dword_4B84C8, 0x401770): the gun cycle's and the lights' timings
            int waterTwinkles = 20;     // [Tweak] "Water twinkles per frame" (dword_4F76E4, 0x439400)
            bool showSmoke = true;      // [Options] "Show Smoke & particles" (byte_4B880C)
            std::vector<BattleGroup> groups; // the sector's war map objects (WarMap::BattleGroups)
            int ownerFaction = 2;       // who holds the sector (0x43CA30): 0 Human, 1 Martian, 2 no one
            // the game's frame counter (dword_4D2558: one more each pass of the game's update, 0x403749, whatever
            // screen is up), which times the fog, the look rounds' reveals and the smoke; none: the battle's own
            const int* frame = nullptr;
            // The sector's neighbours as reinforcement points' sources (0x43D150): each sector, whether the player
            // holds it (0x4EAE1C against the player's side) and whether its holder's command building is there
            // finished (0x43C990)
            struct Source { int sector = 0; bool players = false, hq = false; };
            std::vector<Source> sources;
            bool stickyPopup = false;   // [Modern] "Sticky popup menus": the popup stays open once the right button's let go
            // The developers' flag Mat (byte_4D1279; [Debug] "Mat" or the curtains cheat; docs/ODDITIES.md): the other
            // side's units take the mouse and are selected one at a time; the reinforcement points are made with no
            // battle on, for every neighbouring sector
            bool mat = false;
            bool selectionKeys = true;  // [Modern] "Selection keys": Ctrl + digit keeps a selection, the digit brings it back, Shift adds to it
            bool walkAbout = false;
            // (round 632) walk about's held keys as [Keys] has them (FrontEnd::WalkKeyHeld): is the key down that acts as
            // this game key; unset, the game key itself
            std::function<bool(int gameKey)> walkKeyHeld;
            // (round 549, the owner) riding: [Modern] "Ride view" 0 first person, 1 third person (behind and above it);
            // "Martian HUD layout" 0-3 (the corner pieces' arrangements, H while riding); "Martian HUD sight" 0 the
            // small cross, 1 the HUD's two middle pieces round the middle, 2 the same at twice the size
            int rideView = 0, hudLayout = 0, hudSight = 1;
            // (round 587, V034-PLAN.md 4.6, core/RideCamera.h) RideCameras.ini: where the camera sits on each unit type
            // ridden (the game folder's, or a mod's, read only: rideCamerasOwn false); [Modern] "Ride cameras" 0: the
            // round 549 eye (over its middle, at its model's top) and the file not read
            std::string rideCameras;
            bool rideCamerasOwn = true, rideCamerasOn = true;
            // (round 551, V034-PLAN.md 4.4) [Modern] "Watch in 3D": this battle (a demo battle or a replay, which the
            // front end decides) opens in the 3D view from above, running and watching (C), the camera following the
            // fighting by itself
            bool watch3D = false;
            // (round 553, 5.1) each side's team (side 0 the player's, 1-3 the computer's): sides on one team are
            // allies; by default each side its own (a battle skirmish's teams=)
            int teams[4] = { 0, 1, 2, 3 };
            // (round 555, SKIRMISH.md "Network skirmishes") a network match's bots: sides 2-3 (their units in the other
            // player's lists) run by the computer player on both machines, commanded by neither player
            bool networkBots = false;
            // (round 556, V034-PLAN.md 5.3) a battle skirmish's bots=own: each computer side its own computer player
            // (sides 1-3; a network match's 2-3), its own groups, threats and plans, going for the other teams' bases
            // as well as what it sees; off, as before, one computer player for every computer side
            bool botsOwn = false;
            // (round 551) [Modern] "Replay clock": a replay's speed set as the war map's clock's (the slider, the
            // digits), a press of either button back to the battle's own; [Modern] "Hide the HUD" decided by the
            // front end (never, in the replays and demo battles, or always): the battle starts with it hidden (F9)
            bool replayClock = true, hideHud = false;
            // (round 571, V034-PLAN.md 5.5, [Modern] "Group icons") 0 one icon a group (the original's), 1 each unit
            // type's groups under one icon when they'd take more than a row, 2 always
            int groupIcons = 0;
            // (round 594, TASKLIST H1, [Modern] "Health boxes a row") the health boxes under the group icons in rows of
            // this many, every unit's shown, the icons spaced to the most; 0 the original's one row of at most 8
            int healthRow = 5;
            // (round 573, V034-PLAN.md 5.10) carrying on the battle map: the carriers in play (round 575: the
            // carrier table, warmap::CarrierTable: each base type's load and where it sets down; empty, none), from
            // the Carrying menu's settings with "Carried in battle" on; and whether a loaded carrier holds its fire
            // ("Loaded carriers hold fire")
            std::vector<warmap::CarrierEntry> carriers;
            // (round 576) the other side's (with "Carrying research" each side's own grades), and each side's chance in
            // 100 that a hit on its loaded Flying Machine drops the last rider ([0] the player's side)
            std::vector<warmap::CarrierEntry> otherCarriers;
            int dropChance[2] = { 0, 0 };
            bool carryHold = true;
            bool riderModels = true;    // (round 580) the rider drawn as its model under (on) its carrier; false, round 573's icon
            uint16_t date[6] = {};      // (round 551) the war map's date as the battle starts (its DtTm words), for the replay clock
            int walkDrawing = 3;    // [Modern] "Walk about drawing": 0 the cut-outs (326), 1 in 3D (545), 2 units as models (546), 3 buildings too (547)
            // (round 497, V034-PLAN.md 2.10) [Modern] "Placement hologram": a building placed from the Build List
            // is shown as its own model in light green (red where it can't go) inside the original's outline
            bool placeHologram = false;
            // (update 331, PLAN I10: the colours' first step) the turn of each side's colours, in degrees, from
            // [Colours]: the Humans', the Martians' (0, as the original), and a civil war's other side (150, as since
            // update 236); the picker to come sets the same values. Only the look: not in the rules fingerprint
            int hueSides[2] = { 120, 240 };   // (round 552) the third and fourth sides' turn on top
            int hueHumans = 0, hueMartians = 0, hueCivilOther = 150;     // [Modern] "Walk about" (update 326): F8 pauses and walks the battle map in first person
            // [Modern] "Bridge control" ("Bridges fire back" in 246): a unit on a bridge link aims and fires (Aim) and a
            // group's move order counts it (OrderGroupMove), as off a bridge
            bool bridgeControl = false;
            // MODERN (update 266, [Modern] "Enemy bases outlast their HQ"): the computer's side losing its command
            // building keeps its other buildings, resources and (in a home sector) units, rather than KeyBuildingLost
            bool keepBases = false;
            // (update 281, docs/NETWORK.md) a network match: both sides human (no battle AI, no cheats), both sides'
            // reinforcement points made and both sides' building sites marked, as the simulation is the same for each
            bool network = false;
            bool viewOther = false;     // (update 282) the joining player's machine: its view is the other side's
        bool hotseat = false;       // (update 310) the editor's: both sides the player's, no battle AI
        bool editor = false;        // (update 310) a game in the editor: H switches the side ordered
        bool sideSwap = false;      // (round 387) [Modern] "Side swap": H switches the side in single player too
        // (update 329, docs/ARENA.md) the sides the battle AI plays: bit 1 the computer's (the original's, the
        // default), bit 0 the player's side too (the arena: both sides played by the original's AI)
        int aiSides = 2;
        // (update 341, docs/ARENA.md "WoWEngine's own AI") each side's computer player's depth: 0 the original's
        // (the default), 1-10 the engine's own, choosing and re-planning more as it grows; [Modern] "Computer player
        // depth" for the computer's side, the arena's --arena-depth for both
        int aiDepth[2] = { 0, 0 };
            // (update 283) a network match's paused look at a sector: the building orders go to the war map's
            // lockstep (TakeForwarded), not to the war map at once
            bool visit = false;
            // MODERN ([Modern] "Bridges stay broken", update 249): the sector's bridges down from earlier battles, by
            // their place; one being rebuilt has the building site's corner flags at its ends
            struct BrokenBridge { int x = 0, y = 0; bool rebuilding = false; };
            std::vector<BrokenBridge> brokenBridges;
            // (round 581, V034-PLAN.md 5.13) [Modern] "Scenery stays destroyed": the sector's scenery that fell in
            // earlier battles (type, x, y: its place in the .nsb's loading) left out, and what falls now kept
            bool sceneryStays = false;
            std::vector<std::array<int, 3>> fallenScenery;
            // (round 606, core/Station.h) [Modern] "Railway stations": the game's railway sectors get their stations
            bool railwayStations = false;
            // 0x43AC40 on a sector: room there for `count` more of the player's land objects (else boats)
            std::function<bool(bool land, int sector, int count, bool players)> hasRoom;
            int noBuildBorder = 16;     // [Tweak] "No-build border width (vertices)" (dword_59D93C)
            int maxSlope = 6;           // [Tweak] "Max Slope For Building On" (dword_59D95C, update 304)
            float isoColRadMul = 0.66f; // [Tweak] "ISO obj col rad mul" (flt_59D98C, update 304): a model's radius from its size
            // [Vehicles] (each setting's value at its object's +0x14)
            struct Vehicles
            {
                float maxAcc = 1.0f;                // flt_59E33C
                float targAccWeight = 0.003f;       // flt_59E30C
                float targAccMax = 0.15f;           // flt_59E234
                float arrivalRadius = 1.5f;         // flt_59E294
                float speedCostDivisor = 25.0f;     // flt_59E2DC
                float separationAccWeight = 0.2f;   // flt_59E3B4
                float separationAccMax = 0.1f;      // flt_59E324
                float velMatchAccWeight = 0.08f;    // flt_59E24C
                float velMatchAccMax = 0.03f;       // flt_59E204
                float avoidanceAccWeight = 0.15f;   // flt_59E2AC
                float avoidanceAccMax = 0.1f;       // flt_59E1EC
                float brakingAccWeight = 0.1f;      // flt_59E39C
                float brakingAccMax = 0.2f;         // flt_59E264
                float collisionCheckDist = 0.5f;    // flt_59E1D4
                float attributeAccWeight = 0.3f;    // flt_59E2C4
                float attributeAccMax = 0.2f;       // flt_59E27C
                float arrivalAccWeight = 0.33f;     // flt_59E414
                float arrivalAccMax = 0.2f;         // flt_59E3CC
                float attractAccWeight = 0.001f;    // flt_59E36C
                float attractAccMax = 0.1f;         // flt_59E2F4
                int startTurnRate = 12;             // dword_59E1BC: the walkers' turn that animates them
                float turnAnimRate = 0.02f;         // flt_59E1A4
            } vehicles;
            const std::map<int, std::array<int, 17>>* moveCosts = nullptr;      // OBJ.ojd record 10 (0x4F6E38)
            const std::map<int, std::pair<int, float>>* moveSlopes = nullptr;   // record 11 (0x4F04C0 / 0x4F0510)
            int zMapRes = 400;
            int infoPageLevel = 15;     // [Colours] "Info Page Text" (word_4B9424, read at 0x4A3FEB)
            int boxDetailLevel = 21;    // [Colours] "Messagebox Detail" (word_4B9428, 0x4327C7)
            Sound* sound = nullptr;
            ObjOjd::ArmourModifiers armour;     // [Tweak] the armour modifiers (0x4373D0-0x437510)
            // a research item's state is 2 (0x45B890), by side and its place in that side's tree (the globals from
            // 0x588C40 Human, 0x588F20 Martian, four bytes each)
            std::function<bool(bool human, int index)> researchDone;
            // a side's improvement multiplier by its enhancement's type (Research::Multiplier: 1.0 until it's done)
            std::function<float(bool human, int type)> researchMultiplier;
            // MODERN (docs/MODERN.md "The civil wars"): in a civil war both sides are one faction, so research is
            // asked by side (players: the player's side) instead (ResearchDone / ResearchMultiplier below)
            bool civilWar = false;
            int otherHome = 0;          // the other side's home (WarMap::OtherHome; 0: the regular game's rule)
            // (round 369, docs/MULTIVERSE.md) a Multiverse battle: `sector` is the original sector whose land it's
            // fought on, and this turns a unit's war map sector before into the original's neighbour it comes in
            // from (nothing: the sector as it is)
            std::function<int(int)> entryFrom;
            // (round 640, docs/PROCEDURAL-MAPS.md phase 3) a procedural map matching its war map: where the units from a
            // neighbour come in (the original neighbour entryFrom gives; boats by move class 5 / 6), on the map's own
            // scale; false: the original's table (deploy::EntryPoint)
            std::function<bool(int previous, int moveClass, int& x, int& y)> entryPoint;
            std::string miniMapFile;    // (round 373) a made land's mini-map (empty: maps\hmin<sector>.spr / mmin)
            // (round 373, the battle map editor) the ground as edited before (heights then ATM, the map's sizes; empty:
            // as the file has it), and where an edit is kept
            std::vector<uint8_t> groundEdits;
            // (round 411, TASKLIST A3 / O1) the sector's build sites from AI.ojd, both factions', shown in the editor
            struct SiteMark { int type = 0, x = 0, y = 0, faction = 0; };
            std::vector<SiteMark> sites;
            // (round 487, V034-PLAN.md 1.9) the scenery the battle map editor placed in the sector, kept beside the save
            // (<save>.sceneryNN), and where a change to it is written
            std::vector<PlacedObject> placedScenery;
            std::function<void(const std::vector<PlacedObject>&)> sceneryPlaced;
            int stripWidth[2] = { 16, 14 };     // (round 561) [Editor] "Road brush width", "Railway brush width" (picture pixels)
            bool stripCurves = true;            // (round 561) [Editor] "Road brush curves": 1 curved, 0 straight (Ctrl+L / Ctrl+K)
            std::function<void(bool)> stripCurvesChanged;
            std::string roads;                  // (round 561) a battle skirmish's roads= (its seed line's paths)
            // (round 611, TASKLIST A6f, docs/BATTLEMAP.md "Railways") a made earth's railways (rails= in its seed): the
            // points (world units) on this map's edges where its railways leave toward the sectors they run to, the
            // sector's seed that draws them, and a map of the game's with a railway to take the track's look from when
            // this one has none
            std::vector<std::array<int, 2>> railExits;
            uint64_t railSeed = 0;
            std::string railSourceMap;
            // (round 647, mapgen=8) a procedural map matching its war map: the earth's railways on it as lines (world
            // units), laid in place of railExits' plan
            std::vector<railways::Line> madeRailLines;
            // (round 611, [Modern] "Stations on every railway") stations by rule on any map's railways
            bool stationsByRule = false;
            bool levelRails = true;        // (round 614, [Modern] "Level made railways") a made railway's ground graded
            std::function<void(const std::string&)> roadsEdited;
            std::function<void(const std::vector<uint8_t>& heights, const std::vector<uint8_t>& atm, const std::vector<uint8_t>& tail)> groundEdited;   // (round 409: the clone strokes' tail)
            std::function<bool(bool players, int index)> researchDoneBySide;
            std::function<float(bool players, int type)> researchMultiplierBySide;
            int viewW = 640, viewH = 480;   // the view's size (the screen's in the original)
            // the sector's Damage Layer (width, height, a byte a vertex; 0 x 0 for none yet), and [BattleMap]
            // "Damage reduction divisor" (dword_4D259C, 500)
            int damageWidth = 0, damageHeight = 0;
            std::vector<uint8_t> damage;
            int damageDivisor = 500;
            // the [BattleMap] fog keys (0x4344C0-0x434680)
            bool fogEnabled = true;
            bool clearDamage = false;   // the shym cheat (byte_4D25A0, 0x405039)
            float fogDarkness = 0.7f;
            int fogReturnRate = 5, fogUpdateFreq = 15, fogSmooth = 128, fogDropoff = 3, fogDamageDelta = 0, fogDamageRadius = 16;
            const std::map<int, std::array<int, 8>>* weapons = nullptr;     // OBJ.ojd record 12 (0x4F2F10)   // the front end's mixer: the battle's speech and engine sounds          // [System] "ZMapRes" (dword_4F7424): the bucket grid's cell size
        };

        // Throws when the map's files can't be read.
        BattleMap(Resources& res, const Setup& setup);
        ~BattleMap() override;

        void Update() override;
        void UpdateTick();      // (round 551) one tick of the battle (Update runs several in a fast replay)
        void Draw(Canvas& canvas) const override;
        std::optional<Command> OnKey(int sdlKey) override;
        void OnKeyUp(int sdlKey) override;
        void OnMouseMove(int x, int y) override;
        std::optional<Command> OnMouseButton(int x, int y, bool down) override;
        std::optional<Command> ActivatePopupItem(size_t index);
        int PopupItemAt(int x, int y) const;
        std::optional<Command> OnRightButton(int x, int y, bool down) override;
        int CursorAt(int x, int y) const override;
        int TipOwner(int x, int y) const override;
        // the popup's items (WHotButton 0x434390) keep their tips while a button is held, beside the item
        bool TipHidesOnPress(int owner) const override { return !(owner >= 100 && owner < 1000); }
        std::optional<std::pair<int, int>> TipAnchor(int owner) const override;
        std::string TipText(int owner, int level) const override;

        int ScrollX() const { return scrollX; }
        // (update 298, docs/PLAYTEST.md) for an agent playing headless: the sector, the battle's state, and each of
        // this player's groups on screen and the other side's seen, with their screen points
        std::string AgentSummary() const;
        // the view's size changed (Display Settings while the battle is on): its middle stays where it was
        void SetViewSize(int w, int h) { SetView(w, h, w, h, w, h); }
        // MODERN (the zoom and the HUD scale, docs/MODERN.md): the picture's size, the size of the land's view
        // drawn into it (smaller is closer) and the size of the space the panels are laid out in (smaller is
        // larger panels). All three the same is the game's own view. The mouse arrives in the picture's pixels.
        void SetView(int pictureW, int pictureH, int landW, int landH, int panelW, int panelH);
        // (round 502, [Modern] "HUD layout", V034-PLAN.md 2.9) 1 mirrored, 2 flipped, 3 both: the minimap and the
        // group icons at the other side and / or edge
        void SetHudLayout(int layout) { if ((layout & 3) != hudLayout) { hudLayout = layout & 3; SizeMinimap(); } }
        // (round 505, core/HudPieces.h) the minimap and the group icons moved by hand (layout.txt, [Layout])
        void SetHudOffsets(const hud::Offsets& o) { if (!(o == hudOffsets)) { hudOffsets = o; SizeMinimap(); } }
        int ViewW() const { return viewW; }
        int WorldW() const { return land.WorldWidth(); }
        int WorldH() const { return land.WorldHeight(); }
        int ViewH() const { return viewH; }
        int ScrollY() const { return scrollY; }
        void ScrollTo(int x, int y);
        bool ScrollBy(int dx, int dy) override { if (walk.on) return false; ScrollTo(scrollX + dx, scrollY + dy); return true; }

    private:
        Setup setup;
        mutable Landscape land;     // the view works out each vertex's shown level as it draws (0x49FDA0)
        uint64_t landHash = 0;      // (round 643) LandHash
        TerrainTiles tiles;
        ShadeTable table;
        std::vector<uint8_t> levels;
        DitherTables dither;
        // The scenery (dat\<sector>.nsb) as RTypeISO objects: the IOB models and their lights by GType, each
        // object's screen point and depth, and the time-of-day shade tables of the slots they use
        struct IsoModel { IobModel model; std::vector<uint8_t> lights; int slot = 0; bool ownLook = false; };
        std::map<int, IsoModel> models;
        mutable std::map<std::pair<const IsoModel*, int>, std::vector<uint8_t>> isoLights;   // base lights by level
        struct ViewObject { int key; int x, y; const IsoModel* model; const WofInstance* wof = nullptr; int slot = 0; int sprite = 0; int light = -1;
                            int unit = -1, depth = 0, effect = -1, prop = -1;
                            int part = -1;      // part: which of its unit's parts (the type's record 28s) it draws
                            // the renderer's shade level (+0x34, as a sprite takes it: the level vt+0x18 was given
                            // >> 2); -1: the default for its kind
                            int level = -1;
                            // the level vt+0x18 was given (+0x34 for a WOF or IOB renderer, 0-255): the fog's, set
                            // each update by its object's vt+0x5C (0x48B3D0)
                            int bright = 255;
                            // MODERN: drawn from the civil war's own texture for the other side, so not hue-turned
                            bool ownLook = false;
                            int frame = 0;      // a plain sprite's frame (a reinforcement point's arrow)
                            };
        // A scenery object (WScenery 0x4895E0 / 0x489380 on the damageable 0x489E20): its type, point and height
        // (+0x84), its health (+0xC4, the type's +0x4A to start with, bit 7 set), a 0x80A0 on its way, its light
        // updating: on the world's update list (dword_4D2550 +0x20), so its update (the smoulder, 0x48AEF0) runs
        struct Prop { int type = 0; float x = 0, y = 0, z = 0; int health = 0, dieAt = -1, light = -1; bool alive = true; bool updating = false;
                      int circle = -1;      // circle: the tree circle (circles' index) a tree is a child of
                      bool tree = false;    // +0xB8 bit 2, from the type it was made as (PlacedObject::tree)
                      int keyX = -1, keyY = -1;  // (round 581) its place as the .nsb's loading put it, -1 for anything else
                      bool fell = false; }; // (round 581) destroyed (0x80A0), or left out as fallen before
        // The tree circles (0xCF-0xD4, 0x48F330): objects of the scenery list with no picture, their trees their
        // children. One taken out (vt+0x78, 0x4895A0, by a building starting over it) takes its trees with it.
        // A circle is in the world's grid (its vt+0x40, 0x48AA80, as it's loaded), its trees aren't (a child with
        // +0xB8 bit 2 is left out, 0x48AAA0; children are placed by vt+0x7C, which doesn't touch the grid): so an
        // explosion (0x47FC50) finds the circle, radius its type's +0x44 (48 / 24 / 12), health its +0x4A (120), and
        // never a tree of one. Dead (0x80A0), its trees go with it.
        struct Circle { int type = 0, x = 0, y = 0; bool alive = true; int health = 0, dieAt = -1; bool fell = false; };
        void CircleDies(size_t circle);
        std::vector<Circle> circles;
        void RemoveProp(size_t prop);                           // vt+0x78, 0x4895A0: gone, with no explosion
        void ClearScenery(size_t building);                     // 0x48EB3A-0x48EBD0
        std::vector<Prop> props;
        void DamageProp(size_t prop, int amount);               // vt+0xE0, 0x48AB20
        void PropDies(size_t prop);                             // 0x80A0
        void SmoulderProp(size_t prop);                         // WScenery's update is 0x48AEF0
        // The flying objects (0x487730 and its classes): WAnimEffect (0x488FB0: the factory's 0x15B-0x16E, 0x174-0x17A,
        // 918-920, 952-972, 988-993, 1000, 0x17C) and WExplosion on it (0x488180) animate, the frame counter (8.8, the
        // renderer's +0x38) going on by +0xC0 (0x80) an update (0x40EF20), gone past the last frame (vt+0x78); the
        // smoke (0x48DCB0: 0x16F-0x173) rises 1.5 an update as it does; a mortar's shell (0x488E80: 0x18B-0x196, 713,
        // 714, 1002) lands (0x488F00); 0x17B is just the flying object. All of them, not done animating, run their
        // emitters and take their step (0x487890: 0x47F050, vt+0x54 0x47F770), gone under the ground.
        enum class EffectKind { Animated, Smoke, Shell, Plain };
        struct Effect
        {
            int type = 0, gtype = 0, counter = 0, frames = 0; bool alive = false;
            int frameStep = 0x80;                   // +0xC0: the frame's step an update (8.8)
            EffectKind kind = EffectKind::Animated;
            float x = 0, y = 0, lift = 0;           // +0x78 / +0x7C, +0x84 (its height over the ground)
            float vx = 0, vy = 0, vz = 0, g = 0;    // +0x88..+0x90, +0x94
            std::vector<float> acc;                 // its emitter list (+0xB4): each entry's fraction (+8) and count (+4)
            std::vector<int> emitted;
            bool emitDone = false;                  // the list freed
            int count = 0, size = 0, group = -1;    // a shell's updates left (+0xC2), impact size (+0xC0), firer (+0xC4)
            int attacker = 0;                       // the firing unit's id (passed to its explosion's +0xCC)
            int weapon = 0;                         // +0xC4, the type that made it (passed on by the cascade, 0x48CDE0)
            int depth = 0;                          // its view object's key over its y
            int born = -1;                          // the update it was made on
            int dieAt = -1;                         // its 0x8057, posted with a delay of 1 (0x487890 / 0x488F00)
            int age = 0;                            // +0xD0: the cascading explosions' updates (0x48CDE0)
            uint32_t serial = 0;                    // (round 555) the order it was made in, whatever slot it took
        };
        std::vector<Effect> effects;
        uint32_t effectSerial = 0;                  // (round 555) the last serial given
        int SpawnEffect(int type, float x, float y, float lift = 0, float vx = 0, float vy = 0, float vz = 0, float g = 0);
        static EffectKind KindOf(int type);
        void UpdateEffects();                                   // each flying object's update
        void WaterTwinkles();                                   // 0x43A670
        void Emit(size_t effect);                               // 0x47F050
        void Smoulder(size_t unit);                             // 0x48AEF0 (from the unit's update 0x4967E0)
        void Puff(int type, int ownType, float x, float y, float lift, int radius);   // 0x48ADD0
        int AddLight(int type, int x, int y, int z);  // its index in lights, -1 for none           // a light part made (0x48DDC0, 0x48E050, 0x48DE80)
        void UpdateLights();                                    // 0x48E100 for the fading ones
        void Speak(int id, int group);                          // 0x481770 with the group's voice (0x449120)
        void SelectionSpeech(int group);                       // 0x439000's 0x109
        std::vector<ViewObject> objects;    // sorted by key
        // (round 591, V034-PLAN.md 7.2, TASKLIST P2) one view object added where a stable sort of the list with it on
        // the end would put it (after every key not above its own), so the order is the same as before but the list
        // isn't sorted again for each effect, light, shell and pod (a crowded battle's spawns had been a quarter of its
        // time); a list out of order (an update has moved keys) is sorted once at the update's end by RekeyViews, or
        // at once outside an update
        void InsertView(const ViewObject& v);
        bool inTick = false;    // (round 591) in UpdateTick, whose RekeyViews sorts the list at its end
        std::map<int, ShadeTable> slotTables;
        std::map<std::string, std::vector<uint8_t>> masks;   // the shadows' .raw masks
        void LayShadows(const ObjOjd::UnitData& unit, float x, float y, int halfWidth, int depth);   // 0x48E460
        std::vector<uint16_t> shadowBlend;  // dat\b16.hsh (PolyLib's set-up, 0x40FEA0), for the shadows
        const std::vector<uint16_t>& ShadowBlend();
        std::vector<std::unique_ptr<WofInstance>> wofs;      // the bridges' segments, posed once
        // A light (0x48DD50 on 0x487A30: types 334-346): its point, range (its type's +0x44 word) and the intensity
        // its renderer (RTypeLight 0x4A27A0, +0x40) has. One whose record 13 has times (a, b, c) fades (0x48E100):
        // the phase (+0xCC), the updates left (+0xD0), the intensity it has (+0xC0) and its step (+0xC4).
        struct Light { int x, y, z, range; float intensity; bool fading = false, alive = true; int phase = 0, count = 0, type = 0;
                       float current = 0, step = 0; };
        std::vector<Light> lights;                           // the light parts that stayed (RTypeLight 0x4A27A0)
        Landscape::Sun sun;
        void LoadScenery(const Landscape::Sun& sun, char letter);
        void PlaceSceneryObject(const PlacedObject& o);     // (round 487) one object of the scenery started
        std::vector<int> placedProps;                       // (round 487) placedScenery's props, in its order
        void PlaceBridge(const PlacedObject& o);
        void Occupy(int type, float x, float y, bool tree = false);   // vt+0xE4, 0x48A950
        // 0x47EB10, as an object's renderer is made: an IOB model's radius, ftol(max(2 x its half width, its depth) x
        // [Tweak] "ISO obj col rad mul" (0.66)), is the object's +0xAC and is written over its type's +0x44 word in
        // the unit table; for an object with a parent, or of a class whose vt+0xB8 says so (WScenery 0x489380 and
        // the classes of 0x48B480 and 0x4873F0), over its +0x46 word (the footprint's radius) too.
        std::map<int, int> modelRadius;     // type -> that radius, for each type an IOB object has been made of
        std::set<int> modelFootprint;       // the types whose +0x46 took it as well
        void NoteModel(int type, bool footprint);
        int Radius44(int type) const;       // the unit table's +0x44 word as the game has it by then
        int Radius46(int type) const;       // and its +0x46 word
        static bool SceneryClass(int type); // the types the factory (0x446B30) builds on a vt+0xB8 class
        void StartUnit(size_t index);       // vt+0x24 and vt+0x14, as it's placed (0x422756-0x422775)
        // The battle units (each war map object's +0x4C list): type, place, heading (4096 a turn), whose
        // A route ("BatRoute" 0x499850): its nodes (16 bytes each in the game): x and y in vertices, the heading less
        // 0x400, and the link byte (a bridge)
        struct RouteNode { int x = 0, y = 0, heading = 0; uint8_t link = 0; };  // 16 bytes each, vertices
        struct Route { std::vector<RouteNode> nodes; };
        // A vehicle's driving state (the ground vehicle 0x490820: its fields by their offsets; docs/BATTLEMAP.md
        // "Driving")
        struct Drive
        {
            uint32_t flags = 0x801;     // +0x188 (0x490E70): bit 0 stopped, 1 arrived, 2 arriving, 3 something ahead,
                                        // 4 it's of the same group and not a vehicle going, 13 set when it starts
            int heading = 0;            // +0x100, 4096 a turn (0 when it's added to the world)
            float speed = 0;            // +0x104
            float vx = 0, vy = 0;       // +0x108 / +0x10C, the steering velocity
            float dx = 0, dy = 0;       // +0x88 / +0x8C, the step it takes
            int tx = 0, ty = 0;         // +0xF4 / +0xF8, the target
            int dist = 0;               // +0xFC, to the target
            float arrival = 0, grow = 0;// +0x118 / +0x11C
            float ax = 0, ay = 0;       // +0x110 / +0x114, from the lookahead to what it found
            int phase = 0;              // +0x146 (rand() at first)
            int turnRate = 64;          // +0x140 by move class: 64, 8 for 5 / 6, 16 for 7
            int radius = 0;             // +0xAC, the type's +0x44 word
            int pendingAt = -1, pendingValue = 0; // a 0x808B on its way (0x4355A0)
            int order = -1;             // the move order it's on (its group's arrival count)
            std::shared_ptr<const Route> route; // +0xEC, the route it's following (shared, as the game counts)
            int waypoint = 0;           // +0xF0
            int toPoint = 0;            // +0xD4, from the last order's point (0x43FF00)
            int link = 0;               // +0x18C, the bridge it's on (dword_59D9C0's index), 0 for none
            float lift = 0;             // +0x84, its height over the ground (a bridge's deck)
            int offset = 0;             // +0x13A, rand() % (0x802E's value + 1): more room at the route's end
            float frame = 2.0f;         // +0xA8, its model's animation frame (0x490E70)
            float smoothTurn = 0;       // +0x190, the walkers' turn, smoothed
            float climb = 0;            // +0x90, the fliers' upward speed
        };
        // A gun (WProjectile base 0x4949A0 and its classes): its type, its class's update (0 the shell's 0x4886A0,
        // 1 the rocket's 0x488830, 2 the mortar's 0x488CA0, launching shells), the fire cycle's state (+0xD8) and count (+0xD4),
        // armed (+0xD0), +0xF0 (bit 0 aimed, 1 landed), the point aimed at (+0xBC..+0xC4)
        // A mortar's (WMortar 0x488930) launch list (+0xB4, from its type's emitters, +0x3C): each entry's count of
        // shells fired; spent when an entry's passed its limit (the list freed)
        // Its hardpoint (+0xB0, from the part's record 27 box when box[0] is 0 or more): +4 the middle, +6 the half
        // width, against its own heading (+0x40: its parent's); its turret (-1 on the unit itself)
        struct Gun { int type = 0, cls = 0, state = 0, counter = 0; bool armed = false; uint32_t flags = 0; int tx = 0, ty = 0, tz = 0;
                     std::vector<int> fired; bool spent = false;
                     int turret = -1; bool hardpoint = false; int middle = 0, half = 0;
                     float range = 1.0f, accuracy = 1.0f;   // +0xC8 / +0xCC, by research (0x494AF0)
                     mutable float beamPhase = 0;           // +0xA8: the beam quads' frame step (0x495180), stepped as drawn
                     int piece = -1, vertex = 0;            // +0xB0: the point of its parent's model it's held to
                     mutable int flashFrame = 0;            // the shells' class's sprite's frame (+0xF4's +0x38)
                     int ox = 0, oy = 0, oz = 0;            // its part's offset from its parent (0x47EE10)
                     int x = 0, y = 0, z = 0; };            // its own point (+0x78 / +0x7C / +0x80), posed each update
        // A turret (0x489820 on the vehicle 0x490820: 0x2E6-0x313, 0x389-0x38C): its type, its part's offset, its turn
        // from its unit (+0x190), the point it's aiming at (+0xC8 / +0xCC, +0xE4 bit 1), its hardpoint and its turning
        // sound (+0xE8)
        struct Turret { int type = 0, ox = 0, oy = 0, oz = 0, turn = 0; bool aiming = false; int aimX = 0, aimY = 0;
                        bool hardpoint = false; int middle = 0, half = 0, sound = 0;
                        int x = 0, y = 0, z = 0; };         // its own point (+0x78 / +0x7C / +0x80), posed each update
        // A part drawn with its unit (a WOF of its own: a turret's, or another like the lorries' 324)
        // a part's model; piece / vertex: the point of its unit's model it's held to (the part's record 27 box, the
        // child's +0xB0), -1 for none
        struct Attached { WofInstance* wof = nullptr; int ox = 0, oy = 0, oz = 0, turret = -1; bool shadow = false;
                          int piece = -1, vertex = 0; int light = -1;       // light: a light part's index in lights
                          int part = -1; };                                 // which of the type's parts it is
        // group: its battle group (+0x34), which a selection takes it into (0x4480F0); ref: its war map object (+0x48,
        // setup.groups' index), for which side's list it's in, losses and retreats
        // (round 552, V034-PLAN.md 5.1) side: its side on the battle map, 0-3 (its war map object's, BattleGroup::Side):
        // 0 the player's, 1 the other's, 2 and 3 more of the computer's, each the others' enemy (Hostile)
        struct Unit { int type; float x, y; int heading; bool players; int group = 0; int ref = -1; bool vehicle = false; Drive drive;
                      int side = 0;
                      WofInstance* wof = nullptr; int engineSound = 0;
                      int health = 0;       // +0xC4: the type's +0x4A (0x47DA20) to start with
                      std::vector<Gun> guns;         // its weapon children (and its turrets')
                      std::vector<Turret> turrets;
                      std::vector<Attached> attached;
                      int dieAt = -1;       // a 0x80A0 posted to itself (the update it arrives on)
                      int shoreAt = -1;     // an Ironclad's 0x80C1 (10 damage) posted to itself, off water
                      int aimX = 0, aimY = 0;   // +0xC8 / +0xCC: the point last aimed at (0x496200)
                      bool leaving = false;     // arrived with steering bit 9 (retreating): off the map (0x491A96)
                      bool aiming = false;      // +0xE4 bit 1: aimed (0x496200), till stood down (0x496440)
                      bool halted = false;      // +0xE4 bit 0 (vt+0xAC sets, vt+0xA8 reads): stopped by 0x8031 (0x496BC0)
                      int partsLeft = 0;    // a building's children (+0x50's count, 0x4216D0): its parts not yet lost
                      int id = 0;           // +0x08, the object's id (kept by a group's target, +0x30)
                      int scanCount = 0;    // +0xDA, updates since its last look round (0x4967E0)
                      int statusTime = 0, status = 0; // +0xDC / +0xE0: a timed status (0x80F5 frozen, 0x80F6, 0x80F7)
                      bool Frozen() const { return statusTime != 0 && status == 0x80F5; }  // vt+0x108, 0x489860
                      bool Turned() const { return statusTime != 0 && status == 0x80F7; }  // vt+0xF8, 0x489880
                      bool Detected() const { return statusTime != 0 && status == 0x80F9; }  // vt+0x10C, 0x4898A0
                      bool marked = false;  // its marker made (GType 0x359: a mine's +0xE8, a sinker's +0x19C)
                      int sink = 0;         // +0x194: the updates left going down or coming up
                      bool under = false, hidden = false;   // +0x190 bits 0 and 1
                      int ambientSound = 0, alertSound = 0; // a building's +0xE8 (its own loop) and +0xEC (0x111)
                      int footX = 0, footY = 0; // +0x13C / +0x13E: where its footprint is marked (both 0: none)
                      int droneTarget = 0;  // +0x190: a drone's object to run into (vt+0xC4 = 0x48FA80)
                      bool started = false; // +0x18: vt+0x14 has run (StartUnit)
                      int slot = -1;        // which of its war map object's battle units it is (the save's order)
                      int savedHealth = -1; // its health as the save had it (+0xC4), -1 for none
                      bool fogged = false;  // +0xB8 bit 3 (vt+0x9C / vt+0xA0): the other side's, hidden by the fog
                      int stance = 1;       // +0xD8: its type's +0x43 byte (record 56) to start with (0x495740)
                      // A fence (WFence 0x48D780 on 0x498750, types 451-456) is an object with no model of its own
                      // and a row of posts (0x48B590), each an object of its own with its own health: a post's fence
                      // (its id) and the post before it (+0xEC, its id; -1 none or gone), a fence's posts laid (+0x100)
                      // and still standing (+0x110)
                      int fenceOf = -1, prevPost = -1, postsLaid = 0, postsLeft = 0;
                      // (round 605) a post whose wires back were cut (0x48B630: +0xC0 bit 2 cleared, so it can't be
                      // crushed any more)
                      bool wireCut = false;
                      // (round 628) a Martian post's power (0x48C650, +0xE8: bit 0 electric, types 465-467; bit 3
                      // primed, its lines just rebuilt by 0x48B700; +0x100 the word counting down to the next spark):
                      // dead once a spark finds no Power Plant in the battle (dword_59E174 0), so its wires are gone
                      // and it can't be crushed (+0xE8 / +0xC0 bit 2 cleared); the wire a spark blinked (-1 none)
                      bool powerPrimed = false, powerDead = false, wiresHidden = false;
                      // (round 628) the route's end it was going to when the map was last left (BattleGroup::goals)
                      bool hasGoal = false;
                      float goalX = 0, goalY = 0;
                      int16_t powerTimer = 0;
                      int flashWire = -1;
                      bool dieQuietly = false;  // its dieAt is a quiet one (vt+0x78 0x495BB0: no explosion)
                      bool editorMoved = false; // (round 461) a building the editor moved: its place goes back to the save
                      int riders = 0;       // (round 573) the battle units aboard it (a carrier), in `aboard`
                      int startSeq = 0;     // the order it started in (0x495740 adds it to the screen's children,
                                            // 0x440060 on [dword_4D2550+0x20], which the update goes through)
                    };
        int nextId = 1;
        int startCount = 0;     // StartUnit's count, each unit's startSeq
        // The reinforcement points (0x43D150: dword_4F7458, 0x18 bytes each, dword_4F76E8 of them): the point, the
        // sector it leads to, the link kind (7, 5, 1), whether the player holds that sector; each with its marker
        struct ReinforcePoint { int x = 0, y = 0, sector = 0, kind = 0; bool owned = false; };
        std::vector<ReinforcePoint> rpoints;
        void SetUpReinforcements();                             // 0x43D150
        void Retreat(int group);                                // 0x480EF0
        void RetreatVia(int group, size_t point);               // 0x480EF0's / 0x481170's going
        void RetreatToMarker(int group, size_t point);          // 0x481F70's type 0x3DB case
        int MarkerAt(int x, int y) const;                       // a reinforcement point's marker under the screen point
        int NearestPoint(int x, int y, int moveClass, int count = 0, bool players = true) const; // 0x43D3F0 (players: whose points)
        std::vector<int> groupRetreat;                          // the sector a group's retreating to (0x80BB), 0 none
        std::vector<bool> groupLeft;                            // a group with a unit that left the map
        std::vector<std::pair<int, int>> deadUnits;                      // the units destroyed, for the war map's objects and the report
        void NoteDead(const Unit& u);
        void LeaveMap(size_t unit);
        Unit* UnitById(int id);
        // (round 573, V034-PLAN.md 5.10) carrying on the battle map: the land units that came in on a carrier ride
        // it, off the map (not drawn, not hit, not counted lost), until it unloads them where it can set down
        // (a flier over open ground, a boat by the shore); they go with it if it dies or leaves the map
        struct Aboard { int carrier = 0; Unit unit; };      // the carrier's id, the rider as it was deployed
        std::vector<Aboard> aboard;
        int CarryLoad(int type, bool players) const;        // the battle units one of the type carries (0 none)
        int CarrySetDown(int type, bool players) const;     // (round 575) where it sets them down (warmap::SetDown)
        void DropRiders();                                  // (round 576) the drops the hits this tick rolled
        std::vector<int> pendingDrops;                      // (round 576) the carriers' ids, one a drop
        void SetUpCarrying(std::vector<char>& riding);      // in Deploy: the riding groups, aboard their carriers
        bool CanUnload(const Unit& carrier, int& x, int& y) const;   // where it can set them down
        void Unload(int carrierId);                         // BattleUnload: its riders placed round it and started
        void RidersGo(const Unit& carrier, bool died);      // the carrier gone: its riders die or leave with it
        bool AnyUnload() const;
        void DrawRiders(Canvas& canvas) const;              // the last rider aboard each carrier, its icon and count
        // (round 580, V034-PLAN.md 5.10, the owner: "just make it look like the flying machines are carrying the other
        // units") each riding type's own model, made once as the riders go aboard and only drawn (posed under its
        // carrier each frame, nothing in play reads it); its palette slot with it
        struct RiderModel { std::unique_ptr<WofInstance> wof; int slot = 0; bool ownLook = false; };
        mutable std::map<int, RiderModel> riderModels;
        void MakeRiderModels();
        void DrawRiderModel(Canvas& canvas, const Unit& carrier, size_t carrierIndex, const Aboard& rider) const;                             // a selected carrier of the player's can unload now
        static constexpr int UnloadParam = 0x7301, UnloadIcon = 0x2D;   // the popup's Unload (the engine's own param)
        void EngineSound(Unit& u);                              // 0x491450
        // Each group's target (+0x2C, -1 a point: +0x40..+0x48) and where it was last aimed (+0x34..+0x3C), its mode
        // (+0x1DC) and engagement range (+0x4E)
        // (target: 0 none, -1 a point, else the object's id)
        struct GroupTarget { int target = 0; int x = 0, y = 0, z = 0, lastX = -1, lastY = -1, lastZ = -1; };
        std::vector<GroupTarget> groupTargets;
        std::vector<int> groupMode, groupRange;
        std::array<int, 8> WeaponData(int type) const;          // OBJ.ojd record 12 (0x4F2F10)
        void SetUpGuns(Unit& u);
        void ForceFire(int x, int y);                           // packet 0x13 (0x4812B0), each selected group
        void ForceFireGroup(int g, int x, int y);               // the group's target the point
        void GroupOrder(int g, int command);                    // 0x4817C0's special cases: the group's mode (+0x1DC)
        static int FireMode(int gunType);                       // 0x496920: the group mode a gun fires in
        void ComputerSpecials(int g);                           // 0x482570
        void MemberSpecial(size_t unit, int message, int level); // 0x495CB0's 0x80E1-0x80E3 / 0x80F0: 0x495C10
        void ReceiveSpecial(size_t unit, int message, int level); // 0x80F8 (0x48C9B0) / 0x80F9 (0x495CB0)
        void StopAttacking(int group);                          // the target cleared, the guns 0x805A
        void TargetGone(int group, const Unit& target, bool last); // 0x4821F0
        void Engage(int group);                                 // vt+0x38, 0x483760
        void AttackObject(int id);                              // packet 0x10 (0x4812B0 -> 0x481F70 -> 0x482880)
        void Approach(Unit& u, const Unit& target);             // vt+0xC4: 0x491100 -> 0x496300
        void DroneTick(size_t unit);                            // 0x48FAC0 / 0x48F9F0
        void MarkFootprint(Unit& u);                            // vt+0x110, 0x4915B0
        bool IsBuilding(const Unit& u) const;                   // the building class (0x48E8A0)
        // the gun emplacements (0x48F750 on the vehicles' 0x490820, +0xB8 bit 0 clear): the Medium and Heavy Guns, AA
        // Array, Rapid Heat Ray, Heat Ray Turret and Projectile Launcher, types 0x32-0x39 and 0x6F-0x76 (category 2,
        // but not the building class)
        static bool IsEmplacement(int type) { return (type >= 0x32 && type <= 0x39) || (type >= 0x6F && type <= 0x76); }
        float Progress(const Unit& u) const;                    // its war map object's +0x7C / +0x78 (1 for none)
        void BuildingSound(Unit& u);                            // its own sound (+0xA2) at its point, 0x4883E0
        void BuildingTick(Unit& u);                             // 0x48F130
        void LoseParts(size_t unit, bool quietly = false);   // quietly: the start's, no destruction effects
        void Stop8031(Unit& u);
        void ShotDone(Unit& u);                                 // vt+0xD0 from a gun (0x494F4D): 0x4910C0 / 0x496BC0
        void MoveFlag(int x, int y);                            // 0x483590's flag, type 0x17C at level 0                                 // 0x8031 to a vehicle: 0x4910C0 -> 0x496BC0
        void StandDown(Unit& u);                                // 0x805A to a unit (its guns aside): vt+0xCC, vt+0xAC(0)                            // 0x48EF80's part after 0x48AB20
        static constexpr int OtherModelKey = 0x40000000;        // MODERN: a model's cache key for the civil war's other side's own look
        const IsoModel* LoadIob(int gtype, bool civilOther = false);
        // MODERN (docs/TEXTURES.md): the texture pack's picture for a model, as the game's indices (w x h), if the
        // pack has one of that size; whether the other side in a civil war has a picture of its own for it; a WOF
        // file by its GType (and side), loaded once with the pack's atlas in
        std::optional<std::vector<uint8_t>> PackPicture(int gtype, bool civilOther, int w, int h, const std::vector<uint8_t>& game) const;
        bool CivilOwnLook(int gtype, int unit) const;
        std::vector<uint8_t>& WofFile(int gtype, bool civilOther);
        void PackIob(IobModel& m, int gtype, bool civilOther) const;
        void PackModel(std::vector<uint8_t>& file, int gtype, bool civilOther);   // (update 248) a pack's OBJ / glTF shapes
        mutable std::map<int, std::array<uint32_t, 256>> packPalettes;   // by slot: the export's colours
        mutable std::set<std::string> packWarned;                     // an IOB model and its lights, loaded once
        void StopUnitSounds(Unit& u);
        void ClearFootprint(Unit& u);                           // vt+0x114, 0x491630
        static bool IsGas(int type);                            // 0x393-0x395, WGasCloud
        bool GasTick(size_t effect);                            // 0x488D70
        bool LookRound(size_t unit);                            // 0x4967E0's count -> vt+0x104 (0x48F8A0, 0x496890); true when it looked
        void AutoTarget(const Unit& u);                         // 0x496570 -> the group's 0x80B1 (0x482960)
        void ChaseTarget(size_t group);                         // 0x483B70 -> 0x4826D0, first in GroupTick
        void Aim(Unit& u, int x, int y, int z);                 // vt+0xC8: 0x491110 -> 0x496200 -> guns 0x494D20
        void GunTick(size_t unit, Gun& g);                      // 0x494DB0 and the class's update
        void AimFlag(const Unit& u, Gun& g) const;              // 0x494FD0: +0xF0 bit 0, in range and arc
        void TurretTick(Unit& u, Turret& t);                    // 0x489B40
        int GunHeading(const Unit& u, const Gun& g) const;      // its +0x40: its turret's or its unit's
        void AddPartRenderers(size_t unit);
        void PoseChildren(Unit& u);                             // the turrets' and guns' own points
        // The view list's keys as the original's renderers have them (+0x1E y + +0x26 depth), worked out each update
        // for everything that goes with a unit, the parent's before the children's, then sorted (0x40D750)
        void RekeyViews();
        void AddCorners(size_t unit);   // 0x48E9D0: the four 0x17B objects round a Human building being built
        void PoseParts(Unit& u);
        // (round 591, TASKLIST P2) the lights PoseParts moved, their view objects put on them in one walk of the list
        // (PoseLightViews) after the units' update rather than a walk for each light of each unit
        std::vector<char> lightsPosed;
        void PoseLightViews();
        void Impact(size_t unit, const Gun& g);                 // 0x4886A0's landing: 0x487F50
        void ImpactAt(int size, int x, int y, int z, int group, int attacker = 0, int weapon = 0); // 0x487F50: the effect by height, terrain and size
        void Launch(size_t unit, Gun& g);                       // 0x4889D0
        bool ShellLands(size_t effect);                         // 0x488F00 after the step: gone?
        struct Landing { int size, x, y, z, group, attacker, weapon; };
        struct Cascade { int type, x, y, z, firer, attacker, weapon = 0; };
        std::vector<Cascade> cascades;      // 0x48CDE0's next explosions, made once the effects are walked
        std::vector<Landing> landings;                          // made after the flying objects' updates
        // Damage and death (0x48A5A0, 0x48AB20, 0x80A0 in 0x489FA0) and the explosions (WExplosion 0x488180)
        // (round 552, 5.1) two units' sides at war: their teams differ (round 553: setup.teams, by default each side its
        // own, so with two sides it's players != players as before). A unit's side: 0 if it's the player's list's,
        // else its own (1 at least), so a unit made without a side is never taken for the player's
        static int SideOf(bool players, int side) { return players ? 0 : std::clamp(side, 1, 3); }
        int TeamOf(const Unit& u) const { return setup.teams[SideOf(u.players, u.side)]; }
        bool Hostile(const Unit& a, const Unit& b) const { return TeamOf(a) != TeamOf(b); }
        bool Hostile(const Unit& a, const BattleGroup& g) const { return TeamOf(a) != setup.teams[SideOf(g.Players(), g.Side())]; }
        // (round 553) a unit of another side on the player's team (an ally): not the player's to order, but its sight
        // lights the player's fog, it's never fogged, and it counts with the player's at the battle's end
        bool Allied(const Unit& u) const { return !u.players && !setup.network && TeamOf(u) == setup.teams[0]; }
        // (round 555) a unit this machine's player commands and sees with: its own side's, never a network match's bot
        bool Mine(const Unit& u) const { return Own(u.players) && !(setup.network && u.side >= 2); }
        // (round 555) this machine's player's team (the joining player's side 1 in a match)
        int MyTeam() const { return setup.teams[Own(true) ? 0 : 1]; }
        int MaxHealth(int type, bool players = true) const;     // 0x47DA20: +0x4A with the armour modifiers, by side
        void Damage(size_t unit, int amount);                   // vt+0xE0, 0x48AB20
        void Die(size_t unit, bool quietly = false);            // 0x80A0; quietly: vt+0x78 0x495BB0, no explosion
        void KeyBuildingLost(bool players);                     // 0x48AC50's key building case
        void StaggerDeaths(int group, int at);                  // 0x47CEE0's 0x80A0
        bool forfeit = false;                                   // byte_4E9B94: the key building lost with no battle on
        int forfeitAt = -1;                                     // the update its 0x76 arrives (0x43AA18, + 150)
        // 0x488070 + 0x488350 / 0x488200 (firer: a unit's group); a radius and power given (0x4880F0's +0xC8 /
        // +0xCA) in place of the type's
        void Explode(int type, int x, int y, int z, int firer = -1, int attacker = 0, int weapon = 0, int radiusAs = 0, int powerAs = 0);
        // (round 582) blasts false: a pod kept from an earlier battle ([Modern] "Scenery stays destroyed"), put back
        // where it stood, its crater already in the scorch
        void LandPod(const Landscape::Sun& sun, int atX = -1, int atY = -1, bool blasts = true);
        // (round 373, the battle map editor: docs/MULTIVERSE.md "Battle map editor") the ground under the mouse raised,
        // lowered, flattened or turned to water or land, the map's patches made again; the land kept (Setup::groundEdited)
        void EditGround(int key);
        int placeX = 0, placeY = 0;     // (round 395) where U was pressed, in the world
        // (round 393, TASKLIST A2) the ground before each edit, to undo (Ctrl+Z, the last 64), and as it was before the
        // first (Ctrl+R puts it back)
        // (round 561) a road or railway as its vector points: the kind (0 road, 1 railway), curved or straight, its
        // width, the stretch of the map's own it's laid from (picture points) and the points pressed, in the picture
        struct StripPath { int kind = 0; bool curves = true; int width = 16; std::array<int, 4> source{}; std::vector<std::pair<int, int>> points; int inner = 0; };
        struct GroundState { std::vector<uint8_t> heights, tiles; size_t clones = 0; std::vector<StripPath> paths; };
        // (round 409, TASKLIST A6) the clone brush: Shift+C picks up the ground under the mouse, C lays it down; each
        // stroke (from x, y, to x, y, radius, in the ground picture) kept, replayed over the map's own ground on loading,
        // saved after the heights and ATM as "CLON", a count and the strokes (int32 each)
        std::vector<std::array<int, 5>> clones;
        std::optional<std::pair<int, int>> cloneFrom;
        std::optional<landmaker::Ground> groundPlain;   // the map's ground before any stroke
        void CloneStroke(bool pick);
        std::vector<uint8_t> CloneTail() const;
        void ReplayClones();
        // (round 561, V034-PLAN.md 5.6, TASKLIST A6b) the road (L) and railway (K) brushes: Shift+L / Shift+K pressed at
        // both ends of a straight stretch of the map's own road or track picks it up; then L (or K) at each point of a
        // path lays that stretch along it, turned to each piece and joined (landmaker::LayStrip); pressed again where it
        // was, the path ends. Each piece kept (kind, the source's ends, the piece's ends, its width, where along the
        // stretch it starts), replayed after the clone strokes. (The owner: "they would also always be vector points so
        // that you could easily make sure a train track goes a certain way") kept as each path's points, the pieces
        // worked out from them whenever it's laid; saved after the clone strokes as "PATH" (a count, then each path's
        // kind, curves, width, the stretch's four, its count of points and the points, int32 each)
        std::vector<StripPath> paths;
        // (round 611) the made earth's railways: their lines (world units), the brush paths that paint them (kept
        // apart from the editor's own, so they're not saved with its edits) and the ground they take the track from
        std::vector<railways::Line> madeRails;
        std::vector<StripPath> madePaths;
        std::optional<landmaker::Ground> railSourceGround;
        void LayMadeRails(Terrain& t);
        void GradeMadeRails(Terrain& t);     // (round 614) a made line's ground graded, its bed class 11
        // (round 612) a made railway's bed, and its two tracks laid again over every line's (the original's diamond
        // crossings): the band 110 world units across, its tracks 12 to 44 from its middle (measured on sector 8's)
        static constexpr int MadeRailWidth = 110, MadeTrackWidth = 88, MadeTrackInner = 12;
        static constexpr double MadeRailBed = 60, MadeRailBlend = 80;   // (round 614) world units: the graded bed each side, then eased back
        static constexpr int MadeRailGradePasses = 200;                 // the profile smoothing passes (about 230 world units)
        struct StripTool { std::optional<std::array<int, 4>> source; std::optional<std::pair<int, int>> pickStart; int open = -1; };
        StripTool stripTools[2];
        double rowScaleForStrips = 0.7071;     // the rows' step over the cell (the picture's y in the land's plane)
        std::optional<std::pair<int, int>> GroundPointAtMouse();     // the ground picture's point under the mouse
        void StripKey(int kind, bool pick);
        void LayStrips();
        void LayPath(const StripPath& path, const landmaker::Ground* source = nullptr);
        // (round 561) the paths as a seed line's roads= and back
        static std::string RoadsText(const std::vector<StripPath>& paths);
        static std::vector<StripPath> ParseRoads(const std::string& text);
        void PathsChanged();
        // (round 561) the bridge tool (J): J at one bank and J at the other lays a bridge between them (Shift+J: the
        // next kind, Country 445, City 446, Railway 447), placed as the editor's scenery is (kept with the sector)
        std::optional<std::pair<int, int>> bridgeEnd;
        int bridgeType = 445;
        void BridgeKey(bool next);
        std::vector<GroundState> groundUndo;
        std::optional<GroundState> groundFirst;
        void GroundBack(bool toFirst);
        int fractalAt = 0;      // (round 378) the fractal F stamps, of fractal::Templates()
        void RebuildGround();
        Terrain editTerrain;
        std::optional<landmaker::Ground> editGround;
        int editGroundTop = 0;
        // the war map objects that have left by each sector this battle (dword_4F86B8 land, dword_4F76F0 boats: the
        // war map object's 0x80B9 case, 0x429453, once its last unit has gone), which the room check adds (0x43AC40)
        std::map<int, int> leftLand, leftBoats;
        bool HasRoom(bool land, int sector, int count, bool players = true) const;
        uint32_t GroupBits(int group) const;     // +0x1D8 bits 8 (a member of move class 5 / 6) and 9 (1-4), 0x4802E0
        bool begun = false;
        std::vector<std::array<int, 3>> heldSounds;             // sounds made before Begin (the pod's blasts): id, x, y
        int podX = -1, podY = -1;                               // where this battle's pod landed
    public:
        // As it's shown (the rest is built beforehand, behind the Briefing): the buildings' sounds started and the
        // pod landed, which make sounds
        void Begin();
    private:        // 0x439AE5 -> the pod's vt+0x14, 0x48F620
        static bool IsExplosion(int type);
        void SpawnPart(int type, int x, int y, int z, int depth);    // an explosion's part and its own parts (0x47EF30)
        static bool IsAreaBlast(int type);
        void AreaDetonate(int type, int x, int y, int radius, int power, int firer, int attacker = 0, int weapon = 0);   // 0x487B50
        void SetStatus(size_t unit, int status, int level);     // 0x80F5-0x80F7 (0x495CB0)
        void ChangeStatus(Unit& u, int status);                 // vt+0x90, 0x496760
        void StatusTick(Unit& u);
        bool Targetable(const Unit& u) const;                   // vt+0x6C
        void MarkerTick(size_t unit);                           // 0x48CC00's / 0x498F20's marker (GType 0x359)
        static bool Sinker(int type);                           // 0x498D40's class: 7-9, 0x16-0x18
        bool OnWater(const Unit& u) const;                      // 0x47FFE0
        void StartSink(size_t unit, bool down);                 // vt+0x184, 0x4990D0
        void EndSink(size_t unit, bool under);                  // vt+0x188, 0x499150
        bool SinkTick(size_t unit);                             // 0x498F20 and its classes' updates
        void Surface(size_t unit);                              // vt+0x124, 0x499120
        void GoUnder(size_t unit);                              // 0x80EE / 0x80EF to a member, 0x498E90
        void Vanish(size_t unit);                               // vt+0x78, 0x495BB0
        void Upgrade(Gun& g, int side, bool players) const;   // 0x494AF0's research upgrades
        // MODERN: research asked by faction (human) in the game, by side (players) in a civil war
        bool ResearchDone(bool human, bool players, int index) const
        {
            if (setup.civilWar) return setup.researchDoneBySide && setup.researchDoneBySide(players, index);
            return setup.researchDone && setup.researchDone(human, index);
        }
        float ResearchMultiplier(bool human, bool players, int type) const
        {
            if (setup.civilWar) return setup.researchMultiplierBySide ? setup.researchMultiplierBySide(players, type) : 1.0f;
            return setup.researchMultiplier ? setup.researchMultiplier(human, type) : 1.0f;
        }
        void Hit(size_t unit, double amount, int attacker, int by, int weapon = 0); // vt+0xC0 (0x498EE0, 0x491020, 0x4958B0), then the damage
        void Retaliate(int group, size_t member, int attacker); // 0x8085 to the group, 0x483880                               // 0x4967E0's timer
        void SetStance(int group, int stance);                  // 0x80B2 to the group: it and each member (+0xD8)
        void TurnOnOwn(Unit& u);                                // 0x496100
        std::vector<Unit> units;
        std::vector<int16_t> phases;    // each unit's +0x146 as its constructor drew it (0x490943), by its index
        int startX = 0, startY = 0;                          // dword_4F742C / 4F7434: the player's deployment centre
        void Deploy();
        void Place(std::vector<size_t> members, int cx, int cy, bool tight = false);
        bool ClearOfVehicles(size_t index, int x, int y) const;
        void Muster(size_t index, int x, int y);        // 0x80C3 to a vehicle (0x490D06)
        void AddRenderer(int type, float x, float y, int heading, int unit = -1);
        // Driving (Driving.cpp): the move order (0x482E60 straight there, 0x80C2), each update's steering and step
        // (0x4913B0, 0x492F40, 0x492DE0, 0x491870), halt (0x8031)
        struct MoveOrder { int members = 0, arrived = 0, nearest = 0, farthest = 0, group = -1; };  // +0x56, +0x68 / +0x6C
        // The route finder (WRouteFinder 0x493DF0-0x494960, BatRoute 0x499420-0x4998D0; Routes.cpp)
        int rfCols = 0, rfRows = 0;                     // +0x30 / +0x34
        std::vector<std::vector<int>> rfLinks;          // each node's neighbours (connDat through connList)
        std::vector<int16_t> rfX, rfY;                  // nodeXCMem / nodeYCMem
        std::vector<uint8_t> rfFlags;                   // nodeFMem: the link byte (bridges)
        std::vector<std::vector<int>> rfExtra;          // links added later (0x494220's -2 chain), newest first
        std::vector<int> rfOwn;                         // a node's own list's link to its partner (0x494400), or -1
        // The bridges as links (dword_59D9C0[1..], counted from 1 by dword_59D9B8 as they're made, 0x486490)
        // A bridge (0x48D050 on the damageable 0x489E20): its ends, its place (+0x78 / +0x7C, where it's in the
        // world's grid), its health (+0xC4, the type's +0x4A), its two route nodes (+0xE4 / +0xE8) and its segments,
        // its children. Its link number (+0xDC) is its place in the table (dword_59D9C0) + 1. Dead (0x80A0, 0x489FA0)
        // or taken out (vt+0x78, 0x48D2E0), it leaves the table (0x4866C0), its footprint goes, and it breaks
        // (vt+0x108, 0x486850): both nodes come out of the route finder (0x494370), which stops a search under way.
        struct BridgeLink { int ax = 0, ay = 0, bx = 0, by = 0, length = 0; float segment = 0;
                            int type = 0, x = 0, y = 0, health = 0, dieAt = -1; bool gone = false;
                            int nodeA = -1, nodeB = -1; std::vector<const WofInstance*> segments;
                            int segmentType = 0; std::vector<std::pair<int, int>> segmentAt; };   // each segment's type and point
        bool BridgeGone(int link) const { return link < 1 || link > int(bridgeLinks.size()) || bridgeLinks[size_t(link - 1)].gone; }
        void BridgeDies(size_t bridge, bool quietly);
        void RemoveNode(int node);                                                      // 0x494370
        bool finderAbort = false;       // dword_59E41C: a node went since the search began
        std::vector<BridgeLink> bridgeLinks;
        std::vector<std::pair<int, int>> bridgesLeftDown;   // (update 249) setup.brokenBridges' places, not built
    public:
        // (round 581, V034-PLAN.md 5.13, "Scenery stays destroyed") the sector's scenery down at the battle's end, the
        // fallen before and what fell in it: type, x, y on the war map's scale, as setup.fallenScenery came in
        std::vector<std::array<int, 3>> FallenScenery() const;
        // (round 608) the railway stations standing at the end, as the war map counts them for its bonuses
        station::Tally StationTally() const;
        // (round 583, V034-PLAN.md 5.13) [Modern] "Build the map's own buildings": a scenery piece the player built,
        // set down at once (BattlePlaceScenery's), kept on the sector's list as -type with Scenery stays destroyed
        bool PlaceBuiltScenery(int type, int x, int y);
        struct BuiltPiece { int type = 0, x = 0, y = 0; size_t first = 0, last = 0; };
        std::vector<BuiltPiece> builtScenery;
    private:
        int InsertNode(int x, int y, int link);                                         // 0x494220
        void AddBridgeNodes(const Bridge& bridge);                                      // 0x4983D0
        bool OnBridge(Unit& u, int link);                                               // 0x4984E0
        const std::vector<int>& RouteNeighbours(int node) const;
        int EntryFrom(int previous) const { return setup.entryFrom && previous > 0 ? setup.entryFrom(previous) : previous; }
        // (round 570) a place on the war map's scale taken onto this map, and back (Setup::scaleX / scaleY)
        int OutX(double x) const { return int(std::lround(x * setup.scaleX)); }
        int OutY(double y) const { return int(std::lround(y * setup.scaleY)); }
        int BackX(double x) const { return int(std::lround(x / setup.scaleX)); }
        int BackY(double y) const { return int(std::lround(y / setup.scaleY)); }
        bool Scaled() const { return setup.scaleX != 1.0 || setup.scaleY != 1.0; }
        // the original's entry point (deploy::EntryPoint) on this map's scale
        void EntryPointHere(int previous, int moveClass, int& x, int& y) const;
        void SetUpRouteFinder();                                                        // 0x493DF0
        int LineCost(int group, int x0, int y0, int x1, int y1) const;                  // 0x4994B0
        int StepCost(int group, int goal, int a, int b) const;                          // 0x499660
        bool BeginRoute(int group, int sx, int sy, int& dx, int& dy, int radius);   // 0x494440: true, a search started
        // The route finder (WRouteFinder, dword_59E418): one search at a time (+0x44 the group it's for, +0 the
        // A*), begun by a group's move (0x482E60 -> 0x494440) and run 200 neighbours at a time by that group's
        // update (0x483B70 -> 0x483270) until it's found a way or there's none. While it's another group's, a
        // group's move is put off: its 0x804F posted to itself again 10 updates on (0x482E75).
        struct RouteFinder
        {
            int group = -1;             // +0x44; -1: free
            AStarRun run;
            int order = -1;             // the move's order (its members are the units still on it)
            int n = 1;                  // the group's count as the move began
            int sx = 0, sy = 0, gx = 0, gy = 0;
            bool attacking = false;
        };
        RouteFinder finder;
        struct HeldMove { int at = 0, group = 0, x = 0, y = 0; std::vector<int> ids; };
        std::vector<HeldMove> heldMoves;
        void PollRoute(int group);                                              // 0x483270
        void RouteNotFound(int group, const std::vector<size_t>& members);      // 0x4833F0
        std::shared_ptr<const Route> BuildRoute(int group, const std::vector<int>& path) const;            // 0x494690
        void FollowRoute(Unit& u, int value, std::shared_ptr<const Route> route);       // 0x802E, 0x4911B0
        void SetWaypoint(Unit& u, int index);                                           // 0x491790
        std::vector<MoveOrder> orders;
        void OrderMove(int x, int y);
        // setBits: an order's (0x482510: +0x1D8 bit 0 set, bit 2 cleared); the chase's 0x804F and a held move posted
        // again (0x482E60) leave the bits as they are (update 306)
        void OrderGroupMove(int group, const std::vector<size_t>& members, int x, int y, bool setBits = true);
        int NearestPassable(int group, int vx, int vy, int& ox, int& oy) const;   // 0x482B00
        void Halt();
        void Drive(size_t index);
        void Steer(Unit& u);
        void Animate(Unit& u, float moved, int turn);   // vt+0x130
        void Paddle(Unit& u);                           // 0x48FDD0
        void Hover(Unit& u);                            // 0x490170
        void Wake(Unit& u);                             // vt+0x134, 0x4934F0
        void LowEffect(int type, float x, float y);
        // the guns' own visuals (0x495180 / 0x495280): an atlas quad, or the shells' class's sprite at the target
        struct BeamItem { int key = 0; const std::vector<uint8_t>* atlas = nullptr; const ShadeTable* shade = nullptr; size_t cell = 0;
                          int q[4][2] = {}; int level = 0; int sprite = 0, frame = 0, x = 0, y = 0; };
        void BuildBeams(std::vector<BeamItem>& out) const;
        void DrawBeam(const BeamItem& b, Canvas& canvas, const TerrainView::Target& t) const;
        void ShipTick(size_t index);
        bool Crushable(const Unit& o) const;            // vt+0xD8
        bool Collides(const Unit& u, const Unit& o) const;  // the vehicles' vt+0xBC, 0x4929A0                    // the Ironclads' update, 0x493B50
        // The water classes (the Ironclads' 0x4B0568, the Submersibles' 0x4B03C8)
        // The vehicle classes the factory (0x446B30) makes, each with its own vtable (0x490820's derived classes):
        // 7-9 the Tunnelling Track Layers (0x493B90), 0x13-0x15 the Ironclads (0x493870), 0x16-0x18 the water
        // sinkers (0x4935E0), 0x19-0x1B and 0x4D-0x4F the fliers (0x490120), 0x3E-0x4C and 0x50-0x5C the walkers
        // (0x48FC20), 0x5D-0x5F the drones (0x48F970), the rest plain (0x490820)
        enum class VehicleClass { Plain, Tunneller, Ironclad, WaterSinker, Flier, Walker, Drone };
        static VehicleClass ClassOf(int t)
        {
            if (t >= 7 && t <= 9) return VehicleClass::Tunneller;
            if (t >= 0x13 && t <= 0x15) return VehicleClass::Ironclad;
            if (t >= 0x16 && t <= 0x18) return VehicleClass::WaterSinker;
            if ((t >= 0x19 && t <= 0x1B) || (t >= 0x4D && t <= 0x4F)) return VehicleClass::Flier;
            if ((t >= 0x3E && t <= 0x4C) || (t >= 0x50 && t <= 0x5C)) return VehicleClass::Walker;
            if (t >= 0x5D && t <= 0x5F) return VehicleClass::Drone;
            return VehicleClass::Plain;
        }
        static bool Boat(int type) { const auto c = ClassOf(type); return c == VehicleClass::Ironclad || c == VehicleClass::WaterSinker; }
        static bool Walker(int type) { return ClassOf(type) == VehicleClass::Walker; }
        static bool Flier(int type) { return ClassOf(type) == VehicleClass::Flier; }
        // vt+0x148, the steering's period (0x492F7A): 1 (0x48FB30) for the water classes and the drones, else 3
        // (0x4898F0); vt+0x14C, the give in the lookahead's push (0x492350): 1.0 for the same (0x493B40 / 0x493860 /
        // 0x48FB40), else 8.0 (0x489900)
        static int SteerPeriod(int type) { const auto c = ClassOf(type); return c == VehicleClass::Ironclad || c == VehicleClass::WaterSinker || c == VehicleClass::Drone ? 1 : 3; }
        static double Give(int type) { return SteerPeriod(type) == 1 ? 1.0 : 8.0; }
        void SpeedControl(Unit& u, float wanted);
        void Advance(Unit& u);
        // 0x492C00 / 0x492A90: what a unit's neighbours add up to (+0x120..+0x144)
        struct Neighbours { float sepX = 0, sepY = 0, stepX = 0, stepY = 0, posX = 0, posY = 0; int matched = 0, count = 0; };
        Neighbours Gather(const Unit& u) const;
        std::vector<std::pair<int, int>> BucketCells(int px, int py) const;  // 0x449920 q 0 to 3
        // What 0x47FE10 finds in the world's grid: a unit, or a scenery object (unit null)
        struct Obstacle { const Unit* unit = nullptr; float x = 0, y = 0; int radius = 0, z = 0, type = 0; };
        bool ObjectAt(const Unit& u, int px, int py, int reach, Obstacle& found) const;    // 0x47FE10
        // (round 591, TASKLIST P2) the scenery by bucket for ObjectAt: each cell's props (not a circle's trees) in
        // the list's order, made again when a prop is added or the editor moves one; the scenery doesn't move in play,
        // so ObjectAt looks at the four buckets' props only, in the same order, and finds the same one
        struct PropGrid { size_t count = size_t(-1); uint64_t moves = 0; int cols = 0, rows = 0; std::vector<std::vector<uint32_t>> cells; };
        mutable PropGrid propGrid;
        uint64_t propMoves = 0;
        bool CollidesProp(const Unit& u, const Prop& p) const;                              // 0x4929A0 for scenery
        int RendererHeight(int type) const;     // a type's renderer's +0x2E less +0x2C
        bool LookAhead(Unit& u);                                              // 0x492350
        // A group's ground (WBMGroup 0x4802E0): the flags, the max slope (+0x4C), the move class whose slope base is
        // largest (+0x52), the terrain costs (+0x70) and the slope costs (+0xB4)
        struct GroundGroup
        {
            bool airborne = true;       // +0x1D8 bit 5: every member of move class 7
            bool ownSector = false;     // bit 6: the members' side holds the sector
            int maxSlope = 1000;
            int cls = 0;
            int bridgeFactor = 0;       // +0x5A: the members' record 10 17th values averaged, -1 if any is
            uint32_t terrain[16] = {};
            int slopeCost[64] = {};
        };
        std::vector<GroundGroup> grounds;
        void SetUpGrounds();
        int CellCost(int group, int vx, int vy, bool strict) const;          // 0x480680
        void Post808B(Unit& u, int value, int delay);
        std::map<int, std::vector<uint8_t>> wofFiles;        // each WOF GType's file, loaded once
        // The minimap ("BattleMap miniMap view" 0x4868B0, RTypeMiniBattleMap 0x4A1F90): the sector's picture at the
        // bottom right, the objects' dots (0x4A1CD0, made again every 16 frames), the view's rectangle
        struct Dot { int x, y; uint32_t colour; };
        const IndexedImage* miniPicture = nullptr;
        int hudLayout = 0;      // (round 502)
        hud::Offsets hudOffsets;    // (round 505)
        int miniX = 0, miniY = 0, miniW = 0, miniH = 0;
        int rectW = 0, rectH = 0, rectX = 0, rectY = 0;   // +0x98's size, +0x90 / +0x94
        int viewW = 640, viewH = 480;                     // the land's view
        int picW = 640, picH = 480;                       // MODERN: the picture the mouse is in
        int hudW = 640, hudH = 480;                       // MODERN: the panels' space
        int ViewX(int px) const { return px < 0 ? px : int(int64_t(px) * viewW / picW); }
        int ViewY(int py) const { return py < 0 ? py : int(int64_t(py) * viewH / picH); }
        int HudX(int px) const { return px < 0 ? px : int(int64_t(px) * hudW / picW); }
        int HudY(int py) const { return py < 0 ? py : int(int64_t(py) * hudH / picH); }
        int ViewToHudX(int vx) const { return int(int64_t(vx) * hudW / viewW); }
        int ViewToHudY(int vy) const { return int(int64_t(vy) * hudH / viewH); }
        int hudMouseX = -1, hudMouseY = -1;               // the mouse in the panels' space (mouseX / mouseY: the land's view)
        void DrawLand(Canvas& canvas) const;
        void DrawPanels(Canvas& canvas) const;
        mutable std::vector<uint32_t> landPixels, panelPixels, panelUnder;
        std::vector<Dot> dots;
        int miniFrames = 0;                                 // +0x88
        bool miniShown = true, miniDrag = false;
        uint32_t rectColour = 0, vehicleColour = 0, otherColour = 0, enemyColour = 0;
        void SetUpMinimap();
        void SizeMinimap();                                 // (round 463)
        bool bigMap = false;                                // (round 463) M: the minimap made large
        bool swallowLeftUp = false;                         // (round 463) a drag cancelled: the left button's release ignored
        void MakeDots();
        bool InMinimap(int x, int y) const { return miniShown && miniPicture && !hudHidden && x >= miniX && y >= miniY && x < miniX + miniW && y < miniY + miniH; }
        void MinimapScroll(int x, int y);
        // Selection (docs/BATTLEMAP.md "Selecting"): the selected groups (each war map object's units are one group,
        // WBMGroup), the drag rectangle (0x49C080) and the hotspots (0x496D60)
        std::vector<bool> selected;                         // by battle group
        // The battle groups (WBMGroup 0x480190): one for each war map object to start with (0x4216E0), then one made
        // for each selection that takes units from more than one (the world's vt+0x24, 0x43A600, from 0x439000)
        std::vector<bool> groupPlayers;                     // the group's side: the player's
        int AddGroup(bool players);
        // 0x439000 for each war map object selected (0x8088): its units into the player's selection group (0x4480F0,
        // out of their own), which is then the group the orders go to; that group stays theirs once deselected
        void SelectRefs(const std::vector<int>& refs);
        void SelectUnit(size_t index);                      // packet 5 (0x497730): that one object, out of its group
        // MODERN (the engine's own, [Modern] "Selection keys"): the selection's war map objects, the ten kept
        // selections (Ctrl + digit), and a selection with more added to it (Shift)
        std::vector<int> SelectedRefs() const;
        std::vector<int> keptSelections[10];
        // (round 605) kind: what is to join, 1 vehicles, 2 defence guns (SelectKind); the selection must be all of it
        bool AddingToSelection(int kind = 1) const;
        // (round 605, a player: "selecting a load of emplacement guns and manually firing in front of advancing
        // martians") 1 a vehicle, 2 an armed construction (a defence gun or an emplacement), 0 anything else
        int SelectKind(const Unit& u) const;
        void SelectMore(std::vector<int> refs);
        // The group icons top left (WCmdTarget 0x483DF0 holding the icon windows 0x484120, made by 0x422910 as the
        // battle is set up): one for each of the player's war map objects with vehicles, in the list's order
        // (round 571) `refs` every group the icon stands for: its own alone, or with [Modern] "Group icons" a type's
        struct GroupIcon { int ref = 0, x = 0, y = 0, w = 0, h = 0, frame = 0; int clicked = -1000; std::vector<int> refs; };
        mutable std::vector<GroupIcon> groupIcons;
        int iconDown = -1;                                      // the icon the left button went down on
        void LayOutGroupIcons() const;                          // 0x484070
        int GroupIconAt(int x, int y) const;
        void ClickGroupIcon(size_t icon);                       // 0x484920
        void DrawGroupIcons(Canvas& canvas) const;              // 0x4842E0
        void DrawLabels(Canvas& canvas) const;                  // 0x4991D0's label on a unit gone under
        void DrawSites(Canvas& canvas) const;                   // (round 411) the editor's site markers
        bool sitesShown = true;
        // (round 487, V034-PLAN.md 1.9, TASKLIST O1) O in the editor: the route finder's path nodes (the grid's, a node
        // every 4 vertices, grey on land, blue on water, red where the selected group can't go; the bridges' yellow,
        // joined) and the selected units' routes (green, the next waypoint white)
        void DrawNodes(Canvas& canvas) const;
        bool nodesShown = false;                                 // (round 411) I in the editor hides and shows them
        void RecomputeGroup(int group);                     // 0x800F -> 0x4802E0 when its members change
        bool dragging = false, boxActive = false;
        int dragX0 = 0, dragY0 = 0, dragX1 = 0, dragY1 = 0;
        uint32_t boxInner = 0;                              // dword_4DAFB8
        bool UnitScreen(const Unit& u, int& sx, int& sy) const;
        int Selectable(const Unit& u) const;                // its +0x40 byte (half the hotspot), or 0
        void ReleaseLeft(int x, int y);
        // dword_4EA43C, the cursor mode: 1 (orders) with something selected, else 0 (0x800F, 0x4853A0)
        int Mode() const { return std::find(selected.begin(), selected.end(), true) != selected.end() ? 1 : 0; }
        void ClearSelection() { selected.assign(selected.size(), false); }
        const Unit* HotspotAt(int x, int y) const;
        void CentreOnSelection();
        // The Zoomer (0x446690 / 0x446850): the view glides from where it is to a point, gaining the speed each
        // update for the first half of the way and losing it for the rest, done once its step is 0 or less
        struct Zoomer { bool active = false; float x = 0, y = 0, dx = 0, dy = 0, half = 0, step = 0, speed = 0; };
        Zoomer zoomer;
        void ZoomTo(int x, int y);
        void ZoomTick();
        // ',' and '.' (0x43BE50 / 0x43BF30): the player's war map unit objects in the battle in turn by id
        int StepObject(bool up);
        int lastStepped = 0;            // dword_4F8740: the id last stepped to
        void ViewOnGroup(int group, bool glide);
        void DrawSelection(Canvas& canvas) const;
        int scrollX = 0, scrollY = 0;
        int mouseX = -1, mouseY = -1;
        int ticks = 0;
        std::vector<game::Command> issued, due, forwarded;
        bool editorPaused = false;          // (round 480) the editor's pause
        bool watchPaused = false;           // (round 572) a demo battle held while it's watched (Space)
        Record* recordTo = nullptr;
        Sums* sumsTo = nullptr;
        Sums expect;
        size_t expectAt = 0;
        int firstDifference = -1;
        int playbackEnd = -1, playbackEndCommand = 0;   // (update 310) the record's Auto Resolve or Return, at its tick
        Record playback;
        size_t playbackAt = 0;
        bool playingBack = false;
        int clockCycle = 0;         // (round 551) the replay clock's pendulum (Human) or goo (Martian)
        int playSpeed = 1;          // (round 551) a replay's ticks an update, 1-10 (the war map clock's positions)
        bool hudHidden = false;     // (round 551) F9: the group icons, the minimap and the replay's clock not drawn
        bool lockstep = false;
        bool viewOther = false;
        // the side a command being carried out is for (Apply): its player's units are `players` == orderSide
        bool orderSide = true;
        void Apply(const game::Command& c);     // carried out as the player had ordered it, on the groups it names
        std::vector<int32_t> SelectedGroups() const;
        // (update 300, the agents' review: every battle of a match went out of step once a player selected units that
        // weren't one whole group) in a match a selection's new group is made by a command, on both machines at
        // the same tick (BattleGroup), and orders name the selected units, their groups found as they're carried
        // out: the group numbers a player's machine has are only its own until then
        static constexpr int32_t UnitIdsMark = INT32_MIN;
        std::vector<int32_t> pendingGroup;                  // the units of a BattleGroup sent, not yet carried out
        int Regroup(const std::vector<size_t>& members);    // the members made one group (0x4480F0): its number
        void SelectMembers(const std::vector<size_t>& members);
        int Frame() const { return setup.frame ? *setup.frame : ticks; }   // dword_4D2558
    public:
        // (the network game, docs/NETWORK.md N0.5) the battle's state as a hash, alike on every machine in step:
        // the tick, every unit's id, type, place, heading, height, health and pending death, the groups' targets
        // and the game's random state; not the effects that are only seen (smoke, glints)
        uint64_t Checksum() const;
        // (round 643, docs/PROCEDURAL-MAPS.md phase 15) the land the battle began on (its heights and cell classes): the
        // network check mixes it in, so two machines that made different maps (a procedural
        // map's generator differing) are out of step at the first check, not later; not in Checksum, which records keep
        uint64_t LandHash() const { return landHash; }
        int Tick() const { return ticks; }
        // (docs/NETWORK.md Phase 1, update 280) the players' orders: the local player's are issued as commands; in
        // a single-player battle the battle carries them out at the start of its next update, in a lockstep one
        // they're taken by the lockstep (TakeIssued) and come back as the tick's (SetDue), both players' together
        void Issue(game::Command c);
        std::vector<game::Command> TakeIssued() { return std::exchange(issued, {}); }
        void SetLockstep(bool on) { lockstep = on; }
        // a group made by a selection is a command (BattleGroup), and orders name their units: in a match, and in a
        // skirmish's recorded or replayed battle (update 310), so the record has every group its orders name
        // (round 551) the replay's clock (the owner: "the time progression clock from the warmap in the battlemap for
        // the replay system ... left and right click cancel time just like the regular warmap") and the HUD hidden
        bool ReplayClockOn() const { return playingBack && setup.replayClock && !setup.network && !lockstep; }
        int PlaySpeed() const { return playSpeed; }
        bool HudHidden() const { return hudHidden; }
        bool NamesUnits() const { return lockstep || recordTo || playingBack; }
        void SetDue(std::vector<game::Command> c) { due = std::move(c); }
        // (update 309, docs/SKIRMISH.md "Records") a skirmish's record: each order with the tick it was carried out
        // on, written to `to` as it happens; or a record's orders carried out in place of the player's
        void RecordTo(Record* to, Sums* sums = nullptr) { recordTo = to; sumsTo = sums; }
        // (update 310, docs/HOOKS.md) a record's checksums compared as it plays back: the first tick that differs logged
        void PlayBack(Record r, Sums expected = {}, int endTick = -1, int endCommand = 0)
        {
            playback = std::move(r); playbackAt = 0; playingBack = true; expect = std::move(expected); expectAt = 0;
            playbackEnd = endTick; playbackEndCommand = endCommand;
        }
        // (round 578, V034-PLAN.md 5.14, the owner: "replay it quickly or join it") a replay joined part way: the playback
        // ends here, its orders so far handed back (they're the new record's start) and the player's orders taken from
        // the next tick; the record's checksums no longer compared, its Auto Resolve or Return no longer due
        Record JoinPlayback()
        {
            Record so(playback.begin(), playback.begin() + std::ptrdiff_t(std::min(playbackAt, playback.size())));
            playingBack = false; playback.clear(); playbackAt = 0; expect.clear(); expectAt = 0;
            playbackEnd = -1; playbackEndCommand = 0;
            hudHidden = false;      // (a replay's hidden HUD back: the player gives orders now)
            return so;
        }
        int FirstDifference() const { return firstDifference; }     // -1 none yet
        // (update 324, --replay --verify) how many of the record's checksums have been compared, of how many
        size_t ChecksumsCompared() const { return expectAt; }
        size_t ChecksumsExpected() const { return expect.size(); }
        bool PlayingBack() const { return playingBack; }
        // (update 310, docs/SKIRMISH.md "The editor") the side the player orders and sees, switched (only in the editor)
        bool EditorOn() const { return setup.editor; }     // (round 385: its keys bound by the Keys screen)
        // (round 480, V034-PLAN.md 1.7f) the editor's pause: Space holds the battle while the map is edited; orders given
        // meanwhile wait and are carried out on the first tick it runs again, as orders always are (so a record of it
        // plays back the same)
        bool EditorPaused() const { return editorPaused; }
        // (round 572, the owner: "one could pause an idle demo") a watched battle held: nothing moves, the view does
        bool WatchPaused() const { return watchPaused; }
        void SetWatchPaused(bool held) { watchPaused = held && !setup.network; }
        // (round 560, [Modern] "Side swap" 2) the full swap: the computer to the given sides (bit 1 the computer's
        // side, bit 0 the player's), its plans begun again from what is on the field
        void SetAiSides(int sides) { if (setup.aiSides == sides || setup.network || setup.hotseat) return; setup.aiSides = sides; AiStart(); }
        int AiSides() const { return setup.aiSides; }
        // (round 560) every unit's health added up: the demo battles' sign that something is being fought
        long long HealthSum() const { long long n = 0; for (const Unit& u : units) n += u.health; return n; }
        bool EditorSwitchSide()
        {
            if (!setup.editor && !setup.sideSwap) return false;
            viewOther = !viewOther;
            std::fill(selected.begin(), selected.end(), false);
            popup.clear();
            tool.reset();
            return true;
        }
        // (update 282) a paused match's tick: the commands carried out, nothing else moves
        void PausedUpdate();
        std::vector<game::Command> TakeForwarded() { return std::exchange(forwarded, {}); }
        bool Visit() const { return setup.visit; }
        void AddPlaced(const BattleGroup& g) { AddGroup(g); }    // (update 283) a visit's construction, placed by the war map
        void KillPlaced(int ref) { KillGroupOf(ref); }          // (update 307) and one cancelled from its Build List
        // (docs/NETWORK.md, update 281) in a network match the battle runs in the host's order on both machines (its
        // `players` the host's side); the other player's machine views it from the other side: what's shown and
        // what the mouse can pick are the local player's (Own). In single player, and on the host's machine, Own
        // is `players`.
        void SetViewOther(bool other) { viewOther = other; }
        bool Own(bool players) const { return players != viewOther; }
        // (round 395, TASKLIST A3) the editor placing a group: the side being ordered, the battle's sector, and a group
        // the war map made for it set down where the mouse was when U was pressed
        bool OrderingPlayers() const { return !viewOther; }
        int Sector() const { return setup.sector; }
        void EditorPlace(BattleGroup g);
        // (round 486, V034-PLAN.md 1.7j) the Unit records panel: the selected unit's type (else the one under the mouse,
        // else 0), and a type's health kept in proportion when its records' health changes
        int EditorPickedType() const;
        void EditorHealthScaled(int type, double ratio);
        std::vector<int> EditorTypesHere() const;
        // (round 490, the AI editor) the sector's build-site markers (I) made again from an edited AI.ojd, and a point
        // for a new site: the middle of the view
        int EditorSector() const { return setup.sector; }
        void EditorSetSites(std::vector<Setup::SiteMark> marks) { setup.sites = std::move(marks); }
        void EditorViewMiddle(int& x, int& y) const;
        int EditorMaxHealth(int type) const { return MaxHealth(type); }
        // (round 487, V034-PLAN.md 1.9) the place menu's Everything else: a scenery type set down where U was pressed,
        // kept with the sector (Ctrl+Z takes it out); the scenery types standing on this map
        bool EditorPlaceScenery(int type);
        // (round 607, core/Railways.h, core/Station.h) the map's railways: its own, traced from its ground once, and
        // the railway brush's (K, round 561), made again when those change
        const std::vector<railways::Line>& RailLines();
        std::vector<railways::Line> railTraced, railLines;
        bool railTracedDone = false;
        size_t railPathsKey = size_t(-1);
        // where a station set down at (x, y) stands, snapped to the nearest railway (station::Snap), on the point's side
        // or with `flip` the other; ok only where it can stand (and far enough inside the map to stay where it's put)
        station::Spot StationSpot(int x, int y, bool flip = false);
        int PropHeading(size_t index) const;    // a station's heading from its model (-1 not a station)
        std::vector<int> EditorSceneryHere() const;   // every type standing on the map, for the panel's list
        void EditorPlaceMade(int factoryRef);   // (round 462) the editor's Build Lists' vehicles put beside their factory
        void EditorLandPodBy(int builderRef);   // (round 473) the editor's Build List's pod: landed below the builder
        void EditorLandPod();
        bool harmlessBlasts = false;    // (round 473) Explode shows and sounds, but harms nothing (the editor's pods)       // (round 461) the place menu's pod: landed where U was pressed
        // (round 458, V034-PLAN.md 2.10, the owner: "a holographic light green theoretical model of units and buildings
        // when we drag them off the build menu") the group held under the mouse as a light green hologram (red where
        // play wouldn't take it) until a click sets it down there; Escape sets it down where U was pressed
        void EditorHold(BattleGroup g);
        bool Holding() const { return holo.has_value(); }
    private:
        std::optional<BattleGroup> holo;
        std::vector<uint32_t> holoPic;
        // (round 460, the owner: "a triangle pathing or grid arrangement of units as per how many there are in the
        // group when you place them with the holographic preview") each unit's place round the point, world units
        std::vector<std::pair<float, float>> holoOffsets;
        std::vector<std::pair<float, float>> Formation(int n, int type) const;
        int holoType = 0;                       // (round 460) what the hologram is: the held group's, or the dragged units'
        bool holoBuilding = false;
        // (round 460, V034-PLAN.md 1.7, the owner: "drag and drop any old map element around the map within reason as
        // per the red/green viewing rules") Ctrl + the left button on a vehicle in the editor: it (or the selection it's
        // in) dragged as the hologram, set down where the button is let go; Ctrl+Z puts them back
        // (round 461) a building dragged too (moved where it stands, started again there), and Shift+Ctrl a single
        // vehicle out of its group (a group of its own) or onto another's vehicle (into that group)
        struct DragMove { int id; float x, y; int group = -1; bool building = false; bool prop = false; bool placed = false; };   // (prop: id is its index; placed: the editor set it down, round 487)
        std::vector<int> dragIds;
        bool dragOne = false;
        int dragProp = -1;                  // (round 461) a scenery object (props' index) being dragged
        bool Dragging() const { return !dragIds.empty() || dragProp >= 0; }
        void PropGround(size_t index, bool take);
        void EditorMoveProp(size_t index, float x, float y);
        bool EditorMoveBuilding(size_t index, float x, float y);
        int EditorNewGroup(int like);       // an empty battle group like another's (no war map object of its own)
        struct MoveUndo { std::vector<DragMove> was; size_t groundAt; };
        std::vector<MoveUndo> moveUndo;
        bool EditorDragStart(int x, int y, bool alone);
        void EditorDragDrop(bool cancel = false);   // (round 463: cancel puts it all back)
        void EditorDragUndo();          // the type's model cut out (CutOut), empty when none of it is on the map
        static constexpr int HoloW = 200, HoloH = 200;
        bool HoloPoint(int& wx, int& wy) const;
        bool HoloOk(int wx, int wy) const;
        void DrawHolo(Canvas& canvas) const;
        // The fog of war (WFogOfWar at the world's +0x84): the [BattleMap] keys, the FogMap and the stamps
        struct FogOfWar
        {
            bool enabled = true;        // +0x8C: "EnableFogOfWar" (1), and byte_4BAD38 (the datsun cheat clears it)
            float darkness = 0.7f;      // +0x90: "Fog darkness"
            int returnRate = 5;         // +0x94: "Fog return rate"
            int updateFreq = 15;        // +0x98: "Fog update freq"
            int smooth = 128;           // +0x9C: "Fog smooth index"
            int dropoff = 3;            // +0xA0: "Fog vert dropoff"
            int damageDelta = 0;        // +0xA4: "Fog damage delta" (read, not used)
            int damageRadius = 16;      // +0xA8: "Fog vert damage radius" (the redraw rectangle's margin, 0x434BD0)
            std::vector<uint8_t> map;   // +0x18, a byte a vertex
            std::array<std::vector<uint8_t>, 20> stamps; // +0x20 + 4i
        } fog;
        void FogStart();                                // 0x4346C0, 0x434DF0
        void FogDecay();                                // 0x434DF0
        void FogReveal(int vx, int vy, int range);      // 0x434A80
        float FogLevel(const Unit& u);                  // 0x48B050
        float FogLevelAt(int type, float x, float y) const;   // 0x48B050 at a point, by its type's +0x44 (+0xAC)
        void FogTick();
        void FogRevealOwn();                            // each of the player's objects' vt+0x100 (0x4964B0 / 0x48C570)
        std::set<int> encountered;      // byte_51A19C by type: 0x47F630, 0x488C00
        int rightDownAt = -1;
        int viewTicks = 0;      // (update 283) updates, whether the battle moves or not
        // an item's row and place in it (0x432D70 / 0x432E90: the row whose first item has its command, +0x28)
        struct PopupItem { int command, icon, text; Rect rect; int param = 0; int row = 0, col = 0; };
        std::vector<PopupItem> popup;       // "Battlemap menu" (WPopupMenu 0x432C60, 0x485DE0)
        // The information page (WSelectableObject's 0x440300 / 0x4403A0, the window "InfoPage" 0x4A3E60): the popup's
        // Information item (0x808C) of an object whose type has a page (+0x18, OBJ.ojd record 22), and the box it
        // opens; popupInfo is the page and the point the popup's item would open it at
        struct InfoPage { std::string text; int x = 0, y = 0; int textId = 0, speechIn = 15, speech = 0; };
        std::optional<InfoPage> infoPage;
        void CloseInfoPage();                                   // 0x4A40A0: its speech faded over 30
        int popupInfoText = 0, popupInfoX = 0, popupInfoY = 0;
        void DrawInfoPage(Canvas& canvas) const;
        int popupHover = -1;
        int popupOpenRow = -1;
        int popupBuildRef = -1;             // the war map object whose Build / Suspend / Resume the popup has
        // Building on the battle map (docs/BATTLEMAP.md "Building on the battle map"): the placement tool the view
        // holds (+0x88) while the cursor mode is 4 (a building, 0x4A13B0), 5 (the military bridge) or 6 (a fence or
        // wall, 0x4A03A0), the type the Build List gave
        struct PlaceTool
        {
            int type = 0, mode = 4;
            int size = 16;          // the footprint (a post's, for a line): ((2 x the type's +0x46) + 14) & ~15
            bool water = false;     // +0x41: the shipyards (0x27-0x29) stand at the water's edge
            bool scenery = false;   // (round 514, V034-PLAN.md 2.21) the editor's: a scenery type set down where it's let go
            bool fresh = true;      // the first frame puts the centre at the mouse; after it, it's eased there
            int cx = 0, cy = 0;     // the centre (a line's far end), world x and ground y
            bool ok = false;        // +0x40 / +0x50: it can go there (green; red not)
            int presses = 0;        // a line's: its first press sets the anchor
            int ax = 0, ay = 0;
            bool anchorOk = false, lineOk = false, endOk = false;
            bool flip = false;      // (round 607) a station: on the other side of the track from the mouse (X, the wheel)
            int heading = -1;       // a station: the heading its hologram was made for
        };
        std::optional<PlaceTool> tool;
        std::vector<uint32_t> placePic;     // (round 497) the hologram of what's placed (empty: the outline alone)
        int placeW = HoloW, placeH = HoloH; // (round 607) its size (a station's is larger)
        static constexpr int StationHoloW = 320, StationHoloH = 260;
        void StartPlacing(int type, bool scenery = false);      // 0x42E790 -> the view's 0x20 (0x485F60); (round 514) the editor's scenery
        void UpdatePlacing();                                   // the tool's draw (0x4A14C0 / 0x4A0630): where and whether
        bool PostOk(int x, int y, int size, bool water) const;  // 0x47B610 over a footprint at a world point
        void DrawPlacing(Canvas& canvas) const;
        void PlaceNow(int x0, int y0, int x1, int y1);          // the order (0x80A4 -> packet 0x16)
        void AddGroup(const BattleGroup& g);
        void AddGroupSlots(const BattleGroup& g);               // (round 461) a group's own lists, no units yet
        void FreeGround(const Unit& u);                         // (round 461) Die's ground let go, alone                    // a construction made in the sector during the battle (0x43CD10)
        void KillGroupOf(int ref);                              // 0x80A0 to a construction cancelled from the Build List
        static bool IsFence(int type) { return type >= 451 && type <= 456; }
        void LayFence(size_t index);                            // vt+0x24 0x48D800 and the start 0x4989F0
        void PostGone(const Unit& post);                        // the fence's vt+0x50 (0x48DAA0)
        void DrawWires(Canvas& canvas) const;                   // the posts' lines (0x48B700)
        void PostPowerTick(Unit& u);                            // (round 628) a Martian post's spark and power (0x48C650)
        int PowerPlants() const;                                // (round 628) dword_59E174: the finished Power Plants (0x77)
        mutable int lastCursor = 0;         // the cursor last set (kept where the game sets none)              // the row opened out (0x433330 with the hovered item's command)
        bool PopupShown(size_t i) const { return popup[i].col == 0 || popup[i].row == popupOpenRow; }
        void LayOutPopup(int x, int y);
        void OpenPopup(int x, int y);
        void ClosePopup(bool escape);
        // The selection's items (0x805C: the selection 0x4482D0 asks its first member, 0x47DF20 -> 0x47E1E0)
        void AddOrders(const Unit& first);
        bool CanDo(int type, int command, bool players) const;     // 0x47DA80 (MODERN: players, for a civil war's research)
        // MODERN (the civil wars): the other side's units' shade tables, each slot's turned by OtherSideHue degrees
        static constexpr float OtherSideHue = 150.0f;
        mutable std::map<std::pair<int, int>, ShadeTable> otherSideTables;      // (slot, hue in degrees)
        static bool Armed(const ObjOjd::UnitData& unit); // +0x3C: children with +0xB8 bit 11
        std::vector<int> groupStance;                // each group's +0x54 (WBMGroup 0x480190: 1)
        void EdgeScroll();
        // The battle's end (0x43A980, the battle world's update): a side with nothing left puts up the InfoBox
        // (0x432520) with its text and the command its button sends (0x76 back to the war map, 0x8024 just closed)
        struct EndBox { std::string text; int command = 0; bool question = false; };
        std::optional<EndBox> endBox;
        std::optional<bool> questionAnswer;
        bool battleOn = false, battleDecided = false;   // the report's +0x54; dword_4F7450 (a box was put up)
        void CheckBattleEnd();
        Rect EndBoxRect() const;
        Rect ReplayClockRect() const;               // (round 551)
        Rect ReplayCalendarRect() const;
        void DrawReplayClock(Canvas& canvas) const;
        bool ReplayClockClick(int hx, int hy);
        void SetPlaySpeed(int speed);
        Rect EndBoxButtonRect() const;
        std::optional<Command> EndBoxCommand();
        // The battle AI: the computer player's part in a battle (its object 0x442890: the battle begun 0x8075 ->
        // 0x445210, each update 0x4455D0 -> the planner 0x4456B0, its tasks 0x445010, objects gone 0x807A ->
        // 0x445B90). A threat (+0x47C, 16) is a war map object (here its group) with an active flag; the AI's own
        // objects (+0x540 list, +0x544 their count) wait for a task; a task (+0x4BC, 32; +0x478 their count) puts
        // one of them on a threat (none: Roam and Attack)
        struct AiThreat { int group = -1; bool active = true; };
        int AiThreatCount() const;
        void AiThreatAdd(int group);
        struct AiTask { int threat = -1, own = -1; };
        // (update 329, docs/ARENA.md) one such player for each side it plays: side 1 the computer's (the original's
        // one), side 0 the player's side when the arena gives it to the AI too; aiCur the one at work
        struct AiSide
        {
            bool on = false, holder = false;                    // +0x450: the AI holds the sector
            std::vector<AiThreat> threats;
            std::vector<int> own;
            std::vector<AiTask> tasks;
            int lastPlan = 0;                                   // (update 341) the tick it last planned at (its own AI)
        };
        AiSide aiSide[4];       // (round 556) one for each battle side: 2-3 the bots' own (bots=own)
        int aiCur = 1;
        AiSide& Ai() { return aiSide[aiCur]; }
        const AiSide& Ai() const { return aiSide[aiCur]; }
        // the side a group is on: 0 the player's (Players() set), 1 the computer's
        int SideOf(int group) const { return setup.groups[size_t(group)].Players() ? 0 : 1; }
        // (round 556) the computer player a group belongs to: its side 0-3 with bots=own, else SideOf
        int AiIndexOf(int group) const
        {
            const BattleGroup& g = setup.groups[size_t(group)];
            return setup.botsOwn ? SideOf(g.Players(), g.Side()) : SideOf(group);
        }
        int AiDepth() const { return setup.aiDepth[aiCur == 0 ? 0 : 1]; }
        void AiStartOwn();                                      // (round 556) bots=own's start
        void AiThreatSeen(int group, int side = 1);             // 0x80B1 to the AI player, 0x445D60
        void AiStart();                                         // 0x445210
        void AiUpdate();                                        // 0x4455D0
        void AiPlan();                                          // 0x4456B0
        void AiRunTask(const AiTask& t);                        // 0x445010
        void AiObjectGone(int group);
        void AiObjectGoneFor(int group, bool own);                           // 0x445B90
        void AiRegister(int group);                            // 0x445500
        int AiValue(int group) const;                           // 0x441E70
        // Each group's periodic stance work (0x483B70: +0x58 counting to +0x5C, 90): Roam and Attack (3) wanders to a
        // random point; Attack and Retaliate (2, 1) go back home (+0x60 / +0x64) if more than 400 from it
        std::vector<int> groupTicks, groupHomeX, groupHomeY;
        std::vector<int> groupInterval;                         // +0x5C, the think interval (the members' +0x92 averaged)
        std::vector<bool> groupHalted;
        // +0x1D8 bit 3: an order of the player's (packets 0x0E, 0x10 and 0x13; 0x481E4E, 0x4814D8, 0x48167F), which
        // with bit 4 (a player's group) lets the move show its flag and speak (0x483590), cleared once it has
        std::vector<bool> groupOrdered;
        std::vector<int> groupArrived;                          // +0x56: members arrived (0x482450)
        int GroupCount(int group) const;                        // 0x4216D0: the group list's count (+0x24)
        bool PlayersOrder(int group) const;                     // bits 3 and 4, and the first member the player's                          // +0x1D8 bit 1: most of it halted (0x483760)
        std::vector<bool> groupBusy;                            // +0x1D8 bit 0 without a target: moving (an order, Avoid's run, Retreat)
        std::vector<bool> groupSelfMove;                        // +0x1D8 bit 2: that move is the group's own (0x483B70's roam / home)
        // 0x80F4 posted to an object (0x4355A0 with its delay): the update it arrives, the object, the firer, the level
        struct ControlPost { int at = 0, unit = 0, attacker = 0, level = 0; };
        std::vector<ControlPost> controlPosts;
        int controlLevel = 0;
        bool controlByPlayer = false;
        void ControlArrives(const ControlPost& p);              // 0x495CB0's case 0x80F4
        void GroupTick(int group);
        void ObjectGone(int ref);                               // a war map object's last battle unit gone: the AI told (update 306)
    public:
        // The war map objects whose battle units are all gone (each group stands for one), for the war map
        std::vector<int> LostRefs() const;
        // (update 249) the places of the sector's bridges down at the battle's end: those down before it and those
        // destroyed in it
        std::vector<std::pair<int, int>> BrokenBridges() const;
        const std::vector<std::pair<int, int>>& DeadUnits() const { return deadUnits; }   // each unit destroyed: its war map object and slot
        // every battle unit still standing as the battle leaves it: its war map object, which of the object's
        // units it is, and its health, to go back into the object (+0xC4 is saved with each, 0x489F30)
        struct UnitHealth { int ref, slot, health; float x = 0, y = 0; bool vehicle = false;
                            bool goal = false; float gx = 0, gy = 0; };    // (round 628) its route's end, still going
        std::vector<UnitHealth> UnitHealths() const;
        // The war map objects that left by a reinforcement point, and the sector each went to
        std::vector<std::pair<int, int>> RetreatedRefs() const;
        bool Fought() const { return battleOn; }
        bool Forfeited() const { return forfeit; }
        bool Decided() const { return battleDecided; }
        bool BattleOn() const { return battleOn; }     // (round 361) both sides' units in the sector, a battle being fought
        // (update 332, the colour picker) the sides' colours changed while the battle is on: its turned tables made again
        // (round 364) the first started unit of the type, drawn and cut out of the ground into a w x h picture (Walk.cpp)
        bool CutOut(int type, int w, int h, std::vector<uint32_t>& out);
        // (round 512, V034-PLAN.md 2.20) a type of the scenery (a house, a lamp, a tree circle's trees) set down by the
        // first started unit, drawn alone as CutOut draws, and taken away again: false when it has nothing to show
        bool CutOutScenery(int type, int w, int h, std::vector<uint32_t>& out, int heading = 0);
        void SetHues(int humans, int martians, int civilOther)
        {
            setup.hueHumans = humans; setup.hueMartians = martians; setup.hueCivilOther = civilOther;
            otherSideTables.clear();
        }
        // (update 329, the arena) the units standing on each side: [0] the player's side, [1] the computer's
        void SideCounts(int counts[2]) const { counts[0] = counts[1] = 0; for (const Unit& u : units) counts[u.players ? 0 : 1]++; }
        // (round 641, the arena) a side's units as "type@cellX,cellY", for an undecided battle's last few
        std::string SideUnits(bool players) const
        {
            std::string out;
            for (const Unit& u : units)
                if (u.players == players) out += (out.empty() ? "" : " ") + std::to_string(u.type) + "@" + std::to_string(int(u.x / 20)) + "," + std::to_string(int(u.y / 20));
            return out;
        }
        bool BoxShowing() const { return endBox.has_value(); }   // (update 282: Enter is the box's then, not the chat's)
        bool HandsBusy() const { return !popup.empty() || dragging; }   // (update 307) a popup open or a drag under way
        // (update 285) a network match's question in the battle's box: its button accepts, Escape declines
        void ShowQuestion(std::string text) { if (!endBox) endBox = EndBox{ std::move(text), 0, true }; }
        bool QuestionShowing() const { return endBox && endBox->question; }
        void CloseQuestion() { if (QuestionShowing()) endBox.reset(); }
        std::optional<bool> TakeQuestionAnswer() { return std::exchange(questionAnswer, std::nullopt); }     // (update 282) one side gone: the end box is up
        void CheatRemoveSide(bool own);                         // 0x806C / 0x806D (0x43B15C)
        // the unit table's +0xAC (byte_51A19C), the types met in this battle, for the research triggers
        const std::set<int>& Encountered() const { return encountered; }
        // the scorch as the battle map closes (0x439FE2 -> 0x4050B0: packed into the sector's Damage Layer)
        const std::vector<uint8_t>& Scorch() const { return land.Scorched(); }
        int ScorchWidth() const { return land.Width(); }
        int ScorchHeight() const { return land.Height(); }               // byte_4E9B94 (0x48ACEF)
        // 0x80F4 taken by the other side's key building (0x495CB0 -> the sector, 0x43B920): the level (+0x128, 1-3;
        // 0 for none) and whether the player's side fired it (dword_4E9B60)
        int ControlLevel() const { return controlLevel; }
        bool ControlByPlayer() const { return controlByPlayer; }

    // ---- (update 326, docs/WALKABOUT.md) walking about the battle map in first person, paused ----
    public:
        bool Walking() const { return walk.on; }
        // (round 544) the mouse wheel while walking: from above, closer or farther; on foot, looking up or down
        void WalkWheel(int steps) { if (walk.on) WalkStep(0, 0, 0, 0, steps > 0 ? 1 : -1); }
        // (round 607) the wheel while a railway station is being placed: it goes to the track's other side
        bool PlacingWheel(int steps);
        // the view's camera from a line "x,y,eye,angle,pitch[,fly]" (WOWENGINE_WALK, for renders and videos)
        void SetWalkCamera(const std::string& line);
    private:
        struct WalkSpan { int16_t base = 0; std::vector<uint32_t> colours; };   // an object's pixels, bottom up
        struct Walk
        {
            bool on = false, fly = false;
            float x = 0, y = 0, eye = 120, angle = 0, pitch = 0;    // world units; degrees; screen rows
            int texW = 0, texH = 0;                                 // the picture's grid, a texel every Step world units
            std::vector<uint32_t> ground;                           // the ground's colour at each texel
            std::vector<int16_t> height;                            // and its height
            std::vector<int32_t> spanAt;                            // the texel's span (an object standing there), -1 none
            std::vector<WalkSpan> spans;
            std::optional<std::string> camera;                      // a camera to start from (SetWalkCamera)
            // (round 544, V034-PLAN.md Phase 4) the orbit view: the camera round a point of the ground (fx, fy) at a
            // distance along the ground and a tilt (degrees down; the original's view is 44), turned by yaw (degrees,
            // 270 the original's way, up the map); x, y, eye, angle and the horizon follow from these each frame
            bool orbit = false;
            float fx = 0, fy = 0, dist = 700, tilt = 44;
            // (round 545) the 3D drawing: each standing thing's own picture (drawn alone, cropped), its point on the
            // ground at (ax, ay) in it; and the last picture made, kept while the camera stays put
            struct Sprite { float x = 0, y = 0, z = 0; int w = 0, h = 0, ax = 0, ay = 0; std::vector<uint32_t> px; bool half = false; int unit = -1; };
            std::vector<Sprite> sprites;
            // (round 546) the machines and tripods as their models: each face posed in the world, its texture in its
            // WOF's atlas through its shade table (levels: each table's level pointers, kept while walking)
            // kind (round 548): 0 a model's own, 1 a building's back mirrored, 2 a wall closing it, 3 a texture pack's
            struct ModelFace { r3d::Vertex v[3]; r3d::Indexed tex; double bias = 0; int kind = 0; int unit = -1; };
            std::vector<ModelFace> faces;
            std::map<const ShadeTable*, std::vector<const uint32_t*>> levels;
            // (round 547) the buildings' meshes, one for each model (fitted to its picture, or the pack's OBJ)
            std::map<const void*, IobMesh> iobMeshes;
            mutable std::vector<uint32_t> frame;
            mutable float frameKey[7] = {};
            // (round 547, the owner: "make sure the transition is all seamless between walking, rotate and original
            // view modes") the camera as a point looked at, the way it looks, its lens and the size things are there
            // (pixels a world unit); the glides between the views blend two of these
            struct Pose { double tx = 0, ty = 0, tz = 0, yaw = 270, pitch = 45, fov = 70, scale = 1; };
            mutable Pose lastPose;                  // as last drawn
            mutable int lastW = 0, lastH = 0;       // the picture it was drawn in
            Pose glideFrom;
            bool glideFromOriginal = false;         // from the battle's own view round (entryX, entryY)
            float entryX = 0, entryY = 0;
            int glideLeft = 0, glideTotal = 0;      // updates
            bool leaving = false;                   // gliding back to the battle's own view, then to the battle
            static constexpr int GlideUpdates = 18;
            // (round 548, V034-PLAN.md 4.3 / 4.4) the battle running in the 3D view (P), the units, their models and
            // the flying effects made again each update, the buildings and scenery kept (made again when one goes);
            // watching (C): the view from above following the fighting by itself, slowly turning
            bool running = false, watching = false;
            bool watchStarted = false;      // (round 551) setup.watch3D's watching begun (once a battle)
            bool missing = false;           // (round 548, 4.2: L) what's still a picture or made up, tinted
            // (round 549, 4.6) riding a unit: its index and id, the eye's height over the ground (its model's top), the
            // drive held (updates till the order's given again)
            int ride = -1, rideId = 0, rideTick = 0;
            float rideEye = 40;
            float rideBack = 0, rideUp = 0;     // (third person) how far behind and above it the camera is
            bool rideThird = false;
            // (round 587) RideCameras.ini as read (again when it changes: checked every second or so while riding), the
            // ridden type's seat and what auto found on it, the types whose sections were written, the tuning line's time
            ridecam::File cams;
            bool camsRead = false;
            std::filesystem::file_time_type camsTime{};
            int camsCheck = 0;
            ridecam::Seat seat;
            double seatF = 0, seatH = 0;
            bool seatModel = false, seatFresh = true;
            int seatType = -1;
            std::set<int> camsWritten;
            uint64_t tuneUntil = 0;
            // (round 550, 4.3) the mouse in the panels' space as it is on the 3D view (the popup opens there and its
            // items are hit there, not at the ground point the battle is told of); -1 none yet
            int rawHx = -1, rawHy = -1;
            int hudLayout = -1, hudSight = 1;   // -1: not yet taken from the settings (the first ride)
            std::map<std::string, int> pictures;    // what's drawn as a picture, by name, for the checklist
            size_t staticSprites = 0, staticFaces = 0;      // the props' pictures and faces, first in each list
            int propsAlive = 0;
            std::map<std::tuple<int, int, const uint32_t*, bool>, Sprite> effectPics;   // by sprite, frame, colours, see-through
            static constexpr int BoxW = 320, BoxH = 384;
            static constexpr int Step = 2;
        } walk;
        mutable bool captureGroundOnly = false, capturing = false;  // DrawLand for the walk's pictures
        mutable int captureUnit = -1;       // (round 364) CutOut: only this unit drawn (with its parts)
        mutable int captureProps = -1;      // (round 512) CutOutScenery: only the props from this one on drawn
        mutable int captureOneProp = -1;    // (round 545) only this prop drawn (the 3D walk's pictures)
        bool CaptureBox(int x, int y, int w, int h, std::vector<uint32_t>& out);  // CutOut's drawing, the view on x, y
        // (round 545) the same, the drawing only as large as the box needs, and the ground's own picture too
        void CaptureAlone(int x, int y, int w, int h, std::vector<uint32_t>& full, std::vector<uint32_t>& bare);
        void WalkSprites();                 // the 3D drawing's pictures, one a standing thing
        // (round 548) its parts: the props (kept), the units and the flying effects (made again while it runs)
        void WalkProps(std::vector<uint32_t>& full, std::vector<uint32_t>& bare);
        void WalkUnits(std::vector<uint32_t>& full, std::vector<uint32_t>& bare);
        void WalkKeep(float x, float y, const std::vector<uint32_t>& full, const std::vector<uint32_t>& bare);
        void WalkEffects();
        void WalkRefresh();
        void WalkWatch();
        void WalkRun(bool on);
        void WalkMissing();
        // (round 548, 4.3) the mouse in the 3D view: the point of the ground under it (a unit's own point if it's on
        // one), and the mouse made the battle view's there (the view scrolled to it when a button's pressed), so
        // selecting and ordering work as in the battle's own view
        bool WalkPick(int px, int py, double& wx, double& wy, int* unit = nullptr, bool groundOnly = false) const;
        void WalkRide();                    // (round 549) R: into the selected unit (or the one in the sight), or out
        void WalkRideKey(int forward, int turn, bool fire);
        void WalkRideUpdate();
        void RideCamsRead(bool force);          // (round 587) RideCameras.ini, read when it has changed
        void RideCamsWrite(int type);           // the type's section, the seat as it is now
        bool WalkRideTune(int key);             // Ctrl + the riding keys: the seat moved and written
        std::string RideTypeName(int type) const;
        void DrawHudPiece(Canvas& canvas, int gtype, int cx, int cy, bool turn, int scale, int x, int y) const;
        bool WalkMouse(int& px, int& py, bool press, bool groundOnly = false);
        void DrawWalkMarks(Canvas& canvas) const;
        // (round 549) the panels over the running 3D view: a point on them (the group icons, the minimap), and the
        // minimap's point made the 3D camera's
        bool WalkOnPanels(int px, int py) const;
        // (round 550) a point the battle's panels take as it is (the popup open, the Build List under it, a page or
        // the end box up): not made the ground's
        bool WalkRawMouse(int px, int py) const;
        // (round 550) riding with the placement tool: the sight is where it's put
        void WalkRideAim();
        void WalkToMinimap(int hx, int hy);
        void WalkWatching(bool on);
        void DrawWalk3D(Canvas& canvas) const;
        void WalkModels(int unit);          // (round 546) a unit's WOF parts as faces for the 3D drawing
        // (round 547) a building's model as its mesh: the faces added; false (nothing added) if it has none
        const IobMesh* WalkIobMesh(const IsoModel* im);
        bool WalkIob(const ViewObject& o);
        const ShadeTable* ShadeFor(const ViewObject& o) const;     // the table an object is drawn through
        void WalkToggle(bool orbit = false);
        // (round 547) the glides: the battle's own view as a pose (its angle and size, a narrow lens), the pose the
        // walk or the view from above has now, and a pose's camera
        Walk::Pose OriginalPose(double x, double y, int pictureW) const;
        Walk::Pose CurrentPose(int pictureW, int pictureH) const;
        r3d::Camera PoseCamera(const Walk::Pose& p, int pictureW) const;
        Walk::Pose ViewPose(int pictureW, int pictureH) const;     // the pose now, a glide's included
        void GlideFromHere();               // the next view glides in from the one drawn last
        void WalkSwitch();                  // V: on foot <-> from above
        void OrbitHome();                   // Home from above: the battle's own way and size
        double OriginalDist() const;
        float WalkGround(float x, float y) const;       // the walk's ground height there        // the view from above's distance that shows things the battle's size
        void WalkCapture();
        void OrbitPan(float forward, float side);       // (round 544) the point looked at moved, the way the view faces
        void OrbitPlace();                              // the camera put where the orbit says
        void WalkStep(int forward, int side, int turn, int rise, int look);
        void WalkUpdate();
        void DrawWalk(Canvas& canvas) const;
    };
}
