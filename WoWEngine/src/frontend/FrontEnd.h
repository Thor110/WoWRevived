// The front end: the screens and the command handling that moves between them (WGame's command handler, vanilla
// 0x402B80). Commands are the ids the game's buttons send.
#pragma once
#include "warmap/Carrying.h"
#include "core/SeedBook.h"
#include "core/HudPieces.h"
#include <functional>
#include <chrono>
#include "core/Ico.h"
#include "core/Skirmish.h"
#include "core/SettingsTable.h"
#include "core/MenuLayout.h"
#include "core/CustomCampaign.h"
#include "core/TexturePack.h"
#include "core/Campaign.h"
#include "core/AiTable.h"
#include "core/AiOjd.h"
#include "core/OjdFile.h"
#include <array>
#include "core/SaveFile.h"
#include "core/StateBrowser.h"
#include "warmap/EarthPaint.h"
#include "core/Random.h"
#include "core/Seasons.h"
#include "battlemap/BattleMap.h"
#include "frontend/Briefing.h"
#include "frontend/CdPlayer.h"
#include "frontend/Credits.h"
#include "frontend/Menu.h"
#include "frontend/Settings.h"
#include "game/Lockstep.h"
#include "game/Match.h"
#include "net/Session.h"
#include "net/Socket.h"
#include "platform/Music.h"
#include "platform/Narration.h"
#include "platform/Sound.h"

#include <map>
#include <memory>
#include <optional>

namespace wow
{
    namespace warmap { struct Geography; }
    struct FrontEndSettings
    {
        bool networkEnabled = false; // [Main] "Enable Network Version"
        int gameFrequency = 30;      // [Main] "Game Frequency" (dword_4B84C8): ticks a second
        MenuColours colours;
    };

    class WarMap;

    // (update 282) where a network match's rules end and the host's broken bridges (Bridges stay broken) begin
    inline constexpr const char* BridgesMarker = "\n[[bridges]]\n";
    // (round 555) a network skirmish's part of the match's rules, before the bridges': its line, its sides and bases
    inline constexpr const char* SkirmishMarker = "\n[[skirmish]]\n";

    class FrontEnd
    {
    public:
        // (round 385) the groups of keys the Keys screen shows and [Keys] binds, each paged by its count (Keys.cpp)
        struct KeyAction { const char* name; int key; int text; int arg = 0; };   // arg: (round 629) a number for the text's %s
        enum { KeysWar = 0, KeysBattle = 1, KeysBattleEditor = 2, KeysWarEditor = 3, KeysWalk = 4, KeysDrawing = 5, KeysEvery = 6, KeyGroups = 7 };   // (round 632: walk about, the drawing; 633: every key)
        static const std::vector<KeyAction>& KeyActions(int group);
        FrontEnd(Resources& res, FrontEndSettings settings, Settings& ini, const GameFiles& files);
        ~FrontEnd() { if (live == this) live = nullptr; }

        void Update();
        void Draw(Canvas& canvas) const;
        // The size the picture is to be for what is showing now (docs/MODERN.md "Resolution"): the view size of
        // [Screen] "Size" for the menus and the other 640 x 480 screens, which are centred in it over a background
        // made for the size; 640 x 480 still for the war map, the battle map, their menus and the movies, which
        // the window scales up (the maps' own views come next).
        void ViewSize(int& width, int& height) const;
        // MODERN: the battle map's zoom ([Modern] "Battle zoom"): + and - or the wheel, R to put it back
        void OnWheel(int steps);
        // The view size for a desktop of this size (the first start, with no [Screen] "Size" yet): the desktop's
        // own if it is one of the sizes there are backgrounds for; past 1920 x 1080 the one nearest its shape;
        // else the largest that fits, of its shape if there is one
        static void ViewSizeFor(int desktopW, int desktopH, int& width, int& height);
        uint32_t Frames() const { return uint32_t(frames); }    // dword_4D2558
        // byte_4D1279: the [Debug] "Mat" setting's own value, which the curtains cheat also sets (0x401372)
        bool Mat() const { return cheats.mat || ini.GetBool("Debug", "Mat", false); }
        int PlaybackFiles() const { return ini.GetInt("Demo", "Playback Files", 4); }   // dword_4BAAD8
        // the Modern Options menu's playback switches: what the menu asks for, which the main loop carries out
        bool RecordWanted() const { return recordWanted; }
        bool PlayWanted() const { return playWanted; }
        void SetPlaybackState(bool recording, bool playing) { recordWanted = recording; playWanted = playing; }
        // (docs/NETWORK.md N0.7) each update the active map's state checksum written to this file, a line each:
        // the map ("W" war map, "B" battle map), its tick and the checksum; two runs from the same input compared
        void SetChecksumLog(const std::string& path);
        // (update 316) a skirmish's settings line given on the command line (--skirmish), as the menu's choices
        // (update 324, wave 1) a line without a seed gets a fresh one, not seed 0
        void SetSkirmishChoices(const std::string& line)
        {
            if (auto s = skirmish::Parse(line))
            {
                if (line.find("seed=") == std::string::npos) s->seed = skirmish::FreshSeed();
                KeepSkirmishChoices(*s);
            }
        }
        void OnKey(int sdlKey);
        void OnKeyUp(int sdlKey);
        // (round 629, a player's notes: "locking the mouse") [Modern] "Lock mouse": 0 never, 1 on the war map and the
        // battle map, 2 always; the window keeps the pointer (SDL_SetWindowMouseGrab), so edge scrolling works on a
        // second screen or in a window
        bool MouseLockWanted() const;
        void OnText(const char* utf8) { if (MenuEditText(utf8)) return; if (NetText(utf8)) return; if (screen) screen->OnText(utf8); }
        void OnMouseMove(int x, int y);
        void OnMouseLeave() { mouseInside = false; }
        // Draw the game's own mouse cursor (on by default; [WoW Engine] "System Cursor" = 1 uses the system's)
        bool GameCursor() const { return !ini.GetBool("WoW Engine", "System Cursor", false); }
        // [WoW Engine] "Windowed" and "Stretch", which the Modern Options menu can change while playing
        bool WindowedSetting() const { return ini.GetBool("WoW Engine", "Windowed", false); }
        bool StretchSetting() const { return ini.GetBool("WoW Engine", "Stretch", false); }
        void OnMouseButton(int x, int y, bool down);
        void OnRightButton(int x, int y, bool down);
        // The game deactivated (the window lost the focus, or the Pause key, 0x42CD40): no updates come, the music
        // and sounds stop and a movie pauses (0x404BC0); reactivated, they go on (0x404C10).
        void SetPaused(bool paused);

        // Opens a screen by its command id, as if a button had sent it (the --open start option).
        void Open(int command, int param = 0) { Execute({ command, param }); }

        bool QuitRequested() const { return quit; }
        // MODERN: for Discord's rich presence (platform/Discord.h): where the player is (0 the menus, 1 a Human
        // campaign, 2 a Martian one, 4 the CD player), the CD track playing and the side
        int PresenceState() const;
        int PresenceTrack() const { return music.Track(); }
        bool Human() const { return res.Human(); }
        bool DiscordSetting() const { return ini.GetBool("Modern", "Discord rich presence", true); }
        int CurrentScreen() const { return screen ? screen->Id() : 0; }
        // (update 298, docs/PLAYTEST.md) headless play by an agent: the state after a turn, as text; and a match
        // that waits for a quiet player (an agent thinking) for half an hour, not a minute
        std::string AgentState() const;
        void SetPatientMatch(bool on) { patientMatch = on; }

        // MODERN (update 282, docs/NETWORK.md Phases 4-6): a network match. Hosting and joining as the menus do
        // (the command line's --host-match / --join-match use these); InMatch while one is set up or played, in
        // which case updates go on with the window in the background; MatchPlaying once both games run
        void HostMatch(std::optional<uint16_t> port = std::nullopt);
        void JoinMatch(const std::string& where, bool acceptAtOnce = false);
        bool InMatch() const { return netMatch != nullptr; }
        bool MatchPlaying() const { return netMatch && netMatch->playing; }
        uint32_t MatchTick() const { return netMatch && netMatch->step ? netMatch->step->Tick() : 0; }
        uint32_t MatchStage() const { return netMatch ? netMatch->stage : 0; }
        uint32_t MatchTicksRun() const { return netMatch ? netMatch->ticksRun : 0; }
        void SaveOnClose();         // (round 637) the window closed: the campaign saved as Quit does, outside a battle
        void RequestMatchPause();   // the Pause key in a match: the match's pause (by its option), not the window's

