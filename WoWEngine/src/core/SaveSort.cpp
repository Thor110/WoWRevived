#include "core/SaveSort.h"
#include "core/Campaign.h"
#include "core/Hooks.h"
#include "core/SaveFile.h"
#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <map>

namespace wow
{
    namespace
    {
        std::string Lower(std::string s)
        {
            for (char& c : s) c = char(std::tolower(static_cast<unsigned char>(c)));
            return s;
        }
        std::string Trim(std::string s)
        {
            while (!s.empty() && (s.back() == '\n' || s.back() == '\r' || s.back() == ' ')) s.pop_back();
            return s;
        }
        // every SELO id in an object's bytes
        std::vector<int> Ids(const std::vector<uint8_t>& b)
        {
            std::vector<int> out;
            for (size_t i = 0; i + 8 <= b.size(); i++)
                if (std::memcmp(&b[i], "SELO", 4) == 0)
                    out.push_back(int(uint32_t(b[i + 4]) | uint32_t(b[i + 5]) << 8 | uint32_t(b[i + 6]) << 16 | uint32_t(b[i + 7]) << 24));
            return out;
        }
        // each object in the save, in the order the game writes them (the routes', then each sector's lists)
        template <class Save, class F> void EachObject(Save& save, F f)
        {
            for (auto& r : save.routes) for (auto& o : r.objects) f(o, 0);
            for (int s = 1; s <= save.SectorCount(); s++)
                for (auto& l : save.Sector(s).lists) for (auto& o : l) f(o, s);
        }
    }

    bool LooksLikeSave(const std::string& fileName)
    {
        const std::string lower = Lower(fileName);
        const size_t dot = lower.rfind('.');
        if (dot == std::string::npos || lower.size() - dot != 4) return false;
        for (size_t i = dot + 1; i < lower.size(); i++) if (!std::isdigit(static_cast<unsigned char>(lower[i]))) return false;
        const std::string stem = lower.substr(0, dot);
        return stem == "human" || stem == "martian" || stem == "humancw" || stem == "martiancw" || stem == "custom" || stem == "network" ||
               stem == "multiverse";
    }

    std::string SaveIdentity::SortKey() const
    {
        char date[32];
        std::snprintf(date, sizeof date, "%04d%02d%02d%02d", year, month, day, hour);
        return game + "|" + campaign + "|" + earth + "|" + date + "|" + file;
    }

    std::vector<std::string> RepairSave(SaveFile& save)
    {
        std::vector<std::string> done;
        // two objects with one id: the later one given new ids (its own and its battle units'), as a civil war's
        // objects are (Renumber). Id 0 is a real id (the game gives the lowest free one first): only a clash counts
        std::vector<bool> used = save.UsedIds();
        std::vector<bool> seen(32768, false);
        int renumbered = 0;
        EachObject(save, [&](SaveObject& o, int) {
            bool clash = false;
            for (int id : Ids(o.bytes)) if (id >= 0 && id < 32768 && seen[size_t(id)]) clash = true;
            if (clash) { o.Renumber(used); renumbered++; }
            for (int id : Ids(o.bytes)) if (id >= 0 && id < 32768) seen[size_t(id)] = true;
        });
        if (renumbered) done.push_back(std::to_string(renumbered) + (renumbered == 1 ? " object" : " objects") + " sharing an id given new ids");
        // a sector held by a side the game doesn't know: no one's
        for (int s = 1; s <= save.SectorCount(); s++)
        {
            const int owner = save.Sector(s).Owner();
            if (owner < 0 || owner > 2)
            {
                save.Sector(s).SetOwner(2);
                done.push_back("sector " + std::to_string(s) + " held by " + std::to_string(owner) + ", made no one's");
            }
        }
        return done;
    }

    std::vector<std::string> SaveNotes(const SaveFile& save)
    {
        std::vector<std::string> notes;
        int misfiled = 0;
        EachObject(save, [&](const SaveObject& o, int s) { if (s > 0 && o.Sector() != s) misfiled++; });
        if (misfiled) notes.push_back(std::to_string(misfiled) + " object(s) in one sector's list that say they're in another");
        int most = 0;
        EachObject(save, [&](const SaveObject& o, int) { most = std::max(most, int(o.BattleUnitCount())); });
        if (most > 5) notes.push_back("a group of " + std::to_string(most) + " battle units (the original makes 5 at most; --convert-save splits them)");
        return notes;
    }

