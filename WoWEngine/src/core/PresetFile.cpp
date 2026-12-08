#include "core/PresetFile.h"

#include <cctype>

namespace wow::presetfile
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

        std::string Lower(std::string s)
        {
            for (char& c : s) c = char(std::tolower(static_cast<unsigned char>(c)));
            return s;
        }

        // "name", "name.fr" ...: the language's place, -1 for another key
        int LanguageOf(const std::string& key, const char* stem)
        {
            static const char* Codes[5] = { "", ".fr", ".de", ".it", ".es" };
            for (int i = 0; i < 5; i++)
                if (key == std::string(stem) + Codes[i]) return i;
            return -1;
        }
    }

    const std::string& Preset::Name(int language) const
    {
        const int i = language >= 0 && language < 5 ? language : 0;
        return names[i].empty() ? names[0] : names[i];
    }

    const std::string& Preset::About(int language) const
    {
        const int i = language >= 0 && language < 5 ? language : 0;
        return abouts[i].empty() ? abouts[0] : abouts[i];
    }

    Preset Parse(std::string_view text)
    {
        Preset p;
        std::string section;
        size_t start = 0;
        // a UTF-8 byte order mark, as a Windows editor may save one
        if (text.substr(0, 3) == "\xEF\xBB\xBF") start = 3;
        while (start < text.size())
        {
            size_t end = text.find('\n', start);
            if (end == std::string_view::npos) end = text.size();
            const std::string line = Trim(text.substr(start, end - start));
            start = end + 1;
            if (line.empty() || line[0] == ';' || line[0] == '#') continue;
            if (line[0] == '[')
            {
                const size_t close = line.find(']');
                section = Trim(std::string_view(line).substr(1, close == std::string::npos ? std::string::npos : close - 1));
                continue;
            }
            const size_t eq = line.find('=');
            if (eq == std::string::npos || section.empty()) continue;
            const std::string key = Trim(std::string_view(line).substr(0, eq)), value = Trim(std::string_view(line).substr(eq + 1));
            if (key.empty()) continue;
            if (Lower(section) == "preset")
            {
                const std::string k = Lower(key);
                if (const int n = LanguageOf(k, "name"); n >= 0) p.names[n] = value;
                else if (const int a = LanguageOf(k, "about"); a >= 0) p.abouts[a] = value;
                else if (k == "base")
                {
                    const std::string v = Lower(value);
                    p.base = v == "defaults" ? Base::Defaults : v == "original" ? Base::Original : Base::None;
                }
                continue;
            }
            p.lines.push_back({ section, key, value });
        }
        return p;
    }
}
