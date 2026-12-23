// The war map screen (WWarMapWorld 0x417CD0, its view set up at 0x418980): the map of Britain filling the screen,
// lit sector by sector through the sector map, scrolled about, with the mini-map in the bottom right corner.
//
// Worked out so far (see docs/WARMAP.md): the map and sector map sprites, palette group hw, the sector table and
// borders, the starting view (the WMAP block of the save: view centre and sector), and that the map is drawn
// with a shade level for every sector map value. Not yet: the exact scroll rules, the HUD's own controls, the
// units, the clock running, and everything the war map does.
#pragma once
#include "warmap/Carrying.h"
#include "core/Station.h"
#include "core/HudPieces.h"
#include "core/Skirmish.h"
#include "game/Command.h"
#include "battlemap/BuildHost.h"
#include "core/Deployment.h"
#include "core/SaveFile.h"
#include "core/SaveGame.h"
#include "core/ObjOjd.h"
#include "core/BuildList.h"
#include "core/Landscape.h"
#include "core/Research.h"
#include "frontend/Briefing.h"
#include "frontend/Menu.h"
#include "warmap/WarMapData.h"
#include "warmap/SkirmishStart.h"

#include <algorithm>
#include <array>
#include <functional>
#include <deque>
#include <string>
#include <utility>
#include <map>
#include <memory>
#include <set>
#include <vector>

namespace wow
{
    // (round 478) a skirmish battle's choices for one side's force (core/Skirmish.h attackunits= / defendunits=, builders=)
    struct SkirmishForceChoices { std::map<int, int> units; int builders = skirmish::OldBuilders; };


    class WarMap : public Screen, public BuildHost
    {
    public:
        static constexpr int Id = 0x8A; // the command that starts it
        static constexpr int ResearchCommand = 0x7D; // the research screen (0x41A450 'R', the Research button)

        // A battle (0x8072 -> 0x41B210 -> 0x8019 -> 0x71 / 0x98 -> 0x97 -> 0x99 / 0x8017; see WARMAP.md "Battles").
        // The war map sends 0x8133 (the briefing transition and disc check) with 0x8019 (the Briefing) to follow.
        static constexpr int BattleCommand = 0x8133;
        static constexpr int EditSectorCommand = 0x903A;    // (update 351) the editor's Edit sector, param the sector
        // (round 459, the owner: "select a unit and click plus or minus to add a new unit to that group") + and - in
        // the editor: each selected counter's first object one battle unit more or fewer (param 1 more, 0 fewer)
        static constexpr int EditGroupCommand = 0x9080;
        // (round 479) a counter dragged to another sector in the editor (param the sector), for the front end to write
        // to the save as an edit (TakeEditorDrop gives what was carried); Ctrl+Z is the editor's Undo (0x902C, param 1:
        // the map stays)
        static constexpr int EditMoveCommand = 0x9086, EditUndoCommand = 0x902C;
        // (round 481, V034-PLAN.md 1.7c) the editors' buildings dropped on the war map: B opens the front end's menu of a
        // faction's buildings (EditBuildingsCommand, param faction x 1000 + page); a pick is held (EditorHoldBuilding) as
        // a hologram, green over a sector with a free preset site for it (the one play's "Building from the war map"
        // takes), red where there's none; a click there is EditPlaceCommand (param the sector), made as an edit
        static constexpr int EditBuildingsCommand = 0x9087, EditPlaceCommand = 0x9089;
        // (round 482, V034-PLAN.md 1.7d; [Modern] "Undo in play") a single-player game's orders stepped back: Ctrl+Z
        // is PlayUndoCommand 0, Ctrl+Y 1 (redo). undoPoint is handed the game as it was before each order that changes
        // it (a move, a Build List's order, a retreat, a factory held or let go), never in a network match
        static constexpr int PlayUndoCommand = 0x908A;
        // with each, the counters a move in it sent: their first object's ref and the sector they set off from
        std::function<void(std::vector<uint8_t>, std::vector<std::array<int, 2>>)> undoPoint;
        // (round 482, the owner: "make sure undo cant do if units have started moving between sectors", as the
        // right button's cancel only calls back a route that hasn't started) true if any of them has: on its way
        // with an hour gone, arrived elsewhere, or no longer found
        bool AnySetOff(const std::vector<std::array<int, 2>>& sent) const;
        static constexpr int QuestionCommand = 0x9201;  // (update 285) a match's question's box button: accepted
        BriefingInfo Briefing() const;             // the Briefing's figures (0x4999E0) for the battle's sector
        // 0x71 / 0x98 -> 0x97: the battle's end. With the battle map's losses (the war map objects whose battle units
        // all went), those objects go; without (no battle map), it's settled here (*provisional*)
        void FightBattle(const std::vector<int>* lost = nullptr, const std::vector<std::pair<int, int>>* retreated = nullptr,
                         int controlLevel = 0, bool controlByPlayer = false, bool forfeit = false, bool resolve = false);
        // (MODERN, update 270, the owner: resolve, Auto Resolve Battle) the battle map's losses taken as above, then,
        // with both sides still there, the rest settled as an unfought battle is: the side with more men left wins
        // and the other's objects there go
        // Each sector as a reinforcement points' source for the battle map (0x43D150): whether the player holds it and
        // whether its holder's command building is there finished (0x43C990)
        struct ReinforcementSource { int sector = 0; bool players = false, hq = false; };
        std::vector<ReinforcementSource> ReinforcementSources() const;
        // The other side's units and constructions in a sector (0x43983E: the lists' counts, dword_4F7430)
        int MartianInfestation(int sector, bool human) const;   // dword_4F7430 (0x43981C)
        // EnterBattleMap (0x439ADE): the sector's pod flag (+0x64), cleared as the battle takes it
        bool TakePod(int sector) { const bool p = podFlag[size_t(sector)]; podFlag[size_t(sector)] = false; return p; }
        // The sector's war map objects as the battle map takes them (EnterBattleMap 0x439770): each list in turn
        // (HUNI, AUNI, HCON, ACON, HRES, ARES), each object with its battle units' saved places
        std::vector<BattleGroup> BattleGroups(int sector) const;
        // who holds the sector: 0 the side being played, 1 the other side, 2 no one
        // (players: whose; update 281: a network match's other side asks for its own)
        bool HasRoom(bool land, int sector, int count, bool players = true) const; // 0x43AC40: room for `count` more of the player's
        int SectorOwner(int sector) const { return sector >= 0 && sector <= warmap::Count() ? owner[size_t(sector)] : 2; }
        const std::map<int, ObjOjd::UnitData>& Units() const { return unitData; }
        // a side's unit table: the player's, or (MODERN) the other side's copy
        const std::map<int, ObjOjd::UnitData>& Units(bool players) const { return players ? unitData : otherUnitData; }
        // (round 486, V034-PLAN.md 1.7j) the battle map editor's Unit records: a type's record changed in both tables
        bool SetUnitField(int type, std::string_view name, double value)
        {
            auto a = unitData.find(type);
            auto b = otherUnitData.find(type);
            if (a == unitData.end()) return false;
            ObjOjd::SetUnitField(a->second, name, value);
            if (b != otherUnitData.end()) ObjOjd::SetUnitField(b->second, name, value);
            return true;
        }
        const DebriefingInfo& Debriefing() const { return debriefing; }
        void ReturnFromBattle();                   // 0x99 / 0x8017, then the view's 0x418980: 0x808D and 0x41E730

        // Building on the battle map (battlemap/BuildHost.h): the factories, asked from the battle
        Factory FactoryOf(int ref) const override;
        bool EditorLists() const override { return EditorBuildLists(); }
        // (round 462) the vehicles the editor's Build Lists made since last asked, each its battle group
        std::vector<BattleGroup> TakeEditorMade() override
        {
            std::vector<BattleGroup> out;
            for (int r : editorMade)
                if (r >= 0 && size_t(r) < table.size()) out.push_back(GroupOf(r, 0));
            editorMade.clear();
            return out;
        }
        std::vector<int> editorMade;
        void EditorUnmake(int ref) override
        {
            if (!editing || ref < 0 || size_t(ref) >= table.size()) return;
            RemoveObject(CounterOf(ref), ref);
        }
        void ToggleSuspend(int ref) override;
        void OpenBattleWindow(int ref, int height = 480) override;
        void CloseWindow() override { buildWindow.reset(); }
        bool WindowOpen() const override { return buildWindow.has_value(); }
        int WindowRef() const override { return buildWindow ? buildWindow->ref : -1; }
        void DrawWindow(Canvas& canvas) const override { DrawBuildWindow(canvas); }
        int WindowHit(int x, int y) const override { return BuildWindowHit(x, y); }
        void WindowHover(int x, int y) override { if (buildWindow) buildWindow->hover = BuildWindowHit(x, y); }
        std::string WindowTip(int hit) const override { return BuildWindowTip(hit); }
        Click WindowClick(int x, int y, bool down) override { return BuildWindowAct(x, y, down); }
        std::optional<BattleGroup> PlaceConstruction(int ref, int type, int x0, int y0, int x1, int y1) override;
        float Progress(int ref) const override;

        // start: the save it begins from (its WMAP block gives the view and sector)
        // units: each unit type's counter frame (OBJ.ojd record 23) and war map speed (records 37/38)
        WarMap(Resources& res, MenuColours colours, const SaveInfo& start, std::vector<SaveInfo::WarMapObject> objects,
               std::map<int, ObjOjd::UnitData> units, std::map<int, int> objectClasses, std::vector<int> owners, int scrollSpeed, float cluntingSpeed = 7.0f);

