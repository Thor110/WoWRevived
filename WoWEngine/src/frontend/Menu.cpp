#include "frontend/Menu.h"

#include "core/EngineText.h"
#include "core/MenuLayout.h"

#include <algorithm>
#include <map>

namespace wow
{
    namespace
    {
        constexpr int HeadingFont = 0x6D;
        constexpr int ButtonFont = 0x73;
        constexpr int FirstItemY = 0xA0;
        constexpr int ScreenW = 640, ScreenH = 480;
    }

    void Menu::Stack(Button button)
    {
        // each heading, row and bottom button is centred across the menu (0x42F020 with 0x10 from 0x40A7D0, 0x40A320
        // and 0x40AB00), whatever the cursor's x; the bottom button then centres the union of them all (Centre).
        // *Provisional*: only the wide (style 2) menus centre each control; the others keep their left edges together
        // (from x = 0), as the engine's check and slider controls are only their box sprite's width, not the whole
        // control's (0x430CD0), so centring them alone would misplace them
        if (column >= 0) nextY = std::max(nextY, columnBottom); // rows after the columns go below the longer one
        button.rect.y = FirstItemY + nextY;
        size_t index = Place(std::move(button));
        if (style == 2) buttons[index].rect.x += (ScreenW - buttons[index].rect.w) / 2;   // (from x = 0, less any hot spot)
        nextY += buttons[index].rect.h;
    }

    void Menu::AddHeadingText(std::string text)
    {
        Button b;
        b.plate = style == 2 ? 0x40 : 0x3E;
        b.glass = style == 2 ? 0x41 : 0x3F;
        b.font = HeadingFont;
        b.level = colours.heading;
        b.text = std::move(text);
        b.focusable = false;
        Stack(std::move(b));
    }

    void Menu::AddButton(int command, int textId, int param) { AddButtonText(command, res.String(textId), param); buttons.back().textId = textId; }

    std::string Menu::WrapBlock(std::string_view text) const
    {
        const Font* font = res.GetFont(ButtonFont);
        int glass = 0, left = 0, back = 0;
        RowBacking(glass, left, back);
        const int width = back - 24;
        if (!font || width <= 0) return std::string(text);
        // each paragraph (between the text's own line breaks) wrapped on its own: the game's wrap measures on from
        // the text's start across a break, so the lines after one came out short
        std::string out;
        size_t start = 0;
        while (start <= text.size())
        {
            size_t end = text.find('\n', start);
            if (end == std::string_view::npos) end = text.size();
            if (start) out += '\n';
            out += WrapText(*font, text.substr(start, end - start), width);
            start = end + 1;
        }
        return out;
    }

    // (round 573) the see-through backing a text block takes: the menu heading's (the panel the rows sit on, as wide
    // as the rows and the bottom button), its glass where the heading draws it; else the push rows' of the style
    void Menu::RowBacking(int& glass, int& left, int& width) const
    {
        for (const Button& b : buttons)
        {
            if (b.focusable || !b.glass || b.tallGlass) continue;
            const Rect g = SpriteRect(b.glass, 0, 0);
            if (g.w <= 0) continue;
            glass = b.glass;
            width = std::max(g.w, b.rect.w);
            left = b.rect.x - std::max(0, (g.w - b.rect.w) / 2);
            return;
        }
        glass = style == 0 ? 0x39 : style == 1 ? 0x44 : 0x3C;
        width = SpriteRect(style == 2 ? 0x3B : 0x38, 0, 0).w;
        left = style == 2 ? (ScreenW - width) / 2 : 0;
    }

    void Menu::AddTextBlock(std::string wrapped)
    {
        const Font* font = res.GetFont(ButtonFont);
        int lines = 1;
        for (char c : wrapped) if (c == '\n') lines++;
        Button b;
        b.font = ButtonFont;
        b.level = colours.staticText;
        b.text = std::move(wrapped);
        b.textOffset = 12;      // (left-aligned, a margin in)
        b.focusable = false;
        // (update 273, the owner) on the rows' see-through backing, made as tall as the text, so it reads as the
        // menu's other rows do over the background
        // (round 573, the owner: "make sure the text in that menu has the same backing as most options so that it
        // always looks right ... should be done in general"; "that is too wide and isnt the same behind image as all
        // the other buttons") the backing of the row above it, its own image, as wide and where it is
        int glass = 0, left = 0, back = 0;
        RowBacking(glass, left, back);
        b.glass = glass;
        b.tallGlass = true;
        if (column >= 0) nextY = std::max(nextY, columnBottom);
        b.rect.y = FirstItemY + nextY;
        const size_t index = Place(std::move(b));
        Button& placed = buttons[index];
        placed.rect.x = left;
        placed.rect.w = back;
        placed.rect.h = (font ? font->Height() + 2 : 12) * lines + 12;
        nextY += placed.rect.h;
    }

