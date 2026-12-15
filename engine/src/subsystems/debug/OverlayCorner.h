#pragma once

#include <cstdint>

namespace engine::subsystems
{
    enum class OverlayCorner : std::uint8_t
    {
        TopLeft,
        TopRight,
        BottomLeft,
        BottomRight,
    };
} // namespace engine::subsystems
