// map editor, over the held battle): AI.ojd, the computer player's table, explained and edited record by record.
// The owner (round 489): "the AI and general ojd editor should be intuitive and easy to use, if possible where we can
// we should explain what sections of the AI.ojd means, how its bytes convert to rules for the AI to state machine
// follow etc ... applying the ruleset that every editor has a baseline default level constraint which is geared
// towards and aimed towards making edits work with the original games engine".
//
// Its pages (the view a page is shown by):
//   0                 the file: what it holds, the level kept to, check, use in this game, save, undo
//   0x10 + n          how AI.ojd is read, six pages (the records, the types, the sites, the AI's turn, building, limits)
//   0x100 + page      the unit types, each with its class and strength
//   0x20000 + record  a type: its class (what the computer does with it), strength, its records' bytes
//   0x2000 + side     a side's sectors, ten a page (the page in aiOjdSector's tens)
//   0x3000 + page     a side's sector's build sites (aiOjdSide, aiOjdSector); 0x60000 + sector its first page
//   0x40000 + record  a site: its type, its point(s), its record's bytes
//   0x50000 + page    a type picked (aiOjdPickFor: a site's record, -1 a type to add, -2 a site to add)
//   0x8000            the check: what's past the limits kept to
#include "frontend/FrontEnd.h"
#include "core/FileBytes.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>

#include <SDL3/SDL_log.h>

#include "core/EngineText.h"
#include "warmap/WarMap.h"

namespace wow
{
    namespace
    {
        constexpr int CmdAiEd = 0x9099;         // a page: param the view
        constexpr int CmdAiEdDo = 0x909A;       // an action: param below
        constexpr int CmdAiEdPick = 0x909B;     // a type picked: param the type
        constexpr int CmdAiEdEnter = 0x909C;    // Enter in a number's field: the page again (its note)
        enum Action { Level = 1, Apply, SaveMod, SaveToGame, Undo, Reload, CycleClass, RemoveType, RemoveSite, AddSite, AddType };
        constexpr int PerPage = 10;
        constexpr int ClassNames[8] = { 0, enginetext::AeClass1, enginetext::AeClass2, enginetext::AeClass3, enginetext::AeClass4,
                                        enginetext::AeClass5, enginetext::AeClass6, enginetext::AeClass7 };
        constexpr int ClassAbout[8] = { 0, enginetext::AeAbout1, enginetext::AeAbout2, enginetext::AeAbout3, enginetext::AeAbout4,
                                        enginetext::AeAbout5, enginetext::AeAbout6, enginetext::AeAbout7 };
        // a record's bytes as the menus show them: the game's font has no '|', so the fields are split by '/'
        std::string Shown(std::string bytes) { std::replace(bytes.begin(), bytes.end(), '|', '/'); return bytes; }
        bool IsFence(int type) { return type >= 451 && type <= 456; }
        bool ParseNumber(const std::string& text, int& value)
        {
            if (text.empty() || text.size() > 6) return false;
            char* end = nullptr;
            const long v = std::strtol(text.c_str(), &end, 10);
            if (!end || *end) return false;
            value = int(v);
            return true;
        }
    }

    // Ctrl+F7: the file the game reads (a mod's, or the game's own) opened once and kept while it's edited
    void FrontEnd::OpenAiEditor()
    {
        const int from = screen ? screen->Id() : 0x9054;
        if (from == BattleMap::Id)
        {
            battleMap = std::move(screen);
            aiOjdBack = BattleMap::MenuCommand;
            aiOjdBackScreen = BattleMap::Id;
        }
        else if (from != CmdAiEd)
        {
            if (from == WarMap::Id) warMap.reset(screen.release());
            aiOjdBack = aiOjdBackScreen = from;
        }
        LoadAiOjd();
        ShowAiEditor(0);
    }

