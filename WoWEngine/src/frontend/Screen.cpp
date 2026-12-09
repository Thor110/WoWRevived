#include "frontend/Screen.h"

#include <SDL3/SDL_clipboard.h>
#include <SDL3/SDL_keyboard.h>
#include <SDL3/SDL_stdinc.h>
#include <SDL3/SDL_keycode.h>

#include <SDL3/SDL_log.h>
#include <algorithm>
#include <cstdlib>
#include <set>
#include <string>
#include <utility>

namespace wow
{
    Rect Screen::SpriteRect(int gtype, int x, int y) const
    {
        const IndexedImage* image = res.GetFrame(gtype);
        return { x, y, image ? image->width : 0, image ? image->height : 0 };
    }

    size_t Screen::Place(Button button)
    {
        Rect size = SpriteRect(button.plate, button.rect.x, button.rect.y);
        button.rect.w = size.w;
        button.rect.h = size.h;
        buttons.push_back(std::move(button));
        if (selected < 0 && Usable(int(buttons.size()) - 1)) selected = int(buttons.size()) - 1;
        return buttons.size() - 1;
    }

    bool Screen::Usable(int index) const
    {
        if (index < 0 || size_t(index) >= buttons.size()) return false;
        const Button& b = buttons[size_t(index)];
        return b.visible && b.focusable;
    }