    SaveIdentity IdentifySave(const std::string& fileName, std::span<const uint8_t> bytes, const SidecarReader& sidecar)
    {
        SaveIdentity id;
        id.file = fileName.substr(fileName.find_last_of("/\\") == std::string::npos ? 0 : fileName.find_last_of("/\\") + 1);
        const std::string lower = Lower(id.file);
        const std::string stem = lower.substr(0, lower.rfind('.'));
        const std::string ext = lower.rfind('.') == std::string::npos ? "" : lower.substr(lower.rfind('.') + 1);
        const hooks::SaveCheck check = hooks::CheckSave(fileName, bytes);
        id.game = check.verdict == hooks::Verdict::Original ? "WoW.exe and WoW Engine"
                : check.verdict == hooks::Verdict::NotASave ? "not a save" : "WoW Engine";
        std::optional<SaveFile> save;
        try { save = SaveFile::Parse(bytes); } catch (...) {}
        id.readable = save.has_value();
        if (!save) { id.campaign = "?"; id.earth = "?"; id.notes.push_back(check.reason); return id; }

        // the side: the tag's word, else the name, else the objects (PlayerHumanIn)
        const bool tagged = bytes.size() >= EngineSaveHeader && std::memcmp(bytes.data(), EngineSaveTag, 4) == 0;
        const uint32_t flags = save->campaignFlags;
        std::optional<bool> human;
        if (IsCivilWar(save->campaign)) human = save->campaign == Campaign::HumanCivilWar;
        else if (tagged) human = !(flags & CampaignFlags::Martian);
        if (!human && (stem == "human" || stem == "humancw")) human = true;
        if (!human && (stem == "martian" || stem == "martiancw")) human = false;
        if (!human) human = PlayerHumanIn(*save);
        id.side = human ? (*human ? "Human" : "Martian") : "";

        if (ext == "000" && (stem == "human" || stem == "martian")) id.campaign = "start file";
        else if (save->campaign == Campaign::HumanCivilWar) id.campaign = "Human Civil War";
        else if (save->campaign == Campaign::MartianCivilWar) id.campaign = "Martian Civil War";
        else if (flags & CampaignFlags::Multiverse) id.campaign = "Multiverse";
        else if ((flags & CampaignFlags::Custom) || stem == "custom")
        {
            const auto link = sidecar(".campaign");
            id.campaign = "custom: " + (link ? Trim(*link) : std::string("(its campaign not named)"));
        }
        else if (stem == "network") id.campaign = "network match";
        else id.campaign = id.side.empty() ? "campaign" : id.side + " campaign";

        if (flags & CampaignFlags::Multiverse)
            id.earth = "made, " + std::to_string(save->SectorCount()) + " sectors" + (sidecar(".multiverse") ? "" : " (its .multiverse missing)");
        else if (sidecar(".homes")) id.earth = "the original's, homes moved";
        else id.earth = "the original's";

        id.name = save->Name();
        id.hour = save->dateTime[2];
        id.day = save->dateTime[3] + 1;
        id.month = save->dateTime[4] + 1;
        id.year = save->dateTime[5];

        SaveFile fixed = *save;
        id.fixable = RepairSave(fixed);
        id.notes = SaveNotes(*save);
        id.upToDate = fixed.Write() == std::vector<uint8_t>(bytes.begin(), bytes.end());
        return id;
    }

    std::vector<SaveIdentity> ScanSaves(const std::string& folder, bool fix, std::vector<std::string>& log)
    {
        namespace fs = std::filesystem;
        std::vector<SaveIdentity> out;
        std::error_code ec;
        std::vector<fs::path> files;
        for (const auto& e : fs::directory_iterator(folder, ec))
            if (e.is_regular_file() && LooksLikeSave(e.path().filename().string())) files.push_back(e.path());
        for (const fs::path& path : files)
        {
            std::ifstream in(path, std::ios::binary);
            const std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(in)), {});
            in.close();
            auto sidecar = [&](const std::string& suffix) -> std::optional<std::string> {
                std::ifstream s(path.string() + suffix, std::ios::binary);
                if (!s) return std::nullopt;
                return std::string((std::istreambuf_iterator<char>(s)), {});
            };
            SaveIdentity id = IdentifySave(path.string(), bytes, sidecar);
            // a start file is the game's own: never written again
            if (fix && id.readable && id.campaign != "start file" && (!id.fixable.empty() || !id.upToDate))
            {
                SaveFile save = SaveFile::Parse(bytes);
                RepairSave(save);
                fs::path old = path.string() + ".old";
                for (int n = 2; fs::exists(old); n++) old = path.string() + ".old" + std::to_string(n);
                fs::copy_file(path, old, ec);
                if (ec) { log.push_back(id.file + ": not fixed, the old one couldn't be kept (" + ec.message() + ")"); out.push_back(id); continue; }
                const std::vector<uint8_t> now = save.Write();
                std::ofstream o(path, std::ios::binary | std::ios::trunc);
                o.write(reinterpret_cast<const char*>(now.data()), std::streamsize(now.size()));
                for (const std::string& f : id.fixable) log.push_back(id.file + ": " + f);
                if (!id.upToDate) log.push_back(id.file + ": written in the current form");
                log.push_back(id.file + ": the old one kept as " + old.filename().string());
                id.fixable.clear();
                id.upToDate = true;
            }
            out.push_back(std::move(id));
        }
        std::sort(out.begin(), out.end(), [](const SaveIdentity& a, const SaveIdentity& b) { return a.SortKey() < b.SortKey(); });
        return out;
    }
}