        void Update() override;
        void Draw(Canvas& canvas) const override;
        std::optional<Command> OnKey(int sdlKey) override;
        bool ScrollBy(int dx, int dy) override { cameraX += dx; cameraY += dy; Clamp(); return true; }     // (round 629)
        std::optional<Command> OnMouseButton(int x, int y, bool down) override;
        std::optional<Command> OnRightButton(int x, int y, bool down) override;
        void SetQuickCancelTimeout(int ticks) { quickCancelTimeout = ticks; }
        // (round 631) [Main] "Game Frequency" (dword_4B84C8): the clock's hours a second are spread over its updates
        void SetGameFrequency(int f) { gameFrequency = std::max(1, f); }
        // (round 533, V034-PLAN.md 3.2c, [Modern] "Martian map weather moving") thin cloud drifting over a made earth's
        // sea on the Martians' map as it's shown, `strength` 1 as the painted weather's own (0 none), from `seed`
        void SetMovingWeather(double strength, uint32_t seed) { movingWeather = strength; movingWeatherSeed = seed; weatherTexture.clear(); }
        void SetViewSize(int width, int height) { SetView(width, height, width, height); }  // MODERN FIX: the view at the view size (docs/MODERN.md "Resolution")
        // (round 631, the owner: "5 worthwhile adding a zoom there as well") the picture's size and the size of the
        // map's view drawn into it, scaled (smaller is closer); the two the same is the game's own view. The view's
        // middle stays where it was.
        void SetView(int pictureW, int pictureH, int landW, int landH);
        int PictureW() const { return pictureW; }
        int LandW() const { return viewW; }
        int LandH() const { return viewH; }
        // the map picture's size, which the zoomed-out view mustn't pass
        int MapPictureW() const { return MapW(); }
        int MapPictureH() const { return MapH(); }
        // (round 631) + and - are the editor's group size while it has units picked
        bool GroupKeysTaken() const { return editing && !match && !selection.empty(); }
        // MODERN: the panels' space (the view's size over the HUD scale)
        void SetHudSize(int w, int h);
        // (round 502, [Modern] "HUD layout", V034-PLAN.md 2.9) 1 mirrored, 2 flipped, 3 both: where the panel, the
        // calendar, the messages and the strips sit; the pictures and the text as they are
        void SetHudLayout(int layout) { hudLayout = layout & 3; }
        // (round 505, core/HudPieces.h) each piece moved by hand (a mod's layout.txt, [Layout]), after the above
        void SetHudOffsets(const hud::Offsets& o) { hudOffsets = o; }
        bool HudMirrored() const { return (hudLayout & 1) != 0; }
        bool HudFlipped() const { return (hudLayout & 2) != 0; }
        int PictureH() const { return pictureH; }
        // [Tweak] "Res Stack XO" / "Res Stack YO" (dword_4EA154 / 4EA16C: 4, 16): the Resource view's facility stack
        void SetResourceStack(int xo, int yo) { resStackX = xo; resStackY = yo; }
        // [Colours] "Info Page Text" (word_4B9424, 15) and "Messagebox Detail" (word_4B9428, 21)
        // and "Messagebox Command" (word_4B942C, 22: the box's second line, 0x432852)
        void SetTextLevels(int infoPage, int boxDetail, int boxCommand) { infoPageLevel = infoPage; boxDetailLevel = boxDetail; boxCommandLevel = boxCommand; }
        void SetResourceCheat(bool on) { resourceCheat = on; }  // byte_58913C, youlikeit
        // The developers' flags of [Debug] (docs/ODDITIES.md): Mat (byte_4D1279, also the curtains cheat) or Edit
        // functionality (byte_4D1249) lets a sector that isn't the player's be selected (0x41D241, 0x41D427);
        // Charlie (byte_4D1261) takes the boxes off ResearchAlert, PodLanded and UndefendedSectorLost, which then
        // aren't critical (0x41E4D0)
        void SetDeveloperFlags(bool mat, bool charlie, bool edit) { anySector = mat || edit; noBoxes = charlie; }
        // A sector's Damage Layer ("Damage Layer", vtable 0x4A92E8, the sector's +0x8C): the battle map's scorch, a
        // byte a landscape vertex, kept between battles and saved as DMGL; empty (0 x 0) until its first battle
        struct DamageLayer { int width = 0, height = 0; std::vector<uint8_t> grid; };
        int BattleSector() const { return battleSector; }
        int SelectedSector() const { return selected; }     // (round 453: the editors' Ctrl+F4)
        void ViewSelectedMap() { PopupCommand(0x8133, 0x8019); }   // (round 453) the selected sector's View map, as its popup's
        void SelectSector(int s) { if (s >= 1 && s <= warmap::Count()) selected = s; }     // (round 456: the drawing's Ctrl+F4)
        // (update 309, docs/SKIRMISH.md) a battle skirmish: the settings' sector cleared and made again (the base on
        // its faction's sites, both forces, the research, the hour), and its battle waiting; false if it can't be
        bool MakeSkirmishBattle(const skirmish::Settings& s);
        // (round 554, V034-PLAN.md 5.2) a battle skirmish's bases=: each side's war map objects (the table's refs) and
        // its base's place on the battle map, for the battle's groups; -1 / false outside such a battle
        int SkirmishSideOf(int ref) const { auto it = skirmishSides.find(ref); return it == skirmishSides.end() ? -1 : it->second; }
        // (round 555) the same for a network skirmish's war map, built on both machines from the host's: set from the
        // match, and read to send it; and its battle waiting as the match begins
        const std::map<int, int>& SkirmishSides() const { return skirmishSides; }
        // (round 555) the same, by the numbers the objects have once the game's been saved and read again (the save
        // writes each sector's lists in turn, each in the table's order, and reading it numbers them as it goes)
        std::map<int, int> SkirmishSidesAsSaved() const;
        void SetSkirmishSides(const std::map<int, int>& sides, const std::vector<std::pair<int, int>>& homes)
        {
            skirmishSides = sides;
            for (int i = 0; i < 4; i++) { skirmishHomes[i][0] = i < int(homes.size()) ? homes[size_t(i)].first : 0; skirmishHomes[i][1] = i < int(homes.size()) ? homes[size_t(i)].second : 0; }
        }
        // (round 555) a network skirmish's battle: waiting, and its box raised as a campaign's battle raises it, either
        // player's Defend / Attack starting it for both
        void QueueBattle(int sector);
        // (round 562, V034-PLAN.md 5.5) the battle a game opens on: the sector's, when both sides have units or buildings
        // there, waiting to be fought at once (no box); false if one side has nothing there
        bool OpenBattle(int sector);
        bool SkirmishHome(int side, int& x, int& y) const
        {
            if (side < 0 || side > 3 || !skirmishHomes[side][0]) return false;
            x = skirmishHomes[side][0]; y = skirmishHomes[side][1]; return true;
        }
        void SetHour(int hour);                 // the clock to that hour of its day
        // (update 309) a war map skirmish: every sector made again from the settings' balance (SKIRMISH.md "Random
        // campaigns"); the campaign then plays as any other
        bool MakeSkirmishCampaign(const skirmish::Settings& s);
        // (round 478) what a skirmish battle's forces are drawn from, for the menu too (no war map needed): a faction's
        // vehicle types by their first generation, as the draws take them; a type at a generation (its upgrades);
        // whether a type builds constructions (named as a builder by one: Sappers Lorry, Construction Vehicle,
        // Handling Machine, Digging Mechanism)
        static std::vector<int> SkirmishKinds(const std::map<int, ObjOjd::UnitData>& units, int faction);
        static int SkirmishUpgrade(const std::map<int, ObjOjd::UnitData>& units, int base, int generation);
        static bool SkirmishBuilder(const std::map<int, ObjOjd::UnitData>& units, int type);
    private:
        bool makingSkirmish = false;                                // (its buildings' events not raised)
        int SkirmishType(int base, int generation) const;           // a chain's type at a generation (1-3)
        int SkirmishGeneration(int type) const;
        void SkirmishResearch(const skirmish::Settings& s);
        // level 0-2; the buildings made. (round 554) spot: the plan moved so its middle is at spot[0], spot[1] and
        // drawn together to spot[2] percent of its spread, each piece fitted to its ground there
        int SkirmishBase(int sector, bool players, int level, int generation, const int* spot = nullptr);
        bool MakeSkirmishBases(const skirmish::Settings& s);       // (round 554) bases=
        std::map<int, int> skirmishSides;                            // (round 554) a table ref's side, bases=
        int skirmishHomes[4][2] = {};
        int SkirmishForces(uint64_t seed, const char* stream, int sector, bool players, double budget, int from, int generation, int perObject,
                           const SkirmishForceChoices& choices = {});
        // the types the draws take from (the choices' never left out, their fixed counts made first) and those
        // fixed ones, each as many times as chosen; a type drawn that's a builder kept builders% of the time
        void SkirmishPlan(bool players, int generation, const SkirmishForceChoices& choices, std::vector<int>& kinds, std::vector<int>& fixed) const;
        // (update 355) the same draws, the whole budget kept: past the sector's room the objects made stand for more
        // units each (up to `most`, or the settings' count if more), so a stronger force isn't cut off at the limit
        int SkirmishForcesStacked(uint64_t seed, const char* stream, int sector, bool players, double budget, int from, int generation, int perObject, int most,
                                  const SkirmishForceChoices& choices = {}, int roomCap = 256);
    public:
        DamageLayer& Damage(int sector) { return damage[size_t(std::clamp(sector, 0, warmap::SectorCapacity))]; }
        void Encounter(const std::set<int>& types) { encountered.insert(types.begin(), types.end()); } // byte_51A19C from the battle map
        void OnMouseMove(int x, int y) override;
        void OnKeyUp(int sdlKey) override;
        // tool tips: 0-2 the view buttons, 3 the Research button, 4 the calendar
        int TipOwner(int x, int y) const override;
        // the counters aren't controls: they don't answer 0x80CF (*provisional*: the calendar taken as one)
        // (nor do the popup's items, WHotButton 0x434390)
        bool TipHidesOnPress(int owner) const override { return !(owner >= 1000 && owner < 10000) && !(owner >= 100 && owner < 1000); }
        std::optional<std::pair<int, int>> TipAnchor(int owner) const override;
        int CursorAt(int x, int y) const override;
        std::string CounterTip(int counter, int level) const;
        std::string TipText(int owner, int level) const override;

