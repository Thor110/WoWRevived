// Ctrl+F10 SFX.ojd: three editors, each with its own pages for what its file is (a text by its number, spoken with a
// sound; a unit type by its name, with its AI.ojd entry; a sound with its samples, played), over one record core
// (core/OjdFile.h) and one way back through all of them (a link from one editor to another is a page like any
// other: Back returns to it).
// The owner (round 490): "as there are only four ojds, we may as well have them each work together but also have
// their own unique differences, text, ai, obj and sfx are the four that exist, text and sfx are mostly just lists but
// there are some unique properties amongst them all"; then: "having unique editors might make more sense, as they
// all serve unique purposes and have unique properties and we only have f9-12 left ... but the behind the scenes
// stuff can be somewhat shared".
//
// A page is a CmdOjdView param: 0x40000000 | kind << 28 | type << 25 | value (25 bits), type:
//   0 the file             1 a list (section << 16 | page)    2 a group (its kind << 21 | page << 16 | key + 32768)
//   3 a record (field page << 20 | record)   4 the check   5 an opcode to add (page)   6 how it's read (page)
#include "frontend/FrontEnd.h"
#include "core/FileBytes.h"

#include <algorithm>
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
        constexpr int CmdOjdView = 0x909D;     // a page (above); 0: the page shown again
        constexpr int CmdOjdDo = 0x909E;       // kind << 28 | action << 20 | arg
        constexpr int CmdOjdEnter = 0x909F;    // Enter in a field
        constexpr int CmdOjdBack = 0x90A0;     // the page before (or out)
        constexpr int CmdAiEd = 0x9099;
        constexpr int Flag = 0x40000000;
        enum Type { Home = 0, List, GroupPage, RecordPage, Check, AddOp, How };
        enum Action { Level = 1, SaveMod, SaveToGame, Undo, Reload, CopyRec, RemoveRec, AddRec, Play, OpenAi, StartAdd };
        int ViewOf(int kind, int type, int value) { return Flag | kind << 28 | type << 25 | (value & 0x1FFFFFF); }
        int KindOf(int view) { return (view >> 28) & 3; }
        int TypeOf(int view) { return (view >> 25) & 7; }
        int ValueOf(int view) { return view & 0x1FFFFFF; }
        int DoOf(int kind, int action, int arg) { return kind << 28 | action << 20 | (arg & 0xFFFFF); }
        constexpr int PerPage = 7;
        constexpr int FieldsPerPage = 4;

        // each editor's lists: the group kind it lists and its heading
        struct Section { OjdFile::GroupKind kind; int text; };
        std::vector<Section> SectionsOf(int kind)
        {
            switch (kind)
            {
            case OjdFile::Text: return { { OjdFile::TextId, enginetext::OdTexts } };
            case OjdFile::Obj: return { { OjdFile::Unit, enginetext::OdUnits }, { OjdFile::GraphicsId, enginetext::OdGraphics }, { OjdFile::Sector, enginetext::OdSectors },
                                        { OjdFile::DayTime, enginetext::OdDayTimes }, { OjdFile::Arrow, enginetext::OdArrows }, { OjdFile::Setting, enginetext::OdSettings } };
            case OjdFile::Sfx: return { { OjdFile::Sound, enginetext::OdSounds }, { OjdFile::Setting, enginetext::OdSettings } };
            default: return {};
            }
        }
        int HeadOf(int kind) { return kind == OjdFile::Text ? enginetext::OdHeadText : kind == OjdFile::Obj ? enginetext::OdHeadObj : enginetext::OdHeadSfx; }
        const char* ModOf(int kind) { return kind == OjdFile::Text ? "TEXT editor" : kind == OjdFile::Obj ? "OBJ editor" : "SFX editor"; }
        std::string Shortened(std::string t, size_t most = 44) { if (t.size() > most) { t.resize(most - 3); t += "..."; } return t; }
    }

    int FrontEnd::OjdGroupView(int kind, int groupKind, int key) { return ViewOf(kind, GroupPage, groupKind << 21 | ((key + 32768) & 0xFFFF)); }

    OjdFile* FrontEnd::OjdDoc(int kind)
    {
        if (kind < 0 || kind >= OjdFile::Kinds || kind == OjdFile::Ai) return nullptr;
        OjdEditor& ed = ojdEd[size_t(kind)];
        if (!ed.doc)
        {
            const char* name = OjdFile::FileName(OjdFile::Kind(kind));
            if (auto f = files.Resolve(name))
                try { ed.doc = OjdFile::Parse(OjdFile::Kind(kind), ReadFileBytes(*f)); SDL_Log("OJD editors: %s, %zu records", f->string().c_str(), ed.doc->records.size()); }
                catch (const std::exception& e) { ed.note = enginetext::FillText(res.String(enginetext::OdNoFile), e.what()); }
            else ed.note = enginetext::FillText(res.String(enginetext::OdNoFile), name);
        }
        return ed.doc ? &*ed.doc : nullptr;
    }

    // Ctrl+F8 / F9 / F10: from another editor, or over the battle map editor's battle
    void FrontEnd::OpenOjdEditor(int kind, int view)
    {
        const int from = screen ? screen->Id() : 0x9054;
        if (from == BattleMap::Id)
        {
            battleMap = std::move(screen);
            ojdLeave = BattleMap::MenuCommand;
            ojdHistory.clear();
        }
        else if (from != CmdOjdView)
        {
            if (from == WarMap::Id) warMap.reset(screen.release());
            ojdLeave = from;
            ojdHistory.clear();
        }
        OjdDoc(kind);
        ShowOjd(view ? view : ViewOf(kind, Home, 0), from == CmdOjdView);
    }

    void FrontEnd::ShowOjd(int view, bool push)
    {
        if (push && ojdView && ojdView != view) { ojdHistory.push_back(ojdView); if (ojdHistory.size() > 100) ojdHistory.erase(ojdHistory.begin()); }
        ojdView = view;
        ojdEd[size_t(KindOf(view))].armed = false;
        Show(OjdEditorMenu(view));
    }

    std::unique_ptr<Screen> FrontEnd::OjdEditorMenu(int view)
    {
        // (round 506) 7 a page, more in an editor filling the window ([Editor] "Full window"; [Menu pages] "OJD editor rows" caps it)
        const int PerPage = PageRows(7, "OJD editor");
        const int kind = KindOf(view), type = TypeOf(view), value = ValueOf(view);
        OjdEditor& ed = ojdEd[size_t(kind)];
        const bool overBattle = ojdLeave == BattleMap::MenuCommand && dynamic_cast<const BattleMap*>(battleMap.get());
        auto m = overBattle ? std::make_unique<Menu>(CmdOjdView, res, settings.colours, 0, 0x2F0) : NewMenu(CmdOjdView);
        auto finish = [&]() {
            if (!ed.note.empty()) m->AddTextBlock(m->WrapBlock(ed.note));
            if (type == Home && ojdHistory.empty()) m->AddBottomButton(CmdOjdBack, 0x40F);
            else m->AddBottomButtonText(CmdOjdBack, res.String(enginetext::AeBack));
            m->SetPrevious(CmdOjdBack);
        };
        OjdFile* docp = OjdDoc(kind);
        if (!docp)
        {
            m->AddHeadingText(res.String(HeadOf(kind)));
            finish();
            return m;
        }
        OjdFile& doc = *docp;
        const std::vector<OjdFile::Group> groups = doc.GroupsOf();
        auto recordsOf = [&](OjdFile::GroupKind gk, int key) {
            std::vector<size_t> out;
            for (size_t i = 0; i < groups.size(); i++) if (groups[i].kind == gk && groups[i].key == key) out.push_back(i);
            return out;
        };
        auto fill = [&](int text, const std::string& a) { return enginetext::FillText(res.String(text), a); };
        auto fill2 = [&](int text, const std::string& a, const std::string& b) { return enginetext::FillText(enginetext::FillText(res.String(text), a), b); };
        // what other files say: a text (TEXT.ojd as it's being edited), a unit type's name (OBJ.ojd's 21)
        auto textOf = [&](int id) -> std::string {
            if (OjdFile* t = OjdDoc(OjdFile::Text))
            {
                std::string found;
                for (size_t i = 0; i < t->records.size(); i++)
                    if (t->records[i].op <= 2 && t->Number(i, 0) == id) { found = t->Values(i)[1]; if (t->records[i].op == 2) break; }
                if (!found.empty()) return found;
            }
            return res.String(id);
        };
        auto unitName = [&](int unit) -> std::string {
            OjdFile* o = kind == OjdFile::Obj ? &doc : OjdDoc(OjdFile::Obj);
            if (!o) return {};
            const auto& g = kind == OjdFile::Obj ? groups : o->GroupsOf();
            for (size_t i = 0; i < g.size(); i++)
                if (g[i].kind == OjdFile::Unit && g[i].key == unit && o->records[i].op == 21) return textOf(o->Number(i, 0));
            return {};
        };
        auto rowOf = [&](size_t rec) {
            const auto& info = OjdFile::Info(doc.kind, doc.records[rec].op);
            const auto values = doc.Values(rec);
            std::string row = info.name;
            for (size_t f = 0; f < values.size(); f++)
                row += (f ? ", " : ": ") + (info.fields[f].type == 'S' ? "\"" + values[f] + "\"" : values[f]);
            return Shortened(row);
        };
        auto groupLabel = [&](OjdFile::GroupKind gk, int key) -> std::string {
            const std::string n = std::to_string(key);
            switch (gk)
            {
            case OjdFile::TextId: return n + ": " + textOf(key);
            case OjdFile::Unit: { std::string u = unitName(key); return u.empty() ? n : n + ": " + u; }
            case OjdFile::Sound:
            case OjdFile::GraphicsId:
            case OjdFile::Sector:
                for (size_t r : recordsOf(gk, key))
                    if ((gk == OjdFile::Sound && doc.records[r].op >= 2 && doc.records[r].op <= 4) || (gk == OjdFile::GraphicsId && doc.records[r].op >= 2 && doc.records[r].op <= 4) || gk == OjdFile::Sector)
                        return n + ": " + doc.Values(r)[gk == OjdFile::Sector ? 1 : 0];
                return n;
            default: return n;
            }
        };
        auto link = [&](int targetKind, OjdFile::GroupKind gk, int key, int text) {
            m->AddButtonText(CmdOjdView, Shortened(fill(text, std::to_string(key)), 46), OjdGroupView(targetKind, gk, key));
        };

        // the file
        if (type == Home)
        {
            m->AddHeadingText(res.String(HeadOf(kind)));
            const int about = kind == OjdFile::Text ? enginetext::OdAboutText : kind == OjdFile::Obj ? enginetext::OdAboutObj : enginetext::OdAboutSfx;
            m->AddTextBlock(m->WrapBlock(fill(about, std::to_string(doc.records.size()))));
            m->AddButtonText(CmdOjdView, res.String(enginetext::OdHow), ViewOf(kind, How, 0));
            const auto sections = SectionsOf(kind);
            for (size_t s = 0; s < sections.size(); s++)
            {
                const auto keys = doc.Keys(sections[s].kind);
                const std::string row = fill(sections[s].text, std::to_string(sections[s].kind == OjdFile::Setting ? recordsOf(OjdFile::Setting, 0).size() : keys.size()));
                // (the records that set what follows are one group: their page at once)
                m->AddButtonText(CmdOjdView, row, sections[s].kind == OjdFile::Setting ? OjdGroupView(kind, OjdFile::Setting, 0) : ViewOf(kind, List, int(s) << 16));
            }
            // (the level, the check, saving and undoing on a page of their own, the same in each editor)
            m->AddButtonText(CmdOjdView, res.String(enginetext::OdCheckSave), ViewOf(kind, Check, 0));
            if (ed.changed && ed.note.empty()) m->AddTextBlock(m->WrapBlock(res.String(enginetext::OdChanged)));
            finish();
            return m;
        }
        // how it's read: what all four share, then the file's own
        if (type == How)
        {
            const int page = value % 2;
            m->AddHeadingText(res.String(enginetext::OdHow) + " (" + std::to_string(page + 1) + "/2)");
            const int own = kind == OjdFile::Text ? enginetext::OdHowText : kind == OjdFile::Obj ? enginetext::OdHowObj : enginetext::OdHowSfx;
            m->AddTextBlock(m->WrapBlock(res.String(page == 0 ? enginetext::OdHowAll : own)));
            if (!doc.records.empty())
                m->AddTextBlock(m->WrapBlock(fill(enginetext::AeBytes, doc.Bytes(0, 16)) + "\n= " + rowOf(0)));
            m->AddButtonText(CmdOjdView, res.String(enginetext::AeNext), ViewOf(kind, How, page + 1));
            finish();
            return m;
        }
        // a list: a group a row, the page's number typed to go to one
        if (type == List)
        {
            const auto sections = SectionsOf(kind);
            const size_t s = std::min(size_t(value >> 16), sections.size() - 1);
            const auto keys = doc.Keys(sections[s].kind);
            const int pages = std::max(1, int((keys.size() + PerPage - 1) / PerPage));
            const int page = std::clamp(value & 0xFFFF, 0, pages - 1);
            m->AddHeadingText(fill(sections[s].text, std::to_string(keys.size())) + " " + std::to_string(page + 1) + "/" + std::to_string(pages));
            for (size_t i = size_t(page) * PerPage; i < keys.size() && i < size_t(page + 1) * PerPage; i++)
                m->AddButtonText(CmdOjdView, Shortened(groupLabel(sections[s].kind, keys[i])), OjdGroupView(kind, sections[s].kind, keys[i]));
            if (pages > 1)
            {
                m->AddButtonText(CmdOjdView, res.String(enginetext::EdMoreTypes), ViewOf(kind, List, int(s) << 16 | (page + 1) % pages));
                m->AddTextBlock(res.String(enginetext::OdGoTo));
                m->AddTextEntry("", 5, CmdOjdEnter, [this, kind](const std::string& typed) {
                    char* end = nullptr;
                    const long v = std::strtol(typed.c_str(), &end, 10);
                    ojdEd[size_t(kind)].jump = !typed.empty() && end && !*end ? int(v) : -1;
                });
                // (Enter in a field goes to the next row, as the original's menus do: this one)
                m->AddButtonText(CmdOjdEnter, res.String(enginetext::OdGo));
            }
            finish();
            return m;
        }
        // a group: what it is to the other files, then its records
        if (type == GroupPage)
        {
            const auto gk = OjdFile::GroupKind((value >> 21) & 0xF);
            const int key = (value & 0xFFFF) - 32768;
            const int page0 = (value >> 16) & 0x1F;
            const std::vector<size_t> recs = recordsOf(gk, key);
            m->AddHeadingText(Shortened(gk == OjdFile::Setting ? fill(enginetext::OdSettings, std::to_string(recs.size())) : groupLabel(gk, key), 40));
            int extra = 0;
            if (kind == OjdFile::Text)
            {
                // a text: spoken with a sound; named by unit types
                for (size_t r : recs)
                    if (doc.records[r].op == 4)
                    {
                        const int sound = doc.Number(r, 1);
                        link(OjdFile::Sfx, OjdFile::Sound, sound, enginetext::OdSpokenWith);
                        m->AddButtonText(CmdOjdDo, res.String(enginetext::OdPlay), DoOf(kind, Play, sound));
                        extra += 2;
                    }
                if (OjdFile* o = OjdDoc(OjdFile::Obj))
                {
                    const auto og = o->GroupsOf();
                    for (size_t i = 0; i < o->records.size() && extra < 4; i++)
                    {
                        const int op = o->records[i].op;
                        if ((op == 21 || (op >= 40 && op <= 42)) && og[i].kind == OjdFile::Unit && o->Number(i, 0) == key)
                        {
                            m->AddButtonText(CmdOjdView, Shortened(fill(enginetext::OdUsedBy, std::to_string(og[i].key) + " " + unitName(og[i].key)), 46),
                                             OjdGroupView(OjdFile::Obj, OjdFile::Unit, og[i].key));
                            extra++;
                        }
                    }
                }
            }
            else if (kind == OjdFile::Sfx && gk == OjdFile::Sound)
            {
                // a sound: played; the texts spoken with it
                m->AddButtonText(CmdOjdDo, res.String(enginetext::OdPlay), DoOf(kind, Play, key));
                extra++;
                if (OjdFile* t = OjdDoc(OjdFile::Text))
                    for (size_t i = 0; i < t->records.size() && extra < 3; i++)
                        if (t->records[i].op == 4 && t->Number(i, 1) == key) { link(OjdFile::Text, OjdFile::TextId, t->Number(i, 0), enginetext::OdSpeaks); extra++; }
            }
            else if (kind == OjdFile::Obj && gk == OjdFile::Unit)
            {
                // a unit type: its name's text, its AI.ojd entry
                for (size_t r : recs)
                    if (doc.records[r].op == 21) { link(OjdFile::Text, OjdFile::TextId, doc.Number(r, 0), enginetext::OdGoText); extra++; break; }
                LoadAiOjd();
                const AiOjd::TypeEntry* entry = nullptr;
                std::vector<AiOjd::TypeEntry> types;
                if (aiOjd) types = aiOjd->Types();
                for (const auto& t : types) if (t.type == key) entry = &t;
                if (entry && entry->classRecord >= 0 && entry->strengthRecord >= 0)
                {
                    const std::string what = std::to_string(aiOjd->records[size_t(entry->classRecord)].words[0]) + ", " + std::to_string(aiOjd->records[size_t(entry->strengthRecord)].words[0]);
                    m->AddButtonText(CmdOjdDo, fill(enginetext::OdAiEntry, what), DoOf(kind, OpenAi, int(entry->record)));
                }
                else m->AddTextBlock(m->WrapBlock(res.String(enginetext::OdNoAi)));
                extra++;
            }
            const int per = std::max(4, PerPage - extra);
            const int pages = std::max(1, int((recs.size() + size_t(per) - 1) / size_t(per)));
            const int page = std::clamp(page0, 0, std::min(pages - 1, 31));
            m->AddTextBlock(fill(enginetext::OdRecords, std::to_string(recs.size()) + (pages > 1 ? " (" + std::to_string(page + 1) + "/" + std::to_string(pages) + ")" : "")));
            for (size_t i = size_t(page) * size_t(per); i < recs.size() && i < size_t(page + 1) * size_t(per); i++)
                m->AddButtonText(CmdOjdView, rowOf(recs[i]), ViewOf(kind, RecordPage, int(recs[i])));
            if (pages > 1) m->AddButtonText(CmdOjdView, res.String(enginetext::EdMoreTypes), OjdGroupView(kind, gk, key) | ((page + 1) % std::min(pages, 32)) << 16);
            if (!recs.empty()) m->AddButtonText(CmdOjdDo, res.String(enginetext::OdAddRecord), DoOf(kind, StartAdd, int(recs.back())));
            finish();
            return m;
        }
        // a record: what it is, its fields (four a page), what it points at, its bytes
        if (type == RecordPage)
        {
            const size_t rec = size_t(value & 0xFFFFF);
            if (rec >= doc.records.size()) return OjdEditorMenu(ViewOf(kind, Home, 0));
            const auto& r = doc.records[rec];
            const auto& info = OjdFile::Info(doc.kind, r.op);
            m->AddHeadingText(fill2(enginetext::OdLine, std::to_string(r.line), std::to_string(r.op) + ", " + info.name));
            m->AddTextBlock(m->WrapBlock(info.about));
            const auto values = doc.Values(rec);
            const int fieldPages = std::max(1, int((values.size() + FieldsPerPage - 1) / FieldsPerPage));
            const int fieldPage = std::clamp(value >> 20, 0, fieldPages - 1);
            for (size_t f = size_t(fieldPage) * FieldsPerPage; f < values.size() && f < size_t(fieldPage + 1) * FieldsPerPage; f++)
            {
                m->AddTextBlock(std::string(info.fields[f].label) + ":");
                m->AddTextEntry(values[f], info.fields[f].type == 'S' ? 60 : 12, CmdOjdEnter, [this, kind, rec, f](const std::string& typed) {
                    OjdEditor& e = ojdEd[size_t(kind)];
                    if (!e.doc || rec >= e.doc->records.size()) return;
                    OjdFile trial = *e.doc;
                    if (!trial.SetValue(rec, f, typed)) { e.note = enginetext::FillText(res.String(enginetext::OdBadValue), typed); return; }
                    if (std::string p = trial.ProblemOf(rec, aiOjdOriginal); !p.empty())
                    {
                        e.note = enginetext::FillText(res.String(enginetext::AeOutOfRange), typed) + " (" + p + ")";
                        return;
                    }
                    if (!e.armed) { e.undo.push_back(*e.doc); if (e.undo.size() > 50) e.undo.erase(e.undo.begin()); e.armed = true; }
                    e.doc = std::move(trial);
                    e.changed = true;
                    e.note.clear();
                });
                m->CaretAtEnd();
            }
            if (fieldPages > 1) m->AddButtonText(CmdOjdView, res.String(enginetext::EdMoreTypes), ViewOf(kind, RecordPage, int(rec) | ((fieldPage + 1) % fieldPages) << 20));
            // what it points at, in this editor or another
            if (info.refField >= 0 && size_t(info.refField) < values.size())
            {
                const int target = doc.Number(rec, size_t(info.refField));
                if (info.refKind == 'T') link(OjdFile::Text, OjdFile::TextId, target, enginetext::OdGoText);
                else if (info.refKind == 'S') link(OjdFile::Sfx, OjdFile::Sound, target, enginetext::OdGoSound);
                else if (info.refKind == 'U') link(OjdFile::Obj, OjdFile::Unit, target, enginetext::OdGoUnit);
            }
            m->AddTextBlock(m->WrapBlock(fill(enginetext::AeBytes, doc.Bytes(rec, 24))));
            m->AddButtonText(CmdOjdDo, res.String(enginetext::OdCopy), DoOf(kind, CopyRec, int(rec)));
            m->AddButtonText(CmdOjdDo, res.String(enginetext::OdRemove), DoOf(kind, RemoveRec, int(rec)));
            finish();
            return m;
        }
        // an opcode to add after ojdAddAfter: the file's opcodes, ten a page
        if (type == AddOp)
        {
            std::vector<int> ops;
            for (int op = 0; op <= OjdFile::MaxOp(doc.kind); op++) if (OjdFile::Info(doc.kind, op).name) ops.push_back(op);
            const int pages = std::max(1, int((ops.size() + PerPage - 1) / PerPage));
            const int page = std::clamp(value, 0, pages - 1);
            m->AddHeadingText(res.String(enginetext::OdPickOp) + " " + std::to_string(page + 1) + "/" + std::to_string(pages));
            for (size_t i = size_t(page) * PerPage; i < ops.size() && i < size_t(page + 1) * PerPage; i++)
                m->AddButtonText(CmdOjdDo, std::to_string(ops[i]) + ": " + OjdFile::Info(doc.kind, ops[i]).name, DoOf(kind, AddRec, ops[i]));
            if (pages > 1) m->AddButtonText(CmdOjdView, res.String(enginetext::EdMoreTypes), ViewOf(kind, AddOp, (page + 1) % pages));
            finish();
            return m;
        }
        // the check, the level kept to, saving and undoing
        m->AddHeadingText(res.String(enginetext::OdCheckSave) + ": " + OjdFile::FileName(doc.kind));
        m->AddButtonText(CmdOjdDo, res.String(aiOjdOriginal ? enginetext::AeLevelOriginal : enginetext::AeLevelEngine), DoOf(kind, Level, 0));
        if (!aiOjdOriginal) m->WarnLast();
        const std::vector<std::string> problems = doc.Problems(aiOjdOriginal);
        if (problems.empty()) m->AddTextBlock(m->WrapBlock(res.String(enginetext::AeCheckOk)));
        else
        {
            std::string text = fill(enginetext::AeProblems, std::to_string(problems.size()));
            for (size_t i = 0; i < problems.size() && i < 4; i++) text += "\n" + problems[i];
            m->AddTextBlock(m->WrapBlock(text));
        }
        m->AddButtonText(CmdOjdDo, res.String(enginetext::UrSave), DoOf(kind, SaveMod, 0));
        m->AddButtonText(CmdOjdDo, res.String(enginetext::AeSaveGame), DoOf(kind, SaveToGame, 0));
        if (!ed.undo.empty()) m->AddButtonText(CmdOjdDo, res.String(enginetext::AeUndo), DoOf(kind, Undo, 0));
        m->AddButtonText(CmdOjdDo, res.String(enginetext::AeReload), DoOf(kind, Reload, 0));
        if (ed.changed && ed.note.empty()) m->AddTextBlock(m->WrapBlock(res.String(enginetext::OdChanged)));
        finish();
        return m;
    }

    bool FrontEnd::OjdEditorCommand(const Command& command)
    {
        switch (command.id)
        {
        case CmdOjdView:
            if (command.param == 0) { if (ojdView) Show(OjdEditorMenu(ojdView)); return true; }
            if (!screen || screen->Id() != CmdOjdView) { OpenOjdEditor(KindOf(command.param), command.param); return true; }
            ShowOjd(command.param, true);
            return true;
        case CmdOjdEnter:     // (a list's Go to it; Enter in a field)
        {
            OjdEditor& ed = ojdEd[size_t(KindOf(ojdView))];
            if (TypeOf(ojdView) == List && ed.jump >= 0 && ed.doc)
            {
                // the first group at or past the number typed
                const auto sections = SectionsOf(KindOf(ojdView));
                const size_t s = std::min(size_t(ValueOf(ojdView) >> 16), sections.size() - 1);
                const auto keys = ed.doc->Keys(sections[s].kind);
                auto it = std::lower_bound(keys.begin(), keys.end(), ed.jump);
                ed.jump = -1;
                if (it != keys.end()) { ShowOjd(OjdGroupView(KindOf(ojdView), sections[s].kind, *it), true); return true; }
            }
            Show(OjdEditorMenu(ojdView));
            return true;
        }
        case CmdOjdBack:
            if (!ojdHistory.empty())
            {
                const int back = ojdHistory.back();
                ojdHistory.pop_back();
                ojdView = back;
                Show(OjdEditorMenu(back));
                return true;
            }
            ojdView = 0;
            // (opened from the AI editor: its page shown again, its own way out kept)
            if (ojdLeave == CmdAiEd && aiOjd) { ShowAiEditor(aiOjdView); return true; }
            Execute(Command{ ojdLeave, 0 });
            return true;
        case CmdOjdDo:
        {
            const int kind = (command.param >> 28) & 3, action = (command.param >> 20) & 0xFF, arg = command.param & 0xFFFFF;
            OjdEditor& ed = ojdEd[size_t(kind)];
            OjdFile* doc = OjdDoc(kind);
            const char* name = OjdFile::FileName(OjdFile::Kind(kind));
            ed.note.clear();
            auto step = [&]() { ed.undo.push_back(*doc); if (ed.undo.size() > 50) ed.undo.erase(ed.undo.begin()); ed.changed = true; };
            if (!doc && action != Reload) return true;
            // (round 491) a replay playing: nothing saved
            if ((action == SaveMod || action == SaveToGame) && SavesRefused(&ed.note)) { Show(OjdEditorMenu(ojdView)); return true; }
            if (action != SaveToGame) originalWarned.clear();       // (round 493: a warning holds for the next choice only)
            switch (action)
            {
            case Level: aiOjdOriginal = !aiOjdOriginal; break;
            case SaveMod:
            {
                namespace fs = std::filesystem;
                const fs::path mod = files.Root() / "Mods" / ModOf(kind);
                std::error_code ec;
                fs::create_directories(mod, ec);
                const std::vector<uint8_t> bytes = doc->Write();
                std::ofstream out(mod / name, std::ios::binary);
                out.write(reinterpret_cast<const char*>(bytes.data()), std::streamsize(bytes.size()));
                if (!fs::exists(mod / "mod.txt"))
                {
                    std::ofstream about(mod / "mod.txt", std::ios::binary);
                    about << "name = " << ModOf(kind) << "\r\nabout = " << name << " changed in the engine's " << ModOf(kind) << "\r\n";
                }
                ed.note = out ? enginetext::FillText(res.String(enginetext::UrSaved), mod.string()) + " " + res.String(enginetext::OdNextStart) : "can't write " + mod.string();
                if (out) ed.changed = false;
                SDL_Log("OJD editors: %s saved as a mod, %s", name, mod.string().c_str());
                break;
            }
            case SaveToGame:
            {
                // only what the original loads: the check at the original's level clean
                const std::vector<std::string> problems = doc->Problems(true);
                if (!problems.empty())
                {
                    ed.note = enginetext::FillText(res.String(enginetext::AeProblems), std::to_string(problems.size())) + "\n" + problems[0];
                    break;
                }
                namespace fs = std::filesystem;
                fs::path game = files.Root() / name;
                std::error_code ec;
                for (const auto& e : fs::directory_iterator(files.Root(), ec))
                    if (EqualsNoCase(e.path().filename().string(), name)) game = e.path();
                const fs::path kept = game.parent_path() / (game.filename().string() + ".original");
                // (round 493) the game's own file replaced: said first, chosen again to go ahead
                if (fs::exists(game) && OriginalExportWarn(std::string("put ") + name,
                        enginetext::FillText(enginetext::FillText(res.String(fs::exists(kept) ? enginetext::ExReplaceKept : enginetext::ExReplace), game.filename().string()), kept.filename().string()), ed.note))
                    break;
                if (fs::exists(game) && !fs::exists(kept)) fs::copy_file(game, kept, ec);
                const std::vector<uint8_t> bytes = doc->Write();
                std::ofstream out(game, std::ios::binary);
                out.write(reinterpret_cast<const char*>(bytes.data()), std::streamsize(bytes.size()));
                ed.note = out ? enginetext::FillText(enginetext::FillText(res.String(enginetext::OdSavedGame), game.string()), game.filename().string()) + " " +
                                    res.String(enginetext::OdNextStart)
                              : "can't write " + game.string();
                if (out) ed.changed = false;
                SDL_Log("OJD editors: written to %s", game.string().c_str());
                break;
            }
            case Undo:
                if (!ed.undo.empty()) { ed.doc = ed.undo.back(); ed.undo.pop_back(); }
                else ed.note = res.String(enginetext::PlNoUndo);
                ShowOjd(ViewOf(kind, Check, 0), false);
                return true;
            case Reload:
                ed.doc.reset();
                ed.undo.clear();
                ed.changed = false;
                OjdDoc(kind);
                ShowOjd(ViewOf(kind, Check, 0), false);
                return true;
            case CopyRec:
            {
                step();
                const size_t at = doc->Copy(size_t(arg));
                ShowOjd(ViewOf(kind, RecordPage, int(at)), false);
                return true;
            }
            case RemoveRec:
            {
                if (size_t(arg) >= doc->records.size()) break;
                const OjdFile::Group g = doc->GroupsOf()[size_t(arg)];
                step();
                doc->Remove(size_t(arg));
                // back to its group (the pages after it may point past the records now: dropped)
                ojdHistory.clear();
                ShowOjd(g.kind ? OjdGroupView(kind, g.kind, g.key) : ViewOf(kind, Home, 0), false);
                return true;
            }
            case StartAdd:
                ojdAddAfter = size_t(arg);
                ShowOjd(ViewOf(kind, AddOp, 0), true);
                return true;
            case AddRec:
            {
                step();
                const size_t at = doc->Insert(ojdAddAfter, arg);
                SDL_Log("OJD editors: %s opcode %d added at record %zu", name, arg, at);
                ShowOjd(ViewOf(kind, RecordPage, int(at)), false);
                return true;
            }
            case Play:
                sound.Play(arg);
                break;
            case OpenAi:
                // the AI editor's page of this type (Ctrl+F7); its way back is this page
                OpenAiEditor();
                ShowAiEditor(0x20000 + arg);
                return true;
            }
            Show(OjdEditorMenu(ojdView));
            return true;
        }
        default:
            return false;
        }
    }
}
