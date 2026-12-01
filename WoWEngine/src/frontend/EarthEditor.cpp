// (round 371, the owner: "in the editor you could just scale the numbers around for all the settings and watch it grow
// shrink and move as a warmap"; docs/MULTIVERSE.md "The earth editor") Skirmish, Experimental: Multiverse, the Earth
// row: the earth the settings make, drawn beside them and made again as any one changes. Each row steps its setting
// when clicked, or either way with the mouse wheel over it or left and right; the seed's row goes a seed at a time,
// so the wheel runs through earth after earth. The earth is made on a thread of its own (a large one takes a few
// seconds), the last made shown meanwhile. Play this earth starts it (the Skirmish menu's other choices as they are);
// Dump the seed writes its line to Multiverse\Seeds\<code>.txt; Dump as a mod writes a mod of it (Earth.cpp); Seed
// file takes the line of each file in Multiverse\Seeds (the main folder's and every mod's) in turn.
#include "frontend/FrontEnd.h"

#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <map>
#include <mutex>
#include <thread>

#include <SDL3/SDL_keycode.h>
#include <SDL3/SDL_log.h>

#include "core/EngineText.h"
#include "core/Archive.h"
#include "core/FileBytes.h"
#include "core/Fractal.h"
#include "core/ObjOjd.h"
#include "core/Package.h"
#include "warmap/Generate.h"

namespace wow
{
    struct FrontEnd::EarthJob
    {
        std::mutex lock;
        bool done = false;
        std::string line;
        std::shared_ptr<const warmap::Geography> earth;
    };

    struct FrontEnd::PackJob
    {
        std::mutex lock;
        bool done = false;
        int sector = 0, shown = -1;
        std::string where, failed;
        std::vector<std::string> notes;
    };

    namespace
    {
        constexpr int CmdEarthEditor = 0x9054;  // the editor
        constexpr int CmdEarthStep = 0x9055;    // param: the row's setting, + 100 the other way
        constexpr int CmdEarthPlay = 0x9056;
        constexpr int CmdEarthDumpSeed = 0x9057;
        constexpr int CmdEarthDumpMod = 0x9058;
        constexpr int CmdEarthFile = 0x9059;
        constexpr int CmdEarthPick = 0x905A;    // param: the canvas point clicked, x x 8192 + y
        constexpr int CmdEarthUndoMove = 0x905B;
        constexpr int CmdEarthPack = 0x905C;    // (round 376) pack the battle maps for the original game
        constexpr int CmdEarthFiles = 0x905D;   // (round 378) the earth's files: seed file, the dumps, the pack
        constexpr int CmdSkirmishMenu = 0x9020;
        constexpr int MenuBackdrop = 0x36F;     // (FrontEnd.cpp's: the menus' backdrop)

        enum Field { Seed, Sectors, Width, Height, Land, Islands, Rough, Lands, Fractal, FractalHow };

        // the earth drawn: each sector its own colour (the seed's), borders dark, the sea deep blue, homes marked
        class EarthMenu : public Menu
        {
        public:
            using Menu::Menu;
            static constexpr int Shift = 145;                   // the menu moved this far right; the earth on the left
            static constexpr Rect Area{ 6, 36, 280, 380 };      // the earth's place (at 640 x 480)
            std::string status;
            const std::shared_ptr<const warmap::Geography>* shown = nullptr;
            const bool* busy = nullptr;
            bool warn = false;          // (round 376) the status a note past the original's limits: drawn red
            std::string making;
            mutable const warmap::Geography* drawn = nullptr;
            mutable std::vector<uint32_t> picture;
            mutable int pw = 0, ph = 0;
            mutable double pscale = 1;