        int SectorAt(int screenX, int screenY) const; // 0 off the land
        int HoveredSector() const { return hovered; }
        const SaveInfo& Game() const { return game; }
        int Speed() const { return speed; }  // the clock's speed, 0-10
        // the information page's speech, for the front end: a sound to start (once), and whether to fade it
        int TakeInfoSpeechStart() { const int id = infoSpeechStart; infoSpeechStart = 0; return id; }
        bool TakeInfoSpeechFade() { const bool f = infoSpeechFade; infoSpeechFade = false; return f; }
        void SetSectorLimits(int units, int boats) { maxUnits = units; maxBoats = boats; }
        // (round 564, V034-PLAN.md 5.10, warmap/Carrying.h) carriers: land units sent with them go their way
        void SetCarrying(const warmap::CarryRules& c) { carrying = c; }
        const warmap::CarryRules& CarryingRules() const { return carrying; }
        // the land units a group sent together can have carried: its carriers' room covers them all (round 564)
        bool GroupCarried(const std::vector<int>& group) const;
        bool CarrierCounter(int counter) const;     // (round 575) its units carriers in play
        warmap::CarryRules CarryingNow() const;     // (round 576) the rules with each side's research grades
        void SetCarryResearchHours(int hours) { carryResearchHours = std::max(1, hours); }
        // (round 573) the sector's battle over: its counters no longer came in carried (BattleGroup::carryRoute)
        void ClearCameCarried(int sector);
        // [Tweak] "HumanFriend / HumanEnemy / MartianFriend / MartianEnemy Manufacture Modifier" (0x437664-0x437724)
        void SetManufacture(const ObjOjd::ManufactureModifiers& m) { manufacture = m; }
        void SetBuildListPlace(int left, int top) { buildLeft = left; buildTop = top; }
        // The computer player's [Tweak] values (0x4424D0-0x442850) and AI.ojd's strength weights, scaled by
        // [Tweak] "AI strength table Human / Martian multiplier" (1.0 / 2.0) as the file is read (0x441625)
        struct AiTweaks
        {
            float frontlineDefences = 2.0f;   // "AI Frontline Attractor for Defences"
            float effThreshold = 0.6f;        // "AI Eff Threshold"
            float panicBuild = 500.0f;        // "AI Panic Build Threshold"
            float moveThreshold = 1.05f;      // "AI Move Threshold"
            float frontlineAttractor = 2.0f;  // "AI Frontline Attractor"
            float resfacEagerness = 50.0f;    // "AI Build Resfac Eagerness"
            float aggression = 0.5f;          // "AI Aggression Value" (read, used nowhere)
            float invasionThreshold = 150.0f; // "AI Invasion Threshold PC"
            float outnumberForce = 1.1f;      // "AI Outnumber Force"
            float retainForce = 0.2f;         // "AI Retain Force"
            float invaderNFriendMul = 3000.0f;// "AI Invader NFriend Mul"
            float safeRepeller = 2.0f;        // "AI safe sector repeller Mul"
            float minimumRr = 8.0f;           // "AI Minimum Rr"
            float temperature = 0.25f;        // "AI Movement Temperature"
        };
        // An AI.ojd build site of the computer player's side (opcodes 5 / 6)
        struct AiSite { int type = 0, x = 0, y = 0, x2 = 0, y2 = 0; };
        void SetAi(const AiTweaks& tweaks, std::map<int, int> weights, std::map<int, std::vector<AiSite>> sites)
        {
            aiTweaks = tweaks;
            aiWeights = std::move(weights);
            aiSites = std::move(sites);
        }
        // (round 488, the battle map editor's AI tables) each tweak by its [Tweak] key; the live values, changed at once
        static const std::vector<std::pair<const char*, float AiTweaks::*>>& AiTweakFields()
        {
            static const std::vector<std::pair<const char*, float AiTweaks::*>> fields = {
                { "AI Frontline Attractor for Defences", &AiTweaks::frontlineDefences }, { "AI Eff Threshold", &AiTweaks::effThreshold },
                { "AI Panic Build Threshold", &AiTweaks::panicBuild }, { "AI Move Threshold", &AiTweaks::moveThreshold },
                { "AI Frontline Attractor", &AiTweaks::frontlineAttractor }, { "AI Build Resfac Eagerness", &AiTweaks::resfacEagerness },
                { "AI Aggression Value", &AiTweaks::aggression }, { "AI Invasion Threshold PC", &AiTweaks::invasionThreshold },
                { "AI Outnumber Force", &AiTweaks::outnumberForce }, { "AI Retain Force", &AiTweaks::retainForce },
                { "AI Invader NFriend Mul", &AiTweaks::invaderNFriendMul }, { "AI safe sector repeller Mul", &AiTweaks::safeRepeller },
                { "AI Minimum Rr", &AiTweaks::minimumRr }, { "AI Movement Temperature", &AiTweaks::temperature },
            };
            return fields;
        }
        static float* AiTweakField(AiTweaks& t, std::string_view name)
        {
            for (const auto& [key, field] : AiTweakFields())
                if (name == key) return &(t.*field);
            return nullptr;
        }
        const AiTweaks& Tweaks() const { return aiTweaks; }
        void SetObjectClasses(std::map<int, int> classes) { objectClasses = std::move(classes); }   // (round 490, the AI editor)
        void SetAiTweak(std::string_view name, float value) { if (float* f = AiTweakField(aiTweaks, name)) *f = value; }
        const std::map<int, int>& AiWeights() const { return aiWeights; }
        void SetAiWeight(int type, int weight) { aiWeights[type] = weight; }
        // (update 295) a sector's battle map landscape, for a borrowed site's ground (the front end loads it)
        void SetSectorLand(std::function<const Landscape*(int sector)> f) { sectorLand = std::move(f); }
        // (round 411) a faction's preset sites in a sector (the battle map editor's markers)
        std::vector<AiSite> FactionSitesIn(int faction, int sector) const
        {
            if (faction < 0 || faction > 1) return {};
            auto it = factionSites[faction].find(sector);
            return it == factionSites[faction].end() ? std::vector<AiSite>{} : it->second;
        }
        void SetFactionSites(std::map<int, std::vector<AiSite>> human, std::map<int, std::vector<AiSite>> martian)
        {
            factionSites[0] = std::move(human);
            factionSites[1] = std::move(martian);
        }
        void SetPodInterval(int hours) { podInterval = hours; }
        // (round 423, the owner: pods' "frequency and amount should become an option") how many come in all
        void SetPodCount(int count) { podCount = count; }
        // (round 475, V034-PLAN.md 2.23, the owner: "where it will land and what units it will contain or if it gets a
        // random assortment like the original") a pod's landing sector (0: one of the eight drawn, as the original)
        // and its load (0: one of the original's four drawn; 1-4 that one; units, when given, the types it carries)
        struct PodChoice { int sector = 0; int load = 0; std::vector<int> units; };
        void SetPodChoice(PodChoice choice) { podChoice = std::move(choice); }
        // (round 476, V034-PLAN.md 2.23, the owner: "the setting should be something you can set in the research panel
        // or if it is a build option ... then you might pick a sector on the warmap") [Modern] "Pod requests": 0 none,
        // as the original; 1 the pod in a Martian vehicle factory's Build List, its sector picked on the war map
        // (right click: drawn), landing when it's built, [Tweak] "Pod request hours" after it's ordered
        void SetPodRequests(int mode, int hours, int researchHours = 240) { podRequests = mode; podRequestHours = std::max(1, hours); podResearchHours = std::max(1, researchHours); }
        bool PodsOffered(int ref) const;   // (round 477) the pod in this factory's list: 1 always, 2 once researched
        static constexpr uint32_t PodTargetTag = 0x504F0000;   // a requested pod's entry: its sector in the low byte
        void SetZoomerSpeed(float speed) { zoomerSpeed = speed; }  // [Tweak] "Warmap Zoomer Speed" (dword_4E9F3C, 1.5)
        void SetClunting(int res, int adj) { clunRes = std::max(1, res); clunAdj = adj; for (auto& g : grids) g.size = 0; LayoutAll(); }
        // [Tweak] "Route clunting width" and "Route clunting spacing" (0x42AF20 / 0x42AF60, both 4)
        void SetRouteFormation(int width, int spacing) { clunWidth = std::max(1, width); clunSpacing = spacing; }
        // The war map's objects from a save read exactly (each with its ref into that save's objects, in order).
        static std::vector<SaveInfo::WarMapObject> ObjectsOf(const SaveFile& save);
        // Keeps the save the war map came from, so it can be written again: its objects (in ObjectsOf's order),
        // the travelling ones (sent on again from where they were), the message list and the pods.
        void UseSave(SaveFile save);
        bool CanSave() const { return save.has_value(); }
        void Message(std::string text) { Log(std::move(text)); }
        void AddLogLine(std::string text);    // (round 592) one line of the message list
        // (update 298, docs/PLAYTEST.md) what an agent playing headless is told after each turn: the date, the
        // view, the box, the latest messages, the selection and this player's counters with their screen points
        std::string AgentSummary() const;
        std::string AgentBuildList() const;
        // (update 306) the bottom of the message lines at the top left, in the picture's rows (the match's notes go under)
        int MessageBottom() const
        {
            int y = 4 + logScroll;
            for (const LogLine& line : log) if (line.life > 0 || line.state == 1) y += 16;
            return hudH > 0 ? y * pictureH / hudH : y;
        }
        // (update 300, the agents' review) what's only this player's of the war map, kept across a network match's
        // recovery, which builds the map again from the host's save: the view's place and kind and the messages
        // (the host's are in its own side's words)
        struct OwnView { int cameraX = 0, cameraY = 0, viewMode = 1; std::vector<std::string> log; };
        OwnView TakeOwnView() const
        {
            OwnView v{ cameraX, cameraY, viewMode, {} };
            for (const LogLine& l : log) v.log.push_back(l.text);
            return v;
        }
        void RestoreOwnView(const OwnView& v)
        {
            cameraX = v.cameraX; cameraY = v.cameraY;
            Clamp();
            if (v.viewMode != viewMode) SetView(v.viewMode);
            log.clear(); logPending = 0; logScrolling = false; logScroll = 0;
            for (const std::string& t : v.log) log.push_back({ t, 0, 2, uint32_t(game.ticks) });
        }     // the Build List's items (the war map's or a battle's), if it's open
        // The war map as a save (0x41AD80), or nothing if it didn't come from one read exactly.
        // checked: for the checksum, without what's only this player's (the view's place, the selected sector and
        // view, the message list), which the two machines of a network match each have their own of
        std::optional<std::vector<uint8_t>> SaveData(bool checked = false) const;
        // (the network game, docs/NETWORK.md N0.5) the war map's state as a hash, alike on every machine in step:
        // the save's bytes, then what the save leaves out (routes on their way, the clock's running, the pods'
        // count, the game's random state)
        uint64_t Checksum() const;
        // (update 280, docs/NETWORK.md Phase 1) the players' orders as commands, as the battle map's
        void Issue(game::Command c);
        std::vector<game::Command> TakeIssued() { return std::exchange(issued, {}); }
        void SetLockstep(bool on) { lockstep = on; }
        void SetDue(std::vector<game::Command> c) { due = std::move(c); }
        // (update 282) a network match's research pick, as a command
        bool BoxShowing() const { return infoBox.has_value(); }  // (update 282: Enter is the box's then, not the chat's)
        bool HandsBusy() const { return !popup.empty() || dragging; }   // (update 307) a popup open or a drag under way
        // (update 285) a network match's question in the game's own box: its button accepts, Escape declines
        void ShowQuestion(std::string text);
        bool QuestionShowing() const { return infoBox && infoBox->question; }
        void CloseQuestion();
        std::optional<bool> TakeQuestionAnswer() { return std::exchange(questionAnswer, std::nullopt); }
        // (update 283) a paused match's look at a sector's battle map: the building orders made there, carried out
        // here on both machines, and the constructions this player placed, for the battle map they're on
        std::vector<BattleGroup> TakeVisitPlaced() { return std::exchange(visitPlaced, {}); }
        std::vector<int> TakeVisitKilled() { return std::exchange(visitKilled, {}); }   // (update 307) the cancelled
        void SetMatchPaused(bool on) { matchPaused = on; }
        void ClearBattleSector() { battleSector = 0; if (buildWindow && buildWindow->battle) buildWindow.reset(); }   // (and the battle's Build List, update 292)
        bool TakeVisitWanted() { return std::exchange(visitWanted, false); }
        // (update 283) the time switch turned off by what the player does (a press on the map, the popup, a box, the
        // research screen): in a network match only under the original's clock, where it's this player's own vote;
        // with the other options it would stop both players' clocks
        void SetMatchVotes(bool on) { matchVotes = on; }
        void AutoStop() { if (!match || matchVotes) SetTimeRunning(false); }
        void IssueResearch(int item) { Issue({ game::MapResearch, 0, {}, { item } }); }
        // (update 282) a paused match's tick: the commands carried out (a resume among them), nothing else moves
        void PausedUpdate();
        int BuildAction(int action, int ref, int value, bool fromBattle) override;
        void SetArrowTypes(std::map<int, ObjOjd::ArrowType> types) { arrowTypes = std::move(types); }
        // the [Event] options (the Critical event options menu): the setting's name and its default
        void SetEventOptions(std::function<bool(const char*, bool)> get) { eventOption = std::move(get); }
        // A sound's length in ticks (the victory's wait, 0x41F400)
        void SetSoundLength(std::function<int(int)> length) { soundLength = std::move(length); }
        void SetStickyPopup(bool on) { stickyPopup = on; }   // [Modern] "Sticky popup menus"
        // MODERN FIX, [Modern] "Upgraded buildings in battle" (on): a building upgraded in place fights as its new
        // level. The game upgrades the war map object alone and leaves its battle object the first level's
        // (docs/ODDITIES.md), though every level has its own parts, armour and guns. Off is the game's way.
        void SetUpgradedInBattle(bool on) { upgradedInBattle = on; }
        void SetArmour(const ObjOjd::ArmourModifiers& a) { armour = a; }
        // a battle unit's health (+0xC4) put back in its war map object as a battle leaves it
        void SetUnitHealth(int ref, int slot, int health);
        void SetUnitPlace(int ref, int slot, float x, float y);   // (update 302) where the battle left it
        // (round 628) where it was still going (its route's end, BattleGroup::goals), kept with the place it's for;
        // a place set again without one clears it
        void SetUnitGoal(int ref, int slot, float x, float y);
        void RetreatsGo(int sector, const std::vector<std::pair<int, int>>* retreated);   // (round 628) 0x4217E0
        void RemoveBattleUnits(const std::vector<std::pair<int, int>>& dead); // (object, slot) of each vehicle destroyed
        int battleDead[2] = { 0, 0 };    // vehicles destroyed in the battle just fought, the player's and the other side's
        void SetStatusStrip(bool on) { statusStrip = on; }   // [Modern] "War map status strip"
        void SetUnlimitedBuilding(bool on) { unlimitedBuilding = on; }   // [Modern] "Unlimited building"
        // (round 654) [Modern] "Losing the home ends the game": 1 (the original's) a side's home taken is the end; 0
        // the war goes on, and ends when a side holds no sector
        void SetHomeEndsGame(bool on) { homeEndsGame = on; }
        bool HomeEndsGame() const { return homeEndsGame; }
        void SetBuiltGroup(int n) { builtGroup = match ? 0 : std::clamp(n, 0, 256); }   // (round 406) [Modern] "Units to a built group"
        // MODERN (update 249, docs/MODERN.md "Bridges stay broken"): with [Modern] "Bridges stay broken" on, the
        // bridges destroyed in a sector's battles are kept (by their place on the battle map) until a construction
        // vehicle in the sector with nothing to build has rebuilt them, the lowest of its jobs. The original builds
        // every bridge again at each battle (they're the sector's scenery, dat\<sector>.nsb, which isn't saved).
        struct BrokenBridge { int x = 0, y = 0, hours = 0; };
        static constexpr int BridgeRebuildHours = 96;   // the Military Bridge's (type 444) 4 days; *provisional*
        void SetBridgesStayBroken(bool on) { bridgesStayBroken = on; }
        // MODERN (update 294, the owner; docs/MODERN.md "Building from the war map"): a construction vehicle's
        // buildings ordered from the war map's Build List, each put on its faction's first free preset site
        void SetWarMapBuilding(bool on) { warMapBuilding = on; }
        // (round 462, V034-PLAN.md 1.7k) [Editor] "Build lists in the editor": in the editor the game's own Build Lists
        // offer every type their builder makes (research, command posts and the sector's limits aside), and a
        // construction ordered from one stands finished at once, as the editor's vehicles are made at once
        void SetEditorBuildLists(bool on) { editorBuildLists = on; }
        // (round 514, V034-PLAN.md 2.21) [Editor] "Scenery in the Build Lists": a constructor's list in the battle map
        // editor ends with every type of the scenery (SceneryTypes), set down by the placement tool
        void SetSceneryInLists(bool on) { sceneryInLists = on; }
        // every type no side owns with something to draw (houses, lamps, trees, rocks, the pod, the original's unnamed
        // objects; not the bridges' ends), by the records' own order: category, then number
        const std::vector<int>& SceneryTypes() const;
        bool IsSceneryType(int type) const;
        // the same from any table (the [Mods] Buildable scenery menu's, with no war map)
        static std::vector<int> SceneryTypesIn(const std::map<int, ObjOjd::UnitData>& units, const Resources& res);
        static std::vector<int> MapOwnSceneryTypes(const std::map<int, ObjOjd::UnitData>& units, Resources& res);
        // (round 583, V034-PLAN.md 5.13) [Modern] "Build the map's own buildings": in a battle the player's constructors'
        // lists end with the scenery types (not the pod, not those [Mods] "Buildable scenery off" lists), set down by
        // the placement tool where a building could stand, as a recorded order (BattlePlaceScenery). Not in a network
        // match, not in the editor (which has its own, [Editor] "Scenery in the Build Lists")
        void SetBuildScenery(bool on, std::vector<int> off) { buildScenery = on; sceneryOff = std::move(off); }
        bool SceneryBuildable(int type) const;
        // the scenery the list shows: the editor's every type, play's the buildable ones
        bool SceneryListed(int type) const;
        void SetBuildListTips(int set) { buildListTips = set; }       // (round 474) 0 the name, 1 name and description, 2 description
        // (round 513, V034-PLAN.md 2.25) [Modern] "Both sides' Build Lists": the player's builders list the other side's
        // types of their kind too, 1 to be seen (greyed, never ordered), 2 to be ordered (no research or prerequisite of
        // their own side asked); 0 off, as the original. Never the computer's builders, never in a network match
        void SetBothSidesLists(int mode) { bothSidesLists = mode; }
        int BothSidesLists() const { return match ? 0 : bothSidesLists; }
        void SetOtherSideIcons(int set) { otherSideIcons = set; }     // (round 470) 0 grey, 1 coloured (leftovers filtered, round 472), 2 unfiltered
        bool EditorBuildLists() const { return editing && editorBuildLists; }
        bool BridgesStayBroken() const { return bridgesStayBroken; }
        // (round 581, V034-PLAN.md 5.13) [Modern] "Scenery stays destroyed": the scenery that falls in a sector's
        // battles (houses, farms, the key buildings, a wood's circle) is kept fallen, by its type and its place in the
        // sector's .nsb, in SaveGame\<save>.scenery beside the save ("sector type x y work" a line); with [Modern]
        // "Rebuild the sector's buildings" the holder's economy puts it back one at a time, SceneryRebuildHours each
        // at the speed the holder builds there (the sector's resource ratio, as Produce), a sector nobody holds not
        // at all. The original builds every piece again at each battle (dat\<sector>.nsb isn't saved).
        // (round 582) a negative type is a landed pod still standing there (-0xB3, its wreck and crater kept), which
        // only the Humans' economy clears, the same hours a piece
        struct FallenPiece { int type = 0, x = 0, y = 0; float work = 0; };
        static constexpr int SceneryRebuildHours = 48;    // *provisional*: two days a piece
        void SetSceneryStaysDestroyed(bool on) { sceneryStays = on; }
        void SetSceneryRebuilds(bool on) { sceneryRebuilds = on; }
        bool SceneryStaysDestroyed() const { return sceneryStays; }
        const std::vector<FallenPiece>& FallenScenery(int sector) const;
        void SetFallenScenery(int sector, const std::vector<std::array<int, 3>>& pieces);  // after a battle: all down now
        std::string FallenSceneryText() const;
        void ReadFallenScenery(const std::string& text);
        void RebuildScenery(int sector, int hours);
        // (round 608, the owner: "both bonuses as options") each sector's railway stations: the battle map's own
        // (station::SectorStationCount, set by the front end, none with the option off, a made land or a network
        // match) until a battle there with "Scenery stays destroyed" counts what stands at its end; kept beside the
        // save (SaveGame\<save>.stations, "sector stations pairs" a line). [Modern] "Station production": a sector held
        // by a Human side makes things faster by station::ProductionFactor; [Modern] "Reinforcements by rail": a
        // Human side's land unit goes from or to a sector it holds with a station faster (station::RailFactor a leg).
        void SetStationDefaults(std::vector<int> perSector) { stationDefaults = std::move(perSector); }
        void SetStationBonuses(bool production, bool rail) { stationProduction = production; stationRail = rail; }
        // (round 610, the owner: "restoring that unit now ... would make sense") [Modern] "Matter Transfer Station":
        // the Martian constructors (the Repair Facility's builders) offer it once its research (80 days, beside the
        // Repair Facility's page) is done; the player's own tree, both trees in a network match
        void SetMatterTransfer(bool on) { matterTransfer = on; }
        bool MatterTransfer() const { return matterTransfer; }
        bool MatterTransferBy(int type, int self, int ref) const;
        // (round 611, the owner: "the bonus that adds up to being quicker is general organisation and it improving the
        // economy works similarly, though it doesn't need 2") the station's two bonuses, each an option, off by
        // default: [Modern] "Matter transfer", the supply of every sector a side holds with a finished station pooled
        // among them whatever lies between (no Distance Crippler, joined or not); [Modern] "Organisation", a unit
        // of a Martian side going from one such sector to another takes half the time. One station a sector is
        // enough; no pairs
        void SetMatterBonuses(bool transfer, bool organisation) { matterPool = transfer; matterOrganise = organisation; }
        // the side (0 / 1) holding the sector with a finished Matter Transfer Station of a Martian side there, or -1
        int MatterHolder(int sector) const;
        static constexpr double OrganisationFactor = 2.0;
        station::Tally Stations(int sector) const;
        void SetStations(int sector, const station::Tally& t);
        std::string StationsText() const;
        void ReadStations(const std::string& text);
        double StationProductionFactor(int sector, bool players) const;
        bool RailServed(int sector, bool players) const;        // a station there, the side holding it, Human
        const std::vector<BrokenBridge>& BrokenBridges(int sector) const;
        // after a battle: the sector's bridges down now (those already down keep their hours)
        void SetBrokenBridges(int sector, const std::vector<std::pair<int, int>>& places);
        // kept beside the save (SaveGame\<save>.bridges), so the save stays the original's: one line a bridge,
        // "sector x y hours"
        std::string BrokenBridgesText() const;
        void ReadBrokenBridges(const std::string& text);
        void SetDeposits(std::map<int, std::array<int, 6>> d, float dropOff) { deposits = std::move(d); resourceDropOff = dropOff; }
        // (round 584, V034-PLAN.md 5.11) a sector's deposits as the editor changed them (the wheel over a sector in the
        // Resource views, F3-F5), kept beside the save (SaveGame\<save>.deposits, "sector d0 d1 d2 d3 d4 d5" a line), in
        // play too; a sector not changed has its land's from OBJ.ojd
        int Deposit(int sector, int kind) const;
        std::string DepositsText() const;
        void ReadDeposits(const std::string& text);
        bool DepositsEdited() const { return !depositEdits.empty(); }
        // Both sides' research (0x417CD0: the local player's first, dword_4E9B88, then the other side's, 4E9B8C),
        // read from the save when there is one (HRSH, MRSH), and the war map view's trigger update (0x418D17)
        void StartResearch(const ObjOjd::ResearchModifiers& modifiers);
        Research* LocalResearch() { return research[viewOther ? 1 : 0].get(); }
        // a side's research by the side, not the view (0 the players' side on every machine, update 310)
        Research* SideResearch(bool players) { return research[players ? 0 : 1].get(); }
        // (update 310, docs/SKIRMISH.md "The editor") a single-player game opened in the editor: both sides the
        // player's to order, one at a time (the side it shows, switched with H there); hotseat: the computer plays
        // neither, else it goes on playing its own side
        void SetEditor(bool on, bool hotseatOn)
        {
            if (match) return;
            editing = on;
            hotseat = hotseatOn;
            if (!on && viewOther) EditorSwitchSide();
            LayoutAll();        // (update 351: every side's counters shown in the editor, and hidden again after)
        }
        bool Editing() const { return editing; }
        // (round 595, TASKLIST B1) the battles' order (above DetectBattles): a sector's place (1 on, 0 not contested),
        // one place sooner, the whole list, and the setting
        bool Contested(int sector) const;
        std::vector<int> BattleOrder() const;
        int BattlePlace(int sector) const;
        void BattleSooner(int sector);
        void SetBattleOrder(bool on) { battleOrderOn = on; }
        // (round 596, TASKLIST H1) [Modern] "Health boxes a row" for the counters: 0 the original's one row of at most 8
        void SetHealthRow(int perRow) { healthRow = perRow; }
        int HealthRow() const { return healthRow; }
        // (round 459) the ids of the selected counters' first objects (a unit's group), for + and - in the editor
        std::vector<int> EditorSelectedIds() const
        {
            std::vector<int> ids;
            for (int k : selection)
                if (k >= 0 && size_t(k) < counters.size() && !counters[size_t(k)].refs.empty())
                    if (const int ref = counters[size_t(k)].refs.front(); ref >= 0 && size_t(ref) < table.size()) ids.push_back(table[size_t(ref)].Id());
            return ids;
        }
        // the counters whose first objects have these ids selected again (after an edit has loaded the game afresh)
        void EditorSelectIds(const std::vector<int>& ids)
        {
            selection.clear();
            for (size_t k = 0; k < counters.size(); k++)
                if (!counters[k].refs.empty())
                    if (const int ref = counters[k].refs.front(); ref >= 0 && size_t(ref) < table.size()
                        && std::find(ids.begin(), ids.end(), table[size_t(ref)].Id()) != ids.end()) selection.push_back(int(k));
        }
        // (round 387) [Modern] "Side swap": H switches the side in a single-player game, not only in the editor (the
        // computer goes on playing its own side, as in the editor without hotseat); never in a match
        // (round 464, V034-PLAN.md 1.7n) a travelling counter in the editors: arrive (1), called back (-1), moved along (0)
        void EditorTravel(int index, int how, float along = 0.0f);
        bool EditorWheel(int steps);    // the wheel over a travelling counter in the editors (true: taken)
        // (round 584) in the Resource views the wheel over a sector adds to or takes from its deposit of the view's
        // kind; the sector and kind changed last (for the editor's undo to gather a turn of the wheel into one)
        int depositWheelSector = 0, depositWheelKind = -1;
        bool depositsChanged = false;   // set by the wheel, taken by the front end to write the file
        // (round 479, V034-PLAN.md 1.7) units' counters dragged between sectors in the editors: Ctrl + the left button
        // on a counter picks it up (with the selection it's in), carried as a hologram, green where they can go and
        // red where not; let go on a sector they're there at once; the right button or Esc cancels; Ctrl+Z puts the
        // last move back (the editor's Undo, as every edit). A drop needs a sector, room for them (the game's own limit) and, for boats, the sea
        bool EditorMoveCounters(const std::vector<int>& which, int sector);
        bool CounterDropOk(const std::vector<int>& which, int sector) const;
        bool DraggingCounters() const { return !counterDrag.empty(); }
        std::vector<int> TakeEditorDrop() { return std::exchange(counterDropped, {}); }
        void EditorHoldBuilding(int type, bool players) { heldBuilding = editing && !match ? type : 0; heldPlayers = players; }
        int HeldBuilding() const { return heldBuilding; }
        bool HeldPlayers() const { return heldPlayers; }
        bool BuildingDropOk(int type, int sector) const;
        int EditorPlaceBuilding(int type, int sector, bool players);   // the counter made, -1 for none
        // (round 560, [Modern] "Side swap": 1 H switches only whose side you order, 2 the full swap: the computer takes
        // the side you left, with that faction's AI.ojd sites)
        void SetSideSwap(bool on, bool full = false)
        {
            sideSwap = on && !match; fullSwap = sideSwap && full;
            if (!sideSwap && !editing && viewOther) EditorSwitchSide();
            AiSetSide(fullSwap && viewOther && !editing);
        }
        bool SideSwap() const { return sideSwap; }
        bool FullSwap() const { return fullSwap; }
        bool AiPlaysPlayers() const { return aiPlaysPlayers; }
        // the computer player to the given side (true: the side 0 list); its sites that faction's, its plans begun again
        void AiSetSide(bool players)
        {
            if (players == aiPlaysPlayers) return;
            if (!aiPlaysPlayers) aiSitesOwn = aiSites;
            aiPlaysPlayers = players;
            if (players) aiSites = factionSites[PlayersHuman() ? 0 : 1];
            else aiSites = aiSitesOwn;
            if (aiSites.empty()) aiSites = factionSites[(players ? PlayersHuman() : OtherIsHuman()) ? 0 : 1];
            ai = AiState{};
        }
        // (update 352, the save editor) an object made as the game makes a new one (AddObject: its ids, a factory if its
        // type builds, full health), in the editor only; kind as a save list: 0 units, 2 constructions, 4 resources
        int EditorAdd(int type, int sector, bool players, int kind);
        // (round 395) the battle group of the object EditorAdd just made (it returns the counter: its last object)
        std::optional<BattleGroup> EditorGroup(int counter) const
        {
            if (counter < 0 || size_t(counter) >= counters.size() || counters[size_t(counter)].refs.empty()) return std::nullopt;
            return GroupOf(counters[size_t(counter)].refs.back(), 0);
        }
        bool Hotseat() const { return editing && hotseat; }
        bool ViewingOther() const { return viewOther; }
        void EditorSwitchSide()
        {
            if (match || (!editing && !sideSwap && !viewOther)) return;
            viewOther = !viewOther;
            localPlayer = viewOther ? 1 : 0;
            if (fullSwap && !editing) AiSetSide(viewOther);
            selection.clear();
            buildWindow.reset();
            LayoutAll();
            CentreOnSector(OwnHeartland());
        }
        Research* OtherResearch() { return research[viewOther ? 0 : 1].get(); }
        // (update 282) a network match: whose side this machine shows, and the host's faction
        // (the sectors' owners were made relative to this machine's faction as the map was built: made again by the
        // host's, the players' side, which both machines share)
        void SetMatchView(bool other, bool hostHuman)
        {
            if (hostHuman != PlayersHuman())
                for (int& o : owner) if (o == 0 || o == 1) o = 1 - o;
            viewOther = other; localPlayer = other ? 1 : 0; matchPlayersHuman = hostHuman; match = true;
            // (update 284) the joining player's view starts on their own home, not on the host's as the save has it
            if (other) { LayoutAll(); CentreOnSector(OwnHeartland()); }     // (laid out again for this side)
        }
        void CentreOnSector(int sector);
        void CentreOnMini(int x, int y);
        void ReleaseHolds();             // (round 635) a box coming up lets go of whatever the button held
        int OwnHeartland() const;     // the sector where most of this player's counters are
        bool InMatch() const { return match; }
        // [Tweak] "Distance Crippler VX" and "VY" (0.5) and "Resource Buffer" (30)
        void SetEconomy(float vx, float vy, float buffer) { crippleX = vx; crippleY = vy; resourceBuffer = buffer; }