    void Menu::AddButtonText(int command, std::string text, int param)
    {
        Button b;
        b.plate = style == 0 ? 0x38 : style == 1 ? 0x43 : 0x3B;
        b.glass = style == 0 ? 0x39 : style == 1 ? 0x44 : 0x3C;
        b.font = ButtonFont;
        b.level = colours.items;
        b.text = std::move(text);
        b.command = { command, param };
        Stack(std::move(b));
    }

    void Menu::AddCheck(int textId, bool value, OnChange changed, int tooltip)
    {
        Button b;
        b.kind = Button::Kind::Check;
        b.plate = style == 2 ? 0x4B : 0x4D;
        b.glass = style == 2 ? 0x4C : 0x4E;
        b.font = ButtonFont;
        b.level = colours.staticText;
        b.text = res.String(textId);
        b.value = value ? 1 : 0;
        b.tooltip = tooltip;
        b.textId = textId;
        Stack(std::move(b));
        onChange[buttons.size() - 1] = std::move(changed);
    }

    void Menu::AddEventCheckText(std::string text, bool value, OnChange changed)
    {
        AddEventCheck(0, value, std::move(changed));
        // two spaces before the caption, as WoWRevived's TEXT.ojd has before the game's own check box captions:
        // without them the text's start runs over the tick / cross
        buttons.back().text = "  " + std::move(text);
    }

    void Menu::AddRadio(int textId, int group, bool value, OnChange changed, int tooltip)
    {
        AddCheck(textId, value, std::move(changed), tooltip);
        buttons.back().kind = Button::Kind::Radio;
        buttons.back().group = group;
    }

    void Menu::AddSlider(int value, int max, std::function<std::string(int)> label, OnChange changed)
    {
        Button b;
        b.kind = Button::Kind::Slider;
        b.plate = style == 2 ? 0x347 : 0x345;
        b.glass = style == 2 ? 0x348 : 0x346;
        b.font = ButtonFont;
        b.level = colours.staticText;
        b.max = std::max(max, 0);
        b.value = std::clamp(value, 0, b.max);
        b.text = label(b.value);
        Stack(std::move(b));
        onChange[buttons.size() - 1] = std::move(changed);
        labels[buttons.size() - 1] = std::move(label);
    }

    void Menu::AddButtonBeside(size_t beside, int command, std::string text, int param)
    {
        if (beside >= buttons.size()) { AddButtonText(command, std::move(text), param); return; }
        Button b;
        b.plate = 0x4B;
        b.glass = 0x4C;
        b.font = ButtonFont;
        b.level = colours.items;
        b.text = std::move(text);
        b.command = { command, param };
        b.rect.x = ScreenW / 2;
        b.rect.y = buttons[beside].rect.y;
        const size_t index = Place(std::move(b));
        columnBottom = std::max(columnBottom, buttons[index].rect.y + buttons[index].rect.h - FirstItemY);
    }

    void Menu::AddEventCheck(int textId, bool value, OnChange changed)
    {
        // the columns at W / 2 less the checkbox control's width and at W / 2 (0x40A54A-0x40A580), then centred with
        // the rest by the bottom button
        const IndexedImage* plate = res.GetFrame(0x4B, 0);
        const int ColumnWidth = plate ? plate->width : 270;
        if (column < 0) { column = 0; columnTop = FirstItemY + nextY; }
        Button b;
        b.kind = Button::Kind::Check;
        b.plate = 0x4B;
        b.glass = 0x4C;
        b.font = ButtonFont;
        b.level = colours.staticText;
        b.text = res.String(textId);
        b.textOffset = 37;
        b.textId = textId;
        b.value = value ? 1 : 0;
        b.rect.x = column == 0 ? ScreenW / 2 - ColumnWidth : ScreenW / 2;
        b.rect.y = FirstItemY + nextY;
        size_t index = Place(std::move(b));
        nextY += buttons[index].rect.h;
        columnBottom = std::max(columnBottom, nextY);
        onChange[index] = std::move(changed);
    }