            void Draw(Canvas& canvas) const override
            {
                const int ox = canvas.OriginX(), oy = canvas.OriginY();
                canvas.SetOrigin(ox + Shift, oy);
                Menu::Draw(canvas);
                canvas.SetOrigin(ox, oy);
                if (!shown) return;
                const Rect r = Area;
                {
                    // a dark ground for the earth and its line of text
                    uint32_t* px = canvas.Pixels();
                    const int W = canvas.Width(), H = canvas.Height();
                    for (int y = canvas.OriginY() + r.y - 4; y < canvas.OriginY() + r.y + r.h + 64; y++)
                        for (int x = canvas.OriginX() + r.x - 4; x < canvas.OriginX() + r.x + r.w + 4; x++)
                            if (x >= 0 && y >= 0 && x < W && y < H) px[size_t(y) * size_t(W) + size_t(x)] = 0xFF06080Cu;
                }
                if (!status.empty() || (busy && *busy))
                    {
                        const std::string line = busy && *busy ? making : status;
                        const Font* font = res.GetFont(0x73);
                        canvas.DrawString(0x73, font ? WrapText(*font, line, r.w) : line, Rect{ r.x, r.y + r.h + 6, r.w, 54 }, TextCentreX, 15);
                        if (warn && !(busy && *busy))
                        {
                            // red: the text's pixels (anything but the dark ground) kept to their brightness in red
                            uint32_t* px = canvas.Pixels();
                            const int W = canvas.Width(), H = canvas.Height();
                            for (int y = canvas.OriginY() + r.y + r.h + 6; y < canvas.OriginY() + r.y + r.h + 60; y++)
                                for (int x = canvas.OriginX() + r.x; x < canvas.OriginX() + r.x + r.w; x++)
                                {
                                    if (x < 0 || y < 0 || x >= W || y >= H) continue;
                                    uint32_t& c = px[size_t(y) * size_t(W) + size_t(x)];
                                    if (c == 0xFF06080Cu) continue;
                                    const uint32_t v = std::max({ (c >> 16) & 0xFF, (c >> 8) & 0xFF, c & 0xFF });
                                    c = 0xFF000000u | (v << 16) | ((v / 5) << 8) | (v / 5);
                                }
                        }
                    }
                const warmap::Geography* g = shown->get();
                if (g && g != drawn)
                {
                    // fitted to the space, its shape kept
                    const double scale = std::max(double(g->width) / (r.w - 8), double(g->height) / (r.h - 8));
                    pscale = scale;
                    pw = std::max(1, int(g->width / scale));
                    ph = std::max(1, int(g->height / scale));
                    picture.assign(size_t(pw) * size_t(ph), 0);
                    for (int y = 0; y < ph; y++)
                        for (int x = 0; x < pw; x++)
                        {
                            const int sx = std::min(g->width - 1, int((x + 0.5) * scale)), sy = std::min(g->height - 1, int((y + 0.5) * scale));
                            const size_t i = size_t(sy) * size_t(g->width) + size_t(sx);
                            const int v = g->sectorMap[i], l = g->labels[i];
                            uint32_t c;
                            if (v == 0) c = 0xFF0A1E46u;
                            else if (v > 31) c = 0xFF1A1A1Au;
                            else
                            {
                                const uint32_t h = uint32_t(l) * 2654435761u;
                                c = 0xFF000000u | ((((h >> 8) & 0x7F) + 80) << 16) | ((((h >> 16) & 0x7F) + 80) << 8) | (((h >> 24) & 0x7F) + 80);
                            }
                            if (l && (l == g->humanHome || l == g->martianHome) && ((x + y) & 3) == 0) c = l == g->humanHome ? 0xFF3060FFu : 0xFFFF3030u;
                            picture[size_t(y) * size_t(pw) + size_t(x)] = c;
                        }
                    drawn = g;
                }
                if (!drawn || picture.empty()) return;
                uint32_t* px = canvas.Pixels();
                const int W = canvas.Width(), H = canvas.Height();
                const int left = canvas.OriginX() + r.x + (r.w - pw) / 2, top = canvas.OriginY() + r.y + (r.h - ph) / 2;
                for (int y = 0; y < ph; y++)
                    for (int x = 0; x < pw; x++)
                    {
                        const int sx = left + x, sy = top + y;
                        if (sx >= 0 && sy >= 0 && sx < W && sy < H) px[size_t(sy) * size_t(W) + size_t(sx)] = picture[size_t(y) * size_t(pw) + size_t(x)];
                    }
            }

            int Row() const { return selected; }
            void FocusRow(int row) { if (row >= 0) Focus(size_t(row)); }
            // the row under the mouse (or with the focus), stepped by the wheel or the arrows
            std::optional<Command> Step(int steps) const
            {
                if (selected < 0 || size_t(selected) >= buttons.size()) return std::nullopt;
                const Command& c = buttons[size_t(selected)].command;
                if (c.id != CmdEarthStep) return std::nullopt;
                return Command{ CmdEarthStep, c.param + (steps < 0 ? 100 : 0) };
            }

