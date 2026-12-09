// Building on the battle map (docs/BATTLEMAP.md "Building on the battle map"): what the battle map asks of the war
// map's factories (WBuildList 0x45F770-0x462EE0, kept by the war map's objects, which stay alive behind the battle).
// The war map (warmap/WarMap) answers it; the battle map holds it through its Setup.
#pragma once
#include "core/Deployment.h"

#include <optional>
#include <string>

namespace wow
{
    class Canvas;

    class BuildHost
    {
    public:
        virtual ~BuildHost() = default;

        // the war map object's factory (its +0x54): whether it has one, how many entries it holds (+0x128) and
        // whether it's busy (+0x12C)
        struct Factory { bool exists = false; int queued = 0; bool busy = false; };
        virtual Factory FactoryOf(int ref) const = 0;
        // (round 462) the editor's Build Lists ([Editor] "Build lists in the editor"): every type, no limits
        virtual bool EditorLists() const { return false; }
        // (round 462) the vehicles the editor's Build Lists made, for the battle map to put beside their factory
        virtual std::vector<BattleGroup> TakeEditorMade() { return {}; }
        // (round 463) an object the editor made for a hologram that was cancelled: taken off the war map again
        virtual void EditorUnmake(int) {}
        // 0x813F (0x47DF74): Suspend / Resume (0x45FEF0, 0x45FE60)
        virtual void ToggleSuspend(int ref) = 0;

        // The Build List window opened in battle mode (0x47DFA3: the factory's +0x20 cleared, then its vt+0x14).
        // height: the panels' space's (the Build List is centred in it as WoWRevived's launcher placed it)
        virtual void OpenBattleWindow(int ref, int height = 480) = 0;
        virtual void CloseWindow() = 0;
        virtual bool WindowOpen() const = 0;
        virtual int WindowRef() const = 0;
        // in the panels' space
        virtual void DrawWindow(Canvas& canvas) const = 0;
        virtual int WindowHit(int x, int y) const = 0;      // -1 off it
        virtual void WindowHover(int x, int y) = 0;
        virtual std::string WindowTip(int hit) const = 0;
        // A press or a release on the window. In battle mode a construction's item (category 2 or 3) gives the
        // type to place (0x460D70 -> 0x42E790); a vehicle's is ordered at once (packet 0x17). A slot's cancel of a
        // construction under way gives its object, which the battle map kills (0x462120 in battle mode: 0x80A0).
        // (round 473) pod: the editor's Build List's pod picked, to be landed beside the builder
        struct Click { bool taken = false; int placeType = 0; int killRef = -1; int action = 0, actionRef = -1, actionValue = 0; bool pod = false;
                       int sceneryType = 0; };    // (round 514: the editor's scenery, set down by the placement tool)
        virtual Click WindowClick(int x, int y, bool down) = 0;

        // The placement's order (packet 0x16, 0x4601C0 -> 0x460240 -> 0x461C80 / 0x4620B0 -> 0x43CD10): the
        // entry added to the open window's factory with its place, the construction made in the sector at once
        // at (x0, y0) (a fence's second end x1, y1); its battle group, or nothing if the factory refused it.
        // (update 280) the builder named, so a player's placement is carried out alike where their window isn't open
        virtual std::optional<BattleGroup> PlaceConstruction(int ref, int type, int x0, int y0, int x1, int y1) = 0;
        // (update 280) a Build List click's action carried out (as a command, on every machine): 1 a vehicle added,
        // 2 a construction ordered, 3 a slot clicked (an entry's repeat off or the entry out), 4 an entry promoted;
        // the ref of a construction that's to die with it (a cancelled one), or -1
        // (update 310, the review: whether it comes from a battle's Build List is said by the caller, never read from a
        // window only one machine of a match has open)
        virtual int BuildAction(int action, int ref, int value, bool fromBattle) = 0;
        // a construction's state (+0x7C / +0x78) now, for the battle's object of it
        virtual float Progress(int ref) const = 0;
        // (update 265) a builder's war map object gone in the battle (0x42A0B0 -> 0x460140, its queue cancelled):
        // the objects of the constructions it had under way, which the battle map kills (0x462120: 0x80A0)
        virtual std::vector<int> BuilderLost(int ref) = 0;
        // (round 618) the battle decided on the battle map with one side left (0x43AA18 on: the owner worked out
        // again as the box goes up): the sector the winner's from then on, so its constructors can build at once
        virtual void SectorDecided(bool playersHold) { (void)playersHold; }
    };
}
