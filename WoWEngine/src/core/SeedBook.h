// (round 507, V034-PLAN.md 2.6, TASKLIST A5 / X6, "every seed box loads any saved seed") every seed line the game has
// kept, gathered into one list a seed box can load from: the skirmish history (Skirmish.txt, a line a game, newest
// last), the last skirmish's record (Skirmish.rec, its "settings" line), the line beside each Multiverse save
// (Multiverse.nnn.multiverse) and the seed files (Multiverse\Seeds\*.txt, the game's and each mod's). Each line once,
// the first source that gave it named. The front end reads the files; this takes their text, so it is tested alone.
#pragma once

#include <string>
#include <string_view>
#include <vector>

namespace wow::seedbook
{
    struct Saved
    {
        std::string line;   // the seed line as written ("v3 seed=... kind=multiverse ...")
        std::string from;   // where it was found ("history 2026-12-03 18:20", "Multiverse.003", a file's name)
    };

    namespace detail
    {
        inline std::string_view Trim(std::string_view s)
        {
            while (!s.empty() && (s.front() == ' ' || s.front() == '\t')) s.remove_prefix(1);
            while (!s.empty() && (s.back() == ' ' || s.back() == '\t' || s.back() == '\r' || s.back() == '\n')) s.remove_suffix(1);
            return s;
        }
        inline std::vector<std::string_view> Lines(std::string_view text)
        {
            std::vector<std::string_view> out;
            while (!text.empty())
            {
                const size_t nl = text.find('\n');
                out.push_back(Trim(text.substr(0, nl)));
                text = nl == std::string_view::npos ? std::string_view{} : text.substr(nl + 1);
            }
            return out;
        }
        // a seed line: it names a seed ("seed=")
        inline bool IsLine(std::string_view s) { return s.find("seed=") != std::string_view::npos; }
    }

    // a row's text: the code, what it makes (the kind, the sectors) and where it was found
    inline std::string Summary(const Saved& s)
    {
        auto value = [&](std::string_view key) -> std::string {
            const std::string k = " " + std::string(key) + "=";
            const std::string line = " " + s.line;
            const size_t at = line.find(k);
            if (at == std::string::npos) return {};
            const size_t from = at + k.size(), end = line.find(' ', from);
            return line.substr(from, end == std::string::npos ? std::string::npos : end - from);
        };
        std::string out = value("seed");
        if (const std::string kind = value("kind"); !kind.empty()) out += "  " + kind;
        if (const std::string sectors = value("sectors"); !sectors.empty() && sectors != "0") out += " " + sectors;
        return out + "  (" + s.from + ")";
    }

    // the line added unless it's there already; false if it wasn't a seed line or was a repeat
    inline bool Add(std::vector<Saved>& book, std::string_view line, std::string from)
    {
        line = detail::Trim(line);
        if (!detail::IsLine(line)) return false;
        for (const Saved& s : book) if (s.line == line) return false;
        book.push_back(Saved{ std::string(line), std::move(from) });
        return true;
    }

    // Skirmish.txt: "date time  <line>  result=... seconds=... rules=..."; newest first. The count added. (Round 572:
    // Favourites.txt and Demos.txt, the demo battles' recently seen, are written the same way, named by `label`.)
    inline int AddHistory(std::vector<Saved>& book, std::string_view text, const std::string& label = "history")
    {
        int added = 0;
        const auto lines = detail::Lines(text);
        for (auto it = lines.rbegin(); it != lines.rend(); ++it)
        {
            std::string_view l = *it;
            const size_t at = l.find("  ");
            if (at == std::string_view::npos) continue;
            const std::string_view when = l.substr(0, at);
            std::string_view line = detail::Trim(l.substr(at + 2));
            if (const size_t result = line.find("  result="); result != std::string_view::npos) line = line.substr(0, result);
            else if (const size_t r2 = line.find(" result="); r2 != std::string_view::npos) line = line.substr(0, r2);
            if (Add(book, line, label + " " + std::string(when))) added++;
        }
        return added;
    }

    // a record (Skirmish.rec): its "settings <line>"
    inline int AddRecord(std::vector<Saved>& book, std::string_view text, const std::string& from)
    {
        for (std::string_view l : detail::Lines(text))
            if (l.rfind("settings ", 0) == 0) return Add(book, l.substr(9), from) ? 1 : 0;
        return 0;
    }

    // (round 508) a seed chain: the games played one after another, a seed line a line (notes '#' and blank lines
    // skipped), or all on one line split by " | " (a chain passed on as one line)
    inline std::vector<std::string> ChainLines(std::string_view text)
    {
        std::vector<std::string> out;
        for (std::string_view l : detail::Lines(text))
        {
            if (l.empty() || l.front() == '#') continue;
            while (!l.empty())
            {
                const size_t bar = l.find(" | ");
                const std::string_view one = detail::Trim(l.substr(0, bar));
                if (detail::IsLine(one)) out.emplace_back(one);
                l = bar == std::string_view::npos ? std::string_view{} : l.substr(bar + 3);
            }
        }
        return out;
    }

    // a seed file or a save's .multiverse: its first line that isn't a note ('#') or blank
    inline int AddLineFile(std::vector<Saved>& book, std::string_view text, const std::string& from)
    {
        for (std::string_view l : detail::Lines(text))
        {
            if (l.empty() || l.front() == '#') continue;
            return Add(book, l, from) ? 1 : 0;
        }
        return 0;
    }
}