            std::optional<Command> OnMouseButton(int x, int y, bool down) override
            {
                // (round 374) a click on the earth: a sector picked, or where the picked one's middle goes
                const Rect r = Area;
                const int left = r.x + (r.w - pw) / 2, top = r.y + (r.h - ph) / 2;
                if (down && drawn && x >= left && y >= top && x < left + pw && y < top + ph)
                {
                    const int mx = std::clamp(int((x - left + 0.5) * pscale), 0, 4095), my = std::clamp(int((y - top + 0.5) * pscale), 0, 4095);
                    return Command{ CmdEarthPick, mx * 8192 + my };
                }
                return Menu::OnMouseButton(x - Shift, y, down);
            }
            void OnMouseMove(int x, int y) override { Menu::OnMouseMove(x - Shift, y); }
            int CursorAt(int x, int y) const override { return Menu::CursorAt(x - Shift, y); }
            int TipOwner(int x, int y) const override { return Menu::TipOwner(x - Shift, y); }

            std::optional<Command> OnKey(int key) override
            {
                if (key == SDLK_LEFT) return Step(-1);
                if (key == SDLK_RIGHT) return Step(1);
                if (key == SDLK_BACKSPACE) return Command{ CmdEarthUndoMove, 0 };   // (round 374: the last move undone)
                if (key == SDLK_E) return Command{ 0x9028, 0 };                     // (round 374: E, the save editor)
                return Menu::OnKey(key);
            }
        };

        std::vector<std::filesystem::path> SeedFiles(const GameFiles& files)
        {
            std::vector<std::filesystem::path> out;
            std::vector<std::filesystem::path> places{ files.Root() };
            for (const auto& o : files.Overlays()) places.push_back(o);
            for (const auto& place : places)
            {
                std::error_code ec;
                auto folder = GameFiles::ResolveIn(place, "Multiverse\\Seeds");
                if (!folder || !std::filesystem::is_directory(*folder, ec)) continue;
                std::vector<std::filesystem::path> here;
                for (const auto& e : std::filesystem::directory_iterator(*folder, ec))
                    if (e.is_regular_file(ec) && e.path().extension() == ".txt") here.push_back(e.path());
                std::sort(here.begin(), here.end());
                out.insert(out.end(), here.begin(), here.end());
            }
            return out;
        }
    }

    // the choices as a Multiverse line (the Skirmish menu's, made one if they aren't)
    skirmish::Settings FrontEnd::EarthChoices() const
    {
        skirmish::Settings s = SkirmishChoices();
        s.kind = skirmish::Kind::WarMap;
        if (s.sectors == 0) s.sectors = -1;
        return s;
    }

    // the earth the settings make, on its own thread; one at a time, the newest wanted next
    void FrontEnd::PumpEarthPreview()
    {
        if (earthJob)
        {
            std::lock_guard<std::mutex> guard(earthJob->lock);
            if (!earthJob->done) return;
            earthShown = earthJob->earth;
            earthShownLine = earthJob->line;
        }
        earthJob.reset();
        earthBusy = false;
        if (earthWanted.empty() || earthWanted == earthShownLine) return;
        auto parsed = skirmish::Parse(earthWanted);
        if (!parsed || !parsed->Multiverse()) return;
        skirmish::Settings s = *parsed;
        if (s.sectors < 0) s.sectors = 12;
        auto job = std::make_shared<EarthJob>();
        job->line = earthWanted;
        earthJob = job;
        earthBusy = true;
        const warmap::EarthSettings e = warmap::EarthOf(s);
        // (a developer's: WOWENGINE_EARTH_SYNC=1 makes it at once, for the headless pictures and tests)
        if (const char* sync = std::getenv("WOWENGINE_EARTH_SYNC"); sync && *sync == '1')
        {
            earthShown = warmap::GenerateEarth(e);
            earthShownLine = earthWanted;
            earthJob.reset();
            earthBusy = false;
            return;
        }
        std::thread([job, e] {
            std::shared_ptr<const warmap::Geography> g = warmap::GenerateEarth(e);
            std::lock_guard<std::mutex> guard(job->lock);
            job->earth = std::move(g);
            job->done = true;
        }).detach();
    }

