// (round 505, V034-PLAN.md 2.9, "each piece movable (a layout file a mod can carry)") the maps' panels moved by hand:
// each piece of the war map's and the battle map's HUD can be moved by a number of pixels (in the panels' space,
// after [Modern] "HUD layout" has mirrored and flipped it), from a mod's layout.txt and the player's own [Layout]
// section of WoWRevived.ini (the player's last, so it wins). A piece is always kept inside the screen.
//
// layout.txt, a line a piece: its name, then how far right and how far down (negative: left, up); '#' starts a note:
//     war map panel -40 0
//     battle minimap 0 -20
// [Layout] in WoWRevived.ini: the same names as keys, the two numbers as the value ("-40 0" or "-40,0").
#pragma once

#include <algorithm>
#include <array>
#include <cctype>
#include <cstdlib>
#include <string>
#include <string_view>
#include <vector>

namespace wow::hud
{
    enum Piece { WarPanel, WarCalendar, WarMessages, WarStrip, BattleMinimap, BattleIcons, PieceCount };

    inline constexpr const char* Names[PieceCount] = {
        "war map panel",        // the frame, the three view buttons, Research and the minimap, moved as one
        "war map calendar",     // the calendar and its speed slider
        "war map messages",     // the message list
        "war map strip",        // the status strip and the editor's line
        "battle minimap",       // the battle map's minimap (not the big map, M, which stays centred)
        "battle icons",         // the battle map's group icons, all together
    };

    struct Offsets
    {
        std::array<int, PieceCount> dx{}, dy{};
        bool operator==(const Offsets&) const = default;
    };

    namespace detail
    {
        inline std::string Lower(std::string_view s)
        {
            std::string out;
            for (char c : s) out += char(std::tolower(static_cast<unsigned char>(c)));
            return out;
        }
        inline std::string_view Trim(std::string_view s)
        {
            while (!s.empty() && std::isspace(static_cast<unsigned char>(s.front()))) s.remove_prefix(1);
            while (!s.empty() && std::isspace(static_cast<unsigned char>(s.back()))) s.remove_suffix(1);
            return s;
        }
        // two whole numbers, by spaces or a comma; false if not exactly that
        inline bool Numbers(std::string_view s, int& a, int& b)
        {
            std::string t(Trim(s));
            for (char& c : t) if (c == ',') c = ' ';
            const char* p = t.c_str();
            char* end = nullptr;
            const long x = std::strtol(p, &end, 10);
            if (end == p) return false;
            p = end;
            const long y = std::strtol(p, &end, 10);
            if (end == p) return false;
            for (; *end; end++) if (!std::isspace(static_cast<unsigned char>(*end))) return false;
            a = int(std::max(-4000L, std::min(4000L, x)));
            b = int(std::max(-4000L, std::min(4000L, y)));
            return true;
        }
    }

    inline int PieceNamed(std::string_view name)
    {
        const std::string n = detail::Lower(detail::Trim(name));
        for (int i = 0; i < PieceCount; i++) if (n == Names[i]) return i;
        return -1;
    }

    // one piece's value ("dx dy" or "dx,dy"); false if the name or the numbers aren't right
    inline bool Set(Offsets& o, std::string_view name, std::string_view value)
    {
        const int i = PieceNamed(name);
        int x = 0, y = 0;
        if (i < 0 || !detail::Numbers(value, x, y)) return false;
        o.dx[size_t(i)] = x;
        o.dy[size_t(i)] = y;
        return true;
    }

    // a layout.txt: each line a piece's name and its two numbers; notes ('#') and blank lines skipped. The count of
    // lines taken.
    inline int Apply(Offsets& o, std::string_view text)
    {
        int taken = 0;
        while (!text.empty())
        {
            const size_t nl = text.find('\n');
            std::string_view line = text.substr(0, nl);
            text = nl == std::string_view::npos ? std::string_view{} : text.substr(nl + 1);
            if (const size_t hash = line.find('#'); hash != std::string_view::npos) line = line.substr(0, hash);
            line = detail::Trim(line);
            if (line.empty()) continue;
            // the name is everything before the last two words
            size_t cut = line.size();
            for (int words = 0; words < 2 && cut > 0; words++)
            {
                while (cut > 0 && std::isspace(static_cast<unsigned char>(line[cut - 1]))) cut--;
                while (cut > 0 && !std::isspace(static_cast<unsigned char>(line[cut - 1]))) cut--;
            }
            if (Set(o, line.substr(0, cut), line.substr(cut))) taken++;
        }
        return taken;
    }

    // a piece's place moved by its offset and kept inside the space (w x h) wholly where it fits
    inline void Place(int& x, int& y, int pw, int ph, int dx, int dy, int w, int h)
    {
        if (!dx && !dy) return;
        x += dx;
        y += dy;
        x = std::max(0, std::min(x, w - pw));
        y = std::max(0, std::min(y, h - ph));
    }

    // (round 594, TASKLIST H1, [Modern] "Health boxes a row") the health boxes (strength pips) under a group icon: how
    // many across and how many rows for so many units, perRow to a row; 0 the original's one row of at most 8
    struct PipGrid { int cols = 0, rows = 0; };
    inline PipGrid PipRows(int count, int perRow)
    {
        if (count <= 0) return {};
        if (perRow <= 0) return { std::min(count, 8), 1 };
        return { std::min(count, perRow), (count + perRow - 1) / perRow };
    }
    // where box i sits in its grid (column, row): each row centred under the icon, the last one's fewer centred too
    inline void PipAt(int i, int count, int perRow, int& col, int& row, int& inRow)
    {
        const PipGrid g = PipRows(count, perRow);
        const int across = std::max(1, g.cols);
        row = i / across;
        col = i % across;
        inRow = std::min(across, count - row * across);
    }

    // (round 571, V034-PLAN.md 5.5, [Modern] "Group icons", groups for large multiplayer games) a battle's group icons
    // gathered by unit type: for each type, in the order its first appears, the indices of its icons
    inline std::vector<std::vector<size_t>> IconsByType(const std::vector<int>& types)
    {
        std::vector<std::vector<size_t>> out;
        std::vector<int> seen;
        for (size_t i = 0; i < types.size(); i++)
        {
            auto at = std::find(seen.begin(), seen.end(), types[i]);
            if (at == seen.end()) { seen.push_back(types[i]); out.push_back({ i }); }
            else out[size_t(at - seen.begin())].push_back(i);
        }
        return out;
    }
}