    // (a tool tip from TEXT.ojd is one line: broken here at the spaces, as near 46 characters a line as it goes)
    void Menu::SetLastTip(const std::string& text)
    {
        if (buttons.empty()) return;
        std::string out, line;
        size_t start = 0;
        while (start <= text.size())
        {
            size_t end = text.find(' ', start);
            if (end == std::string::npos) end = text.size();
            const std::string word = text.substr(start, end - start);
            if (!line.empty() && line.size() + 1 + word.size() > 46) { out += line + "\n"; line = word; }
            else line += (line.empty() ? "" : " ") + word;
            start = end + 1;
        }
        buttons.back().tipText = out + line;
    }

    void Menu::NextColumn()
    {
        column = 1;
        nextY = columnTop - FirstItemY;
    }

    void Menu::Changed(size_t index)
    {
        auto label = labels.find(index);
        if (label != labels.end()) buttons[index].text = label->second(buttons[index].value);
        // (round 559) a caption of WoWEngine.ini's own kept as the value changes
        if (auto own = ownCaption.find(index); own != ownCaption.end())
        {
            std::string& text = buttons[index].text;
            const size_t colon = text.find(": ");
            if (label != labels.end() || colon != std::string::npos) text = own->second + (colon != std::string::npos ? text.substr(colon) : "");
        }
        auto handler = onChange.find(index);
        if (handler != onChange.end() && handler->second) handler->second(buttons[index]);
    }

    void Menu::AddTextEntry(std::string text, int maxLength, int command, std::function<void(const std::string&)> changed)
    {
        Button b;
        b.kind = Button::Kind::Edit;
        b.plate = style == 0 ? 0x38 : style == 1 ? 0x43 : 0x3B;
        b.glass = style == 0 ? 0x39 : style == 1 ? 0x44 : 0x3C;
        b.font = ButtonFont;
        b.level = colours.items;
        b.maxLength = maxLength;
        b.text = text.substr(0, size_t(std::max(maxLength, 0)));
        b.command = { command, 0 };
        Stack(std::move(b));
        onText[buttons.size() - 1] = std::move(changed);
    }

    void Menu::TextChanged(size_t index)
    {
        auto handler = onText.find(index);
        if (handler != onText.end() && handler->second) handler->second(buttons[index].text);
    }

    void Menu::SetLastPlate(int plate, int glass)
    {
        if (buttons.empty()) return;
        Button& b = buttons.back();
        const Rect now = SpriteRect(plate, 0, 0);
        b.plate = plate;
        b.glass = glass;
        b.rect.x = buttons.front().rect.x;          // (in line with the rows' left, as the bottom button will be)
        b.rect.w = now.w;
        b.rect.h = now.h;
    }

    void Menu::AddBottomButton(int command, int textId) { AddBottomButtonText(command, res.String(textId)); }

    void Menu::AddBottomButtonText(int command, std::string text)
    {
        Button b;
        b.plate = style == 2 ? 0x3B : 0x38;
        b.glass = style == 2 ? 0x3D : 0x3A;
        b.font = ButtonFont;
        b.level = colours.items;
        b.text = std::move(text);
        b.command = { command, 0 };
        Stack(std::move(b));
        Centre();
    }

    void Menu::Centre()
    {
        if (buttons.empty()) return;
        int left = buttons[0].rect.x, top = buttons[0].rect.y, right = left, bottom = top;
        for (const Button& b : buttons)
        {
            left = std::min(left, b.rect.x);
            top = std::min(top, b.rect.y);
            right = std::max(right, b.rect.x + b.rect.w);
            bottom = std::max(bottom, b.rect.y + b.rect.h);
        }
        // the game moves the whole stack so its bounding box is in the middle of the screen (0x42E630 over the union
        // of the children's rects, applied by 0x42EEC0, 0x40ABDA), every style alike: only the event menu's columns,
        // placed by hand, move it
        int dx = (ScreenW - (right - left)) / 2 - left;
        int dy = (ScreenH - (bottom - top)) / 2 - top;
        for (Button& b : buttons) { b.rect.x += dx; b.rect.y += dy; }
    }