        // The economy (0x41A760; docs/WARMAP.md "The economy"): each sector's figures for the six resource kinds
        // (0-2 Human, 3-5 Martian), at the sector record's +0x38 demand, +0x50 spread demand, +0x68 supply,
        // +0x80 spread supply and +0x98 ratio
        struct SectorEconomy { std::array<float, 6> demand{}, effDemand{}, supply{}, effSupply{}, ratio{}; };
        const SectorEconomy& Economy(int sector) const { return economy[size_t(sector)]; }
        float Efficiency(int sector) const { return efficiency[size_t(sector)]; }
        // the length (sectors, the start included) of the cached land path from one sector to another, 0 for none
        int SectorPathLength(int from, int to) const { return pathLength[size_t(from)][size_t(to)]; }

    private:
        void CentreOn(int mapX, int mapY);
        // 0x41E000 with its glide: a Zoomer (0x446690 / 0x446850) from the view's place to the one centred there,
        // gaining "Warmap Zoomer Speed" each update for half the way and losing it for the rest
        void GlideTo(int mapX, int mapY);
        void ZoomTick();
        struct Zoomer { bool active = false; float x = 0, y = 0, dx = 0, dy = 0, half = 0, step = 0; };
        Zoomer zoomer;
        float zoomerSpeed = 1.5f;
        void Clamp();
        Rect MiniMapRect() const;
        int ViewW() const;
        int ViewH() const;
        int viewW = 640, viewH = 480;   // (round 631) the map's view, in the map's pixels: the picture's size unless zoomed
        int pictureW = 640, pictureH = 480;
        mutable std::vector<uint32_t> landPixels;   // (round 631) the zoomed view before it's scaled to the picture
        // MODERN (the HUD scale): the space the panels are laid out in; the view's size unless the scale is set.
        // The mouse is kept in the panels' space; MapX / MapY turn it into the view's pixels for what is on the map.
        int hudW = 640, hudH = 480;
        int HudX(int px) const { return px < 0 ? px : int(int64_t(px) * hudW / viewW); }
        int HudY(int py) const { return py < 0 ? py : int(int64_t(py) * hudH / viewH); }
        int MapX(int hx) const { return hx < 0 ? hx : int(int64_t(hx) * viewW / hudW); }
        int MapY(int hy) const { return hy < 0 ? hy : int(int64_t(hy) * viewH / hudH); }
        void DrawMap(Canvas& canvas) const;
        void DrawMovingWeather(uint32_t* out, int pitch, const IndexedImage* sectors, int dx, int dy, int sx, int sy, int w, int h) const;    // (round 533)
        void DrawPanels(Canvas& canvas) const;
        mutable std::vector<uint32_t> panelUnder, panelOver;
        int MapW() const;
        int MapH() const;

