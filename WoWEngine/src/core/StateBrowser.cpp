#include "core/StateBrowser.h"
#include "core/SaveFile.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <sstream>

namespace wow
{
    namespace
    {
        const char* const ListNames[6] = { "HUNI", "AUNI", "HCON", "ACON", "HRES", "ARES" };

        std::string Num(double v)
        {
            char b[32];
            std::snprintf(b, sizeof b, "%g", v);
            return b;
        }
        std::vector<std::string> Split(const std::string& path)
        {
            std::vector<std::string> out;
            std::stringstream ss(path);
            for (std::string part; std::getline(ss, part, '.');) out.push_back(part);
            return out;
        }
        bool Int(const std::string& s, long& out)
        {
            if (s.empty()) return false;
            char* end = nullptr;
            out = std::strtol(s.c_str(), &end, 10);
            return end && *end == 0;
        }
        bool Float(const std::string& s, float& out)
        {
            if (s.empty()) return false;
            char* end = nullptr;
            out = std::strtof(s.c_str(), &end);
            return end && *end == 0;
        }
        int ListIndex(const std::string& name)
        {
            for (int i = 0; i < 6; i++) if (name == ListNames[i]) return i;
            return -1;
        }
        // (round 521) the research block, walked by its own counts as Research::Load reads it (0x4584C0): per side its
        // tag (HRSH / MRSH), u32 plan, page and item selected, two bytes, u32 the current item, u32 plans; each plan
        // u32 pages; each page u8 looked-at, u32 items; each item u32 state, looked-at, hours left. Each value's place
        // in the block is kept so a set writes the same bytes the game would.
        struct ResearchField { std::string path; uint32_t value = 0; size_t at = 0; bool editable = false; const char* where; const char* rule; };
        std::vector<ResearchField> ResearchFields(const std::vector<uint8_t>& blob)
        {
            std::vector<ResearchField> out;
            size_t pos = 0;
            bool ok = true;
            auto u32 = [&](uint32_t& v) {
                if (pos + 4 > blob.size()) { ok = false; return; }
                v = uint32_t(blob[pos]) | uint32_t(blob[pos + 1]) << 8 | uint32_t(blob[pos + 2]) << 16 | uint32_t(blob[pos + 3]) << 24;
                pos += 4;
            };
            auto u8 = [&](uint32_t& v) { if (pos >= blob.size()) { ok = false; return; } v = blob[pos++]; };
            for (int side = 0; side < 2 && ok && pos + 4 <= blob.size(); side++)
            {
                const std::string tag(reinterpret_cast<const char*>(&blob[pos]), 4);
                if (tag != "HRSH" && tag != "MRSH") break;
                pos += 4;
                const std::string r = "research." + tag + ".";
                uint32_t v = 0, plans = 0;
                for (const char* name : { "selected.plan", "selected.page", "selected.item" })
                {
                    const size_t at = pos;
                    u32(v);
                    out.push_back({ r + name, v, at, false, "the research block's selection", "the research screen" });
                }
                u8(v); u8(v);
                size_t at = pos;
                u32(v);
                out.push_back({ r + "current", v, at, true, "the research block: u32 the item being researched", "chosen on the research screen" });
                u32(plans);
                for (uint32_t pl = 0; pl < plans && ok; pl++)
                {
                    uint32_t pages = 0;
                    u32(pages);
                    for (uint32_t pg = 0; pg < pages && ok; pg++)
                    {
                        uint32_t fresh = 0, items = 0;
                        u8(fresh);
                        u32(items);
                        for (uint32_t it = 0; it < items && ok; it++)
                        {
                            const std::string q = r + "plan." + std::to_string(pl) + ".page." + std::to_string(pg) + ".item." + std::to_string(it) + ".";
                            at = pos;
                            u32(v);
                            out.push_back({ q + "state", v, at, true, "the item's u32 state (+0x4C): 0 locked, 1 available, 2 done, 3 obsolete",
                                            "research finishing, prerequisites met (0x458F80)" });
                            at = pos;
                            u32(v);
                            out.push_back({ q + "looked", v, at, false, "the item's u32 looked-at (+0x50)", "the research screen" });
                            at = pos;
                            u32(v);
                            out.push_back({ q + "hours", v, at, true, "the item's u32 hours left (+0x54)", "the research ticking each hour" });
                        }
                    }
                }
            }
            // anything the walk didn't reach (a block it couldn't read to its end) is said, not hidden
            if (pos != blob.size())
                out.push_back({ "research.unread", uint32_t(blob.size() - std::min(pos, blob.size())), pos, false,
                                "bytes of the research block past what was read", "" });
            return out;
        }
        // the date's fields: dateTime[] index, its name, what's added to show it (day and month count from 0)
        struct DateField { const char* name; int index; int shown; };
        const DateField DateFields[] = { { "minute", 1, 0 }, { "hour", 2, 0 }, { "day", 3, 1 }, { "month", 4, 1 }, { "year", 5, 0 } };
    }