    // (round 504, [Modern] "Menu layout") once the menu is built: each row mirrored and / or flipped inside the rows'
    // bounding box (so the box, the menu's place, stays), and Up and Down swapped when flipped
    void Menu::Arrange()
    {
        if (arranged) return;
        arranged = true;
        FitWidth();
        if (!layout || buttons.empty()) return;
        int left = buttons[0].rect.x, top = buttons[0].rect.y, right = left, bottom = top;
        for (const Button& b : buttons)
        {
            left = std::min(left, b.rect.x);
            top = std::min(top, b.rect.y);
            right = std::max(right, b.rect.x + b.rect.w);
            bottom = std::max(bottom, b.rect.y + b.rect.h);
        }
        for (Button& b : buttons)
        {
            if (layout & 1) b.rect.x = left + right - b.rect.x - b.rect.w;
            if (layout & 2) b.rect.y = top + bottom - b.rect.y - b.rect.h;
        }
        rowsFlipped = (layout & 2) != 0;
    }

    // (round 592, V034-PLAN.md 7.4: every menu fits 640x480 in each language) a row whose words are wider than it:
    // the rows as wide as the menu all widened together, centred where they were, as far as the screen less 8 on
    // each side (their backing and control drawn widened, as Button::widen does); a menu with a text block (wrapped
    // to the menu's width) or in columns isn't widened. What is still too wide is shortened with "...", the whole
    // caption its tool tip
    void Menu::FitWidth()
    {
        if (buttons.empty()) return;
        auto widest = [&](const Button& b) {
            const Font* font = res.GetFont(b.font);
            int w = 0;
            for (size_t start = 0; font;)
            {
                const size_t end = b.text.find('\n', start);
                w = std::max(w, font->Measure(std::string_view(b.text).substr(start, end == std::string::npos ? std::string::npos : end - start)));
                if (end == std::string::npos) break;
                start = end + 1;
            }
            return w;
        };
        int left = buttons[0].rect.x, right = left + buttons[0].rect.w;
        bool block = false;
        for (const Button& b : buttons)
        {
            left = std::min(left, b.rect.x);
            right = std::max(right, b.rect.x + b.rect.w);
            if (b.tallGlass && !b.focusable) block = true;
        }
        const int panel = right - left;
        auto full = [&](const Button& b) { return b.rect.x == left && b.rect.w == panel; };
        int need = 0;
        for (const Button& b : buttons)
            if (full(b) && b.kind != Button::Kind::Edit && !b.text.empty())
                need = std::max(need, widest(b) + (b.textOffset < 0 ? 0 : b.textOffset) + 28);
        if (!block && need > panel)
        {
            const int to = std::min(need, ScreenW - 16);
            const int grow = to - panel;
            for (Button& b : buttons)
                if (full(b)) { b.rect.x -= grow / 2; b.rect.w = to; b.widen = to; }
        }
        for (Button& b : buttons)
        {
            if (b.kind == Button::Kind::Edit || b.text.empty() || b.text.find('\n') != std::string::npos || (b.tallGlass && !b.focusable)) continue;
            const Font* font = res.GetFont(b.font);
            const int room = (b.textOffset < 0 ? b.rect.w : b.rect.w - b.textOffset) - 8;
            if (!font || b.rect.w <= 0 || widest(b) <= room) continue;
            if (b.tipText.empty() && !b.tooltip) b.tipText = b.text;
            std::string t = b.text;
            while (!t.empty() && font->Measure(t + "...") > room) t.pop_back();
            while (!t.empty() && t.back() == ' ') t.pop_back();
            b.text = t + "...";
        }
    }