    void Screen::DrawButton(Canvas& canvas, const Button& b, bool lit, bool down) const
    {
        if (!b.visible) return;
        int plateFrame = 0, glassFrame = 0;
        switch (b.kind)
        {
        case Button::Kind::Push:
        case Button::Kind::Graphic:
        case Button::Kind::Edit:
            // 0x433DB0: 0 normal, 1 highlighted, 2 pressed and highlighted, 3 pressed but not highlighted
            plateFrame = glassFrame = down ? (lit ? 2 : 3) : lit ? 1 : 0;
            // (round 600) a row on a slider's backing alone (a menu's Next page): its two frames, lit or not
            if (!b.plate && b.glass && (b.glass == 0x346 || b.glass == 0x348)) glassFrame = lit || down ? 1 : 0;
            break;
        case Button::Kind::Check:
        case Button::Kind::Radio:
            plateFrame = glassFrame = b.value ? (lit ? 2 : 3) : (lit ? 1 : 0);
            break;
        case Button::Kind::Slider:
        {
            // 0x432080: (the frame count / 2 - 1) x the position, divided by the maximum, truncating (0x4320B6 div)
            int position = b.max > 0 ? b.value * 10 / b.max : 0;
            plateFrame = position + (lit ? 11 : 0);
            glassFrame = lit ? 1 : 0;
            break;
        }
        }
        // MODERN: a backing wider than the control on it is centred under it (a loose hugeslda.spr made 540 wide,
        // the full rows' width, under the 520 wide slider hugesld.spr); one narrower than the row asks for
        // (Button::widen) has its middle repeated to that width
        // (update 346, the owner: a panel behind a description, as the custom campaign's briefing has) a text block
        // (a tall backing that takes no input) darkens what's behind it first, so its words read the same over the
        // menus' backdrop, the war map or a battle
        if (b.tallGlass && !b.focusable)
        {
            uint32_t* px = canvas.Pixels();
            const int W = canvas.Width(), H = canvas.Height();
            // (round 573: under its glass, which its hot spot moves)
            const GType* gt = b.glass ? res.FindGType(b.glass) : nullptr;
            const int hot = gt ? gt->hotX : 0;
            const int x0 = std::max(0, canvas.OriginX() + b.rect.x - hot), x1 = std::min(W, canvas.OriginX() + b.rect.x - hot + b.rect.w);
            const int y0 = std::max(0, canvas.OriginY() + b.rect.y), y1 = std::min(H, canvas.OriginY() + b.rect.y + b.rect.h);
            for (int y = y0; y < y1; y++)
                for (int x = x0; x < x1; x++)
                {
                    uint32_t& c = px[size_t(y) * size_t(W) + size_t(x)];
                    c = (c & 0xFF000000u) | (((c >> 16 & 0xFF) * 3 / 8) << 16) | (((c >> 8 & 0xFF) * 3 / 8) << 8) | ((c & 0xFF) * 3 / 8);
                }
        }
        if (b.glass)
        {
            const Rect glass = SpriteRect(b.glass, 0, 0);
            // (round 573, the owner: "it should always connect the white at the edge properly ... most if not all of
            // the new stuff should be a regular back") a text block: the glass's middle only, no top or bottom edge
            if (b.tallGlass && !b.focusable) canvas.DrawSpriteMiddle(b.glass, glassFrame, b.rect.x, b.rect.y, b.rect.h, Canvas::Blend::Translucent);
            else if (b.tallGlass && b.rect.h > glass.h) canvas.DrawSpriteTaller(b.glass, glassFrame, b.rect.x, b.rect.y, b.rect.h, Canvas::Blend::Translucent);
            else if (glass.w > b.rect.w) canvas.DrawSprite(b.glass, glassFrame, b.rect.x - (glass.w - b.rect.w) / 2, b.rect.y, 0, Canvas::Blend::Translucent);
            else if (b.widen > b.rect.w || (b.widen > glass.w && glass.w > 0))
                canvas.DrawSpriteWidened(b.glass, glassFrame, b.rect.x - (b.widen - b.rect.w) / 2, b.rect.y, b.widen, Canvas::Blend::Translucent);
            else canvas.DrawSprite(b.glass, glassFrame, b.rect.x, b.rect.y, 0, Canvas::Blend::Translucent);
        }
        // (MODERN: a row asked to be wider has its control widened the same way, so its outline meets its backing's)
        // (round 592: or a row made wider than its control, Menu::FitWidth)
        const int plateW = b.plate ? SpriteRect(b.plate, 0, 0).w : 0;
        if (b.plate && (b.widen > b.rect.w || (b.widen > plateW && plateW > 0))) canvas.DrawSpriteWidened(b.plate, plateFrame, b.rect.x - (b.widen - b.rect.w) / 2, b.rect.y, b.widen);
        else if (b.plate) canvas.DrawSprite(b.plate, plateFrame, b.rect.x, b.rect.y);
        if (b.kind == Button::Kind::Edit)
        {
            // the text being typed, and while the field has the focus the caret (0x4312D0: caret8.spr, GType 0x52,
            // going round its frames at 0x33 / 256 of a frame a draw) at the caret's place in the text
            const std::string shown = ShownText(b);
            canvas.DrawString(b.font, shown, b.rect, TextCentreX | TextCentreY, b.level);
            if (!lit) return;
            const Font* font = res.GetFont(b.font);
            int frames = 0;
            while (frames < 64 && res.GetFrame(0x52, frames)) frames++;
            caretAnimation += 0x33;
            if (frames > 0 && caretAnimation >= frames * 256) caretAnimation -= frames * 256;
            int x = TextLeft(b) + (font ? font->Measure(std::string_view(shown).substr(0, size_t(std::clamp(b.caret, 0, int(shown.size()))))) : 0);
            int y = b.rect.y + (b.rect.h - (font ? font->Height() : 0)) / 2;
            canvas.DrawSprite(0x52, frames > 0 ? caretAnimation / 256 : 0, x, y);
            return;
        }
        if (b.text.empty()) return;
        // (round 379) a warning's text red: what the text changed, kept to its brightness in red
        std::vector<uint32_t> before;
        const int ax = canvas.OriginX() + b.rect.x, ay = canvas.OriginY() + b.rect.y;
        auto inside = [&](int x, int y) { return x >= 0 && y >= 0 && x < canvas.Width() && y < canvas.Height(); };
        if (b.warn)
            for (int y = ay; y < ay + b.rect.h; y++)
                for (int x = ax; x < ax + b.rect.w; x++) before.push_back(inside(x, y) ? canvas.Pixels()[size_t(y) * size_t(canvas.Width()) + size_t(x)] : 0);
        if (b.textOffset < 0) canvas.DrawString(b.font, b.text, b.rect, TextCentreX | TextCentreY, b.level);
        else
        {
            Rect r = b.rect;
            r.x += b.textOffset;
            r.w -= b.textOffset;
            canvas.DrawString(b.font, b.text, r, TextCentreY, b.level);
        }
        if (b.warn)
        {
            size_t k = 0;
            for (int y = ay; y < ay + b.rect.h; y++)
                for (int x = ax; x < ax + b.rect.w; x++, k++)
                {
                    if (!inside(x, y)) continue;
                    uint32_t& c = canvas.Pixels()[size_t(y) * size_t(canvas.Width()) + size_t(x)];
                    if (c == before[k]) continue;
                    const uint32_t v = std::max({ (c >> 16) & 0xFF, (c >> 8) & 0xFF, c & 0xFF });
                    c = 0xFF000000u | (std::min(255u, v + 40) << 16) | ((v / 4) << 8) | (v / 4);
                }
        }
    }