    private:
        // ---- the network match (frontend/Multiplayer.cpp) ----
        struct NetMatch
        {
            bool host = false;
            bool relay = false;
            bool acceptAtOnce = false;              // (--join-match) the host's match taken without the question
            std::unique_ptr<net::TcpListener> listener;
            std::unique_ptr<net::Session> session;
            std::unique_ptr<net::UdpSocket> lan;    // the host's announcements, or the joining player's listening
            uint64_t lanSent = 0;
            std::vector<std::pair<std::string, std::string>> lanGames;   // address:port, description
            std::unique_ptr<game::Lockstep> step;
            std::unique_ptr<game::Match> match;
            net::MatchSetup setup;                  // the host's own; the joining player's once it has come
            bool setupSeen = false;                 // (the joining player) the host's match has been shown
            int slot = 0;                           // this machine's save slot for the match (Network.nnn)
            bool built = false;                     // this machine's game is built
            bool playing = false;                   // both games built and running
            uint32_t stage = 1;                     // odd: the war map; even: a battle
            int live = 0;                           // the map the lockstep runs: 0 none (between stages), 1 war, 2 battle
            bool stageReady = false;                // this machine is through to the next stage, waiting for the other
            std::string where;                      // the address and port, or the relay's code
            uint16_t port = 0;                      // (round 624) the host's port, listened on again after turning a player away
            std::string status;                     // a line for the waiting screens
            uint32_t ticksRun = 0;                  // ticks run in the match, every stage's
            uint32_t submitted = 0;                 // the last tick this machine's orders were sent for
            std::vector<game::Command> pending;     // this machine's orders and answers, for the next packet
            uint64_t lastRun = 0;                   // ms: when a tick last ran (the wait after 3 seconds)
            bool waiting = false;
            std::optional<uint32_t> desync;
            struct Note { std::string text; int ticks; };
            std::vector<Note> notes;                // answers, chat, the desync: shown a while over the map
            bool chatting = false;
            std::string chatLine;
            std::string ended;                      // why the match ended (shown once it's gone)
            // (update 283) out of step: the host's war map sent, and both games built again from it
            std::string bridges;                    // the broken bridges the war map is built with
            bool rebuilt = false;                   // the war map built from the host's: the next stage starts on it
            bool resyncAfterSettle = false;         // (the host, in a battle) the battle settled, then the war map sent
            bool resyncWanted = false;              // (the host) the other player's game asked for it
            bool awaitingResync = false;            // (the joining player) stopped, waiting for the host's war map
            int resyncs = 0;
            // (update 283) this player on a sector's battle map while the match is paused, to build there
            bool visiting = false;
            bool visitPending = false;
            bool switchedSide = false;              // (update 293) joining switched this machine to the other side
            bool saveAfterVisit = false;            // (update 303) the match saved once this player's visit has ended
            int visitMismatch = 0;                  // (update 292) updates this player's visit and the match's have differed              // (update 291) View map clicked unpaused: it opens once paused
            // (update 285) the question in the game's box: the request it answered (its tick), and whether it's in a box
            std::optional<uint32_t> answered;
            bool questionInBox = false;
            random::Saved visitRandom;              // its random numbers, apart from the game's
            // (round 555, SKIRMISH.md "Network skirmishes") a skirmish hosted as the match: its settings line, and for
            // a battle with bases= each war map object's side and each side's base, as the host made them
            std::optional<skirmish::Settings> skirmish;
            std::map<int, int> skirmishSides;
            std::vector<std::pair<int, int>> skirmishHomes;
            bool skirmishFought = false;            // its battle has been fought: the match ends after it
        };
        std::unique_ptr<NetMatch> netMatch;
        bool MatchCommand(const Command& command);  // the multiplayer menus' commands; true if it was one
        // (update 309, docs/SKIRMISH.md) the skirmishes: the menu's choices kept in the ini, the one being played
        bool SkirmishCommand(const Command& command);
        std::unique_ptr<Screen> SkirmishMenu();
        std::unique_ptr<Screen> SkirmishMoreMenu();    // (update 355)
        // (round 510, V034-PLAN.md 2.12) a skirmish menu with its earth's preview beside it ([Modern] "Map preview")
        std::unique_ptr<class MapPreviewMenu> SkirmishPreviewMenu(int id, const skirmish::Settings& choices);
        // (round 507, V034-PLAN.md 2.6) every seed line the game has kept (core/SeedBook.h), and the list a seed box
        // loads one from: target 0 the Skirmish menu, 1 the earth editor, 2 the campaign maker
        std::vector<seedbook::Saved> SavedSeeds() const;
        std::unique_ptr<Screen> SeedBookMenu(int target, int page);
        // (round 508) seed chains: a chain's games played one after another, each result kept (-1 not played yet, 0
        // lost, 1 won); chainAt the game being played, -1 with no chain going
        std::vector<std::filesystem::path> SeedChainFiles() const;
        std::unique_ptr<Screen> SeedChainsMenu(int page, const std::string& note = {});
        void PlayChainGame(int at);
        std::vector<std::string> chainLines;
        std::vector<int> chainResults;
        int chainAt = -1;
        std::string chainName;
        bool SeedBookCommand(const Command& command);
        // (round 478) a skirmish battle's force by unit type: param side x 10 + faction (side 0 the attackers, 1 the
        // defenders); each type a tick (in the force at all) and beside it its number (from the seed, or exactly N)
        std::unique_ptr<Screen> SkirmishUnitsMenu(int param);
        const std::map<int, ObjOjd::UnitData>& SkirmishUnitData();     // OBJ.ojd's, read once for the menu
        std::map<int, ObjOjd::UnitData> skirmishUnitData;
        skirmish::Settings SkirmishChoices() const;
        std::string SkirmishSidesText(const skirmish::Settings& s) const;     // (round 555) the Sides row's words
        void KeepSkirmishChoices(const skirmish::Settings& s);
        void StartSkirmish(const skirmish::Settings& choices);
        void StartSkirmishCampaign(const skirmish::Settings& s);
        void ShowSkirmishResult();
        std::optional<skirmish::Settings> skirmishActive;
        // (round 555) the Skirmish menu opened from Host Game: its Start uses the settings for the match
        bool skirmishForMatch = false;
        // (round 555) a network skirmish made in the match's slot (MakeMatchSkirmish, Skirmish.cpp), and the settings a
        // battle is set up with (the single player's skirmish, or the match's)
        bool MakeMatchSkirmish(int slot, skirmish::Settings& made);
        const std::optional<skirmish::Settings>& BattleSkirmish() const { return netMatch && netMatch->skirmish ? netMatch->skirmish : skirmishActive; }
        // (update 310) the editor: its rows in Game Options, the save editor's list (a page of it), a multiplayer save
        // open in it (written back to its own file)
        void AddEditorRows(Menu& m);
        std::unique_ptr<Screen> SaveEditorMenu(int page);
        bool editingNetwork = false;
        bool EditorCommand(const Command& command);
        std::unique_ptr<Screen> BattlePlaceMenu(int faction, int page);     // (round 395) the battle editor's U
        // (round 486, V034-PLAN.md 1.7j, docs/MODERN.md "Unit records") the battle map editor's E: the selected type's
        // records over the held battle, changed live; the mods' units.txt then the session's changes over OBJ.ojd's
        std::unique_ptr<Screen> UnitRecordsMenu(int type);
        void ApplyUnitEdits(std::map<int, ObjOjd::UnitData>& units, bool session) const;
        bool SaveUnitEditsMod(std::string& where) const;
        std::map<int, std::map<std::string, double>> unitEdits;     // the session's: type, name, value
        std::map<int, ObjOjd::UnitData> unitBase;                   // the table as loaded, before the session's
        std::string unitEditsPath;                                  // the game they're for (edited in its editor)
        std::string unitRecordsNote;                                // the panel's last word (saved where)
        // (round 488, V034-PLAN.md 1.7j, docs/MODERN.md "AI tables") the battle map editor's A: the war map AI's tweaks
        // and each type's strength over the held battle; the mods' ai.txt then the session's changes
        std::unique_ptr<Screen> AiTablesMenu(int view);
        void ApplyAiEdits(AiEdits& values, bool session) const;   // values: every tweak by its key, every weight
        bool SaveAiEditsMod(std::string& where) const;
        void PutBackAiEdits();
        AiEdits aiEdits;                                            // the session's
        AiEdits aiBase;                                             // as loaded (the ini's, the mods'), before the session's
        std::string aiEditsPath;                                    // the game they're for
        std::string aiTablesNote;
        // (round 489, V034-PLAN.md 1.7j, docs/MODERN.md "Texts") the battle map editor's T: any of the game's texts
        // retyped over the held battle; the mods' texts.txt then the session's laid over TEXT.ojd's (Resources)
        std::unique_ptr<Screen> TextsMenu(int view);
        void LoadModTexts();
        void ApplyTextEdits();
        bool SaveTextEditsMod(std::string& where) const;
        std::map<int, std::string> modTexts;                        // the mods' texts.txt, merged
        std::map<int, std::string> textEdits;                       // the session's
        std::string textEditsPath;
        std::string textsNote;
        // (round 490, V034-PLAN.md 1.7j, docs/MODERN.md "AI editor") Ctrl+F7: AI.ojd's types and build sites, explained
        // and edited record by record, kept to what the original game loads unless the engine's level is chosen
        // (AiEditor.cpp)
        std::unique_ptr<Screen> AiEditorMenu(int view);
        bool AiEditorCommand(const Command& command);
        void OpenAiEditor();
        void ShowAiEditor(int view);
        bool ApplyAiOjdToGame(const std::vector<uint8_t>& aiData);
        float AiMultiplier(bool simHuman) const;
        std::optional<AiOjd> aiOjd;
        std::vector<AiOjd> aiOjdUndo;
        std::map<int, ObjOjd::UnitData> aiOjdUnits;                 // OBJ.ojd's, for the types' names and kinds
        bool aiOjdOriginal = true;                                  // the level: kept to what the original loads
        std::string aiOjdNote;
        int aiOjdBack = 0, aiOjdBackScreen = 0;                     // where the editor's way out goes
        int aiOjdView = 0, aiOjdSide = 0, aiOjdSector = 1, aiOjdPickFor = -1;
        bool aiOjdArmed = false;                                    // this page's edits have their undo step already
        void LoadAiOjd();                                           // AI.ojd (and OBJ.ojd's units) read once
        // (round 491, V034-PLAN.md 1.7j, docs/MODERN.md "TEXT, OBJ and SFX editors") Ctrl+F8 TEXT.ojd, Ctrl+F9 OBJ.ojd,
        // Ctrl+F10 SFX.ojd: each file's own pages over one record core (core/OjdFile.h) and one way back through all
        // three (OjdEditors.cpp). The level kept to is the AI editor's (aiOjdOriginal).
        struct OjdEditor
        {
            std::optional<OjdFile> doc;
            std::vector<OjdFile> undo;
            std::string note;
            bool changed = false, armed = false;
            int jump = -1;                                          // a number typed in a list's Go to
        };
        std::array<OjdEditor, OjdFile::Kinds> ojdEd;
        std::vector<int> ojdHistory;                                // the pages to go back to (CmdOjdView params)
        int ojdView = 0;                                            // the page shown (a CmdOjdView param)
        int ojdLeave = 0x9054;                                      // where the way out goes
        size_t ojdAddAfter = 0;                                     // where an added record goes
        OjdFile* OjdDoc(int kind);
        void OpenOjdEditor(int kind, int view = 0);
        void ShowOjd(int view, bool push);
        std::unique_ptr<Screen> OjdEditorMenu(int view);
        bool OjdEditorCommand(const Command& command);
    public:
        static int OjdGroupView(int kind, int groupKind, int key); // a group's page, for links from the other editors
    private:
        std::string RulesFingerprint() const;
        std::string DataFingerprint() const;
        std::string SeasonToday() const;
        // (round 592) a path as the player is shown it: from the game folder where it is in it (short enough for a menu at 640x480)
        std::string ShownPath(const std::string& path) const;
        std::string HdMoviesLink(std::string& language) const;   // (round 431, Mods.cpp)
        struct FrameSettings { uint64_t generation = 0; std::string colourVision; int menuScale = 100, hudScale = 100, hudLayout = 0, menuLayout = 0; bool editorWhole = false; hud::Offsets hudOffsets; };
        mutable FrameSettings frameSettings;
        const FrameSettings& DrawSettings() const;          // (round 424) "christmas" on its day, else ""
        void DrawSeason(Canvas& canvas) const;
        mutable std::string season;               // today's, looked at again each minute (a game left on over midnight)
        mutable uint64_t seasonChecked = 0;
        mutable const seasons::Day* seasonDay = nullptr;    // (round 424) the game's data, compared in a network match's hello   // (update 310) the settings that change play, as a short code
        std::filesystem::path SaveFolder() const { return SlotFile(1).parent_path(); }  // SaveGame, as on disk
        std::optional<skirmish::Settings> skirmishCampaign;     // a random campaign waiting for its slot and name
        BattleMap::Record skirmishRecord;                       // the battle's orders as they're carried out
        bool skirmishBothAi = false;                            // (round 572) it began with the computer on both sides
        mutable bool replayBothAi = false;                      // (round 572) the record being played back did
        std::optional<BattleMap::Record> skirmishReplay;        // a record being played back
    public:
        // (update 324, docs/SKIRMISH.md "Checking a record") `--replay <file> --verify`: the record read from a file
        // of one's own, briefings skipped, and how the replay went so far
        struct ReplayProgress { bool started = false, over = false; int firstDifference = -1; size_t compared = 0, expected = 0; int lastTick = 0; };
        // the record's rules differ from this game's (a difference is then no proof of a fault)
        bool ReplayRulesDiffer() const { return !replayRules.empty() && replayRules != RulesFingerprint(); }
        std::string ReplayRules() const { return replayRules; }
        // (round 491, the owner: "make sure that changes and edits can flow through the replay and edit system
        // accordingly, but also that the replay system is unable to save edits during a replay to prevent accidents")
        // a record keeps the data it was played with (RecordData: OBJ.ojd's and AI.ojd's contents, the mods and their
        // units.txt and ai.txt, so the editors' saved changes are part of it); a replay made with other data isn't judged
        std::string RecordData() const;
        bool ReplayDataDiffers() const { return !replayData.empty() && replayData != RecordData(); }
        std::string ReplayData() const { return replayData; }
        // a replay playing: the editors and the saves write nothing (SavesRefused says so in a page's note)
        bool ReplayPlaying() const { return skirmishReplay.has_value(); }
        bool SavesRefused(std::string* note = nullptr) const;
        std::string GameRules() const { return RulesFingerprint(); }
        void SetReplayFile(std::filesystem::path p) { replayFile = std::move(p); forceSkipBriefings = true; }
        const ReplayProgress& Replay() const { return replayProgress; }
        // (update 329, docs/ARENA.md) the arena: a skirmish's battle with both sides played by the original's AI,
        // briefings skipped; how it stands (the battle's tick, whether decided, each side's units)
        void SetArena() { arena = true; forceSkipBriefings = true; }
        // (update 341) each side's AI depth in the arena (0 the original's)
        void SetArenaDepth(int side0, int side1) { arenaDepth[0] = std::clamp(side0, 0, 10); arenaDepth[1] = std::clamp(side1, 0, 10); }
        // the last skirmish's settings as they resolved (its line), for the arena's report
        std::string LastSkirmishLine() const;
        struct ArenaStatus { bool inBattle = false, decided = false; int tick = 0; int counts[2] = {}; std::string few; };   // few: (round 641) a side down to three or fewer, its units
        ArenaStatus Arena() const;
    private:
        std::filesystem::path replayFile;
        bool forceSkipBriefings = false;
        // (round 400, the owner: "a delay of x minutes where if you arent there it plays a pretend battle as a
        // screensaver") the demo battle: [Modern] "Demo battle after" minutes idle on the main menu, a battle skirmish
        // played by the computer on both sides (a large invading army, a small garrison), one after another, until
        // a key or a click goes back to the menu; its lines over the battle say what it is
        int idleTicks = 0, demoTicks = 0;
        unsigned demoCount = 0;
        bool demo = false, demoSkipBriefings = false, demoHuman = true;
        skirmish::Settings demoSaved;
        std::vector<std::string> demoLines;
        void StartDemo();
        long long demoHealth = -1;  // (round 560) the battle's health last tick, and the ticks it has stayed so
        int demoQuiet = 0;
        bool EndDemo();     // true if a demo was showing (the key or click only ends it)
        // (round 572, the owner: "take control of a demo idle game then swap to the side you want to control, just once
        // or twice then it gets set"; "replay it quickly or join it with a favourite seeds system and recent seeds
        // system") a demo's own keys ([Modern] "Demo battle keys"): Space holds it, Enter takes it over (again for the
        // other side, until the first order), R plays it again, F keeps it as a favourite
        bool DemoKey(int key);
        void KeepDemoLine(const char* file, size_t most);
        // (round 578, V034-PLAN.md 5.14) a seed line, dated, at the end of SaveGame\<file> (KeepDemoLine's, any line)
        void KeepSeedLine(const char* file, size_t most, const skirmish::Settings& s);
        // (round 578) a replay joined part way (Enter, [Modern] "Join replays"); any battle kept as a favourite ([Keys]
        // "Battle keep favourite", F12): a skirmish's own line, a campaign battle's sector and sides as a battle line
        bool ReplayKey(int key);
        void KeepFavourite();
        int BoundFavouriteKey() const;
        bool replayNote = false;
        int replayNoteTicks = 0;        // the note's updates left (0: until the player's first order, or the battle's end)        // the replay's hint (or the joined note) in demoLines, cleared as demoTaken's is   // the demo's seed line, dated, at the end of SaveGame\<file>
        int demoTaken = -1;                     // the side a taken-over demo's player has (0 its own, 1 the other)
        size_t demoTakenAt = 0;                 // the record's length when it was last taken or swapped
        bool demoKept = false;                  // its line already in Demos.txt
        std::optional<skirmish::Settings> demoAgain;    // R: the next demo this one again
        bool arena = false;
        int arenaDepth[2] = { 0, 0 };
        mutable std::string replayRules;        // (update 326) the record's rules, compared with this game's
        mutable std::string replayData;         // (round 491) the record's data line
        static inline const FrontEnd* live = nullptr;   // (round 491) the game's front end: the static save writer asks it about a replay
        bool earthPastAsked = false;            // (round 492) the earth editor's Add has said once that 30 is the original's most
        // (round 493, the owner: "the original game export should always notify users if it will make automatic changes
        // to their files on export, but should be self explanitory with a simple warning") an export for the original
        // that changes something by itself says what first; the same choice again goes ahead. What was warned of, so a
        // second choice goes ahead only for the same changes
        std::string originalWarned;
        bool OriginalExportWarn(const std::string& what, const std::string& changes, std::string& note);
        // (update 335) the typed cheats a skirmish's battle was played with (1 no fog, 2 the damage layer cleared, 4
        // the Mat flag): kept for its record, and a record's for its replay
        int skirmishCheats = 0;
        mutable int skirmishReplayCheats = 0;
        ReplayProgress replayProgress;
        BattleMap::Sums skirmishSums, skirmishReplaySums;       // (update 310) the record's checksums
        int skirmishEndTick = -1, skirmishEndCommand = 0;       // how the battle was left (Auto Resolve, Return), and when
        int skirmishReplayEndTick = -1, skirmishReplayEndCommand = 0;
        std::optional<skirmish::Settings> skirmishLast;         // the last played (Again plays it)
        bool WriteSkirmishRecord(const skirmish::Settings& s) const;
        bool ReadSkirmishRecord(skirmish::Settings& s, BattleMap::Record& r, BattleMap::Sums* sums = nullptr, int* endTick = nullptr, int* endCommand = nullptr) const;
        std::chrono::steady_clock::time_point skirmishStarted;
        void NetUpdate();                           // every update: the connection, and the lockstep's tick
        void NetBeginStage();                       // both through to the next stage: the map started on both
        void NetStartResync();                      // (the host) out of step: its war map to both
        void NetSendResync();
        void NetApplyResync(const net::Session::Resync& r);
        void NetQuestion();                         // (update 285) the other player's question in the map's own box
        std::string QuestionText(const game::Match::Request& q, bool keys) const;
        void StartVisit();                          // (update 283) a paused match's look at a sector's battle map
        void EndVisit();
        BattleMap* VisitMap() const;
        void NetStageReady();                       // this machine through its briefing or debriefing
        void EndMatch(const std::string& why, bool tell);
        void NetNote(std::string text);
        void DrawNetOverlay(Canvas& canvas) const;
        bool NetKey(int sdlKey);                    // the question's answer and the chat line; true if taken
        bool NetText(const char* utf8);             // the chat line's typing
        std::string MatchRulesText() const;
        static std::map<std::pair<std::string, std::string>, std::string> ParseRules(const std::string& text);
        bool StartMatchGame();                      // the war map built from the setup's bytes on this machine
        std::unique_ptr<Screen> MpHostMenu();
        std::unique_ptr<Screen> MpWaitingMenu();
        std::unique_ptr<Screen> MpJoinMenu();
        std::unique_ptr<Screen> MpAcceptMenu();
        std::unique_ptr<Screen> MpLoadMenu();
        std::unique_ptr<Screen> MpMessage(const std::string& heading, const std::string& text);
        std::string MpText(int id) const;
        std::string SpeedRuleText(int rule, const std::string& constant) const;   // (round 361)
        std::optional<CustomCampaign> MatchCustom() const;
        int mpLoadSlot = 0;                         // Load Multiplayer Campaign's pick (0: a new campaign)
        // (round 624, TASKLIST N5) the passwords typed on Host Game and on Join: kept only while the engine runs,
        // never written to the ini, a save, a record or the seed line
        std::string mpHostPassword, mpJoinPassword;
    public:
        void SetMatchPassword(const std::string& p) { mpHostPassword = mpJoinPassword = p; }   // (--match-password)
    private:
        void ResumeWarMap();
        void SwitchSide(bool human, bool keepMusic = false);                // (update 293) the Humans' game or the Martians'                        // back to the war map after a battle (0x99)

