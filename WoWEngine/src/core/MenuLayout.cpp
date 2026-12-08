#include "core/MenuLayout.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <map>

namespace wow::menulayout
{
    namespace
    {
        std::string Trim(std::string_view s)
        {
            size_t a = 0, b = s.size();
            while (a < b && std::isspace(static_cast<unsigned char>(s[a]))) a++;
            while (b > a && std::isspace(static_cast<unsigned char>(s[b - 1]))) b--;
            return std::string(s.substr(a, b - a));
        }

        // a section's id: its last "0x" number
        int SectionId(std::string_view name)
        {
            const size_t at = name.rfind("0x");
            if (at == std::string_view::npos) return 0;
            return int(std::strtol(std::string(name.substr(at)).c_str(), nullptr, 16));
        }

        // a key a row line can have: t<digits>, c<hex>[.<digits>], n<anything>, each maybe with #<n>
        bool RowKeyLike(std::string_view key)
        {
            if (key.size() < 2) return false;
            if (key == "add") return true;
            const char k = key[0];
            if (k != 't' && k != 'c' && k != 'n') return false;
            if (k == 'n') return true;
            for (size_t i = 1; i < key.size(); i++)
                if (!std::isxdigit(static_cast<unsigned char>(key[i])) && key[i] != '.' && key[i] != '#') return false;
            return true;
        }
    }

    const Line* MenuSpec::Find(std::string_view key) const
    {
        for (const Line& l : lines) if (l.key == key) return &l;
        return nullptr;
    }

    const MenuSpec* File::Find(int id) const
    {
        for (const MenuSpec& m : menus) if (m.id == id) return &m;
        return nullptr;
    }

    File Parse(std::string_view text)
    {
        File file;
        MenuSpec* menu = nullptr;
        size_t start = 0;
        while (start < text.size())
        {
            size_t end = text.find('\n', start);
            if (end == std::string_view::npos) end = text.size();
            std::string line = Trim(text.substr(start, end - start));
            start = end + 1;
            if (line.empty()) continue;
            if (line[0] == '[')
            {
                const size_t close = line.find(']');
                const std::string name = line.substr(1, close == std::string::npos ? std::string::npos : close - 1);
                const int id = SectionId(name);
                menu = nullptr;
                if (!id) continue;
                file.menus.push_back({ id, Trim(name.substr(0, name.rfind("0x"))), {} });
                menu = &file.menus.back();
                continue;
            }
            if (!menu) continue;
            Line l;
            if (line[0] == ';' || line[0] == '#')
            {
                line = Trim(line.substr(1));
                l.hidden = true;
            }
            const size_t eq = line.find('=');
            if (eq == std::string::npos) continue;
            l.key = Trim(line.substr(0, eq));
            if (!RowKeyLike(l.key)) continue;           // (a comment of the reader's own)
            std::string value = Trim(line.substr(eq + 1));
            if (l.added())
            {
                const size_t bar = value.find('|');
                l.text = Trim(value.substr(0, bar));
                if (bar != std::string::npos) l.action = Trim(value.substr(bar + 1));
            }
            else l.text = value;
            menu->lines.push_back(std::move(l));
        }
        return file;
    }

    std::string RowKey(int textId, int command, int param, std::string_view caption)
    {
        char buffer[48];
        if (textId > 0) { std::snprintf(buffer, sizeof buffer, "t%d", textId); return buffer; }
        if (command)
        {
            if (param) std::snprintf(buffer, sizeof buffer, "c%X.%d", unsigned(command), param);
            else std::snprintf(buffer, sizeof buffer, "c%X", unsigned(command));
            return buffer;
        }
        std::string key = "n";
        for (char c : caption)
        {
            const unsigned char u = static_cast<unsigned char>(c);
            if (std::isalnum(u)) key += char(std::tolower(u));
            else if (key.back() != '-' && key.size() > 1) key += '-';
            if (key.size() >= 32) break;
        }
        while (key.size() > 1 && key.back() == '-') key.pop_back();
        return key.size() > 1 ? key : "nrow";
    }

    std::string Unique(const std::string& key, std::vector<std::string>& used)
    {
        std::string out = key;
        for (int n = 2; std::find(used.begin(), used.end(), out) != used.end(); n++) out = key + "#" + std::to_string(n);
        used.push_back(out);
        return out;
    }

    std::string Header()
    {
        return "; WoWEngine.ini: the menus' layouts (README section 15 \"Menus file\"), beside WoWRevived.ini, the settings.\n"
               "; Each menu is a section, named by its id (the 0x number); each line is one of its rows, in the order shown.\n"
               ";   t1234 = New Campaign        a row: its key, then its caption (the caption only for reading)\n"
               ";   ;t1234 = New Campaign       commented out: the row hidden (put it back by taking the ; away)\n"
               ";   move a line up or down to move its row\n"
               ";   add = Caption | open 0x9020                     a row of your own: opens a menu (any command id)\n"
               ";   add = Caption | skirmish kind=battle seed=7     starts a skirmish from its settings line\n"
               ";   add = Caption | toggle Modern/Walk about        switches a setting on and off (WoWRevived.ini)\n"
               ";   add = Caption | set Modern/Difficulty 2         sets a setting\n"
               "; A row the file doesn't name stays where the engine put it; a menu with no section is the engine's own.\n"
               "; The engine writes a menu's section the first time it is shown; delete a section to have it written again.\n"
               "; A mod's own WoWEngine.ini (in its folder) is used in place of this one while the mod is on.\n"
               "; [Modern] \"Menus file\": 0 this file not read, 1 read and written (the default), 2 read only.\n"
               "; Examples: the Menus folder (resources/Menus in the source).\n";
    }