    void Screen::Draw(Canvas& canvas) const
    {
        // (round 592, V034-PLAN.md 7.4, a developer's) WOWENGINE_MENU_CHECK set: a row's text wider than the row, or a
        // row off the screen, said in the log, once each
        static const bool check = std::getenv("WOWENGINE_MENU_CHECK") != nullptr;
        if (check)
        {
            static std::set<std::string> said;
            for (const Button& b : buttons)
            {
                if (!b.visible || b.text.empty()) continue;
                const Font* font = res.GetFont(b.font);
                int widest = 0;
                for (size_t start = 0;;)
                {
                    const size_t end = b.text.find('\n', start);
                    if (font) widest = std::max(widest, font->Measure(std::string_view(b.text).substr(start, end == std::string::npos ? std::string::npos : end - start)));
                    if (end == std::string::npos) break;
                    start = end + 1;
                }
                const int room = b.textOffset < 0 ? b.rect.w : b.rect.w - b.textOffset;
                const bool wide = b.kind != Button::Kind::Edit && b.rect.w > 0 && widest > room;
                const bool off = b.rect.y < 0 || b.rect.y + b.rect.h > canvas.Height() || b.rect.x < 0 || b.rect.x + b.rect.w > canvas.Width();
                if ((wide || off) && said.insert(std::to_string(Id()) + "|" + b.text).second)
                    SDL_Log("Menu check: screen 0x%X \"%s\" %s (text %d wide, the row %d,%d %dx%d)", unsigned(Id()), b.text.c_str(),
                            wide ? "wider than its row" : "off the screen", widest, b.rect.x, b.rect.y, b.rect.w, b.rect.h);
            }
        }
        for (size_t i = 0; i < buttons.size(); i++)
            DrawButton(canvas, buttons[i], int(i) == selected && Usable(int(i)), int(i) == pressed);
    }

    int Screen::NextUsable(int from, int step) const
    {
        int n = int(buttons.size());
        if (!navOrder.empty())
        {
            // (round 559) the rows as WoWEngine.ini put them
            const int m = int(navOrder.size());
            int at = int(std::find(navOrder.begin(), navOrder.end(), from) - navOrder.begin());
            if (at == m) at = step > 0 ? -1 : 0;
            for (int i = 1; i <= m; i++)
            {
                int k = navOrder[size_t(((at + step * i) % m + m) % m)];
                if (Usable(k)) return k;
            }
            return from;
        }
        for (int i = 1; i <= n; i++)
        {
            int k = ((from + step * i) % n + n) % n;
            if (Usable(k)) return k;
        }
        return from;
    }

    std::string Screen::TipText(int owner, int) const
    {
        if (owner < 0 || size_t(owner) >= buttons.size()) return {};
        if (!buttons[size_t(owner)].tipText.empty()) return buttons[size_t(owner)].tipText;
        if (!buttons[size_t(owner)].tooltip) return {};
        return res.String(buttons[size_t(owner)].tooltip);
    }

