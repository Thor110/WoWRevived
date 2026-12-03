#pragma once
// (round 455) A drawing script: the war map drawing's tools (warmap/Drawing.h) called from a text file, a line a
// tool, so a mod, a test or the command line can draw an earth as a player would. MULTIVERSE.md "Drawing scripts"
// lists the words. The drawing screen runs the scripts in Multiverse\Scripts (and a mod's own), the command line's
// --draw-script runs one headless, and the tests run them. A whole script is one stroke (one undo).
//
//     # three new sectors dropped in, the borders shaken, numbered again from the top left
//     keep 50
//     add 40% 30%
//     repeat 2 add random
//     shake
//     renumber
#include "warmap/Drawing.h"

#include <string>
#include <vector>

namespace wow::warmap::draw
{
    struct ScriptResult
    {
        int run = 0;                        // lines that did something
        std::vector<int> bad;               // the lines (from 1) not understood, or that couldn't be done
        Stroke stroke;                      // everything it changed, for one undo
    };
    // a script run on a picture; seed starts its random numbers (the same seed, the same earth)
    ScriptResult RunScript(Picture& p, const std::string& text, uint32_t seed = 1);
    // the words a script knows, one a line with what each does (English: for --draw-script's help and the docs)
    const char* ScriptWords();
}
