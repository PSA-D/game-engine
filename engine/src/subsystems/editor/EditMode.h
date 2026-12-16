#pragma once

#include <cstdint>

namespace engine::subsystems
{
    enum class EditMode : std::uint8_t
    {
        Select,
        Place,
    };
} // namespace engine::subsystems
