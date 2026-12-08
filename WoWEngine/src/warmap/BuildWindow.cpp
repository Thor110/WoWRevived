// The Build List window (0x460B00, "Build List", class 0x804A) for one object's factory, opened from the war map's
// popup (Build, 0x813E with 0x8065, 0x428E41: the factory's war map mode +0x20 set, then its Open, 0x45FA80). See
// docs/WARMAP.md "The Build List window".
#include "warmap/WarMap.h"
#include "frontend/Canvas.h"

#include <algorithm>
#include <cstdio>

namespace wow
{
    namespace
    {
        constexpr int ItemSprite = 0x78, SlotSprite = 0x76, RepeatSprite = 0x6B;
        constexpr int ListBack = 0x2FA, QueueBack = 0x2FB, Promote = 0x2FC;
        constexpr int ListUp = 0x2FD, ListDown = 0x2FE, QueueUp = 0x2FF, QueueDown = 0x300;
        constexpr int ItemFont = 0x6E, TtcFont = 0x70;
        // word_4CA7B8, 4 bytes apart, by the repeat count: the badge's frame (none below 2)
        constexpr int RepeatFrame[5] = { 0, 0, 1, 2, 5 };
    }

    WarMap::BuildLayout WarMap::BuildWindowLayout() const
    {
        BuildLayout l;
        if (!buildWindow) return l;
        const bool human = res.Human();
        // [BuildList] Top is for a 640 x 480 screen: WoWRevived's launcher wrote (height - 340) / 2 for larger ones
        // (WoWLauncher Form1.cs), 70 at 480 rows. A value that doesn't fit 480 rows is taken as one of those and read
        // as 70; the list is then centred as WoWRevived had it, Top's offset kept: in a battle (a tester, update 253)
        // and on the war map, in the panels' space (the owner, update 265)
        const int baseTop = buildTop + 340 > 480 ? 70 : buildTop;
        const int rows = buildWindow->battle ? buildWindow->height : std::max(480, hudH);
        const int left = buildLeft, top = baseTop + (rows - 480) / 2;
        // the list panel (0x461500) at Left, Top: the backdrop, its width less 42 (Human) or 8, and its two
        // scroll buttons
        Rect back = SpriteRect(ListBack, left, top);
        l.list = back;
        l.listUp = SpriteRect(ListUp, left + (human ? 0x1B : 0x1F), top + (human ? 9 : 0x15));
        l.listDown = SpriteRect(ListDown, left + (human ? 0x1A : 0x1F), top + (human ? 0x12C : 0x12B));
        // the items (0x4619A0): five from the scroll position, at x 32, y from 46, each the last's bottom + 2
        const auto options = BuildOptions(buildWindow->ref);
        int y = top + 0x2E;
        for (int i = 0; i < 5 && size_t(buildWindow->scroll + i) < options.size(); i++)
        {
            const int type = options[size_t(buildWindow->scroll + i)];
            auto u = unitData.find(type);
            const IndexedImage* img = res.GetFrame(ItemSprite, u == unitData.end() ? 0 : u->second.counterFrame);
            Rect r{ left + 0x20, y, img ? img->width : 48, img ? img->height : 48 };
            l.items.push_back({ type, r });
            y = r.y + r.h + 2;
        }
        // the queue panel (0x460F10) at Left + 0x58, Top + 0x71: the head's slot, four more, the two scroll buttons
        const int qx = left + 0x58, qy = top + 0x71;
        l.queue = SpriteRect(QueueBack, qx, qy);
        l.queueUp = SpriteRect(QueueUp, qx + 6, qy + (human ? 0x34 : 0x38));
        l.queueDown = SpriteRect(QueueDown, qx + (human ? 5 : 6), qy + (human ? 0xAC : 0xAA));
        l.ttc = { qx + 0x14, qy + 0x29 };
        auto f = factories.find(buildWindow->ref);
        const std::vector<BuildEntry> empty;
        const auto& q = f == factories.end() ? empty : f->second.queue.entries;
        Rect slot = SpriteRect(SlotSprite, qx + 8, qy + (human ? 6 : 0xD));
        l.slots.push_back({ q.empty() ? -1 : 0, slot });
        int sx = qx + (human ? 0xA : 8), sy = qy + (human ? 0x45 : 0x44);
        for (int i = 1; i <= 4; i++)
        {
            const int index = buildWindow->queueScroll + i; // 0x461490
            Rect r = SpriteRect(SlotSprite, sx, sy);
            l.slots.push_back({ size_t(index) < q.size() ? index : -1, r });
            sy = r.y + r.h + 1;
        }
        return l;
    }