    // (round 559) a caption back to its string's id: the game's and the engine's strings, in the install's language,
    // looked up once (again when the language or the strings change), the first id of a caption kept
    int Menu::CaptionId(const std::string& caption) const
    {
        static const Resources* made = nullptr;
        static std::string stamp;
        static std::map<std::string, int> ids;
        static std::vector<std::pair<std::string, int>> starts;    // a filled-in string's text before its first %
        const std::string now = res.String(enginetext::NextPage) + "|" + res.String(0x40F);
        if (made != &res || stamp != now)
        {
            made = &res;
            stamp = now;
            ids.clear();
            starts.clear();
            for (int id = 1; id <= enginetext::Last; id++)
            {
                std::string text = res.String(id);
                std::replace(text.begin(), text.end(), '\n', ' ');
                if (const size_t pc = text.find('%'); pc != std::string::npos)
                {
                    std::string start = text.substr(0, pc);
                    while (!start.empty() && (start.back() == ' ' || start.back() == ':' || start.back() == '(')) start.pop_back();
                    if (start.size() >= 4) starts.push_back({ start, id });
                    continue;
                }
                while (!text.empty() && text.front() == ' ') text.erase(0, 1);
                while (!text.empty() && (text.back() == ' ' || text.back() == ':')) text.pop_back();
                if (!text.empty()) ids.emplace(text, id);
            }
        }
        auto it = ids.find(caption);
        if (it != ids.end()) return it->second;
        // else the longest filled-in string it begins with
        int best = 0;
        size_t length = 0;
        for (const auto& [start, id] : starts)
            if (start.size() > length && caption.compare(0, start.size(), start) == 0) { best = id; length = start.size(); }
        return best;
    }

    std::vector<std::pair<std::string, std::string>> Menu::RowKeysOf(const std::vector<Button>& rows) const
    {
        std::vector<std::pair<std::string, std::string>> out;
        std::vector<std::string> used;
        for (const Button& b : rows)
        {
            std::string caption = b.text;
            while (!caption.empty() && caption.front() == ' ') caption.erase(0, 1);
            std::replace(caption.begin(), caption.end(), '\n', ' ');      // (a text block's wrapped lines)
            int textId = b.textId;
            std::string label = caption;
            // a row showing its value ("Menu scale: 100%"): its label before the colon names it
            if (const size_t colon = caption.find(": "); colon != std::string::npos) label = caption.substr(0, colon);
            if (!textId && !b.command.id) textId = CaptionId(caption);
            if (!textId && !b.command.id) textId = CaptionId(label);
            std::string key;
            if (b.kind == Button::Kind::Edit) key = b.command.id ? menulayout::RowKey(0, b.command.id, b.command.param, "") : "nentry";
            else key = menulayout::RowKey(textId, b.command.id, b.command.param, label);
            out.push_back({ menulayout::Unique(key, used), caption });
        }
        return out;
    }