    // the packing's progress in the editor's status line; when done, where it went (or a note past the limits, red)
    void FrontEnd::PumpEarthPack()
    {
        std::string line;
        bool done = false, warn = false;
        {
            std::lock_guard<std::mutex> guard(packJob->lock);
            if (!packJob->done && packJob->sector == packJob->shown) return;
            packJob->shown = packJob->sector;
            done = packJob->done;
            if (!done) line = enginetext::FillText(res.String(enginetext::EePacking), std::to_string(std::min(30, packJob->sector + 1)));
            else if (!packJob->failed.empty()) { line = packJob->failed; warn = true; }
            else if (!packJob->notes.empty())
            {
                std::string all;
                for (const std::string& n : packJob->notes) all += (all.empty() ? "" : "; ") + n;
                line = enginetext::FillText(res.String(enginetext::EeBeyond), all);
                warn = true;
            }
            else line = enginetext::FillText(res.String(enginetext::EePacked), packJob->where);
        }
        if (done) { SDL_Log("Multiverse: packed for the original game: %s", line.c_str()); packJob.reset(); }
        earthStatus = line;
        earthWarn = warn;
        if (screen && screen->Id() == CmdEarthEditor)
        {
            earthFocus = static_cast<EarthMenu*>(screen.get())->Row();
            ShowMenu(EarthEditor(), CmdSkirmishMenu);
        }
    }

    std::unique_ptr<Screen> FrontEnd::EarthEditor()
    {
        const skirmish::Settings s = EarthChoices();
        earthWanted = skirmish::Describe(s);
        PumpEarthPreview();
        auto text = [&](int id) { return res.String(id); };
        auto fill = [&](int id, const std::string& v) { return enginetext::FillText(text(id), v); };
        auto m = std::make_unique<EarthMenu>(CmdEarthEditor, res, settings.colours, MenuBackdrop, res.Human() ? 0x2F6 : 0x2F7, 0);
        m->AddHeadingText(text(enginetext::EeMenu));
        m->shown = &earthShown;
        m->busy = &earthBusy;
        m->status = !earthStatus.empty() ? earthStatus : text(enginetext::EeHelp);
        m->making = text(enginetext::EeMaking);
        const warmap::EarthSettings e = warmap::EarthOf(s);
        const std::string random = text(enginetext::SkRandom);
        m->AddButtonText(CmdEarthStep, fill(enginetext::EeSeed, skirmish::Code(s.seed)), Seed);
        m->AddButtonText(CmdEarthStep, fill(enginetext::MvSectors, s.sectors < 0 ? random : std::to_string(s.sectors)), Sectors);
        m->AddButtonText(CmdEarthStep, fill(enginetext::EeWidth, std::to_string(e.width)), Width);
        m->AddButtonText(CmdEarthStep, fill(enginetext::EeHeight, std::to_string(e.height)), Height);
        m->AddButtonText(CmdEarthStep, fill(enginetext::EeLand, std::to_string(e.land) + "%"), Land);
        m->AddButtonText(CmdEarthStep, fill(enginetext::EeIslands, std::to_string(e.islands)), Islands);
        m->AddButtonText(CmdEarthStep, fill(enginetext::EeRough, std::to_string(e.rough)), Rough);
        m->AddButtonText(CmdEarthStep, fill(enginetext::EeLands, text(s.lands ? enginetext::EeLandsMade : enginetext::EeLandsOriginal)), Lands);
        // (round 378, docs/FRACTALS.md) a fractal over the earth: which, then what it does and how strongly
        m->AddButtonText(CmdEarthStep, fill(enginetext::EeFractal, s.fractal.empty() ? text(enginetext::EeNone) : s.fractal), Fractal);
        if (!s.fractal.empty())
        {
            const int use = std::clamp(s.fractalUse, 0, 2);
            const std::string how = text(use == 0 ? enginetext::EeFractalLand : use == 1 ? enginetext::EeFractalSea : enginetext::EeFractalBorders);
            m->AddButtonText(CmdEarthStep, enginetext::FillText(how, std::to_string(s.fractalPower ? s.fractalPower : 50) + "%"), FractalHow);
        }
        // (round 378: the files' rows on a menu of their own, so the editor fits 640 x 480)
        m->AddButtonText(CmdEarthFiles, text(enginetext::EeFiles));
        m->warn = earthWarn;
        m->AddButtonText(CmdEarthPlay, text(enginetext::EePlay));
        m->AddBottomButton(CmdSkirmishMenu, 0x40F);
        m->SetPrevious(CmdSkirmishMenu);
        m->FocusRow(earthFocus);
        return m;
    }