    std::vector<StateValue> StateValues(const SaveFile& save)
    {
        std::vector<StateValue> out;
        auto add = [&](std::string path, std::string value, std::string where, std::string rule, bool editable) {
            out.push_back({ std::move(path), std::move(value), std::move(where), std::move(rule), editable });
        };
        add("game.name", save.Name(), "GAME, 36 bytes of Latin-1 (0x44E8A0)", "the Save menu", true);
        add("game.hours", Num(save.hours), "CALN f32, the calendar's +0x28 (0x41F760)", "the calendar's tick (0x41F6C0)", false);
        add("game.elapsed", std::to_string(save.dateTime[0]), "DtTm u16 0 (0x41B930)", "the calendar's tick", false);
        for (const DateField& d : DateFields)
            add(std::string("game.") + d.name, std::to_string(save.dateTime[d.index] + d.shown), "DtTm u16 " + std::to_string(d.index),
                "the calendar's tick (0x41F6C0); Edit the game's date", true);
        const char* view[4] = { "x", "y", "sector", "mode" };
        for (int i = 0; i < 4; i++)
            add(std::string("view.") + view[i], std::to_string(save.warMap[i]), "WMAP u32 " + std::to_string(i) + " (0x41AD80)", "the war map's view", true);
        add("pods.landed", std::to_string(save.pods), "u32 after the routes (0x41A330)", "a pod lands while fewer than 8 have (0x41A330)", true);
        add("pods.hours", std::to_string(save.podHours), "u32 after the routes (0x41A330)", "[Tweak] Pod Interval", true);
        add("research.bytes", std::to_string(save.research.size()), "HRSH, MRSH (0x45A190, 0x45B2F0)",
            "the research screens; Edit the game's research", false);
        for (const ResearchField& f : ResearchFields(save.research))
            add(f.path, std::to_string(int32_t(f.value)), f.where, f.rule, f.editable);
        for (size_t m = 0; m < save.messages.size(); m++)
        {
            const SaveMessage& msg = save.messages[m];
            const std::string p = "message." + std::to_string(m) + ".";
            add(p + "text", msg.text, "MPAD line: u32 length, the text (0x420FD0)", "the war map's messages (0x428B10)", false);
            add(p + "life", std::to_string(msg.life), "MPAD line u32 life", "counts down as the game runs", true);
            add(p + "hour", std::to_string(msg.hour), "MPAD line u32 the hour it came", "", false);
        }
        for (size_t r = 0; r < save.routes.size(); r++)
        {
            const SaveRoute& route = save.routes[r];
            const std::string p = "route." + std::to_string(r) + ".";
            add(p + "origin", std::to_string(route.origin), "the route's u32 origin (0x41FEC0)", "a move ordered on the war map", false);
            add(p + "destination", std::to_string(route.destination), "the route's u32 destination", "a move ordered on the war map", false);
            std::string path;
            for (uint32_t s : route.path) path += (path.empty() ? "" : " ") + std::to_string(s);
            add(p + "path", path, "the route's path sectors (0x425A60)", "the route finder (0x4217E0)", false);
            add(p + "units", std::to_string(route.objects.size()), "the route's u32 units, then each one's object", "units joining and arriving", false);
        }
        for (int s = 0; s <= save.SectorCount(); s++)
        {
            const SaveSector& sec = save.Sector(s);
            const std::string p = "sector." + std::to_string(s) + ".";
            add(p + "owner", std::to_string(sec.Owner()), s == 0 ? "sector 0's u32 owner" : "SECT " + std::to_string(s) + ": u32 owner after the six lists (0x43C5E0)",
                "a battle's result; Edit sector's owner", true);
            for (int l = 0; l < 6; l++)
                for (size_t i = 0; i < sec.lists[size_t(l)].size(); i++)
                {
                    const SaveObject& o = sec.lists[size_t(l)][i];
                    const std::string q = p + ListNames[l] + "." + std::to_string(i) + ".";
                    const std::string w = std::string("SECT ") + std::to_string(s) + " " + ListNames[l] + " object " + std::to_string(i);
                    add(q + "type", std::to_string(o.Type()), w + ": u32 type (0x421B80)", "an upgrade (0x442E06)", true);
                    add(q + "id", std::to_string(o.Id()), w + ": SELO u32 id", "given once, the lowest free (0x518748)", false);
                    add(q + "x", std::to_string(o.X()), w + ": SELO x", "moving on the war map", true);
                    add(q + "y", std::to_string(o.Y()), w + ": SELO y", "moving on the war map", true);
                    add(q + "sector", std::to_string(o.Sector()), w + ": WMOB u32 sector", "arriving in a sector", false);
                    if (l >= 2)
                        for (int v = 0; v < 2; v++)
                            add(q + "value." + std::to_string(v), Num(o.Value(v)), w + ": f32 " + std::to_string(v) + " after the type",
                                l < 4 ? (v == 0 ? "the work a construction takes" : "the work done, by its builders")
                                      : (v == 0 ? "the resource's stock" : "the resource's second value"), true);
                    const std::vector<int> health = o.BattleHealths();
                    const auto places = o.BattlePositions();
                    for (size_t u = 0; u < health.size(); u++)
                    {
                        const std::string b = q + "unit." + std::to_string(u) + ".";
                        add(b + "health", std::to_string(health[u]), w + ": BMOL unit " + std::to_string(u) + ", BAMO +20 (0x489F30)",
                            "damage in battle, repairs", true);
                        if (u < places.size())
                        {
                            add(b + "x", Num(places[u].first), w + ": BMOL unit " + std::to_string(u) + ", BAMO +0x78", "moving in battle", true);
                            add(b + "y", Num(places[u].second), w + ": BMOL unit " + std::to_string(u) + ", BAMO +0x7C", "moving in battle", true);
                        }
                    }
                }
        }
        return out;
    }