        MenuColours colours;
        SaveInfo game;
        const IndexedImage* map = nullptr;
        const IndexedImage* sectorMap = nullptr;
        int resGeneration = 0;                          // Resources::Generation when they were got
        std::array<int, 256> levels{};   // shade level for each sector map value (0x49BE70: 11 for all)
        int cameraX = 0, cameraY = 0;    // the view's top-left on the map
        int mouseX = -1, mouseY = -1;
        int hovered = 0, selected = 0;
        int scrollStep = 40;             // [Screen] "Scroll Speed": the edge scroll moves (mouse - centre) / ((W / 2) / it)
        bool dragging = false;           // the mini-map
        bool draggingSpeed = false;      // the speed slider, held
        void SetSpeedFromX(int x);
        int gameFrequency = 30;          // (round 631) [Main] "Game Frequency", the updates a second
        int speed = 0;                   // index into warmap::Speeds (the calendar's +0x24; 0 when it's made)
        // Time running (world +0x64, 0x41A6C0): on, it's the player's action 0xA and the opponent's 0xC; off, 0xB
        // and 0xD. Each on adds one to world +0x68 (0x8050 / 0x8054), each off takes one away and stops the
        // clock (0x8051 / 0x8055 -> speed 0); while it's exactly 1 (one side waiting for the other) the calendar
        // flashes (the clock document's +0x38)
        bool timeRunning = false;
        int timeVotes = 0;
        bool calendarWaiting = false;
        // (update 280, docs/NETWORK.md Phase 1) the local player's switch, as a command (the original's 0x41A6C0
        // records action 0xA / 0xB); ApplyTime carries a player's out: each player has a vote, time runs with both,
        // and in single player the computer answers the same (0x442A80)
        void SetTimeRunning(bool on);
        void ApplyTime(int player, bool on);
        bool timeOn[2] = { false, false };
        bool requestedTime = false;      // what the local player last asked for
        int localPlayer = 0;             // the local player's side in the commands (0 the host's, 1 the other)
        bool viewOther = false;
        bool editing = false, hotseat = true;   // (update 310) the editor
        bool sideSwap = false;                  // (round 387)
        bool fullSwap = false;                  // (round 560) the computer plays the side left
        bool aiPlaysPlayers = false;            // (round 560) the computer player's side: true the side 0 list
        std::map<int, std::vector<AiSite>> aiSitesOwn;  // the computer's own side's sites, kept through a swap
        int AiOwner() const { return aiPlaysPlayers ? 0 : 1; }
        int AiFoe() const { return aiPlaysPlayers ? 1 : 0; }
        bool match = false;              // a network match: both sides players, no computer player
        bool matchPaused = false;        // (update 283) paused: "View map" offered
        bool visitWanted = false;
        bool matchVotes = false;
        std::optional<bool> questionAnswer;
        std::vector<BattleGroup> visitPlaced;
        std::vector<int> visitKilled;
        std::optional<bool> matchPlayersHuman;
        int requestedSpeed = 0;
        void RequestSpeed(int index, bool run = false);
        void SetSpeed(int index);        // 0x41F640
        bool SpeedChangeAllowed() const; // 0x41AEA0
        std::vector<game::Command> issued, due;
        bool lockstep = false;
        void Apply(const game::Command& c);
        int forcedHours = 0;             // the calendar's +0x30: hours to go on by, one a tick
        int hoursPassed = 0;             // whole hours the last tick went over (0x802D's count)
        void Hourly(int hours);          // the world's 0x802D
        // Martian pods (0x41A330): world +0x48 hours since the last, +0x4C how many have come
        int podHours = 0, pods = 0;
        int podInterval = 24;            // [Tweak] "Pod Interval (hours)"
        int podCount = 8;                // [Tweak] "Pods" (the original's 8, fixed in its code)
        PodChoice podChoice;             // [Tweak] "Pod sector", "Pod load", "Pod units" (round 475)
        int podRequests = 0, podRequestHours = 72;   // (round 476)
        bool matterTransfer = false;                   // (round 610)
        bool matterPool = false, matterOrganise = false;   // (round 611)
        int podResearchHours = 240;                  // (round 477) [Tweak] "Pod research hours"
        int podPickRef = -1;             // (round 476) the factory whose pod waits for its sector to be picked
        void LandPod(int sector, const std::vector<int>& load, bool requested);
        bool RequestPod(int ref, int sector);
        void DropPod(int hours);
        int alertCount[3] = {}, warningCount[3] = {}; // 0x4E9BA0 / 0x4E9BB0
        void ResourceWarnings();
        std::array<bool, warmap::SectorCapacity + 1> podFlag{}; // a sector's +0x64: a pod landed among the Humans
        std::array<bool, warmap::SectorCapacity + 1> battle{};  // a sector's +0x124: a battle there
        int AddUnit(int type, int sector, bool players); // the new counter, or -1
        int AddCounter(int type, int sector, bool players, int ref, int kind = 0); // kind 0 units, 1 constructions, 2 resources
        int AddObject(int type, int sector, bool players, int kind, int vehicles = 0); // kind as a save list: 0, 2 or 4; vehicles 0: the type's own
        // the save it came from, and its objects (counters hold indices into it)
        std::optional<SaveFile> save;
        // MODERN (docs/MODERN.md "The civil wars"): the kind of campaign, from the save. The other side is the other
        // faction in the regular game and the player's own in a civil war: everything that wants the other side's
        // faction (its research tree, command building, resource kinds, rules) asks OtherIsHuman().
        Campaign campaign = Campaign::Regular;
        uint32_t campaignFlags = 0;     // (update 246: a custom campaign's, core/Campaign.h)
    public:
        Campaign CampaignKind() const { return campaign; }
        uint32_t CampaignFlagsWord() const { return campaignFlags; }
        bool OtherIsHuman() const { return OtherHuman(campaign, PlayersHuman()); }
        // (update 282, docs/NETWORK.md) the faction of the side whose lists come first (`players`): the local one, and
        // in a network match the host's on both machines; the rules ask this, the panels and sprites res.Human()
        bool PlayersHuman() const { return matchPlayersHuman ? *matchPlayersHuman : res.Human(); }
        // (update 289) the sectors' owner codes are by the players' side (0 theirs, 1 the other's, 2 no one's): the
        // screen's own side's code (1 on the joining player's machine in a network match), and a counter's side's.
        // In single player both are 0, the player's.
        int MineOwner() const { return viewOther ? 1 : 0; }
        bool Mine(int s) const { return s >= 1 && s <= warmap::Count() && owner[size_t(s)] == MineOwner(); }
        bool Theirs(int s) const { return s >= 1 && s <= warmap::Count() && owner[size_t(s)] == 1 - MineOwner(); }
        static int SideOwner(bool players) { return players ? 0 : 1; }
        // what's shown and picked: the local player's (in a match on the other player's machine, not `players`)
        bool Own(bool players) const { return players != viewOther; }
        // The economy's six resource kinds per sector are its stock slots: in the game 0-2 the Humans' and 3-5 the
        // Martians'. SlotBase is where a side's three are (the player's side: players true): its faction's in the
        // regular game; in a civil war the player keeps its faction's and the other side has the other three.
        // FactionBase is the side's faction's (the facility types, the deposits, the names), and FactionKind turns
        // a slot into its faction's kind. In the regular game the two are always the same.
        int SlotBase(bool players) const
        {
            const int mine = PlayersHuman() ? 0 : 3;     // (the simulation's faction: the host's in a match)
            return players ? mine : 3 - mine;
        }
        int FactionBase(bool players) const { return (players ? PlayersHuman() : OtherIsHuman()) ? 0 : 3; }
        int FactionKind(int slot) const
        {
            const bool players = slot / 3 == SlotBase(true) / 3;
            return FactionBase(players) + slot % 3;
        }
        // the two sides' homes: in the game the Humans' London (30) and the Martians' Grampians (3); in a civil war
        // the player's is the other way round (core/CivilWar.h: Humans from the Grampians, Martians from London)
        // (round 369) a Multiverse earth's homes are its own (warmap::Geo: the original's 30 and 3)
        int PlayerHome() const { return IsCivilWar(campaign) ? CivilWarPlayerHome(campaign, campaignFlags) : PlayersHuman() ? warmap::Geo().humanHome : warmap::Geo().martianHome; }
        int OtherHome() const { const int h = warmap::Geo().humanHome, m = warmap::Geo().martianHome; return PlayerHome() == h ? m : h; }
        // a battle won by owner code winner (0 or 1) at sector s ends the campaign: a side taking the other's home.
        // Owner code 0's home is London in the game and the Grampians in a civil war.
        // (round 511, V034-PLAN.md 2.17) the homes are the earth's (warmap::Geo: 30 and 3 on the original's, or where a
        // skirmish's homes= moved them; a made earth's own)
        bool EndsCampaign(int s, int winner) const
        {
            if (!homeEndsGame) return false;    // (round 654: then by HoldsNothing, once the sector's settled)
            const int home0 = IsCivilWar(campaign) ? 3 : warmap::Geo().humanHome, home1 = IsCivilWar(campaign) ? 30 : warmap::Geo().martianHome;
            return (winner == 0 && s == home1) || (winner == 1 && s == home0);
        }
        // The research and build times' modifiers (ObjOjd::ResearchHours / BuildHours) are a type's faction's
        // "Friend" or "Enemy" by the side played. In a civil war the other side's types are the player's faction, so
        // they are given the playingHuman that makes them the "Enemy" ones: the other faction's. (Armour, worked
        // out per type, stays the player's "Friend" for both sides: docs/MODERN.md "The civil wars".)
        bool ModifierHuman(bool players) const { return players || !IsCivilWar(campaign) ? PlayersHuman() : !PlayersHuman(); }
        bool RefPlayers(int ref) const;
        // the computer player's command building: a Communications Centre (0x78) or a Command Post (0x3A)
        int AiPost() const { return OtherIsHuman() ? 0x3A : 0x78; }
    private:
        std::array<DamageLayer, warmap::SectorCapacity + 1> damage{};
        bool resourceCheat = false;     // byte_58913C: every product of supply ratios taken as 1 (0x41AA16, 0x45F82F, 0x460717)
        std::vector<SaveObject> table;
        std::vector<int> destroyed;      // refs into the table of objects gone from the map (not written back)
        // Repair (0x4297C0 / 0x429B80; docs/WARMAP.md "Repair"): a repairer's target (+0x50, one battle unit of an
        // object of its side in its sector) and the hours it has put in (+0x64); the units being repaired (+0xB8
        // bit 12 of each, 0x429940)
        struct Repair { int target = -1, unit = -1, hours = 0; };
        std::map<int, Repair> repairs;                  // by the repairer's ref
        std::set<std::pair<int, int>> repairing;        // (the object's ref, which of its battle units)
        ObjOjd::ArmourModifiers armour;
        int UnitMaxHealth(int type, bool players = true) const; // 0x47DA20, from the side's table (Units)
        static bool Repairer(int type) { return type == 30 || type == 31 || type == 60 || type == 121; }
        bool MostDamaged(int sector, bool players, int kind, int& ref, int& unit) const;   // 0x422AB0
        void PickRepair(int ref);                       // 0x4297C0
        void RepairStep(int ref, int hours);            // 0x429B80
        bool BeingRepaired(int ref) const;              // 0x4299C0
        std::map<int, ObjOjd::UnitData> unitData;
        // MODERN (docs/MODERN.md "The civil wars"): the other side's copy (ObjOjd::OtherSideUnits)
        std::map<int, ObjOjd::UnitData> otherUnitData;
        // The factories (WBuildList, docs/WARMAP.md "Production"): each object's that has one, by its place in the
        // table, as read from (and written back into) the end of its saved bytes
        std::map<int, ObjectTail> factories;
        ObjOjd::ManufactureModifiers manufacture;
        void ReadFactories();
        void Produce(int ref, int hours);        // 0x45FC90, the factory's 0x802D
        bool PopEntry(int ref, ObjectTail& f);    // 0x45FF00
        bool HasRoomFor(int type, int sector, bool players = true) const; // 0x43AC10
        int CounterOf(int ref) const;
        void StartConstruction(int ref, float hours);   // 0x80AE
        void ConstructionProgress(int ref, float hours);// 0x80AD
        void FinishConstruction(int ref);               // 0x80AC (0x42A980)
        bool AddType(int ref, int type);
        void BuildAtOnce(int ref);      // (round 373) the editor's: a factory's vehicles made at once                // 0x4603B0
        bool OrderConstruction(int ref, int type, int* made = nullptr); // 0x460240 (made: the construction's ref)
        void SetBusy(int ref, bool on);                 // 0x45FE60
        void RemoveEntry(int ref, int index);           // 0x460080
        void PromoteEntry(int ref, int index);          // 0x4605A0
        int SlotClicked(int ref, int index, bool battle); // 0x4625B0: the construction cancelled (battle: for the battle to kill; else taken out here)
        // fromBattle: as the battle's Build List has it, whichever window is open (update 280: a placement's command)
        bool ItemEnabled(int ref, int type, bool* battleMapOnly = nullptr, bool fromBattle = false) const; // 0x462DC0
        void AddOtherSidesTypes(int self, std::vector<int>& out) const;
        void SaveFactory(int ref);
        void RemoveObject(int counter, int ref);        // one object taken off the map
        // The Build List window (warmap/BuildWindow.cpp): the object it's for, the list's and queue's scroll
        // positions (+0x234, +0xA4), what the mouse is on and what it went down on
        // battle: opened from the battle map (the factory's +0x20 clear, 0x47DFA3), else the war map's (+0x20 set)
        struct BuildWindowState { int ref = -1; int scroll = 0, queueScroll = 0, hover = -1, pressed = -1; bool battle = false; int height = 480; };
        std::optional<BuildWindowState> buildWindow;
        int popupObject = -1;                           // the object whose items the popup has
        int popupCounter = -1;                          // its counter (for Retreat)
        // The information page (0x440300 / 0x4403A0, the window "InfoPage" 0x4A3E60; as the battle map's): the
        // popup's Information item (0x808C) of an object whose type has a page (+0x18), and the box it opens
        struct InfoPage { std::string text; int x = 0, y = 0; int textId = 0, speechIn = 15; };
        std::optional<InfoPage> infoPage;
        bool upgradedInBattle = true;
        int FightType(const SaveObject& o) const;       // the type its battle objects fight as
        float FightHealthScale(const SaveObject& o) const;  // full health as it fights over full health as saved
        bool anySector = false, noBoxes = false;
        int resStackX = 4, resStackY = 16, infoPageLevel = 15, boxDetailLevel = 21, boxCommandLevel = 22;
        int infoSpeechStart = 0;        // a sound for the front end to start and keep (the page's speech)
        bool infoSpeechFade = false;    // the page has gone: its speech fades over 30
        void CloseInfoPage();
        int popupInfoText = 0, popupInfoX = 0, popupInfoY = 0;
        void DrawInfoPage(Canvas& canvas) const;
        // The computer player (warmap/WarMapAi.cpp): its phase (+0x43C), its units in the order they move
        // (dword_546230, the cursor +0x440 and count +0x444), its clock (+0x448), its research (+0x454) and the
        // strength gathered (+0x460)
        struct AiState { int phase = 0; size_t cursor = 0; std::vector<int> groups; float clock = 0, total = 0; int researchItem = -1; } ai;
        AiTweaks aiTweaks;
        std::map<int, int> aiWeights;                   // word_518B10
        std::array<int, warmap::SectorCapacity + 1> aiCooldown{}; // each sector's +0x68: days before it's invaded again
        std::array<int, warmap::SectorCapacity + 1> sectorHours{}; // +0x6C: hours towards the next day
        float ObjectStrength(int counter) const;
        int ResolveWinner(int sector, const int men[2], int holder) const;  // (round 634) an unfought battle's winner, by strength        // 0x441E70
        int AiClass(int type) const;                    // 0x441EB0
        void AiApplyUpgrade(int type);                  // 0x442D80
        std::vector<int> SectorObjects(int sector, bool players, int kind) const;
        std::vector<int> AiNeighbours(int sector, int which) const; // 0 all, 1 the AI's, 2 the other side's
        bool AiCanEnter(int sector, int type) const;    // 0x4419E0
        float AiForce(int sector, int into) const;      // 0x441F00
        float AiEnemyForce(int sector) const;           // 0x442080
        void AiMove(int counter, int sector);           // 0xAD
        void AiTurn(int hours);                         // 0x442EC0
        bool AiGather();                                // 0x443030
        bool AiMoveGroup(int counter);                  // 0x443340
        void AiInvade();                                // 0x444690
        void AiLaunch(int target, float need);          // 0x444990
        void AiProduce();                               // 0x444C10
        // the building phases (the per-sector records at 0x545BB0, the candidates at 0x545EB0 and priorities at
        // 0x5460B8)
        struct AiSector
        {
            int factories = 0;                          // +0x00
            int constructors = 0;                       // +0x04: constructors there or on their way
            std::array<float, 3> use{};                 // +0x08-0x10: the network's idle factories' work use
            bool idleFactory = false, resfacBuilding = false, factoryBuilding = false, needsPost = false; // +0x14-0x17
        };
        struct AiCandidate { float score; int sector; int k; };
        std::array<AiSector, warmap::SectorCapacity + 1> aiSectors{};
        std::array<std::array<float, 3>, warmap::SectorCapacity + 1> aiPriority{};
        std::vector<AiCandidate> aiResource, aiFront;
        std::map<int, std::vector<AiSite>> aiSites;     // by sector
        const std::vector<AiSite>& AiSites(int sector) const;
        int AiSiteObject(int sector, const AiSite& site, int except = -1) const; // 0x440F80
        bool AiFinished(int ref) const;                 // 0x42AA70
        bool AiCanBuildHere(int type, int sector) const;// 0x4423D0
        bool AiCanBuild(int type, int building) const;  // 0x442460
        int AiFirstBuildableSite(int sector, int cls) const; // 0x441310
        const AiSite* AiFreeSite(int sector, int type) const; // 0x4411B0 / 0x441290
        float AiEfficiency(int type, int sector) const; // 0x4607C0
        double AiEfficiencyExact(int type, int sector) const;
        int BaseTypeOf(int type) const { auto u = unitData.find(type); return u == unitData.end() || !u->second.baseType ? type : u->second.baseType; }
        bool AiReachable(int from, int to) const;
        void AiSendToBuild(int counter, int sector, int type); // 0x444510
        void AiPlaceAtSite(int ref);                    // 0x441420
        void AiCheckStacked(int sector) const;          // (round 359) two constructions on one point, logged
        bool AiEconomy();                               // 0x443610
        bool AiBuilder();                               // 0x443CA0
        bool AiFrontline();                             // 0x4440B0
        bool AiDefender();                              // 0x4443D0
        int buildLeft = 0, buildTop = 70;               // [BuildList] "Left" (0) and "Top" (70) (0x460A80 / 0x460AC0)
        struct BuildLayout
        {
            Rect list, listUp, listDown, queue, queueUp, queueDown;
            std::vector<std::pair<int, Rect>> items;    // type, place
            std::vector<std::pair<int, Rect>> slots;    // queue index (-1 empty), place
            std::pair<int, int> ttc{};
        };
        BuildLayout BuildWindowLayout() const;
        void OpenBuildWindow(int ref);
        void DrawBuildWindow(Canvas& canvas) const;
        Rect PromoteRect(const Rect& slot) const;
        int BuildWindowHit(int x, int y) const;
        bool BuildWindowClick(int x, int y, bool down)
        {
            const Click c = BuildWindowAct(x, y, down);
            if (c.action) Issue({ game::MapBuild, 0, {}, { c.action, c.actionRef, c.actionValue } });
            return c.taken;
        }
        Click BuildWindowAct(int x, int y, bool down);
        BattleGroup GroupOf(int ref, int previous) const;     // one object's battle group (BattleGroups)
        std::string BuildWindowTip(int hit) const;
        void CancelAll(int ref);                  // 0x460140, BuildList::CancelAll
        std::vector<int> BuilderLost(int ref) override;
        void SectorDecided(bool playersHold) override;      // (round 618)
        int decidedSector = 0, decidedFrom = -1;            // (round 637) the sector decided on the battle map, its holder before
        bool Working(int ref) const;              // 0x42A410: its factory has something queued
        std::vector<int> BuildOptions(int ref) const; // 0x45F970
        int RefOfId(uint32_t id) const;
        float ClockTick();
        void MoveRoutes(int hours);      // the routes' 0x802D (0x425080)
        void Arrive(int index, int sector, int previous, bool announce = true);
        void Retreat(int index);                        // 0x80A9 (0x428E66, 0x424F50)
        int RetreatTo(int index) const;             // 0x4249B0
        void ArriveTogether();           // 0x41FCF0
        // who holds each sector: 0 the side being played, 1 the other side, 2 no one
        std::array<int, warmap::SectorCapacity + 1> owner{};
        int viewMode = 1;                // 1 units, 2 constructions, 3 resources (0x419810, the WWarMapWorld's +0x70)
        // (round 585, V034-PLAN.md 5.11) the free function keys: F6 the Holdings view (each sector shaded by who holds
        // it, over whichever view's counters), F7 the tally (each side's sectors, units, buildings and output an hour);
        // neither is kept in the save, which stays the original's
        bool holdingsView = false, tallyShown = false;
        void DrawTally(Canvas& canvas) const;
        int rightDownAt = -1;            // the update the right button went down on (in viewTicks)
        int viewTicks = 0;               // (update 283) updates, counted whether the game moves or not
        void Tick(bool paused);
        void ViewTick();
        int quickCancelTimeout = 5;      // [Tweak] "Quick Cancel Timeout"
        double movingWeather = 0;        // (round 533) the drifting cloud's strength, 0 none
        uint32_t movingWeatherSeed = 0;
        uint32_t weatherFrame = 0;       // updates since the map was opened, for the drift
        mutable std::vector<uint8_t> weatherTexture;    // 256 x 256 cloud that tiles, made when first drawn
        int hotButton = -1;              // the panel button under the mouse (3: the Research button)
        bool researchHeld = false;       // the Research button, pressed
        int resourceKind = 0;            // the Resource view's kind, 0-2 (dword_4E9F40; F3-F5 or Space)
        // (round 628) the battle units still going as a battle map was left: by object and slot, the route's end and
        // the place it was set with (a goal is used only while the unit's place is still that one: a unit moved,
        // removed or taken to another object since loses it). For the session only, as the game's +0xF4 / +0xF8.
        struct UnitGoal { float x, y, placeX, placeY; };
        std::map<int, std::map<int, UnitGoal>> unitGoals;
        int barHeld = -1;                // (round 628) the Resource view's bar the left button went down on (ResourceBarAt), or -1
        bool panelShown = true;          // the mini-map and its frame (Tab, 0x41A450)

