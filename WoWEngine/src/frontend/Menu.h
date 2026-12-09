// The stacked full-screen menus (WFullScreenMenu, constructor 0x40A060).
//
// A menu is a heading and push buttons stacked from y = 160 in the order they're added, each taking its plate's
// height. Adding the bottom button (0x40AB00) then centres the whole stack on the screen. The graphics depend on
// the menu's style (the game's +0x94):
//                    heading       button        bottom button
//   style 0          0x3E / 0x3F   0x38 / 0x39   0x38 / 0x3A
//   style 1          0x3E / 0x3F   0x43 / 0x44   0x38 / 0x3A
//   style 2          0x40 / 0x41   0x3B / 0x3C   0x3B / 0x3D
// (plate / glass). The heading's text uses font 0x6D and buttons font 0x73, at the [Colours] levels
// "Menu Heading" (default 7) and "Menu Items" (default 4).
#pragma once
#include "frontend/Screen.h"

#include <functional>
#include <map>

namespace wow
{
    namespace menulayout { struct MenuSpec; }
    struct MenuSpecRef
    {
        const menulayout::MenuSpec* spec = nullptr;
        // the added rows' captions and commands, in the file's order (hidden ones too, so the numbers line up)
        std::vector<std::pair<std::string, int>> added;   // (caption, the command param for the row)
        int command = 0;                                    // the added rows' command id
        int room = 0;                                       // the menus' height (MenuRoom), past which the rows go on pages
        int pageCommand = 0;                                // the Next Page row's command id (0: no pages)
        std::string nextPage;                               // its caption
    };

    struct MenuColours
    {
        int heading = 7;      // [Colours] "Menu Heading"
        int glowFirst = 4;    // [Colours] "Menu Glow First" (dword_4B93F4)
        int glowLast = 9;     // [Colours] "Menu Glow Last" (dword_4B93F8)
        int items = 4;        // [Colours] "Menu Items"
        int staticText = 4;   // [Colours] "Menu Static Text"
        int lineSpacing = 4;  // [Tweak] "Text Line Spacing", for free-standing text
        int messageText = 19; // [Colours] "Message Text" (word_4B9420, the war map message list's level)
    };

    class Menu : public Screen
    {
    public:
        Menu(int id, Resources& res, MenuColours colours, int background, int paletteGroup, int style = 0)
            : Screen(id, res, background, paletteGroup), style(style), colours(colours) {}

        void AddHeading(int textId) { AddHeadingText(res.String(textId)); buttons.back().textId = textId; }
        void AddHeadingText(std::string text);
        void AddButton(int command, int textId, int param = 0);
        // the menu put in the middle of the screen, as a bottom button does (for a menu that ends without one)
        void Centre();
        // (round 504, V034-PLAN.md 2.9, [Modern] "Menu layout") 1 mirrored, 2 flipped, 3 both: where the rows sit in
        // the menu (the columns swapped, the heading at the foot), the plates and text drawn as they are; set by the
        // front end, taken as each menu is first shown
        static inline int layout = 0;
        void AddButtonText(int command, std::string text, int param = 0); // a caption that isn't a TEXT.ojd string
        // MODERN (update 264): text wrapped to the menu's width (WrapBlock; up to 16 lines), drawn on no plate in the
        // menus' static text colour, taking no part in input (a custom campaign's briefing)
        std::string WrapBlock(std::string_view text) const;
        void AddTextBlock(std::string wrapped);
        void RowBacking(int& glass, int& left, int& width) const;   // (round 573) the backing a text block takes
        void AddBottomButton(int command, int textId); // also centres the menu
        void AddBottomButtonText(int command, std::string text);   // the same with a caption of the engine's own
        // A text field (0x40A8C0) holding up to maxLength characters; Enter in it sends command. changed is
        // called with the text after every change.
        void AddTextEntry(std::string text, int maxLength, int command, std::function<void(const std::string&)> changed);
        // Space before the next row.
        void AddGap(int pixels) { nextY += pixels; }
        // Gives the last row added the keyboard focus (0x42EBE0 on the control just made).
        void FocusLast() { if (!buttons.empty()) Focus(buttons.size() - 1); }
        // (round 489) the last row's caret after its text, for a text that's there to be changed
        void CaretAtEnd() { if (!buttons.empty()) buttons.back().caret = int(buttons.back().text.size()); }
        size_t ButtonCount() const { return buttons.size(); }      // (the next row added is this one)

        // Rows that change a value; changed is called with the control after every change.
        using OnChange = std::function<void(Button&)>;
        void AddCheck(int textId, bool value, OnChange changed, int tooltip = 0);             // 0x40A320
        void AddRadio(int textId, int group, bool value, OnChange changed, int tooltip = 0);  // 0x40A630
        // label turns the value into the row's text ("Master Volume - 80%")
        void AddSlider(int value, int max, std::function<std::string(int)> label, OnChange changed); // 0x40AC80
        // (round 478) a button in the second column, level with the row `beside` (a first column's check) and as wide
        // as it: a row's tick and its amount side by side
        void AddButtonBeside(size_t beside, int command, std::string text, int param = 0);
        void FocusAt(size_t index) { if (index < buttons.size()) Focus(index); }