    // (round 559, TASKLIST U2, README section 15 "Menus file") the menu laid out as WoWEngine.ini's section for it
    // says. The rows are taken in lines (the rows side by side, at one height, go together: a two-column menu's
    // pair, a row and the button beside it); the lines restacked in the file's order, each keeping the space it had
    // above it, the hidden rows taking none (a line with one of its pair hidden keeps its place, the hidden one's
    // cell left empty), then the whole put back round the middle it had. The rows keep their numbers (the code that
    // made the menu goes on finding them); Up and Down follow the new order. A layout taller than the room the
    // screen gives the menus (ref.room, as the lists' pages are: [Menu pages], Longer menu pages) is split into
    // pages, a Next Page row cycling through them, the menu's last row (its way back) on every page.
    void Menu::ApplyLayout(const MenuSpecRef& ref)
    {
        if (!ref.spec || buttons.empty()) return;
        const size_t engineRows = buttons.size();
        std::vector<std::string> keys;
        for (const auto& [key, caption] : RowKeys()) keys.push_back(key);
        const std::vector<int> order = menulayout::Order(*ref.spec, keys);
        // nothing to change: the menu as the engine made it
        bool same = order.size() == engineRows;
        for (size_t i = 0; same && i < order.size(); i++) same = order[i] == int(i);
        for (const menulayout::Line& l : ref.spec->lines)
            if (!l.hidden && l.text.size() >= 2 && l.text.front() == '"' && l.text.back() == '"') same = false;
        int top = buttons[0].rect.y, bottom = top, left = buttons[0].rect.x, right = left + buttons[0].rect.w;
        for (const Button& b : buttons)
        {
            top = std::min(top, b.rect.y);
            bottom = std::max(bottom, b.rect.y + b.rect.h);
            left = std::min(left, b.rect.x);
            right = std::max(right, b.rect.x + b.rect.w);
        }
        // (round 592) the same rows still go on pages where they're taller than the room
        if (same && (ref.room <= 0 || !ref.pageCommand || bottom - top <= ref.room - 16)) return;
        lay = {};
        lay.middle = (top + bottom) / 2;

        // the engine's lines: rows at one height
        std::vector<int> lineOf(engineRows, -1), lineTop, lineHeight;
        for (size_t i = 0; i < engineRows; i++)
        {
            for (size_t l = 0; l < lineTop.size(); l++)
                if (buttons[i].rect.y == lineTop[l]) { lineOf[i] = int(l); lineHeight[l] = std::max(lineHeight[l], buttons[i].rect.h); break; }
            if (lineOf[i] >= 0) continue;
            lineOf[i] = int(lineTop.size());
            lineTop.push_back(buttons[i].rect.y);
            lineHeight.push_back(buttons[i].rect.h);
        }
        // each line's space above it, from the bottom of the line above
        std::vector<int> byTop(lineTop.size());
        for (size_t l = 0; l < byTop.size(); l++) byTop[l] = int(l);
        std::sort(byTop.begin(), byTop.end(), [&](int x, int y) { return lineTop[size_t(x)] < lineTop[size_t(y)]; });
        std::vector<int> lineGap(lineTop.size(), 0);
        for (size_t k = 1; k < byTop.size(); k++)
            lineGap[size_t(byTop[k])] = std::max(0, lineTop[size_t(byTop[k])] - (lineTop[size_t(byTop[k - 1])] + lineHeight[size_t(byTop[k - 1])]));

        std::vector<bool> focusable, visible;
        for (const Button& b : buttons) { focusable.push_back(b.focusable); visible.push_back(b.visible); }
        // hidden rows
        std::vector<bool> shown(engineRows, false);
        for (int r : order) if (r >= 0) shown[size_t(r)] = true;
        for (size_t i = 0; i < engineRows; i++)
            if (!shown[i]) { buttons[i].visible = false; buttons[i].focusable = false; }

        // captions of the file's own ("t1405 = \"Saves\""): the row's text, a value it shows kept after it
        for (size_t i = 0; i < engineRows; i++)
        {
            const menulayout::Line* line = ref.spec->Find(keys[i]);
            if (!line || line->hidden || line->text.size() < 2 || line->text.front() != '"' || line->text.back() != '"') continue;
            const std::string own = line->text.substr(1, line->text.size() - 2);
            std::string& text = buttons[i].text;
            const std::string lead = text.substr(0, text.find_first_not_of(' ') == std::string::npos ? 0 : text.find_first_not_of(' '));
            const size_t colon = text.find(": ");
            text = lead + own + (colon != std::string::npos && buttons[i].kind != Button::Kind::Edit ? text.substr(colon) : "");
            ownCaption[i] = own;
        }

        auto addRow = [&](int command, const std::string& text, int param)
        {
            AddButtonText(command, text, param);
            Button& b = buttons.back();
            b.rect.x = (left + right - b.rect.w) / 2;        // in line with the rows: centred on their middle
            return int(buttons.size() - 1);
        };
        // the units restacked: a line, or a row of the file's own
        std::vector<int> unitOfLine(lineTop.size(), -1);
        for (int r : order)
        {
            if (r < 0)
            {
                const size_t n = size_t(-1 - r);
                if (n >= ref.added.size()) continue;
                const int row = addRow(ref.command, ref.added[n].first, ref.added[n].second);
                lay.units.push_back({ { row }, buttons[size_t(row)].rect.h, 0 });
                continue;
            }
            const int l = lineOf[size_t(r)];
            if (unitOfLine[size_t(l)] < 0)
            {
                unitOfLine[size_t(l)] = int(lay.units.size());
                Unit u;
                u.height = lineHeight[size_t(l)];
                u.gap = lineGap[size_t(l)];
                for (size_t i = 0; i < engineRows; i++) if (lineOf[i] == l) u.rows.push_back(int(i));
                // the line's rows in the file's order first (the rest after: for Up and Down)
                lay.units.push_back(std::move(u));
            }
        }
        if (!lay.units.empty()) lay.units.front().gap = 0;
        // the menu's way back (the engine's last row, last in the file too) kept on every page
        const int last = int(engineRows) - 1;
        if (!lay.units.empty() && std::find(lay.units.back().rows.begin(), lay.units.back().rows.end(), last) != lay.units.back().rows.end()
            && buttons[size_t(last)].command.id)
            lay.pinned = int(lay.units.size()) - 1;

        // the menu's heading (its first unit, taking no input) at the top of every page too
        if (!lay.units.empty() && lay.pinned != 0)
        {
            bool heading = true;
            for (int r : lay.units.front().rows) if (size_t(r) >= focusable.size() || focusable[size_t(r)]) heading = false;
            if (heading) lay.top = 0;
        }
        // the pages: as many units as fit the room, in order
        int total = 0;
        for (const Unit& u : lay.units) total += u.gap + u.height;
        const int room = ref.room > 0 ? ref.room - 16 : 1 << 30;
        if (total > room && ref.pageCommand)
        {
            lay.pageRow = addRow(ref.pageCommand, ref.nextPage, 0);
            // (round 600, the owner: Next page "doesn't have the right images behind it"; "it should use the same
            // backing as the sliders but no front slider") the sliders' plate and glass (0x345/0x346, 0x347/0x348 in
            // the third style), as wide as the way back below it and in line with it
            {
                Button& b = buttons[size_t(lay.pageRow)];
                b.plate = 0;        // (the slider's plate is its knob, drawn by position)
                b.glass = style == 2 ? 0x348 : 0x346;
                if (const IndexedImage* g = res.GetFrame(b.glass)) b.rect.h = g->height;
                if (lay.pinned >= 0)
                {
                    const Button& back = buttons[size_t(last)];
                    b.rect.x = back.rect.x; b.rect.w = back.rect.w; b.widen = std::max(back.widen, back.rect.w);
                }
            }
            const int fixed = buttons[size_t(lay.pageRow)].rect.h + (lay.pinned >= 0 ? lay.units[size_t(lay.pinned)].height + lay.units[size_t(lay.pinned)].gap : 0)
                + (lay.top >= 0 ? lay.units[size_t(lay.top)].height : 0);
            std::vector<int> page;
            int h = fixed;
            for (int u = 0; u < int(lay.units.size()); u++)
            {
                if (u == lay.pinned || u == lay.top) continue;
                const int need = (page.empty() ? 0 : lay.units[size_t(u)].gap) + lay.units[size_t(u)].height;
                if (!page.empty() && h + need > room) { lay.pages.push_back(page); page.clear(); h = fixed; }
                h += page.empty() ? lay.units[size_t(u)].height : need;
                page.push_back(u);
            }
            if (!page.empty()) lay.pages.push_back(page);
            if (lay.pages.size() < 2) { lay.pages.clear(); buttons[size_t(lay.pageRow)].visible = false; buttons[size_t(lay.pageRow)].focusable = false; lay.pageRow = -1; }
        }
        lay.nextPage = ref.nextPage;
        lay.rowShown = shown;
        for (size_t i = 0; i < engineRows; i++) lay.rowShown[i] = shown[i] && visible[i];
        lay.rowShown.resize(buttons.size(), true);
        lay.rowFocus = focusable;
        lay.rowFocus.resize(buttons.size(), true);
        if (lay.pageRow >= 0) lay.rowShown[size_t(lay.pageRow)] = true;
        LayPage(0);
    }