        struct PanelLayout { Rect frame, mini, buttons[3], research; };
        PanelLayout Panel() const;

        // The player's selection (the player object's +0x430, filled by its commands 4 clear, 5 select, 6 drop),
        // the cursor mode (0x4EA43C: 0 normal, 1 after a rubber band, 2 a move ready), the rubber band (tracker
        // 0x4E9EE0) and a counter pressed (it takes the mouse, 0x42E9B0), and the route preview for the sector
        // under the mouse (world +0x8C, 0x41D590 -> 0x419520): a route for each group of selected units
        std::vector<int> selection;
        bool Selected(int counter) const;
        int cursorMode = 0;
        bool leftHeld = false, rubberBand = false;
        int dragX = 0, dragY = 0;        // where the button went down (on the screen)
        int highlighted = 0;             // world +0x114: counters in the band
        int pressedCounter = -1;
        int previewSector = -1;
        void BuildPreview(int sector);
        void ClearSelection() { selection.clear(); previewSector = -1; }
        void UpdateBand();
        // The "Warmap menu" (WPopupMenu 0x432C60, opened by 0x41D120 when the right button is held): a column of
        // icon buttons (WHotButton 0x434300), one row a command
        // an item: its command and parameter, icon and tool tip (text id, or label when set)
        struct PopupItem { int command, icon, text; Rect rect; int param = 0; std::string label; int row = 0, col = 0; };
        std::vector<PopupItem> popup;
        int popupHover = -1;
        int popupOpenRow = -1;      // the row opened out (0x433330 with the hovered item's command)
        bool PopupShown(size_t i) const { return popup[i].col == 0 || popup[i].row == popupOpenRow; }
        void OpenWarmapMenu(int x, int y);
        void ClosePopup(bool escape);
        void ActivatePopupItem(size_t index);
        int PopupItemAt(int x, int y) const;
        void PopupCommand(int command, int param);
        int clunWidth = 4, clunSpacing = 4;
        float cluntingSpeed = 7.0f;      // [Tweak] "Clunting Speed" (0x428B70, default 7): the slide to a route's start (0x428020)
        std::string message;             // the engine's own note (a refused route), shown in the status strip
        // The message list (PopupMessageController 0x420A30 at 0x28, 4; lines added by 0x4191A0 -> 0x420DA0):
        // at most 10 (0x4BA4FC, the oldest goes), each a "Message Item" (0x428810, font 0x72) shown for 5 x 30
        // updates (0x4BA4F8 x "Game Frequency"), drawn top down 16 pixels apart (0x4BA500, 0x420C10).
        // state: 0 live, 1 run out (scrolling away), 2 gone (kept for the history)
        struct LogLine { std::string text; int life = 0; int state = 0; uint32_t hour = 0; };
        static constexpr int LogLife = 5 * 30; // 0x4BA4F8 x "Game Frequency"
        std::vector<LogLine> log;
        int logScroll = 0;               // +0x1C: 0 to -16
        bool logScrolling = false;       // +0x20
        int logPending = 0;              // +0x38: lines run out and still to scroll away
        bool historyOpen = false;        // the world's +0x6C
        void Log(std::string text);
        void AgeLog();
        static void SetLife(LogLine& line, int life);
        void ToggleHistory();
        void ReshowLastMessages();
        int animation = 0;               // ticks
        int pulse = 0;                   // the view's own draw counter (+0x8C), which the battle pulse goes by
        // The calendar's moving parts (Calendar View 0x426C10): each wheel's frame and the frame it's heading for
        // (0x427500 sets the targets, 0x427710 turns the wheels, both every update)
        struct CalendarWheels
        {
            int digit[6] = {}, digitTarget[6] = {};  // +0xD4 / +0xEC: frames, 5 a digit
            int ampm = 0, ampmTarget = 0;             // +0x9C / +0xA0 (Human)
            int month = 0, monthTarget = 0;           // +0xA8 / +0xAC (Human)
            int face = 0, faceTarget = 0;             // +0x90 / +0x94 (Human: 8 frames an hour over 12 hours)
            int globe = 0;                            // the Martian globe: the hour of the day
            int cycle = 0;                            // +0xB8: the pendulum (Human, 0-29) or the goo (Martian, 0-99)
            bool started = false;
        } wheels;
        void TurnCalendar();
        Rect CalendarRect() const;
        Rect SpeedRect() const;
        void DrawCalendar(Canvas& canvas) const;
        int CounterAt(int screenX, int screenY) const;
        int ResourceBarAt(int hudX, int hudY) const;     // (round 628) the Resource view's bar there (TipOwner's 20000 + ...), or -1
        int lastPressCounter = -1, lastPressAt = 0;     // (round 464) the editor's double click on a travelling counter
        std::vector<int> counterDrag;                    // (round 479) the counters carried in the editor
        std::vector<int> counterDropped;                 // and those set down, for the front end's EditMoveCommand
        int heldBuilding = 0;                            // (round 481) the building held to drop on a sector (0 none)
        bool heldPlayers = true;
        void DrawCounterDrag(Canvas& canvas) const;
        static constexpr int DoubleClickTicks = 12;
        bool HasCommandPost(int sector) const;
        // [Tweak] "Max units in sector" (0x42AAF0, default 15) and "Max boats in sector" (0x42AB30, default 5)
        int maxUnits = 15, maxBoats = 5;
        warmap::CarryRules carrying;
        int carryResearchHours = 48;                 // (round 576) [Tweak] "Carrying research hours", a grade's (x its grade)
        std::map<int, ObjOjd::ArrowType> arrowTypes; // OBJ.ojd record 14
        std::map<int, std::array<int, 6>> deposits;  // each sector's deposit of each resource kind (OBJ.ojd record 8)
        std::map<int, std::array<int, 6>> depositEdits;  // (round 584) a sector's own, as the editor set them
        float resourceDropOff = 3.0f;                 // [Tweak] "Resource Drop Off Rate" (0x423F40)
        float ResourceGain(int sector, int kind) const;
        float crippleX = 0.5f, crippleY = 0.5f, resourceBuffer = 30.0f;
        std::array<SectorEconomy, warmap::SectorCapacity + 1> economy{};
        std::array<float, warmap::SectorCapacity + 1> efficiency{}; // table 1 (0x4E9930): the Construction view
        float efficiencyMin = 0, efficiencyMax = 0;               // 0x4E99A8 / 0x4E99AC
        bool economyStarted = false;
        void EconomyPhase(int phase);
        float FacilityOutput(int sector, int kind) const;
        // the sectors' cached paths (each sector's +0xA0, WSectorPath 0x4A39E0, rebuilt on 0xB7), and what they
        // were built from: each sector's owner and whether it has its command building
        std::array<std::array<int, warmap::SectorCapacity + 1>, warmap::SectorCapacity + 1> pathLength{};
        std::array<int, warmap::SectorCapacity + 1> pathsBuiltFrom{};
        bool pathsBuilt = false;
        void BuildSectorPaths();
        void ShadeSectors();
        void PulseBattles();
        // the types of the finished constructions in a sector (both sides'), from the live counters
        std::vector<int> Finished(int sector) const;
        void DrawResourceWidgets(Canvas& canvas) const;   // the Resource view's bars and facility rows (0x41C2E0 mode 3)
        // The counter placement ("clunting", 0x420160 at world +0x74): each sector's grid of cells (0x428110), cells
        // `size` pixels square over the sector's bounds rounded out, a cell usable when CHI.SPR (GType 0x84) has the
        // sector's number at its corner; 1 usable, 0x81 taken. A search keeps its place in the spiral (`index`).
        struct CellGrid { int size = 0, left = 0, top = 0, w = 0, h = 0, index = 0; std::vector<uint8_t> cells; };
        std::array<CellGrid, warmap::SectorCapacity + 1> grids;
        int clunRes = 36, clunAdj = 4;   // [Tweak] "WM clunting res" (0x4EA0D4) / "WM clunting adj" (0x4EA0EC)
        std::vector<int> placed;         // the counters placed, in order (+0x8)
        void BuildGrid(int sector, int size);
        bool FindCell(int sector, int& x, int& y, int& cell);
        void PlaceCounter(int index);    // 0x4205F0
        void FreeCounter(int index);     // its cell given back (0x4208B0 / 0x420930)
        void RefreshSector(int sector);  // 0x43CB60
        void LayoutAll();                // a view change: 0x4204A0, then 0x43CB20 for every sector
        void SetView(int mode);
        void MakeCounterView(int index, int objects); // 0x429F20 -> 0x42B2F0: a rand() & 7 for each
        void MakeViews();                // 0x41C2E0 -> 0x43CBB0: the view's counters made, sector by sector