        void Execute(const Command& command);
        void Show(std::unique_ptr<Screen> next);

        std::unique_ptr<Menu> NewMenu(int id);
        std::unique_ptr<Menu> MenuOver(int id, int previous, int style); // over the map whose menu opened it
        int BackTo(int menu, int current);
        void ShowMenu(std::unique_ptr<Screen> menu, int back);
        std::map<int, int> menuParents; // each menu's way back, as BackTo keeps it
        std::unique_ptr<Screen> MainMenu();                 // 0x90, built at 0x405ED0
        std::unique_ptr<Screen> GameOptions(int previous);  // 0x8E, 0x408CF0
        std::unique_ptr<Screen> QuitGame(int previous);     // 0x70, 0x409460
        std::unique_ptr<Screen> SoundControl(int previous); // 0x3ED, 0x4057F0
        std::unique_ptr<Screen> DisplaySettings(int previous); // 0x3EF, 0x4096D0
        std::unique_ptr<Screen> CriticalEvents(int previous);
        std::unique_ptr<Screen> ModernOptions(int previous);
        std::unique_ptr<Screen> ModernGameplay(int previous);
        std::unique_ptr<Screen> CarryingMenu(int previous);     // (round 564)
        std::unique_ptr<Screen> MapBuildingsMenu(int previous); // (round 581)
        std::unique_ptr<Screen> BuildableSceneryMenu(int page); // (round 583)
        std::vector<int> SceneryOff() const;                    // (round 583) [Mods] "Buildable scenery off"
        void StationOptions(WarMap& map) const;                 // (round 608) the stations' defaults and bonuses
        std::vector<int> buildableScenery;                      // (round 583) WarMap::MapOwnSceneryTypes, kept
        std::unique_ptr<Screen> PodsMenu(int previous);         // (round 577) Pods and research
        std::unique_ptr<Screen> OriginalOptionsMenu(int previous);  // (round 629) the original's registry values
        void ApplyOriginalOptions();
        warmap::CarryRules Carriers() const;   // (round 564) the carriers' rules from the settings
        // (update 342) the computer player: the original's, the bottom of the scale, as a toggle, and WoWEngine's own
        // depths after it on a slider ([Modern] "Computer player depth", 0 the original's)
        std::unique_ptr<Screen> ComputerPlayer(int previous);
        std::unique_ptr<Screen> DifficultyMenu(int previous);   // (update 345) the one base difficulty
        int Difficulty() const;            // (update 345) [Modern] "Difficulty", -2 to 2 (0 the original's)
        float DifficultyFactor() const;
        std::string DifficultyName(int difficulty) const;    // the computer side's Enemy modifiers' factor
        int lastAiDepth = 5;
        // (update 351, the owner: a proper save editor; Editor.cpp) a sector edited from the war map: its holder,
        // its objects removed, units added, each through the save's own form and the game opened again
        std::unique_ptr<Screen> EditObjectMenu();      // (round 387) an object's menu: its group, removed
        int GroupMost() const;
        int GroupMost(int type) const;      // (round 405) the kind's own most
        // (round 387) WoW Engine's options shown and on ([Modern] "Modern options"); off: the original game only
        bool ModernOn() const { return ini.GetBool("Modern", "Modern options", true); }
        static constexpr int CmdModernMaster = 0x906A;
        int editObject = 0;
        std::unique_ptr<Screen> EditSectorMenu(int sector);
        // (round 522, V034-PLAN.md 2.11) the state browser: the game's values and this sector's, with its live economy;
        // [Editor] "State browser" (StateScreen.cpp)
        static constexpr int CmdStateOpen = 0x90A7, CmdStateBrowser = 0x90A8, CmdStateValue = 0x90A9, CmdStateStep = 0x90AA;
        static constexpr int CmdStateBack = 0x90AB, CmdStateReturn = 0x90AC;   // (to the sector's menu; to the list's page)
        static constexpr int CmdStateSection = 0x90AD, CmdStateSections = 0x90AE;   // (a section picked; back to the sections)
        bool StateBrowserOn() const;
        std::vector<StateValue> StateRows() const;
        std::unique_ptr<Screen> StateBrowserMenu(int page);
        std::unique_ptr<Screen> StateValueMenu(const std::string& note = {});
        bool StateCommand(const Command& command);
        std::vector<StateValue> stateRows;
        std::string statePath;
        std::string stateSection;                   // ("": the list of sections)
        std::vector<std::string> stateSections;
        int statePage = 0;
        std::unique_ptr<Screen> EditAddMenu(int faction, int kind, int page);
        std::unique_ptr<Screen> EditBuildingsMenu(int faction, int page);   // (round 481) buildings to drop on the war map
        std::unique_ptr<Screen> EditAddKindMenu();
        std::unique_ptr<Screen> EditGameMenu();
        std::unique_ptr<Screen> EditResearchMenu(int faction, int page);
        bool WriteEditedSlot();             // the war map's state to its slot, as an edit made live leaves it
        // (round 479) before: the save as it was before an edit already made on the war map, kept to undo in place of
        // the one read now
        bool ApplySaveEdit(const std::function<bool(SaveFile&)>& edit, const std::vector<uint8_t>* before = nullptr);
        std::vector<std::vector<uint8_t>> editUndo;     // (round 393) the save before each edit, the last on top
        std::vector<std::string> editUndoLine;          // (round 483) with each, a Multiverse game's line as it was
        // (round 585, V034-PLAN.md 5.11) [Macros]: a function key's keys played over the updates after it (a key's
        // code, or -n to wait n updates); none taken while one plays
        std::vector<int> macroSteps;
        size_t macroAt = 0;
        int macroWait = 0;
        bool macroPlaying = false;
        bool StartMacro(int key);
        void RunMacro();
        std::vector<std::string> editUndoDeposits;      // (round 584) and the sectors' deposits as they were (.deposits)
        std::array<int, 2> depositWheelUndo{};          // the sector and kind the last undo point was the wheel's on
        void WriteDepositsFile(const std::string& text); // SaveGame\<save>.deposits, gone when there's nothing in it
        std::string editUndoPath;                       // the game they're of
        bool undoing = false;
        int sureFrom = 0x90;
        int earthFrom = 0x9020;         // (round 398) the earth editor's way back: the skirmish menu, or the save editor
        int saveEditorFrom = 0x8E;      // the save editor's: Options, or the earth editor                            // (round 393) the menu Game Options was opened from
        int editSector = 0;
        // (update 354, the owner: the campaign editor flows into the save editor) Make a campaign: a preface, a start
        // (a side's start file, or a random map from a seed), the editor, then Save as a campaign writing
        // Campaigns\<name>.000 and <name>.txt
        std::unique_ptr<Screen> CampaignMakerMenu();
        std::unique_ptr<Screen> SaveAsCampaignMenu();
        bool WriteCampaignFiles(std::string& written, int& refusal);
        std::optional<uint64_t> makerSeed;  // the random map's seed shown in the maker
        int makerSeedSlot = 0;              // the slot a random map was made in (its seed goes in the campaign file)
        uint64_t makerSeedUsed = 0;
        std::string makerName, makerAuthor;
        std::string lastGamePath;           // the game path the war map was last started from
        mutable int recordRefusal = 0;  // (update 344) why the last record read was refused: 0 none, 1-8 (Skirmish.cpp)            // the depth the toggle goes back to (this session's)
        // (update 332, PLAN I10, frontend/Colours.cpp) the colour picker, its commands, and the colours given to a
        // battle under way
        static constexpr int CmdColourPicker = 0x9030, CmdColourOriginal = 0x9031, CmdColourRandom = 0x9032, CmdColourAlike = 0x9033;
        static constexpr int CmdColourCampaigns = 0x904A, CmdColourPreset = 0x904B, CmdColourBattle = 0x904C;
        static constexpr int CmdColourVision = 0x9077;   // (round 431) [Modern] "Colour vision", the next kind
        static constexpr int CmdColourIcon = 0x9075;     // (round 414) the player's icon, the next of the Icons folder's
        // (round 414) the player icons: every .ico of the Icons folders (the engine's, the main folder's, each mod's; one
        // of a name replacing the last), by name
        std::vector<std::pair<std::string, IconImage>> PlayerIcons() const;
        bool colourPreview = false;
        // (round 364) the Colours menu's model page: the Human Command Post and construction vehicle, the Martian
        // Communications Centre and construction unit, cut out of a hidden battle once and turned live
        static constexpr int CmdColourModels = 0x904D, CmdColourDump = 0x904E, CmdColourDumpStop = 0x90C8, CutW = 180, CutH = 118, CutSmallW = 110;   // (the building's box, the machine's narrower)
        std::unique_ptr<Screen> ColourModelsMenu(int previous);
        void CaptureColourModels();
        // (round 528, V034-PLAN 3.3c, TASKLIST AX2, frontend/TextColours.cpp) every [Colours] text level as a slider,
        // a group at a time, each row drawn in its own level; and the made earths' relief look ([Modern] "Relief ...")
        static constexpr int CmdTextColours = 0x90B0, CmdTextColourGroup = 0x90B1, CmdTextColourOriginal = 0x90B2;
        static constexpr int CmdReliefLook = 0x90B3, CmdReliefOriginal = 0x90B4;
        // (round 559, README section 15 "Menus file") WoWEngine.ini: each menu laid out as its section says, the file's
        // own rows (param: the row's number in menuFileRows) and the layout's Next Page row
        static constexpr int CmdMenuFileRow = 0x90B6, CmdMenuFilePage = 0x90B7, CmdMenuFileMode = 0x90B8;   // (Mode: the Mods menu's row)
        struct MenuFileRow { std::string caption, action; };
        std::vector<MenuFileRow> menuFileRows;
        bool borrowingWarMap = false;           // (round 600) StartWarMap leaves the music alone (the Colours models)
        std::map<int, int> menuFilePage;        // each menu's page, kept as the menu is made again
        void LayOutMenu(class Menu& menu);
        bool MenuFileCommand(const Command& command);
        std::unique_ptr<Screen> DemoMenu(int previous);     // (round 560, frontend/DemoMenu.cpp)
        std::unique_ptr<Screen> DemoChoicesMenu(int previous);   // (round 578) its battles' choices
        bool DemoMenuCommand(const Command& command);
        std::string MenuFileCaption(const MenuFileRow& row) const;
        // (round 586, V034-PLAN.md 5.11, README section 15 "Menu editor") Ctrl+F11 on a menu: its rows moved, hidden,
        // shown and renamed where they are, WoWEngine.ini's section for it written and the menu laid out again at each
        bool menuEditing = false;
        const Screen* menuEditScreen = nullptr;   // the menu being edited (editing ends when another is shown)
        int menuEditLine = -1;                   // the section's line picked
        int menuEditDown = -1;                   // the line pressed on (a drag)
        bool menuEditNaming = false;             // F2: a caption being typed
        std::string menuEditName, menuEditNote;
        uint64_t menuEditNoteUntil = 0;
        bool MenuEditKey(int key);
        void ToggleMenuEditor();
        bool MenuEditMouse(int x, int y, bool down);
        bool MenuEditText(const char* utf8);
        void DrawMenuEditor(Canvas& canvas) const;
        bool MenuEditable(std::string& why) const;
        std::optional<std::filesystem::path> MenuFilePath(bool& own) const;
        void MenuEditNote(std::string text);
        std::vector<std::pair<std::string, std::string>> MenuEditSpec(const class Menu& menu, menulayout::MenuSpec& spec) const;
        void MenuEditWrite(class Menu& menu, const menulayout::MenuSpec* spec);     // (null: the section taken out)
        static constexpr int CmdColourMore = 0x90B5;     // (round 555) the Colours page's More colours: the other sides, text, made earths
        std::unique_ptr<Screen> ColourMoreMenu();
        int textColourGroup = 0;
        std::unique_ptr<Screen> TextColoursMenu();
        std::unique_ptr<Screen> ReliefLookMenu();
        bool TextColourCommand(const Command& command);
        void ReadMenuColours();
    public:
        // (round 512, V034-PLAN.md 2.20) icons made for the types with none (frontend/MadeIcons.cpp): the number written
        int MakeIcons(const std::filesystem::path& folder = {});
    private:
        int DumpForReskin(std::string& where);
        std::vector<std::pair<std::string, std::function<int()>>> ReskinSteps();     // (round 600) the dump a step at a time
        void ShowReskinProgress(int done, int steps);
        void ReskinStepUpdate();
        int reskinStep = -1, reskinFiles = 0, reskinWait = 0;       // (round 600) the step the dump is on (-1: none), the files so far
    public:
        // (round 366, frontend/Mods.cpp) the mods turned on as the game started (their folders, the first first):
        // their TEXTURES before the program's
        void SetMods(std::vector<std::filesystem::path> folders) { modFolders = std::move(folders); modNumbers.reset(); LoadModTexts(); frameSettings.generation = 0; }     // (round 505: the layout.txt read again)
        // the mods named on in [Mods] "Enabled" (names a "|" apart) that are folders in Mods, in that order
        static std::vector<std::filesystem::path> EnabledMods(const std::filesystem::path& root, const std::string& enabled);
    private:
        std::vector<std::filesystem::path> modFolders;
        std::unique_ptr<Screen> ModsMenu(int page);
        bool ModsCommand(const Command& command);
        // (round 369, Presets.cpp) Game Options, Presets: the original game, the engine's defaults, every modern
        // option on, set by each setting's type; what the last one did, shown under them
        std::unique_ptr<Screen> PresetsMenu();
        std::unique_ptr<Screen> RestoreKeepMenu();
        bool PresetsCommand(const Command& command);
        std::string presetDone;
        std::vector<std::filesystem::path> presetFiles;     // (round 589) the Presets folders' files, in the menu's order
        std::vector<std::filesystem::path> FindPresetFiles() const;
        bool restoreArmed = false;
        bool cleanArmed = false;        // (round 398) Clean up the kept copies clicked once      // (round 382) Restore every setting clicked once: the next click does it
        // (round 371, EarthEditor.cpp) the earth editor: the earth the settings make, drawn beside them, made again on
        // a thread of its own as they change; the dumps of an earth's seed and of it as a mod (Earth.cpp)
        struct EarthJob;
        std::shared_ptr<EarthJob> earthJob;
        std::shared_ptr<const warmap::Geography> earthShown;
        std::string earthShownLine, earthWanted, earthStatus;
        bool earthBusy = false;
        // (round 376) the earth's battle maps packed for the original game, on a thread of its own (a minute or so);
        // earthWarn: the status is a note of something past the original's limits (drawn red)
        struct PackJob;
        std::shared_ptr<PackJob> packJob;
        bool earthWarn = false;
        void PumpEarthPack();
        int earthFocus = -1, earthFileAt = -1, earthPicked = -1;
        skirmish::Settings EarthChoices() const;
        void PumpEarthPreview();
        std::unique_ptr<Screen> EarthEditor();
        std::unique_ptr<Screen> EarthFilesMenu(const std::string& warning = {});
        // (round 379) the war map editor: the earth as the war map shows it, its sectors dragged, added and cut with
        // the mouse; every change kept on a history Backspace steps back through
        std::unique_ptr<Screen> EarthMapEditor();
        std::unique_ptr<Screen> EarthDrawEditor();     // (round 451) the war map drawn by hand
        // (round 453, the owner: the editors "all need binding together ... so that they are together as options and all
        // can flow between each other easily") Ctrl+F1-F8 from any editor to another, and their list (EarthEditor.cpp)
        bool EditorsKey(int key);
        void GoToEditor(int which);
        // (round 562, V034-PLAN.md 5.5) a war map game's opening battle (opening=): made and opened; false if it can't be
        bool OpenWithBattle(WarMap& map, const skirmish::Settings& s, int opening);
        std::unique_ptr<Screen> EditorsMenu();
        std::unique_ptr<Screen> EditorBrushesMenu();     // (round 561)
        bool InEditor() const;
        uint64_t editorStartSeed = 0;
        int editorAfterBattle = 0;      // (round 461) Ctrl+F pressed in the battle map editor: which, once it's left
        // (round 565, V034-PLAN.md 5.7) a sector's battle map opened from the Skirmish menus' earth: the menu to go
        // back to once Return to Warmap leaves it (0 none), and whether the battle map has been reached yet
        int previewReturn = 0;
        void BackToSkirmishMenu(int menu);
        bool previewInBattle = false;
        int editorStartSector = 0;      // (round 456) the sector whose battle map opens once the earth started for the editor is up      // a campaign started from Ctrl+F3: opened in the editor once it's up
        int editorsFrom = 0x9054;          // the editors' list's way back
        std::string editorsNote;           // what the list says (an editor not in the engine yet, no game to edit)
        std::shared_ptr<const warmap::Geography> OriginalEarthPreview();
        void KeepOriginalShape();
        std::unique_ptr<Screen> EarthExplainMenu(int page);
        std::unique_ptr<Screen> StateSpaceView(int chart);
        void ColourVisionPass(Canvas& canvas) const;           // (round 403) [Modern] "Colour vision"     // (round 402) the state space drawn (StateSpaceView.cpp)
        bool StateSpaceCommand(const Command& command);     // (round 394) the earth's line explained       // (round 393) the original's sector map handed to the generator (shape=original)
        std::vector<uint32_t> PaintedEarth(const warmap::Geography& g, const std::string& line = {});
        warmap::ReliefLook ReliefLookOf(const std::string& line = {}) const;     // (round 525; 527: the line's tint=)
        int tintPick = 0;           // (round 527) the earth editor's colour brush: which of TintColours
        int LayeredLook() const;     // (0 blocks, 1 layers, 2 relief: round 524)
        std::vector<uint32_t> earthPainted;
        const warmap::Geography* earthPaintedOf = nullptr;
        Rect earthZoomFrom{};                   // (round 457) the earth preview's place, the drawing grown from it
        std::vector<std::string> earthHistory;
        bool earthJelly = true;     // (round 383) a dragged sector's neighbours follow it (J)
        void EarthEdited(const skirmish::Settings& before, const skirmish::Settings& after);
        void PaintEarthIfShown();
        std::optional<Command> EarthWheel(int steps);
        bool EarthCommand(const Command& command);
        bool DumpEarthSeed(const skirmish::Settings& s, std::string& where);
        bool DumpEarthMod(const skirmish::Settings& s, std::string& where);
        int modsPage = 0;     // (round 365, frontend/ReskinDump.cpp) the files written
        std::vector<uint32_t> colourCut[4];
        bool colourCutTried = false;     // (round 363) the colours' preview battle: the picker sets the player's own; it ends back there   // (round 362) the player's colours in the regular campaigns, or the original's
        // (update 336) the colours of the game being played, where it has its own (from a custom campaign's file, then
        // from `<save>.colours` beside its save, then as the picker sets them in the game): the Humans', the
        // Martians', a civil war's rivals'; none, and the player's own ([Colours]) are used
        std::optional<int> gameHue[3];
        std::optional<int> ModHue(int which) const;       // (round 426) the enabled mods' own colours (mod.txt)
        // (round 437) the Martians' pods for the game starting: how many in all and the hours between them, a custom
        // campaign's "pod count =" / "pod hours =" over the first enabled mod's (mod.txt, the same keys) over the
        // player's [Tweak] "Pods" / "Pod Interval (hours)"; a network game's the host's [Tweak] ones only
        void PodRules(int& count, int& hours) const;
        std::pair<int, int> gamePods{ -1, -1 };     // (round 588) the game's own pods: its .pods file (count, hours; -1 the setting's)
        // (round 588) the new campaign's line's pods= (-1: none), for a made earth's pods flag
        int LinePods() const { return skirmishCampaign ? skirmishCampaign->pods : playingEarth ? playingEarth->pods : -1; }
        // (round 475) where the pods land and what they carry: [Tweak] "Pod sector", "Pod load" and "Pod units", a
        // mod's "pod sector", "pod load", "pod units" (mod.txt) over them; the original's draws in a network game
        void PodChoiceRules(int& sector, int& load, std::vector<int>& units) const;
        mutable std::optional<int> modHues[3];
        mutable bool modHuesRead = false;
        // (round 467) a number from the enabled mods' mod.txt files ("menu room = 400"), the first mod giving it
        std::optional<int> ModNumber(const std::string& key) const;
        mutable std::optional<std::map<std::string, int>> modNumbers;
        int Hue(int which) const;
        bool InGame() const;          // a single-player game under way (the picker then sets its colours)
        void SaveGameColours(const std::filesystem::path& save) const;
        void LoadGameColours(const std::string& gamePath);
        std::unique_ptr<Screen> ColourPicker(int previous);
        bool ColourCommand(const Command& command);
        void ApplyColours();
        // a menu's backdrop and palette group, opened over the screen it came from (as MenuOver makes them)
        void MenuLook(int previous, int& background, int& group) const;
        bool BridgeControl() const;
        bool recordWanted = false, playWanted = false;
        void ApplyModernOptions();  // 0x8117, 0x409DE0
        std::unique_ptr<Screen> LoadGame(int previous);     // 0x6F, 0x409560
        std::unique_ptr<Screen> SaveGame(int previous);     // 0x6E, 0x4090A0 (also "Select Campaign to Replace")
        std::unique_ptr<Screen> SinglePlayer(int previous); // 0xA0, 0x4068F0
        std::unique_ptr<Screen> InsertCd(int next);          // 0x8133, 0x4089D0
        std::unique_ptr<Screen> ReplaceCampaign(int previous); // 0x70, 0x4091E0
        std::unique_ptr<Screen> EditCampaign(int previous);  // 0x8139, 0x4092D0
        std::unique_ptr<Screen> ServiceProvider(int previous, int next); // 0xA4, 0x406C10
        std::unique_ptr<Screen> NetworkHost(int previous);   // 0x9F, 0x406A10
        std::unique_ptr<Screen> WaitingForPlayer(int previous); // 0xAC, 0x406B30
        std::unique_ptr<Screen> NetworkSessions(int previous); // 0xA4 (opened by 0xA6), 0x407110
        std::unique_ptr<Screen> NotRebuilt(int command, int previous);
        void PlayMovie(const std::string& name, Command next);
        void PlayMovieFile(const std::filesystem::path& file, Command next);    // (update 264) a custom campaign's
        std::unique_ptr<Screen> WarMapMenu();                // 0x80B5, 0x49B980
        void AddEarthLine(Menu& m);       // (round 409) Original or Custom, under the war and battle map menus' headings
        // slot: the campaign's save slot (1-5) it's saved to when left, 0 for none
        void StartWarMap(const std::string& gamePath, const std::string& name, int slot = 0, bool loaded = false,
                         const std::vector<uint8_t>* bytes = nullptr);   // (round 482: bytes, the game as it was, for undo in play)
        // (round 482, [Modern] "Undo in play") the game before each order, the last on top, and those taken back
        // (with the counters a move in it sent, which mustn't have set off for it to be taken back)
        struct PlayPoint { std::vector<uint8_t> bytes; std::vector<std::array<int, 2>> sent; };
        std::vector<PlayPoint> playUndo, playRedo;
        // 0x404660: a new campaign's save: the side's start file (Human.000 / Martian.000) under the new name in
        // its slot. False if it couldn't be written.
        bool NewCampaignFile(int slot, const std::string& name);
        // 0x80B4 -> 0x4042D0: the war map written to its campaign's slot ("Saving game to slot %d")
        void SaveCampaign();
        std::filesystem::path SlotFile(int slot) const;      // the slot's file for the campaign being started or played
        static bool WriteSaveFile(const std::filesystem::path& path, const std::vector<uint8_t>& data);
        int playingSlot = 0;       // the slot the war map's campaign is saved in (world +0x128)
        std::map<int, ObjOjd::ResearchPageInfo> researchPages; // OBJ.ojd records 63 / 64