    void WarMap::OpenBuildWindow(int ref)
    {
        if (factories.find(ref) == factories.end()) return;
        buildWindow = BuildWindowState{ ref };
    }

    void WarMap::DrawBuildWindow(Canvas& canvas) const
    {
        if (!buildWindow) return;
        auto f = factories.find(buildWindow->ref);
        if (f == factories.end()) return;
        const BuildLayout l = BuildWindowLayout();
        const bool human = res.Human();
        canvas.DrawSprite(ListBack, 0, l.list.x, l.list.y);
        canvas.DrawSprite(ListUp, 0, l.listUp.x, l.listUp.y);
        canvas.DrawSprite(ListDown, 0, l.listDown.x, l.listDown.y);
        // each item (0x462A40): its counter picture lit while the mouse is on it, the build time in days
        // ("%0.1f": the type's days x its battle units, slowed by the sector's supply, 0x460740) in font 0x6E at
        // its bottom right; one that can't be ordered shows the picture 0x96 frames on, and no time
        const int at = CounterOf(buildWindow->ref);
        const int sector = at >= 0 ? counters[size_t(at)].sector : 0;
        float m = 1.0f;
        if (sector >= 1 && sector <= warmap::Count())
        {
            const auto& r = economy[size_t(sector)].ratio;
            const size_t k = size_t(SlotBase(at < 0 || counters[size_t(at)].players));   // (MODERN: the side's slots)
            m = r[k] * r[k + 1] * r[k + 2];
        }
        // (round 605, a player: "a small defence turret will say 4.6 days to complete when in battle, but then on the
        // war map will correctly say 4.0") the resource cheat (youlikeit, byte_58913C) counts here too, as the
        // queue's progress takes it (0x4606D0): every product of supply ratios 1
        if (resourceCheat) m = 1.0f;
        int builderFaction = 2;
        if (buildWindow->ref >= 0 && size_t(buildWindow->ref) < table.size())
            if (auto b = unitData.find(table[size_t(buildWindow->ref)].Type()); b != unitData.end()) builderFaction = b->second.faction;
        for (size_t i = 0; i < l.items.size(); i++)
        {
            const auto& [type, r] = l.items[i];
            auto u = unitData.find(type);
            const int frame = u == unitData.end() ? 0 : u->second.counterFrame;
            // (round 512, V034-PLAN.md 2.20) a type with no picture of its own (its frame 0, the first rifleman's) has
            // its made icon, with [Modern] "Made icons" on and one made (core/MadeIcon.h)
            const Resources::ColourImage* made = frame == 0 && type != 1 ? res.MadeIcon(type) : nullptr;
            // (round 514) the editor's scenery: its made icon, or with none made the empty frame and its number
            if (u != unitData.end() && u->second.faction == 2 && SceneryListed(type))     // (round 583: play's too)
            {
                const Resources::ColourImage* pic = res.MadeIcon(type, true);   // (whatever "Made icons" says)
                if (pic) canvas.DrawColour(*pic, r.x, r.y, 0, pic->height, Canvas::Blend::Opaque);
                else
                {
                    canvas.DrawSprite(ItemSprite, 134, r.x, r.y, buildWindow->hover == 200 + int(i) ? 1 : 0);
                    canvas.DrawString(ItemFont, std::to_string(type), { r.x, r.y + r.h / 2 - 4, r.w, 10 }, TextCentreX);
                }
                continue;
            }
            if (!ItemEnabled(buildWindow->ref, type))
            {
                if (made) canvas.DrawColour(*made, r.x, r.y, 0, made->height, Canvas::Blend::Translucent);
                else canvas.DrawSprite(ItemSprite, frame + 0x96, r.x, r.y);
                continue;
            }
            // (round 469) the other side's types in the editor's lists: their grey frames, as the list's own set holds
            // the other side's only as green-backed leftovers (the owner: "I believe there are grey ones for everything
            // as well, not sure why the green building icons exist, just development leftovers")
            // (round 470, the owner: "there might be use cases for them all") [Editor] "Other side's icons": 0 the grey set,
            // 1 the coloured set as the list's own sprite holds it
            // 2 the coloured set unfiltered. (Round 472, V034-PLAN.md 2.22) at 1 the leftovers are filtered out: the
            // Human types' coloured frames in the Martian file (other colour renders from the game's making) are drawn
            // grey; the Human file's Martian types are proper renders and stay coloured
            // (round 513, V034-PLAN.md 2.25, the owner: "shows the grey ones for the human units and the green ones for the
            // martian units") in play, with Both sides' Build Lists, each type's picture from the half its own side
            // uses: the leftovers filtered as "Other side's icons"=1 (the Martian file's Human types grey)
            const bool other = (EditorBuildLists() || BothSidesLists()) && u != unitData.end() && u->second.faction < 2 && u->second.faction != builderFaction;
            const bool leftover = !human && u != unitData.end() && u->second.faction == 0;
            const int iconSet = EditorBuildLists() ? otherSideIcons : 1;
            const bool otherSide = other && (iconSet == 0 || (iconSet == 1 && leftover));
            if (made) canvas.DrawColour(*made, r.x, r.y, 0, made->height, Canvas::Blend::Opaque);
            else canvas.DrawSprite(ItemSprite, otherSide ? frame + 0x96 : frame, r.x, r.y, buildWindow->hover == 200 + int(i) ? 1 : 0);
            if (u == unitData.end()) continue;
            const float days = float(u->second.battleUnits) * ObjOjd::BuildTable(u->second, human, manufacture) / (1.0f / m);
            char text[32];
            std::snprintf(text, sizeof(text), "%0.1f", double(days));
            const Font* font = res.GetFont(ItemFont);
            const int th = font ? font->Height() : 8;
            canvas.DrawString(ItemFont, text, { r.x, r.y + r.h - th, r.w, th }, TextRight);
        }
        canvas.DrawSprite(QueueBack, 0, l.queue.x, l.queue.y);
        canvas.DrawSprite(QueueUp, 0, l.queueUp.x, l.queueUp.y);
        canvas.DrawSprite(QueueDown, 0, l.queueDown.x, l.queueDown.y);
        // the slots (0x4624A0): the entry's counter picture (lit under the mouse) and, with more than one to make,
        // the repeat badge (GType 0x6B) at its bottom right; the others' promote button (0x2FC)
        const auto& q = f->second.queue.entries;
        for (size_t i = 0; i < l.slots.size(); i++)
        {
            const auto& [index, r] = l.slots[i];
            if (index < 0) continue;
            const BuildEntry& e = q[size_t(index)];
            auto u = unitData.find(e.type);
            canvas.DrawSprite(SlotSprite, u == unitData.end() ? 0 : u->second.counterFrame, r.x, r.y,
                              buildWindow->hover == 300 + int(i) ? 1 : 0);
            if (e.repeat > 1 && e.repeat <= 4)
            {
                const IndexedImage* badge = res.GetFrame(RepeatSprite, RepeatFrame[e.repeat]);
                if (badge) canvas.DrawSprite(RepeatSprite, RepeatFrame[e.repeat], r.x + r.w - badge->width, r.y + r.h - badge->height);
            }
            if (index != 0) canvas.DrawSprite(Promote, 0, PromoteRect(r).x, PromoteRect(r).y);
        }
        // "TTC" (0x461340): when the head will be done, its hours left slowed by the supply, as a route's arrival
        // is shown (0x41B9A0), centred at (0x14, 0x29) in font 0x70
        if (!q.empty())
        {
            std::string ttc = warmap::ArrivalText(game.dateTime, q.front().hours * m, human,
                [&](int month) { return res.String(warmap::MonthText(month)); });
            // (round 408, TESTING.md) centred on that point a long time ("00am 1 Oct") ran out of the queue
            // panel's left, over the Build List's frame: it's moved right just enough to start inside the panel
            const Font* font = res.GetFont(TtcFont);
            const int w = font ? font->Measure(ttc) : 80;
            int x = l.ttc.first - w / 2;
            x = std::max(x, l.queue.x + 3);
            if (l.queue.w > w + 6) x = std::min(x, l.queue.x + l.queue.w - 3 - w);
            canvas.DrawString(TtcFont, ttc, { x, l.ttc.second, w + 1, 12 }, 0);
        }
    }