        // The war map's events (0x41E5B0, the table at 0x4BA0E8: handler, "is it critical" test, name). A
        // critical event while a box is up waits in a queue (0x4EA064) and comes when the box goes (0x41E730);
        // otherwise its handler runs, opening a box if its [Event] option is on.
        enum Event { BattleInSector = 0, ConstructionCompleted, UnitCompleted, ArrivedInSector, ResearchCompleted,
                     ResearchAvailable, ResearchAlert, ConstructorOnline, FacilityOnline, ConstructorIdle, FacilityIdle,
                     TravelInterrupted, PodLanded, ResourceWarning, ResourceAlert, CommandCentreBuilt,
                     EnteringNeutralSector, UndefendedSectorLost, EndGameWon, EndGameLost,
                     // (round 582, V034-PLAN.md 5.13: the hooks' scenery events) the engine's own, after the original's
                     SceneryFell, SceneryRebuilt, PodCleared };
        // param: a sector, a counter (the object's), or as each event takes it; text: the research events' name
        void RaiseEvent(int event, int param, std::string text = {});
        // (round 654) the war's end, at once: what waited in the queue (a battle's box above all) never comes first
        void RaiseEnding(int event, int param);
        // (round 654) the side (relative: 0 the player's) holds no sector, nothing of it standing anywhere
        bool HoldsNothing(int side) const;
        void EventEffects(int event, int param);    // (update 282) a network match's, at once
        // Battles (0x41AB00): the sector waiting for its battle (dword_4E9B98), 0 for none
        int pendingBattle = 0;
        void DetectBattles();
        // (round 595, TASKLIST B1) the contested sectors' battles in the order they're fought: kept with the save (its
        // BTLQ block), each sector the editor makes contested added at the end; [Modern] "Battle order" 0 the original's
        // (by sector number)
        std::vector<int> battleOrder;
        bool battleOrderOn = true;
        int healthRow = 5;                 // (round 596) the counters' health boxes a row, 0 the original's one row
        bool Undefended(int sector) const;   // 0x43C8D0
        void ClearSide(int sector, bool players); // 0x43A250
        void RecomputeOwner(int sector);     // 0x43CA40
        // The battle report (0x421210 at 0x4E9B7C): the sector, the winning and losing sides (0 Human, 1 Martian, 2
        // none) and whether the game is over (+0x55)
        struct BattleReport { int sector = 0, winner = 2, loser = 2; bool gameOver = false; } report;
        int battleSector = 0;                // the sector the briefing is for (the world's +0x60)
        std::array<std::unique_ptr<Research>, 2> research; // the local player's, the other side's
        std::set<int> encountered;           // the unit table's +0xAC: types met in battle (set by the battle map)
        DebriefingInfo debriefing;
        void AnnounceBattleResult();         // 0x41AED0
        int EndCode() const;                 // 0x4212A0
        bool ending = false;                 // byte_4D2530: the game is over, the world stands still
        int endingDelay = 0, endingCode = 0;
        std::map<int, int> objectClasses;   // AI.ojd's class of each type (0x518B14)
        bool Critical(int event) const;
        void RunEvent(int event, int param, const std::string& text);
        void ObjectEvent(int counter, int suffix, bool box, int view); // 0x41ECD0 / 0x41EDC0's shared part
        void NextEvent();                // 0x41E730
        std::function<bool(const char*, bool)> eventOption;
        std::function<int(int)> soundLength;
        bool Option(const char* name, bool on) const { return eventOption ? eventOption(name, on) : on; }
        bool stickyPopup = false;   // [Modern] "Sticky popup menus": the popup stays open once the right button's let go
        int hudLayout = 0;          // (round 502) [Modern] "HUD layout"
        hud::Offsets hudOffsets;    // (round 505) layout.txt / [Layout]
        bool statusStrip = false;   // [Modern] "War map status strip": the engine's strip with the sector's name (not in the game)
        // MODERN (update 246, docs/MODERN.md "Unlimited building"): the player's factories and construction vehicles
        // ignore each type's "max per sector" (OBJ.ojd record 52; not the command buildings', 1) and the sector's
        // room for the vehicles they make
        // ("Max units in sector" / "Max boats in sector"); moving into a sector still keeps to those
        bool unlimitedBuilding = false;
        bool homeEndsGame = true;        // (round 654) [Modern] "Losing the home ends the game"
        int builtGroup = 0;     // (round 406) a factory's group size, 0 the type's own (never in a match)
        bool bridgesStayBroken = false;
        bool warMapBuilding = false;                     // [Modern] "Building from the war map" (update 294)
        bool editorBuildLists = false;                   // [Editor] "Build lists in the editor" (round 462)
        bool sceneryInLists = false;
        mutable std::vector<int> sceneryTypes;           // (round 514) SceneryTypes, made at its first use
        bool buildScenery = false;                       // (round 583)
        std::vector<int> sceneryOff;
        mutable std::vector<int> mapOwnScenery;          // (round 583) MapOwnSceneryTypes, made at its first use
        int otherSideIcons = 0;
        int bothSidesLists = 0;
        int buildListTips = 1;
        int applyingPlayer = 0;                          // the player whose command Apply is carrying out
        std::map<int, std::vector<AiSite>> factionSites[2]; // (294) AI.ojd's preset sites by faction (0 Human), by sector
        const AiSite* FreeSite(int sector, int type) const;
        bool SiteTaken(int sector, const AiSite& site) const;
        // (295) a borrowed site fits the type; (round 511) loose: the ground's slope and no-build marks not held to (water,
        // impassable ground, the map's edge and what stands there still are)
        bool SiteRoom(int sector, const AiSite& site, int type, bool loose = false) const;
        // (round 511, V034-PLAN.md 2.17) the site, or the nearest place round it the type fits (SiteRoom: the sector's
        // ground and what already stands); false when nowhere within reach does
        bool FitSite(int sector, AiSite& site, int type, bool loose = false) const;
        std::function<const Landscape*(int sector)> sectorLand;
        void OrderFromMap(int ref, int type);
        std::map<int, std::vector<BrokenBridge>> brokenBridges;
        bool sceneryStays = false, sceneryRebuilds = false;     // (round 581)
        std::vector<int> stationDefaults;                        // (round 608) by sector
        std::map<int, station::Tally> stationTally;
        bool stationProduction = false, stationRail = false;
        std::map<int, std::vector<FallenPiece>> fallenScenery;
        void RebuildBridges(int sector, int hours);
        bool forfeited = false;     // byte_4E9B94: the battle map's key building lost with no battle on (0x48ACEF)
        struct QueuedEvent { int event, param; std::string text; };
        std::deque<QueuedEvent> eventQueue;
        bool boxUp = false;              // byte_4EA0A0
        // The InfoBox (0x432520): the event's text, a second line, the command its button sends and whether Esc
        // cancels it
        struct InfoBoxState { std::string text, text2; int command = 0; bool cancellable = false; int sector = 0; bool question = false; };
        std::optional<InfoBoxState> infoBox;
        void OpenBox(std::string text, int sector, std::string text2, int command); // 0x41E4E0
        void BoxCommand(int command);    // 0x432B30
        Rect BoxRect() const;
        Rect BoxButtonRect() const;
        void DrawBox(Canvas& canvas) const;
        bool Visible(int counter) const; // 0x421630
        void RevealAfterBattle(int sector, int level, bool byPlayer);              // 0x418E17
        void SlideCounters();            // 0x4209E0
        void SendTo(int counter, int sector);