    std::string Section(int id, std::string_view name, const std::vector<std::pair<std::string, std::string>>& rows)
    {
        char buffer[32];
        std::snprintf(buffer, sizeof buffer, "0x%X", unsigned(id));
        std::string out = "\n[" + std::string(name) + (name.empty() ? "" : " ") + buffer + "]\n";
        for (const auto& [key, caption] : rows)
        {
            std::string text = caption;
            std::replace(text.begin(), text.end(), '\n', ' ');
            out += key + " = " + Trim(text) + "\n";
        }
        return out;
    }

    std::vector<int> Order(const MenuSpec& spec, const std::vector<std::string>& keys)
    {
        std::map<std::string, int> index;
        for (size_t i = 0; i < keys.size(); i++) index.emplace(keys[i], int(i));
        std::vector<int> out;
        std::vector<bool> named(keys.size(), false), shown(keys.size(), false);
        int added = 0;
        for (const Line& l : spec.lines)
        {
            if (l.added()) { if (!l.hidden) out.push_back(-1 - added); added++; continue; }
            auto it = index.find(l.key);
            if (it == index.end() || named[size_t(it->second)]) continue;
            named[size_t(it->second)] = true;
            if (!l.hidden) { out.push_back(it->second); shown[size_t(it->second)] = true; }
        }
        // the rows the file doesn't name, each after the row before it (or first)
        for (size_t i = 0; i < keys.size(); i++)
        {
            if (named[i]) continue;
            auto at = out.begin();
            for (int j = int(i) - 1; j >= 0; j--)
            {
                auto found = std::find(out.begin(), out.end(), j);
                if (found != out.end()) { at = found + 1; break; }
            }
            out.insert(at, int(i));
            named[i] = true;
        }
        return out;
    }

    MenuSpec Complete(const MenuSpec* spec, int id, std::string_view name, const std::vector<std::pair<std::string, std::string>>& rows)
    {
        MenuSpec out;
        out.id = id;
        out.name = spec && !spec->name.empty() ? spec->name : std::string(name);
        if (spec) out.lines = spec->lines;
        for (size_t i = 0; i < rows.size(); i++)
        {
            if (out.Find(rows[i].first)) continue;
            Line l;
            l.key = rows[i].first;
            l.text = rows[i].second;
            std::replace(l.text.begin(), l.text.end(), '\n', ' ');
            l.text = Trim(l.text);
            size_t at = 0;
            for (int j = int(i) - 1; j >= 0; j--)
            {
                auto found = std::find_if(out.lines.begin(), out.lines.end(), [&](const Line& x) { return x.key == rows[size_t(j)].first; });
                if (found != out.lines.end()) { at = size_t(found - out.lines.begin()) + 1; break; }
            }
            out.lines.insert(out.lines.begin() + std::ptrdiff_t(at), std::move(l));
        }
        return out;
    }

    std::string WriteSection(const MenuSpec& spec)
    {
        char buffer[32];
        std::snprintf(buffer, sizeof buffer, "0x%X", unsigned(spec.id));
        std::string out = "[" + spec.name + (spec.name.empty() ? "" : " ") + buffer + "]\n";
        for (const Line& l : spec.lines)
        {
            out += l.hidden ? ";" : "";
            if (l.added()) out += "add = " + l.text + (l.action.empty() ? "" : " | " + l.action) + "\n";
            else out += l.key + " = " + l.text + "\n";
        }
        return out;
    }

    std::string ReplaceSection(std::string_view file, int id, std::string_view section)
    {
        // the lines of the file, the section's header found by its id, its end the next header (or the file's end)
        size_t from = std::string_view::npos, to = file.size(), start = 0;
        while (start < file.size())
        {
            size_t end = file.find('\n', start);
            const size_t next = end == std::string_view::npos ? file.size() : end + 1;
            const std::string line = Trim(file.substr(start, next - start));
            if (!line.empty() && line[0] == '[')
            {
                if (from != std::string_view::npos) { to = start; break; }
                const size_t close = line.find(']');
                if (SectionId(line.substr(1, close == std::string::npos ? std::string::npos : close - 1)) == id) from = start;
            }
            start = next;
        }
        std::string out;
        if (from == std::string_view::npos)
        {
            out = std::string(file);
            if (section.empty()) return out;
            if (!out.empty() && out.back() != '\n') out += '\n';
            return out + "\n" + std::string(section);
        }
        out = std::string(file.substr(0, from)) + std::string(section);
        if (to < file.size()) out += (section.empty() ? "" : "\n") + std::string(file.substr(to));
        return out;
    }
}