    // (round 586) the menu put back as the engine made it, for its section to be laid on again: each row's value kept,
    // and its text (a caption of the file's own taken off, the value it shows after it kept)
    void Menu::ResetLayout()
    {
        if (!kept) return;
        std::vector<Button> now = std::move(buttons);
        buttons = engineRows;
        for (size_t i = 0; i < buttons.size() && i < now.size(); i++)
        {
            Button& b = buttons[i];
            b.value = now[i].value;
            b.caret = now[i].caret;
            if (b.kind == Button::Kind::Edit) { b.text = now[i].text; b.secret = now[i].secret; b.reveal = now[i].reveal; continue; }
            const auto own = ownCaption.find(i);
            if (own == ownCaption.end()) { b.text = now[i].text; continue; }
            const size_t was = now[i].text.find(": "), engine = b.text.find(": ");
            if (was != std::string::npos && engine != std::string::npos) b.text = b.text.substr(0, engine) + now[i].text.substr(was);
        }
        ownCaption.clear();
        lay = {};
        navOrder.clear();
        arranged = false;
        glowing = -1;
        if (selected >= int(buttons.size())) selected = -1;
        pressed = -1;
    }

    int Menu::RowAt(int x, int y) const
    {
        x -= RowShift();
        for (size_t i = 0; i < buttons.size(); i++)
        {
            const Rect& r = buttons[i].rect;
            if (buttons[i].visible && x >= r.x && x < r.x + r.w && y >= r.y && y < r.y + r.h) return int(i);
        }
        return -1;
    }