        bool AnySaveGame() const;
        void DrawCursor(Canvas& canvas, int mouseX, int mouseY) const;   // (round 616: the screen's point to draw at)
        int mouseX = -1, mouseY = -1; // where the mouse is, from the showing screen's 0, 0 (it can be off its edges)
        bool mouseInside = false;     // false: outside the picture
        int sizedW = 0, sizedH = 0;   // the view size the resources were last told
        void Origin(int& x, int& y) const;   // the showing screen's 0, 0 in the picture
        mutable int pictureW = 640, pictureH = 480;   // the picture's size, as last drawn
        // MODERN ([Modern] "Menu scale", update 231): a menu's 640 x 480 drawn larger, in the middle of the picture.
        // MenuArea gives where it lies on the picture (x, y, w, h); false when the showing screen isn't scaled.
        bool MenuArea(int& x, int& y, int& w, int& h) const;
        // (round 465, V034-PLAN.md 1.7l) [Modern] "Longer menu pages": the menus' room, 640 wide and this tall in their
        // own pixels (480, the original's, with the option off or on a 640 x 480 picture), and a list's rows a page:
        // its own count at 480, more as the room grows (each extra row the tallest row's height)
        // (round 468) with a list: its own room first ("<list> room", the ini's then a mod's), for a screen whose backdrop
        // differs
        // (round 602) menu: for a menu's own rows ([Menu pages] "Only when needed": the screen's room without Longer menu pages)
        int MenuRoom(const char* list = nullptr, bool menu = false) const;
        // (round 466) [Menu pages] "Rows" caps every list's page, "<list> rows" one list's ("Saves", "Campaigns", "Mods",
        // "Keys", "Save editor", "Units", "Research", "Seed keys"), whether or not the pages are longer; at least 1
        int PageRows(int base, const char* list = nullptr) const;
        void ToScreen(int& x, int& y) const;     // a picture point to the showing screen's
        // (round 506, V034-PLAN.md 2.8) [Editor] "Full window": a menu-built editor (the earth editor, the save editor
        // and its menus, the AI and OJD editors, the record editors) laid on the whole window rather than a 640 x 480
        // scaled, its rows in the middle at the Menu scale and the room around them its own (the earth editor's earth
        // larger, the lists longer). Off: as they were.
        bool EditorWhole(const Screen* s) const;
        static bool EditorScreen(int id);
        static bool EditorList(const char* list);
        // the layer a menu is drawn on before it's scaled to the picture's mw x mh: 640 wide and as tall as the room,
        // or the whole window in the menu's pixels for an editor (EditorWhole)
        void MenuLayer(int mw, int mh, int& lw, int& lh) const;
        mutable std::vector<uint32_t> menuUnder, menuOver, menuPart;
        const Screen* mouseScreen = nullptr;     // (round 616) the screen the mouse's point was last worked out for
        int pointerX = -1, pointerY = -1;        // the mouse on the picture, for the pointer of a scaled menu
        bool CorrectCdInserted() const;

