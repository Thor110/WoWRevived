#include "core/TextOjd.h"
#include "core/Bytes.h"

namespace wow
{
    namespace
    {
        std::string Unescape(const std::string& raw)
        {
            std::string out;
            out.reserve(raw.size());
            for (size_t i = 0; i < raw.size(); i++)
            {
                if (raw[i] == '\\' && i + 1 < raw.size() && (raw[i + 1] == 'n' || raw[i + 1] == 't'))
                {
                    out += raw[i + 1] == 'n' ? '\n' : '\t';
                    i++;
                }
                else out += raw[i];
            }
            return out;
        }
    }

    TextTable TextTable::Load(std::span<const uint8_t> data, bool human)
    {
        TextTable table;
        ByteReader r(data);
        while (r.Remaining() > 0)
        {
            if (r.Remaining() < 5)
            {
                // the files end with a single 0x00 after the last record
                break;
            }
            r.Skip(3);
            int type = int16_t(r.U16());
            if (type < 0 || type > 4) throw FormatError("TEXT.ojd: unknown record type " + std::to_string(type));
            uint16_t a = r.U16();
            uint16_t b = r.U16();
            if (a >= MaxIds) throw FormatError("TEXT.ojd: string id out of range");
            if (type <= 2)
            {
                std::string raw = r.Name(b); // b is the length, including the null
                bool wanted = type == 2 || (type == 1 && human) || (type == 0 && !human);
                if (wanted)
                {
                    table.entries[a].text = Unescape(raw);
                    table.entries[a].present = true;
                }
            }
            else if (type == 3)
            {
                if (b >= MaxIds) throw FormatError("TEXT.ojd: string id out of range");
                table.entries[a].text = table.entries[b].text;
                table.entries[a].present = table.entries[b].present;
            }
            else table.entries[a].extra = b;
        }
        return table;
    }

    const std::string& TextTable::Get(int id) const
    {
        static const std::string empty;
        return Has(id) ? entries[size_t(id)].text : empty;
    }

    size_t TextTable::Count() const
    {
        size_t n = 0;
        for (const Entry& e : entries) n += e.present;
        return n;
    }

    std::string TextEscaped(std::string_view text)
    {
        std::string out;
        for (char c : text)
            if (c == '\n') out += "\\n";
            else if (c == '\t') out += "\\t";
            else if (c == '\\') out += "\\\\";
            else if (c != '\r') out += c;
        return out;
    }

    std::string TextUnescaped(std::string_view text)
    {
        std::string out;
        for (size_t i = 0; i < text.size(); i++)
        {
            if (text[i] == '\\' && i + 1 < text.size())
            {
                const char n = text[i + 1];
                if (n == 'n') { out += '\n'; i++; continue; }
                if (n == 't') { out += '\t'; i++; continue; }
                if (n == '\\') { out += '\\'; i++; continue; }
            }
            out += text[i];
        }
        return out;
    }

    std::map<int, std::string> ParseTextEdits(std::string_view text)
    {
        std::map<int, std::string> edits;
        while (!text.empty())
        {
            const size_t end = text.find('\n');
            std::string_view line = text.substr(0, end);
            text = end == std::string_view::npos ? std::string_view{} : text.substr(end + 1);
            if (!line.empty() && line.back() == '\r') line.remove_suffix(1);
            if (line.empty() || line.front() == ';') continue;
            size_t i = 0;
            int id = 0;
            while (i < line.size() && line[i] >= '0' && line[i] <= '9' && id < 100000) id = id * 10 + (line[i++] - '0');
            if (i == 0 || id <= 0 || i >= line.size() || line[i] != ' ') continue;
            edits[id] = TextUnescaped(line.substr(i + 1));
        }
        return edits;
    }

    std::string TextEditsText(const std::map<int, std::string>& edits)
    {
        std::string out = "; WoW Engine texts (docs/MODERN.md \"Texts\"): <id> <text> a line, Latin-1, \\n a new line\r\n";
        for (const auto& [id, text] : edits) out += std::to_string(id) + " " + TextEscaped(text) + "\r\n";
        return out;
    }
}