    // The promote button's place in a slot: its top right (*provisional*: 0x4621C0 aligns it with 0x42F020(9))
    Rect WarMap::PromoteRect(const Rect& slot) const
    {
        Rect p = SpriteRect(Promote, 0, 0);
        return { slot.x + slot.w - p.w, slot.y, p.w, p.h };
    }

    int WarMap::BuildWindowHit(int x, int y) const
    {
        if (!buildWindow) return -1;
        const BuildLayout l = BuildWindowLayout();
        if (l.listUp.Contains(x, y)) return 1;
        if (l.listDown.Contains(x, y)) return 2;
        if (l.queueUp.Contains(x, y)) return 3;
        if (l.queueDown.Contains(x, y)) return 4;
        for (size_t i = 0; i < l.items.size(); i++) if (l.items[i].second.Contains(x, y)) return 200 + int(i);
        for (size_t i = 0; i < l.slots.size(); i++)
            if (l.slots[i].first >= 0)
            {
                if (l.slots[i].first != 0 && PromoteRect(l.slots[i].second).Contains(x, y)) return 400 + int(i);
                if (l.slots[i].second.Contains(x, y)) return 300 + int(i);
            }
        if (l.list.Contains(x, y) || l.queue.Contains(x, y)) return 0;
        return -1;
    }

