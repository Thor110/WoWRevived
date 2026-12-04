#include "core/OriginalLimits.h"
#include "core/AiOjd.h"
#include "core/ObjOjd.h"
#include "core/SoundTable.h"
#include "core/TextOjd.h"
#include <filesystem>
#include <fstream>
#include <algorithm>
#include <cctype>
#include <iterator>

namespace wow::original
{
    std::vector<TableFill> MeasureFiles(const std::string& gameFolder)
    {
        namespace fs = std::filesystem;
        std::vector<TableFill> out;
        auto read = [&](const char* name, std::vector<uint8_t>& data) {
            // the name in any case, as the game's folders have it
            fs::path path = fs::path(gameFolder) / name;
            std::error_code ec;
            for (const auto& e : fs::directory_iterator(gameFolder, ec))
            {
                std::string a = e.path().filename().string(), b = name;
                for (char& c : a) c = char(std::tolower(static_cast<unsigned char>(c)));
                for (char& c : b) c = char(std::tolower(static_cast<unsigned char>(c)));
                if (a == b) { path = e.path(); break; }
            }
            std::ifstream in(path, std::ios::binary);
            if (!in) return false;
            data.assign(std::istreambuf_iterator<char>(in), {});
            return true;
        };
        auto add = [&](const char* table, int maxId, const auto& ids) {
            TableFill f{ table, maxId };
            for (int id : ids) { f.used++; f.highest = std::max(f.highest, id); }
            out.push_back(f);
        };
        std::vector<uint8_t> data;
        std::vector<int> ids;
        if (read("OBJ.ojd", data))
        {
            ids.clear();
            const auto units = ObjOjd::LoadUnits(data);
            for (const auto& [id, u] : units) ids.push_back(id);
            add("OBJ.ojd unit types", MaxUnitType, ids);
        }
        if (read("AI.ojd", data))
        {
            ids.clear();
            const AiOjd ai = AiOjd::Parse(data);
            for (const auto& t : ai.Types()) ids.push_back(t.type);
            add("AI.ojd types", MaxAiType, ids);
        }
        if (read("SFX.ojd", data))
        {
            ids.clear();
            const SoundTable sounds = SoundTable::Load(data, true);       // kept: Sounds() is a reference into it
            for (const auto& [id, s] : sounds.Sounds()) ids.push_back(id);
            add("SFX.ojd sounds", MaxSoundId, ids);
        }
        if (read("TEXT.ojd", data))
        {
            ids.clear();
            const TextTable text = TextTable::Load(data, true);
            for (int id = 0; id < int(TextTable::MaxIds); id++) if (text.Has(id)) ids.push_back(id);
            add("TEXT.ojd lines", MaxTextId, ids);
        }
        return out;
    }
}
