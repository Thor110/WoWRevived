#include "core/Tidy.h"

#include <algorithm>
#include <cctype>

namespace wow::tidy
{
    namespace fs = std::filesystem;

    namespace
    {
        bool EndsWith(const std::string& s, const std::string& end)
        {
            return s.size() >= end.size() && s.compare(s.size() - end.size(), end.size(), end) == 0;
        }
    }

    Kind Classify(const std::string& fileName)
    {
        std::string n = fileName;
        for (char& c : n) c = char(std::tolower(static_cast<unsigned char>(c)));
        if (EndsWith(n, ".previous.log")) return Kind::KeptLog;
        if (EndsWith(n, ".previous.rec")) return Kind::KeptRecord;
        if (EndsWith(n, ".zip.part")) return Kind::Download;
        if (EndsWith(n, ".part") || EndsWith(n, ".tmp")) return Kind::HalfWritten;
        if (n.find(".previous") != std::string::npos) return Kind::OriginalKept;
        // ".old", ".old2" ...
        if (const size_t at = n.rfind(".old"); at != std::string::npos && at > 0)
        {
            const std::string rest = n.substr(at + 4);
            if (std::all_of(rest.begin(), rest.end(), [](char c) { return std::isdigit(static_cast<unsigned char>(c)); })) return Kind::KeptCopy;
        }
        return Kind::None;
    }

    bool Removable(Kind kind) { return kind == Kind::KeptLog || kind == Kind::KeptRecord || kind == Kind::HalfWritten; }

    const char* Describe(Kind kind)
    {
        switch (kind)
        {
        case Kind::KeptLog: return "the log before last";
        case Kind::KeptRecord: return "the record before last";
        case Kind::HalfWritten: return "half a file left by a stop";
        case Kind::Download: return "a paused download, left to carry on";
        case Kind::KeptCopy: return "a copy kept before a save was fixed or a file replaced, left for the player";
        case Kind::OriginalKept: return "a file of the original game kept aside, left";
        default: return "";
        }
    }

    std::vector<fs::path> Folders(const fs::path& game, const fs::path& programs, const fs::path& saves)
    {
        std::vector<fs::path> out;
        std::error_code ec;
        auto add = [&](const fs::path& p) {
            if (p.empty() || !fs::is_directory(p, ec)) return;
            for (const fs::path& o : out)
                if (fs::equivalent(o, p, ec)) return;
            out.push_back(p);
        };
        add(programs);
        add(game);
        add(saves);
        add(game / "SaveGame");
        add(game / "GameSave");
        add(game / "Mods");
        std::vector<fs::path> mods;
        for (const auto& e : fs::directory_iterator(game / "Mods", ec))
            if (e.is_directory(ec)) mods.push_back(e.path());
        std::sort(mods.begin(), mods.end());
        for (const fs::path& m : mods) add(m);
        return out;
    }

    std::vector<Item> Find(const std::vector<fs::path>& folders)
    {
        std::vector<Item> out;
        for (const fs::path& folder : folders)
        {
            std::vector<Item> here;
            std::error_code ec;
            for (const auto& e : fs::directory_iterator(folder, ec))
            {
                if (!e.is_regular_file(ec)) continue;
                const Kind k = Classify(e.path().filename().string());
                if (k == Kind::None) continue;
                here.push_back({ e.path(), k, e.file_size(ec) });
            }
            std::sort(here.begin(), here.end(), [](const Item& a, const Item& b) { return a.path < b.path; });
            out.insert(out.end(), here.begin(), here.end());
        }
        return out;
    }

    Result Clean(const std::vector<Item>& items)
    {
        Result r;
        for (const Item& it : items)
        {
            std::error_code ec;
            if (Removable(it.kind) && fs::remove(it.path, ec))
            {
                r.removed++;
                r.bytes += it.bytes;
                r.lines.push_back(it.path.string() + " removed (" + Describe(it.kind) + ")");
            }
            else
            {
                r.left++;
                r.lines.push_back(it.path.string() + " left (" + (Removable(it.kind) ? ec.message() : std::string(Describe(it.kind))) + ")");
            }
        }
        r.lines.push_back(std::to_string(r.removed) + " removed (" + std::to_string(r.bytes / 1024) + " KB), " + std::to_string(r.left) + " left");
        return r;
    }
}
