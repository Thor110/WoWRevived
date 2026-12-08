// (round 589, V034-PLAN.md 7.7, README section 15 "Preset files") A preset as a text file of its own, in the main
// folder's Presets (or a mod's), each listed on Game Options' Presets menu by its name, so a preset is changed or added
// without a rebuild:
//
//   [Preset]
//   Name = Modern game                 its row on the menu (Name.fr, Name.de, Name.it, Name.es: in that language)
//   About = The improvements ...       its tool tip on the menu (About.fr ... the same)
//   Base = defaults                    first: defaults (WoW Engine's own), original (as the original game), or none
//                                      (the settings as they are)
//   [Modern]                           then every line below, any section of WoWRevived.ini, set as written
//   Bridge control = 1
//
// Only what the file names changes over its base; the screen, the keys and the sound stay the player's unless named.
#pragma once
#include <string>
#include <string_view>
#include <vector>

namespace wow::presetfile
{
    enum class Base { None, Defaults, Original };

    struct Line { std::string section, key, value; };

    struct Preset
    {
        std::string names[5];       // English, French, German, Italian, Spanish (empty: the English one)
        std::string abouts[5];
        Base base = Base::None;
        std::vector<Line> lines;    // in the file's order
        const std::string& Name(int language) const;
        const std::string& About(int language) const;
    };

    // the file's [Preset] keys and every other section's lines; a line without '=' or outside a section is skipped
    Preset Parse(std::string_view text);
}