        uint64_t enterSeq = 0;      // (update 306) the order objects came into their sectors (Counter::entered)
        struct Counter
        {
            uint64_t entered = 0;        // when it came into its sector: the sector's list's order (0x47D190)
            int x = 0, y = 0, frame = 0, count = 0;
            bool players = false;
            int kind = 0;                // 0 units, 1 constructions, 2 resources
            int type = 0;                // the object type (unit type) it stands for
            bool shared = false;         // class 7: one counter for every object of the type in the sector (+0x8C)
            int finishedCount = 0;       // of those, the finished ones (0x42AA70)
            bool unfinished = false;     // a construction not finished yet (drawn at 50% when it's ours)
            float progress = 1.0f;       // a construction's +0x7C / +0x78
            int intel = 0;               // +0x3C: hours of intel left on the other side's (not saved)
            mutable bool dimmed = false; // the other side's sprite set to 50% (0x42BA20: only ever set, until it's made again)
            mutable int iconPhase = 0;   // +0x94: the production icon's blink (0x42BC90)
            mutable int iconSince = 0;   // +0x98: when its last pause began (dword_4D2558)
            bool shown = false;          // activated by the last layout (0x421630)
            int sector = 0;
            int previous = 0;            // its objects' +0x58: the sector they last came from (0 for none; not saved)
            int speed = 0;               // the unit type's war map speed (unit +0x54), 0 for constructions and resources
            int moveClass = 0;           // the unit type's +0x4E: 0-2 land, 3 boats, 4 fliers
            // Travelling (WWarMapRoute 0x4240D0 and its RouteEntry 0x42AFE0; a counter is a route of one entry):
            // the route's sectors, the start first (+0x4C, count +0x48)
            std::vector<int> path;
            bool Travelling() const { return path.size() > 1; }
            float remaining = 0;         // entry +0x30: the way still to go, waypoint to waypoint
            float hoursLeft = 0;         // entry +0x34
            float segmentLeft = 0;       // entry +0x38: of the way to the next sector's waypoint
            float segmentLength = 0;     // entry +0x3C
            int segment = 0;             // entry +0x24: the path index it last reached
            bool segmentStarted = false; // entry +0x28: set on reaching a sector, cleared half way to the next
            int offsetX = 0, offsetY = 0; // entry +0x10 / +0x14: its place in the formation
            int formation = 0;           // entry +0x18: which of its route's units it is (the offsets come from it)
            int route = 0;               // which route it is an entry of (units sent together share one, 0x424160); 0 none
            int hoursOn = 0;             // route +0x30: game hours it has been going
            bool interrupted = false;    // route +0x60
            bool retreat = false;        // the object's +0x44: Retreat, it stops at the next sector it reaches
            bool naval = false;          // route +0x50: its first unit's +0x52 is 5 or 6
            bool carried = false;        // (round 564) a land unit riding a carrier on this route (not saved)
            bool carrying = false;       // (round 573) a carrier with land units riding it on this route (not saved)
            // (round 573) arrived on an attack carried (a land unit) or carrying (a carrier), on route `route`:
            // the battle there starts with them aboard (not saved; cleared when it next moves or the battle ends)
            bool cameCarried = false, cameCarrying = false;
            int trim = 0;                // the arrow's +0x5C: drawn from this curve point on (behind the units)
            float labelHours = 0;        // route +0x6C: the hours to arrival the attack label shows
            uint16_t labelFrom[6] = {};  // the date the label counts from
            // the route's arrow (0x4244E0): its curve points (x, y and heading in 4096ths of a turn), and whether it's
            // an attack (into a sector the other side holds: the big arrow and the arrival label)
            struct ArrowPoint { float x, y; int heading; };
            std::vector<ArrowPoint> arrow;
            bool attack = false;
            std::vector<int> refs;       // its objects in the save's table
            bool moved = false;          // sent somewhere since it was read (its objects then take its place)
            // its place in the counter placement (0x428620): the cell (-1 for none), and a slide to a new cell
            // (0x4286C0: the target, the step a tick and the distance still to go)
            int cell = -1;
            bool inBand = false;         // inside the rubber band (0x440680)
            float slideX = 0, slideY = 0, stepX = 0, stepY = 0, slideStep = 0, slideLeft = 0;
            int targetX = 0, targetY = 0;
        };
        float PixelsPerHour(const Counter& k) const; // how far a counter goes in a game hour
        float RouteHours(const Counter& k, const std::vector<int>& path) const;   // (round 608) its length at its speed, by rail
        int CrewOf(const Counter& k) const;          // the men its objects carry
        std::vector<int> FindRoute(int from, int to, const std::vector<int>& group, std::string* why = nullptr) const;
        std::vector<int> PlanRoute(const std::vector<int>& group, int sector, std::string* why = nullptr) const;
        void StartRoute(int counter, const std::vector<int>& path, int n, int route = 0);
        int nextRoute = 0;               // the last route's number
        std::map<int, int> routeAdded;   // by route number: the units it has been given (the route's +0x34)
        void PlaceOnRoute(Counter& k);   // its place on the arrow's curve and the arrow's trim, from its entry
        std::vector<Counter::ArrowPoint> RouteCurve(const std::vector<int>& path, bool naval) const;
        void DrawRouteArrow(Canvas& canvas, const Counter& k, bool translucent = false, int trim = -1, float hours = -1.0f) const;
        static std::vector<Counter::ArrowPoint> ArrowCurve(const std::vector<std::pair<float, float>>& control);
        std::vector<Counter> counters;   // what's drawn: one per kind of object, with how many there are
        struct Preview { std::vector<int> group; std::vector<int> path; Counter shape; };
        std::vector<Preview> preview;
    };
}
