#include "core/AiTable.h"
#include "core/Bytes.h"
#include <cstdio>
#include <cstdlib>

namespace wow
{
    AiTable AiTable::Load(std::span<const uint8_t> data)
    {
        AiTable table;
        size_t pos = 0;
        auto u16 = [&]() {
            if (pos + 2 > data.size()) throw FormatError("AI.ojd: record runs past the end of the file");
            uint16_t v = uint16_t(data[pos] | (data[pos + 1] << 8));
            pos += 2;
            return v;
        };
        int id = 0, side = 0, list = 0;
        while (pos < data.size())
        {
            if (pos + 5 > data.size()) throw FormatError("AI.ojd: record runs past the end of the file");
            pos += 3;
            int op = int16_t(u16());
            switch (op)
            {
            case 0: id = u16(); table.entries[id]; break;
            case 1: table.entries[id].value = int16_t(u16()); break;
            case 2: table.entries[id].weight = int16_t(u16()); break;
            case 3: side = u16() == 1 ? 1 : 0; break;
            case 4: list = int16_t(u16()); break;
            case 5: case 6:
            {
                AiRule rule;
                rule.count = op == 5 ? 3 : 5;
                for (int i = 0; i < rule.count; i++) rule.words[i] = u16();
                table.rules[side][list].push_back(rule);
                break;
            }
            default: break; // the loader ignores other opcodes, which have no arguments
            }
        }
        return table;
    }

    namespace
    {
        std::string_view Trim(std::string_view s)
        {
            while (!s.empty() && (s.front() == ' ' || s.front() == '\t')) s.remove_prefix(1);
            while (!s.empty() && (s.back() == ' ' || s.back() == '\t' || s.back() == '\r')) s.remove_suffix(1);
            return s;
        }
    }

    AiEdits ParseAiEdits(std::string_view text)
    {
        AiEdits edits;
        while (!text.empty())
        {
            const size_t end = text.find('\n');
            std::string_view line = text.substr(0, end);
            text = end == std::string_view::npos ? std::string_view{} : text.substr(end + 1);
            if (size_t note = line.find(';'); note != std::string_view::npos) line = line.substr(0, note);
            line = Trim(line);
            if (line.starts_with("tweak "))
            {
                line = line.substr(6);
                const size_t eq = line.find('=');
                if (eq == std::string_view::npos) continue;
                const std::string name(Trim(line.substr(0, eq)));
                const std::string value(Trim(line.substr(eq + 1)));
                char* stop = nullptr;
                const double v = std::strtod(value.c_str(), &stop);
                if (!name.empty() && stop != value.c_str()) edits.tweaks[name] = v;
            }
            else if (line.starts_with("weight "))
            {
                int type = 0, value = 0;
                if (std::sscanf(std::string(line.substr(7)).c_str(), "%d %d", &type, &value) == 2 && type > 0) edits.weights[type] = value;
            }
        }
        return edits;
    }

    std::string AiEditsText(const AiEdits& edits)
    {
        std::string out = "; WoW Engine AI tables (docs/MODERN.md \"AI tables\"): tweak <[Tweak] key> = <value>, weight <type> <value>\r\n";
        char line[160];
        for (const auto& [name, value] : edits.tweaks)
        {
            std::snprintf(line, sizeof line, "tweak %s = %g\r\n", name.c_str(), value);
            out += line;
        }
        for (const auto& [type, value] : edits.weights)
        {
            std::snprintf(line, sizeof line, "weight %d %d\r\n", type, value);
            out += line;
        }
        return out;
    }
}
