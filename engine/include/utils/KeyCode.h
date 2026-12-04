#pragma once

#include <cstdint>
#include <string_view>

namespace engine
{
    enum class KeyCode : std::uint8_t
    {
        Unknown = 0,

        // Letters
        A,
        B,
        C,
        D,
        E,
        F,
        G,
        H,
        I,
        J,
        K,
        L,
        M,
        N,
        O,
        P,
        Q,
        R,
        S,
        T,
        U,
        V,
        W,
        X,
        Y,
        Z,

        // Cijfers (bovenste rij)
        Num0,
        Num1,
        Num2,
        Num3,
        Num4,
        Num5,
        Num6,
        Num7,
        Num8,
        Num9,

        // Speciale toetsen
        Space,
        Enter,
        Escape,
        Tab,
        Backspace,

        // Pijltjestoetsen
        Up,
        Down,
        Left,
        Right,

        // Navigatie
        PageUp,
        PageDown,
        Home,
        End,

        // Functietoetsen
        F1,
        F2,
        F3,
        F4,
        F5,
        F6,
        F7,
        F8,
        F9,
        F10,
        F11,
        F12,

        Count,
    };

    constexpr std::string_view toString(KeyCode key);
} // namespace engine