    void FrontEnd::LoadAiOjd()
    {
        if (aiOjdUnits.empty())
            if (auto obj = files.Resolve("OBJ.ojd"))
                try { aiOjdUnits = ObjOjd::LoadUnits(ReadFileBytes(*obj)); } catch (const std::exception&) {}
        if (!aiOjd)
        {
            aiOjdNote.clear();
            if (auto ai = files.Resolve("AI.ojd"))
                try { aiOjd = AiOjd::Parse(ReadFileBytes(*ai)); SDL_Log("AI editor: %s, %zu records", ai->string().c_str(), aiOjd->records.size()); }
                catch (const std::exception& e) { aiOjdNote = enginetext::FillText(res.String(enginetext::AeNoFile), e.what()); }
            else aiOjdNote = enginetext::FillText(res.String(enginetext::AeNoFile), "AI.ojd");
        }
    }

    void FrontEnd::ShowAiEditor(int view)
    {
        aiOjdView = view;
        aiOjdArmed = false;
        Show(AiEditorMenu(view));
    }

    std::unique_ptr<Screen> FrontEnd::AiEditorMenu(int view)
    {
        // (round 506) 10 a page, more in an editor filling the window ([Editor] "Full window"; [Menu pages] "AI editor rows" caps it)
        const int PerPage = PageRows(10, "AI editor");
        // (round 491: opened from the TEXT, OBJ or SFX editor over the battle, over it too)
        const bool overBattle = (aiOjdBack == BattleMap::MenuCommand || (aiOjdBack == 0x909D && ojdLeave == BattleMap::MenuCommand)) &&
                                dynamic_cast<const BattleMap*>(battleMap.get());
        auto m = overBattle ? std::make_unique<Menu>(CmdAiEd, res, settings.colours, 0, 0x2F0) : NewMenu(CmdAiEd);
        auto name = [this](int type) {
            auto u = aiOjdUnits.find(type);
            std::string n = u != aiOjdUnits.end() && u->second.nameText ? res.String(u->second.nameText) : std::string();
            return n.empty() ? "type " + std::to_string(type) : n + " (" + std::to_string(type) + ")";
        };
        auto shortened = [](std::string t, size_t most = 46) { if (t.size() > most) { t.resize(most - 3); t += "..."; } return t; };
        auto note = [&]() { if (!aiOjdNote.empty()) m->AddTextBlock(m->WrapBlock(aiOjdNote)); };
        // a page's way back: the bottom button and Escape to the page above it (the file's page out of the editor)
        auto finish = [&](int up) {
            note();
            if (up < 0)
            {
                m->AddBottomButton(aiOjdBack, 0x40F);
                m->SetPrevious(aiOjdBackScreen);
            }
            else
            {
                m->AddBottomButtonText(CmdAiEd, res.String(enginetext::AeBack));
                m->SetPrevious(CmdAiEd);
            }
        };
        const AiOjd::Limits limits = AiOjd::LimitsFor(aiOjdOriginal);
        if (!aiOjd)
        {
            m->AddHeadingText(res.String(enginetext::AeHeading));
            finish(-1);
            return m;
        }
        AiOjd& doc = *aiOjd;

        // the file
        if (view == 0)
        {
            m->AddHeadingText(res.String(enginetext::AeHeading));
            const int sites = doc.SiteCount(0) + doc.SiteCount(1);
            std::string counts = enginetext::FillText(res.String(enginetext::AeCounts), std::to_string(doc.Types().size()));
            counts = enginetext::FillText(counts, std::to_string(sites));
            m->AddTextBlock(m->WrapBlock(enginetext::FillText(res.String(enginetext::AeSummary), counts)));
            m->AddButtonText(CmdAiEd, res.String(enginetext::AeHow), 0x11);
            m->AddButtonText(CmdAiEd, enginetext::FillText(res.String(enginetext::AeTypes), std::to_string(doc.Types().size())), 0x100);
            for (int side = 0; side < 2; side++)
            {
                std::string row = enginetext::FillText(res.String(enginetext::AeSitesOf), res.String(side ? enginetext::AeSideMartians : enginetext::AeSideHumans));
                m->AddButtonText(CmdAiEd, enginetext::FillText(row, std::to_string(doc.SiteCount(side))), 0x2000 + side);
            }
            m->AddButtonText(CmdAiEdDo, res.String(aiOjdOriginal ? enginetext::AeLevelOriginal : enginetext::AeLevelEngine), Level);
            if (!aiOjdOriginal) m->WarnLast();
            m->AddButtonText(CmdAiEd, res.String(enginetext::AeCheck), 0x8000);
            if (ActiveWarMap()) m->AddButtonText(CmdAiEdDo, res.String(enginetext::AeApply), Apply);
            m->AddButtonText(CmdAiEdDo, res.String(enginetext::UrSave), SaveMod);
            m->AddButtonText(CmdAiEdDo, res.String(enginetext::AeSaveGame), SaveToGame);
            if (!aiOjdUndo.empty()) m->AddButtonText(CmdAiEdDo, res.String(enginetext::AeUndo), Undo);
            m->AddButtonText(CmdAiEdDo, res.String(enginetext::AeReload), Reload);
            finish(-1);
            return m;
        }
        // how it's read, six pages
        if (view >= 0x11 && view <= 0x16)
        {
            constexpr int Pages[6] = { enginetext::AeHow1, enginetext::AeHow2, enginetext::AeHow3, enginetext::AeHow4, enginetext::AeHow5, enginetext::AeHow6 };
            const int n = view - 0x11;
            m->AddHeadingText(res.String(enginetext::AeHow) + " (" + std::to_string(n + 1) + "/6)");
            m->AddTextBlock(m->WrapBlock(res.String(Pages[n])));
            if (n == 0 && !doc.records.empty())
            {
                // the file's first record, as it is: the bytes and what they say
                const AiOjd::Record& r = doc.records[0];
                m->AddTextBlock(m->WrapBlock(enginetext::FillText(res.String(enginetext::AeBytes), Shown(doc.Bytes(0))) + "  = line " +
                                             std::to_string(r.line) + ", opcode " + std::to_string(r.op) + ", " + std::to_string(r.words.empty() ? 0 : r.words[0])));
            }
            m->AddButtonText(CmdAiEd, res.String(enginetext::AeNext), n == 5 ? 0x11 : view + 1);
            finish(0);
            return m;
        }
        // the types
        if (view >= 0x100 && view < 0x2000)
        {
            const auto types = doc.Types();
            const int pages = std::max(1, int((types.size() + PerPage - 1) / PerPage));
            const int page = std::clamp(view - 0x100, 0, pages - 1);
            m->AddHeadingText(enginetext::FillText(res.String(enginetext::AeTypes), std::to_string(types.size())) + " " +
                              std::to_string(page + 1) + "/" + std::to_string(pages));
            for (size_t i = size_t(page) * PerPage; i < types.size() && i < size_t(page + 1) * PerPage; i++)
            {
                const auto& t = types[i];
                const int cls = t.classRecord >= 0 ? doc.records[size_t(t.classRecord)].words[0] : 0;
                const int strength = t.strengthRecord >= 0 ? doc.records[size_t(t.strengthRecord)].words[0] : 0;
                const std::string clsName = cls >= 1 && cls <= 7 ? res.String(ClassNames[cls]) : std::to_string(cls);
                m->AddButtonText(CmdAiEd, shortened(name(t.type) + ": " + clsName + ", " + std::to_string(strength)), 0x20000 + int(t.record));
            }
            if (pages > 1) m->AddButtonText(CmdAiEd, res.String(enginetext::EdMoreTypes), 0x100 + (page + 1) % pages);
            m->AddButtonText(CmdAiEdDo, res.String(enginetext::AeAddType), AddType);
            finish(0);
            return m;
        }
        // a type
        if (view >= 0x20000 && view < 0x30000)
        {
            const size_t rec = size_t(view - 0x20000);
            const auto types = doc.Types();
            auto t = std::find_if(types.begin(), types.end(), [&](const AiOjd::TypeEntry& e) { return e.record == rec; });
            if (t == types.end()) return AiEditorMenu(0x100);
            m->AddHeadingText(shortened(name(t->type), 40));
            const int cls = t->classRecord >= 0 ? doc.records[size_t(t->classRecord)].words[0] : 0;
            const std::string clsName = cls >= 1 && cls <= 7 ? res.String(ClassNames[cls]) : std::to_string(cls);
            m->AddButtonText(CmdAiEdDo, enginetext::FillText(res.String(enginetext::AeClass), clsName), CycleClass);
            if (cls >= 1 && cls <= 7) m->AddTextBlock(m->WrapBlock(res.String(ClassAbout[cls])));
            if (t->strengthRecord >= 0)
            {
                const int strengthRec = t->strengthRecord;
                m->AddTextBlock(m->WrapBlock(enginetext::FillText(res.String(enginetext::AeStrength), std::to_string(limits.maxStrength))));
                const int s = doc.records[size_t(strengthRec)].words[0];
                m->AddTextEntry(std::to_string(s), 6, CmdAiEdEnter, [this, strengthRec](const std::string& typed) {
                    int v = 0;
                    const AiOjd::Limits l = AiOjd::LimitsFor(aiOjdOriginal);
                    if (!aiOjd || !ParseNumber(typed, v)) return;
                    if (v < 0 || v > l.maxStrength) { aiOjdNote = enginetext::FillText(res.String(enginetext::AeOutOfRange), typed); return; }
                    if (!aiOjdArmed) { aiOjdUndo.push_back(*aiOjd); aiOjdArmed = true; }
                    aiOjd->records[size_t(strengthRec)].words[0] = int16_t(v);
                    aiOjdNote.clear();
                });
                m->CaretAtEnd();
                const float human = ini.GetFloat("Tweak", "AI strength table Human multiplier", 1.0f);
                const float martian = ini.GetFloat("Tweak", "AI strength table Martian multiplier", 2.0f);
                std::string is = enginetext::FillText(res.String(enginetext::AeStrengthIs), std::to_string(int(int16_t(int(double(s) * double(human))))));
                m->AddTextBlock(m->WrapBlock(enginetext::FillText(is, std::to_string(int(int16_t(int(double(s) * double(martian))))))));
            }
            std::string bytes;
            for (int r : { int(t->record), t->classRecord, t->strengthRecord })
                if (r >= 0) bytes += (bytes.empty() ? "" : "\n") + Shown(doc.Bytes(size_t(r))) + "  opcode " + std::to_string(doc.records[size_t(r)].op);
            m->AddTextBlock(m->WrapBlock(enginetext::FillText(res.String(enginetext::AeBytes), "") + "\n" + bytes));
            // (round 491) the type's OBJ.ojd entry in the OBJ editor (Ctrl+F9)
            m->AddButtonText(0x909D, enginetext::FillText(res.String(enginetext::OdGoUnit), std::to_string(t->type)), OjdGroupView(OjdFile::Obj, OjdFile::Unit, t->type));
            m->AddButtonText(CmdAiEdDo, res.String(enginetext::AeRemoveType), RemoveType);
            m->AddBottomButtonText(CmdAiEd, res.String(enginetext::AeBack));
            m->SetPrevious(CmdAiEd);
            note();
            return m;
        }
        // a side's sectors
        if (view >= 0x2000 && view < 0x2002)
        {
            aiOjdSide = view - 0x2000;
            const int pages = (limits.maxSector + PerPage - 1) / PerPage;
            const int page = std::clamp((aiOjdSector - 1) / PerPage, 0, pages - 1);
            std::string heading = enginetext::FillText(res.String(enginetext::AeSitesOf), res.String(aiOjdSide ? enginetext::AeSideMartians : enginetext::AeSideHumans));
            m->AddHeadingText(enginetext::FillText(heading, std::to_string(doc.SiteCount(aiOjdSide))));
            for (int sector = page * PerPage + 1; sector <= std::min(limits.maxSector, (page + 1) * PerPage); sector++)
            {
                std::string row = enginetext::FillText(res.String(enginetext::AeSector), std::to_string(sector));
                m->AddButtonText(CmdAiEd, enginetext::FillText(row, std::to_string(doc.Sites(aiOjdSide, sector).size())), 0x60000 + sector);
            }
            // (the next ten sectors: the page kept in aiOjdSector)
            m->AddButtonText(CmdAiEdDo, res.String(enginetext::EdMoreTypes), 100 + ((page + 1) % pages) * PerPage + 1);
            finish(0);
            return m;
        }
        // a sector's sites
        if (view >= 0x60000 && view < 0x70000) { aiOjdSector = view - 0x60000; view = 0x3000; aiOjdView = view; }
        if (view >= 0x3000 && view < 0x8000)
        {
            const int page0 = view - 0x3000;
            const std::vector<size_t> sites = doc.Sites(aiOjdSide, aiOjdSector);
            const int pages = std::max(1, int((sites.size() + PerPage - 1) / PerPage));
            const int page = std::clamp(page0, 0, pages - 1);
            std::string heading = enginetext::FillText(res.String(enginetext::AeSector), std::to_string(aiOjdSector));
            m->AddHeadingText(enginetext::FillText(heading, std::to_string(sites.size())) + " " + std::to_string(page + 1) + "/" + std::to_string(pages));
            for (size_t i = size_t(page) * PerPage; i < sites.size() && i < size_t(page + 1) * PerPage; i++)
            {
                const AiOjd::Record& r = doc.records[sites[i]];
                std::string at = std::to_string(r.words[1]) + ", " + std::to_string(r.words[2]);
                if (r.op == 6) at += " to " + std::to_string(r.words[3]) + ", " + std::to_string(r.words[4]);
                m->AddButtonText(CmdAiEd, shortened(name(r.words[0]) + "  " + at), 0x40000 + int(sites[i]));
            }
            if (pages > 1) m->AddButtonText(CmdAiEd, res.String(enginetext::EdMoreTypes), 0x3000 + (page + 1) % pages);
            m->AddButtonText(CmdAiEdDo, res.String(enginetext::AeAddSite), AddSite);
            m->AddBottomButtonText(CmdAiEd, res.String(enginetext::AeBack));
            m->SetPrevious(CmdAiEd);
            note();
            return m;
        }
        // a site
        if (view >= 0x40000 && view < 0x50000)
        {
            const size_t rec = size_t(view - 0x40000);
            if (rec >= doc.records.size() || (doc.records[rec].op != 5 && doc.records[rec].op != 6)) return AiEditorMenu(0x3000);
            const AiOjd::Record& r = doc.records[rec];
            m->AddHeadingText(shortened(name(r.words[0]), 40));
            aiOjdPickFor = int(rec);
            m->AddButtonText(CmdAiEd, enginetext::FillText(res.String(enginetext::AeSiteType), shortened(name(r.words[0]), 34)), 0x50000);
            static const char* Labels[5] = { "", "x", "y", "x2", "y2" };
            for (size_t w = 1; w < r.words.size(); w++)
            {
                m->AddTextBlock(enginetext::FillText(res.String(enginetext::AePoint), Labels[w]));
                m->AddTextEntry(std::to_string(r.words[w]), 6, CmdAiEdEnter, [this, rec, w](const std::string& typed) {
                    int v = 0;
                    if (!aiOjd || rec >= aiOjd->records.size() || !ParseNumber(typed, v)) return;
                    if (v < 0 || v > 32767) { aiOjdNote = enginetext::FillText(res.String(enginetext::AeOutOfRange), typed); return; }
                    if (!aiOjdArmed) { aiOjdUndo.push_back(*aiOjd); aiOjdArmed = true; }
                    aiOjd->records[rec].words[w] = int16_t(v);
                    aiOjdNote.clear();
                });
                m->CaretAtEnd();
            }
            std::string about = enginetext::FillText(res.String(enginetext::AeSiteAbout), name(r.words[0]));
            m->AddTextBlock(m->WrapBlock(enginetext::FillText(about, std::to_string(aiOjdSector))));
            m->AddTextBlock(m->WrapBlock(enginetext::FillText(res.String(enginetext::AeBytes), Shown(doc.Bytes(rec)))));
            m->AddButtonText(CmdAiEdDo, res.String(enginetext::AeRemoveSite), RemoveSite);
            m->AddBottomButtonText(CmdAiEd, res.String(enginetext::AeBack));
            m->SetPrevious(CmdAiEd);
            note();
            return m;
        }
        // a type picked: a site's (the side's own buildings that are their own base type: the game matches a site to
        // a building's base type, 0x4411B0), or a type to add (the unit types the file hasn't, within the table)
        if (view >= 0x50000 && view < 0x60000)
        {
            std::vector<int> choices;
            const auto types = doc.Types();
            for (const auto& [type, u] : aiOjdUnits)
            {
                if (!u.nameText || type == 59) continue;
                if (aiOjdPickFor == -1)
                {
                    if (type > limits.maxType) continue;
                    if (std::any_of(types.begin(), types.end(), [&](const AiOjd::TypeEntry& e) { return e.type == type; })) continue;
                    if (u.faction > 1) continue;
                }
                else
                {
                    if (u.category < 2 || u.faction != aiOjdSide) continue;
                    if (u.baseType && u.baseType != type) continue;
                    if (aiOjdOriginal && aiOjdPickFor >= 0 && size_t(aiOjdPickFor) < doc.records.size() &&
                        (doc.records[size_t(aiOjdPickFor)].op == 6) != IsFence(type)) continue;   // (a fence stays a fence)
                }
                choices.push_back(type);
            }
            const int pages = std::max(1, int((choices.size() + PerPage - 1) / PerPage));
            const int page = std::clamp(view - 0x50000, 0, pages - 1);
            m->AddHeadingText(res.String(enginetext::AePickType) + " " + std::to_string(page + 1) + "/" + std::to_string(pages));
            for (size_t i = size_t(page) * PerPage; i < choices.size() && i < size_t(page + 1) * PerPage; i++)
                m->AddButtonText(CmdAiEdPick, shortened(name(choices[i])), choices[i]);
            if (pages > 1) m->AddButtonText(CmdAiEd, res.String(enginetext::EdMoreTypes), 0x50000 + (page + 1) % pages);
            m->AddBottomButtonText(CmdAiEd, res.String(enginetext::AeBack));
            m->SetPrevious(CmdAiEd);
            note();
            return m;
        }
        // the check
        if (view == 0x8000)
        {
            m->AddHeadingText(res.String(enginetext::AeCheck));
            m->AddTextBlock(m->WrapBlock(res.String(aiOjdOriginal ? enginetext::AeLevelOriginal : enginetext::AeLevelEngine)));
            const std::vector<std::string> problems = doc.Problems(aiOjdOriginal);
            if (problems.empty()) m->AddTextBlock(m->WrapBlock(res.String(enginetext::AeCheckOk)));
            else
            {
                std::string text = enginetext::FillText(res.String(enginetext::AeProblems), std::to_string(problems.size()));
                for (size_t i = 0; i < problems.size() && i < 6; i++) text += "\n" + problems[i];
                m->AddTextBlock(m->WrapBlock(text));
            }
            finish(0);
            return m;
        }
        return AiEditorMenu(0);
    }