    int Screen::TextLeft(const Button& b) const
    {
        const Font* font = res.GetFont(b.font);
        int w = font ? font->Measure(b.text) : 0;
        return b.rect.x + (b.rect.w - w) / 2;
    }

    // A click in a text field (0x4313F0): left of the text does nothing; otherwise the caret goes after the first
    // character whose right edge is past the click (never before the first), or, past them all, before the last
    void Screen::CaretFromX(Button& b, int x)
    {
        const Font* font = res.GetFont(b.font);
        int left = TextLeft(b);
        if (!font || x < left) return;
        const std::string shown = ShownText(b);
        int n = int(shown.size());
        for (int k = 1; k < n; k++)
            if (x < left + font->Measure(std::string_view(shown).substr(0, size_t(k)))) { b.caret = k; return; }
        if (n > 1) b.caret = n - 1;
    }

    // A text field's keys (0x431730): Up goes to the control before (0x8008), Down and Enter to the one after
    // (0x8007); Delete takes the character after the caret, Backspace the one before it; Home and End; Left and
    // Right a character, or with Ctrl a word (isspace). True if the key was the field's.
    bool Screen::EditKey(Button& b, int key)
    {
        const bool ctrl = (SDL_GetModState() & SDL_KMOD_CTRL) != 0;
        const int n = int(b.text.size());
        auto space = [&](int i) { return i < n && (b.text[size_t(i)] == ' ' || (b.text[size_t(i)] >= 9 && b.text[size_t(i)] <= 13)); };
        int& c = b.caret;
        c = std::clamp(c, 0, n);
        switch (key)
        {
        case SDLK_UP: selected = NextUsable(selected, -1); return true;
        case SDLK_DOWN: case SDLK_RETURN: case SDLK_KP_ENTER: selected = NextUsable(selected, 1); return true;
        case SDLK_DELETE:
            if (c < n) { b.text.erase(size_t(c), 1); TextChanged(size_t(selected)); }
            return true;
        case SDLK_BACKSPACE:
            if (c > 0) { b.text.erase(size_t(c - 1), 1); c--; TextChanged(size_t(selected)); }
            return true;
        // (round 373, the owner: "make the seed boxes all accept ctrl c and ctrl v") the box's text copied, cut, or the
        // clipboard's pasted at the caret (as typed: what a box can't hold is left out)
        case SDLK_C:
        case SDLK_X:
            if (!ctrl) return false;
            if (b.secret && !b.reveal) return true;     // (round 624) a hidden password isn't copied
            SDL_SetClipboardText(b.text.c_str());
            if (key == SDLK_X && n > 0) { b.text.clear(); c = 0; TextChanged(size_t(selected)); }
            return true;
        case SDLK_V:
            // (round 624, TASKLIST N5) Alt+V shows or hides a password (a plain V is a letter a password may hold)
            if (b.secret && (SDL_GetModState() & SDL_KMOD_ALT)) { b.reveal = !b.reveal; swallowV = true; return true; }
            if (!ctrl) return false;
            if (char* clip = SDL_GetClipboardText())
            {
                std::string text = clip;
                SDL_free(clip);
                for (char& ch : text) if (ch == '\r' || ch == '\n' || ch == '\t') ch = ' ';
                while (!text.empty() && text.back() == ' ') text.pop_back();
                OnText(text);
            }
            return true;
        case SDLK_HOME: c = 0; return true;
        case SDLK_END: c = n; return true;
        case SDLK_LEFT:
            if (!ctrl) { if (c > 0) c--; return true; }
            // back over spaces, then over the word, then forward onto it
            if (c > 0) c--;
            while (c > 0 && space(c)) c--;
            while (c > 0 && !space(c)) c--;
            if (c > 0 && space(c)) c++;
            return true;
        case SDLK_RIGHT:
            if (!ctrl) { if (c < n) c++; return true; }
            while (c < n && !space(c)) c++;
            while (c < n && space(c)) c++;
            return true;
        default: return false;
        }
    }