    // A click in the window: the scroll buttons move the list (0x7E25 / 0x2FD, 0x2FE: one at a time, while
    // there are more than five past it) or the queue (0x2FF / 0x300); an item orders it (0x460D70: a unit with
    // 0x17 -> 0x4603B0, a construction with 0x16 -> 0x460240, the war map placing nothing); a slot takes a repeat
    // off or the entry out (0x4625B0, either button); its promote button moves it to the front (0x4605A0); the
    // window's own background closes it (0x201 / 0x204 in war map mode). Elsewhere the map has the mouse.
    // In battle mode (opened from the battle map, the factory's +0x20 clear) a construction's item starts the
    // placement instead (0x460D70: 0x42E790 with cursor mode 4, or 6 for the fences and walls 0x1C3-0x1C8, 5 for
    // the military bridge 0x1BC), the background doesn't close the window (0x460EF1), and a slot's cancel kills
    // the construction on the battle map (0x462120: 0x80A0) rather than taking it from the sector.
    BuildHost::Click WarMap::BuildWindowAct(int x, int y, bool down)
    {
        Click result;
        const int hit = BuildWindowHit(x, y);
        if (hit < 0) return result;
        result.taken = true;
        const bool battle = buildWindow->battle;
        if (down && hit == 0) { if (!battle) buildWindow.reset(); return result; } // 0x201 / 0x204 on the window itself
        if (down) { buildWindow->pressed = hit; return result; }
        const int was = std::exchange(buildWindow->pressed, -1);
        if (was != hit) return result;
        const int ref = buildWindow->ref;
        const auto options = BuildOptions(ref);
        auto f = factories.find(ref);
        const size_t queued = f == factories.end() ? 0 : f->second.queue.entries.size();
        if (hit == 1) { if (buildWindow->scroll > 0) buildWindow->scroll--; return result; }
        if (hit == 2) { if (size_t(buildWindow->scroll + 5) < options.size()) buildWindow->scroll++; return result; }
        if (hit == 3) { if (buildWindow->queueScroll > 0) buildWindow->queueScroll--; return result; }
        if (hit == 4) { if (size_t(buildWindow->queueScroll + 5) < queued) buildWindow->queueScroll++; return result; }
        const BuildLayout l = BuildWindowLayout();
        if (hit >= 200 && hit < 300)
        {
            const int type = l.items[size_t(hit - 200)].first;
            // (round 473) the editor's pod: landed by the battle map beside the builder
            if (type == warmap::PodType && EditorBuildLists()) { result.pod = battle; return result; }
            // (round 476) a requested pod: the window shuts and the war map waits for its sector to be picked
            if (type == warmap::PodType)
            {
                if (PodsOffered(ref) && !battle) { podPickRef = ref; buildWindow.reset(); }
                return result;
            }
            // (round 514) the editor's scenery: the battle map's placement tool takes it, a click on the ground sets it down
            if (battle && SceneryListed(type)) { result.sceneryType = type; return result; }    // (round 583: play's too)
            if (!ItemEnabled(ref, type)) return result;
            auto u = unitData.find(type);
            // (update 280) the click's action is the caller's to issue as a command (BuildAction carries it out)
            if (u != unitData.end() && u->second.category == 1) { result.action = 1; result.actionRef = ref; result.actionValue = type; }
            else if (u != unitData.end() && u->second.category <= 3)
            {
                if (battle) result.placeType = type;
                else { result.action = 2; result.actionRef = ref; result.actionValue = type; }
            }
            return result;
        }
        if (hit >= 300 && hit < 400) { result.action = 3; result.actionRef = ref; result.actionValue = l.slots[size_t(hit - 300)].first; return result; }
        if (hit >= 400) { result.action = 4; result.actionRef = ref; result.actionValue = l.slots[size_t(hit - 400)].first; return result; }
        return result;
    }