        // what the game keeps in globals between menus
        int topMenu = 0x90;        // dword_4D2574: the menu "Start New Campaign" was chosen from
        int campaignSlot = 0;      // dword_4D2578: the save slot the new campaign goes in
        // MODERN (docs/MODERN.md "The civil wars"): the kind of campaign being started or played. A civil war's
        // saves are HumanCW.00n / MartianCW.00n; in the Load menu's commands a civil war's slot is its number +
        // CivilSlot (the slots stop at 999).
        Campaign campaign = Campaign::Regular;
        static constexpr int CivilSlot = 1000;
        // MODERN (update 246, docs/CUSTOM.md): a custom campaign is being started or played (its saves are
        // SaveGame\Custom.nnn, either faction's; in the Load menu's commands its slot is its number + CustomSlot),
        // the one chosen to start, the definitions offered (this faction's) and their menu's page; the Load menu
        // listing the custom saves
        bool customCampaign = false;
        bool civilOtherSide = false;        // (update 261) the civil war being started is played as its second side
        CustomCampaign customChosen;
        // (update 264) the custom campaign being played, for its own files (movies, briefing, reskins): the one
        // started, or the one a Custom.nnn save names in Custom.nnn.campaign beside it; none for a save without it
        std::optional<CustomCampaign> activeCustom;
        std::vector<std::string> briefingPages;
        int briefingPage = 0;
        std::optional<TexturePack> campaignPack;            // its reskins, over TEXTURES
        std::filesystem::path campaignPackRoot;
        std::vector<CustomCampaign> customList;
        int customPage = 0;
        bool customLoad = false;
        static constexpr int CustomSlot = 2000;
        // (round 369, docs/MULTIVERSE.md, frontend/Earth.cpp) a Multiverse game: the settings its earth was made from
        // (the one being played, from its save's .multiverse; or the random campaign waiting for its slot); its saves
        // are GameSave\Multiverse.nnn (in the Load menu's commands its number + MultiverseSlot); the Load menu listing
        // them. ActivateEarth sets the earth for the war map, its pictures and its sectors' names (nothing: the
        // original's)
        std::optional<skirmish::Settings> playingEarth;
        std::string activeEarthLine;
        bool multiverseLoad = false;
        static constexpr int MultiverseSlot = 3000;
        bool MultiverseGame() const { return playingEarth.has_value() || (skirmishCampaign && skirmishCampaign->Multiverse()); }
        void ActivateEarth(const std::optional<skirmish::Settings>& s);
        // (round 511, V034-PLAN.md 2.17) the original's earth with its homes moved (0: that side's own); false: as it was
        bool MoveOriginalHomes(int human, int martian);
        std::vector<int> MultiverseSlots(bool mine) const;
        void WriteSaveFolderReadmes() const;
        std::vector<CustomCampaign> FindCustomCampaigns(bool anyFaction = false) const;  // (this faction's, or every one)
        // the custom saves: this faction's (mine), or every one (the numbers taken)
        std::vector<int> CustomSlots(bool mine, int faction = -1) const;   // (faction: 1 Humans, 0 Martians, -1 this side)
        std::string SlotGamePath(int slot) const;           // "SaveGame\..." for the campaign being started or played
        std::unique_ptr<Screen> CustomCampaignsMenu(int previous);
        std::unique_ptr<Screen> ChooseSideMenu(int previous);   // (update 261) a civil war's two sides
        std::unique_ptr<Screen> BriefingMenu();                 // (update 264) a custom campaign's briefing, a page
        Campaign CivilWarHere() const { return res.Human() ? Campaign::HumanCivilWar : Campaign::MartianCivilWar; }
        // MODERN: the page of five slots the Load and Save menus show, and the highest slot with a save
        int slotPage = 0;
        // MODERN: the battle's zoom in steps (0 none, more is closer): the land is drawn 1.25 times smaller or
        // larger a step and scaled to the picture; the panels keep to the HUD scale
        int battleZoom = 0;
        void PanelSize(int w, int h, int& panelW, int& panelH) const;
        int BoundKey(int key, int group) const;     // MODERN: [Keys], the maps' keys as the player set them
        // (round 632) only the group's actions whose game key is one of `only`
        int BoundKey(int key, int group, std::initializer_list<int> only) const;
        // (round 632) walk about's held keys: is a key down that acts as `gameKey` (Walk about's [Keys])
        bool WalkKeyHeld(int gameKey) const;
    public:
        // (round 633, the owner: "everything should always be rebindable because of accessibility generally") every
        // key the game reads, moved to any key, mouse or pad button, before anything else sees it (main.cpp); not while
        // a Keys row waits for its key, so the key pressed is the one kept
        int RemapKey(int key) const { return CapturingKey() ? key : BoundKey(key, KeysEvery); }
        bool CapturingKey() const;
        void NoteHeld(int key, bool down);          // the keys and buttons held, as pressed (main.cpp)
        void ClearHeld() { held.clear(); }
        bool KeyHeld(int gameKey) const;            // a key held that acts as gameKey
    private:
        std::vector<int> held;
        // (update 350, PLAN I9) the Keys screen (Keys.cpp): each map's actions, their keys shown and changed
        int KeysGroupOfPage() const;
        std::unique_ptr<Screen> KeysMenu(int page, int previous);
        int KeysFirstPage(int group) const;
        bool KeysCommand(const Command& command);
        bool KeysKey(int key);              // a key pressed while a row waits for one
        int keyCapture = -1;                // the row waiting for a key (-1 none)
        // (round 629) [Modern] "Smooth key scrolling": the scroll keys held (bits up, down, left, right) and the
        // view's glide (pixels an update), with what's left of a pixel carried
        int heldScroll = 0;
        float glideX = 0, glideY = 0, glideRestX = 0, glideRestY = 0;
        const Screen* glideScreen = nullptr;
        bool SmoothScrollKey(int key, bool down);
        void GlideUpdate();
        int keysPage = 0, keysBack = 0x8E;
        void BattleView(const BattleMap& battle, int zoom, int w, int h, int& landW, int& landH, int& panelW, int& panelH) const;
        void ZoomBattle(int steps);
        // (round 631, the owner: "5 worthwhile adding a zoom there as well") the war map's zoom, as the battle's
        void WarView(const WarMap& map, int zoom, int w, int h, int& landW, int& landH) const;
        void ZoomWar(int steps);
        int warZoom = 0;
        int LastSlot() const;
        int HighestSave() const;
        std::vector<int> SavedSlots(bool civilWar = false) const;
        std::vector<int> MenuSlots(bool load) const;
        std::vector<int> SortLoadSlots(std::vector<int> slots) const;   // (round 518) [Modern] "Sort saves"
        void AddSlotPageButtons(Menu& m, size_t listed);
        std::string campaignName;  // byte_4D1448: its name, up to 36 characters
        int insertCdNext = 0;      // the command the Insert CD menu sends once the disc is there
        bool networkLoad = false;  // byte_4D256C: the load menu was opened for a network game
        bool networkGame = false;  // a network game being played: no cheats (0x401000); none yet, network play isn't in

