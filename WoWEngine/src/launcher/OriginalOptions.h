#pragma once
// (round 623, the owner: "the original game page should bring across all of the old launchers options, though the
// network version is not required, nor the keyboard shortcuts as they were never working") WoWRevived's old
// launcher's settings for the original game (WoWLauncher/Form1.cs and Form2.cs), for WoWLauncher's page of the
// original game's options. Each writes the same WoWRevived.ini keys the old launcher did, so the two executables keep
// one set of settings; the files the original needs moved (its backgrounds and war map for the resolution, Enhanced
// Assets, the larger minimaps' counters) are listed by FilesForOriginal and put in DAT only while it runs.

#include <filesystem>
#include <string>
#include <utility>
#include <vector>

namespace wow::launcher::original
{
    enum class Page { Main, Advanced };

    struct Row
    {
        std::string label;
        bool enabled = true;
    };

    // what a row asks the launcher to do beyond changing a setting
    enum class Action { None, OpenAdvanced, OpenTools, OpenManual };

    // the old launcher's resolutions (640 x 480 to 1920 x 1080) the display has, then its larger ones ("over 1920 x
    // 1080", through ddraw.ini), each "WxH"; an empty display list (not known) keeps all fourteen
    std::vector<std::string> Resolutions(const std::vector<std::pair<int, int>>& displayModes);

    // the page's rows, without Back; `tools` WoWViewer.exe if there is one, `manual` the manual's PDF if there is one
    std::vector<Row> Rows(const std::filesystem::path& game, Page page, const std::vector<std::string>& resolutions,
                          const std::filesystem::path& tools, const std::filesystem::path& manual);

    // a row clicked: `dir` 1 (left button, the wheel up) or -1 (right button, the wheel down), `big` ten steps (Shift)
    Action Step(const std::filesystem::path& game, Page page, int row, int dir, bool big, const std::vector<std::string>& resolutions);

    // the old launcher's Restore defaults: Medium, its values, fog on, enemies hidden, 12 turrets
    void Restore(const std::filesystem::path& game);

    // a start's difficulty: the computer's strength for the side played, as the old launcher's Start buttons set it
    // (a Custom difficulty keeps its own)
    void ApplyDifficultyForSide(const std::filesystem::path& game, bool human);

    // a file the original needs in DAT while it runs: `from` / `name`, put in as `as`
    struct Put
    {
        std::filesystem::path from;
        std::string name, as;
    };
    // everything for this start: the resolution's backgrounds and war map, Enhanced Assets, the larger minimaps'
    // counters; one file per name in DAT (the counters' larger variant over the enhanced one)
    std::vector<Put> FilesForOriginal(const std::filesystem::path& game, const std::filesystem::path& launcherDir);

    // OBJ.ojd's turret build limit (the six bytes the old launcher's Advanced page changed), 0 when it can't be read
    int TurretLimit(const std::filesystem::path& game);
    bool SetTurretLimit(const std::filesystem::path& game, int limit);
}