    // The tool tips (0x807C): an item's name, "Requires <building>" (0x51E) when it has a prerequisite, and
    // "This item can only be constructed on the BattleMap" (0x494) for a constructor vehicle's (0x462B50); a
    // slot's, the name (0x4625B0)
    std::string WarMap::BuildWindowTip(int hit) const
    {
        if (!buildWindow) return {};
        const BuildLayout l = BuildWindowLayout();
        int type = 0;
        if (hit >= 200 && hit < 300 && size_t(hit - 200) < l.items.size()) type = l.items[size_t(hit - 200)].first;
        else if (hit >= 300 && hit < 400)
        {
            auto f = factories.find(buildWindow->ref);
            const int index = l.slots[size_t(hit - 300)].first;
            if (f != factories.end() && index >= 0) type = f->second.queue.entries[size_t(index)].type;
        }
        auto u = unitData.find(type);
        if (u == unitData.end()) return {};
        std::string text = res.String(u->second.nameText);
        // (round 474, [Modern] "Build List tips": 1 the name and the type's description, the text of its
        // information page, 2 the description alone; word wrapped, the description's own breaks kept)
        std::string about = buildListTips && u->second.infoPage ? res.String(u->second.infoPage) : std::string();
        if (!about.empty())
        {
            if (const Font* font = res.GetFont(0x6F)) about = WrapText(*font, about, 240);
            text = buildListTips == 2 ? about : text + "\n" + about;
        }
        if (hit >= 300) return text;
        if (u->second.prerequisite)
        {
            auto p = unitData.find(u->second.prerequisite);
            text += "\n" + res.String(0x51E) + " " + (p == unitData.end() ? std::string() : res.String(p->second.nameText));
        }
        bool mapOnly = false;
        ItemEnabled(buildWindow->ref, type, &mapOnly);
        if (mapOnly) text += "\n" + res.String(0x494);
        return text;
    }
}