    std::string SetStateValue(SaveFile& save, const std::string& path, const std::string& value)
    {
        const std::vector<std::string> p = Split(path);
        long n = 0;
        float f = 0;
        if (p.size() == 2 && p[0] == "game")
        {
            if (p[1] == "name") { save.SetName(value); return {}; }
            for (const DateField& d : DateFields)
                if (p[1] == d.name)
                {
                    if (!Int(value, n) || n - d.shown < 0 || n - d.shown > 0xFFFF) return "not a number for the date's " + p[1];
                    save.dateTime[d.index] = uint16_t(n - d.shown);
                    return {};
                }
        }
        if (p.size() == 2 && p[0] == "view")
        {
            const char* names[4] = { "x", "y", "sector", "mode" };
            for (int i = 0; i < 4; i++)
                if (p[1] == names[i])
                {
                    if (!Int(value, n) || n < 0) return "not a number";
                    save.warMap[i] = uint32_t(n);
                    return {};
                }
        }
        if (p.size() == 2 && p[0] == "pods")
        {
            if (!Int(value, n) || n < 0) return "not a number";
            if (p[1] == "landed") { save.pods = uint32_t(n); return {}; }
            if (p[1] == "hours") { save.podHours = uint32_t(n); return {}; }
        }
        if (!p.empty() && p[0] == "research")
            for (const ResearchField& rf : ResearchFields(save.research))
                if (rf.path == path)
                {
                    if (!rf.editable) return std::string("kept, not set by hand (") + rf.rule + ")";
                    if (!Int(value, n) || n < 0) return "not a number";
                    if (p.back() == "state" && n > 3) return "a state is 0 (locked), 1 (available), 2 (done) or 3 (obsolete)";
                    for (int b = 0; b < 4; b++) save.research[rf.at + size_t(b)] = uint8_t(uint32_t(n) >> (8 * b));
                    return {};
                }
        if (p.size() == 3 && p[0] == "message" && p[2] == "life")
        {
            long m = 0;
            if (!Int(p[1], m) || m < 0 || size_t(m) >= save.messages.size()) return "no such message";
            if (!Int(value, n) || n < 0) return "not a number";
            save.messages[size_t(m)].life = uint32_t(n);
            return {};
        }
        if (p.size() >= 3 && p[0] == "sector")
        {
            long s = 0;
            if (!Int(p[1], s) || s < 0 || s > save.SectorCount()) return "no such sector";
            SaveSector& sec = save.Sector(int(s));
            if (p.size() == 3 && p[2] == "owner")
            {
                if (!Int(value, n) || n < 0 || n > 2) return "an owner is 0 (Human), 1 (Martian) or 2 (no one)";
                sec.SetOwner(int(n));
                return {};
            }
            const int l = ListIndex(p[2]);
            long i = 0;
            if (l < 0 || p.size() < 5 || !Int(p[3], i) || i < 0 || size_t(i) >= sec.lists[size_t(l)].size()) return "no such object";
            SaveObject& o = sec.lists[size_t(l)][size_t(i)];
            const std::string& field = p[4];
            if (p.size() == 5 && field == "type") { if (!Int(value, n) || n < 0) return "not a type"; o.SetOwnType(int(n)); return {}; }
            if (p.size() == 5 && (field == "x" || field == "y"))
            {
                if (!Int(value, n)) return "not a number";
                o.SetPosition(field == "x" ? int(n) : o.X(), field == "y" ? int(n) : o.Y());
                return {};
            }
            if (p.size() == 6 && field == "value" && l >= 2)
            {
                long v = 0;
                if (!Int(p[5], v) || v < 0 || v > 1) return "a value is 0 or 1";
                if (!Float(value, f)) return "not a number";
                o.SetValue(int(v), f);
                return {};
            }
            if (p.size() == 7 && field == "unit")
            {
                long u = 0;
                const std::vector<int> health = o.BattleHealths();
                if (!Int(p[5], u) || u < 0 || size_t(u) >= health.size()) return "no such unit";
                if (p[6] == "health") { if (!Int(value, n) || n < 0) return "not a health"; o.SetBattleHealth(size_t(u), int(n)); return {}; }
                if (p[6] == "x" || p[6] == "y")
                {
                    const auto places = o.BattlePositions();
                    if (size_t(u) >= places.size() || !Float(value, f)) return "not a place";
                    o.SetBattlePlace(size_t(u), p[6] == "x" ? f : places[size_t(u)].first, p[6] == "y" ? f : places[size_t(u)].second);
                    return {};
                }
            }
        }
        for (const StateValue& v : StateValues(save))
            if (v.path == path) return v.editable ? "can't be set that way" : "kept, not set by hand (" + v.rule + ")";
        return "no such value";
    }
}
