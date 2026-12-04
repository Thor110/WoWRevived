#pragma once
// (round 520, V034-PLAN.md 2.11) Every value of a game's state viewable, kept and editable. The owner (round 456):
// "the economy arrangements factor in to the games potential states as well as research, unit position, building
// arrangement and health, all things, so it is almost incalculable, but these algorithms and values should all be
// viewable and stored or editable somehow or somewhere always".
//
// A save laid out as a list of values, each with a path ("sector.12.HUNI.0.unit.1.health"), its value as text, where
// the save keeps it (the block and the field, as SaveFile.h describes them), whether it can be set, and the rule that
// moves it in play (the code that changes it; HOOKS.md and the docs say more). Setting goes through SaveFile's own
// setters, so what's written is the game's own form.
#include <string>
#include <vector>

namespace wow
{
    struct SaveFile;

    struct StateValue
    {
        std::string path;       // "game.year", "sector.3.owner", "sector.3.HCON.0.value.1"
        std::string value;      // as text
        std::string where;      // where the save keeps it
        std::string rule;       // what changes it in play ("" where nothing does but an edit)
        bool editable = false;
    };

    // every value in the save, in the save's own order
    std::vector<StateValue> StateValues(const SaveFile& save);
    // one value set by its path; empty when done, else why not
    std::string SetStateValue(SaveFile& save, const std::string& path, const std::string& value);
}