    // (round 378) the earth's files: a seed file read, its seed or itself dumped, its battle maps packed for the
    // original game; each goes back to the editor, its status under the earth
    std::unique_ptr<Screen> FrontEnd::EarthFilesMenu()
    {
        auto text = [&](int id) { return res.String(id); };
        auto m = NewMenu(CmdEarthFiles);
        m->AddHeadingText(text(enginetext::EeFiles));
        const auto seedFiles = SeedFiles(files);
        m->AddButtonText(CmdEarthFile, enginetext::FillText(text(enginetext::EeFile), seedFiles.empty() ? text(enginetext::EeNone) : std::to_string(seedFiles.size())));
        m->AddButtonText(CmdEarthDumpSeed, text(enginetext::EeDumpSeed));
        m->AddButtonText(CmdEarthDumpMod, text(enginetext::EeDumpMod));
        m->AddButtonText(CmdEarthPack, text(enginetext::EePack));
        m->AddBottomButton(CmdEarthEditor, 0x40F);
        m->SetPrevious(CmdEarthEditor);
        return m;
    }

    std::optional<Command> FrontEnd::EarthWheel(int steps)
    {
        if (!screen || screen->Id() != CmdEarthEditor) return std::nullopt;
        return static_cast<EarthMenu*>(screen.get())->Step(steps);
    }