    bool FrontEnd::AiEditorCommand(const Command& command)
    {
        switch (command.id)
        {
        case CmdAiEd:
            if (!aiOjd || !screen || screen->Id() != CmdAiEd) { OpenAiEditor(); if (command.param == 0) return true; }
            ShowAiEditor(command.param);
            return true;
        case CmdAiEdEnter:
            ShowAiEditor(aiOjdView);
            return true;
        case CmdAiEdPick:
        {
            if (!aiOjd) return true;
            aiOjdUndo.push_back(*aiOjd);
            const AiOjd::Limits l = AiOjd::LimitsFor(aiOjdOriginal);
            if (aiOjdPickFor == -1)
            {
                // a new type: a combat unit at strength 10 to start from, as most of the file's are
                const size_t rec = aiOjd->AddType(command.param, 1, 10);
                SDL_Log("AI editor: type %d added", command.param);
                ShowAiEditor(0x20000 + int(rec));
            }
            else if (aiOjdPickFor == -2)
            {
                // a new site: in the view's middle when this sector's battle is behind the editor, else beside the
                // sector's last site (or the map's near corner)
                int x = 1000, y = 1000;
                const std::vector<size_t> sites = aiOjd->Sites(aiOjdSide, aiOjdSector);
                if (!sites.empty()) { x = aiOjd->records[sites.back()].words[1] + 64; y = aiOjd->records[sites.back()].words[2]; }
                if (const BattleMap* bm = dynamic_cast<const BattleMap*>(battleMap.get()); bm && bm->EditorSector() == aiOjdSector)
                    bm->EditorViewMiddle(x, y);
                x = std::clamp(x, 0, 32767 - 200);
                y = std::clamp(y, 0, 32767);
                const bool two = IsFence(command.param) || !l.fencesOnlyTwoPoint ? IsFence(command.param) : false;
                const size_t rec = aiOjd->AddSite(aiOjdSide, aiOjdSector, command.param, x, y, two, x + 200, y);
                SDL_Log("AI editor: a site for type %d added in sector %d (%s) at %d,%d", command.param, aiOjdSector, aiOjdSide ? "Martians" : "Humans", x, y);
                ShowAiEditor(0x40000 + int(rec));
            }
            else if (size_t(aiOjdPickFor) < aiOjd->records.size())
            {
                aiOjd->records[size_t(aiOjdPickFor)].words[0] = int16_t(command.param);
                ShowAiEditor(0x40000 + aiOjdPickFor);
            }
            return true;
        }
        case CmdAiEdDo:
        {
            if (!aiOjd && command.param != Reload) return true;
            const int view = aiOjdView;
            aiOjdNote.clear();
            // (a sector page's More: the next ten sectors)
            if (command.param > 100) { aiOjdSector = command.param - 100; ShowAiEditor(0x2000 + aiOjdSide); return true; }
            // (round 491) a replay playing: nothing saved or put in the game
            if ((command.param == Apply || command.param == SaveMod || command.param == SaveToGame) && SavesRefused(&aiOjdNote)) { ShowAiEditor(view); return true; }
            if (command.param != SaveToGame) originalWarned.clear();     // (round 493: a warning holds for the next choice only)
            switch (command.param)
            {
            case Level:
                aiOjdOriginal = !aiOjdOriginal;
                break;
            case Apply:
                aiOjdNote = res.String(ApplyAiOjdToGame(aiOjd->Write()) ? enginetext::AeApplied : enginetext::EdsNoGame);
                break;
            case SaveMod:
            {
                namespace fs = std::filesystem;
                const fs::path mod = files.Root() / "Mods" / "AI editor";
                std::error_code ec;
                fs::create_directories(mod, ec);
                const std::vector<uint8_t> bytes = aiOjd->Write();
                std::ofstream out(mod / "AI.ojd", std::ios::binary);
                out.write(reinterpret_cast<const char*>(bytes.data()), std::streamsize(bytes.size()));
                if (!fs::exists(mod / "mod.txt"))
                {
                    std::ofstream about(mod / "mod.txt", std::ios::binary);
                    about << "name = AI editor\r\nabout = AI.ojd changed in the engine's AI editor\r\n";
                }
                aiOjdNote = out ? enginetext::FillText(res.String(enginetext::UrSaved), mod.string()) : "can't write " + mod.string();
                SDL_Log("AI editor: saved as a mod, %s", mod.string().c_str());
                break;
            }
            case SaveToGame:
            {
                // only what the original loads: the check at the original's level must be clean
                const std::vector<std::string> problems = aiOjd->Problems(true);
                if (!problems.empty())
                {
                    aiOjdNote = enginetext::FillText(res.String(enginetext::AeProblems), std::to_string(problems.size())) + "\n" + problems[0];
                    break;
                }
                namespace fs = std::filesystem;
                fs::path game = files.Root() / "AI.ojd";
                std::error_code ec;
                for (const auto& e : fs::directory_iterator(files.Root(), ec))
                    if (EqualsNoCase(e.path().filename().string(), "AI.ojd")) game = e.path();
                const fs::path kept = game.parent_path() / "AI.ojd.original";
                // (round 493) the game's own AI.ojd replaced: said first, chosen again to go ahead
                if (fs::exists(game) && OriginalExportWarn("put AI.ojd",
                        enginetext::FillText(enginetext::FillText(res.String(fs::exists(kept) ? enginetext::ExReplaceKept : enginetext::ExReplace), game.filename().string()), kept.filename().string()), aiOjdNote))
                    break;
                if (fs::exists(game) && !fs::exists(kept)) fs::copy_file(game, kept, ec);
                const std::vector<uint8_t> bytes = aiOjd->Write();
                std::ofstream out(game, std::ios::binary);
                out.write(reinterpret_cast<const char*>(bytes.data()), std::streamsize(bytes.size()));
                aiOjdNote = out ? enginetext::FillText(res.String(enginetext::AeSavedGame), game.string()) : "can't write " + game.string();
                SDL_Log("AI editor: written to %s", game.string().c_str());
                break;
            }
            case Undo:
                if (!aiOjdUndo.empty()) { aiOjd = aiOjdUndo.back(); aiOjdUndo.pop_back(); }
                else aiOjdNote = res.String(enginetext::PlNoUndo);
                ShowAiEditor(0);
                return true;
            case Reload:
                aiOjd.reset();
                aiOjdUndo.clear();
                OpenAiEditor();
                return true;
            case CycleClass:
                if (view >= 0x20000 && view < 0x30000)
                {
                    const auto types = aiOjd->Types();
                    for (const auto& t : types)
                        if (int(t.record) == view - 0x20000)
                        {
                            const AiOjd::Limits l = AiOjd::LimitsFor(true);
                            aiOjdUndo.push_back(*aiOjd);
                            if (t.classRecord < 0) break;
                            int16_t& c = aiOjd->records[size_t(t.classRecord)].words[0];
                            c = int16_t(c >= l.maxClass || c < l.minClass ? l.minClass : c + 1);
                        }
                }
                break;
            case RemoveType:
                if (view >= 0x20000 && view < 0x30000)
                {
                    aiOjdUndo.push_back(*aiOjd);
                    aiOjd->RemoveType(size_t(view - 0x20000));
                    ShowAiEditor(0x100);
                    return true;
                }
                break;
            case RemoveSite:
                if (view >= 0x40000 && view < 0x50000)
                {
                    aiOjdUndo.push_back(*aiOjd);
                    aiOjd->RemoveSite(size_t(view - 0x40000));
                    ShowAiEditor(0x3000);
                    return true;
                }
                break;
            case AddSite:
                aiOjdPickFor = -2;
                ShowAiEditor(0x50000);
                return true;
            case AddType:
                aiOjdPickFor = -1;
                ShowAiEditor(0x50000);
                return true;
            }
            ShowAiEditor(view);
            return true;
        }
        default:
            return false;
        }
    }
}