    int Screen::HitTest(int x, int y) const
    {
        for (size_t i = 0; i < buttons.size(); i++)
            if (Usable(int(i)) && buttons[i].rect.Contains(x, y)) return int(i);
        return -1;
    }

    void Screen::SetValue(int index, int value)
    {
        Button& b = buttons[size_t(index)];
        value = std::clamp(value, 0, b.kind == Button::Kind::Slider ? b.max : 1);
        if (b.kind == Button::Kind::Radio)
        {
            for (size_t i = 0; i < buttons.size(); i++)
            {
                Button& other = buttons[i];
                if (int(i) != index && other.kind == Button::Kind::Radio && other.group == b.group && other.value)
                {
                    other.value = 0;
                    Changed(i);
                }
            }
            value = 1;
        }
        if (b.value == value) return;
        b.value = value;
        Changed(size_t(index));
    }

    void Screen::SetSliderFromX(int index, int x)
    {
        // the Scrollbar's position (0x431EF0): (max + 1) x (x - left margin) / (length - both margins), no rounding;
        // the options rows (0x40AC80) give margins of 21 (0x15) each side
        const Button& b = buttons[size_t(index)];
        constexpr int Margin = 0x15;
        int span = std::max(1, b.rect.w - 2 * Margin);
        int position = (b.max + 1) * (x - b.rect.x - Margin) / span;
        SetValue(index, position);
    }

    std::optional<Command> Screen::Activate(int index)
    {
        Button& b = buttons[size_t(index)];
        switch (b.kind)
        {
        case Button::Kind::Check: SetValue(index, b.value ? 0 : 1); return std::nullopt;
        case Button::Kind::Radio: SetValue(index, 1); return std::nullopt;
        case Button::Kind::Slider: return std::nullopt;
        case Button::Kind::Edit: return b.command.id ? std::optional<Command>(b.command) : std::nullopt;
        default: return b.command;
        }
    }

    std::optional<Command> Screen::OnKey(int key)
    {
        if (key == SDLK_ESCAPE) return Command{ Commands::Back, 0 };
        if (key != SDLK_V) swallowV = false;
        if (buttons.empty()) return std::nullopt;
        if (rowsFlipped) key = key == SDLK_UP ? SDLK_DOWN : key == SDLK_DOWN ? SDLK_UP : key;    // (round 504)
        if (!Usable(selected)) selected = NextUsable(-1, 1);
        bool slider = Usable(selected) && buttons[size_t(selected)].kind == Button::Kind::Slider;
        if (Usable(selected) && buttons[size_t(selected)].kind == Button::Kind::Edit)
        {
            // a text field takes the typing (OnText) and its own keys
            if (EditKey(buttons[size_t(selected)], key)) return std::nullopt;
            if (key == SDLK_SPACE) return std::nullopt;
        }
        if (slider && (key == SDLK_LEFT || key == SDLK_RIGHT))
            // (MODERN, update 341: a slider of many steps, the colours' 360, moves five a press; a drag any one)
            SetValue(selected, buttons[size_t(selected)].value + (key == SDLK_RIGHT ? 1 : -1) * (buttons[size_t(selected)].max >= 180 ? 5 : 1));
        else if (key == SDLK_UP || key == SDLK_LEFT || (key == SDLK_TAB && (SDL_GetModState() & SDL_KMOD_SHIFT)))
            selected = NextUsable(std::max(selected, 0), -1); // Shift+Tab: 0x8008 (WControl 0x433F20)
        else if (key == SDLK_DOWN || key == SDLK_RIGHT || key == SDLK_TAB) selected = NextUsable(std::max(selected, 0), 1);
        else if ((key == SDLK_RETURN || key == SDLK_KP_ENTER || key == SDLK_SPACE) && Usable(selected))
            return Activate(selected);
        return std::nullopt;
    }

    void Screen::OnMouseMove(int x, int y)
    {
        // dragging a slider's knob
        if (pressed >= 0 && buttons[size_t(pressed)].kind == Button::Kind::Slider) { SetSliderFromX(pressed, x); return; }
        int hit = HitTest(x, y);
        if (hit >= 0) selected = hit;
    }