    bool FrontEnd::EarthCommand(const Command& command)
    {
        auto reshow = [&](int focus) { earthFocus = focus; ShowMenu(EarthEditor(), CmdSkirmishMenu); };
        switch (command.id)
        {
        case CmdEarthEditor:
            earthStatus.clear();
            reshow(-1);
            return true;
        case CmdEarthFiles:
            ShowMenu(EarthFilesMenu(), CmdEarthEditor);
            return true;
        case CmdEarthStep:
        {
            skirmish::Settings s = EarthChoices();
            const int field = command.param % 100, dir = command.param >= 100 ? -1 : 1;
            warmap::EarthSettings e = warmap::EarthOf(s);
            auto step = [&](int value, int by, int lo, int hi) { return std::clamp(value + by * dir, lo, hi); };
            switch (field)
            {
            case Seed: s.seed += uint64_t(int64_t(dir)); break;
            case Sectors: s.sectors = s.sectors < 0 ? 12 : step(s.sectors, 1, skirmish::MinSectors, skirmish::MaxSectors); break;
            case Width: s.width = step(e.width, 100, 600, 4096); break;
            case Height: s.height = step(e.height, 100, 600, 4096); break;
            case Land: s.land = step(e.land, 2, 10, 80); break;
            case Islands: s.islands = step(e.islands, 5, 0, 100); break;
            case Rough: s.rough = step(e.rough, 5, 1, 100); break;
            case Lands: s.lands = s.lands ? 0 : 1; break;
            case Fractal:
            {
                // (round 378) none, then each template in turn
                const auto& all = fractal::Templates();
                int at = -1;
                for (size_t k = 0; k < all.size(); k++) if (all[k].name == s.fractal) at = int(k);
                const int n = int(all.size()) + 1;
                at = ((at + 1 + dir) % n + n) % n - 1;
                s.fractal = at < 0 ? std::string() : all[size_t(at)].name;
                break;
            }
            case FractalHow:
            {
                // what it does and how strongly, as one row: each use from 10% to 100%, then the next use
                const int power = s.fractalPower ? s.fractalPower : 50;
                int k = s.fractalUse * 10 + std::clamp((power + 5) / 10, 1, 10) - 1 + dir;
                k = (k % 30 + 30) % 30;
                s.fractalUse = k / 10;
                s.fractalPower = (k % 10 + 1) * 10;
                if (s.fractalPower == 50) s.fractalPower = 0;
                break;
            }
            default: break;
            }
            KeepSkirmishChoices(s);
            earthStatus.clear();
            // (the row stays focused, so the wheel goes on stepping it)
            reshow(screen ? static_cast<int>(static_cast<EarthMenu*>(screen.get())->Row()) : -1);
            return true;
        }
        case CmdEarthFile:
        {
            const auto seedFiles = SeedFiles(files);
            if (!seedFiles.empty())
            {
                earthFileAt = (earthFileAt + 1) % int(seedFiles.size());
                const std::filesystem::path& f = seedFiles[size_t(earthFileAt)];
                std::string line = ReadFileText(f);
                while (!line.empty() && (line.back() == '\n' || line.back() == '\r' || line.back() == ' ')) line.pop_back();
                if (auto parsed = skirmish::Parse(line); parsed && parsed->Multiverse())
                {
                    skirmish::Settings keep = SkirmishChoices();
                    skirmish::Settings s = *parsed;
                    s.faction = keep.faction; s.hour = keep.hour; s.size = keep.size; s.balance = keep.balance;
                    s.generation[0] = keep.generation[0]; s.generation[1] = keep.generation[1];
                    KeepSkirmishChoices(s);
                    earthStatus = enginetext::FillText(res.String(enginetext::EeFile), f.filename().string());
                }
                else earthStatus = f.filename().string() + ": ?";
            }
            reshow(-1);
            return true;
        }
        case CmdEarthDumpSeed:
        case CmdEarthDumpMod:
        {
            const skirmish::Settings s = EarthChoices();
            std::string where;
            const bool ok = command.id == CmdEarthDumpSeed ? DumpEarthSeed(s, where) : DumpEarthMod(s, where);
            earthStatus = ok ? enginetext::FillText(res.String(enginetext::EeWritten), where) : where;
            earthWarn = false;
            reshow(-1);
            return true;
        }
        case CmdEarthPack:
        {
            // (round 376, docs/MULTIVERSE.md "For the original game") the 30 sectors' battle maps made from the seed
            // into a MAPS.WoW and their scenery kept off the new water, in Multiverse\For the original game\<code>
            if (packJob) return true;
            const skirmish::Settings s = EarthChoices();
            namespace fs = std::filesystem;
            auto mapsFile = files.Resolve("MAPS\\MAPS.WoW");
            if (!mapsFile)
            {
                earthStatus = "MAPS\\MAPS.WoW ?";
                earthWarn = true;
                reshow(-1);
                return true;
            }
            std::map<int, std::string> maps = sectorMaps;
            // (the table's read as a game starts: from the menus, read here)
            if (maps.empty())
                if (auto obj = files.Resolve("OBJ.ojd"))
                {
                    try { maps = ObjOjd::LoadSectorMaps(ReadFileBytes(*obj)); }
                    catch (const std::exception&) {}
                }
            std::map<int, fs::path> nsb;
            for (int sector = 1; sector <= 30; sector++)
                if (auto f = files.Resolve("DAT\\" + std::to_string(sector) + ".nsb")) nsb[sector] = *f;
            const fs::path out = files.Root() / "Multiverse" / "For the original game" / skirmish::Code(s.seed);
            auto job = std::make_shared<PackJob>();
            job->where = out.string();
            packJob = job;
            earthStatus = enginetext::FillText(res.String(enginetext::EePacking), "1");
            earthWarn = false;
            const std::string line = skirmish::Describe(s);
            auto work = [job, s, line, from = *mapsFile, maps, nsb, out] {
                std::string failed;
                std::vector<std::string> notes;
                try
                {
                    Archive a(from);
                    std::vector<std::pair<std::string, std::vector<uint8_t>>> entries;
                    for (size_t i = 0; i < a.Entries().size(); i++) entries.emplace_back(a.Entries()[i].name, a.Read(i, true));
                    const package::Result r = package::PackMaps(entries, s.seed,
                        [&](int sector) { auto it = maps.find(sector); return it == maps.end() ? std::string() : it->second; },
                        [](int sector) { return warmap::OriginalGeography().landlocked[size_t(sector)]; },
                        [&](int sector) -> std::optional<std::vector<uint8_t>> {
                            auto it = nsb.find(sector);
                            if (it == nsb.end()) return std::nullopt;
                            return ReadFileBytes(it->second);
                        },
                        [&](int sector) { std::lock_guard<std::mutex> guard(job->lock); job->sector = sector; });
                    std::error_code ec;
                    fs::create_directories(out / "MAPS", ec);
                    fs::create_directories(out / "DAT", ec);
                    auto write = [](const fs::path& to, const std::vector<uint8_t>& bytes) {
                        std::ofstream o(to, std::ios::binary);
                        o.write(reinterpret_cast<const char*>(bytes.data()), std::streamsize(bytes.size()));
                        return bool(o);
                    };
                    if (!write(out / "MAPS" / "MAPS.WoW", r.maps)) failed = "can't write " + (out / "MAPS" / "MAPS.WoW").string();
                    for (const auto& [sector, bytes] : r.scenery) write(out / "DAT" / (std::to_string(sector) + ".nsb"), bytes);
                    std::ofstream readme(out / "README.txt", std::ios::binary);
                    readme << "WoW Engine - a Multiverse earth's battle maps, for the original game\r\n"
                              "===================================================================\r\n\r\n"
                              "Written by the earth editor (Skirmish, Experimental: Multiverse, Earth, Pack for the original game)\r\n"
                              "from the earth\r\n\r\n    " << line << "\r\n\r\n"
                              "MAPS\\MAPS.WoW holds each of the 30 sectors' battle maps (LANDnn.CLS and .ATM) made from its seed, as WoW\r\n"
                              "Engine makes them, and both sides' mini-maps of them (HMINnn and MMINnn.SPR); everything else in it is the\r\n"
                              "game's own. DAT\\<sector>.nsb is each sector's scenery without its bridges and without what would stand in\r\n"
                              "the new water. To play them in the original game (or WoWRevived): keep a copy of the game's MAPS and DAT\r\n"
                              "folders, then copy these over them. The original reads its maps only from MAPS.WoW, so the whole archive\r\n"
                              "goes. The war map is the original's: its sectors and their shapes are in WoW.exe (ENGINE_LIMITS.md).\r\n";
                    for (const std::string& n : r.notes) readme << "\r\nBeyond the original: " << n;
                    notes = r.notes;
                }
                catch (const std::exception& e) { failed = e.what(); }
                std::lock_guard<std::mutex> guard(job->lock);
                job->failed = failed;
                job->notes = std::move(notes);
                job->done = true;
            };
            // (WOWENGINE_EARTH_SYNC=1, the developer's: at once, for the headless checks)
            if (const char* sync = std::getenv("WOWENGINE_EARTH_SYNC"); sync && *sync == '1') { work(); PumpEarthPack(); return true; }
            std::thread(std::move(work)).detach();
            reshow(-1);
            return true;
        }
        case CmdEarthPick:
        {
            const int mx = command.param / 8192, my = command.param % 8192;
            const warmap::Geography* g = earthShown.get();
            if (!g || mx >= g->width || my >= g->height) return true;
            if (earthPicked < 0)
            {
                const int s = g->labels[size_t(my) * size_t(g->width) + size_t(mx)];
                if (s <= 0) return true;
                earthPicked = g->pointOf[size_t(s)];
                earthStatus = enginetext::FillText(res.String(enginetext::EePicked), g->names[size_t(s)]);
            }
            else
            {
                skirmish::Settings s = EarthChoices();
                auto moves = warmap::ParseMoves(s.moves);
                std::erase_if(moves, [&](const warmap::EarthSettings::Move& m) { return m.point == earthPicked; });
                moves.push_back({ earthPicked, mx, my });
                s.moves = warmap::MovesText(moves);
                KeepSkirmishChoices(s);
                earthPicked = -1;
                earthStatus = res.String(enginetext::EeMoved);
            }
            reshow(-1);
            return true;
        }
        case CmdEarthUndoMove:
        {
            skirmish::Settings s = EarthChoices();
            auto moves = warmap::ParseMoves(s.moves);
            earthPicked = -1;
            if (!moves.empty()) { moves.pop_back(); s.moves = warmap::MovesText(moves); KeepSkirmishChoices(s); earthStatus = res.String(enginetext::EeUndone); }
            reshow(-1);
            return true;
        }
        case CmdEarthPlay:
        {
            skirmish::Settings s = EarthChoices();
            KeepSkirmishChoices(s);
            skirmishReplay.reset();
            StartSkirmish(s);
            return true;
        }
        default:
            return false;
        }
    }
}