        Resources& res;
        FrontEndSettings settings;
        Settings& ini;
        const GameFiles& files;
        // MODERN (docs/TEXTURES.md): the texture pack, looked for once (textures beside the program, or in the
        // source folder of a build run where it was made)
        std::optional<TexturePack> texturePack;
        const TexturePack* Textures();
        Music music;
        Narration narration;       // (update 270) a custom campaign's briefing read out
        Sound sound;
        int ambient = 0;           // dword_4D25D0: the menus' ambient sound 0x18C
        float pendingAmbient = -1.0f, pendingSpeech = -1.0f; // Sound Control's, applied when it closes
        void ApplyVolumes();
        void StartAmbient(bool restart);
        std::unique_ptr<Screen> screen;
        // The Fullscreen View's fades (0x4065E0, bigBlack.SPR, GType 0x5C): a command from one of its controls
        // starts the fade-out (50% black, then black a tick later) and arrives 5 ticks later (0x811B); a new view
        // fades in (black, then 50%, then clear: 0x811D). overlay: 0 none, 1 half, 2 black.
        void Dispatch(const Command& command, bool fromControl);
        bool Fades(const Screen& s) const;
        std::optional<Command> delayed;
        int delayTicks = 0;
        // the cursor's sprite and its frame, 8.8 (0x40CD30 / 0x40CDC0): half a frame a tick, round again at the end
        mutable int cursorGtype = 0, cursorFrame = 0;
        std::FILE* checksumLog = nullptr;
        int frames = 0;          // dword_4D2558: the game's frame counter (0x403749), carried from screen to screen
        int fadeIn = 0;
        int overlay = 0;
        std::unique_ptr<Screen> warMap;   // kept while its menus are showing
        std::unique_ptr<Screen> battleMap; // kept while its menu is showing
        std::unique_ptr<Screen> BattleMapMenu();
        WarMap* ActiveWarMap() const;
        // tool tips (0x433870)
        void UpdateTooltip();
        void DrawTooltip(Canvas& canvas) const;
        void DrawTooltip(Canvas& canvas, int x, int y) const;   // at x, y of the canvas
        struct Tip { std::string text; int x, y; bool anchored = false; };  // anchored: x, y its top left (0x80D0)
        std::optional<Tip> tip;
        int stillTicks = 0;        // updates since the mouse last moved
        int hoverOwner = -2;       // dword_4EA554: the part of the screen the mouse was last over
        int hoverX = 0, hoverY = 0; // dword_4EA548 / 4EA54C: where the hovering started
        bool mouseHeld = false, rightHeld = false;
        bool musicWasPaused = false;
        bool soundsLeftOn = false;          // the sounds weren't paused with the window (SetPaused: the menus' music)
        // The war map's music (0x41B070, command 0x813C): CD tracks 2 and 3 in turn, or without CD music one of
        // the ambient sounds 0xFD-0xFF every 10 seconds; and its clock sound (0x41F860)
        void WarMapSounds(WarMap& map);
        bool MusicPlaysOn(int& timer);
        void MusicStep();
        void StopWarMapSounds();
        // a battle: the briefing transition (0x41B210) and its sound (dword_4E9B84); the war map's music and
        // clock wait while the Briefing and Debriefing are up
        void BriefingTransition();
        BattleColours BattleColoursFromIni() const;
        int briefingSound = 0;
        std::map<int, std::string> sectorMaps;                  // OBJ.ojd record 8
        bool patientMatch = false;
        mutable std::vector<std::string> agentNotes;            // (update 299) the match's notes since the agent's last turn
        std::optional<Landscape> siteLand;                      // (update 295) a sector's, for a borrowed preset site
        int siteLandSector = 0;
        std::map<int, ObjOjd::BattleTables::DayTime> dayTimes;   // OBJ.ojd record 9
        std::map<int, ObjOjd::BattleTables::Six> wofTypes;       // OBJ.ojd record 6
        std::map<int, ObjOjd::BattleTables::Thirteen> lightTypes; // OBJ.ojd record 13
        std::map<int, std::array<int, 17>> moveCosts;             // OBJ.ojd record 10
        std::map<int, std::pair<int, float>> moveSlopes;          // OBJ.ojd record 11
        std::map<int, std::array<int, 8>> weaponData;             // OBJ.ojd record 12
        bool StartBattleMap();
        // The battle map is built behind the Briefing (from its second update, once its first picture is up), so
        // leaving the Briefing goes straight to it; StartBattleMap builds it then if that hasn't happened.
        std::unique_ptr<BattleMap> BuildBattleMap();
        std::unique_ptr<BattleMap> pendingBattle;
        int briefingTicks = 0;
        bool inBattle = false;
        int musicTimer = -1;       // ticks until the next music step, -1 with no war map
        int musicTrack = 1;        // dword_4B9DE0: 0 for track 2, 1 for track 3 (the first step goes to track 2)
        // the battle map's music (0x4861E0, its 0x813C): CD tracks 4 and 5 in turn (dword_4D0118), from 4
        int battleMusicTimer = -1; // ticks until its next step, -1 off the battle map
        int battleTrack = 1;       // dword_4D0124
        // The CD's position left part way through a track (update 265). The steps (0x41B070, 0x4861E0) ask the
        // drive for its position (0x413EB0: MCI_STATUS_POSITION, its minutes and seconds) and, with it not at a
        // track's start, stop it (0x412960: MCI_STOP, no seek) and look again in 10 seconds. A stopped track stays
        // where it stopped, so from then on every step stops it again and nothing plays until the position is
        // reset (0x412C00 / 0x412940, as the briefing starts, as a battle map or the war map is set up or goes).
        // The steps come early enough for that to be usual: a track's step is its length + 1 seconds of updates
        // (0x413DF0), and the updates are 1000 / 30 = 33 ms, so 30.3 a second; and a resume (0x8123) runs the
        // step at once, stopping the track. The game's music plays a track or so and then holds off.
        bool cdHeld = false;
        void ResetCdPosition() { cdHeld = false; }
        void BattleMusicStep();
        int warAmbient = 0;        // world +0x12C
        int infoSpeech = 0;         // the war map's information page's speech
        int clockSound = 0;        // the calendar's +0x34
        int clockSpeed = -1;       // the speed it was last set for
        int loadedGroup = -1;
        bool quit = false;
        // typed cheat codes (0x401000): "englishrose" shows the hidden end of the credits
        size_t cheatProgress = 0;
        int cheatCode = 0;                  // dword_4D1130: 0 none yet, 1-8 the code being typed
        // the cheats' flags (reset by 0x4011D0 as a war map is made or loaded)
        struct Cheats
        {
            bool used = false;          // byte_4D1138: a cheat was typed
            bool resources = false;     // byte_58913C, youlikeit: every product of supply ratios taken as 1
            bool shym = false;          // byte_4D25A0: the next battle's Damage Layer cleared first
            bool noFog = false;         // byte_4BAD38 0, datsun: no fog of war
            bool mat = false;           // byte_4D1279, curtains: the [Debug] "Mat" flag (what it does isn't traced)
        } cheats;
        void ResetCheats();             // 0x4011D0
        void CheatTyped(int code);
        bool creditsEasterEgg = false;
    };
}