    std::optional<Command> Screen::OnMouseButton(int x, int y, bool down)
    {
        int hit = HitTest(x, y);
        if (down)
        {
            pressed = hit;
            if (hit >= 0 && buttons[size_t(hit)].kind == Button::Kind::Slider) SetSliderFromX(hit, x);
            // a click in a text field gives it the focus and places the caret (0x431500)
            if (hit >= 0 && buttons[size_t(hit)].kind == Button::Kind::Edit) { selected = hit; CaretFromX(buttons[size_t(hit)], x); }
            return std::nullopt;
        }
        // like a Windows button: it acts when released over the control that was pressed
        int was = pressed;
        pressed = -1;
        if (hit >= 0 && hit == was && buttons[size_t(hit)].kind != Button::Kind::Edit) return Activate(hit);
        return std::nullopt;
    }

    std::optional<Command> Screen::OnRightButton(int x, int y, bool down)
    {
        int hit = HitTest(x, y);
        // push buttons (0x42FEF0's jump table 0x4301A0) and radio buttons (0x430E90, 0x430F07) take 0x204 / 0x205 as
        // 0x201 / 0x202. (*Provisional*: checkboxes inherit the push base, but that isn't traced, so they don't.)
        bool push = hit >= 0 && (buttons[size_t(hit)].kind == Button::Kind::Push || buttons[size_t(hit)].kind == Button::Kind::Graphic ||
                                 buttons[size_t(hit)].kind == Button::Kind::Radio);
        if (down) { if (push) pressed = hit; return std::nullopt; }
        int was = pressed;
        pressed = -1;
        if (push && hit == was) return Activate(hit);
        return std::nullopt;
    }

    int Screen::CursorAt(int x, int y) const
    {
        int hit = HitTest(x, y);
        if (hit >= 0 && buttons[size_t(hit)].kind == Button::Kind::Edit) return 0x11;
        return 0;
    }

    void Screen::OnText(std::string_view utf8)
    {
        if (!Usable(selected) || buttons[size_t(selected)].kind != Button::Kind::Edit) return;
        Button& b = buttons[size_t(selected)];
        if (std::exchange(swallowV, false) && (utf8 == "v" || utf8 == "V")) return;
        bool changed = false;
        for (size_t i = 0; i < utf8.size(); i++)
        {
            // UTF-8 to Latin-1, which is what the fonts and the save files hold; anything else is dropped
            unsigned c = static_cast<unsigned char>(utf8[i]);
            if ((c & 0xE0) == 0xC0 && i + 1 < utf8.size())
            {
                c = ((c & 0x1Fu) << 6) | (static_cast<unsigned char>(utf8[i + 1]) & 0x3Fu);
                i++;
            }
            else if (c >= 0x80)
            {
                while (i + 1 < utf8.size() && (static_cast<unsigned char>(utf8[i + 1]) & 0xC0) == 0x80) i++;
                continue;
            }
            // WM_CHAR (0x431500) takes isalnum (ASCII) and space ! " # $ & ' ( ) * . : ; < = > ? ^ _
            static constexpr std::string_view Allowed = " !\"#$&'()*.:;<=>?^_-";   // (round 373: "-" too, a seed code's)
            bool alnum = (c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z');
            if (!alnum && (c > 0x7F || Allowed.find(char(c)) == std::string_view::npos)) continue;
            // inserted at the caret, the text then cut to the field's length (0x431C30); at or past the length
            // it's refused with sound 0x192
            int at = std::clamp(b.caret, 0, int(b.text.size()));
            if (at >= b.maxLength) { sounds.push_back(0x192); continue; }
            b.text.insert(size_t(at), 1, char(c));
            if (int(b.text.size()) > b.maxLength) b.text.resize(size_t(b.maxLength));
            b.caret = at + 1;
            changed = true;
        }
        if (changed) TextChanged(size_t(selected));
    }
}