        // The critical event menu's rows (0x40A480, style 2): two columns either side of the screen's centre,
        // the label left-aligned 37 pixels in (0x4B8E00 + 0x4B8E04 + 0x4B8E08). NextColumn starts the second.
        void AddEventCheck(int textId, bool value, OnChange changed);
        void AddEventCheckText(std::string text, bool value, OnChange changed);   // a caption that isn't a TEXT.ojd string
        void SetLastTip(const std::string& text);   // its tool tip, wrapped to the tips' width
        void SetLastSecret() { if (!buttons.empty()) buttons.back().secret = true; }    // (round 624) a password field
        void NextColumn();
        // MODERN: the last row added has its backing drawn as wide as the menu's full rows, its own ends and seams
        // kept (the two-column menus' slider sprite is narrower than their other rows)
        void SetLastText(std::string text) { if (!buttons.empty()) buttons.back().text = std::move(text); }
        // (round 379) the last row's text red: a passive note (a made earth's, not the original's)
        void WarnLast() { if (!buttons.empty()) buttons.back().warn = true; }
        void SetLastLevel(int level) { if (!buttons.empty()) buttons.back().level = level; }   // (round 528: a row in its own text colour)
        // (update 342) a row given another plate and glass, its width theirs (a button row among style 1's checks,
        // given the bottom button's plate so it lines up with it)
        void SetLastPlate(int plate, int glass);
        void WidenLast() { if (!buttons.empty()) buttons.back().widen = SpriteRect(style == 2 ? 0x3B : 0x38, 0, 0).w; }
        // (round 559, WoWEngine.ini) the rows' keys in the engine's order (headings and text blocks too), their
        // captions beside them, for the file's section
        std::vector<std::pair<std::string, std::string>> RowKeys() const { return RowKeysOf(buttons); }
        // (round 586, the menu editor) the rows as the engine made them, kept before the first layout, so the menu can be
        // laid out again as its section changes: their keys, how many, and the menu put back to them (the values the
        // rows have now kept)
        void KeepEngineRows() { if (!kept) { engineRows = buttons; kept = true; } }
        std::vector<std::pair<std::string, std::string>> EngineRowKeys() const { return RowKeysOf(kept ? engineRows : buttons); }
        size_t EngineRowCount() const { return kept ? engineRows.size() : buttons.size(); }
        void ResetLayout();
        // the shown row at a point, -1 if none
        int RowAt(int x, int y) const;
        bool PagedLayout() const { return lay.pages.size() > 1; }
        // how far right the menu's rows are drawn from where they stand (a menu beside a picture: the earth editor's)
        virtual int RowShift() const { return 0; }
        // the menu laid out as its section says: rows hidden, moved, and the file's own rows added (each made by
        // addRow, which adds a row to the menu and returns false if it can't); done once, before the menu is shown
        void ApplyLayout(const MenuSpecRef& spec);
        void TurnPage(int step);
        int LayoutPage() const { return lay.page; }
        void ToLayoutPage(int page) { if (page > 0 && page < int(lay.pages.size())) LayPage(page); }
        int CaptionId(const std::string& caption) const;   // (round 559) a caption's string id, 0 if none has it                         // (the layout's pages: the next, or the one before)
        void SetCommandText(int command, int param, const std::string& text)
            { for (Button& b : buttons) if (b.command.id == command && b.command.param == param) b.text = text; }
        void SetRowText(size_t index, std::string text) { if (index < buttons.size()) buttons[index].text = std::move(text); }
        void EndColumns() { if (column >= 0) nextY = std::max(nextY, columnBottom); }   // rows after the two columns go under the longer


    protected:
        void Changed(size_t index) override;
        void TextChanged(size_t index) override;

        // The glow (WFullScreenMenu 0x40A060, timer 0x8129 every 2 ticks -> 0x40ADC0): the focused control's text
        // level steps between "Menu Glow First" and "Menu Glow Last" and back; when the focus moves, the control
        // it leaves goes back to "Menu Items".
        void Update() override;
        void Arrange();             // (round 504) the menu's rows mirrored / flipped once, as Menu::layout says
        void FitWidth();            // (round 592) a row wider than the menu: the menu widened, else the row shortened
        bool arranged = false;

        const MenuColours& TextColours() const { return colours; }     // (round 403: for screens drawing beside a menu)
    private:
        void Stack(Button button);
        // (round 559) WoWEngine.ini's layout: the units restacked (a line of rows, or a row of the file's), its pages
        struct Unit { std::vector<int> rows; int height = 0; int gap = 0; };
        struct Laid
        {
            std::vector<Unit> units;
            std::vector<std::vector<int>> pages;   // the units on each page (none: one page)
            std::vector<bool> rowShown;            // the rows the file shows
            std::vector<bool> rowFocus;            // the rows that take the focus, as the engine made them
            int pinned = -1, top = -1, pageRow = -1, page = 0, middle = 240;   // (top: the heading, on every page)
            std::string nextPage;
        } lay;
        void LayPage(int page);
        std::map<size_t, std::string> ownCaption;     // (round 559) the rows WoWEngine.ini gives captions of its own
        std::vector<std::pair<std::string, std::string>> RowKeysOf(const std::vector<Button>& rows) const;
        std::vector<Button> engineRows;               // (round 586) KeepEngineRows
        bool kept = false;

        int style;
        MenuColours colours;
        int glowLevel = -1, glowStep = 1, glowTicks = 0;
        int glowing = -1;     // the control the glow is on
        int nextY = 0;
        int column = -1, columnTop = 0, columnBottom = 0;
        std::map<size_t, OnChange> onChange;
        std::map<size_t, std::function<std::string(int)>> labels;
        std::map<size_t, std::function<void(const std::string&)>> onText;
    };
}