    void Menu::TurnPage(int step)
    {
        if (lay.pages.size() < 2) return;
        const int n = int(lay.pages.size());
        LayPage(((lay.page + step) % n + n) % n);
        if (lay.pageRow >= 0) selected = lay.pageRow;
    }

    void Menu::LayPage(int page)
    {
        lay.page = page;
        std::vector<int> units;
        if (lay.pages.empty()) for (int u = 0; u < int(lay.units.size()); u++) units.push_back(u);
        else
        {
            units = lay.pages[size_t(page)];
            if (lay.top >= 0) units.insert(units.begin(), lay.top);
            if (lay.pinned >= 0) units.push_back(lay.pinned);
        }
        // every row of a unit not on this page put away; those on it shown (unless the file hides them)
        std::vector<bool> here(buttons.size(), false);
        for (int u : units) for (int r : lay.units[size_t(u)].rows) here[size_t(r)] = true;
        for (const Unit& u : lay.units)
            for (int r : u.rows)
            {
                buttons[size_t(r)].visible = here[size_t(r)] && lay.rowShown[size_t(r)];
                buttons[size_t(r)].focusable = buttons[size_t(r)].visible && lay.rowFocus[size_t(r)];
            }
        int y = 0;
        std::vector<int> nav;
        std::vector<int> placed(buttons.size(), 0);
        for (size_t k = 0; k < units.size(); k++)
        {
            const Unit& u = lay.units[size_t(units[k])];
            // the page row just before the way back (or last)
            if (lay.pageRow >= 0 && int(units[k]) == lay.pinned)
            {
                placed[size_t(lay.pageRow)] = y;     // (round 600: no gap above it)
                y += buttons[size_t(lay.pageRow)].rect.h;
                nav.push_back(lay.pageRow);
            }
            if (k) y += u.gap;
            for (int r : u.rows) { placed[size_t(r)] = y; nav.push_back(r); }
            y += u.height;
        }
        if (lay.pageRow >= 0 && lay.pinned < 0)
        {
            placed[size_t(lay.pageRow)] = y;     // (round 600: no gap above it)
            y += buttons[size_t(lay.pageRow)].rect.h;
            nav.push_back(lay.pageRow);
        }
        const int top = lay.middle - y / 2;
        for (int r : nav) buttons[size_t(r)].rect.y = top + placed[size_t(r)];
        if (lay.pageRow >= 0)
            buttons[size_t(lay.pageRow)].text = lay.nextPage + " (" + std::to_string(page + 1) + "/" + std::to_string(lay.pages.size()) + ")";
        navOrder = nav;
        if (selected < 0 || !Usable(selected)) { selected = -1; for (int r : nav) if (Usable(r)) { selected = r; break; } }
    }

    void Menu::Update()
    {
        Arrange();
        Screen::Update();
        if (++glowTicks < 2) return;
        glowTicks = 0;
        if (glowLevel < 0) glowLevel = colours.glowFirst;
        if (selected < 0 || size_t(selected) >= buttons.size()) return;
        if (selected != glowing)
        {
            if (glowing >= 0 && size_t(glowing) < buttons.size()) buttons[size_t(glowing)].level = colours.items;
            glowing = selected;
        }
        glowLevel += glowStep;
        if (glowLevel > colours.glowLast) { glowLevel--; glowStep = -1; }
        if (glowLevel < colours.glowFirst) { glowLevel++; glowStep = 1; }
        buttons[size_t(selected)].level = glowLevel;
    }
}
