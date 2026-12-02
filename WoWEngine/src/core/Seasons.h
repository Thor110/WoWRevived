// (round 424, the owner: "a markdown document that is like a calendar ... marks all the possible days of the year ...
// so that we can do simple cheer on some days ... its own option ... off by default") the seasonal touches, one table:
// each day that has one (by the player's own local date), its touch (what's drawn on the menus) and a line of cheer
// for each side in the five languages. tools/calendar.py reads this table to write docs/CALENDAR.md, every day of the
// year (29 February too) with what it holds, so a day is added here and the calendar made again.
#pragma once

namespace wow::seasons
{
    struct Day
    {
        int month, day;             // 1-12, 1-31 (29 February only in a leap year)
        const char* touch;          // what the menus show: "christmas" the Santa hats
        const char* cheer[2][5];    // [the Humans, the Martians][English, French, German, Italian, Spanish], UTF-8
    };

    inline constexpr Day Days[] = {
        { 12, 25, "christmas", {
            { "Season's greetings from the War Room: hold fast, and a merry Christmas to all!",
              "Joyeuses fêtes du ministère de la Guerre : tenez bon, et joyeux Noël à tous !",
              "Frohe Festtage aus dem Kriegsministerium: Haltet stand und frohe Weihnachten!",
              "Auguri dalla sala della guerra: tenete duro, e buon Natale a tutti!",
              "Felices fiestas desde la sala de guerra: ¡resistid, y feliz Navidad a todos!" },
            { "The Elders send their warmest heat rays: a merry Christmas from Mars!",
              "Les Anciens vous envoient leurs plus chauds rayons : joyeux Noël de Mars !",
              "Die Ältesten senden ihre wärmsten Hitzestrahlen: frohe Weihnachten vom Mars!",
              "Gli Anziani inviano i loro raggi più caldi: buon Natale da Marte!",
              "Los Ancianos envían sus rayos más cálidos: ¡feliz Navidad desde Marte!" } } },
    };

    inline const Day* Find(int month, int day)
    {
        for (const Day& d : Days)
            if (d.month == month && d.day == day) return &d;
        return nullptr;
    }
}
