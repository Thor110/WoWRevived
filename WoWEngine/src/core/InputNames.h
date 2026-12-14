// (round 385, the owner: keys that "map to any old input, from any device") the inputs that aren't keyboard keys,
// given key codes of their own so the Keys screen and [Keys] bind them as any key: the mouse's middle and side
// buttons and every game pad's buttons. They go through the engine as keys do (main.cpp sends a press as a key
// down, so records keep them as they keep keys: a code the window's virtual keys don't have, VirtualFromKey).
// Names are what [Keys] keeps ("Mouse 4", "Pad A"); a keyboard key keeps SDL's name.
#pragma once
#include <SDL3/SDL_gamepad.h>
#include <SDL3/SDL_keyboard.h>

#include <cstdio>
#include <string>

namespace wow::input
{
    // outside SDL's key codes (their highest is 0x40000000 | a scancode under 512)
    constexpr int MouseBase = 0x7E000000;       // + 0 middle, 1 the first side button (X1), 2 the second (X2)
    constexpr int PadBase = 0x7E000100;         // + an SDL_GamepadButton
    constexpr int PadCount = SDL_GAMEPAD_BUTTON_COUNT;

    // (round 633) the left and right clicks as keys a key can be moved to ("Every key": a key that clicks where the
    // pointer is); never a key of their own, since the buttons themselves click as they always have
    constexpr int ClickLeft = MouseBase + 0x10, ClickRight = MouseBase + 0x11;

    inline bool IsMouse(int key) { return key >= MouseBase && key < MouseBase + 3; }
    inline bool IsClick(int key) { return key == ClickLeft || key == ClickRight; }
    inline bool IsPad(int key) { return key >= PadBase && key < PadBase + PadCount; }

    // the names [Keys] keeps and the Keys screen shows
    inline std::string KeyName(int key)
    {
        static const char* const Mouse[3] = { "Mouse Middle", "Mouse 4", "Mouse 5" };
        if (IsMouse(key)) return Mouse[key - MouseBase];
        if (IsClick(key)) return key == ClickLeft ? "Left click" : "Right click";
        if (IsPad(key))
        {
            // the pad's own names for the face buttons are by position, so the A / B / X / Y of an Xbox pad
            static const char* const Pad[] = { "A", "B", "X", "Y", "Back", "Guide", "Start", "Left Stick", "Right Stick",
                                               "Left Shoulder", "Right Shoulder", "D-pad Up", "D-pad Down", "D-pad Left",
                                               "D-pad Right", "Misc 1", "Right Paddle 1", "Left Paddle 1", "Right Paddle 2",
                                               "Left Paddle 2", "Touchpad", "Misc 2", "Misc 3", "Misc 4", "Misc 5", "Misc 6" };
            const int b = key - PadBase;
            if (b >= 0 && b < int(sizeof(Pad) / sizeof(Pad[0]))) return std::string("Pad ") + Pad[b];
            char buf[24];
            std::snprintf(buf, sizeof buf, "Pad %d", b);
            return buf;
        }
        const char* name = SDL_GetKeyName(SDL_Keycode(key));
        return name ? name : "";
    }

    // a name [Keys] keeps, back to its code (0 if it's none)
    inline int KeyFromName(const std::string& name)
    {
        for (int i = 0; i < 3; i++) if (KeyName(MouseBase + i) == name) return MouseBase + i;
        if (name == "Left click") return ClickLeft;
        if (name == "Right click") return ClickRight;
        if (name.rfind("Pad ", 0) == 0)
            for (int i = 0; i < PadCount; i++) if (KeyName(PadBase + i) == name) return PadBase + i;
        return int(SDL_GetKeyFromName(name.c_str()));
    }
}
