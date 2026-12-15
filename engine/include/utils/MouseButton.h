#pragma once

#include <cstdint>
#include <string_view>

namespace engine
{
    enum class MouseButton : std::uint8_t
    {
        Unknown = 0,

        Left,
        Right,
        Middle,
        Button4,
        Button5,

        Count,
    };

    std::string_view toString(MouseButton button);
} // namespace engine
